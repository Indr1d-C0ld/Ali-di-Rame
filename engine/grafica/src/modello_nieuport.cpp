// Il Nieuport 11 della Macchi: il cofano a ferro di cavallo aperto sotto, con un cilindro del Le Rhône che spunta; la coda a trapezio e il timone senza deriva;
// i tubi degli alettoni che salgono all'ala; la Lewis sul castelletto, che si ribalta indietro [misure sui disegni e sulle fotografie: dossier 33]

#include "fabbrica.hpp"

namespace kots {

namespace {
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
constexpr double ASSE = 0.02;
// Una spezzata da percorrere: v in funzione di z crescente
template <std::size_t N> double lungo(const double (&p)[N][2], double z) {
    if (z <= p[0][0]) return p[0][1];
    for (std::size_t i = 1; i < N; ++i)
        if (z <= p[i][0]) return misto(p[i - 1][1], p[i][1], (z - p[i - 1][0]) / (p[i][0] - p[i - 1][0]));
    return p[N - 1][1];
}
}

void Fabbrica::motore_nieuport() {
    const auto& d = s.motore;
    const int cof = a.trova("cofano"), mo = a.id.motore;
    const double r = 0.487, x0 = s.fusoliera.x_muso - 0.015, x1 = 1.105;
    // Il fondo manca: il bordo sale da dietro verso il muso. A ogni sezione la lamiera va da un labbro all'altro, passando per l'alto
    auto labbro = [&](double x, double e) { return std::asin(std::clamp((misto(-0.235, -0.085, std::clamp((x - x0) / (x1 - x0), 0.0, 1.0)) - ASSE) / e, -0.98, 0.98)); };
    auto lamiera = [&](double u, double k, double dentro) {
        static constexpr double P[10][2]{{0.0, 0.985}, {0.06, 1.0}, {0.50, 1.0}, {0.84, 1.0}, {0.91, 0.991}, {0.965, 0.965}, {0.995, 0.92}, {1.0, 0.875}, {1.0, 0.80}, {0.996, 0.0}};
        const double z = k * 9;
        const int i = std::min(8, static_cast<int>(z));
        const double x = misto(x0, x1, misto(P[i][0], P[i + 1][0], z - i));
        const double g0 = labbro(x, r), g = misto(g0, PI - g0, u), alto = std::max(0.0, std::sin(g));
        const double bocca = misto(0.86, 0.60, std::pow(alto, 1.6));                       // davanti la lastra scende di più in alto: la bocca è un ferro di cavallo [M]
        const double e = (i == 8 ? misto(0.80, bocca, z - i) : misto(P[i][1], P[i + 1][1], z - i)) * r - dentro;
        return V3{x - 0.4 * dentro, -e * std::cos(g), ASSE + e * std::sin(g)};
    };
    m.griglia(cof, Mat::cofano, 44, 18, [&](double u, double k) { return lamiera(u, k, 0); }, true);
    m.tubo(cof, Mat::cofano, lamiera(0, 0.05, 0), lamiera(0, 0.40, 0), 0.007, 0.007, 6), m.tubo(cof, Mat::cofano, lamiera(1, 0.05, 0), lamiera(1, 0.40, 0), 0.007, 0.007, 6);      // l'orlo arrotolato sul tondino
    m.griglia(a.id.fus, Mat::metallo, 36, 3, [&](double u, double q) { const V3 p = guscio(s.fusoliera.x_muso - 0.004, u), c{s.fusoliera.x_muso - 0.004, 0, 0.04}; return c + (p - c) * (0.97 * q + 0.001); });
    // il motore: un'asta sola per cilindro, davanti, e le trombe dell'aspirazione che salgono anche loro sul davanti. È così che si riconosce dal Clerget
    m.tubo(mo, Mat::metallo, {d.x - 0.105, 0, ASSE}, {d.x + 0.075, 0, ASSE}, 0.165, 0.165, 27), m.tubo(mo, Mat::metallo, {d.x + 0.075, 0, ASSE}, {d.x + 0.125, 0, ASSE}, 0.150, 0.120, 27);
    m.tubo(mo, Mat::metallo, {d.x + 0.125, 0, ASSE}, {d.x + 0.165, 0, ASSE}, 0.085, 0.070, 18);
    const V3 c{d.x, 0, ASSE};
    for (int i = 0; i < d.cilindri; ++i) {
        const double g = 2 * PI * i / d.cilindri, g2 = g + PI / d.cilindri;
        const V3 e{0, std::sin(g), std::cos(g)}, w{0, std::cos(g), -std::sin(g)}, f{0, std::sin(g2), std::cos(g2)};
        m.tubo(mo, Mat::metallo, c + e * 0.155, c + e * 0.185, 0.066, 0.066, 12), m.tubo(mo, Mat::cilindro, c + e * 0.18, c + e * 0.395, 0.056, 0.062, 14), m.tubo(mo, Mat::cilindro, c + e * 0.395, c + e * 0.425, 0.066, 0.050, 14);
        m.tubo(mo, Mat::metallo, c + X * 0.085 + e * 0.140 + w * 0.012, c + X * 0.074 + e * 0.440 + w * 0.012, 0.0062, 0.0055, 6, false);
        m.tubo(mo, Mat::metallo, c + X * 0.080 + e * 0.445 + w * 0.012, c - X * 0.045 + e * 0.452 + w * 0.012, 0.0075, 0.0065, 5);                  // il bilanciere, uno per due valvole
        for (double q : {0.036, -0.040}) m.tubo(mo, Mat::arma, c + X * q + e * 0.420 + w * 0.012, c + X * q + e * 0.458 + w * 0.012, 0.012, 0.012, 7);
        const V3 p0 = c + X * 0.082 + e * 0.135 - w * 0.030, p1 = c + X * 0.100 + e * 0.270 - w * 0.036, p2 = c + X * 0.060 + e * 0.410 - w * 0.030;
        m.tubo(mo, Mat::radiatore, p0, p1, 0.0175, 0.0165, 8, false), m.tubo(mo, Mat::radiatore, p1, p2, 0.0165, 0.0165, 8);
        m.tubo(mo, Mat::metallo, c - X * 0.060 + e * 0.330, c - X * 0.092 + e * 0.330, 0.009, 0.007, 6);
        m.tubo(mo, Mat::metallo, c + X * 0.076 + f * 0.135, c + X * 0.090 + f * 0.135, 0.010, 0.009, 6);
    }
    m.tubo(mo, Mat::metallo, {d.x - 0.10, 0, ASSE}, {s.fusoliera.x_muso - 0.01, 0, ASSE}, 0.055, 0.078, 12);
}

void Fabbrica::coda_nieuport() {
    const auto& c = s.coda;
    const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore, xf = xc - c.corda_equilibratore;
    auto orlo = [&](double x) { return misto(0.725 * b, b, (x0 - x) / (x0 - xf)); };      // il fianco del trapezio [M]
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 7, 18, [&](double u, double k) {      // u: dal bordo davanti alla cerniera. L'angolo è appena tondo
                const double x = misto(x0, xc, u), giro = std::max(0.0, 1 - (x0 - x) / 0.10), y = (orlo(x) - 0.10 * (1 - std::sqrt(std::max(0.0, 1 - giro * giro)))) * k;
                return V3{x, l * y, zs + e * 0.019 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * (1 - std::pow(k, 9))};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 12, 20, [&](double u, double k) {     // dentro si apre in un quarto di cerchio, perché il timone giri; fuori l'angolo è più tondo di quello davanti
                const double x = xc - 0.006 - c.corda_equilibratore * u, giro = std::max(0.0, 1 - (x - xf) / 0.17), fuori = orlo(x) - 0.20 * (1 - std::sqrt(std::max(0.0, 1 - giro * giro)));
                const double q = std::max(0.0, (u - 0.30) / 0.70), interno = 0.040 + 0.050 * u + 0.40 * (1 - std::sqrt(std::max(0.0, 1 - q * q * 0.985)));
                return V3{x, l * misto(interno, fuori, k), zs + e * 0.017 * (1 - u) * (1 - std::pow(k, 7))};
            }, su == (l > 0));
        }
        for (double z : {-0.105, 0.105}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.155, zs}, {xc - 0.030, l * 0.155, zs + z}, 0.011, 0.005, 5);
        const V3 alto{xc + 0.10, l * 0.72, zs - 0.018}, basso{xc + 0.32, l * taglio(xc + 0.32).w * 0.7, sotto(xc + 0.32, taglio(xc + 0.32).w * 0.7) + 0.012};
        m.tubo(st, Mat::metallo, basso, alto, 0.010, 0.010, 7);             // il puntone sotto il piano
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2;
    m.tubo(d, Mat::metallo, {xt + 0.012, 0, 0.04}, {xt + 0.012, 0, zs + 0.095}, 0.016, 0.015, 9);      // niente deriva: soltanto il palo
    static constexpr double DAVANTI[][2]{{0.020, 0.000}, {0.400, 0.000}, {0.402, 0.143}, {0.70, 0.143}, {0.78, 0.132}, {0.848, 0.100}, {0.890, 0.040}, {0.925, -0.060}, {0.952, -0.200}, {0.979, -0.440}};
    static constexpr double DIETRO[][2]{{0.020, -0.012}, {0.070, -0.200}, {0.140, -0.455}, {0.185, -0.590}, {0.238, -0.697}, {0.300, -0.775}, {0.380, -0.828}, {0.565, -0.860}, {0.720, -0.850}, {0.805, -0.828}, {0.880, -0.775}, {0.946, -0.665}, {0.972, -0.540}, {0.979, -0.452}};
    for (int l : {1, -1}) {
        for (int pezzo = 0; pezzo < 2; ++pezzo) {      // sotto il becco che lo compensa, e da lì in su
            const double za = pezzo ? 0.402 : 0.020, zb = pezzo ? 0.979 : 0.402;
            m.griglia(t, Mat::timone, 9, pezzo ? 26 : 16, [&](double u, double k) {
                const double z = misto(za, zb, pezzo ? 1 - (1 - k) * (1 - k) * 0.6 - 0.4 * (1 - k) : k), av = lungo(DAVANTI, pezzo ? std::max(z, 0.4021) : std::min(z, 0.3999)), di = lungo(DIETRO, z);
                return V3{xt - 0.008 + misto(av, di, u), l * 0.018 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp((pezzo ? 0.02 : 0.40) + (pezzo ? 0.98 : 0.60) * u, 0.0, 1.0)))), z};
            }, l > 0);
        }
        m.tubo(t, Mat::metallo, {xt - 0.030, 0, 0.215}, {xt - 0.030, l * 0.115, 0.215}, 0.011, 0.005, 5);
    }
    // il pattino: una balestra d'acciaio, che fa anche da freno; la regge un'asta che scende dal palo [F, M]
    const V3 p[5]{{-2.90, 0, sotto(-2.90, 0) + 0.012}, {-3.06, 0, -0.195}, {-3.28, 0, -0.258}, {-3.46, 0, -0.288}, {s.x_pattino - 0.075, 0, s.carrello.z_pattino + 0.004}};
    for (int i = 0; i < 4; ++i) {
        const V3 z = unita(p[i + 1] - p[i]), n = vett(Y, z);
        m.scatola(pt, Mat::metallo, (p[i] + p[i + 1]) * 0.5, z, Y, n, {norma(p[i + 1] - p[i]) / 2 + 0.006, 0.020, 0.0065});
        if (i == 1 || i == 2) m.scatola(pt, Mat::metallo, (p[i] + p[i + 1]) * 0.5 + n * 0.013, z, Y, n, {norma(p[i + 1] - p[i]) * 0.36, 0.019, 0.0055});      // la seconda foglia
    }
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, {-3.30, l * 0.012, -0.245}, {-3.43, l * taglio(-3.43).w * 0.9, 0.05}, 0.010, 0.010, 7);
}

