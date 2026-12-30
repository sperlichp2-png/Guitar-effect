#pragma once
// Aparátové studio: řetězec bloků + nástroje. Nezávislé na Androidu, jde testovat na PC.
#include "tools.h"
#include "wav.h"
#include <sstream>
#include <chrono>
namespace gtr {
enum { G_IN, G_OUT, G_BYPASS, G_LITE, G_TUNERMUTE, G_REF, G_NOCAB, G_PEDAL, NG };   // G_NOCAB: 1 bez reproboxu, 2 bez reproboxu i aparátu; G_PEDAL: hlasitost nohou
struct Rig { std::vector<std::shared_ptr<Fx>> c; float level = 1; };

class Engine {
public:
    std::atomic<float> g[NG]; Looper loop; Drums drums; Track track; Fifo wet, dry; std::atomic<bool> rec{false}, recTools{true}; Bands meas; std::atomic<bool> measOn{false};
    std::atomic<float> inMax{0}, inPeak{0}, outPeak{0}, cpu{0}, cpuMax{0}; float tunerBuf[8192] = {0}; std::atomic<int> tunerPos{0};
    Engine() { const float d[NG] = {0, -6, 0, 1, 0, 440, 0, 1}; for (int i = 0; i < NG; i++) g[i] = d[i]; inHp.hp(30, .7, SR); cur = new Rig(); }
    ~Engine() { delete cur; delete pend.exchange(nullptr); delete trash.exchange(nullptr); }

    // --- knihovna (UI vlákno) ---
    bool addAsset(const std::string &name, const uint8_t *b, size_t n, float trim) {
        std::lock_guard<std::mutex> l(mx);
        if (n > 12 && !memcmp(b, "RIFF", 4)) { std::vector<float> x, y; float sr = 0; if (!parseWav(b, n, x, sr, &y)) return false; auto d = std::make_shared<IrData>(); prep(x, sr, d->l); if (!y.empty()) prep(y, sr, d->r); norm(*d); irs[name] = d; return true; }
        auto m = parseModel(b, n); if (!m) return false; if (trim > 900) { auto net = Net::make(*m, false); if (!net) return false; trim = measure(*net); } m->trim = trim; models[name] = m; return true;
    }
    float assetTrim(const std::string &n) { std::lock_guard<std::mutex> l(mx); auto i = models.find(n); return i == models.end() ? 0 : i->second->trim; }
    bool hasAsset(const std::string &n) { std::lock_guard<std::mutex> l(mx); return models.count(n) || irs.count(n); }
    void forget(const std::string &n) { std::lock_guard<std::mutex> l(mx); models.erase(n); irs.erase(n); }

    // Popis řetězce: řádky "uid|typ|zap|assetA|assetB|p0,p1,…"; první řádek je hlasitost presetu v dB
    void setRig(const std::string &txt) {
        std::lock_guard<std::mutex> l(mx); auto *r = new Rig(); std::stringstream s(txt); std::string ln; std::getline(s, ln); r->level = db(std::strtof(ln.c_str(), nullptr)); std::map<int, std::shared_ptr<Fx>> nm; std::map<int, std::string> nk; bool lite = g[G_LITE] > .5f;
        while (std::getline(s, ln)) {
            std::vector<std::string> f; std::stringstream q(ln); std::string t; while (std::getline(q, t, '|')) f.push_back(t); if (f.size() < 6) continue; int uid = std::atoi(f[0].c_str()); if (nm.count(uid) || r->c.size() >= 80) continue;
            std::string key = f[1] + "|" + f[3] + "|" + f[4] + (lite ? "|L" : ""); std::shared_ptr<Fx> x; auto o = byUid.find(uid); if (o != byUid.end() && keys[uid] == key) x = o->second;
            if (!x) { x = makeFx(f[1]); if (!x) continue; x->uid = uid; x->type = f[1]; bind(*x, f[3], f[4], lite); }
            std::stringstream v(f[5]); int i = 0; while (std::getline(v, t, ',') && i < NP) x->set(i++, std::strtof(t.c_str(), nullptr)); x->prep(); bool on = f[2] == "1"; if (o == byUid.end() || o->second != x) x->act = on ? 1.f : 0.f; x->on = on; nm[uid] = x; nk[uid] = key; r->c.push_back(x);
        }
        byUid = nm; keys = nk; delete trash.exchange(nullptr); delete pend.exchange(r);
    }
    void setParam(int uid, int i, float v) { std::lock_guard<std::mutex> l(mx); auto f = byUid.find(uid); if (f != byUid.end()) { f->second->set(i, v); f->second->prep(); } }
    void setOn(int uid, bool v) { std::lock_guard<std::mutex> l(mx); auto f = byUid.find(uid); if (f != byUid.end()) f->second->on = v; }

