#pragma once
// Quello che gli idrovolanti a scafo hanno in comune: il guscio col redan, i galleggianti d'ala, il sei cilindri all'aria, l'elica che spinge, chi sta a bordo

#include "pezzi.hpp"

namespace kots {

namespace scafi {
using pezzi::X, pezzi::Y, pezzi::Z;
inline std::size_t S(int i) { return static_cast<std::size_t>(i); }
inline std::string lato_di(int l) { return l > 0 ? " sinistro" : " destro"; }
}  // namespace scafi

struct ScafoComune : Pezzi {
    Fabbrica& f;
    const Velivolo& a;
    const Scheda& s;
    explicit ScafoComune(Fabbrica& q) : Pezzi{q.m}, f(q), a(q.a), s(q.s) {}
    static std::size_t S(int i) { return scafi::S(i); }
    static std::string lato_di(int l) { return scafi::lato_di(l); }
    static constexpr V3 X = pezzi::X, Y = pezzi::Y, Z = pezzi::Z;

    double mezzo(double x) const { return 0.5 * (f.taglio(x).su + f.taglio(x).giu); }
    int di(double x) const { return x > s.fusoliera.x_abitacolo ? a.id.fus : x > s.fusoliera.x_posteriore ? a.id.abitacolo : x > s.fusoliera.x_coda ? coda_dello_scafo : trave; }
    int coda_dello_scafo = 0, trave = 0;
    V3 spigolo(double x, int l) const {              // dove il fianco volta nella carena
        const Sezione t = f.taglio(x);
        return {x, l * t.w * 0.985, misto(t.giu, t.su, t.w > 0.3 ? 0.10 : 0.16)};
    }
    double fianco(double x, double z) const {        // mezza larghezza dello scafo a quella quota
        const Sezione t = f.taglio(x);
        const double h = 0.5 * (t.su - t.giu), k = std::min(0.999, std::abs(z - mezzo(x)) / h);
        return t.w * std::pow(1 - std::pow(k, t.n), 1 / t.n);
    }

