// I tre mezzi, componente per componente, negli stessi assi della fisica. Misure prese dalla scheda; le forme sono disegno [S].

#include <stdexcept>

#include "grafica/figura.hpp"
#include "grafica/rumore.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }

struct Carrozziere {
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
    const Componente& P() const { return k.pezzi[S(parte)]; }

    void autotelaio() {
        const auto& d = s.misure;
        const double xa = d.passo / 2, xp = -xa, xm = d.x_muso, xc = xm - d.lunghezza, xw = xm - 1.12, L = d.larghezza / 2, zt = 0.74, xk = xw - 1.25;
        const bool itala = s.stile == "itala_x";
        for (int l : {1, -1}) {   // longheroni a C
            scegli(Organo::longherone, l);
            box(Stoffa::vernice, {(xm + xc) / 2, l * 0.42, zt}, {(xm - xc) / 2 - 0.05, 0.008, 0.085});
            for (int g : {1, -1}) box(Stoffa::vernice, {(xm + xc) / 2, l * 0.395, zt + g * 0.08}, {(xm - xc) / 2 - 0.05, 0.030, 0.007});
            // ganci di traino e mensole del cassone
            tubo(Stoffa::ferro, {xm - 0.06, l * 0.40, zt}, {xm + 0.12, l * 0.40, zt - 0.02}, 0.022, 0.016, 7);
            for (double x : {xp + 0.75, xp - 0.62}) trave(Stoffa::ferro, {x, l * 0.42, zt}, {x, l * 0.66, d.altezza_pianale - 0.10}, 0.05, 0.03);
        }
        scegli(Organo::telaio);
        for (double x : {xm - 0.10, xw - 0.10, xw - 1.35, xp + 0.55, xp - 0.60, xc + 0.10}) box(Stoffa::vernice, {x, 0, zt}, {0.035, 0.40, 0.055});
        tubo(Stoffa::ferro, {xm + 0.02, -0.30, 0.66}, {xm + 0.02, 0.30, 0.66}, 0.018, 0.018, 6);
        tubo(Stoffa::ferro, {xm - 0.03, 0, 0.62}, {xm + 0.17, 0, 0.62}, 0.020, 0.020, 7);   // innesto della manovella
        trave(Stoffa::ferro, {xm + 0.15, 0, 0.62}, {xm + 0.15, 0.0, 0.40}, 0.022, 0.022), tubo(Stoffa::razza, {xm + 0.13, 0, 0.40}, {xm + 0.29, 0, 0.40}, 0.018, 0.018, 7);

        // radiatore: la sagoma dice la marca
        scegli(Organo::radiatore);
        const double zr0 = 0.67, hr = itala ? 0.72 : 0.72, wr = itala ? 0.31 : 0.335;
        auto sagoma = [&](double u, double q) {   // giro completo della sagoma; q la restringe
            const double g = 2 * PI * u - PI / 2, c = std::cos(g), e = std::sin(g), n = itala ? 5.0 : (e > 0 ? 2.9 : 7.0), r = std::pow(std::pow(std::abs(c), n) + std::pow(std::abs(e), n), -1 / n);
            const double y = c * r * wr * q * (itala ? 1.0 : 1.0 - 0.10 * std::max(0.0, -e * r)), z = e * r * hr / 2 * q;
            return V3{0, y, zr0 + hr / 2 + z};
        };
        const V3 cr{0, 0, zr0 + hr / 2};
        rete(itala ? Stoffa::cuffia : Stoffa::cuffia, 36, 1, [&](double u, double w) { return sagoma(u, 1.0) + V3{xm - 0.12 + 0.13 * w, 0, 0}; }, true);
        rete(Stoffa::cuffia, 36, 2, [&](double u, double w) { return sagoma(u, 1.0 - 0.15 * w) + V3{xm + 0.01 + 0.014 * std::sin(PI * std::min(1.0, w * 1.2)), 0, 0}; }, true);
        rete(Stoffa::cuffia, 36, 1, [&](double u, double w) { return sagoma(u, 0.85) + V3{xm + 0.01 - 0.035 * w, 0, 0}; });
        rete(Stoffa::nucleo_radiatore, 36, 3, [&](double u, double w) { return cr + (sagoma(u, 0.86) - cr) * std::max(1e-3, 1 - w) + V3{xm - 0.022, 0, 0}; }, true);
        tornio(Stoffa::ottone, {xm - 0.06, 0, zr0 + hr - 0.01}, {0, 0, 1}, {{0, 0.045}, {0.03, 0.045}, {0.03, 0.058}, {0.055, 0.058}, {0.062, 0.030}, {0.062, 0.0}}, 12);

        // cofano: dalla sagoma del radiatore al cruscotto, due metà incernierate in cima
        auto profilo = [&](double u, double w) {   // u: 0 in basso … 1 in cima (metà sinistra)
            const V3 a = sagoma(0.25 + 0.0, 1.0);
            const double g = misto(-0.62, PI / 2, u), n0 = itala ? 5.0 : 2.9, c = std::cos(g), e = std::sin(g), r0 = std::pow(std::pow(std::abs(c), n0) + std::pow(std::abs(e), n0), -1 / n0);
            const V3 p0{0, c * r0 * wr * 0.985, zr0 + hr / 2 + e * r0 * hr / 2 * 0.985};
            const double n1 = itala ? 6.0 : 4.0, r1 = std::pow(std::pow(std::abs(c), n1) + std::pow(std::abs(e), n1), -1 / n1);
            const V3 p1{0, c * r1 * 0.40, 1.06 + e * r1 * 0.42};
            (void)a;
            return p0 + (p1 - p0) * w;
        };
        for (int l : {1, -1}) {
            scegli(Organo::cofano, l);
            rete(Stoffa::vernice, 14, 6, [&](double u, double w) { V3 p = profilo(u, w); return V3{xm - 0.12 - w * (xm - 0.12 - xw), l * p.y, p.z}; }, l < 0);
            tubo(Stoffa::ferro, {xm - 0.55, l * 0.375, 0.88}, {xm - 0.75, l * 0.385, 0.88}, 0.010, 0.010, 5);   // maniglia
        }
        scegli(Organo::motore);   // si vede quando il cofano non c'è più
        box(Stoffa::ghisa, {xm - 0.62, 0, 0.72}, {0.40, 0.15, 0.10}, true);
        for (int i = 0; i < 4; ++i) {
            const double x = xm - 0.34 - 0.185 * i;
            tubo(Stoffa::ghisa, {x, 0, 0.80}, {x, 0, 1.10}, 0.080, 0.080, 12, true), tubo(Stoffa::ferro, {x, 0, 1.10}, {x, 0, 1.15}, 0.022, 0.018, 7, true);
            tubo(Stoffa::ferro, {x, -0.08, 1.02}, {x, -0.17, 1.00}, 0.026, 0.026, 7, true);
            trave(Stoffa::razza, {x, 0.0, 1.16}, {x - 0.02, 0.10, 1.05}, 0.008, 0.008, true);
        }
        tubo(Stoffa::ferro, {xm - 0.26, -0.18, 1.00}, {xm - 0.98, -0.18, 0.98}, 0.038, 0.042, 9, true);
        tubo(Stoffa::ottone, {xm - 0.55, 0.14, 0.92}, {xm - 0.55, 0.14, 1.04}, 0.045, 0.040, 9, true), tubo(Stoffa::ottone, {xm - 0.40, 0.12, 0.98}, {xm - 0.75, 0.12, 0.98}, 0.020, 0.020, 7, true);
        box(Stoffa::ghisa, {xm - 0.88, 0.17, 0.80}, {0.09, 0.05, 0.07}, true);
        for (int i = 0; i < 4; ++i) {   // ventola
            const double g = PI / 4 + PI / 2 * i;
            trave(Stoffa::ferro, {xm - 0.18, 0.03 * std::cos(g), 0.98 + 0.03 * std::sin(g)}, {xm - 0.18, 0.21 * std::cos(g), 0.98 + 0.21 * std::sin(g)}, 0.055, 0.010, true);
        }

        scegli(Organo::cruscotto);
        rete(Stoffa::legno_verniciato, 14, 6, [&](double u, double w) { const double g = PI * u, c = std::cos(g), e = std::sin(g), r = std::pow(std::pow(std::abs(c), 6) + std::pow(e, 6), -1 / 6.0); return V3{xw + 0.012, c * r * 0.47 * w, 0.82 + (e * r * 0.72) * w}; });
        rete(Stoffa::legno_verniciato, 14, 6, [&](double u, double w) { const double g = PI * u, c = std::cos(g), e = std::sin(g), r = std::pow(std::pow(std::abs(c), 6) + std::pow(e, 6), -1 / 6.0); return V3{xw - 0.022, c * r * 0.47 * w, 0.82 + (e * r * 0.72) * w}; }, true);
        rete(Stoffa::legno_verniciato, 14, 1, [&](double u, double w) { const double g = PI * u, c = std::cos(g), e = std::sin(g), r = std::pow(std::pow(std::abs(c), 6) + std::pow(e, 6), -1 / 6.0); return V3{xw + 0.012 - 0.034 * w, c * r * 0.47, 0.82 + e * r * 0.72}; }, true);
        for (double y : {0.20, 0.05}) tornio(Stoffa::ottone, {xw - 0.022, y, 1.36}, {-1, 0, 0}, {{0, 0.045}, {0.03, 0.045}, {0.032, 0.0}}, 12);   // manometro dell'olio, rubinetti
        tubo(Stoffa::ferro, {xw + 0.06, -0.33, 0.95}, {xw - 0.38, -0.33, 1.52}, 0.022, 0.022, 8);   // piantone
        tubo(Stoffa::ferro, {xw - 0.35, -0.60, 0.92}, {xw - 0.52, -0.62, 1.42}, 0.012, 0.012, 6), tubo(Stoffa::razza, {xw - 0.52, -0.62, 1.42}, {xw - 0.555, -0.625, 1.53}, 0.018, 0.018, 7);   // freno a mano
        tubo(Stoffa::ferro, {xw - 0.42, -0.60, 0.92}, {xw - 0.40, -0.60, 1.30}, 0.012, 0.012, 6), palla(Stoffa::razza, {xw - 0.40, -0.60, 1.32}, {0.028, 0.028, 0.030}, 8, 5);
        tubo(Stoffa::ottone, {xw - 0.05, 0.56, 1.30}, {xw + 0.12, 0.60, 1.30}, 0.020, 0.055, 10), palla(Stoffa::gomma_piena, {xw - 0.10, 0.56, 1.30}, {0.05, 0.035, 0.035}, 8, 5);   // tromba

        scegli(Organo::volante);
        {
            const V3 c = P().cg, a = unita({-0.62, 0, 0.78}), y{0, 1, 0}, x = vett(y, a);
            rete(Stoffa::volantino, 26, 7, [&](double u, double w) { const double g = 2 * PI * u, h = 2 * PI * w; return c + (x * std::cos(g) + y * std::sin(g)) * (0.195 + 0.015 * std::cos(h)) + a * (0.015 * std::sin(h)); });
            for (int i = 0; i < 4; ++i) { const double g = PI / 4 + PI / 2 * i; trave(Stoffa::ferro, c - a * 0.02, c + (x * std::cos(g) + y * std::sin(g)) * 0.19, 0.022, 0.008); }
            tornio(Stoffa::ottone, c - a * 0.035, a, {{0, 0.035}, {0.035, 0.030}, {0.040, 0.0}}, 10);
        }
        for (std::size_t i = 0; i < k.pezzi.size(); ++i)
            if (k.pezzi[i].nome == "pedana") {
                parte = static_cast<int>(i);
                box(Stoffa::assito, {(xw + xk) / 2, 0, 0.905}, {(xw - xk) / 2, 0.64, 0.018}), rete(Stoffa::assito, 1, 1, [&](double u, double w) { return V3{misto(xw - 0.30, xw - 0.01, u), misto(-0.62, 0.62, w), 0.93 + 0.22 * u}; });
                for (double y : {-0.44, -0.24}) trave(Stoffa::ferro, {xw - 0.16, y, 1.06}, {xw - 0.24, y, 1.12}, 0.06, 0.012);
            }
        scegli(Organo::serbatoio);
        box(Stoffa::vernice, {xk + 0.28, 0, 1.08}, {0.20, 0.54, 0.145}), tornio(Stoffa::ottone, {xk + 0.42, 0.48, 1.16}, {1, 0, 0.6}, {{0, 0.03}, {0.08, 0.03}, {0.082, 0.0}}, 10);
        scegli(Organo::sedile);
        for (int j = 0; j < 3; ++j) rete(Stoffa::pelle_sedile, 8, 8, [&](double u, double w) { const double a = 2 * u - 1, b = 2 * w - 1; return V3{xk + 0.29 + 0.25 * a, (j - 1) * 0.415 + 0.205 * b, 1.27 + 0.085 * std::pow(std::max(0.0, (1 - std::pow(std::abs(a), 5)) * (1 - std::pow(std::abs(b), 5))), 0.35)}; });
        box(Stoffa::legno_verniciato, {xk + 0.29, 0, 1.245}, {0.26, 0.64, 0.025});
        scegli(Organo::sedile, 0, 1);
        for (int j = 0; j < 3; ++j) rete(Stoffa::pelle_sedile, 8, 8, [&](double u, double w) { const double a = 2 * u - 1, b = 2 * w - 1; return V3{xk + 0.02 + 0.07 * std::pow(std::max(0.0, (1 - std::pow(std::abs(a), 5)) * (1 - std::pow(std::abs(b), 5))), 0.35), (j - 1) * 0.415 + 0.205 * a, 1.58 + 0.24 * b}; });
        box(Stoffa::legno_verniciato, {xk + 0.005, 0, 1.56}, {0.018, 0.64, 0.27});
        for (int l : {1, -1}) box(Stoffa::legno_verniciato, {xk + 0.24, l * 0.645, 1.42}, {0.24, 0.015, 0.14});

        for (int l : {1, -1}) {
            scegli(Organo::parafango, l);   // lamiera curva sopra la ruota
            const double yc = l * d.carreggiata_a / 2, R = d.raggio_a + 0.11;
            for (int lato : {0, 1}) rete(Stoffa::vernice, 16, 3, [&](double u, double w) { const double g = misto(0.30, PI - 0.10, u); return V3{xa + R * std::cos(g) * 1.06, yc + (w - 0.5) * 0.26, d.raggio_a + (R + 0.012 * std::sin(PI * w)) * std::sin(g) - lato * 0.006}; }, lato == 1);
            for (double g : {0.9, 2.2}) trave(Stoffa::ferro, {xa + 0.45 * std::cos(g), l * 0.42, 0.72}, {xa + R * std::cos(g), yc - l * 0.05, d.raggio_a + R * std::sin(g) - 0.01}, 0.022, 0.012);
            for (std::size_t i = 0; i < k.pezzi.size(); ++i)
                if (k.pezzi[i].nome.starts_with("predellino") && k.pezzi[i].lato == l) {
                    parte = static_cast<int>(i);
                    box(Stoffa::assito, P().cg, {0.32, 0.13, 0.014}), box(Stoffa::ferro, P().cg + V3{0, l * 0.13, 0.004}, {0.32, 0.006, 0.020});
                    for (double x : {-0.24, 0.24}) trave(Stoffa::ferro, P().cg + V3{x, -l * 0.10, 0}, {P().cg.x + x, l * 0.44, zt - 0.03}, 0.025, 0.014);
                }
            scegli(Organo::faro, l);
            {
                const V3 c = P().cg;
                if (itala) {   // fari a petrolio squadrati
                    box(Stoffa::vernice, c, {0.075, 0.075, 0.085}), tornio(Stoffa::ottone, c + V3{0.075, 0, 0}, {1, 0, 0}, {{0, 0.070}, {0.022, 0.074}, {0.022, 0.060}}, 14), tornio(Stoffa::vetro_faro, c + V3{0.090, 0, 0}, {1, 0, 0}, {{0, 0.061}, {0.012, 0.030}, {0.014, 0.0}}, 14);
                    tornio(Stoffa::ferro, c + V3{0, 0, 0.085}, {0, 0, 1}, {{0, 0.045}, {0.03, 0.045}, {0.03, 0.055}, {0.045, 0.0}}, 10);
                } else {   // fari ad acetilene, tondi e grandi
                    tornio(Stoffa::ottone, c - V3{0.11, 0, 0}, {1, 0, 0}, {{0, 0.0}, {0.01, 0.055}, {0.06, 0.098}, {0.17, 0.112}, {0.185, 0.118}, {0.20, 0.118}, {0.20, 0.100}}, 18);
                    tornio(Stoffa::vetro_faro, c + V3{0.080, 0, 0}, {1, 0, 0}, {{0, 0.102}, {0.018, 0.060}, {0.024, 0.0}}, 16);
                    tornio(Stoffa::ottone, c + V3{-0.01, 0, 0.10}, {0, 0, 1}, {{0, 0.040}, {0.045, 0.040}, {0.045, 0.052}, {0.060, 0.0}}, 10);
                }
                trave(Stoffa::ferro, c - V3{0, 0, 0.10}, {xm - 0.10, l * 0.42, zt + 0.06}, 0.030, 0.014);
            }
        }
        scegli(Organo::cambio);
        box(Stoffa::ghisa, P().cg, {0.28, 0.16, 0.15}), tubo(Stoffa::ghisa, P().cg + V3{0.28, 0, 0.02}, {xm - 1.00, 0, 0.72}, 0.05, 0.14, 12), tubo(Stoffa::ferro, P().cg - V3{0.28, 0, 0}, {xp + 1.20, 0, 0.66}, 0.03, 0.03, 8);
        scegli(Organo::albero);
        tubo(Stoffa::ferro, P().cg - V3{0, 0.60, 0}, P().cg + V3{0, 0.60, 0}, 0.032, 0.032, 9), tornio(Stoffa::ghisa, P().cg - V3{0, 0.15, 0}, {0, 1, 0}, {{0, 0.06}, {0.05, 0.17}, {0.25, 0.17}, {0.30, 0.06}}, 14);
        scegli(Organo::marmitta);
        tubo(Stoffa::ferro, P().cg - V3{0.36, 0, 0}, P().cg + V3{0.36, 0, 0}, 0.085, 0.085, 12), tubo(Stoffa::ferro, P().cg + V3{0.36, 0, 0}, {xm - 1.02, -0.18, 0.62}, 0.028, 0.028, 7), tubo(Stoffa::ferro, P().cg - V3{0.36, 0, 0.02}, P().cg - V3{0.95, -0.10, 0.02}, 0.026, 0.026, 7);

        for (int a = 0; a < 2; ++a) {
            const double x = a == 0 ? xa : xp, r = a == 0 ? d.raggio_a : d.raggio_p, car = (a == 0 ? d.carreggiata_a : d.carreggiata_p) / 2, lg = (a == 0 ? d.largo_a : d.largo_p) / 2;
            scegli(Organo::assale, 0, a);
            if (a == 0) {   // a doppio T, più basso al centro
                for (int l : {1, -1}) trave(Stoffa::ferro, {x, 0, r - 0.09}, {x, l * 0.42, r - 0.09}, 0.055, 0.075), trave(Stoffa::ferro, {x, l * 0.42, r - 0.09}, {x, l * (car - lg - 0.02), r}, 0.055, 0.075), tubo(Stoffa::ferro, {x, l * (car - lg - 0.06), r - 0.09}, {x, l * (car - lg - 0.06), r + 0.10}, 0.030, 0.030, 8);
                tubo(Stoffa::ferro, {x - 0.19, -0.58, r - 0.03}, {x - 0.19, 0.58, r - 0.03}, 0.014, 0.014, 6);
            } else trave(Stoffa::ferro, {x, -car + lg, r}, {x, car - lg, r}, 0.075, 0.095);
            for (int l : {1, -1}) {
                scegli(Organo::balestra, l, a);
                const V3 c = P().cg;
                const double h = P().semi.x;
                for (int f = 0; f < 6; ++f) {   // foglie, sempre più corte
                    const double q = h * (1 - 0.145 * f);
                    for (int su : {0, 1}) rete(Stoffa::foglia, 10, 1, [&](double u, double w) { const double t = 2 * u - 1; return V3{c.x + q * t, c.y + (w - 0.5) * 0.07, c.z + 0.10 * (q / h) * (q / h) * t * t - 0.015 * f - su * 0.012 + 0.02}; }, su == 1);
                }
                box(Stoffa::ferro, c + V3{0, 0, -0.035}, {0.035, 0.045, 0.060});
                for (int g : {1, -1}) trave(Stoffa::ferro, c + V3{g * h, 0, 0.12}, c + V3{g * (h + 0.02), 0, 0.18}, 0.05, 0.03);
                scegli(Organo::ruota, l, a);
                ruota({x, l * car, r}, r, lg, l, a == 1);
                if (a == 1) {
                    scegli(Organo::catena, l);
                    const double y = P().cg.y, r1 = 0.095, r2 = 0.255, x1 = xp + 1.15, z1 = 0.66;
                    for (int g : {1, -1}) {   // i due rami, a maglie
                        const V3 A{x1, y, z1 + g * r1}, B{xp, y, r + g * r2};
                        for (int su : {0, 1}) rete(Stoffa::catena, 14, 1, [&](double u, double w) { const V3 p = A + (B - A) * u; return V3{p.x, y + (w - 0.5) * 0.034, p.z - (g < 0 ? 0.035 : 0.012) * std::sin(PI * u) + (su ? -0.012 : 0.012)}; }, su == 1);
                        for (int la : {1, -1}) rete(Stoffa::catena, 14, 1, [&](double u, double w) { const V3 p = A + (B - A) * u; return V3{p.x, y + la * 0.017, p.z - (g < 0 ? 0.035 : 0.012) * std::sin(PI * u) + (w - 0.5) * 0.024}; }, la < 0);
                    }
                    tornio(Stoffa::ferro, {x1, y - 0.014, z1}, {0, 1, 0}, {{0, 0.02}, {0, 0.09}, {0.028, 0.09}, {0.028, 0.02}}, 14);
                }
            }
        }
        if (s.cannone.c_e) piattaforma(xk - 0.08, xc, L, d.altezza_pianale, d.altezza_sponda);
        else if (s.sanita()) furgone(xk, xk - 0.08, xc, L, d.altezza_pianale, d.altezza_sponda);
        else cassone(xk, xk - 0.08, xc, L, d.altezza_pianale, d.altezza_sponda);
    }