    // --- zvukové vlákno ---
    void process(const float *in, float *L, float *R, int n) {
        auto t0 = std::chrono::steady_clock::now(); if (pend.load() && fade < .002f && !trash.load()) { Rig *r = pend.exchange(nullptr); if (r) { trash = cur; cur = r; } }
        float ip = 0, op = 0, gi = db(g[G_IN]), go = db(g[G_OUT]); bool byp = g[G_BYPASS] > .5f, mute = g[G_TUNERMUTE] > .5f, rc = rec, rt = recTools, ms = measOn; const int skip = (int) (g[G_NOCAB] + .5f); const float pt = clampf(g[G_PEDAL], 0, 1);
        for (int off = 0; off < n; off += NB) {
            const int m = std::min(NB, n - off); float *l = L + off, *r = R + off; const bool hold = pend.load() != nullptr && !trash.load();
            for (int i = 0; i < m; i++) {
                float x = in[off + i]; if (!std::isfinite(x)) x = 0; int tp = tunerPos.load(std::memory_order_relaxed); tunerBuf[tp] = x; tunerPos.store((tp + 1) & 8191, std::memory_order_relaxed);
                if (rc) dry.push(x); x = inHp.run(x) * gi; ip = std::max(ip, std::fabs(x)); l[i] = r[i] = x;
            }
            bool st = false; if (!byp) for (auto &f : cur->c) if (!f->own() || f->own() > skip) f->host(l, r, m, st); const float lv = byp || skip > 1 ? 1.f : cur->level;
            for (int i = 0; i < m; i++) { fade += ((hold ? 0.f : 1.f) - fade) * .012f; ped += (pt - ped) * .003f; float k = lv * fade * ped * (mute ? 0.f : 1.f); l[i] *= k; r[i] *= k; if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; bad = true; } l[i] = clampf(l[i], -4, 4); r[i] = clampf(r[i], -4, 4); if (ms) meas.add(.5f * (l[i] + r[i])); }
            if (rc && !rt) for (int i = 0; i < m; i++) { wet.push(limit(l[i])); wet.push(limit(r[i])); }
            loop.run(l, r, m); drums.run(l, r, m); track.run(l, r, m);
            // do aparátu vede jeden kabel: bez složení by druhá kytara, druhý aparát nebo pravá ozvěna zmizely
            if (skip) for (int i = 0; i < m; i++) l[i] = r[i] = .5f * (l[i] + r[i]);
            for (int i = 0; i < m; i++) { if (rc && rt) { wet.push(limit(l[i])); wet.push(limit(r[i])); } l[i] = limit(l[i] * go); r[i] = limit(r[i] * go); op = std::max(op, std::max(std::fabs(l[i]), std::fabs(r[i]))); }
        }
        if (bad) { bad = false; broken++; }
        inMax = std::max(ip, inMax.load()); inPeak = std::max(ip, inPeak.load() * .92f); outPeak = std::max(op, outPeak.load() * .92f);
        float u = (float) (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * SR / std::max(1, n)); cpu = cpu.load() * .98f + u * .02f; cpuMax = std::max(u, cpuMax.load() * .998f);
    }
    std::atomic<int> broken{0};
    static float limit(float x) { float a = std::fabs(x); return a < .7f ? x : std::copysign(.7f + .29f * softclip((a - .7f) / .29f), x); }

