#pragma once
// Nástroje hrané kytarou. Banka úzkých pásem najde v signálu jednotlivé složky, z nich vybere základní tóny (i několik naráz)
// a každý tón zahraje vlastní hlas: vlnová tabulka nástroje, náběh, doznění, vibrato a dech. Dynamika a dotahování zůstávají od hráče.
// Vkládá se do fx.h, používá jeho Fx, Biquad a OnePole.
struct Ins {
    std::vector<std::pair<int, float>> h, h2;             // harmonické [pořadí, síla]; h2 je jasnější vrstva, která rychle doznívá
    float base = 1, att = .01f, rel = .08f, dyn = .5f, dec = 0, dec2 = .2f; int uni = 1; float det = 0, vib = 0, vhz = 5.5f, breath = 0, lp = 9000, open = 0; float fo[3][3] = {{0}}; float lev = 1;
};
inline std::vector<std::pair<int, float>> saw(int n, float slope, bool odd = false) { std::vector<std::pair<int, float>> v; for (int k = 1; k <= n; k += odd ? 2 : 1) v.push_back({k, std::pow((float) k, -slope)}); return v; }
inline const std::vector<Ins> &insts() {
    static const std::vector<Ins> T = [] {
        std::vector<Ins> t(18); auto F = [](Ins &i, std::initializer_list<std::array<float, 3>> l) { int k = 0; for (auto &a : l) { for (int j = 0; j < 3; j++) i.fo[k][j] = a[j]; k++; } };
        { auto &i = t[0]; i.h = {{1, .8f}, {2, 1}, {3, .7f}, {4, .45f}, {6, .25f}, {8, .22f}, {12, .1f}, {16, .1f}}; i.base = .5f; i.att = .006f; i.rel = .05f; i.dyn = .15f; i.h2 = {{6, .6f}}; i.dec2 = .22f; i.lp = 7000; }        // Hammondky
        { auto &i = t[1]; i.h = {{1, .5f}, {2, 1}, {3, .12f}, {4, .8f}, {6, .35f}, {8, .6f}, {12, .3f}, {16, .35f}, {24, .12f}, {32, .12f}}; i.base = .5f; i.att = .05f; i.rel = .3f; i.dyn = .08f; i.uni = 2; i.det = 3; i.breath = .004f; i.lp = 8000; }   // kostelní varhany
        { auto &i = t[2]; i.h = {{1, 1}, {2, .22f}, {3, .1f}, {4, .03f}}; i.h2 = {{7, .16f}, {14, .3f}, {15, .1f}}; i.dec = 1.6f; i.dec2 = .12f; i.att = .003f; i.rel = .18f; i.dyn = .8f; }                                    // elektrické piano
        { auto &i = t[3]; i.h = saw(18, 1.5f); i.h2 = saw(30, .75f); for (auto &p : i.h2) p.second *= .5f; i.dec = 1.3f; i.dec2 = .16f; i.att = .002f; i.rel = .16f; i.dyn = .75f; i.uni = 2; i.det = 1.6f; F(i, {{220, .8f, 2}, {2600, .9f, 3}}); }          // klavír
        { auto &i = t[4]; i.h = saw(28, .55f); i.h2 = saw(40, .2f); for (auto &p : i.h2) p.second *= .25f; i.dec = .8f; i.dec2 = .05f; i.att = .001f; i.rel = .09f; i.dyn = .3f; i.lp = 12000; F(i, {{300, .7f, -4}, {3800, .8f, 4}}); }                // cembalo
        { auto &i = t[5]; i.h = {{1, 1}}; i.h2 = {{4, .45f}, {10, .2f}}; i.dec = 1.8f; i.dec2 = .3f; i.att = .001f; i.rel = .7f; i.dyn = .8f; i.lp = 12000; }                                                                        // vibrafon
        { auto &i = t[6]; i.h = saw(32, 1.05f); i.att = .16f; i.rel = .35f; i.dyn = .4f; i.uni = 3; i.det = 9; i.vib = 5; i.lp = 5200; F(i, {{420, .8f, 3}, {1100, .8f, -3}, {3000, .9f, 3}}); }                                                       // smyčce
        { auto &i = t[7]; i.h = saw(36, .95f); i.att = .06f; i.rel = .14f; i.dyn = .45f; i.vib = 16; i.vhz = 5.9f; i.breath = .006f; i.lp = 7500; F(i, {{290, 2.5f, 6}, {1000, 1.6f, 4}, {2900, 1.2f, 7}}); }                                                 // housle
        { auto &i = t[8]; i.h = saw(36, 1.05f); i.att = .09f; i.rel = .2f; i.dyn = .45f; i.vib = 12; i.vhz = 5.2f; i.breath = .005f; i.lp = 4200; F(i, {{230, 2, 6}, {600, 1.6f, 4}, {1900, 1.2f, 3}}); }                                                     // violoncello
        { auto &i = t[9]; i.h = {{1, 1}, {2, .32f}, {3, .12f}, {4, .05f}, {5, .02f}}; i.att = .045f; i.rel = .1f; i.dyn = .4f; i.vib = 7; i.vhz = 5; i.breath = .035f; i.lp = 7000; }                                                                      // flétna
        { auto &i = t[10]; i.h = {{1, .6f}, {2, .85f}, {3, 1}, {4, .9f}, {5, .75f}, {6, .55f}, {7, .4f}, {8, .3f}, {9, .22f}, {10, .16f}, {12, .1f}, {14, .06f}}; i.att = .035f; i.rel = .08f; i.dyn = .6f; i.vib = 6; i.vhz = 5.3f; i.lp = 1500; i.open = 3.4f; F(i, {{1300, 1.2f, 4}}); }   // trubka
        { auto &i = t[11]; i.h = saw(24, .85f); i.att = .03f; i.rel = .09f; i.dyn = .55f; i.vib = 11; i.vhz = 5.4f; i.breath = .014f; i.lp = 1700; i.open = 2.4f; F(i, {{520, 1.8f, 6}, {1350, 1.8f, 5}, {2700, 1.5f, 3}}); }                              // saxofon
        { auto &i = t[12]; i.h = {{1, 1}, {2, .05f}, {3, .62f}, {4, .06f}, {5, .4f}, {6, .08f}, {7, .22f}, {8, .08f}, {9, .14f}, {11, .08f}, {13, .05f}}; i.att = .035f; i.rel = .09f; i.dyn = .45f; i.vib = 3; i.breath = .01f; i.lp = 4500; }            // klarinet
        { auto &i = t[13]; i.h = saw(28, 1.1f); i.att = .2f; i.rel = .4f; i.dyn = .35f; i.uni = 3; i.det = 11; i.vib = 9; i.vhz = 5; i.breath = .012f; i.lp = 4500; F(i, {{720, 3, 11}, {1150, 3.5f, 9}, {2700, 3, 7}}); }                                    // sbor
        { auto &i = t[14]; i.h = saw(24, .75f); i.att = .04f; i.rel = .07f; i.dyn = .35f; i.uni = 2; i.det = 13; i.lp = 6000; F(i, {{450, 1, 2}, {1800, 1, 3}}); }                                                                                              // akordeon
        { auto &i = t[15]; i.h = saw(48, 1); i.att = .008f; i.rel = .12f; i.dyn = .35f; i.uni = 2; i.det = 8; i.vib = 4; i.lp = 1300; i.open = 5; }                                                                                                             // syntezátor
        { auto &i = t[16]; i.h = saw(32, 1.1f); i.att = .5f; i.rel = 1.1f; i.dyn = .25f; i.uni = 3; i.det = 12; i.lp = 1700; i.open = .8f; }                                                                                                                // plocha
        { auto &i = t[17]; i.h = saw(32, 1.05f); i.h2 = saw(24, .8f); for (auto &p : i.h2) p.second *= .4f; i.dec2 = .14f; i.att = .004f; i.rel = .07f; i.dyn = .45f; i.lp = 520; i.open = 2.2f; }                                                              // basa ze syntezátoru
        const float L[18] = {0.83f, 0.72f, 1.82f, 2.57f, 1.53f, 1.60f, 1.12f, 1.00f, 0.75f, 1.17f, 1.53f, 1.24f, 1.33f, 0.95f, 1.01f, 1.14f, 1.76f, 1.57f}; for (int k = 0; k < 18; k++) t[k].lev = L[k];   // srovnaná hlasitost, měří test/nastroje.cpp
        return t; }();
    return T;
}
struct Tones { static constexpr int N = 1024, O = 9; std::vector<float> w[2][O]; float lev = 1; };                        // tabulky bez aliasingu, jedna na oktávu
struct Nastroj : Fx {                                     // nástroj, oktáva, náběh, doznění, barva, vibrato, hlasitost nástroje, čistá kytara, dynamika
    static constexpr int K = 108, D = 4, H = 16, V = 12; static constexpr float SD = SR / D;
    struct Voice { bool on = false, held = false, ok = false; int age = 0, miss = 0, seen = 0; float f = 0, ft = 0, a = 0, pk = 0, env = 0, e2 = 0, dk = 1, lp = 0, lp2 = 0, sl = 0, s = 0, last = 0, vph = 0; double ph[3] = {0, .33, .67}; float bz = 0; };
    float cr[K], ci[K], g[K], fc[K], or_[K], oi[K], xr[3][K] = {{0}}, xi[3][K] = {{0}}, yr[K] = {0}, yi[K] = {0}, pr[K] = {0}, pi_[K] = {0}, m[K] = {0}; Voice v[V]; int ph = 0, c = 0; uint32_t rnd = 1;
    Biquad dn[3], fo[2][3], hp; std::shared_ptr<Tones> tn, tq; std::atomic<int> want{-1}; int have = -1, qi = -1; std::mutex tm; float loud = 0; float lev = 0;
    struct Cand { float f, a, s; }; float hist[4] = {0};
    Nastroj() {
        double th = 0, w0 = 0; for (int k = 0; k < K; k++) {
            float f = 229 * (std::exp((1.7f + k * .2f) / 9.26f) - 1), bw = std::max(11.f, .22f * (24.7f + .108f * f)), r = std::exp(-2 * (float) PI * bw / SD), w = 2 * (float) PI * f / SD; fc[k] = f;
            cr[k] = r * std::cos(w); ci[k] = r * std::sin(w); g[k] = 1 - r; th += (w - w0) * 2 / (2 * PI * bw / SD); w0 = w; float q = .2f / 9.26f * (f + 229) / bw * 2.05f; or_[k] = q * (float) std::cos(th); oi[k] = -q * (float) std::sin(th);
        }
        const float q[3] = {.518f, .707f, 1.93f}; for (int i = 0; i < 3; i++) dn[i].lp(4600, q[i], SR); hp.hp(45, .7, SR);
    }
    static int kind(float x) { return std::max(0, std::min((int) insts().size() - 1, (int) (x + .5f))); }
    void prep() override {                                // tabulky počítá vlákno s nastavením, zvuk si je jen převezme
        const int k = kind(tgt[0].load()); if (want.load() == k) return; const Ins &I = insts()[k]; auto t = std::make_shared<Tones>(); double e = 0; for (auto &x : I.h) e += x.second * x.second; const float n = (float) (1 / std::sqrt(e));
        for (int l = 0; l < 2; l++) for (int o = 0; o < Tones::O; o++) { auto &w = t->w[l][o]; w.assign(Tones::N + 1, 0.f); const float top = 40.f * std::pow(2.f, (float) o + 1); for (auto &x : l ? I.h2 : I.h) if (x.first * top < 19000 && x.first < Tones::N / 3) for (int i = 0; i <= Tones::N; i++) w[i] += n * x.second * (float) std::sin(2 * PI * x.first * i / Tones::N + (l ? 0 : .7 * x.first * x.first)); }
        { std::lock_guard<std::mutex> l(tm); tq = t; qi = k; } want = k;
    }
    void upd() override { if (have >= 0) shape(); }
    void shape() { const Ins &I = insts()[have]; for (int s = 0; s < 2; s++) for (int i = 0; i < 3; i++) fo[s][i].peak(I.fo[i][0] > 0 ? I.fo[i][0] : 1000, I.fo[i][0] > 0 ? I.fo[i][1] : 1, I.fo[i][2], SR); }
    float ran() { rnd = rnd * 1664525u + 1013904223u; return (int32_t) rnd / 2147483648.f; }

