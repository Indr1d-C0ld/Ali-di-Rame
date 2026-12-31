// I campi di volo da vicino: hangar di tela su telaio di abete, tende, baracche, manica a vento, fusti. Le forme sono quelle contro cui si urta (nucleo/campo.cpp).

#include <array>
#include <functional>

#include "nucleo/sangue.hpp"
#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"
#include "fili.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }

struct Tendaio {                   // assi della cosa: x verso l'ingresso, y a sinistra, z in alto
    const Cosa& c;
    Modello m;
    double tempo = 0;
    template <class F>
    void con(Stoffa st, const F& f, int pezzo = 0) {
        const std::size_t n = m.t.size();
        f();
        for (std::size_t i = n; i < m.t.size(); ++i) m.t[i].stoffa = static_cast<std::uint8_t>(st), m.t[i].contorno = static_cast<std::int16_t>(pezzo);
    }
    void rete(Stoffa st, int nu, int nv, const std::function<V3(double, double)>& f, int pezzo = 0) { con(st, [&] { m.griglia(0, Mat::metallo, nu, nv, f); }, pezzo); }
    void box(Stoffa st, V3 p, V3 semi, int pezzo = 0) { con(st, [&] { m.scatola(0, Mat::metallo, p, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, semi); }, pezzo); }
    void trave(Stoffa st, V3 a, V3 b, double lato, int pezzo = 0) {
        const V3 x = unita(b - a), y = unita(std::abs(x.z) > 0.95 ? V3{0, 1, 0} : vett({0, 0, 1}, x)), z = vett(x, y);
        con(st, [&] { m.scatola(0, Mat::metallo, (a + b) * 0.5, x, y, z, {norma(b - a) / 2, lato / 2, lato / 2}); }, pezzo);
    }
    void tubo(Stoffa st, V3 a, V3 b, double ra, double rb, int n = 8, int pezzo = 0) { con(st, [&] { m.tubo(0, Mat::metallo, a, b, ra, rb, n); }, pezzo); }

