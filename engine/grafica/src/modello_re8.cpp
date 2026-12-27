// L'R.E.8, dove non somiglia a nessun altro: dodici cilindri ad aria allo scoperto sopra una vasca di lamiera, la presa d'aria a tetto fra le due file, i camini che passano davanti all'ala,
// la mitragliatrice appesa al fianco sinistro, i cavalletti sopra l'ala, la coda che sale e il timone alto [misure sul disegno in tre viste e fotografie: dossier 41]

#include "fabbrica.hpp"

namespace kots {

namespace {
const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
template <std::size_t N> double lungo(const double (&t)[N][2], double k) {
    if (k <= t[0][0]) return t[0][1];
    for (std::size_t i = 1; i < N; ++i) if (k <= t[i][0]) return misto(t[i - 1][1], t[i][1], (k - t[i - 1][0]) / (t[i][0] - t[i - 1][0]));
    return t[N - 1][1];
}
}  // namespace

void Fabbrica::motore_re8() {
    const auto& d = s.motore;
    const int mo = a.id.motore, cof = a.trova("cofano");
    const double asse = d.z_albero, passo = 1.66 * d.lungo / 6, x1 = d.x + 0.86 * d.lungo - 0.5 * passo, g0 = d.mezzo_angolo * PI / 180, se = std::sin(g0), ce = std::cos(g0);
    m.scatola(mo, Mat::metallo, {d.x, 0, asse + 0.05}, X, Y, Z, {d.lungo - 0.03, 0.115, 0.13}), m.ellissoide(mo, Mat::metallo, {d.x, 0, asse - 0.08}, {d.lungo - 0.05, 0.11, 0.12}, 14, 7);
    for (int l : {1, -1}) {
        const V3 n{0, l * se, ce}, w{0, ce, -l * se};
        for (int i = 0; i < 6; ++i) {
            const V3 b{x1 - passo * i, 0, asse};
            m.tubo(mo, Mat::metallo, b + n * 0.20, b + n * 0.31, 0.058, 0.058, 12), m.tubo(mo, Mat::cilindro, b + n * 0.31, b + n * 0.585, 0.047, 0.047, 12, false);
            for (int k = 0; k < 8; ++k) m.tubo(mo, k > 5 ? Mat::metallo : Mat::cilindro, b + n * (0.330 + 0.034 * k), b + n * (0.341 + 0.034 * k), 0.066, 0.066, 14);      // le alette
            m.tubo(mo, Mat::cilindro, b + n * 0.585, b + n * 0.640, 0.052, 0.038, 12);
            for (double q : {-0.030, 0.030}) m.tubo(mo, Mat::metallo, b + n * 0.63 + X * q, b + n * 0.685 + X * q, 0.011, 0.011, 6);         // le molle delle valvole
            m.tubo(mo, Mat::metallo, b + n * 0.69 + X * 0.045 - w * (l * 0.02), b + n * 0.69 - X * 0.045 + w * (l * 0.02), 0.008, 0.008, 5);
            m.tubo(mo, Mat::metallo, b + n * 0.26 - w * (l * 0.050), b + n * 0.68 - w * (l * 0.040), 0.005, 0.005, 5, false);                   // l'astina che spinge i bilancieri
            m.tubo(mo, Mat::metallo, b + n * 0.60 + w * (l * 0.045), b + n * 0.60 + w * (l * 0.075), 0.010, 0.008, 6);                           // la candela
            m.tubo(mo, Mat::radiatore, b + n * 0.62 + w * (l * 0.02) + X * 0.03, {b.x + 0.01, l * 0.400, 0.345}, 0.022, 0.025, 8, false);      // il tronchetto che sale al collettore
        }
        // il collettore corre fuori dalle teste, gira a gomito e sale dritto davanti al bordo d'attacco
        const V3 c0{x1 + 0.09, l * 0.405, 0.355}, c1{1.13, l * 0.395, 0.355}, c2{1.03, l * 0.380, 0.42}, c3{0.985, l * 0.355, 0.60}, c4{0.965, l * 0.335, 1.36};
        m.ellissoide(mo, Mat::radiatore, c0, {0.055, 0.048, 0.048}, 10, 7), m.tubo(mo, Mat::radiatore, c0, c1, 0.048, 0.052, 12, false), m.ellissoide(mo, Mat::radiatore, c1, {0.053, 0.053, 0.053}, 10, 7);
        m.tubo(mo, Mat::radiatore, c1, c2, 0.052, 0.053, 12, false), m.ellissoide(mo, Mat::radiatore, c2, {0.053, 0.053, 0.053}, 10, 7), m.tubo(mo, Mat::radiatore, c2, c3, 0.053, 0.053, 12, false), m.ellissoide(mo, Mat::radiatore, c3, {0.053, 0.053, 0.053}, 10, 7);
        m.tubo(mo, Mat::radiatore, c3, c4, 0.053, 0.053, 12, false);
        m.tubo(mo, Mat::metallo, c3 + Z * 0.02, c3 + Z * 0.05, 0.057, 0.057, 12, false);
        m.scatola(a.id.fus, Mat::legno, {d.x, l * 0.20, asse + 0.05}, X, Y, Z, {d.lungo + 0.08, 0.028, 0.034});      // i longheroni di frassino
        m.tubo(mo, Mat::metallo, {d.x + d.lungo - 0.06, l * 0.11, 0.05}, {d.x + d.lungo + 0.06, l * 0.11, 0.05}, 0.048, 0.044, 10);              // i due magneti, davanti
    }
    // la presa d'aria: un tettuccio di lamiera aperto davanti, che spinge il vento fra le due file [M]
    const double xa = 2.06, xb = 1.085, za = 0.75, zb = 0.475;
    m.griglia(cof, Mat::cofano, 12, 6, [&](double u, double k) {
        const double x = misto(xa, xb, k), alto = misto(za, zb, k), y = misto(0.155, 0.205, k), g = 2 * u - 1;
        return V3{x, -y * std::copysign(std::pow(std::abs(g), 0.8), g), alto - 0.055 * std::pow(std::abs(g), 4)};
    });
    for (int l : {1, -1}) m.griglia(cof, Mat::cofano, 2, 6, [&](double u, double k) { const double x = misto(xa, xb, k); return V3{x, l * misto(0.155, 0.205, k), misto(0.345, misto(za, zb, k) - 0.055, u)}; }, l < 0);
    m.griglia(mo, Mat::metallo, 6, 3, [&](double u, double k) { return V3{misto(1.98, 1.20, k), (2 * u - 1) * 0.14, misto(0.30, 0.20, k)}; });      // il deflettore in fondo
    m.tubo(mo, Mat::metallo, {d.x + d.lungo - 0.10, 0, d.z_elica}, {a.parti[static_cast<std::size_t>(a.id.mozzo)].cg.x + 0.02, 0, d.z_elica}, 0.042, 0.038, 12);      // l'elica sta sul prolungamento dell'asse a camme, più in alto dell'albero
    m.tubo(mo, Mat::cilindro, {d.x + d.lungo - 0.06, 0, d.z_elica - 0.03}, {d.x + d.lungo + 0.06, 0, d.z_elica - 0.01}, 0.125, 0.095, 18);        // la scatola degli ingranaggi
    m.scatola(mo, Mat::metallo, {d.x + d.lungo - 0.01, 0, -0.12}, X, Y, Z, {0.055, 0.10, 0.12});
    // la presa sotto il muso, per la coppa dell'olio [fotografie]
    m.griglia(cof, Mat::cofano, 14, 6, [&](double u, double k) {
        const double x = misto(1.50, 1.12, k), g = PI * (u - 0.5), r = 0.12 * std::pow(std::sin(PI * std::clamp(0.12 + 0.88 * (1 - k), 0.0, 1.0) * 0.5), 0.6) * (1 - std::pow(k, 5));
        return V3{x, 0.16 * std::sin(g), sotto(x, 0.0) + 0.015 - r * std::cos(g)};
    }, true);
    for (int l : {1, -1}) for (double x : {1.36, 1.24}) m.tubo(cof, Mat::radiatore, {x, l * (taglio(x).w - 0.02), -0.34}, {x - 0.02, l * (taglio(x).w + 0.035), -0.345}, 0.034, 0.036, 10, false);      // due bocchette tonde sul fianco
}

void Fabbrica::coda_re8() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, zs = c.z_stabilizzatore;
    static constexpr double DAVANTI[][2]{{0.0, 0.66}, {1.70, 0.67}, {1.86, 0.62}, {1.97, 0.50}, {2.13, 0.02}, {2.14, 0.0}}, DIETRO[][2]{{0.20, 0.36}, {0.42, 0.55}, {1.90, 0.55}, {2.10, 0.50}, {2.23, 0.36}};
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 7, 22, [&](double u, double k) {
                const double y = 2.135 * k, le = lungo(DAVANTI, y);
                return V3{xc + le * (1 - u), l * y, zs + e * 0.026 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.35 + le)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 6, 26, [&](double u, double k) {
                const double y0 = misto(0.05, 2.135, k), y1 = misto(0.20, 2.23, k);
                return V3{xc - 0.012 - lungo(DIETRO, y1) * u, l * misto(y0, y1, u), zs + e * 0.021 * (1 - u) * (1 - 0.7 * std::pow(k, 9))};
            }, su == (l > 0));
        }
        for (double z : {-0.15, 0.15}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.52, zs}, {xc - 0.030, l * 0.52, zs + z}, 0.010, 0.005, 5);
        // tiranti: dalla deriva al piano, e dal piano alla pinna di sotto
        for (double q : {0.10, 0.50}) m.tubo(st, Mat::metallo, {xc + q, l * 1.40, zs + 0.02}, {xc + 0.5 * q, l * 0.02, zs + 0.72}, 0.0035, 0.0035, 4, false), m.tubo(st, Mat::metallo, {xc + q, l * 1.40, zs - 0.02}, {xc + 0.4 * q, l * 0.02, -0.02}, 0.0035, 0.0035, 4, false);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2;
    static constexpr double PINNA[][2]{{0.0, 0.0}, {0.12, 0.13}, {0.35, 0.38}, {0.60, 0.66}, {0.85, 0.94}, {1.0, 1.08}};      // dalla radice alla cerniera
    static constexpr double ORLO[][2]{{0.0, 0.20}, {0.10, 0.40}, {0.25, 0.60}, {0.45, 0.685}, {0.62, 0.695}, {0.80, 0.635}, {0.92, 0.50}, {1.0, 0.32}}, QUOTA[][2]{{0.0, 0.17}, {0.10, 0.09}, {0.25, 0.25}, {0.45, 0.60}, {0.62, 0.95}, {0.80, 1.30}, {0.92, 1.51}, {1.0, 1.61}};
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 14, 7, [&](double u, double k) {
            const double x = xt + c.corda_deriva * (1 - u), piede = taglio(x).su - 0.02;
            return V3{x, l * (0.005 + 0.020 * std::sin(PI * std::clamp(0.06 + 0.50 * u, 0.0, 1.0))) * (1 - 0.7 * std::pow(k, 4)), piede + (lungo(PINNA, u) + 0.02) * k};
        }, l > 0);
        m.griglia(t, Mat::timone, 7, 34, [&](double u, double k) {
            return V3{xt - 0.012 - lungo(ORLO, k) * u, l * 0.020 * (1 - u) * (1 - 0.6 * std::pow(std::abs(2 * k - 1), 8)), misto(misto(0.21, 1.57, k), lungo(QUOTA, k), u)};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.030, 0, 0.62}, {xt - 0.030, l * 0.15, 0.62}, 0.011, 0.005, 5);
        m.griglia(a.id.fus + 3, Mat::coda, 12, 5, [&](double u, double k) {      // la pinnetta di sotto
            const double x = misto(-4.39, -5.20, u), su = sotto(x, 0) + 0.02;
            return V3{x, l * 0.016 * std::sqrt(std::max(0.0, std::sin(PI * (0.04 + 0.90 * u)))) * (1 - 0.7 * k), misto(su, std::min(su, -0.09 + 0.05 * u + 0.18 * std::pow(1 - u, 3)), k)};
        }, l < 0);
    }
    const V3 terra{s.x_pattino, 0, s.carrello.z_pattino}, capo{-5.26, 0, 0.28};
    m.tubo(pt, Mat::legno, capo, terra, 0.024, 0.017, 8), m.tubo(pt, Mat::metallo, terra + V3{0.05, 0, 0.040}, terra + V3{-0.04, 0, 0.002}, 0.021, 0.013, 8), m.tubo(pt, Mat::gomma, capo - Y * 0.05, capo + Y * 0.05, 0.026, 0.026, 9);
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, {-5.02, l * 0.05, 0.16}, capo + (terra - capo) * 0.55, 0.009, 0.009, 6);
}