    void ruota(V3 c, double r, double lg, int l, bool gemella) {
        const int n = 30;
        const double cer = r - 0.075, in = cer - 0.055;
        auto giro = [&](Stoffa st, const std::vector<std::array<double, 2>>& pr) {   // profilo in (y, raggio)
            for (std::size_t i = 0; i + 1 < pr.size(); ++i)
                rete(st, n, 1, [&](double u, double w) { const double g = 2 * PI * u, rr = misto(pr[i][1], pr[i + 1][1], w); return c + V3{rr * std::cos(g), misto(pr[i][0], pr[i + 1][0], w), rr * std::sin(g)}; });
        };
        if (gemella) {   // due gomme piene affiancate
            giro(Stoffa::gomma_piena, {{-lg, cer}, {-lg, r - 0.02}, {-lg + 0.02, r}, {-0.030, r}, {-0.012, r - 0.02}, {-0.012, cer}, {0.012, cer}, {0.012, r - 0.02}, {0.030, r}, {lg - 0.02, r}, {lg, r - 0.02}, {lg, cer}});
        } else giro(Stoffa::gomma_piena, {{-lg, cer}, {-lg, r - 0.018}, {-lg + 0.02, r}, {lg - 0.02, r}, {lg, r - 0.018}, {lg, cer}});
        giro(Stoffa::vernice, {{lg, cer}, {lg - 0.004, cer}, {lg - 0.004, in}, {-lg + 0.004, in}, {-lg + 0.004, cer}, {-lg, cer}});
        const int nr = s.misure.razze;
        for (int i = 0; i < nr; ++i) {   // razze d'acciaio fuso, rastremate
            const double g = 2 * PI * i / nr;
            const V3 e{std::cos(g), 0, std::sin(g)}, t{-std::sin(g), 0, std::cos(g)};
            const double lar = gemella ? 0.050 : 0.036, sp = gemella ? 0.045 : 0.030;
            for (int la : {1, -1}) {
                rete(Stoffa::vernice, 1, 3, [&](double u, double w) { return c + e * misto(0.08, in + 0.004, w) + t * ((u - 0.5) * lar * misto(1.25, 0.85, w)) + V3{0, la * sp * misto(1.2, 0.8, w), 0}; }, la > 0);
                rete(Stoffa::vernice, 1, 3, [&](double u, double w) { return c + e * misto(0.08, in + 0.004, w) + t * (la * 0.5 * lar * misto(1.25, 0.85, w)) + V3{0, (u - 0.5) * 2 * sp * misto(1.2, 0.8, w), 0}; }, la < 0);
            }
        }
        const double fu = gemella ? lg * 0.75 : lg + 0.03;
        tornio(Stoffa::ferro, c - V3{0, l * lg * 0.8, 0}, {0, static_cast<double>(l), 0}, {{0, 0.0}, {0, 0.10}, {lg * 0.8 + fu * 0.6, 0.095}, {lg * 0.8 + fu * 0.6, 0.066}, {lg * 0.8 + fu + 0.045, 0.058}, {lg * 0.8 + fu + 0.055, 0.0}}, 14);
        for (int i = 0; i < 6; ++i) {
            const double g = 2 * PI * i / 6;
            tubo(Stoffa::acciaio, c + V3{0.080 * std::cos(g), l * fu * 0.6, 0.080 * std::sin(g)}, c + V3{0.080 * std::cos(g), l * (fu * 0.6 + 0.018), 0.080 * std::sin(g)}, 0.011, 0.011, 5);
        }
        if (gemella) {   // la corona dentata, verso l'interno, e il tamburo del freno
            const double y0 = -l * (lg + 0.055);
            tornio(Stoffa::ferro, c + V3{0, y0, 0}, {0, static_cast<double>(l), 0}, {{0, 0.10}, {0, 0.24}, {0.022, 0.24}, {0.022, 0.10}}, 30);
            for (int i = 0; i < 30; ++i) { const double g = 2 * PI * i / 30; const V3 e{std::cos(g), 0, std::sin(g)}; trave(Stoffa::ferro, c + V3{0, y0 + l * 0.011, 0} + e * 0.235, c + V3{0, y0 + l * 0.011, 0} + e * 0.262, 0.018, 0.022); }
            tornio(Stoffa::ferro, c + V3{0, y0 + l * 0.022, 0}, {0, static_cast<double>(l), 0}, {{0, 0.19}, {0.05, 0.19}, {0.05, 0.10}}, 20);
        }
    }

