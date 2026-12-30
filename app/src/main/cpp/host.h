// Společný základ pro telefon i počítač: řetězec, škola, ukázka s náskokem, nahrávání, měření zpoždění a stav.
// Přístup ke zvukové kartě dodává native.cpp (Android) a pc/zvuk.h (Windows).
#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#undef near
#undef NEAR
#define NEAR
#endif
#include "engine.h"
#include "skola.h"
#if defined(__aarch64__)
static inline void flushDenormals() { uint64_t v; asm volatile("mrs %0, fpcr" : "=r"(v)); v |= (1ull << 24); asm volatile("msr fpcr, %0" : : "r"(v)); }
#elif defined(__x86_64__)
#include <xmmintrin.h>
static inline void flushDenormals() { _mm_setcsr(_mm_getcsr() | 0x8040); }   // virtuální telefon: ticho jinak zatíží procesor sedmkrát víc
#else
static inline void flushDenormals() {}
#endif
namespace gtr {
// Zápis WAV ve vlastním vlákně, zvukové vlákno jen plní frontu
struct Recorder {
    std::thread t; std::atomic<bool> run{false}; FILE *fw = nullptr, *fd = nullptr; uint32_t nw = 0, nd = 0;
    static void head(FILE *f, int ch, uint32_t bytes) { auto p = [&](const void *x, size_t n) { fwrite(x, 1, n, f); }; auto u = [&](uint32_t v) { p(&v, 4); }; auto s = [&](uint16_t v) { p(&v, 2); }; fseek(f, 0, SEEK_SET); p("RIFF", 4); u(36 + bytes); p("WAVEfmt ", 8); u(16); s(1); s((uint16_t) ch); u(48000); u(48000u * ch * 3); s((uint16_t) (ch * 3)); s(24); p("data", 4); u(bytes); }
    static FILE *open(const char *p) {
#ifdef _WIN32
        wchar_t w[1024]; return MultiByteToWideChar(CP_UTF8, 0, p, -1, w, 1024) ? _wfopen(w, L"wb") : nullptr;   // jméno uživatele ve Windows může mít háčky
#else
        return fopen(p, "wb");
#endif
    }
    static uint32_t put(FILE *f, gtr::Fifo &q) { float x[4096]; uint8_t o[4096 * 3]; uint32_t t = 0; int n; while ((n = q.pop(x, 4096)) > 0) { for (int i = 0; i < n; i++) { int v = (int) std::lround(gtr::clampf(x[i], -1, 1) * 8388607.f); o[3 * i] = (uint8_t) v; o[3 * i + 1] = (uint8_t) (v >> 8); o[3 * i + 2] = (uint8_t) (v >> 16); } fwrite(o, 3, (size_t) n, f); t += (uint32_t) n * 3; } return t; }
    bool start(Engine &e, const char *w, const char *d) {
        if (run) return false; e.wet.alloc(); e.dry.alloc(); e.wet.r = e.wet.w.load(); e.dry.r = e.dry.w.load(); fw = open(w); fd = open(d); if (!fw || !fd) { if (fw) fclose(fw); if (fd) fclose(fd); fw = fd = nullptr; return false; }
        nw = nd = 0; head(fw, 2, 0); head(fd, 1, 0); run = true; e.rec = true; t = std::thread([this, &e] { while (run) { nw += put(fw, e.wet); nd += put(fd, e.dry); std::this_thread::sleep_for(std::chrono::milliseconds(40)); } nw += put(fw, e.wet); nd += put(fd, e.dry); }); return true;
    }
    double stop(Engine &e) { if (!run) return 0; e.rec = false; std::this_thread::sleep_for(std::chrono::milliseconds(30)); run = false; t.join(); head(fw, 2, nw); head(fd, 1, nd); fclose(fw); fclose(fd); fw = fd = nullptr; return nd / 3 / 48000.0; }
};
struct Host {
    Engine eng; School school; Recorder rec; std::atomic<int> source{0}, inCh{1}, drops{0}, testState{0}; std::atomic<bool> lost{false}; std::atomic<float> testMs{0}; std::atomic<float> chPeak[2] = {0, 0}; std::vector<float> demo; std::mutex demoMx;
    virtual ~Host() = default;
    /** Přesune vlákno na rychlá jádra, zvedne mu přednost. */
    virtual void boost(bool) {}
    void setDemo(std::vector<float> &&d) { std::lock_guard<std::mutex> g(demoMx); demo = std::move(d); dp = 0; }
    void startTest() { tN = 0; tRun = 0; tNoise = 0; testMs = 0; testState = 1; }
    /** Zkouška „Neslyším zvuk“: 1 = místo hraní dokola pípá. */
    std::atomic<int> beep{0};
protected:
    uint32_t bp = 0;
    void beepOut(float *o, int ch, int n) {
        if (!beep) { bp = 0; return; }
        for (int i = 0; i < n; i++, bp++) { uint32_t t = bp % 36000; float e = t < 480 ? t / 480.f : t < 11520 ? 1.f : t < 12000 ? (12000 - t) / 480.f : 0, x = .22f * e * (float) std::sin(t * 2 * dsp::PI * 660 / 48000); for (int c = 0; c < ch; c++) o[i * ch + c] = x; }
    }
    float mono[512], L[512], R[512]; size_t dp = 0; int tN = 0, tRun = 0; float tNoise = 0, tRes[5];
    // Ukázka nepotřebuje okamžitou odezvu, proto se počítá 100 ms napřed ve vlastním vlákně. Krátké zaváhání telefonu pak není slyšet, a když nestačí, náskok se sám prodlouží až na půl vteřiny.
    static constexpr uint32_t AH = 32768; std::atomic<uint32_t> lead{4800}; std::vector<float> ahB = std::vector<float>(2 * AH, 0.f); std::atomic<uint32_t> ahW{0}, ahR{0}; std::atomic<bool> ahRun{false}; std::thread ahT;
    void demoIn(float *x, int m) { memset(x, 0, sizeof(float) * m); std::unique_lock<std::mutex> g(demoMx, std::try_to_lock); if (g.owns_lock() && !demo.empty()) for (int i = 0; i < m; i++) { if (dp >= demo.size() + 24000) dp = 0; x[i] = dp < demo.size() ? demo[dp] : 0; dp++; } }
    void ahead() {
        flushDenormals(); boost(true); float x[192], l[192], r[192];
        while (ahRun) { uint32_t w = ahW, ld = lead; if (school.mode || eng.track.play) ld = std::max(ld, 14400u); if (w - ahR >= ld) {   // u příkladů a podkresů nikdo nečeká na odezvu, náskok smí být větší
                std::this_thread::sleep_for(std::chrono::milliseconds(3)); continue; } if (source == 1) demoIn(x, 192); else memset(x, 0, sizeof x); school.run(x, 192, eng.drums, false); eng.process(x, l, r, 192); for (int i = 0; i < 192; i++) { uint32_t k = (w + i) & (AH - 1); ahB[2 * k] = l[i]; ahB[2 * k + 1] = r[i]; } ahW = w + 192; }
    }
    void aheadStart() { ahW = ahR = 0; lead = 4800; ahRun = true; ahT = std::thread([this] { ahead(); }); for (int i = 0; i < 100 && ahW - ahR < lead; i++) std::this_thread::sleep_for(std::chrono::milliseconds(4)); }
    void aheadStop() { if (ahRun) { ahRun = false; if (ahT.joinable()) ahT.join(); } }
    void aheadOut(float *o, int ch, int n) {
        uint32_t rp = ahR, have = ahW - rp; int m = (int) std::min<uint32_t>(have, n); if (m < n) { drops++; if (lead < 24000) lead = std::min(24000u, lead * 3 / 2); }
        for (int i = 0; i < n; i++) { float l = 0, r = 0; if (i < m) { uint32_t k = (rp + i) & (AH - 1); l = ahB[2 * k]; r = ahB[2 * k + 1]; } if (ch == 1) o[i] = .5f * (l + r); else { o[i * ch] = l; o[i * ch + 1] = r; } }
        ahR = rp + m;
    }
    /** Vybere vstup karty do pole mono (zarovnaný na konec bloku) a sleduje špičky obou vstupů. */
    void take(const float *b, int nIn, int got, int m) {
        int c = std::min(inCh.load(), 2); float p0 = 0, p1 = 0;
        for (int i = 0; i < got; i++) { float a = b[i * nIn], z = nIn > 1 ? b[i * nIn + 1] : a; p0 = std::max(p0, std::fabs(a)); p1 = std::max(p1, std::fabs(z)); mono[m - got + i] = c == 0 ? a : (c == 1 ? z : (nIn > 1 ? a + z : a)); }
        chPeak[0] = std::max(p0, chPeak[0].load() * .9f); chPeak[1] = std::max(p1, chPeak[1].load() * .9f);
    }
    /** Jeden blok (nejvýš 512 vzorků) z mono do L a R. */
    void block(int m, bool live) {
        if (testState.load() == 1) { latencyTest(m); return; }
        if (source == 1) demoIn(mono, m);
        school.run(mono, m, eng.drums, live); eng.process(mono, L, R, m);
    }
    void latencyTest(int m) {
        for (int i = 0; i < m; i++, tN++) {
            float o = 0, a = std::fabs(mono[i]);
            if (tN < 9600) { if (tN > 4800) tNoise = std::max(tNoise, a); }
            else { int t = tN - 9600; if (t < 96) o = .6f * std::sin(t * 2 * (float) dsp::PI / 24); bool hit = a > std::max(tNoise * 4, .01f);
                if (hit || t > 38400) { if (!hit) { testMs = -1; testState = 2; for (; i < m; i++) L[i] = R[i] = 0; return; } tRes[tRun++] = t / 48.f; tN = 0; tNoise = 0; if (tRun == 5) { std::sort(tRes, tRes + 5); testMs = tRes[2]; testState = 2; for (; i < m; i++) L[i] = R[i] = 0; return; } } }
            L[i] = R[i] = o;
        }
    }
    static double num(double x) { return std::isfinite(x) ? x : 0.0; }
    /** Část stavu, která na kartě nezávisí. outMs = zpoždění výstupu, o které se posouvá ukazatel ve škole. */
    void common(std::ostringstream &j, double outMs) {
        auto &e = eng;
        j << ",\"drops\":" << drops.load() << ",\"in\":" << num(e.inPeak) << ",\"im\":" << num(e.inMax.exchange(0)) << ",\"out\":" << num(e.outPeak) << ",\"cpu\":" << num(e.cpu) << ",\"cpuMax\":" << num(e.cpuMax)
          << ",\"c1\":" << num(chPeak[0]) << ",\"c2\":" << num(chPeak[1]) << ",\"test\":" << testState.load() << ",\"testMs\":" << num(testMs) << ",\"ls\":" << e.loop.state.load() << ",\"ll\":" << e.loop.len.load() << ",\"lp\":" << e.loop.pos.load() << ",\"lt\":" << e.loop.hasTop.load() << ",\"lm\":" << e.loop.muteTop.load()
          << ",\"beat\":" << e.drums.beat.load() << ",\"tp\":" << e.track.posn.load() << ",\"tt\":" << e.track.total.load() << ",\"tr\":" << e.track.play.load() << ",\"rec\":" << rec.run.load() << ",\"sm\":" << school.mode.load() << ",\"sl\":" << school.len.load() << ",\"sp\":" << (long long) (school.posn.load() - (ahRun ? (int64_t) (uint32_t) (ahW - ahR) : 0) - (int64_t) (num(outMs) * 48));
    }
};
}
