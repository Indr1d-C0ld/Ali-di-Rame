// Il Sopwith Camel: il cofano tondo e corto col Clerget dentro, la gobba che copre le culatte delle due Vickers, il piano centrale aperto fra i longheroni,
// la coda tagliata di sbieco, la pompetta a vento sulla gamba destra [misure sul disegno quotato e sulle fotografie di Flight, 12 settembre 1918: dossier 22]

#include "fabbrica.hpp"

namespace kots {

namespace {
constexpr V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
constexpr double ASSE = 0.02;
}

// Il cofano, 1.060 per 385 millimetri; dentro, nove cilindri con due aste ciascuno, il coperchio della distribuzione, il disco che stringe l'elica
void Fabbrica::motore_camel() {
    const auto& d = s.motore;
    const int cof = a.trova("cofano"), mo = a.id.motore;
    const double r = 0.530, x0 = s.fusoliera.x_muso - 0.015, x1 = x0 + 0.385;
    auto anello = [&](double e, double x, double u) { const double g = 2 * PI * u; return V3{x, -e * std::cos(g), ASSE + e * std::sin(g)}; };
    m.griglia(cof, Mat::cofano, 44, 11, [&](double u, double k) {
        static constexpr double P[12][2]{{0.0, 0.985}, {0.10, 0.998}, {0.45, 1.0}, {0.78, 1.0}, {0.87, 0.991}, {0.94, 0.966}, {0.985, 0.925}, {1.0, 0.875}, {0.995, 0.825}, {0.975, 0.780}, {0.950, 0.752}, {0.93, 0.745}};      // il labbro gira largo; la bocca è tre quarti del diametro [M]
        const double z = k * 11;
        const int i = std::min(10, static_cast<int>(z));
        const double e = misto(P[i][1], P[i + 1][1], z - i) * r, x = misto(x0, x1, misto(P[i][0], P[i + 1][0], z - i)), g = 2 * PI * u, basso = std::max(0.0, -std::sin(g) - 0.80) / 0.20;
        return anello(e, k < 0.1 ? x + 0.075 * basso * (1 - 10 * k) : x, u);       // sotto, dietro, è tagliato: di lì esce tutto quello che il motore butta
    }, true);
    // il cerchio di lamiera dietro, su cui il cofano si appoggia, e la fascia che lo stringe
    m.griglia(cof, Mat::cofano, 44, 1, [&](double u, double k) { return anello(misto(0.985, 1.004, k) * r + 0.003, x0 + 0.018 * k, u); }, true);
    m.griglia(a.id.fus, Mat::metallo, 36, 3, [&](double u, double q) { const V3 p = guscio(s.fusoliera.x_muso - 0.004, u), c{s.fusoliera.x_muso - 0.004, 0, 0.04}; return c + (p - c) * (0.96 * q + 0.001); });      // la paratia di lamiera che chiude la fusoliera
    // il motore
    m.tubo(mo, Mat::metallo, {d.x - 0.115, 0, ASSE}, {d.x + 0.085, 0, ASSE}, 0.185, 0.185, 27), m.tubo(mo, Mat::metallo, {d.x + 0.085, 0, ASSE}, {d.x + 0.150, 0, ASSE}, 0.165, 0.150, 27);
    m.tubo(mo, Mat::metallo, {d.x + 0.150, 0, ASSE}, {d.x + 0.185, 0, ASSE}, 0.110, 0.095, 18);
    for (int i = 0; i < d.cilindri; ++i) {
        const double g = 2 * PI * i / d.cilindri, g2 = g + PI / d.cilindri;
        const V3 e{0, std::sin(g), std::cos(g)}, w{0, std::cos(g), -std::sin(g)}, c{d.x, 0, ASSE};
        m.tubo(mo, Mat::metallo, c + e * 0.17, c + e * 0.205, 0.072, 0.072, 12), m.tubo(mo, Mat::cilindro, c + e * 0.20, c + e * 0.425, 0.063, 0.068, 14), m.tubo(mo, Mat::cilindro, c + e * 0.425, c + e * 0.455, 0.072, 0.058, 14);
        for (double q : {-0.030, 0.030}) {      // due aste e due bilancieri per cilindro: è così che il Clerget si riconosce dal Le Rhône
            m.tubo(mo, Mat::metallo, c + X * 0.098 + e * 0.155 + w * (0.7 * q), c + X * 0.090 + e * 0.455 + w * q, 0.0075, 0.0065, 6, false);
            m.tubo(mo, Mat::metallo, c + X * 0.105 + e * 0.462 + w * q, c + X * 0.010 + e * 0.470 + w * q, 0.008, 0.008, 5), m.tubo(mo, Mat::arma, c + X * 0.020 + e * 0.440 + w * q, c + X * 0.020 + e * 0.475 + w * q, 0.013, 0.013, 7);
        }
        m.tubo(mo, Mat::radiatore, c - X * 0.075 + e * 0.17 + w * 0.020, c - X * 0.080 + e * 0.440 + w * 0.012, 0.021, 0.021, 8, false);      // l'aspirazione, dietro
        m.tubo(mo, Mat::metallo, c + X * 0.078 + e * 0.300 - w * 0.0, c + X * 0.100 + e * 0.300, 0.009, 0.007, 6);                           // la candela
        m.tubo(mo, Mat::metallo, c + X * 0.086 + V3{0, std::sin(g2), std::cos(g2)} * 0.150, c + X * 0.099 + V3{0, std::sin(g2), std::cos(g2)} * 0.150, 0.012, 0.011, 6);      // i bulloni del coperchio
    }
    m.tubo(mo, Mat::metallo, {d.x - 0.10, 0, ASSE}, {s.fusoliera.x_muso - 0.01, 0, ASSE}, 0.060, 0.085, 12);
    const V3 mz = a.parti[static_cast<std::size_t>(a.id.mozzo)].cg;
    m.tubo(a.id.mozzo, Mat::metallo, mz + X * 0.070, mz + X * 0.082, 0.105, 0.105, 18);      // il disco davanti, coi suoi otto bulloni
    for (int i = 0; i < 8; ++i) { const V3 e{0, std::sin(i * PI / 4), std::cos(i * PI / 4)}; m.tubo(a.id.mozzo, Mat::arma, mz + X * 0.080 + e * 0.080, mz + X * 0.097 + e * 0.080, 0.012, 0.011, 6); }
    m.tubo(a.id.mozzo, Mat::arma, mz + X * 0.080, mz + X * 0.125, 0.040, 0.036, 12);
}

void Fabbrica::coda_camel() {
    const auto& c = s.coda;
    const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore, inc = c.incidenza * GRADI;
    const double y1 = 0.90, y2 = 1.14;       // dove comincia il taglio di sbieco, e dove passa la cerniera [M]
    auto su_ = [&](double x) { return zs + (x - c.x_stabilizzatore) * std::sin(inc); };
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 6, 20, [&](double u, double k) {
                const double y = y2 * k, q = std::max(0.0, (y - y1 + 0.10) / (y2 - y1 + 0.10)), le = x0 - (x0 - xc) * (q <= 0 ? 0.0 : std::pow(q, 1.35)) * 0.985, x = misto(le, xc, u);
                return V3{x, l * y, su_(x) + e * 0.020 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.3 + 4 * (le - xc))};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 14, 20, [&](double u, double k) {      // in fuori prosegue il taglio, poi gira tondo; verso il timone è scavato, perché giri
                const double esterno = u < 0.38 ? y2 + (b - y2) * std::sin(PI / 2 * u / 0.38) : y1 - 0.06 + (b - y1 + 0.06) * std::sqrt(std::max(0.0, 1 - std::pow((u - 0.38) / 0.62, 2.6))), interno = 0.035 + 0.20 * u;
                const double x = xc - 0.005 - c.corda_equilibratore * u;
                return V3{x, l * misto(interno, esterno, k), su_(x) + e * 0.017 * (1 - u) * (1 - std::pow(k, 6))};
            }, su == (l > 0));
        }
        for (double z : {-0.085, 0.085}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.20, su_(xc)}, {xc - 0.030, l * 0.20, su_(xc) + z}, 0.012, 0.005, 5);
        const double xp = xc + 0.03, xq = xp + 0.30;                        // un puntone sotto, dal corrente basso
        const V3 alto{xp, l * 0.66, su_(xp) - 0.018}, basso{xq, l * taglio(xq).w * 0.75, sotto(xq, taglio(xq).w * 0.75) + 0.015};
        m.tubo(st, Mat::metallo, basso, alto, 0.011, 0.011, 7);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2, alto = s.z_deriva + c.altezza, basso = s.z_deriva, base = 0.24;
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 14, 7, [&](double u, double k) {            // un angolo tondo davanti, in basso; poi il bordo sale diritto fino al timone [M]
            const double av = xt + c.corda_deriva, x = misto(av, xt, u), q = c.corda_deriva * u, piede = taglio(x).su - 0.025;
            const double gira = 0.115 * std::sqrt(std::max(0.0, 1 - std::pow(1 - std::min(1.0, q / 0.115), 2))), cima = base + gira + (alto - 0.004 - base - 0.115) * std::pow(std::clamp((q - 0.045) / (c.corda_deriva - 0.045), 0.0, 1.0), 0.86);
            return V3{x, l * (0.005 + 0.018 * std::sin(PI * std::clamp(0.1 + 0.5 * u, 0.0, 1.0))) * (1 - 0.6 * k), misto(piede, std::max(piede + 0.01, cima), k)};
        }, l > 0);
        m.griglia(t, Mat::timone, 7, 28, [&](double u, double k) {
            const double z = misto(basso, alto, k), zg = 0.42, q = z > zg ? (z - zg) / (alto - zg) : (zg - z) / (zg - basso);
            const double dietro = z > zg ? c.corda_timone * std::pow(std::max(0.0, 1 - std::pow(q, 2.8)), 0.55) : c.corda_timone * std::pow(std::max(0.0, 1 - std::pow(q, 2.4)), 0.62);      // più pieno in alto, sfuggente sotto
            return V3{xt - 0.006 - dietro * u, l * 0.018 * (1 - u), z};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.040, 0, 0.335}, {xt - 0.040, l * 0.12, 0.335}, 0.011, 0.005, 5);
    }
    // il pattino: un braccio di frassino che gira col timone, l'elastico che lo tira su, la scarpa d'acciaio
    const V3 capo{xt + 0.33, 0, 0.065}, terra{s.x_pattino, 0, s.carrello.z_pattino}, meta = capo + (terra - capo) * 0.55;
    m.tubo(pt, Mat::legno, capo, meta, 0.022, 0.026, 9), m.tubo(pt, Mat::legno, meta, terra, 0.026, 0.017, 9), m.tubo(pt, Mat::metallo, terra + V3{0.075, 0, 0.040}, terra + V3{-0.040, 0, 0.002}, 0.021, 0.014, 8);
    m.tubo(pt, Mat::gomma, capo + V3{-0.03, 0, -0.005}, {xt + 0.03, 0, 0.13}, 0.020, 0.020, 8);
}

