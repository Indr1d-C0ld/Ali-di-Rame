// Lo SVA 5, dove non somiglia a nessun altro: la coda a cuore, la deriva a triangolo col timone alto, i puntoni di tubo al posto dei tiranti,
// il parabrezza sfaccettato, il poggiatesta, lo stabilizzatore puntellato sopra e sotto [misure sul disegno in tre viste e fotografie: dossier 44]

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

void Fabbrica::coda_sva() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, zs = c.z_stabilizzatore, b = c.semiapertura;
    static constexpr double DAVANTI[][2]{{0.0, 1.10}, {0.14, 1.09}, {0.34, 1.02}, {0.56, 0.88}, {0.78, 0.69}, {0.98, 0.47}, {1.14, 0.27}, {1.27, 0.09}, {1.34, 0.0}};      // il bordo davanti: le due metà di un cuore
    static constexpr double DIETRO[][2]{{0.13, 0.36}, {0.24, 0.52}, {0.42, 0.61}, {0.62, 0.63}, {0.82, 0.59}, {1.02, 0.49}, {1.18, 0.35}, {1.30, 0.17}, {1.36, 0.03}};
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 7, 20, [&](double u, double k) {
                const double y = (b - 0.02) * k, le = lungo(DAVANTI, y);
                return V3{xc + le * (1 - u), l * y, zs + e * 0.024 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.30 + le)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 6, 32, [&](double u, double k) {      // dentro è tagliato di sbieco, perché il timone giri
                const double y0 = misto(0.045, b - 0.02, k), y1 = misto(0.13, b, k), fondo = lungo(DIETRO, y1) - 0.022 * std::abs(std::sin(PI * (y1 - 0.13) / 0.205));
                return V3{xc - 0.012 - fondo * u, l * misto(y0, y1, u), zs + e * 0.020 * (1 - u) * (1 - 0.7 * std::pow(k, 9))};
            }, su == (l > 0));
        }
        for (double z : {-0.12, 0.12}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.52, zs}, {xc - 0.030, l * 0.52, zs + z}, 0.010, 0.005, 5);
        for (double x : {xc + 0.62, xc + 0.10}) {            // due puntoni sotto, dalla punta della pancia; uno sopra, dalla deriva
            const double y = x > xc + 0.4 ? 0.62 : 0.80;
            m.tubo(st, Mat::metallo, {x + 0.02, l * 0.015, sotto(x, 0) + 0.06}, {x, l * y, zs - 0.018}, 0.011, 0.011, 7);
        }
        m.tubo(st, Mat::metallo, {xc + 0.02, l * 0.015, zs + 0.60}, {xc + 0.08, l * 0.80, zs + 0.018}, 0.010, 0.010, 7);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2, lunga = 1.24;
    static constexpr double PINNA[][2]{{0.0, 0.0}, {0.10, 0.030}, {0.30, 0.185}, {0.55, 0.420}, {0.80, 0.685}, {1.0, 0.905}};      // dalla radice alla cerniera: altezza sul dorso
    static constexpr double ORLO[][2]{{0.0, 0.10}, {0.08, 0.30}, {0.18, 0.455}, {0.32, 0.575}, {0.48, 0.640}, {0.64, 0.640}, {0.80, 0.560}, {0.92, 0.400}, {1.0, 0.200}}, QUOTA[][2]{{0.0, -0.30}, {0.08, -0.265}, {0.18, -0.16}, {0.32, 0.03}, {0.48, 0.29}, {0.64, 0.58}, {0.80, 0.86}, {0.92, 1.06}, {1.0, 1.16}};
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 14, 6, [&](double u, double k) {
            const double x = xt + lunga * (1 - u), piede = taglio(x).su - 0.015;
            return V3{x, l * (0.005 + 0.022 * std::sin(PI * std::clamp(0.06 + 0.50 * u, 0.0, 1.0))) * (1 - 0.7 * std::pow(k, 4)), piede + (lungo(PINNA, u) + 0.015) * k};
        }, l > 0);
        m.griglia(t, Mat::timone, 7, 30, [&](double u, double k) {
            const double fuori = lungo(ORLO, k) - 0.016 * std::abs(std::sin(PI * k * 6)), z0 = misto(-0.285, 0.985, k), z1 = lungo(QUOTA, k);
            return V3{xt - 0.012 - fuori * u, l * 0.020 * (1 - u) * (1 - 0.6 * std::pow(std::abs(2 * k - 1), 8)), misto(z0, z1, u)};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.030, 0, 0.30}, {xt - 0.030, l * 0.14, 0.30}, 0.011, 0.005, 5);
    }
    // il pattino: una balestra di frassino curva, tenuta da una piccola piramide di tubo
    const V3 terra{s.x_pattino, 0, s.carrello.z_pattino}, testa{s.x_pattino + 0.42, 0, -0.33};
    m.griglia(pt, Mat::legno, 8, 9, [&](double u, double k) {
        const V3 o = testa + (terra - testa) * k + V3{0, 0, -0.045 * std::sin(PI * k)};
        const double g = 2 * PI * u;
        return o + V3{0.012 * std::sin(g), 0.026 * std::cos(g), 0.017 * std::sin(g)};
    });
    m.tubo(pt, Mat::metallo, terra + V3{0.06, 0, 0.018}, terra + V3{-0.05, 0, 0.0}, 0.021, 0.013, 8);
    const V3 nodo = testa + (terra - testa) * 0.55 + V3{0, 0, -0.035};
    m.tubo(pt, Mat::gomma, nodo - Y * 0.045, nodo + Y * 0.045, 0.026, 0.026, 9);
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, nodo + Y * (l * 0.040), {nodo.x - 0.05, l * 0.03, sotto(nodo.x - 0.05, 0) + 0.05}, 0.010, 0.010, 6);
}

