// Ukázka „Riff po jednom tónu“ ze vzorků školy (Emilyguitar, CC0). Riff je vlastní. ./jednohlas <vystup.wav> [zápis.txt]
#include "../app/src/main/cpp/engine.h"
#include "../app/src/main/cpp/skola.h"
#include <fstream>
#include <iterator>
using namespace gtr;
int main(int c, char **v) {
    std::ifstream f("app/src/main/assets/skola/kytara.bin", std::ios::binary); std::vector<char> q((std::istreambuf_iterator<char>(f)), {}); std::vector<uint8_t> b(q.begin(), q.end()); School S; if (!S.bank.load(b.data(), b.size())) return 1;
    // čas délka struna výška síla příznaky dotah; E moll, 16 dob
    const char *t = "16 104\n0 .9 5 52 1 0 0\n1 .45 5 52 .8 0 0\n1.5 .45 5 55 .9 0 0\n2 .9 4 57 1 8 0\n3 .45 4 55 .85 0 0\n3.5 .45 5 52 .9 0 0\n"
                    "4 1.4 5 50 1 8 0\n5.5 .45 5 47 .85 0 0\n6 .45 5 50 .9 0 0\n6.5 .45 5 51 .85 0 0\n7 .9 5 52 1 8 0\n"
                    "8 .9 5 52 1 0 0\n9 .45 5 52 .8 0 0\n9.5 .45 5 55 .9 0 0\n10 .9 4 59 1 8 0\n11 .45 4 57 .9 0 0\n11.5 .45 4 55 .85 0 0\n"
                    "12 .45 5 52 1 0 0\n12.5 .45 5 55 .9 0 0\n13 .45 4 57 .9 0 0\n13.5 .45 4 59 1 0 0\n14 1.9 4 57 1 8 0\n";
    std::string own; if (c > 2) { std::ifstream g(v[2]); own.assign(std::istreambuf_iterator<char>(g), {}); t = own.c_str(); }   // vlastní zápis ze souboru (tools/ukazky)
    std::vector<float> x, tl; if (!S.render(t, x, tl)) return 2; for (size_t i = 0; i < tl.size() && i < x.size(); i++) x[i] += tl[i];
    std::ofstream o(v[1], std::ios::binary); uint32_t n = x.size() * 2, sr = 48000, br = 96000, h = 36 + n, k = 16; uint16_t pcm = 1, ch = 1, al = 2, bi = 16;
    o.write("RIFF", 4).write((char *) &h, 4).write("WAVEfmt ", 8).write((char *) &k, 4).write((char *) &pcm, 2).write((char *) &ch, 2).write((char *) &sr, 4).write((char *) &br, 4).write((char *) &al, 2).write((char *) &bi, 2).write("data", 4).write((char *) &n, 4);
    float pk = 0, e = 0; for (float y : x) { pk = std::max(pk, std::fabs(y)); e += y * y; int16_t s = (int16_t) std::lround(std::clamp(y, -1.f, 1.f) * 32767); o.write((char *) &s, 2); } printf("%.1f s, spicka %.2f, rms %.3f\n", x.size() / 48000., pk, std::sqrt(e / x.size()));
}
