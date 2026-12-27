// Il posto di pilotaggio del Sopwith Camel. Che cosa c'era lo dice Flight del 12 settembre 1918: manometro con la valvola di sicurezza, orologio, altimetro, bussola, due interruttori,
// contagiri, pulsometro, le leve dei serbatoi a sinistra, la pompa dell'aria a destra. Contagiri in alto a sinistra, anemometro in alto a destra, bussola in mezzo e pulsometro in basso
// a sinistra vengono dagli esemplari restaurati. Le distanze esatte sono una stima [S; dossier 22].
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 338;
double fondo_tavola(int x) {
    const double d = std::abs(x - CX);
    return 562 - 20 * liscio(240, 336, d) - (d < 92 ? 34 * std::sqrt(1 - d * d / 8464.0) : 0.0);
}
}  // namespace

void Cabina::dipingi_camel() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 17;
    for (int y = 380; y < 580; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double q = y - bordo(x) - rotolo, sotto = fondo_tavola(x);
            if (q < 0) continue;
            if (y > sotto) {
                if (y < sotto + 16 && ret(x, y) > (y - sotto) / 16) metti(x, y, NERO.in(0));
                continue;
            }
            // compensato di betulla a coppale: chiaro, con la fiamma larga e le giunte
            const double v = trama(x * 0.006, y * 0.03, 701, 3), fibra = trama(x * 0.03, y * 0.7, 702, 2) - 0.5;
            double l = 0.40 + 0.09 * std::sin((y * 0.7 + 60 * v) * 0.42) + 0.10 * fibra;
            l -= 0.26 * std::exp(-q / 10.0) + 0.09 * (y - 420) / 130.0;
            l += 0.10 * std::exp(-std::pow((x + 0.6 * y - 640) / 52.0, 2)) + 0.07 * std::exp(-std::pow((x + 0.6 * y - 1010) / 70.0, 2));
            if (y > sotto - 2) l += 0.20;
            else if (y > sotto - 5) l -= 0.08;
            if (MEZZA - std::abs(x - CX) < 4) l -= 0.16;
            metti(x, y, tono(COMPENSATO, std::clamp(l, 0.04, 0.90), x, y));
        }
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    auto anello = [&](int cx, int cy, int r) {       // ogni strumento sta su un anello di legno tornito, tenuto da tre viti
        for (int j = -r - 5; j <= r + 5; ++j)
            for (int i = -r - 5; i <= r + 5; ++i) {
                const double d = std::hypot(i, j);
                if (d > r + 4.5) { if (const double o = std::hypot(i - 2, j - 3); o < r + 6 && ret(cx + i, cy + j) > 0.45) metti(cx + i, cy + j, COMPENSATO.in(1)); continue; }
                metti(cx + i, cy + j, tono(LEGNO, std::clamp(0.44 - 0.26 * (i + j) / (1.4 * r) + 0.10 * (trama((cx + i) * 0.05, (cy + j) * 0.5, 703, 2) - 0.5), 0.05, 0.9), cx + i, cy + j));
            }
    };
    anello(344, 474, 45), anello(616, 474, 45), anello(708, 480, 34), anello(262, 474, 24), anello(780, 486, 21), anello(206, 470, 20);
    for (int x : {156, 306, 404, 556, 662, 746, 804}) vite(x, static_cast<int>(bordo(x) + rotolo) + 9, OCRA);
    auto lastra = [&](int x0, int y0, int x1, int y1, Rampa r, double l) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const int e = std::min({x - x0, x1 - x, y - y0, y1 - y});
                metti(x, y, tono(r, std::clamp(l + 0.08 * (trama(x * 0.035, y * 0.31, 704, 3) - 0.5) + (e == 0 ? (x == x0 || y == y0 ? 0.20 : -0.20) : 0.0), 0.02, 0.98), x, y));
            }
    };
    auto scritta = [&](int x, int y, const char* q, std::uint8_t c, bool grande) {
        static Tela prova;
        const int w = grande ? targhetta_.misura(q) : static_cast<int>(std::strlen(q)) * 4;
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        if (grande) targhetta_.disegna(prova, 1, 1, q, c);
        else piccole(prova, 1, 1, q, c, -1);
        for (int j = 0; j < 14; ++j)
            for (int i = 0; i < w + 4; ++i)
                if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(x - w / 2 + i - 1, y + j - 1, k);
    };
    // la bussola sta in una culla, davanti a tutto; sotto, la piastra degli interruttori e la targa di chi l'ha costruito
    lastra(438, 412, 522, 418, METALLO, 0.40), vite(445, 415, METALLO), vite(515, 415, METALLO);
    lastra(282, 526, 352, 552, NERO, 0.30), vite(287, 539, OCRA), vite(347, 539, OCRA);
    lastra(626, 530, 738, 550, OCRA, 0.60), scritta(682, 533, "SOPWITH  F.1", NERO.in(0), true);
    // sul fianco sinistro, il settore della benzina: aria sopra, manettino sotto
    lastra(90, 556, 150, 566, OCRA, 0.52);
}

