// Il Nieuport 27 della 79ª: cofano tondo e chiuso, fusoliera tonda coi correnti, coda rivestita di strisce di legno con una piccola pinna davanti al timone a mezzo cuore,
// la Vickers a destra sul dorso, i cerchi delle squadrette degli alettoni sopra l'ala [misure sui disegni di Stair e Digmayer, particolari dalle fotografie: dossier 57]

#include "fabbrica.hpp"

namespace kots {

namespace {
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
constexpr double ASSE = 0.02;
// Una curva liscia per punti misurati: v in funzione di z crescente
template <std::size_t N> double curva(const double (&p)[N][2], double z) {
    if (z <= p[0][0]) return p[0][1];
    for (std::size_t i = 1; i < N; ++i)
        if (z <= p[i][0]) {
            const double h = p[i][0] - p[i - 1][0], t = (z - p[i - 1][0]) / h, m = (p[i][1] - p[i - 1][1]) / h;
            const double m0 = i > 1 ? (p[i][1] - p[i - 2][1]) / (p[i][0] - p[i - 2][0]) : m, m1 = i + 1 < N ? (p[i + 1][1] - p[i - 1][1]) / (p[i + 1][0] - p[i - 1][0]) : m, t2 = t * t, t3 = t2 * t;
            return (2 * t3 - 3 * t2 + 1) * p[i - 1][1] + (t3 - 2 * t2 + t) * h * m0 + (3 * t2 - 2 * t3) * p[i][1] + (t3 - t2) * h * m1;
        }
    return p[N - 1][1];
}
}

// Il Le Rhône 9J, dell'Hanriot e del Nieuport 27: un'asta sola per cilindro, davanti; i tubi di rame dell'aspirazione gli salgono dietro, non davanti come sul 9C del Bébé [F: thevintageaviator.co.nz]
void Fabbrica::motore_9j() {
    const auto& d = s.motore;
    const int mo = a.id.motore;
    m.tubo(mo, Mat::metallo, {d.x - 0.115, 0, ASSE}, {d.x + 0.080, 0, ASSE}, 0.172, 0.172, 27), m.tubo(mo, Mat::metallo, {d.x + 0.080, 0, ASSE}, {d.x + 0.130, 0, ASSE}, 0.156, 0.124, 27);
    m.tubo(mo, Mat::metallo, {d.x + 0.130, 0, ASSE}, {d.x + 0.175, 0, ASSE}, 0.088, 0.072, 18);
    const V3 c{d.x, 0, ASSE};
    for (int i = 0; i < d.cilindri; ++i) {
        const double g = 2 * PI * i / d.cilindri, g2 = g + PI / d.cilindri;
        const V3 e{0, std::sin(g), std::cos(g)}, w{0, std::cos(g), -std::sin(g)}, f{0, std::sin(g2), std::cos(g2)};
        m.tubo(mo, Mat::metallo, c + e * 0.160, c + e * 0.192, 0.070, 0.070, 12), m.tubo(mo, Mat::cilindro, c + e * 0.187, c + e * 0.412, 0.060, 0.066, 14), m.tubo(mo, Mat::cilindro, c + e * 0.412, c + e * 0.442, 0.070, 0.054, 14);
        m.tubo(mo, Mat::metallo, c + X * 0.090 + e * 0.145 + w * 0.012, c + X * 0.078 + e * 0.458 + w * 0.012, 0.0066, 0.0058, 6, false);
        m.tubo(mo, Mat::metallo, c + X * 0.084 + e * 0.463 + w * 0.012, c - X * 0.047 + e * 0.470 + w * 0.012, 0.0078, 0.0068, 5);
        for (double q : {0.038, -0.042}) m.tubo(mo, Mat::arma, c + X * q + e * 0.436 + w * 0.012, c + X * q + e * 0.476 + w * 0.012, 0.0125, 0.0125, 7);
        const V3 p0 = c - X * 0.088 + e * 0.140 - w * 0.032, p1 = c - X * 0.106 + e * 0.280 - w * 0.038, p2 = c - X * 0.062 + e * 0.426 - w * 0.032;
        m.tubo(mo, Mat::radiatore, p0, p1, 0.019, 0.0175, 8, false), m.tubo(mo, Mat::radiatore, p1, p2, 0.0175, 0.0175, 8);
        m.tubo(mo, Mat::metallo, c + X * 0.062 + e * 0.345, c + X * 0.094 + e * 0.345, 0.009, 0.007, 6);
        m.tubo(mo, Mat::metallo, c + X * 0.081 + f * 0.140, c + X * 0.096 + f * 0.140, 0.010, 0.009, 6);
    }
}

void Fabbrica::motore_nieuport27() {
    const auto& d = s.motore;
    const int cof = a.trova("cofano"), mo = a.id.motore, fus = a.id.fus;
    const double r = 0.523, x0 = s.fusoliera.x_muso - 0.012;
    static constexpr double P[13][2]{{0.0, 0.990}, {0.028, 1.0}, {0.168, 1.0}, {0.235, 0.985}, {0.300, 0.950}, {0.350, 0.900}, {0.390, 0.838}, {0.415, 0.775}, {0.430, 0.725}, {0.436, 0.700}, {0.430, 0.684}, {0.405, 0.678}, {0.330, 0.676}};
    m.griglia(cof, Mat::cofano, 44, 24, [&](double u, double k) {
        const double g = 2 * PI * u, z = k * 12;
        const int i = std::min(11, static_cast<int>(z));
        const double e = misto(P[i][1], P[i + 1][1], z - i) * r;
        return V3{x0 + misto(P[i][0], P[i + 1][0], z - i), -e * std::cos(g), ASSE + e * std::sin(g)};
    }, true);
    for (int i = 0; i < 36; ++i) {                                 // la fascia che lo stringe alla paratia
        const double g = PI * i / 18, h = PI * (i + 1) / 18, e = r + 0.004;
        m.tubo(cof, Mat::cofano, {x0 + 0.016, e * std::sin(g), ASSE + e * std::cos(g)}, {x0 + 0.016, e * std::sin(h), ASSE + e * std::cos(h)}, 0.009, 0.009, 6, false);
    }
    for (int l : {1, -1}) m.scatola(cof, Mat::cofano, {x0 + 0.125, l * (r + 0.002), ASSE}, X, Y, Z, {0.115, 0.005, 0.009});      // il giunto fra le due metà
    m.griglia(fus, Mat::metallo, 36, 3, [&](double u, double q) { const V3 p = guscio(s.fusoliera.x_muso - 0.004, u), c{s.fusoliera.x_muso - 0.004, 0, 0.04}; return c + (p - c) * (0.97 * q + 0.001); });
    motore_9j();
    m.tubo(mo, Mat::metallo, {d.x - 0.11, 0, ASSE}, {s.fusoliera.x_muso - 0.01, 0, ASSE}, 0.058, 0.080, 12);
}

void Fabbrica::coda_nieuport27() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, zs = c.z_stabilizzatore, xt = c.x_deriva - c.corda_deriva / 2;
    static constexpr double DAV[][2]{{0.0, -2.843}, {0.13, -2.852}, {0.41, -2.923}, {0.716, -3.040}, {0.90, -3.150}, {1.025, -3.250}, {1.14, -3.365}, {1.24, -3.485}};
    static constexpr double FUORI[][2]{{1.235, -3.488}, {1.300, -3.575}, {1.350, -3.655}, {1.382, -3.735}, {1.390, -3.790}};
    static constexpr double DIETRO[][2]{{0.045, -3.590}, {0.10, -3.655}, {0.17, -3.785}, {0.253, -3.874}, {0.33, -3.942}, {0.40, -3.980}, {0.47, -3.997}, {0.56, -4.002}, {1.17, -4.002}, {1.24, -3.993}, {1.30, -3.968}, {1.350, -3.915}, {1.380, -3.850}, {1.390, -3.790}};
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 9, 22, [&](double u, double k) {
                const double q = 1 - (1 - k) * (1 - k) * 0.45 - (1 - k) * 0.55, y = 1.238 * q, av = curva(DAV, y), lunga = av - xc, v = u * u * 0.5 + u * 0.5;
                return V3{av - v * lunga, l * y, zs + e * 0.024 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(v * 0.55 + 0.02, 0.0, 1.0)))) * std::min(1.0, lunga / 0.35 + 0.15)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 10, 30, [&](double u, double k) {      // dentro si apre in un quarto di cerchio, perché il timone giri
                const double y = misto(0.045, 1.390, k < 0.5 ? k : 1 - (1 - k) * (1 - k) * 1.2 - (1 - k) * 0.4), av = y < 1.236 ? xc - 0.006 : curva(FUORI, y), di = std::min(av, curva(DIETRO, y));
                return V3{misto(av, di, u), l * y, zs + e * 0.019 * (1 - u) * std::sqrt(std::max(0.0, 1 - std::pow(k, 10)))};
            }, su == (l > 0));
        }
        for (double z : {-0.115, 0.115}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.760, zs}, {xc - 0.030, l * 0.760, zs + z}, 0.011, 0.005, 5);
        m.tubo(st, Mat::metallo, {-3.60, l * 0.022, 0.150}, {xc + 0.030, l * 0.745, zs - 0.020}, 0.0105, 0.0105, 7);      // il puntone sotto il piano
        m.tubo(st, Mat::metallo, {-3.60, l * 0.010, 0.735}, {xc + 0.030, l * 0.745, zs + 0.020}, 0.0028, 0.0028, 4, false);      // e il filo che lo regge da sopra
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    static constexpr double PINNA[][2]{{0.340, -3.130}, {0.420, -3.158}, {0.520, -3.200}, {0.640, -3.262}, {0.755, -3.332}};
    static constexpr double BECCO[][2]{{0.757, -3.334}, {0.890, -3.447}, {0.952, -3.518}, {1.020, -3.620}, {1.069, -3.725}, {1.110, -3.850}, {1.140, -3.965}, {1.158, -4.080}};
    static constexpr double CODA[][2]{{0.057, -3.660}, {0.078, -3.800}, {0.110, -3.940}, {0.174, -4.107}, {0.290, -4.262}, {0.446, -4.385}, {0.600, -4.447}, {0.755, -4.465}, {0.878, -4.440}, {1.014, -4.362}, {1.090, -4.275}, {1.135, -4.185}, {1.158, -4.080}};
    for (int l : {1, -1}) {
        m.griglia(d, Mat::timone, 7, 10, [&](double u, double k) {
            const double z = misto(0.340, 0.752, k), av = curva(PINNA, z);
            return V3{misto(av, xt + 0.010, u), l * 0.026 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(0.02 + 0.50 * u, 0.0, 1.0)))), z};
        }, l > 0);
        for (int pezzo = 0; pezzo < 2; ++pezzo) {                  // fin dove arriva la pinna, e sopra col becco che lo compensa
            const double za = pezzo ? 0.757 : 0.057, zb = pezzo ? 1.158 : 0.757;
            m.griglia(t, Mat::timone, 12, pezzo ? 20 : 18, [&](double u, double k) {
                const double z = misto(za, zb, pezzo ? 1 - (1 - k) * (1 - k) * 0.75 - 0.25 * (1 - k) : 0.30 * k + 0.70 * k * k * (1.5 - 0.5 * k)), av = pezzo ? curva(BECCO, z) : xt - 0.004, di = curva(CODA, z);
                const double q = pezzo ? 0.02 + 0.97 * u : 0.45 + 0.54 * u;
                return V3{misto(av, di, u), l * 0.024 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(q, 0.0, 1.0)))) * std::min(1.0, (av - di) / 0.30 + 0.05), z};
            }, l > 0);
        }
        m.tubo(t, Mat::metallo, {xt - 0.030, 0, 0.275}, {xt - 0.030, l * 0.125, 0.275}, 0.011, 0.005, 5);
    }
    m.tubo(t, Mat::metallo, {xt + 0.002, 0, 0.060}, {xt + 0.002, 0, 0.745}, 0.014, 0.014, 8);
    // il pattino: la molla sta dentro la fusoliera, fuori spuntano la stecca di frassino e la sua scarpa di ferro [F, M]
    const V3 p0{-3.150, 0, sotto(-3.150, 0) + 0.020}, p1{s.x_pattino, 0, s.carrello.z_pattino + 0.014}, z = unita(p1 - p0), n = vett(Y, z);
    m.scatola(pt, Mat::legno, (p0 + p1) * 0.5, z, Y, n, {norma(p1 - p0) / 2, 0.021, 0.019});
    m.scatola(pt, Mat::metallo, p1 - z * 0.055 - n * 0.022, z, Y, n, {0.075, 0.026, 0.0045}), m.scatola(pt, Mat::metallo, p1 - z * 0.16, z, Y, n, {0.012, 0.0235, 0.0215});
}

