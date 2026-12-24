#pragma once
// Kytarová škola: zahraje tabulaturu nahranými tóny skutečné kytary (do vstupu aparátu) a poslouchá, kdy hraješ ty.
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>
#include "tools.h"
namespace gtr {
struct School {
    enum { PM = 1, LEG = 2, SLIDE = 4, VIB = 8, DEAD = 16, PINCH = 32, RING = 64, REL = 128 };
    struct Note { double t, d; int s; float m, v; int f; float b; };
    GuitarBank bank; std::atomic<int> mode{0}; std::atomic<int64_t> posn{0}; std::atomic<int> len{0}, passes{0};
    std::atomic<uint32_t> hw{0}, hr{0}; int64_t hits[256] = {0};
    // text: "počet_dob tempo", pak na řádku nota: čas délka struna výška síla příznaky dotažení
    bool render(const char *text, std::vector<float> &o, std::vector<float> &tail) const {
        std::istringstream is(text); double beats, bpm; if (!(is >> beats >> bpm) || beats <= 0 || beats > 400 || bpm < 20 || bpm > 400) return false; const double q = 60 / bpm; std::vector<Note> n[6]; Note a;
        while (is >> a.t >> a.d >> a.s >> a.m >> a.v >> a.f >> a.b) if (a.s >= 1 && a.s <= 6 && a.d > 0 && a.t >= 0 && a.t < beats && a.m > 30 && a.m < 100) { a.t *= q; a.d *= q; n[a.s - 1].push_back(a); }
        const size_t L = (size_t) std::llround(beats * q * SR), T = (size_t) (1.2 * SR); std::vector<float> x(L + T, 0.f); strings(n, x, 4711, .003f);
        for (auto &y : x) { y *= .34f; float k = std::fabs(y); if (k > .45f) y = std::copysign(.45f + .3f * std::tanh((k - .45f) / .3f), y); }
        tail.assign(x.begin() + (long) L, x.end()); x.resize(L); o = std::move(x); return true;
    }
    void strings(std::vector<Note> *n, std::vector<float> &x, uint32_t rnd, float loose) const {
        int rr = (int) (rnd & 1); auto ran = [&] { rnd = rnd * 1664525u + 1013904223u; return (rnd >> 16) / 32768.f - 1.f; };
        for (int s = 0; s < 6; s++) {
            auto &v = n[s]; std::sort(v.begin(), v.end(), [](const Note &p, const Note &r) { return p.t < r.t; });
            for (size_t i = 0; i < v.size();) {
                size_t j = i + 1; while (j < v.size() && (v[j].f & (LEG | SLIDE | REL)) && v[j].t - (v[j - 1].t + v[j - 1].d) < .06) j++;
                pluck(x, v, i, j, j < v.size() ? v[j].t : 1e9, rr++, ran() * .06f, std::max(0.f, ran()) * loose); i = j;
            }
        }
    }
    static float smooth(double x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return (float) (x * x * (3 - 2 * x)); }
    void pluck(std::vector<float> &x, const std::vector<Note> &v, size_t a, size_t b, double next, int rr, float dv, float late) const {
        const Note &n0 = v[a]; const GuitarBank::T *S = nullptr, *H = nullptr; double t0 = n0.t + late, t1 = v[b - 1].t + v[b - 1].d; if (v[b - 1].f & RING) t1 = std::max(t1, std::min(next, t0 + 6)); t1 = std::min(t1, next + .002);
        if (n0.f & DEAD) { if (bank.mute.empty()) return; S = &bank.t[(size_t) bank.mute[(size_t) rr % bank.mute.size()]]; } else S = bank.pick(n0.m, rr); if (!S) return; if (n0.f & PINCH) H = bank.pick(n0.m + 24, rr);
        const size_t i0 = (size_t) (t0 * SR), ie = std::min(x.size(), (size_t) ((t1 + .03) * SR)); double ph = 0, ph2 = 0; float lp = 0, lp2 = 0, g = n0.v * (1 + dv); size_t k = a; double hit = -9;
        auto rd = [](const std::vector<float> &d, double p) { size_t i = (size_t) p; if (i + 3 >= d.size()) return 0.f; float f = (float) (p - i), y0 = i ? d[i - 1] : 0, y1 = d[i], y2 = d[i + 1], y3 = d[i + 2]; return y1 + .5f * f * (y2 - y0 + f * (2 * y0 - 5 * y1 + 4 * y2 - y3 + f * (3 * (y1 - y2) + y3 - y0))); };
        double rate = 1, rate2 = 1;
        for (size_t i = i0; i < ie; i++) {
            const double t = (double) i / SR; while (k + 1 < b && t >= v[k + 1].t) { k++; if (v[k].f & LEG) hit = t; }
            if (((i - i0) & 15) == 0 && !(n0.f & DEAD)) {
                const Note &c = v[k]; double u = t - c.t; float m = c.m;
                if (c.b > 0) m += c.b * smooth((u - .03) / std::min(.17, c.d * .45));
                if (k > a) { const Note &p = v[k - 1]; float from = p.m + p.b, w = c.f & REL ? smooth(u / std::min(.16, c.d * .5)) : c.f & SLIDE ? 1.f : smooth(u / .006); m = from + (m - from) * w; }
                if (k + 1 < b && (v[k + 1].f & SLIDE)) { double z = std::min(.11, c.d * .5), w = (t - (v[k + 1].t - z)) / z; if (w > 0) { float to = v[k + 1].m, st = std::floor((float) w * std::fabs(to - m)) + .35f; m += (to > m ? 1.f : -1.f) * std::min(st, std::fabs(to - m)); } }
                if (c.f & VIB) { double z = u - .16; if (z > 0) m += .22f * smooth(z / .25) * (1 - std::cos(2 * 3.14159265 * 5.3 * z)); }
                rate = .5 * std::exp2((m - S->midi - S->cents / 100) / 12); if (H) rate2 = .5 * std::exp2((m + 24 - H->midi - H->cents / 100) / 12);
            } else if (n0.f & DEAD) rate = .5;
            float y = rd(S->d, ph); ph += rate; if (H) { y = .3f * y + 1.1f * rd(H->d, ph2); ph2 += rate2; }
            const double u = t - t0; if (n0.f & PM) { float c = (float) (.055 + .34 * std::exp(-u / .022)); lp += c * (y - lp); lp2 += c * (lp - lp2); y = 1.5f * lp2 * (float) std::exp(-u / .105); }
            if (hit > 0) y *= 1 + .5f * (float) std::exp(-(t - hit) / .12); if (t > t1) y *= (float) std::max(0., 1 - (t - t1) / .03); x[i] += g * y;
        }
    }
    // --- ovládání (vlákno rozhraní) ---
    bool put(const char *text) { std::vector<float> a, b; if (!render(text, a, b)) return false; std::istringstream is(text); double be, bp; is >> be >> bp; std::lock_guard<std::mutex> g(mx); d = std::move(a); tl = std::move(b); bpm = bp; len = (int) d.size(); return true; }
    void go(int m, int countIn, int pattern, float vol) { std::lock_guard<std::mutex> g(mx); wm = m; ci = countIn; pat = pattern; dv = vol; arm = true; }
    std::string takeHits() { std::string s; uint32_t w = hw.load(), r = hr.load(); if (w - r > 256) r = w - 256; for (; r != w; r++) { if (!s.empty()) s += ','; s += std::to_string(hits[r & 255]); } hr = r; return s; }
    // --- zvukové vlákno: 1 = hraje příklad, 2 = hraju já podle klikání, 3 = jen poslouchá ---
    void run(float *x, int m, Drums &dr, bool live) {
        std::unique_lock<std::mutex> g(mx, std::try_to_lock); if (g.owns_lock() && arm) { arm = false; const int was = md; md = wm; mode = md; passes = 0; if (md) { spb = 60 / bpm * SR; pos = -(int64_t) std::llround(ci * spb); if (md < 3) { dr.bpm = (float) bpm; dr.vol = dv; dr.startAt = 0; if (dr.last == (ci ? 0 : pat)) dr.last = -2; dr.pat = ci ? 0 : pat; } fast = slow = top = h1 = h2 = 0; since = 99999; hw = 0; hr = 0; } else if (was) dr.pat = -1; }
        if (!md) return; if (md == 1 || !live) memset(x, 0, sizeof(float) * (size_t) m);
        if (md < 3 && pos <= 0 && pos + m > 0 && ci && pat != 0 && !passes) { dr.startAt = (float) (pos / spb); dr.pat = pat; }
        const int L = g.owns_lock() ? (int) d.size() : len.load(); const bool ok = g.owns_lock() && L > 0;
        for (int i = 0; i < m; i++, pos++) {
            if (md < 3 && L > 0 && pos >= L) { pos %= L; passes++; }   // příklad se mohl mezitím vyměnit za kratší
            if (md == 1) { if (ok && pos >= 0) x[i] = d[(size_t) pos] + (passes > 0 && pos < (int64_t) tl.size() ? tl[(size_t) pos] : 0.f); }
            else if (live) { listen(x[i], pos + (int64_t) L * passes); }
        }
        posn = pos + (int64_t) L * passes;
    }
private:
    // Úder trsátka je krátká špička ve výškách. Dozvuk a tlučení strun akordu ji nemají.
    void listen(float x, int64_t at) {
        const float a = x - h1, b = a - h2; h1 = x; h2 = a; const float e = std::fabs(b); fast = std::max(e, fast * .994f); slow += .0009f * (fast - slow); top = std::max(top * .99998f, fast); since++;
        if (since > 3000 && fast > 3.f * slow + .0004f && fast > .16f * top) { hits[hw & 255] = at; hw++; since = 0; slow = fast; }
    }
    std::mutex mx; std::vector<float> d, tl; double bpm = 90, spb = 32000; bool arm = false; int wm = 0, ci = 0, pat = -1, md = 0; float dv = .5f; int64_t pos = 0; float h1 = 0, h2 = 0, fast = 0, slow = 0, top = 0; int since = 99999;
};

// Podkres: bicí a basa z nahrávek, doprovodná kytara ze stejných tónů jako příklady, přes jednoduchý aparát a reprobox. Spočítá se najednou a hraje dokola.
// text: "počet_dob tempo zvuk_kytary hlas_kytary hlas_basy hlas_bicích", pak řádky "g čas délka struna výška síla příznaky dotah", "b čas délka výška síla", "d čas nástroj síla"
struct Band {
    static void amp(std::vector<float> &x, int type, const std::vector<float> &ir) {
        Biquad hp, md, lo, l1, l2, mud, pre; hp.hp(type ? 160 : 120, .7, SR); md.peak(type == 2 ? 750 : 1100, .7, type ? 5 : -1, SR); l1.lp(8500, .54, SR); l2.lp(8500, 1.3, SR); lo.hp(90, .7, SR); mud.peak(240, .8, type ? -5 : -4, SR); pre.peak(3000, .7, 5, SR); const float g = type == 2 ? 42.f : type == 1 ? 9.f : 1.6f; float env = 0;
        for (float &y : x) { float z = md.run(hp.run(y)); env = std::max(std::fabs(z), env * .9997f); if (type) { z = std::tanh(g * z + .12f) - .1194f; z = std::tanh((type == 2 ? 2.6f : 1.6f) * lo.run(z)); } else z = std::tanh(g * z) / (1 + 1.2f * env); y = pre.run(mud.run(l2.run(l1.run(z)))); }
        // reprobox na poloviční vzorkovací frekvenci: nad 8 kHz už nic nepouští a je to osmkrát rychlejší
        const int K = (int) ir.size(); const size_t M = x.size() / 2; std::vector<float> pad(M + (size_t) K, 0.f), rv(ir.rbegin(), ir.rend()), o(M + 3, 0.f); for (size_t i = 0; i < M; i++) pad[i + (size_t) K - 1] = x[2 * i]; const float *h = rv.data();
        for (size_t i = 0; i < M; i++) { const float *q = pad.data() + i; float a = 0; for (int k = 0; k < K; k++) a += q[k] * h[k]; o[i + 1] = a; }
        for (size_t i = 0; i < M; i++) { x[2 * i] = o[i + 1]; x[2 * i + 1] = .5625f * (o[i + 1] + o[i + 2]) - .0625f * (o[i] + (i + 3 < o.size() ? o[i + 3] : 0.f)); }
    }
    static bool render(const char *text, const School &sk, const GuitarBank &kit, std::vector<int16_t> &out) {
        std::istringstream is(text); double beats, bpm; int type; float vg, vb, vd; if (!(is >> beats >> bpm >> type >> vg >> vb >> vd) || beats < 1 || beats > 200 || bpm < 30 || bpm > 300 || type < 0 || type > 2) return false;
        const double q = 60 / bpm; const size_t L = (size_t) std::llround(beats * q * SR), T = (size_t) (3 * SR); if (L > (size_t) (SR * 200)) return false; std::vector<School::Note> n[6]; struct B { double t, d; float m, v; }; std::vector<B> bs; struct D { double t; int k; float v; }; std::vector<D> dr; std::string c;
        while (is >> c) { if (c == "g") { School::Note a; if (!(is >> a.t >> a.d >> a.s >> a.m >> a.v >> a.f >> a.b)) return false; if (a.s >= 1 && a.s <= 6 && a.t >= 0 && a.t < beats && a.d > 0 && a.m > 30 && a.m < 100) { a.t *= q; a.d *= q; n[a.s - 1].push_back(a); } } else if (c == "b") { B a; if (!(is >> a.t >> a.d >> a.m >> a.v)) return false; if (a.t >= 0 && a.t < beats && a.d > 0 && a.m > 20 && a.m < 60) bs.push_back(a); } else if (c == "d") { D a; if (!(is >> a.t >> a.k >> a.v)) return false; if (a.t >= 0 && a.t < beats) dr.push_back(a); } else return false; }
        std::vector<float> mL(L + T, 0.f), mR(L + T, 0.f); uint32_t rnd = 99; auto ran = [&] { rnd = rnd * 1664525u + 1013904223u; return (rnd >> 16) / 32768.f - 1.f; };
        auto level = [](std::vector<float> &x, float want) { double e = 0; size_t k = 0; for (float y : x) if (std::fabs(y) > 1e-4f) { e += y * y; k++; } if (!k) return; float g = want / (float) std::sqrt(e / k + 1e-12); for (float &y : x) y *= g; };
        const GuitarBank::T *ir = kit.find(4, type ? 1 : 0); if (vg > 0 && ir) for (int side = 0; side < 2; side++) { std::vector<School::Note> m[6]; for (int s = 0; s < 6; s++) m[s] = n[s]; std::vector<float> x(L + T, 0.f); sk.strings(m, x, side ? 90210u : 4711u, side ? .009f : .004f); for (float &y : x) y *= .34f; amp(x, type, ir->d); level(x, (type ? .085f : .075f) * vg); auto &A = side ? mR : mL, &Z = side ? mL : mR; for (size_t i = 0; i < x.size(); i++) { A[i] += x[i]; Z[i] += .22f * x[i]; } }
        if (vb > 0) { std::sort(bs.begin(), bs.end(), [](const B &a, const B &b) { return a.t < b.t; }); std::vector<float> x(L + T, 0.f); for (size_t i = 0; i < bs.size(); i++) { const auto *S = kit.near(2, bs[i].m); if (!S) break; double end = bs[i].t + bs[i].d; if (i + 1 < bs.size()) end = std::min(end, bs[i + 1].t); const double r = .5 * std::exp2((bs[i].m - S->midi - S->cents / 100) / 12); size_t a = (size_t) (bs[i].t * q * SR), e = std::min(x.size(), (size_t) ((end * q + .04) * SR)); double ph = 0; for (size_t k = a; k < e; k++, ph += r) { size_t z = (size_t) ph; if (z + 1 >= S->d.size()) break; float f = (float) (ph - z), g = std::min(1.f, (e - k) / (.04f * SR)); x[k] += bs[i].v * g * (S->d[z] * (1 - f) + S->d[z + 1] * f); } }
            Biquad h, l, u; h.hp(38, .7, SR); l.lp(4200, .7, SR); u.peak(230, .9, -4, SR); for (float &y : x) y = l.run(std::tanh(2.4f * u.run(h.run(y)))); level(x, .1f * vb); for (size_t i = 0; i < x.size(); i++) { mL[i] += x[i]; mR[i] += x[i]; } }
        if (vd > 0) for (auto &d : dr) { const auto *S = kit.find(3, d.k); if (!S) continue; const float pan = d.k == 2 || d.k == 3 ? .22f : d.k == 6 ? -.25f : d.k == 4 ? -.15f : 0, g = d.v * (1 + .06f * ran()) * (d.k == 2 || d.k == 3 || d.k == 4 || d.k == 6 ? .95f : .66f) * vd; size_t a = (size_t) std::max(0., (d.t * q + .0025 * ran()) * SR); for (size_t k = 0; k < S->d.size() && a + k < mL.size(); k++) { float y = g * S->d[k]; mL[a + k] += y * (1 - pan); mR[a + k] += y * (1 + pan); } }
        for (size_t i = 0; i < T; i++) { mL[i % L] += mL[L + i]; mR[i % L] += mR[L + i]; } out.resize(2 * L); auto lim = [](float y) { float a = std::fabs(y); if (a > .6f) y = std::copysign(.6f + .36f * std::tanh((a - .6f) / .36f), y); return (int16_t) std::lround(y * 32000); };
        for (size_t i = 0; i < L; i++) { out[2 * i] = lim(1.15f * mL[i]); out[2 * i + 1] = lim(1.15f * mR[i]); } return true;
    }
};
}