void Fabbrica::minuzie_sva() {
    const int po = a.id.fus + 1, cof = a.trova("cofano");
    // i puntoni: tubo d'acciaio profilato, dal fianco alla testa della W. Uno piegato non regge più, e non si disegna
    for (std::size_t i = 0; i < a.cavi.size(); ++i) {
        const auto& c = a.cavi[i];
        if (!c.asta || c.tipo != Fune::volo) continue;
        const std::size_t t0 = m.t.size();
        V3 giu = c.punti.front(), su = c.punti.back();
        giu.y = c.lato * (spalla(giu.x, giu.z) - 0.01);
        const V3 z = unita(su - giu), y = unita(vett(z, X)), x = vett(y, z);
        m.griglia(a.id.fus, Mat::metallo, 8, 2, [&](double u, double q) { return giu + (su - giu) * q + x * (0.029 * std::cos(2 * PI * u)) + y * (0.0125 * std::sin(2 * PI * u)); });
        for (std::size_t w = t0; w < m.t.size(); ++w) m.t[w].chi = static_cast<std::int16_t>(PUNTONE - static_cast<int>(i));
        m.ellissoide(a.id.fus, Mat::cofano, giu + z * 0.02, {0.085, 0.035, 0.050}, 10, 7);      // la scarpetta di lamiera che carena l'attacco [M]
    }
    // il parabrezza: tre lastre in una cornice sottile d'acciaio
    const double xv = s.fusoliera.x_abitacolo - 0.13;
    const V3 giu[]{{xv - 0.16, 0.235, 0}, {xv + 0.04, 0.115, 0}, {xv + 0.04, -0.115, 0}, {xv - 0.16, -0.235, 0}};
    V3 g[4], h[4];
    for (int i = 0; i < 4; ++i) {
        const Sezione q = taglio(giu[i].x);
        double z = q.su;
        while (z > 0.2 && spalla(giu[i].x, z) < std::abs(giu[i].y)) z -= 0.004;
        g[i] = {giu[i].x, giu[i].y, z - 0.01}, h[i] = g[i] + V3{-0.085, -0.13 * giu[i].y, i % 3 ? 0.205 : 0.125};
    }
    for (int i = 0; i < 3; ++i) m.griglia(a.id.fus, Mat::vetro, 2, 2, [&](double u, double k) { return (g[i] * (1 - u) + g[i + 1] * u) * (1 - k) + (h[i] * (1 - u) + h[i + 1] * u) * k; });
    for (int i = 0; i < 4; ++i) {
        m.tubo(a.id.fus, Mat::metallo, g[i], h[i], 0.0036, 0.0036, 6);
        if (i < 3) m.tubo(a.id.fus, Mat::metallo, h[i], h[i + 1], 0.0036, 0.0036, 6);
    }
    // il poggiatesta: una gobba che si assottiglia all'indietro
    m.griglia(po, Mat::fusoliera, 14, 12, [&](double u, double k) {
        const double x = misto(-1.885, -2.95, k), g_ = PI * u, w = 0.150 * (1 - 0.80 * k), alto = 0.155 * std::pow(1 - k, 1.25), base = taglio(x).su - 0.035;
        return V3{x + (k < 0.01 ? 0.02 * std::sin(g_) : 0.0), w * std::cos(g_), base + (alto + 0.035) * std::sin(g_)};
    });
    m.griglia(po, Mat::cuoio, 14, 2, [&](double u, double k) { const double g_ = PI * u; return V3{-1.878 + 0.02 * (1 - k), (0.150 * k + 0.002) * std::cos(g_), taglio(-1.885).su - 0.035 + 0.190 * k * std::sin(g_)}; }, true);
    // le due cabane a V si chiudono sulla mezzeria: una piastra per nodo, e la crociera di filo
    const auto& w = s.superiore;
    for (std::size_t t = 0; t < 2; ++t) { const double x = w.x_attacco - w.longheroni[t] * w.corda; m.scatola(a.id.centro, Mat::metallo, {x, 0, punto_ala(w, 0.0, 1, w.longheroni[t], false).z - 0.012}, X, Y, Z, {0.045, 0.055, 0.014}); }
    for (int l : {1, -1}) m.tubo(po, Mat::metallo, {0.38, l * 0.37, 0.42}, {w.x_attacco - w.longheroni[1] * w.corda, l * 0.03, w.z - 0.06}, 0.0045, 0.0045, 4, false);
    // il tubo dell'acqua, dal tappo del radiatore al bordo d'attacco; la pompa dell'aria con l'elichetta sulla gamba sinistra
    m.tubo(a.trova("radiatore"), Mat::metallo, {1.50, 0.06, taglio(1.5).su - 0.02}, punto_ala(w, 0.06, 1, 0.03, false), 0.013, 0.013, 7);
    { const V3 c{0.86, 0.50, -0.86}; m.ellissoide(cof, Mat::metallo, c, {0.075, 0.034, 0.034}, 10, 7), m.tubo(cof, Mat::legno, c + V3{0.08, 0, -0.085}, c + V3{0.08, 0, 0.085}, 0.009, 0.009, 6), m.tubo(cof, Mat::metallo, c, {c.x - 0.04, 0.38, -0.60}, 0.010, 0.010, 6); }
}

}  // namespace kots
