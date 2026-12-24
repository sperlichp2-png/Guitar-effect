#pragma once
// Neuronové modely aparátů a krabiček. Počítá je NeuralAmpModelerCore (A1, A2, LSTM, ConvNet).
#include "NAM/get_dsp.h"
#include "NAM/slimmable.h"
#include "NAM/activations.h"
#include "wave.h"
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <cstring>
namespace gtr {
constexpr int NB = 64;                                   // největší zpracovaný blok
struct ModelData { nam::dspData d; bool skip = false; float trim = 0; };
struct IrData { std::vector<float> l, r; };              // 48 kHz, r prázdné = mono

// Náš zhuštěný formát: "KNM1", délka hlavičky, JSON bez vah, váhy float32. Jinak běžný .nam nebo Proteus .json.
inline std::shared_ptr<ModelData> parseModel(const uint8_t *b, size_t n) {
    auto m = std::make_shared<ModelData>();
    try {
        nlohmann::json j;
        if (n > 8 && !memcmp(b, "KNM1", 4)) {
            uint32_t h; memcpy(&h, b + 4, 4); if (h > n - 8) return nullptr;
            j = nlohmann::json::parse(b + 8, b + 8 + h);
            m->d.weights.resize((n - 8 - h) / 4); memcpy(m->d.weights.data(), b + 8 + h, m->d.weights.size() * 4);
        } else j = nlohmann::json::parse(b, b + n);
        if (j.contains("state_dict") && j.contains("model_data")) {          // Proteus / NeuralPi
            auto &md = j["model_data"]; auto &s = j["state_dict"]; int H = md["hidden_size"], I = md.value("input_size", 1);
            if (md.value("unit_type", "LSTM") != "LSTM" || md.value("num_layers", 1) != 1) return nullptr;
            const float knob = .5f; std::vector<float> &w = m->d.weights; std::vector<float> bias(4 * H);
            for (int r = 0; r < 4 * H; r++) {
                w.push_back(s["rec.weight_ih_l0"][r][0]);
                for (int c = 0; c < H; c++) w.push_back(s["rec.weight_hh_l0"][r][c]);
                bias[r] = s["rec.bias_ih_l0"][r].get<float>() + s["rec.bias_hh_l0"][r].get<float>();
                if (I > 1) bias[r] += knob * s["rec.weight_ih_l0"][r][1].get<float>();
            }
            w.insert(w.end(), bias.begin(), bias.end()); w.insert(w.end(), 2 * H, 0.f);
            for (int c = 0; c < H; c++) w.push_back(s["lin.weight"][0][c]);
            w.push_back(s["lin.bias"][0]);
            m->d.version = "0.5.0"; m->d.architecture = "LSTM"; m->d.config = {{"num_layers", 1}, {"input_size", 1}, {"hidden_size", H}};
            m->d.expected_sample_rate = 48000; m->skip = md.value("skip", 0) != 0; return m;
        }
        m->d.version = j.value("version", "0.5.0"); m->d.architecture = j.at("architecture"); m->d.config = j.at("config");
        m->d.metadata = j.contains("metadata") ? j["metadata"] : nlohmann::json(); m->skip = j.value("skip", false);
        m->d.expected_sample_rate = j.contains("sample_rate") && j["sample_rate"].is_number() ? j["sample_rate"].get<double>() : 48000.0;
        if (m->d.weights.empty() && j.contains("weights")) m->d.weights = j["weights"].get<std::vector<float>>();
        return m;
    } catch (...) { return nullptr; }
}
#if defined(__aarch64__)
inline bool netSlow = false;                              // rychlá cesta je psaná pro ARM, na PC je rychlejší obecné jádro
#else
inline bool netSlow = true;
#endif
struct Net {
    std::unique_ptr<nam::DSP> d; std::unique_ptr<Lstm> l; std::unique_ptr<Wave> w; bool skip = false; float buf[NB];
    static std::unique_ptr<Net> make(const ModelData &m, bool lite, bool slow = false) {
        try {
            auto n = std::make_unique<Net>(); n->skip = m.skip; nam::activations::Activation::enable_fast_tanh();
            if (m.d.architecture == "LSTM" && m.d.config.value("num_layers", 0) == 1 && m.d.config.value("input_size", 0) == 1) { int H = m.d.config.at("hidden_size"); if (H > 0 && H < 512 && m.d.weights.size() == Lstm::size(H)) { n->l = std::make_unique<Lstm>(m.d.weights, H); return n; } }
            if (m.d.architecture == "WaveNet" && !slow && !netSlow) { n->w = Wave::make(m.d.config, m.d.weights); if (n->w) return n; }
            nam::dspData c = m.d; n->d = nam::get_dsp(c); n->skip = m.skip;
            if (!n->d || n->d->NumInputChannels() != 1 || n->d->NumOutputChannels() != 1) return nullptr;
            if (auto *s = dynamic_cast<nam::SlimmableModel *>(n->d.get())) s->SetSlimmableSize(lite ? 0.0 : 1.0);
            n->d->ResetAndPrewarm(48000, NB); return n;
        } catch (...) { return nullptr; }
    }
    void run(const float *in, float *out, int n) {
        memcpy(buf, in, sizeof(float) * n); if (w) w->run(buf, out, n); else if (l) l->run(buf, out, n); else { float *i = buf, *o = out; d->process(&i, &o, n); }
        if (skip) for (int k = 0; k < n; k++) out[k] += buf[k];
    }
};
}
