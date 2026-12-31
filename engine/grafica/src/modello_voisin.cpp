// Il Voisin della SIT: la navicella appesa sotto, l'Isotta che spinge, due travi di tubo che si chiudono a V sul timone, quattro ruote su quattro molle.
// Misure dal trittico del LAS, particolari dalle fotografie dei V.1309 e V.1317: dossier 62

#include "pezzi.hpp"

namespace kots {

namespace {
using pezzi::X, pezzi::Y, pezzi::Z;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
std::string lato_di(int l) { return l > 0 ? " sinistro" : " destro"; }

struct ConVoisin : Pezzi {
    Fabbrica& f;
    const Velivolo& a;
    const Scheda& s;
    explicit ConVoisin(Fabbrica& q) : Pezzi{q.m}, f(q), a(q.a), s(q.s) {}

    static constexpr double RITTI[]{-2.03, -3.65};      // [M]

    double mezzo(double x) const { return 0.5 * (f.taglio(x).su + f.taglio(x).giu); }
    V3 trave(double x, int l, bool alto) const {
        const double k = (s.travi.x_muso - x) / (s.travi.x_muso - s.fusoliera.x_fine);
        return {x, l * misto(s.travi.y, 0.035, k), (alto ? 1 : -1) * misto(0.765, 0.598, k)};
    }