void Cabina::quadro_camel(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = BIANCO.in(6)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const GIRI[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const MIGLIA[]{"40", "60", "80", "100", "120", "140", "160"};
    static const char* const PIEDI[]{"0", "4", "8", "12", "16", "20"};
    static const char* const LIBBRE[]{"0", "2", "4"};
    static const char* const GALLONI[]{"0", "", "15", "", "30"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size()), rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0;
    Q(0, 206, 470, 18, {false, -120, 120, 4, 2, GALLONI, nullptr, METALLO}, livello, 0.012), targhetta(206, 494, "PETROL");
    Q(4, 262, 474, 22, {false, -120, 120, 2, 4, LIBBRE, nullptr, OCRA}, aria / 0.276, 0.01), targhetta(262, 503, "AIR LBS");
    Q(1, 344, 474, 42, {true, -145, 145, 6, 4, GIRI, "R.P.M.", METALLO}, (giri - 400) / 1200, scossa);
    // l'anemometro legge la pressione: in alto segna meno di quello che si fa davvero
    const double miglia = v.velocita * 3.6 / 1.609 * std::sqrt(isa(v.pos.z).rho / 1.225);
    Q(6, 616, 474, 42, {true, -150, 150, 6, 4, MIGLIA, "M.P.H.", METALLO}, (miglia - 40) / 120, 0.004);
    Q(2, 708, 480, 31, {true, 0, 300, 5, 4, PIEDI, "FEET", METALLO}, std::clamp(v.pos.z / 0.3048 / 20000, 0.0, 1.0)), targhetta(708, 519, "THOUSANDS");
    {
        const double ora = 9.4 + v.tempo / 3600, cx = 780 + dx, cy = 486 + dy;
        Q(3, 780, 486, 19, {true, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) {
            const double g = std::fmod(ora, 1.0) * 2 * PI;
            segmento(t, cx, cy, cx + std::sin(g) * 14, cy - std::cos(g) * 14, 0.8, 0.5, TELA.in(9));
        }
    }
    bussola(t, v, CX + dx, 438 + dy, 25);
    {   // la livella trasversale: un tubo ad arco sotto la bussola
        const double pende = std::clamp(v.beta * 1.6 + 0.02 * std::sin(v.tempo * 7.3) * std::min(1.0, m.giri / 60), -0.27, 0.27);
        for (int y = 462; y < 492; ++y)
            for (int x = 424; x <= 536; ++x) {
                const double d = std::hypot(x - 480, y - 640) - 164, a = std::atan2(x - 480.0, 640.0 - y);
                const int X = x + dx, Y = y + dy;
                if (std::abs(d) > 7 || std::abs(a) > 0.31 || X < 0 || Y < 0 || X >= W || Y >= H) continue;
                const bool vetro = std::abs(d) <= 4.6 && std::abs(a) <= 0.29;
                std::uint8_t c = !vetro ? tono(METALLO, 0.42 - 0.05 * d, X, Y) : tono(OCRA, 0.72 - 0.05 * d, X, Y);
                if (vetro && std::hypot((a - pende) * 164 / 9.0, d / 4.0) < 1) c = d < -1 ? NUBE.in(11) : NUBE.in(8);
                if (vetro && std::abs(std::abs(a) - 0.070) < 0.004) c = NERO.in(1);
                t.pixel(X, Y, c);
            }
    }
    {   // il pulsometro: una campanella di vetro dove il ricino batte a ogni colpo di pompa. Se si ferma, il motore ha pochi minuti
        const double x = 206.0 + dx, y = 528.0 + dy, viva = std::clamp(m.olio_p / 2.0, 0.0, 1.0) * std::min(1.0, m.giri / 60), batte = 0.5 + 0.5 * std::sin(v.tempo * 2 * PI * std::clamp(giri / 60 / 9, 0.2, 2.6));
        f.push_back({x, y + 15, 9, x, y + 15, 9, 0, OCRA, -0.08, 0.7}), f.push_back({x - 5, y + 24, 2.6, x - 5, y + 40, 2.6, -2, OCRA, -0.12, 0.6}), f.push_back({x + 5, y + 24, 2.6, x + 5, y + 40, 2.6, -2, OCRA, -0.12, 0.6});
        if (!v.quadro_rotto[5]) {
            const double pelo = 9 - 17 * viva * (0.35 + 0.65 * batte);
            for (int j = -14; j <= 10; ++j)
                for (int i = -8; i <= 8; ++i) {
                    const int X = static_cast<int>(x) + i, Y = static_cast<int>(y) + j;
                    const double e = j < -5 ? std::hypot(i / 8.0, (j + 5) / 9.0) : std::abs(i) / 8.0;
                    if (e > 1.02 || X < 0 || Y < 0 || X >= W || Y >= H) continue;
                    std::uint8_t c = e > 0.86 ? tono(NUBE, 0.35 - 0.03 * i, X, Y) : j > pelo ? tono(OCRA, 0.56 - 0.03 * i, X, Y) : tono(NUBE, 0.52 - 0.02 * i, X, Y);
                    if (i == -4 && j < 5) c = NUBE.in(11);
                    t.pixel(X, Y, c);
                }
        } else f.push_back({x - 7, y + 4, 1.2, x + 4, y - 3, 0.8, 2, NUBE, 0.1, 0.9});
        targhetta(227, 526, "OIL");
    }
    // due interruttori a levetta, uno per magnete: su, contatto
    for (int k = 0; k < 2; ++k) {
        const double x = 304.0 + 26 * k + dx, y = 539.0 + dy, su = v.comandi.contatto && m.magneti[S(k)] ? -1 : 1;
        f.push_back({x, y, 6.5, x, y, 6.5, 0, OCRA, -0.02, 0.8}), f.push_back({x, y, 2.6, x, y + 9 * su, 2.2, 8, METALLO, 0.08, 0.9}), f.push_back({x, y + 10 * su, 3.4, x, y + 10 * su, 3.4, 10, METALLO, 0.06, 0.9});
    }
    targhetta(317, 521, "SWITCHES");
    auto chiave = [&](int x, int y, double g, const char* su, const char* sinistra, const char* destra) {      // un rubinetto d'ottone a farfalla
        const double X = x + dx, Y = y + dy;
        f.push_back({X, Y, 10, X, Y, 10, 0, OCRA, -0.10, 0.7}), f.push_back({X, Y, 4, X, Y, 4, 6, OCRA, 0.05, 0.8}), f.push_back({X - 7 * std::sin(g), Y + 7 * std::cos(g), 3.0, X + 19 * std::sin(g), Y - 19 * std::cos(g), 3.0, 7, OCRA, 0.08, 0.8});
        targhetta(x, y - 33, su, BIANCO.in(6)), targhetta(x - 24, y + 14, sinistra, BIANCO.in(6)), targhetta(x + 24, y + 14, destra, BIANCO.in(6));
    };
    chiave(216, 640, !v.comandi.benzina ? 0.0 : rub == 0 ? -1.0 : 1.0, "PETROL", "MAIN", "GRAV"), chiave(290, 640, v.comandi.pompa ? 1.0 : -1.0, "PRESSURE", "ENG", "HAND");
    if (v.scheda().bombe.quante) levette(f, v, 700 + dx, 640 + dy, 16), targhetta(700, 664, "BOMBS", BIANCO.in(6));
    const double corsa = v.comandi.pompa ? 13 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0, px = 780.0 + dx, py = 650.0 + dy;       // la pompa a mano, a destra [Flight]
    f.push_back({px, py + 22, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
    f.push_back({109.0 + dx, 532.0 + dy, 22, 109.0 + dx, 532.0 + dy, 22, -18, METALLO, -0.20, 0.5}), targhetta(120, 559, "FINE   AIR");
    (void)luce;
}

// Il cannocchiale Aldis, da dietro: un tubo nero con dentro un cerchio inciso. Non ingrandisce: è un mirino, e non si appanna perché è pieno di gas inerte
void Cabina::aldis(Pittore& p, int cx, int cy, double r) const {
    Tela& t = p.tela();
    for (int j = -52; j <= 52; ++j)
        for (int i = -52; i <= 52; ++i) {
            const int x = cx + i, y = cy + j;
            const double d = std::hypot(i, j);
            if (d > r + 9 || x < 0 || y < 0 || x >= W || y >= H) continue;
            if (d > r) t.pixel(x, y, d > r + 7.5 || d < r + 1.2 ? NERO.in(0) : tono(METALLO, 0.17 - 0.0042 * (i + j), x, y));
            else if (std::abs(d - r * 0.33) < 0.55) t.pixel(x, y, NERO.in(1));
            else if (d > r - 5 && i + j < -r * 0.9 && ret(x, y) > 0.6) t.pixel(x, y, NUBE.in(9));      // il riflesso sull'orlo della lente
        }
    t.pixel(cx, cy, NERO.in(0));
    for (int s : {-1, 1})
        for (int j = 0; j <= 132; ++j) {
            const double q = j / 132.0, xm = cx + s * misto(22.0, 78.0, q), y = cy + r + 4 + q * (132 - r);
            for (int i = -3; i <= 3; ++i) {
                const int x = static_cast<int>(xm) + i, Y = static_cast<int>(y);
                if (x < 0 || Y < 0 || x >= W || Y >= H || std::abs(x - xm) > 2.6 || p.prof(x, Y) < 0.62f) continue;      // le maniglie delle armi stanno davanti
                t.pixel(x, Y, tono(METALLO, 0.26 - 0.05 * i, x, Y));
            }
        }      // il treppiede, giù alle due armi
}

}  // namespace kots
