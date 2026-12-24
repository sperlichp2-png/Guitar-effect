#pragma once
// Red Special: z běžné kytary udělá trojici snímačů zapojených do série, každý jde vypnout nebo obrátit fázi.
// Není to ekvalizér od oka. Snímač slyší strunu jako rozdíl vlny a jejího odrazu od kobylky, takže jeho poloha je hřebenový filtr
// a dva snímače v protifázi od sebe odečtou basy. Model: odezva Red Special dělená odezvou hráčova snímače, zvlášť pro tři skupiny strun.
// Polohy snímačů: 122, 76 a 29 mm od kobylky, menzura 24" (měření podle knihy o Red Special, wp.hermannseib.com). Indukčnost a kapacita jsou odhad.
#include <complex>
namespace gtr {
struct RedSpecial : Fx {                                  // hráčův snímač 0–3 | krk, střed, kobylka: 0 vypnutý 1 zapnutý 2 obrácený | hlasitost, tón
    static constexpr int N = 512, G = 4, M = 4096;
    struct Set { float h[G][N]; };
    std::atomic<Set *> next{nullptr}, dead{nullptr}; Set *cur = nullptr, *old = nullptr; int key = -1;
    std::vector<float> x = std::vector<float>(2 * N, 0.f); int pos = 0; float w[G] = {0, 0, 0, 1}, wt[G] = {0, 0, 0, 1}, xf = 0, lev = 1, g = 1; OnePole vl, tn;
    float b[1024] = {0}, ac = 0; int bw = 0, c = 0, un = 0;
    ~RedSpecial() override { delete next.exchange(nullptr); delete dead.exchange(nullptr); delete cur; delete old; }