    void navicella() {
        const auto& q = s.fusoliera;
        const double w = q.semilarghezza, x1 = s.travi.x_navicella, x0 = f.sez.front().x, xt = x1 + 1.15;
        const int prua = a.id.prua, abit = a.id.abitacolo, fus = a.id.fus, cast = a.id.castello;
        f.tronco(prua, Mat::fusoliera, x0, q.x_abitacolo), f.tronco(abit, Mat::fusoliera, q.x_abitacolo, q.x_posteriore), f.tronco(fus, Mat::fusoliera, q.x_posteriore, xt), f.tronco(cast, Mat::fusoliera, xt, x1);
        for (const auto& [parte, x] : {std::pair{prua, x0}, std::pair{cast, x1}})
            m.griglia(parte, Mat::fusoliera, 28, 2, [&, x = x](double u, double k) { const V3 p = f.guscio(x, u), c{x, 0, mezzo(x)}; return p + (c - p) * (0.98 * k); }, x > 0);
        const struct { int parte; double da, a; } tratti[]{{prua, 2.50, q.x_abitacolo}, {abit, q.x_abitacolo, q.x_posteriore}, {fus, q.x_posteriore, xt}, {cast, xt, x1 + 0.12}};
        for (const auto& t : tratti) {              // l'ossatura è di tubo d'acciaio [F]
            for (double x = t.da - 0.05; x > t.a; x -= 0.34)
                m.griglia(t.parte, Mat::scheletro, 20, 1, [&](double u, double r) { const V3 p = f.guscio(x, u), c{x, 0, mezzo(x)}; return c + (p - c) * (0.965 - 0.05 * r); }, false, true);
            for (double u : {0.125, 0.375, 0.625, 0.875})
                m.griglia(t.parte, Mat::metallo, 1, 5, [&](double r, double k) { const double x = misto(t.da, t.a, k); const V3 p = f.guscio(x, u + 0.008 * (r - 0.5)), c{x, 0, mezzo(x)}; return c + (p - c) * 0.955; }, false, true);
        }
        const double pav = -0.80;                   // il pavimento, coi due finestrini per guardare in giù [F]
        m.griglia(prua, Mat::legno, 2, 5, [&](double u, double k) { const double x = misto(q.x_abitacolo, 2.36, k); return V3{x, (2 * u - 1) * f.taglio(x).w * 0.90, misto(pav, -0.66, k)}; });
        m.griglia(abit, Mat::legno, 2, 6, [&](double u, double k) { const double x = misto(q.x_posteriore, q.x_abitacolo, k); return V3{x, (2 * u - 1) * w * 0.94, pav}; });
        for (double y : {0.17, -0.17}) m.scatola(abit, Mat::vetro, {1.86, y, pav + 0.012}, X, Y, Z, {0.13, 0.09, 0.004}, true);
        const double xq = q.x_abitacolo + 0.02;     // la tavola: due facce
        auto tavola = [&](double u, double k) {
            const double y = (u - 0.5) * 1.80 * w, alto = f.taglio(xq).su * std::pow(std::max(0.0, 1 - std::pow(std::abs(y) / w, 5)), 1 / 5.0) - 0.02;
            return V3{xq, y, -0.30 + (alto + 0.30) * k};
        };
        m.griglia(abit, Mat::legno, 14, 3, tavola, true), m.griglia(prua, Mat::legno, 14, 3, [&](double u, double k) { return tavola(u, k) + V3{0.02, 0, 0}; });
        m.griglia(abit, Mat::legno, 10, 3, [&](double u, double k) { return V3{q.x_posteriore - 0.08, (2 * u - 1) * w * 0.95, misto(pav, -0.16, k)}; });
        // il seggiolino di vimini di chi pilota, una conca col bordo tondo; dietro, la panca di legno [F, foto]
        const int sed = a.trova("seggiolino"), so = a.trova("seggiolino dell'osservatore");
        const double xs = q.x_abitacolo - 0.52, zs = -0.07 + q.z_pilota;
        m.griglia(sed, Mat::cuoio, 18, 5, [&](double u, double k) {
            const double g = 2 * PI * u, dietro = 0.5 - 0.5 * std::cos(g), R = 0.205 + 0.025 * k;
            return V3{xs - 0.03 + R * std::cos(g) , R * std::sin(g), zs + k * (0.03 + 0.30 * dietro * dietro)};
        });
        m.ellissoide(sed, Mat::cuoio, {xs - 0.03, 0, zs + 0.005}, {0.20, 0.20, 0.03}, 14, 5);
        for (int i = 0; i < 18; ++i) { auto o = [&](double g) { const double d = 0.5 - 0.5 * std::cos(g); return V3{xs - 0.03 + 0.232 * std::cos(g), 0.232 * std::sin(g), zs + 0.03 + 0.30 * d * d}; }; m.tubo(sed, Mat::legno, o(2 * PI * i / 18), o(2 * PI * (i + 1) / 18), 0.014, 0.014, 6, false); }
        for (int l : {1, -1}) m.tubo(sed, Mat::metallo, {xs, l * 0.15, zs}, {xs, l * 0.17, pav}, 0.012, 0.012, 6);
        if (so >= 0) {
            const V3 c = a.parti[S(so)].cg;
            m.scatola(so, Mat::legno, {c.x, 0, c.z - 0.01}, X, Y, Z, {0.15, w * 0.92, 0.018});
            for (int l : {1, -1}) m.scatola(so, Mat::legno, {c.x, l * 0.30, 0.5 * (c.z + pav)}, X, Y, Z, {0.12, 0.014, 0.5 * (c.z - pav) - 0.01});
        }
        // la barra e la pedaliera
        m.tubo(abit, Mat::metallo, {xs + 0.38, 0, pav}, {xs + 0.36, 0, -0.10}, 0.016, 0.014, 8), m.tubo(abit, Mat::cuoio, {xs + 0.36, 0, -0.12}, {xs + 0.36, 0, 0.00}, 0.021, 0.020, 8);
        m.tubo(abit, Mat::legno, {xs + 0.70, -0.24, pav + 0.08}, {xs + 0.70, 0.24, pav + 0.08}, 0.018, 0.018, 7);
        // l'orlo dell'apertura, foderato di cuoio
        for (int i = 0; i < 44; ++i) {
            auto o = [&](int j) {
                const double g = 2 * PI * j / 44, cx = std::copysign(std::pow(std::abs(std::cos(g)), 0.45), std::cos(g)), cy = std::copysign(std::pow(std::abs(std::sin(g)), 0.45), std::sin(g));
                const double x = 1.17 + 0.67 * cx, y = 0.355 * cy;
                double z = f.taglio(x).su;
                while (z > -0.6 && !f.dentro({x, std::abs(y) + 0.01, z})) z -= 0.005;
                return V3{x, y, z + 0.010};
            };
            m.tubo(abit, Mat::cuoio, o(i), o(i + 1), 0.017, 0.017, 6, false);
        }
        // la maniglia per tenersi e il faro sul muso, come sul V.1309 [F: fotografia]
        const V3 fa{2.43, 0.30, f.taglio(2.43).su + 0.10}, d{0.97, 0, -0.24};
        m.ellissoide(prua, Mat::cofano, fa - d * 0.02, {0.085, 0.090, 0.090}, 12, 7), m.tubo(prua, Mat::cofano, fa, fa + d * 0.075, 0.090, 0.098, 16, false), m.tubo(prua, Mat::vetro, fa + d * 0.066, fa + d * 0.076, 0.092, 0.070, 14), m.tubo(prua, Mat::metallo, fa + d * 0.070, fa + d * 0.086, 0.100, 0.100, 16, false);
        m.tubo(prua, Mat::metallo, fa - Z * 0.08, {fa.x, fa.y, fa.z - 0.14}, 0.014, 0.018, 7);
        // la navicella sta sull'ala bassa con quattro spezzoni di tubo
        for (double x : {0.52, -0.62}) for (int l : {1, -1}) m.tubo(fus, Mat::metallo, {x, l * f.taglio(x).w * 0.8, mezzo(x)}, {x, l * 0.40, s.inferiore.z}, 0.015, 0.015, 7);
    }

