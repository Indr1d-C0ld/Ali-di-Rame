// L'Hansa-Brandenburg W.18: scafo stretto e dritto, il pilota davanti alle ali con le due Schwarzlose fuori, ai lati; l'Hiero in cima a un castello alto, l'elica dietro.
// Misure dal disegno «Type A» di Owers, particolari dalle fotografie: dossier 64

#include "con_scafo.hpp"

namespace kots {

namespace {
struct W18 : ScafoComune {
    using ScafoComune::ScafoComune;
    static constexpr double PAV = -0.24;

    // dietro il pilota la gobba che raccorda la testata all'ala bassa e finisce sul dorso
    double gobba(double x) const { return 0.165 * liscio(-1.30, -0.35, x) * liscio(0.70, 0.52, x) + 0.10 * liscio(0.50, 0.64, x) * liscio(0.70, 0.64, x); }

    void scafo() {
        guscio_e_ossa(2.55, -4.2);
        const auto& q = s.fusoliera;
        m.griglia(a.id.abitacolo, Mat::fusoliera, 12, 14, [&](double u, double k) {
            const double x = misto(0.64, -1.30, k), g = PI * u, w = 0.42 * liscio(-1.45, -0.6, x);
            return V3{x, w * std::cos(g), f.taglio(x).su - 0.012 + (gobba(x) + 0.012) * std::pow(std::sin(g), 0.8)};
        });
        cerchio(a.id.fus, Mat::metallo, {q.x_muso + 0.020, 0, 0.24}, Y, 0.032, 0.008, 14);       // la gassa di prua
        for (int l : {1, -1}) { const double x = -1.75, z = f.taglio(x).su; m.tubo(coda_dello_scafo, Mat::metallo, {x, l * 0.17, z - 0.01}, {x, l * 0.17, z + 0.055}, 0.013, 0.013, 8), m.tubo(coda_dello_scafo, Mat::metallo, {x - 0.05, l * 0.17, z + 0.052}, {x + 0.05, l * 0.17, z + 0.052}, 0.010, 0.010, 7); }
        const double xp = -2.25, zp = f.taglio(xp).su;       // il portello d'ispezione
        m.scatola(coda_dello_scafo, Mat::legno, {xp, 0, zp + 0.004}, X, Y, Z, {0.17, 0.12, 0.010});
    }