    // la tela fra due centine fa pancia, e lungo i fili si tende
    void capannone(bool grande, int fine) {
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, gr = grande ? c.semi.z * 1.04 : c.semi.z * 0.80, giu = c.rotta;
        const int campate = grande ? 9 : 4, fitto = fine ? 3 : 1;
        const double passo = 2 * X / campate, onda = grande ? 0.10 : 0.07;
        // il crollo: le centine vanno giù una dopo l'altra, dalla parte dell'ingresso
        auto cala = [&](V3 p) {
            if (giu <= 0) return p;
            const double q = std::clamp(giu * 1.6 - 0.6 * (X - p.x) / (2 * X), 0.0, 1.0), r = rumore(p.x * 0.7 + c.seme % 100, p.y * 0.7, 401) - 0.5;
            return V3{p.x - 1.3 * q * p.z / h, p.y * (1 + 0.10 * q) + 0.5 * q * r, p.z * (1 - 0.82 * q) + 0.5 * q * std::abs(r) * p.z / h};
        };
        auto pancia = [&](double x) { return onda * std::pow(std::abs(std::sin(PI * (x + X) / passo)), 1.4); };
        const int nx = campate * fitto * (fine ? 2 : 1);
        for (double k : {1.0, -1.0}) {
            rete(Stoffa::telo_hangar, nx, fine ? 5 : 1, [&](double u, double w) { const double x = X * (1 - 2 * u); return cala({x, k * (Y + 0.35 * (1 - w) * (grande ? 1.0 : 0.5) - 0.6 * pancia(x) * std::sin(PI * w)), gr * w}); }, k > 0 ? 1 : 2);
            rete(Stoffa::telo_hangar, nx, fine ? 8 : 2, [&](double u, double w) { const double x = X * (1 - 2 * u); return cala({x, k * (Y + 0.12) * (1 - w), gr + (h - gr) * w - pancia(x) * (0.5 + 0.5 * std::sin(PI * w))}); }, k > 0 ? 3 : 4);
        }
        // il fondo e il timpano sopra l'ingresso
        rete(Stoffa::telo_hangar, fine ? 14 : 2, fine ? 6 : 2, [&](double u, double w) { const double y = Y * (1 - 2 * u), cima = h - (h - gr) * std::abs(y) / Y; return cala({-X - 0.05 * std::sin(y * 3) * std::sin(PI * w), y, cima * w}); }, 5);
        const double luce = grande ? gr + 0.55 : gr + 0.35;
        rete(Stoffa::telo_hangar, fine ? 14 : 2, 2, [&](double u, double w) { const double y = Y * (1 - 2 * u), cima = h - (h - gr) * std::abs(y) / Y, sotto = std::min(cima, luce); return cala({X + 0.03, y, sotto + (cima - sotto) * w}); }, 6);
        // le tende dell'ingresso, raccolte ai lati
        for (double k : {1.0, -1.0})
            rete(Stoffa::telo_hangar, fine ? 18 : 3, fine ? 4 : 1, [&](double u, double w) { const double y = k * (Y - 0.1 - (grande ? 2.1 : 1.2) * u * (1 - 0.35 * std::sin(PI * std::min(1.0, w * 1.4)))), cima = std::min(luce, h - (h - gr) * std::abs(y) / Y); return cala({X + 0.08 + 0.16 * std::sin(u * (grande ? 34 : 22)) * (1 - 0.4 * w), y, 0.05 + (cima - 0.05) * w}); }, k > 0 ? 7 : 8);
        if (!fine) return;
        for (int i = 0; i <= campate; ++i) {   // dentro: ritti, puntoni, catena
            const double x = X - i * passo - (i == campate ? -0.15 : i == 0 ? 0.12 : 0.0);
            for (double k : {1.0, -1.0}) {
                trave(Stoffa::legno_grezzo, cala({x, k * (Y - 0.14), 0}), cala({x, k * (Y - 0.14), gr}), 0.11, 9), trave(Stoffa::legno_grezzo, cala({x, k * (Y - 0.14), gr - 0.05}), cala({x, 0, h - 0.18}), 0.10, 9);
                if (grande) trave(Stoffa::legno_grezzo, cala({x, k * (Y - 0.14), gr * 0.55}), cala({x, k * (Y - 2.4), gr + (h - gr) * 0.20}), 0.07, 9);
            }
            if (grande) trave(Stoffa::legno_grezzo, cala({x, -Y * 0.62, gr + (h - gr) * 0.36}), cala({x, Y * 0.62, gr + (h - gr) * 0.36}), 0.07, 9);
        }
        if (grande)   // le assi e i sacchi che tengono il bordo a terra
            for (double k : {1.0, -1.0})
                for (int i = 0; i < 12; ++i) con(Stoffa::sacco, [&] { m.ellissoide(0, Mat::metallo, cala({X - 1.0 - i * (2 * X - 2) / 11, k * (Y + 0.52), 0.10}), {0.30, 0.17, 0.12}, 8, 5); }, 10 + i % 2);
    }
    // Lamiera ondulata su un'ossatura di legno: fianchi dritti, tetto a due falde, le due ante scorrevoli aperte [F63: gli hangar di lamiera delle fotografie; le misure sono S]
    void capannone_di_lamiera(int fine) {
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, gr = h * 0.70, giu = c.rotta;
        auto cala = [&](V3 p) {
            if (giu <= 0) return p;
            const double q = std::clamp(giu * 1.6 - 0.6 * (X - p.x) / (2 * X), 0.0, 1.0), r = rumore(p.x * 0.7 + c.seme % 100, p.y * 0.7, 401) - 0.5;
            return V3{p.x - 0.8 * q * p.z / h, p.y * (1 + 0.14 * q) + 0.7 * q * r, p.z * (1 - 0.80 * q) + 0.6 * q * std::abs(r) * p.z / h};
        };
        const int nx = fine ? 13 : 2;
        for (double k : {1.0, -1.0}) {
            rete(Stoffa::lamiera, nx, fine ? 3 : 1, [&](double u, double w) { return cala({X * (1 - 2 * u), k * Y, gr * w}); }, k > 0 ? 1 : 2);
            rete(Stoffa::lamiera, nx, fine ? 5 : 1, [&](double u, double w) { return cala({(X + 0.25) * (1 - 2 * u), k * (Y + 0.35) * (1 - w), gr - 0.10 + (h - gr + 0.12) * w}); }, k > 0 ? 3 : 4);
        }
        rete(Stoffa::lamiera, fine ? 12 : 2, fine ? 3 : 1, [&](double u, double w) { const double y = Y * (1 - 2 * u), cima = h - (h - gr) * std::abs(y) / Y; return cala({-X, y, cima * w}); }, 5);
        const double luce = gr - 0.15;
        rete(Stoffa::lamiera, fine ? 12 : 2, 1, [&](double u, double w) { const double y = Y * (1 - 2 * u), cima = h - (h - gr) * std::abs(y) / Y; return cala({X, y, luce + (cima - luce) * w}); }, 6);
        for (double k : {1.0, -1.0}) rete(Stoffa::lamiera, fine ? 4 : 1, fine ? 2 : 1, [&](double u, double w) { return cala({X + 0.10, k * (Y + 1.2 - 3.6 * u), luce * w}); }, k > 0 ? 7 : 8);
        if (!fine) return;
        trave(Stoffa::legno_grezzo, cala({X + 0.14, -Y - 1.3, luce + 0.06}), cala({X + 0.14, Y + 1.3, luce + 0.06}), 0.12, 9);      // la rotaia delle ante
        for (int i = 0; i <= 6; ++i) {
            const double x = X - 0.14 - i * (2 * X - 0.28) / 6;
            for (double k : {1.0, -1.0}) trave(Stoffa::legno_grezzo, cala({x, k * (Y - 0.12), 0}), cala({x, k * (Y - 0.12), gr}), 0.15, 9), trave(Stoffa::legno_grezzo, cala({x, k * (Y - 0.12), gr - 0.10}), cala({x, 0, h - 0.18}), 0.13, 9), trave(Stoffa::legno_grezzo, cala({x, k * (Y - 0.12), gr - 1.5}), cala({x, k * (Y - 2.0), gr + (h - gr) * 0.14}), 0.09, 9);
            trave(Stoffa::legno_grezzo, cala({x, -Y + 0.12, gr - 0.02}), cala({x, Y - 0.12, gr - 0.02}), 0.12, 9);
        }
    }
    // Il carrello di legno su cui si tirano in secco gli idrovolanti: due lungheroni, due selle a V foderate, due ruote [F63: le fotografie; le misure sono S]
    void invaso(int fine) {
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z;
        for (double k : {1.0, -1.0}) trave(Stoffa::legno_grezzo, {-X, k * Y * 0.55, 0.24}, {X, k * Y * 0.55, 0.24}, 0.13, 1);
        for (double j : {0.72, -0.72}) {
            const double x = j * X;
            trave(Stoffa::legno_grezzo, {x, -Y, 0.36}, {x, Y, 0.36}, 0.12, 2);
            for (double k : {1.0, -1.0}) trave(Stoffa::legno_grezzo, {x, k * 0.05, 0.44}, {x, k * Y * 0.9, h - 0.10}, 0.11, 3), trave(Stoffa::sacco, {x, k * 0.05, 0.50}, {x, k * Y * 0.9, h - 0.04}, 0.07, 4), trave(Stoffa::legno_grezzo, {x, k * Y * 0.86, 0.36}, {x, k * Y * 0.86, h - 0.14}, 0.08, 5);
        }
        for (double k : {1.0, -1.0}) tubo(Stoffa::legno_grezzo, {0, k * (Y + 0.02), 0.27}, {0, k * (Y + 0.12), 0.27}, 0.27, 0.27, fine ? 16 : 9, 6), tubo(Stoffa::ferro, {0, k * (Y - 0.02), 0.27}, {0, k * (Y + 0.16), 0.27}, 0.05, 0.05, 8, 7);
        tubo(Stoffa::ferro, {0, -Y, 0.27}, {0, Y, 0.27}, 0.025, 0.025, 6, 8);
        trave(Stoffa::legno_grezzo, {X, 0, 0.24}, {X + 1.4, 0, 0.10}, 0.08, 9);      // il timone, per tirarlo
    }
    void baracca(int fine) {
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, gr = h * 0.70;
        for (double k : {1.0, -1.0}) {
            rete(Stoffa::legno_grezzo, 1, 1, [&](double u, double w) { return V3{k * X, Y * (1 - 2 * u), gr * w}; }, 1);
            rete(Stoffa::legno_grezzo, 2, 1, [&](double u, double w) { const double x = X * (1 - 2 * u), cima = gr + (h - gr) * (1 - std::abs(x) / X); return V3{x, k * Y, cima * w}; }, 2);
            rete(Stoffa::carta_catramata, 6, 2, [&](double u, double w) { return V3{k * (X + 0.30) * (1 - w), (Y + 0.25) * (1 - 2 * u), gr - 0.10 + (h - gr + 0.12) * w}; }, k > 0 ? 3 : 4);
        }
        if (!fine) return;
        box(Stoffa::legno_grezzo, {X + 0.02, 1.2, 1.0}, {0.03, 0.46, 1.0}, 5);          // la porta
        for (double y : {-1.5, -3.6, 3.4}) {
            box(Stoffa::vetro_faro, {X + 0.005, y, 1.45}, {0.012, 0.42, 0.36}, 6);
            for (double d : {-0.46, 0.0, 0.46}) box(Stoffa::legno_grezzo, {X + 0.03, y + d, 1.45}, {0.02, 0.035, 0.42}, 7);
            for (double d : {-0.40, 0.40}) box(Stoffa::legno_grezzo, {X + 0.03, y, 1.45 + d}, {0.02, 0.48, 0.035}, 7);
        }
        tubo(Stoffa::ferro, {-X * 0.4, -Y * 0.5, h - 0.7}, {-X * 0.4, -Y * 0.5, h + 0.75}, 0.07, 0.07, 9, 8), tubo(Stoffa::ferro, {-X * 0.4, -Y * 0.5, h + 0.78}, {-X * 0.4, -Y * 0.5, h + 0.90}, 0.15, 0.02, 9, 8);
        box(Stoffa::legno_grezzo, {X + 0.35, 1.2, 0.08}, {0.32, 0.55, 0.08}, 9);
    }
    void fusto() {
        const double r = c.semi.x, h = 2 * c.semi.z;
        const std::array<std::array<double, 2>, 12> pr{{{0, 0.001}, {0, 0.95}, {0.02, 1.0}, {0.32, 0.97}, {0.33, 1.03}, {0.36, 1.03}, {0.37, 0.97}, {0.64, 0.97}, {0.65, 1.03}, {0.68, 1.03}, {0.98, 1.0}, {1.0, 0.95}}};
        const bool giu = c.rotta > 0.3;
        auto P = [&](double z, double q, double g) { const V3 p{r * q * std::cos(g), r * q * std::sin(g), h * z}; return giu ? V3{p.z - h / 2, p.y, r + p.x} : p; };
        for (std::size_t i = 0; i + 1 < pr.size(); ++i) rete(Stoffa::latta, 14, 1, [&](double u, double w) { return P(misto(pr[i][0], pr[i + 1][0], w), misto(pr[i][1], pr[i + 1][1], w), 2 * PI * u); });
        rete(Stoffa::latta, 14, 1, [&](double u, double w) { return P(0.97, 0.95 * (1 - w) + 0.001, 2 * PI * u); });
        const V3 t = P(0.97, 0.55, 0.6), n = giu ? V3{1, 0, 0} : V3{0, 0, 1};
        tubo(Stoffa::ferro, t, t + n * 0.035, 0.035, 0.030, 7);
    }
    void manica(V3 vento) {        // vento negli assi della cosa
        const double h = 2 * c.semi.z, v = norma(vento), tesa = liscio(0.5, 7.5, v);
        tubo(Stoffa::legno_grezzo, {0, 0, 0}, {0, 0, h}, 0.065, 0.045, 8, 1);
        for (int i = 0; i < 3; ++i) { const double g = i * 2.094; tubo(Stoffa::legno_grezzo, {0, 0, 1.4}, {1.1 * std::cos(g), 1.1 * std::sin(g), 0}, 0.035, 0.035, 6, 1); }
        V3 d = v > 0.2 ? unita(V3{vento.x, vento.y, 0}) : V3{1, 0, 0};
        const V3 lato{-d.y, d.x, 0};
        V3 p{0, 0, h - 0.25};
        tubo(Stoffa::ferro, p, p + d * 0.22, 0.012, 0.012, 5, 2);
        p += d * 0.22;
        std::array<V3, 13> asse{}, dir{};
        for (int i = 0; i <= 12; ++i) {   // si affloscia col poco vento e sbatte col molto
            const double q = i / 12.0, scende = misto(1.45, 0.10, tesa) * liscio(0.0, 0.25, q + 0.12), sb = 0.12 * tesa * std::sin(q * 7 - tempo * (5 + v)) * q;
            const V3 a = unita(d * std::cos(scende) + lato * sb + V3{0, 0, -std::sin(scende) + 0.6 * sb});
            asse[S(i)] = p, dir[S(i)] = a, p += a * (2.6 / 12);
        }
        rete(Stoffa::telo_manica, 14, 12, [&](double u, double w) {
            const int i = std::min(12, static_cast<int>(w * 12 + 0.5));
            const double r = misto(0.30, 0.13, w) * (1 - (1 - tesa) * 0.45 * std::abs(std::sin(PI * u))), g = 2 * PI * u;
            const V3 s1 = unita(vett(dir[S(i)], V3{0, 0, 1}) + lato * 1e-3), s2 = vett(s1, dir[S(i)]);
            return asse[S(i)] + s1 * (r * std::cos(g)) + s2 * (r * std::sin(g));
        }, 3);
    }
    // ---- le retrovie
    void ruota(V3 a, double r, double largo, bool raggi, int pezzo) {      // il mozzo in a, l'asse lungo y
        const int n = raggi ? 16 : 9;
        rete(Stoffa::ferro, n, 1, [&](double u, double w) { return a + V3{r * std::cos(2 * PI * u), largo * (w - 0.5), r * std::sin(2 * PI * u)}; }, pezzo);
        if (!raggi) { for (double k : {0.5, -0.5}) rete(Stoffa::ferro, n, 1, [&](double u, double w) { return a + V3{r * w * std::cos(2 * PI * u), largo * k, r * w * std::sin(2 * PI * u)}; }, pezzo); return; }
        for (double k : {0.5, -0.5}) rete(Stoffa::legno_grezzo, n, 1, [&](double u, double w) { return a + V3{r * (0.84 + 0.16 * w) * std::cos(2 * PI * u), largo * k, r * (0.84 + 0.16 * w) * std::sin(2 * PI * u)}; }, pezzo);
        for (int i = 0; i < 10; ++i) { const double g = 2 * PI * i / 10; trave(Stoffa::legno_grezzo, a, a + V3{0.88 * r * std::cos(g), 0, 0.88 * r * std::sin(g)}, 0.045, pezzo); }
        tubo(Stoffa::ferro, a - V3{0, largo * 0.9, 0}, a + V3{0, largo * 0.9, 0}, 0.075, 0.06, 7, pezzo);
    }
    void conica(int fine) {                   // la tenda a cono: un palo in mezzo, il muretto di tela, i teli tirati fra i picchetti
        const double R = c.semi.x, h = 2 * c.semi.z, muro = 0.42, giu = c.rotta;
        const int n = fine ? 32 : 10;
        auto cala = [&](V3 q) { const double r = rumore(q.x + c.seme % 90, q.y, 403) - 0.5; return V3{q.x * (1 + 0.15 * giu) + giu * r, q.y * (1 + 0.15 * giu), q.z * (1 - 0.90 * giu) + 0.35 * giu * std::abs(r)}; };
        auto tesa = [&](double u) { return 1 - (fine ? 0.045 * std::pow(std::abs(std::sin(PI * 16 * u)), 0.7) : 0.02); };
        rete(Stoffa::telo_tenda, n, 1, [&](double u, double w) { const double g = 2 * PI * u, r = R * tesa(u) * (1 - 0.02 * w); return cala({r * std::cos(g), r * std::sin(g), muro * w}); }, 1);
        rete(Stoffa::telo_tenda, n, fine ? 7 : 2, [&](double u, double w) { const double g = 2 * PI * u, r = (R * 1.03 * tesa(u)) * (1 - w) + 0.09 * w - 0.12 * std::sin(PI * w); return cala({r * std::cos(g), r * std::sin(g), muro + (h - muro) * w}); }, 2);
        if (giu < 0.4) tubo(Stoffa::legno_grezzo, {0, 0, h - 0.1}, {0, 0, h + 0.22}, 0.035, 0.02, 6, 3);
        if (!fine || giu > 0.3) return;
        rete(Stoffa::coperta, 2, 10, [&](double u, double w) { const double g = (u - 0.5) * 0.34 * (1 - 0.8 * w), z = (muro + 1.45) * w, q = std::max(0.0, z - muro) / (h - muro), r = (z < muro ? R * 1.0 : R * 1.03 * (1 - q) + 0.09 * q - 0.12 * std::sin(PI * q)) + 0.035; return V3{r * std::cos(g), r * std::sin(g), z}; }, 4);      // l'apertura, scura
        for (int i = 0; i < 16; ++i) { const double g = 2 * PI * (i + 0.5) / 16; trave(Stoffa::legno_grezzo, V3{(R + 0.75) * std::cos(g), (R + 0.75) * std::sin(g), 0}, V3{(R + 0.70) * std::cos(g), (R + 0.70) * std::sin(g), 0.16}, 0.04, 5); }
    }
    void tendina(int fine) {                  // teli da tenda abbottonati insieme, bassi, a due spioventi; attorno il fossetto per l'acqua
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, giu = c.rotta;
        auto cala = [&](V3 q) { const double r = rumore(q.x + c.seme % 90, q.y * 1.3, 405) - 0.5; return V3{q.x + 0.5 * giu * r, q.y * (1 + 0.2 * giu), q.z * (1 - 0.88 * giu) + 0.3 * giu * std::abs(r)}; };
        const int nx = fine ? 12 : 2;
        for (double k : {1.0, -1.0}) rete(Stoffa::telo_tenda, nx, fine ? 6 : 1, [&](double u, double w) { const double x = (X + 0.35 * (1 - w)) * (1 - 2 * u), s = 0.07 * std::pow(std::abs(std::sin(PI * 3 * u)), 0.8); return cala({x, k * (Y * (1 - w) + 0.02), h * w - s * std::sin(PI * w) - 0.4 * s * w}); }, k > 0 ? 1 : 2);
        for (double k : {1.0, -1.0}) rete(Stoffa::telo_tenda, fine ? 8 : 2, fine ? 4 : 1, [&](double u, double w) { const double y = Y * (1 - 2 * u); return cala({k * (X + 0.35 * (1 - w)), y * (1 - w), h * w * 0.98}); }, 3);
        if (fine && giu < 0.3) for (double k : {1.0, -1.0}) for (double x : {-X, 0.0, X}) trave(Stoffa::legno_grezzo, {x, k * (Y + 0.35), 0}, {x, k * (Y + 0.30), 0.14}, 0.04, 5);
    }
    // I pezzi di linea. Misure: canna e calibro dalle tavole [F]; ruote, scudi e code guardati sulle fotografie d'epoca [S]
    void pezzo_in_batteria(int fine, double giu) {
        const PezzoDiLinea& b = bocca_di(c.pezzo);
        const bool lungo = c.pezzo == Pezzo::c149_35, spezzato = c.pezzo == Pezzo::c75_11, obice = c.pezzo == Pezzo::h10_m14 || c.pezzo == Pezzo::h15_m14;
        const double R = lungo ? 0.78 : c.pezzo == Pezzo::h15_m14 ? 0.72 : 0.65, Y = lungo ? 0.80 : c.pezzo == Pezzo::h15_m14 ? 0.82 : 0.74;       // ruota, mezza carreggiata
        const double indietro = c.rinculo > 0 ? std::sin(PI * std::pow(c.rinculo, 1.7) * 0.999) : 0.0;
        const int n = fine ? 16 : 6;
        const std::size_t da = m.v.size();
        const double alzo = giu > 0 ? -0.10 : b.alzo;
        const V3 o{0.05, 0, b.giunto - giu}, su{std::cos(alzo), 0, std::sin(alzo)}, alto{-su.z, 0, su.x};
        auto canna = [&](double x0, double x1, double r0, double r1, double sopra = 0, int pz = 5) { const V3 s = lungo ? V3{} : su * (-0.85 * indietro * b.lunga / 1.5); tubo(Stoffa::acciaio, o + s + su * x0 + alto * sopra, o + s + su * x1 + alto * sopra, r0, r1, n, pz); };
        if (lungo) {                          // niente freno: la canna sta alta sulle orecchie di lamiera, le ruote hanno le piastre, dietro le rampe
            canna(-1.75, -0.75, 0.235, 0.225), canna(-0.75, 0.55, 0.205, 0.195), canna(0.55, b.lunga, 0.165, 0.118), canna(b.lunga - 0.10, b.lunga + 0.02, 0.140, 0.140, 0, 6), canna(-1.95, -1.75, 0.13, 0.21, 0, 6);
            tubo(Stoffa::acciaio, o + V3{0, -0.42, 0}, o + V3{0, 0.42, 0}, 0.10, 0.10, n, 6);
            for (double k : {1.0, -1.0}) {
                con(Stoffa::latta, [&] { m.griglia(0, Mat::metallo, 1, fine ? 6 : 2, [&](double u, double w) { return V3{misto(-0.95, 0.42, u) * misto(1.0, 0.28, w) + 0.05, k * 0.36, misto(0.62, b.giunto + 0.10 - giu, w)}; }); }, 7);      // le orecchie, a trapezio
                trave(Stoffa::latta, {0.35, k * 0.36, 0.85 - giu}, {-3.55, k * 0.26, 0.20}, 0.20, 9);
            }
            if (fine) for (double x : {-1.1, -2.2, -3.3}) box(Stoffa::latta, {x, 0, 0.85 - (0.35 - x) / 3.9 * 0.65}, {0.05, 0.28, 0.07}, 9);
            if (fine) tubo(Stoffa::ferro, o + su * -1.2 + V3{0, 0, -0.95}, o + su * -1.2, 0.045, 0.045, 8, 9), box(Stoffa::legno_grezzo, {-3.35, 0, 0.08}, {0.45, 0.55, 0.06}, 10);
        } else {                              // culla con freno sotto la canna, scudo, coda
            const double cal = c.pezzo == Pezzo::h15_m14 ? 1.45 : obice ? 1.12 : 0.82;
            canna(-0.62 * cal, 0.30 * cal, 0.120 * cal, 0.112 * cal), canna(0.30 * cal, b.lunga, 0.096 * cal, 0.076 * cal), canna(b.lunga - 0.07, b.lunga + 0.015, 0.092 * cal, 0.092 * cal, 0, 6);
            const V3 culatta = o + su * (-0.70 * cal - 0.85 * indietro * b.lunga / 1.5);
            con(Stoffa::acciaio, [&] { m.scatola(0, Mat::metallo, culatta, su, {0, 1, 0}, alto, {0.13 * cal, 0.135 * cal, 0.125 * cal}); }, 6);
            con(Stoffa::latta, [&] { m.scatola(0, Mat::metallo, o + su * (b.lunga * 0.27) - alto * (0.185 * cal), su, {0, 1, 0}, alto, {b.lunga * 0.62, 0.085 * cal, 0.075 * cal}); }, 7);      // la culla, che resta ferma
            if (obice) canna(-0.25, b.lunga * 0.62, 0.070 * cal, 0.070 * cal, 0.170 * cal, 8);                                // il ricuperatore sopra
            const double cima = c.pezzo == Pezzo::h15_m14 ? 1.72 : 1.50;
            for (double k : {1.0, -1.0}) {
                rete(Stoffa::latta, fine ? 3 : 1, fine ? 6 : 1, [&](double u, double w) { return V3{0.34 - 0.10 * w - (w > 0.75 ? (w - 0.75) * 1.0 : 0.0), k * misto(0.15 * cal, Y - 0.10, u), misto(0.42, cima, w) - giu}; }, 7);       // lo scudo, piegato indietro in cima, la feritoia in mezzo
                if (spezzato) trave(Stoffa::latta, {0.0, k * 0.12, 0.70 - giu}, {-2.35, k * 1.05, 0.13}, 0.13, 9), box(Stoffa::ferro, {-2.40, k * 1.07, 0.12}, {0.06, 0.20, 0.12}, 10);
                else trave(Stoffa::latta, {0.0, k * 0.22 * cal, 0.72 - giu}, {-2.15 * cal, k * 0.12 * cal, 0.15}, 0.12 * cal, 9);
            }
            rete(Stoffa::latta, 1, fine ? 3 : 1, [&](double u, double w) { return V3{0.265 - 0.12 * w, misto(-0.15, 0.15, u) * cal, misto(b.giunto + 0.36 * cal, cima, w) - giu}; }, 7);
            if (!spezzato) {
                box(Stoffa::ferro, {-2.20 * cal, 0, 0.14}, {0.06, 0.32, 0.13}, 10);                                            // il vomere
                if (fine) for (double x : {-0.7, -1.4, -2.0}) box(Stoffa::latta, {x * cal, 0, misto(0.72, 0.15, -x / 2.15)}, {0.05, 0.17 * cal, 0.04}, 9);
            }
            if (fine) {
                if (!obice || c.pezzo == Pezzo::h10_m14) for (double k : {1.0, -1.0}) box(Stoffa::assito, {0.62, k * 0.46, 0.80 - giu}, {0.17, 0.15, 0.025}, 8), trave(Stoffa::ferro, {0.33, k * 0.46, 0.62 - giu}, {0.76, k * 0.46, 0.79 - giu}, 0.025, 8);      // i seggiolini dei serventi, sul davanti dello scudo [F]
                tubo(Stoffa::ottone, {-0.28, 0.30 * cal, b.giunto - giu + 0.05}, {-0.28, 0.36 * cal, b.giunto - giu + 0.05}, 0.12, 0.12, 12, 11), tubo(Stoffa::ferro, {-0.10, 0.27 * cal, b.giunto - giu + 0.2}, {-0.10, 0.27 * cal, b.giunto - giu + 0.46}, 0.022, 0.030, 7, 11);      // il volantino e l'alzo
            }
        }
        if (fine) {                           // l'anima
            const double cal = c.pezzo == Pezzo::c149_35 || c.pezzo == Pezzo::h15_m14 ? 0.0745 : c.pezzo == Pezzo::h10_m14 ? 0.050 : 0.0375;
            const V3 fuori = o + su * (b.lunga + 0.024 - (lungo ? 0.0 : 0.85 * indietro * b.lunga / 1.5));
            tubo(Stoffa::ghisa, fuori - su * 0.01, fuori, cal, cal, 14, 14);
        }
        trave(Stoffa::ferro, {0.10, -Y, R - giu * 0.4}, {0.10, Y, R - giu * 0.4}, 0.09, 9);
        for (double k : {1.0, -1.0}) {
            ruota({0.10, k * Y, R - giu * 0.4}, R, lungo ? 0.12 : 0.07, fine, 8);
            if (!lungo) continue;
            for (int i = 0; i < 12; ++i) {    // le piastre snodate attorno al cerchione
                const double g = 2 * PI * i / 12 + 0.13;
                con(Stoffa::latta, [&] { m.scatola(0, Mat::metallo, V3{0.10 + (R + 0.05) * std::cos(g), k * Y, R + 0.02 + (R + 0.05) * std::sin(g)}, {-std::sin(g), 0, std::cos(g)}, {0, 1, 0}, {std::cos(g), 0, std::sin(g)}, {0.185, 0.17, 0.028}); }, 12);
            }
        }
        if (lungo && indietro > 0) for (std::size_t q = da; q < m.v.size(); ++q) m.v[q].p.x -= 1.15 * indietro, m.v[q].p.z += 0.24 * indietro;      // rincula tutto, su per le rampe, e torna giù da solo
        if (lungo) for (double k : {1.0, -1.0}) con(Stoffa::legno_grezzo, [&] {
            m.griglia(0, Mat::metallo, 6, 1, [&](double u, double w) { return V3{-0.55 - 1.7 * u, k * Y + 0.17 * (2 * w - 1), 0.03 + 0.48 * u * u}; });
            for (double y : {0.17, -0.17}) m.griglia(0, Mat::metallo, 6, 1, [&](double u, double w) { return V3{-0.55 - 1.7 * u, k * Y + y, (0.03 + 0.48 * u * u) * w}; });
            m.griglia(0, Mat::metallo, 1, 1, [&](double u, double w) { return V3{-2.25, k * Y + 0.17 * (2 * u - 1), 0.51 * w}; });
        }, 13);
    }
    void serventi() {                         // al pezzo: chi punta, chi carica, chi porta la granata, il capopezzo
        const bool pesante = bocca_di(c.pezzo).pesante;
        const double x = pesante ? 1.25 : 1.0;
        in_piedi({-0.62 * x, 0.72 * x, 0}, -0.25, 0, false, 1, 60);
        in_piedi({-1.15 * x, -0.62 * x, 0}, 0.45, 0, false, 1, 70);
        in_piedi({-1.75 * x, 0.95 * x, 0}, -0.65, 0, false, 1, 80);
        if (pesante || c.seme % 2) in_piedi({-2.45, -1.15 * x, 0}, 0.35, 0, false, 1, 90);
    }
    void piazzola(int fine, bool vuota) {     // sacchi a ferro di cavallo, aperto dietro; in mezzo il pezzo, o un tronco che lo imita
        const double R = c.semi.x - 0.45;
        const int n = fine ? 26 : 9;
        rete(Stoffa::terra_smossa, n, fine ? 4 : 2, [&](double u, double w) {              // la terra di riporto, fuori
            const double g = (u - 0.5) * 2 * PI * 0.80, r = R + 0.55 + 0.9 * (1 - w) + 0.2 * (rumore(u * 23 + c.seme % 70, w * 3, 407) - 0.5);
            return V3{r * std::cos(g), r * std::sin(g), 0.80 * std::sin(PI / 2 * w)};
        }, 1);
        if (fine)
            for (int f = 0; f < 3; ++f)
                for (int i = 0; i < 24; ++i) {
                    const double g = ((i + 0.5 * (f & 1)) / 23.5 - 0.5) * 2 * PI * 0.80;
                    con(Stoffa::sacco, [&] {
                        const std::size_t da = m.v.size();
                        m.ellissoide(0, Mat::metallo, {0, 0, 0}, {0.17, 0.36, 0.15}, 8, 5);
                        for (std::size_t q = da; q < m.v.size(); ++q) { const V3 a = m.v[q].p, b = m.v[q].n; m.v[q].p = {(R + 0.10 * f + a.x) * std::cos(g) - a.y * std::sin(g), (R + 0.10 * f + a.x) * std::sin(g) + a.y * std::cos(g), 0.14 + 0.25 * f + a.z}, m.v[q].n = {b.x * std::cos(g) - b.y * std::sin(g), b.x * std::sin(g) + b.y * std::cos(g), b.z}; }
                    }, 20 + i % 3);
                }
        else rete(Stoffa::sacco, n, 2, [&](double u, double w) { const double g = (u - 0.5) * 2 * PI * 0.80, r = R - 0.15 + 0.35 * w; return V3{r * std::cos(g), r * std::sin(g), 0.88 * std::min(1.0, 2 * w)}; }, 2);
        rete(Stoffa::terra_smossa, 8, 1, [&](double u, double w) { return V3{(R - 0.1) * w * std::cos(2 * PI * u), (R - 0.1) * w * std::sin(2 * PI * u), 0.03}; }, 3);
        const double giu = c.rotta > 0.6 ? 0.35 : 0.0;
        if (vuota) { tubo(Stoffa::centina, {-1.0, 0, 0.55}, {1.7, 0, 1.15}, 0.10, 0.08, fine ? 9 : 5, 5); return; }
        pezzo_in_batteria(fine, giu);
        if (fine && c.rotta < 0.6 && c.paura <= 0) serventi();
    }
    void rete_su_pali(int fine) {
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, giu = c.rotta;
        rete(Stoffa::rete_mimetica, fine ? 22 : 6, fine ? 20 : 6, [&](double u, double w) {
            const double x = 2 * u - 1, y = 2 * w - 1, bordo = std::max(std::abs(x), std::abs(y));
            const double z = h - 0.10 - 0.28 * std::sin(PI * 1.5 * (x + 1)) * std::sin(PI * 1.5 * (y + 1)) - (h - 0.9) * std::pow(std::max(0.0, (bordo - 0.62) / 0.38), 1.6);
            return V3{X * x, Y * y, std::max(0.06, z * (1 - giu) + 0.15 * giu * rumore(u * 9, w * 9 + c.seme % 50, 409))};
        }, 1);
        if (giu < 0.5) for (double k : {1.0, -1.0}) for (double x : {-0.6, 0.0, 0.6}) tubo(Stoffa::legno_grezzo, {X * x, Y * 0.6 * k, 0}, {X * x, Y * 0.6 * k, h - 0.1}, 0.045, 0.035, fine ? 6 : 3, 2);
    }
    void ricovero(int fine) {                 // mezzo interrato: tronchi, terra sopra, la porta bassa
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z;
        rete(Stoffa::terra_smossa, fine ? 18 : 6, fine ? 10 : 3, [&](double u, double w) {
            const double g = 2 * PI * u, r = 1 - w, e = std::pow(std::max(0.0, 1 - r * r), 0.55);
            return V3{(X + 0.5) * r * std::cos(g) - 0.2, (Y + 0.6) * r * std::sin(g), std::max(0.02, h * e + 0.18 * (rumore(u * 17 + c.seme % 60, w * 5, 411) - 0.5) - 0.7 * c.rotta * e)};
        }, 1);
        if (!fine) return;
        for (double k : {1.0, -1.0}) trave(Stoffa::centina, {X - 0.15, k * 0.55, 0}, {X - 0.15, k * 0.55, 1.35}, 0.16, 2);
        trave(Stoffa::centina, {X - 0.15, -0.75, 1.42}, {X - 0.15, 0.75, 1.42}, 0.18, 2), box(Stoffa::coperta, {X - 0.20, 0, 0.68}, {0.04, 0.50, 0.68}, 3);
        tubo(Stoffa::ferro, {-X * 0.3, 0.4, h * 0.8}, {-X * 0.3, 0.4, h + 0.5}, 0.06, 0.06, 7, 4);
    }
    void mucchio(int fine) {                  // casse di granate in pila sotto il telone, il bordo tenuto da pietre
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z;
        if (c.bruciato > 0.8) {               // è saltata: un cratere di legname
            rete(Stoffa::terra_smossa, fine ? 20 : 8, fine ? 6 : 3, [&](double u, double w) { const double g = 2 * PI * u, r = 1.35 * w; return V3{X * r * std::cos(g), X * r * std::sin(g), 0.05 + 0.55 * std::exp(-std::pow((r - 0.95) / 0.22, 2)) * (0.6 + 0.8 * rumore(u * 13, w, 413))}; }, 1);
            for (int i = 0; i < (fine ? 14 : 4); ++i) { const double g = i * 2.4, r = X * (0.5 + 0.09 * i); trave(Stoffa::cassa, {r * std::cos(g), r * std::sin(g), 0.1}, {r * std::cos(g) + 0.7 * std::cos(i * 1.7), r * std::sin(g) + 0.7 * std::sin(i * 1.7), 0.25 + 0.03 * i}, 0.09, 2); }
            return;
        }
        const bool telone = c.seme % 5 != 0;
        if (!telone || fine) {
            if (!fine) box(Stoffa::cassa, {0, 0, h / 2}, {X, Y, h / 2}, 1);
            else for (int f = 0; f < 5; ++f) for (int i = 0; i < 9; ++i) box(Stoffa::cassa, {0, -Y + (i + 0.5) * 2 * Y / 9, h * (f + 0.5) / 5}, {X - 0.05 * ((i + f) % 3), Y / 9 - 0.012, h / 10 - 0.008}, 1 + (i + f) % 2);
        }
        if (!telone) return;
        rete(Stoffa::tela_cerata, 20, 20, [&](double u, double w) {
            const double x = 2 * u - 1, y = 2 * w - 1, bordo = std::max(std::abs(x), std::abs(y)), giu = std::max(0.0, (bordo - 0.70) / 0.30), p_ = 0.07 * (rumore(u * 11 + c.seme % 40, w * 11, 415) - 0.5);
            const double sx = std::clamp(x / 0.70, -1.0, 1.0), sy = std::clamp(y / 0.70, -1.0, 1.0), fuori = 0.07 + 0.22 * giu + 0.05 * std::sin((u + w) * 37) * giu;      // fino al bordo è steso, poi casca lungo le casse
            return V3{(X + fuori) * sx, (Y + fuori) * sy, (h + 0.05 + 0.10 * (1 - sy * sy) + p_) * (1 - giu) + (c.seme % 2 ? 0.35 : 0.08) * giu};
        }, 3);
        if (fine) for (int i = 0; i < 10; ++i) con(Stoffa::sacco, [&] { m.ellissoide(0, Mat::metallo, {(i % 2 ? 1 : -1) * (X + 0.32), -Y + 0.5 + (i / 2) * (2 * Y - 1) / 4, 0.10}, {0.20, 0.15, 0.11}, 7, 5); }, 6);
    }
    // Un cavallo da tiro al passo: quattro tempi, un piede dopo l'altro. Misure di un mesolinfatico da artiglieria: un metro e cinquantacinque al garrese [S]
    // Un mulo è più piccolo, con le orecchie lunghe, la criniera corta e la coda magra
    struct Posa { double collo = 0, testa = 0, giro = 0; bool fermo = false, mulo = false, bardato = true; const Bestia* ferita = nullptr; };      // collo, testa: quanto calano, in radianti
    bool sub_ = false;
    void cavallo(V3 o, double passo_, bool a_terra, int fine, int pezzo) { cavallo(o, passo_, a_terra, fine, pezzo, Posa{}); }
    void cavallo(V3 o, double passo_, bool a_terra, int fine, int pezzo, const Posa& z) {
        if (z.ferita && z.ferita->giu && !sub_) {        // a terra: chi è vivo alza il collo e scalcia, a tratti, sempre meno
            const Bestia& b = *z.ferita;
            const double forza = b.vivo ? liscio(0.3, 0.9, b.coscienza) : 0.0;
            const bool scalcia = forza > 0.05 && !b.paralisi && std::sin(b.eta * 0.5) > 0;
            Posa w = z;
            w.fermo = !scalcia, w.collo = -0.30 * forza * std::max(0.0, std::sin(b.eta * 0.9)), w.testa = -0.15 * forza;
            sub_ = true, cavallo(o, scalcia ? b.eta * 2.6 : 0.0, a_terra, fine, pezzo, w), sub_ = false;
            return;
        }
        const std::size_t da = m.v.size();
        const int n = fine ? 12 : 6, k = fine ? 8 : 4;
        auto uovo = [&](Stoffa st, V3 p, V3 s, int w = 0) { con(st, [&] { m.ellissoide(0, Mat::metallo, p, s, n, k); }, pezzo + w); };
        if (z.mulo) pezzo += 200;
        const auto cala = [](V3 p, V3 c_, double g) { const double s = std::sin(g), k_ = std::cos(g), x = p.x - c_.x, h_ = p.z - c_.z; return V3{c_.x + x * k_ + h_ * s, p.y, c_.z - x * s + h_ * k_}; };
        const V3 garrese{0.52, 0, 1.26}, nuca{0.98, 0, 1.74};
        const auto K = [&](V3 p) { return cala(p, garrese, z.collo * std::clamp((p.x - 0.45) / 0.25, 0.0, 1.0)); };       // il collo, e quello che porta
        const auto T = [&](V3 p) { return cala(cala(p, nuca, z.testa), garrese, z.collo); };                              // la testa, che si piega anche da sola
        const double ann = z.fermo ? 0.0 : 0.035 * std::sin(2 * passo_);                        // la testa segue il passo
        uovo(Stoffa::mantello, {0.02, 0, 1.16}, {0.70, 0.29, 0.33}), uovo(Stoffa::mantello, {-0.52, 0, 1.22}, {0.38, 0.30, 0.35}), uovo(Stoffa::mantello, {0.50, 0, 1.20}, {0.32, 0.26, 0.37});
        tubo(Stoffa::mantello, {0.58, 0, 1.30}, K({1.02, 0, 1.70 + ann}), 0.235, z.mulo ? 0.120 : 0.135, fine ? 10 : 5, pezzo + 1);
        tubo(Stoffa::mantello, T({1.00, 0, 1.76 + ann}), T({1.36, 0, 1.42 + ann}), 0.125, 0.070, fine ? 9 : 5, pezzo + 2), uovo(Stoffa::mantello, T({1.02, 0, 1.74 + ann}), {0.13, 0.105, 0.13}, 2), uovo(Stoffa::mantello, T({1.37, 0, 1.41 + ann}), {0.075, 0.066, 0.075}, 2);
        if (fine) for (double l : {1.0, -1.0}) uovo(Stoffa::criniera, T({1.10, l * 0.100, 1.70 + ann}), {0.026, 0.014, 0.020}, 3), uovo(Stoffa::criniera, T({1.415, l * 0.040, 1.405 + ann}), {0.016, 0.014, 0.014}, 3);       // l'occhio, la narice
        if (fine || z.mulo) for (double l : {1.0, -1.0}) tubo(Stoffa::mantello, T({0.97, l * 0.06, 1.84 + ann}), T(z.mulo ? V3{0.95, l * 0.135, 2.16 + ann} : V3{0.985, l * 0.085, 1.98 + ann}), z.mulo ? 0.046 : 0.034, z.mulo ? 0.012 : 0.006, 5, pezzo + 2);
        // la criniera: dal garrese alla nuca, ricade da una parte a ciocche; il ciuffo sulla fronte
        rete(Stoffa::criniera, fine ? 22 : 3, fine ? 4 : 1, [&](double u, double w) {
            const double grosso = misto(0.225, 0.135, u), giro_ = 1.5 * w, ciocca = fine ? 0.018 * std::sin(u * 47) * w : 0, x = misto(0.50, 1.02, u), z_ = misto(1.27, 1.72 + ann, u);
            if (z.mulo) return K({x - 0.05, 0.030 * (2 * w - 1), z_ + grosso * 0.98 + 0.075 * std::sin(PI * w)});       // tosata a spazzola
            return K({x - 0.10 * (1 - w) - 0.03 + ciocca, -(grosso + 0.022) * std::sin(giro_), z_ + (grosso + 0.030 + 0.05 * (1 - w)) * std::cos(giro_) + (w > 0.9 ? -0.05 + 2 * ciocca : 0)});
        }, pezzo + 3);
        if (fine && !z.mulo) tubo(Stoffa::criniera, T({1.02, 0, 1.885 + ann}), T({1.165, -0.012, 1.70 + ann}), 0.045, 0.012, 6, pezzo + 3);
        tubo(Stoffa::criniera, {-0.84, 0, 1.36}, {-0.97, 0.02 * std::sin(passo_), 1.02}, z.mulo ? 0.032 : 0.045, z.mulo ? 0.030 : 0.080, fine ? 8 : 4, pezzo + 3), tubo(Stoffa::criniera, {-0.965, 0.02 * std::sin(passo_), 1.05}, {-0.96, 0.05 * std::sin(passo_), 0.50}, z.mulo ? 0.038 : 0.080, z.mulo ? 0.030 : 0.018, fine ? 8 : 4, pezzo + 3);
        // sinistra dietro, sinistra davanti, destra dietro, destra davanti: un quarto di passo per uno
        const struct { double x, y, f; bool dietro; } G[]{{-0.62, 0.17, 0.0, true}, {0.50, 0.16, 0.25, false}, {-0.62, -0.17, 0.5, true}, {0.50, -0.16, 0.75, false}};
        for (const auto& g : G) {
            double f = passo_ / (2 * PI) + g.f;
            f -= std::floor(f);
            const double avanti = z.fermo ? 0.05 * std::sin(passo_ + 5 * g.f) : f < 0.62 ? misto(0.27, -0.27, f / 0.62) : misto(-0.27, 0.27, liscio(0.62, 1.0, f)), su = z.fermo || f < 0.62 ? 0 : 0.15 * std::sin(PI * (f - 0.62) / 0.38);
            const V3 alto{g.x, g.y, 1.02}, piede{g.x + avanti, g.y, 0.06 + su};
            const V3 mezzo = (alto + piede) * 0.5 + V3{(g.dietro ? -0.10 : 0.05) + 0.9 * su * (g.dietro ? 0.6 : 1.0), 0, 0.04 + 0.35 * su};
            tubo(Stoffa::mantello, alto, mezzo, g.dietro ? 0.155 : 0.115, 0.068, fine ? 8 : 4, pezzo + 4), tubo(Stoffa::mantello, mezzo, piede, 0.062, 0.050, fine ? 7 : 4, pezzo + 5);
            tubo(Stoffa::criniera, piede + V3{0, 0, 0.02}, piede - V3{-0.03, 0, 0.06}, 0.055, 0.078, fine ? 7 : 4, pezzo + 5);
        }
        if (fine && !z.bardato) for (double l : {1.0, -1.0}) trave(Stoffa::finimento, T({1.05, l * 0.115, 1.72}), T({1.26, l * 0.085, 1.50}), 0.022, pezzo + 7);      // solo la cavezza
        if (fine && z.bardato) {                          // la collana, il sottopancia, le tirelle, la briglia
            con(Stoffa::finimento, [&] { m.griglia(0, Mat::metallo, 18, 5, [&](double u, double w) { const double a = 2 * PI * u, b = 2 * PI * w, r = 0.038 * std::cos(b); return V3{0.655 - 0.13 * std::sin(a) + 0.038 * std::sin(b), (0.222 + r) * std::cos(a) * (1 - 0.12 * std::sin(a)), 1.31 + (0.305 + r) * std::sin(a)}; }); }, pezzo + 6);
            con(Stoffa::finimento, [&] { m.griglia(0, Mat::metallo, 18, 1, [&](double u, double w) { const double a = 2 * PI * u; return V3{0.12 + 0.09 * w, 0.302 * std::cos(a), 1.16 + 0.343 * std::sin(a)}; }); }, pezzo + 6);
            for (double l : {1.0, -1.0}) trave(Stoffa::finimento, {0.60, l * 0.27, 1.12}, {-1.25, l * 0.30, 0.78}, 0.035, pezzo + 7), trave(Stoffa::finimento, T({1.05, l * 0.115, 1.72 + ann}), T({1.30, l * 0.075, 1.44 + ann}), 0.022, pezzo + 7);
        }
        if (z.ferita && fine && ferite_viste > 0) for (const auto& l : z.ferita->lesioni) {        // il sangue sul mantello: dove è entrato il colpo, e dove cola
            const double R = std::min(0.20, 0.018 + 1.3 * inzuppa(l));
            auto sulla_pelle = [&](V3 q) {                 // il punto più vicino della forma che c'è lì
                V3 meglio = q;
                double via = 1e9;
                for (const auto& f : corpo_bestia()) {
                    const V3 e{(q.x - f.c.x) / f.r.x, (q.y - f.c.y) / f.r.y, f.lungo ? 0.0 : (q.z - f.c.z) / f.r.z};
                    const double k_ = std::max(1e-3, norma(e));
                    V3 s = f.c + V3{e.x * f.r.x, e.y * f.r.y, e.z * f.r.z} * (1.02 / k_);
                    if (f.lungo) s.z = std::clamp(q.z, f.c.z - f.r.z, f.c.z + f.r.z);
                    if (const double d = norma(s - q); d < via) via = d, meglio = s;
                }
                return meglio;
            };
            for (int faccia = 0; faccia < (l.passa ? 2 : 1); ++faccia) {
                const V3 c_ = faccia ? l.a : l.da;
                con(Stoffa::sangue, [&] { m.griglia(0, Mat::metallo, 12, 2, [&](double u, double w) {
                    const double g = 2 * PI * u, r = R * w * (0.75 + 0.5 * rumore(u * 6 + static_cast<double>(l.r) * 900, w * 2, 431)), cola = std::sin(g) < -0.6 ? 1.9 : 1.0;
                    return sulla_pelle(c_ + V3{r * std::cos(g), 0, r * cola * std::sin(g)});
                }); }, pezzo + 8);
            }
        }
        for (std::size_t q = da; q < m.v.size(); ++q) {
            V3& p = m.v[q].p;
            if (z.ferita) p = sdraiata(p, *z.ferita);
            else if (a_terra) p = V3{p.x, 0.95 * (p.z - 0.55) * (o.y > 0 ? 1.0 : -1.0), 0.28 + (o.y > 0 ? -0.9 : 0.9) * p.y * 0.8}, p.z = std::max(0.03, p.z);     // caduto sul fianco
            if (z.mulo) p = p * 0.93;
            if (z.giro != 0) { const double s = std::sin(z.giro), k_ = std::cos(z.giro); V3& n_ = m.v[q].n; p = V3{p.x * k_ - p.y * s, p.x * s + p.y * k_, p.z}, n_ = V3{n_.x * k_ - n_.y * s, n_.x * s + n_.y * k_, n_.z}; }
            p += o;
        }
    }
    // Le gambe di una figura semplice, col passo vero: `ciclo` conta le falcate. Rende di quanto è sceso il bacino
    double gambe(double ciclo, bool cammina, bool corsa, bool steso, Stoffa gambale, int n, int pezzo, int pezzo_giu) {
        const double giro = corsa ? 2.3 : 1.42, aria = corsa ? 0.62 : 0.42, lungo = giro * (1 - aria) / 2;
        std::array<V3, 2> cav;
        std::array<double, 2> giu{};
        for (int l = 0; l < 2; ++l) {
            const double seg = l == 0 ? 1 : -1, f = ciclo + 0.5 * l - std::floor(ciclo + 0.5 * l);
            const Rullata q = cammina ? rulla(f, aria, corsa) : Rullata{};
            const double x = !cammina ? (steso ? 0.10 : 0.03) * seg : q.vola ? misto(-lungo, lungo, liscio(0, 1, f / aria)) : misto(lungo, -lungo, (f - aria) / (1 - aria));
            cav[S(l)] = {x + q.dx - (cammina ? 0.03 : 0.0), seg * (steso ? 0.20 : 0.10), q.z}, giu[S(l)] = steso ? 1.1 : q.punta;
        }
        const double alto = cammina ? regge(Misure{}, corsa ? 0.83 : 0.88, {}, cav) : 0.89;
        for (int l = 0; l < 2; ++l) {
            const V3 anca{0, (l == 0 ? 1 : -1) * 0.095, alto + 0.01};
            V3 piede = cav[S(l)];
            const V3 ginocchio = piega(anca, piede, 0.42, 0.405, {1, 0, 0.2}), av{std::cos(giu[S(l)]), 0, -std::sin(giu[S(l)])}, su{std::sin(giu[S(l)]), 0, std::cos(giu[S(l)])};
            tubo(Stoffa::panno, anca, ginocchio, 0.095, 0.066, n, pezzo), tubo(gambale, ginocchio, piede, 0.062, 0.045, n, pezzo_giu);
            tubo(Stoffa::finimento, piede - av * 0.055 - su * 0.045, piede + av * 0.095 - su * 0.050, 0.042, 0.040, n, pezzo), tubo(Stoffa::finimento, piede + av * 0.095 - su * 0.050, piede + av * 0.205 - su * 0.058, 0.040, 0.026, n, pezzo);
        }
        return alto - 0.89;
    }
    void in_piedi(V3 o, double giro, double passo_, bool cammina, int fine, int pezzo) {       // chi porta il mulo, chi rimesta la pentola
        const std::size_t da = m.v.size();
        const int n = fine ? 10 : 5, k = fine ? 7 : 4;
        auto uovo = [&](Stoffa st, V3 p, V3 s) { con(st, [&] { m.ellissoide(0, Mat::metallo, p, s, n, k); }, pezzo); };
        const double cala = gambe(passo_ / (2 * PI), cammina, false, false, Stoffa::panno, n, pezzo + 2, pezzo + 2);
        const std::size_t busto = m.v.size();
        for (double l : {1.0, -1.0}) {
            const V3 spalla{0, l * 0.20, 1.40}, mano = l < 0 || !cammina ? V3{0.34, l * 0.13, 1.16} : V3{0.05 - l * 0.16 * std::cos(passo_ - 0.42 * PI), l * 0.27, 0.88}, gomito = (spalla + mano) * 0.5 + V3{-0.06, l * 0.05, -0.07};
            tubo(Stoffa::panno, spalla, gomito, 0.066, 0.054, n, pezzo + 3), tubo(Stoffa::panno, gomito, mano, 0.054, 0.040, n, pezzo + 3), uovo(Stoffa::volto, mano, {0.045, 0.036, 0.045});
        }
        uovo(Stoffa::panno, {0, 0, 1.17}, {0.135, 0.185, 0.33}), uovo(Stoffa::panno, {-0.01, 0, 1.39}, {0.115, 0.215, 0.10}), tubo(Stoffa::volto, {0, 0, 1.45}, {0.01, 0, 1.58}, 0.056, 0.052, n, pezzo), uovo(Stoffa::volto, {0.02, 0, 1.63}, {0.092, 0.078, 0.112});
        if (fine) uovo(Stoffa::volto, {0.112, 0, 1.625}, {0.022, 0.014, 0.024}), uovo(Stoffa::finimento, {0, 0, 1.03}, {0.135, 0.180, 0.030});
        if (c.seme >> 20 & 1) tubo(Stoffa::panno, {0.01, 0, 1.69}, {0.01, 0, 1.79}, 0.106, 0.096, n, pezzo + 1), box(Stoffa::finimento, {0.12, 0, 1.70}, {0.05, 0.07, 0.008}, pezzo + 1);
        else if (cammina) uovo(Stoffa::panno, {0, 0, 1.72}, {0.13, 0.115, 0.075}), uovo(Stoffa::panno, {0, 0, 1.695}, {0.155, 0.14, 0.018});
        else tubo(Stoffa::panno, {0, 0, 1.69}, {-0.02, 0, 1.77}, 0.104, 0.080, n, pezzo + 1);            // la bustina
        for (std::size_t q = busto; q < m.v.size(); ++q) m.v[q].p.z += cala;
        const double s = std::sin(giro), q_ = std::cos(giro);
        for (std::size_t q = da; q < m.v.size(); ++q) { V3 &p = m.v[q].p, &v = m.v[q].n; p = V3{p.x * q_ - p.y * s, p.x * s + p.y * q_, p.z} + o, v = V3{v.x * q_ - v.y * s, v.x * s + v.y * q_, v.z}; }
    }
    // Un fante in marcia o di corsa: elmetto, zaino con la coperta arrotolata, fucile. Steso: la stessa figura coricata col fucile davanti
    void fante(V3 o, double giro, double fase, bool cammina, bool steso, bool caduto, int fine, int pezzo) {
        const std::size_t da = m.v.size();
        const int n = fine ? 9 : 5, k = fine ? 6 : 3;
        const bool loro = c.seme >> 20 & 1;
        auto uovo = [&](Stoffa st, V3 p, V3 s) { con(st, [&] { m.ellissoide(0, Mat::metallo, p, s, n, k); }, pezzo); };
        const double piega = c.sparsi && cammina ? 0.16 : 0.04, cala = gambe(fase, cammina, c.sparsi, steso, Stoffa::panno, n, pezzo + 2, pezzo + 3);
        const std::size_t busto = m.v.size();
        for (double l : {1.0, -1.0}) {
            const V3 spalla{piega, l * 0.20, 1.40}, mano = steso ? V3{caduto ? 0.10 : 0.16, l * (caduto ? 0.52 : 0.10), caduto ? 1.45 : 1.82} : c.sparsi ? V3{0.34, l * 0.12 + 0.05, l > 0 ? 1.22 : 1.04} : l < 0 ? V3{0.24, -0.19, 1.18} : V3{cammina ? 0.05 - 0.17 * std::cos(2 * PI * fase - 0.42 * PI) : 0.02, 0.27, 0.88};
            const V3 gomito = (spalla + mano) * 0.5 + V3{-0.05, l * 0.06, -0.07};
            tubo(Stoffa::panno, spalla, gomito, 0.066, 0.054, n, pezzo + 2), tubo(Stoffa::panno, gomito, mano, 0.054, 0.040, n, pezzo + 2);
            if (fine) uovo(Stoffa::volto, mano, {0.045, 0.036, 0.045});
        }
        uovo(Stoffa::panno, {piega * 0.5, 0, 1.15}, {0.135, 0.180, 0.34}), uovo(Stoffa::panno, {piega, 0, 1.39}, {0.115, 0.210, 0.10}), tubo(Stoffa::volto, {piega, 0, 1.44}, {piega + 0.02, 0, 1.58}, 0.056, 0.052, n, pezzo), uovo(Stoffa::volto, {piega + 0.03, 0, 1.63}, {0.092, 0.078, 0.112});
        if (fine) uovo(Stoffa::finimento, {piega * 0.3, 0, 1.02}, {0.135, 0.180, 0.028}), uovo(Stoffa::volto, {piega + 0.122, 0, 1.625}, {0.022, 0.014, 0.024});
        // l'Adrian: calotta con la cresta e una tesa stretta; di là la Stahlhelm, più fonda sulla nuca
        const V3 t{piega + 0.02, 0, 1.70};
        if (loro) uovo(Stoffa::elmetto, t + V3{-0.01, 0, 0.02}, {0.140, 0.122, 0.105}), uovo(Stoffa::elmetto, t + V3{-0.045, 0, -0.045}, {0.125, 0.130, 0.045});
        else { uovo(Stoffa::elmetto, t + V3{0, 0, 0.02}, {0.128, 0.112, 0.090}), uovo(Stoffa::elmetto, t + V3{0, 0, -0.015}, {0.160, 0.138, 0.016}); if (fine) uovo(Stoffa::elmetto, t + V3{-0.01, 0, 0.105}, {0.095, 0.016, 0.022}); }
        if (!c.sparsi && c.sella == Sella::piedi) {
            box(Stoffa::sacco, {-0.23, 0, 1.24}, {0.085, 0.145, 0.17}, pezzo + 4);
            tubo(Stoffa::telo_tenda, {-0.24, 0.20, 1.44}, {-0.24, -0.20, 1.44}, 0.055, 0.055, n, pezzo + 5);
            if (fine) uovo(Stoffa::ferro, {-0.33, 0, 1.22}, {0.035, 0.075, 0.085});      // la gavetta
        }
        const V3 calcio = steso ? V3{-0.02, 0.10, 1.52} : c.sparsi ? V3{0.06, -0.20, 0.98} : V3{0.20, -0.20, 1.06}, punta = steso ? V3{0.16, 0.06, 2.52} : c.sparsi ? V3{0.86, 0.22, 1.42} : V3{-0.34, -0.17, 2.02}, mezzo = calcio + (punta - calcio) * 0.55;
        if (!caduto) {
            tubo(Stoffa::cassa, calcio, mezzo, 0.030, 0.020, fine ? 6 : 4, pezzo + 6), tubo(Stoffa::ferro, mezzo, punta, 0.014, 0.010, fine ? 6 : 4, pezzo + 6);
            if (c.sparsi && !steso) tubo(Stoffa::ferro, punta, punta + unita(punta - calcio) * 0.32, 0.009, 0.003, 4, pezzo + 6);      // la baionetta
        }
        for (std::size_t q = busto; q < m.v.size(); ++q) m.v[q].p.z += cala;
        const double s = std::sin(giro), q_ = std::cos(giro);
        for (std::size_t q = da; q < m.v.size(); ++q) {
            V3 &p = m.v[q].p, &v = m.v[q].n;
            if (steso) p = V3{p.z - 0.9, p.y, 0.13 - p.x * (caduto ? 0.8 : 1.0)}, v = V3{v.z, v.y, -v.x};      // a pancia sotto
            p = V3{p.x * q_ - p.y * s, p.x * s + p.y * q_, p.z} + o, v = V3{v.x * q_ - v.y * s, v.x * s + v.y * q_, v.z};
        }
    }
    // --- due ruote. Bicicletta: la Bianchi 1912, ruote da 24 pollici con la gomma piena, telaio che si piega a metà, borsa di tela nel triangolo [F]; interasse e altezze stimati [S]
    void cerchio(V3 a, double R, double r, Stoffa gomma, int fine, int pezzo) {
        const int n = fine ? 26 : 9, k = fine ? 5 : 3;
        rete(gomma, n, k, [&](double u, double w) { const double g = 2 * PI * u, b = 2 * PI * w, q = R - r + r * std::cos(b); return a + V3{q * std::cos(g), r * std::sin(b), -q * std::sin(g)}; }, pezzo);
        if (!fine) return;
        for (int i = 0; i < 12; ++i) { const double g = 2 * PI * i / 12 + 0.1; tubo(Stoffa::acciaio, a + V3{0, i % 2 ? 0.022 : -0.022, 0}, a + V3{(R - 1.5 * r) * std::cos(g), 0, (R - 1.5 * r) * std::sin(g)}, 0.0024, 0.0024, 3, pezzo + 1); }
        tubo(Stoffa::acciaio, a - V3{0, 0.035, 0}, a + V3{0, 0.035, 0}, 0.018, 0.018, 7, pezzo + 1);
    }
    void bicicletta(double pedali, int fine, int pezzo) {
        constexpr double R = 0.30;
        const V3 die{-0.50, 0, R}, dav{0.52, 0, R}, mov{-0.06, 0, 0.27}, sella{-0.20, 0, 0.86}, nodo{-0.165, 0, 0.72}, sterzo{0.345, 0, 0.80}, giu{0.385, 0, 0.62};
        const int n = fine ? 7 : 3;
        auto canna = [&](V3 a, V3 b, double r) { tubo(Stoffa::smalto, a, b, r, r, n, pezzo); };
        cerchio(die, R, 0.017, Stoffa::pneumatico, fine, pezzo + 1), cerchio(dav, R, 0.017, Stoffa::pneumatico, fine, pezzo + 1);
        canna(mov, sella, 0.016), canna(nodo, {0.36, 0, 0.74}, 0.016), canna(mov, giu, 0.018), canna(sterzo, giu, 0.019);
        for (double k : {0.045, -0.045}) canna(die + V3{0, k, 0}, mov + V3{0, k * 0.7, 0}, 0.010), canna(die + V3{0, k, 0}, nodo + V3{0, k * 0.5, 0}, 0.010), canna(dav + V3{0, k, 0}, giu + V3{0.005, k * 0.7, 0}, 0.012);
        tubo(Stoffa::finimento, sella + V3{-0.11, 0, 0.035}, sella + V3{0.13, 0, 0.030}, 0.085, 0.022, fine ? 9 : 4, pezzo + 2);
        const V3 m0 = sterzo + V3{0.03, 0, 0.13};
        canna(sterzo, m0, 0.013), tubo(Stoffa::acciaio, m0 - V3{0, 0.17, 0}, m0 + V3{0, 0.17, 0}, 0.011, 0.011, n, pezzo + 2);
        for (double k : {1.0, -1.0}) tubo(Stoffa::acciaio, m0 + V3{0, k * 0.17, 0}, m0 + V3{-0.13, k * 0.25, -0.02}, 0.011, 0.011, n, pezzo + 2), tubo(Stoffa::finimento, m0 + V3{-0.05, k * 0.20, -0.008}, m0 + V3{-0.15, k * 0.262, -0.024}, 0.016, 0.016, n, pezzo + 2);
        tubo(Stoffa::telo_tenda, m0 + V3{0.075, 0.21, 0.0}, m0 + V3{0.075, -0.21, 0.0}, 0.062, 0.062, fine ? 9 : 5, pezzo + 3);      // la mantellina arrotolata sul manubrio
        if (fine) for (double k : {0.12, -0.12}) tubo(Stoffa::finimento, m0 + V3{0.075, k - 0.012, 0}, m0 + V3{0.075, k + 0.012, 0}, 0.065, 0.065, 9, pezzo + 2);
        con(Stoffa::sacco, [&] { for (double k : {1.0, -1.0}) m.griglia(0, Mat::metallo, 2, fine ? 3 : 1, [&](double u, double w) { const V3 su = nodo + (V3{0.35, 0, 0.72} - nodo) * (k > 0 ? u : 1 - u), g_ = mov + V3{0.03, 0, 0.05} + (giu - mov) * (0.92 * (k > 0 ? u : 1 - u)); return g_ + (su - g_) * w + V3{0, k * (0.015 + 0.030 * std::sin(PI * w)), 0}; }); }, pezzo + 4);
        if (!fine) return;
        tubo(Stoffa::acciaio, mov - V3{0, 0.065, 0}, mov + V3{0, 0.065, 0}, 0.016, 0.016, 7, pezzo + 2);
        rete(Stoffa::ferro, 16, 1, [&](double u, double w) { return mov + V3{0, -0.05, 0} + V3{(0.075 + 0.02 * w) * std::cos(2 * PI * u), 0, (0.075 + 0.02 * w) * std::sin(2 * PI * u)}; }, pezzo + 2);
        for (double k : {0.092, -0.092}) tubo(Stoffa::ferro, mov + V3{0, -0.05, k}, die + V3{0, -0.05, k * 0.45}, 0.005, 0.005, 4, pezzo + 2);
        for (int l = 0; l < 2; ++l) {
            const double g = pedali + PI * l, k = l ? -1 : 1;
            const V3 p = mov + V3{0.165 * std::sin(g), k * 0.075, 0.165 * std::cos(g)};
            tubo(Stoffa::acciaio, mov + V3{0, k * 0.062, 0}, p, 0.009, 0.008, 5, pezzo + 2), box(Stoffa::ferro, p + V3{0, k * 0.045, 0}, {0.045, 0.035, 0.010}, pezzo + 2);
        }
        tubo(Stoffa::ferro, dav + V3{0.0, 0.0, R + 0.02}, sterzo + V3{0.10, 0, 0.09}, 0.004, 0.004, 4, pezzo + 2);      // l'asta del freno
    }
    // La Frera 4 HP: cilindrata 567 cc, gomme 650 × 65 [F]; interasse 1,30, sella a 0,86 e manubrio a un metro misurati sulla fotografia di un esemplare del 1914 [M]
    void motocicletta(int fine, int pezzo) {
        constexpr double R = 0.325;
        const V3 die{-0.65, 0, R}, dav{0.65, 0, R}, testa{0.36, 0, 0.80}, collo{0.40, 0, 0.64};
        const int n = fine ? 9 : 4;
        cerchio(die, R, 0.032, Stoffa::pneumatico, fine, pezzo + 1), cerchio(dav, R, 0.032, Stoffa::pneumatico, fine, pezzo + 1);
        auto canna = [&](V3 a, V3 b, double r) { tubo(Stoffa::smalto, a, b, r, r, n, pezzo); };
        canna({-0.33, 0, 0.80}, testa, 0.018), canna({-0.31, 0, 0.62}, collo, 0.018), canna(collo, {0.13, 0, 0.17}, 0.020), canna({-0.33, 0, 0.82}, {-0.20, 0, 0.22}, 0.018), canna({-0.20, 0, 0.17}, {0.13, 0, 0.17}, 0.018);
        for (double k : {0.075, -0.075}) {
            canna(die + V3{0, k, 0}, {-0.20, k * 0.6, 0.24}, 0.013), canna(die + V3{0, k, 0}, {-0.33, k * 0.6, 0.74}, 0.013);
            canna(dav + V3{0, k, 0}, testa + V3{0.05, k * 0.8, 0.06}, 0.013), tubo(Stoffa::acciaio, collo + V3{0.09, k * 0.4, 0.06}, testa + V3{0.05, k * 0.4, 0.10}, 0.018, 0.018, n, pezzo + 2);      // la forcella a parallelogramma, con le molle
        }
        for (double s : {1.0, -1.0}) con(Stoffa::serbatoio, [&] { m.scatola(0, Mat::metallo, V3{0.02, s * 0.052, 0.715}, unita(V3{1, 0, 0.03}), {0, 1, 0}, unita(V3{-0.03, 0, 1}), {0.335, 0.052, 0.082}); }, pezzo + 3);      // piatto, fra le due canne
        for (double s : {0.107, -0.107}) box(Stoffa::smalto, {0.02, s, 0.715}, {0.27, 0.002, 0.030}, pezzo + 4);
        con(Stoffa::ghisa, [&] { m.ellissoide(0, Mat::metallo, {-0.02, 0, 0.26}, {0.145, 0.085, 0.145}, fine ? 14 : 6, fine ? 8 : 4); }, pezzo + 5);
        for (int i = 0, k = fine ? 9 : 1; i < k; ++i) tubo(Stoffa::ghisa, {-0.01 + 0.002 * i, 0, 0.385 + 0.024 * i}, {-0.01 + 0.002 * i, 0, 0.385 + 0.024 * i + (fine ? 0.012 : 0.22)}, 0.082, 0.082, n, pezzo + 5);      // le alette
        tubo(Stoffa::ghisa, {-0.01, 0, 0.36}, {0.01, 0, 0.60}, 0.055, 0.055, n, pezzo + 5);
        tubo(Stoffa::ferro, {0.06, -0.05, 0.52}, {0.19, -0.09, 0.40}, 0.022, 0.022, n, pezzo + 6), tubo(Stoffa::ferro, {0.19, -0.09, 0.40}, {0.16, -0.10, 0.15}, 0.022, 0.022, n, pezzo + 6), tubo(Stoffa::ferro, {0.20, -0.10, 0.15}, {-0.62, -0.13, 0.16}, 0.034, 0.030, n, pezzo + 6);      // lo scarico
        const V3 sella{-0.40, 0, 0.86};
        tubo(Stoffa::finimento, sella + V3{-0.15, 0, 0.0}, sella + V3{0.16, 0, 0.015}, 0.125, 0.035, fine ? 10 : 5, pezzo + 2);
        const V3 m0 = testa + V3{-0.02, 0, 0.17};      // il manubrio largo, che torna indietro sopra il serbatoio
        canna(testa, m0, 0.015);
        for (double k : {1.0, -1.0}) tubo(Stoffa::acciaio, m0, m0 + V3{-0.12, k * 0.24, 0.07}, 0.012, 0.012, n, pezzo + 2), tubo(Stoffa::acciaio, m0 + V3{-0.12, k * 0.24, 0.07}, m0 + V3{-0.48, k * 0.33, 0.0}, 0.012, 0.012, n, pezzo + 2), tubo(Stoffa::finimento, m0 + V3{-0.38, k * 0.31, 0.02}, m0 + V3{-0.52, k * 0.34, -0.01}, 0.018, 0.018, n, pezzo + 2);
        for (const V3& a : {die, dav}) rete(Stoffa::smalto, fine ? 14 : 4, 1, [&](double u, double w) { const double g = a.x < 0 ? misto(0.45, PI + 0.15, u) : misto(0.75, PI + 0.35, u); return a + V3{(R + 0.035) * std::cos(g), 0.055 * (2 * w - 1), (R + 0.035) * std::sin(g)}; }, pezzo + 7);
        box(Stoffa::ferro, {-0.70, 0, 0.735}, {0.17, 0.10, 0.010}, pezzo + 2), box(Stoffa::finimento, {-0.80, 0, 0.80}, {0.09, 0.13, 0.06}, pezzo + 8);      // il portapacchi, con la borsa dei dispacci
        if (!fine) return;
        tubo(Stoffa::ottone, testa + V3{0.16, 0, 0.00}, testa + V3{0.24, 0, 0.00}, 0.045, 0.075, 12, pezzo + 9), tubo(Stoffa::ferro, testa + V3{0.05, 0, 0.0}, testa + V3{0.17, 0, 0.0}, 0.012, 0.012, 6, pezzo + 2);      // il fanale ad acetilene
        for (double k : {1.0, -1.0}) box(Stoffa::finimento, {-0.02, k * 0.19, 0.155}, {0.10, 0.055, 0.012}, pezzo + 2);
        for (double k : {0.06, -0.06}) trave(Stoffa::finimento, {-0.05, 0.10, 0.26 + k}, die + V3{0, 0.10, 1.6 * k}, 0.016, pezzo + 2);      // la cinghia di cuoio
        tubo(Stoffa::ferro, {0.14, 0.06, 0.50}, {0.14, 0.13, 0.50}, 0.035, 0.035, 9, pezzo + 6), tubo(Stoffa::ottone, {-0.13, 0.06, 0.47}, {-0.13, 0.12, 0.47}, 0.036, 0.036, 9, pezzo + 9);
    }
    // Il pianale di sinistra con la sua ruota, le casse dei nastri e la Fiat 14 su un perno, puntata all'indietro. Disposizione e misure da una fotografia del Museo Frera [F, M]; la carreggiata è stimata [S]
    void carrozzino(bool spara, int fine) {
        const V3 r{-0.85, 1.10, 0.325};
        cerchio(r, 0.325, 0.032, Stoffa::pneumatico, fine, 300);
        rete(Stoffa::smalto, fine ? 14 : 4, 1, [&](double u, double w) { const double g = misto(0.05, PI - 0.1, u); return r + V3{0.37 * std::cos(g), 0.07 * (2 * w - 1), 0.37 * std::sin(g)}; }, 310);
        const int n = fine ? 8 : 4;
        for (double x : {-0.80, -0.20, 0.42}) tubo(Stoffa::smalto, {x, 0.03, 0.26}, {x, 0.98, 0.26}, 0.018, 0.018, n, 301);
        for (double y : {0.30, 0.98}) tubo(Stoffa::smalto, {-0.85, y, 0.27}, {0.45, y, 0.27}, 0.018, 0.018, n, 301);
        tubo(Stoffa::smalto, {-0.85, 0.98, 0.29}, r + V3{0, 0.04, 0}, 0.018, 0.018, n, 301);
        box(Stoffa::assito, {-0.20, 0.64, 0.295}, {0.64, 0.33, 0.012}, 302);
        for (int i = 0; i < 3; ++i) box(Stoffa::cassa, {-0.50 + 0.36 * i, 0.83, 0.40}, {0.165, 0.125, 0.092}, 303 + i);      // le casse dei nastri, legate sul bordo
        box(Stoffa::finimento, {0.04, 0.57, 0.545}, {0.16, 0.17, 0.035}, 306);                                                 // il sedile del tiratore
        for (double k : {0.12, -0.12}) tubo(Stoffa::ferro, {0.04 + k, 0.57, 0.30}, {0.04 + k * 0.6, 0.57, 0.52}, 0.012, 0.012, n, 306);
        const V3 p{-0.66, 0.50, 1.20}, d = unita(V3{-1, spara ? 0.18 : 0.0, spara ? 0.55 : 0.03});
        for (double g : {0.6, 2.7, 4.8}) tubo(Stoffa::ferro, {-0.62 + 0.17 * std::cos(g), 0.52 + 0.17 * std::sin(g), 0.30}, {-0.66, 0.50, 0.80}, 0.016, 0.016, n, 307);
        tubo(Stoffa::ferro, {-0.66, 0.50, 0.78}, p - V3{0, 0, 0.05}, 0.026, 0.022, n, 307);
        tubo(Stoffa::acciaio, p + d * 0.05, p + d * 0.62, 0.050, 0.050, fine ? 12 : 5, 308), tubo(Stoffa::ghisa, p + d * 0.62, p + d * 0.70, 0.022, 0.026, n, 308);      // la camicia d'acqua
        const V3 lato{0, 1, 0}, su = unita(vett(lato, d) * -1.0);
        con(Stoffa::ghisa, [&] { m.scatola(0, Mat::metallo, p - d * 0.13, d, lato, su, {0.20, 0.045, 0.060}); }, 309);
        if (fine) box(Stoffa::acciaio, p + V3{0.02, 0.09, 0.01}, {0.05, 0.05, 0.09}, 310), tubo(Stoffa::finimento, p - d * 0.35 + V3{0, 0.06, 0}, p - d * 0.35 - V3{0, 0.06, 0}, 0.014, 0.014, 6, 311);
    }
    // Chi sta in sella, visto a media distanza: tutto in un pezzo, le ginocchia seguono i pedali
    void in_sella(V3 anca, V3 mani, const std::array<V3, 2>& piede, double avanti, bool berretto, int fine, int pezzo) {
        const int n = fine ? 9 : 5, k = fine ? 6 : 3;
        auto uovo = [&](Stoffa st, V3 p, V3 s) { con(st, [&] { m.ellissoide(0, Mat::metallo, p, s, n, k); }, pezzo); };
        const V3 collo = anca + V3{0.50 * std::sin(avanti), 0, 0.50 * std::cos(avanti)}, testa = collo + V3{0.07, 0, 0.19};
        for (int l = 0; l < 2; ++l) {
            const double s = l ? -1 : 1;
            V3 cav = piede[S(l)];
            const V3 a = anca + V3{0, s * 0.095, -0.01}, g = piega(a, cav, 0.42, 0.405, {1, s * 0.15, 0.25});
            tubo(Stoffa::panno, a, g, 0.092, 0.064, n, pezzo + 2), tubo(Stoffa::panno, g, cav, 0.060, 0.044, n, pezzo + 3), tubo(Stoffa::finimento, cav - V3{0.05, 0, 0.045}, cav + V3{0.19, 0, -0.055}, 0.042, 0.028, n, pezzo);
            const V3 spalla = collo + V3{0, s * 0.19, -0.05};
            V3 mano = mani + V3{0, s * std::abs(mani.y), 0};
            mano.y = s * std::abs(mani.y);
            const V3 gomito = piega(spalla, mano, 0.29, 0.27, {-0.3, s * 0.8, -0.8});
            tubo(Stoffa::panno, spalla, gomito, 0.064, 0.052, n, pezzo + 2), tubo(Stoffa::panno, gomito, mano, 0.050, 0.038, n, pezzo + 2), uovo(Stoffa::volto, mano, {0.045, 0.036, 0.040});
        }
        const V3 busto = unita(collo - anca);
        tubo(Stoffa::panno, anca - busto * 0.10, anca + busto * 0.24, 0.155, 0.150, n, pezzo), tubo(Stoffa::panno, anca + busto * 0.24, collo - busto * 0.03, 0.160, 0.130, n, pezzo), uovo(Stoffa::panno, collo - busto * 0.06, {0.115, 0.205, 0.085});
        tubo(Stoffa::volto, collo - busto * 0.02, testa - V3{0.01, 0, 0.05}, 0.056, 0.052, n, pezzo), uovo(Stoffa::volto, testa, {0.092, 0.078, 0.112});
        const V3 t = testa + V3{-0.01, 0, 0.07};
        if (berretto) uovo(Stoffa::finimento, t + V3{0, 0, 0.01}, {0.125, 0.105, 0.075}), box(Stoffa::finimento, t + V3{0.12, 0, -0.015}, {0.045, 0.065, 0.007}, pezzo + 1);
        else {
            uovo(Stoffa::elmetto, t + V3{0, 0, 0.02}, {0.128, 0.112, 0.090}), uovo(Stoffa::elmetto, t + V3{0, 0, -0.015}, {0.160, 0.138, 0.016});
            uovo(Stoffa::piume, t + V3{-0.05, -0.16, 0.07}, {0.075, 0.055, 0.060}), uovo(Stoffa::piume, t + V3{-0.10, -0.20, 0.00}, {0.060, 0.045, 0.075});
        }
        const V3 schiena = anca - V3{0.17, 0, 0} + busto * 0.05, calcio = schiena + V3{0, -0.24, -0.08}, bocca = calcio + V3{0.34, 0.42, 1.02} * 0.98;      // il fucile a tracolla, il calcio a destra
        tubo(Stoffa::cassa, calcio, calcio + (bocca - calcio) * 0.55, 0.030, 0.020, fine ? 6 : 4, pezzo + 6), tubo(Stoffa::ferro, calcio + (bocca - calcio) * 0.55, bocca, 0.014, 0.010, fine ? 6 : 4, pezzo + 6);
    }
    std::array<V3, 2> sui_pedali(double pedali) const {
        std::array<V3, 2> r;
        for (int l = 0; l < 2; ++l) { const double g = pedali + PI * l; r[S(l)] = V3{-0.09 + 0.165 * std::sin(g), l ? -0.12 : 0.12, 0.365 + 0.165 * std::cos(g)}; }
        return r;
    }
    void sposta(std::size_t da, V3 o, double giro, bool a_terra) {      // da ritta a coricata sul fianco, poi al suo posto
        const double s = std::sin(giro), q_ = std::cos(giro);
        // la bicicletta poggia sulle gomme e sulla manopola sinistra, la Frera sulla pedana e sulla manopola: è la retta che passa per quei due punti
        const double pende = c.sella == Sella::bici ? 0.258 : 0.104, alza = c.sella == Sella::bici ? 0.045 : 0.215, n = 1 / std::hypot(1.0, pende);
        for (std::size_t q = da; q < m.v.size(); ++q) {
            V3 &p = m.v[q].p, &v = m.v[q].n;
            if (a_terra) p = V3{p.x, (p.z + pende * p.y) * n - 0.45, std::max(-0.03, (alza + pende * p.z - p.y) * n)}, v = V3{v.x, (v.z + pende * v.y) * n, (pende * v.z - v.y) * n};
            p = V3{p.x * q_ - p.y * s, p.x * s + p.y * q_, p.z} + o, v = V3{v.x * q_ - v.y * s, v.x * s + v.y * q_, v.z};
        }
    }
    void macchina(Sella quale, double pedali, bool spara, int fine, int pezzo) {
        if (quale == Sella::bici) bicicletta(pedali, fine, pezzo);
        else { motocicletta(fine, pezzo); if (quale == Sella::mitraglia) carrozzino(spara, fine); }
    }
    // fine 2: soltanto le macchine, perché gli uomini si disegnano interi
    void su_due_ruote(int fine) {
        const bool soli = fine == 2, va = c.paura <= 0 && !c.caduti;
        for (int i = 0; i < c.quanti(); ++i) {
            const bool morto = c.caduti >> i & 1, monta = c.in_sella(i), servente = c.sella == Sella::mitraglia && i;
            const double sorte = static_cast<double>(((c.seme >> 3) + static_cast<unsigned>(i) * 37u) & 63u) / 63.0, pedali = c.pedali(i);
            if (!servente && !(c.via >> i & 1)) {
                const std::size_t da = m.v.size();
                macchina(c.sella, monta ? pedali : 0.7, c.paura > 0, std::min(fine, 1), 100 + 20 * i);
                sposta(da, c.in_strada(i), monta || c.sella == Sella::mitraglia ? 0.04 * (sorte - 0.5) : 0.9 * (sorte - 0.5), !monta && c.sella != Sella::mitraglia);
            }
            if (soli || c.via >> i & 1) continue;
            if (monta) {
                const std::size_t da = m.v.size();
                if (c.sella == Sella::bici) in_sella({-0.22, 0, 0.95}, {0.24, 0.25, 0.93}, sui_pedali(pedali), 0.42, false, fine, 108 + 20 * i);
                else in_sella({-0.41, 0, 0.98}, {-0.10, 0.32, 0.98}, {V3{-0.06, 0.19, 0.25}, V3{-0.06, -0.19, 0.25}}, 0.10, c.sella == Sella::moto, fine, 108);
                sposta(da, c.in_strada(i), 0.04 * (sorte - 0.5), false);
            } else if (servente && !morto) {
                const std::size_t da = m.v.size();
                if (i == 1) in_sella({0.0, 0, 0.66}, {0.36, 0.07, 1.10}, {V3{0.56, 0.17, 0.48}, V3{0.56, -0.17, 0.48}}, 0.12, false, fine, 140);
                else in_sella({0.0, 0, 0.90}, {0.24, 0.12, 0.98}, {V3{0.20, 0.17, 0.30}, V3{0.20, -0.17, 0.30}}, 0.03, false, fine, 160);
                sposta(da, c.in_strada(i), i == 1 ? PI : 0, false);
            } else fante(c.fante(i), 2.4 * (sorte - 0.5) * (morto ? 2.2 : 1.0), c.fase / 1.42 + sorte, !va && !c.steso(i), c.steso(i), morto, fine, 108 + 20 * i);
        }
    }
    void plotone(int fine) {
        if (c.sella != Sella::piedi) return su_due_ruote(fine);
        for (int i = 0; i < Cosa::FANTI; ++i) {
            if (c.via >> i & 1) continue;            // ormai è un uomo intero, e si disegna con gli altri
            const bool giu = c.steso(i), morto = c.caduti >> i & 1;
            const double sorte = static_cast<double>(((c.seme >> 3) + static_cast<unsigned>(i) * 37u) & 63u) / 63.0;
            const bool cammina = !giu && c.paura <= 0 && !c.caduti && c.scarto < 0.3;
            fante(c.fante(i), giu ? 2.4 * (sorte - 0.5) * (morto ? 2.2 : c.sparsi ? 0.25 : 1.0) : 0.10 * (sorte - 0.5), c.fase / (c.sparsi ? 2.3 : 1.42) + (c.sparsi ? sorte : 0.05 * sorte + (i / 4) * 0.02), cammina, giu, morto, fine, 100 + 10 * i);
        }
    }
    void filare(int fine) {                   // sei bestie legate a una corda fra tre pali, il fieno davanti
        const bool paura = c.paura > 0;
        const int n = 6, giu = static_cast<int>(std::floor(c.rotta * n + 0.01));
        for (double x : {-1.0, 0.0, 1.0}) tubo(Stoffa::legno_grezzo, {x * (c.semi.x - 0.1), 1.05, 0}, {x * (c.semi.x - 0.1), 1.05, 1.25}, 0.050, 0.042, fine ? 7 : 4, 1);
        for (double x : {-1.0, 0.0}) trave(Stoffa::centina, {x * (c.semi.x - 0.1), 1.05, 1.12}, {(x + 1) * (c.semi.x - 0.1), 1.05, 1.12}, 0.026, 1);
        if (fine) for (int i = 0; i < 11; ++i) con(Stoffa::sacco, [&] { m.ellissoide(0, Mat::metallo, {-4.7 + 0.94 * i, 1.32 + 0.10 * std::sin(i * 2.7), 0.05}, {0.52, 0.27, 0.13}, 8, 4); }, 2);
        for (int i = 0; i < n; ++i) {
            const std::uint32_t d = (c.seme >> 3) * (2 * static_cast<std::uint32_t>(i) + 3) + static_cast<std::uint32_t>(i) * 977;
            Posa z;
            z.fermo = true, z.bardato = false, z.giro = PI / 2 + 0.05 * (static_cast<int>(d % 5) - 2), z.mulo = d % 10 < (c.seme >> 20 & 1 ? 2u : 4u);
            if (paura) z.collo = -0.28 - 0.05 * (d % 3), z.testa = -0.35;
            else if (d % 3 == 0) z.collo = 1.62, z.testa = 0.10;                  // mangia
            else z.collo = 0.10 * (d % 5), z.testa = 0.08 * (d % 4);
            const V3 o{-4.35 + 1.74 * i, -0.62 - (paura ? 0.35 : 0.0) - 0.05 * (d % 4), 0};
            const bool caduto = c.ferite.empty() ? (i * 5 + static_cast<int>(c.seme % 6)) % n < giu : c.ferite[S(i)].giu;
            if (!c.ferite.empty()) z.ferita = &c.ferite[S(i)];
            cavallo(o, 0.7 * i, caduto, fine, 40 + 10 * i, z);
            if (fine && !caduto && z.collo < 1) trave(Stoffa::finimento, {o.x, 1.05, 1.12}, {o.x, 0.30 - (paura ? 0.25 : 0.0), 1.42 - 0.30 * z.collo}, 0.016, 3);      // la capezza alla corda
        }
    }
    void soma(int fine) {                     // un mulo col basto, e chi lo porta per la cavezza
        const double g = c.fase * 2 * PI / 1.45;
        const bool a_terra = c.rotta > 0.6;
        Posa z;
        z.mulo = true, z.bardato = false, z.collo = c.paura > 0 ? -0.35 : 0.22, z.testa = c.paura > 0 ? -0.35 : 0.0;
        if (!c.ferite.empty()) z.ferita = c.ferite.data();
        cavallo({-0.15, 0.02, 0}, g, a_terra, fine, 40, z);
        if (!a_terra) {
            const int che = static_cast<int>(c.seme % 3);      // casse di cartucce, barilotti d'acqua, sacchi di pane
            con(Stoffa::finimento, [&] { m.ellissoide(0, Mat::metallo, {-0.17, 0, 1.34}, {0.34, 0.27, 0.12}, fine ? 12 : 6, fine ? 6 : 3); }, 60);
            if (fine) for (double x : {0.06, -0.38}) rete(Stoffa::finimento, 16, 1, [&](double u, double w) { const double a = 2 * PI * u; return V3{x - 0.15 + 0.05 * w, 0.300 * std::cos(a), 1.09 + 0.335 * std::sin(a)}; }, 60);
            for (double l : {1.0, -1.0}) {
                if (che == 0) box(Stoffa::cassa, {-0.17, l * 0.44, 1.20}, {0.30, 0.13, 0.17}, 61);
                else if (che == 1) {
                    tubo(Stoffa::assito, {-0.47, l * 0.45, 1.18}, {0.13, l * 0.45, 1.18}, 0.165, 0.165, fine ? 12 : 6, 61);
                    if (fine) for (double x : {-0.45, -0.28, -0.08, 0.09}) tubo(Stoffa::ferro, {x, l * 0.45, 1.18}, {x + 0.03, l * 0.45, 1.18}, 0.174, 0.174, 12, 62);
                }
                else con(Stoffa::sacco, [&] { m.ellissoide(0, Mat::metallo, {-0.17, l * 0.42, 1.16}, {0.36, 0.17, 0.24}, fine ? 10 : 6, fine ? 7 : 4); }, 61);
            }
        }
        in_piedi({0.98, 0.52, 0}, 0, g * 1.0 + 0.6, c.paura <= 0 && !a_terra, fine, 80);
        if (fine && !a_terra) trave(Stoffa::finimento, {1.02, 0.12, 1.32}, {1.30, 0.40, 1.16}, 0.016, 84);
    }
    void cucina(int fine) {                   // la pentola su due ruote: fornello, caldaia, camino. Sagoma generica, i modelli veri non li abbiamo trovati [S]
        const double giu = c.rotta > 0.6 ? 0.3 : 0.0;
        const std::size_t da = m.v.size();
        const int n = fine ? 18 : 8;
        box(Stoffa::latta, {-0.10, 0, 0.62}, {0.80, 0.42, 0.06}, 1), box(Stoffa::ferro, {0.12, 0, 0.90}, {0.44, 0.38, 0.24}, 2);
        tubo(Stoffa::latta, {0.12, 0, 1.12}, {0.12, 0, 1.42}, 0.38, 0.40, n, 3), con(Stoffa::latta, [&] { m.ellissoide(0, Mat::metallo, {0.12, 0, 1.42}, {0.41, 0.41, 0.11}, n, 6); }, 4);
        tubo(Stoffa::ferro, {-0.42, 0, 1.05}, {-0.42, 0, 2.20}, 0.080, 0.072, fine ? 10 : 5, 5), tubo(Stoffa::ferro, {-0.42, 0, 2.18}, {-0.42, 0, 2.28}, 0.105, 0.085, fine ? 10 : 5, 5);
        box(Stoffa::assito, {-0.74, 0, 0.88}, {0.20, 0.42, 0.20}, 6);                                      // la cassa della legna
        if (fine) box(Stoffa::ferro, {0.57, 0, 0.88}, {0.015, 0.16, 0.12}, 7), con(Stoffa::ottone, [&] { m.ellissoide(0, Mat::metallo, {0.12, 0, 1.55}, {0.05, 0.05, 0.04}, 8, 5); }, 8);
        for (double k : {1.0, -1.0}) ruota({-0.08, k * 0.56, 0.52}, 0.52, 0.06, fine, 9);
        trave(Stoffa::legno_grezzo, {0.70, 0, 0.60}, {1.65, 0, 0.12}, 0.08, 10);
        if (giu > 0) for (std::size_t q = da; q < m.v.size(); ++q) { V3& p = m.v[q].p; p = V3{p.x, p.y * std::cos(0.9) - p.z * std::sin(0.9), std::max(0.02, p.y * std::sin(0.9) + p.z * std::cos(0.9))}; }
        else {
            in_piedi({0.62, 0.82, 0}, PI + 0.95, 0, false, fine, 60);
            if (fine) tubo(Stoffa::legno_grezzo, {0.44, 0.62, 1.20}, {0.20, 0.10, 1.62}, 0.014, 0.014, 5, 70);        // il mestolo
        }
        for (int i = 0; i < 3; ++i) if (fine) tubo(Stoffa::latta, {-0.9 + 0.45 * i, -0.80, 0}, {-0.9 + 0.45 * i, -0.80, 0.36}, 0.15, 0.17, 12, 11);      // le marmitte per portare il rancio
    }
    void uomo_seduto(V3 o, int fine, int pezzo) {         // il conducente: sagoma intera, con le redini in mano
        const int n = fine ? 10 : 5, k = fine ? 7 : 4;
        auto uovo = [&](Stoffa st, V3 p, V3 s) { con(st, [&] { m.ellissoide(0, Mat::metallo, o + p, s, n, k); }, pezzo); };
        uovo(Stoffa::panno, {-0.02, 0, 0.30}, {0.145, 0.195, 0.34}), uovo(Stoffa::panno, {-0.02, 0, 0.51}, {0.115, 0.225, 0.105}), uovo(Stoffa::volto, {0.02, 0, 0.77}, {0.095, 0.080, 0.115});       // il busto, e le spalle
        tubo(Stoffa::volto, o + V3{-0.01, 0, 0.56}, o + V3{0.005, 0, 0.72}, 0.058, 0.052, fine ? 9 : 5, pezzo), tubo(Stoffa::panno, o + V3{-0.012, 0, 0.57}, o + V3{-0.005, 0, 0.635}, 0.085, 0.070, fine ? 10 : 5, pezzo);        // il collo nel bavero
        if (fine) uovo(Stoffa::volto, {0.115, 0, 0.765}, {0.022, 0.014, 0.024}), uovo(Stoffa::finimento, {-0.02, 0, 0.17}, {0.143, 0.190, 0.034});       // il naso, il cinturone
        if (c.seme >> 20 & 1) tubo(Stoffa::panno, o + V3{0.01, 0, 0.82}, o + V3{0.01, 0, 0.93}, 0.108, 0.098, fine ? 10 : 5, pezzo + 1), box(Stoffa::finimento, o + V3{0.12, 0, 0.83}, {0.05, 0.07, 0.008}, pezzo + 1);     // il berretto da campo, con la visiera
        else uovo(Stoffa::panno, {0.0, 0, 0.86}, {0.13, 0.115, 0.075}), uovo(Stoffa::panno, {0.0, 0, 0.835}, {0.155, 0.14, 0.018});                                                                               // l'elmetto Adrian
        for (double l : {1.0, -1.0}) {
            tubo(Stoffa::panno, o + V3{0, l * 0.12, 0.05}, o + V3{0.42, l * 0.14, 0.03}, 0.095, 0.075, fine ? 8 : 4, pezzo + 2), tubo(Stoffa::panno, o + V3{0.42, l * 0.14, 0.03}, o + V3{0.50, l * 0.14, -0.38}, 0.070, 0.055, fine ? 8 : 4, pezzo + 2);
            tubo(Stoffa::panno, o + V3{-0.01, l * 0.195, 0.52}, o + V3{0.10, l * 0.235, 0.27}, 0.070, 0.056, fine ? 8 : 4, pezzo + 3), tubo(Stoffa::panno, o + V3{0.09, l * 0.235, 0.28}, o + V3{0.36, l * 0.10, 0.27}, 0.056, 0.042, fine ? 8 : 4, pezzo + 3);
            if (fine) uovo(Stoffa::volto, {0.39, l * 0.085, 0.275}, {0.045, 0.035, 0.035});
        }
    }
    void traino(int fine) {                   // la pariglia e il suo carro di granate, in marcia
        const bool a_terra = c.rotta > 0.68;
        const double g = c.fase * 2 * PI / 1.55;
        const std::size_t da = m.v.size();
        carro(fine, true);
        for (std::size_t q = da; q < m.v.size(); ++q) m.v[q].p.x -= 1.55;
        for (double l : {1.0, -1.0}) {
            Posa z = c.paura > 0 ? Posa{-0.30, -0.35} : Posa{};
            if (!c.ferite.empty()) z.ferita = &c.ferite[l > 0 ? 0 : 1];
            cavallo({1.75, l * 0.47, 0}, g + (l > 0 ? 0 : 2.2), a_terra && (c.seme % 3 || l > 0), fine, l > 0 ? 40 : 50, z);
        }
        if (c.rotta < 0.75) {
            uomo_seduto({-0.21, 0.10, 1.40}, fine, 60);        // sulla panca, davanti al telone
            if (fine) for (double l : {1.0, -1.0}) trave(Stoffa::finimento, {0.19, l * 0.06, 1.67}, {2.70, l * 0.47, 1.62}, 0.018, 64);
        }
    }
    void autocarro(int fine) {                // la Fiat 18 BL in colonna: le stesse misure del mezzo vero (data/mezzi/fiat_18bl.toml), coi pezzi che si vedono di lontano
        const double S0 = 0.555, xm = 2.22 + S0, ass = 1.87 + S0, post = ass - 3.65, coda = -2.775, cab = 0.62 + S0, L = 0.90, z0 = 1.12, giu = c.rotta > 0.6 ? 0.16 : 0;
        auto gommata = [&](V3 a, double r, double largo) {        // gomma piena sul cerchio, dieci razze di ghisa verniciata
            const int n = fine ? 22 : 9;
            rete(Stoffa::coperta, n, 1, [&](double u, double w) { return a + V3{r * std::cos(2 * PI * u), largo * (w - 0.5), r * std::sin(2 * PI * u)}; }, 2);
            for (double k : {0.5, -0.5}) rete(Stoffa::coperta, n, 1, [&](double u, double w) { const double q = r * (0.86 + 0.14 * w); return a + V3{q * std::cos(2 * PI * u), largo * k, q * std::sin(2 * PI * u)}; }, 2), rete(Stoffa::latta, n, 1, [&](double u, double w) { const double q = r * (fine ? 0.74 + 0.12 * w : 0.86 * w); return a + V3{q * std::cos(2 * PI * u), largo * k * 0.96, q * std::sin(2 * PI * u)}; }, 2);
            if (fine) for (int i = 0; i < 10; ++i) { const double g = 2 * PI * i / 10; trave(Stoffa::latta, a, a + V3{0.78 * r * std::cos(g), 0, 0.78 * r * std::sin(g)}, 0.05, 2); }
            tubo(Stoffa::latta, a - V3{0, largo * 0.7 + 0.02, 0}, a + V3{0, largo * 0.7 + 0.02, 0}, 0.095, 0.095, fine ? 9 : 5, 2);
        };
        for (double l : {1.0, -1.0}) {
            box(Stoffa::latta, {(xm + coda) / 2, l * 0.40, 0.80}, {(xm - coda) / 2 - 0.08, 0.04, 0.09}, 1);
            gommata({ass, l * 0.71, 0.45 - giu}, 0.45, 0.11), gommata({post, l * 0.72, 0.51}, 0.51, 0.24);
            rete(Stoffa::latta, fine ? 8 : 2, 1, [&](double u, double w) { const double q = misto(0.3, PI - 0.1, u); return V3{ass + 0.60 * std::cos(q), l * (0.60 + 0.26 * w), 0.45 + 0.58 * std::sin(q)}; }, 1);
            if (fine) for (double y : {0.60, 0.86}) rete(Stoffa::latta, 10, 1, [&](double u, double w) { const double q = misto(0.3, PI - 0.1, u), s = 0.045 * w; return V3{ass + (0.60 - s) * std::cos(q), l * y, 0.45 + (0.58 - s) * std::sin(q)}; }, 1);        // il bordo ripiegato del parafango
            if (fine) for (double q : {0.75, 2.45}) trave(Stoffa::latta, {ass + 0.58 * std::cos(q), l * 0.80, 0.45 + 0.56 * std::sin(q)}, {ass + 0.58 * std::cos(q), l * 0.42, 0.80}, 0.022, 1);       // e le sue staffe al telaio
            if (fine) con(Stoffa::ottone, [&] { m.ellissoide(0, Mat::metallo, {xm - 0.10, l * 0.56, 1.22}, {0.11, 0.12, 0.13}, 10, 7); }, 3);
        }
        rete(Stoffa::latta, fine ? 10 : 3, 1, [&](double u, double w) { const double q = PI * u; return V3{misto(xm - 0.08, cab + 0.45, w), 0.40 * std::cos(q), 1.05 + 0.42 * std::pow(std::sin(q), 0.6)}; }, 3);
        for (double l : {1.0, -1.0}) box(Stoffa::latta, {xm - 0.04, l * 0.36, 1.09}, {0.06, 0.035, 0.40}, 4);        // la cornice del radiatore, il nido d'ape, il tappo
        box(Stoffa::latta, {xm - 0.04, 0, 0.72}, {0.06, 0.36, 0.035}, 4), rete(Stoffa::latta, fine ? 10 : 3, 1, [&](double u, double w) { return V3{xm + 0.02 - 0.12 * w, 0.395 * std::cos(PI * u), 1.42 + 0.12 * std::sin(PI * u)}; }, 4);
        rete(Stoffa::latta, fine ? 10 : 3, 1, [&](double u, double w) { return V3{xm + 0.018, 0.395 * std::cos(PI * u) * w, 1.40 + 0.14 * std::sin(PI * u) * w}; }, 4);
        box(Stoffa::nucleo_radiatore, {xm - 0.045, 0, 1.08}, {0.05, 0.335, 0.335}, 4);
        if (fine) tubo(Stoffa::ottone, {xm - 0.04, 0, 1.52}, {xm - 0.04, 0, 1.60}, 0.045, 0.040, 9, 4);
        box(Stoffa::latta, {cab + 0.45, 0, 1.25}, {0.02, 0.62, 0.40}, 1), box(Stoffa::latta, {cab + 0.15, 0, 0.88}, {0.42, 0.80, 0.03}, 1);
        box(Stoffa::cassa, {cab - 0.10, 0, 1.28}, {0.26, 0.78, 0.13}, 5), box(Stoffa::cassa, {cab - 0.36, 0, 1.65}, {0.04, 0.78, 0.28}, 5);
        if (fine) tubo(Stoffa::ferro, {cab + 0.42, 0.34, 1.30}, {cab + 0.17, 0.34, 1.64}, 0.018, 0.018, 6, 5), con(Stoffa::ferro, [&] { m.griglia(0, Mat::metallo, 14, 5, [&](double u, double w) { const double a = 2 * PI * u, b = 2 * PI * w, r = 0.20 + 0.015 * std::cos(b); return V3{cab + 0.16 + 0.55 * r * std::sin(a) * -1.0, 0.34 + r * std::cos(a), 1.65 + 0.83 * r * std::sin(a) + 0.015 * std::sin(b)}; }); }, 5);
        rete(Stoffa::tela_cerata, fine ? 8 : 2, fine ? 5 : 1, [&](double u, double w) { const double q = 2 * u - 1; return V3{misto(cab - 0.45, cab + 0.62, w), 0.86 * q, 2.52 - 0.12 * std::pow(std::abs(q), 4) - 0.12 * w * w}; }, 7);
        const double a = cab - 0.48, X = (a - coda) / 2, xc = (a + coda) / 2;
        box(Stoffa::assito, {xc, 0, z0}, {X, L, 0.05}, 5);
        for (double l : {1.0, -1.0}) box(Stoffa::assito, {xc, l * L, z0 + 0.31}, {X, 0.03, 0.31}, 6), box(Stoffa::assito, {xc + l * X, 0, z0 + 0.31}, {0.03, L, 0.31}, 6);
        if (c.seme % 4) rete(Stoffa::tela_cerata, fine ? 18 : 4, fine ? 14 : 5, [&](double u, double w) { const double q = PI * w; return V3{xc + (X + 0.04) * (1 - 2 * u), (L + 0.04) * std::copysign(std::pow(std::abs(std::cos(q)), 0.7), std::cos(q)), z0 + 0.60 + 1.02 * std::pow(std::sin(q), 0.55) - 0.035 * std::pow(std::sin(PI * 4 * u), 2)}; }, 8);
        else for (int i = 0; i < 8; ++i) box(Stoffa::cassa, {xc - X * 0.75 + X * 0.5 * (i % 4), (i / 4 ? 0.42 : -0.42), z0 + 0.30}, {X * 0.22, 0.36, 0.24}, 9);
        if (c.rotta < 0.75) uomo_seduto({cab - 0.18, 0.34, 1.42}, fine, 60), uomo_seduto({cab - 0.18, -0.36, 1.42}, fine, 70);
    }
    void carro(int fine, bool attaccato = false) {     // un carro da battaglione, col telone o senza; il timone a terra, o fra i cavalli
        const double X = attaccato ? 1.64 : c.semi.x * 0.78, Y = attaccato ? 0.76 : c.semi.y * 0.80, piano = 0.82, giu = attaccato ? std::max(0.0, c.rotta - 0.4) : c.rotta;
        const bool telone = c.seme % 3 != 0;
        const double pende = giu > 0.4 ? 0.35 : 0.0;
        auto P = [&](V3 q) { return V3{q.x, q.y * std::cos(pende) - (q.z - 0.3) * std::sin(pende), std::max(0.02, 0.3 + (q.z - 0.3) * std::cos(pende) + q.y * std::sin(pende))}; };
        const std::size_t da = m.v.size();
        box(Stoffa::assito, {0, 0, piano}, {X, Y, 0.05}, 1);
        for (double k : {1.0, -1.0}) box(Stoffa::assito, {0, k * Y, piano + 0.27}, {X, 0.03, 0.24}, 2), box(Stoffa::assito, {k * X, 0, piano + 0.27}, {0.03, Y, 0.24}, 3);
        if (telone) rete(Stoffa::tela_cerata, fine ? 14 : 3, fine ? 14 : 5, [&](double u, double w) { const double g = PI * w, avanti = attaccato ? X - 0.62 : X + 0.05; return V3{misto(avanti, -X - 0.05, u), (Y + 0.05) * std::cos(g), piano + 0.45 + 0.88 * std::pow(std::sin(g), 0.75) - (fine ? 0.035 * std::abs(std::sin(PI * 4 * u)) : 0.0)}; }, 4);
        else if (c.seme % 2) box(Stoffa::cassa, {-0.2, 0.05, piano + 0.35}, {X * 0.6, Y * 0.75, 0.28}, 5);
        else if (fine) for (int i = 0; i < 7; ++i) con(Stoffa::sacco, [&] { m.ellissoide(0, Mat::metallo, {-X + 0.3 + 0.4 * (i % 4), i < 4 ? -0.25 : 0.25, piano + 0.20 + 0.05 * (i % 3)}, {0.24, 0.30, 0.16}, 8, 5); }, 6);
        for (double k : {1.0, -1.0}) ruota({X * 0.62, k * (Y + 0.10), 0.46}, 0.46, 0.06, fine, 7), ruota({-X * 0.62, k * (Y + 0.10), 0.56}, 0.56, 0.06, fine, 7);
        if (attaccato) trave(Stoffa::legno_grezzo, {X, 0, 0.62}, {X + 2.35, 0, 0.95}, 0.08, 8), box(Stoffa::assito, {X - 0.30, 0, 1.36}, {0.16, Y, 0.035}, 9);       // il timone e la panca
        else trave(Stoffa::legno_grezzo, {X, 0, 0.55}, {X + 1.5, 0, 0.12}, 0.08, 8);
        if (pende > 0) for (std::size_t q = da; q < m.v.size(); ++q) m.v[q].p = P(m.v[q].p);
    }
    void vagone(int fine) {
        const double X = c.semi.x, Y = c.semi.y, piano = 1.15, h = 2 * c.semi.z;
        const int specie = static_cast<int>(c.seme % 5);      // chiuso, chiuso, pianale col telone, pianale coi carri, cisterna
        box(Stoffa::ferro, {0, 0, piano - 0.12}, {X, Y * 0.55, 0.11}, 1);
        for (double x : {X * 0.60, -X * 0.60}) for (double k : {1.0, -1.0}) { ruota({x, k * 0.72, 0.48}, 0.48, 0.12, false, 2); if (fine) box(Stoffa::ferro, {x, k * 0.92, 0.55}, {0.42, 0.05, 0.10}, 3); }
        if (fine) for (double k : {1.0, -1.0}) for (double y : {0.55, -0.55}) tubo(Stoffa::ferro, {k * X, y, piano - 0.08}, {k * (X + 0.42), y, piano - 0.08}, 0.06, 0.14, 10, 4);
        if (specie < 2) {
            for (double k : {1.0, -1.0}) rete(Stoffa::bruno_ferrovia, 1, 1, [&](double u, double w) { return V3{X * (1 - 2 * u), k * Y, piano + (h - 0.35 - piano) * w}; }, 5), rete(Stoffa::bruno_ferrovia, 1, 1, [&](double u, double w) { return V3{k * X, Y * (1 - 2 * u), piano + (h - 0.35 - piano) * w}; }, 6);
            rete(Stoffa::carta_catramata, 1, fine ? 10 : 4, [&](double u, double w) { const double y = 2 * w - 1; return V3{(X + 0.10) * (1 - 2 * u), (Y + 0.12) * y, h - 0.38 + 0.36 * (1 - y * y)}; }, 7);
            if (fine) for (double k : {1.0, -1.0}) box(Stoffa::bruno_ferrovia, {0, k * (Y + 0.04), piano + 1.0}, {0.80, 0.03, 0.98}, 8), box(Stoffa::ferro, {0, k * (Y + 0.06), piano + 2.02}, {1.65, 0.02, 0.04}, 9);
        } else if (specie == 4) {
            tubo(Stoffa::latta, {-X * 0.88, 0, piano + 0.95}, {X * 0.88, 0, piano + 0.95}, 0.92, 0.92, fine ? 20 : 8, 5), tubo(Stoffa::latta, {0, 0, piano + 1.8}, {0, 0, piano + 2.15}, 0.26, 0.26, fine ? 12 : 5, 6);
        } else {
            box(Stoffa::assito, {0, 0, piano + 0.04}, {X, Y, 0.05}, 5);
            for (double k : {1.0, -1.0}) box(Stoffa::bruno_ferrovia, {0, k * Y, piano + 0.24}, {X, 0.03, 0.20}, 6);
            if (specie == 2) rete(Stoffa::tela_cerata, fine ? 18 : 5, fine ? 10 : 4, [&](double u, double w) { const double g = PI * w, x = 1 - 2 * u; return V3{X * 0.92 * x, Y * 0.92 * std::cos(g), piano + 0.15 + (1.25 + 0.22 * std::sin(u * 19 + c.seme % 7)) * std::pow(std::sin(g), 0.6) * (1 - std::pow(std::abs(x), 9))}; }, 7);
            else for (double x : {-X * 0.5, X * 0.5}) box(Stoffa::cassa, {x, 0, piano + 0.62}, {X * 0.36, Y * 0.72, 0.52}, 8);
        }
    }
    void locomotiva(int fine) {               // una tre assi col tender, com'erano quelle da tradotta
        const int n = fine ? 22 : 8;
        box(Stoffa::ferro, {0.6, 0, 1.05}, {4.6, 0.80, 0.10}, 1);
        tubo(Stoffa::ghisa, {0.4, 0, 2.05}, {4.4, 0, 2.05}, 0.68, 0.68, n, 2), tubo(Stoffa::ghisa, {4.4, 0, 2.05}, {5.2, 0, 2.05}, 0.74, 0.74, n, 3);
        tubo(Stoffa::ghisa, {4.75, 0, 2.6}, {4.75, 0, 3.75}, 0.20, 0.26, fine ? 14 : 6, 4), tubo(Stoffa::ghisa, {2.6, 0, 2.6}, {2.6, 0, 3.15}, 0.30, 0.26, fine ? 14 : 6, 4);
        if (fine) tubo(Stoffa::ottone, {1.5, 0, 2.6}, {1.5, 0, 3.05}, 0.20, 0.10, 12, 5), tubo(Stoffa::ghisa, {5.2, 0, 2.05}, {5.26, 0, 2.05}, 0.55, 0.50, 18, 5);
        box(Stoffa::ghisa, {-0.55, 0, 2.05}, {0.90, 1.28, 0.95}, 6);
        rete(Stoffa::ghisa, 1, fine ? 8 : 3, [&](double u, double w) { const double y = 2 * w - 1; return V3{-1.9 + 2.5 * u, 1.42 * y, 3.55 + 0.22 * (1 - y * y)}; }, 7);
        for (double x : {-1.4, 0.3}) for (double k : {1.0, -1.0}) trave(Stoffa::ferro, {x, k * 1.22, 2.9}, {x, k * 1.22, 3.6}, 0.07, 7);
        for (double x : {0.6, 2.1, 3.6}) for (double k : {1.0, -1.0}) ruota({x, k * 0.74, 0.70}, 0.70, 0.13, fine, 8);
        if (fine) for (double k : {1.0, -1.0}) trave(Stoffa::acciaio, {0.6, k * 0.90, 0.55}, {3.6, k * 0.90, 0.55}, 0.10, 9), tubo(Stoffa::ghisa, {4.2, k * 0.95, 0.85}, {5.1, k * 0.95, 0.85}, 0.26, 0.26, 12, 9);
        // il tender col carbone
        box(Stoffa::ghisa, {-4.0, 0, 1.75}, {1.75, 1.25, 0.70}, 10);
        rete(Stoffa::terra_smossa, fine ? 10 : 3, fine ? 8 : 3, [&](double u, double w) { const double x = 2 * u - 1, y = 2 * w - 1; return V3{-4.0 + 1.6 * x, 1.1 * y, 2.42 + 0.45 * (1 - x * x) * (1 - y * y) + 0.10 * (rumore(u * 9, w * 9, 417) - 0.5)}; }, 11);
        for (double x : {-3.0, -5.0}) for (double k : {1.0, -1.0}) ruota({x, k * 0.74, 0.48}, 0.48, 0.12, false, 8);
    }
    // ---- la sanità
    void corsia(int fine) {                   // la tenda da venticinque letti della Croce Rossa, modello 1911: 9 × 11 m, pali laterali 2,10, colmo 4,20, due porte, dodici finestre, due sfiatatoi [F]
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, gr = c.semi.z, giu = c.rotta;
        const bool piccola = X < 3;
        const int campate = piccola ? 2 : 4, nx = campate * (fine ? 6 : 1);
        auto cala = [&](V3 q) {
            if (giu <= 0) return q;
            const double r = rumore(q.x * 0.8 + c.seme % 90, q.y * 0.8, 421) - 0.5, k = std::clamp(giu * 1.5 - 0.5 * (q.x + X) / (2 * X), 0.0, 1.0);
            return V3{q.x + 0.5 * k * r, q.y * (1 + 0.10 * k), q.z * (1 - 0.80 * k) + 0.45 * k * std::abs(r) * q.z / h};
        };
        auto pancia = [&](double x) { return 0.06 * std::pow(std::abs(std::sin(PI * (x + X) * campate / (2 * X))), 1.3); };
        for (double k : {1.0, -1.0}) {
            rete(Stoffa::telo_corsia, nx, fine ? 4 : 1, [&](double u, double w) { const double x = (X + 0.02) * (1 - 2 * u); return cala({x, k * (Y + 0.10 * (1 - w) - 0.5 * pancia(x) * std::sin(PI * w)), gr * w}); }, 1);
            rete(Stoffa::telo_corsia, nx, fine ? 8 : 2, [&](double u, double w) { const double x = X * (1 - 2 * u); return cala({x * (1 + 0.012), k * (Y + 0.22) * (1 - w), gr - 0.09 + (h - gr + 0.09) * w - pancia(x) * (0.35 + 0.65 * std::sin(PI * w))}); }, 2);
            if (fine) rete(Stoffa::telo_corsia, nx, 1, [&](double u, double w) { const double x = X * (1 - 2 * u); return cala({x * 1.012, k * (Y + 0.225), gr - 0.09 - 0.17 * w - 0.03 * w * std::abs(std::sin(x * 7))}); }, 3);        // la balza
            rete(Stoffa::telo_corsia, fine ? 12 : 2, fine ? 5 : 1, [&](double u, double w) { const double y = (Y + 0.10 * (1 - w)) * (1 - 2 * u), cima = h - (h - gr) * std::min(1.0, std::abs(y) / Y); return cala({k * (X + 0.02), y, cima * w}); }, 4);
        }
        if (!fine || giu > 0.35) return;
        const double la = piccola ? 0.55 : 1.0, al = piccola ? 1.75 : 2.0;
        for (double k : {1.0, -1.0})          // le portiere raccolte, e il buio dentro
            for (double l : {1.0, -1.0}) rete(Stoffa::telo_corsia, 5, 6, [&](double u, double w) { return V3{k * (X + 0.05 + 0.05 * std::sin(u * 9)), l * (la - (0.10 + 0.32 * std::pow(std::abs(2 * w - 0.9), 1.5)) * u), al * w}; }, 5);
        if (!piccola) for (double x : {-X * 0.45, X * 0.45}) tubo(Stoffa::ferro, {x, 0, h - 0.10}, {x, 0, h + 0.28}, 0.13, 0.13, 10, 6), tubo(Stoffa::ferro, {x, 0, h + 0.30}, {x, 0, h + 0.46}, 0.24, 0.02, 10, 6);
        for (double k : {1.0, -1.0})
            for (int i = 0; i <= campate; ++i) {
                const double x = X * (1 - 2.0 * i / campate);
                trave(Stoffa::legno_grezzo, {x, k * (Y + 1.55), 0}, {x, k * (Y + 1.48), 0.22}, 0.05, 7);
                trave(Stoffa::telo_tenda, {x, k * (Y + 0.20), gr - 0.12}, {x, k * (Y + 1.50), 0.18}, 0.022, 7);                                       // le corde
            }
        if (piccola)                          // la medicazione porta due bandiere, la nazionale e quella di neutralità [F]
            for (double l : {1.0, -1.0}) tubo(Stoffa::legno_grezzo, {X, l * (Y + 0.1), 0}, {X, l * (Y + 0.1), h + 1.1}, 0.028, 0.022, 6, 7), drappo({X, l * (Y + 0.1), h + 1.05}, 0.75, 0.55, l > 0);
    }
    void drappo(V3 p, double lungo, double alto, bool rossa) {      // quasi floscio: scende e fa due pieghe. contorno 8: la croce; 9: la nazionale
        for (double lato : {1.0, -1.0})
            rete(Stoffa::bandiera, 12, 6, [&](double u, double w) {
                const double x = lungo * u * 0.86, onda = 0.09 * lungo * std::sin(u * 8 + w * 1.5) * u;
                return V3{p.x - x, p.y + onda + lato * 0.004, p.z - alto * w - 0.32 * lungo * u * u};
            }, rossa ? 8 : 9);
    }
    void pennone(int fine) {
        const double h = 2 * c.semi.z;
        tubo(Stoffa::legno_grezzo, {0, 0, 0}, {0, 0, h}, 0.075, 0.045, fine ? 9 : 4, 1);
        trave(Stoffa::legno_grezzo, {0, -1.5, h - 0.9}, {0, 1.5, h - 0.9}, 0.06, 1);
        if (fine) con(Stoffa::ottone, [&] { m.ellissoide(0, Mat::metallo, {0, 0, h + 0.05}, {0.08, 0.08, 0.08}, 8, 6); }, 2);
        drappo({0, 1.35, h - 0.95}, 1.7, 1.25, true), drappo({0, -1.35, h - 0.95}, 1.7, 1.25, false);
        if (fine) box(Stoffa::legno_grezzo, {0.12, 0, 1.75}, {0.02, 0.62, 0.30}, 3);
    }
    void tetto(double X, double Y, double gr, double h, double sporge, double colmo, int fine, int pezzo) {      // a padiglione, il colmo lungo y; colmo: mezza lunghezza
        const double giu = std::clamp((c.rotta - 0.35) / 0.5, 0.0, 1.0);
        auto cala = [&](V3 q) { const double n = rumore(q.x * 0.5 + c.seme % 80, q.y * 0.5, 423); return V3{q.x, q.y, gr + (q.z - gr) * (1 - giu * (0.45 + 0.9 * n))}; };
        for (double k : {1.0, -1.0}) {
            rete(Stoffa::tegole, fine ? 14 : 2, fine ? 5 : 1, [&](double u, double w) { return cala({k * (X + sporge) * (1 - w), misto(Y + sporge, colmo, w) * (1 - 2 * u), gr + (h - gr) * w}); }, pezzo);
            rete(Stoffa::tegole, fine ? 8 : 1, fine ? 5 : 1, [&](double u, double w) { return cala({(X + sporge) * (1 - w) * (1 - 2 * u), k * misto(Y + sporge, colmo, w), gr + (h - gr) * w}); }, pezzo);
            box(Stoffa::pietra_bianca, {k * (X + 0.16), 0, gr - 0.10}, {0.18, Y + 0.34, 0.10}, 30), box(Stoffa::pietra_bianca, {0, k * (Y + 0.16), gr - 0.10}, {X + 0.34, 0.18, 0.10}, 30);        // la cornice di gronda
        }
    }
    void muri(Stoffa st, double X, double Y, double alto, int fine) {
        const double giu = c.rotta;
        auto cima = [&](double q, int f) { return alto * (1 - giu * std::clamp(1.5 * rumore(q * 0.45 + c.seme % 70, f * 7.0, 425) - 0.35, 0.0, 0.85)); };
        const int n = fine && giu > 0.02 ? 22 : 1;
        for (double k : {1.0, -1.0}) {
            rete(st, n, 1, [&](double u, double w) { const double y = Y * (1 - 2 * u); return V3{k * X, y, cima(y, k > 0 ? 1 : 2) * w}; }, k > 0 ? 1 : 2);
            rete(st, n, 1, [&](double u, double w) { const double x = X * (1 - 2 * u); return V3{x, k * Y, cima(x, k > 0 ? 3 : 4) * w}; }, k > 0 ? 3 : 4);
        }
    }
    void villa(int fine) {                    // due piani e il sottotetto, il corpo di mezzo col timpano, la scalinata: una villa di campagna del Trevigiano come tante, nessuna in particolare [S]
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, gr = h * 0.76;
        muri(Stoffa::muro_villa, X, Y, gr, fine);
        if (c.rotta < 0.9) tetto(X, Y, gr, h, 0.42, Y - X * 0.75, fine, 5);
        if (c.rotta > 0.55) return;
        const double my = 2.7, sp = 0.32, tg = gr + 1.35;                         // l'avancorpo e il suo timpano
        box(Stoffa::muro_villa, {X + sp / 2, 0, gr / 2}, {sp / 2 + 0.01, my, gr / 2}, 6);
        for (double k : {1.0, -1.0}) rete(Stoffa::tegole, 1, fine ? 4 : 1, [&](double u, double w) { return V3{X + sp + 0.22 - (X * 0.75) * u, k * (my + 0.30) * (1 - w), gr + (tg - gr) * w + 0.06}; }, 5);
        rete(Stoffa::pietra_bianca, 8, 2, [&](double u, double w) { const double y = my * (1 - 2 * u); return V3{X + sp + 0.012, y, gr + (tg - gr) * (1 - std::abs(y) / my) * w}; }, 31);
        if (!fine) return;
        for (double k : {1.0, -1.0}) trave(Stoffa::pietra_bianca, {X + sp + 0.10, k * (my + 0.25), gr + 0.02}, {X + sp + 0.10, 0, tg + 0.02}, 0.16, 30);
        trave(Stoffa::pietra_bianca, {X + sp + 0.10, -my - 0.2, gr - 0.05}, {X + sp + 0.10, my + 0.2, gr - 0.05}, 0.18, 30);
        for (int i = 0; i < 5; ++i) box(Stoffa::pietra_bianca, {X + sp + 0.25 + 0.30 * (4 - i) / 1.0, 0, 0.09 + 0.18 * i}, {0.25 + 0.0 * i, 1.7, 0.09}, 30);
        for (double y : {-1.05, 1.05}) box(Stoffa::pietra_bianca, {X + sp + 0.55, y * 1.75, 0.55}, {0.75, 0.13, 0.55}, 30);
        box(Stoffa::pietra_bianca, {X + sp + 0.30, 0, 4.02}, {0.42, 1.25, 0.07}, 30);                        // il balcone
        for (int i = 0; i < 11; ++i) box(Stoffa::pietra_bianca, {X + sp + 0.66, -1.1 + 0.22 * i, 4.36}, {0.035, 0.035, 0.27}, 30);
        box(Stoffa::pietra_bianca, {X + sp + 0.66, 0, 4.66}, {0.06, 1.22, 0.05}, 30);
        for (const auto& [x, y] : {std::pair{-X * 0.35, Y * 0.62}, {X * 0.30, -Y * 0.60}, {-X * 0.35, -Y * 0.30}}) {          // i camini alla veneta
            const double z0 = gr + 0.4;
            box(Stoffa::muro_villa, {x, y, z0 + 1.1}, {0.32, 0.32, 1.3}, 7), rete(Stoffa::muro_villa, 10, 1, [&, x = x, y = y](double u, double w) { const double a = 2 * PI * u, q = 0.34 + 0.22 * w; return V3{x + q * std::cos(a), y + q * std::sin(a), z0 + 2.35 + 0.55 * w}; }, 7);
        }
    }
    void barchessa(int fine) {                // il rustico coi portici: gli archi li dipinge il materiale, i pilastri sono in rilievo
        const double X = c.semi.x, Y = c.semi.y, h = 2 * c.semi.z, gr = h * 0.70;
        muri(Stoffa::muro_barchessa, X, Y, gr, fine);
        if (c.rotta < 0.9) tetto(X, Y, gr, h, 0.45, Y - X * 0.6, fine, 5);
        if (!fine || c.rotta > 0.55) return;
        for (int i = 0; i <= 5; ++i) box(Stoffa::muro_barchessa, {X + 0.07, Y * (1 - 2.0 * i / 5) * 0.965, gr * 0.47}, {0.09, 0.27, gr * 0.47}, 6);
    }
    void autolettiga(int fine) {              // la Fiat 15 ter, ferma: la stessa del mezzo vero, coi pezzi che si vedono di lontano
        constexpr double S0 = 0.53;               // dagli assi del mezzo a questi
        const double X0 = -0.53 + S0, XC = -2.98 + S0, xm = 1.92 + S0, xw = 0.80 + S0, L = 0.85, z0 = 1.02, z1 = 2.48, giu = c.rotta > 0.5 ? 0.22 : 0.0;
        for (double k : {1.0, -1.0}) {
            box(Stoffa::latta, {(xm + XC) / 2, k * 0.40, 0.74}, {(xm - XC) / 2 - 0.05, 0.035, 0.085}, 1);
            ruota({1.525 + S0, k * 0.68, 0.42 - giu * 0.5}, 0.42, 0.09, fine, 2), ruota({-1.525 + S0, k * 0.69, 0.44}, 0.44, 0.16, fine, 2);
            rete(Stoffa::latta, fine ? 8 : 2, 1, [&](double u, double w) { const double g = misto(0.35, PI - 0.2, u); return V3{1.525 + S0 + 0.56 * std::cos(g), k * (0.56 + 0.26 * w), 0.42 + 0.55 * std::sin(g)}; }, 1);
            if (fine) con(Stoffa::ottone, [&] { m.ellissoide(0, Mat::metallo, {xm - 0.02, k * 0.50, 1.12}, {0.10, 0.11, 0.12}, 10, 7); }, 3), box(Stoffa::latta, {0.25 + S0, k * 0.72, 0.56}, {0.32, 0.13, 0.02}, 1);
        }
        rete(Stoffa::latta, fine ? 10 : 3, 1, [&](double u, double w) { const double g = PI * u; return V3{misto(xm - 0.08, xw, w), 0.35 * std::cos(g) * (std::abs(std::cos(g)) > 0.5 ? 1.0 : 1.0), 0.92 + 0.40 * std::pow(std::sin(g), 0.6)}; }, 1);   // il cofano
        box(Stoffa::ottone, {xm - 0.05, 0, 1.02}, {0.05, 0.33, 0.35}, 4), box(Stoffa::ghisa, {xm + 0.004, 0, 1.01}, {0.004, 0.27, 0.29}, 4);
        box(Stoffa::latta, {xw, 0, 1.15}, {0.02, 0.50, 0.36}, 1), box(Stoffa::cassa, {0.10, 0, 1.18}, {0.28, 0.62, 0.12}, 5), box(Stoffa::cassa, {-0.02 + 0.05, 0, 1.55}, {0.04, 0.62, 0.26}, 5);
        if (fine) tubo(Stoffa::ferro, {xw - 0.02, 0.30, 1.25}, {xw - 0.42, 0.30, 1.58}, 0.016, 0.016, 6, 5), con(Stoffa::ferro, [&] { m.griglia(0, Mat::metallo, 14, 5, [&](double u, double w) { const double a = 2 * PI * u, b = 2 * PI * w; const V3 e{0.63 * std::cos(a), std::sin(a), 0.78 * std::cos(a)}; return V3{xw - 0.42, 0.30, 1.58} + e * (0.19 + 0.014 * std::cos(b)) + V3{-0.78, 0, 0.62} * (0.014 * std::sin(b)); }); }, 5);
        box(Stoffa::furgone, {(X0 + XC) / 2, 0, (z0 + z1) / 2 - giu * 0.4}, {(X0 - XC) / 2, L, (z1 - z0) / 2}, 6), box(Stoffa::furgone, {(X0 + XC) / 2, 0, z1 + 0.05 - giu * 0.4}, {(X0 - XC) / 2 + 0.05, L + 0.04, 0.05}, 6);
        rete(Stoffa::tela_cerata, fine ? 8 : 2, fine ? 5 : 1, [&](double u, double w) { const double g = 2 * u - 1; return V3{misto(X0, X0 + 1.12, w), 0.76 * g, 2.36 - 0.10 * std::pow(std::abs(g), 4) - 0.10 * w * w}; }, 7);
        if (fine) for (double k : {1.0, -1.0}) trave(Stoffa::ferro, {X0 + 1.05, k * 0.72, 2.22}, {xw - 0.05, k * 0.50, 1.45}, 0.022, 7);
    }
    void tutto(int fine, V3 vento) {
        const V3 s = c.semi;
        switch (c.tipo) {
            case Arredo::hangar: c.lamiera ? capannone_di_lamiera(fine) : capannone(true, fine); break;
            case Arredo::invaso: invaso(fine); break;
            case Arredo::tenda: capannone(false, fine); break;
            case Arredo::baracca: baracca(fine); break;
            case Arredo::manica: manica(vento); break;
            case Arredo::fusto: fusto(); break;
            case Arredo::cassa: {
                box(Stoffa::cassa, {0, 0, s.z}, s);
                for (double k : {1.0, -1.0}) box(Stoffa::legno_grezzo, {k * s.x * 0.72, 0, s.z}, {0.035, s.y + 0.012, s.z + 0.012}, 1);
                break;
            }
            case Arredo::cavalletto: {
                if (s.z < 0.2) {   // un cuneo per le ruote, col buco per la corda
                    con(Stoffa::legno_grezzo, [&] { m.griglia(0, Mat::metallo, 1, 1, [&](double u, double w) { return V3{s.x * (2 * w - 1), s.y * (1 - 2 * u), 2 * s.z * w}; }); m.griglia(0, Mat::metallo, 1, 1, [&](double u, double w) { return V3{s.x, s.y * (1 - 2 * u), 2 * s.z * w}; });
                        for (double k : {1.0, -1.0}) m.griglia(0, Mat::metallo, 1, 1, [&](double u, double w) { return V3{s.x * (2 * u - 1), k * s.y, 2 * s.z * u * w}; }); });
                    break;
                }
                box(Stoffa::legno_grezzo, {0, 0, 2 * s.z - 0.05}, {0.06, s.y + 0.25, 0.05});
                for (double k : {1.0, -1.0})
                    for (double j : {1.0, -1.0}) trave(Stoffa::legno_grezzo, {j * 0.05, k * s.y, 2 * s.z - 0.06}, {j * s.x * 0.8, k * (s.y + 0.08), 0}, 0.06, 1);
                break;
            }
            case Arredo::catasta:
                for (int f = 0; f < 4; ++f)
                    for (int i = 0; i < 6 - f; ++i) tubo(Stoffa::centina, {-s.x + 0.1 * ((i + f) % 3), -s.y + 0.14 * f + 0.28 * i, 0.14 + 0.24 * f}, {s.x - 0.12 * ((i * 2 + f) % 3), -s.y + 0.14 * f + 0.28 * i, 0.14 + 0.24 * f}, 0.135, 0.125, 9, f * 6 + i);
                break;
            case Arredo::conica: conica(fine); break;
            case Arredo::tendina: tendina(fine); break;
            case Arredo::piazzola: piazzola(fine, false); break;
            case Arredo::fossa: piazzola(fine, true); break;
            case Arredo::rete: rete_su_pali(fine); break;
            case Arredo::ricovero: ricovero(fine); break;
            case Arredo::mucchio: mucchio(fine); break;
            case Arredo::carro: carro(fine); break;
            case Arredo::vagone: vagone(fine); break;
            case Arredo::locomotiva: locomotiva(fine); break;
            case Arredo::corsia: corsia(fine); break;
            case Arredo::villa: villa(fine); break;
            case Arredo::barchessa: barchessa(fine); break;
            case Arredo::autolettiga: autolettiga(fine); break;
            case Arredo::traino: traino(fine); break;
            case Arredo::autocarro: autocarro(fine); break;
            case Arredo::filare: filare(fine); break;
            case Arredo::cucina: cucina(fine); break;
            case Arredo::soma: soma(fine); break;
            case Arredo::plotone: plotone(fine); break;
            case Arredo::ciclo: { macchina(c.sella, 0.7, false, fine, 100); if (c.sella != Sella::mitraglia) sposta(0, {}, 0, true); break; }
            case Arredo::pennone: pennone(fine); break;
            case Arredo::telo: case Arredo::casa: case Arredo::rudere: case Arredo::campanile: break;   // i fabbricati li alza campagna.cpp
        }
    }
};
}  // namespace

