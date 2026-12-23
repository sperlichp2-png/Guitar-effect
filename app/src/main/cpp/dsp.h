#pragma once
// Základní DSP bloky
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cstdint>
namespace dsp {
constexpr double PI = 3.14159265358979323846;
inline float db(float d) { return std::pow(10.f, d / 20.f); }
inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float softclip(float x) {            // rychlá aproximace tanh
    x = clampf(x, -3.f, 3.f);
    float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}
// Asymetrická trioda: kladná půlvlna limituje dřív než záporná
inline float triode(float x, float bias) {
    float y = x + bias;
    return y > 0 ? softclip(y) : 1.25f * softclip(y * 0.8f);
}
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float run(float xf) {
        double x = xf, y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void reset() { z1 = z2 = 0; }
    void set(double B0, double B1, double B2, double A0, double A1, double A2) {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    void lp(double f, double q, double sr) {
        double w = 2 * PI * f / sr, c = cos(w), al = sin(w) / (2 * q);
        set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void hp(double f, double q, double sr) {
        double w = 2 * PI * f / sr, c = cos(w), al = sin(w) / (2 * q);
        set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bp(double f, double q, double sr) {
        double w = 2 * PI * f / sr, c = cos(w), al = sin(w) / (2 * q);
        set(al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void peak(double f, double q, double g, double sr) {
        double A = pow(10, g / 40), w = 2 * PI * f / sr, c = cos(w), al = sin(w) / (2 * q);
        set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void highshelf(double f, double g, double sr) {
        double A = pow(10, g / 40), w = 2 * PI * f / sr, c = cos(w), al = sin(w) / 2 * sqrt(2.0), s = 2 * sqrt(A) * al;
        set(A * ((A + 1) + (A - 1) * c + s), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - s),
            (A + 1) - (A - 1) * c + s, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - s);
    }
};
struct OnePole {                             // lp i hp prvního řádu
    float a = 1, z = 0;
    void set(float f, float sr) { a = 1.f - std::exp(-2.f * (float) PI * f / sr); }
    inline float lp(float x) { z += a * (x - z); return z; }
    inline float hp(float x) { z += a * (x - z); return x - z; }
    void reset() { z = 0; }
};
// 4× převzorkování, polyfázový FIR (zpoždění ~0,33 ms)
struct Oversampler4 {
    static constexpr int N = 64, T = N / 4;
    float h[N], up[2 * T] = {0}, dn[2 * N] = {0};
    int ui = 0, di = 0;
    Oversampler4() {
        double s = 0, beta = 6.8;
        auto i0 = [](double x) { double r = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); r += t; } return r; };
        for (int i = 0; i < N; i++) {
            double n = i - (N - 1) / 2.0, fc = 20500.0 / 192000.0;
            double w = i0(beta * sqrt(1 - pow(2.0 * i / (N - 1) - 1, 2))) / i0(beta);
            h[i] = (float) (2 * fc * sin(2 * PI * fc * n) / (2 * PI * fc * n) * w);
            s += h[i];
        }
        for (float &v : h) v /= (float) s;
    }
    inline void upsample(float x, float *o) {
        ui = (ui + T - 1) % T; up[ui] = up[ui + T] = x;
        for (int p = 0; p < 4; p++) { float s = 0; for (int k = 0; k < T; k++) s += h[4 * k + p] * up[ui + k]; o[p] = 4 * s; }
    }
    inline float downsample(const float *x) {
        for (int p = 0; p < 4; p++) { di = (di + N - 1) % N; dn[di] = dn[di + N] = x[p]; }
        float s = 0; for (int k = 0; k < N; k++) s += h[k] * dn[di + k];
        return s;
    }
    void reset() { memset(up, 0, sizeof up); memset(dn, 0, sizeof dn); }
};
struct Fir {                                 // přímá konvoluce, nulové přidané zpoždění
    static constexpr int MAXN = 2048;
    std::vector<float> h = std::vector<float>(MAXN, 0.f), x = std::vector<float>(2 * MAXN, 0.f);
    int n = 1, i = 0;
    Fir() { h[0] = 1; }
    inline float run(float v) {
        i = i ? i - 1 : MAXN - 1; x[i] = x[i + MAXN] = v;
        const float *a = h.data(), *b = x.data() + i; float s = 0;
        for (int k = 0; k < n; k++) s += a[k] * b[k];
        return s;
    }
    void reset() { std::fill(x.begin(), x.end(), 0.f); }
};
struct DelayLine {
    std::vector<float> b; int w = 0, m = 0;
    void init(int pow2) { b.assign(pow2, 0.f); m = pow2 - 1; }
    inline void push(float x) { w = (w + 1) & m; b[w] = x; }
    inline float at(float d) const { int i = (int) d; float f = d - i; float p = b[(w - i) & m], q = b[(w - i - 1) & m]; return p + f * (q - p); }
    void reset() { std::fill(b.begin(), b.end(), 0.f); }
};
}
