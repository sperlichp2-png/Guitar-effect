// Porovná rychlý výpočet sítí s NeuralAmpModelerCore a změří zátěž: site <soubory.bin>
#include "../app/src/main/cpp/engine.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace gtr;
int main(int a, char **v) {
    std::vector<float> x; { std::ifstream f("app/src/main/assets/demo/riff.wav", std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)), {}); float sr; parseWav((uint8_t *) b.data(), b.size(), x, sr); x.resize(48000 * 4); }
    netSlow = false; int bad = 0; double ws = 0, wf = 0, wl = 0; int nw = 0, nl = 0;
    for (int k = 1; k < a; k++) {
        std::ifstream f(v[k], std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)), {}); auto m = parseModel((uint8_t *) b.data(), b.size()); if (!m) { printf("nejde nacist %s\n", v[k]); bad++; continue; }
        auto p = Net::make(*m, false), q = Net::make(*m, false, true); std::vector<float> y(x.size()), z(x.size()); static const int bl[] = {64, 64, 32, 48, 1, 7, 64, 13, 64};
        auto go = [&](Net &n, std::vector<float> &o, bool mix) { auto t = std::chrono::steady_clock::now(); size_t i = 0; int j = 0; while (i < x.size()) { int c = std::min<size_t>(mix ? bl[j++ % 9] : 64, x.size() - i); n.run(&x[i], &o[i], c); i += c; } return 100 * std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / (x.size() / 48000.); };
        double c1 = go(*p, y, true), c2 = go(*q, z, false); auto p2 = Net::make(*m, false); double c3 = go(*p2, y, false); (void) c1;
        if (p->w) { auto p3 = Net::make(*m, false); go(*p3, y, true); double e = 0, s = 1e-12; for (size_t i = 0; i < x.size(); i++) { e += (y[i] - z[i]) * (y[i] - z[i]); s += z[i] * z[i]; } double d = 10 * log10(e / s + 1e-20); ws += c2; wf += c3; nw++; if (d > -70) { bad++; printf("%s rozdil %.0f dB\n", v[k], d); } } else if (p->l) { wl += c3; nl++; }
    }
    printf("WaveNet %d ks: jadro %.1f %%, nase %.1f %%. LSTM %d ks: %.1f %%. chyb %d\n", nw, ws / std::max(1, nw), wf / std::max(1, nw), nl, wl / std::max(1, nl), bad); return bad != 0;
}
