// Ověří stejnou cestou jako appka (setOn, setParam za běhu), že každý pedál a knoflík slyšitelně mění zvuk.
//   node tools/pedaly.js > /tmp/ped.txt; pedaly /tmp/ped.txt
// řádek "?" = popis pokusu, pak řetězec, pak "o uid" (vypnout) nebo "p uid index hodnota"
#include "../app/src/main/cpp/engine.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <array>
using namespace gtr;
static std::vector<uint8_t> sl(const std::string &p) { std::ifstream f(p, std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)), {}); return {b.begin(), b.end()}; }
typedef std::vector<float> V;
static std::array<double, 24> bands(const V &x) { std::array<double, 24> o{}; for (int b = 0; b < 24; b++) { double f = 70 * std::pow(9000. / 70, b / 23.); Biquad q; q.bp(f, 4, 48000); double e = 0; for (float v : x) { float y = q.run(v); e += y * y; } o[b] = 10 * log10(e / x.size() + 1e-10); } return o; }
static double sum(const V &x) { double e = 0; for (float v : x) e += v * v; return e; }
int main(int, char **v) {
    const std::string A = "app/src/main/assets/"; std::map<std::string, V> demo; std::ifstream f(v[1]); std::string ln; int slabe = 0, vse = 0;
    while (std::getline(f, ln)) {
        if (ln.empty() || ln[0] != '?') continue; std::string popis = ln.substr(2), di; std::getline(f, di); std::string rig; while (std::getline(f, ln) && ln[0] != 'o' && ln[0] != 'p') rig += ln + "\n"; std::stringstream s(ln); std::string c; int uid, i = 0; float x = 0; s >> c >> uid >> i >> x;
        if (!demo.count(di)) { auto b = sl(A + "demo/" + di + ".wav"); V d; float sr; parseWav(b.data(), b.size(), d, sr); d.resize(std::min<size_t>(d.size(), 48000 * 4) / 64 * 64); demo[di] = d; } const V &d = demo[di]; V o[2];
        for (int k = 0; k < 2; k++) {
            Engine e; std::stringstream q(rig); std::getline(q, ln); while (std::getline(q, ln)) { std::vector<std::string> p; std::stringstream z(ln); std::string t; while (std::getline(z, t, '|')) p.push_back(t); for (int j : {3, 4}) if (!p[j].empty() && !e.hasAsset(p[j])) { auto b = sl(A + (p[1] == "cab" ? "cab/" : "amp/") + p[j] + (p[1] == "cab" ? ".wav" : ".bin")); e.addAsset(p[j], b.data(), b.size(), 0); } }
            e.setRig(rig); V z(64, 0.f), L(d.size()), R(d.size()); float w[64], u[64]; for (int j = 0; j < 100; j++) e.process(z.data(), w, u, 64); if (k) { if (c == "o") e.setOn(uid, x < .5f); else e.setParam(uid, i, x); } for (size_t j = 0; j < d.size(); j += 64) e.process(&d[j], &L[j], &R[j], 64); o[k].resize(2 * d.size()); for (size_t j = 0; j < d.size(); j++) { o[k][j] = L[j]; o[k][d.size() + j] = R[j]; }
        }
        double a = sum(o[0]), b = sum(o[1]), g = 10 * log10((b + 1e-9) / (a + 1e-9)); V r(o[0].size()); double kk = sqrt((a + 1e-9) / (b + 1e-9)); for (size_t j = 0; j < r.size(); j++) r[j] = o[0][j] - (float) kk * o[1][j]; double dif = 10 * log10((sum(r) + 1e-9) / (a + 1e-9)); auto p = bands(o[0]), q = bands(o[1]); double sp = 0; for (int j = 0; j < 24; j++) { double t = q[j] - p[j] - g; sp += t * t; } sp = sqrt(sp / 24);
        bool ok = std::fabs(g) > .8 || sp > .8 || dif > -14; vse++; slabe += !ok; printf("%s %-58s hlasitost %+5.1f dB  barva %4.1f dB  rozdil %5.1f dB\n", ok ? "ok   " : "SLABE", popis.c_str(), g, sp, dif);
    }
    printf("celkem %d, slabych %d\n", vse, slabe);
}