// La Lewis: la canna col suo manicotto sottile, il cilindro del gas sotto, il tamburo piatto da novantasette, l'impugnatura e la staffa in fondo al posto del calcio [fotografia del Ni.1625]
void Fabbrica::lewis(int k, V3 c) {
    const int ta = a.trova("munizioni sull'ala");
    auto P = [&](double x, double y, double z) { return c + V3{x, y, z}; };
    m.scatola(k, Mat::arma, P(-0.08, 0, 0), X, Y, Z, {0.19, 0.021, 0.034}), m.scatola(k, Mat::arma, P(-0.10, 0, 0.040), X, Y, Z, {0.150, 0.015, 0.008});
    m.tubo(k, Mat::arma, P(0.10, 0, 0.004), P(0.49, 0, 0.004), 0.030, 0.027, 14), m.tubo(k, Mat::arma, P(0.49, 0, 0.004), P(0.60, 0, 0.004), 0.0115, 0.0105, 9), m.tubo(k, Mat::arma, P(0.575, 0, 0.004), P(0.62, 0, 0.004), 0.017, 0.019, 9);
    for (double x : {0.14, 0.26, 0.38, 0.48}) m.tubo(k, Mat::metallo, P(x - 0.006, 0, 0.004), P(x + 0.006, 0, 0.004), 0.0325, 0.0325, 14);
    m.tubo(k, Mat::arma, P(0.02, 0, -0.036), P(0.50, 0, -0.036), 0.0115, 0.0115, 9), m.tubo(k, Mat::metallo, P(0.50, 0, -0.036), P(0.525, 0, -0.030), 0.014, 0.010, 8);
    m.scatola(k, Mat::arma, P(0.470, 0, 0.050), X, Y, Z, {0.006, 0.003, 0.020}), m.scatola(k, Mat::arma, P(-0.215, 0, 0.066), X, Y, Z, {0.004, 0.014, 0.022});      // mirino e foglietta
    m.tubo(k, Mat::legno, P(-0.215, 0, -0.030), P(-0.250, 0, -0.130), 0.018, 0.016, 9);
    m.tubo(k, Mat::arma, P(-0.140, 0, -0.034), P(-0.165, 0, -0.080), 0.0045, 0.0045, 5), m.tubo(k, Mat::arma, P(-0.165, 0, -0.080), P(-0.228, 0, -0.078), 0.0045, 0.0045, 5), m.tubo(k, Mat::arma, P(-0.180, 0, -0.034), P(-0.188, 0, -0.066), 0.004, 0.003, 5);
    const V3 q[7]{P(-0.27, 0, 0.020), P(-0.33, 0, 0.060), P(-0.40, 0, 0.055), P(-0.425, 0, 0.005), P(-0.40, 0, -0.050), P(-0.33, 0, -0.055), P(-0.27, 0, -0.020)};
    for (int i = 0; i < 6; ++i) m.tubo(k, i == 2 || i == 3 ? Mat::legno : Mat::arma, q[i], q[i + 1], i == 2 || i == 3 ? 0.013 : 0.008, i == 2 || i == 3 ? 0.013 : 0.008, 8);
    const V3 o = P(-0.04, 0, 0.050);
    m.tubo(ta, Mat::arma, o, o + Z * 0.064, 0.108, 0.108, 26, false), m.tubo(ta, Mat::arma, o + Z * 0.064, o + Z * 0.072, 0.108, 0.094, 26), m.tubo(ta, Mat::arma, o + Z * 0.002, o, 0.108, 0.080, 26);
    m.tubo(ta, Mat::metallo, o + Z * 0.070, o + Z * 0.086, 0.030, 0.026, 12);
    for (int i = 0; i < 12; ++i) { const double g = i * PI / 6; m.tubo(ta, Mat::metallo, o + V3{0.036 * std::cos(g), 0.036 * std::sin(g), 0.0735}, o + V3{0.092 * std::cos(g), 0.092 * std::sin(g), 0.0735}, 0.0028, 0.0028, 4, false); }      // le nervature del coperchio
}