void metti_cosa(Figura& f, const Cosa& c, int fine, V3 vento, double tempo) {
    Tendaio t{c, {}, tempo};
    const Quat z = Quat::asse({0, 0, 1}, c.prua);
    t.tutto(fine, z.inversa(vento));
    Soggetto s;
    s.cosa = &c;
    f.chi.push_back(s);
    const auto chi = static_cast<std::int16_t>(f.chi.size() - 1);
    const int base = static_cast<int>(f.pos.size());
    for (const auto& v : t.m.v) f.can.push_back(v), f.pos.push_back({c.mondo(v.p) - f.origine, z.ruota(v.n)});
    for (Triangolo q : t.m.t) {
        for (int& i : q.v) i += base;
        q.chi = chi, q.contorno = static_cast<std::int16_t>(q.contorno + 20);
        f.t.push_back(q);
    }
}

void disegna_campi(Pittore& p, const Scena& z, Arredi& a) { disegna_campi(p, z.basi, z.meteo.vento_a(7) + z.amb.vento, z.t, a); }
void disegna_campi(Pittore& p, const std::vector<Base>& basi, V3 vento, double tempo, Arredi& a) {
    const Occhio& o = p.occhio();
    a.pronte.resize(basi.size());
    std::vector<const Figura*> da_stendere;
    std::vector<std::unique_ptr<Figura>> mobili;
    auto pixel = [&](const Cosa& c) {
        const V3 m = c.pos + V3{0, 0, c.semi.z}, l = o.q.inversa(m - o.pos);
        const double r = c.raggio();
        if (l.x < -r) return 0.0;
        const double d = std::max(0.3, l.x);
        if (std::abs(l.y) - r * 1.8 > d * largo_di(o, p.tela()) || std::abs(l.z) - r * 1.8 > d * alto_di(o, p.tela())) return 0.0;
        return r * o.f / std::max(0.3, norma(l));
    };
    for (std::size_t b = 0; b < basi.size(); ++b) {
        const Base& q = basi[b];
        if (std::hypot(q.campo->x - o.pos.x, q.campo->y - o.pos.y) > std::min(9000.0, p.visibile)) continue;
        a.pronte[b].resize(q.cose.size());
        for (std::size_t i = 0; i < q.cose.size(); ++i) {
            const Cosa& c = q.cose[i];
            const double px = pixel(c);
            if (px < 0.9) continue;
            if (c.tipo == Arredo::manica) {   // si muove: si rifà ogni volta
                if (px < 3) continue;
                mobili.push_back(std::make_unique<Figura>(c.pos)), mobili.back()->raggio = c.raggio() + 2.8;
                metti_cosa(*mobili.back(), c, 1, vento, tempo), da_stendere.push_back(mobili.back().get());
                continue;
            }
            auto& g = a.pronte[b][i];
            const int fine = px > 34 ? 1 : 0;
            if (!g.f || g.fine != fine || std::abs(g.rotta - c.rotta) > 0.02 || g.f->chi[0].cosa != &c) {
                g.f = std::make_unique<Figura>(c.pos), g.f->raggio = c.raggio() + 0.8, g.fine = fine, g.rotta = c.rotta;
                metti_cosa(*g.f, c, fine, vento, tempo);
            }
            da_stendere.push_back(g.f.get());
        }
    }
    for (const Figura* f : da_stendere) p.figura(*f, 0, tempo);
    // corde e picchetti
    for (std::size_t b = 0; b < basi.size(); ++b)
        for (const Cosa& c : basi[b].cose) {
            if ((c.tipo != Arredo::hangar && c.tipo != Arredo::tenda) || c.rotta > 0.2 || pixel(c) < 40) continue;
            const bool g = c.tipo == Arredo::hangar;
            const double gr = g ? c.semi.z * 1.04 : c.semi.z * 0.80;
            for (int i = 0, n = g ? 10 : 5; i < n; ++i)
                for (double k : {1.0, -1.0}) {
                    const double x = c.semi.x * (1 - 2.0 * i / (n - 1));
                    p.filo(c.mondo({x, k * (c.semi.y + 0.1), gr}), c.mondo({x, k * (c.semi.y + (g ? 2.6 : 1.7)), 0.05}), true, rampa::CUOIO.in(7));
                }
        }
}

