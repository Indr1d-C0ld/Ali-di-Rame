// Il Macchi M.5: uno scafo di compensato col suo redan, il pilota davanti alle ali, l'Isotta in gondola fra i due piani e l'elica che spinge.
// Misure dalle tavole di M. Digmayer, particolari dalle fotografie di Sant'Andrea: dossier 63

#include "pezzi.hpp"

namespace kots {

namespace {
using pezzi::X, pezzi::Y, pezzi::Z;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
std::string lato_di(int l) { return l > 0 ? " sinistro" : " destro"; }

struct ConScafo : Pezzi {
    Fabbrica& f;
    const Velivolo& a;
    const Scheda& s;
    explicit ConScafo(Fabbrica& q) : Pezzi{q.m}, f(q), a(q.a), s(q.s) {}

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

    void scafo() {
        const auto& q = s.fusoliera;
        const double x0 = f.sez.front().x, xr = s.scafo.x_redan, x1 = q.x_fine;
        f.tronco(a.id.fus, Mat::fusoliera, x0, q.x_abitacolo), f.tronco(a.id.abitacolo, Mat::fusoliera, q.x_abitacolo, xr + 0.010);
        m.griglia(a.id.abitacolo, Mat::fusoliera, 28, 1, [&](double u, double k) { return f.guscio(xr + 0.010 * (1 - k) - 1e-6 * k, u); });      // il gradino del redan
        f.tronco(coda_dello_scafo, Mat::fusoliera, xr - 1e-6, q.x_coda), f.tronco(trave, Mat::fusoliera, q.x_coda, x1);
        for (const auto& [parte, x] : {std::pair{a.id.fus, x0}, std::pair{trave, x1}})
            m.griglia(parte, Mat::fusoliera, 28, 2, [&, x = x](double u, double k) { const V3 p = f.guscio(x, u), c{x, 0, mezzo(x)}; return p + (c - p) * (0.98 * k); }, x > 0);
        // l'ossatura di frassino: ordinate ogni trenta centimetri, quattro correnti e la chiglia
        for (double x = x0 - 0.12; x > x1 + 0.1; x -= 0.30)
            m.griglia(di(x), Mat::scheletro, 20, 1, [&](double u, double r) { const V3 p = f.guscio(x, u), c{x, 0, mezzo(x)}; return c + (p - c) * (0.965 - 0.09 * r); }, false, true);
        const double tagli[]{x0 - 0.08, q.x_abitacolo, xr + 0.02, xr - 0.02, q.x_coda, x1 + 0.05};
        for (int t = 0; t < 5; ++t) {
            if (t == 2) continue;
            const int parte = t == 0 ? a.id.fus : t == 1 ? a.id.abitacolo : t == 3 ? coda_dello_scafo : trave;
            for (double u : {0.125, 0.375, 0.625, 0.875, 0.75})
                m.griglia(parte, Mat::legno, 1, 6, [&](double r, double k) { const double x = misto(tagli[t], tagli[t + 1], k); const V3 p = f.guscio(x, u + 0.012 * (r - 0.5)), c{x, 0, mezzo(x)}; return c + (p - c) * 0.95; }, false, true);
        }
        // le orecchie: la lista che corre sullo spigolo e butta in fuori gli spruzzi; il paramezzale sotto la chiglia, fino al redan
        for (int l : {1, -1})
            for (double x = 2.45; x > -2.10; x -= 0.15) {
                const double y = x - 0.15 < xr && x > xr ? xr + 0.012 : x - 0.15;
                m.tubo(di(x - 0.05), Mat::legno, spigolo(x, l), spigolo(y, l), 0.017, 0.017, 6, false);
                if (y > xr) continue;
                if (x > xr) m.tubo(coda_dello_scafo, Mat::legno, spigolo(xr - 0.002, l), spigolo(x - 0.15, l), 0.017, 0.017, 6, false);
            }
        for (double x = 2.45; x > xr + 0.02; x -= 0.15) { const double y = std::max(xr + 0.012, x - 0.15); m.tubo(di(x - 0.05), Mat::legno, {x, 0, f.taglio(x).giu - 0.006}, {y, 0, f.taglio(y).giu - 0.006}, 0.020, 0.020, 6, false); }
        // il pagliolo
        const double pav = -0.27;
        m.griglia(a.id.abitacolo, Mat::legno, 2, 5, [&](double u, double k) { const double x = misto(q.x_posteriore + 0.02, q.x_abitacolo, k); return V3{x, (2 * u - 1) * fianco(x, pav) * 0.95, pav}; });
        m.griglia(a.id.fus, Mat::legno, 2, 4, [&](double u, double k) { const double x = misto(q.x_abitacolo, 1.75, k); return V3{x, (2 * u - 1) * fianco(x, pav + 0.08 * k) * 0.93, pav + 0.08 * k}; });
        // la gassa di prua, le due bitte e l'àncora a quattro marre sul ponte [S: un idrovolante non andava in mare senza]
        cerchio(a.id.fus, Mat::metallo, {x0 + 0.022, 0, 0.30}, Y, 0.032, 0.008, 14);
        for (int l : {1, -1}) { const double x = -1.35, z = f.taglio(x).su; m.tubo(coda_dello_scafo, Mat::metallo, {x, l * 0.17, z - 0.01}, {x, l * 0.17, z + 0.055}, 0.014, 0.014, 8), m.tubo(coda_dello_scafo, Mat::metallo, {x - 0.05, l * 0.17, z + 0.052}, {x + 0.05, l * 0.17, z + 0.052}, 0.010, 0.010, 7); }
        // il portello d'ispezione sul dorso, dietro le ali, e i golfari per la gru
        const double xp = -1.75, zp = f.taglio(xp).su;
        m.scatola(coda_dello_scafo, Mat::legno, {xp, 0, zp + 0.004}, X, Y, Z, {0.17, 0.13, 0.010});
        for (int l : {1, -1}) m.scatola(coda_dello_scafo, Mat::metallo, {xp + 0.13 * l, 0.10, zp + 0.016}, X, Y, Z, {0.018, 0.012, 0.006});
    }

