// L'autoblindo Lancia, dalle fotografie: scafo a lastre chiodate, muso a lamelle, rotaie tagliafili, una o due torrette. Le lastre sono quelle della fisica (nucleo/src/blindata.cpp).
// Forme e proporzioni: docs/ricerca/55_lancia_1zm.md. Quello che le fotografie non mostrano è disegno [S].

#include "lamierista.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }

struct Blindatore : Lamierista {
    Scafo g;

    void nome(const std::string& n) {
        parte = k.trova(n);
        if (parte < 0) throw std::logic_error("nell'autoblindo manca: " + n);
    }
    // una lastra piana: di fuori verniciata, di dentro chiara
    void lastra(int i, int nu = 6, int nv = 4) {
        parte = i;
        const Lamiera& L = k.lamiere[S(P().lamiera)];
        const auto& a = L.a;
        const bool gira = punto(vett(a[1] - a[0], a[3] - a[0]) + vett(a[2] - a[1], a[3] - a[0]), L.n) < 0;
        auto p = [&](double u, double w) { return (a[0] * (1 - u) + a[1] * u) * (1 - w) + (a[3] * (1 - u) + a[2] * u) * w; };
        rete(Stoffa::blindo, nu, nv, [&](double u, double w) { return p(u, w); }, gira);
        rete(Stoffa::blindo_dentro, 1, 1, [&](double u, double w) { return p(u, w) - L.n * 0.010; }, !gira);
    }
    void scafo() {
        for (std::size_t i = 0; i < k.pezzi.size(); ++i) {
            const auto& c = k.pezzi[i];
            if (c.lamiera < 0 || c.gira >= 0 || c.nome == "muso a lamelle") continue;
            if (c.nome.starts_with("tetto della camera")) continue;      // sotto la torretta si disegna con il suo buco tondo
            lastra(static_cast<int>(i));
        }
        const auto &h = s.scafo;
        const double R = h.torretta_d / 2, xt = h.torretta_x, zt = h.tetto;
        for (const char* n : {"tetto della camera, davanti", "tetto della camera, dietro"}) {      // gli angoli attorno al cerchio
            nome(n);
            const auto& a = k.lamiere[S(P().lamiera)].a;
            const double xa = a[0].x, xb = a[1].x, ya = a[0].y, yb = a[1].y;
            for (int l : {1, -1})
                rete(Stoffa::blindo, 14, 1, [&](double u, double w) {
                    const double x = misto(xa, xb, u), y1 = misto(ya, yb, u), r2 = R * R - (x - xt) * (x - xt), y0 = std::min(y1, r2 > 0 ? std::sqrt(r2) - 0.02 : 0.0);
                    return V3{x, l * misto(y0, y1, w), zt - 0.03 * std::max(0.0, (xt - x) / R)};
                }, l < 0);
        }
        // la botte: la mezza macchina cilindrica che sporge sotto la torretta
        for (int l : {1, -1}) {
            nome(l > 0 ? "fiancata sotto la torretta sinistra" : "fiancata sotto la torretta destra");
            const double r = g.mezza + 0.035;
            rete(Stoffa::blindo, 16, 6, [&](double u, double w) { const double q = misto(-0.92, 0.92, u); return V3{xt + r * std::sin(q), l * r * std::cos(q), misto(h.fondo + 0.02, zt + 0.012, w)}; }, l > 0);
            rete(Stoffa::blindo, 16, 1, [&](double u, double w) { const double q = misto(-0.92, 0.92, u); return V3{xt + misto(R - 0.02, r, w) * std::sin(q), l * misto(R - 0.02, r, w) * std::cos(q), zt + 0.012}; }, l > 0);
        }
        // il ferro d'angolo dove il fianco incontra il tetto e lo scivolo
        for (int l : {1, -1})
            for (std::size_t i = 0; i + 1 < g.fasce.size(); ++i) {
                const auto &a = g.fasce[i], &b = g.fasce[i + 1];
                if (i == 2 || i == 3) continue;
                nome(a.nome + (l > 0 ? " sinistra" : " destra"));
                trave(Stoffa::blindo, {a.x, l * (a.y + 0.002), a.z1 - 0.004}, {b.x, l * (b.y + 0.002), b.z1 - 0.004}, 0.022, 0.022);
                trave(Stoffa::blindo, {a.x, l * (a.y + 0.002), a.z0}, {b.x, l * (b.y + 0.002), b.z0}, 0.020, 0.030);
            }
        // il parabrezza: una sola feritoia larga, con il portello che si alza
        nome("scivolo davanti al pilota");
        const auto &p0 = g.fasce[1], &p1 = g.fasce[2];
        const V3 giu{p0.x, 0, p0.z1}, su{p1.x, 0, p1.z1}, av = unita(su - giu), n = unita(V3{-av.z, 0, av.x});
        const V3 f = giu + (su - giu) * 0.44;
        box_su(Stoffa::buio, f + n * 0.004, av, n, 0.045, 0.40, 0.006);                                    // il buio della feritoia
        trave(Stoffa::blindo, f + av * 0.075 + n * 0.02 + V3{0, -0.44, 0}, f + av * 0.075 + n * 0.02 + V3{0, 0.44, 0}, 0.024, 0.024);
        box_su(Stoffa::blindo, f + av * 0.11 + n * 0.075, unita(av + n * 0.55), unita(n - av * 0.55), 0.085, 0.43, 0.005);   // il portello alzato
        for (int l : {1, -1}) trave(Stoffa::ferro, f + n * 0.01 + V3{0, l * 0.40, 0}, f + av * 0.17 + n * 0.115 + V3{0, l * 0.40, 0}, 0.012, 0.012);
        // cofano: la cerniera in mezzo e le maniglie
        nome("cofano");
        trave(Stoffa::ferro, {g.fasce[0].x, 0, g.fasce[0].z1 + 0.006}, {g.parabrezza, 0, p0.z1 + 0.006}, 0.020, 0.012);
        for (int l : {1, -1}) for (double q : {0.30, 0.72}) { const double x = misto(g.fasce[0].x, g.parabrezza, q); tubo(Stoffa::ferro, {x - 0.05, l * 0.30, 1.29}, {x + 0.05, l * 0.30, 1.285}, 0.009, 0.009, 6); }
        // porte: una per fianco. Il contorno lo fa la vernice; qui cerniere, maniglia, sportello della feritoia, staffa
        for (int l : {1, -1}) {
            nome(l > 0 ? "fiancata di guida sinistra" : "fiancata di guida destra");
            const double x0 = -0.30, y0 = l * lungo_y(x0), y1 = l * lungo_y(0.16);
            for (double z : {0.80, 1.45}) tubo(Stoffa::ferro, {x0 - 0.02, y0 + l * 0.012, z - 0.05}, {x0 - 0.02, y0 + l * 0.012, z + 0.05}, 0.014, 0.014, 7);
            tubo(Stoffa::ferro, {0.10, y1 + l * 0.035, 1.10}, {0.10, y1 + l * 0.035, 1.22}, 0.009, 0.009, 6);
            box(Stoffa::buio, {-0.08, l * (lungo_y(-0.08) + 0.003), 1.50}, {0.10, 0.006, 0.014});
            box(Stoffa::blindo, {-0.08, l * (lungo_y(-0.08) + 0.018), 1.545}, {0.12, 0.006, 0.034});
            for (double x : {-0.28, 0.12}) trave(Stoffa::ferro, {x, l * 0.52, 0.50}, {x, l * 0.66, 0.34}, 0.026, 0.012);
            box(Stoffa::assito, {-0.08, l * 0.70, 0.335}, {0.26, 0.09, 0.012});
        }
        // coda: le feritoie dei fianchi, la cassetta degli attrezzi, la sfera della terza arma
        for (int l : {1, -1}) {
            nome(l > 0 ? "fiancata di coda sinistra" : "fiancata di coda destra");
            const double xc = (g.fasce[4].x + g.fasce[5].x) / 2, y = l * ((g.fasce[4].y + g.fasce[5].y) / 2);
            box(Stoffa::buio, {xc, y + l * 0.003, 1.46}, {0.09, 0.010, 0.013}), box(Stoffa::blindo, {xc, y + l * 0.020, 1.50}, {0.11, 0.012, 0.030});
        }
        nome("lastra di coda");
        if (s.mitragliatrici.coda > 0) palla(Stoffa::ferro, {g.coda, 0, 1.22}, {0.085, 0.125, 0.125}, 14, 9), tornio(Stoffa::blindo, {g.coda - 0.002, 0, 1.22}, {-1, 0, 0}, {{0, 0.185}, {0.018, 0.180}, {0.018, 0.125}}, 18);
        else box(Stoffa::buio, {g.coda - 0.003, 0, 1.40}, {0.006, 0.11, 0.014}), box(Stoffa::blindo, {g.coda - 0.018, 0, 1.445}, {0.006, 0.13, 0.034});
        box(Stoffa::legno_verniciato, {g.coda - 0.13, 0.0, 0.76}, {0.12, 0.40, 0.11});
        for (double y : {-0.26, 0.26}) trave(Stoffa::ferro, {g.coda - 0.13, y, 0.875}, {g.coda - 0.13, y + 0.001, 0.645}, 0.25, 0.006);
        for (int l : {1, -1}) tubo(Stoffa::ferro, {g.coda, l * 0.40, 0.62}, {g.coda - 0.14, l * 0.40, 0.58}, 0.020, 0.016, 7);
    }
    double lungo_y(double x) const {               // mezza larghezza dello scafo a quell'ascissa
        for (std::size_t i = 0; i + 1 < g.fasce.size(); ++i)
            if (x <= g.fasce[i].x && x >= g.fasce[i + 1].x) return misto(g.fasce[i].y, g.fasce[i + 1].y, (g.fasce[i].x - x) / std::max(1e-6, g.fasce[i].x - g.fasce[i + 1].x));
        return g.mezza;
    }
    void box_su(Stoffa st, V3 c, V3 x, V3 z, double lx, double ly, double lz) { con(st, false, [&] { m.scatola(parte, Mat::metallo, c, x, vett(z, x), z, {lx, ly, lz}); }); }