// Da duemila metri una tenda è un puntino: si vede perché è chiara, e perché ce ne sono quaranta in fila
void prepara_retrovie(Pittore& p, const std::vector<Retrovia>& r) {
    const Occhio& o = p.occhio();
    const V3 av = o.q.ruota({1, 0, 0});
    for (const auto& x : r) {
        if (!x.montata) continue;
        const V3 via = x.p - o.pos;
        const double d = norma(via), lungo = std::max(1.0, d);
        if (d > std::min(5200.0, p.visibile) || punto(via, av) < -x.raggio - 200) continue;
        if (x.tipo == Retro::batteria) for (const auto& k : x.cose) if (k.tipo == Arredo::piazzola && 2 * k.semi.x * o.f / lungo > 2) p.chiazze.push_back({Chiazza::Tipo::battuta, k.pos, k.pos, k.semi.x - 0.35});
        for (const auto& s : x.sentieri) if (s.r * 2 * o.f / lungo > 0.42) p.chiazze.push_back({Chiazza::Tipo::battuta, s.a, s.b, s.r});
    }
}
// Da vicino, ogni uomo di un plotone è un soldato intero: la posa viene dal passo della cosa, senza memoria
static Uomo fante_da_vicino(const Cosa& c, int n) {
    const bool loro = c.seme >> 20 & 1, giu = c.steso(n), morto = c.caduti >> n & 1, cammina = !giu && c.paura <= 0 && !c.caduti && c.scarto < 0.3;
    Uomo u(loro ? Divisa::fante_au : c.sella == Sella::moto ? Divisa::autiere_it : Divisa::fante_it, static_cast<std::uint64_t>(c.seme) * 16 + static_cast<std::uint64_t>(n));
    const bool servente = c.sella == Sella::mitraglia && n;
    u.occhiali_su = c.sella == Sella::moto, u.elmetto = c.sella != Sella::moto, u.zaino = !c.sparsi && c.sella == Sella::piedi, u.ha_fucile = true, u.bersagliere = c.sella != Sella::piedi, u.corto = c.sella != Sella::piedi && c.sella != Sella::bici, u.polvere = 0.35 + 0.02 * n, u.pos = c.mondo(c.fante(n));
    const double sorte = static_cast<double>(((c.seme >> 3) + static_cast<unsigned>(n) * 37u) & 63u) / 63.0, k = u.mis.k, pi2 = 2 * PI;
    u.prua = c.prua + (giu ? 2.4 * (sorte - 0.5) * (morto ? 2.2 : c.sparsi ? 0.25 : 1.0) : 0.06 * (sorte - 0.5));
    const Quat z = Quat::asse({0, 0, 1}, u.prua);
    auto loc = [&](V3 p) { return u.pos + z.ruota(p * k); };
    Intento i;
    if (c.in_sella(n) || (servente && !morto)) {      // seduto: il bacino sulla sella, le mani al manubrio, i piedi dove stanno i pedali
        u.pos = c.mondo(c.in_strada(n)), u.prua = c.prua + (servente ? (n == 1 ? PI : 0) : 0.04 * (sorte - 0.5));
        const Quat q = Quat::asse({0, 0, 1}, u.prua);
        auto a = [&](V3 p) { return u.pos + q.ruota(p); };
        const bool bici = c.sella == Sella::bici;
        const double g = c.pedali(n);
        i.prua = u.prua, i.fucile = !servente, i.sguardo = q.ruota({1, 0.35 * (sorte - 0.5), servente && c.paura > 0 ? 0.6 : -0.05});
        i.bacino = a(servente ? V3{0.0, 0, n == 1 ? 0.66 : 0.90} : bici ? V3{-0.21, 0, 0.965} : V3{-0.41, 0, 0.985}), i.inclina = servente ? 0.12 : bici ? 0.52 : 0.14;
        for (int l = 0; l < 2; ++l) {
            const double s = l ? -1 : 1, k_ = g + PI * l;
            i.piede[S(l)] = a(servente ? (n == 1 ? V3{0.56, s * 0.17, 0.48} : V3{0.20, s * 0.17, 0.30}) : bici ? V3{-0.10 + 0.165 * std::sin(k_), s * 0.12, 0.375 + 0.165 * std::cos(k_)} : V3{-0.07, s * 0.19, 0.255}), i.punta[S(l)] = bici ? 0.12 - 0.22 * std::cos(k_) : 0.0, i.ginocchio[S(l)] = {1, s * 0.12, 0.3};
            i.mano[S(l)] = a(servente ? (n == 1 ? V3{0.36, s * 0.07, 1.10} : V3{0.24, s * 0.12, 0.98}) : bici ? V3{0.27, s * 0.245, 0.955} : V3{-0.13, s * 0.325, 1.00}), i.gomito[S(l)] = {-0.4, s * 0.8, -0.7};
        }
        if (i.fucile) i.arma_p = i.bacino + q.ruota({-0.20, -0.20, -0.10}), i.arma_dir = unita(q.ruota({0.30 * (bici ? 1.3 : 0.3), 0.36, 1})), i.arma_su = q.ruota({-1, 0, 0.1}), i.arma_su = unita(i.arma_su - i.arma_dir * punto(i.arma_su, i.arma_dir));      // a tracolla
        u.posa = componi(i, u.mis);
        return u;
    }
    i.prua = u.prua, i.fucile = !morto, i.sguardo = z.ruota({1, 0.5 * (sorte - 0.5), 0.10});
    if (giu) {
        i.reclina = 1.46, i.inclina = morto ? 0.02 : -0.24, i.bacino = loc({0, 0, 0.13}), i.sguardo = z.ruota({0.7, morto ? 0.6 : 0, morto ? -0.5 : -0.1});
        for (int l = 0; l < 2; ++l) {
            const double seg = l == 0 ? 1 : -1;
            i.mano[S(l)] = loc(morto ? V3{0.35 + 0.5 * sorte * (l == 0), seg * 0.55, 0.05} : V3{0.62, seg * 0.22, 0.06}), i.gomito[S(l)] = {0.0, seg, 0.6};
            i.piede[S(l)] = loc({-0.74, seg * (0.13 + 0.12 * sorte), 0.07}), i.punta[S(l)] = 1.35, i.ginocchio[S(l)] = {0.2, seg, -0.5}, i.apertura[S(l)] = seg * 0.5;
        }
        i.arma_p = loc({0.25, -0.34, 0.07}), i.arma_dir = z.ruota({1, 0.05, 0.02}), i.arma_su = z.ruota({0, 0, 1});
        if (morto) u.corpo.vivo = false;
    } else {
        const bool corsa = c.sparsi;
        const double giro = corsa ? 2.3 : 1.42, aria = corsa ? 0.62 : 0.42, lungo = giro * (1 - aria) / 2, passo = c.fase / giro + (corsa ? sorte : 0.05 * sorte + 0.02 * (n / 4));
        for (int l = 0; l < 2; ++l) {
            const double seg = l == 0 ? 1 : -1, f = passo + 0.5 * l - std::floor(passo + 0.5 * l), v = f / aria;
            const Rullata q = cammina ? rulla(f, aria, corsa) : Rullata{};
            const double x = !cammina ? 0.03 * seg : q.vola ? misto(-lungo, lungo, liscio(0, 1, v)) : misto(lungo, -lungo, (f - aria) / (1 - aria));
            i.piede[S(l)] = loc({x + q.dx - (cammina ? 0.03 : 0.0), seg * 0.085, q.z}), i.punta[S(l)] = q.punta;
            const double o = cammina ? std::sin(pi2 * (passo + 0.5 * (1 - l)) + 2.6) : 0;
            i.mano[S(l)] = {0.05 + 0.17 * o, seg * 0.25, -0.06}, i.gomito[S(l)] = {-1, seg * 0.35, -0.35};
        }
        i.bacino = u.pos + V3{0, 0, (u.mis.coscia + u.mis.gamba + u.mis.caviglia + 0.02) * k - (corsa ? 0.09 : 0.035) + (cammina ? (corsa ? 0.040 : 0.004) * std::cos(2 * pi2 * (passo - aria / 2)) : 0)};
        if (cammina && !corsa) i.bacino.z = regge(u.mis, i.bacino.z - 0.02 * k, i.bacino, i.piede) + 0.02 * k;
        i.inclina = corsa ? 0.28 : 0.12, i.torsione = cammina ? 0.10 * std::cos(pi2 * passo - 0.6) : 0;
        for (V3& m : i.mano) m = i.bacino + z.ruota(m * k);
        if (corsa) {
            i.arma_p = i.bacino + z.ruota(V3{0.10, -0.22, 0.08} * k), i.arma_dir = unita(z.ruota({0.72, 0.42, 0.42})), i.arma_su = z.ruota({0.4, -0.6, 0.6}), i.arma_su = unita(i.arma_su - i.arma_dir * punto(i.arma_su, i.arma_dir));
            i.mano[1] = i.arma_p + i.arma_dir * 0.40 - i.arma_su * 0.055, i.mano[0] = i.arma_p + i.arma_dir * 0.80 - i.arma_su * 0.045, i.gomito[1] = {-0.3, -0.8, -0.7}, i.gomito[0] = {0.1, 0.25, -1};
        } else {
            i.arma_p = i.bacino + z.ruota(V3{-0.17, -0.20, -0.18} * k), i.arma_dir = unita(z.ruota({-0.16, -0.05, 1})), i.arma_su = z.ruota({-1, 0, -0.16});
            i.mano[1] = i.bacino + z.ruota(V3{0.10, -0.20, 0.36} * k), i.gomito[1] = {-0.5, -0.8, -1};
        }
    }
    u.posa = componi(i, u.mis);
    return u;
}
static void omini(Pittore& p, const Cosa& c, double alto) {
    const Occhio& o = p.occhio();
    Tela& t = p.tela();
    const bool loro = c.seme >> 20 & 1;
    auto punto_ = [&](V3 m, int& x, int& y, double& d) {
        const V3 l = o.q.inversa(m - o.pos);
        if (l.x < 1) return false;
        d = l.x, x = static_cast<int>(std::floor(o.cx - o.f * l.y / d)), y = static_cast<int>(std::floor(o.cy - o.f * l.z / d));
        return x > 0 && y > 0 && x < t.larghezza() - 1 && y < t.altezza() - 1;
    };
    auto metti = [&](int x, int y, double d, std::uint8_t col) {
        if (x > 0 && y > 0 && x < t.larghezza() - 1 && y < t.altezza() - 1 && static_cast<double>(p.prof(x, y)) > d - 3 - 0.01 * d) t.pixel(x, y, p.foschia(col, std::clamp(static_cast<int>(15.0 * (1 - std::exp(-d / 26000.0))), 0, 15)));
    };
    const V3 sguardo = unita(V3{c.pos.x - o.pos.x, c.pos.y - o.pos.y, 0});      // controluce si vede il lato in ombra, come nelle figure vicine
    const double contro = p.diretta > 0.3 ? std::clamp(punto(sguardo, V3{p.sole().x, p.sole().y, 0}), 0.0, 1.0) : 0;
    for (int i = 0; i < c.quanti(); ++i) {
        if (alto < 0.9 && (i * 7 + static_cast<int>(c.seme % 5)) % 10 >= alto * 11) continue;      // più lontani di un punto: se ne vede una parte
        const Rampa& panno = loro && i % 3 == 0 ? rampa::GRIGIOAZZURRO : rampa::GRIGIOVERDE;      // fra gli austro-ungarici l'azzurro vecchio e il verde nuovo si mescolano
        const V3 m = c.mondo(c.fante(i));
        if (c.via >> i & 1) continue;
        const bool giu = c.steso(i);
        int x = 0, y = 0, x1 = 0, y1 = 0;
        double d = 0, d1 = 0;
        const V3 cima = giu ? m + V3{std::cos(c.prua), std::sin(c.prua), 0} * 0.85 + V3{0, 0, 0.2} : m + V3{0, 0, 1.75}, base = giu ? m - V3{std::cos(c.prua), std::sin(c.prua), 0} * 0.85 + V3{0, 0, 0.15} : m;
        if (!punto_(base, x, y, d) || !punto_(cima, x1, y1, d1)) continue;
        if (p.diretta > 0.3) {                         // l'ombra: distesa dalla parte opposta al sole
            int xs = 0, ys = 0;
            double ds = 0;
            const V3 om = m - V3{p.sole().x, p.sole().y, 0} * (std::min(4.0, (giu ? 0.3 : 1.75) / std::max(0.2, p.sole().z)));
            if (punto_(om, xs, ys, ds)) {
                const int n = std::max({1, std::abs(xs - x), std::abs(ys - y)});
                for (int k = 1; k <= std::min(n, 14); ++k) {
                    const int u = x + (xs - x) * k / n, v = y + (ys - y) * k / n;
                    if (u > 0 && v > 0 && u < t.larghezza() - 1 && v < t.altezza() - 1 && static_cast<double>(p.prof(u, v)) > ds - 3 - 0.01 * ds) t.pixel(u, v, p.scuro(t.riga(v)[u], 1));
                }
            }
        }
        const int n = std::max({1, std::abs(x1 - x), std::abs(y1 - y)}), largo = alto > 7 ? 3 : alto > 3.6 ? 2 : 1;
        const int passo = static_cast<int>(std::floor(c.fase * 4 / 3 + i * 0.5)) & 1;
        for (int k = 0; k <= n; ++k) {
            const double h = static_cast<double>(k) / n;
            const int u = x + (x1 - x) * k / n, v = y + (y1 - y) * k / n;
            const bool testa = h > 0.84 && n > 3, gambe = h < 0.45;
            for (int w = 0; w < largo; ++w) {
                if (!giu && gambe && largo > 1 && w == (passo && largo == 2 ? 1 : largo == 3 ? 1 : 0)) continue;      // fra le gambe si vede la terra
                if (testa && w == largo - 1 && largo > 2) continue;
                const int luce = (p.sole().x * -o.q.ruota({0, 1, 0}).x + p.sole().y * -o.q.ruota({0, 1, 0}).y > 0) == (w > 0) ? 1 : 0;
                const int g = static_cast<int>(panno.gradini * (testa ? 0.45 : gambe ? 0.34 : 0.50) * (1 - 0.45 * contro)) + (largo > 1 ? luce : 0) - (i % 3 == 1) - (p.diretta > 0.3 ? 0 : 1);
                metti(giu ? u : u + w, giu ? v + w % 2 : v, d, testa && loro ? rampa::LEGNO.in(rampa::LEGNO.gradini * 42 / 100) : panno.in(std::clamp(testa ? g + panno.gradini / 5 : g, 1, panno.gradini - 1)));
            }
        }
        if (c.sella != Sella::piedi && !(c.sella == Sella::mitraglia && i)) {      // la macchina: due ruote e la linea del telaio, lunga quanto la si vede
            const V3 q_ = c.mondo(c.in_strada(i)), av{std::cos(c.prua), std::sin(c.prua), 0};
            int xa = 0, ya = 0, xb = 0, yb = 0;
            double da_ = 0, db = 0;
            if (punto_(q_ - av * 0.55 + V3{0, 0, giu ? 0.1 : 0.32}, xa, ya, da_) && punto_(q_ + av * 0.55 + V3{0, 0, giu ? 0.1 : 0.32}, xb, yb, db)) {
                const int nn = std::max(std::abs(xb - xa), std::abs(yb - ya));
                for (int k = 0; k <= nn; ++k) metti(nn ? xa + (xb - xa) * k / nn : xa, nn ? ya + (yb - ya) * k / nn : ya, da_ - 0.3, rampa::NERO.in(2 + (k > 0 && k < nn)));
                if (nn > 5) for (int e : {-1, 1}) metti(xa, ya + e, da_ - 0.3, rampa::NERO.in(3)), metti(xb, yb + e, db - 0.3, rampa::NERO.in(3));
            }
        }
        if (n > 5 && !giu) metti(x1 + largo / 2, y1 + 1, d - 0.5, rampa::PELLE.in(rampa::PELLE.gradini / 2));
    }
}
void disegna_retrovie(Pittore& p, const std::vector<Retrovia>& r, double tempo, Arredi& a, const std::vector<Cosa>* lasciate) {
    const Occhio& o = p.occhio();
    a.pronte.resize(r.size()), a.loro.clear(), a.soldati.clear();
    std::vector<std::function<void()>> lavori;      // uomini da cucire: tanti e indipendenti
    std::vector<const Figura*> da_stendere;
    Tela& t = p.tela();
    for (std::size_t b = 0; b < r.size(); ++b) {
        const Retrovia& q = r[b];
        const double lontano = norma(q.p - o.pos);
        const V3 c0 = o.q.inversa(q.p - o.pos);
        if (!q.montata || lontano > std::min(9000.0, p.visibile) || c0.x < -q.raggio || std::abs(c0.y) - 1.5 * q.raggio > std::max(1.0, c0.x) * 1.4 * largo_di(o, t) + q.raggio) { a.pronte[b].clear(); continue; }
        a.pronte[b].resize(q.cose.size());
        for (std::size_t i = 0; i < q.cose.size(); ++i) {
            const Cosa& c = q.cose[i];
            const V3 m = c.pos + V3{0, 0, c.semi.z}, l = o.q.inversa(m - o.pos);
            const double rg = c.raggio();
            if (l.x < 0.3 && l.x < rg * -1.0) continue;
            const double d = std::max(0.3, l.x), px = rg * o.f / std::max(0.3, norma(l));
            if (const double alto = 1.75 * o.f / std::max(0.3, norma(l)); c.tipo == Arredo::plotone && alto < 13) {      // da lontano: ognuno la sua macchiolina, ritta o stesa, e la sua ombra
                if (l.x > 1 && alto > 0.30) omini(p, c, alto);
                a.pronte[b][i].f.reset();
                continue;
            } else if (c.tipo == Arredo::plotone && alto > (a.soldati.size() < 40 ? 40 : 110)) {
                if (c.sella != Sella::piedi) {      // le macchine a parte, con i loro raggi
                    auto& g = a.pronte[b][i];
                    g.f = std::make_unique<Figura>(c.pos), g.f->raggio = c.raggio() + 0.9, g.fine = 2;
                    lavori.push_back([f = g.f.get(), &c, tempo] { metti_cosa(*f, c, 2, {}, tempo); }), da_stendere.push_back(g.f.get());
                }
                for (int n = 0; n < c.quanti(); ++n) {
                    if (c.via >> n & 1) continue;
                    const V3 q_ = c.mondo(c.fante(n)), v_ = o.q.inversa(q_ - o.pos);
                    if (v_.x < 0.2 || std::abs(v_.y) - 1.2 > v_.x * 1.2 * largo_di(o, t)) continue;
                    a.soldati.push_back(std::make_unique<Uomo>(fante_da_vicino(c, n)));
                    a.loro.push_back(std::make_unique<Figura>(a.soldati.back()->centro())), a.loro.back()->raggio = 1.5;
                    lavori.push_back([f = a.loro.back().get(), u = a.soldati.back().get(), dt_ = dettaglio(1.75 * o.f / std::max(0.5, norma(v_)))] { metti_uomo(*f, *u, dt_); }), da_stendere.push_back(a.loro.back().get());
                }
                if (c.sella == Sella::piedi) a.pronte[b][i].f.reset();
                continue;
            }
            const double X = o.cx - o.f * l.y / d, Y = o.cy - o.f * l.z / d;
            if (l.x > rg && (X < -1.8 * px || X > t.larghezza() + 1.8 * px || Y < -1.8 * px || Y > t.altezza() + 1.8 * px)) continue;
            if (px < 1.7) {            // un puntino, con la sua ombra accanto
                if (px < 0.22 || l.x < 1) continue;
                const int x = static_cast<int>(std::floor(X)), y = static_cast<int>(std::floor(Y));
                if (x < 1 || y < 1 || x >= t.larghezza() - 1 || y >= t.altezza() - 1 || static_cast<double>(p.prof(x, y)) < d - 6 - 0.02 * d) continue;
                const double copre = std::min(1.0, 1.9 * px * px), sorte = (c.seme % 97) / 97.0;
                const bool chiara = c.tipo == Arredo::conica || c.tipo == Arredo::corsia || c.tipo == Arredo::autolettiga, bruna = c.tipo == Arredo::vagone || c.tipo == Arredo::villa || c.tipo == Arredo::barchessa || c.tipo == Arredo::baracca, nera = c.tipo == Arredo::locomotiva || c.bruciato > 0.6;
                const int neb = std::clamp(static_cast<int>(15.0 * (1 - std::exp(-d / 26000.0))), 0, 15);
                if (sorte > copre) continue;
                const std::uint8_t col = nera ? rampa::NERO.in(3) : chiara ? rampa::CAMPO.in(rampa::CAMPO.gradini * 7 / 8) : bruna ? rampa::LEGNO.in(rampa::LEGNO.gradini / 4) : c.tipo == Arredo::rete ? rampa::PRATO.in(rampa::PRATO.gradini / 3) : c.tipo == Arredo::piazzola || c.tipo == Arredo::fossa || c.tipo == Arredo::ricovero ? rampa::CAMPO.in(rampa::CAMPO.gradini * 5 / 8) : rampa::GRIGIOVERDE.in(rampa::GRIGIOVERDE.gradini * 2 / 5);
                t.pixel(x, y, p.foschia(col, neb));
                if (px > 1.0) t.pixel(x + 1, y, p.foschia(p.scuro(col, 1), neb));
                if (p.diretta > 0.3 && px > 0.6) {
                    const V3 om = o.q.inversa(m - V3{p.sole().x, p.sole().y, 0} * (2.4 * c.semi.z / std::max(0.25, p.sole().z)) - V3{0, 0, c.semi.z} - o.pos);
                    const int u = static_cast<int>(std::floor(o.cx - o.f * om.y / std::max(1.0, om.x))), v = static_cast<int>(std::floor(o.cy - o.f * om.z / std::max(1.0, om.x)));
                    const int w = u == x && v == y ? x + (p.sole().x * 0 + (X - x) > 0.5 ? 1 : -1) : u;
                    if (w > 0 && v > 0 && w < t.larghezza() && v < t.altezza()) t.pixel(w, v, p.scuro(t.riga(v)[w], 1));
                }
                continue;
            }
            auto& g = a.pronte[b][i];
            const int fine = px > 30 && c.tipo != Arredo::plotone ? 1 : 0;
            int bestie = 0;                       // qualcuna ferita: la figura cambia con lei
            for (const auto& f : c.ferite) bestie += f.stato + (fine && f.vivo && f.giu ? static_cast<int>(f.eta * 12) : fine && f.emorragia > 0 ? static_cast<int>(f.eta / 4) : 0);
            if (!g.f || g.fine != fine || g.bestie != bestie || std::abs(g.rotta - c.rotta - c.bruciato * 0.3) > 0.02 || g.f->chi[0].cosa != &c || std::abs(g.prua - c.prua) > 0.004 || (c.tipo == Arredo::plotone && (std::abs(g.fase - c.fase) > 0.09 || g.scarto != c.scarto)) || (fine && c.bestie() && (std::abs(g.fase - c.fase) > (c.tipo == Arredo::filare ? 1e9 : 0.05) || g.paura != (c.paura > 0))) || (fine && c.tipo == Arredo::piazzola && (g.paura != (c.paura > 0) || std::abs(g.fase - c.rinculo) > 0.02))) {
                g.f = std::make_unique<Figura>(c.pos), g.f->raggio = c.raggio() + 0.9, g.bestie = bestie, g.fine = fine, g.rotta = c.rotta + c.bruciato * 0.3, g.prua = c.prua, g.fase = c.tipo == Arredo::piazzola ? c.rinculo : c.fase, g.paura = c.paura > 0, g.scarto = c.scarto;
                if (c.tipo == Arredo::plotone) lavori.push_back([f = g.f.get(), &c, fine, tempo] { metti_cosa(*f, c, fine, {}, tempo); });
                else metti_cosa(*g.f, c, fine, {}, tempo);
            }
            g.f->origine = c.pos;                    // chi è in marcia si porta dietro la sua figura
            da_stendere.push_back(g.f.get());
        }
    }
    std::vector<std::unique_ptr<Figura>> a_terra;
    if (lasciate)
        for (const Cosa& c : *lasciate) {
            const V3 l = o.q.inversa(c.pos - o.pos);
            const double px = o.f / std::max(0.3, norma(l));
            if (l.x < -1.5 || px < 3 || std::abs(l.y) - 2 > std::max(1.0, l.x) * 1.2 * largo_di(o, t)) continue;
            a_terra.push_back(std::make_unique<Figura>(c.pos)), a_terra.back()->raggio = c.raggio() + 0.9;
            metti_cosa(*a_terra.back(), c, px > 40 ? 1 : 0, {}, tempo), da_stendere.push_back(a_terra.back().get());
        }
    if (!lavori.empty()) Squadra::comune().fai(static_cast<int>(lavori.size()), [&](int k) { lavori[S(k)](); });
    for (const Figura* f : da_stendere) p.figura(*f, 0, tempo);
    // le corde delle tende, quando si passa bassi
    for (const auto& q : r)
        if (q.montata && q.tipo == Retro::accampamento && norma(q.p - o.pos) < 420)
            for (const auto& c : q.cose)
                if (c.tipo == Arredo::conica && c.rotta < 0.2 && norma(c.pos - o.pos) < 60)
                    for (int i = 0; i < 16; ++i) { const double g = 2 * PI * (i + 0.5) / 16; p.filo(c.mondo({c.semi.x * std::cos(g), c.semi.x * std::sin(g), 0.42}), c.mondo({(c.semi.x + 0.75) * std::cos(g), (c.semi.x + 0.75) * std::sin(g), 0.12}), true, rampa::CUOIO.in(7)); }
}

