// Il SAVOIA-Pomilio SP.3: la navicella col motore che spinge, due travi a traliccio nude, tre timoni, due carrelli col pattino.
// Misure dal disegno in scala, particolari dalle fotografie del 4595 e degli altri: dossier 56

#include "pezzi.hpp"

namespace kots {

namespace {
using pezzi::X, pezzi::Y, pezzi::Z;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
std::string lato_di(int l) { return l > 0 ? " sinistro" : " destro"; }

struct ConSpinta : Pezzi {
    Fabbrica& f;
    const Velivolo& a;
    const Scheda& s;
    explicit ConSpinta(Fabbrica& q) : Pezzi{q.m}, f(q), a(q.a), s(q.s) {}

    static constexpr double RITTI[]{-2.50, -4.22, -5.91};      // dove stanno i ritti del traliccio [M]

    double quota(double x, bool alto) const {      // l'asse dei due correnti
        const auto& t = s.travi;
        const double x0 = t.x_muso, k = (x0 - x) / (x0 - s.fusoliera.x_fine), e = alto ? 1 : -1;
        return misto(t.z + e * t.semialtezza, t.z_coda + e * t.semialtezza_coda, k);
    }

    void navicella() {
        const auto& q = s.fusoliera;
        const double w = q.semilarghezza, x1 = s.travi.x_navicella;
        const int prua = a.id.prua, abit = a.id.abitacolo, fus = a.id.fus, cast = a.id.castello;
        const double x0 = f.sez.front().x;
        f.tronco(prua, Mat::fusoliera, x0, q.x_abitacolo), f.tronco(abit, Mat::fusoliera, q.x_abitacolo, q.x_posteriore), f.tronco(fus, Mat::fusoliera, q.x_posteriore, x1 + 1.15), f.tronco(cast, Mat::fusoliera, x1 + 1.15, x1);
        m.griglia(cast, Mat::fusoliera, 28, 2, [&](double u, double k) { const V3 p = f.guscio(x1, u), c{x1 - 0.03, 0, 0}; return p + (c - p) * (0.98 * k); });
        const struct { int parte; double da, a; } tratti[]{{prua, 2.40, q.x_abitacolo}, {abit, q.x_abitacolo, q.x_posteriore}, {fus, q.x_posteriore, x1 + 1.15}, {cast, x1 + 1.15, x1 + 0.35}};
        for (const auto& t : tratti) {
            for (double x = t.da - 0.05; x > t.a; x -= 0.38)
                m.griglia(t.parte, Mat::scheletro, 20, 1, [&](double u, double r) { const V3 p = f.guscio(x, u), c{x, 0, 0}; return c + (p - c) * (0.965 - 0.07 * r); }, false, true);
            for (double u : {0.125, 0.375, 0.625, 0.875})
                m.griglia(t.parte, Mat::legno, 1, 5, [&](double r, double k) { const double x = misto(t.da, t.a, k); const V3 p = f.guscio(x, u + 0.010 * (r - 0.5)), c{x, 0, 0}; return c + (p - c) * 0.955; }, false, true);
        }
        // il pavimento va da prua alla paratia del serbatoio; la tavola degli strumenti sta fra i due uomini
        m.griglia(prua, Mat::legno, 2, 5, [&](double u, double k) { const double x = misto(q.x_abitacolo, 2.42, k); return V3{x, (2 * u - 1) * f.taglio(x).w * 0.90, -0.345}; });
        m.griglia(abit, Mat::legno, 2, 4, [&](double u, double k) { const double x = misto(q.x_posteriore, q.x_abitacolo, k); return V3{x, (2 * u - 1) * w * 0.94, -0.345}; });
        const double xq = q.x_abitacolo + 0.02;
        auto tavola = [&](double u, double k) {
            const double y = (u - 0.5) * 1.84 * w, alto = f.taglio(xq).su * std::pow(std::max(0.0, 1 - std::pow(std::abs(y) / w, 8)), 1 / 8.0) - 0.012;
            return V3{xq, y, 0.18 + (alto - 0.18) * k};
        };
        m.griglia(abit, Mat::legno, 14, 3, tavola, true), m.griglia(prua, Mat::legno, 14, 3, [&](double u, double k) { return tavola(u, k) + V3{0.02, 0, 0}; });
        m.griglia(abit, Mat::legno, 10, 3, [&](double u, double k) { return V3{q.x_posteriore + 0.01, (2 * u - 1) * w * 0.95, misto(-0.345, 0.40, k)}; });
        // il sedile del pilota, la barra e la pedaliera; il seggiolino ribaltabile davanti
        const int sed = a.trova("seggiolino"), so = a.trova("seggiolino dell'osservatore");
        const double xs = q.x_abitacolo - 0.52;
        m.scatola(sed, Mat::cuoio, {xs - 0.02, 0, -0.055}, X, Y, Z, {0.19, 0.19, 0.035}), m.scatola(sed, Mat::legno, {xs - 0.22, 0, 0.17}, unita(V3{1, 0, 0.12}), Y, unita(V3{-0.12, 0, 1}), {0.012, 0.21, 0.24}), m.scatola(sed, Mat::legno, {xs - 0.02, 0, -0.22}, X, Y, Z, {0.17, 0.17, 0.125});
        m.tubo(abit, Mat::metallo, {xs + 0.38, 0, -0.34}, {xs + 0.36, 0, 0.20}, 0.016, 0.014, 8), m.tubo(abit, Mat::cuoio, {xs + 0.36, 0, 0.17}, {xs + 0.36, 0, 0.27}, 0.021, 0.020, 8);
        m.tubo(abit, Mat::legno, {xs + 0.72, -0.24, -0.27}, {xs + 0.72, 0.24, -0.27}, 0.018, 0.018, 7);
        if (so >= 0) m.scatola(so, Mat::cuoio, a.parti[S(so)].cg, X, Y, Z, {0.15, 0.17, 0.028}), m.tubo(so, Mat::metallo, a.parti[S(so)].cg, {a.parti[S(so)].cg.x, 0, -0.34}, 0.020, 0.024, 8);
        // l'orlo dell'apertura davanti è un cerchio di legno imbottito; il parabrezza del pilota è una celluloide tonda
        const double xc = 2.10, zr = f.taglio(xc).su + 0.012;
        for (int i = 0; i < 30; ++i) {
            const double g = 2 * PI * i / 30, h = 2 * PI * (i + 1) / 30;
            m.tubo(prua, Mat::cuoio, {xc + 0.42 * std::cos(g), 0.355 * std::sin(g), zr}, {xc + 0.42 * std::cos(h), 0.355 * std::sin(h), zr}, 0.020, 0.020, 7, false);
        }
        m.griglia(abit, Mat::vetro, 12, 3, [&](double u, double k) {
            const double g = PI * (u - 0.5) * 0.90, y = 0.25 * std::sin(g), x = 1.13 + 0.14 * std::cos(g) - 0.05 * k;
            return V3{x, y, f.taglio(x).su - 0.05 + 0.22 * k * std::sqrt(std::max(0.0, 1 - 0.75 * std::pow(std::abs(2 * u - 1), 3)))};
        });
        // la squadra dei comandi, fuori da ogni fianco: i cavi corrono all'aria fino alla coda
        for (int l : {1, -1}) {
            const V3 alto{1.27, l * (w + 0.055), 0.02}, basso{1.27, l * (w + 0.055), -0.59}, perno{1.27, l * (w + 0.055), -0.28};
            asta(abit, Mat::metallo, basso, alto, 0.022, 0.012), m.tubo(abit, Mat::metallo, perno, {1.27, l * (w - 0.02), -0.28}, 0.022, 0.022, 8);
        }
        // la staffa per salire, e gli obiettivi non ci sono: la macchina fotografica si teneva in mano o si calava dal fianco [S]
        for (double x : {1.88, 1.70}) m.tubo(prua, Mat::metallo, {x, w * 0.8, -0.38}, {x, w * 0.8, -0.52}, 0.008, 0.008, 6);
        m.tubo(prua, Mat::metallo, {1.88, w * 0.8, -0.52}, {1.70, w * 0.8, -0.52}, 0.009, 0.009, 6);
        // i tubi che reggono la navicella fra i montanti: una crociera davanti e una dietro, sopra l'ala bassa [fotografia del 4595]
        for (double x : {0.48, -0.71}) {
            const double zg = f.taglio(x).giu, za = s.inferiore.z + 0.06;
            m.tubo(fus, Mat::metallo, {x, -0.47, zg - 0.02}, {x, 0.47, zg - 0.02}, 0.018, 0.018, 8);
            for (int l : {1, -1}) m.tubo(fus, Mat::metallo, {x, l * 0.47, zg - 0.02}, {x, -l * 0.44, za}, 0.012, 0.012, 7);
        }
        for (int l : {1, -1}) m.tubo(fus, Mat::metallo, {0.48, l * 0.47, f.taglio(0.48).giu - 0.02}, {-0.71, l * 0.47, s.inferiore.z + 0.05}, 0.012, 0.012, 7);
    }

