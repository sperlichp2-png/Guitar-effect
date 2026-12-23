#pragma once
// Nástroje kolem kytary: looper, bicí, podkladová skladba, nahrávání, měření barvy
#include "fx.h"
#include <array>
namespace gtr {
// Looper: dvě vrstvy. Nová vrstva se při přehrávání postupně slije se starou, takže nic nedělá dávkově.
struct Looper {
    static constexpr int MAX = 48000 * 90; std::vector<float> a, b; std::atomic<int> cmd{0}, state{0}, len{0}, pos{0}; std::atomic<float> vol{.8f}; std::atomic<bool> muteTop{false}, hasTop{false};
    int left = 0; float g = 0;                            // stavy: 0 prázdný 1 nahrává 2 hraje 3 přidává 4 stojí
    void alloc() { if (a.empty()) { a.assign(2 * MAX, 0.f); b.assign(2 * MAX, 0.f); } }
    void run(float *L, float *R, int n) {                 // příkazy: 1 hlavní tlačítko 2 stop 3 smazat 4 vrátit/obnovit vrstvu
        int c = cmd.exchange(0), s = state;
        if (c == 1) { if (s == 0) { len = 0; pos = 0; s = 1; } else if (s == 1) { if (pos > 4800) { len = pos.load(); pos = 0; s = 2; hasTop = false; fix(); } } else if (s == 2) { s = 3; left = len; if (muteTop) { drop = true; } else drop = false; muteTop = false; } else if (s == 3) { s = 2; hasTop = true; } else { pos = 0; s = 2; } }
        if (c == 2 && s != 0) { if (s == 1) { if (pos > 4800) { len = pos.load(); fix(); s = 4; } else s = 0; } else s = 4; pos = 0; }
        if (c == 3) { s = 0; len = 0; pos = 0; hasTop = false; muteTop = false; }
        if (c == 4 && hasTop) muteTop = !muteTop;
        int q = pos, N = len; float v = vol; bool mt = muteTop;
        if (s == 1) { for (int i = 0; i < n && q < MAX; i++, q++) { a[2 * q] = L[i]; a[2 * q + 1] = R[i]; b[2 * q] = b[2 * q + 1] = 0; } if (q >= MAX) { len = MAX; q = 0; s = 2; fix(); } }
        else if (s == 2 || s == 3) for (int i = 0; i < n; i++) {
            float *A = &a[2 * q], *B = &b[2 * q], l = A[0], r = A[1]; if (!mt && !drop) { l += B[0]; r += B[1]; }
            if (s == 3) { if (left > 0) { if (!drop) { A[0] += B[0]; A[1] += B[1]; } B[0] = L[i]; B[1] = R[i]; left--; } else { B[0] += L[i]; B[1] += R[i]; l += B[0] * 0; } if (left == 0) drop = false; }
            L[i] += v * l; R[i] += v * r; if (++q >= N) q = 0;
        }
        pos = q; state = s;
    }
    bool drop = false;
    void fix() { int N = len, x = 480; for (int i = 0; i < x && i < N; i++) { float t = i / (float) x; for (int c = 0; c < 2; c++) { a[2 * i + c] *= t; a[2 * (N - 1 - i) + c] *= t; } } }   // bez lupnutí na švu
};
// Bicí: zvuky se vypočítají při startu, vzory mají 16 kroků na takt
struct Drums {
    std::vector<float> s[6]; std::atomic<int> pat{-1}; std::atomic<float> bpm{120}, vol{.6f}; std::atomic<int> beat{-1}; double t = 0; int st = -1, last = -1, bar = 0; struct V { int k = -1, i = 0; float g = 0; } v[12]; int vi = 0;
    Drums() {
        uint32_t r = 77; auto ns = [&] { r = r * 1664525u + 1013904223u; return (r >> 16) / 32768.f - 1; }; auto mk = [&](int k, float sec) { s[k].assign((int) (sec * SR), 0.f); return s[k].size(); };
        size_t n = mk(0, .35f); double ph = 0; for (size_t i = 0; i < n; i++) { float x = i / SR; ph += (48 + 130 * std::exp(-x * 42)) / SR; s[0][i] = std::tanh(1.8f * fsin(ph) * std::exp(-x * 11)) + .25f * ns() * std::exp(-x * 400); }
        n = mk(1, .3f); Biquad h; h.hp(1500, .7, SR); for (size_t i = 0; i < n; i++) { float x = i / SR; s[1][i] = .55f * (fsin(185 * x) + .6f * fsin(331 * x)) * std::exp(-x * 26) + .75f * h.run(ns()) * std::exp(-x * 17); }
        auto hat = [&](int k, float sec, float dec) { size_t m = mk(k, sec); Biquad q; q.hp(7000, .8, SR); for (size_t i = 0; i < m; i++) { float x = i / SR, y = 0; static const float F[6] = {2310, 3170, 4210, 5390, 6230, 7990}; for (float f : F) y += fsin(f * 1.31 * x) > 0 ? .16f : -.16f; s[k][i] = .55f * q.run(y + .5f * ns()) * std::exp(-x * dec); } };
        hat(2, .08f, 65); hat(3, .4f, 9); hat(4, 1.4f, 2.6f);
        n = mk(5, .05f); for (size_t i = 0; i < n; i++) { float x = i / SR; s[5][i] = .8f * fsin(1600 * x) * std::exp(-x * 90); }
    }
    static const char *patt(int p, int k) {               // kopák, virbl, hihat, otevřená, crash, klik
        static const char *P[][6] = {
            {"", "", "", "", "", "X...x...x...x..."},                                                    // 0 metronom
            {"X.......X.X.....", "....X.......X...", "x.x.x.x.x.x.x.x.", "", "", ""},                    // 1 rock
            {"X.....X.X.....X.", "....X.......X...", "x.x.x.x.x.x.x.x.", "", "X...............", ""},    // 2 hard rock
            {"X...X...X...X...", "..X...X...X...X.", "x.x.x.x.x.x.x.x.", "", "", ""},                    // 3 punk (d-beat dvojnásob)
            {"X.X.X.X.X.X.X.X.", "....X.......X...", "", "x...x...x...x...", "", ""},                    // 4 metal dvojkopák
            {"X.....x...X.....", "....X.......X...", "x..x..x..x..x..x", "", "", ""},                    // 5 shuffle
            {"X.........X.....", "........X.......", "x...x...x...x...", "", "", ""},                    // 6 balada
            {"X..x..X...x.X...", "....X..x.x..X..x", "x.x.x.x.x.x.x.x.", "", "", ""},                    // 7 funk
            {"X...X...X...X...", "....X.......X...", "", "..x...x...x...x.", "", ""},                    // 8 disco / pop
            {"X.........X.....", "......X.......X.", "x.xxx.x.x.xxx.x.", "", "", ""}};                   // 9 half-time
        return P[p][k];
    }
    void run(float *L, float *R, int n) {
        int p = pat; if (p != last) { last = p; t = 0; st = -1; bar = 0; } if (p >= 0 && p <= 9) for (int i = 0; i < n; i++) {
            int k = (int) (t * 4); if (k != st) { st = k; if (k % 4 == 0) beat = k / 4; for (int d = 0; d < 6; d++) { const char *q = patt(p, d); if (*q && q[k] != '.' && !(d == 4 && bar % 4)) { v[vi] = {d, 0, q[k] == 'X' ? 1.f : .6f}; vi = (vi + 1) % 12; } } }
            t += bpm / 60.0 / SR; if (t >= 4) { t -= 4; st = -1; bar++; }
            float y = 0; for (auto &q : v) if (q.k >= 0) { y += q.g * s[q.k][q.i]; if (++q.i >= (int) s[q.k].size()) q.k = -1; } y *= vol * .7f; L[i] += y; R[i] += y;
        }
        if (p < 0) { beat = -1; for (auto &q : v) q.k = -1; }
    }
};
// Podkladová skladba se změnou rychlosti beze změny výšky (WSOLA)
struct Track {
    std::vector<int16_t> d; mutable std::mutex mx; std::atomic<bool> play{false}; std::atomic<float> speed{1}, vol{.7f}; std::atomic<int> seek{-1}, la{-1}, lb{-1}, posn{0}, total{0};
    double p = 0; static constexpr int W = 1920, H = 960, S = 480; float ov[2 * W] = {0}, out[2 * H]; int oi = H; int prev = -1;
    void put(std::vector<int16_t> &&x) { play = false; std::lock_guard<std::mutex> g(mx); d = std::move(x); total = (int) (d.size() / 2); p = 0; posn = 0; la = lb = -1; oi = H; prev = -1; memset(ov, 0, sizeof ov); }
    inline float at(int i, int c) const { return i >= 0 && i < total ? d[2 * (size_t) i + c] / 32768.f : 0; }
    void hop(float sp) {
        int c = (int) p, best = 0; if (prev >= 0 && sp != 1.f) { float bs = -1e9f; int want = prev + H; for (int o = -S; o <= S; o += 8) { float s = 0, e = 1e-6f; for (int k = 0; k < H; k += 12) { float a = at(want + k, 0) + at(want + k, 1), b = at(c + o + k, 0) + at(c + o + k, 1); s += a * b; e += b * b; } s = s / std::sqrt(e); if (s > bs) { bs = s; best = o; } } }
        int q = c + best; for (int i = 0; i < W; i++) { float w = .5f - .5f * std::cos(2 * (float) PI * (i + .5f) / W); ov[2 * i] += w * at(q + i, 0); ov[2 * i + 1] += w * at(q + i, 1); }
        memcpy(out, ov, sizeof out); memmove(ov, ov + 2 * H, sizeof(float) * 2 * (W - H)); memset(ov + 2 * (W - H), 0, sizeof(float) * 2 * H); prev = q; p += H * sp; oi = 0;
        int B = lb, A0 = la; if (A0 >= 0 && B > A0 + W && p >= B) { p = A0; prev = -1; } if (p >= total) { p = 0; prev = -1; if (A0 < 0) play = false; }
        posn = (int) p;
    }
    void run(float *L, float *R, int n) {
        int s = seek.exchange(-1); if (s >= 0) { p = std::min(s, std::max(0, total - 1)); posn = (int) p; prev = -1; } if (!play || !total) return; std::unique_lock<std::mutex> g(mx, std::try_to_lock); if (!g.owns_lock()) return;
        float v = vol, sp = clampf(speed, .4f, 1.5f); for (int i = 0; i < n && play; i++) { if (oi >= H) hop(sp); L[i] += v * out[2 * oi]; R[i] += v * out[2 * oi + 1]; oi++; }
    }
};
// Kruhová fronta mezi zvukem a zapisovacím vláknem
struct Fifo {
    static constexpr int N = 1 << 18; std::vector<float> b; std::atomic<uint32_t> w{0}, r{0}; void alloc() { if (b.empty()) b.assign(N, 0.f); }
    void push(float x) { uint32_t i = w.load(std::memory_order_relaxed); if (i - r.load(std::memory_order_acquire) < (uint32_t) N) { b[i & (N - 1)] = x; w.store(i + 1, std::memory_order_release); } }
    int pop(float *o, int n) { uint32_t i = r.load(std::memory_order_relaxed), a = w.load(std::memory_order_acquire) - i; n = std::min(n, (int) a); for (int k = 0; k < n; k++) o[k] = b[(i + k) & (N - 1)]; r.store(i + n, std::memory_order_release); return n; }
};
// Energie v pásmech grafického ekvalizéru
struct Bands { Biquad q[NEQ]; double e[NEQ] = {0}; long c = 0; Bands() { for (int i = 0; i < NEQ; i++) q[i].bp(EQF[i], 1.6, SR); } void add(float x) { for (int i = 0; i < NEQ; i++) { float y = q[i].run(x); e[i] += y * y; } c++; } void clear() { for (double &x : e) x = 0; c = 0; } std::array<float, NEQ> get() const { std::array<float, NEQ> r; for (int i = 0; i < NEQ; i++) r[i] = 10 * std::log10((float) (e[i] / std::max(1L, c)) + 1e-12f); return r; } };
}