    // Il paravento lungo e aguzzo che parte dal muso: legno davanti, celluloide dai due metri in qua [M]
    V3 paravento(double x, double u) const {
        const double k = std::clamp((2.84 - x) / (2.84 - 1.13), 0.0, 1.0), giu = f.taglio(x).su - 0.01, su = misto(0.30, 0.83, k), w = std::min(0.03 + 0.225 * std::pow(k, 0.8), f.taglio(x).w * 0.86), g = PI * u;
        return {x, w * std::cos(g), giu + (std::max(su, giu + 0.012) - giu) * std::pow(std::sin(g), misto(1.0, 0.72, k))};
    }
    void posto() {
        const int fu = a.id.fus;
        dentro_il_posto(s.fusoliera.x_abitacolo + 0.02, 0.60, PAV), seggiolino(a.trova("seggiolino"), PAV), orlo(0.90, 0.26, 0.285, 4);
        m.griglia(fu, Mat::fusoliera, 14, 10, [&](double u, double k) { return paravento(misto(2.84, 1.86, k), u); });
        m.griglia(fu, Mat::vetro, 14, 8, [&](double u, double k) { return paravento(misto(1.86, 1.15, k), u); }, false, true);
        for (double x : {1.86, 1.68, 1.50, 1.32, 1.15})
            for (int i = 0; i < 12; ++i) m.tubo(fu, x > 1.2 ? Mat::legno : Mat::cuoio, paravento(x, i / 12.0), paravento(x, (i + 1) / 12.0), x > 1.2 ? 0.006 : 0.012, x > 1.2 ? 0.006 : 0.012, 5, false);
        for (double u : {0.02, 0.5, 0.98}) for (int i = 0; i < 6; ++i) m.tubo(fu, Mat::legno, paravento(misto(1.86, 1.15, i / 6.0), u), paravento(misto(1.86, 1.15, (i + 1) / 6.0), u), 0.007, 0.007, 5, false);
        const double xs = s.fusoliera.x_abitacolo - 0.17;            // la barra e la pedaliera
        m.tubo(a.id.abitacolo, Mat::metallo, {xs + 0.02, 0, PAV}, {xs, 0, 0.02}, 0.016, 0.014, 8), m.tubo(a.id.abitacolo, Mat::cuoio, {xs, 0, 0.01}, {xs, 0, 0.13}, 0.020, 0.018, 8);
        m.tubo(fu, Mat::legno, {1.68, -0.22, PAV + 0.06}, {1.68, 0.22, PAV + 0.06}, 0.018, 0.018, 7);
        for (const auto& w : a.armi) {               // fuori, sui bordi: chi pilota ci arriva con le mani; sotto, la mensola e lo scivolo dei bossoli
            const V3 c = a.parti[S(w.parte)].cg;
            const double giu = f.taglio(c.x).su;
            f.mitraglia(w.parte, c, X, Z, false, false, false);
            for (double x : {-0.24, 0.10}) m.scatola(fu, Mat::metallo, {c.x + x, c.y, 0.5 * (giu + c.z)}, X, Y, Z, {0.035, 0.022, 0.5 * (c.z - giu) + 0.01});
            const double fu_ = c.y > 0 ? 1 : -1;
            m.scatola(fu, Mat::cofano, {c.x - 0.10, c.y + fu_ * 0.075, c.z - 0.03}, X, unita(V3{0, fu_ * 0.8, -0.6}), unita(V3{0, 0.6 * fu_, 0.8}), {0.075, 0.045, 0.012});
        }
        for (const auto& w : a.armi) if (w.parte >= 0) for (std::size_t i = 0; i < a.parti.size(); ++i) if (const auto& p = a.parti[i]; p.tipo == Tipo::munizioni) m.scatola(static_cast<int>(i), Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
    }

    // l'Hiero sta scoperto su due travi di frassino, con una vasca di lamiera sotto; lo reggono i montanti di mezzo e le X di tubo
    void motore() {
        const int cof = a.trova("cofano"), ra = a.trova("radiatore");
        const V3 o = a.sede_n(0).dove;
        auto P = [&](double u, double v, double w) { return o + V3{u, v, w}; };
        sei_cilindri(0.160, 0.43, 0.066, 0.40);
        m.griglia(cof, Mat::cofano, 14, 7, [&](double u, double k) {
            const double x = misto(0.50, -0.46, k), g = PI * u, gi = 0.20 * std::pow(std::sin(PI * std::clamp(k * 0.86 + 0.10, 0.0, 1.0)), 0.6);
            return P(x, 0.185 * std::cos(g), -0.04 - gi * std::sin(g));
        }, true);
        for (int l : {1, -1}) {
            m.scatola(cof, Mat::legno, P(0.08, l * 0.215, -0.055), X, Y, Z, {0.82, 0.026, 0.034});
            const double su = s.superiore.z - 0.06;
            // le due gambe davanti e le due dietro, dritte dal bordo dello scafo alla trave; sopra, a V rovescia fino all'ala
            for (double x : {0.62, -0.62}) {
                const double giu = f.taglio(x).su - 0.01;
                asta(a.id.abitacolo, Mat::legno, {x, l * 0.42, giu}, P(x - o.x, l * 0.225, -0.08), 0.044, 0.022);
                asta(cof, Mat::legno, P(x - o.x, l * 0.225, -0.04), {x * 0.72 + 0.02, l * 0.36, su}, 0.034, 0.018);
                m.tubo(a.id.abitacolo, Mat::metallo, {x, l * 0.40, giu + 0.03}, P(x - o.x, -l * 0.20, -0.10), 0.013, 0.013, 7);      // la croce, vista di fronte
            }
            m.tubo(a.id.abitacolo, Mat::metallo, {0.36, l * 0.40, f.taglio(0.36).su + 0.12}, P(-0.36, l * 0.215, -0.09), 0.015, 0.015, 7);
            m.tubo(cof, Mat::metallo, P(0.80, l * 0.215, -0.03), {-0.26, l * 0.30, su}, 0.013, 0.013, 7);
        }
        cassa_radiante(ra);
        if (ra >= 0) {
            const auto& r = a.parti[S(ra)];
            m.scatola(ra, Mat::cofano, r.cg + X * (r.semi.x + 0.01), X, Y, Z, {0.014, r.semi.y, r.semi.z + 0.012}), m.scatola(ra, Mat::cofano, r.cg - X * (r.semi.x + 0.01), X, Y, Z, {0.014, r.semi.y, r.semi.z + 0.012});
            m.tubo(ra, Mat::metallo, r.cg + V3{0.28, 0, r.semi.z}, r.cg + V3{0.28, 0, r.semi.z + 0.05}, 0.030, 0.030, 10);
            curva(ra, Mat::radiatore, {r.cg + V3{0.10, 0.30, -0.06}, r.cg + V3{0.06, 0.55, -0.14}, P(0.44, 0, 0.50)}, 0.019, 8), curva(ra, Mat::radiatore, {r.cg + V3{-0.24, 0.28, -0.06}, r.cg + V3{-0.24, 0.52, -0.36}, P(-0.30, -0.10, 0.10)}, 0.019, 8);
        }
        m.tubo(cof, Mat::arma, P(0.62, 0, 0), P(0.94, 0, 0), 0.013, 0.013, 8), m.tubo(cof, Mat::arma, P(0.93, 0, 0), P(0.93, 0, -0.20), 0.011, 0.011, 7), m.tubo(cof, Mat::legno, P(0.93, 0, -0.20), P(1.05, 0, -0.20), 0.016, 0.016, 8);      // la manovella d'avviamento, sopra la testa del pilota [S]
        elica(0.205);
    }
    void serbatoi() {
        const int alto = a.trova("serbatoio a caduta"), dentro = a.trova("serbatoio principale");
        if (dentro >= 0) { const auto& p = a.parti[S(dentro)]; m.scatola(dentro, Mat::cofano, p.cg, X, Y, Z, p.semi, true); }
        if (alto >= 0) { const auto& p = a.parti[S(alto)]; m.scatola(alto, Mat::cofano, p.cg, X, Y, Z, {p.semi.x, p.semi.y, p.semi.z + 0.012}, true), m.tubo(alto, Mat::metallo, {p.cg.x + 0.30, p.cg.y, p.cg.z}, {p.cg.x + 0.30, p.cg.y, p.cg.z + 0.085}, 0.026, 0.026, 9), m.tubo(alto, Mat::metallo, {p.cg.x - 0.10, p.cg.y - 0.10, p.cg.z - 0.05}, {-0.12, 0.20, 2.02}, 0.007, 0.007, 6); }
    }

    // stabilizzatore quasi rotondo a mezza deriva, equilibratori smerlati; il timone sta più in alto della deriva [M]
    void coda() {
        const auto& c = s.coda;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = x0 - c.corda_stabilizzatore, b = c.semiapertura, z = c.z_stabilizzatore;
        auto davanti = [&](double y) { return xc + (x0 - xc) * std::sqrt(std::max(0.0, 1 - std::pow(std::abs(y) / b, 2.15))); };
        auto dietro = [&](double y) { const double k = std::abs(y) / b; return xc - c.corda_equilibratore * (k < 0.66 ? 1.0 : std::sqrt(std::max(0.02, 1 - std::pow((k - 0.66) / 0.345, 2)))) + 0.018 * std::abs(std::sin(PI * y / 0.33)); };
        const int de = a.trova("deriva"), t = a.trova("timone");
        for (int l : {1, -1}) {
            const int st = a.trova("stabilizzatore" + lato_di(l)), eq = a.trova("equilibratore" + lato_di(l));
            for (bool su : {true, false}) {
                m.griglia(st, Mat::coda, 7, 16, [&](double u, double k) { const double y = b * k * 0.995; return V3{misto(davanti(y), xc, u), l * y, z + (su ? 1 : -1) * 0.028 * std::pow(std::max(0.0, std::sin(PI * (0.05 + 0.52 * u))), 0.8)}; }, su == (l > 0));
                m.griglia(eq, Mat::coda, 6, 18, [&](double u, double k) { const double y = misto(0.10 * u + 0.03, b * 0.99, k); return V3{misto(xc - 0.012, dietro(y), u), l * y, z + (su ? 1 : -1) * 0.026 * (1 - u * 0.93)}; }, su == (l > 0));
            }
            for (double y = 0.20; y < b - 0.1; y += 0.33) m.griglia(st, Mat::scheletro, 4, 1, [&](double u, double k) { return V3{misto(davanti(y) - 0.02, xc, u), l * y, z + misto(-0.020, 0.020, k)}; }, false, true), m.griglia(eq, Mat::scheletro, 4, 1, [&](double u, double k) { return V3{misto(xc, dietro(y) + 0.02, u), l * y, z + misto(-0.016, 0.016, k) * (1 - 0.8 * u)}; }, false, true);
            for (double x : {xc + 0.72, xc + 0.06}) m.tubo(st, Mat::metallo, {x, l * 0.80, z - 0.022}, {x + 0.02, l * f.taglio(x).w * 0.95, f.taglio(x).giu + 0.05}, 0.014, 0.014, 7);      // i puntoni di sotto
            for (int e : {1, -1}) m.tubo(eq, Mat::metallo, {xc - 0.04, l * 0.40, z}, {xc - 0.04, l * 0.40, z + e * 0.16}, 0.010, 0.005, 5), m.tubo(eq, Mat::metallo, {xc - 0.04, l * 0.40, z + e * 0.155}, {xc - 0.36, l * 0.40, z}, 0.0022, 0.0022, 4, false);
            m.tubo(de, Mat::metallo, {xc + 0.08, 0, s.z_deriva + 0.86}, {xc + 0.08, l * 0.85, z + 0.02}, 0.0024, 0.0024, 4, false);
        }
        const double xt = c.x_deriva - c.corda_deriva / 2;
        lastra(de, Mat::coda, {{xt, 0.39}, {xt + 0.60, 0.39}, {xt + 1.05, 0.39}, {xt + 1.38, 0.40}, {xt + 1.33, 0.58}, {xt + 1.24, 0.74}, {xt + 1.12, 0.89}, {xt + 0.94, 1.02}, {xt + 0.72, 1.14}, {xt + 0.46, 1.24}, {xt + 0.22, 1.29}, {xt, 1.305}, {xt, 1.0}, {xt, 0.7}}, {xt + 0.42, 0, 0.78}, 0.024);
        lastra(t, Mat::timone, {{xt - 0.012, 0.44}, {xt - 0.16, 0.45}, {xt - 0.32, 0.51}, {xt - 0.44, 0.61}, {xt - 0.555, 0.78}, {xt - 0.545, 0.92}, {xt - 0.555, 1.03}, {xt - 0.545, 1.14}, {xt - 0.555, 1.27}, {xt - 0.525, 1.40}, {xt - 0.44, 1.52}, {xt - 0.32, 1.59}, {xt - 0.18, 1.61}, {xt - 0.07, 1.56}, {xt + 0.00, 1.46}, {xt - 0.005, 1.33}, {xt - 0.012, 1.0}, {xt - 0.012, 0.7}}, {xt - 0.27, 0, 1.03}, 0.020);
        m.tubo(t, Mat::metallo, {xt, 0, 0.36}, {xt, 0, 1.46}, 0.013, 0.011, 7);
        for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xt - 0.04, 0, 0.56}, {xt - 0.04, l * 0.19, 0.56}, 0.010, 0.005, 5), m.tubo(t, Mat::metallo, {xt - 0.04, l * 0.185, 0.56}, {xt - 0.42, 0, 0.62}, 0.0024, 0.0024, 4, false);
    }