    // Ladička: normalizovaná autokorelace (McLeod). Vrací Hz, nebo 0.
    float detectPitch() const {
        constexpr int W = 1624, ML = 410; std::vector<float> b(2048); int p = tunerPos.load(); for (int i = 0; i < 2048; i++) { int j = p + 8192 - 4096 + 2 * i; b[i] = .5f * (tunerBuf[j & 8191] + tunerBuf[(j + 1) & 8191]); }
        float mean = 0, e = 0; for (float x : b) mean += x / 2048; for (float &x : b) { x -= mean; e += x * x; } if (std::sqrt(e / 2048) < .0015f) return 0;
        std::vector<float> nd(ML + 1); for (int t = 0; t <= ML; t++) { double a = 0, m = 1e-12; for (int i = 0; i < W; i++) { a += b[i] * b[i + t]; m += b[i] * b[i] + b[i + t] * b[i + t]; } nd[t] = (float) (2 * a / m); }
        int t = 1; while (t < ML && nd[t] > 0) t++; int s = t; float best = 0; for (; t < ML; t++) best = std::max(best, nd[t]); if (best < .8f) return 0;
        for (t = std::max(s, 12); t < ML; t++) if (nd[t] > .9f * best && nd[t] >= nd[t - 1] && nd[t] >= nd[t + 1]) { float d = nd[t - 1] - 2 * nd[t] + nd[t + 1], o = d != 0 ? .5f * (nd[t - 1] - nd[t + 1]) / d : 0; return SR / 2 / (t + o); }
        return 0;
    }
    std::vector<float> testDi;                            // krátký úsek kytary pro srovnání hlasitosti
private:
    std::mutex mx; std::map<std::string, std::shared_ptr<ModelData>> models; std::map<std::string, std::shared_ptr<IrData>> irs; std::map<int, std::shared_ptr<Fx>> byUid; std::map<int, std::string> keys;
    Rig *cur; std::atomic<Rig *> pend{nullptr}, trash{nullptr}; float fade = 0, ped = 1; Biquad inHp; bool bad = false;
    void bind(Fx &f, const std::string &a, const std::string &b, bool lite) {
        auto net = [&](const std::string &n, float &t) -> std::shared_ptr<Net> { auto i = models.find(n); if (i == models.end()) return nullptr; t = i->second->trim; return std::shared_ptr<Net>(Net::make(*i->second, lite)); };
        if (auto *x = dynamic_cast<Amp *>(&f)) { x->a = net(a, x->ta); x->b = b.empty() ? nullptr : net(b, x->tb); }
        if (auto *x = dynamic_cast<Capture *>(&f)) x->net = net(a, x->trim);
        if (auto *x = dynamic_cast<Cab *>(&f)) { auto i = irs.find(a); if (i != irs.end()) x->load(0, *i->second); i = irs.find(b); if (i != irs.end()) x->load(1, *i->second); }
    }
    float measure(Net &n) {                               // aby byl každý stažený aparát stejně hlasitý jako vestavěné
        if (testDi.empty()) return 0; std::vector<float> o(testDi.size()); for (size_t i = 0; i + NB <= testDi.size(); i += NB) n.run(&testDi[i], &o[i], NB); double e = 0; Biquad a, b; a.hp(90, .7, SR); b.lp(5000, .7, SR); for (float x : o) { float y = b.run(a.run(x)); e += y * y; } return clampf((float) (-20 - 10 * std::log10(e / o.size() + 1e-12)), -50, 50);
    }
    static void prep(const std::vector<float> &x, float sr, std::vector<float> &h) {
        int n = (int) x.size(), pk = 0; for (int i = 0; i < n; i++) if (std::fabs(x[i]) > std::fabs(x[pk])) pk = i; int st = 0; while (st < pk && std::fabs(x[st]) < .04f * std::fabs(x[pk])) st++; st = std::max(0, st - 4); double r = sr / SR; int N = std::min((int) Fir::MAXN, (int) ((n - st) / r)); N = std::max(N, 1); h.assign(N, 0.f);
        for (int i = 0; i < N; i++) { double t = st + i * r; int j = (int) t; if (j + 1 >= n) break; float f = (float) (t - j), w = i > N - 256 ? (N - i) / 256.f : 1.f; h[i] = w * (x[j] + f * (x[j + 1] - x[j])); }
    }
    static void norm(IrData &d) { double e = 0; int c = 0; for (double f = 100; f < 5000; f *= 1.12, c++) { double re = 0, im = 0, w = 2 * PI * f / SR; for (size_t i = 0; i < d.l.size(); i++) { re += d.l[i] * cos(w * i); im += d.l[i] * sin(w * i); } e += re * re + im * im; } float k = (float) (1 / sqrt(e / c + 1e-20)); for (float &x : d.l) x *= k; for (float &x : d.r) x *= k; }
};
}
