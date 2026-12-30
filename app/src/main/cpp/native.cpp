#include <jni.h>
#include <cstring>
#include <oboe/Oboe.h>
#include <oboe/OboeExtensions.h>
#include <mutex>
#include <thread>
#include <string>
#include "host.h"
#include <sched.h>
#include <sys/resource.h>
#include <cstdio>
using namespace oboe; using gtr::Engine;
// Zvuk patří na rychlá jádra. Bez toho ho systém po chvíli přesune na úsporná a začne sekat.
static cpu_set_t bigSet; static int bigCount = -1;
static void findBig() {
    double v[16] = {0}, top = 0; int n = 0; for (int pass = 0; pass < 2 && top == 0; pass++) for (int i = 0; i < 16; i++) { char f[96]; snprintf(f, sizeof f, pass ? "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq" : "/sys/devices/system/cpu/cpu%d/cpu_capacity", i); FILE *h = fopen(f, "r"); if (!h) continue; if (fscanf(h, "%lf", &v[i]) != 1) v[i] = 0; fclose(h); top = std::max(top, v[i]); }
    CPU_ZERO(&bigSet); int all = 0; for (int i = 0; i < 16; i++) if (v[i] > 0) { all++; if (v[i] >= .7 * top) { CPU_SET(i, &bigSet); n++; } }
    if (n == all) { CPU_ZERO(&bigSet); n = 0; for (int i = 0; i < 16; i++) if (v[i] > 0 && v[i] >= .97 * top) { CPU_SET(i, &bigSet); n++; } } bigCount = n < all ? n : 0;
}
static void fastThread(bool prio) { if (bigCount > 0) sched_setaffinity(0, sizeof bigSet, &bigSet); if (prio) setpriority(PRIO_PROCESS, 0, -19); }