void disegna_avieri(Pittore& p, const Avieri& a, const Scena& z) {   // i tacchi e le loro corde
    if (a.fase == Avieri::Fase::nessuno || a.in_acqua) return;
    Figura f((a.cunei[0].pos + a.cunei[1].pos) * 0.5);
    f.raggio = norma(a.cunei[0].pos - a.cunei[1].pos) * 0.5 + 0.4;
    if (norma(f.origine - p.occhio().pos) > 160) return;
    for (const auto& c : a.cunei) metti_cosa(f, c, 1, {}, 0);
    p.figura(f, 0);
    for (int l = 0; l < 2; ++l) {
        const int u = a.chi[S(l + 1)];
        if (u < 0 || a.fase > Avieri::Fase::via_tacchi || norma(z.uomini[S(u)].pos - a.cunei[S(l)].pos) > 4) continue;
        const V3 m = z.uomini[S(u)].posa.s[POLSO_D], c = a.cunei[S(l)].mondo({0.05, 0, 0.12}), mezzo = (m + c) * 0.5 - V3{0, 0, 0.16};
        p.filo(c, {mezzo.x, mezzo.y, std::max(0.03, mezzo.z)}, true, rampa::CUOIO.in(6)), p.filo({mezzo.x, mezzo.y, std::max(0.03, mezzo.z)}, m, true, rampa::CUOIO.in(6));
    }
}