    void muso() {
        nome("muso a lamelle");
        const double xm = s.misure.x_muso, x0 = g.fasce[0].x, y0 = g.fasce[0].y, z0 = g.fasce[0].z0 + 0.03, z1 = g.fasce[0].z1;
        for (int i = 0; i < 7; ++i) {              // a cuneo: ogni lamella è una V, un po' inclinata per far entrare l'aria e non le pallottole
            const double q = (i + 0.5) / 7, z = misto(z0, z1 - 0.02, q), sp = misto(1.0, 0.80, q);
            for (int l : {1, -1})
                for (int su : {1, 0}) rete(Stoffa::lamella, 5, 1, [&](double u, double w) { const V3 a{x0, l * y0, z}, b{xm + 0.05 * sp, 0, z}; const V3 p = a + (b - a) * u; return p + V3{0.022 * (w - 0.5) - (su ? 0 : 0.006), 0, 0.072 * (0.5 - w) - (su ? 0 : 0.003)}; }, (l > 0) == (su == 1));
        }
        for (int l : {1, -1}) trave(Stoffa::blindo, {x0 + 0.01, l * (y0 - 0.005), z0 - 0.03}, {x0 + 0.01, l * (y0 - 0.005), z1}, 0.030, 0.040), trave(Stoffa::blindo, {x0, l * y0, z1 - 0.004}, {xm + 0.045, 0, z1 - 0.012}, 0.030, 0.016);
        trave(Stoffa::blindo, {xm + 0.055, 0, z0 - 0.04}, {xm + 0.045, 0, z1}, 0.022, 0.030);
        con(Stoffa::blindo, false, [&] { m.griglia(parte, Mat::metallo, 4, 4, [&](double u, double w) { const double y = misto(-y0, y0, u); return V3{misto(x0, xm + 0.045 - 0.045 * std::abs(y) / y0 - 0.10 * std::abs(y) / y0 * 0.55, w), y, z1 + 0.004 - 0.010 * w}; }, false); });
        scegli(Organo::radiatore);
        rete(Stoffa::nucleo_radiatore, 8, 8, [&](double u, double w) { return V3{x0 - 0.04, misto(-0.29, 0.29, u), misto(0.66, 1.19, w)}; });
        scegli(Organo::motore);
        box(Stoffa::ghisa, P().cg - V3{0, 0, 0.12}, {0.36, 0.14, 0.12});
        for (int i = 0; i < 4; ++i) tubo(Stoffa::ghisa, P().cg + V3{0.27 - 0.18 * i, 0, 0.0}, P().cg + V3{0.27 - 0.18 * i, 0, 0.25}, 0.075, 0.075, 10);
        // il grande faro centrale su una V rovesciata di piatti
        scegli(Organo::faro);
        const V3 c = P().cg;
        const bool due = s.stile == "lancia_1z";
        for (int l : due ? std::vector<int>{1, -1} : std::vector<int>{0}) {
            const V3 f = c + V3{0, l * 0.30, due ? -0.30 : 0.0};
            const double r = due ? 0.082 : 0.125;
            tornio(Stoffa::ottone, f - V3{0.10, 0, 0}, {1, 0, 0}, {{0, 0.0}, {0.01, 0.45 * r}, {0.05, 0.85 * r}, {0.16, r}, {0.18, 1.06 * r}, {0.195, 1.06 * r}, {0.195, 0.9 * r}}, 18);
            tornio(Stoffa::vetro_faro, f + V3{0.075, 0, 0}, {1, 0, 0}, {{0, 0.92 * r}, {0.018, 0.55 * r}, {0.024, 0.0}}, 16);
            if (!due) for (int v : {1, -1}) trave(Stoffa::ferro, f - V3{0.02, 0, 0.10}, {xm + 0.02, v * 0.34, 0.66}, 0.030, 0.010);
            else trave(Stoffa::ferro, f - V3{0.04, 0, 0.07}, {xm - 0.06, l * 0.36, 0.66}, 0.030, 0.012);
        }
    }