    void travi() {      // quattro correnti di mogano, i ritti, le croci di filo: nessuna pelle
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, t = a.id.trave[k], c = a.id.codetta[k];
            const double y = l * s.travi.y, x0 = s.travi.x_muso, xg = s.travi.x_giunto, xf = s.fusoliera.x_fine;
            auto p = [&](double x, bool alto) { return V3{x, y, quota(x, alto)}; };
            for (bool alto : {true, false}) {
                for (const auto& [parte, da, fin] : {std::tuple{t, x0 + 0.06, xg}, std::tuple{c, xg, xf}}) m.tubo(parte, Mat::legno, p(da, alto), p(fin, alto), 0.030, 0.027, 10);
                m.tubo(t, Mat::metallo, p(xg + 0.10, alto), p(xg - 0.10, alto), 0.034, 0.034, 10);      // il manicotto del giunto
                m.ellissoide(t, Mat::metallo, p(x0, alto), {0.075, 0.045, 0.040}, 10, 6);
            }
            double prima = x0;
            for (int j = 0; j < 4; ++j) {
                const double x = j < 3 ? RITTI[j] : xf;
                const int parte = x < xg ? c : t;
                if (j < 3) asta(parte, Mat::legno, p(x, false), p(x, true), 0.026, 0.017);
                else m.tubo(parte, Mat::metallo, p(x, false), p(x, true), 0.022, 0.022, 9);
                for (bool su : {true, false}) m.tubo(parte, Mat::metallo, p(prima, su), p(x, !su), 0.0028, 0.0028, 4, false);
                for (bool su : {true, false}) m.scatola(parte, Mat::metallo, p(x, su), X, Y, Z, {0.040, 0.033, 0.033});
                prima = x;
            }
        }
        // in cima ai ritti di coda corre un tubo da una trave all'altra: ci passa anche il palo del timone di mezzo [M]
        const double xf = s.fusoliera.x_fine, z = quota(xf, true);
        m.tubo(a.id.codetta[0], Mat::legno, {xf, s.travi.y, z}, {xf, 0, z}, 0.022, 0.022, 9), m.tubo(a.id.codetta[1], Mat::legno, {xf, -s.travi.y, z}, {xf, 0, z}, 0.022, 0.022, 9);
        for (int l : {1, -1}) {                     // e un filo, dietro l'elica, impedisce alle travi di allontanarsi
            m.tubo(a.id.trave[l > 0 ? 0U : 1U], Mat::metallo, {RITTI[0], l * s.travi.y, quota(RITTI[0], true)}, {RITTI[0], 0, (quota(RITTI[0], true) + quota(RITTI[0], false)) / 2}, 0.0028, 0.0028, 4, false);
            m.tubo(a.id.trave[l > 0 ? 0U : 1U], Mat::metallo, {RITTI[0], l * s.travi.y, quota(RITTI[0], false)}, {RITTI[0], 0, (quota(RITTI[0], true) + quota(RITTI[0], false)) / 2}, 0.0028, 0.0028, 4, false);
        }
    }

