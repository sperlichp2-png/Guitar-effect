// Zátěž, když kytara mlčí (doznívání do nesmírně malých čísel): ticho soubor-s-řetězcem složka-assets
#include "../app/src/main/cpp/engine.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <xmmintrin.h>
using namespace gtr;
static std::vector<uint8_t> sl(const std::string &p) { std::ifstream f(p, std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)), {}); return {b.begin(), b.end()}; }
int main(int, char **v) {
    std::vector<float> x; { auto b = sl("app/src/main/assets/demo/riff.wav"); float sr; parseWav(b.data(), b.size(), x, sr); } auto t = sl(v[1]); std::string rig(t.begin(), t.end());
    for (int ftz = 1; ftz >= 0; ftz--) {
        _mm_setcsr(ftz ? _mm_getcsr() | 0x8040 : _mm_getcsr() & ~0x8040u); auto e = std::make_unique<Engine>();
        std::istringstream is(rig); std::string l; while (std::getline(is, l)) { std::vector<std::string> p; std::istringstream q(l); std::string c; while (std::getline(q, c, '|')) p.push_back(c); if (p.size() < 6) continue; bool ir = p[1] == "cab"; for (int k : {3, 4}) if (!p[k].empty()) { auto b = sl("app/src/main/assets/" + std::string(ir ? "cab/" : "amp/") + p[k] + (ir ? ".wav" : ".bin")); e->addAsset(p[k], b.data(), b.size(), ir); } }
        e->setRig(rig); float in[192], L[192], R[192]; printf("%s:", ftz ? "s nulovanim " : "bez nulovani");
        for (int s = 0; s < 40; s++) { auto a = std::chrono::steady_clock::now(); for (int b = 0; b < 250; b++) { for (int i = 0; i < 192; i++) in[i] = s < 3 ? x[(size_t) (s * 48000 + b * 192 + i) % x.size()] : 0; e->process(in, L, R, 192); } if (s % 4 == 2 || s == 39) printf(" %d", (int) (100 * std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count())); } puts(" % jadra");
    }
}