    void mantice(double xk) {
        // il mantice sul posto di guida
        scegli(Organo::telone, 0, 10);
        const double xb = xk - 0.04, xf = xk + 1.05;
        auto mant = [&](double u, double w) {
            const double g = (u * 2 - 1), x = misto(xb, xf, w), y = -0.74 * g, orl = std::pow(std::abs(g), 5.0);
            return V3{x + 0.05 * orl * (w > 0.5 ? -1 : 0), y, 2.28 + 0.12 * std::sin(PI * std::min(1.0, 0.18 + w * 0.80)) - 0.17 * orl - 0.018 * (1 - std::abs(std::cos(3 * PI * w)))};
        };
        for (int su : {1, 0}) rete(Stoffa::tela_cerata, 16, 14, [&](double u, double w) { return mant(u, w) - V3{0, 0, su ? 0.0 : 0.010}; }, su == 0);
        rete(Stoffa::tela_cerata, 14, 6, [&](double u, double w) { return V3{xb - 0.02 * std::sin(PI * w), -0.72 * (2 * u - 1), misto(1.82, 2.22, w)}; }, true);
        for (double w : {0.03, 0.36, 0.69, 0.98})
            for (int l : {1, -1}) {
                const V3 p = mant(l > 0 ? 0.03 : 0.97, w);
                trave(Stoffa::centina, {misto(xk + 0.10, xk + 0.20, w), l * 0.665, 1.52}, p - V3{0, 0, 0.012}, 0.022, 0.016);
            }
        for (int l : {1, -1}) trave(Stoffa::cuoio, mant(l > 0 ? 0.06 : 0.94, 1.0), {xk + 1.62, l * 0.40, 0.98}, 0.020, 0.006);   // cinghie tese ai longheroni
    }
    void furgone(double xk, double x0, double xc, double L, double z, double h) {      // la cassa chiusa dell'ambulanza
        scegli(Organo::pianale);
        box(Stoffa::assito, {(x0 + xc) / 2, 0, z - 0.018}, {(x0 - xc) / 2, L, 0.020});
        for (int i = 0; i < 5; ++i) box(Stoffa::centina, {misto(x0 - 0.15, xc + 0.15, i / 4.0), 0, z - 0.075}, {0.030, L - 0.04, 0.038});
        for (int l : {1, -1}) {
            scegli(Organo::sponda, l);
            box(Stoffa::furgone, {(x0 + xc) / 2, l * (L - 0.02), z + h / 2}, {(x0 - xc) / 2, 0.016, h / 2});
            for (double x : {x0 - 0.02, xc + 0.02}) box(Stoffa::legno_verniciato, {x, l * (L + 0.002), z + h / 2}, {0.022, 0.012, h / 2});      // i montanti d'angolo
            box(Stoffa::ferro, {(x0 + xc) / 2, l * (L + 0.006), z + 0.02}, {(x0 - xc) / 2, 0.008, 0.022});
        }
        scegli(Organo::sponda, 0, 1);
        box(Stoffa::furgone, {x0 - 0.02, 0, z + h / 2}, {0.016, L - 0.036, h / 2});
        scegli(Organo::sponda, 0, 2);
        box(Stoffa::furgone, {xc + 0.02, 0, z + h / 2}, {0.016, L - 0.036, h / 2});
        tubo(Stoffa::ferro, {xc - 0.010, 0.07, z + 0.40}, {xc - 0.010, 0.07, z + h - 0.25}, 0.010, 0.010, 6);                               // il catenaccio
        for (double y : {-0.46, 0.46}) trave(Stoffa::ferro, {xc + 0.05, y, z - 0.06}, {xc - 0.10, y, z - 0.42}, 0.04, 0.016);
        box(Stoffa::assito, {xc - 0.14, 0, z - 0.43}, {0.13, 0.52, 0.018});                                                                  // il predellino
        scegli(Organo::sponda, 0, 3);
        for (int su : {1, 0}) rete(Stoffa::furgone, 10, 12, [&](double u, double w) { const double y = 2 * u - 1; return V3{misto(x0 + 0.05, xc - 0.05, w), -(L + 0.03) * y, z + h + (su ? 0.105 : 0.02) - 0.055 * y * y}; }, su == 0);
        for (int l : {1, -1}) box(Stoffa::legno_verniciato, {(x0 + xc) / 2, l * (L + 0.03), z + h + 0.018}, {(x0 - xc) / 2 + 0.05, 0.012, 0.030}), box(Stoffa::legno_verniciato, {l > 0 ? x0 + 0.05 : xc - 0.05, 0, z + h + 0.035}, {0.012, L + 0.03, 0.045});
        for (int l : {1, -1}) for (int i = 0; i < 4; ++i) { const double x = misto(x0 - 0.2, xc + 0.2, i / 3.0); tubo(Stoffa::ferro, {x, l * (L - 0.10), z + h + 0.03}, {x, l * (L - 0.10), z + h + 0.19}, 0.009, 0.009, 6); }
        for (int l : {1, -1}) tubo(Stoffa::ferro, {x0 - 0.2, l * (L - 0.10), z + h + 0.19}, {xc + 0.2, l * (L - 0.10), z + h + 0.19}, 0.009, 0.009, 6);         // la ringhiera del portapacchi
        for (int i = 0; i < 4; ++i) {
            scegli(Organo::sedile, 0, 2 + i);
            const V3 c = P().cg, q = P().semi;
            for (int l : {1, -1}) tubo(Stoffa::centina, c + V3{q.x + 0.06, l * 0.27, 0}, c + V3{-q.x - 0.03, l * 0.27, 0}, 0.018, 0.018, 7);
            rete(Stoffa::tela_cerata, 6, 6, [&](double u, double w) { return c + V3{(q.x - 0.10) * (1 - 2 * u), 0.26 * (1 - 2 * w), -0.05 * std::sin(PI * w)}; });
        }
        mantice(xk);
    }