void Fabbrica::minuzie_nieuport27() {
    const int fus = a.id.fus, abi = fus + 1, ce = a.id.centro;
    const auto& w = s.superiore;
    auto fuori = [&](double x, double z, int l) {                  // il punto del fianco a quella quota
        const Sezione t = taglio(x);
        const double h = (t.su - t.giu) / 2, q = std::clamp((z - (t.su + t.giu) / 2) / h, -0.999, 0.999);
        return V3{x, l * t.w * std::pow(1 - std::pow(std::abs(q), t.n), 1 / t.n), z};
    };
    auto dorso = [&](double x, double y) {
        const Sezione t = taglio(x);
        return (t.su + t.giu) / 2 + (t.su - t.giu) / 2 * std::pow(std::max(0.0, 1 - std::pow(std::min(0.999, std::abs(y) / t.w), t.n)), 1 / t.n);
    };
    auto pelle = [&](double x, double y) {
        double c0 = 0.01, c1 = 0.985;
        for (int i = 0; i < 20; ++i) { const double c = (c0 + c1) / 2; (punto_ala(w, std::abs(y), 1, c, true).x > x ? c0 : c1) = c; }
        return punto_ala(w, std::abs(y), 1, c0, true).z - 0.004;
    };
    // il parabrezza: una lastra curva nel suo telaio di ferro, rasente al bordo dell'abitacolo
    const double xv = -0.165, sale = 0.165, piega = 0.10;
    auto lastra = [&](double u, double k) { const double y = (u - 0.5) * 2 * misto(0.225, 0.165, k), q = 4 * (u - 0.5) * (u - 0.5); return V3{xv - piega * q - 0.085 * k, y, dorso(xv - piega * q, y) + 0.004 + sale * k * (1 - 0.30 * q)}; };
    m.griglia(fus, Mat::vetro, 12, 3, lastra);
    for (int i = 0; i < 14; ++i) {
        m.tubo(fus, Mat::metallo, lastra(i / 14.0, 1), lastra((i + 1) / 14.0, 1), 0.0055, 0.0055, 6, false), m.tubo(fus, Mat::metallo, lastra(i / 14.0, 0), lastra((i + 1) / 14.0, 0), 0.0065, 0.0065, 6, false);
        if (i < 4) for (double u : {0.0, 1.0}) m.tubo(fus, Mat::metallo, lastra(u, i / 4.0), lastra(u, (i + 1) / 4.0), 0.0055, 0.0055, 6, false);
    }
    // l'orlo dell'abitacolo, imbottito, e il cuscino dietro la testa
    const double xm = s.fusoliera.x_abitacolo - 0.505;
    auto bordo = [&](double q) {
        const double e = 2 / 2.3, x = xm + 0.275 * std::copysign(std::pow(std::abs(std::cos(q)), e), std::cos(q)), y = 0.255 * std::copysign(std::pow(std::abs(std::sin(q)), e), std::sin(q));
        return V3{x, y, dorso(x, y) + 0.006};
    };
    for (int i = 0; i < 32; ++i) m.tubo(abi, Mat::cuoio, bordo(2 * PI * i / 32), bordo(2 * PI * (i + 1) / 32), 0.016, 0.016, 8, false);
    m.ellissoide(abi, Mat::cuoio, {xm - 0.275, 0, 0.545}, {0.030, 0.115, 0.060}, 14, 8);
    // il corrente alto, rinforzato fin dietro il pilota: il telo ci è cucito sopra a punti larghi [fotografie del 19750 e dell'11320]
    for (int l : {1, -1}) {
        V3 prima = fuori(0.70, 0.355, l);
        for (int i = 1; i <= 9; ++i) { const double x = misto(0.70, -0.42, i / 9.0); const V3 q = fuori(x, misto(0.355, 0.378, i / 9.0), l); m.tubo(x > s.fusoliera.x_abitacolo ? fus : abi, Mat::fusoliera, prima, q, 0.011, 0.011, 6, false), prima = q; }
        // lo sportello ovale per arrivare al motore, coi suoi galletti, e la presa tonda sopra
        auto ovale = [&](double g, double q) { const double cg_ = std::cos(g), sg = std::sin(g), e = 2 / 2.6; return fuori(0.400 + q * 0.148 * std::copysign(std::pow(std::abs(cg_), e), cg_), -0.115 + q * 0.178 * std::copysign(std::pow(std::abs(sg), e), sg), l); };
        for (int i = 0; i < 26; ++i) m.tubo(fus, Mat::cofano, ovale(2 * PI * i / 26, 1), ovale(2 * PI * (i + 1) / 26, 1), 0.0050, 0.0050, 5, false);
        for (int i = 0; i < 8; ++i) m.ellissoide(fus, Mat::metallo, ovale(PI / 4 * i + 0.2, 0.90), {0.009, 0.005, 0.009}, 7, 5);
        const V3 b = fuori(0.410, 0.160, l);
        m.tubo(fus, Mat::cofano, b - Y * (l * 0.012), b + Y * (l * 0.010), 0.036, 0.034, 16), m.tubo(fus, Mat::metallo, b + Y * (l * 0.009), b + Y * (l * 0.013), 0.012, 0.010, 8);
        // le aste degli alettoni: salgono dal dorso, girano in un cerchio di ferro sopra l'ala e finiscono nei tubi di torsione
        const double y = 0.215, xo = w.x_attacco - 0.735 * w.corda;
        const V3 giu{0.040, l * 0.200, dorso(0.040, 0.200) - 0.02}, su{xo + 0.115, l * y, pelle(xo + 0.115, y) - 0.02};
        m.tubo(ce, Mat::metallo, giu, su, 0.0085, 0.0085, 7);
        const V3 o{xo + 0.028, l * y, pelle(xo + 0.028, y) + 0.022};
        for (int i = 0; i < 18; ++i) { const double g = PI * i / 9, h = PI * (i + 1) / 9; m.tubo(ce, Mat::metallo, o + V3{0.062 * std::cos(g), 0, 0.050 * std::sin(g)}, o + V3{0.062 * std::cos(h), 0, 0.050 * std::sin(h)}, 0.0075, 0.0075, 6, false); }
        m.tubo(ce, Mat::metallo, o - X * 0.060, {xo - 0.030, l * (y + 0.03), pelle(xo - 0.030, y + 0.03)}, 0.0070, 0.0070, 6);
    }
    // la mitragliatrice: la cassetta a sinistra, il nastro che entra, lo scivolo del nastro vuoto a destra
    const auto& g = s.armi[0];
    const int arma = a.trova(g.nome);
    m.scatola(arma, Mat::metallo, {g.x - 0.09, 0.055, g.z - 0.055}, X, unita(V3{0, 1, -0.55}), unita(V3{0, 0.55, 1}), {0.052, 0.115, 0.008});
    m.scatola(arma, Mat::metallo, {g.x - 0.09, -0.235, g.z - 0.075}, X, unita(V3{0, -1, -0.75}), unita(V3{0, -0.75, 1}), {0.056, 0.085, 0.007});
    for (int j = 0; j < 7; ++j) m.scatola(arma, Mat::cuoio, {g.x - 0.09, -0.052 + 0.024 * j, g.z - 0.010 - 0.012 * j}, X, Y, Z, {0.036, 0.0095, 0.012});
    for (double x : {g.x + 0.10, g.x - 0.24}) for (int l : {1, -1}) m.tubo(arma, Mat::metallo, {x, g.y + l * 0.022, g.z - 0.045}, {x, g.y + l * 0.055, dorso(x, g.y + l * 0.055)}, 0.0095, 0.0095, 7);
    // i tappi: l'olio dietro il cofano, la benzina subito dopo [M]
    m.tubo(a.trova("cofano"), Mat::metallo, {0.768, 0.095, 0.530}, {0.768, 0.095, 0.556}, 0.034, 0.032, 14), m.tubo(fus, Mat::metallo, {0.593, 0.062, dorso(0.593, 0.062) - 0.01}, {0.593, 0.062, dorso(0.593, 0.062) + 0.018}, 0.034, 0.032, 14);
    // la croce di fili fra i ritti davanti; la staffa per salire, solo a sinistra
    const auto cap = [&](int l) { const auto& p = a.parti[static_cast<std::size_t>(a.trova(std::string("montante di cabana anteriore") + (l > 0 ? " sinistro" : " destro")))]; return std::pair{p.cg - p.az * p.semi.z, p.cg + p.az * p.semi.z}; };
    const auto sx = cap(1), dx = cap(-1);
    m.tubo(fus, Mat::metallo, sx.first, dx.second, 0.0028, 0.0028, 4, false), m.tubo(fus, Mat::metallo, dx.first, sx.second, 0.0028, 0.0028, 4, false);
    const double ys = 0.20, zf = sotto(-0.82, ys);
    m.tubo(abi, Mat::metallo, {-0.745, ys, zf + 0.03}, {-0.750, ys, zf - 0.095}, 0.0075, 0.0075, 6), m.tubo(abi, Mat::metallo, {-0.895, ys, zf + 0.04}, {-0.890, ys, zf - 0.095}, 0.0075, 0.0075, 6), m.tubo(abi, Mat::metallo, {-0.750, ys, zf - 0.095}, {-0.890, ys, zf - 0.095}, 0.0095, 0.0095, 6);
    // l'assale in due pezzi: lo snodo in mezzo sta appeso a un filo che sale fino alla croce del carrello [M]
    const double zx = sotto(s.carrello.x, 0);
    m.tubo(a.trova("asse"), Mat::metallo, {s.carrello.x - 0.03, 0, s.carrello.z_asse}, {s.carrello.x + 0.03, 0, s.carrello.z_asse}, 0.030, 0.030, 12);
    m.tubo(a.trova("asse"), Mat::metallo, {s.carrello.x, 0, s.carrello.z_asse + 0.02}, {s.carrello.x, 0, zx - 0.16}, 0.0032, 0.0032, 4, false);
    if (!s.aggiunta) return;
    // il castelletto della Lewis, tipo N.65: due ritti davanti e un arco dietro, su cui l'arma scorre e si ribalta
    const auto& q = s.armi.back();
    const double xa = q.x + 0.38, xp = q.x - 0.07, zg = q.z - 0.045;
    for (int l : {1, -1}) {
        m.tubo(ce, Mat::metallo, {xa + 0.03, l * 0.105, pelle(xa + 0.03, 0.105)}, {xa, l * 0.022, zg + 0.005}, 0.0105, 0.0105, 8), m.tubo(ce, Mat::metallo, {xa - 0.24, l * 0.105, pelle(xa - 0.24, 0.105)}, {xa, l * 0.022, zg - 0.03}, 0.0080, 0.0080, 7);
        m.scatola(ce, Mat::metallo, {xa + 0.03, l * 0.105, pelle(xa + 0.03, 0.105) + 0.004}, X, Y, Z, {0.030, 0.020, 0.004});
        m.tubo(ce, Mat::metallo, {xp + 0.06, l * 0.085, pelle(xp + 0.06, 0.085)}, {xp, l * 0.030, zg}, 0.0095, 0.0095, 7);
        const double xf = std::max(xp - 0.09, punto_ala(w, 0.085, 1, 0.985, true).x + 0.016), giro = xp - xf;      // il piede di dietro posa sull'orlo, dove comincia l'intaglio
        V3 prima{xf, l * 0.085, pelle(xf, 0.085) - 0.004};
        m.scatola(ce, Mat::metallo, {xf, l * 0.085, pelle(xf, 0.085) + 0.006}, X, Y, Z, {0.014, 0.020, 0.004});
        for (int i = 1; i <= 8; ++i) { const double h = PI / 2 * i / 8; const V3 r{xf + giro * std::sin(h), l * misto(0.085, 0.030, i / 8.0), misto(prima.z, zg, i / 8.0)}; m.tubo(ce, Mat::metallo, prima, r, 0.0085, 0.0085, 6, false), prima = r; }
    }
    m.tubo(ce, Mat::metallo, {xp, -0.045, zg}, {xp, 0.045, zg}, 0.0125, 0.0125, 10);
    m.tubo(ce, Mat::gomma, {q.x - 0.185, 0.012, q.z - 0.055}, {-0.21, 0.05, w.z + 0.06}, 0.0045, 0.0045, 5, false), m.tubo(ce, Mat::gomma, {-0.21, 0.05, w.z + 0.06}, {-0.16, 0.10, 0.56}, 0.0045, 0.0045, 5, false);
}

}  // namespace kots
