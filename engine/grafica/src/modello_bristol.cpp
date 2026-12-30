// Il Bristol F.2b, dove non somiglia a nessun altro: il radiatore a tutto muso con le persiane orizzontali e, in cima, il foro da cui spara la Vickers; i due scarichi lunghi ai lati del cofano;
// l'ala bassa staccata dalla fusoliera; la coda a coltello con la pinna sopra e sotto [misure sui disegni in scala di Flight, 23 gennaio 1919, e fotografie: dossier 58]

#include "fabbrica.hpp"

namespace kots {

namespace {
const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
template <std::size_t N> double lungo(const double (&t)[N][2], double k) {
    if (k <= t[0][0]) return t[0][1];
    for (std::size_t i = 1; i < N; ++i) if (k <= t[i][0]) return misto(t[i - 1][1], t[i][1], (k - t[i - 1][0]) / (t[i][0] - t[i - 1][0]));
    return t[N - 1][1];
}
constexpr double FORO_Z = 0.49, FORO_R = 0.050;        // il foro della Vickers in cima al radiatore [M]
}  // namespace

void Fabbrica::motore_bristol() {
    const auto& d = s.motore;
    const int mo = a.id.motore, cof = a.trova("cofano"), ra = a.trova("radiatore");
    const double x0 = sez.front().x, passo = 1.70 * d.lungo / 6, x1 = d.x + 0.86 * d.lungo - 0.5 * passo, g0 = d.mezzo_angolo * PI / 180, se = std::sin(g0), ce = std::cos(g0), asse = -0.10;
    // il motore sta tutto sotto le lamiere: si vede quando se ne vanno
    m.scatola(mo, Mat::metallo, {d.x, 0, asse + 0.02}, X, Y, Z, {d.lungo - 0.02, 0.13, 0.12}), m.ellissoide(mo, Mat::metallo, {d.x, 0, asse - 0.10}, {d.lungo - 0.05, 0.12, 0.13}, 14, 7);
    for (int l : {1, -1}) {
        const V3 n{0, l * se, ce};
        for (int i = 0; i < 6; ++i) {
            const V3 b{x1 - passo * i, 0, asse};
            m.tubo(mo, Mat::cilindro, b + n * 0.14, b + n * 0.46, 0.066, 0.066, 12), m.tubo(mo, Mat::metallo, b + n * 0.46, b + n * 0.50, 0.060, 0.044, 12);
        }
        m.tubo(mo, Mat::metallo, V3{x1 + 0.08, 0, asse} + n * 0.525, V3{x1 - 5 * passo - 0.08, 0, asse} + n * 0.525, 0.024, 0.024, 8);      // l'asse a camme nella sua custodia
        m.scatola(a.id.fus, Mat::legno, {d.x, l * 0.21, asse - 0.03}, X, Y, Z, {d.lungo + 0.08, 0.026, 0.034});
        // lo scarico: sei bocche fuori dal cofano, un collettore, e il tubo che corre fino all'altezza del pilota
        const double zs = 0.26;
        auto fuori = [&](double x) { double y = 0.55; while (y > 0.1 && !dentro({x, y, zs})) y -= 0.005; return y; };
        for (int i = 0; i < 6; ++i) { const double x = x1 - passo * i; m.tubo(mo, Mat::radiatore, {x, l * (fuori(x) - 0.02), zs + 0.015}, {x - 0.015, l * (fuori(x) + 0.050), zs}, 0.032, 0.034, 9, false); }
        const V3 c0{x1 + 0.06, l * (fuori(x1) + 0.050), zs}, c1{x1 - 5 * passo - 0.05, l * (fuori(x1 - 5 * passo) + 0.055), zs}, c2{0.02, l * 0.475, zs};
        m.ellissoide(mo, Mat::radiatore, c0, {0.050, 0.043, 0.043}, 10, 7), m.tubo(mo, Mat::radiatore, c0, c1, 0.043, 0.047, 12, false), m.tubo(mo, Mat::radiatore, c1, c2, 0.047, 0.045, 12, false);
        m.tubo(mo, Mat::metallo, c1 + X * 0.02, c1 - X * 0.02, 0.053, 0.053, 12);
        for (double x : {0.42, 0.10}) m.tubo(a.id.fus, Mat::metallo, {x, l * (fuori(x) - 0.01), zs - 0.02}, {x, l * 0.465, zs - 0.01}, 0.008, 0.008, 5);
        // i due sportelli del cofano, un orlo appena in rilievo: il tondo per arrivare alle candele e quello ovale dietro il radiatore [M]
        for (const auto& q : {std::array<double, 4>{0.87, 0.0, 0.115, 0.115}, std::array<double, 4>{1.52, 0.0, 0.055, 0.115}})
            m.griglia(cof, Mat::metallo, 24, 1, [&](double u, double k) {
                const double g = 2 * PI * u, r = 1 + 0.10 * k, x = q[0] + q[2] * r * std::cos(g), z = q[1] + q[3] * r * std::sin(g);
                double y = 0.55;
                while (y > 0.1 && !dentro({x, y, z})) y -= 0.004;
                return V3{x, l * (y + 0.007), z};
            }, l > 0, true);
    }
    // il radiatore: un guscio tondo in cima, la massa alveolata un palmo dentro, e davanti le persiane
    const Sezione t0 = taglio(x0);
    auto orlo = [&](double u, double r, double x) { const V3 p = guscio(x0, u); return V3{x, p.y * r, (t0.su + t0.giu) / 2 + (p.z - (t0.su + t0.giu) / 2) * r}; };
    m.griglia(ra, Mat::cofano, 36, 4, [&](double u, double k) { return orlo(u, k < 0.5 ? 1.0 - 0.07 * k : 0.965 - 0.09 * (k - 0.5), x0 + 0.018 * std::sin(PI * k)); });      // il labbro
    m.griglia(ra, Mat::radiatore, 36, 5, [&](double u, double k) { return orlo(u, 0.925 * (0.02 + 0.98 * k), x0 - 0.055); }, true);
    m.griglia(ra, Mat::cofano, 36, 1, [&](double u, double k) { return orlo(u, 0.923, misto(x0 - 0.055, x0, k)); });
    for (int i = 0; i < 9; ++i) {                    // nove stecche orizzontali, mezzo aperte
        const double z = -0.235 + 0.075 * i;
        double y = 0.5;
        while (y > 0.05) { bool ok = false; const V3 c = orlo(0, 0, 0); (void)c; const double zz = (z - (t0.su + t0.giu) / 2) / 0.915 + (t0.su + t0.giu) / 2; ok = dentro({x0 - 0.01, y / 0.915, zz}); if (ok) break; y -= 0.004; }
        if (y < 0.08) continue;
        for (int l : {1, -1}) {
            const double y0 = std::abs(z) < 0.075 ? 0.075 : z > 0.36 ? 0.06 : 0.0;      // girano al largo dell'albero e del foro
            m.scatola(ra, Mat::metallo, {x0 - 0.022, l * 0.5 * (y + y0), z}, unita(V3{0.80, 0, 0.60}), Y, unita(V3{-0.60, 0, 0.80}), {0.030, 0.5 * (y - y0), 0.0035});
        }
    }
    for (int l : {1, -1}) m.tubo(ra, Mat::metallo, {x0 - 0.008, l * 0.17, -0.26}, {x0 - 0.008, l * 0.17, 0.42}, 0.006, 0.006, 5);      // le aste che le muovono
    m.tubo(ra, Mat::cofano, {x0 - 0.08, 0, FORO_Z}, {x0 + 0.020, 0, FORO_Z}, FORO_R, FORO_R + 0.008, 16, false), m.tubo(ra, Mat::arma, {x0 - 0.075, 0, FORO_Z}, {x0 - 0.070, 0, FORO_Z}, FORO_R - 0.004, 0.012, 16);
    m.tubo(ra, Mat::metallo, {x0 - 0.02, 0, 0.0}, {x0 + 0.012, 0, 0.0}, 0.078, 0.070, 18, false);
    m.tubo(cof, Mat::metallo, {x0 - 0.13, 0, 0.615}, {x0 - 0.13, 0, 0.650}, 0.040, 0.036, 10);      // il tappo
    m.tubo(mo, Mat::metallo, {d.x + d.lungo - 0.04, 0, 0.0}, {d.x + d.lungo + 0.08, 0, 0.0}, 0.15, 0.10, 18);        // il riduttore epicicloidale
    m.tubo(mo, Mat::metallo, {d.x + d.lungo, 0, 0.0}, {a.parti[static_cast<std::size_t>(a.id.mozzo)].cg.x + 0.02, 0, 0.0}, 0.044, 0.040, 12);
    // la presa d'aria dei carburatori, una bocca bassa sotto il muso [fotografie]
    m.griglia(cof, Mat::cofano, 14, 5, [&](double u, double k) {
        const double x = misto(1.34, 0.92, k), g = PI * (u - 0.5), r = 0.085 * (1 - std::pow(k, 3));
        return V3{x, 0.15 * std::sin(g), sotto(x, 0.0) + 0.015 - r * std::cos(g)};
    }, true);
}

void Fabbrica::coda_bristol() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, zs = c.z_stabilizzatore;
    static constexpr double DAVANTI[][2]{{0.0, 0.63}, {1.28, 0.62}, {1.48, 0.56}, {1.66, 0.44}, {1.80, 0.29}, {1.90, 0.14}, {1.955, 0.0}}, DIETRO[][2]{{0.06, 0.12}, {0.22, 0.36}, {0.42, 0.55}, {0.75, 0.665}, {1.35, 0.67}, {1.58, 0.61}, {1.76, 0.47}, {1.89, 0.27}, {1.955, 0.10}};
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 7, 24, [&](double u, double k) {
                const double y = 1.955 * (1 - std::pow(1 - k, 1.35)), le = lungo(DAVANTI, y);
                return V3{xc + le * (1 - u), l * y, zs + e * 0.028 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.30 + 1.2 * le)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 6, 28, [&](double u, double k) {
                const double y = misto(0.06, 1.955, 1 - std::pow(1 - k, 1.25));
                return V3{xc - 0.012 - lungo(DIETRO, y) * u, l * y, zs + e * 0.022 * (1 - u) * (1 - 0.7 * std::pow(k, 9))};
            }, su == (l > 0));
        }
        for (double z : {-0.14, 0.14}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.44, zs}, {xc - 0.030, l * 0.44, zs + z}, 0.010, 0.005, 5);
        for (double q : {0.06, 0.44}) m.tubo(st, Mat::metallo, {xc + q, l * 1.25, zs + 0.02}, {xc + 0.6 * q + 0.03, l * 0.02, 0.66}, 0.0035, 0.0035, 4, false), m.tubo(st, Mat::metallo, {xc + q, l * 1.25, zs - 0.02}, {xc + 0.8 * q + 0.03, l * 0.02, -0.34}, 0.0035, 0.0035, 4, false);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2;
    static constexpr double SOPRA[][2]{{0.0, 0.0}, {0.08, 0.17}, {0.20, 0.33}, {0.38, 0.49}, {0.62, 0.62}, {0.85, 0.685}, {1.0, 0.71}}, SOTTO[][2]{{0.0, 0.0}, {0.15, 0.06}, {0.40, 0.12}, {0.70, 0.145}, {1.0, 0.15}};      // il bordo della pinna: di quanto si alza (e si abbassa) oltre la fusoliera d'attacco
    static constexpr double ORLO[][2]{{-0.41, 0.02}, {-0.39, 0.22}, {-0.33, 0.37}, {-0.22, 0.48}, {0.0, 0.565}, {0.25, 0.605}, {0.50, 0.615}, {0.68, 0.545}, {0.79, 0.41}, {0.87, 0.22}, {0.895, 0.02}};
    for (int l : {1, -1}) {
        for (bool su : {true, false})
            m.griglia(d, Mat::coda, 16, 7, [&](double u, double k) {
                const double x = xt + c.corda_deriva * (1 - u), pelle = su ? taglio(x).su - 0.02 : taglio(x).giu + 0.02, orlo = su ? 0.18 + lungo(SOPRA, u) : -0.26 - lungo(SOTTO, u);
                return V3{x, l * (0.005 + 0.020 * std::sin(PI * std::clamp(0.06 + 0.50 * u, 0.0, 1.0))) * (1 - 0.7 * std::pow(k, 4)), misto(pelle, su ? std::max(orlo, pelle) : std::min(orlo, pelle), k)};
            }, (l > 0) == su);
        m.griglia(t, Mat::timone, 7, 34, [&](double u, double k) {
            const double z = misto(-0.405, 0.890, 0.5 - 0.5 * std::cos(PI * k));
            return V3{xt - 0.012 - lungo(ORLO, z) * u, l * 0.020 * (1 - u) * (1 - 0.6 * std::pow(std::abs(2 * k - 1), 8)), z};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.030, 0, 0.26}, {xt - 0.030, l * 0.15, 0.26}, 0.011, 0.005, 5);
    }
    // il pattino: un ritto che esce dal ventre, e in fondo il puntone di frassino imperniato in mezzo [M]
    const V3 terra{s.x_pattino, 0, s.carrello.z_pattino}, perno{-3.78, 0, -0.745}, muso{-3.52, 0, -0.66};
    m.tubo(pt, Mat::legno, {-3.76, 0, taglio(-3.76).giu + 0.04}, perno, 0.030, 0.026, 8), m.tubo(pt, Mat::legno, muso, terra, 0.020, 0.024, 8), m.tubo(pt, Mat::metallo, terra + V3{0.09, 0, 0.014}, terra + V3{-0.05, 0, 0.010}, 0.027, 0.016, 8);
    m.tubo(pt, Mat::gomma, muso + Z * 0.03, {-3.60, 0, taglio(-3.60).giu + 0.02}, 0.016, 0.016, 7);
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, {-3.10, l * 0.14, taglio(-3.10).giu + 0.02}, perno, 0.011, 0.011, 6);
}