    void cassone(double xk, double x0, double xc, double L, double z, double h) {
        scegli(Organo::pianale);
        box(Stoffa::assito, {(x0 + xc) / 2, 0, z - 0.018}, {(x0 - xc) / 2, L, 0.020});
        for (int i = 0; i < 6; ++i) box(Stoffa::centina, {misto(x0 - 0.15, xc + 0.15, i / 5.0), 0, z - 0.075}, {0.030, L - 0.04, 0.038});
        for (int l : {1, -1}) {
            scegli(Organo::sponda, l);
            box(Stoffa::assito, {(x0 + xc) / 2, l * (L - 0.02), z + h / 2}, {(x0 - xc) / 2, 0.016, h / 2});
            for (int i = 0; i < 5; ++i) box(Stoffa::ferro, {misto(x0 - 0.06, xc + 0.06, i / 4.0), l * (L + 0.003), z + h / 2 - 0.02}, {0.022, 0.010, h / 2 + 0.05});   // montanti con i ganci
            for (int i = 0; i < 8; ++i) tubo(Stoffa::ferro, {misto(x0 - 0.25, xc + 0.25, i / 7.0), l * (L + 0.002), z + h - 0.16}, {misto(x0 - 0.25, xc + 0.25, i / 7.0), l * (L + 0.035), z + h - 0.13}, 0.008, 0.008, 5);
        }
        for (int j : {1, 2}) {
            scegli(Organo::sponda, 0, j);
            const double x = j == 1 ? x0 - 0.02 : xc + 0.02;
            box(Stoffa::assito, {x, 0, z + h / 2}, {0.016, L - 0.036, h / 2});
            for (double y : {-0.55, 0.0, 0.55}) box(Stoffa::ferro, {x + (j == 1 ? 0.018 : -0.018), y, z + h / 2 - 0.02}, {0.006, 0.022, h / 2 + 0.03});
            if (j == 2) box(Stoffa::targa, {x - 0.028, 0.28, z + 0.13}, {0.004, 0.20, 0.060});
        }
        const double alto = 1.62;
        auto volta = [&](double a) {   // il profilo della volta: 0 fondo sinistra, 1 fondo destra
            const double q = 2 * a - 1, y0 = L - 0.045;
            if (std::abs(q) > 0.42) { const double t = (std::abs(q) - 0.42) / 0.58; return V3{0, (q < 0 ? 1 : -1) * (y0 + 0.015 * t), z + misto(1.27, h - 0.10, t)}; }
            const double g = q / 0.42 * PI / 2;
            return V3{0, -y0 * std::sin(g) * (0.55 + 0.45 * std::abs(std::sin(g))) - 0 * y0, z + 1.27 + (alto - 1.27) * std::pow(std::max(0.0, std::cos(g)), 0.75)};
        };
        for (int i = 0; i < 5; ++i) {
            scegli(Organo::centina, 0, i);
            const double x = P().cg.x;
            for (int j = 0; j < 18; ++j) {
                const V3 a = volta(j / 18.0), b = volta((j + 1) / 18.0);
                trave(Stoffa::centina, V3{x, a.y * 0.975, a.z - 0.022}, V3{x, b.y * 0.975, b.z - 0.022}, 0.032, 0.020);
            }
        }
        for (int i = 0; i < 4; ++i)
            for (int l : {1, 0, -1}) {
                scegli(Organo::telone, l, i);
                const double xa = P().cg.x + P().semi.x, xb = P().cg.x - P().semi.x, a0 = l > 0 ? 0.0 : l == 0 ? 0.29 : 0.71, a1 = l > 0 ? 0.29 : l == 0 ? 0.71 : 1.0;
                for (int su : {1, 0})
                    rete(Stoffa::tela_cerata, 12, 10, [&](double u, double w) {
                        const double a = misto(a0, a1, u), t = 2 * w - 1, cala = 0.030 * (1 - t * t) * (a > 0.29 && a < 0.71 ? 1.3 : 0.7);   // fra due centine la tela si insella
                        const V3 p = volta(a), c{0, 0, z + 0.95}, d = unita(p - c);
                        const double lembo = (a < 0.03 || a > 0.97) ? 0.012 * std::sin(w * 40) : 0;
                        return V3{misto(xa + (i == 0 ? 0.10 : 0.004), xb - (i == 3 ? 0.10 : 0.004), w), p.y, p.z + lembo} + V3{0, d.y, d.z} * (0.012 - cala - (su ? 0.0 : 0.008));
                    }, su == 0);
                if (l == 0 && i == 3)   // il lembo posteriore arrotolato
                    for (int j = 0; j < 8; ++j) { const V3 a = volta(misto(0.28, 0.72, j / 8.0)), b = volta(misto(0.28, 0.72, (j + 1) / 8.0)); tubo(Stoffa::tela_cerata, {xb - 0.07, a.y * 0.95, a.z - 0.07}, {xb - 0.07, b.y * 0.95, b.z - 0.07}, 0.045, 0.045, 7); }
            }
        mantice(xk);
        for (std::size_t i = 0; i < k.pezzi.size(); ++i) {
            const auto& p = k.pezzi[i];
            parte = static_cast<int>(i);
            if (p.tipo == Organo::sedile && p.indice == 2) {
                for (double y : {-0.09, 0.09}) box(Stoffa::assito, p.cg + V3{0, y, 0}, {p.semi.x, 0.075, 0.016});
                for (int j = 0; j < 4; ++j) box(Stoffa::centina, {p.cg.x + p.semi.x * (j - 1.5) / 1.7, p.cg.y, z + 0.21}, {0.025, 0.13, 0.205});
            }
            if (p.tipo == Organo::carico) casse(p.cg, p.semi, p.indice);
        }
    }
    void casse(V3 c, V3 se, int n) {
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 2; ++i) {
                const V3 o = c + V3{0.012 * ((n * 7 + j * 3 + i) % 3 - 1), (i - 0.5) * se.y, (j - 0.5) * se.z};
                box(Stoffa::cassa, o, {se.x * 0.95, se.y / 2 - 0.012, se.z / 2 - 0.006});
                for (int g : {1, -1}) box(Stoffa::cassa, o + V3{se.x * 0.97, g * se.y * 0.28, 0}, {0.012, 0.025, se.z / 2 - 0.004}), rete(Stoffa::sacco, 6, 3, [&](double u, double w) { const double a = PI * u, b = 2 * PI * w; return o + V3{-se.x * 0.95 * g - g * (0.02 + 0.030 * std::sin(a)) , 0.07 * std::cos(a), 0.010 * std::sin(b) + 0.02}; });
            }
    }

    void piattaforma(double x0, double xc, double L, double z, double h) {
        scegli(Organo::pianale);
        box(Stoffa::assito, {(x0 + xc) / 2, 0, z - 0.018}, {(x0 - xc) / 2, L, 0.020});
        for (int i = 0; i < 6; ++i) box(Stoffa::vernice, {misto(x0 - 0.15, xc + 0.15, i / 5.0), 0, z - 0.085}, {0.028, L - 0.02, 0.045});
        for (int l : {1, -1}) {
            box(Stoffa::ferro, {(x0 + xc) / 2, l * (L + 0.004), z - 0.035}, {(x0 - xc) / 2, 0.006, 0.040});
            scegli(Organo::sponda, l);
            const auto& p = P();
            box(Stoffa::assito, p.cg, {p.semi.x, p.semi.y - 0.01, 0.016});
            for (int i = 0; i < 5; ++i) {
                const double x = p.cg.x + p.semi.x * 0.92 * (i - 2) / 2;
                box(Stoffa::ferro, {x, p.cg.y, z - 0.054}, {0.020, p.semi.y, 0.006}), trave(Stoffa::ferro, {x, l * (L + h - 0.06), z - 0.06}, {x, l * (L - 0.05), z - 0.34}, 0.022, 0.014);
            }
            for (int a = 0; a < 2; ++a) {
                scegli(Organo::martinetto, l, a);
                const V3 c = P().cg;
                tornio(Stoffa::ferro, {c.x, c.y, 0}, {0, 0, 1}, {{0, 0.0}, {0, 0.15}, {0.030, 0.15}, {0.045, 0.06}, {0.10, 0.032}, {0.40, 0.032}}, 12);
                tornio(Stoffa::vernice, {c.x, c.y, 0.36}, {0, 0, 1}, {{0, 0.034}, {0, 0.058}, {0.34, 0.058}, {0.36, 0.035}, {0.42, 0.035}, {0.42, 0.0}}, 12);
                trave(Stoffa::vernice, {c.x, c.y, 0.62}, {c.x, l * 0.42, 0.74}, 0.09, 0.07), tubo(Stoffa::ferro, {c.x - 0.14, c.y + l * 0.03, 0.80}, {c.x + 0.14, c.y + l * 0.03, 0.80}, 0.010, 0.010, 6);
            }
        }
        for (int j = 0; j < 2; ++j) {   // riservette: armadi di lamiera con i fondelli in vista
            scegli(Organo::riservetta, 0, j);
            const auto& p = P();
            const double g = j == 0 ? -1 : 1;   // si aprono verso il pezzo
            box(Stoffa::vernice, p.cg, {p.semi.x - 0.03, p.semi.y, p.semi.z});
            const int nc = 13, nr = 4;
            for (int r = 0; r < nr; ++r)
                for (int c = 0; c < nc; ++c) {
                    const V3 o{p.cg.x + g * (p.semi.x - 0.03), p.cg.y + (c - (nc - 1) / 2.0) * p.semi.y * 1.86 / nc, p.cg.z + (r - (nr - 1) / 2.0) * p.semi.z * 1.86 / nr};
                    tornio(Stoffa::bossolo, o, {g, 0, 0}, {{0, 0.040}, {0.014, 0.043}, {0.018, 0.043}, {0.018, 0.010}, {0.015, 0.0}}, 9);
                }
            for (int l : {1, -1}) box(Stoffa::vernice, {p.cg.x + g * p.semi.x * 0.92, p.cg.y + l * (p.semi.y - 0.008), p.cg.z}, {0.05, 0.008, p.semi.z});
            box(Stoffa::vernice, {p.cg.x + g * 0.03, p.cg.y, p.cg.z + p.semi.z + 0.012}, {p.semi.x - 0.02, p.semi.y + 0.004, 0.012});
        }
        cannone(z);
    }

    void volantino(V3 c, double r) {   // gira attorno a y
        rete(Stoffa::volantino, 20, 6, [&](double u, double w) { const double g = 2 * PI * u, h = 2 * PI * w; return c + V3{(r + 0.011 * std::cos(h)) * std::cos(g), 0.011 * std::sin(h), (r + 0.011 * std::cos(h)) * std::sin(g)}; });
        for (int i = 0; i < 3; ++i) { const double g = 2 * PI * i / 3; trave(Stoffa::volantino, c, c + V3{r * std::cos(g), 0, r * std::sin(g)}, 0.014, 0.014); }
        const double l = c.y > 0 ? 1 : -1;
        tubo(Stoffa::volantino, c + V3{r, 0, 0}, c + V3{r, l * 0.075, 0}, 0.013, 0.015, 7);
    }
    void cannone(double z) {
        const auto& c = s.cannone;
        const V3 Q = k.art.perno;
        const bool au = c.bronzo;
        scegli(Organo::suola);
        tornio(Stoffa::vernice, {Q.x, 0, z}, {0, 0, 1}, {{0, 0.48}, {0.045, 0.48}, {0.060, 0.45}, {0.060, 0.0}}, 26);
        for (int i = 0; i < 12; ++i) { const double g = 2 * PI * i / 12; tubo(Stoffa::acciaio, {Q.x + 0.42 * std::cos(g), 0.42 * std::sin(g), z + 0.055}, {Q.x + 0.42 * std::cos(g), 0.42 * std::sin(g), z + 0.080}, 0.020, 0.018, 6); }
        scegli(Organo::piedistallo);
        const double hp = Q.z - 0.52;
        if (au) {   // tronco di cono alto con otto nervature
            tornio(Stoffa::vernice, {Q.x, 0, z + 0.06}, {0, 0, 1}, {{0, 0.33}, {0.04, 0.33}, {0.10, 0.25}, {hp - z - 0.14, 0.17}, {hp - z - 0.10, 0.24}, {hp - z - 0.04, 0.24}}, 22);
            for (int i = 0; i < 8; ++i) { const double g = 2 * PI * (i + 0.5) / 8; const V3 e{std::cos(g), std::sin(g), 0}; for (int f : {1, -1}) rete(Stoffa::vernice, 1, 3, [&](double u, double w) { return V3{Q.x, 0, z + 0.07} + e * misto(0.16, 0.40 - 0.23 * std::sqrt(w), u) + V3{-e.y, e.x, 0} * (f * 0.010) + V3{0, 0, w * (hp - z - 0.22)}; }, f < 0); }
        } else {   // colonna tozza, bullonata
            tornio(Stoffa::vernice, {Q.x, 0, z + 0.06}, {0, 0, 1}, {{0, 0.36}, {0.05, 0.36}, {0.07, 0.27}, {hp - z - 0.20, 0.23}, {hp - z - 0.18, 0.29}, {hp - z - 0.04, 0.29}}, 22);
            for (int i = 0; i < 10; ++i) { const double g = 2 * PI * i / 10; tubo(Stoffa::acciaio, {Q.x + 0.315 * std::cos(g), 0.315 * std::sin(g), z + 0.105}, {Q.x + 0.315 * std::cos(g), 0.315 * std::sin(g), z + 0.128}, 0.016, 0.014, 6); }
        }
        scegli(Organo::affusto);
        tornio(Stoffa::vernice, {Q.x, 0, hp + 0.02}, {0, 0, 1}, {{0, 0.0}, {0, 0.27}, {0.055, 0.27}, {0.075, 0.23}, {0.075, 0.0}}, 24);
        for (int l : {1, -1}) {   // le due orecchioniere
            for (int f : {0, 1}) {
                const double y = l * (0.150 + 0.028 * f);
                rete(Stoffa::vernice, 8, 6, [&](double u, double w) {
                    const double za = hp + 0.09, zb = Q.z + 0.085, t = w, zz = misto(za, zb, t), mz = misto(0.26, 0.085, std::pow(t, 0.8)), xo = misto(-0.04, 0.0, t);
                    const double cima = t > 0.75 ? std::sqrt(std::max(0.0, 1 - std::pow((t - 0.75) / 0.25, 2))) : 1.0;
                    return V3{Q.x + xo + (2 * u - 1) * mz * cima, y, zz};
                }, (f == 0) == (l > 0));
            }
            rete(Stoffa::vernice, 1, 6, [&](double u, double w) { const double t = w, mz = misto(0.26, 0.085, std::pow(t, 0.8)); return V3{Q.x + misto(-0.04, 0, t) - mz, l * (0.150 + 0.028 * u), misto(hp + 0.09, Q.z + 0.03, t)}; }, l < 0);
            rete(Stoffa::vernice, 1, 6, [&](double u, double w) { const double t = w, mz = misto(0.26, 0.085, std::pow(t, 0.8)); return V3{Q.x + misto(-0.04, 0, t) + mz, l * (0.150 + 0.028 * u), misto(hp + 0.09, Q.z + 0.03, t)}; }, l > 0);
            tornio(Stoffa::acciaio, {Q.x, l * 0.13, Q.z}, {0, static_cast<double>(l), 0}, {{0, 0.055}, {0.065, 0.055}, {0.068, 0.030}, {0.068, 0.0}}, 14);
        }
        box(Stoffa::ghisa, {Q.x - 0.05, 0.25, Q.z - 0.22}, {0.075, 0.075, 0.075}), tubo(Stoffa::ferro, {Q.x - 0.16, 0.28, Q.z - 0.20}, {Q.x - 0.16, 0.40, Q.z - 0.20}, 0.014, 0.014, 7);
        box(Stoffa::ghisa, {Q.x + 0.10, -0.25, Q.z - 0.26}, {0.070, 0.070, 0.085}), tubo(Stoffa::ferro, {Q.x + 0.10, -0.28, Q.z - 0.24}, {Q.x + 0.10, -0.40, Q.z - 0.24}, 0.014, 0.014, 7);
        tubo(Stoffa::ferro, {Q.x + 0.10, -0.25, Q.z - 0.34}, {Q.x + 0.10, -0.25, hp + 0.06}, 0.020, 0.020, 8);
        scegli(Organo::volantino, 1, 0), volantino(P().cg, 0.10);
        scegli(Organo::volantino, -1, 1), volantino(P().cg, 0.10);

        scegli(Organo::culla);
        const double zc = P().cg.z - Q.z;
        rete(Stoffa::vernice, 12, 8, [&](double u, double w) { const double g = PI * u + PI, x = misto(-0.55, 1.12, w); return V3{Q.x + x, 0.115 * std::cos(g), Q.z + 0.02 + zc * 0.4 + 0.125 * std::sin(g) * (w > 0.9 ? 0.9 : 1.0)}; });   // truogolo
        for (int l : {1, -1}) box(Stoffa::vernice, {Q.x + 0.285, l * 0.112, Q.z - 0.012}, {0.835, 0.012, 0.028});
        for (double x : {-0.50, 0.30, 1.08}) rete(Stoffa::vernice, 14, 1, [&](double u, double w) { const double g = PI * u + PI; return V3{Q.x + x + 0.045 * (w - 0.5), 0.128 * std::cos(g), Q.z + 0.02 + zc * 0.4 + 0.137 * std::sin(g)}; });
        {   // l'arco dentato dell'elevazione
            for (int f : {1, -1}) rete(Stoffa::ferro, 14, 1, [&](double u, double w) { const double g = misto(-2.75, -0.95, u), r = misto(0.24, 0.31, w); return V3{Q.x + r * std::cos(g), 0.135 + f * 0.010, Q.z + r * std::sin(g)}; }, f > 0);
            rete(Stoffa::catena, 14, 1, [&](double u, double w) { const double g = misto(-2.75, -0.95, u); return V3{Q.x + 0.31 * std::cos(g), 0.125 + 0.020 * w, Q.z + 0.31 * std::sin(g)}; });
        }
        scegli(Organo::ricuperatore);
        if (au) {   // sotto la culla: un cilindro solo, grosso
            tornio(Stoffa::vernice, {Q.x - 0.42, 0, P().cg.z}, {1, 0, 0}, {{0, 0.0}, {0, 0.075}, {1.44, 0.075}, {1.46, 0.055}, {1.46, 0.0}}, 16);
            tubo(Stoffa::acciaio, {Q.x - 0.42, 0, P().cg.z}, {Q.x - 0.52, 0, P().cg.z}, 0.022, 0.022, 8);
        } else   // sopra la canna: due cilindri gemelli
            for (int l : {1, -1}) {
                tornio(Stoffa::vernice, {Q.x - 0.42, l * 0.058, P().cg.z}, {1, 0, 0}, {{0, 0.0}, {0, 0.050}, {1.36, 0.050}, {1.38, 0.036}, {1.38, 0.0}}, 13);
                tornio(Stoffa::ottone, {Q.x + 0.96, l * 0.058, P().cg.z}, {1, 0, 0}, {{0, 0.026}, {0.025, 0.026}, {0.027, 0.0}}, 8);
            }
        if (!au) for (double x : {-0.36, 0.25, 0.86}) box(Stoffa::vernice, {Q.x + x, 0, P().cg.z - 0.045}, {0.022, 0.118, 0.055});

        scegli(Organo::canna);
        const Stoffa can = au ? Stoffa::bronzo : Stoffa::vernice;
        const double cal = c.calibro / 2, x0 = -0.50, x1 = c.canna - 0.72;
        const V3 o{Q.x, 0, Q.z + 0.03};
        if (au) tornio(can, o, {1, 0, 0}, {{x0, 0.112}, {x0 + 0.42, 0.108}, {x0 + 0.44, 0.098}, {x0 + 0.95, 0.090}, {x0 + 0.97, 0.082}, {x1 - 0.20, 0.060}, {x1 - 0.16, 0.074}, {x1 - 0.06, 0.077}, {x1, 0.068}, {x1, cal}}, 22);
        else tornio(can, o, {1, 0, 0}, {{x0, 0.105}, {x0 + 0.70, 0.102}, {x0 + 0.72, 0.086}, {x1 - 0.10, 0.060}, {x1 - 0.095, 0.070}, {x1, 0.070}, {x1, cal}}, 22);
        tornio(Stoffa::acciaio, o + V3{x1, 0, 0}, {-1, 0, 0}, {{0.001, cal}, {0.10, cal * 0.98}, {0.12, 0.0}}, 14);   // l'anima
        scegli(Organo::otturatore);
        const double bx = -0.72;
        for (int g : {1, -1}) box(au ? Stoffa::bronzo : Stoffa::acciaio, o + V3{bx + 0.11, 0, g * 0.088}, {0.115, 0.118, 0.030});   // il blocco ha la feritoia del cuneo
        box(au ? Stoffa::bronzo : Stoffa::acciaio, o + V3{bx + 0.205, 0, 0}, {0.022, 0.118, 0.060});
        box(Stoffa::ferro, o + V3{bx + 0.10, 0, 0}, {0.075, 0.112, 0.057});       // il cuneo: scorre a destra (lo muove la posa)
        trave(Stoffa::ferro, o + V3{bx + 0.09, -0.10, 0.03}, o + V3{bx + 0.09, -0.235, 0.075}, 0.022, 0.018), palla(Stoffa::ferro, o + V3{bx + 0.09, -0.24, 0.078}, {0.022, 0.022, 0.022}, 8, 5);
        scegli(Organo::mirino);
        {
            const V3 g = P().cg;
            trave(Stoffa::ferro, {g.x, 0.13, Q.z + 0.05}, {g.x, g.y, g.z - 0.06}, 0.030, 0.030), box(Stoffa::ghisa, g - V3{0, 0, 0.04}, {0.055, 0.034, 0.040});
            tubo(Stoffa::ferro, g + V3{-0.13, 0, 0.035}, g + V3{0.13, 0, 0.035}, 0.021, 0.026, 11), tubo(Stoffa::gomma_piena, g + V3{-0.165, 0, 0.035}, g + V3{-0.13, 0, 0.035}, 0.028, 0.022, 11);
            tornio(Stoffa::vetro_faro, g + V3{0.13, 0, 0.035}, {1, 0, 0}, {{0, 0.022}, {0.004, 0.0}}, 9), tornio(Stoffa::ottone, g + V3{0.01, 0.034, -0.04}, {0, 1, 0}, {{0, 0.045}, {0.014, 0.045}, {0.014, 0.0}}, 14);
        }
    }

    void piazzola() {
        const double R = s.misure.raggio_piazzola;
        parte = k.trova("piattaforma");
        for (int i = 0; i < 9; ++i) box(Stoffa::piattaforma, {0, (i - 4) * 0.212, 0.075}, {std::sqrt(std::max(0.1, 1.02 * 1.02 - std::pow((std::abs(i - 4) - 0.2) * 0.212, 2))), 0.100, 0.026});
        for (double x : {-0.55, 0.55}) box(Stoffa::piattaforma, {x, 0, 0.025}, {0.10, 0.90, 0.026});
        for (std::size_t j = 0; j < k.pezzi.size(); ++j) {
            const auto& p = k.pezzi[j];
            parte = static_cast<int>(j);
            if (p.tipo == Organo::sacchi) {
                const double g = std::atan2(p.cg.y, p.cg.x), arco = 2 * PI / 16;
                Casuale c(static_cast<std::uint64_t>(p.indice) * 91 + 7);
                const int file = 5;
                for (int f = 0; f < file; ++f)
                    for (int d = 0; d < (f < 3 ? 2 : 1); ++d)   // due file affiancate in basso
                        for (int i = 0; i < 2; ++i) {
                            const double a = g + arco * ((i - 0.5) * 0.52 + (f % 2 ? 0.26 : 0.0) - 0.06) + c.uniforme(-0.012, 0.012), r = R - 0.12 + 0.30 * d + (f >= 3 ? 0.12 : 0) + c.uniforme(-0.02, 0.02), zz = 0.085 + 0.150 * f;
                            const V3 o{r * std::cos(a), r * std::sin(a), zz}, x{-std::sin(a), std::cos(a), c.uniforme(-0.05, 0.05)}, y{std::cos(a), std::sin(a), 0};
                            const double gonfio = c.uniforme(0.92, 1.05);
                            rete(Stoffa::sacco, 12, 7, [&](double u, double w) {
                                const double t = 2 * w - 1, q = 2 * PI * u, st = std::pow(std::max(0.0, 1 - std::pow(std::abs(t), 4.0)), 0.42), co = std::cos(q), se = std::sin(q);
                                return o + x * (0.33 * t) + y * (0.155 * gonfio * st * co) + V3{0, 0, 0.088 * st * (std::abs(se) < 1e-9 ? 0 : (se > 0 ? 1 : -1) * std::pow(std::abs(se), 0.75))};
                            }, true);
                        }
            } else if (p.tipo == Organo::riservetta) {   // cassetta aperta, col coperchio contro il parapetto
                const V3 c = p.cg, h = p.semi;
                for (int g : {1, -1}) box(Stoffa::cassa, c + V3{0, g * (h.y - 0.012), 0}, {h.x, 0.012, h.z}), box(Stoffa::cassa, c + V3{g * (h.x - 0.012), 0, 0}, {0.012, h.y, h.z});
                box(Stoffa::cassa, c - V3{0, 0, h.z - 0.01}, {h.x, h.y, 0.010});
                const double g = std::atan2(c.y, c.x);
                trave(Stoffa::cassa, c + V3{0.0, 0.0, h.z} + V3{std::cos(g), std::sin(g), 0} * (h.y + 0.02) - V3{-std::sin(g), std::cos(g), 0} * h.x, c + V3{0, 0, h.z} + V3{std::cos(g), std::sin(g), 0} * (h.y + 0.02) + V3{-std::sin(g), std::cos(g), 0} * h.x, 0.016, 0.42);
                for (int a = 0; a < 6; ++a)
                    for (int b = 0; b < 3; ++b) {
                        const V3 o = c + V3{(a - 2.5) * h.x * 0.31, (b - 1) * h.y * 0.58, -h.z + 0.03};
                        tornio(Stoffa::granata, o + V3{0, 0, 0.20}, {0, 0, 1}, {{0, 0.0382}, {0.10, 0.0382}, {0.16, 0.030}}, 9), tornio(Stoffa::spoletta, o + V3{0, 0, 0.36}, {0, 0, 1}, {{0, 0.030}, {0.035, 0.020}, {0.05, 0.0}}, 9);
                    }
            }
        }
        cannone(0.10);
    }
};
}  // namespace

