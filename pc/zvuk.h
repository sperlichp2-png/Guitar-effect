// Zvuk na počítači. Přednost má ASIO (ovladač výrobce karty, nejkratší zpoždění), záloha je běžný zvuk Windows přes miniaudio.
// Na Linuxu se používá jen při zkouškách, s předstíranými zařízeními.
#pragma once
#include "../app/src/main/cpp/host.h"
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#define MA_NO_ENCODING
#define MA_NO_DECODING
#define MA_NO_GENERATION
#define MA_NO_ENGINE
#define MA_NO_NODE_GRAPH
#define MA_NO_RESOURCE_MANAGER
#include "../third_party/miniaudio/miniaudio.h"
#ifdef _WIN32
#include <initguid.h>
#include <mmsystem.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
extern "C" {
#include "../third_party/cwasio/src/cwASIO.h"
}
#endif

/** Jedno zařízení nabízené stránce. key je stálé jméno, id jen pořadí v aktuálním seznamu. */
struct Dev { int id = 0; bool in = false, asio = false, def = false; std::string kind, name, key, sys, card; };

class Zvuk : public gtr::Host {
public:
    std::function<void(const std::string &)> note;   // zpráva pro uživatele, třeba o přechodu na zálohu
    std::function<void()> changed;                   // seznam zařízení se změnil
    Zvuk() {
#ifdef _WIN32
        timeBeginPeriod(1);
#endif
        ma_backend b[] = {
#ifdef _WIN32
            ma_backend_wasapi
#else
            ma_backend_null
#endif
        };
        ma_context_config c = ma_context_config_init(); c.threadPriority = ma_thread_priority_realtime; okCtx = ma_context_init(b, 1, &c, &ctx) == MA_SUCCESS;
        scan(); watchT = std::thread([this] { while (!quit) { for (int i = 0; i < 15 && !quit; i++) std::this_thread::sleep_for(std::chrono::milliseconds(100)); if (!quit && scan() && changed) changed(); awake(); } });
    }
    ~Zvuk() override { quit = true; if (watchT.joinable()) watchT.join(); stop(); if (okCtx) ma_context_uninit(&ctx); }

    std::vector<Dev> devices() { std::lock_guard<std::mutex> g(dmx); return devs; }

