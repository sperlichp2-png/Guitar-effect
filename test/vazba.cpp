// Ozvěny a dozvuky musí vždycky doznít, i v nejhorším nastavení a i ve vzájemné kombinaci. Po dohrání se 40 s poslouchá ticho.
#include "../app/src/main/cpp/host.h"
#include <fstream>
#include <iterator>
using namespace gtr;
static std::vector<float> demo(const char *n) { std::ifstream f(std::string("../app/src/main/assets/demo/") + n + ".wav", std::ios::binary); if (!f) f.open(std::string("app/src/main/assets/demo/") + n + ".wav", std::ios::binary); std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {}); std::vector<float> x; float sr; parseWav(b.data(), b.size(), x, sr); return x; }
static int bad = 0; static std::vector<float> D;
static void go(const std::string &name, const std::vector<std::pair<std::string, std::vector<float>>> &ch, bool off) {
    std::vector<std::shared_ptr<Fx>> c; for (auto &x : ch) { auto f = makeFx(x.first); for (size_t i = 0; i < x.second.size(); i++) f->set((int) i, x.second[i]); f->prep(); f->act = 1; c.push_back(f); }
    float l[NB], r[NB]; double e = 0; float pk = 0, play = 0, lev[5] = {0}; const int N = 6 * 48000, T = 46 * 48000; for (int o = 0; o < T; o += NB) { bool st = false; for (int i = 0; i < NB; i++) l[i] = r[i] = o < N ? D[(o + i) % D.size()] * .8f : 0; if (off && o == N) for (auto &f : c) f->on = false; for (auto &f : c) f->host(l, r, NB, st); for (int i = 0; i < NB; i++) { float a = std::fabs(l[i]) + std::fabs(r[i]); if (!std::isfinite(a)) a = 1e9f; pk = std::max(pk, a); if (o < N) play = std::max(play, a); } int s = (o - N) / (8 * 48000); if (o >= N && s < 5) lev[s] = std::max(lev[s], o % 48000 < 47000 ? std::fabs(l[0]) + std::fabs(r[0]) : 0); }
    (void) e; float end = lev[4]; auto d = [](float x) { return 20 * std::log10(x + 1e-9f); }; bool ok = end < .003f && pk < 20; if (!ok) bad++; if (!ok || getenv("VSE")) printf("%s %-34s spicka %.1f  po 0-8 s %.0f  16-24 s %.0f  32-40 s %.0f dB\n", ok ? "OK   " : "CHYBA", name.c_str(), pk, d(lev[0]), d(lev[2]), d(end)); fflush(stdout);
}
int main() {
    flushDenormals(); D = demo("celestial"); if (D.empty()) { puts("chybi ukazka"); return 1; } char n[80];
    for (int t = 0; t < 5; t++) for (float dec : {0.f, .4f, 1.f}) for (float tone : {.3f, .55f, 1.f}) { snprintf(n, 80, "dozvuk %d delka %.1f ton %.2f", t, dec, tone); go(n, {{"rev", {(float) t, dec, tone, .5f, 15, 0}}}, false); }
    for (int m = 0; m < 6; m++) for (float fb : {.5f, .8f, 1.f}) for (float ms : {40.f, 375.f}) { snprintf(n, 80, "ozvena %d opakovani %.1f cas %.0f", m, fb, ms); go(n, {{"dly", {ms, fb, .5f, (float) m, .6f, .3f, 0}}}, false); }
    go("The Edge 1.0.66", {{"dly", {375, .4f, .42f, 1, .6f, .3f, 0}}, {"rev", {4, .4f, .55f, .2f, 15, 0}}}, false); go("vypnuta ozvena naplno", {{"dly", {375, 1, .5f, 1, .6f, .3f, 0}}}, true); go("vypnuty shimmer", {{"rev", {4, 1, 1, .5f, 15, 0}}}, true); go("vypnuty zmrazeny dozvuk", {{"rev", {1, .5f, .5f, .5f, 15, 1}}}, true);
    go("dve ozveny a shimmer", {{"dly", {375, .8f, .8f, 1, .6f, .3f, 0}}, {"dly", {500, .8f, .8f, 0, 1, .3f, 0}}, {"rev", {4, 1, 1, 1, 15, 0}}}, false); go("flanger a phaser naplno", {{"fla", {.2f, .6f, 1, 1, .4f}}, {"pha", {.3f, 1, 1, 2, 1}}}, false);
    printf("%s\n", bad ? "nektere nastaveni nedozni" : "vse dozni"); return bad > 0;
}