ModelloMezzo ModelloMezzo::costruisci(const Mezzo& k) {
    Carrozziere c{k, k.scheda(), {}, 0};
    if (k.scheda().fisso) c.piazzola();
    else c.autotelaio();
    ModelloMezzo m;
    m.m = std::move(c.m);
    return m;
}

void metti_mezzo(Figura& f, const Mezzo& k, const ModelloMezzo& m) {
    Soggetto sg;
    sg.mezzo = &k;
    f.chi.push_back(sg);
    const auto chi = static_cast<std::int16_t>(f.chi.size() - 1);
    const int base = static_cast<int>(f.pos.size());
    std::vector<Sede> sedi(k.pezzi.size());
    for (std::size_t i = 0; i < sedi.size(); ++i) sedi[i] = k.sede(static_cast<int>(i)), sedi[i].o -= f.origine;
    // chi porta pezzi mancanti o bucati fa vedere che cosa c'è sotto
    bool aperto = false;
    for (const auto& p : k.pezzi) aperto |= p.tipo == Organo::cofano && (p.resto >= 0 || p.pelle < 0.9 || p.fori.size() > 3);
    f.pos.resize(f.pos.size() + m.m.v.size()), f.can.insert(f.can.end(), m.m.v.begin(), m.m.v.end());
    std::vector<char> fatto(m.m.v.size(), 0);
    const bool rid = k.art.c_e;
    for (const auto& t : m.m.t) {
        if (t.scheletro && !aperto) continue;
        const auto& p = k.pezzi[S(t.parte)];
        if (p.tipo == Organo::telone && p.pelle < 0.04) continue;
        if ((p.tipo == Organo::faro || p.tipo == Organo::mirino) && p.sano < 0.05 && static_cast<Stoffa>(t.stoffa) == Stoffa::vetro_faro) continue;
        const Sede& s = sedi[S(t.parte)];
        for (int i : t.v) {
            if (fatto[S(i)]) continue;
            fatto[S(i)] = 1;
            Vertice a = m.m.v[S(i)];
            if (rid && p.tipo == Organo::volantino) {   // il volantino gira col puntamento
                const Quat q = Quat::asse({0, 1, 0}, p.lato > 0 ? k.art.giro_el : k.art.giro_az);
                a.p = p.cg + q.ruota(a.p - p.cg), a.n = q.ruota(a.n);
            }
            if (rid && p.tipo == Organo::otturatore && static_cast<Stoffa>(t.stoffa) == Stoffa::ferro) a.p.y -= 0.150 * k.art.otturatore;
            if (p.tipo == Organo::telone && p.resto < 0) {   // la tela trema col vento della marcia e si affloscia se è strappata
                const double v = std::min(1.0, norma(k.vel) / 6), n = std::sin(a.p.x * 7 + k.tempo * 11) * std::sin(a.p.y * 5 + a.p.z * 4 + k.tempo * 7);
                a.p += a.n * (0.010 * v * n), a.p.z -= 0.10 * (1 - p.pelle) * (0.5 + 0.5 * std::sin(a.p.x * 9));
            }
            if (p.sano < 0.75 && p.tipo != Organo::telone && p.tipo != Organo::sacchi) {   // ammaccato, piegato
                const double q = 0.20 * (0.75 - p.sano) * std::min(1.0, 2.5 * norma(p.semi));
                auto r = [&](std::uint32_t g) { return grana(static_cast<int>(std::floor(a.p.x * 5)), static_cast<int>(std::floor(a.p.y * 5 + a.p.z * 11)), g + static_cast<std::uint32_t>(t.parte)) - 0.5; };
                a.p += V3{r(1), r(2), r(3)} * q;
            }
            if (k.tremito > 0 && p.resto < 0 && (p.tipo == Organo::motore || p.tipo == Organo::cofano || p.tipo == Organo::radiatore || p.tipo == Organo::faro || p.tipo == Organo::parafango)) a.p.z += 0.0022 * k.tremito * std::sin(k.fase_motore * 4 * PI + a.p.x);
            if (p.tipo == Organo::sacchi && p.sano < 0.9) a.p.z *= misto(0.35, 1.0, p.sano);
            f.pos[S(base + i)] = {s.mondo(a.p), s.q.ruota(a.n)};
        }
        Triangolo q = t;
        for (int& i : q.v) i += base;
        q.chi = chi, q.contorno = static_cast<std::int16_t>(t.parte % 199);
        f.t.push_back(q);
    }
}