    void rotaie() {                                // dai lati del tetto, sopra il cofano, giù fin quasi a terra
        const double xt = g.rotaia, xm = s.misure.x_muso;
        for (int l : {1, -1}) {
            scegli(Organo::tagliafili, l);
            const double y = l * 0.415;
            const V3 pt[]{{g.fasce[2].x + 0.04, l * 0.47, s.scafo.tetto + 0.03}, {0.20, l * 0.43, 1.78}, {g.parabrezza + 0.10, y, 1.60}, {xm - 0.10, y, 1.50}, {xm + 0.28, y, 1.36}, {xt - 0.16, y, 1.06}, {xt - 0.03, y, 0.72}, {xt, y, 0.40}};
            for (std::size_t i = 0; i + 1 < std::size(pt); ++i) trave(Stoffa::ferro, pt[i], pt[i + 1], 0.016, 0.040);
            trave(Stoffa::ferro, pt[2], {g.parabrezza + 0.06, y, 1.29}, 0.022, 0.010), trave(Stoffa::ferro, pt[3], {xm - 0.13, l * 0.39, 1.23}, 0.022, 0.010);
            trave(Stoffa::ferro, pt[5], {xm + 0.02, l * 0.40, 0.72}, 0.026, 0.012), trave(Stoffa::ferro, pt[7] + V3{-0.01, 0, 0.03}, {xm + 0.02, l * 0.40, 0.58}, 0.026, 0.012);
        }
        scegli(Organo::tagliafili, 1);
        tubo(Stoffa::ferro, {xt - 0.12, -0.415, 0.93}, {xt - 0.12, 0.415, 0.93}, 0.010, 0.010, 6);
    }