// La Vickers sta fuori, appesa ai correnti sotto una carenatura corta: l'occhio del pilota non ci arriva, le sue mani sì, da uno sportello
void Fabbrica::vickers_di_fianco(int k, V3 c) {
    m.scatola(k, Mat::arma, c + V3{-0.29, 0, -0.012}, X, Y, Z, {0.21, 0.038, 0.072}), m.scatola(k, Mat::arma, c + V3{-0.24, 0, 0.066}, X, Y, Z, {0.12, 0.032, 0.010});
    m.tubo(k, Mat::arma, c - X * 0.08, c + X * 0.46, 0.043, 0.043, 16), m.tubo(k, Mat::arma, c + X * 0.46, c + X * 0.485, 0.047, 0.047, 14), m.tubo(k, Mat::arma, c + X * 0.485, c + X * 0.56, 0.016, 0.026, 9);
    for (int i = 0; i < 9; ++i) { const double g = 2 * PI * i / 9; m.tubo(k, Mat::metallo, c + V3{-0.06, 0.043 * std::cos(g), 0.043 * std::sin(g)}, c + V3{0.44, 0.043 * std::cos(g), 0.043 * std::sin(g)}, 0.004, 0.004, 4, false); }      // il manicotto a costole
    m.scatola(k, Mat::cofano, c + V3{-0.14, -0.035, 0.105}, X, Y, Z, {0.24, 0.055, 0.010}), m.scatola(k, Mat::cofano, c + V3{-0.16, -0.045, -0.095}, X, Y, unita(V3{0, 0.3, 1}), {0.06, 0.040, 0.045});      // la gronda sopra la culatta, lo scivolo dei bossoli
    m.tubo(k, Mat::metallo, c + V3{-0.30, 0.040, 0.02}, c + V3{-0.30, 0.066, 0.02}, 0.014, 0.014, 8), m.tubo(k, Mat::metallo, c + V3{-0.30, 0.062, 0.02}, c + V3{-0.38, 0.062, 0.055}, 0.008, 0.007, 6);
    for (double x : {-0.36, 0.22}) m.tubo(k, Mat::metallo, c + V3{x, -0.02, -0.04}, entra(c + V3{x, -0.06, -0.06}, -Y), 0.012, 0.014, 7);
    // il tubo del comando idraulico, dal motore al grilletto [F]
    m.tubo(a.id.fus, Mat::metallo, {1.07, taglio(1.07).w + 0.008, -0.10}, c + V3{0.10, -0.050, -0.075}, 0.006, 0.006, 5, false), m.tubo(a.id.fus, Mat::metallo, c + V3{0.10, -0.050, -0.075}, c + V3{-0.44, -0.040, -0.075}, 0.006, 0.006, 5, false);
    m.ellissoide(a.id.fus, Mat::metallo, {0.80, taglio(0.80).w + 0.012, -0.095}, {0.045, 0.022, 0.026}, 9, 6);
}