    /** Prázdný text = hraje. bursts: 0 automaticky, 1 nejrychlejší, 3 vyvážené, 6 bezpečné. */
    std::string start(int inId, int outId, bool wantIn, int bursts) {
        std::lock_guard<std::mutex> g(mx); closeAll(); lost = false; drops = 0; Dev i, o; bool hi = false, ho = false;
        for (auto &d : devices()) { if (d.id == inId && d.in) { i = d; hi = true; } if (d.id == outId && !d.in) { o = d; ho = true; } }
        if (wantIn && !hi) return "Vybraný vstup není připojený."; if (outId > 0 && !ho) return "Vybraný výstup není připojený.";
        size = bursts <= 0 ? 128 : bursts == 1 ? 64 : bursts <= 3 ? 256 : 512;
#ifdef _WIN32
        if ((wantIn && i.asio) || (ho && o.asio)) {
            const Dev &a = wantIn && i.asio ? i : o;
            if (wantIn && (!i.asio || !ho || o.key != i.key)) return "S ovladačem ASIO hraje vstup i výstup přes stejnou kartu. Vyber ji v obou řádcích.";
            std::string e = asio.run([&] { return asioOpen(a, wantIn); }); if (e.empty()) { api = "ASIO"; return ""; }
            // karta s ovladačem se neozvala: zkusí se totéž přes Windows
            Dev wi, wo; bool a1 = false, a2 = false; for (auto &d : devices()) if (!d.asio && d.kind == "usb") { if (d.in && !a1) { wi = d; a1 = true; } if (!d.in && !a2) { wo = d; a2 = true; } }
            if ((wantIn && !a1)) return e; std::string f = winOpen(wi, a2, wo, wantIn); if (!f.empty()) return e;
            api = "Windows"; if (note) note(e + " Hraju přes běžný zvuk Windows, odezva bude delší."); return "";
        }
#endif
        std::string e = winOpen(i, ho, o, wantIn); if (e.empty()) api = "Windows"; return e;
    }
    void stop() { std::lock_guard<std::mutex> g(mx); closeAll(); }
    /** Otevře nastavení ovladače ASIO, když zrovna hraje. */
    bool panel() {
#ifdef _WIN32
        std::lock_guard<std::mutex> g(mx); if (!drv) return false; asio.post([this] { if (drv) drv->lpVtbl->controlPanel(drv); }); return true;
#else
        return false;
#endif
    }
    std::string status() {
        std::unique_lock<std::mutex> g(mx, std::try_to_lock); if (!g.owns_lock()) return "{\"busy\":true}"; bool on = open && !lost; std::ostringstream j;
        j << "{\"on\":" << on << ",\"lost\":" << lost.load() << ",\"live\":" << (on && live ? 1 : 0) << ",\"lat\":" << (on ? latMs : -1) << ",\"xruns\":0,\"burst\":" << burst << ",\"fast\":" << (api == "ASIO") << ",\"mmap\":0,\"api\":\"" << api << "\"";
        common(j, on ? outMs : 0); j << "}"; return j.str();
    }
    /** Dokud hraje zvuk, počítač ani obrazovka samy neusnou. Volá se vždy z hlídacího vlákna, Windows si to pamatuje pro vlákno. */
    void awake() {
#ifdef _WIN32
        static bool was = false; bool now = open; if (now != was) { was = now; SetThreadExecutionState(now ? ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED : ES_CONTINUOUS); }
#endif
    }
    void boost(bool) override {
#ifdef _WIN32
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
#endif
    }

private:
    std::mutex mx, dmx; std::vector<Dev> devs; std::thread watchT; std::atomic<bool> quit{false}, open{false}, live{false}; std::string api; int size = 128, burst = 0; double latMs = -1, outMs = 0;
    ma_context ctx; bool okCtx = false; ma_device in, out; bool hasIn = false, hasOut = false, primed = false;
    // vstup jde přes kruhovou paměť, karta a výstup můžou mít každý své hodiny
    static constexpr uint32_t RN = 16384; std::vector<float> rb = std::vector<float>(2 * RN, 0.f); std::atomic<uint32_t> rw{0}, rr{0}; std::vector<float> tmp = std::vector<float>(1024, 0.f);

    void render(float *o, int ch, int n, const float *fromAsio) {
        gtr_flush(); if (ahRun) { aheadOut(o, ch, n); return; }
        for (int off = 0; off < n; off += 512) {
            int m = std::min(512, n - off); memset(mono, 0, sizeof(float) * m); if (live) { if (fromAsio) take(fromAsio + 2 * off, 2, m, m); else pull(m); }
            block(m, live);
            for (int i = 0; i < m; i++) { if (ch == 1) o[off + i] = .5f * (L[i] + R[i]); else { o[(off + i) * ch] = L[i]; o[(off + i) * ch + 1] = R[i]; for (int c = 2; c < ch; c++) o[(off + i) * ch + c] = 0; } }
        }
    }
    static void gtr_flush() { flushDenormals(); }
    void pull(int m) {
        uint32_t have = rw - rr, per = std::max<uint32_t>(burst, m), lim = 2 * per + per / 2;
        if (!primed) { if (have < per + m) return; rr = rw - per - m; have = per + m; primed = true; }
        int got = (int) std::min<uint32_t>(have, m); if (got < m) { drops++; primed = false; } for (int i = 0; i < got; i++) { uint32_t k = (rr + i) & (RN - 1); tmp[2 * i] = rb[2 * k]; tmp[2 * i + 1] = rb[2 * k + 1]; } rr = rr + got; take(tmp.data(), 2, got, m);
        if (have > lim + m) { rr = rw - per; drops++; }   // různé hodiny vstupu a výstupu: latence nesmí růst
    }