    void travi() {
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, t = a.id.trave[k], c = a.id.codetta[k];
            const double x0 = s.travi.x_muso, xg = s.travi.x_giunto, xf = s.fusoliera.x_fine;
            for (bool alto : {true, false}) {
                m.tubo(t, Mat::metallo, trave(x0 + 0.04, l, alto), trave(xg, l, alto), 0.024, 0.023, 10), m.tubo(c, Mat::metallo, trave(xg, l, alto), trave(xf, l, alto), 0.023, 0.020, 10);
                m.tubo(t, Mat::metallo, trave(xg + 0.09, l, alto), trave(xg - 0.09, l, alto), 0.028, 0.028, 10), m.ellissoide(t, Mat::metallo, trave(x0, l, alto), {0.060, 0.040, 0.036}, 10, 6);
            }
            double prima = x0;
            for (double x : {RITTI[0], RITTI[1], xf}) {
                const int parte = x < xg ? c : t;
                if (x > xf) asta(parte, Mat::metallo, trave(x, l, false), trave(x, l, true), 0.024, 0.014);
                for (bool su : {true, false}) m.tubo(parte, Mat::metallo, trave(prima, l, su), trave(x, l, !su), 0.0026, 0.0026, 4, false), m.ellissoide(parte, Mat::metallo, trave(x, l, su), {0.036, 0.030, 0.030}, 8, 5);
                if (x > xf) for (bool su : {true, false}) m.tubo(parte, Mat::metallo, trave(x, l, su), {x, 0, trave(x, l, su).z}, 0.015, 0.015, 7, false);      // i traversi, da una trave all'altra
                if (x > xf) m.tubo(parte, Mat::metallo, trave(x, l, true), trave(x, -l, false), 0.0026, 0.0026, 4, false);
                prima = x;
            }
        }
        const double xf = s.fusoliera.x_fine;      // l'asse del timone unisce le due punte
        m.tubo(a.id.codetta[0], Mat::metallo, {xf, 0, trave(xf, 1, false).z - 0.05}, {xf, 0, trave(xf, 1, true).z + 0.10}, 0.026, 0.026, 10);
    }

