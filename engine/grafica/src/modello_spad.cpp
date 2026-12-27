// Lo SPAD VII: il muso a tamburo col radiatore tondo e le persiane, le due file di cilindri sotto le bugne, i tubi di scarico lunghi fino al pilota,
// le aste rigide degli alettoni, la coda. Forme lette sulle fotografie: docs/ricerca/19_spad7.md

#include "fabbrica.hpp"

namespace kots {

namespace {
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
}

void Fabbrica::corpo_spad() {
    const auto& f = s.fusoliera;
    const int cof = a.trova("cofano"), ra = a.trova("radiatore"), fus = a.id.fus;
    const bool t13 = s.spad13();       // il XIII ha il muso più corto, l'asse dell'elica alzato dal riduttore e due guance al posto delle bugne [dossier 28]
    const double asse = s.motore.z_elica, D = f.sezioni.front().x - 1.52, xs0 = t13 ? 0.46 : 0.38, xs1 = t13 ? -0.08 : -0.30, us0 = 0.643, us1 = 0.857;
    const int se = a.serbatoi[0].parte;
    tronco(cof, Mat::cofano, sez.front().x, 0.50), tronco(fus, Mat::fusoliera, 0.50, xs0), tronco(fus, Mat::fusoliera, xs1, f.x_abitacolo);
    // il fondo del serbatoio è un pezzo di pancia: quando lo si butta resta l'apertura, e dentro si vedono la vasca, le traverse e i comandi
    m.griglia(fus, Mat::fusoliera, 22, 5, [&](double u, double k) { return guscio(misto(xs0, xs1, k), us1 + u * (1 - (us1 - us0))); });
    m.griglia(se, Mat::fusoliera, 6, 5, [&](double u, double k) { return guscio(misto(xs0 + 0.002, xs1 - 0.002, k), misto(us0, us1, u)); });
    m.griglia(se, Mat::metallo, 8, 5, [&](double u, double k) { const V3 p = guscio(misto(xs0, xs1, k), misto(us0, us1, u)); return V3{p.x, p.y, p.z + 0.012 + 0.36 * std::sqrt(std::max(0.0, 1 - std::pow(std::abs(2 * u - 1), 4)))}; }, true, true);
    for (double bordo : {us0, us1}) m.griglia(fus, Mat::legno, 2, 5, [&](double u, double k) { const V3 p = guscio(misto(xs0, xs1, k), bordo); return V3{p.x, p.y * (0.995 - 0.03 * u), p.z + 0.004 + 0.06 * u}; }, bordo < 0.7);
    m.griglia(fus, Mat::legno, 16, 5, [&](double u, double k) { const double y = 2 * u - 1; return V3{misto(xs0 + 0.10, xs1 - 0.42, k), y * 0.405, -0.205 + 0.02 * y * y}; }, true);      // il fondo dell'abitacolo e la paratia, visti da sotto
    for (double x : {xs0 - 0.06, xs0 - 0.34, xs1 + 0.06}) m.scatola(fus, Mat::legno, {x, 0, -0.235}, X, Y, Z, {0.016, 0.405, 0.022});
    for (double y : {-0.17, 0.17}) m.tubo(fus, Mat::metallo, {xs0 - 0.02, y, -0.27}, {xs1 - 0.30, y, -0.27}, 0.010, 0.010, 6, false);
    tronco(fus + 1, Mat::fusoliera, f.x_abitacolo, f.x_posteriore), tronco(fus + 2, Mat::fusoliera, f.x_posteriore, f.x_coda), tronco(fus + 3, Mat::fusoliera, f.x_coda, f.x_fine);
    // l'anello del muso: dal bordo del cofano gira in dentro fino alla bocca tonda
    const double xm = sez.front().x, bocca_ = 0.325;
    m.griglia(cof, Mat::ogiva, 40, 6, [&](double u, double k) {
        const V3 p = guscio(xm, u);
        const double g = std::atan2(p.z - asse, p.y), r0 = std::hypot(p.y, p.z - asse), h = PI * 0.62 * k, r = r0 - (r0 - bocca_) * (1 - std::cos(h)) / (1 - std::cos(PI * 0.62));
        return V3{xm + 0.034 * std::sin(h) / 1.0 - 0.045 * std::pow(k, 4), r * std::cos(g), asse + r * std::sin(g)};
    });
    // dentro: il nido d'ape, il tubo per l'albero, e davanti le nove persiane ritte (Pittore::aereo le gira)
    m.griglia(ra, Mat::radiatore, 36, 5, [&](double u, double k) { const double g = 2 * PI * u, r = misto(0.10, bocca_ + 0.03, k); return V3{1.405 + D, r * std::cos(g), asse + r * std::sin(g)}; });
    m.griglia(ra, Mat::ogiva, 36, 1, [&](double u, double k) { const double g = 2 * PI * u, r = bocca_ + 0.004; return V3{misto(1.405 + D, xm - 0.005, k), r * std::cos(g), asse + r * std::sin(g)}; }, true);
    m.tubo(ra, Mat::metallo, {1.40 + D, 0, asse}, {1.505 + D, 0, asse}, 0.095, 0.088, 18);
    if (s.persiane.ci_sono)
        for (int k = 0; k < 9; ++k) {
            const double y0 = (k - 4) * 0.070, su = std::sqrt(std::max(0.0, 0.318 * 0.318 - std::pow(std::abs(y0) + 0.018, 2)));
            for (int l : {1, -1})      // in mezzo le interrompe il tubo dell'albero
                for (int faccia : {1, -1}) {
                    const double giu = std::abs(y0) < 0.10 ? std::sqrt(std::max(0.0, 0.103 * 0.103 - y0 * y0 * 0.7)) : 0.0;
                    m.griglia(ra, Mat::persiana, 2, 3, [&](double u, double q) { return V3{1.462 + D + faccia * 0.0025, y0 + (u - 0.5) * 0.066, asse + l * misto(giu, su, q)}; }, (faccia > 0) != (l > 0));
                }
        }
    if (t13)                           // le guance: aperte davanti, con la rete, muoiono all'altezza del parabrezza; le feritoie le dipinge il pittore
        for (int l : {1, -1}) {
            const V3 n = unita(V3{0, l * 0.80, 0.60}), w{0, n.z, -n.y};
            const double xa_ = 1.13, xb = 0.30;
            auto dove = [&](double x) { const Sezione q = taglio(x); const double h = (q.su - q.giu) / 2, y = q.w * 0.74; return V3{x, l * y, (q.su + q.giu) / 2 + h * std::pow(1 - std::pow(0.74, q.n), 1 / q.n) - 0.045}; };
            auto pelle = [&](double u, double k, double r) {
                const double g = 2 * PI * u, sp = std::pow(std::max(0.0, 1 - std::pow(k, 2.4)), 0.62) * r, c = std::cos(g), si = std::sin(g);
                return dove(misto(xa_, xb, k)) + w * (0.150 * sp * std::copysign(std::pow(std::abs(c), 0.80), c)) + n * (0.098 * sp * std::copysign(std::pow(std::abs(si), 0.80), si));
            };
            m.griglia(cof, Mat::cofano, 20, 14, [&](double u, double k) { return pelle(u, k, 1.0); }, l < 0);
            m.griglia(cof, Mat::ogiva, 20, 2, [&](double u, double k) { return pelle(u, 0.0, 1.0 - 0.14 * k) + X * (0.010 * std::sin(PI * 0.5 * k)); }, l > 0);
            m.griglia(cof, Mat::radiatore, 20, 3, [&](double u, double k) { return pelle(u, 0.0, 0.88 * k) - X * 0.012; }, l < 0);
        }
    // le due bugne sopra le teste dei cilindri
    if (!t13) for (int l : {1, -1})
        m.griglia(cof, Mat::ogiva, 16, 14, [&](double u, double k) {
            const double x = misto(1.33, 0.52, k), t = std::abs(2 * k - 1), r = std::pow(std::max(0.0, 1 - std::pow(t, 5.0)), 0.5), g = 2 * PI * u;
            const V3 n = unita(V3{0, l * 0.45, 0.89}), w{0, n.z, -n.y};
            const double zc = [&] { const Sezione q = taglio(x); const double h = (q.su - q.giu) / 2; return (q.su + q.giu) / 2 + h * std::pow(1 - std::pow(0.262 / q.w, q.n), 1 / q.n); }();
            return V3{x, l * 0.262, zc - 0.022} + w * (0.088 * r * std::cos(g)) + n * (0.078 * r * std::sin(g));
        }, l < 0);
    // il tubo del bocchettone e quello dell'acqua, fra il cofano e il piano centrale
    const double za = s.superiore.z;
    m.tubo(cof, Mat::metallo, entra({0.60, -0.10, 0.52}, -Z), {0.42, -0.10, za + 0.02}, 0.026, 0.026, 9), m.tubo(cof, Mat::metallo, {0.555, -0.10, 0.60}, {0.535, -0.10, 0.635}, 0.031, 0.031, 9);
    m.tubo(cof, Mat::metallo, entra({0.66, 0.07, 0.52}, -Z), {0.50, 0.07, za + 0.02}, 0.015, 0.015, 7);
    // ordinate e correnti dietro, dove la pelle è tela
    for (int k = 0; k < 4; ++k) {
        const double x0[]{0.5, f.x_abitacolo, f.x_posteriore, f.x_coda}, x1[]{f.x_abitacolo, f.x_posteriore, f.x_coda, f.x_fine + 0.15};
        for (double x = x0[k] - 0.05; x > x1[k]; x -= 0.42)
            m.griglia(fus + k, Mat::scheletro, 24, 1, [&](double u, double r) { const V3 p = guscio(x, u), c{x, 0, 0.06}; return c + (p - c) * (0.97 - 0.09 * r); }, false, true);
        for (double u : {0.05, 0.12, 0.20, 0.30, 0.38, 0.45, 0.58, 0.68, 0.82, 0.92})      // listelli: è quello che dà la pancia tonda
            m.griglia(fus + k, Mat::legno, 1, 6, [&](double r, double q) { const double x = misto(x0[k], x1[k], q); const V3 p = guscio(x, u + 0.010 * (r - 0.5)), c{x, 0, 0.06}; return c + (p - c) * 0.965; }, false, true);
    }
    // la carenatura dietro la testa: una gobba che muore a metà dorso
    const double xg = f.x_posteriore - 0.06, xh = -2.65;
    m.griglia(fus + 2, Mat::fusoliera, 14, 10, [&](double u, double k) {
        const double x = misto(xg, xh, k), g = PI * u, su = taglio(x).su, h = 0.150 * std::pow(1 - k, 1.25) + 0.004, w = misto(0.165, 0.05, std::pow(k, 0.8));
        return V3{x, w * std::cos(g), su - 0.045 + (h + 0.045) * std::pow(std::sin(g), 0.8)};
    }, true);
    m.ellissoide(fus + 1, Mat::cuoio, {xg + 0.02, 0, taglio(xg).su + 0.050}, {0.045, 0.125, 0.075}, 14, 9);
    // tavola, seggiolino, paratia
    const double xa = f.x_abitacolo - 0.08, zp = f.z_pilota, w = f.semilarghezza;
    m.griglia(fus + 1, Mat::legno, 8, 3, [&](double u, double k) { return V3{xa, (u - 0.5) * 1.62 * w, 0.08 + zp + k * 0.46}; }, true);
    m.scatola(a.trova("seggiolino"), Mat::cuoio, {xa - 0.72, 0, 0.02 + zp}, X, Y, Z, {0.03, 0.18, 0.24});
    m.scatola(a.trova("seggiolino"), Mat::legno, {xa - 0.54, 0, -0.12 + zp}, X, Y, Z, {0.20, 0.18, 0.012});
    for (double x : {xa - 0.68, xa - 0.40}) m.tubo(fus + 1, Mat::legno, {x, -w * 0.90, -0.145 + zp}, {x, w * 0.90, -0.145 + zp}, 0.014, 0.014, 6, false);
    m.griglia(fus, Mat::metallo, 24, 3, [&](double u, double r) { const V3 p = guscio(0.45, u), c{0.45, 0, 0.04}; return c + (p - c) * (0.985 * r + 0.001); }, true);
    // il parabrezza: una lastra piana in mezzo, due curve ai lati
    const double zv = s.z_vetro();
    if (t13) {                         // il XIII: tre lastre piane a cerniera, base d'alluminio; si ripiega. Lo Smith IV ne ha due, ma con la cerniera proprio sulla mira: qui la lastra in mezzo è intera [S]
        m.griglia(fus, Mat::vetro, 10, 2, [&](double u, double k) { const double q = 2 * u - 1, y = std::max(0.0, std::abs(q) - 0.40) / 0.60; return V3{f.x_abitacolo - 0.020 - 0.075 * k - 0.060 * y, q * (0.205 - 0.030 * k), zv - 0.01 + 0.215 * k}; });
        m.griglia(fus, Mat::metallo, 10, 1, [&](double u, double k) { const double q = 2 * u - 1; return V3{f.x_abitacolo - 0.010 - 0.060 * std::max(0.0, std::abs(q) - 0.40) / 0.60 + 0.03 * (1 - k), q * 0.215, zv - 0.035 + 0.040 * k}; }, true);
    } else m.griglia(fus, Mat::vetro, 10, 2, [&](double u, double k) { const double q = 2 * u - 1, fuori = std::max(0.0, std::abs(q) - 0.36) / 0.64; return V3{f.x_abitacolo + 0.10 - 0.09 * k - 0.17 * fuori * fuori, q * 0.215 - 0.02 * std::copysign(fuori * fuori, q), zv - 0.02 + (0.25 - 0.040 * fuori) * k}; });
    if (t13) {                         // la cassetta delle cartucce, fra le due armi [B4]: i nastri ne escono dai lati
        const auto& g = s.armi.front();
        m.scatola(fus, Mat::metallo, {g.x - 0.185, 0, g.z - 0.105}, X, Y, Z, {0.075, 0.078, 0.050}), m.scatola(fus, Mat::metallo, {g.x - 0.185, 0, g.z - 0.052}, X, Y, Z, {0.082, 0.050, 0.004});
        m.tubo(fus, Mat::metallo, {g.x - 0.185, -0.030, g.z - 0.044}, {g.x - 0.185, 0.030, g.z - 0.044}, 0.006, 0.006, 6);
    }
    // le maniglie per portarlo a braccia, vicino alla coda
    for (int l : {1, -1}) {
        const double xx = -3.05, yy = taglio(xx).w;
        m.tubo(fus + 3, Mat::legno, {xx + 0.10, l * (yy - 0.01), -0.02}, {xx + 0.09, l * (yy + 0.035), -0.02}, 0.008, 0.008, 5), m.tubo(fus + 3, Mat::legno, {xx - 0.10, l * (yy - 0.03), -0.02}, {xx - 0.09, l * (yy + 0.020), -0.02}, 0.008, 0.008, 5);
        m.tubo(fus + 3, Mat::legno, {xx + 0.10, l * (yy + 0.034), -0.02}, {xx - 0.10, l * (yy + 0.019), -0.02}, 0.010, 0.010, 6);
    }
}

// Due file di quattro a novanta gradi, in blocchi d'alluminio; quasi tutto sta sotto il cofano, e si vede quando il cofano se ne va
void Fabbrica::motore_spad() {
    const auto& d = s.motore;
    const int mo = a.id.motore;
    const bool t13 = s.spad13();
    const double asse = 0.02, De = d.x - 0.88, fine_ = t13 ? -1.13 : -1.10, rt = t13 ? 0.047 : 0.041, za = t13 ? 0.045 : 0.0, x1 = d.x + 0.86 * d.lungo - 0.05, passo = 1.66 * d.lungo / 4;
    m.scatola(mo, Mat::metallo, {d.x - 0.02, 0, asse + 0.02}, X, Y, Z, {d.lungo - 0.05, 0.135, 0.12}), m.ellissoide(mo, Mat::metallo, {d.x - 0.02, 0, asse - 0.10}, {d.lungo - 0.08, 0.12, 0.13}, 14, 7);
    for (int l : {1, -1}) {
        m.scatola(a.id.fus, Mat::legno, {d.x - 0.05, l * 0.235, asse + 0.02}, X, Y, Z, {d.lungo + 0.02, 0.030, 0.040});      // i longheroni di frassino, con la piastra d'acciaio che ci misero dopo i cedimenti
        m.scatola(a.id.fus, Mat::metallo, {d.x - 0.05, l * 0.268, asse + 0.02}, X, Y, Z, {0.30, 0.003, 0.034});
        const V3 n = unita(V3{0, 1.0 * l, 1.0}), w{0, n.z, -n.y}, c{d.x - 0.02, 0, asse};
        m.scatola(mo, Mat::cilindro, c + n * 0.255, X, w, n, {0.43, 0.066, 0.095});
        m.scatola(mo, Mat::metallo, c + n * 0.360, X, w, n, {0.43, 0.058, 0.016}), m.tubo(mo, Mat::metallo, c + n * 0.390 + X * 0.43, c + n * 0.390 - X * 0.43, 0.040, 0.040, 10);      // il coperchio dell'asse a camme
        for (int i = 0; i < 4; ++i) {
            const double x = x1 - passo * (i + 0.35);
            m.tubo(mo, Mat::metallo, V3{x, 0, asse} + n * 0.27 - w * (0.066 * l), V3{x, 0, asse} + n * 0.27 - w * (0.092 * l), 0.012, 0.012, 6);      // le candele
            // i quattro tronchetti escono dalla fiancata e finiscono nel tubo lungo
            const double xf = 1.13 + De - 0.155 * i, yf = taglio(xf).w;
            m.tubo(mo, Mat::radiatore, {xf + 0.03, l * (yf - 0.05), 0.20 + za}, {xf - 0.02, l * (yf + 0.035), 0.175 + za}, 0.033, 0.034, 9);
        }
        auto dove = [&](double x) { return V3{x, l * (taglio(x).w + 0.060), 0.165 + za - 0.018 * (1.2 + De - x)}; };
        m.ellissoide(mo, Mat::radiatore, dove(1.19 + De), {0.055, rt, rt}, 10, 7);
        for (double x = 1.19 + De; x > 0.52 + De; x -= 0.17) m.tubo(mo, Mat::radiatore, dove(x), dove(x - 0.17), rt, rt, 11, false);
        const double lungo_ = 0.51 + De - fine_;
        for (int q = 0; q < 7; ++q) m.tubo(a.id.fus, Mat::radiatore, dove(0.51 + De - lungo_ * q / 7), dove(0.51 + De - lungo_ * (q + 1) / 7), rt, rt, 11, false);
        const V3 coda_ = dove(fine_);
        m.griglia(a.id.fus, Mat::radiatore, 12, 4, [&](double u, double k) {       // la coda di pesce: si schiaccia e si allarga
            const double g = 2 * PI * u;
            return coda_ + V3{-0.27 * k, rt * misto(1.0, 0.42, k) * std::cos(g), rt * misto(1.0, t13 ? 2.1 : 1.75, k) * std::sin(g)};
        });
        for (double x : {0.30, -0.45, -1.02}) m.tubo(a.id.fus, Mat::metallo, entra(dove(x) - V3{0, l * 0.05, 0}, V3{0, -1.0 * l, 0}), dove(x), 0.008, 0.008, 5), m.tubo(a.id.fus, Mat::metallo, dove(x) + X * 0.012, dove(x) - X * 0.012, rt + 0.004, rt + 0.004, 11, false);
    }
    const double ze = d.z_elica;
    if (t13) {                         // la scatola del riduttore: il pignone sull'albero, la ruota grande sopra, coi bulloni attorno
        const double xr = d.x + d.lungo - 0.11;
        m.tubo(mo, Mat::cilindro, {xr - 0.05, 0, asse}, {xr + 0.045, 0, asse}, 0.095, 0.090, 14), m.tubo(mo, Mat::cilindro, {xr - 0.05, 0, ze}, {xr + 0.045, 0, ze}, 0.150, 0.142, 20);
        for (int i = 0; i < 12; ++i) { const double g = 2 * PI * i / 12; m.tubo(mo, Mat::metallo, {xr + 0.040, 0.128 * std::cos(g), ze + 0.128 * std::sin(g)}, {xr + 0.056, 0.128 * std::cos(g), ze + 0.128 * std::sin(g)}, 0.008, 0.008, 6); }
    }
    m.tubo(mo, Mat::metallo, {d.x + d.lungo - 0.10, 0, ze}, {a.parti[static_cast<std::size_t>(a.id.mozzo)].cg.x + 0.02, 0, ze}, 0.036, 0.036, 10);      // il naso dell'albero, dentro il tubo del radiatore, fino al mozzo
    m.scatola(mo, Mat::metallo, {d.x, 0, asse + 0.27}, X, Y, Z, {0.09, 0.055, 0.07}), m.tubo(mo, Mat::metallo, {d.x + 0.25, 0, asse + 0.33}, {d.x - 0.25, 0, asse + 0.33}, 0.026, 0.026, 8);       // il carburatore nella V
    for (int l : {1, -1}) m.tubo(mo, Mat::metallo, {d.x - 0.50, l * 0.10, asse + 0.12}, {d.x - 0.40, l * 0.10, asse + 0.12}, 0.045, 0.045, 9);      // i due magneti
}

void Fabbrica::coda_spad() {
    const auto& c = s.coda;
    const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore;
    auto festone = [&](double y) { return 0.013 * std::abs(std::sin(PI * y / 0.21)); };
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 5, 16, [&](double u, double k) {
                const double le = xc + 0.02 + (x0 - xc - 0.02) * std::pow(std::max(0.0, 1 - std::pow(k, 2.3)), 0.62);
                return V3{misto(le, xc, u), l * b * k, zs + e * 0.022 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * (1 - 0.6 * k)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 4, 24, [&](double u, double k) {
                const double y = 0.05 + (b * 0.99 - 0.05) * k, giro = std::max(0.0, (k - 0.70) / 0.30), taglio_ = std::pow(1 - k, 9);      // scavato in mezzo, perché il timone giri
                return V3{xc - 0.012 - (c.corda_equilibratore * (1 - 0.80 * (1 - std::sqrt(std::max(0.0, 1 - giro * giro)))) * (1 - 0.80 * taglio_) - festone(y)) * u, l * y, zs + e * 0.017 * (1 - u)};
            }, su == (l > 0));
        }
        const double xp = c.x_stabilizzatore - 0.02;            // un puntone solo per parte
        const V3 su{xp, l * 0.66 * b, zs - 0.02}, giu = entra({xp + 0.06, l * taglio(xp + 0.06).w * 0.75, sotto(xp + 0.06, taglio(xp + 0.06).w * 0.75)}, Z), z = unita(su - giu), y = unita(vett(z, X)), xx = vett(y, z);
        m.griglia(st, Mat::legno, 8, 2, [&](double u, double q) { return giu + (su - giu) * q + xx * (0.024 * std::cos(2 * PI * u)) + y * (0.010 * std::sin(2 * PI * u)); });
        m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.15, zs - 0.12}, {xc - 0.030, l * 0.15, zs + 0.12}, 0.008, 0.008, 5);
    }
    // deriva bassa e lunga, quasi un triangolo; il timone è un rettangolo smussato che scende sotto la fusoliera
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2, alto = s.z_deriva + c.altezza, basso = -0.20;
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 9, 6, [&](double u, double k) {
            const double x = misto(xt + c.corda_deriva + 0.12, xt, u), piede = taglio(x).su - 0.03, cima = piede + 0.03 + (alto - 0.10 - piede) * std::pow(std::sin(PI / 2 * u), 1.35);
            return V3{x, l * (0.005 + 0.018 * std::sin(PI * std::clamp(0.1 + 0.5 * u, 0.0, 1.0))) * (1 - 0.6 * k), misto(piede, cima, k)};
        }, l > 0);
        m.griglia(t, Mat::timone, 7, 20, [&](double u, double k) {
            const double z = misto(basso, alto, k), giu_ = std::clamp((basso + 0.24 - z) / 0.24, 0.0, 1.0), su_ = std::clamp((z - alto + 0.30) / 0.30, 0.0, 1.0);
            const double fuori = std::sqrt(std::max(0.0, 1 - std::pow(giu_, 2.2))) * std::sqrt(std::max(0.0, 1 - std::pow(su_, 2.2))), av = z > alto - 0.13 ? 0.05 * std::sqrt(std::max(0.0, 1 - std::pow(su_, 2.2))) : 0.0;
            return V3{xt - 0.012 + av - (c.corda_timone * fuori - 0.010 * std::abs(std::sin(PI * z / 0.24)) * fuori + av) * u, l * 0.019 * (1 - u) + l * 0.0015, z};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.040, 0, 0.12}, {xt - 0.040, l * 0.11, 0.12}, 0.011, 0.005, 5);
    }
    const double xf = s.fusoliera.x_fine;                        // un piolo di frassino con la scarpa di ferro, molleggiato dentro
    const V3 terra{xf + 0.13, 0, s.carrello.z_pattino}, perno{xf + 0.50, 0, sotto(xf + 0.50, 0) + 0.05};
    m.tubo(pt, Mat::legno, perno, terra, 0.032, 0.022, 9), m.tubo(pt, Mat::metallo, terra + V3{0.05, 0, 0.05}, terra + V3{-0.02, 0, 0.002}, 0.028, 0.024, 9);
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, perno + (terra - perno) * 0.35, entra({xf + 0.24, l * 0.03, sotto(xf + 0.24, 0.02)}, Z), 0.009, 0.009, 6);
}