void metti_granata(Figura& f, const Mezzo&, V3 p, V3 asse, bool bossolo) {
    Modello m;
    const V3 z = unita(asse), x = unita(std::abs(z.z) > 0.9 ? vett(z, {0, 1, 0}) : vett(z, {0, 0, 1})), y = vett(z, x);
    auto pezzo = [&](Stoffa s, const std::vector<std::array<double, 2>>& pr) {
        for (std::size_t i = 0; i + 1 < pr.size(); ++i) {
            const std::size_t n = m.t.size();
            m.griglia(0, Mat::metallo, 9, 1, [&](double u, double w) { const double g = 2 * PI * u, r = std::max(1e-4, misto(pr[i][1], pr[i + 1][1], w)); return p + z * misto(pr[i][0], pr[i + 1][0], w) + (x * std::cos(g) + y * std::sin(g)) * r; });
            for (std::size_t j = n; j < m.t.size(); ++j) m.t[j].stoffa = static_cast<std::uint8_t>(s);
        }
    };
    if (bossolo) pezzo(Stoffa::bossolo, {{-0.14, 0.0}, {-0.14, 0.044}, {-0.13, 0.044}, {-0.13, 0.040}, {0.13, 0.038}, {0.13, 0.034}, {0.0, 0.034}});
    else pezzo(Stoffa::bossolo, {{-0.26, 0.0}, {-0.26, 0.044}, {-0.25, 0.044}, {-0.25, 0.040}, {0.02, 0.038}}), pezzo(Stoffa::granata, {{0.02, 0.0375}, {0.17, 0.0375}, {0.24, 0.028}}), pezzo(Stoffa::spoletta, {{0.24, 0.028}, {0.275, 0.018}, {0.29, 0.0}});
    const int base = static_cast<int>(f.pos.size());
    for (const auto& v : m.v) f.can.push_back(v), f.pos.push_back({v.p - f.origine, v.n});
    if (f.chi.empty()) f.chi.push_back({});
    for (auto t : m.t) {
        for (int& i : t.v) i += base;
        t.chi = -1, t.contorno = 249;
        f.t.push_back(t);
    }
}

}  // namespace kots
