// Il Phönix C.I, dove non somiglia a nessun altro: la fusoliera alta che finisce a lama, il piano di coda a cuore posato in cima, nessuna deriva, il timone a virgola col bordo a spicchi,
// il collare del cerchio di Priesel che fa corpo col dorso [misure sul disegno in tre viste e fotografie: dossier 27]

#include "fabbrica.hpp"

namespace kots {

void Fabbrica::coda_phonix_c() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore, xp = s.x_punta;
    // mezzo cuore: la punta è tonda, poi il bordo scappa via e si raddrizza verso la cerniera
    auto davanti = [&](double y) { const double k = y / (0.97 * b); return xc + (xp - xc) * std::pow(std::max(0.0, 1 - std::pow(k, 2.0)), 0.62); };
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 10, 18, [&](double u, double q) {
                const double k = std::sin(0.5 * PI * q), y = 0.97 * b * k, le = davanti(y);                     // infittito verso l'estremità, dove il bordo gira
                return V3{misto(le, xc, u), l * y, zs + e * 0.028 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.30 + 0.6 * (le - xc))};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 5, 26, [&](double u, double k) {       // sei centine, e fra l'una e l'altra il filo tira dentro il bordo; verso il timone è tagliato di sbieco
                const double y0 = misto(0.055, 0.32, u), y1 = b * (0.975 + 0.025 * std::sin(PI * std::min(1.0, u + 0.2))), y = misto(y0, y1, k), g = std::max(0.0, (y / b - 0.80) / 0.20);
                const double fondo = 0.58 * (1 - 0.45 * g * g * g) - 0.030 * std::abs(std::sin(PI * (y - 0.32) / 0.24));
                return V3{xc - 0.012 - fondo * u, l * y, zs + e * 0.021 * (1 - u)};
            }, su == (l > 0));
        }
        m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.26, zs - 0.12}, {xc - 0.030, l * 0.26, zs + 0.12}, 0.008, 0.008, 5);
        const V3 piano{xc + 0.12, l * 0.80, zs - 0.02}, piede = entra(V3{xc + 0.30, l * taglio(xc + 0.30).w, 0.18}, {0, -1.0 * l, 0});        // un puntone per parte, da sotto
        m.tubo(st, Mat::metallo, piede, piano, 0.013, 0.013, 7);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2, basso = 0.02, alto = 1.24;
    m.tubo(d, Mat::metallo, {xt + 0.01, 0, basso + 0.02}, {xt + 0.01, 0, zs + 0.06}, 0.017, 0.014, 8);           // non c'è deriva: solo l'asse, in fondo alla lama
    // il profilo dietro, spigolo per spigolo dove arrivano le centine; fra l'uno e l'altro il bordo rientra [M]
    static constexpr double DIETRO[9][2]{{0.02, 0.10}, {0.12, 0.27}, {0.28, 0.45}, {0.48, 0.57}, {0.69, 0.62}, {0.88, 0.56}, {1.05, 0.44}, {1.17, 0.27}, {1.24, 0.02}};
    auto bordo = [&](double z) {
        for (int i = 0; i < 8; ++i) if (z <= DIETRO[i + 1][0] || i == 7) { const double k = std::clamp((z - DIETRO[i][0]) / (DIETRO[i + 1][0] - DIETRO[i][0]), 0.0, 1.0); return misto(DIETRO[i][1], DIETRO[i + 1][1], k) - 0.018 * std::sin(PI * k); }
        return 0.0;
    };
    for (int l : {1, -1}) {
        m.griglia(t, Mat::timone, 9, 40, [&](double u, double k) {
            const double z = misto(basso, alto, k), w = (z - 1.045) / 0.185, becco = z > zs + 0.05 ? 0.32 * std::sqrt(std::max(0.0, 1 - w * w)) : 0.0;      // la virgola, davanti all'asse e sopra la coda
            return V3{xt - 0.012 + becco - (bordo(z) + becco) * u, l * 0.020 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(0.10 + 0.90 * u, 0.0, 1.0)))), z};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.040, 0, 0.46}, {xt - 0.040, l * 0.14, 0.46}, 0.011, 0.005, 5);
    }
    const double xf = s.x_pattino;
    const V3 terra{xf, 0, s.carrello.z_pattino}, perno{xf + 0.68, 0, sotto(xf + 0.68, 0) + 0.04}, meta = perno + (terra - perno) * 0.58;
    m.tubo(pt, Mat::legno, perno, meta, 0.026, 0.023, 8), m.tubo(pt, Mat::legno, meta, terra, 0.023, 0.016, 8), m.tubo(pt, Mat::metallo, terra + V3{0.07, 0, 0.026}, terra + V3{-0.06, 0, 0.004}, 0.021, 0.013, 8);
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, meta, entra(V3{xf + 0.24, l * 0.03, sotto(xf + 0.24, 0.02) - 0.02}, {0, 0, 1}), 0.010, 0.010, 6);
}