// La Lewis da aereo sull'anello Scarff: senza manicotto, il tamburo doppio da novantasette, l'impugnatura a badile, e l'archetto con cui l'osservatore la alza
void Fabbrica::scarff(int k, V3 o) {
    auto P = [&](double x, double y, double z) { return o + V3{x, y, z + 0.05}; };
    m.scatola(k, Mat::arma, P(-0.06, 0, 0), X, Y, Z, {0.19, 0.021, 0.034}), m.scatola(k, Mat::arma, P(-0.08, 0, 0.040), X, Y, Z, {0.150, 0.015, 0.008});
    m.tubo(k, Mat::arma, P(0.12, 0, 0.004), P(0.66, 0, 0.004), 0.0135, 0.0110, 9), m.tubo(k, Mat::arma, P(0.64, 0, 0.004), P(0.69, 0, 0.004), 0.018, 0.020, 9), m.tubo(k, Mat::arma, P(0.04, 0, -0.036), P(0.52, 0, -0.036), 0.0115, 0.0115, 9);
    m.scatola(k, Mat::arma, P(0.500, 0, 0.050), X, Y, Z, {0.006, 0.003, 0.034}), m.scatola(k, Mat::arma, P(-0.195, 0, 0.066), X, Y, Z, {0.004, 0.014, 0.022});
    const V3 b = P(-0.02, 0, 0.050);
    m.tubo(k, Mat::arma, b, b + Z * 0.108, 0.108, 0.108, 24, false), m.tubo(k, Mat::arma, b + Z * 0.108, b + Z * 0.116, 0.108, 0.094, 24), m.tubo(k, Mat::arma, b + Z * 0.002, b, 0.108, 0.080, 24), m.tubo(k, Mat::metallo, b + Z * 0.052, b + Z * 0.056, 0.110, 0.110, 24, false);
    m.tubo(k, Mat::cuoio, b + V3{-0.05, 0, 0.116}, b + V3{0.05, 0, 0.116}, 0.010, 0.010, 6);                                                     // la maniglia del tamburo
    for (int l : {1, -1}) m.tubo(k, Mat::legno, P(-0.29, l * 0.048, -0.045), P(-0.29, l * 0.048, 0.055), 0.015, 0.015, 8), m.tubo(k, Mat::arma, P(-0.24, l * 0.018, 0.004), P(-0.29, l * 0.048, 0.004), 0.009, 0.009, 6);
    for (int l : {1, -1}) m.tubo(k, Mat::metallo, P(0.03, l * 0.026, -0.03), P(0.0, l * 0.115, -0.135), 0.009, 0.010, 7), m.tubo(k, Mat::metallo, P(0.03, l * 0.026, -0.03), P(0.03, l * 0.026, 0.01), 0.008, 0.008, 6);      // l'archetto
    m.tubo(k, Mat::metallo, P(0.0, -0.115, -0.135), P(0.0, 0.115, -0.135), 0.010, 0.010, 7);
}