    void torretta(int t) {
        const Torre& T = k.torri[S(t)];
        const auto &h = s.scafo;
        const double r = T.raggio, z0 = T.perno.z, alta = t == 0 ? h.torretta_h : h.torrettina_h, x = T.perno.x;
        const std::string mio = t == 0 ? "torretta" : "torrettina";
        for (int j = 0; j < 10; ++j) {
            nome(mio + ", lastra " + std::to_string(j + 1));
            const double a = 2 * PI * (j - 0.5) / 10, b = 2 * PI * (j + 0.5) / 10;
            rete(Stoffa::blindo, 6, 6, [&](double u, double w) { const double q = misto(a, b, u); return V3{x + r * std::cos(q), r * std::sin(q), z0 + alta * w}; });
            rete(Stoffa::blindo_dentro, 4, 1, [&](double u, double w) { const double q = misto(a, b, u); return V3{x + (r - 0.012) * std::cos(q), (r - 0.012) * std::sin(q), z0 + alta * w}; }, true);
            for (double z : {z0 + 0.008, z0 + alta - 0.004})
                rete(Stoffa::blindo, 6, 1, [&](double u, double w) { const double q = misto(a, b, u); return V3{x + (r + 0.010) * std::cos(q), (r + 0.010) * std::sin(q), z + 0.028 * (w - 0.5)}; });
        }
        nome("cielo della " + mio);
        const double bomba = t == 0 ? 0.035 : 0.030;
        auto cielo = [&](double q, double w) { return V3{x + r * w * std::cos(q), r * w * std::sin(q), z0 + alta + bomba * (1 - w * w)}; };
        rete(Stoffa::blindo, 32, 5, [&](double u, double w) { return cielo(2 * PI * u, std::max(1e-3, 1 - w)); });
        const bool sotto = t == 0 && k.torri.size() > 1;
        if (!sotto) {                              // la botola a due battenti, dietro
            const double bx = x - 0.30 * r / 0.715, l = 0.24 * r / 0.715, z = z0 + alta + bomba * 0.85 + 0.008;
            for (int v : {1, -1}) box(Stoffa::blindo, {bx, v * l * 0.51, z}, {l, l * 0.49, 0.006}), tubo(Stoffa::ferro, {bx - l * 0.6, v * l * 1.02, z}, {bx + l * 0.6, v * l * 1.02, z}, 0.010, 0.010, 6), tubo(Stoffa::ferro, {bx + 0.04, v * 0.05, z + 0.012}, {bx - 0.04, v * 0.05, z + 0.012}, 0.007, 0.007, 5);
        }
        for (const auto& a : k.armi) {             // le finestre
            if (a.torre != t) continue;
            const int j = static_cast<int>(std::lround(a.prua0 / (2 * PI / 10)));
            nome(mio + ", lastra " + std::to_string((j + 10) % 10 + 1));
            const double lz = 0.155, meta = 0.20 / r;
            rete(Stoffa::buio, 8, 1, [&](double u, double w) { const double q = a.prua0 + misto(-meta, meta, u); return V3{x + (r + 0.004) * std::cos(q), (r + 0.004) * std::sin(q), a.perno.z + lz * (w - 0.45)}; });
            for (double e : {-0.45, 0.55}) rete(Stoffa::blindo, 8, 1, [&](double u, double w) { const double q = a.prua0 + misto(-meta * 1.12, meta * 1.12, u); return V3{x + (r + 0.014) * std::cos(q), (r + 0.014) * std::sin(q), a.perno.z + lz * e + 0.030 * (w - 0.5)}; });
            for (double e : {-1.06, 1.06}) { const double q = a.prua0 + e * meta; trave(Stoffa::blindo, {x + (r + 0.010) * std::cos(q), (r + 0.010) * std::sin(q), a.perno.z - lz * 0.52}, {x + (r + 0.010) * std::cos(q), (r + 0.010) * std::sin(q), a.perno.z + lz * 0.62}, 0.028, 0.012); }
        }
    }