class Audio : public AudioStreamDataCallback, public AudioStreamErrorCallback, public gtr::Host {
public:
    std::atomic<int> extra{0}, core{-1}, mode{0}; std::atomic<uint32_t> calls{0}, got{0};
    // Způsob přehrávání: 0 rychlý, 1 sdílený (bez MMAP, přes rychlý mixér), 2 opatrný (běžná cesta systému), 3 starší rozhraní OpenSL ES. Některé telefony s USB kartou v rychlém režimu mlčí.
    static void way(AudioStreamBuilder &b, int m) { b.setPerformanceMode(m == 2 ? PerformanceMode::None : PerformanceMode::LowLatency)->setSharingMode(m ? SharingMode::Shared : SharingMode::Exclusive)->setUsage(m ? Usage::Media : Usage::Game)->setInputPreset(m ? InputPreset::VoiceRecognition : InputPreset::VoicePerformance); if (m == 3) b.setAudioApi(AudioApi::OpenSLES); }
    void boost(bool prio) override { fastThread(prio); }
    std::string start(int inId, int outId, bool wantIn, bool stereoIn, int bursts) {
        std::lock_guard<std::mutex> g(mx); closeAll(); lost = false; drops = 0; primed = false; pinned = false; extra = bursts; if (bigCount < 0) findBig(); AudioStreamBuilder o; const int md = mode; OboeExtensions::setMMapEnabled(md == 0); way(o, md); calls = 0; got = 0;
        o.setDirection(Direction::Output)->setFormat(AudioFormat::Float)->setChannelCount(2)->setSampleRate(48000)->setFormatConversionAllowed(true)->setChannelConversionAllowed(true)
            ->setSampleRateConversionQuality(SampleRateConversionQuality::Medium)->setDataCallback(this)->setErrorCallback(this);
        if (outId > 0) o.setDeviceId(outId);
        Result r = o.openStream(out); if (r != Result::OK) return std::string("Výstup nejde otevřít: ") + convertToText(r);
        out->setBufferSizeInFrames(out->getFramesPerBurst() * (bursts > 0 ? bursts : wantIn ? (md ? 3 : 2) : (md ? 8 : 4))); out->setPerformanceHintEnabled(true);
        if (!wantIn) aheadStart();
        if (wantIn) {
            AudioStreamBuilder b; way(b, md); b.setDirection(Direction::Input)->setFormat(AudioFormat::Float)->setChannelCount(stereoIn ? 2 : 1)->setSampleRate(48000)->setFormatConversionAllowed(true)->setChannelConversionAllowed(true)
                ->setSampleRateConversionQuality(SampleRateConversionQuality::Medium)->setErrorCallback(this);
            if (inId > 0) b.setDeviceId(inId);
            r = b.openStream(in); if (r != Result::OK) { closeAll(); return std::string("Vstup nejde otevřít: ") + convertToText(r); }
            nIn = in->getChannelCount(); inBuf.assign((size_t) 8192 * nIn, 0.f); r = in->requestStart(); if (r != Result::OK) { closeAll(); return std::string("Vstup se nespustil: ") + convertToText(r); }
        }
        if (bursts <= 0) tuner.reset(new LatencyTuner(*out));
        r = out->requestStart(); if (r != Result::OK) { closeAll(); return std::string("Výstup se nespustil: ") + convertToText(r); } return "";
    }
    void stop() { std::lock_guard<std::mutex> g(mx); closeAll(); }
    DataCallbackResult onAudioReady(AudioStream *s, void *data, int32_t n) override {
        flushDenormals(); if (!pinned) { pinned = true; fastThread(false); } core = sched_getcpu(); calls++; float *o = (float *) data; const int ch = s->getChannelCount(); AudioStream *is = in.get();
        if (ahRun) { aheadOut(o, ch, n); beepOut(o, ch, n); if (tuner) tuner->tune(); return DataCallbackResult::Continue; }
        for (int off = 0; off < n; off += 512) {
            int m = std::min(512, (int) n - off); memset(mono, 0, sizeof(float) * m); if (is) readInput(is, m);
            block(m, is != nullptr);
            for (int i = 0; i < m; i++) { if (ch == 1) o[off + i] = .5f * (L[i] + R[i]); else { o[(off + i) * ch] = L[i]; o[(off + i) * ch + 1] = R[i]; } }
        }
        beepOut(o, ch, n); if (tuner) tuner->tune(); return DataCallbackResult::Continue;
    }
    void onErrorAfterClose(AudioStream *, Result) override { lost = true; }
    std::string status() {
        std::unique_lock<std::mutex> g(mx, std::try_to_lock); if (!g.owns_lock()) return "{\"busy\":true}"; std::ostringstream j; bool on = out && out->getState() == StreamState::Started && !lost; double lat = -1; int xr = 0, burst = 0; bool fast = false, mmap = false;
        if (on) { auto lo = out->calculateLatencyMillis(); burst = out->getFramesPerBurst(); fast = out->getPerformanceMode() == PerformanceMode::LowLatency && (!in || in->getPerformanceMode() == PerformanceMode::LowLatency); mmap = out->getSharingMode() == SharingMode::Exclusive; auto x = out->getXRunCount(); if (x) xr = x.value(); if (lo) { lat = lo.value(); if (in) { auto li = in->calculateLatencyMillis(); if (li) lat += li.value(); else lat = -1; } } }
        j << "{\"on\":" << on << ",\"lost\":" << lost.load() << ",\"live\":" << (in ? 1 : 0) << ",\"lat\":" << num(lat) << ",\"xruns\":" << xr << ",\"burst\":" << burst << ",\"fast\":" << fast << ",\"mmap\":" << mmap
          << ",\"cb\":" << calls.load() << ",\"gi\":" << got.load() << ",\"md\":" << mode.load() << ",\"core\":" << core.load() << ",\"big\":" << (bigCount > 0 && core >= 0 && core < 16 && CPU_ISSET(core.load(), &bigSet) ? 1 : 0);
        common(j, on && out ? outLat() : 0); j << "}"; return j.str();
    }
    double outLat() { auto l = out->calculateLatencyMillis(); return l ? l.value() : 0; }
private:
    std::mutex mx; std::shared_ptr<AudioStream> in, out; std::unique_ptr<LatencyTuner> tuner; std::vector<float> inBuf; int nIn = 1; bool primed = false; bool pinned = false;
    void closeAll() { if (out) { out->stop(); out->close(); } if (in) { in->stop(); in->close(); } tuner.reset(); out.reset(); in.reset(); aheadStop(); }
    void readInput(AudioStream *is, int m) {
        float *b = inBuf.data(); if (!primed) { while (true) { auto r = is->read(b, 4096, 0); if (!r || r.value() < 4096) break; } primed = true; return; }
        auto r = is->read(b, m, 0); int k = r ? r.value() : 0; got += k; if (k < m) drops++; take(b, nIn, k, m);
        auto av = is->getAvailableFrames(); int bu = is->getFramesPerBurst(), lim = std::max(2 * bu, m) + 2 * bu; if (av && av.value() > lim) { is->read(b, std::min(av.value() - lim / 2, 8192), 0); drops++; }   // různé hodiny vstupu a výstupu: latence nesmí růst
    }
};
static Audio *A() { static Audio *a = new Audio(); return a; }
struct Str { JNIEnv *e; jstring s; const char *c; Str(JNIEnv *e_, jstring s_) : e(e_), s(s_), c(e_->GetStringUTFChars(s_, nullptr)) {} ~Str() { e->ReleaseStringUTFChars(s, c); } };
static std::vector<uint8_t> bytes(JNIEnv *e, jbyteArray a) { int n = e->GetArrayLength(a); std::vector<uint8_t> b(n); e->GetByteArrayRegion(a, 0, n, (jbyte *) b.data()); return b; }
#define J(ret, name) extern "C" JNIEXPORT ret JNICALL Java_cz_sperlich_kytara_Native_##name
J(jstring, start)(JNIEnv *e, jclass, jint i, jint o, jboolean w, jboolean st, jint b) { return e->NewStringUTF(A()->start(i, o, w, st, b).c_str()); }
J(void, stop)(JNIEnv *, jclass) { A()->stop(); }
J(void, mode)(JNIEnv *, jclass, jint m) { A()->mode = m < 0 || m > 3 ? 0 : m; }
J(void, beep)(JNIEnv *, jclass, jint b) { A()->beep = b; }
J(jstring, status)(JNIEnv *e, jclass) { return e->NewStringUTF(A()->status().c_str()); }
J(void, global)(JNIEnv *, jclass, jint i, jfloat v) { if (i >= 0 && i < gtr::NG) A()->eng.g[i] = v; }
J(void, rig)(JNIEnv *e, jclass, jstring s) { Str t(e, s); A()->eng.setRig(t.c); }
J(void, param)(JNIEnv *, jclass, jint u, jint i, jfloat v) { A()->eng.setParam(u, i, v); }
J(void, on)(JNIEnv *, jclass, jint u, jboolean v) { A()->eng.setOn(u, v); }
J(jboolean, asset)(JNIEnv *e, jclass, jstring n, jbyteArray a, jfloat trim) { Str t(e, n); auto b = bytes(e, a); return A()->eng.addAsset(t.c, b.data(), b.size(), trim); }
J(jboolean, hasAsset)(JNIEnv *e, jclass, jstring n) { Str t(e, n); return A()->eng.hasAsset(t.c); }
J(void, forget)(JNIEnv *e, jclass, jstring n) { Str t(e, n); A()->eng.forget(t.c); }
J(jfloat, trim)(JNIEnv *e, jclass, jstring n) { Str t(e, n); return A()->eng.assetTrim(t.c); }
J(void, testDi)(JNIEnv *e, jclass, jbyteArray a) { auto b = bytes(e, a); std::vector<float> x; float sr = 0; if (gtr::parseWav(b.data(), b.size(), x, sr)) { x.resize(std::min<size_t>(x.size(), 48000 * 2)); A()->eng.testDi = x; } }
J(void, demo)(JNIEnv *e, jclass, jbyteArray a) { auto b = bytes(e, a); std::vector<float> x; float sr = 0; if (gtr::parseWav(b.data(), b.size(), x, sr)) A()->setDemo(std::move(x)); }
J(void, source)(JNIEnv *, jclass, jint s) { A()->source = s; }
J(void, channel)(JNIEnv *, jclass, jint c) { A()->inCh = c; }
J(jfloat, pitch)(JNIEnv *, jclass) { return A()->eng.detectPitch(); }
J(void, latencyTest)(JNIEnv *, jclass) { A()->startTest(); }
J(void, loop)(JNIEnv *, jclass, jint c) { A()->eng.loop.alloc(); A()->eng.loop.cmd = c; }
J(void, loopVol)(JNIEnv *, jclass, jfloat v) { A()->eng.loop.vol = v; }
J(void, drums)(JNIEnv *, jclass, jint p, jfloat bpm, jfloat vol) { auto &d = A()->eng.drums; d.bpm = bpm; d.vol = vol; d.pat = p; }
J(void, trackData)(JNIEnv *e, jclass, jshortArray a, jint n) { std::vector<int16_t> d((size_t) n); e->GetShortArrayRegion(a, 0, n, d.data()); A()->eng.track.put(std::move(d)); }
J(void, track)(JNIEnv *, jclass, jint play, jint seek, jfloat speed, jfloat vol, jint a, jint b) { auto &t = A()->eng.track; if (seek >= 0) t.seek = seek; t.speed = speed; t.vol = vol; if (!t.wrap) { t.la = a; t.lb = b; } t.play = play != 0; }
J(jboolean, recStart)(JNIEnv *e, jclass, jstring w, jstring d, jboolean tools) { Str a(e, w), b(e, d); A()->eng.recTools = tools; return A()->rec.start(A()->eng, a.c, b.c); }
J(jdouble, recStop)(JNIEnv *, jclass) { return A()->rec.stop(A()->eng); }
// Měření barvy: 1 = začni měřit hraní, 0 = konec a vrať pásma; trackBands = pásma podkladové skladby
J(jstring, measure)(JNIEnv *e, jclass, jint go) { auto &g = A()->eng; if (go) { g.measOn = false; std::this_thread::sleep_for(std::chrono::milliseconds(30)); g.meas.clear(); g.measOn = true; return e->NewStringUTF(""); } g.measOn = false; std::this_thread::sleep_for(std::chrono::milliseconds(30)); std::ostringstream s; for (float x : g.meas.get()) s << x << ","; return e->NewStringUTF(s.str().c_str()); }
J(jstring, trackBands)(JNIEnv *e, jclass, jint a, jint b) { auto &t = A()->eng.track; gtr::Bands m; std::lock_guard<std::mutex> g(t.mx); int n = (int) t.d.size() / 2; if (a < 0 || b <= a) { a = 0; b = n; } b = std::min(b, std::min(n, a + 48000 * 60)); for (int i = a; i < b; i++) m.add((t.d[2 * (size_t) i] + t.d[2 * (size_t) i + 1]) / 65536.f); std::ostringstream s; for (float x : m.get()) s << x << ","; return e->NewStringUTF(s.str().c_str()); }
static gtr::GuitarBank &kit() { static gtr::GuitarBank k; return k; }
J(jboolean, schoolBank)(JNIEnv *e, jclass, jbyteArray a) { auto b = bytes(e, a); return A()->school.bank.load(b.data(), b.size()); }
J(jboolean, kitBank)(JNIEnv *e, jclass, jbyteArray a) { auto b = bytes(e, a); if (!kit().load(b.data(), b.size())) return false; A()->eng.drums.kit(kit()); return true; }
J(jboolean, band)(JNIEnv *e, jclass, jstring s) { Str t(e, s); std::vector<int16_t> o; if (!gtr::Band::render(t.c, A()->school, kit(), o)) return false; A()->eng.track.put(std::move(o), true); return true; }
J(void, transpose)(JNIEnv *, jclass, jfloat v) { A()->eng.track.semi = v; }
J(jboolean, lesson)(JNIEnv *e, jclass, jstring s) { Str t(e, s); return A()->school.put(t.c); }
J(void, lessonGo)(JNIEnv *, jclass, jint m, jint ci, jint pat, jfloat vol) { A()->school.go(m, ci, pat, vol); }
J(jstring, lessonHits)(JNIEnv *e, jclass) { return e->NewStringUTF(A()->school.takeHits().c_str()); }