    // galleggianti a goccia, stretti sopra e larghi sotto, coi fianchi incavati; ci poggiano i montanti d'ala [M]
    void gocce() {
        const auto& g = s.scafo;
        for (int l : {1, -1}) {
            const int k = a.trova("galleggiante" + lato_di(l));
            if (k < 0) continue;
            const V3 c = a.parti[S(k)].cg;
            auto pelle = [&](double q, double u) {   // q da 0 (prua) a 1; u gira
                const double alto = g.alto * std::pow(std::sin(PI * std::pow(std::clamp(q, 0.0, 1.0), 0.58)), 0.62), mz = misto(0.05, -0.17, std::pow(q, 1.3)), p = 2 * PI * u, e = 0.45;
                const double cy = std::copysign(std::pow(std::abs(std::cos(p)), e), std::cos(p)), cz = std::copysign(std::pow(std::abs(std::sin(p)), e), std::sin(p)), w = misto(g.largo / 2, g.largo * 0.31, 0.5 + 0.5 * cz) - 0.022 * (1 - cz * cz);
                return c + V3{g.lungo * (0.5 - q), -w * cy, mz + 0.5 * alto * cz};
            };
            m.griglia(k, Mat::disco, 22, 14, [&](double u, double q) { return pelle(q, u); });
            const auto& b = s.inferiore;
            for (int e : {1, -1}) {
                const V3 su = punto_ala(b, g.y + e * 0.13, l, 0.16, false), die = punto_ala(b, g.y + e * 0.13, l, 0.64, false);
                m.tubo(k, Mat::metallo, c + V3{0.32, e * 0.13, 0.20}, su, 0.013, 0.013, 7), m.tubo(k, Mat::metallo, c + V3{-0.14, e * 0.13, 0.03}, die, 0.013, 0.013, 7), m.tubo(k, Mat::metallo, c + V3{0.32, e * 0.13, 0.20}, die, 0.010, 0.010, 6);
            }
        }
    }
};
}  // namespace

void Fabbrica::scafo_w18() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    W18 t(*this);
    t.coda_dello_scafo = a.trova("fusoliera posteriore"), t.trave = a.trova("trave di coda");
    t.scafo(), t.posto(), t.motore(), t.serbatoi(), t.coda(), t.gocce(), t.olio_e_montanti(Mat::legno, 0.030, 0.052, 0.022), t.squadrette(4.30), t.uomini();
}

}  // namespace kots