    void armi() {
        const bool st = s.stile == "lancia_1zm";
        for (const auto& a : k.armi) {
            parte = a.pezzo;
            const V3 o = a.perno;
            auto q = [&](double x, double y, double z) { return o + V3{x, y, z}; };
            if (st) {                              // St. Étienne: manicotto d'ottone scanalato attorno alla canna, scatola lunga, maniglie
                tornio(Stoffa::bronzo, q(-0.06, 0, 0), {1, 0, 0}, {{0, 0.030}, {0.02, 0.040}, {0.05, 0.040}, {0.055, 0.032}, {0.08, 0.032}, {0.085, 0.040}, {0.11, 0.040}, {0.115, 0.032}, {0.14, 0.032}, {0.145, 0.040}, {0.17, 0.040}, {0.175, 0.032}, {0.20, 0.032}, {0.205, 0.038}, {0.23, 0.038}, {0.24, 0.024}}, 14);
                tubo(Stoffa::acciaio, q(0.17, 0, 0), q(0.46, 0, 0), 0.016, 0.014, 10), tubo(Stoffa::acciaio, q(-0.06, 0, -0.050), q(0.36, 0, -0.045), 0.011, 0.011, 7);
                tornio(Stoffa::ferro, q(0.42, 0, 0), {1, 0, 0}, {{0, 0.020}, {0.04, 0.020}, {0.04, 0.008}}, 10);
                box(Stoffa::ferro, q(-0.33, 0, -0.01), {0.26, 0.038, 0.062}), box(Stoffa::bronzo, q(-0.20, 0.0, 0.055), {0.09, 0.030, 0.012});
                trave(Stoffa::ottone, q(-0.18, 0.05, 0.02), q(-0.18, 0.30, -0.03), 0.075, 0.006);      // il nastro che entra da sinistra
                tubo(Stoffa::ferro, q(-0.16, 0, 0.065), q(-0.16, 0, 0.105), 0.005, 0.005, 5);
            } else {                               // Maxim: la camicia dell'acqua, scanalata
                tornio(Stoffa::blindo, q(-0.10, 0, 0), {1, 0, 0}, {{0, 0.030}, {0.005, 0.048}, {0.46, 0.048}, {0.47, 0.030}, {0.47, 0.018}}, 16);
                for (int i = 0; i < 8; ++i) { const double w = 2 * PI * i / 8; tubo(Stoffa::blindo, q(-0.08, 0.048 * std::cos(w), 0.048 * std::sin(w)), q(0.35, 0.048 * std::cos(w), 0.048 * std::sin(w)), 0.005, 0.005, 5); }
                tubo(Stoffa::acciaio, q(0.36, 0, 0), q(0.46, 0, 0), 0.015, 0.018, 9);
                box(Stoffa::ferro, q(-0.35, 0, -0.01), {0.25, 0.040, 0.075});
                trave(Stoffa::legno_verniciato, q(-0.20, -0.05, 0.02), q(-0.20, -0.28, -0.06), 0.060, 0.008);
            }
            for (int l : {1, -1}) tubo(Stoffa::legno_verniciato, q(-0.66, l * 0.055, -0.05), q(-0.66, l * 0.055, 0.06), 0.016, 0.016, 7), tubo(Stoffa::ferro, q(-0.58, l * 0.03, 0.0), q(-0.66, l * 0.055, 0.0), 0.010, 0.010, 6);
        }
    }

