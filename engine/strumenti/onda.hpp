#pragma once
// Un file WAV a 16 bit, stereo, scritto mentre si suona.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace kots {

class Onda16 {
public:
    explicit Onda16(const std::string& nome, int campioni = 48000) : f_(std::fopen(nome.c_str(), "wb")), sr_(static_cast<std::uint32_t>(campioni)) {
        if (!f_) throw std::runtime_error("non si scrive: " + nome);
        testa();
    }
    ~Onda16() { std::fseek(f_, 0, SEEK_SET), testa(), std::fclose(f_); }
    Onda16(const Onda16&) = delete;
    Onda16& operator=(const Onda16&) = delete;
    void scrivi(const float* sd, int coppie, float su = 1, float giu = 1) {   // da un guadagno all'altro: le giunte del film non schioccano
        std::vector<std::int16_t> q(static_cast<std::size_t>(2 * coppie));
        for (int i = 0; i < 2 * coppie; ++i) q[static_cast<std::size_t>(i)] = static_cast<std::int16_t>(std::lround(32000 * std::clamp(sd[i] * (su + (giu - su) * static_cast<float>(i / 2) / static_cast<float>(coppie)), -1.0f, 1.0f)));
        std::fwrite(q.data(), 2, q.size(), f_), dati_ += static_cast<std::uint32_t>(2 * q.size());
    }

private:
    void testa() {
        auto u32 = [this](std::uint32_t v) { std::fwrite(&v, 4, 1, f_); };
        auto u16 = [this](std::uint16_t v) { std::fwrite(&v, 2, 1, f_); };
        std::fwrite("RIFF", 1, 4, f_), u32(36 + dati_), std::fwrite("WAVEfmt ", 1, 8, f_), u32(16), u16(1), u16(2), u32(sr_), u32(4 * sr_), u16(4), u16(16), std::fwrite("data", 1, 4, f_), u32(dati_);
    }
    std::FILE* f_;
    std::uint32_t sr_, dati_ = 0;
};

}  // namespace kots