void Fabbrica::minuzie_camel() {
    const int fus = a.id.fus, po = fus + 1;
    // la gobba: lamiera sopra le culatte, che scende verso il pilota; davanti lascia uscire le canne
    const double x0 = 0.215, x1 = -0.135;
    m.griglia(fus, Mat::cofano, 22, 9, [&](double u, double k) {
        const double x = misto(x0, x1, k), g = PI * u, su = taglio(x).su, w = 0.250, h = (0.085 + 0.030 * k) * std::pow(std::sin(PI * std::clamp(0.10 + 0.55 * k, 0.0, 1.0)), 0.6);
        return V3{x, w * std::cos(g), su - 0.055 + (h + 0.055) * std::pow(std::max(0.0, std::sin(g)), 0.42)};
    });
    for (double q : {0.0, 1.0}) m.griglia(fus, Mat::cofano, 22, 1, [&](double u, double k) {      // e le due chiusure, davanti e dietro
        const double x = misto(x0, x1, q), g = PI * u, su = taglio(x).su, w = 0.250 * k, h = (0.085 + 0.030 * q) * std::pow(std::sin(PI * std::clamp(0.10 + 0.55 * q, 0.0, 1.0)), 0.6);
        return V3{x, w * std::cos(g), su - 0.055 + k * (h + 0.055) * std::pow(std::max(0.0, std::sin(g)), 0.42)};
    }, q < 0.5);
    // il cannocchiale Aldis fra le due armi, e sulla destra l'anello col suo mirino [fotografie]
    const Parte* dx = nullptr;
    for (const auto& w : a.armi) if (const auto& p = a.parti[static_cast<std::size_t>(w.parte)]; p.cg.y < 0) dx = &p;
    const double zg = s.armi[0].z, zt = 0.795;      // all'altezza dell'occhio: il pilota ci guarda dentro
    const std::size_t t0 = m.t.size();
    m.tubo(fus, Mat::arma, {0.68, 0, zt}, {0.20, 0, zt}, 0.024, 0.024, 12), m.tubo(fus, Mat::arma, {0.20, 0, zt}, {0.155, 0, zt}, 0.029, 0.029, 12), m.tubo(fus, Mat::arma, {0.68, 0, zt}, {0.72, 0, zt}, 0.029, 0.029, 12);
    for (double x : {0.60, 0.26}) for (int l : {1, -1}) m.tubo(fus, Mat::metallo, {x, l * 0.012, zt - 0.018}, {x, l * 0.115, zg + 0.030}, 0.0065, 0.0065, 6);
    for (std::size_t k = t0; k < m.t.size(); ++k) m.t[k].chi = TUBO_DI_MIRA;
    if (dx) {
        const int k = static_cast<int>(dx - a.parti.data());
        const V3 c{0.66, dx->cg.y, zg + 0.125};
        for (double r : {0.062, 0.022}) m.griglia(k, Mat::arma, 24, 5, [&](double u, double q) { const double g = 2 * PI * u, h = 2 * PI * q, e = r + 0.0042 * std::cos(h); return c + V3{0.0042 * std::sin(h), e * std::cos(g), e * std::sin(g)}; });
        for (int i = 0; i < 4; ++i) { const double g = PI / 4 + i * PI / 2; m.tubo(k, Mat::arma, c + V3{0, 0.020 * std::cos(g), 0.020 * std::sin(g)}, c + V3{0, 0.062 * std::cos(g), 0.062 * std::sin(g)}, 0.0030, 0.0030, 4, false); }
        m.tubo(k, Mat::arma, c - Z * 0.062, {c.x, c.y, zg + 0.035}, 0.006, 0.008, 6);
        m.tubo(k, Mat::arma, {0.02, dx->cg.y, zg + 0.060}, {0.02, dx->cg.y, zg + 0.120}, 0.005, 0.004, 5), m.ellissoide(k, Mat::arma, {0.02, dx->cg.y, zg + 0.124}, {0.008, 0.008, 0.008}, 7, 5);
    }
    // il foro del piano centrale: le sponde fra una pelle e l'altra, e le due tavolette di compensato che sporgono [Flight]
    const auto& w = s.superiore;
    const double yb = FORO_CAMEL_Y;
    auto sponda = [&](double ya, double ca, double yc, double cc) {
        m.griglia(a.id.centro, Mat::legno, 6, 1, [&](double u, double k) {
            const double y = misto(ya, yc, u), c = misto(ca, cc, u) / (1 - w.fondo_svaso * std::sqrt(1 - std::pow(y / w.svaso, 6)));      // la corda lì è scavata
            const V3 giu = punto_ala(w, std::abs(y), y < 0 ? -1 : 1, c, false), su = punto_ala(w, std::abs(y), y < 0 ? -1 : 1, c, true);
            return giu + V3{0, 0, -0.022} + (su - giu + V3{0, 0, 0.044}) * k;
        });
    };
    sponda(-yb, FORO_CAMEL_0, -yb, FORO_CAMEL_1), sponda(yb, FORO_CAMEL_0, yb, FORO_CAMEL_1), sponda(-yb, FORO_CAMEL_0, yb, FORO_CAMEL_0), sponda(-yb, FORO_CAMEL_1, yb, FORO_CAMEL_1);
    // la pompetta dell'aria con la sua elichetta, sulla gamba destra [Flight]
    const int ga = a.trova("gamba destra");
    if (ga >= 0) {
        const double xs = s.carrello.x + s.gambe.davanti, yy = -0.80 * taglio(xs).w;
        const V3 giu{s.carrello.x, -s.carrello.semicarreggiata * 0.82, s.carrello.z_asse}, su{xs, yy, sotto(xs, yy)}, c = giu + (su - giu) * 0.62 + X * 0.075;
        m.tubo(ga, Mat::metallo, c - X * 0.075, c + X * 0.030, 0.024, 0.024, 10), m.tubo(ga, Mat::metallo, c + X * 0.030, c + X * 0.070, 0.012, 0.010, 7);
        for (double g : {0.6, 0.6 + PI}) m.scatola(ga, Mat::metallo, c + V3{0.058, 0.050 * std::cos(g), 0.050 * std::sin(g)}, unita(V3{1, 0.6 * std::sin(g), -0.6 * std::cos(g)}), {0, std::cos(g), std::sin(g)}, unita(vett(unita(V3{1, 0.6 * std::sin(g), -0.6 * std::cos(g)}), V3{0, std::cos(g), std::sin(g)})), {0.013, 0.048, 0.0025});
        m.tubo(ga, Mat::metallo, c - X * 0.06, su + V3{-0.05, 0.02, 0.03}, 0.005, 0.005, 5, false);
    }
    // il poggiatesta è il dorso stesso; il tappo del serbatoio a caduta, e lo sportello di quello grande
    m.tubo(fus + 1, Mat::metallo, {-0.90, 0, taglio(-0.90).su - 0.01}, {-0.90, 0, taglio(-0.90).su + 0.020}, 0.034, 0.030, 12);
    (void)po, (void)Y;
}

}  // namespace kots
