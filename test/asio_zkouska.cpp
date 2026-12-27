// Zkušební ovladač ASIO (knihovna DLL). Do vstupu 1 pouští tón 220 Hz, na vstupu 2 je ticho a výstup jen měří.
// Chová se jako ovladač karty: vlastní vlákno, dvojitá vyrovnávací paměť, formát podle ASIO_FORMAT (16, 24, 32, f), ASIO_CHYBA=start|otevrit zkouší poruchy.
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "../third_party/cwasio/src/cwASIO.h"
}
static const GUID ID = {0x5a7d10aa, 0x1c4e, 0x4b7f, {0x9a, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77}};
struct Drv {
    cwASIODriverVtbl const *vt; LONG n = 1; HANDLE th = nullptr; volatile bool run = false; long size = 0, nb = 0; cwASIOBufferInfo b[4]; void *mem = nullptr; cwASIOCallbacks cb; double sr = 44100, ph = 0; long type = ASIOSTInt32LSB; double peak = 0; long blocks = 0, late = 0; char err[124] = "";
};
static int w(long t) { return t == ASIOSTInt16LSB ? 2 : t == ASIOSTInt24LSB ? 3 : 4; }
static const char *env(const char *k) { static char v[64]; v[0] = 0; GetEnvironmentVariableA(k, v, 64); return v; }
static DWORD WINAPI work(void *p) {
    Drv *d = (Drv *) p; SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); timeBeginPeriod(1); LARGE_INTEGER f, t0, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); long k = 0; double due = 0;
    while (d->run) {
        for (int c = 0; c < d->nb; c++) if (d->b[c].isInput) { double ph = d->ph; for (int i = 0; i < d->size; i++, ph += 220 * 6.283185307 / 48000) { double x = d->b[c].channelNum == 0 ? .25 * sin(ph) : 0; char *q = (char *) d->b[c].buffers[k] + i * w(d->type); if (d->type == ASIOSTFloat32LSB) *(float *) q = (float) x; else if (d->type == ASIOSTInt16LSB) *(short *) q = (short) (x * 32767); else if (d->type == ASIOSTInt24LSB) { int v = (int) (x * 8388607); q[0] = (char) v; q[1] = (char) (v >> 8); q[2] = (char) (v >> 16); } else *(int *) q = (int) (x * 2147483647.0); } }
        d->ph = fmod(d->ph + d->size * 220 * 6.283185307 / 48000, 6.283185307); d->cb.bufferSwitch(k, 1);
        double pk = 0; for (int c = 0; c < d->nb; c++) if (!d->b[c].isInput) for (int i = 0; i < d->size; i++) { const char *q = (const char *) d->b[c].buffers[k] + i * w(d->type); double x = d->type == ASIOSTFloat32LSB ? *(const float *) q : d->type == ASIOSTInt16LSB ? *(const short *) q / 32768.0 : d->type == ASIOSTInt24LSB ? (int) ((unsigned) (unsigned char) q[0] << 8 | (unsigned) (unsigned char) q[1] << 16 | (unsigned) (unsigned char) q[2] << 24) / 2147483648.0 : *(const int *) q / 2147483648.0; if (fabs(x) > pk) pk = fabs(x); }
        if (d->blocks > 40 && pk > d->peak) d->peak = pk; d->blocks++; k ^= 1; due += d->size / 48000.0; QueryPerformanceCounter(&t); double now = (double) (t.QuadPart - t0.QuadPart) / f.QuadPart; if (now > due + d->size / 48000.0) { d->late++; due = now; } while (now < due && d->run) { if (due - now > .002) Sleep(1); QueryPerformanceCounter(&t); now = (double) (t.QuadPart - t0.QuadPart) / f.QuadPart; }
    }
    return 0;
}
static void report(Drv *d) { const char *o = env("ASIO_ZPRAVA"); if (!*o) return; if (FILE *f = fopen(o, "a")) { fprintf(f, "blok %ld bloku %ld opozdeno %ld vystup %.4f format %ld\n", d->size, d->blocks, d->late, d->peak, d->type); fclose(f); } }
#define M __stdcall
static long M qi(cwASIODriver *d, cwASIOGUID const *, void **o) { *o = d; InterlockedIncrement(&((Drv *) d)->n); return 0; }
static unsigned long M add(cwASIODriver *d) { return InterlockedIncrement(&((Drv *) d)->n); }
static cwASIOError M stop(cwASIODriver *x) { Drv *d = (Drv *) x; if (d->th) { d->run = false; WaitForSingleObject(d->th, 3000); CloseHandle(d->th); d->th = nullptr; report(d); } return 0; }
static unsigned long M rel(cwASIODriver *x) { Drv *d = (Drv *) x; LONG n = InterlockedDecrement(&d->n); if (!n) { stop(x); free(d->mem); delete d; } return n; }
static cwASIOBool M init(cwASIODriver *x, void *) { Drv *d = (Drv *) x; const char *f = env("ASIO_FORMAT"); d->type = *f == 'f' ? ASIOSTFloat32LSB : !strcmp(f, "16") ? ASIOSTInt16LSB : !strcmp(f, "24") ? ASIOSTInt24LSB : ASIOSTInt32LSB; if (!strcmp(env("ASIO_CHYBA"), "otevrit")) { strcpy(d->err, "No device"); return 0; } return 1; }
static void M name(cwASIODriver *, char *o) { strcpy(o, "Zkusebni ASIO"); }
static long M ver(cwASIODriver *) { return 1; }
static void M emsg(cwASIODriver *x, char *o) { strcpy(o, ((Drv *) x)->err); }
static cwASIOError M start(cwASIODriver *x) { Drv *d = (Drv *) x; if (!strcmp(env("ASIO_CHYBA"), "start")) return -999; d->run = true; d->blocks = d->late = 0; d->peak = 0; d->th = CreateThread(nullptr, 0, work, d, 0, nullptr); return 0; }
static cwASIOError M chans(cwASIODriver *, long *i, long *o) { *i = 2; *o = 2; return 0; }
static cwASIOError M lat(cwASIODriver *x, long *i, long *o) { *i = ((Drv *) x)->size + 32; *o = ((Drv *) x)->size + 48; return 0; }
static cwASIOError M bsize(cwASIODriver *, long *a, long *b, long *p, long *g) { *a = 32; *b = 2048; *p = 256; *g = -1; return 0; }
static cwASIOError M can(cwASIODriver *, double r) { return r == 44100 || r == 48000 || r == 96000 ? 0 : -995; }
static cwASIOError M gsr(cwASIODriver *x, double *r) { *r = ((Drv *) x)->sr; return 0; }
static cwASIOError M ssr(cwASIODriver *x, double r) { ((Drv *) x)->sr = r; return 0; }
static cwASIOError M clk(cwASIODriver *, cwASIOClockSource *, long *n) { *n = 0; return 0; }
static cwASIOError M sclk(cwASIODriver *, long) { return 0; }
static cwASIOError M pos(cwASIODriver *, cwASIOSamples *, cwASIOTimeStamp *) { return -1000; }
static cwASIOError M info(cwASIODriver *x, cwASIOChannelInfo *c) { c->isActive = 1; c->channelGroup = 0; c->type = ((Drv *) x)->type; strcpy(c->name, "K"); return 0; }
static cwASIOError M create(cwASIODriver *x, cwASIOBufferInfo *b, long n, long s, cwASIOCallbacks const *cb) { Drv *d = (Drv *) x; if (n > 4) return -997; d->size = s; d->nb = n; d->cb = *cb; free(d->mem); d->mem = calloc(n * 2, s * 4); for (int i = 0; i < n; i++) { b[i].buffers[0] = (char *) d->mem + i * 2 * s * 4; b[i].buffers[1] = (char *) d->mem + (i * 2 + 1) * s * 4; d->b[i] = b[i]; } if (cb->asioMessage(kAsioSelectorSupported, kAsioEngineVersion, nullptr, nullptr)) cb->asioMessage(kAsioEngineVersion, 0, nullptr, nullptr); return 0; }
static cwASIOError M dispose(cwASIODriver *x) { stop(x); ((Drv *) x)->nb = 0; return 0; }
static cwASIOError M panel(cwASIODriver *) { return 0; }
static cwASIOError M fut(cwASIODriver *, long, void *) { return -1000; }
static cwASIOError M ready(cwASIODriver *) { return 0; }
static const cwASIODriverVtbl VT = {qi, add, rel, init, name, ver, emsg, start, stop, chans, lat, bsize, can, gsr, ssr, clk, sclk, pos, info, create, dispose, panel, fut, ready};
struct Fac { void **vt; }; static HRESULT M fqi(Fac *f, REFIID, void **o) { *o = f; return S_OK; } static ULONG M fr(Fac *) { return 1; } static HRESULT M fnew(Fac *, IUnknown *, REFIID, void **o) { Drv *d = new Drv(); d->vt = &VT; *o = d; return S_OK; } static HRESULT M flock(Fac *, BOOL) { return S_OK; }
extern "C" __declspec(dllexport) HRESULT M DllGetClassObject(REFCLSID c, REFIID, void **o) { static void *V[] = {(void *) fqi, (void *) fr, (void *) fr, (void *) fnew, (void *) flock}; static Fac f{V}; if (memcmp(&c, &ID, 16)) return CLASS_E_CLASSNOTAVAILABLE; *o = &f; return S_OK; }
extern "C" __declspec(dllexport) HRESULT M DllCanUnloadNow() { return S_FALSE; }
