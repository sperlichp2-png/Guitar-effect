#pragma once
// Rychlý výpočet neuronových aparátů: nejběžnější stavba (WaveNet A1, jádro 3, tanh) a jednovrstvé LSTM.
// Výsledek je stejný jako z NeuralAmpModelerCore, jen se počítá po čtyřech vzorcích a váhy leží v paměti za sebou.
#include <vector>
#include <memory>
#include <cmath>
#include <cstring>
#include <cstdlib>
#if defined(__aarch64__)
#include <arm_neon.h>
#define ROZBAL _Pragma("clang loop unroll(full)")
#define NEROZBAL _Pragma("clang loop unroll(disable) vectorize(disable)")
#endif
namespace gtr {
constexpr int WB = 64;                                   // největší blok
typedef float v4 __attribute__((vector_size(16)));
typedef int i4 __attribute__((vector_size(16)));
inline v4 spl(float x) { return v4{x, x, x, x}; }
inline v4 ld(const float *p) { v4 v; memcpy(&v, p, 16); return v; }
inline void sto(float *p, v4 v) { memcpy(p, &v, 16); }
inline v4 vabs(v4 x) { return (v4) ((i4) x & 0x7fffffff); }
#if defined(__aarch64__)
inline v4 vdiv(v4 a, v4 b) { float32x4_t r = vrecpeq_f32(b); r = vmulq_f32(r, vrecpsq_f32(b, r)); r = vmulq_f32(r, vrecpsq_f32(b, r)); return vmulq_f32(a, r); }
// s[F][V] += matice (N sloupců po V vektorech) * vstupy x[f][0..N); čtyři vstupy v jednom registru, násobí se po pruzích
template<int F, int V, int N> inline __attribute__((always_inline)) void mac(float32x4_t (&s)[F][V], const float *__restrict w, const float *__restrict x, int sx) {
    NEROZBAL for (int i = 0; i < N; i += 4) {
        float32x4_t q[F]; ROZBAL for (int f = 0; f < F; f++) q[f] = vld1q_f32(x + f * sx + i);
#define PRUH(l) { float32x4_t c[V]; ROZBAL for (int v = 0; v < V; v++) c[v] = vld1q_f32(w + 4 * v); w += 4 * V; ROZBAL for (int f = 0; f < F; f++) ROZBAL for (int v = 0; v < V; v++) s[f][v] = vfmaq_laneq_f32(s[f][v], c[v], q[f], l); }
        PRUH(0) PRUH(1) PRUH(2) PRUH(3)
#undef PRUH
    }
}
#else
inline v4 vdiv(v4 a, v4 b) { return a / b; }
#endif
inline v4 vtanh(v4 x) { const v4 a = vabs(x), q = x * x; return vdiv(x * (2.45550750702956f + 2.45550750702956f * a + (0.893229853513558f + 0.821226666969744f * a) * q), 2.44506634652299f + (2.44506634652299f + q) * vabs(x + 0.814642734961073f * x * a)); }
#ifdef _WIN32
inline void *mem64(size_t n) { return _aligned_malloc(n, 64); }
inline void free64(void *p) { _aligned_free(p); }
#else
inline void *mem64(size_t n) { return aligned_alloc(64, n); }
inline void free64(void *p) { free(p); }
#endif
template<class T> struct Al { T *p = nullptr; explicit Al(size_t n) { p = (T *) mem64((n * sizeof(T) + 63) / 64 * 64); memset(p, 0, (n * sizeof(T) + 63) / 64 * 64); } ~Al() { free64(p); } Al(const Al &) = delete; T *operator+(size_t i) const { return p + i; } };

struct WArrBase { virtual ~WArrBase() = default; virtual void run(const float *in, const float *cond, const float *headIn, float *out, float *headOut, int n) = 0; };
// C = počet kanálů zaokrouhlený na čtyři, přebytek má nulové váhy
template<int C> struct WArr : WArrBase {
    static constexpr int V = C / 4, FR = V < 6 ? 4 : 2;   // kolik vzorků naráz, aby se mezisoučty vešly do registrů
    struct Lay { int d, P, w = 0; Al<float> k, u, h; float b[C] __attribute__((aligned(16))), m[C] __attribute__((aligned(16))), ub[C] __attribute__((aligned(16))); Lay(int d_) : d(d_), P(2 * d_ + WB), k(3 * C * C), u(C * C), h((size_t) (P + WB) * C) { memset(b, 0, sizeof b); memset(m, 0, sizeof m); memset(ub, 0, sizeof ub); } };
    int I, O; std::vector<std::unique_ptr<Lay>> L; Al<float> re, hr; std::vector<float> hb; Al<float> a, hd;
    // váhy v pořadí NeuralAmpModelerCore
    WArr(const float *&q, int in, int ch, int head, bool bias, const std::vector<int> &dil) : I(in), O(head), re((size_t) in * C), hr((size_t) C * head), hb(head, 0.f), a((size_t) WB * C), hd((size_t) WB * C) {
        for (int o = 0; o < ch; o++) for (int i = 0; i < in; i++) re.p[i * C + o] = *q++;
        for (int d : dil) {
            auto l = std::make_unique<Lay>(d); for (int o = 0; o < ch; o++) for (int i = 0; i < ch; i++) for (int k = 0; k < 3; k++) l->k.p[(k * C + i) * C + o] = *q++;
            for (int o = 0; o < ch; o++) l->b[o] = *q++; for (int o = 0; o < ch; o++) l->m[o] = *q++;
            for (int o = 0; o < ch; o++) for (int i = 0; i < ch; i++) l->u.p[i * C + o] = *q++; for (int o = 0; o < ch; o++) l->ub[o] = *q++; L.push_back(std::move(l));
        }
        for (int o = 0; o < head; o++) for (int i = 0; i < ch; i++) hr.p[i * head + o] = *q++; if (bias) for (float &x : hb) x = *q++;
    }
    template<int F> static inline __attribute__((always_inline)) void step(const Lay &l, const float *x0, const float *x1, float *__restrict x, const float *cond, float *__restrict head) {
#if defined(__aarch64__)
        float32x4_t s[F][V]; float t[F * C] __attribute__((aligned(16)));
        ROZBAL for (int v = 0; v < V; v++) { const float32x4_t b = vld1q_f32(l.b + 4 * v), m = vld1q_f32(l.m + 4 * v); ROZBAL for (int f = 0; f < F; f++) s[f][v] = vfmaq_n_f32(b, m, cond[f]); }
        mac<F, V, C>(s, l.k.p, x0, C); mac<F, V, C>(s, l.k.p + C * C, x1, C); mac<F, V, C>(s, l.k.p + 2 * C * C, x, C);
        ROZBAL for (int f = 0; f < F; f++) ROZBAL for (int v = 0; v < V; v++) vst1q_f32(t + f * C + 4 * v, s[f][v]);
        ROZBAL for (int i = 0; i < F * C; i += 4) { const v4 z = vtanh(ld(t + i)); sto(t + i, z); sto(head + i, ld(head + i) + z); }
        ROZBAL for (int f = 0; f < F; f++) ROZBAL for (int v = 0; v < V; v++) s[f][v] = vaddq_f32(vld1q_f32(x + f * C + 4 * v), vld1q_f32(l.ub + 4 * v));
        mac<F, V, C>(s, l.u.p, t, C); ROZBAL for (int f = 0; f < F; f++) ROZBAL for (int v = 0; v < V; v++) vst1q_f32(x + f * C + 4 * v, s[f][v]);
    }
#else
        v4 s[F][V], z[F][V];
        for (int f = 0; f < F; f++) for (int v = 0; v < V; v++) s[f][v] = ld(l.b + 4 * v) + spl(cond[f]) * ld(l.m + 4 * v);
        const float *src[3] = {x0, x1, x};
        for (int k = 0; k < 3; k++) { const float *w = l.k.p + k * C * C, *y = src[k]; for (int i = 0; i < C; i++) { v4 c[V]; for (int v = 0; v < V; v++) c[v] = ld(w + i * C + 4 * v); for (int f = 0; f < F; f++) { const v4 e = spl(y[f * C + i]); for (int v = 0; v < V; v++) s[f][v] += e * c[v]; } } }
        float t[F * C] __attribute__((aligned(16)));
        for (int f = 0; f < F; f++) for (int v = 0; v < V; v++) { z[f][v] = vtanh(s[f][v]); sto(t + f * C + 4 * v, z[f][v]); sto(head + f * C + 4 * v, ld(head + f * C + 4 * v) + z[f][v]); s[f][v] = ld(x + f * C + 4 * v) + ld(l.ub + 4 * v); }
        for (int i = 0; i < C; i++) { v4 c[V]; for (int v = 0; v < V; v++) c[v] = ld(l.u.p + i * C + 4 * v); for (int f = 0; f < F; f++) { const v4 e = spl(t[f * C + i]); for (int v = 0; v < V; v++) s[f][v] += e * c[v]; } }
        for (int f = 0; f < F; f++) for (int v = 0; v < V; v++) sto(x + f * C + 4 * v, s[f][v]);
    }
#endif
    void run(const float *in, const float *cond, const float *headIn, float *out, float *headOut, int n) override {
        float *x = a.p, *h = hd.p; memcpy(h, headIn, sizeof(float) * n * C);
        for (int t = 0; t < n; t++) { v4 s[V]; for (int v = 0; v < V; v++) s[v] = spl(0); for (int i = 0; i < I; i++) { const v4 e = spl(in[t * I + i]); for (int v = 0; v < V; v++) s[v] += e * ld(re.p + i * C + 4 * v); } for (int v = 0; v < V; v++) sto(x + t * C + 4 * v, s[v]); }
        for (auto &lp : L) {
            Lay &l = *lp; float *H = l.h.p; const int P = l.P, w = l.w; memcpy(H + (size_t) w * C, x, sizeof(float) * n * C);
            if (w + n > P) memcpy(H, H + (size_t) P * C, sizeof(float) * (w + n - P) * C); if (w < WB) memcpy(H + (size_t) (P + w) * C, H + (size_t) w * C, sizeof(float) * std::min(n, WB - w) * C);
            int r0 = w - 2 * l.d, r1 = w - l.d; if (r0 < 0) r0 += P; if (r1 < 0) r1 += P; const float *x0 = H + (size_t) r0 * C, *x1 = H + (size_t) r1 * C; int t = 0;
            for (; t + FR <= n; t += FR) step<FR>(l, x0 + t * C, x1 + t * C, x + t * C, cond + t, h + t * C); for (; t < n; t++) step<1>(l, x0 + t * C, x1 + t * C, x + t * C, cond + t, h + t * C);
            l.w = (w + n) % P;
        }
        memcpy(out, x, sizeof(float) * n * C);
        for (int t = 0; t < n; t++) { float *__restrict q = headOut + t * O; const float *__restrict y = h + t * C; for (int o = 0; o < O; o++) q[o] = hb[o]; for (int i = 0; i < C; i++) { const float *__restrict w = hr.p + i * O; const float e = y[i]; for (int o = 0; o < O; o++) q[o] += e * w[o]; } }
    }
};
struct Wave {
    std::unique_ptr<WArrBase> a, b; float sc = 1; int c1 = 0, c2 = 0, h1 = 0; Al<float> o1, o2, hz, hh, h2; Wave() : o1(WB * 32), o2(WB * 32), hz(WB * 32), hh(WB * 32), h2(WB * 32) {}
    static int up(int c) { return (c + 3) / 4 * 4; }
    static WArrBase *mk(const float *&q, int in, int pad, int ch, int head, bool bias, const std::vector<int> &d) {
        (void) pad; switch (up(ch)) { case 4: return new WArr<4>(q, in, ch, head, bias, d); case 8: return new WArr<8>(q, in, ch, head, bias, d); case 12: return new WArr<12>(q, in, ch, head, bias, d); case 16: return new WArr<16>(q, in, ch, head, bias, d); case 20: return new WArr<20>(q, in, ch, head, bias, d); case 24: return new WArr<24>(q, in, ch, head, bias, d); } return nullptr;
    }
    // Vrátí null, když je síť jiné stavby; pak ji počítá obecné jádro
    template<class J> static std::unique_ptr<Wave> make(const J &c, const std::vector<float> &w) {
        if (c.contains("head") && !c["head"].is_null()) return nullptr; if (!c.contains("layers") || c["layers"].size() != 2) return nullptr; if (c.value("in_channels", 1) != 1 || c.contains("condition_dsp")) return nullptr;
        size_t need = 1; for (int i = 0; i < 2; i++) { const auto &l = c["layers"][i]; for (auto it = l.begin(); it != l.end(); ++it) { static const char *ok[] = {"input_size", "condition_size", "head_size", "channels", "kernel_size", "dilations", "activation", "gated", "head_bias"}; bool f = false; for (auto *k : ok) f = f || it.key() == k; if (!f) return nullptr; }
            if (l.value("kernel_size", 0) != 3 || l.value("condition_size", 0) != 1 || !l["activation"].is_string() || l["activation"] != "Tanh" || l.value("gated", false)) return nullptr; int C = l["channels"], I = l["input_size"], H = l["head_size"], n = (int) l["dilations"].size(); if (C < 1 || C > 24 || H > 24) return nullptr; for (int d : l["dilations"]) if (d < 1 || d > 8192) return nullptr; need += (size_t) I * C + (size_t) n * (3 * C * C + C + C + C * C + C) + (size_t) C * H + (l.value("head_bias", false) ? H : 0); }
        const auto &l = c["layers"][0], &k = c["layers"][1]; if (l["input_size"] != 1 || k["input_size"] != l["channels"] || l["head_size"] != k["channels"] || k["head_size"] != 1 || w.size() != need) return nullptr;
        auto n = std::make_unique<Wave>(); const float *q = w.data(); n->c1 = l["channels"]; n->c2 = k["channels"]; n->h1 = l["head_size"];
        n->a.reset(mk(q, 1, 0, n->c1, n->h1, l.value("head_bias", false), l["dilations"].template get<std::vector<int>>())); n->b.reset(mk(q, n->c1, 0, n->c2, 1, k.value("head_bias", false), k["dilations"].template get<std::vector<int>>())); n->sc = *q;
        int rf = 1; for (int i = 0; i < 2; i++) for (int d : c["layers"][i]["dilations"]) rf += 2 * d; float z[WB] = {0}, o[WB]; for (int i = 0; i < rf + WB; i += WB) n->run(z, o, WB); return n;
    }
    void run(const float *in, float *out, int n) {
        a->run(in, in, hz.p, o1.p, hh.p, n); const int p1 = up(c1), p2 = up(c2); float *x = o1.p, *h = hh.p;
        if (p1 != c1) for (int t = 0; t < n; t++) for (int i = 0; i < c1; i++) x[t * c1 + i] = x[t * p1 + i];
        if (p2 != h1) for (int t = n - 1; t >= 0; t--) { for (int i = h1 - 1; i >= 0; i--) h[t * p2 + i] = h[t * h1 + i]; for (int i = h1; i < p2; i++) h[t * p2 + i] = 0; }
        b->run(x, in, h, o2.p, h2.p, n); for (int t = 0; t < n; t++) out[t] = sc * h2.p[t];
    }
};
inline float ptanh(float x) {
    x = x < -4.97f ? -4.97f : (x > 4.97f ? 4.97f : x); float q = x * x;
    return x * (135135.f + q * (17325.f + q * (378.f + q))) / (135135.f + q * (62370.f + q * (3150.f + 28.f * q)));
}
struct Lstm {                                             // váhy po sloupcích širokých 32 čísel, mezisoučty zůstávají v registrech
    static constexpr int BW = 32; int H, F, N; Al<float> w, b, g; std::vector<float> lw, h, c; float lb = 0;
    Lstm(const std::vector<float> &s, int H_) : H(H_), F(4 * H_), N((4 * H_ + BW - 1) / BW), w((size_t) N * BW * (H_ + 1)), b((size_t) N * BW), g((size_t) N * BW), lw(H_), h(H_), c(H_) {
        const float *q = s.data(); for (int o = 0; o < F; o++) for (int i = 0; i <= H; i++) w.p[((size_t) (o / BW) * (H + 1) + i) * BW + o % BW] = *q++;
        for (int o = 0; o < F; o++) b.p[o] = *q++; for (float &v : h) v = *q++; for (float &v : c) v = *q++; for (float &v : lw) v = *q++; lb = *q;
        float z[WB] = {0}, o[WB]; for (int i = 0; i < 48000; i += WB) run(z, o, WB);
    }
    static size_t size(int H) { return (size_t) 4 * H * (H + 1) + 4 * H + 2 * H + H + 1; }
    void run(const float *in, float *out, int n) {
        float *__restrict G = g.p, *__restrict h_ = h.data(), *__restrict c_ = c.data();
        for (int t = 0; t < n; t++) {
#if defined(__aarch64__)
            NEROZBAL for (int k = 0; k < N; k++) {
                const float *W = w.p + (size_t) k * (H + 1) * BW; float32x4_t s[1][BW / 4]; ROZBAL for (int v = 0; v < BW / 4; v++) s[0][v] = vfmaq_n_f32(vld1q_f32(b.p + k * BW + 4 * v), vld1q_f32(W + 4 * v), in[t]); W += BW; int i = 0;
                for (; i + 4 <= H; i += 4, W += 4 * BW) mac<1, BW / 4, 4>(s, W, h_ + i, 0);
                for (; i < H; i++, W += BW) ROZBAL for (int v = 0; v < BW / 4; v++) s[0][v] = vfmaq_n_f32(s[0][v], vld1q_f32(W + 4 * v), h_[i]);
                ROZBAL for (int v = 0; v < BW / 4; v++) vst1q_f32(G + k * BW + 4 * v, s[0][v]);
            }
#else
            for (int k = 0; k < N; k++) {
                const float *W = w.p + (size_t) k * (H + 1) * BW; v4 s[BW / 4]; const v4 x = spl(in[t]); for (int v = 0; v < BW / 4; v++) s[v] = ld(b.p + k * BW + 4 * v) + x * ld(W + 4 * v);
                for (int i = 0; i < H; i++) { W += BW; const v4 e = spl(h_[i]); for (int v = 0; v < BW / 4; v++) s[v] += e * ld(W + 4 * v); }
                for (int v = 0; v < BW / 4; v++) sto(G + k * BW + 4 * v, s[v]);
            }
#endif
            for (int i = 0; i < H; i++) { c_[i] = (.5f + .5f * ptanh(.5f * G[H + i])) * c_[i] + (.5f + .5f * ptanh(.5f * G[i])) * ptanh(G[2 * H + i]); h_[i] = (.5f + .5f * ptanh(.5f * G[3 * H + i])) * ptanh(c_[i]); }
            float s = lb; for (int i = 0; i < H; i++) s += h_[i] * lw[i]; out[t] = s;
        }
    }
};
}
