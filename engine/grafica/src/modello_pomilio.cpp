// Il Pomilio PE, dove non somiglia a nessun altro: la coda larga e a festoni, una pinna sopra e una sotto, le due cassette della benzina posate sull'ala,
// il tubo dell'acqua che dal muso sale al piano centrale, il vetro in cima alla gobba [misure sul disegno in tre viste e fotografie: dossier 40]

#include "fabbrica.hpp"

namespace kots {

namespace {
const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
template <std::size_t N> double lungo(const double (&t)[N][2], double k) {       // una spezzata: in ingresso la prima colonna, che cresce
    if (k <= t[0][0]) return t[0][1];
    for (std::size_t i = 1; i < N; ++i) if (k <= t[i][0]) return misto(t[i - 1][1], t[i][1], (k - t[i - 1][0]) / (t[i][0] - t[i - 1][0]));
    return t[N - 1][1];
}
}  // namespace

void Fabbrica::coda_pomilio() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, zs = c.z_stabilizzatore;
    static constexpr double DAVANTI[][2]{{0.0, 1.335}, {0.26, 1.335}, {0.42, 1.295}, {0.54, 1.220}, {1.41, 0.020}, {1.44, 0.0}};      // quanto il bordo sta davanti alla cerniera
    static constexpr double DIETRO[][2]{{0.35, 0.625}, {0.50, 0.700}, {0.72, 0.770}, {0.94, 0.785}, {1.16, 0.775}, {1.38, 0.720}, {1.60, 0.620}, {1.80, 0.480}};
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 7, 22, [&](double u, double k) {
                const double y = 1.435 * k, le = lungo(DAVANTI, y);
                return V3{xc + le * (1 - u), l * y, zs + e * 0.026 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.35 + le)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 6, 40, [&](double u, double k) {      // dentro è tagliato di sbieco perché il timone giri; fuori le punte sporgono oltre lo stabilizzatore
                const double y0 = misto(0.05, 1.43, k), y1 = misto(0.35, c.semiapertura, k), fondo = lungo(DIETRO, y1) - 0.038 * std::abs(std::sin(PI * (y1 - 0.35) / 0.2417));
                return V3{xc - 0.012 - fondo * u, l * misto(y0, y1, u), zs + e * 0.022 * (1 - u) * (1 - 0.7 * std::pow(k, 9))};
            }, su == (l > 0));
        }
        for (double z : {-0.13, 0.13}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.72, zs}, {xc - 0.030, l * 0.72, zs + z}, 0.010, 0.005, 5);
        const double xp = xc + 0.42;                         // il puntone sotto il piano
        m.tubo(st, Mat::metallo, {xp + 0.04, l * taglio(xp).w * 0.85, sotto(xp, taglio(xp).w * 0.8) + 0.02}, {xp, l * 0.74, zs - 0.02}, 0.012, 0.012, 7);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2, lunga = 1.29;
    static constexpr double PINNA[][2]{{0.0, 0.0}, {0.025, 0.11}, {0.09, 0.20}, {0.225, 0.285}, {1.0, 0.665}};     // dalla radice alla cerniera: altezza sul dorso
    static constexpr double ORLO[][2]{{0.0, 0.385}, {0.18, 0.575}, {0.36, 0.790}, {0.52, 0.870}, {0.70, 0.905}, {0.86, 0.835}, {1.0, 0.700}}, QUOTA[][2]{{0.0, 0.02}, {0.18, 0.18}, {0.36, 0.34}, {0.52, 0.53}, {0.70, 0.78}, {0.86, 1.04}, {1.0, 1.27}};
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 14, 6, [&](double u, double k) {
            const double x = xt + lunga * (1 - u), piede = taglio(x).su - 0.015;
            return V3{x, l * (0.005 + 0.022 * std::sin(PI * std::clamp(0.06 + 0.50 * u, 0.0, 1.0))) * (1 - 0.7 * std::pow(k, 4)), piede + (lungo(PINNA, u) + 0.015) * k};
        }, l > 0);
        m.griglia(t, Mat::timone, 7, 36, [&](double u, double k) {
            const double spicchio = 0.030 * std::abs(std::sin(PI * k * 6)), fuori = lungo(ORLO, k) - spicchio, z0 = misto(-0.02, 1.045, k), z1 = lungo(QUOTA, k);
            return V3{xt - 0.012 - fuori * u, l * 0.020 * (1 - u) * (1 - 0.6 * std::pow(std::abs(2 * k - 1), 8)), misto(z0, z1, u)};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.030, 0, 0.56}, {xt - 0.030, l * 0.15, 0.56}, 0.011, 0.005, 5);
    }
    // la pinna di sotto, di compensato: tiene la coda in rotta e porta il pattino
    static constexpr double CHIGLIA[][2]{{0.0, 0.0}, {0.08, 0.075}, {0.17, 0.135}, {0.50, 0.225}, {0.76, 0.250}, {0.93, 0.145}, {1.0, 0.010}};
    for (int l : {1, -1})
        m.griglia(a.id.fus + 3, Mat::fusoliera, 26, 6, [&](double u, double k) {
            const double x = misto(-4.16, -5.50, u), su = sotto(x, 0) + 0.03;
            return V3{x, l * 0.045 * std::pow(std::max(0.0, std::sin(PI * (0.03 + 0.94 * u))), 0.6) * (1 - 0.75 * k * k), su - (lungo(CHIGLIA, u) + 0.03) * k};
        }, l < 0);
    const V3 terra{s.x_pattino, 0, s.carrello.z_pattino}, nodo{-5.17, 0, -0.385}, capo = nodo + unita(nodo - terra) * 0.10;
    m.tubo(pt, Mat::legno, capo, terra, 0.026, 0.018, 8), m.tubo(pt, Mat::metallo, terra + V3{0.07, 0, 0.030}, terra + V3{-0.05, 0, 0.002}, 0.021, 0.013, 8);
    m.tubo(pt, Mat::gomma, nodo - Y * 0.060, nodo + Y * 0.060, 0.030, 0.030, 9);
    for (int l : {1, -1})
        for (double x : {-4.70, -5.46}) m.tubo(pt, Mat::metallo, {x, l * taglio(x).w * 0.9, sotto(x, taglio(x).w * 0.85) + 0.02}, nodo + Y * (l * 0.055), 0.011, 0.011, 7);
}

