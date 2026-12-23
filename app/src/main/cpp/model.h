#pragma once
// Neuronové modely aparátů a krabiček. Počítá je NeuralAmpModelerCore (A1, A2, LSTM, ConvNet).
#include "NAM/get_dsp.h"
#include "NAM/slimmable.h"
#include "NAM/activations.h"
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
// Vlastní rychlá cesta pro jednovrstvé LSTM (asi 4× úspornější než obecná)
inline float ptanh(float x) {
    x = x < -4.97f ? -4.97f : (x > 4.97f ? 4.97f : x); float q = x * x;
    return x * (135135.f + q * (17325.f + q * (378.f + q))) / (135135.f + q * (62370.f + q * (3150.f + 28.f * q)));
}
struct Lstm {
    int H; std::vector<float> wi, wh, b, lw, h, c, h0, c0, g; float lb = 0;
    Lstm(const std::vector<float> &w, int H_) : H(H_), wi(4 * H_), wh(4 * H_ * H_), b(4 * H_), lw(H_), h(H_), c(H_), g(4 * H_) {
        const float *q = w.data(); for (int o = 0; o < 4 * H; o++) { wi[o] = *q++; for (int i = 0; i < H; i++) wh[(size_t) i * 4 * H + o] = *q++; }
        for (float &v : b) v = *q++; for (float &v : h) v = *q++; for (float &v : c) v = *q++; for (float &v : lw) v = *q++; lb = *q;
        float z[NB] = {0}, o[NB]; for (int i = 0; i < 48000; i += NB) run(z, o, NB); h0 = h; c0 = c;
    }
    static size_t size(int H) { return (size_t) 4 * H * (H + 1) + 4 * H + 2 * H + H + 1; }
    void run(const float *in, float *out, int n) {
        const int F = 4 * H; float *__restrict G = g.data(); const float *__restrict B = b.data(), *__restrict WI = wi.data(); float *__restrict h_ = h.data(), *__restrict c_ = c.data();
        for (int t = 0; t < n; t++) {
            const float x = in[t]; for (int o = 0; o < F; o++) G[o] = B[o] + x * WI[o];
            for (int i = 0; i < H; i++) { const float v = h_[i]; const float *__restrict W = &wh[(size_t) i * F]; for (int o = 0; o < F; o++) G[o] += v * W[o]; }
            for (int i = 0; i < H; i++) { c_[i] = (.5f + .5f * ptanh(.5f * G[H + i])) * c_[i] + (.5f + .5f * ptanh(.5f * G[i])) * ptanh(G[2 * H + i]); h_[i] = (.5f + .5f * ptanh(.5f * G[3 * H + i])) * ptanh(c_[i]); }
            float s = lb; for (int i = 0; i < H; i++) s += h_[i] * lw[i]; out[t] = s;
        }
    }
};
struct Net {
    std::unique_ptr<nam::DSP> d; std::unique_ptr<Lstm> l; bool skip = false; float buf[NB];
    static std::unique_ptr<Net> make(const ModelData &m, bool lite) {
        try {
            auto n = std::make_unique<Net>(); n->skip = m.skip; nam::activations::Activation::enable_fast_tanh();
            if (m.d.architecture == "LSTM" && m.d.config.value("num_layers", 0) == 1 && m.d.config.value("input_size", 0) == 1) { int H = m.d.config.at("hidden_size"); if (H > 0 && H < 512 && m.d.weights.size() == Lstm::size(H)) { n->l = std::make_unique<Lstm>(m.d.weights, H); return n; } }
            nam::dspData c = m.d; n->d = nam::get_dsp(c); n->skip = m.skip;
            if (!n->d || n->d->NumInputChannels() != 1 || n->d->NumOutputChannels() != 1) return nullptr;
            if (auto *s = dynamic_cast<nam::SlimmableModel *>(n->d.get())) s->SetSlimmableSize(lite ? 0.0 : 1.0);
            n->d->ResetAndPrewarm(48000, NB); return n;
        } catch (...) { return nullptr; }
    }
    void run(const float *in, float *out, int n) {
        memcpy(buf, in, sizeof(float) * n); if (l) l->run(buf, out, n); else { float *i = buf, *o = out; d->process(&i, &o, n); }
        if (skip) for (int k = 0; k < n; k++) out[k] += buf[k];
    }
};
}