void prepara_campi(Pittore& p, const Scena& z) { prepara_campi(p, z.basi), prepara_teli(p, z.teli); }
void prepara_teli(Pittore& p, const std::vector<Scena::Telo>& teli) {
    for (const auto& t : teli) p.chiazze.push_back({Chiazza::Tipo::telo, t.a, t.b, t.mezzo});
}
void prepara_campi(Pittore& p, const std::vector<Base>& basi) {   // le T di teli, girate col vento: le mette chi disegna il terreno
    for (const auto& b : basi) {
        if (std::hypot(b.campo->x - p.occhio().pos.x, b.campo->y - p.occhio().pos.y) > 5000) continue;
        const V3 t = b.campo->acqua ? b.mondo(140, 130) : b.t();      // sull'acqua i teli non ci stanno: la T si stende sull'isola [S]
        const V3 av{std::cos(b.prua()), std::sin(b.prua()), 0}, si{-av.y, av.x, 0};
        p.chiazze.push_back({Chiazza::Tipo::telo, t - av * 5.0, t + av * 4.0, 0.95});            // l'asta, nel verso dell'atterraggio
        p.chiazze.push_back({Chiazza::Tipo::telo, t + av * 5.0 - si * 4.5, t + av * 5.0 + si * 4.5, 0.95});   // e la traversa in fondo
    }
}

}  // namespace kots