    // Il Fiat A.12 allo scoperto: sei cilindri separati in fila, il basamento nella navicella, gli scarichi a sinistra
    void motore() {
        const auto& sd = a.sede_n(0);
        const int mo = a.parte_motore(0);
        const V3 o = sd.dove;
        auto P = [&](double u, double v, double w) { return o + V3{u, v, w}; };
        m.scatola(mo, Mat::metallo, P(0.02, 0, 0.12), X, Y, Z, {0.72, 0.150, 0.110}), m.ellissoide(mo, Mat::metallo, P(0, 0, -0.03), {0.70, 0.130, 0.170}, 14, 7);
        m.scatola(mo, Mat::metallo, P(0.02, 0, 0.055), X, Y, Z, {0.72, 0.235, 0.014});
        for (int k = 0; k < 6; ++k) {
            const double u = 0.525 - 0.205 * k;      // il primo cilindro sta dietro il radiatore, l'ultimo quasi sull'elica
            m.scatola(mo, Mat::cilindro, P(u, 0, 0.415), X, Y, Z, {0.090, 0.098, 0.190});                                   // la camicia d'acqua, di lamiera saldata
            m.tubo(mo, Mat::cilindro, P(u, 0, 0.605), P(u, 0, 0.632), 0.092, 0.070, 14), m.tubo(mo, Mat::metallo, P(u, 0, 0.200), P(u, 0, 0.235), 0.100, 0.100, 14);
            for (int g : {1, -1}) m.tubo(mo, Mat::metallo, P(u + g * 0.060, 0.099, 0.29), P(u + g * 0.060, 0.106, 0.29), 0.010, 0.010, 6), m.tubo(mo, Mat::metallo, P(u + g * 0.060, 0.099, 0.52), P(u + g * 0.060, 0.106, 0.52), 0.010, 0.010, 6);
            for (int g : {1, -1}) {                  // due valvole per parte: le molle in vista, i bilancieri dall'asse a camme
                const double x = u + g * 0.045;
                m.tubo(mo, Mat::metallo, P(x, 0.040, 0.625), P(x, 0.046, 0.700), 0.015, 0.015, 7), m.tubo(mo, Mat::metallo, P(x, -0.040, 0.625), P(x, -0.046, 0.700), 0.015, 0.015, 7);
                m.scatola(mo, Mat::radiatore, P(x, 0, 0.712), X, Y, Z, {0.010, 0.056, 0.009});
                m.tubo(mo, Mat::radiatore, P(x, 0.090, 0.575), P(x - 0.015, 0.165, 0.585), 0.027, 0.030, 10, false);          // sei coppie di bocche corte, a sinistra
                m.tubo(mo, Mat::arma, P(x - 0.014, 0.160, 0.5845), P(x - 0.015, 0.166, 0.585), 0.025, 0.025, 10);
            }
            m.tubo(mo, Mat::metallo, P(u, -0.090, 0.555), P(u, -0.150, 0.520), 0.027, 0.027, 8);                              // aspirazione, a destra
            m.tubo(mo, Mat::metallo, P(u, -0.095, 0.44), P(u, -0.140, 0.27), 0.0045, 0.0045, 4, false), m.tubo(mo, Mat::metallo, P(u, 0.098, 0.44), P(u, 0.150, 0.26), 0.0045, 0.0045, 4, false);
        }
        m.tubo(mo, Mat::radiatore, P(0.63, 0, 0.695), P(-0.60, 0, 0.695), 0.026, 0.026, 10), m.ellissoide(mo, Mat::metallo, P(0.63, 0, 0.695), {0.040, 0.036, 0.040}, 9, 6);
        m.tubo(mo, Mat::metallo, P(0.63, 0, 0.68), P(0.63, 0, 0.20), 0.026, 0.026, 8);
        m.tubo(mo, Mat::metallo, P(0.54, -0.155, 0.515), P(-0.52, -0.155, 0.515), 0.032, 0.032, 9);
        for (double u : {0.24, -0.24}) m.tubo(mo, Mat::metallo, P(u, -0.160, 0.505), P(u, -0.195, 0.27), 0.034, 0.040, 9), m.ellissoide(mo, Mat::metallo, P(u, -0.200, 0.24), {0.065, 0.055, 0.065}, 10, 6);      // i carburatori
        for (int g : {1, -1}) m.scatola(mo, Mat::arma, P(0.60, g * 0.120, 0.26), X, Y, Z, {0.045, 0.035, 0.055});              // i due magneti
        const int moz = a.mozzo_n(0);
        const V3 c = a.parti[S(moz)].cg;
        m.tubo(mo, Mat::metallo, P(-0.68, 0, 0), c, 0.075, 0.045, 12);
        // la coppa dell'olio sporge sotto il ventre [M]
        const int cof = a.trova("cofano");
        m.griglia(cof, Mat::cofano, 16, 8, [&](double u, double k) {
            const double g = PI * (1 + u), x = misto(-0.13, -0.94, k), giu = misto(0.13, 0.0, std::pow(std::max(0.0, (k - 0.55) / 0.45), 1.6));
            return V3{x, 0.25 * std::copysign(std::pow(std::abs(std::cos(g)), 0.45), std::cos(g)), f.taglio(x).giu + 0.02 - (giu + 0.02) * std::pow(std::abs(std::sin(g)), 0.45)};
        });
        m.scatola(cof, Mat::cofano, {-0.13, 0, f.taglio(-0.13).giu - 0.05}, X, Y, Z, {0.005, 0.245, 0.075});
        // l'elica
        m.tubo(moz, Mat::metallo, c - X * 0.075, c + X * 0.075, 0.085, 0.085, 14), m.ellissoide(moz, Mat::metallo, c - X * 0.09, {0.065, 0.055, 0.055}, 12, 7);
        for (int g : {1, -1}) for (int k = 0; k < 8; ++k) { const double q = k * PI / 4; m.tubo(moz, Mat::arma, c + V3{g * 0.07, 0.062 * std::cos(q), 0.062 * std::sin(q)}, c + V3{g * 0.090, 0.062 * std::cos(q), 0.062 * std::sin(q)}, 0.009, 0.009, 5); }
        for (int k = 0; k < 2; ++k) {
            const double R = s.motore.diametro_elica / 2, g = k ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.pale_n(0)[S(k)], Mat::pala, 5, 16, [&](double u, double q) {
                    const double t = R * (0.05 + 0.95 * q), corda = 0.235 * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.55) / 0.45, 3.0))) * misto(0.50, 1.0, liscio(0, 0.45, q));
                    const double p = std::atan2(0.52 * R, t), h = (u - 0.5) * corda + 0.03 * std::sin(PI * q), sp = (su ? 1 : -1) * 0.036 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    return c + V3{h * std::sin(p) + sp * std::cos(p), g * (-h * std::cos(p) + sp * std::sin(p)), g * t};
                }, su == (k == 0));
        }
    }

    void radiatori() {      // due pacchi alti ai fianchi: tubetti ritti fra due vaschette, tenuti da tre fasce [M]
        const V3 o = a.sede_n(0).dove;
        for (int l : {1, -1}) {
            const int ra = a.trova("radiatore" + lato_di(l));
            if (ra < 0) continue;
            const auto& r = a.parti[S(ra)];
            const V3 c = r.cg, e = r.semi;
            const double z0 = c.z - e.z + 0.08, z1 = c.z + e.z - 0.09;
            for (int g : {1, -1}) {
                m.griglia(ra, Mat::radiatore, 5, 14, [&](double u, double k) { return V3{c.x + g * e.x * 0.96, c.y + (2 * u - 1) * e.y * 0.94, misto(z0, z1, k)}; }, g < 0);
                m.griglia(ra, Mat::radiatore, 9, 14, [&](double u, double k) { return V3{c.x + (2 * u - 1) * e.x * 0.96, c.y + g * e.y * 0.94, misto(z0, z1, k)}; }, g > 0);
            }
            for (double z : {misto(z0, z1, 0.25), misto(z0, z1, 0.5), misto(z0, z1, 0.75)}) m.scatola(ra, Mat::metallo, {c.x, c.y, z}, X, Y, Z, {e.x + 0.004, e.y + 0.004, 0.011});
            m.scatola(ra, Mat::cofano, {c.x, c.y, c.z - e.z + 0.040}, X, Y, Z, {e.x + 0.008, e.y + 0.010, 0.042});
            m.griglia(ra, Mat::cofano, 20, 8, [&](double u, double k) {      // la vaschetta alta, bombata
                const double g = 2 * PI * u, h = PI / 2 * std::max(0.0, (k - 0.45) / 0.55), R = k < 0.45 ? 1 : std::cos(h) * 0.999 + 0.001;
                return V3{c.x + (e.x + 0.008) * R * std::copysign(std::pow(std::abs(std::cos(g)), 0.35), std::cos(g)), c.y + (e.y + 0.010) * R * std::copysign(std::pow(std::abs(std::sin(g)), 0.35), std::sin(g)), z1 + 0.055 * std::min(1.0, k / 0.45) + 0.035 * (k < 0.45 ? 0 : std::sin(h))};
            });
            m.tubo(ra, Mat::metallo, {c.x + 0.13, c.y, c.z + e.z - 0.01}, {c.x + 0.13, c.y, c.z + e.z + 0.045}, 0.026, 0.020, 9);
            const double y = l * 0.135;                                      // l'acqua calda: lungo tutto il motore, in alto, e da lì alla vaschetta
            curva(ra, Mat::radiatore, {o + V3{-0.56, y * 0.5, 0.62}, o + V3{-0.64, y, 0.70}, o + V3{-0.64, y, 0.80}, o + V3{-0.56, y, 0.83}, {c.x - e.x - 0.10, y, o.z + 0.81}, {c.x - 0.02, l * 0.40, o.z + 0.79}, {c.x, l * (std::abs(c.y) - e.y + 0.01), o.z + 0.78}}, 0.021, 8);
            curva(ra, Mat::metallo, {{c.x - e.x, c.y, c.z - e.z + 0.05}, {c.x - e.x - 0.12, c.y, c.z - e.z + 0.05}, {c.x - e.x - 0.17, l * (s.fusoliera.semilarghezza - 0.02), c.z - e.z + 0.06}}, 0.022, 8);
            for (double z : {c.z - 0.42, c.z + 0.18}) for (double x : {-0.10, 0.10}) m.tubo(r.genitore, Mat::metallo, {c.x + x, l * (s.fusoliera.semilarghezza - 0.01), z}, {c.x + x, c.y - l * e.y, z}, 0.011, 0.011, 6);
        }
    }

    void serbatoi() {
        const int ala_ = a.trova("serbatoio a caduta"), dentro = a.trova("serbatoio principale"), olio = a.sede_n(0).olio;
        if (dentro >= 0) { const auto& p = a.parti[S(dentro)]; m.scatola(dentro, Mat::cofano, p.cg, X, Y, Z, p.semi, true); for (double x : {-0.4, 0.4}) m.scatola(dentro, Mat::metallo, p.cg + X * (x * p.semi.x), X, Y, Z, {0.012, p.semi.y + 0.004, p.semi.z + 0.004}, true); }
        if (olio >= 0) { const auto& p = a.parti[S(olio)]; m.scatola(olio, Mat::metallo, p.cg, p.ax, p.ay, p.az, p.semi, true); }
        if (ala_ < 0) return;
        const auto& p = a.parti[S(ala_)];      // il serbatoio nell'ala: sul dorso resta un coperchio a sella col suo tappo [M]
        const auto& w = s.superiore;
        for (bool su : {true, false})
            m.griglia(ala_, Mat::cofano, 12, 7, [&](double u, double k) {
                const double x = p.cg.x + p.semi.x * 1.10 * (1 - 2 * u), y = std::abs(p.cg.y) + p.semi.y * 1.25 * (2 * k - 1), corda = std::clamp((w.x_attacco - x) / w.corda, 0.02, 0.98);
                const V3 q = punto_ala(w, y, -1, corda, su);
                return q + Z * ((su ? 1 : -1) * (0.004 + (su ? 0.050 : 0.018) * std::pow(std::sin(PI * u), 0.7) * std::pow(std::max(0.0, std::sin(PI * k)), 0.5)));
            }, su);
        const V3 q = punto_ala(w, std::abs(p.cg.y), -1, std::clamp((w.x_attacco - p.cg.x - 0.20) / w.corda, 0.02, 0.98), true);
        m.tubo(ala_, Mat::metallo, q + Z * 0.03, q + Z * 0.085, 0.034, 0.030, 10);
        m.tubo(ala_, Mat::metallo, {p.cg.x - 0.20, p.cg.y, p.cg.z - 0.05}, {-0.10, -0.40, 0.42}, 0.008, 0.008, 6);      // la benzina scende per il montante
    }

    void coda() {
        const auto& c = s.coda;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, z = c.z_stabilizzatore;
        for (int l : {1, -1}) {
            const int st = a.trova("stabilizzatore" + lato_di(l)), eq = a.trova("equilibratore" + lato_di(l));
            for (bool su : {true, false}) {
                const double e = su ? 1 : -1;
                m.griglia(st, Mat::coda, 7, 28, [&](double u, double k) {      // curvo sopra e un poco cavo sotto; in punta va di sbieco
                    const double y = b * k, le = x0 - std::pow(std::max(0.0, y - (b - 0.55)) / 0.55, 1.25) * c.corda_stabilizzatore * 0.96, sp = std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.62 + 0.03, 0.0, 1.0))));
                    return V3{misto(le, xc, u), l * y, z + (su ? 0.050 : -0.018) * sp};
                }, su == (l > 0));
                m.griglia(eq, Mat::coda, 4, 28, [&](double u, double k) {
                    const double y = 0.02 + b * k, t = std::clamp((y - b + 0.30) / 0.32, 0.0, 1.0), fondo = c.corda_equilibratore * (1 - 0.50 * (1 - std::sqrt(std::max(0.0, 1 - t * t))));
                    return V3{xc - 0.012 - fondo * u, l * y, z + 0.010 + e * 0.024 * (1 - 0.92 * u)};
                }, su == (l > 0));
            }
            for (double y = 0.29; y < b; y += 0.29)
                m.griglia(st, Mat::scheletro, 5, 1, [&](double u, double k) { return V3{misto(x0 - 0.05, xc, u), l * y, z + misto(-0.014, 0.040, k)}; }, false, true);
            for (double x : {x0 - 0.16, xc + 0.04}) m.griglia(st, Mat::legno, 1, 6, [&](double u, double k) { return V3{x, l * (b - 0.50) * k, z + misto(-0.014, 0.040, u)}; }, false, true);
            for (double y : {s.travi.y + 0.35, s.travi.y - 0.62}) for (int e : {1, -1}) {      // due coppie di squadrette per parte, coi loro fili [M]
                m.tubo(eq, Mat::metallo, {xc - 0.030, l * y, z}, {xc - 0.030, l * y, z + e * 0.19}, 0.012, 0.005, 5);
                m.tubo(eq, Mat::metallo, {xc - 0.030, l * y, z + e * 0.185}, {xc - 0.42, l * y, z + 0.015}, 0.0025, 0.0025, 4, false);
            }
            const V3 cima{s.fusoliera.x_fine, l * s.travi.y, quota(s.fusoliera.x_fine, true)};
            for (double y : {b - 0.45, 0.70}) m.tubo(a.id.codetta[l > 0 ? 0U : 1U], Mat::metallo, cima, {xc + 0.05, l * y, z + 0.05}, 0.0028, 0.0028, 4, false);
            for (double x : {x0 - 0.10}) m.tubo(a.id.codetta[l > 0 ? 0U : 1U], Mat::metallo, {x, l * s.travi.y, quota(x, false)}, {x, l * s.travi.y, z + 0.02}, 0.014, 0.014, 7);
        }
        // tre timoni uguali, senza deriva: davanti al palo, sopra il corrente alto, sporge il compensatore [M]
        static constexpr double ORLO[][2]{{0.085, 0.21}, {0.35, 0.310}, {0.60, 0.41}, {0.690, 0.470}, {0.736, 0.56}, {0.765, 0.68}, {0.785, 0.80}, {0.820, 1.05}, {0.855, 1.28}, {0.880, 1.47}, {0.872, 1.56}, {0.830, 1.63}, {0.745, 1.675}, {0.630, 1.685}, {0.500, 1.665}, {0.420, 1.64},
                                          {0.240, 1.545}, {0.055, 1.43}, {-0.080, 1.315}, {-0.200, 1.19}, {-0.255, 1.110}, {-0.270, 1.04}, {-0.260, 0.955}, {-0.225, 0.895}, {-0.165, 0.870}, {-0.02, 0.868}, {0.0, 0.84}, {0.0, 0.55}, {0.015, 0.23}};
        constexpr int NS = static_cast<int>(std::size(ORLO));
        const char* quale[]{"timone sinistro", "timone centrale", "timone destro"};
        const double xp = c.x_deriva;
        for (int j = 0; j < 3; ++j) {
            const int t = a.trova(quale[j]);
            const double y = (1 - j) * s.travi.y;
            const V3 centro{xp - 0.42, y, 0.98};
            for (int l : {1, -1})
                m.griglia(t, Mat::timone, NS * 2, 5, [&](double u, double k) {
                    const double q = std::min(u, 0.99999) * NS; const int i = static_cast<int>(q), g = (i + 1) % NS; const double w = q - i;
                    const V3 p{xp - misto(ORLO[i][0], ORLO[g][0], w), y, misto(ORLO[i][1], ORLO[g][1], w)};
                    return centro + (p - centro) * (0.01 + 0.99 * k) + Y * (l * 0.022 * std::sqrt(std::max(0.0, 1 - k * k * 0.98)));
                }, l > 0);
            m.tubo(t, Mat::metallo, {xp, y, 0.23}, {xp, y, 1.40}, 0.016, 0.012, 7);
            for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xp - 0.03, y, 0.71}, {xp - 0.03, y + l * 0.24, 0.71}, 0.012, 0.005, 5), m.tubo(t, Mat::metallo, {xp - 0.03, y + l * 0.235, 0.71}, {xp - 0.76, y, 1.03}, 0.0025, 0.0025, 4, false);
            if (j == 1) {          // quello di mezzo gira su un ritto suo, fra il piano e il tubo che unisce le travi
                const int regge = a.parti[S(t)].genitore;
                m.tubo(regge, Mat::metallo, {xp + 0.02, y, z}, {xp + 0.02, y, quota(s.fusoliera.x_fine, true)}, 0.018, 0.018, 8);
                for (int l : {1, -1}) m.tubo(regge, Mat::metallo, {xp + 0.02, y, 0.82}, {xc + 0.70, y + l * 0.35, z + 0.05}, 0.0028, 0.0028, 4, false);
            }
        }
        for (int l : {1, -1}) {        // i pattini: di legno, incurvati all'indietro, sotto il ritto di coda
            const int p = a.trova("pattino di coda" + lato_di(l));
            const double y = l * s.travi.y, xf = s.fusoliera.x_fine;
            const V3 basso{xf, y, -0.17};
            m.tubo(p, Mat::metallo, {xf, y, quota(xf, false)}, basso, 0.022, 0.022, 8), m.tubo(p, Mat::metallo, basso, {xf + 0.42, y, quota(xf + 0.42, false)}, 0.013, 0.013, 7);
            m.tubo(p, Mat::gomma, {xf - 0.028, y, 0.02}, {xf - 0.028, y, -0.06}, 0.040, 0.040, 9);
            curva(p, Mat::legno, {{xf - 0.030, y, 0.45}, {xf - 0.030, y, -0.10}, {xf - 0.045, y, -0.20}, {xf - 0.085, y, -0.29}, {xf - 0.145, y, -0.355}, {xf - 0.235, y, s.carrello.z_pattino + 0.02}}, 0.020, 8);
        }
    }

    void carrello() {      // per parte: un V di tubi davanti, un puntone dietro, un pattino fra le due ruote coperte [M, fotografia]
        const auto& c = s.carrello;
        const auto& w = s.inferiore;
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, g = a.id.gamba[k];
            const double y = l * s.travi.y, L = c.semicarreggiata, xa = w.x_attacco - w.longheroni[0] * w.corda, xd = w.x_attacco - w.longheroni[1] * w.corda, zp = -1.84;
            const V3 davanti{1.045, y, zp}, dietro{-0.16, y, zp}, su_a = punto_ala(w, s.travi.y, l, w.longheroni[0], false), su_d = punto_ala(w, s.travi.y, l, w.longheroni[1], false);
            for (int e : {1, -1}) {
                const V3 v = Y * (e * 0.055);
                asta(g, Mat::metallo, davanti + v * 1.4, su_a + v * 0.4, 0.034, 0.018), asta(g, Mat::metallo, dietro + v * 1.4, su_a + v * 0.4 - X * 0.03, 0.034, 0.018);
            }
            asta(g, Mat::metallo, dietro, su_d, 0.034, 0.018);
            m.tubo(g, Mat::metallo, {xa + 0.09, y, su_a.z}, {xa - 0.10, y, su_a.z}, 0.035, 0.035, 8), m.tubo(g, Mat::metallo, {xd + 0.06, y, su_d.z}, {xd - 0.06, y, su_d.z}, 0.030, 0.030, 8);
            // il pattino: una tavola di frassino che davanti si alza, e dietro finisce in una balestra che striscia
            const V3 v[]{{1.58, y, -1.70}, {1.50, y, -1.775}, {1.38, y, -1.835}, {1.22, y, -1.86}, {1.045, y, -1.865}, {0.34, y, -1.87}, {-0.36, y, -1.87}};
            for (int j = 0; j < 6; ++j) { const V3 d = v[j + 1] - v[j], x = unita(d); m.scatola(g, Mat::legno, (v[j] + v[j + 1]) * 0.5, x, Y, vett(x, Y), {norma(d) / 2 + 0.006, 0.050, 0.022}); }
            m.scatola(g, Mat::metallo, {-0.30, y, -1.855}, X, Y, Z, {0.065, 0.060, 0.045}), curva(g, Mat::metallo, {{-0.36, y, -1.885}, {-0.46, y, -1.915}, {-0.54, y, -1.95}}, 0.012, 6);
            const V3 o{c.x, y, c.z_asse};
            const int as = a.trova("asse" + lato_di(l));
            m.tubo(as, Mat::metallo, o - Y * (L + 0.10), o + Y * (L + 0.10), 0.026, 0.026, 9);
            m.tubo(as, Mat::gomma, o - Y * 0.085, o + Y * 0.085, 0.064, 0.064, 12), m.scatola(g, Mat::legno, o - Z * 0.055, X, Y, Z, {0.12, 0.050, 0.040});
            for (int e : {1, -1}) {
                const int r = a.trova("ruota" + std::string(l > 0 ? " sinistra" : " destra") + (e > 0 ? " esterna" : " interna"));
                if (r < 0) continue;
                const V3 q = a.parti[S(r)].cg;
                const double R = c.raggio_ruota, t = 0.048;
                m.griglia(r, Mat::gomma, 30, 8, [&](double u, double p) { const double h = 2 * PI * u, n = 2 * PI * p, rr = R - t + t * std::cos(n); return q + V3{rr * std::cos(h), t * std::sin(n), rr * std::sin(h)}; }, true);
                for (int f_ : {1, -1})
                    m.griglia(r, Mat::disco, 26, 3, [&](double u, double p) { const double h = 2 * PI * u, rr = (R - 1.7 * t) * (1 - p) + 0.001; return q + V3{rr * std::cos(h), f_ * (0.030 + 0.052 * p), rr * std::sin(h)}; }, f_ > 0);
                m.tubo(r, Mat::metallo, q - Y * 0.095, q + Y * 0.095, 0.034, 0.034, 9);
            }
            for (double x : {su_a.x, su_d.x}) m.tubo(g, Mat::metallo, {x == su_a.x ? davanti.x : dietro.x, y, zp}, {x, 0, w.z - 0.05}, 0.0032, 0.0032, 4, false);      // le croci di filo verso la mezzeria
        }
    }

    void montanti() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            const int k = static_cast<int>(i);
            if (p.tipo != Tipo::montante && p.tipo != Tipo::cabana) continue;
            const V3 su = p.cg + p.az * (p.semi.z - 0.035), giu = p.cg - p.az * p.semi.z;
            asta(k, Mat::metallo, giu, su, 0.036, 0.017);      // tubo d'acciaio schiacciato, uguale per tutti
        }
        for (int l : {1, -1}) for (double y : {s.superiore.interno_y, s.superiore.montante_y})      // le squadrette degli alettoni, col filo che li unisce
            for (bool alta : {true, false}) {
                const auto& w = alta ? s.superiore : s.inferiore;
                if (y < w.inizio_alettone) continue;
                const int al = a.trova(std::string(alta ? "alettone" : "alettone inferiore") + lato_di(l));
                const V3 q = punto_ala(w, y, l, 1 - w.corda_alettone + 0.02, alta), d = unita(V3{0.10, 0, alta ? 1.0 : -1.0});
                m.tubo(al, Mat::metallo, q, q + d * 0.36, 0.015, 0.006, 6), m.tubo(al, Mat::metallo, q + d * 0.355, punto_ala(w, y, l, 0.97, alta), 0.0026, 0.0026, 4, false);
            }
    }

    // Un Fiat-Revelli per due treppiedi: davanti all'anello, e fra i due posti per chi arriva da dietro [M]
    void arma() {
        for (const auto& w : a.armi) {
            f.mitraglia(w.parte, w.perno + X * w.raggio, X, Z, true, true);
            const auto& q = s.armi.front();
            std::vector<V3> dove{{q.x, q.y, q.z}};
            if (w.perni.size() > 1) dove.push_back({q.poppa_x, 0, q.poppa_z});
            for (std::size_t j = 0; j < dove.size(); ++j) {
                const V3 cima = dove[j] - Z * 0.095;
                m.anello(a.id.prua, Mat::metallo, cima, w.raggio, 0.013, 18);
                const V3 piedi[2][3]{{{2.47, 0.0, 0.0}, {2.28, 0.33, 0.0}, {2.28, -0.33, 0.0}}, {{1.60, 0.22, 0.0}, {1.60, -0.22, 0.0}, {1.32, 0.0, 0.0}}};
                for (const V3& p : piedi[j]) {
                    const V3 giu{p.x, p.y, f.taglio(p.x).su + 0.005};
                    m.tubo(a.id.prua, Mat::metallo, giu, cima + unita(V3{giu.x - cima.x, giu.y, 0}) * w.raggio, 0.011, 0.009, 7), m.scatola(a.id.prua, Mat::metallo, giu, X, Y, Z, {0.030, 0.030, 0.008});
                }
            }
        }
        for (std::size_t i = 0; i < a.parti.size(); ++i)
            if (const auto& p = a.parti[i]; p.tipo == Tipo::munizioni && p.nome != "rastrelliera delle bombe") m.scatola(static_cast<int>(i), Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
    }

    // La rastrelliera: due traverse sotto l'ala bassa, fuori dalla navicella, con le ogive chiare in fila [fotografia del 4595]
    void bombe() {
        const auto& b = s.bombe;
        const int k = a.trova("rastrelliera delle bombe");
        if (k < 0) return;
        const double z = b.z, alto = s.inferiore.z - 0.045;
        for (double x : {b.x + 0.16, b.x - 0.16}) {
            m.tubo(k, Mat::legno, {x, -0.98, z + 0.105}, {x, 0.98, z + 0.105}, 0.020, 0.020, 8);
            for (int l : {1, -1}) for (double y : {0.36, 0.82}) m.tubo(k, Mat::metallo, {x, l * y, z + 0.105}, {x, l * y, alto + 0.03}, 0.010, 0.010, 6);
        }
        for (int n = 0; n < b.quante; ++n) {
            const std::size_t t0 = m.t.size();
            const auto& q = s.bomba(n);
            const double R = q.kg > 12 ? 0.074 : q.kg > 8.5 ? 0.064 : q.kg > 5 ? 0.055 : 0.044, L = q.kg > 12 ? 0.27 : q.kg > 5 ? 0.20 : 0.145, l = n % 2 ? -1 : 1;
            const int posto = n / 2;                                   // da fuori verso dentro, una per parte: il peso resta in mezzo
            V3 c{b.x, 0, z};
            if (q.kg < 5) c = {b.x + (posto % 2 ? -0.17 : 0.17), n == b.quante - 1 && b.quante % 2 ? 0.0 : l * (0.90 - 0.13 * posto), z + 0.01};
            else if (q.che == Ordigno::incendiaria) c = {b.x - 0.30, l * 0.70, z + 0.01};
            else c.y = l * (posto == 0 ? 0.80 : 0.56);
            m.tubo(k, Mat::arma, c + X * (L * 0.5), c - X * (L * 0.6), R, R, 12), m.ellissoide(k, Mat::arma, c + X * (L * 0.5), {L * 0.62, R, R}, 12, 7), m.tubo(k, Mat::arma, c - X * (L * 0.6), c - X * (L * 1.35), R, R * 0.35, 12);
            m.tubo(k, Mat::metallo, c + X * (L * 1.08), c + X * (L * 1.25), 0.018, 0.010, 7);
            for (int g = 0; g < 4; ++g) { const double w = PI / 4 + g * PI / 2; m.scatola(k, Mat::metallo, c + V3{-L * 1.30, R * 0.7 * std::cos(w), R * 0.7 * std::sin(w)}, X, {0, std::cos(w), std::sin(w)}, {0, -std::sin(w), std::cos(w)}, {L * 0.22, R * 0.55, 0.002}); }
            for (double x : {-0.08, 0.08}) m.tubo(k, Mat::metallo, c + V3{x, 0, R * 0.96}, {c.x + x, c.y, z + 0.09}, 0.008, 0.008, 5);
            for (std::size_t w = t0; w < m.t.size(); ++w) m.t[w].chi = static_cast<std::int16_t>(n + 1);
        }
    }

    void uomini() {                    // il modello grezzo: chi si vede davvero è disegnato a parte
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

void Fabbrica::spinta() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    ConSpinta t(*this);
    t.navicella(), t.travi(), t.motore(), t.radiatori(), t.serbatoi(), t.coda(), t.carrello(), t.montanti(), t.arma(), t.bombe(), t.uomini();
}

}  // namespace kots