    void sotto() {
        const auto& d = s.misure;
        const double xa = d.passo / 2, xp = -xa, xm = d.x_muso, zt = 0.62;
        for (int l : {1, -1}) scegli(Organo::longherone, l), box(Stoffa::vernice, {(xm + g.coda) / 2, l * 0.41, zt}, {(xm - g.coda) / 2 - 0.05, 0.022, 0.070});
        scegli(Organo::telaio);
        for (double x : {xm - 0.10, xa - 0.6, 0.0, xp + 0.6, xp - 0.5, g.coda + 0.10}) box(Stoffa::vernice, {x, 0, zt}, {0.035, 0.40, 0.050});
        tubo(Stoffa::ferro, {xm - 0.03, 0, 0.58}, {xm + 0.14, 0, 0.58}, 0.018, 0.018, 7);
        scegli(Organo::cambio), box(Stoffa::ghisa, P().cg, {0.24, 0.15, 0.14});
        scegli(Organo::albero), tubo(Stoffa::ferro, P().cg + V3{P().semi.x, 0, 0.05}, P().cg - V3{P().semi.x, 0, 0.05}, 0.032, 0.032, 8);
        scegli(Organo::marmitta), tubo(Stoffa::ferro, P().cg - V3{0.34, 0, 0}, P().cg + V3{0.34, 0, 0}, 0.075, 0.075, 12), tubo(Stoffa::ferro, P().cg - V3{0.34, 0, 0}, P().cg - V3{1.35, -0.12, 0.04}, 0.024, 0.024, 7);
        for (int a = 0; a < 2; ++a) {
            const double x = a == 0 ? xa : xp, r = a == 0 ? d.raggio_a : d.raggio_p, car = (a == 0 ? d.carreggiata_a : d.carreggiata_p) / 2, lg = (a == 0 ? d.largo_a : d.largo_p) / 2;
            scegli(Organo::assale, 0, a);
            if (a == 0) for (int l : {1, -1}) trave(Stoffa::ferro, {x, 0, r - 0.08}, {x, l * 0.42, r - 0.08}, 0.050, 0.065), trave(Stoffa::ferro, {x, l * 0.42, r - 0.08}, {x, l * (car - lg - 0.02), r}, 0.050, 0.060);
            else trave(Stoffa::ferro, {x, -car + lg, r}, {x, car - lg, r}, 0.080, 0.080), palla(Stoffa::ghisa, {x, 0, r}, {0.17, 0.15, 0.17}, 12, 8);
            for (int l : {1, -1}) {
                scegli(Organo::balestra, l, a);
                const V3 c = P().cg;
                const double h = P().semi.x;
                for (int f = 0; f < 5; ++f) {
                    const double q = h * (1 - 0.17 * f);
                    for (int su : {0, 1}) rete(Stoffa::foglia, 8, 1, [&](double u, double w) { const double t = 2 * u - 1; return V3{c.x + q * t, c.y + (w - 0.5) * 0.06, c.z + 0.09 * (q / h) * (q / h) * t * t - 0.013 * f - su * 0.011}; }, su == 1);
                }
                scegli(Organo::ruota, l, a), ruota({x, l * car, r}, r, lg, l, a == 1);
            }
        }
        for (int l : {1, -1}) {                    // davanti un parafango di lamiera, dietro lo scudo a ferro di cavallo
            scegli(Organo::parafango, l);
            const double yc = l * d.carreggiata_a / 2, R = d.raggio_a + 0.075;
            for (int su : {0, 1}) rete(Stoffa::vernice, 14, 2, [&](double u, double w) { const double q = misto(0.35, PI - 0.25, u); return V3{xa + R * std::cos(q), yc + (w - 0.5) * 0.21, d.raggio_a + (R - su * 0.004) * std::sin(q)}; }, su == 1);
            for (double q : {0.9, 2.2}) trave(Stoffa::ferro, {xa + 0.35 * std::cos(q), l * 0.42, 0.62}, {xa + R * std::cos(q), yc - l * 0.08, d.raggio_a + R * std::sin(q)}, 0.020, 0.010);
            nome(l > 0 ? "fiancata sotto la torretta sinistra" : "fiancata sotto la torretta destra");
            const double yp = l * (d.carreggiata_p / 2), Rp = d.raggio_p + 0.085, lp = d.largo_p / 2 + 0.02;
            for (int su : {0, 1}) rete(Stoffa::blindo, 18, 2, [&](double u, double w) { const double q = misto(-0.05, PI + 0.05, u); return V3{xp + Rp * std::cos(q), yp + (w * 2 - 1) * lp, d.raggio_p + (Rp - su * 0.006) * std::sin(q)}; }, su == 1);
            rete(Stoffa::blindo, 18, 1, [&](double u, double w) { const double q = misto(-0.05, PI + 0.05, u), rr = Rp - 0.075 * w; return V3{xp + rr * std::cos(q), yp + l * lp, d.raggio_p + rr * std::sin(q)}; }, l < 0);
        }
        if (const int sc = k.trova("ruota di scorta"); sc >= 0) {
            parte = sc;
            const V3 c = P().cg;
            tornio(Stoffa::pneumatico, c - V3{0, 0, 0.0675}, {0, 0, 1}, {{0, 0.335}, {0.0, 0.42}, {0.035, 0.462}, {0.10, 0.462}, {0.135, 0.42}, {0.135, 0.335}}, 26);
            tornio(Stoffa::blindo, c - V3{0, 0, 0.030}, {0, 0, 1}, {{0, 0.0}, {0.0, 0.335}, {0.06, 0.335}, {0.06, 0.0}}, 22);
        }
    }
    void ruota(V3 c, double r, double lg, int l, bool gemella) {      // dischi pieni di lamiera, pneumatici ad alta pressione, lisci e quasi bianchi [F]
        const V3 y{0, static_cast<double>(l), 0};
        auto gomma = [&](double y0, double largo) {
            const double in = r - 0.125, m_ = largo / 2;
            tornio(Stoffa::pneumatico, c + y * (y0 - m_), y, {{0.012, in}, {0.0, r - 0.075}, {0.008, r - 0.035}, {0.030, r - 0.008}, {m_, r}, {largo - 0.030, r - 0.008}, {largo - 0.008, r - 0.035}, {largo, r - 0.075}, {largo - 0.012, in}}, 32);
            tornio(Stoffa::vernice, c + y * (y0 - m_), y, {{0.010, in}, {0.006, in + 0.012}, {0.020, in - 0.012}, {largo - 0.020, in - 0.012}, {largo - 0.006, in + 0.012}, {largo - 0.010, in}}, 32);
        };
        const double in = r - 0.137;
        if (gemella) gomma(lg - 0.0675, 0.135), gomma(-lg + 0.0675, 0.135);
        else gomma(0, 2 * lg);
        const double fuori = gemella ? lg - 0.030 : 0.034;
        tornio(Stoffa::vernice, c + y * (fuori - 0.05), y, {{0.012, in}, {0.020, in - 0.05}, {0.052, 0.155}, {0.052, 0.110}, {0.085, 0.100}, {0.115, 0.075}, {0.125, 0.0}}, 28);
        tornio(Stoffa::vernice, c + y * (gemella ? -lg + 0.02 : -0.03), y, {{0.0, 0.0}, {0.0, in}}, 24);
        for (int i = 0; i < 8; ++i) { const double q = 2 * PI * i / 8; tubo(Stoffa::acciaio, c + y * (fuori - 0.002) + V3{0.132 * std::cos(q), 0, 0.132 * std::sin(q)}, c + y * (fuori + 0.014) + V3{0.132 * std::cos(q), 0, 0.132 * std::sin(q)}, 0.011, 0.011, 6); }
    }
    void dentro() {
        scegli(Organo::pianale);
        for (std::size_t i = 1; i + 1 < g.fasce.size(); ++i) {      // le tavole seguono i fianchi
            const auto &a = g.fasce[i], &b = g.fasce[i + 1];
            rete(Stoffa::assito, 2, 2, [&](double u, double w) { return V3{misto(b.x, a.x, u), (2 * w - 1) * (misto(b.y, a.y, u) - 0.015), s.scafo.fondo + 0.04}; });
        }
        scegli(Organo::volante);
        const V3 c = P().cg, a = unita({-0.62, 0, 0.78}), y{0, 1, 0}, x = vett(y, a);
        rete(Stoffa::volantino, 22, 6, [&](double u, double w) { const double q = 2 * PI * u, h = 2 * PI * w; return c + (x * std::cos(q) + y * std::sin(q)) * (0.185 + 0.014 * std::cos(h)) + a * (0.014 * std::sin(h)); });
        for (int i = 0; i < 4; ++i) { const double q = PI / 4 + PI / 2 * i; trave(Stoffa::ferro, c - a * 0.02, c + (x * std::cos(q) + y * std::sin(q)) * 0.18, 0.020, 0.008); }
        for (int l : {1, -1}) scegli(Organo::sedile, l), box(Stoffa::pelle_sedile, P().cg, {0.19, 0.19, 0.04}), box(Stoffa::pelle_sedile, P().cg + V3{-0.21, 0, 0.22}, {0.025, 0.18, 0.17}), box(Stoffa::ferro, P().cg - V3{0, 0, 0.13}, {0.16, 0.16, 0.09});
        scegli(Organo::serbatoio);
        tornio(Stoffa::blindo, P().cg - V3{0, 0, P().semi.z}, {0, 0, 1}, {{0, 0.0}, {0, P().semi.x}, {2 * P().semi.z, P().semi.x}, {2 * P().semi.z, 0.0}}, 18);
        parte = k.trova("cassette dei nastri");
        for (int i = 0; i < 6; ++i) box(Stoffa::cassa, P().cg + V3{0.24 - 0.24 * (i % 3), 0, i / 3 ? 0.085 : -0.085}, {0.11, 0.18, 0.08});
        scegli(Organo::cruscotto), box(Stoffa::legno_verniciato, P().cg, P().semi);
    }
    void tutta() {
        g = scafo_blindata(s);
        sotto(), dentro(), scafo(), muso(), rotaie();
        for (std::size_t t = 0; t < k.torri.size(); ++t) torretta(static_cast<int>(t));
        armi();
    }
};
}  // namespace

Modello modello_blindata(const Mezzo& k) {
    Blindatore b{{k, k.scheda(), {}, 0}, {}};
    b.tutta();
    return std::move(b.m);
}

}  // namespace kots
