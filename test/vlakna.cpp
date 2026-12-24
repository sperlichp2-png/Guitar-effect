// Zvukové vlákno proti ovládání: přepínání zvuků, knoflíky, looper, bicí, skladba, škola. Sestavit s -fsanitize=thread.
#include "../app/src/main/cpp/engine.h"
#include "../app/src/main/cpp/skola.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
using namespace gtr;
static std::vector<uint8_t> slurp(const std::string &p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
int main(int c, char **v) {
    const std::string A = "app/src/main/assets/"; auto e = std::make_unique<Engine>(); auto s = std::make_unique<School>(); for (const char *n : {"vox-ac15-nastaveni-1", "marshall-jcm800", "ibanez-ts9"}) { auto b = slurp(A + "amp/" + n + ".bin"); e->addAsset(n, b.data(), b.size(), 0); } for (const char *n : {"v30-i5", "celestion"}) { auto b = slurp(A + "cab/" + n + ".wav"); e->addAsset(n, b.data(), b.size(), 0); }
    auto k = slurp(A + "skola/kytara.bin"); s->bank.load(k.data(), k.size()); auto kb = slurp(A + "skola/kapela.bin"); GuitarBank kit; kit.load(kb.data(), kb.size()); auto text = slurp("/tmp/noty/" + std::string(c > 1 ? v[1] : "riff1-0.txt")); const std::string les(text.begin(), text.end());
    std::atomic<bool> run{true}; std::atomic<long> blocks{0}; std::thread au([&] { std::vector<float> x(192), l(192), r(192); double ph = 0; while (run) { for (float &q : x) { ph += 220 / 48000.; q = .1f * (float) std::sin(6.283 * ph); } s->run(x.data(), 192, e->drums, true); e->process(x.data(), l.data(), r.data(), 192); blocks++; } });
    std::mt19937 g(7); auto u = [&](float a, float b) { return a + (b - a) * (g() % 1000) / 999.f; }; const char *R[] = {"0\n1|rsp|1|||0,1,2,0,1,1\n2|gate|1|||-60,.4\n3|amp|1|marshall-jcm800||.5,.5,.5,.5,.5,.5,.2\n4|cab|1|v30-i5|celestion|.5,75,9000,0,0\n5|dly|1|||400,.3,.3,0,.6,.1,0", "0\n1|rsp|1|||0,0,1,1,1,1\n6|cap|1|ibanez-ts9||0,1,0\n3|amp|1|vox-ac15-nastaveni-1||.8,.5,.5,.5,.5,.5,.2\n7|har|1|||9,1,6,.7,.8\n8|rev|1|||2,.4,.5,.2,15,0"}; const auto t0 = std::chrono::steady_clock::now(); int n = 0;
    while (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < 25) { switch (g() % 13) {
        case 0: e->setRig(R[g() % 2]); break; case 1: e->setParam(1, g() % 4, (float) (g() % 3)); break; case 2: e->setParam(3, g() % 7, u(0, 1)); break; case 3: e->setOn(1 + g() % 8, g() % 2); break; case 4: e->loop.alloc(); e->loop.cmd = 1 + g() % 4; break; case 5: e->drums.bpm = u(60, 200); e->drums.pat = (int) (g() % 11) - 1; break;
        case 6: e->track.put(std::vector<int16_t>(96000, 900), g() % 2); break; case 7: e->track.play = g() % 2; e->track.speed = u(.5, 1.2f); e->track.semi = (float) (g() % 5) - 2; e->track.seek = (int) (g() % 40000); break; case 8: s->put(les.c_str()); break; case 9: s->go(g() % 4, 4, (int) (g() % 5), .5f); break; case 10: s->takeHits(); break; case 11: (void) e->detectPitch(); break; case 12: e->g[G_IN] = u(-6, 6); break; }
        n++; std::this_thread::sleep_for(std::chrono::milliseconds(3)); }
    run = false; au.join(); printf("prikazu %d, bloku %ld, rozbitych %d\n", n, blocks.load(), e->broken.load()); return e->broken.load() > 0;
}
