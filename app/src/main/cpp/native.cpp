#include <jni.h>
#include <cstring>
#include <oboe/Oboe.h>
#include <mutex>
#include <thread>
#include <string>
#include "engine.h"
#include "skola.h"
#include <sched.h>
#include <sys/resource.h>
#include <cstdio>
#if defined(__aarch64__)
static inline void flushDenormals() { uint64_t v; asm volatile("mrs %0, fpcr" : "=r"(v)); v |= (1ull << 24); asm volatile("msr fpcr, %0" : : "r"(v)); }
#elif defined(__x86_64__)
#include <xmmintrin.h>
static inline void flushDenormals() { _mm_setcsr(_mm_getcsr() | 0x8040); }   // virtuální telefon: ticho jinak zatíží procesor sedmkrát víc
#else
static inline void flushDenormals() {}
#endif
using namespace oboe; using gtr::Engine;
// Zvuk patří na rychlá jádra. Bez toho ho systém po chvíli přesune na úsporná a začne sekat.
static cpu_set_t bigSet; static int bigCount = -1;
static void findBig() {
    double v[16] = {0}, top = 0; int n = 0; for (int pass = 0; pass < 2 && top == 0; pass++) for (int i = 0; i < 16; i++) { char f[96]; snprintf(f, sizeof f, pass ? "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq" : "/sys/devices/system/cpu/cpu%d/cpu_capacity", i); FILE *h = fopen(f, "r"); if (!h) continue; if (fscanf(h, "%lf", &v[i]) != 1) v[i] = 0; fclose(h); top = std::max(top, v[i]); }
    CPU_ZERO(&bigSet); int all = 0; for (int i = 0; i < 16; i++) if (v[i] > 0) { all++; if (v[i] >= .7 * top) { CPU_SET(i, &bigSet); n++; } }
    if (n == all) { CPU_ZERO(&bigSet); n = 0; for (int i = 0; i < 16; i++) if (v[i] > 0 && v[i] >= .97 * top) { CPU_SET(i, &bigSet); n++; } } bigCount = n < all ? n : 0;
}
static void fastThread(bool prio) { if (bigCount > 0) sched_setaffinity(0, sizeof bigSet, &bigSet); if (prio) setpriority(PRIO_PROCESS, 0, -19); }

