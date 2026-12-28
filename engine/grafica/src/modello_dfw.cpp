// Il DFW C.V, dove non somiglia a nessun altro: l'ogiva sul muso tondo, le teste dei cilindri che spuntano dal cofano, il camino davanti all'ala, la fusoliera di compensato che finisce in una lama,
// il piano di coda a cuore posato in cima, l'equilibratore coi becchi di compenso, la deriva bassa a triangolo, l'artiglio in mezzo all'asse [i fatti: dossier 46; di un disegno quotato non disponiamo, le misure sono S]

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

void Fabbrica::coda_dfw() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore, xp = s.x_punta;
    auto davanti = [&](double y) { const double k = y / b; return xc + 0.13 + (xp - xc - 0.13) * std::pow(std::max(0.0, 1 - std::pow(k, 1.55)), 0.72); };      // mezzo cuore; fuori resta posto al becco dell'equilibratore
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        const double dentro_ = 0.835 * b;                    // fin qui arriva lo stabilizzatore: oltre, il becco passa davanti alla cerniera
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 10, 20, [&](double u, double q) {
                const double y = dentro_ * std::sin(0.5 * PI * q), le = davanti(y);
                return V3{misto(le, xc, u), l * y, zs + e * 0.028 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.30 + 0.6 * (le - xc))};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 7, 40, [&](double u, double k) {      // verso il timone è tagliato di sbieco; il filo del bordo rientra fra una centina e l'altra
                const double y0 = misto(0.055, 0.34, u), y = misto(y0, b * (1 + 0.02 * std::sin(PI * u)), k), g = std::clamp((y / b - 0.66) / 0.34, 0.0, 1.0);
                const double fondo = 0.52 * std::sqrt(std::max(0.0, 1 - 0.86 * g * g * g)) - 0.024 * std::abs(std::sin(PI * (y - 0.34) / 0.235)) * (1 - g);
                const double w = std::clamp((y - dentro_ - 0.015) / (b - dentro_), 0.0, 1.0), becco = y > dentro_ + 0.010 ? 0.20 * std::sqrt(std::max(0.0, 1 - w * w * 0.92)) : 0.0;
                return V3{xc - 0.012 + becco - (fondo + becco) * u, l * y, zs + e * 0.021 * (1 - u) * (1 - 0.6 * std::pow(k, 9))};
            }, su == (l > 0));
        }
        for (double z : {-0.13, 0.13}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.42, zs}, {xc - 0.030, l * 0.42, zs + z}, 0.010, 0.005, 5);
        const double xg = xc + 0.30;                          // il puntone da sotto
        m.tubo(st, Mat::metallo, entra(V3{xg + 0.06, l * taglio(xg + 0.06).w, 0.06}, {0, -1.0 * l, 0}), {xg, l * 0.82, zs - 0.02}, 0.013, 0.013, 7);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2;
    static constexpr double PINNA[][2]{{0.0, 0.0}, {0.10, 0.10}, {0.30, 0.22}, {0.65, 0.42}, {0.88, 0.56}, {1.0, 0.61}};        // dalla radice alla cerniera: altezza sul dorso
    static constexpr double ORLO[][2]{{0.0, 0.05}, {0.10, 0.26}, {0.24, 0.43}, {0.42, 0.53}, {0.58, 0.55}, {0.74, 0.50}, {0.88, 0.36}, {0.96, 0.20}, {1.0, 0.03}};
    const double basso = -0.02, alto = 1.08;
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 14, 7, [&](double u, double k) {
            const double x = misto(xt + 1.02, xt, u), piede = taglio(x).su - 0.015;
            return V3{x, l * (0.005 + 0.022 * std::sin(PI * std::clamp(0.06 + 0.50 * u, 0.0, 1.0))) * (1 - 0.7 * std::pow(k, 4)), piede + (lungo(PINNA, u) + 0.015) * k};
        }, l < 0);
        m.griglia(t, Mat::timone, 7, 36, [&](double u, double k) {
            const double fuori = lungo(ORLO, k) - 0.018 * std::abs(std::sin(PI * k * 5));
            return V3{xt - 0.012 - fuori * u, l * 0.020 * (1 - u) * (1 - 0.6 * std::pow(std::abs(2 * k - 1), 8)), misto(basso, alto, k)};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.030, 0, 0.26}, {xt - 0.030, l * 0.15, 0.26}, 0.011, 0.005, 5);
    }
    const V3 terra{s.x_pattino, 0, s.carrello.z_pattino}, perno{s.x_pattino + 0.60, 0, sotto(s.x_pattino + 0.60, 0) + 0.03}, meta = perno + (terra - perno) * 0.60;
    m.tubo(pt, Mat::legno, perno, meta, 0.026, 0.023, 8), m.tubo(pt, Mat::legno, meta, terra, 0.023, 0.016, 8), m.tubo(pt, Mat::metallo, terra + V3{0.07, 0, 0.028}, terra + V3{-0.05, 0, 0.003}, 0.021, 0.013, 8);
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, meta, entra(V3{s.x_pattino + 0.16, l * 0.04, sotto(s.x_pattino + 0.16, 0.03) - 0.02}, {0, 0, 1}), 0.010, 0.010, 6);
}