void Fabbrica::minuzie_pomilio() {
    const int cad = a.trova("serbatoio a caduta"), po = a.id.fus + 1, ra = a.trova("radiatore"), cof = a.trova("cofano");
    if (cad >= 0) {                    // due cassette piatte di lamiera, col tappo, legate al piano centrale; in mezzo passa la canna dell'arma
        const auto& p = a.parti[static_cast<std::size_t>(cad)];
        for (int l : {1, -1}) {
            const V3 c = p.cg + Y * (l * 0.285);
            m.scatola(cad, Mat::cofano, c, X, Y, Z, {p.semi.x, 0.185, p.semi.z});
            for (double x : {-0.26, 0.26}) m.scatola(cad, Mat::metallo, c + X * x, X, Y, Z, {0.014, 0.188, p.semi.z + 0.003});
            m.tubo(cad, Mat::metallo, c + V3{p.semi.x - 0.07, 0, p.semi.z}, c + V3{p.semi.x - 0.07, 0, p.semi.z + 0.028}, 0.030, 0.027, 10);
        }
        // la benzina scende dal bordo d'uscita lungo la cabana di dietro
        const V3 a0 = p.cg + V3{-0.10, 0.16, -0.09}, a1{-0.20, 0.17, 1.14}, a2{-0.62, 0.20, 1.02}, a3{-0.66, 0.30, 0.66};
        m.tubo(cad, Mat::metallo, a0, a1, 0.008, 0.008, 6), m.tubo(cad, Mat::metallo, a1, a2, 0.008, 0.008, 6), m.tubo(cad, Mat::metallo, a2, a3, 0.008, 0.008, 6);
    }
    // dal tappo del radiatore il tubo di sfogo sale dritto al bordo d'attacco
    if (ra >= 0) { const V3 giu{1.81, 0, 0.80}, su = punto_ala(s.superiore, 0.0, 1, 0.02, true); m.tubo(ra, Mat::metallo, giu, su + V3{0.02, 0, 0.01}, 0.012, 0.012, 7); }
    // il parabrezza: una celluloide curva sull'orlo della gobba
    m.griglia(a.id.fus, Mat::vetro, 12, 3, [&](double u, double k) {
        const double g = PI * (u - 0.5) * 0.92, y = 0.23 * std::sin(g), x = -0.885 + 0.075 * std::cos(g) - 0.07 * k, piede = std::min(taglio(x).su, 0.37 + 0.36 * (1 - std::abs(y) / taglio(x).w) / 0.62);
        return V3{x, y * (1 - 0.18 * k), piede - 0.02 + 0.20 * k * std::sqrt(std::max(0.0, 1 - 0.75 * std::pow(std::abs(2 * u - 1), 3)))};
    });
    // il collare che porta il cerchio
    for (const auto& w : a.armi)
        if (w.mobile)
            m.griglia(po, Mat::fusoliera, 40, 3, [&](double u, double k) {
                const double g = 2 * PI * u, R = w.raggio - 0.005, x = w.perno.x + R * std::cos(g), y = R * std::sin(g), z = w.perno.z - 0.165;
                const Sezione q = taglio(x);
                const double h = 0.5 * (q.su - q.giu), giu = 0.5 * (q.su + q.giu) + h * std::pow(std::max(0.0, 1 - std::pow(std::min(0.98, std::abs(y) / q.w), q.n)), 1 / q.n) - 0.01;
                return V3{x, std::copysign(std::min(std::abs(y), 0.975 * q.w), y), misto(z, std::min(z, giu), k)};
            }, true);
    // sul fianco sinistro del muso la pompa dell'aria con la sua elichetta [M: una sporgenza a 1,2 metri; che cosa fosse è S]
    { const double x = 1.16, y = taglio(x).w; m.ellissoide(cof, Mat::cofano, {x, y + 0.03, 0.10}, {0.085, 0.045, 0.050}, 10, 7), m.tubo(cof, Mat::legno, {x + 0.095, y + 0.045, 0.01}, {x + 0.095, y + 0.045, 0.19}, 0.010, 0.010, 6); }
    // la botola della macchina fotografica e le due finestre tonde sotto la pancia le disegna la vernice
}

}  // namespace kots
