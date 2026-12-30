// Il SIA 7B, dove non somiglia a nessun altro: il radiatore nella sola metà alta del muso, il gradino dietro il cofano, le due V strette sulla mezzeria e i quattro puntoni larghi,
// la coda a trapezio col timone a punta, il serbatoio infilato nell'ala a sinistra [misure sulle viste e sul rilievo austro-ungarico, fotografie: dossier 54]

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

void Fabbrica::coda_sia() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, zs = c.z_stabilizzatore, b = c.semiapertura, fuori = 1.37;
    static constexpr double DAVANTI[][2]{{0.0, 1.0}, {0.55, 1.0}, {0.68, 0.97}, {0.80, 0.89}, {0.90, 0.76}, {1.37, 0.0}};      // quanto il bordo sta davanti alla cerniera
    static constexpr double DIETRO[][2]{{0.36, 0.70}, {0.50, 0.745}, {1.30, 0.745}, {1.46, 0.715}, {1.57, 0.62}, {1.64, 0.44}};
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 7, 24, [&](double u, double k) {
                const double y = fuori * k, le = lungo(DAVANTI, y);
                return V3{xc + le * (1 - u), l * y, zs + e * 0.026 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.35 + le)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 6, 34, [&](double u, double k) {      // dentro è tagliato a V perché il timone giri; fuori si allarga fino all'angolo tondo
                const double y0 = misto(0.07, fuori - 0.01, k), y1 = misto(0.36, b, k), fondo = lungo(DIETRO, y1) - 0.026 * std::abs(std::sin(PI * (y1 - 0.36) / 0.256));
                return V3{xc - 0.012 - fondo * u, l * misto(y0, y1, std::pow(u, 0.9)), zs + e * 0.022 * (1 - u) * (1 - 0.7 * std::pow(k, 9))};
            }, su == (l > 0));
        }
        for (double z : {-0.13, 0.13}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.22, zs}, {xc - 0.030, l * 0.22, zs + z}, 0.010, 0.005, 5);
        for (double x : {xc + 0.60, xc + 0.10}) m.tubo(st, Mat::metallo, {x + 0.02, l * taglio(x).w * 0.85, sotto(x, taglio(x).w * 0.8) + 0.03}, {x, l * (x > xc + 0.3 ? 0.62 : 0.86), zs - 0.02}, 0.012, 0.012, 7);      // i puntoni sotto il piano
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2, lunga = 1.12, taglia = 0.47, avanza = 0.55;      // la deriva finisce in piano a 47 centimetri: sopra, quello che sta davanti al ritto gira col timone e lo compensa [M]
    static constexpr double PINNA[][2]{{0.0, 0.0}, {0.18, 0.11}, {0.36, 0.28}, {0.51, 0.455}, {0.53, 0.455}, {1.0, 0.455}};      // dalla radice alla cerniera: altezza sul dorso
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 14, 6, [&](double u, double k) {
            const double x = xt + lunga * (1 - u), piede = taglio(x).su - 0.015;
            return V3{x, l * (0.005 + 0.020 * std::sin(PI * std::clamp(0.06 + 0.50 * u, 0.0, 1.0))) * (1 - 0.5 * std::pow(k, 4)), piede + (lungo(PINNA, u) + 0.015) * k};
        }, l > 0);
        // il timone: in basso segue il ventre, poi un gran giro, due festoni e la punta in alto
        static constexpr double ORLO[][2]{{0.0, 0.05}, {0.10, 0.22}, {0.22, 0.42}, {0.36, 0.61}, {0.50, 0.735}, {0.62, 0.755}, {0.80, 0.815}, {0.90, 0.68}, {1.0, 0.53}}, QUOTA[][2]{{0.0, -0.41}, {0.10, -0.385}, {0.22, -0.30}, {0.36, -0.15}, {0.50, 0.05}, {0.62, 0.22}, {0.80, 0.58}, {0.90, 0.80}, {1.0, 1.01}};
        m.griglia(t, Mat::timone, 7, 34, [&](double u, double k) {
            const double z0 = misto(-0.41, 0.87, k), z1 = lungo(QUOTA, k), incavo = 0.030 * (k > 0.62 && k < 0.80 ? std::sin(PI * (k - 0.62) / 0.18) : k >= 0.80 ? 0.8 * std::sin(PI * (k - 0.80) / 0.20) : 0.0);
            return V3{xt - 0.012 - (lungo(ORLO, k) - incavo) * u, l * 0.020 * (1 - u) * (1 - 0.6 * std::pow(std::abs(2 * k - 1), 8)), misto(z0, z1, u)};
        }, l > 0);
        m.griglia(t, Mat::timone, 8, 6, [&](double u, double k) {      // il becco del compensatore
            const double x = misto(avanza, 0.0, u), alto = 0.87 - (0.87 - taglia - 0.02) * std::pow(x / avanza, 1.45);
            return V3{xt - 0.012 + x, l * 0.018 * (1 - 0.7 * std::pow(x / avanza, 2)) * (1 - 0.5 * std::pow(k, 4)), misto(taglia + 0.012, alto, k)};
        }, l > 0);
        for (double z : {-0.15, 0.26}) m.tubo(t, Mat::metallo, {xt - 0.030, 0, z}, {xt - 0.030, l * 0.14, z}, 0.011, 0.005, 5);
    }
    // il pattino di frassino, sotto un cavalletto di tubo
    const V3 terra{s.x_pattino, 0, s.carrello.z_pattino}, nodo{-5.50, 0, sotto(-5.50, 0) - 0.015}, capo = nodo + unita(nodo - terra) * 0.16;
    m.tubo(pt, Mat::legno, capo, terra, 0.026, 0.018, 8), m.tubo(pt, Mat::metallo, terra + V3{0.06, 0, 0.026}, terra + V3{-0.05, 0, 0.002}, 0.021, 0.013, 8);
    m.tubo(pt, Mat::gomma, nodo - Y * 0.055, nodo + Y * 0.055, 0.028, 0.028, 9);
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, terra + (nodo - terra) * 0.45, {-5.95, l * 0.035, sotto(-5.95, 0.03) + 0.03}, 0.010, 0.010, 7);
}