    // --- návrh filtrů, volá ho vlákno s nastavením ---
    void prep() override {
        int s[4]; for (int i = 0; i < 4; i++) s[i] = (int) std::lround(tgt[i].load()); int k = s[0] + 8 * (s[1] + 4 * (s[2] + 4 * s[3])); if (k == key) return; key = k; delete dead.exchange(nullptr);
        auto *q = new Set(); static const int GR[G][2] = {{0, 2}, {2, 4}, {4, 5}, {0, 5}}; const float sw[3] = {s[1] == 2 ? -1.f : (float) s[1], s[2] == 2 ? -1.f : (float) s[2], s[3] == 2 ? -1.f : (float) s[3]};
        for (int j = 0; j < G; j++) design(sw, std::min(3, std::max(0, s[0])), GR[j][0], GR[j][1], q->h[j]);
        delete next.exchange(q);
    }
    static double red(const float *sw, int s, double f) {  // výkon signálu Red Special na jedné struně
        static const double D[3] = {122.1, 75.6, 28.6}, F0[6] = {82.41, 110, 146.83, 196, 246.94, 329.63}; const double om = 2 * PI * f, c = 609.6 * F0[s]; std::complex<double> h = 0; int n = 0;
        for (int k = 0; k < 3; k++) if (sw[k] != 0) { n++; double a = om * 7 / (2 * c); h += (double) sw[k] * std::exp(-.5 * a * a) * (1. - std::exp(std::complex<double>(0, -om * D[k] / c))); }
        return std::norm(h) * coil(f, 2.2 * n, 650e-12, 75e3);
    }
    static double own(int kind, int s, double f) {         // výkon hráčova snímače
        static const double Q[4][5] = {{45, 628.6, 9, 7.5, 200e3}, {41, 648, 0, 2.6, 110e3}, {155, 628.6, 9, 7, 200e3}, {162, 648, 0, 2.4, 110e3}}, F0[6] = {82.41, 110, 146.83, 196, 246.94, 329.63}; const double *q = Q[kind], om = 2 * PI * f, c = q[1] * F0[s];
        double a = om * 4 / (2 * c), h = std::exp(-.5 * a * a) * std::cos(om * q[2] / (2 * c)); return h * h * std::norm(1. - std::exp(std::complex<double>(0, -om * q[0] / c))) * coil(f, q[3], 600e-12, q[4]);
    }
    static double coil(double f, double L, double C, double R) { std::complex<double> s(0, 2 * PI * f); return 1 / std::norm(1. + s * L / R + s * s * L * C); }
    static void design(const float *sw, int kind, int a, int e, float *h) {
        std::vector<double> m(M / 2 + 1); const bool any = sw[0] != 0 || sw[1] != 0 || sw[2] != 0; if (!any) { std::fill(h, h + N, 0.f); h[0] = 1; return; }
        for (int i = 0; i <= M / 2; i++) { double f = std::max(40., i * (double) SR / M), r = 0, u = 0; for (int s = a; s <= e; s++) for (int k = -1; k < 2; k++) { double ff = f * std::pow(2., k * .1); r += red(sw, s, ff); u += own(kind, s, ff); } m[i] = 10 * std::log10((r + 1e-9) / (u + 1e-6)); }
        // stejná vztažná hlasitost pro všechny skupiny: poloha kobylka + střed, vážená tím, co kytara opravdu hraje
        static const float REF[3] = {0, 1, 1}; auto loud = [&](const float *q) { double z = 0, t = 0; for (double f = 120; f < 4200; f *= 1.122) { double p = 1 / (1 + (f / 900) * (f / 900)), r = 0, u = 0; for (int s = 0; s < 6; s++) { r += red(q, s, f); u += own(kind, s, f); } z += p * r / u; t += p; } return 10 * std::log10(z / t); };
        const double l0 = loud(REF), d = loud(sw) - l0;     // skutečné rozdíly hlasitosti mezi polohami jsou velké, půlka stačí
        std::vector<std::complex<double>> z(M); for (int i = 0; i <= M / 2; i++) { double f = i * (double) SR / M, v = m[i] - l0 - .5 * d, top = f < 4000 ? 9 : 9 - 14 * std::log2(f / 4000); v = std::min(top, std::max(-36., v)); z[i] = v / 20 * std::log(10.); if (i && i < M / 2) z[M - i] = z[i]; }
        fft(z, true); for (int i = 1; i < M / 2; i++) { z[i] *= 2; z[M - i] = 0; } fft(z, false); for (auto &v : z) v = std::exp(v); fft(z, true);
        for (int i = 0; i < N; i++) h[i] = (float) z[i].real() * (i < N - 96 ? 1.f : (N - i) / 96.f);
    }
    static void fft(std::vector<std::complex<double>> &a, bool inv) {
        const int n = (int) a.size(); for (int i = 1, j = 0; i < n; i++) { int t = n >> 1; for (; j & t; t >>= 1) j ^= t; j ^= t; if (i < j) std::swap(a[i], a[j]); }
        for (int l = 2; l <= n; l <<= 1) { std::vector<std::complex<double>> r(l / 2); for (int k = 0; k < l / 2; k++) r[k] = std::polar(1., (inv ? 2 : -2) * PI * k / l); for (int i = 0; i < n; i += l) for (int k = 0; k < l / 2; k++) { auto u = a[i + k], v = a[i + k + l / 2] * r[k]; a[i + k] = u + v; a[i + k + l / 2] = u - v; } }
        if (inv) for (auto &v : a) v /= n;
    }
    // --- zvukové vlákno ---
    void upd() override { lev = std::pow(p[4], 1.8f); vl.set(p[4] > .98f ? 20000.f : 3500 + 12000 * p[4] * p[4], SR); tn.set(450 * std::pow(44.f, p[5]), SR); }
    void track() {                                        // jeden tón: podle výšky skupina strun, akord: průměr všech
        float v[512]; for (int i = 0; i < 512; i++) v[i] = b[(bw + 512 + i) & 1023]; float e = 0; for (float q : v) e += q * q; if (e < 2e-5f) return;
        float nd[160], best = 0; for (int t = 0; t < 160; t++) { float a = 0, m = 1e-9f; for (int i = 0; i < 340; i++) { a += v[i] * v[i + t]; m += v[i] * v[i] + v[i + t] * v[i + t]; } nd[t] = 2 * a / m; }
        int t = 1; while (t < 159 && nd[t] > 0) t++; int s = std::max(t, 7); for (t = s; t < 159; t++) best = std::max(best, nd[t]);
        if (best < .86f) { if (++un > 2) { wt[0] = wt[1] = wt[2] = 0; wt[3] = 1; } return; }
        for (t = s; t < 159; t++) if (nd[t] > .9f * best && nd[t] >= nd[t - 1] && nd[t] >= nd[t + 1]) { un = 0; float o = std::log2(12000.f / t / 1.5f / 110.f) / std::log2(290.f / 110.f) * 2; o = clampf(o, 0, 2); wt[0] = std::max(0.f, 1 - o); wt[2] = std::max(0.f, o - 1); wt[1] = 1 - wt[0] - wt[2]; wt[3] = 0; return; }
    }
    inline float mix(const Set *q, const float *in) const { float s = 0; for (int j = 0; j < G; j++) if (w[j] > 1e-3f) { const float *h = q->h[j]; float a = 0; for (int k = 0; k < N; k++) a += h[k] * in[k]; s += w[j] * a; } return s; }
    void run(float *L, float *R, int n, bool &st) override {
        toMono(L, R, n, st); if (!old && !dead.load()) if (Set *q = next.exchange(nullptr)) { old = cur; cur = q; xf = old ? 1.f : 0.f; }
        for (int i = 0; i < n; i++) {
            float y = L[i]; ac += y * .25f; if ((++c & 3) == 0) { b[bw] = ac; bw = (bw + 1) & 1023; ac = 0; if ((c & 1023) == 0) track(); }
            pos = pos ? pos - 1 : N - 1; x[pos] = x[pos + N] = y; const float *in = x.data() + pos; for (int j = 0; j < G; j++) w[j] += (wt[j] - w[j]) * .0015f;
            if (cur) { y = mix(cur, in); if (old) { y += xf * (mix(old, in) - y); xf -= 1.f / 480; if (xf <= 0) { dead = old; old = nullptr; } } }
            g += (lev - g) * .005f; L[i] = tn.lp(vl.lp(y)) * g;
        }
        fromMono(L, R, n, st);
    }
};
}