    /** Jednou za 1,3 ms: složky → základní tóny → hlasy. */
    void track() {
        Cand q[32]; int n = 0; float mx = 0; const float dt = H / SD;
        for (int k = 1; k + 1 < K; k++) if (m[k] >= m[k - 1] && m[k] > m[k + 1]) {
            // okamžitý kmitočet z posunu fáze od minulého měření
            float ar = yr[k] * pr[k] + yi[k] * pi_[k], ai = yi[k] * pr[k] - yr[k] * pi_[k], d = std::atan2(ai, ar) / (2 * (float) PI), ex = fc[k] * dt; float f = (d + std::round(ex - d)) / dt; if (std::fabs(f / fc[k] - 1) > .13f) continue;
            mx = std::max(mx, m[k]); if (n < 32) q[n++] = {f, m[k], 0};
        }
        for (int k = 0; k < K; k++) { pr[k] = yr[k]; pi_[k] = yi[k]; } loud = std::max(mx, loud * .9985f);
        // Tón je řada harmonických. Vždy se vezme základ, který jich vysvětlí nejvíc, jeho složky se odečtou a hledá se další.
        Cand b[V]; int nb = 0; float top = 0; const float th = std::max(.0012f, loud * .035f);
        while (nb < V - 2) {
            int bi = -1; float bs = 0; for (int i = 0; i < n; i++) {
                if (q[i].a < th * .5f || q[i].f < 60 || q[i].f > 1500) continue; float S = 0, odd = 0, even = 0, w = 1; int j = i;
                for (int h = 1; h <= 10; h++, w *= .86f) { const float f = q[i].f * h; while (j < n && q[j].f < f * .975f) j++; float a = 0; for (int z = j; z < n && q[z].f < f * 1.025f; z++) a = std::max(a, q[z].a); if (h == 1) a = q[i].a; S += w * a; if (h & 1) odd += a; else even += a; }
                if (odd < .3f * even && q[i].a < .25f * even) continue; if (S > bs) { bs = S; bi = i; }
            }
            if (bi < 0) break; if (nb == 0) { top = bs; sal = std::max(bs, sal * .9985f); } if (bs < std::max(top * .12f, .003f)) break;
            const float f0 = q[bi].f; b[nb++] = {f0, std::max(q[bi].a, bs * .35f), bs / top}; for (int i = 0; i < n; i++) { float r = q[i].f / f0, z = std::round(r); if ((z >= 1 && z <= 14 && std::fabs(r - z) < .03f * std::sqrt(z)) || (std::fabs(r - 1) < .09f && q[i].a < b[nb - 1].a)) q[i].a = 0; }
        }
        for (auto &x : v) x.held = false;
        for (int i = 0; i < nb; i++) {
            Voice *h = nullptr; float best = .035f; for (auto &x : v) if (x.on && !x.held && std::fabs(b[i].f / x.ft - 1) < best) { best = std::fabs(b[i].f / x.ft - 1); h = &x; }
            if (h) { h->held = true; h->miss = 0; h->seen++; h->s += (b[i].s - h->s) * .2f; h->ft += (b[i].f - h->ft) * (h->seen < 8 ? .4f : .12f); if (b[i].a > h->a * 1.35f + .001f && b[i].a > h->last * 1.25f && h->seen > 24) { h->pk = b[i].a; h->dk = h->e2 = 1; h->seen = 9; } h->last = b[i].a; h->sl += (b[i].a - h->sl) * .15f; h->a += (b[i].a - h->a) * (b[i].a > h->a ? .25f : .03f); h->pk = std::max(h->pk, h->a); continue; }
            for (auto &x : v) if (!x.on) { h = &x; break; } if (!h) { for (auto &x : v) if (!x.held && (!h || x.env < h->env)) h = &x; if (!h) continue; }
            Voice z; z.on = z.held = true; z.f = z.ft = b[i].f; z.a = b[i].a; z.last = z.sl = b[i].a; z.s = b[i].s; z.vph = .5f + .5f * ran(); z.dk = z.e2 = 1; *h = z;
        }
        // Úder trsátka rozezní všechna pásma a vyšší harmonické se ozvou dřív než základ. Vyšší tón proto čeká déle a nesmí mezitím odeznít.
        for (auto &x : v) if (x.on && !x.ok) { if (!x.held && x.miss > 1) { x.on = false; continue; } if (x.held && x.seen >= 9 && x.s > 1.02f - .025f * (x.seen - 9)) { if (x.last < .45f * x.pk) x.on = false; else if (x.last > .985f * x.sl) x.ok = true; } }
        for (auto &x : v) if (x.on && !x.held && ++x.miss > 6) { x.a *= .85f; if (x.env < 1e-4f && x.miss > 20) x.on = false; }
        // hlas, který se přiblížil silnějšímu, nebo je jeho pozdě rozpoznanou harmonickou, skončí
        for (auto &x : v) if (x.on && x.miss <= 6) for (auto &y : v) if (&y != &x && y.on && y.miss <= 6 && std::fabs(x.ft / y.ft - 1) < .025f && (x.a < y.a || (x.a == y.a && &x > &y))) { x.miss = 7; break; }
        for (auto &x : v) if (x.on) { x.age++; x.held = x.miss <= 6; }
    }
    void bands(float x) {
        for (int k = 0; k < K; k++) { float r = x * or_[k], i = x * oi[k]; for (int n = 0; n < 3; n++) { float a = g[k] * r + cr[k] * xr[n][k] - ci[k] * xi[n][k], b = g[k] * i + cr[k] * xi[n][k] + ci[k] * xr[n][k]; xr[n][k] = r = a; xi[n][k] = i = b; } yr[k] = r; yi[k] = i; }
        if (++c == H) { c = 0; for (int k = 0; k < K; k++) m[k] = std::sqrt(yr[k] * yr[k] + yi[k] * yi[k]); track(); }
    }
    void run(float *L, float *R, int n, bool &st) override {
        if (want.load() != have && tm.try_lock()) { if (tq && qi != have) { std::swap(tn, tq); have = qi; shape(); } tm.unlock(); }
        toMono(L, R, n, st); if (!tn) { fromMono(L, R, n, st); return; } const Ins &I = insts()[have];
        for (int i = 0; i < n; i++) { float y = dn[2].run(dn[1].run(dn[0].run(L[i]))); if (++ph == D) { ph = 0; bands(y); } }
        float sl[NB] = {0}, sr[NB] = {0}; const float oct = std::pow(2.f, std::round(p[1]) - 2), att = I.att * std::pow(8.f, 2 * p[2] - 1), rel = I.rel * std::pow(10.f, 2 * p[3] - 1), ka = 1 - std::exp(-1 / (att * SR)), kr = 1 - std::exp(-1 / (rel * SR)), dy = clampf(I.dyn * 2 * p[8], 0, 1), br = std::pow(6.f, 2 * p[4] - 1), vd = I.vib * 2 * p[5] / 1200 * .693f, dec = I.dec > 0 ? std::exp(-n / (SR * I.dec * std::pow(6.f, 2 * p[3] - 1))) : 1, dec2 = std::exp(-n / (SR * I.dec2));
        float tot = 0; for (auto &x : v) if (x.on) {
            // tón musí vydržet aspoň tři měření, jinak je to jen úder trsátka
            const float ref = .06f, a = x.a / ref, lv = !x.ok ? 0 : x.held ? ref * std::pow(std::max(a, 1e-4f), dy) * std::min(1.f, x.a / .004f) : 0; float amp = I.dec > 0 ? ref * std::pow(std::max(x.pk / ref, 1e-4f), std::max(dy, .3f)) * (x.held ? 1 : 0) : lv; if (!x.ok) amp = 0;
            if (x.ok) { x.dk *= dec; x.e2 *= dec2; } x.f += (x.ft - x.f) * .25f; x.vph += I.vhz * n / SR; if (x.vph >= 1) x.vph -= 1; const float vf = 1 + vd * std::sin(2 * (float) PI * x.vph) * std::min(1.f, std::max(0.f, (x.age - 150) / 250.f)), f = clampf(x.f * oct * I.base * vf, 10, 9000); const int o = std::max(0, std::min(Tones::O - 1, (int) std::floor(std::log2(std::max(f, 40.1f) / 40.f)))); const float *w = tn->w[0][o].data(), *w2 = I.h2.empty() ? nullptr : tn->w[1][o].data();
            const float loudN = std::min(1.f, x.env / .12f), cut = clampf(I.lp * br * (1 + I.open * loudN) * std::sqrt(clampf(f / 260, .5f, 4)), 80, 18000), kl = 1 - std::exp(-2 * (float) PI * cut / SR); const float un = 1 / std::sqrt((float) I.uni);
            for (int u = 0; u < I.uni; u++) {
                const float d = I.uni == 1 ? 0 : I.uni == 2 ? (u ? .5f : -.5f) : u - 1.f; const double st1 = f * std::exp(d * I.det / 1200 * .693f) / SR * Tones::N; const float pl = I.uni == 1 ? 1 : 1 - .55f * d, pr1 = I.uni == 1 ? 1 : 1 + .55f * d; double q = x.ph[u] * Tones::N; float env = x.env, z1 = x.lp, z2 = x.lp2;
                for (int i = 0; i < n; i++) { env += (amp - env) * (amp > env ? ka : kr); int j = (int) q; float t = (float) (q - j), y = w[j] + t * (w[j + 1] - w[j]); y *= x.dk; if (w2) y += x.e2 * (w2[j] + t * (w2[j + 1] - w2[j])); q += st1; if (q >= Tones::N) q -= Tones::N; y *= env * un; if (I.uni == 1) { z1 += (y - z1) * kl; z2 += (z1 - z2) * kl; y = z2; } sl[i] += y * pl; sr[i] += y * pr1; }
                x.ph[u] = q / Tones::N; if (u == I.uni - 1) { x.env = env; x.lp = z1; x.lp2 = z2; }
            } tot += x.env; if (I.uni > 1) mixCut = std::max(mixCut * .999f, cut);
        }
        // hlasy s rozladěním sdílejí jeden filtr za součtem
        const float ku = I.uni > 1 ? 1 - std::exp(-2 * (float) PI * clampf(mixCut, 200, 18000) / SR) : 1; const float gi = 3.2f * p[6] * I.lev, gd = p[7];
        for (int i = 0; i < n; i++) {
            float a = sl[i], b = sr[i]; if (I.uni > 1) { ul[0] += (a - ul[0]) * ku; ul[1] += (ul[0] - ul[1]) * ku; ur[0] += (b - ur[0]) * ku; ur[1] += (ur[0] - ur[1]) * ku; a = ul[1]; b = ur[1]; }
            if (I.breath > 0) { nz += (ran() - nz) * .35f; nh += (nz - nh) * .06f; float q = (nz - nh) * std::min(tot, .3f) * I.breath * 22 * br; a += q; b += q; }
            for (int s = 0; s < 3; s++) if (I.fo[s][0] > 0) { a = fo[0][s].run(a); b = fo[1][s].run(b); }
            const float x = L[i] * gd; L[i] = x + gi * a; R[i] = x + gi * b;
        }
        st = true;
    }
    float mixCut = 0, sal = 0, ul[2] = {0}, ur[2] = {0}, nz = 0, nh = 0;
};