    void posto() {
        const auto& q = s.fusoliera;
        const int abit = a.id.abitacolo, sed = a.trova("seggiolino");
        const double xq = q.x_abitacolo + 0.02, w = f.taglio(xq).w, giu = -0.02, alto = f.taglio(xq).su - 0.02;
        auto tavola = [&](double u, double k) { const double z = misto(giu, alto, k); return V3{xq, (2 * u - 1) * std::min(w * 0.96, fianco(xq, z) * 0.96), z}; };
        m.griglia(abit, Mat::legno, 14, 5, tavola, true), m.griglia(a.id.fus, Mat::legno, 14, 5, [&](double u, double k) { return tavola(u, k) + X * 0.02; });
        m.griglia(abit, Mat::legno, 10, 4, [&](double u, double k) { const double z = misto(-0.27, f.taglio(0.12).su - 0.02, k); return V3{0.12, (2 * u - 1) * fianco(0.12, z) * 0.96, z}; });
        if (sed >= 0) {                              // una conca di compensato con lo schienale basso, foderata
            const V3 c = a.parti[S(sed)].cg;
            m.griglia(sed, Mat::legno, 18, 5, [&](double u, double k) {
                const double g = 2 * PI * u, dietro = 0.5 - 0.5 * std::cos(g), R = 0.200 + 0.030 * k;
                return V3{c.x + R * std::cos(g), R * 1.05 * std::sin(g), c.z - 0.01 + k * (0.04 + 0.34 * dietro * dietro)};
            }, false);
            m.ellissoide(sed, Mat::cuoio, c + Z * 0.005, {0.19, 0.20, 0.035}, 14, 5);
            for (int l : {1, -1}) m.tubo(sed, Mat::metallo, {c.x, l * 0.15, c.z}, {c.x, l * 0.16, -0.27}, 0.012, 0.012, 6);
        }
        const double xs = 0.93;                      // la barra col suo manico, e la pedaliera
        m.tubo(abit, Mat::metallo, {xs + 0.02, 0, -0.27}, {xs, 0, 0.09}, 0.016, 0.014, 8), m.tubo(abit, Mat::cuoio, {xs, 0, 0.08}, {xs, 0, 0.20}, 0.020, 0.018, 8);
        m.tubo(abit, Mat::legno, {1.40, -0.22, -0.33 + 0.10}, {1.40, 0.22, -0.33 + 0.10}, 0.018, 0.018, 7);
        for (int i = 0; i < 40; ++i) {               // l'orlo dell'apertura, foderato di cuoio
            auto o = [&](int j) {
                const double g = 2 * PI * j / 40, x = 0.60 + 0.41 * std::copysign(std::pow(std::abs(std::cos(g)), 0.70), std::cos(g)), y = 0.285 * std::copysign(std::pow(std::abs(std::sin(g)), 0.70), std::sin(g));
                double z = f.taglio(x).su;
                while (z > 0 && !f.dentro({x, std::abs(y) + 0.005, z})) z -= 0.004;
                return V3{x, y, z + 0.010};
            };
            m.tubo(abit, Mat::cuoio, o(i), o(i + 1), 0.019, 0.019, 6, false);
        }
        // un parabrezza da poco, basso [F: fotografie]
        const double xv = 1.13, zv = f.taglio(xv).su - 0.010;
        for (int i = 0; i < 6; ++i) {
            auto p = [&](int j, double k) { const double g = -1.05 + 2.10 * j / 6; return V3{xv - 0.16 * (1 - std::cos(g)) - 0.07 * k, 0.21 * std::sin(g) * (1 - 0.06 * k), zv + 0.105 * k}; };
            m.griglia(a.id.fus, Mat::vetro, 1, 1, [&](double u, double k) { return p(i, k) + (p(i + 1, k) - p(i, k)) * u; }, false, true);
            m.tubo(a.id.fus, Mat::metallo, p(i, 1), p(i + 1, 1), 0.0028, 0.0028, 5, false), m.tubo(a.id.fus, Mat::metallo, p(i, 0), p(i + 1, 0), 0.006, 0.006, 5, false);
            if (i % 2 == 0) m.tubo(a.id.fus, Mat::metallo, p(i, 0), p(i, 1), 0.0022, 0.0022, 5, false);
        }
        // il mirino, e le due Fiat col castello sotto il ponte: fuori viene solo la canna, in una scanalatura [F: le aperture ai lati della prua]
        // l'anello sta all'altezza dell'occhio, e il suo raggio è l'anticipo su un bersaglio che attraversa a 160 km/h
        V3 occhio{0.71, 0, 0.70};
        for (const auto& t_ : a.parti) if (t_.membro == Membro::testa && t_.posto == 0) occhio = t_.cg + V3{0.16, 0, 0.04};      // come ArmiDelPilota::occhio
        const double xa = 1.42, zm = occhio.z, R = a.armi.empty() ? 0.05 : (xa - occhio.x) * 44.4 / a.scheda().armi[0].v0;
        m.tubo(a.id.fus, Mat::arma, {xa, 0, f.taglio(xa).su - 0.01}, {xa, 0, zm - R}, 0.0042, 0.0030, 6);
        cerchio(a.id.fus, Mat::arma, {xa, 0, zm}, X, R, 0.0020, 28), cerchio(a.id.fus, Mat::arma, {xa, 0, zm}, X, R / 3, 0.0013, 16);
        for (int k = 0; k < 4; ++k) { const V3 d = Y * std::cos(k * PI / 2) + Z * std::sin(k * PI / 2); m.tubo(a.id.fus, Mat::arma, V3{xa, 0, zm} + d * (R / 3), V3{xa, 0, zm} + d * R, 0.0011, 0.0011, 4, false); }
        m.tubo(a.id.fus, Mat::arma, {2.18, 0, f.taglio(2.18).su - 0.01}, {2.18, 0, zm - 0.006}, 0.0045, 0.0030, 6), m.tubo(a.id.fus, Mat::cofano, {2.18, 0, zm - 0.007}, {2.18, 0, zm + 0.007}, 0.0065, 0.0065, 8);
        for (const auto& w_ : a.armi) {
            const V3 c = a.parti[S(w_.parte)].cg;
            f.mitraglia(w_.parte, c + X * 0.10, X, Z, true, false, false);
            const double xb = 2.30;
            m.tubo(a.id.fus, Mat::arma, {xb, c.y, c.z + 0.02}, {xb + 0.16, c.y, c.z + 0.02}, 0.024, 0.022, 10), m.tubo(a.id.fus, Mat::cofano, {xb - 0.02, c.y, c.z + 0.02}, {xb + 0.030, c.y, c.z + 0.02}, 0.048, 0.048, 14, false);
        }
        for (std::size_t i = 0; i < a.parti.size(); ++i)
            if (const auto& p = a.parti[i]; p.tipo == Tipo::munizioni) m.scatola(static_cast<int>(i), Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
    }

    // L'Isotta V.4B: sei cilindri in fila dentro una gondola di lamiera, il radiatore in testa, la manovella davanti [M, F: fotografie]
    void motore() {
        const int mo = a.parte_motore(0), cof = a.trova("cofano"), moz = a.mozzo_n(0), ra = a.trova("radiatore");
        const V3 o = a.sede_n(0).dove;
        auto P = [&](double u, double v, double w) { return o + V3{u, v, w}; };
        m.scatola(mo, Mat::metallo, P(0.00, 0, 0.05), X, Y, Z, {0.57, 0.135, 0.095}), m.ellissoide(mo, Mat::metallo, P(0, 0, -0.06), {0.56, 0.120, 0.150}, 14, 7);
        for (int k = 0; k < 6; ++k) {
            const double u = 0.44 - 0.172 * k;
            m.tubo(mo, Mat::cilindro, P(u, 0, 0.13), P(u, 0, 0.45), 0.078, 0.078, 14), m.tubo(mo, Mat::cilindro, P(u, 0, 0.45), P(u, 0, 0.475), 0.078, 0.058, 14), m.tubo(mo, Mat::metallo, P(u, 0, 0.150), P(u, 0, 0.180), 0.086, 0.086, 14);
            for (int g : {1, -1}) {
                const double x = u + g * 0.038;
                m.tubo(mo, Mat::metallo, P(x, 0.030, 0.47), P(x, 0.036, 0.535), 0.013, 0.013, 7), m.scatola(mo, Mat::metallo, P(x, 0, 0.547), X, Y, Z, {0.009, 0.048, 0.008});
            }
            m.tubo(mo, Mat::metallo, P(u, 0.072, 0.405), P(u, 0.145, 0.370), 0.024, 0.024, 8);
            curva(mo, Mat::radiatore, {P(u, -0.070, 0.405), P(u - 0.02, -0.150, 0.400), P(u - 0.07, -0.230, 0.440)}, 0.028, 9);      // sei tromboncini a destra, uno per cilindro [S]
        }
        m.tubo(mo, Mat::metallo, P(0.52, 0, 0.530), P(-0.50, 0, 0.530), 0.022, 0.022, 10), m.tubo(mo, Mat::metallo, P(-0.52, 0, 0.525), P(-0.52, 0, 0.12), 0.022, 0.022, 8);
        m.tubo(mo, Mat::metallo, P(0.46, 0.150, 0.365), P(-0.44, 0.150, 0.365), 0.028, 0.028, 9), m.tubo(mo, Mat::metallo, P(0, 0.155, 0.355), P(0, 0.190, 0.17), 0.032, 0.036, 9), m.ellissoide(mo, Mat::metallo, P(0, 0.195, 0.13), {0.060, 0.052, 0.060}, 12, 7);
        for (int g : {1, -1}) m.scatola(mo, Mat::arma, P(-0.50, g * 0.110, 0.16), X, Y, Z, {0.042, 0.032, 0.050});
        // la gondola: una scatola di lamiera arrotondata, aperta sopra, che dietro si chiude a barca verso l'elica
        auto guscio = [&](double x, double u) {      // u da 0 a 1 gira da un orlo all'altro passando di sotto
            const double k = liscio(-0.72, -0.10, x), w = misto(0.13, 0.255, k), fondo = misto(-0.13, -0.24, liscio(-0.75, -0.2, x)), orlo = 0.17, g = PI * u, e = 0.42;
            return P(x, w * std::copysign(std::pow(std::abs(std::cos(g)), e), std::cos(g)), orlo + (fondo - orlo) * std::pow(std::sin(g), e));
        };
        m.griglia(cof, Mat::cofano, 22, 9, [&](double u, double k) { return guscio(misto(0.76, -0.78, k), u); });
        m.griglia(cof, Mat::cofano, 22, 9, [&](double u, double k) { const V3 p = guscio(misto(0.76, -0.78, k), u); return p + (P(p.x - o.x, 0, 0) - p) * 0.03; }, true);
        m.griglia(cof, Mat::cofano, 10, 3, [&](double u, double k) { const V3 p = guscio(-0.78, u); return p + (P(-0.78, 0, 0.0) - p) * (0.75 * k); });
        for (int l : {1, -1}) m.tubo(cof, Mat::metallo, guscio(0.76, l > 0 ? 0 : 1), guscio(-0.20, l > 0 ? 0 : 1), 0.010, 0.010, 6, false), m.tubo(cof, Mat::metallo, guscio(-0.20, l > 0 ? 0 : 1), guscio(-0.78, l > 0 ? 0 : 1), 0.010, 0.010, 6, false);
        if (ra >= 0) {                               // a nido d'ape, con la cassa di lamiera e il tappo; dal mezzo sbuca l'albero della manovella
            const auto& r = a.parti[S(ra)];
            m.scatola(ra, Mat::radiatore, r.cg, X, Y, Z, {0.050, 0.225, 0.265});
            for (int l : {1, -1}) m.scatola(ra, Mat::cofano, r.cg + Y * (l * 0.238), X, Y, Z, {0.064, 0.014, 0.290});
            m.scatola(ra, Mat::cofano, r.cg + Z * 0.292, X, Y, Z, {0.066, 0.252, 0.030}), m.scatola(ra, Mat::cofano, r.cg - Z * 0.282, X, Y, Z, {0.066, 0.252, 0.020});
            m.tubo(ra, Mat::metallo, r.cg + Z * 0.32, r.cg + Z * 0.365, 0.030, 0.030, 10);
            curva(ra, Mat::radiatore, {r.cg + V3{-0.05, 0.10, 0.27}, r.cg + V3{-0.16, 0.10, 0.36}, P(0.44, 0.03, 0.50)}, 0.020, 8);
            m.tubo(mo, Mat::arma, {r.cg.x + 0.04, 0, r.cg.z - 0.03}, {r.cg.x + 0.17, 0, r.cg.z - 0.03}, 0.014, 0.014, 8), m.tubo(mo, Mat::arma, {r.cg.x + 0.16, 0, r.cg.z - 0.03}, {r.cg.x + 0.16, 0, r.cg.z - 0.25}, 0.012, 0.012, 7), m.tubo(mo, Mat::legno, {r.cg.x + 0.15, 0, r.cg.z - 0.245}, {r.cg.x + 0.27, 0, r.cg.z - 0.245}, 0.017, 0.017, 8);
        }
        // il castello: due longheroni di frassino, e otto montanti che scendono allargandosi sullo scafo [M]
        for (int l : {1, -1}) {
            m.scatola(cof, Mat::legno, P(0.0, l * 0.205, -0.265), X, Y, Z, {0.74, 0.028, 0.035});
            for (double x : {0.56, -0.46}) {
                const double giu = f.taglio(o.x + x).su - 0.02;
                asta(a.id.abitacolo, Mat::legno, {o.x + x, l * 0.36, giu}, P(x, l * 0.205, -0.29), 0.034, 0.018);
                asta(a.id.abitacolo, Mat::legno, {o.x + x * 0.94, l * 0.38, giu}, P(-x * 0.15, l * 0.205, -0.29), 0.026, 0.014);
            }
        }
        const int olio = a.sede_n(0).olio;
        if (olio >= 0) { const auto& p = a.parti[S(olio)]; m.scatola(olio, Mat::metallo, p.cg, p.ax, p.ay, p.az, p.semi, true); }
        const V3 c = a.parti[S(moz)].cg;
        m.tubo(mo, Mat::metallo, P(-0.54, 0, 0), c, 0.070, 0.045, 12);
        m.tubo(moz, Mat::metallo, c - X * 0.070, c + X * 0.070, 0.080, 0.080, 14), m.ellissoide(moz, Mat::metallo, c - X * 0.08, {0.055, 0.050, 0.050}, 12, 7);
        for (int g : {1, -1}) for (int k = 0; k < 8; ++k) { const double q = k * PI / 4; m.tubo(moz, Mat::arma, c + V3{g * 0.065, 0.058 * std::cos(q), 0.058 * std::sin(q)}, c + V3{g * 0.084, 0.058 * std::cos(q), 0.058 * std::sin(q)}, 0.008, 0.008, 5); }
        for (int k = 0; k < 2; ++k) {
            const double R = s.motore.diametro_elica / 2, g = k ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.pale_n(0)[S(k)], Mat::pala, 5, 16, [&](double u, double q) {
                    const double t = R * (0.05 + 0.95 * q), corda = 0.215 * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.62) / 0.38, 3.0))) * misto(0.48, 1.0, liscio(0, 0.5, q));
                    const double p = std::atan2(0.52 * R, t), h = (u - 0.5) * corda + 0.030 * std::sin(PI * q), sp = (su ? 1 : -1) * 0.034 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    return c + V3{h * std::sin(p) + sp * std::cos(p), g * (-h * std::cos(p) + sp * std::sin(p)), g * t};
                }, su == (k == 0));
        }
    }

    void serbatoi() {
        const int ala_ = a.trova("serbatoio a caduta"), dentro = a.trova("serbatoio principale");
        if (dentro >= 0) { const auto& p = a.parti[S(dentro)]; m.scatola(dentro, Mat::cofano, p.cg, X, Y, Z, p.semi, true); for (double x : {-0.5, 0.5}) m.scatola(dentro, Mat::metallo, p.cg + X * (x * p.semi.x), X, Y, Z, {0.012, p.semi.y + 0.004, p.semi.z + 0.004}, true); }
        if (ala_ >= 0) { const auto& p = a.parti[S(ala_)]; m.scatola(ala_, Mat::cofano, p.cg, p.ax, p.ay, p.az, p.semi, true), m.tubo(ala_, Mat::metallo, {p.cg.x - 0.10, p.cg.y - 0.20, p.cg.z - 0.05}, {0.10, 0.18, 1.72}, 0.007, 0.007, 6); }
    }

    void coda() {
        const auto& c = s.coda;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = x0 - c.corda_stabilizzatore, b = c.semiapertura, z = c.z_stabilizzatore;
        auto davanti = [&](double y) { return x0 - 0.42 * std::pow(std::abs(y) / b, 2.2); };        // il bordo d'attacco scappa indietro verso la punta [M]
        auto dietro = [&](double y) { const double k = std::abs(y) / b; return xc - c.corda_equilibratore * (k < 0.72 ? 1.0 : std::sqrt(std::max(0.05, 1 - std::pow((k - 0.72) / 0.30, 2)))); };
        for (int l : {1, -1}) {
            const int st = a.trova("stabilizzatore" + lato_di(l)), eq = a.trova("equilibratore" + lato_di(l));
            for (bool su : {true, false}) {
                m.griglia(st, Mat::coda, 7, 16, [&](double u, double k) { const double y = b * k; return V3{misto(davanti(y), xc, u), l * y, z + (su ? 1 : -1) * 0.030 * std::pow(std::max(0.0, std::sin(PI * (0.06 + 0.52 * u))), 0.8)}; }, su == (l > 0));
                m.griglia(eq, Mat::coda, 6, 16, [&](double u, double k) { const double y = misto(0.13 * u, b * 0.995, k); return V3{misto(xc - 0.012, dietro(y), u), l * y, z + (su ? 1 : -1) * 0.028 * (1 - u * 0.93)}; }, su == (l > 0));
            }
            for (double y = 0.22; y < b; y += 0.24) m.griglia(st, Mat::scheletro, 4, 1, [&](double u, double k) { return V3{misto(davanti(y) - 0.02, xc, u), l * y, z + misto(-0.022, 0.022, k)}; }, false, true), m.griglia(eq, Mat::scheletro, 4, 1, [&](double u, double k) { return V3{misto(xc - 0.02, dietro(y) + 0.02, u), l * y, z + misto(-0.020, 0.020, k) * (1 - 0.8 * u)}; }, false, true);
            for (double x : {x0 - 0.16, xc + 0.04}) m.tubo(st, Mat::legno, {x, l * 0.86, z - 0.025}, {x + 0.05, l * f.taglio(x).w * 0.85, f.taglio(x).giu + 0.16}, 0.018, 0.018, 8);      // i puntoni di sotto [M]
            for (int e : {1, -1}) m.tubo(eq, Mat::metallo, {xc - 0.05, l * 0.34, z}, {xc - 0.05, l * 0.34, z + e * 0.17}, 0.011, 0.005, 5), m.tubo(eq, Mat::metallo, {xc - 0.05, l * 0.34, z + e * 0.165}, {xc - 0.42, l * 0.34, z}, 0.0024, 0.0024, 4, false);
            m.tubo(a.trova("deriva"), Mat::metallo, {xc + 0.10, 0, z + c.altezza * 0.72}, {xc + 0.10, l * 0.86, z + 0.02}, 0.0026, 0.0026, 4, false);
        }
        // la deriva cresce dalla pinna dello scafo; il timone è alto e tondo, e scende fin sotto il piano di coda [M]
        const int de = a.trova("deriva"), t = a.trova("timone");
        const double xt = c.x_deriva - c.corda_deriva / 2, cima = s.z_deriva + c.altezza, z0 = s.z_deriva - 0.10;
        auto fronte = [&](double k) { return xt + 0.05 + (c.corda_deriva - 0.02) * std::pow(1 - std::pow(k, 1.7), 0.75); };
        for (int l : {1, -1}) {
            m.griglia(de, Mat::coda, 7, 10, [&](double u, double k) { return V3{misto(fronte(k), xt, u), l * 0.030 * std::pow(std::max(0.0, std::sin(PI * (0.05 + 0.50 * u))), 0.8), misto(z0, cima - 0.10, k)}; }, l < 0);
            static constexpr double ORLO[][2]{{0.0, -0.44}, {0.12, -0.46}, {0.30, -0.36}, {0.47, -0.16}, {0.58, 0.10}, {0.62, 0.38}, {0.60, 0.66}, {0.52, 0.90}, {0.38, 1.08}, {0.20, 1.17}, {0.04, 1.14}, {0.0, 1.02}, {0.0, 0.70}, {0.0, 0.35}, {0.0, 0.0}, {0.0, -0.25}};
            constexpr int NS = static_cast<int>(std::size(ORLO));
            const V3 centro{xt - 0.27, 0, s.z_deriva + 0.38};
            m.griglia(t, Mat::timone, NS * 2, 6, [&](double u, double k) {
                const double q = std::min(u, 0.99999) * NS; const int i = static_cast<int>(q), g = (i + 1) % NS; const double w = q - i;
                const V3 p{xt - 0.014 - misto(ORLO[i][0], ORLO[g][0], w), 0, s.z_deriva + misto(ORLO[i][1], ORLO[g][1], w)};
                return centro + (p - centro) * (0.01 + 0.99 * k) + Y * (l * 0.022 * std::sqrt(std::max(0.0, 1 - k * k * 0.98)));
            }, l > 0);
            m.tubo(t, Mat::metallo, {xt - 0.05, 0, s.z_deriva - 0.12}, {xt - 0.05, l * 0.20, s.z_deriva - 0.12}, 0.011, 0.005, 5), m.tubo(t, Mat::metallo, {xt - 0.05, l * 0.195, s.z_deriva - 0.12}, {xt - 0.50, 0, s.z_deriva - 0.05}, 0.0025, 0.0025, 4, false);
        }
        m.tubo(t, Mat::metallo, {xt, 0, s.z_deriva - 0.44}, {xt, 0, cima - 0.02}, 0.016, 0.012, 7);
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

    void montanti() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::montante && p.tipo != Tipo::cabana) continue;
            asta(static_cast<int>(i), Mat::legno, p.cg - p.az * p.semi.z, p.cg + p.az * (p.semi.z - 0.030), p.tipo == Tipo::cabana ? 0.046 : 0.042, 0.020);
        }
        const auto& w = s.superiore;
        for (int l : {1, -1}) {                      // le squadrette dell'alettone
            const int al = a.trova("alettone" + lato_di(l));
            const double y = 4.75;
            for (int e : {1, -1}) {
                const V3 q = punto_ala(w, y, l, 1 - w.corda_alettone + 0.02, e > 0);
                m.tubo(al, Mat::metallo, q, q + Z * (e * 0.20), 0.011, 0.005, 6), m.tubo(al, Mat::metallo, q + Z * (e * 0.195), punto_ala(w, y, l, 0.97, e > 0), 0.0025, 0.0025, 4, false);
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
}  // namespace

void Fabbrica::scafo() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    ConScafo t(*this);
    t.coda_dello_scafo = a.trova("fusoliera posteriore"), t.trave = a.trova("trave di coda");
    t.scafo(), t.posto(), t.motore(), t.serbatoi(), t.coda(), t.galleggianti(), t.montanti(), t.uomini();
}

}  // namespace kots