// La Vickers: castello, manicotto forato per l'aria, canna; il nastro entra da destra ed esce giù da un canale
void Fabbrica::vickers(int k, V3 c, bool tubo_di_mira) {
    m.scatola(k, Mat::arma, c + V3{-0.29, 0, -0.012}, X, Y, Z, {0.21, 0.042, 0.075}), m.scatola(k, Mat::arma, c + V3{-0.24, 0, 0.068}, X, Y, Z, {0.12, 0.036, 0.010});
    m.tubo(k, Mat::arma, c - X * 0.08, c + X * 0.50, 0.040, 0.040, 12), m.tubo(k, Mat::arma, c + X * 0.50, c + X * 0.525, 0.044, 0.044, 12), m.tubo(k, Mat::arma, c + X * 0.525, c + X * 0.62, 0.016, 0.026, 9);
    for (double x : {-0.06, 0.20}) m.tubo(k, Mat::metallo, c + V3{x, 0, -0.03}, entra({c.x + x, c.y, c.z - 0.08}, -Z), 0.015, 0.020, 7);
    m.scatola(k, Mat::cofano, c + V3{-0.17, -0.105, -0.055}, X, Y, unita(V3{0, 0.35, 1}), {0.050, 0.064, 0.030}), m.scatola(k, Mat::cofano, c + V3{-0.17, 0.090, -0.060}, X, Y, unita(V3{0, -0.35, 1}), {0.045, 0.050, 0.028});      // lo scivolo del nastro e quello delle maglie
    m.tubo(k, Mat::metallo, c + V3{-0.30, -0.045, 0.02}, c + V3{-0.30, -0.075, 0.02}, 0.014, 0.014, 8), m.tubo(k, Mat::metallo, c + V3{-0.30, -0.072, 0.02}, c + V3{-0.38, -0.072, 0.055}, 0.008, 0.007, 6);      // la manovella
    m.scatola(k, Mat::arma, c + V3{0.44, 0, 0.058}, X, Y, Z, {0.006, 0.004, 0.020});
    if (!tubo_di_mira) return;
    // il tubo di mira a sinistra dell'arma, sulla mezzeria del pilota
    m.tubo(k, Mat::arma, {c.x - 0.36, 0.105, c.z + 0.105}, {c.x + 0.26, 0.105, c.z + 0.105}, 0.022, 0.022, 10);
    for (double x : {-0.26, 0.16}) m.tubo(k, Mat::metallo, {c.x + x, 0.105, c.z + 0.09}, entra({c.x + x, 0.105, c.z - 0.06}, -Z), 0.007, 0.007, 5), m.tubo(k, Mat::metallo, {c.x + x - 0.010, 0.105, c.z + 0.105}, {c.x + x + 0.010, 0.105, c.z + 0.105}, 0.027, 0.027, 10);
}