    // --- běžný zvuk Windows ---
    static void onIn(ma_device *d, void *, const void *x, ma_uint32 n) {
        auto z = (Zvuk *) d->pUserData; const float *f = (const float *) x; uint32_t w = z->rw; if (w - z->rr + n > RN) return; int c = (int) d->capture.channels;
        for (uint32_t i = 0; i < n; i++) { uint32_t k = (w + i) & (RN - 1); z->rb[2 * k] = f[i * c]; z->rb[2 * k + 1] = c > 1 ? f[i * c + 1] : f[i * c]; } z->rw = w + n;
    }
    static void onOut(ma_device *d, void *o, const void *, ma_uint32 n) { auto z = (Zvuk *) d->pUserData; z->render((float *) o, (int) d->playback.channels, (int) n, nullptr); }
    static void onNote(const ma_device_notification *n) { auto z = (Zvuk *) n->pDevice->pUserData; if (n->type == ma_device_notification_type_stopped && z->open) z->lost = true; }
    static std::string why(ma_result r) { return r == MA_ACCESS_DENIED ? "Windows nepustí appku k mikrofonu a tím ani ke kartě. Povol to v Nastavení Windows → Soukromí a zabezpečení → Mikrofon." : std::string("Zvuk nejde otevřít: ") + ma_result_description(r); }
    bool devId(const Dev &d, ma_device_id &id) {
#ifdef _WIN32
        memset(&id, 0, sizeof id); return MultiByteToWideChar(CP_UTF8, 0, d.sys.c_str(), -1, id.wasapi, 64) > 0;
#else
        (void) d; memset(&id, 0, sizeof id); return true;
#endif
    }
    std::string winOpen(const Dev &i, bool ho, const Dev &o, bool wantIn) {
        if (!okCtx) return "Zvuk Windows neodpovídá."; ma_device_id a, b; ma_device_config c = ma_device_config_init(ma_device_type_playback); ma_result r;
        c.sampleRate = 48000; c.periodSizeInFrames = wantIn ? size : std::max(size, 480); c.performanceProfile = wantIn ? ma_performance_profile_low_latency : ma_performance_profile_conservative; c.pUserData = this; c.notificationCallback = onNote; c.wasapi.noAutoConvertSRC = MA_TRUE; c.wasapi.usage = ma_wasapi_usage_pro_audio; c.noPreSilencedOutputBuffer = MA_TRUE; c.noClip = MA_TRUE; c.noFixedSizedCallback = MA_TRUE;
        ma_device_config k = c; k.deviceType = ma_device_type_capture; k.dataCallback = onIn; k.capture.format = ma_format_f32; k.capture.channels = 2; k.capture.channelMixMode = ma_channel_mix_mode_simple;
        c.dataCallback = onOut; c.playback.format = ma_format_f32; c.playback.channels = 2; if (ho && devId(o, b)) c.playback.pDeviceID = &b;
        live = wantIn; primed = false; rw = rr = 0;
        if (wantIn) { if (devId(i, a)) k.capture.pDeviceID = &a; r = ma_device_init(&ctx, &k, &in); if (r != MA_SUCCESS) { closeAll(); return why(r); } hasIn = true; }
        r = ma_device_init(&ctx, &c, &out); if (r != MA_SUCCESS) { closeAll(); return why(r); } hasOut = true;
        auto fr = [](const ma_uint32 f, ma_uint32 sr) { return sr ? f * 1000.0 / sr : 0.0; };
        burst = (int) std::lround(fr(out.playback.internalPeriodSizeInFrames, out.playback.internalSampleRate) * 48); outMs = fr(out.playback.internalPeriodSizeInFrames * out.playback.internalPeriods, out.playback.internalSampleRate);
        latMs = outMs + (wantIn ? fr(in.capture.internalPeriodSizeInFrames, in.capture.internalSampleRate) + burst / 48.0 : 0); if (wantIn) burst = std::max(burst, (int) std::lround(fr(in.capture.internalPeriodSizeInFrames, in.capture.internalSampleRate) * 48)); burst = std::clamp(burst, 32, 4096);
        if (!wantIn) aheadStart();
        if (wantIn && (r = ma_device_start(&in)) != MA_SUCCESS) { closeAll(); return why(r); }
        if ((r = ma_device_start(&out)) != MA_SUCCESS) { closeAll(); return why(r); }
        open = true; return "";
    }
    void closeAll() {
        open = false;
#ifdef _WIN32
        if (drv) asio.run([this] { asioClose(); return std::string(); });
#endif
        if (hasIn) { ma_device_uninit(&in); hasIn = false; } if (hasOut) { ma_device_uninit(&out); hasOut = false; } aheadStop(); live = false;
    }

