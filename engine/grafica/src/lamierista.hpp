#pragma once
// Gli attrezzi di chi disegna un mezzo: scatole, travi, tubi, reti, solidi di tornio, ognuno attaccato al componente che lo porta.

#include <array>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "grafica/figura.hpp"

namespace kots {

struct Lamierista {
    const Mezzo& k;
    const SchedaMezzo& s;
    Modello m;
    int parte = 0;

    template <class F>
    void con(Stoffa st, bool nascosto, const F& f) {
        const std::size_t n = m.t.size();
        f();
        for (std::size_t i = n; i < m.t.size(); ++i) m.t[i].stoffa = static_cast<std::uint8_t>(st), m.t[i].scheletro = nascosto;
    }
    void box(Stoffa st, V3 c, V3 se, bool nas = false) { con(st, nas, [&] { m.scatola(parte, Mat::metallo, c, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, se); }); }
    void trave(Stoffa st, V3 a, V3 b, double largo, double alto, bool nas = false) {   // scatola fra due punti
        const V3 x = unita(b - a), y = unita(std::abs(x.z) > 0.95 ? V3{0, 1, 0} : vett({0, 0, 1}, x)), z = vett(x, y);
        con(st, nas, [&] { m.scatola(parte, Mat::metallo, (a + b) * 0.5, x, y, z, {norma(b - a) / 2, largo / 2, alto / 2}); });
    }
    void tubo(Stoffa st, V3 a, V3 b, double ra, double rb, int n = 8, bool nas = false) { con(st, nas, [&] { m.tubo(parte, Mat::metallo, a, b, ra, rb, n); }); }
    void rete(Stoffa st, int nu, int nv, const std::function<V3(double, double)>& f, bool rov = false, bool nas = false) { con(st, nas, [&] { m.griglia(parte, Mat::metallo, nu, nv, f, rov); }); }
    void palla(Stoffa st, V3 c, V3 se, int nu = 10, int nv = 6) { con(st, false, [&] { m.ellissoide(parte, Mat::metallo, c, se, nu, nv); }); }
    // solido di rivoluzione attorno a un asse
    void tornio(Stoffa st, V3 o, V3 asse, const std::vector<std::array<double, 2>>& prof, int n, bool nas = false) {
        const V3 z = unita(asse), x = unita(std::abs(z.z) > 0.9 ? vett(z, {0, 1, 0}) : vett(z, {0, 0, 1})), y = vett(z, x);
        for (std::size_t i = 0; i + 1 < prof.size(); ++i)   // un tratto per volta: gli spigoli restano vivi
            rete(st, n, 1, [&](double u, double w) {
                const double g = 2 * PI * u, h = misto(prof[i][0], prof[i + 1][0], w), r = std::max(1e-4, misto(prof[i][1], prof[i + 1][1], w));
                return o + z * h + (x * std::cos(g) + y * std::sin(g)) * r;
            }, false, nas);
    }
    void scegli(Organo t, int lato = 0, int ind = 0) {
        parte = k.trova(t, lato, ind);
        if (parte < 0) throw std::logic_error("nel mezzo manca un componente da disegnare: tipo " + std::to_string(static_cast<int>(t)) + ", lato " + std::to_string(lato) + ", indice " + std::to_string(ind));
    }
    const Componente& P() const { return k.pezzi[static_cast<std::size_t>(parte)]; }
};

Modello modello_blindata(const Mezzo& k);      // figura_blindata.cpp

}  // namespace kots