// Le squadre degli alettoni, a cavallo dell'ala bassa: lì l'asta che viene di fianco diventa un'asta che sale
void Fabbrica::squadre_spad() {
    const auto &b = s.inferiore, &w = s.superiore;
    const double yq = (w.inizio_alettone + w.semiapertura) / 2;
    for (int k = 0; k < 2; ++k) {
        const int l = k ? -1 : 1, al = a.trova(std::string("alettone") + (l > 0 ? " sinistro" : " destro"));
        const Cavo* c = nullptr;
        for (const auto& q : a.cavi) if (q.asta && q.lato == l) c = &q;
        if (!c) continue;
        const V3 q = c->punti[2], su = c->punti.back(), base = punto_ala(b, yq, l, std::clamp((b.x_attacco - q.x) / b.corda, 0.05, 0.95), true);
        const int inf = a.id.inf[static_cast<std::size_t>(k)][yq < b.montante_y ? 0 : 1];
        for (double e : {-0.022, 0.022}) m.scatola(inf, Mat::metallo, base + V3{e, 0, 0.045}, X, Y, Z, {0.004, 0.055, 0.050});
        m.tubo(inf, Mat::metallo, base + V3{-0.035, 0, 0.055}, base + V3{0.035, 0, 0.055}, 0.013, 0.013, 7);
        m.tubo(al, Mat::metallo, su + V3{0, 0, 0.065}, su + V3{0, 0, -0.005}, 0.016, 0.011, 7);
    }
}

}  // namespace kots