void Fabbrica::minuzie_nieuport() {
    const int fus = a.id.fus, abi = fus + 1, ce = a.id.centro;
    const auto& w = s.superiore;
    const V3 g = {s.armi[0].x, 0, s.armi[0].z};
    auto pelle = [&](double x, double y) {      // il dorso dell'ala sotto quel punto: dove c'è l'intaglio la corda è più corta, e la frazione si cerca
        double c0 = 0.01, c1 = 0.985;
        for (int i = 0; i < 20; ++i) { const double c = (c0 + c1) / 2; (punto_ala(w, std::abs(y), 1, c, true).x > x ? c0 : c1) = c; }
        return punto_ala(w, std::abs(y), 1, c0, true).z - 0.004;
    };
    // il castelletto: davanti un arco su due ritti, dove l'arma si appoggia; dietro un perno su due zampe [fotografia del Ni.1625 e dell'aereo di Ancillotto]
    const double xa = 0.47, xp = -0.03, ta = g.z - 0.052;
    for (int l : {1, -1}) {
        m.tubo(ce, Mat::metallo, {xa, l * 0.115, pelle(xa, 0.115)}, {xa, l * 0.115, ta - 0.085}, 0.010, 0.010, 8), m.tubo(ce, Mat::metallo, {xa - 0.16, l * 0.115, pelle(xa - 0.16, 0.115)}, {xa, l * 0.115, ta - 0.100}, 0.007, 0.007, 6);
        m.scatola(ce, Mat::metallo, {xa, l * 0.115, pelle(xa, 0.115) + 0.004}, X, Y, Z, {0.030, 0.020, 0.004});
        const double z0 = pelle(xp + 0.10, 0.07), z1 = pelle(xp - 0.060, 0.07);
        m.tubo(ce, Mat::metallo, {xp + 0.10, l * 0.070, z0}, {xp, l * 0.032, g.z - 0.045}, 0.009, 0.009, 7), m.tubo(ce, Mat::metallo, {xp - 0.060, l * 0.070, z1}, {xp, l * 0.032, g.z - 0.045}, 0.009, 0.009, 7);
    }
    for (int i = 0; i < 12; ++i) {
        const double p = PI * i / 12, q = PI * (i + 1) / 12;
        m.tubo(ce, Mat::metallo, {xa, 0.115 * std::cos(p), ta - 0.085 + 0.085 * std::sin(p)}, {xa, 0.115 * std::cos(q), ta - 0.085 + 0.085 * std::sin(q)}, 0.010, 0.010, 8, false);
    }
    m.tubo(ce, Mat::metallo, {xp, -0.045, g.z - 0.045}, {xp, 0.045, g.z - 0.045}, 0.0125, 0.0125, 10);
    // il filo dello sparo, dal grilletto giù nell'abitacolo
    const V3 f0{g.x - 0.185, 0.012, g.z - 0.055}, f1{-0.19, 0.05, 0.86}, f2{-0.11, 0.10, 0.52};
    m.tubo(ce, Mat::gomma, f0, f1, 0.0045, 0.0045, 5, false), m.tubo(fus, Mat::gomma, f1, f2, 0.0045, 0.0045, 5, false);
    // il cupolino di lamiera col suo vetro, davanti al pilota [Ni.1625]
    const double zd = s.fusoliera.sezioni[2].su - 0.035;
    m.griglia(fus, Mat::cofano, 22, 7, [&](double u, double k) {
        const double p = PI * u, x = misto(0.215, -0.105, k), h = 0.185 * std::pow(std::sin(PI / 2 * std::min(1.0, 0.10 + 0.95 * k)), 0.75), l = misto(0.20, 0.235, k);
        return V3{x, l * std::cos(p), zd + h * std::pow(std::max(0.0, std::sin(p)), 0.75)};
    });
    m.griglia(fus, Mat::vetro, 8, 3, [&](double u, double k) { return V3{0.150 - 0.135 * k, (u - 0.5) * misto(0.17, 0.24, k), zd + 0.115 + 0.083 * k}; });
    // l'orlo imbottito dell'abitacolo
    const double xc = s.fusoliera.x_abitacolo - 0.52;
    auto bordo = [&](double q) {
        const double cg_ = std::cos(q), sg = std::sin(q), e = 2 / 2.4, x = xc + 0.33 * std::copysign(std::pow(std::abs(cg_), e), cg_), y = 0.255 * std::copysign(std::pow(std::abs(sg), e), sg);
        const Sezione t = taglio(x);
        return V3{x, y, (t.su + t.giu) / 2 + (t.su - t.giu) / 2 * std::pow(std::max(0.0, 1 - std::pow(std::min(0.999, std::abs(y) / t.w), t.n)), 1 / t.n) + 0.006};
    };
    for (int i = 0; i < 28; ++i) if (const V3 p = bordo(2 * PI * i / 28), q = bordo(2 * PI * (i + 1) / 28); p.x < -0.115 || q.x < -0.115) m.tubo(abi, Mat::cuoio, p, q, 0.017, 0.017, 8, false);
    // i due tubi che salgono agli alettoni, dietro la cabana, con le squadrette in cima e i tubi di torsione che corrono dietro il longherone [F, M]
    for (int l : {1, -1}) {
        const double xt = w.x_attacco - 0.735 * w.corda, y = 0.135;
        const V3 giu{-0.145, l * y, taglio(-0.145).su - 0.03}, su{xt - 0.050, l * y, pelle(xt, y) + 0.050};
        m.tubo(ce, Mat::metallo, giu, su, 0.0085, 0.0085, 7);
        m.tubo(ce, Mat::metallo, su, {xt, l * y, pelle(xt, y)}, 0.008, 0.008, 6), m.ellissoide(ce, Mat::metallo, su, {0.013, 0.013, 0.013}, 8, 6);
    }
    // davanti, fra i due ritti della cabana, la croce di fili
    const auto cap = [&](int l) { const auto& p = a.parti[static_cast<std::size_t>(a.trova(std::string("montante di cabana anteriore") + (l > 0 ? " sinistro" : " destro")))]; return std::pair{p.cg - p.az * p.semi.z, p.cg + p.az * p.semi.z}; };
    const auto sx = cap(1), dx = cap(-1);
    m.tubo(fus, Mat::metallo, sx.first, dx.second, 0.0028, 0.0028, 4, false), m.tubo(fus, Mat::metallo, dx.first, sx.second, 0.0028, 0.0028, 4, false);
    // il tappo del serbatoio, sul fianco destro, e la staffa per salire
    const double wx = taglio(0.31).w;
    m.tubo(fus, Mat::metallo, {0.31, -wx + 0.012, 0.03}, {0.31, -wx - 0.014, 0.03}, 0.036, 0.034, 14), m.tubo(fus, Mat::metallo, {0.31, -wx - 0.014, 0.03}, {0.31, -wx - 0.022, 0.03}, 0.014, 0.012, 6);
    const V3 st{-0.62, taglio(-0.62).w * 0.93, sotto(-0.62, taglio(-0.62).w * 0.93)};
    m.tubo(abi, Mat::metallo, st + V3{0.05, 0, 0.03}, st + V3{0.045, 0.02, -0.12}, 0.007, 0.007, 6), m.tubo(abi, Mat::metallo, st + V3{-0.05, 0, 0.03}, st + V3{-0.045, 0.02, -0.12}, 0.007, 0.007, 6), m.tubo(abi, Mat::metallo, st + V3{0.05, 0.02, -0.12}, st + V3{-0.05, 0.02, -0.12}, 0.009, 0.009, 6);
}

}  // namespace kots
