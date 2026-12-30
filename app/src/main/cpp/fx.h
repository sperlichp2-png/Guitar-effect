#pragma once
// Všechny pedály a bloky. Každý blok dostává stereo sběrnici; `st` říká, jestli se L a R liší.
#include "dsp.h"
#include "model.h"
#include <atomic>
namespace gtr {
using namespace dsp;
constexpr float SR = 48000.f, OSR = 192000.f;
constexpr int NP = 12;

struct Fx {
    std::atomic<float> tgt[NP]; std::atomic<int> ver{1}; std::atomic<bool> on{true};
    float p[NP] = {0}, act = 0; int seen = 0; int uid = 0; std::string type;
    Fx() { for (auto &t : tgt) t = 0.f; }
    virtual ~Fx() = default;
    virtual void upd() {}
    virtual void prep() {}                               // delší výpočet po změně, volá ho vlákno s nastavením
    virtual void run(float *L, float *R, int n, bool &st) = 0;
    virtual int own() const { return 0; }                // 1 reprobox, 2 aparát: skutečný kytarový aparát je má vlastní
    virtual bool tails() const { return false; }          // blok si řeší vypnutí sám, dozvuk doznívá
    void set(int i, float v) { if (i >= 0 && i < NP && std::isfinite(v)) { tgt[i] = v; ver++; } }
    void host(float *L, float *R, int n, bool &st) {
        int v = ver.load(); if (v != seen) { for (int i = 0; i < NP; i++) p[i] = tgt[i].load(); seen = v; upd(); }
        const float to = on ? 1.f : 0.f; constexpr float stp = 1.f / 480;
        if (tails()) { run(L, R, n, st); return; }
        if (act == 0 && to == 0) return;
        if (act == 1 && to == 1) { run(L, R, n, st); return; }
        float a[NB], b[NB]; memcpy(a, L, sizeof(float) * n); memcpy(b, R, sizeof(float) * n); bool s0 = st;
        run(L, R, n, st); st = st || s0;
        for (int i = 0; i < n; i++) { act = clampf(act + (to > act ? stp : -stp), 0, 1); L[i] = a[i] + act * (L[i] - a[i]); R[i] = b[i] + act * (R[i] - b[i]); }
    }
    inline float ramp() { float to = on ? 1.f : 0.f; act = clampf(act + (to > act ? 1.f / 480 : -1.f / 480), 0, 1); return act; }
};
inline void toMono(float *L, const float *R, int n, bool st) { if (st) for (int i = 0; i < n; i++) L[i] = .5f * (L[i] + R[i]); }
inline void fromMono(const float *L, float *R, int n, bool &st) { memcpy(R, L, sizeof(float) * n); st = false; }
struct Lfo { double ph = 0; inline double step(float hz) { ph += hz / SR; if (ph >= 1) ph -= 1; return ph; } };
inline float fsin(double ph) { return (float) std::sin(2 * PI * ph); }

struct Gate : Fx {                                        // práh dB, dojezd 0..1
    float env = 0, g = 1, thr = 0, rel = 0; int hold = 0;
    void upd() override { thr = db(p[0]); rel = .0002f + .004f * (1 - p[1]) * (1 - p[1]); }
    void run(float *L, float *R, int n, bool &st) override {
        for (int i = 0; i < n; i++) {
            float a = std::fabs(L[i]); env = a > env ? env + (a - env) * .1f : env * .9992f;
            if (env > thr) hold = 1900; else if (hold > 0 && env < thr * .5f) hold--;
            float t = hold > 0 ? 1.f : 0.f; g += (t - g) * (t > g ? .02f : rel); L[i] *= g; R[i] *= g;
        }
    }
};
struct Comp : Fx {                                        // sustain, náběh, podíl, hlasitost dB
    float env = 0, thr = 1, mk = 1, at = 0, lv = 1;
    void upd() override { thr = .2f * std::pow(.05f, p[0]); mk = std::pow(.25f / std::max(thr, .001f), .42f * p[0] + .1f); at = .0005f + .03f * (1 - p[1]) * (1 - p[1]); lv = db(p[3]); }
    void run(float *L, float *R, int n, bool &st) override {
        for (int i = 0; i < n; i++) {
            float a = std::max(std::fabs(L[i]), std::fabs(R[i])); env += (a - env) * (a > env ? at : .00018f);
            float g = env > thr ? std::pow(thr / env, .8f) : 1.f; g = (g * mk * p[2] + 1 - p[2]) * lv; L[i] *= g; R[i] *= g;
        }
    }
};
struct Wah : Fx {                                         // režim 0 pedál 1 auto 2 opačné auto 3 LFO; poloha; citlivost/rychlost; Q; rozsah
    Biquad f; float env = 0, pos = .5f; int c = 0; Lfo l;
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st); int m = (int) p[0]; float q = 1.8f + 5 * p[3], lo = 280 + 300 * p[4], g = 1.2f + 2.4f * (float) std::sqrt(q / 3);
        for (int i = 0; i < n; i++) {
            float x = L[i], a = std::fabs(x); env += (a - env) * (a > env ? .004f : .00022f);
            float t = p[1];
            if (m == 1) t = clampf(p[1] * .5f + env * (2 + 22 * p[2]), 0, 1); else if (m == 2) t = clampf(1 - p[1] * .3f - env * (2 + 22 * p[2]), 0, 1); else if (m == 3) t = .5f + .5f * fsin(l.step(.2f + 7 * p[2] * p[2]));
            pos += (t - pos) * .003f; if ((c++ & 15) == 0) f.bp(lo * std::pow(5.5f, pos), q, SR);
            L[i] = g * f.run(x) + .1f * x;
        }
        fromMono(L, R, n, st);
    }
};
// Zkreslovací krabičky: společné jádro se 4× převzorkováním a tabulkou zapojení
struct DrvCfg { float hp, gLo, gHi, clean, toneLo, toneHi; int clip; float scoop, trim; };
#include "drvtrim.inc"
inline const DrvCfg &drvCfg(int v) {
    static const DrvCfg C[] = {
        {900, 4, 26, .10f, 3500, 14000, 1, 0, 0},      // 0 treble booster (germanium)
        {30, 0, 24, 0, 5000, 20000, 0, 0, 0},          // 1 čistý boost
        {720, 10, 40, 1, 900, 7000, 2, 0, 0},          // 2 TS overdrive, symetrické diody
        {500, 10, 42, 1, 900, 7500, 3, 0, 0},          // 3 SD overdrive, nesymetrické diody
        {330, 6, 36, 1, 1200, 9000, 3, 0, 0},          // 4 Klon – čistý signál navrch
        {120, 6, 34, .35f, 1200, 8000, 2, 0, 0},       // 5 Bluesbreaker
        {80, 20, 52, 0, 700, 7500, 4, .35f, 0},        // 6 DS distortion
        {110, 16, 58, 0, 600, 9000, 4, 0, 0},          // 7 RAT
        {60, 26, 60, 0, 500, 5000, 5, .75f, 0},        // 8 Muff
        {40, 18, 50, 0, 1500, 9000, 6, 0, 0},          // 9 Fuzz Face
        {90, 24, 54, 0, 1200, 9000, 7, 0, 0},          // 10 oktávový fuzz
        {60, 28, 60, 0, 1500, 9000, 8, 0, 0},          // 11 švédský metal
    };
    return C[v < 0 ? 0 : (v > 11 ? 11 : v)];
}
struct Drive : Fx {                                       // druh, gain, tón, hlasitost
    Oversampler4 os; OnePole hp, lp, lp2, hum, sc; Biquad m1, m2, m3; const DrvCfg *c = &drvCfg(0); float g = 1, lv = 1, tilt = 1; int v = 0;
    void upd() override {
        v = (int) p[0]; c = &drvCfg(v); g = db(c->gLo + (c->gHi - c->gLo) * p[1]); hp.set(c->hp, OSR); hum.set(30, OSR); lp2.set(9000, OSR);
        lp.set(c->toneLo * std::pow(c->toneHi / c->toneLo, p[2]), OSR); if (!c->clip) { lp.set(1800, OSR); tilt = db((p[2] - .5f) * 18); } sc.set(600, OSR); lv = db(-20 + 32 * p[3] + DRVTRIM[v < 0 ? 0 : (v > 11 ? 11 : v)]);
        if (v == 11) { m1.peak(110, 1.1, 7, OSR); m2.peak(1050, 1.2, 9, OSR); m3.peak(3500, .8, -5, OSR); }
    }
    inline float core(float x) {
        float h = hp.hp(x) * g, y;
        switch (c->clip) {
            case 1: y = triode(h * .5f + c->clean * x * g * .3f, .15f) - softclip(.15f); break;
            case 2: y = .45f * softclip(h) ; break;
            case 3: y = h > 0 ? .5f * softclip(h * .9f) : .38f * softclip(h * 1.3f); break;
            case 4: { float q = clampf(h * .4f, -1.f, 1.f); y = 1.5f * (q - q * q * q / 3) * .9f; break; }
            case 5: y = softclip(h * .3f); y = softclip(lp2.lp(y) * 9.f); break;
            case 6: { y = softclip(h * .3f + .35f); y = softclip(y * 3.2f) - .77f; y = hum.hp(y); break; }
            case 7: { float q = softclip(h * .25f); y = hum.hp(std::fabs(q) * 2.2f + .25f * q); y = softclip(y * 2.4f); break; }
            case 8: y = softclip(h * .3f); y = softclip(lp2.lp(y) * 14.f); break;
            default: y = h; break;
        }
        if (c->clean > 0 && c->clip != 1) y += c->clean * x;
        if (c->scoop > 0) { float lo = sc.lp(y); y = lo * (1 - .6f * p[2]) + (1 - c->scoop) * .7f * (y - lo) + p[2] * (y - lo); } 
        if (c->clip) y = lp.lp(y); else { float lo = lp.lp(y); y = lo + (y - lo) * tilt; }
        if (v == 11) y = m3.run(m2.run(m1.run(y))) * .5f;
        return y * lv;
    }
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st); float u[4];
        for (int i = 0; i < n; i++) { os.upsample(L[i], u); for (float &q : u) q = core(q); L[i] = os.downsample(u); }
        fromMono(L, R, n, st);
    }
};
struct Capture : Fx {                                     // nasnímaná krabička: vstup dB, podíl, hlasitost dB
    std::shared_ptr<Net> net; float trim = 0;
    void run(float *L, float *R, int n, bool &st) override {
        if (!net) return; toMono(L, R, n, st); float x[NB], y[NB], a = db(p[0]), b = db(p[2] + trim) * p[1], d = 1 - p[1];
        for (int i = 0; i < n; i++) x[i] = L[i] * a;
        net->run(x, y, n); for (int i = 0; i < n; i++) L[i] = L[i] * d + y[i] * b;
        fromMono(L, R, n, st);
    }
};
// Některé nasnímané aparáty bez signálu samy pískají (Mark IIC+ drive 8 kolem 540 Hz). Když na vstupu nic není, výstup se ztiší.
struct Quiet { float e = 0, g = 1; inline void in(float x) { x = std::fabs(x); e = x > e ? x : e * .9995f; } inline float out() { float t = e > 2e-5f ? 1.f : 0.f; g += (t - g) * (t > g ? .02f : .0004f); return g; } };
struct Amp : Fx {                                         // gain,basy,středy,výšky,presence,hlasitost,utažení | druhý aparát: gain2, poměr, šířka
    Quiet qt; std::shared_ptr<Net> a, b; float ta = 0, tb = 0; Biquad eq[2][4], dc[2]; OnePole tight; float g1 = 1, g2 = 1, vol = 1; int own() const override { return 2; }
    void upd() override {
        g1 = db((p[0] - .5f) * 30); g2 = db((p[7] - .5f) * 30); vol = db((p[5] - .5f) * 30); tight.set(10 + 290 * p[6] * p[6], SR);
        for (int c = 0; c < 2; c++) { dc[c].hp(25, .7, SR); eq[c][0].peak(110, .7, (p[1] - .5f) * 24, SR); eq[c][1].peak(650, .7, (p[2] - .5f) * 24, SR); eq[c][2].peak(2600, .8, (p[3] - .5f) * 24, SR); eq[c][3].highshelf(4500, (p[4] - .5f) * 24, SR); }
    }
    inline float tone(int c, float x) { x = dc[c].run(x); for (auto &q : eq[c]) x = q.run(x); return x; }
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st); float x[NB], y[NB], z[NB];
        float qg[NB]; for (int i = 0; i < n; i++) { qt.in(L[i]); qg[i] = qt.out(); x[i] = tight.hp(L[i]); }
        if (!a) { fromMono(L, R, n, st); return; }
        for (int i = 0; i < n; i++) z[i] = x[i] * g1; a->run(z, y, n); for (int i = 0; i < n; i++) y[i] *= qg[i]; float ga = db(ta) * vol;
        if (!b) { for (int i = 0; i < n; i++) L[i] = tone(0, y[i] * ga); fromMono(L, R, n, st); return; }
        float w[NB]; for (int i = 0; i < n; i++) z[i] = x[i] * g2; b->run(z, w, n); for (int i = 0; i < n; i++) w[i] *= qg[i]; float gb = db(tb) * vol, ma = std::cos(p[8] * 1.5708f), mb = std::sin(p[8] * 1.5708f), s = p[9];
        ga *= ma * 1.1f; gb *= mb * 1.1f;
        for (int i = 0; i < n; i++) { float A = y[i] * ga, B = w[i] * gb; L[i] = tone(0, A * (1 + .4f * s) + B * (1 - s)); if (s > .01f) R[i] = tone(1, B * (1 + .4f * s) + A * (1 - s)); }
        if (s > .01f) st = true; else fromMono(L, R, n, st);
    }
};
struct Cab : Fx {                                         // poměr IR B, dolní řez Hz, horní řez Hz, hlasitost dB, rozprostření
    Fir f[4]; bool a = false, b = false; Biquad lo[2], hi[2], hi2[2]; float lv = 1; int own() const override { return 1; }
    void load(int k, const IrData &d) { for (int c = 0; c < 2; c++) { Fir &x = f[2 * k + c]; const auto &s = c && !d.r.empty() ? d.r : d.l; x.n = std::min((int) s.size(), (int) Fir::MAXN); std::copy(s.begin(), s.begin() + x.n, x.h.begin()); } (k ? b : a) = true; }
    void upd() override { for (int c = 0; c < 2; c++) { lo[c].hp(std::max(20.f, p[1]), .7, SR); hi[c].lp(clampf(p[2], 1000, 20000), .55, SR); hi2[c].lp(clampf(p[2] * 1.1f, 1000, 20000), 1.2, SR); } lv = db(p[3]); }
    void run(float *L, float *R, int n, bool &st) override {
        float mb = b ? p[0] : 0, ma = 1 - mb, s = b ? p[4] : 0; bool wide = st || s > .01f;
        for (int i = 0; i < n; i++) {
            float l = L[i], r = R[i], A = a ? f[0].run(l) : l, B = mb > 0 || s > 0 ? f[2].run(l) : 0;
            if (!wide) { L[i] = lv * hi2[0].run(hi[0].run(lo[0].run(ma * A + mb * B))); continue; }
            float A2 = st ? (a ? f[1].run(r) : r) : A, B2 = st && b ? f[3].run(r) : B;
            float xl = (ma + (1 - ma) * s * .5f) * A + mb * (1 - s) * B, xr = ma * (1 - s) * A2 + (mb + (1 - mb) * s * .5f) * B2;
            L[i] = lv * hi2[0].run(hi[0].run(lo[0].run(xl))); R[i] = lv * hi2[1].run(hi[1].run(lo[1].run(xr)));
        }
        if (!wide) fromMono(L, R, n, st); else st = true;
    }
};
constexpr int NEQ = 10; static const float EQF[NEQ] = {63, 125, 250, 400, 700, 1200, 2000, 3200, 5000, 8000};
struct Eq : Fx {
    Biquad q[2][NEQ]; float lv = 1;
    void upd() override { for (int c = 0; c < 2; c++) for (int i = 0; i < NEQ; i++) q[c][i].peak(EQF[i], 1.35, p[i], SR); lv = db(p[10]); }
    void run(float *L, float *R, int n, bool &st) override {
        for (int c = 0; c < (st ? 2 : 1); c++) { float *x = c ? R : L; for (int i = 0; i < NEQ; i++) if (std::fabs(p[i]) > .05f) for (int k = 0; k < n; k++) x[k] = q[c][i].run(x[k]); for (int k = 0; k < n; k++) x[k] *= lv; }
        if (!st) fromMono(L, R, n, st);
    }
};
struct Chorus : Fx {                                      // rychlost, hloubka, podíl, režim 0 chorus 1 ensemble 2 vibrato
    DelayLine d; Lfo l; Chorus() { d.init(4096); }
    void run(float *L, float *R, int n, bool &st) override {
        int m = (int) p[3]; float hz = .08f + 6 * p[0] * p[0], dp = p[1] * (m == 2 ? 90 : 190), w = m == 2 ? 1 : p[2] * .75f, dr = m == 2 ? 0 : 1 - .3f * p[2];
        for (int i = 0; i < n; i++) {
            float x = st ? .5f * (L[i] + R[i]) : L[i]; d.push(x); double ph = l.step(hz); float a = d.at(430 + dp * fsin(ph)), b = d.at(520 + dp * fsin(ph + .25));
            if (m == 1) { float c = d.at(640 + dp * fsin(ph * 1 + .6)); a = .7f * (a + c); b = .7f * (b + c); }
            L[i] = dr * L[i] + w * a; R[i] = dr * R[i] + w * (m == 2 ? a : b);
        }
        if (m != 2) st = true;
    }
};
struct Phaser : Fx {                                      // rychlost, hloubka, zpětná vazba, stupně 0/1/2, podíl
    float z[2][8] = {{0}}, fb[2] = {0, 0}; Lfo l;
    void run(float *L, float *R, int n, bool &st) override {
        int ns = 4 + 2 * (int) p[3]; float hz = .05f + 6 * p[0] * p[0], w = .5f * p[4]; bool s0 = st;
        for (int i = 0; i < n; i++) {
            double ph = l.step(hz);
            for (int c = 0; c < 2; c++) {
                float &x = c ? R[i] : L[i]; float t = .5f + .5f * fsin(ph + (c ? .15 : 0)), f = 200 * std::pow(1 + 11 * p[1], t), tn = (float) PI * f / SR, k = (tn - 1) / (tn + 1), y = x + fb[c] * p[2] * .75f;
                for (int s = 0; s < ns; s++) { float o = k * y + z[c][s]; z[c][s] = y - k * o; y = o; }
                fb[c] = softclip(y); x = x * (1 - w) + y * w;
            }
        }
        (void) s0; st = true;
    }
};
struct Flanger : Fx {                                     // rychlost, hloubka, zpětná vazba, podíl, střed
    DelayLine d[2]; Lfo l; float z[2] = {0, 0}; Flanger() { d[0].init(2048); d[1].init(2048); }
    void run(float *L, float *R, int n, bool &st) override {
        float hz = .04f + 5 * p[0] * p[0], c0 = 20 + 330 * p[4], dp = p[1] * (c0 - 12);
        for (int i = 0; i < n; i++) { double ph = l.step(hz); for (int c = 0; c < 2; c++) { float &x = c ? R[i] : L[i]; z[c] = d[c].at(c0 + dp * fsin(ph + (c ? .12 : 0))); d[c].push(softclip(x + z[c] * p[2] * .92f)); x = x * (1 - .35f * p[3]) + z[c] * .65f * p[3]; } }
        st = true;
    }
};
struct Trem : Fx {                                        // rychlost Hz, hloubka, tvar 0 sinus 1 sekání 2 harmonické 3 pan
    Lfo l; float g = 1; OnePole x1, x2; Trem() { x1.set(700, SR); x2.set(700, SR); }
    void run(float *L, float *R, int n, bool &st) override {
        int m = (int) p[2];
        for (int i = 0; i < n; i++) {
            float s = fsin(l.step(p[0])), t = m == 1 ? (s > 0 ? 1.f : -1.f) : s; g += (t - g) * (m == 1 ? .01f : 1.f); float u = 1 - p[1] * .5f * (1 + g), v = 1 - p[1] * .5f * (1 - g);
            if (m == 2) { float a = x1.lp(L[i]), b = x2.lp(R[i]); L[i] = a * u + (L[i] - a) * v; R[i] = b * u + (R[i] - b) * v; }
            else if (m == 3) { L[i] *= u * 1.2f; R[i] *= v * 1.2f; } else { L[i] *= u; R[i] *= u; }
        }
        if (m == 3) st = true;
    }
};
struct Vibe : Fx {                                        // univibe: rychlost, hloubka, podíl (1 = vibrato)
    float z[4] = {0}; Lfo l;
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st); static const float F[4] = {90, 480, 1000, 2900};
        for (int i = 0; i < n; i++) {
            float s = fsin(l.step(.4f + 7 * p[0] * p[0])), lamp = std::pow(2.f, 1.6f * p[1] * (s > 0 ? s : s * .6f)), y = L[i];
            for (int k = 0; k < 4; k++) { float tn = (float) PI * F[k] * lamp / SR, c = (tn - 1) / (tn + 1), o = c * y + z[k]; z[k] = y - c * o; y = o; }
            L[i] = L[i] * (1 - .5f * (1 + p[2])) * 1.1f + y * .5f * (1 + p[2]) * .9f;
        }
        fromMono(L, R, n, st);
    }
};
struct Rotary : Fx {                                      // rychle 0/1, podíl, drive
    DelayLine h, b; Lfo lh, lb; float vh = .8f, vb = .7f; OnePole x; Rotary() { h.init(1024); b.init(1024); x.set(800, SR); }
    void run(float *L, float *R, int n, bool &st) override {
        float th = p[0] > .5f ? 6.8f : .8f, tb = p[0] > .5f ? 5.8f : .7f, w = p[1], gd = 1 + 5 * p[2];
        for (int i = 0; i < n; i++) {
            float m = .5f * (L[i] + R[i]); m = softclip(m * gd) / (1 + 2.2f * p[2]); vh += (th - vh) * .00002f; vb += (tb - vb) * .000006f; double a = lh.step(vh), c = lb.step(vb); float lo = x.lp(m), hi = m - lo; h.push(hi); b.push(lo);
            float s1 = fsin(a), s2 = fsin(a + .5), c1 = fsin(c), c2 = fsin(c + .5);
            float l = h.at(40 + 22 * s1) * (.7f + .45f * fsin(a + .25)) + b.at(30 + 8 * c1) * (.85f + .2f * fsin(c + .25)), r = h.at(40 + 22 * s2) * (.7f + .45f * fsin(a + .75)) + b.at(30 + 8 * c2) * (.85f + .2f * fsin(c + .75));
            L[i] = L[i] * (1 - w) + l * w * 1.2f; R[i] = R[i] * (1 - w) + r * w * 1.2f;
        }
        st = true;
    }
};
struct Ring : Fx { Lfo l; void run(float *L, float *R, int n, bool &st) override { float hz = 20 * std::pow(100.f, p[0]); for (int i = 0; i < n; i++) { float s = fsin(l.step(hz)) * 1.3f; L[i] = L[i] * (1 - p[1]) + L[i] * s * p[1]; R[i] = R[i] * (1 - p[1]) + R[i] * s * p[1]; } } };
// Oktávy pro celé akordy. Dělič kmitočtu by složky akordu smíchal a chrčel, proto se signál rozloží na úzká pásma. Pásma kolem každé
// složky tvoří skupinu a celá se otočí o fázi svého nejsilnějšího pásma: plnou (oktáva nahoru), nebo zpět o polovinu a tři čtvrtiny (dolů).
struct Octaver : Fx {                                     // −1, −2, +1, přímý signál
    static constexpr int K = 108, D = 4, H = 16; static constexpr float SD = SR / D;
    float cr[K], ci[K], g[K], or_[K], oi[K], xr[3][K] = {{0}}, xi[3][K] = {{0}}, m[K] = {0}, er[K] = {0}, ei[K] = {0}, hr[K] = {0}, hi[K] = {0}, qr[K] = {0}, qi[K] = {0}, s1[K], s2[K];
    int now[K] = {0}, was[K] = {0}, ph = 0, c = 0; Biquad dn[3], up[3];
    Octaver() {
        double th = 0, w0 = 0;
        for (int k = 0; k < K; k++) {
            float f = 229 * (std::exp((1.7f + k * .2f) / 9.26f) - 1), bw = std::max(11.f, .22f * (24.7f + .108f * f)), r = std::exp(-2 * (float) PI * bw / SD), w = 2 * (float) PI * f / SD;
            cr[k] = r * std::cos(w); ci[k] = r * std::sin(w); g[k] = 1 - r; s1[k] = s2[k] = 1; now[k] = was[k] = k;
            // sousední pásma dostanou stejnou fázi v okamžiku největší odezvy, jinak by se v součtu odečetla
            th += (w - w0) * 2 / (2 * PI * bw / SD); w0 = w; float v = .2f / 9.26f * (f + 229) / bw * 2.05f; or_[k] = v * (float) std::cos(th); oi[k] = -v * (float) std::sin(th);
        }
        const float q[3] = {.518f, .707f, 1.93f}; for (int i = 0; i < 3; i++) { dn[i].lp(4600, q[i], SR); up[i].lp(5200, q[i], SR); }
    }
    void groups() {                                       // ke každému pásmu najde nejsilnější pásmo jeho skupiny
        int p = -1, lo = 0; for (int k = 0; k < K; k++) was[k] = now[k];
        for (int k = 0; k < K; k++) if ((k == 0 || m[k] >= m[k - 1]) && (k == K - 1 || m[k] > m[k + 1])) {
            int b = 0; if (p >= 0) { b = p; for (int j = p; j <= k; j++) if (m[j] < m[b]) b = j; for (int j = lo; j < b; j++) now[j] = p; lo = b; }
            int o = was[k]; if (o != k && hr[o] * hr[k] + hi[o] * hi[k] < 0) { s1[k] = -s1[k]; hr[k] = -hr[k]; hi[k] = -hi[k]; }
            if (o != k && qr[o] * qr[k] + qi[o] * qi[k] < 0) { s2[k] = -s2[k]; qr[k] = -qr[k]; qi[k] = -qi[k]; }
            p = k;
        }
        if (p >= 0) for (int j = lo; j < K; j++) now[j] = p;
    }
    float bands(float x) {
        const float a1 = p[0], a2 = p[1], au = p[2] * .55f; float yr[K], yi[K], tr[K], ti[K];
        for (int k = 0; k < K; k++) {
            float r = x * or_[k], i = x * oi[k];
            for (int n = 0; n < 3; n++) { float a = g[k] * r + cr[k] * xr[n][k] - ci[k] * xi[n][k], b = g[k] * i + cr[k] * xi[n][k] + ci[k] * xr[n][k]; xr[n][k] = r = a; xi[n][k] = i = b; }
            yr[k] = r; yi[k] = i; float w = std::sqrt(r * r + i * i) + 1e-12f, e = r / w, f = i / w; m[k] = w;
            // poloviční fáze: odmocnina, znaménko se překlopí při průchodu zápornou poloosou, takže běží plynule
            s1[k] = e < 0 && (f < 0) != (ei[k] < 0) ? -s1[k] : s1[k]; er[k] = e; ei[k] = f;
            float a = s1[k] * std::sqrt(std::max(0.f, .5f + .5f * e)), b = (f < 0 ? -s1[k] : s1[k]) * std::sqrt(std::max(0.f, .5f - .5f * e));
            s2[k] = a < 0 && (b < 0) != (hi[k] < 0) ? -s2[k] : s2[k]; hr[k] = a; hi[k] = b;
            qr[k] = s2[k] * std::sqrt(std::max(0.f, .5f + .5f * a)); qi[k] = (b < 0 ? -s2[k] : s2[k]) * std::sqrt(std::max(0.f, .5f - .5f * a));
        }
        if (c == 0) groups();
        for (int k = 0; k < K; k++) {                     // otočení skupiny: e·au + konj(h)·a1 + konj(e)·q·a2
            tr[k] = au * er[k] + a1 * hr[k] + a2 * (er[k] * qr[k] + ei[k] * qi[k]); ti[k] = au * ei[k] - a1 * hi[k] + a2 * (er[k] * qi[k] - ei[k] * qr[k]);
        }
        float o = 0, t = (c + 1) / (float) H; if (++c == H) c = 0;
        for (int k = 0; k < K; k++) { int a = was[k], b = now[k]; o += yr[k] * (tr[a] + t * (tr[b] - tr[a])) - yi[k] * (ti[a] + t * (ti[b] - ti[a])); }
        return o;
    }
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st);
        for (int i = 0; i < n; i++) {
            float x = L[i], y = dn[2].run(dn[1].run(dn[0].run(x))), z = 0; if (++ph == D) { ph = 0; z = bands(y) * D; }
            L[i] = p[3] * x + up[2].run(up[1].run(up[0].run(z)));
        }
        fromMono(L, R, n, st);
    }
};
// Posun výšky: čtecí hlava mění rychlost a při skoku hledá nejpodobnější místo (SOLA), takže neskáče fáze
struct Shifter {
    static constexpr int N = 8192, X = 288; float b[N] = {0}; int w = 0, xf = 0; float d = 700, d2 = 0;
    inline float rd(float dl) const { int i = (int) dl; float f = dl - i; float y0 = b[(w - i) & (N - 1)], y1 = b[(w - i - 1) & (N - 1)]; return y0 + f * (y1 - y0); }
    void jump(float ratio) {
        float lo = 24 + X * std::max(0.f, ratio - 1); bool up = d <= lo; float base = d; int best = 480; float bs = -1e9f;
        for (int pass = 0, s0 = 240, s1 = 1440, stp = 6; pass < 2; pass++) {
            for (int j = s0; j <= s1; j += stp) {
                float c = up ? base + j : base - j; if (c < lo) break; float s = 0, e = 1e-9f; int ci = (int) c, bi = (int) base;
                for (int k = 0; k < 480; k += pass ? 3 : 8) { float q = b[(w - ci - k) & (N - 1)]; s += q * b[(w - bi - k) & (N - 1)]; e += q * q; }
                s = s > 0 ? s * s / e : -s * s / e; if (s > bs) { bs = s; best = j; }
            }
            s0 = std::max(200, best - 6); s1 = best + 6; stp = 1;
        }
        d2 = d; d = up ? base + best : base - best; xf = X;
    }
    inline float run(float x, float ratio) {
        w = (w + 1) & (N - 1); b[w] = x; float s = 1 - ratio; d += s; float lo = 24 + X * std::max(0.f, ratio - 1);
        if (xf == 0 && (d < lo || d > 1900)) jump(ratio);
        float y = rd(std::max(1.f, d)); if (xf > 0) { d2 += s; float t = xf / (float) X; y = y * (1 - t) + rd(std::max(1.f, d2)) * t; xf--; }
        return y;
    }
};
struct Pitch : Fx {                                       // rozsah v půltónech, poloha pedálu, podíl, rozladění v centech
    Shifter s; float r = 1;
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st); float t = std::pow(2.f, (p[0] * p[1] + p[3] / 100) / 12);
        for (int i = 0; i < n; i++) { r += (t - r) * .002f; float y = std::fabs(r - 1) < .0002f ? L[i] : s.run(L[i], r); L[i] = L[i] * (1 - p[2]) + y * p[2]; }
        fromMono(L, R, n, st);
    }
};
struct Harmony : Fx {                                     // tónina 0–11 (C=0), stupnice, interval, podíl, rozprostření
    Shifter s1, s2; float b[1024] = {0}, ac = 0, r1 = 1, r2 = 1, t1 = 1, t2 = 1; int w = 0, c = 0, note = -1, cand = -1, cnt = 0;
    void track() {
        float x[512]; for (int i = 0; i < 512; i++) x[i] = b[(w + 512 + i) & 1023]; float e = 0; for (float v : x) e += v * v; if (e < 2e-4f) return;
        float nd[201]; int W = 300; for (int t = 0; t <= 200; t++) { float a = 0, m = 1e-9f; for (int i = 0; i < W; i++) { a += x[i] * x[i + t]; m += x[i] * x[i] + x[i + t] * x[i + t]; } nd[t] = 2 * a / m; }
        int t = 1; while (t < 200 && nd[t] > 0) t++; int s = std::max(t, 8); float best = 0; for (t = s; t < 200; t++) best = std::max(best, nd[t]); if (best < .75f) return;
        for (t = s; t < 200; t++) if (nd[t] > .88f * best && nd[t] >= nd[t - 1] && nd[t] >= nd[t + 1]) {
            float q = nd[t - 1] - 2 * nd[t] + nd[t + 1], o = q != 0 ? .5f * (nd[t - 1] - nd[t + 1]) / q : 0; int m = (int) std::lround(69 + 12 * std::log2(12000.f / (t + o) / 440));
            if (m == cand) { if (++cnt >= 2 && m != note) { note = m; retune(); } } else { cand = m; cnt = 0; } return;
        }
    }
    int step(int deg) const {                             // o kolik půltónů je v tónině vzdálený stupeň
        static const int S[4][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 5, 7, 9, 10}}; const int *q = S[((int) p[1]) & 3];
        int k = ((note - (int) p[0]) % 12 + 12) % 12, i = 0; for (int j = 0; j < 7; j++) if (q[j] <= k) i = j; int off = k - q[i], j = i + deg, o = (int) std::floor(j / 7.f); return q[j - 7 * o] + 12 * o + off - k;
    }
    void retune() { static const int I[8][2] = {{2, 99}, {4, 99}, {5, 99}, {-3, 99}, {7, 99}, {-7, 99}, {2, 4}, {-5, 2}}; const int *q = I[((int) p[2]) & 7]; if (note < 0) return; t1 = std::pow(2.f, step(q[0]) / 12.f); t2 = q[1] == 99 ? 0 : std::pow(2.f, step(q[1]) / 12.f); }
    void upd() override { retune(); }
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st);
        for (int i = 0; i < n; i++) {
            float x = L[i]; ac += x * .25f; if ((++c & 3) == 0) { b[w] = ac; w = (w + 1) & 1023; ac = 0; if ((c & 1023) == 0) track(); }
            r1 += (t1 - r1) * .003f; float a = s1.run(x, r1), h = a; if (t2 > 0) { r2 += (t2 - r2) * .003f; h = s2.run(x, r2); }
            float g = p[3], sp = p[4] * .5f; if (t2 > 0) { L[i] = x + g * (a * (.5f + sp) + h * (.5f - sp)); R[i] = x + g * (a * (.5f - sp) + h * (.5f + sp)); } else { L[i] = x * (1 + sp * .4f) + g * a * (1 - 2 * sp * .9f); R[i] = x * (1 - 2 * sp * .9f) + g * a * (1 + sp * .4f); }
        }
        st = true;
    }
};
struct Delay : Fx {                                       // čas ms, opakování, podíl, režim, tón, rozkolísání, ducking
    DelayLine a, b; OnePole t1, t2, h1, h2; Lfo l; float tm = 0, env = 0; int rv = 0; Delay() { a.init(1 << 17); b.init(1 << 17); }
    bool tails() const override { return true; }
    void upd() override { int m = (int) p[3]; float f = 900 * std::pow(14.f, p[4]) * (m == 2 ? .32f : m == 1 ? .62f : 1); t1.set(f, SR); t2.set(f, SR); h1.set(m == 2 ? 150 : 90, SR); h2.set(m == 2 ? 150 : 90, SR); }
    void run(float *L, float *R, int n, bool &st) override {
        int m = (int) p[3]; float tg = clampf(p[0], 20, 1350) * SR / 1000; if (tm < 1) tm = tg; float fb = clampf(p[1], 0, 1) * (p[1] > .8f ? 1.32f - .4f * p[1] : 1) * (on ? 1.f : .6f), sl = m == 0 ? .0006f : .00015f, wet = 1.5f * p[2] / (1 + .5f * p[2]), wow = (m == 1 ? 60 : m == 2 ? 34 : 9) * p[5];
        for (int i = 0; i < n; i++) {
            float g = ramp(), xl = L[i] * g, xr = R[i] * g, x = .5f * (xl + xr); tm += (tg - tm) * sl; double ph = l.step(m == 1 ? .7f : .45f); float t = tm + wow * (1 + fsin(ph) + .3f * fsin(ph * 5)), ol, orr;
            env += (std::fabs(x) - env) * (std::fabs(x) > env ? .01f : .0001f); float mix = wet * (1 - p[6] * clampf(env * 9, 0, 1) * .85f);
            if (m == 3) { ol = a.at(t); orr = b.at(t); float q = t1.lp(orr); a.push(softclip(x + fb * h1.hp(q))); b.push(ol); }
            else if (m == 4) { ol = t1.lp(a.at(t)); orr = t2.lp(a.at(std::min(2 * t, 131000.f))) * .9f; a.push(x + fb * .5f * orr); b.push(0); }
            else if (m == 5) { int T = std::max(960, (int) tm); if (++rv >= T) rv = 0; auto rd = [&](int k) { float e = std::min(1.f, std::min(k, T - k) / 480.f); return a.at(1.f + 2 * k) * e; }; ol = orr = t1.lp(rd(rv)); a.push(x + fb * .7f * ol); b.push(0); }
            else { ol = t1.lp(a.at(t)); orr = t2.lp(b.at(t)); float sat = m == 0 ? 1.f : m == 1 ? 2.2f : 3.f; a.push(m == 0 ? xl + fb * h1.hp(ol) : softclip((xl + fb * h1.hp(ol)) * sat) / sat); b.push(m == 0 ? xr + fb * h2.hp(orr) : softclip((xr + fb * h2.hp(orr)) * sat) / sat); }
            L[i] += mix * ol; R[i] += mix * orr;
        }
        if (m >= 3 && m != 5 && p[2] > .001f) st = true;
    }
};
struct Reverb : Fx {                                      // druh, délka, tón, podíl, předzpoždění ms, zmrazení
    static constexpr int K = 8; DelayLine d[K], pre, dif[4]; float z[K] = {0}, g[K] = {0}, len[K] = {0}, sp[2][24] = {{0}}, y1 = 0; Lfo l; Biquad hp; Shifter oct; OnePole sL, sR, sh; float shim = 0, ie = 0, se = 0, ir = .9999f;
    Reverb() { for (auto &x : d) x.init(8192); pre.init(16384); for (auto &x : dif) x.init(1024); hp.hp(130, .7, SR); sL.set(4200, SR); sR.set(4200, SR); sh.set(4500, SR); }
    bool tails() const override { return true; }
    void upd() override {
        static const float B[K] = {1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797}; int m = (int) p[0]; float sc = m == 0 ? .42f : m == 2 ? .72f : m == 3 ? .8f : 1.35f, rt = m == 0 ? .15f + 1.1f * p[1] : m == 1 ? .8f + 5 * p[1] : m == 2 ? .5f + 3.5f * p[1] : m == 3 ? .6f + 2.4f * p[1] : 1.5f + 8 * p[1];
        for (int i = 0; i < K; i++) { len[i] = B[i] * sc; if (!i) ir = std::pow(10.f, -3 / (SR * rt)); g[i] = p[5] > .5f ? 1.f : std::pow(10.f, -3 * len[i] / (SR * rt)); }
    }
    void run(float *L, float *R, int n, bool &st) override {
        int m = (int) p[0]; const bool live = on; bool hold = p[5] > .5f && live; const float cut = live ? 1.f : .8f; float damp = hold ? 1 : .18f + .8f * p[2], mix = 1.9f * p[3] / (1 + 1.4f * p[3]);     // dozvuk je znát už od nízkých poloh
        if (mix < .003f && !hold) { for (int i = 0; i < n; i++) ramp(); return; }
        for (int i = 0; i < n; i++) {
            float a = ramp(); float x = hp.run(.5f * (L[i] + R[i]) * a) * (hold ? 0 : 1); pre.push(x); const float x0 = x; x = pre.at(1 + p[4] * 48);
            if (m == 3) for (int c = 0; c < 2; c++) { float v = c ? sR.lp(x) : x; for (int k = 0; k < 24; k++) { float o = -.62f * v + sp[c][k]; sp[c][k] = v + .62f * o; v = o; } x = v; }
            else { static const int D[4] = {142, 107, 379, 277}; for (int k = 0; k < (m == 0 ? 2 : 4); k++) { float o = dif[k].at((float) D[k]), v = x + .62f * o; dif[k].push(v); x = o - .62f * v; } }
            if (m == 4) x += shim;
            float s = 0, o[K]; double ph = l.step(.6f); float md = m == 3 ? 0 : 7.f;
            for (int k = 0; k < K; k++) { float v = d[k].at(len[k] + (k < 3 ? md * (1 + fsin(ph + k * .33)) : 0)); z[k] += (v - z[k]) * damp; o[k] = z[k] * g[k] * cut; s += o[k]; }
            s *= 2.f / K; for (int k = 0; k < K; k++) d[k].push(o[k] - s + (k & 1 ? -x : x) * .5f);
            float l1 = o[0] + o[2] - o[4] + o[6], r1 = o[1] - o[3] + o[5] + o[7];
            if (m == 4) {                                 // oktáva se vrací do dozvuku; nesmí být silnější než doznívající hra, jinak by se smyčka rozhoukala sama
                ie = std::max(std::fabs(x0), ie * ir); shim = sh.lp(oct.run((l1 + r1) * .5f, 2.f)) * (hold ? 0 : .32f); se = std::max(std::fabs(shim), se * .9998f); if (se > ie) shim *= ie / se;
            }
            L[i] += mix * l1 * .8f; R[i] += mix * r1 * .8f;
        }
        st = true;
    }
};
struct Volume : Fx {                                      // hlasitost, pozvolný náběh, minimum
    float g = 0, env = 0, sw = 0; bool gate = false;
    void run(float *L, float *R, int n, bool &st) override {
        for (int i = 0; i < n; i++) {
            float a = std::fabs(L[i]); env += (a - env) * (a > env ? .02f : .0004f); if (p[1] > .01f) { if (!gate && env > .02f) { gate = true; sw = 0; } if (gate && env < .008f) gate = false; sw += gate ? (1 - sw) / (SR * (.05f + 1.2f * p[1]) * .3f) : -sw * .002f; } else sw = 1;
            float t = (p[2] + (1 - p[2]) * p[0] * p[0]) * sw; g += (t - g) * .004f; L[i] *= g; R[i] *= g;
        }
    }
};
struct Doubler : Fx {                                     // zpoždění, šířka: dvě jakoby různé kytary
    DelayLine d; Lfo l; Shifter s; Doubler() { d.init(4096); }
    void run(float *L, float *R, int n, bool &st) override {
        for (int i = 0; i < n; i++) { float x = .5f * (L[i] + R[i]); d.push(s.run(x, 1 + .004f * fsin(l.step(.23f)) + .0012f)); float y = d.at(1 + (6 + 24 * p[0]) * 48), w = p[1]; L[i] = x * (.5f + .5f * w) + y * (.5f - .5f * w) * .8f; R[i] = x * (.5f - .5f * w) + y * (.5f + .5f * w); }
        st = true;
    }
};
struct LoFi : Fx {                                        // bity, vzorkování, podíl
    float h = 0, c = 0; OnePole f;
    void run(float *L, float *R, int n, bool &st) override { toMono(L, R, n, st); float q = std::pow(2.f, 3 + 9 * p[0]), s = .02f + .98f * p[1] * p[1]; f.set(1500 + 14000 * p[1], SR); for (int i = 0; i < n; i++) { c += s; if (c >= 1) { c -= 1; h = std::round(L[i] * q) / q; } L[i] = L[i] * (1 - p[2]) + f.lp(h) * p[2]; } fromMono(L, R, n, st); }
};
struct Acoustic : Fx {                                    // tělo, lesk, hlasitost
    Biquad a, b, c, e, f; DelayLine d; float lv = 1; Acoustic() { d.init(1024); }
    void upd() override { a.hp(70, .7, SR); b.peak(190, 1.2, 9 * p[0], SR); c.peak(850, .7, -10, SR); e.peak(4200, .9, 9 * p[1], SR); f.highshelf(7000, 10 * p[1], SR); lv = db(p[2]); }
    void run(float *L, float *R, int n, bool &st) override { toMono(L, R, n, st); for (int i = 0; i < n; i++) { float x = f.run(e.run(c.run(b.run(a.run(L[i]))))); d.push(x); L[i] = lv * (x + p[0] * (.28f * d.at(211) - .22f * d.at(347) + .16f * d.at(523))); } fromMono(L, R, n, st); }
};
}
#include "rsp.h"
namespace gtr {
#include "nastroj.h"
inline std::shared_ptr<Fx> makeFx(const std::string &t) {
#define T(n, C) if (t == n) return std::make_shared<C>();
    T("gate", Gate) T("comp", Comp) T("wah", Wah) T("drv", Drive) T("cap", Capture) T("amp", Amp) T("dual", Amp) T("cab", Cab) T("eq", Eq) T("cho", Chorus) T("pha", Phaser) T("fla", Flanger) T("trm", Trem) T("vib", Vibe)
    T("rot", Rotary) T("rng", Ring) T("oct", Octaver) T("pit", Pitch) T("har", Harmony) T("dly", Delay) T("rev", Reverb) T("vol", Volume) T("dbl", Doubler) T("lof", LoFi) T("aco", Acoustic) T("rsp", RedSpecial) T("ins", Nastroj)
#undef T
    return nullptr;
}
}