    // --- seznam zařízení ---
    bool scan() {
        std::vector<Dev> v;
#ifdef _WIN32
        static thread_local bool com = false; if (!com) { CoInitializeEx(nullptr, COINIT_MULTITHREADED); com = true; }
        bool usbCard = false; IMMDeviceEnumerator *e = nullptr;
        if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **) &e))) {
            for (int in = 1; in >= 0; in--) {
                EDataFlow fl = in ? eCapture : eRender; std::wstring def; IMMDevice *dd = nullptr; if (SUCCEEDED(e->GetDefaultAudioEndpoint(fl, eMultimedia, &dd))) { LPWSTR w = nullptr; if (SUCCEEDED(dd->GetId(&w))) { def = w; CoTaskMemFree(w); } dd->Release(); }
                IMMDeviceCollection *c = nullptr; if (FAILED(e->EnumAudioEndpoints(fl, DEVICE_STATE_ACTIVE, &c))) continue; UINT n = 0; c->GetCount(&n);
                for (UINT i = 0; i < n; i++) {
                    IMMDevice *d = nullptr; if (FAILED(c->Item(i, &d))) continue; LPWSTR w = nullptr; Dev x; x.in = in; if (SUCCEEDED(d->GetId(&w))) { x.sys = u8(w); x.def = def == w; CoTaskMemFree(w); }
                    IPropertyStore *p = nullptr; std::string bus; UINT form = 99;
                    if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &p))) { x.name = prop(p, PKEY_Device_FriendlyName); x.card = prop(p, PKEY_DeviceInterface_FriendlyName); bus = prop(p, BUS); PROPVARIANT q; PropVariantInit(&q); if (SUCCEEDED(p->GetValue(FORM, &q)) && q.vt == VT_UI4) form = q.ulVal; PropVariantClear(&q); p->Release(); }
                    d->Release(); for (auto &ch : bus) ch = (char) toupper(ch); bool usb = bus.find("USB") != std::string::npos, bt = bus.rfind("BTH", 0) == 0; usbCard |= usb;
                    x.kind = usb ? "usb" : bt ? "bt" : in ? (form == LineLevel ? "line" : "mic") : (form == Headphones || form == Headset ? "jack" : form == LineLevel ? "line" : "speaker"); x.key = "w:" + x.sys; v.push_back(x);
                }
                c->Release();
            }
            e->Release();
        }
        // Ovladače ASIO zůstávají zapsané i bez karty, proto se jako připojený bere jen tehdy, když Windows nějakou USB kartu vidí.
        struct A { std::vector<Dev> *v; bool usb; } a{&v, usbCard};
        cwASIOenumerate([](void *c, char const *name, char const *id, char const *) { auto &a = *(A *) c; std::string l = name; for (auto &x : l) x = (char) tolower(x); bool any = false; for (auto k : {"asio4all", "realtek", "generic", "flexasio", "fl studio", "voicemeeter", "built-in", "wasapi", "directx", "multimedia", "magix", "nvidia", "vb-", "hi-fi cable"}) any |= l.find(k) != std::string::npos;
            for (bool in : {true, false}) { Dev d; d.in = in; d.asio = true; d.name = d.card = name; d.sys = id; d.key = std::string("a:") + name; d.kind = any || !a.usb ? "asio" : "usb"; a.v->push_back(d); } return true; }, &a);
        std::stable_sort(v.begin(), v.end(), [](const Dev &a, const Dev &b) { return a.asio > b.asio; });
#else
        { const char *f = getenv("STUDIO_KARTA"); auto add = [&](bool in, const char *k, const char *n, bool def) { Dev d; d.in = in; d.kind = k; d.name = d.card = n; d.key = std::string("w:") + n + (in ? ":i" : ":o"); d.def = def; v.push_back(d); }; if (f) { add(true, "usb", "UMC202HD 192k", false); add(false, "usb", "UMC202HD 192k", false); } add(true, "mic", "Mikrofon", true); add(false, "speaker", "Reproduktory", true); add(false, "jack", "Sluchátka", false); }
