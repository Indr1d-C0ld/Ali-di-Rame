#pragma once
// Gli attrezzi per costruire da vicino quello che l'osservatore ha sotto mano: blocchi smussati, pezzi torniti, tori, e di che roba sono fatti.

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

#include "grafica/corpo_cabina.hpp"
#include "grafica/modello.hpp"

namespace kots::officina {

inline std::size_t S(int i) { return static_cast<std::size_t>(i); }
enum class Ferro : std::uint8_t { brunito, filo, acciaio, traforo, feritoie, alette, legno, ottone, lamiera, fondelli, tela, piombo, cuoio, nero, vernice, assi, feltro, foglia, lino, persiane, rame, punta_rossa, calcio };
using Presa = CorpoInCabina::Presa;
enum Mobile : std::int16_t { ferma = 0, forcella, otturatore, scatola, coperchio, grilletto, manovella };      // il pezzo a cui appartiene un triangolo

inline double passo(double k, double a, double b) { const double t = std::clamp((k - a) / (b - a), 0.0, 1.0); return t * t * (3 - 2 * t); }

struct Officina {
    Modello& m;
    std::int16_t chi = 0, pezzo = 0;
    std::size_t da_ = 0;
    // tutto quello che si è aggiunto dall'ultima volta è di questa roba
    void fine(Ferro f) {
        for (; da_ < m.t.size(); ++da_) m.t[da_].stoffa = static_cast<std::uint8_t>(f), m.t[da_].chi = chi, m.t[da_].contorno = static_cast<std::int16_t>(pezzo % 250), m.t[da_].parte = 0;
        ++pezzo;
    }
    void faccia(std::initializer_list<V3> q, V3 n) {
        const int b = static_cast<int>(m.v.size());
        for (const V3& x : q) m.v.push_back({x, n});
        for (int i = 1; i + 1 < static_cast<int>(q.size()); ++i) m.t.push_back({{b, b + i, b + i + 1}, 0, Mat::arma});
    }
    // un blocco con gli spigoli smussati: lo spigolo consumato prende la luce, ed è quello che fa sembrare ferro il ferro
    void blocco(Ferro f, V3 c, V3 s, double b, Ferro orlo = Ferro::filo, V3 ax = {1, 0, 0}, V3 ay = {0, 1, 0}) {
        const V3 az = vett(ax, ay), e[3]{ax, ay, az};
        const double h[3]{s.x, s.y, s.z};
        for (int k = 0; k < 3; ++k)
            for (int g : {1, -1}) {
                const int i = (k + 1) % 3, j = (k + 2) % 3;
                const V3 o = c + e[k] * (g * h[k]), u = e[i] * (h[i] - b), w = e[j] * (h[j] - b);
                faccia({o - u - w, o + u - w, o + u + w, o - u + w}, e[k] * g);
            }
        fine(f), --pezzo;
        for (int k = 0; k < 3; ++k)            // dodici spigoli
            for (int g : {1, -1})
                for (int q : {1, -1}) {
                    const int i = (k + 1) % 3, j = (k + 2) % 3;
                    const V3 a = e[i] * (g * h[i]) + e[j] * (q * (h[j] - b)), d = e[i] * (g * (h[i] - b)) + e[j] * (q * h[j]), l = e[k] * (h[k] - b);
                    faccia({c + a - l, c + a + l, c + d + l, c + d - l}, unita(e[i] * g + e[j] * q));
                }
        for (int g : {1, -1})
            for (int q : {1, -1})
                for (int r : {1, -1}) {
                    const V3 x = e[0] * g, y = e[1] * q, z = e[2] * r;
                    faccia({c + x * h[0] + y * (h[1] - b) + z * (h[2] - b), c + x * (h[0] - b) + y * h[1] + z * (h[2] - b), c + x * (h[0] - b) + y * (h[1] - b) + z * h[2]}, unita(x + y + z));
                }
        fine(orlo);
    }
    // un pezzo tornito: distanza lungo l'asse e raggio, punto per punto
    void tornito(Ferro f, V3 a, V3 d, std::initializer_list<std::array<double, 2>> q, int n = 24, bool tappi = true) {
        d = unita(d);
        const std::array<double, 2>* p = nullptr;
        for (const auto& k : q) {
            if (p) m.tubo(0, Mat::arma, a + d * (*p)[0], a + d * k[0], std::max(1e-4, (*p)[1]), std::max(1e-4, k[1]), n, false);
            p = &k;
        }
        const V3 x = unita(std::abs(d.x) > 0.9 ? vett(d, {0, 0, 1}) : vett(d, {1, 0, 0})), y = vett(d, x);
        auto tappo = [&](const std::array<double, 2>& k, double g) {
            const int b = static_cast<int>(m.v.size());
            for (int i = 0; i < n; ++i) m.v.push_back({a + d * k[0] + (x * std::cos(2 * PI * i / n) + y * std::sin(2 * PI * i / n)) * k[1], d * g});
            for (int i = 1; i + 1 < n; ++i) m.t.push_back({{b, b + i, b + i + 1}, 0, Mat::arma});
        };
        if (tappi) tappo(*q.begin(), -1), tappo(*(q.end() - 1), 1);
        fine(f);
    }
    void cilindro(Ferro f, V3 a, V3 b, double r, int n = 16) { tornito(f, a, b - a, {{0, r}, {norma(b - a), r}}, n); }
    void toro(Ferro f, V3 c, V3 u, V3 w, double R, double r, int n = 48, double da = 0, double a = 2 * PI) {
        const V3 z = vett(u, w);
        m.griglia(0, Mat::arma, n, 8, [&](double p, double q) {
            const double g = da + (a - da) * p, h = 2 * PI * q;
            return c + (u * std::cos(g) + w * std::sin(g)) * (R + r * std::cos(h)) + z * (r * std::sin(h));
        }, true);
        fine(f);
    }
};

// Le armi intere, negli assi loro: x lungo la canna. a_mano: con impugnature, forcella, mirino e caricatore; senza: quella fissa, che spara col filo
void fai_revelli(Modello& m, double mirino, bool a_mano);
void fai_parabellum(Modello& m, double R);
void fai_schwarzlose(Modello& m, double mirino, bool a_mano);

}  // namespace kots::officina