// Zápis WAV ve vlastním vlákně, zvukové vlákno jen plní frontu
struct Recorder {
    std::thread t; std::atomic<bool> run{false}; FILE *fw = nullptr, *fd = nullptr; uint32_t nw = 0, nd = 0;
    static void head(FILE *f, int ch, uint32_t bytes) { auto p = [&](const void *x, size_t n) { fwrite(x, 1, n, f); }; auto u = [&](uint32_t v) { p(&v, 4); }; auto s = [&](uint16_t v) { p(&v, 2); }; fseek(f, 0, SEEK_SET); p("RIFF", 4); u(36 + bytes); p("WAVEfmt ", 8); u(16); s(1); s((uint16_t) ch); u(48000); u(48000u * ch * 3); s((uint16_t) (ch * 3)); s(24); p("data", 4); u(bytes); }
    static uint32_t put(FILE *f, gtr::Fifo &q) { float x[4096]; uint8_t o[4096 * 3]; uint32_t t = 0; int n; while ((n = q.pop(x, 4096)) > 0) { for (int i = 0; i < n; i++) { int v = (int) std::lround(gtr::clampf(x[i], -1, 1) * 8388607.f); o[3 * i] = (uint8_t) v; o[3 * i + 1] = (uint8_t) (v >> 8); o[3 * i + 2] = (uint8_t) (v >> 16); } fwrite(o, 3, (size_t) n, f); t += (uint32_t) n * 3; } return t; }
    bool start(Engine &e, const char *w, const char *d) {
        if (run) return false; e.wet.alloc(); e.dry.alloc(); e.wet.r = e.wet.w.load(); e.dry.r = e.dry.w.load(); fw = fopen(w, "wb"); fd = fopen(d, "wb"); if (!fw || !fd) { if (fw) fclose(fw); if (fd) fclose(fd); fw = fd = nullptr; return false; }
        nw = nd = 0; head(fw, 2, 0); head(fd, 1, 0); run = true; e.rec = true; t = std::thread([this, &e] { while (run) { nw += put(fw, e.wet); nd += put(fd, e.dry); std::this_thread::sleep_for(std::chrono::milliseconds(40)); } nw += put(fw, e.wet); nd += put(fd, e.dry); }); return true;
    }
    double stop(Engine &e) { if (!run) return 0; e.rec = false; std::this_thread::sleep_for(std::chrono::milliseconds(30)); run = false; t.join(); head(fw, 2, nw); head(fd, 1, nd); fclose(fw); fclose(fd); fw = fd = nullptr; return nd / 3 / 48000.0; }
};
class Audio : public AudioStreamDataCallback, public AudioStreamErrorCallback {
public:
    Engine eng; gtr::School school; Recorder rec; std::atomic<int> source{0}, inCh{1}, drops{0}; std::atomic<bool> lost{false}; std::atomic<int> testState{0}, extra{0}; std::atomic<float> testMs{0}; std::atomic<float> chPeak[2] = {0, 0}; std::vector<float> demo; std::mutex demoMx; std::atomic<int> core{-1};
    std::string start(int inId, int outId, bool wantIn, bool stereoIn, int bursts) {
        std::lock_guard<std::mutex> g(mx); closeAll(); lost = false; drops = 0; primed = false; pinned = false; extra = bursts; if (bigCount < 0) findBig(); AudioStreamBuilder o;
        o.setDirection(Direction::Output)->setPerformanceMode(PerformanceMode::LowLatency)->setSharingMode(SharingMode::Exclusive)->setFormat(AudioFormat::Float)->setChannelCount(2)->setSampleRate(48000)->setFormatConversionAllowed(true)->setChannelConversionAllowed(true)
            ->setSampleRateConversionQuality(SampleRateConversionQuality::Medium)->setUsage(Usage::Game)->setDataCallback(this)->setErrorCallback(this);
        if (outId > 0) o.setDeviceId(outId);
        Result r = o.openStream(out); if (r != Result::OK) return std::string("Výstup nejde otevřít: ") + convertToText(r);
        out->setBufferSizeInFrames(out->getFramesPerBurst() * (bursts > 0 ? bursts : wantIn ? 2 : 4)); out->setPerformanceHintEnabled(true);
        if (!wantIn) { ahW = ahR = 0; lead = 4800; ahRun = true; ahT = std::thread([this] { ahead(); }); for (int i = 0; i < 100 && ahW - ahR < lead; i++) std::this_thread::sleep_for(std::chrono::milliseconds(4)); }
        if (wantIn) {
            AudioStreamBuilder b; b.setDirection(Direction::Input)->setPerformanceMode(PerformanceMode::LowLatency)->setSharingMode(SharingMode::Exclusive)->setFormat(AudioFormat::Float)->setChannelCount(stereoIn ? 2 : 1)->setSampleRate(48000)->setFormatConversionAllowed(true)->setChannelConversionAllowed(true)
                ->setSampleRateConversionQuality(SampleRateConversionQuality::Medium)->setInputPreset(InputPreset::VoicePerformance)->setErrorCallback(this);
            if (inId > 0) b.setDeviceId(inId);
            r = b.openStream(in); if (r != Result::OK) { closeAll(); return std::string("Vstup nejde otevřít: ") + convertToText(r); }
            nIn = in->getChannelCount(); inBuf.assign((size_t) 8192 * nIn, 0.f); r = in->requestStart(); if (r != Result::OK) { closeAll(); return std::string("Vstup se nespustil: ") + convertToText(r); }
        }
        if (bursts <= 0) tuner.reset(new LatencyTuner(*out));
        r = out->requestStart(); if (r != Result::OK) { closeAll(); return std::string("Výstup se nespustil: ") + convertToText(r); } return "";
    }
    void stop() { std::lock_guard<std::mutex> g(mx); closeAll(); }
    DataCallbackResult onAudioReady(AudioStream *s, void *data, int32_t n) override {
        flushDenormals(); if (!pinned) { pinned = true; fastThread(false); } core = sched_getcpu(); float *o = (float *) data; const int ch = s->getChannelCount(); AudioStream *is = in.get();
        if (ahRun) {
            uint32_t rp = ahR, have = ahW - rp; int m = (int) std::min<uint32_t>(have, n); if (m < n) { drops++; if (lead < 24000) lead = std::min(24000u, lead * 3 / 2); }
            for (int i = 0; i < n; i++) { float l = 0, r = 0; if (i < m) { uint32_t k = (rp + i) & (AH - 1); l = ahB[2 * k]; r = ahB[2 * k + 1]; } if (ch == 1) o[i] = .5f * (l + r); else { o[i * ch] = l; o[i * ch + 1] = r; } }
            ahR = rp + m; if (tuner) tuner->tune(); return DataCallbackResult::Continue;
        }
        for (int off = 0; off < n; off += 512) {
            int m = std::min(512, (int) n - off); memset(mono, 0, sizeof(float) * m); if (is) readInput(is, m);
            if (testState.load() == 1) latencyTest(m);
            else {
                if (source == 1) demoIn(mono, m);
                school.run(mono, m, eng.drums, is != nullptr);
                eng.process(mono, L, R, m);
            }
            for (int i = 0; i < m; i++) { if (ch == 1) o[off + i] = .5f * (L[i] + R[i]); else { o[(off + i) * ch] = L[i]; o[(off + i) * ch + 1] = R[i]; } }
        }
        if (tuner) tuner->tune(); return DataCallbackResult::Continue;
    }
    void onErrorAfterClose(AudioStream *, Result) override { lost = true; }
    void setDemo(std::vector<float> &&d) { std::lock_guard<std::mutex> g(demoMx); demo = std::move(d); dp = 0; }
    std::string status() {
        std::unique_lock<std::mutex> g(mx, std::try_to_lock); if (!g.owns_lock()) return "{\"busy\":true}"; std::ostringstream j; bool on = out && out->getState() == StreamState::Started && !lost; double lat = -1; int xr = 0, burst = 0; bool fast = false, mmap = false;
        if (on) { auto lo = out->calculateLatencyMillis(); burst = out->getFramesPerBurst(); fast = out->getPerformanceMode() == PerformanceMode::LowLatency && (!in || in->getPerformanceMode() == PerformanceMode::LowLatency); mmap = out->getSharingMode() == SharingMode::Exclusive; auto x = out->getXRunCount(); if (x) xr = x.value(); if (lo) { lat = lo.value(); if (in) { auto li = in->calculateLatencyMillis(); if (li) lat += li.value(); else lat = -1; } } }
        auto &e = eng; auto num = [](double x) { return std::isfinite(x) ? x : 0.0; };
        j << "{\"on\":" << on << ",\"lost\":" << lost.load() << ",\"live\":" << (in ? 1 : 0) << ",\"lat\":" << num(lat) << ",\"xruns\":" << xr << ",\"drops\":" << drops.load() << ",\"burst\":" << burst << ",\"fast\":" << fast << ",\"mmap\":" << mmap << ",\"in\":" << num(e.inPeak) << ",\"im\":" << num(e.inMax.exchange(0)) << ",\"out\":" << num(e.outPeak) << ",\"cpu\":" << num(e.cpu) << ",\"cpuMax\":" << num(e.cpuMax)
          << ",\"core\":" << core.load() << ",\"big\":" << (bigCount > 0 && core >= 0 && core < 16 && CPU_ISSET(core.load(), &bigSet) ? 1 : 0) << ",\"c1\":" << num(chPeak[0]) << ",\"c2\":" << num(chPeak[1]) << ",\"test\":" << testState.load() << ",\"testMs\":" << num(testMs) << ",\"ls\":" << e.loop.state.load() << ",\"ll\":" << e.loop.len.load() << ",\"lp\":" << e.loop.pos.load() << ",\"lt\":" << e.loop.hasTop.load() << ",\"lm\":" << e.loop.muteTop.load()
          << ",\"beat\":" << e.drums.beat.load() << ",\"tp\":" << e.track.posn.load() << ",\"tt\":" << e.track.total.load() << ",\"tr\":" << e.track.play.load() << ",\"rec\":" << rec.run.load() << ",\"sm\":" << school.mode.load() << ",\"sl\":" << school.len.load() << ",\"sp\":" << (long long) (school.posn.load() - (ahRun ? (int64_t) (uint32_t) (ahW - ahR) : 0) - (int64_t) (on && out ? num(outLat()) * 48 : 0)) << "}"; return j.str();
    }
    double outLat() { auto l = out->calculateLatencyMillis(); return l ? l.value() : 0; }
    void startTest() { tN = 0; tRun = 0; tNoise = 0; testMs = 0; testState = 1; }
private:
    std::mutex mx; std::shared_ptr<AudioStream> in, out; std::unique_ptr<LatencyTuner> tuner; std::vector<float> inBuf; int nIn = 1; bool primed = false; float mono[512], L[512], R[512]; size_t dp = 0; int tN = 0, tRun = 0; float tNoise = 0, tRes[5];
    // Ukázka nepotřebuje okamžitou odezvu, proto se počítá 100 ms napřed ve vlastním vlákně. Krátké zaváhání telefonu pak není slyšet, a když nestačí, náskok se sám prodlouží až na půl vteřiny.
    static constexpr uint32_t AH = 32768; std::atomic<uint32_t> lead{4800}; std::vector<float> ahB = std::vector<float>(2 * AH, 0.f); std::atomic<uint32_t> ahW{0}, ahR{0}; std::atomic<bool> ahRun{false}; std::thread ahT; bool pinned = false;
    void demoIn(float *x, int m) { memset(x, 0, sizeof(float) * m); std::unique_lock<std::mutex> g(demoMx, std::try_to_lock); if (g.owns_lock() && !demo.empty()) for (int i = 0; i < m; i++) { if (dp >= demo.size() + 24000) dp = 0; x[i] = dp < demo.size() ? demo[dp] : 0; dp++; } }
    void ahead() {
        flushDenormals(); fastThread(true); float x[192], l[192], r[192];
        while (ahRun) { uint32_t w = ahW, ld = lead; if (school.mode || eng.track.play) ld = std::max(ld, 14400u); if (w - ahR >= ld) {   // u příkladů a podkresů nikdo nečeká na odezvu, náskok smí být větší
                std::this_thread::sleep_for(std::chrono::milliseconds(3)); continue; } if (source == 1) demoIn(x, 192); else memset(x, 0, sizeof x); school.run(x, 192, eng.drums, false); eng.process(x, l, r, 192); for (int i = 0; i < 192; i++) { uint32_t k = (w + i) & (AH - 1); ahB[2 * k] = l[i]; ahB[2 * k + 1] = r[i]; } ahW = w + 192; }
    }
    void closeAll() { if (out) { out->stop(); out->close(); } if (in) { in->stop(); in->close(); } tuner.reset(); out.reset(); in.reset(); if (ahRun) { ahRun = false; if (ahT.joinable()) ahT.join(); } }
    void readInput(AudioStream *is, int m) {
        float *b = inBuf.data(); if (!primed) { while (true) { auto r = is->read(b, 4096, 0); if (!r || r.value() < 4096) break; } primed = true; return; }
        auto r = is->read(b, m, 0); int got = r ? r.value() : 0; if (got < m) drops++; int c = std::min(inCh.load(), 2); float p0 = 0, p1 = 0;
        for (int i = 0; i < got; i++) { float a = b[i * nIn], z = nIn > 1 ? b[i * nIn + 1] : a; p0 = std::max(p0, std::fabs(a)); p1 = std::max(p1, std::fabs(z)); mono[m - got + i] = c == 0 ? a : (c == 1 ? z : (nIn > 1 ? a + z : a)); }
        chPeak[0] = std::max(p0, chPeak[0].load() * .9f); chPeak[1] = std::max(p1, chPeak[1].load() * .9f);
        auto av = is->getAvailableFrames(); int bu = is->getFramesPerBurst(), lim = std::max(2 * bu, m) + 2 * bu; if (av && av.value() > lim) { is->read(b, std::min(av.value() - lim / 2, 8192), 0); drops++; }   // různé hodiny vstupu a výstupu: latence nesmí růst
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
};
static Audio *A() { static Audio *a = new Audio(); return a; }
struct Str { JNIEnv *e; jstring s; const char *c; Str(JNIEnv *e_, jstring s_) : e(e_), s(s_), c(e_->GetStringUTFChars(s_, nullptr)) {} ~Str() { e->ReleaseStringUTFChars(s, c); } };
static std::vector<uint8_t> bytes(JNIEnv *e, jbyteArray a) { int n = e->GetArrayLength(a); std::vector<uint8_t> b(n); e->GetByteArrayRegion(a, 0, n, (jbyte *) b.data()); return b; }
#define J(ret, name) extern "C" JNIEXPORT ret JNICALL Java_cz_sperlich_kytara_Native_##name
J(jstring, start)(JNIEnv *e, jclass, jint i, jint o, jboolean w, jboolean st, jint b) { return e->NewStringUTF(A()->start(i, o, w, st, b).c_str()); }
J(void, stop)(JNIEnv *, jclass) { A()->stop(); }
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