void Fabbrica::minuzie_sia() {
    const int cad = a.trova("serbatoio a caduta"), ra = a.trova("radiatore"), cof = a.trova("cofano"), po = a.id.fus + 1;
    const double xm = sez.front().x;
    // il muso è una lastra di lamiera; il nido d'ape ne occupa la metà alta, ad arco sotto la gobba, con un incavo per il mozzo; sotto, cinque feritoie
    { const V3 c{xm + 0.012, 0, 0.29}; m.griglia(cof, Mat::cofano, 40, 5, [&](double u, double k) { const V3 p = guscio(xm, u); return c + (p - c) * (0.02 + 0.98 * k) - X * (0.012 * std::pow(k, 6)); }); }
    if (ra >= 0) {
        auto arco = [&](double y) { return 0.52 - 0.11 * std::pow(std::abs(y) / 0.30, 2.4); };
        auto piede = [&](double y) { return std::abs(y) < 0.155 ? 0.02 + std::sqrt(std::max(0.0, 0.155 * 0.155 - y * y)) : 0.02; };
        m.griglia(ra, Mat::radiatore, 24, 8, [&](double u, double k) { const double y = 0.30 * (2 * u - 1); return V3{xm + 0.030, y, misto(piede(y), arco(y), k)}; });
        for (bool alto : {true, false})      // la cornice d'ottone
            m.griglia(ra, Mat::cofano, 30, 2, [&](double u, double k) { const double y = 0.312 * (2 * u - 1), z = alto ? arco(std::clamp(y, -0.30, 0.30)) : piede(y); return V3{xm + 0.034 - 0.024 * k, y, z + (alto ? 1 : -1) * 0.020 * k}; });
        for (int l : {1, -1}) m.scatola(ra, Mat::cofano, {xm + 0.024, l * 0.308, 0.215}, X, Y, Z, {0.014, 0.010, 0.200});
        m.tubo(ra, Mat::metallo, {xm - 0.10, 0, 0.72}, {xm - 0.10, 0, 0.785}, 0.036, 0.034, 12), m.tubo(ra, Mat::metallo, {xm - 0.10, 0, 0.785}, {xm - 0.10, 0, 0.800}, 0.044, 0.030, 12);      // il tappo, sulla gobba
    }
    for (int k = 0; k < 5; ++k) m.scatola(cof, Mat::metallo, {xm + 0.016, 0, -0.030 - 0.022 * k}, X, Y, Z, {0.007, 0.105, 0.005});
    m.tubo(cof, Mat::metallo, {xm - 0.02, 0, 0.0}, {xm + 0.045, 0, 0.0}, 0.105, 0.085, 16);      // la ghiera dell'albero
    { const double x = 1.18, y = spalla(x, 0.08); m.scatola(cof, Mat::cofano, {x, y + 0.035, 0.08}, X, Y, Z, {0.085, 0.045, 0.060}), m.scatola(cof, Mat::metallo, {x + 0.088, y + 0.035, 0.08}, X, Y, Z, {0.004, 0.036, 0.048}); }      // a sinistra la presa d'aria del carburatore [F: la scatola; S: che cosa fosse]
    m.griglia(cof, Mat::radiatore, 12, 2, [&](double u, double k) { return V3{1.20 + 0.16 * (1 - 2 * k), 0.22 * (2 * u - 1), sotto(1.20, 0.1) - 0.018}; }, true);      // sotto il ventre l'elemento alettato: il radiatore dell'olio [S]
    // i quattro puntoni larghi, dal fianco della fusoliera all'ala alta, a 1,225 metri dalla mezzeria [F]
    const auto& w = s.superiore;
    for (int l : {1, -1})
        for (std::size_t n = 0; n < 2; ++n)
            if (const int k = a.trova(std::string("montante di cabana") + (n ? " posteriore" : " anteriore") + (l > 0 ? " sinistro" : " destro")); k >= 0) {
                const V3 su = punto_ala(w, 1.225, l, w.longheroni[n], false), giu{su.x + (n ? 0.04 : -0.02), l * taglio(su.x).w * 0.985, n ? 0.05 : 0.10}, z = unita(su - giu), y = unita(vett(z, X)), xx = vett(y, z);
                m.griglia(k, Mat::metallo, 8, 2, [&](double u, double q) { return giu + (su - giu) * q + xx * (0.026 * std::cos(2 * PI * u)) + y * (0.012 * std::sin(2 * PI * u)); });
            }
    // il serbatoio a caduta: una losanga di lamiera infilata nell'ala, che sporge un poco sopra e sotto [M]
    if (cad >= 0) {
        const auto& p = a.parti[static_cast<std::size_t>(cad)];
        for (int e : {1, -1})
            m.griglia(cad, Mat::cofano, 28, 5, [&](double u, double k) { const double g = 2 * PI * u, ca = std::cos(g), sa = std::sin(g), r = std::sqrt(k); return p.cg + V3{p.semi.x * r * std::copysign(std::pow(std::abs(ca), 0.55), ca), p.semi.y * r * std::copysign(std::pow(std::abs(sa), 0.55), sa), e * (p.semi.z + 0.022) * std::sqrt(std::max(0.0, 1 - std::pow(r, 5)))}; }, e < 0);
        m.tubo(cad, Mat::metallo, p.cg + V3{p.semi.x - 0.12, 0, p.semi.z}, p.cg + V3{p.semi.x - 0.12, 0, p.semi.z + 0.045}, 0.030, 0.027, 10);
        const V3 a0 = p.cg + V3{0.10, -0.10, -p.semi.z}, a1{0.30, 0.30, 0.70};
        m.tubo(cad, Mat::metallo, a0, a1, 0.008, 0.008, 6);
    }
    // il parabrezza: una celluloide bassa e curva in cima al gradino
    m.griglia(a.id.fus, Mat::vetro, 12, 3, [&](double u, double k) {
        const double g = PI * (u - 0.5) * 0.92, y = 0.21 * std::sin(g), x = -0.045 + 0.11 * std::cos(g) - 0.07 * k, t = taglio(x).su, w_ = std::max(0.02, taglio(x).w);
        const double piede = t - 0.12 * std::pow(std::abs(y) / w_, 2);
        return V3{x, y * (1 - 0.15 * k), piede - 0.03 + 0.20 * k * std::sqrt(std::max(0.0, 1 - 0.75 * std::pow(std::abs(2 * u - 1), 3)))};
    });
    // il treppiede dell'arma sull'ala è in interni(); qui l'orlo imbottito fra i due posti, e la staffa per salire
    for (int l : {1, -1}) m.tubo(po, Mat::metallo, {-1.62, l * 0.30, sotto(-1.62, 0.30) + 0.02}, {-1.62, l * 0.30, sotto(-1.62, 0.30) - 0.11}, 0.008, 0.008, 6), m.tubo(po, Mat::metallo, {-1.80, l * 0.30, sotto(-1.80, 0.30) + 0.02}, {-1.80, l * 0.30, sotto(-1.62, 0.30) - 0.11}, 0.008, 0.008, 6), m.tubo(po, Mat::metallo, {-1.62, l * 0.30, sotto(-1.62, 0.30) - 0.11}, {-1.80, l * 0.30, sotto(-1.62, 0.30) - 0.11}, 0.010, 0.010, 6);
}

}  // namespace kots