void Fabbrica::minuzie_dfw() {
    const int cof = a.trova("cofano"), po = a.id.fus + 1, as = a.trova("asse");
    // l'ogiva, tonda e di lamiera, davanti al muso
    const double x0 = sez.front().x + 0.035, r0 = 0.255;
    m.griglia(cof, Mat::ogiva, 28, 9, [&](double u, double k) { const double g = 0.5 * PI * k, f = 2 * PI * u; return V3{x0 + 0.33 * std::sin(g), r0 * std::cos(g) * std::cos(f), -0.01 + r0 * std::cos(g) * std::sin(f)}; }, true);
    // il parabrezza del pilota e l'orlo imbottito
    const double zv = s.z_vetro(), xv = s.fusoliera.x_abitacolo - 0.06;
    m.griglia(a.id.fus, Mat::vetro, 10, 3, [&](double u, double k) { const double g = PI * (u - 0.5) * 0.85, y = 0.22 * std::sin(g), x = xv + 0.07 * std::cos(g) - 0.07 * k; return V3{x, y * (1 - 0.14 * k), std::min(taglio(x).su, zv) - 0.02 + 0.19 * k}; });
    // il collare che porta il cerchio della Parabellum
    for (const auto& w : a.armi)
        if (w.mobile)
            m.griglia(po, Mat::fusoliera, 40, 3, [&](double u, double k) {
                const double g = 2 * PI * u, R = w.raggio - 0.005, x = w.perno.x + R * std::cos(g), y = R * std::sin(g), z = w.perno.z - 0.112;
                const Sezione q = taglio(x);
                const double h = 0.5 * (q.su - q.giu), giu = 0.5 * (q.su + q.giu) + h * std::pow(std::max(0.0, 1 - std::pow(std::min(0.98, std::abs(y) / q.w), q.n)), 1 / q.n) - 0.01;
                return V3{x, std::copysign(std::min(std::abs(y), 0.975 * q.w), y), misto(z, std::min(z, giu), k)};
            }, true);
    // dietro l'osservatore, sul dorso, le cartucce da segnalazione nella loro rastrelliera [F]
    const double xr = s.fusoliera.x_osservatore - 0.60;
    m.scatola(po, Mat::legno, {xr, 0, taglio(xr).su + 0.006}, X, Y, Z, {0.045, 0.19, 0.012});
    for (int i = 0; i < 9; ++i) { const double y = -0.16 + 0.04 * i; m.tubo(po, Mat::cuoio, {xr, y, taglio(xr).su - 0.01}, {xr, y, taglio(xr).su + 0.055}, 0.0135, 0.0135, 8); }
    // due gradini a sinistra: uno sotto l'osservatore, e il secondo sotto la cabina, che è degli Aviatik [F]
    for (double x : {-0.62, -1.50}) {
        const double y = taglio(x).w, z = sotto(x, 0) + 0.10;
        m.tubo(po, Mat::metallo, {x + 0.07, y * 0.93, z}, {x + 0.07, y + 0.05, z - 0.20}, 0.009, 0.009, 6), m.tubo(po, Mat::metallo, {x - 0.07, y * 0.93, z}, {x - 0.07, y + 0.05, z - 0.20}, 0.009, 0.009, 6);
        m.tubo(po, Mat::metallo, {x + 0.075, y + 0.05, z - 0.20}, {x - 0.075, y + 0.05, z - 0.20}, 0.012, 0.012, 6);
    }
    // l'artiglio: una lama di ferro a uncino imperniata sull'asse, col cavo che sale alla cabina
    if (as >= 0) {
        const V3 o{s.carrello.x - 0.03, 0, s.carrello.z_asse};
        m.tubo(as, Mat::metallo, o - Y * 0.050, o + Y * 0.050, 0.034, 0.034, 10);
        m.scatola(as, Mat::metallo, o + V3{-0.15, 0, -0.015}, unita(V3{1, 0, 0.10}), Y, unita(V3{-0.10, 0, 1}), {0.15, 0.020, 0.012});
        m.tubo(as, Mat::metallo, o + V3{-0.29, 0, -0.030}, o + V3{-0.35, 0, -0.145}, 0.019, 0.006, 7);
        m.tubo(as, Mat::metallo, o + V3{-0.24, 0, 0}, {s.fusoliera.x_abitacolo - 0.10, 0.04, sotto(s.fusoliera.x_abitacolo - 0.10, 0.04) + 0.02}, 0.004, 0.004, 4, false);
    }
}

// La Parabellum dell'osservatore, da fuori: sottile, manicotto lungo e traforato, calcio di legno, impugnatura a pistola, il tamburo del nastro a destra [F: dossier 46; misure S]
void Fabbrica::parabellum(int k, V3 o, V3 x, V3 z) {
    const V3 y = vett(z, x);
    auto P = [&](double qx, double qy, double qz) { return o + x * qx + y * qy + z * qz; };
    m.scatola(k, Mat::arma, P(-0.16, 0, 0.048), x, y, z, {0.20, 0.030, 0.052}), m.scatola(k, Mat::arma, P(-0.17, 0, 0.108), x, y, z, {0.15, 0.024, 0.009});
    m.tubo(k, Mat::arma, P(0.04, 0, 0.070), P(0.64, 0, 0.070), 0.030, 0.030, 10), m.tubo(k, Mat::arma, P(0.64, 0, 0.070), P(0.72, 0, 0.070), 0.013, 0.020, 8);
    m.tubo(k, Mat::legno, P(-0.35, 0, 0.040), P(-0.47, 0, 0.018), 0.024, 0.024, 8), m.scatola(k, Mat::legno, P(-0.54, 0, -0.012), unita(x - z * 0.16), y, unita(z + x * 0.16), {0.085, 0.019, 0.050});
    m.scatola(k, Mat::legno, P(-0.325, 0, -0.055), unita(x - z * 0.25), y, unita(z + x * 0.25), {0.020, 0.016, 0.055});
    m.tubo(k, Mat::cofano, P(-0.06, -0.078, -0.016), P(-0.06, -0.158, -0.016), 0.091, 0.091, 16);
}

}  // namespace kots
