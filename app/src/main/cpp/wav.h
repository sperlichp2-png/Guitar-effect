#pragma once
#include <vector>
#include <cstdint>
#include <cstring>
namespace gtr {
// WAV: PCM 16/24/32 bit nebo float 32, bere první kanál
inline bool parseWav(const uint8_t *b, size_t n, std::vector<float> &o, float &sr, std::vector<float> *second = nullptr) {
    auto u32 = [&](size_t i) { return (uint32_t) b[i] | b[i + 1] << 8 | b[i + 2] << 16 | (uint32_t) b[i + 3] << 24; };
    auto u16 = [&](size_t i) { return b[i] | b[i + 1] << 8; };
    if (n < 44 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) return false;
    int fmt = 0, ch = 0, bits = 0; size_t p = 12;
    while (p + 8 <= n) {
        size_t len = u32(p + 4), d = p + 8; if (len > n - d) len = n - d;
        if (!memcmp(b + p, "fmt ", 4) && len >= 16) { fmt = u16(d); ch = u16(d + 2); sr = (float) u32(d + 4); bits = u16(d + 14); if (fmt == 0xFFFE && len >= 26) fmt = u16(d + 24); }
        else if (!memcmp(b + p, "data", 4)) {
            int bp = bits / 8; if (ch < 1 || bp < 2 || bp > 4 || sr < 8000 || (fmt != 1 && fmt != 3) || (fmt == 3 && bp != 4)) return false;
            for (size_t i = d; i + bp <= d + len && o.size() < 2000000; i += (size_t) bp * ch) {
                auto rd = [&](size_t q) { if (fmt == 3) { float f; memcpy(&f, b + q, 4); return f == f ? f : 0.f; } int32_t v = 0; for (int k = 0; k < bp; k++) v |= (int32_t) ((uint32_t) b[q + k] << (8 * (4 - bp + k))); return v / 2147483648.f; };
                o.push_back(rd(i)); if (second && ch > 1 && i + 2 * bp <= d + len) second->push_back(rd(i + bp));
            }
            return o.size() >= 16;
        }
        p = d + len + (len & 1);
    }
    return false;
}
}