    // L'Isotta V.4: sei cilindri in fila coi carter in vista. Lo scarico va a destra, in un collettore, e di lì nel silenziatore [F che c'era; dove stesse è S]
    void motore() {
        const int mo = a.parte_motore(0);
        const V3 o = a.sede_n(0).dove;
        auto P = [&](double u, double v, double w) { return o + V3{u, v, w}; };
        m.scatola(mo, Mat::metallo, P(0.02, 0, 0.09), X, Y, Z, {0.57, 0.135, 0.095}), m.ellissoide(mo, Mat::metallo, P(0, 0, -0.04), {0.56, 0.120, 0.160}, 14, 7), m.scatola(mo, Mat::metallo, P(0.02, 0, 0.035), X, Y, Z, {0.57, 0.215, 0.013});
        for (int k = 0; k < 6; ++k) {
            const double u = 0.44 - 0.172 * k;
            m.tubo(mo, Mat::cilindro, P(u, 0, 0.18), P(u, 0, 0.50), 0.078, 0.078, 14), m.tubo(mo, Mat::cilindro, P(u, 0, 0.50), P(u, 0, 0.525), 0.078, 0.058, 14), m.tubo(mo, Mat::metallo, P(u, 0, 0.180), P(u, 0, 0.210), 0.086, 0.086, 14);
            for (int g : {1, -1}) {
                const double x = u + g * 0.038;
                m.tubo(mo, Mat::metallo, P(x, 0.030, 0.52), P(x, 0.036, 0.585), 0.013, 0.013, 7), m.scatola(mo, Mat::metallo, P(x, 0, 0.597), X, Y, Z, {0.009, 0.048, 0.008});
            }
            m.tubo(mo, Mat::radiatore, P(u, -0.070, 0.455), P(u - 0.02, -0.165, 0.440), 0.026, 0.030, 10);
            m.tubo(mo, Mat::metallo, P(u, 0.072, 0.455), P(u, 0.145, 0.420), 0.024, 0.024, 8), m.tubo(mo, Mat::metallo, P(u, 0.078, 0.36), P(u, 0.130, 0.21), 0.0040, 0.0040, 4, false);
        }
        m.tubo(mo, Mat::metallo, P(0.52, 0, 0.580), P(-0.50, 0, 0.580), 0.022, 0.022, 10), m.tubo(mo, Mat::metallo, P(0.52, 0, 0.575), P(0.52, 0, 0.15), 0.022, 0.022, 8);
        m.tubo(mo, Mat::metallo, P(0.46, 0.150, 0.415), P(-0.44, 0.150, 0.415), 0.028, 0.028, 9), m.tubo(mo, Mat::metallo, P(0.0, 0.155, 0.405), P(0.0, 0.190, 0.21), 0.032, 0.036, 9), m.ellissoide(mo, Mat::metallo, P(0.0, 0.195, 0.18), {0.060, 0.052, 0.060}, 10, 6);
        for (int g : {1, -1}) m.scatola(mo, Mat::arma, P(0.50, g * 0.110, 0.21), X, Y, Z, {0.042, 0.032, 0.050});
        // il collettore, il gomito e il barile; la bocca guarda in fuori e in giù, prima del cerchio dell'elica
        const double ys = -0.172, zs = 0.440;
        m.tubo(mo, Mat::radiatore, P(0.47, ys, zs), P(-0.46, ys, zs), 0.034, 0.040, 11), curva(mo, Mat::radiatore, {P(0.44, ys, zs), P(0.52, ys - 0.02, zs - 0.03), P(0.55, -0.26, 0.33), P(0.52, -0.345, 0.255), P(0.43, -0.360, 0.235)}, 0.038, 10);
        m.tubo(mo, Mat::radiatore, P(0.42, -0.360, 0.235), P(-0.40, -0.360, 0.235), 0.088, 0.088, 18), m.ellissoide(mo, Mat::radiatore, P(0.42, -0.360, 0.235), {0.040, 0.087, 0.087}, 14, 6), m.ellissoide(mo, Mat::radiatore, P(-0.40, -0.360, 0.235), {0.040, 0.087, 0.087}, 14, 6);
        for (double u : {0.30, 0.02, -0.28}) m.tubo(mo, Mat::arma, P(u + 0.012, -0.360, 0.235), P(u - 0.012, -0.360, 0.235), 0.093, 0.093, 18), m.tubo(mo, Mat::metallo, P(u, -0.300, 0.18), P(u, -0.200, 0.05), 0.010, 0.010, 6);
        m.tubo(mo, Mat::radiatore, P(-0.36, -0.400, 0.18), P(-0.46, -0.500, 0.06), 0.034, 0.038, 11, false);
        m.scatola(mo, Mat::metallo, P(0.55, -0.235, 0.375), X, Y, Z, {0.050, 0.010, 0.050}), m.tubo(mo, Mat::metallo, P(0.58, -0.235, 0.40), P(1.02, -0.35, 0.02), 0.005, 0.005, 5, false);      // la valvola, e il tirante che va alla maniglia
        for (int l : {1, -1}) {                      // i due longheroni che portano il motore, sopra la navicella
            m.tubo(a.id.castello, Mat::metallo, {0.12, l * 0.205, 0.015}, {-1.02, l * 0.205, 0.015}, 0.020, 0.020, 8);
            for (double x : {0.05, -0.40, -0.85}) m.tubo(a.id.castello, Mat::metallo, {x, l * 0.205, 0.01}, {x, l * f.taglio(x).w * 0.85, f.taglio(x).su - 0.02}, 0.014, 0.014, 7);
            m.tubo(a.id.castello, Mat::metallo, {-0.98, l * 0.205, 0.01}, {-0.62, l * 0.40, s.inferiore.z + 0.03}, 0.013, 0.013, 7), m.tubo(a.id.castello, Mat::metallo, {-0.98, l * 0.205, 0.02}, {-0.62, l * 0.45, s.superiore.z - 0.05}, 0.013, 0.013, 7);
        }
        const int cof = a.trova("cofano"), moz = a.mozzo_n(0);
        m.scatola(cof, Mat::cofano, P(0.05, 0, -0.215), X, Y, Z, {0.44, 0.16, 0.030});                      // la vaschetta che raccoglie l'olio
        const V3 c = a.parti[S(moz)].cg;
        m.tubo(mo, Mat::metallo, P(-0.54, 0, 0), c, 0.070, 0.045, 12);
        m.tubo(moz, Mat::metallo, c - X * 0.070, c + X * 0.070, 0.080, 0.080, 14), m.ellissoide(moz, Mat::metallo, c - X * 0.08, {0.055, 0.050, 0.050}, 12, 7);
        for (int g : {1, -1}) for (int k = 0; k < 8; ++k) { const double q = k * PI / 4; m.tubo(moz, Mat::arma, c + V3{g * 0.065, 0.058 * std::cos(q), 0.058 * std::sin(q)}, c + V3{g * 0.084, 0.058 * std::cos(q), 0.058 * std::sin(q)}, 0.008, 0.008, 5); }
        for (int k = 0; k < 2; ++k) {
            const double R = s.motore.diametro_elica / 2, g = k ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.pale_n(0)[S(k)], Mat::pala, 5, 16, [&](double u, double q) {
                    const double t = R * (0.05 + 0.95 * q), corda = 0.225 * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.60) / 0.40, 3.0))) * misto(0.48, 1.0, liscio(0, 0.5, q));
                    const double p = std::atan2(0.48 * R, t), h = (u - 0.5) * corda + 0.025 * std::sin(PI * q), sp = (su ? 1 : -1) * 0.034 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    return c + V3{h * std::sin(p) + sp * std::cos(p), g * (-h * std::cos(p) + sp * std::sin(p)), g * t};
                }, su == (k == 0));
        }
    }

    void radiatori() {      // due pacchi alti che si appoggiano l'uno all'altro come le falde di un tetto [F, foto]
        const V3 o = a.sede_n(0).dove, cima{0.42, 0, 0.93};
        for (int l : {1, -1}) {
            const int ra = a.trova("radiatore" + lato_di(l));
            if (ra < 0) continue;
            const auto& r = a.parti[S(ra)];
            const V3 su = unita(V3{0.02, -l * 0.42, 0.92}), fuori = unita(vett(su, X)) * (l > 0 ? -1.0 : 1.0), av = unita(vett(fuori, su));
            const double e = r.semi.z * 1.03;
            m.scatola(ra, Mat::radiatore, r.cg, av, fuori, su, {0.135, 0.048, e});
            for (double k : {-0.98, -0.5, 0.0, 0.5, 0.98}) m.scatola(ra, Mat::metallo, r.cg + su * (k * e), av, fuori, su, {0.141, 0.054, 0.010});
            m.scatola(ra, Mat::cofano, r.cg + su * (e + 0.030), av, fuori, su, {0.140, 0.056, 0.030}), m.scatola(ra, Mat::cofano, r.cg - su * (e + 0.024), av, fuori, su, {0.140, 0.056, 0.024});
            m.tubo(ra, Mat::radiatore, r.cg + su * (e + 0.05), cima, 0.020, 0.020, 8);
            curva(ra, Mat::radiatore, {cima, {0.10, l * 0.04, 0.80}, o + V3{0.46, l * 0.03, 0.62}}, 0.018, 8);
            curva(ra, Mat::metallo, {r.cg - su * (e + 0.03), {0.22, l * 0.40, r.cg.z - e - 0.02}, o + V3{0.50, l * 0.12, -0.06}}, 0.018, 8);
            const V3 piede{0.62, l * 0.40, f.taglio(0.62).su};                                              // il cavalletto davanti ai pacchi, dai fianchi alla cima
            m.tubo(a.id.fus, Mat::metallo, piede, cima + V3{0.05, l * 0.03, 0}, 0.016, 0.014, 8), m.tubo(a.id.fus, Mat::metallo, {0.24, l * 0.40, f.taglio(0.24).su}, cima + V3{-0.05, l * 0.03, 0}, 0.014, 0.014, 8);
        }
        m.tubo(a.id.fus, Mat::cofano, cima - Z * 0.03, cima + Z * 0.05, 0.036, 0.036, 12), m.tubo(a.id.fus, Mat::metallo, cima + Z * 0.05, cima + Z * 0.10, 0.022, 0.032, 10);      // l'imbuto del rabbocco, sopra l'ala
    }

    void serbatoi() {
        const int ala_ = a.trova("serbatoio a caduta"), dentro = a.trova("serbatoio principale"), olio = a.sede_n(0).olio;
        if (dentro >= 0) { const auto& p = a.parti[S(dentro)]; m.scatola(dentro, Mat::cofano, p.cg, X, Y, Z, p.semi, true); for (double x : {-0.4, 0.4}) m.scatola(dentro, Mat::metallo, p.cg + X * (x * p.semi.x), X, Y, Z, {0.012, p.semi.y + 0.004, p.semi.z + 0.004}, true); }
        if (olio >= 0) { const auto& p = a.parti[S(olio)]; m.scatola(olio, Mat::metallo, p.cg, p.ax, p.ay, p.az, p.semi, true); }
        if (ala_ >= 0) { const auto& p = a.parti[S(ala_)]; m.scatola(ala_, Mat::cofano, p.cg, p.ax, p.ay, p.az, p.semi, true), m.tubo(ala_, Mat::metallo, {p.cg.x - 0.20, p.cg.y, p.cg.z - 0.04}, {-0.15, 0.24, 0.16}, 0.007, 0.007, 6); }
    }

    void coda() {
        const auto& c = s.coda;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, corda = c.corda_stabilizzatore + c.corda_equilibratore, xc = x0 - c.corda_stabilizzatore, b = c.semiapertura, z = c.z_stabilizzatore;
        for (int l : {1, -1}) {
            const int st = a.trova("stabilizzatore" + lato_di(l)), eq = a.trova("equilibratore" + lato_di(l));
            m.tubo(st, Mat::metallo, {xc, 0, z}, {xc, l * b * 0.55, z}, 0.020, 0.016, 8, false);             // il tubo su cui gira tutto il piano [M]
            for (bool su : {true, false})
                m.griglia(eq, Mat::coda, 9, 28, [&](double u, double k) {                                    // dentro si taglia di sbieco, per lasciar girare il timone; fuori l'estremità rientra davanti
                    const double y0 = 0.08 + 0.30 * u, y1 = b - 0.10 * u, y = misto(y0, y1, k), sp = 0.034 * std::pow(std::max(0.0, std::sin(PI * std::pow(std::clamp(u * 0.99 + 0.005, 0.0, 1.0), 0.6))), 0.7);
                    return V3{x0 - corda * u, l * y, z + (su ? 1.0 : -0.6) * sp};
                }, su == (l > 0));
            for (double y = 0.60; y < b; y += 0.30) m.griglia(eq, Mat::scheletro, 5, 1, [&](double u, double k) { return V3{x0 - corda * (0.04 + 0.90 * u), l * y, z + misto(-0.012, 0.024, k)}; }, false, true);
            for (double y : {0.95, 2.05}) for (int e : {1, -1}) {
                m.tubo(eq, Mat::metallo, {xc, l * y, z}, {xc, l * y, z + e * 0.24}, 0.012, 0.005, 5);
                m.tubo(eq, Mat::metallo, {xc, l * y, z + e * 0.235}, {x0 - corda * 0.93, l * y, z}, 0.0024, 0.0024, 4, false);
                m.tubo(st, Mat::metallo, {xc, l * y, z + (e > 0 ? 0.0 : -0.01)}, e > 0 ? V3{s.fusoliera.x_fine, 0, 1.18} : trave(s.fusoliera.x_fine, l, false), 0.0026, 0.0026, 4, false);
            }
        }
        // in mezzo resta un triangolo fermo
        for (bool su : {true, false}) m.griglia(a.id.codetta[0], Mat::coda, 4, 4, [&](double u, double k) { return V3{x0 + 0.10 - 0.42 * u, (2 * k - 1) * (0.05 + 0.06 * u), z + (su ? 0.030 : -0.020) * std::sin(PI * std::clamp(u, 0.05, 0.95))}; }, su);
        // il timone, tutto mobile, dritto davanti e tondo in basso [M]
        static constexpr double ORLO[][2]{{0.00, 1.500}, {0.25, 1.522}, {0.55, 1.545}, {0.800, 1.560}, {0.812, 1.20}, {0.812, 0.80}, {0.805, 0.40}, {0.795, 0.00}, {0.785, -0.40}, {0.775, -0.75}, {0.765, -0.98}, {0.70, -1.060}, {0.55, -1.100}, {0.35, -1.120}, {0.15, -1.110}, {0.03, -1.06}, {0.00, -0.98}, {0.0, -0.4}, {0.0, 0.2}, {0.0, 0.8}};
        constexpr int NS = static_cast<int>(std::size(ORLO));
        const int t = a.trova("timone");
        const double xp = c.x_deriva;
        const V3 centro{xp - 0.41, 0, 0.22};
        for (int l : {1, -1})
            m.griglia(t, Mat::timone, NS * 2, 6, [&](double u, double k) {
                const double q = std::min(u, 0.99999) * NS; const int i = static_cast<int>(q), g = (i + 1) % NS; const double w = q - i;
                const V3 p{xp - misto(ORLO[i][0], ORLO[g][0], w), 0, misto(ORLO[i][1], ORLO[g][1], w)};
                return centro + (p - centro) * (0.01 + 0.99 * k) + Y * (l * 0.022 * std::sqrt(std::max(0.0, 1 - k * k * 0.98)));
            }, l > 0);
        m.tubo(t, Mat::metallo, {xp, 0, -1.02}, {xp, 0, 1.48}, 0.018, 0.013, 7);
        for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xp - 0.10, 0, 0.0}, {xp - 0.10, l * 0.22, 0.0}, 0.012, 0.005, 5), m.tubo(t, Mat::metallo, {xp - 0.10, l * 0.215, 0.0}, {xp - 0.78, 0, 0.10}, 0.0025, 0.0025, 4, false);
        const int p = a.trova("pattino di coda");
        const double zp = s.carrello.z_pattino;
        curva(p, Mat::metallo, {{xp + 0.02, 0, trave(xp, 1, false).z - 0.03}, {xp + 0.02, 0, -1.10}, {xp - 0.10, 0, zp + 0.06}, {xp - 0.26, 0, zp + 0.015}, {xp - 0.42, 0, zp + 0.05}}, 0.015, 7);
    }

    // una gamba che molleggia: un tubo dentro l'altro, e attorno la molla a spirale [F, foto]
    void molla(int parte, V3 su, V3 giu) {
        const V3 d = giu - su, u = unita(d);
        m.tubo(parte, Mat::metallo, su, su + d * 0.80, 0.019, 0.019, 9), m.tubo(parte, Mat::metallo, su + d * 0.78, giu, 0.026, 0.026, 9);
        const int giri = std::max(8, static_cast<int>(norma(d) * 0.70 / 0.040));
        for (int i = 0; i < giri; ++i) cerchio(parte, Mat::arma, su + d * (0.08 + 0.70 * (i + 0.5) / giri), u, 0.044, 0.0095, 12);
        for (double k : {0.065, 0.795}) m.tubo(parte, Mat::metallo, su + d * (k - 0.008), su + d * (k + 0.008), 0.056, 0.056, 12);
    }

    void carrello() {
        const auto& c = s.carrello;
        const int gp = a.trova("gamba di prua");
        const double Y1 = c.y_prua;
        m.tubo(gp, Mat::metallo, {c.x_prua, -Y1 - 0.10, c.z_prua}, {c.x_prua, Y1 + 0.10, c.z_prua}, 0.021, 0.021, 9);
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, g = a.id.gamba[k];
            const V3 nodo{1.22, l * 0.36, f.taglio(1.22).giu + 0.01}, pd{c.x, l * (c.semicarreggiata - 0.18), c.z_asse}, pp{c.x_prua, l * (Y1 - 0.12), c.z_prua};
            molla(gp, {f.sez.front().x + 0.01, l * 0.30, -0.50}, pp);
            m.tubo(gp, Mat::metallo, nodo, pp, 0.019, 0.019, 9), m.tubo(gp, Mat::metallo, {f.sez.front().x, l * 0.30, -0.52}, {c.x_prua, -l * (Y1 - 0.12), c.z_prua}, 0.0030, 0.0030, 4, false);
            molla(g, {c.x - 0.22, l * 0.66, s.inferiore.z - 0.05}, pd), m.tubo(g, Mat::metallo, nodo, pd, 0.021, 0.021, 9), m.tubo(g, Mat::metallo, {-0.62, l * 0.42, s.inferiore.z - 0.03}, pd, 0.014, 0.014, 7);
            m.tubo(g, Mat::metallo, {c.x, l * 0.30, s.inferiore.z - 0.06}, {c.x, -l * 0.70, c.z_asse}, 0.0030, 0.0030, 4, false);
            const int as = a.trova("asse" + lato_di(l)), rp = a.trova(std::string("ruota di prua") + (l > 0 ? " sinistra" : " destra")), r = a.id.ruota[k];
            m.tubo(as, Mat::metallo, {c.x, 0, c.z_asse}, {c.x, l * (c.semicarreggiata + 0.10), c.z_asse}, 0.025, 0.025, 9);
            if (rp >= 0) ruota(rp, a.parti[S(rp)].cg, c.raggio_prua, 0.030);      // davanti a raggi, dietro coperte: così sul V.1317
            if (r < 0) continue;
            const V3 q = a.parti[S(r)].cg;
            const double R = c.raggio_ruota, t = 0.052;
            m.griglia(r, Mat::gomma, 30, 8, [&](double u, double p) { const double h = 2 * PI * u, n = 2 * PI * p, rr = R - t + t * std::cos(n); return q + V3{rr * std::cos(h), t * std::sin(n), rr * std::sin(h)}; }, true);
            for (int f_ : {1, -1}) m.griglia(r, Mat::disco, 26, 3, [&](double u, double p) { const double h = 2 * PI * u, rr = (R - 1.7 * t) * (1 - p) + 0.001; return q + V3{rr * std::cos(h), f_ * (0.032 + 0.045 * p), rr * std::sin(h)}; }, f_ > 0);
            m.tubo(r, Mat::metallo, q - Y * 0.095, q + Y * 0.095, 0.036, 0.036, 9);
            m.tubo(g, Mat::arma, q - Y * (l * 0.085), q - Y * (l * 0.065), 0.165, 0.165, 18);             // il tamburo del freno [F che c'erano]
        }
    }

    void montanti() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::montante && p.tipo != Tipo::cabana) continue;
            asta(static_cast<int>(i), Mat::metallo, p.cg - p.az * p.semi.z, p.cg + p.az * (p.semi.z - 0.030), 0.032, 0.015);
        }
        const auto& w = s.superiore;
        for (int l : {1, -1}) {
            const int al = a.trova("alettone" + lato_di(l)), sp = a.id.sup[l > 0 ? 0U : 1U][2];
            for (double y : {4.75, 6.35}) {
                const V3 q = punto_ala(w, y, l, 1 - w.corda_alettone + 0.02, true), q1 = punto_ala(w, y, l, 1 - w.corda_alettone + 0.02, false);
                m.tubo(al, Mat::metallo, q, q + Z * 0.26, 0.013, 0.005, 6), m.tubo(al, Mat::metallo, q1, q1 - Z * 0.26, 0.013, 0.005, 6);
                for (int e : {1, -1}) m.tubo(al, Mat::metallo, (e > 0 ? q : q1) + Z * (e * 0.255), punto_ala(w, y, l, 0.97, e > 0), 0.0025, 0.0025, 4, false);
            }
            if (sp >= 0)                             // l'ala alta sporge: la regge un puntone di sbieco, dal piede dell'ultimo montante [M]
                for (double g : w.longheroni) asta(sp, Mat::metallo, punto_ala(s.inferiore, s.inferiore.montante_y, l, g, true), punto_ala(w, w.semiapertura - 0.42, l, g, false), 0.026, 0.013);
        }
    }

    void arma() {
        for (const auto& w : a.armi) f.mitraglia(w.parte, w.perno + X * w.raggio, X, Z, true, true);
        if (s.armi.empty()) return;
        const auto& q = s.armi.front();
        const V3 cima{q.x, 0, q.z - 0.105};
        m.tubo(a.id.abitacolo, Mat::metallo, cima - Y * 0.075, cima + Y * 0.075, 0.018, 0.018, 8), m.tubo(a.id.abitacolo, Mat::metallo, cima, cima + Z * 0.05, 0.016, 0.016, 8);
        for (int l : {1, -1}) {                     // quattro gambe di tubo, curvate: due sul muso e due sull'orlo, ai lati di chi pilota [F, foto]
            const V3 pa{1.93, l * 0.27, f.taglio(1.93).su - 0.02}, pd{1.40, l * 0.395, f.taglio(1.40).su - 0.005};
            curva(a.id.abitacolo, Mat::metallo, {pa, {1.86, l * 0.24, 0.42}, {1.75, l * 0.15, 0.66}, cima + Y * (l * 0.07)}, 0.013, 8);
            curva(a.id.abitacolo, Mat::metallo, {pd, {1.47, l * 0.27, 0.34}, {1.56, l * 0.14, 0.62}, cima + Y * (l * 0.07)}, 0.013, 8);
            m.scatola(a.id.abitacolo, Mat::metallo, pa, X, Y, Z, {0.032, 0.028, 0.008}), m.scatola(a.id.abitacolo, Mat::metallo, pd, X, Y, Z, {0.032, 0.022, 0.008});
        }
        for (std::size_t i = 0; i < a.parti.size(); ++i)
            if (const auto& p = a.parti[i]; p.tipo == Tipo::munizioni && p.nome != "rastrelliera delle bombe") m.scatola(static_cast<int>(i), Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
    }

    // La fila di bombe sotto la navicella, messe per lungo una accanto all'altra [F, fotografia del V.1309]
    void bombe() {
        const auto& b = s.bombe;
        const int k = a.trova("rastrelliera delle bombe");
        if (k < 0) return;
        for (double x : {b.x + 0.12, b.x - 0.16}) {
            m.tubo(k, Mat::metallo, {x, -0.46, b.z + 0.115}, {x, 0.46, b.z + 0.115}, 0.014, 0.014, 8);
            for (int l : {1, -1}) m.tubo(k, Mat::metallo, {x, l * 0.36, b.z + 0.115}, {x, l * 0.34, f.taglio(x).giu + 0.01}, 0.010, 0.010, 6);
        }
        for (int n = 0; n < b.quante; ++n) {
            const std::size_t t0 = m.t.size();
            const double R = 0.081, L = 0.24;       // centosessantadue millimetri [F]
            const int fuori = b.quante - 1 - n;                                          // l'ultima appesa, che va via per prima, sta di lato: il peso resta in mezzo
            const V3 c{b.x, (fuori % 2 ? 1 : -1) * ((fuori + 1) / 2) * 0.185, b.z};
            m.tubo(k, Mat::arma, c + X * (L * 0.35), c - X * (L * 0.5), R, R, 14), m.ellissoide(k, Mat::arma, c + X * (L * 0.35), {L * 0.75, R, R}, 14, 8), m.tubo(k, Mat::arma, c - X * (L * 0.5), c - X * (L * 1.35), R, R * 0.30, 14);
            m.tubo(k, Mat::metallo, c + X * (L * 1.06), c + X * (L * 1.22), 0.016, 0.009, 7);
            for (int g = 0; g < 4; ++g) { const double w = PI / 4 + g * PI / 2; m.scatola(k, Mat::metallo, c + V3{-L * 1.28, R * 0.65 * std::cos(w), R * 0.65 * std::sin(w)}, X, {0, std::cos(w), std::sin(w)}, {0, -std::sin(w), std::cos(w)}, {L * 0.22, R * 0.50, 0.002}); }
            for (double x : {-0.16, 0.12}) m.tubo(k, Mat::metallo, c + V3{x, 0, R * 0.9}, {c.x + x, c.y, b.z + 0.105}, 0.007, 0.007, 5);
            for (std::size_t w = t0; w < m.t.size(); ++w) m.t[w].chi = static_cast<std::int16_t>(n + 1);
        }
    }

    void uomini() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::corpo) continue;
            const Mat mt = p.membro == Membro::testa ? Mat::testa : p.membro == Membro::collo ? Mat::sciarpa : p.membro == Membro::mano || p.membro == Membro::piede ? Mat::cuoio : Mat::abito;
            m.ellissoide(static_cast<int>(i), mt, p.cg, p.semi * 1.12, 10, 7);
        }
        for (const auto& c : a.cavi)
            if (c.tipo == Fune::olio || c.tipo == Fune::benzina)
                for (std::size_t j = 0; j + 1 < c.punti.size(); ++j)
                    if (norma(c.punti[j + 1] - c.punti[j]) > 0.02) {
                        const std::size_t t0 = m.t.size();
                        m.tubo(a.id.fus, Mat::metallo, c.punti[j], c.punti[j + 1], c.diametro * 0.7, c.diametro * 0.7, 6, false);
                        for (std::size_t q = t0; q < m.t.size(); ++q) m.t[q].scheletro = true;
                    }
    }
};
}  // namespace

void Fabbrica::voisin() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    ConVoisin t(*this);
    t.navicella(), t.travi(), t.motore(), t.radiatori(), t.serbatoi(), t.coda(), t.carrello(), t.montanti(), t.arma(), t.bombe(), t.uomini();
}

}  // namespace kots
