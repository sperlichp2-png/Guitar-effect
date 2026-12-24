// Zátěž jednotlivých bloků v procentech jednoho jádra: zatez
#include "../app/src/main/cpp/engine.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace gtr;
static std::vector<uint8_t> sl(const std::string &p) { std::ifstream f(p, std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)), {}); return {b.begin(), b.end()}; }
int main(int a, char **) {
    netSlow = a > 1 || netSlow; printf(netSlow ? "== obecne jadro\n" : "== rychla cesta\n");
    const std::string A = "app/src/main/assets/"; std::vector<float> x; { auto b = sl(A + "demo/riff.wav"); float sr; parseWav(b.data(), b.size(), x, sr); x.resize(48000 * 5); }
    struct T { const char *n, *l; }; const T t[] = {{"nic", ""}, {"brana", "1|gate|1|||-58,.4"}, {"kompresor", "1|comp|1|||.5,.5,1,0"}, {"kvakadlo", "1|wah|1|||0,.5,.5,.4,.3"}, {"ekvalizer", "1|eq|1|||1,1,1,1,1,1,1,1,1,1,0"}, {"zkresleni TS", "1|drv|1|||2,.5,.5,.6"}, {"zkresleni HM2", "1|drv|1|||11,.5,.5,.6"}, {"zkresleni Muff", "1|drv|1|||8,.5,.5,.6"}, {"aparat WaveNet", "1|amp|1|marshall-jcm800||.5,.5,.5,.5,.5,.5,.2"}, {"aparat LSTM", "1|amp|1|mesa-mark-iv||.5,.5,.5,.5,.5,.5,.2"}, {"krabicka", "1|cap|1|ibanez-ts9||0,1,0"}, {"reprobox", "1|cab|1|v30-i5||.5,75,9000,0,0"}, {"dva mikrofony", "1|cab|1|v30-i5|mesa|.5,75,9000,0,.5"}, {"chorus", "1|cho|1|||.3,.5,.5,0"}, {"delay", "1|dly|1|||400,.4,.3,1,.6,.2,0"}, {"reverb", "1|rev|1|||2,.5,.5,.3,15,0"}, {"shimmer", "1|rev|1|||4,.5,.5,.3,15,0"}, {"harmonizer", "1|har|1|||9,1,6,.7,.5"}, {"whammy", "1|pit|1|||12,1,1,0"}, {"oktaver", "1|oct|1|||.5,.5,.5,1"}, {"zdvojeni", "1|dbl|1|||.4,.7"}};
    double z = 0; for (auto &k : t) {
        auto e = std::make_unique<Engine>(); for (auto n : {"marshall-jcm800", "mesa-mark-iv", "ibanez-ts9"}) { auto b = sl(A + "amp/" + n + ".bin"); e->addAsset(n, b.data(), b.size(), 0); } for (auto n : {"v30-i5", "mesa"}) { auto b = sl(A + "cab/" + n + ".wav"); e->addAsset(n, b.data(), b.size(), 0); }
        e->setRig(std::string("0\n") + k.l); std::vector<float> l(x.size()), r(x.size()); double best = 1e9; for (int q = 0; q < 3; q++) { auto s = std::chrono::steady_clock::now(); for (size_t i = 0; i + 192 <= x.size(); i += 192) e->process(&x[i], &l[i], &r[i], 192); best = std::min(best, 100 * std::chrono::duration<double>(std::chrono::steady_clock::now() - s).count() / (x.size() / 48000.)); }
        if (!*k.l) z = best; printf("%-16s %5.2f %%\n", k.n, best - (*k.l ? z : 0));
    }
}