// Il collare che sale dal dorso al cerchio, e quello che sta appeso ai fianchi
void Fabbrica::minuzie_phonix_c() {
    const int po = a.id.fus + 1, cof = a.trova("cofano");
    const Arma* w = nullptr;
    for (const auto& q : a.armi) if (q.mobile) w = &q;
    if (w) {
        const double R = w->raggio, xo = w->perno.x, zr = w->perno.z - 0.100;
        auto piede = [&](double g) {                         // dove il collare tocca la pelle: davanti e dietro è lungo, di fianco scende sotto lo spigolo
            const double cg = std::cos(g), sg = std::sin(g), x = xo + (R + (cg > 0 ? 0.20 : 0.34) * std::abs(cg)) * cg;
            const Sezione z = taglio(x);
            const double y = std::min(0.955 * z.w, (R + 0.02) * std::abs(sg)), h = 0.5 * (z.su - z.giu);
            return V3{x, std::copysign(y, sg), 0.5 * (z.su + z.giu) + h * std::pow(std::max(0.0, 1 - std::pow(y / z.w, z.n)), 1 / z.n) - 0.006};
        };
        m.griglia(po, Mat::fusoliera, 44, 6, [&](double u, double k) {
            const double g = 2 * PI * u;
            const V3 su{xo + (R - 0.004) * std::cos(g), (R - 0.004) * std::sin(g), zr - 0.012}, giu = piede(g);
            V3 p = su + (giu - su) * k;
            p.z -= 0.35 * (su.z - giu.z) * std::sin(PI * k) * std::abs(std::cos(g));      // davanti e dietro è una sella, non un cono
            return p;
        }, true);
        for (int g = 0; g < 10; ++g) { const double q = 2 * PI * (g + 0.5) / 10; m.tubo(po, Mat::metallo, {xo + R * std::cos(q), R * std::sin(q), zr - 0.004}, {xo + R * std::cos(q), R * std::sin(q), zr - 0.034}, 0.015, 0.015, 8); }      // i rulli
    }
    // sul fianco destro: la bussola nel suo guscio a goccia, e dietro la fila delle cartucce da segnalazione [F: 121.11]
    const V3 bu{-0.24, -(taglio(-0.24).w + 0.012), 0.30};
    m.ellissoide(po, Mat::cofano, bu + V3{0.05, 0, 0}, {0.095, 0.070, 0.082}, 12, 8), m.tubo(po, Mat::cofano, bu + V3{0.04, 0, 0}, bu + V3{-0.17, 0.02, 0}, 0.066, 0.014, 12);
    m.scatola(po, Mat::legno, {-0.59, -(taglio(-0.59).w + 0.014), 0.385}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.165, 0.018, 0.018});
    for (int i = 0; i < 10; ++i) { const double x = -0.45 - 0.032 * i, y = -(taglio(x).w + 0.026); m.tubo(po, Mat::cuoio, {x, y, 0.372}, {x, y, 0.442}, 0.0125, 0.0125, 7); }
    // la presa d'aria sotto la pancia
    { const double x = -1.10, z = sotto(x, 0); m.griglia(po, Mat::cofano, 10, 3, [&](double u, double k) { const double g = PI * u, r = 0.075 * (1 - 0.75 * k); return V3{x + 0.05 - 0.18 * k, r * std::cos(g), z + 0.012 - r * 0.85 * std::sin(g)}; }, true); }
    // il tubo di volata, che esce sul fianco sinistro del muso
    for (const auto& q : a.armi)
        if (!q.mobile) {
            const V3 g = a.parti[static_cast<std::size_t>(q.parte)].cg;
            m.tubo(q.parte, Mat::arma, g + V3{0.60, 0, 0}, {1.76, g.y + 0.01, g.z}, 0.030, 0.032, 10, false), m.tubo(cof, Mat::arma, {1.72, 0.300, g.z}, {1.96, 0.318, g.z}, 0.038, 0.045, 12, false);
        }
}

}  // namespace kots
