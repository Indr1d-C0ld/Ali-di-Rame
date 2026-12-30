#pragma once
// I pezzi che i due aerei a due travi hanno in comune: tubi curvi, aste profilate, ruote a raggi

#include "fabbrica.hpp"

namespace kots {

namespace pezzi { inline constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1}; }

struct Pezzi {
    Modello& m;

    // un cerchio di tubo con l'asse dove si vuole
    void cerchio(int parte, Mat mt, V3 c, V3 asse, double R, double r, int n = 26, double da = 0, double quanto = 1) {
        const V3 u = unita(std::abs(asse.x) > 0.8 ? vett(asse, pezzi::Z) : vett(asse, pezzi::X)), w = vett(asse, u);
        m.griglia(parte, mt, n, 6, [&](double p, double q) {
            const double g = 2 * PI * (da + quanto * p), h = 2 * PI * q, k = R + r * std::cos(h);
            return c + u * (k * std::cos(g)) + w * (k * std::sin(g)) + asse * (r * std::sin(h));
        }, true);
    }
    void curva(int parte, Mat mt, const std::vector<V3>& p, double r, int n = 7) {
        for (std::size_t i = 0; i + 1 < p.size(); ++i) m.tubo(parte, mt, p[i], p[i + 1], r, r, n, i == 0 || i + 2 == p.size());
        for (std::size_t i = 1; i + 1 < p.size(); ++i) m.ellissoide(parte, mt, p[i], {r, r, r}, 7, 5);
    }
    // un'asta profilata: larga lx nel verso del moto
    void asta(int parte, Mat mt, V3 giu, V3 su, double lx, double ly) {
        const V3 z = unita(su - giu), y = unita(vett(z, pezzi::X)), x = vett(y, z);
        const int tratti = std::max(2, static_cast<int>(norma(su - giu) / 0.25));
        m.griglia(parte, mt, 9, tratti, [&](double u, double q) {
            const double k = 0.62 + 0.38 * std::sin(PI * std::clamp(q, 0.02, 0.98));       // più grossa in mezzo, dove il carico la piega
            return giu + (su - giu) * q + x * (lx * k * std::cos(2 * PI * u)) + y * (ly * k * std::sin(2 * PI * u));
        });
        for (V3 p : {giu, su}) m.ellissoide(parte, Mat::metallo, p, {0.045, 0.030, 0.022}, 8, 5);
    }

    // una ruota a raggi, scoperta: copertone, cerchio, mozzo e raggi incrociati
    void ruota(int k, V3 c, double r, double largo) {
        m.griglia(k, Mat::gomma, 26, 7, [&](double u, double q) { const double g = 2 * PI * u, h = 2 * PI * q, R = r - largo + largo * std::cos(h); return c + V3{R * std::cos(g), largo * std::sin(h), R * std::sin(g)}; }, true);
        m.griglia(k, Mat::metallo, 26, 1, [&](double u, double q) { const double g = 2 * PI * u, R = r - 2 * largo + 0.006; return c + V3{R * std::cos(g), (2 * q - 1) * largo * 0.62, R * std::sin(g)}; });
        m.tubo(k, Mat::metallo, c - pezzi::Y * 0.075, c + pezzi::Y * 0.075, 0.034, 0.034, 9);
        for (int l : {1, -1})
            for (int i = 0; i < 18; ++i) {
                const double g = 2 * PI * (i + (l > 0 ? 0.0 : 0.5)) / 18, h = g + (i % 2 ? 0.55 : -0.55), R = r - 2 * largo;
                m.tubo(k, Mat::disco, c + V3{0.032 * std::cos(h), l * 0.066, 0.032 * std::sin(h)}, c + V3{R * std::cos(g), l * largo * 0.4, R * std::sin(g)}, 0.0026, 0.0026, 3, false);
            }
    }
};

}  // namespace kots