#endif
        std::lock_guard<std::mutex> g(dmx); auto same = [](const Dev &a, const Dev &b) { return a.key == b.key && a.in == b.in && a.kind == b.kind && a.def == b.def && a.name == b.name; };
        if (v.size() == devs.size() && std::equal(v.begin(), v.end(), devs.begin(), same)) return false;
        for (auto &d : v) { auto &n = ids[d.key + (d.in ? "<" : ">")]; if (!n) n = (int) ids.size(); d.id = n; } devs = std::move(v); return true;
    }
    std::map<std::string, int> ids;

#ifdef _WIN32
    static constexpr PROPERTYKEY BUS = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 24};
    static constexpr PROPERTYKEY FORM = {{0x1da5d803, 0xd492, 0x4edd, {0x8c, 0x23, 0xe0, 0xc0, 0xff, 0xee, 0x7f, 0x0e}}, 0};
    static std::string u8(const wchar_t *w) { int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr); std::string s(n > 0 ? n - 1 : 0, 0); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr); return s; }
    static std::string prop(IPropertyStore *p, const PROPERTYKEY &k) { PROPVARIANT q; PropVariantInit(&q); std::string s; if (SUCCEEDED(p->GetValue(k, &q)) && q.vt == VT_LPWSTR && q.pwszVal) s = u8(q.pwszVal); PropVariantClear(&q); return s; }

    // --- ASIO ---
    /** Některé ovladače chtějí všechna volání z jednoho vlákna, které zpracovává zprávy Windows. */
    struct Worker {
        std::thread t; DWORD id = 0; std::mutex m; std::deque<std::function<void()>> q;
        Worker() { std::promise<void> up; t = std::thread([&] { MSG g; PeekMessageW(&g, nullptr, 0, 0, PM_NOREMOVE); id = GetCurrentThreadId(); CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); up.set_value(); while (GetMessageW(&g, nullptr, 0, 0) > 0) { if (g.hwnd == nullptr && g.message == WM_APP) { std::function<void()> f; { std::lock_guard<std::mutex> l(m); if (q.empty()) continue; f = std::move(q.front()); q.pop_front(); } f(); } else { TranslateMessage(&g); DispatchMessageW(&g); } } CoUninitialize(); }); up.get_future().wait(); }
        ~Worker() { PostThreadMessageW(id, WM_QUIT, 0, 0); t.join(); }
        void post(std::function<void()> f) { { std::lock_guard<std::mutex> l(m); q.push_back(std::move(f)); } PostThreadMessageW(id, WM_APP, 0, 0); }
        std::string run(std::function<std::string()> f) { std::promise<std::string> p; post([&] { p.set_value(f()); }); return p.get_future().get(); }
    } asio;
    cwASIODriver *drv = nullptr; std::vector<cwASIOBufferInfo> bi; std::vector<long> bt; int nI = 0, nO = 0; bool outReady = false; std::vector<float> ai, ao; std::chrono::steady_clock::time_point lastCb; bool firstCb = true; static inline Zvuk *me = nullptr; cwASIOCallbacks cbs{};

    std::string asioOpen(const Dev &d, bool wantIn) {
        auto bad = [&](const std::string &t) { char m[128] = {0}; if (drv) { drv->lpVtbl->getErrorMessage(drv, m); m[123] = 0; } asioClose(); std::string x = m; for (auto &c : x) if ((unsigned char) c < 32 || (unsigned char) c > 126) c = ' '; return "Ovladač " + d.name + ": " + t + (x.empty() || x.find_first_not_of(' ') == std::string::npos ? "" : " (" + x + ")"); };
        if (cwASIOload(d.sys.c_str(), &drv) != 0 || !drv) { drv = nullptr; return "Ovladač " + d.name + ": nejde načíst."; }
        auto v = drv->lpVtbl; if (!v->init(drv, GetDesktopWindow())) return bad("karta neodpovídá.");
        long ci = 0, co = 0; if (v->getChannels(drv, &ci, &co) != 0 || co < 1 || (wantIn && ci < 1)) return bad("karta nemá potřebné vstupy a výstupy.");
        double sr = 0; v->getSampleRate(drv, &sr); if (sr != 48000) { if (v->canSampleRate(drv, 48000) != 0 || v->setSampleRate(drv, 48000) != 0) return bad("karta nejde přepnout na 48 kHz. Zavři programy, které ji používají."); v->getSampleRate(drv, &sr); if (std::fabs(sr - 48000) > 1) return bad("karta nejde přepnout na 48 kHz. Zavři programy, které ji používají."); }
        long lo = 0, hi = 0, pr = 0, gr = 0; if (v->getBufferSize(drv, &lo, &hi, &pr, &gr) != 0) return bad("neřekl velikost bloku."); if (lo < 1) lo = 1; if (hi < lo) hi = lo;
        long want = size; if (gr == 0 || lo == hi) want = pr; else if (gr > 0) { want = std::clamp(want, lo, hi); want = lo + (want - lo + gr - 1) / gr * gr; want = std::min(want, hi); } else { long x = lo; while (x < want && x * 2 <= hi) x *= 2; want = x; }
        nI = wantIn ? (int) std::min<long>(ci, 2) : 0; nO = (int) std::min<long>(co, 2); bi.assign(nI + nO, {}); bt.assign(nI + nO, 0); for (int i = 0; i < nI + nO; i++) { bi[i].isInput = i < nI; bi[i].channelNum = i < nI ? i : i - nI; }
        me = this; firstCb = true; ai.assign(2 * 8192, 0); ao.assign(2 * 8192, 0);
        cbs.bufferSwitch = [](long k, cwASIOBool) { if (me) me->asioBlock(k); };
        cbs.sampleRateDidChange = [](cwASIOSampleRate r) { if (me && me->open && std::fabs(r - 48000) > 1) me->lost = true; };
        cbs.asioMessage = [](long s, long val, void *, double *) -> long { switch (s) { case kAsioSelectorSupported: return val == kAsioEngineVersion || val == kAsioResetRequest || val == kAsioResyncRequest || val == kAsioLatenciesChanged || val == kAsioOverload; case kAsioEngineVersion: return 2; case kAsioResetRequest: if (me && me->open) me->lost = true; return 1; case kAsioResyncRequest: case kAsioOverload: if (me) me->drops++; return 1; case kAsioLatenciesChanged: return 1; } return 0; };
        cbs.bufferSwitchTimeInfo = [](cwASIOTime *t, long k, cwASIOBool) -> cwASIOTime * { if (me) me->asioBlock(k); return t; };
        burst = (int) want; if (want > 8192) return bad("blok je moc velký."); if (v->createBuffers(drv, bi.data(), nI + nO, want, &cbs) != 0) { if (want == pr || v->createBuffers(drv, bi.data(), nI + nO, pr, &cbs) != 0) return bad("nejde spustit. Nepoužívá kartu jiný program?"); burst = (int) pr; }
        buffers = true;
        for (int i = 0; i < nI + nO; i++) { cwASIOChannelInfo c{}; c.channel = bi[i].channelNum; c.isInput = bi[i].isInput; if (v->getChannelInfo(drv, &c) != 0 || !width(c.type)) return bad("neznámý formát zvuku."); bt[i] = c.type; }
        for (int i = nI; i < nI + nO; i++) for (void *b : bi[i].buffers) if (b) memset(b, 0, (size_t) burst * width(bt[i]));
        long l1 = 0, l2 = 0; v->getLatencies(drv, &l1, &l2); outMs = l2 / 48.0; latMs = outMs + (wantIn ? l1 / 48.0 : 0); outReady = v->outputReady(drv) == 0; live = wantIn; if (!wantIn) aheadStart();
        if (v->start(drv) != 0) return bad("nejde spustit. Nepoužívá kartu jiný program?"); open = true; return "";
    }
    bool buffers = false;
    void asioClose() { if (!drv) return; auto v = drv->lpVtbl; open = false; if (buffers) { v->stop(drv); v->disposeBuffers(drv); buffers = false; } me = nullptr; cwASIOunload(drv); drv = nullptr; aheadStop(); }
    static int width(long t) { switch (t) { case ASIOSTInt16LSB: return 2; case ASIOSTInt24LSB: return 3; case ASIOSTInt32LSB: case ASIOSTFloat32LSB: case ASIOSTInt32LSB16: case ASIOSTInt32LSB18: case ASIOSTInt32LSB20: case ASIOSTInt32LSB24: return 4; case ASIOSTFloat64LSB: return 8; } return 0; }
    static float scale(long t) { switch (t) { case ASIOSTInt32LSB16: return 32768.f; case ASIOSTInt32LSB18: return 131072.f; case ASIOSTInt32LSB20: return 524288.f; case ASIOSTInt32LSB24: return 8388608.f; } return 2147483648.f; }
    static void from(const void *b, long t, float *o, int n) {
        const uint8_t *p = (const uint8_t *) b; switch (t) {
            case ASIOSTInt16LSB: for (int i = 0; i < n; i++) o[2 * i] = ((const int16_t *) b)[i] / 32768.f; break;
            case ASIOSTInt24LSB: for (int i = 0; i < n; i++, p += 3) o[2 * i] = (float) (int32_t) ((uint32_t) p[0] << 8 | (uint32_t) p[1] << 16 | (uint32_t) p[2] << 24) / 2147483648.f; break;
            case ASIOSTFloat32LSB: for (int i = 0; i < n; i++) o[2 * i] = ((const float *) b)[i]; break;
            case ASIOSTFloat64LSB: for (int i = 0; i < n; i++) o[2 * i] = (float) ((const double *) b)[i]; break;
            default: { const float s = 1 / scale(t); for (int i = 0; i < n; i++) o[2 * i] = ((const int32_t *) b)[i] * s; } }
    }
    static void to(void *b, long t, const float *x, int n) {
        uint8_t *p = (uint8_t *) b; auto cl = [](float v) { return std::min(1.f, std::max(-1.f, v)); }; switch (t) {
            case ASIOSTInt16LSB: for (int i = 0; i < n; i++) ((int16_t *) b)[i] = (int16_t) std::lround(cl(x[2 * i]) * 32767.f); break;
            case ASIOSTInt24LSB: for (int i = 0; i < n; i++, p += 3) { int v = (int) std::lround(cl(x[2 * i]) * 8388607.f); p[0] = (uint8_t) v; p[1] = (uint8_t) (v >> 8); p[2] = (uint8_t) (v >> 16); } break;
            case ASIOSTFloat32LSB: for (int i = 0; i < n; i++) ((float *) b)[i] = cl(x[2 * i]); break;
            case ASIOSTFloat64LSB: for (int i = 0; i < n; i++) ((double *) b)[i] = cl(x[2 * i]); break;
            default: { const double s = (double) scale(t) - 1; for (int i = 0; i < n; i++) ((int32_t *) b)[i] = (int32_t) (cl(x[2 * i]) * s); } }
    }
    void asioBlock(long k) {
        if (!buffers) return; int n = burst; auto t = std::chrono::steady_clock::now(); double gap = std::chrono::duration<double>(t - lastCb).count(), per = n / 48000.0; if (!firstCb && gap > 2.2 * per + .002) drops++; firstCb = false; lastCb = t;
        for (int c = 0; c < nI; c++) from(bi[c].buffers[k], bt[c], ai.data() + c, n); if (nI == 1) for (int i = 0; i < n; i++) ai[2 * i + 1] = ai[2 * i];
        render(ao.data(), 2, n, nI ? ai.data() : nullptr); if (nO == 1) for (int i = 0; i < n; i++) ao[2 * i] = .5f * (ao[2 * i] + ao[2 * i + 1]);
        for (int c = 0; c < nO; c++) to(bi[nI + c].buffers[k], bt[nI + c], ao.data() + c, n); if (outReady && drv) drv->lpVtbl->outputReady(drv);
        if (std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() > per) drops++;
    }
#endif
};