void Fabbrica::minuzie_re8() {
    const int fus = a.id.fus, po = fus + 1;
    const auto &w = s.superiore, &b = s.inferiore;
    // parabrezza piccolo, tre lastre
    m.griglia(fus, Mat::vetro, 9, 2, [&](double u, double k) {
        const double g = 2 * u - 1;
        return V3{-0.215 - 0.09 * g * g - 0.06 * k, 0.17 * g, taglio(-0.22).su - 0.012 - 0.06 * g * g + 0.165 * k * (1 - 0.25 * g * g)};
    });
    // i cavalletti sopra l'ala, coi tiranti che tengono i tre metri di sbalzo quando l'aereo è posato [M]
    for (int k = 0; k < 2; ++k) {
        const int l = k ? -1 : 1, ala = a.id.sup[static_cast<std::size_t>(k)][0], est = a.id.sup[static_cast<std::size_t>(k)][1];
        const V3 f0 = punto_ala(w, 3.24, l, w.longheroni[0], true), f1 = punto_ala(w, 3.24, l, w.longheroni[1], true), su = (f0 + f1) * 0.5 + Z * 0.36;
        for (const V3& f : {f0, f1}) m.tubo(ala, Mat::legno, f - Z * 0.01, su, 0.016, 0.014, 8);
        m.ellissoide(ala, Mat::metallo, su, {0.022, 0.018, 0.018}, 8, 5);
        for (double c : w.longheroni) m.tubo(est, Mat::metallo, su, punto_ala(w, 5.18, l, c, true), 0.0035, 0.0035, 4, false), m.tubo(ala, Mat::metallo, su, punto_ala(w, 2.10, l, c, true), 0.0035, 0.0035, 4, false);
        // l'asta che lega i due alettoni della stessa parte
        const int al = a.trova(std::string("alettone inferiore") + (l > 0 ? " sinistro" : " destro"));
        if (al >= 0) m.tubo(al, Mat::legno, punto_ala(b, 4.0, l, 0.68, true), punto_ala(w, 4.0, l, 0.68, false), 0.013, 0.013, 7);
        // il mozzicone dell'ala bassa: due longheroni coperti di lamiera, fra il fianco e la prima centina
        for (double c : b.longheroni) { const V3 p = punto_ala(b, b.semicentro, l, c, true); m.tubo(fus, Mat::metallo, p - Z * 0.03, {p.x, l * 0.20, p.z - 0.02}, 0.030, 0.034, 8); }
        // staffa e predellino
        m.griglia(po, Mat::metallo, 6, 1, [&](double u, double q) { const double g = PI * u; return V3{-0.92 + 0.07 * std::cos(g) , l * (taglio(-0.92).w + 0.006 + 0.012 * q), -0.27 - 0.09 * std::sin(g)}; });
    }
    // il collare che porta l'anello Scarff, e i due correnti che lo tengono
    for (const auto& q : a.armi)
        if (q.mobile)
            m.griglia(po, Mat::fusoliera, 40, 3, [&](double u, double k) {
                const double g = 2 * PI * u, R = q.raggio - 0.005, x = q.perno.x + R * std::cos(g), y = std::clamp(R * std::sin(g), -0.98 * taglio(x).w, 0.98 * taglio(x).w), z = q.perno.z - 0.130;
                const Sezione t = taglio(x);
                double giu = t.su;
                while (giu > 0.1 && std::abs(y) > spalla(x, giu)) giu -= 0.01;
                return V3{x, y, misto(z, std::min(z, giu - 0.015), k)};
            }, true);
    // sul fianco destro la macchina fotografica, nella sua culla di legno; e davanti a sinistra la tromba di Venturi
    const double xf = -1.13, yf = -taglio(-1.13).w - 0.06;
    m.scatola(po, Mat::legno, {xf, yf, -0.10}, X, Y, Z, {0.085, 0.055, 0.12}), m.tubo(po, Mat::arma, {xf, yf, -0.22}, {xf, yf, -0.33}, 0.040, 0.050, 10), m.scatola(po, Mat::cuoio, {xf, yf, 0.045}, X, Y, Z, {0.055, 0.045, 0.030});
    const V3 v = punto_ala(w, 1.05, 1, w.longheroni[0], false);
    m.tubo(a.id.sup[0][0], Mat::metallo, v + V3{0.10, 0, -0.06}, v + V3{0.02, 0, -0.06}, 0.022, 0.012, 9, false), m.tubo(a.id.sup[0][0], Mat::metallo, v + V3{0.02, 0, -0.06}, v + V3{-0.09, 0, -0.06}, 0.012, 0.028, 9, false), m.tubo(a.id.sup[0][0], Mat::metallo, v, v - Z * 0.05, 0.005, 0.005, 5);
}

}  // namespace kots
