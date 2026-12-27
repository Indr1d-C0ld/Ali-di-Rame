#pragma once
// I pezzi piccoli della sintesi: rumore, filtri, il cammino fino alle due orecchie.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

#include "suono/quadro.hpp"
#include "suono/sintesi.hpp"

namespace kots {

inline constexpr float SR = static_cast<float>(CAMPIONI);
inline constexpr int BLOCCO = 32;            // campioni: ogni quanto si rileggono i parametri
inline constexpr float DUEPI = 2 * std::numbers::pi_v<float>;

struct Rumore {                              // bianco, −1…1, varianza 1/3
    std::uint32_t s = 0x9e3779b9u;
    float operator()() {
        s ^= s << 13, s ^= s >> 17, s ^= s << 5;
        return static_cast<float>(static_cast<std::int32_t>(s)) * 4.6566129e-10f;
    }
    float zero_uno() { return 0.5f + 0.5f * (*this)(); }
};

inline float polo(float f) { return 1 - std::exp(-DUEPI * std::min(f, 0.49f * SR) / SR); }   // quanto si muove a ogni campione un filtro a un polo
struct Passa {                               // passa-basso a un polo
    float y = 0;
    float operator()(float x, float k) { return y += k * (x - y); }
};
struct Passa2 {                              // due in fila, e il guadagno che rende il rumore bianco a valore efficace 1
    float a = 0, b = 0;
    float operator()(float x, float k) { return a += k * (x - a), b += k * (a - b); }
    static float pari(float k) {
        const float q = 1 - k;
        return std::sqrt(3 * std::pow(1 - q * q, 3.0f) / (k * k * k * k * (1 + q * q)));
    }
};
struct Banda {                               // passa-banda con guadagno 1 in cima (Zavalishin)
    float a1 = 0, a2 = 0, a3 = 0, k = 1, u = 0, v = 0, pari = 1;
    void metti(float f, float Q) {
        f = std::clamp(f, 10.0f, 0.45f * SR);
        const float g = std::tan(std::numbers::pi_v<float> * f / SR);
        k = 1 / Q, a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
        pari = std::sqrt(3 * (0.5f * SR) / (0.5f * std::numbers::pi_v<float> * f / Q));
    }
    float operator()(float x) {
        const float w = x - v, p = a1 * u + a2 * w, q = v + a2 * u + a3 * w;
        u = 2 * p - u, v = 2 * q - v;
        return k * p;
    }
};
struct Lento {                               // un caso che cambia piano, valore efficace 1: si muove una volta a blocco
    float x = 0;
    float muovi(Rumore& r, float f) {
        const float k = std::min(1.0f, DUEPI * f * BLOCCO / SR);
        return x += -k * x + std::sqrt(6 * k * (1 - 0.5f * k)) * r();
    }
};

// Dalla sorgente alle orecchie: aria, testa, casco, e il ritardo fra un orecchio e l'altro
class Canale {
public:
    void mira(const Via& v) { via_ = v, pronto_ = pronto_ || (ora_ = v, true); }
    void passa(const float* x, float* s, float* d, int n) {
        const float kg = 1 - std::exp(-static_cast<float>(n) / (SR * 0.02f));
        std::array<float*, 2> dove{s, d};
        const float sc = ora_.scarto += kg * (via_.scarto - ora_.scarto);
        for (std::size_t o = 0; o < 2; ++o) {
            const float g0 = ora_.passa[o], g1 = g0 + kg * (via_.passa[o] - g0);
            ora_.passa[o] = g1, ora_.taglio[o] += kg * (via_.taglio[o] - ora_.taglio[o]);
            const float k = ora_.taglio[o] > 19000 ? 1.0f : polo(1.55f * ora_.taglio[o]);
            const float r = std::clamp((o ? sc : -sc) * SR, 0.0f, static_cast<float>(LINEA - 2 - BLOCCO)), giu = std::floor(r), fra = r - giu;
            const int ir = static_cast<int>(giu);
            float g = g0;
            const float dg = (g1 - g0) / static_cast<float>(n);
            for (int i = 0; i < n; ++i) {
                if (o == 0) linea_[static_cast<std::size_t>((w_ + i) & (LINEA - 1))] = x[i];
                const float a = linea_[static_cast<std::size_t>((w_ + i - ir) & (LINEA - 1))], b = linea_[static_cast<std::size_t>((w_ + i - ir - 1) & (LINEA - 1))];
                dove[o][i] += (g += dg) * p_[o](a + fra * (b - a), k);
            }
        }
        w_ = (w_ + n) & (LINEA - 1);
    }

private:
    static constexpr int LINEA = 128;
    Via via_, ora_;
    bool pronto_ = false;
    std::array<Passa2, 2> p_{};
    std::array<float, LINEA> linea_{};
    int w_ = 0;
};

}  // namespace kots