    // il guscio di compensato, l'ossatura che si vede quando si rompe, la chiglia e le liste sullo spigolo
    void guscio_e_ossa(double liste_da, double liste_a) {
        const auto& q = s.fusoliera;
        const double x0 = f.sez.front().x, xr = s.scafo.x_redan, x1 = q.x_fine;
        f.tronco(a.id.fus, Mat::fusoliera, x0, q.x_abitacolo), f.tronco(a.id.abitacolo, Mat::fusoliera, q.x_abitacolo, xr + 0.010);
        m.griglia(a.id.abitacolo, Mat::fusoliera, 28, 1, [&](double u, double k) { return f.guscio(xr + 0.010 * (1 - k) - 1e-6 * k, u); });      // il gradino del redan
        f.tronco(coda_dello_scafo, Mat::fusoliera, xr - 1e-6, q.x_coda), f.tronco(trave, Mat::fusoliera, q.x_coda, x1);
        for (const auto& [parte, x] : {std::pair{a.id.fus, x0}, std::pair{trave, x1}})
            m.griglia(parte, Mat::fusoliera, 28, 2, [&, x = x](double u, double k) { const V3 p = f.guscio(x, u), c{x, 0, mezzo(x)}; return p + (c - p) * (0.98 * k); }, x > 0);
        for (double x = x0 - 0.12; x > x1 + 0.1; x -= 0.30)
            m.griglia(di(x), Mat::scheletro, 20, 1, [&](double u, double r) { const V3 p = f.guscio(x, u), c{x, 0, mezzo(x)}; return c + (p - c) * (0.965 - 0.09 * r); }, false, true);
        const double tagli[]{x0 - 0.08, q.x_abitacolo, xr + 0.02, xr - 0.02, q.x_coda, x1 + 0.05};
        for (int t = 0; t < 5; ++t) {
            if (t == 2) continue;
            const int parte = t == 0 ? a.id.fus : t == 1 ? a.id.abitacolo : t == 3 ? coda_dello_scafo : trave;
            for (double u : {0.125, 0.375, 0.625, 0.875, 0.75})
                m.griglia(parte, Mat::legno, 1, 6, [&](double r, double k) { const double x = misto(tagli[t], tagli[t + 1], k); const V3 p = f.guscio(x, u + 0.012 * (r - 0.5)), c{x, 0, mezzo(x)}; return c + (p - c) * 0.95; }, false, true);
        }
        for (int l : {1, -1})
            for (double x = liste_da; x > liste_a; x -= 0.15) {
                const double y = x - 0.15 < xr && x > xr ? xr + 0.012 : x - 0.15;
                m.tubo(di(x - 0.05), Mat::legno, spigolo(x, l), spigolo(y, l), 0.015, 0.015, 6, false);
                if (y <= xr && x > xr) m.tubo(coda_dello_scafo, Mat::legno, spigolo(xr - 0.002, l), spigolo(x - 0.15, l), 0.015, 0.015, 6, false);
            }
        for (double x = liste_da; x > xr + 0.02; x -= 0.15) { const double y = std::max(xr + 0.012, x - 0.15); m.tubo(di(x - 0.05), Mat::legno, {x, 0, f.taglio(x).giu - 0.006}, {y, 0, f.taglio(y).giu - 0.006}, 0.018, 0.018, 6, false); }
    }
    // pavimento, tavola e paratia dietro la schiena
    void dentro_il_posto(double x_tavola, double x_dietro, double pav) {
        const int abit = a.id.abitacolo;
        const double w = f.taglio(x_tavola).w, alto = f.taglio(x_tavola).su - 0.02;
        auto tavola = [&](double u, double k) { const double z = misto(0.0, alto, k); return V3{x_tavola, (2 * u - 1) * std::min(w * 0.96, fianco(x_tavola, z) * 0.96), z}; };
        m.griglia(abit, Mat::legno, 14, 5, tavola, true), m.griglia(a.id.fus, Mat::legno, 14, 5, [&](double u, double k) { return tavola(u, k) + X * 0.02; });
        m.griglia(abit, Mat::legno, 10, 4, [&](double u, double k) { const double z = misto(pav, f.taglio(x_dietro).su - 0.02, k); return V3{x_dietro, (2 * u - 1) * fianco(x_dietro, z) * 0.96, z}; });
        m.griglia(abit, Mat::legno, 2, 5, [&](double u, double k) { const double x = misto(x_dietro, x_tavola, k); return V3{x, (2 * u - 1) * fianco(x, pav) * 0.95, pav}; });
        m.griglia(a.id.fus, Mat::legno, 2, 4, [&](double u, double k) { const double x = misto(x_tavola, x_tavola + 0.75, k), z = pav + 0.05 * k; return V3{x, (2 * u - 1) * fianco(x, z) * 0.93, z}; });
    }
    void seggiolino(int sed, double pav) {           // una conca di compensato con lo schienale basso, foderata
        if (sed < 0) return;
        const V3 c = a.parti[S(sed)].cg;
        m.griglia(sed, Mat::legno, 18, 5, [&](double u, double k) {
            const double g = 2 * PI * u, dietro = 0.5 - 0.5 * std::cos(g), R = 0.200 + 0.025 * k;
            return V3{c.x + R * std::cos(g), c.y + R * std::sin(g), c.z - 0.01 + k * (0.04 + 0.32 * dietro * dietro)};
        }, false);
        m.ellissoide(sed, Mat::cuoio, c + Z * 0.005, {0.19, 0.19, 0.035}, 14, 5);
        for (int l : {1, -1}) m.tubo(sed, Mat::metallo, {c.x, c.y + l * 0.15, c.z}, {c.x, c.y + l * 0.15, pav}, 0.012, 0.012, 6);
    }
    // l'orlo dell'apertura, foderato di cuoio: segue la stessa curva di apertura()
    void orlo(double xc, double lx, double ly, double n) {
        for (int i = 0; i < 44; ++i) {
            auto o = [&](int j) {
                const double g = 2 * PI * j / 44, e = 2 / n, x = xc + lx * std::copysign(std::pow(std::abs(std::cos(g)), e), std::cos(g)), y = ly * std::copysign(std::pow(std::abs(std::sin(g)), e), std::sin(g));
                double z = f.taglio(x).su;
                while (z > 0 && !f.dentro({x, std::abs(y) + 0.005, z})) z -= 0.004;
                return V3{x, y, z + 0.010};
            };
            m.tubo(a.id.abitacolo, Mat::cuoio, o(i), o(i + 1), 0.018, 0.018, 6, false);
        }
    }
    // Un sei cilindri in linea all'aria: basamento, cilindri staccati, albero a camme in testa, magneti; gli scarichi sono tubi corti a destra
    void sei_cilindri(double passo, double alto, double grosso, double x_primo) {
        const int mo = a.parte_motore(0);
        const V3 o = a.sede_n(0).dove;
        auto P = [&](double u, double v, double w) { return o + V3{u, v, w}; };
        const double L = s.motore.lungo, mezzo_ = x_primo - 2.5 * passo;
        m.scatola(mo, Mat::metallo, P(0, 0, 0.05), X, Y, Z, {L * 0.96, 0.130, 0.085}), m.ellissoide(mo, Mat::metallo, P(0, 0, -0.06), {L * 0.95, 0.115, 0.150}, 14, 7);
        for (int k = 0; k < 6; ++k) {
            const double u = x_primo - passo * k;
            m.tubo(mo, Mat::cilindro, P(u, 0, 0.12), P(u, 0, alto), grosso, grosso, 14), m.tubo(mo, Mat::cilindro, P(u, 0, alto), P(u, 0, alto + 0.025), grosso, grosso * 0.72, 14), m.tubo(mo, Mat::metallo, P(u, 0, 0.13), P(u, 0, 0.16), grosso * 1.1, grosso * 1.1, 14);
            for (int g : {1, -1}) {
                const double x = u + g * grosso * 0.48;
                m.tubo(mo, Mat::metallo, P(x, g * 0.034, alto + 0.02), P(x, g * 0.042, alto + 0.085), 0.013, 0.013, 7), m.scatola(mo, Mat::metallo, P(x, g * 0.020, alto + 0.097), X, Y, Z, {0.009, 0.040, 0.008});
            }
            m.tubo(mo, Mat::metallo, P(u, grosso * 0.9, alto - 0.05), P(u, 0.145, alto - 0.08), 0.022, 0.022, 8);
            curva(mo, Mat::radiatore, {P(u, -grosso * 0.9, alto - 0.05), P(u - 0.01, -0.150, alto - 0.05), P(u - 0.05, -0.215, alto - 0.02)}, 0.026, 9);
        }
        m.tubo(mo, Mat::metallo, P(x_primo + 0.08, 0, alto + 0.080), P(x_primo - 5 * passo - 0.08, 0, alto + 0.080), 0.021, 0.021, 10), m.tubo(mo, Mat::metallo, P(x_primo - 5 * passo - 0.09, 0, alto + 0.075), P(x_primo - 5 * passo - 0.09, 0, 0.12), 0.021, 0.021, 8);
        m.tubo(mo, Mat::metallo, P(x_primo + 0.02, 0.150, alto - 0.085), P(x_primo - 5 * passo - 0.02, 0.150, alto - 0.085), 0.027, 0.027, 9);
        m.tubo(mo, Mat::metallo, P(mezzo_, 0.155, alto - 0.095), P(mezzo_, 0.185, 0.17), 0.030, 0.034, 9), m.ellissoide(mo, Mat::metallo, P(mezzo_, 0.190, 0.13), {0.060, 0.050, 0.060}, 12, 7);      // il carburatore
        for (int g : {1, -1}) m.scatola(mo, Mat::arma, P(-L * 0.88, g * 0.110, 0.16), X, Y, Z, {0.042, 0.032, 0.050});
    }
    void elica(double larga) {
        const int mo = a.parte_motore(0), moz = a.mozzo_n(0);
        const V3 c = a.parti[S(moz)].cg, o = a.sede_n(0).dove;
        m.tubo(mo, Mat::metallo, o - X * (s.motore.lungo - 0.02), c, 0.065, 0.045, 12);
        m.tubo(moz, Mat::metallo, c - X * 0.070, c + X * 0.070, 0.080, 0.080, 14), m.ellissoide(moz, Mat::metallo, c - X * 0.08, {0.055, 0.050, 0.050}, 12, 7);
        for (int g : {1, -1}) for (int k = 0; k < 8; ++k) { const double q = k * PI / 4; m.tubo(moz, Mat::arma, c + V3{g * 0.065, 0.058 * std::cos(q), 0.058 * std::sin(q)}, c + V3{g * 0.084, 0.058 * std::cos(q), 0.058 * std::sin(q)}, 0.008, 0.008, 5); }
        for (int k = 0; k < 2; ++k) {
            const double R = s.motore.diametro_elica / 2, g = k ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.pale_n(0)[S(k)], Mat::pala, 5, 16, [&](double u, double q) {
                    const double t = R * (0.05 + 0.95 * q), corda = larga * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.62) / 0.38, 3.0))) * misto(0.48, 1.0, liscio(0, 0.5, q));
                    const double p = std::atan2(0.52 * R, t), h = (u - 0.5) * corda + 0.030 * std::sin(PI * q), sp = (su ? 1 : -1) * 0.034 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    return c + V3{h * std::sin(p) + sp * std::cos(p), g * (-h * std::cos(p) + sp * std::sin(p)), g * t};
                }, su == (k == 0));
        }
    }
    // il radiatore a nido d'ape in una cassa di lamiera, ritto o disteso nell'ala
    void cassa_radiante(int ra) {
        if (ra < 0) return;
        const auto& r = a.parti[S(ra)];
        m.scatola(ra, Mat::radiatore, r.cg, X, Y, Z, r.semi);
        for (int l : {1, -1}) m.scatola(ra, Mat::cofano, r.cg + Y * (l * (r.semi.y + 0.012)), X, Y, Z, {r.semi.x + 0.012, 0.014, r.semi.z + 0.014});
    }
    void olio_e_montanti(Mat mt, double cabana, double montante, double sottile) {
        const int olio = a.sede_n(0).olio;
        if (olio >= 0) { const auto& p = a.parti[S(olio)]; m.scatola(olio, Mat::metallo, p.cg, p.ax, p.ay, p.az, p.semi, true); }
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::montante && p.tipo != Tipo::cabana) continue;
            asta(static_cast<int>(i), mt, p.cg - p.az * p.semi.z, p.cg + p.az * (p.semi.z - 0.030), p.tipo == Tipo::cabana ? cabana : montante, sottile);
        }
    }
    void squadrette(double y) {                      // dell'alettone, solo di sopra
        const auto& w = s.superiore;
        for (int l : {1, -1}) {
            const int al = a.trova("alettone" + lato_di(l));
            for (int e : {1, -1}) {
                const V3 q = punto_ala(w, y, l, 1 - w.corda_alettone + 0.02, e > 0);
                m.tubo(al, Mat::metallo, q, q + Z * (e * 0.20), 0.011, 0.005, 6), m.tubo(al, Mat::metallo, q + Z * (e * 0.195), punto_ala(w, y, l, 0.97, e > 0), 0.0025, 0.0025, 4, false);
            }
        }
    }
    // una lastra che si assottiglia, dentro un contorno chiuso: derive e timoni. I punti sono (x, z)
    void lastra(int parte, Mat mt, const std::vector<std::array<double, 2>>& o, V3 centro, double grossa) {
        const int n = static_cast<int>(o.size());
        for (int l : {1, -1})
            m.griglia(parte, mt, n * 2, 6, [&](double u, double k) {
                const double q = std::min(u, 0.99999) * n; const int i = static_cast<int>(q); const double w = q - i;
                const auto &p0 = o[S(i)], &p1 = o[S((i + 1) % n)];
                const V3 p{misto(p0[0], p1[0], w), 0, misto(p0[1], p1[1], w)};
                return centro + (p - centro) * (0.01 + 0.99 * k) + Y * (l * grossa * std::sqrt(std::max(0.0, 1 - k * k * 0.98)));
            }, l > 0);
    }

    // due barchette sotto i montanti, col fondo che sale davanti: tengono su la punta dell'ala quando la barca si inclina
    void galleggianti() {
        const auto& g = s.scafo;
        for (int l : {1, -1}) {
            const int k = a.trova("galleggiante" + lato_di(l));
            if (k < 0) continue;
            const V3 c = a.parti[S(k)].cg;
            auto pelle = [&](double x, double u) {   // x da 1 (prua) a -1
                const double gira = 2 * PI * u, w = g.largo / 2 * std::pow(std::max(0.0, 1 - std::pow(std::abs(x), 3.2)), 0.55) + 0.012, su = g.alto / 2 * (1 - 0.10 * x * x), giu = -g.alto / 2 * (x > 0 ? 1 - 0.92 * std::pow(x, 2.1) : 1 - 0.55 * std::pow(-x, 2.4));
                const double e = 0.38, cy = std::copysign(std::pow(std::abs(std::cos(gira)), e), std::cos(gira)), cz = std::copysign(std::pow(std::abs(std::sin(gira)), e), std::sin(gira));
                return c + V3{x * g.lungo / 2, -w * cy, 0.5 * (su + giu) + 0.5 * (su - giu) * cz};
            };
            m.griglia(k, Mat::disco, 20, 12, [&](double u, double q) { return pelle(1 - 2 * q, u); });
            for (double x : {0.45, -0.50}) for (int e : {1, -1}) {
                const V3 su = punto_ala(s.inferiore, g.y + e * 0.04, l, x > 0 ? 0.14 : 0.66, false);
                m.tubo(k, Mat::legno, c + V3{x * g.lungo / 2, e * 0.06, g.alto / 2 - 0.02}, {su.x, su.y + e * 0.07, su.z + 0.01}, 0.017, 0.015, 7);
            }
        }
    }

    void uomini() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::corpo) continue;
            const Mat mt = p.membro == Membro::testa ? Mat::testa : p.membro == Membro::collo ? Mat::sciarpa : p.membro == Membro::mano || p.membro == Membro::piede ? Mat::cuoio : Mat::abito;
            m.ellissoide(static_cast<int>(i), mt, p.cg, (p.membro == Membro::collo ? V3{0.085, 0.10, 0.06} : p.semi) * 1.12, p.membro == Membro::testa ? 16 : 10, p.membro == Membro::testa ? 11 : 7);
        }
        for (const auto& c : a.cavi)
            if (c.tipo == Fune::olio || c.tipo == Fune::benzina || c.tipo == Fune::acqua)
                for (std::size_t j = 0; j + 1 < c.punti.size(); ++j)
                    if (norma(c.punti[j + 1] - c.punti[j]) > 0.02) {
                        const std::size_t t0 = m.t.size();
                        m.tubo(a.id.fus, Mat::metallo, c.punti[j], c.punti[j + 1], c.diametro * 0.7, c.diametro * 0.7, 6, false);
                        for (std::size_t q = t0; q < m.t.size(); ++q) m.t[q].scheletro = true;
                    }
    }
};

}  // namespace kots