void Fabbrica::minuzie_bristol() {
    const int fus = a.id.fus, po = fus + 1;
    const auto &w = s.superiore, &b = s.inferiore;
    // parabrezza piccolo, tre lastre
    m.griglia(fus, Mat::vetro, 9, 2, [&](double u, double k) {
        const double g = 2 * u - 1;
        return V3{-0.245 - 0.08 * g * g - 0.06 * k, 0.17 * g, taglio(-0.24).su - 0.012 - 0.05 * g * g + 0.165 * k * (1 - 0.25 * g * g)};
    });
    // il mirino Aldis, un tubo a destra della mezzeria che buca il parabrezza; e l'anello col suo filo [F]
    m.tubo(fus, Mat::arma, {-0.27, -0.110, 0.668}, {0.42, -0.110, 0.700}, 0.022, 0.022, 16);
    for (double x : {-0.20, 0.18}) m.tubo(fus, Mat::metallo, {x, -0.110, 0.677}, {x, -0.105, taglio(x).su - 0.02}, 0.006, 0.006, 5), m.tubo(fus, Mat::metallo, {x - 0.010, -0.110, 0.671 + 0.046 * (x + 0.27)}, {x + 0.010, -0.110, 0.671 + 0.046 * (x + 0.27)}, 0.026, 0.026, 16);
    // l'ala bassa passa intera sotto la fusoliera: la tavola di mezzo, e i ritti che la tengono appesa ai correnti [F]
    for (bool su : {true, false})
        m.griglia(fus, su ? Mat::ala_sopra : Mat::ala_sotto, 14, 4, [&](double u, double k) {
            const double y = misto(-b.semicentro - 0.02, b.semicentro + 0.02, k);
            V3 p = punto_ala(b, b.semicentro + 0.02, 1, std::clamp(u, 0.004, 0.996), su);
            return V3{p.x, y, p.z};
        }, su);
    for (int l : {1, -1})
        for (double c : b.longheroni) {
            const V3 giu = punto_ala(b, b.semicentro, l, c, true), alto = entra({giu.x, l * 0.93 * taglio(giu.x).w, giu.z + 0.05}, Z);
            const V3 z = unita(alto - giu), y = unita(vett(z, X)), x = vett(y, z);
            m.griglia(fus, Mat::legno, 8, 1, [&](double u, double q) { return giu + (alto - giu) * q + x * (0.036 * std::cos(2 * PI * u)) + y * (0.014 * std::sin(2 * PI * u)); });
            m.tubo(fus, Mat::metallo, giu, entra({giu.x, -l * 0.90 * taglio(giu.x).w, giu.z + 0.05}, Z), 0.0032, 0.0032, 4, false);
        }
    for (int k = 0; k < 2; ++k) {
        const int l = k ? -1 : 1, est = a.id.inf[static_cast<std::size_t>(k)][1], al = a.trova(std::string("alettone inferiore") + (l > 0 ? " sinistro" : " destro"));
        if (al >= 0) m.tubo(al, Mat::metallo, punto_ala(b, 4.75, l, 0.80, true), punto_ala(w, 4.75, l, 0.80, false), 0.0035, 0.0035, 4, false);      // il filo che lega i due alettoni della stessa parte
        // l'arco di canna sotto la punta, perché non strisci [fotografia del D8084]
        const V3 q0 = punto_ala(b, 4.60, l, 0.16, false), q1 = punto_ala(b, 4.60, l, 0.70, false);
        V3 prima = q0;
        for (int i = 1; i <= 10; ++i) { const double g = PI * i / 10; const V3 p = (q0 + q1) * 0.5 + (q0 - q1) * (0.5 * std::cos(g)) - Z * (0.26 * std::sin(g)); m.tubo(est, Mat::legno, prima, p, 0.012, 0.012, 6, false), prima = p; }
        for (double x : {-0.36, -0.92}) m.griglia(po, Mat::metallo, 6, 1, [&](double u, double q) { const double g = PI * u; return V3{x + 0.07 * std::cos(g), l * (taglio(x).w + 0.006 + 0.012 * q), -0.27 - 0.09 * std::sin(g)}; });      // le staffe per salire
    }
    // il collare che porta l'anello Scarff
    for (const auto& q : a.armi)
        if (q.mobile)
            m.griglia(po, Mat::fusoliera, 40, 3, [&](double u, double k) {
                const double g = 2 * PI * u, R = q.raggio - 0.005, x = q.perno.x + R * std::cos(g), y = std::clamp(R * std::sin(g), -0.98 * taglio(x).w, 0.98 * taglio(x).w), z = q.perno.z - 0.130;
                double giu = taglio(x).su;
                while (giu > 0.1 && !dentro({x, std::abs(y), giu})) giu -= 0.01;
                return V3{x, y, misto(z, std::min(z, giu - 0.015), k)};
            }, true);
    // il generatore a vento sulla gamba del carrello, e la tromba di Venturi sul montante
    const V3 v = punto_ala(w, 0.90, 1, w.longheroni[0], false);
    m.tubo(a.id.sup[0][0], Mat::metallo, v + V3{0.10, 0, -0.06}, v + V3{0.02, 0, -0.06}, 0.022, 0.012, 9, false), m.tubo(a.id.sup[0][0], Mat::metallo, v + V3{0.02, 0, -0.06}, v + V3{-0.09, 0, -0.06}, 0.012, 0.028, 9, false), m.tubo(a.id.sup[0][0], Mat::metallo, v, v - Z * 0.05, 0.005, 0.005, 5);
}

}  // namespace kots
