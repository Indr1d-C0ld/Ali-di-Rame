// Il posto di pilotaggio dell'R.E.8, dalla fotografia di una macchina donata al Belgio: tavola nera sotto un orlo imbottito; anemometro e contagiri a sinistra, la bussola in una grande culla in mezzo,
// il blocco d'ottone che distribuisce la benzina coi suoi rubinetti, la cassetta delle luci a otto levette, l'orologio in alto a destra; sotto, una traversa di frassino e l'inclinometro Elliott. Dossier 41.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 340;
constexpr int TRAV0 = 538, TRAV1 = 556;                                                     // la traversa di legno
}  // namespace

void Cabina::dipingi_re8() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    for (int y = static_cast<int>(cima_); y < 640; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), su = bordo(x) + 13, q = y - su;
            if (q < 0) continue;
            if (y > 632 || (y > TRAV1 && MEZZA - d < 0.35 * (y - TRAV1))) { if (y < 640 && ret(x, y) > 0.5) metti(x, y, NERO.in(0)); continue; }
            if (y >= TRAV0 && y <= TRAV1) {            // frassino, coi bulloni ai capi
                const double k = (y - TRAV0) / static_cast<double>(TRAV1 - TRAV0), fibra = trama(x * 0.012, y * 0.55, 994, 3) - 0.5;
                metti(x, y, tono(LEGNO, std::clamp(0.60 - 0.34 * k + 0.26 * fibra + (y == TRAV0 ? 0.20 : 0.0), 0.05, 0.95), x, y));
                continue;
            }
            // compensato verniciato di nero: lustro in alto, consumato lungo gli orli
            double l = 0.27 + 0.12 * (trama(x * 0.02, y * 0.10, 992, 3) - 0.5) - 0.12 * std::exp(-q / 9.0) + 0.06 * std::exp(-std::pow((x - 0.5 * y - 150) / 60.0, 2));
            if (y > TRAV1) l = 0.15 + 0.06 * (trama(x * 0.03, y * 0.2, 993, 2) - 0.5) - 0.0008 * (y - TRAV1) + (y - TRAV1 < 6 ? -0.06 : 0.0);
            if (q < 2) l += 0.16;
            metti(x, y, tono(NERO, std::clamp(l, 0.02, 0.6), x, y));
        }
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    auto lastra = [&](int x0, int y0, int x1, int y1, Rampa r, double l) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const int e = std::min({x - x0, x1 - x, y - y0, y1 - y});
                metti(x, y, tono(r, std::clamp(l + 0.08 * (trama(x * 0.035, y * 0.31, 995, 3) - 0.5) + (e == 0 ? (x == x0 || y == y0 ? 0.20 : -0.20) : 0.0), 0.02, 0.98), x, y));
            }
    };
    auto flangia = [&](int cx, int cy, int r, Rampa ram, double chiaro) {      // la piastra tonda dietro lo strumento, con le sue viti
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i) {
                const double d = std::hypot(i, j);
                if (d <= r) metti(cx + i, cy + j, tono(ram, std::clamp(chiaro - 0.12 * (i + j) / r + (d > r - 1.5 ? (i + j < 0 ? 0.16 : -0.14) : 0.0), 0.02, 0.95), cx + i, cy + j));
            }
        for (int k = 0; k < 4; ++k) { const double g = PI / 4 + k * PI / 2; vite(cx + static_cast<int>(std::lround((r - 5) * std::cos(g))), cy + static_cast<int>(std::lround((r - 5) * std::sin(g))), METALLO); }
    };
    flangia(198, 512, 47, METALLO, 0.60), flangia(338, 449, 44, NERO, 0.30), flangia(338, 511, 36, NERO, 0.28), flangia(424, 510, 32, NERO, 0.27), flangia(730, 463, 28, METALLO, 0.55), flangia(784, 512, 30, NERO, 0.30);
    for (int x : {170, 262, 700, 790}) vite(x, static_cast<int>(TRAV0) + 9, METALLO);
    lastra(686, 482, 748, 552, METALLO, 0.46);         // la cassetta delle luci [M]
    for (int x : {692, 742}) for (int y : {487, 547}) vite(x, y, METALLO);
    lastra(640, 430, 672, 442, TELA, 0.62);            // un cartellino coi consigli per l'avviamento
    for (int y : {434, 438}) for (int x = 643; x < 669; ++x) if (grana(x / 3, y, 996) > 0.25) metti(x, y, NERO.in(1));
    for (int l : {-1, 1}) for (int j = -7; j <= 7; ++j) for (int i = -10; i <= 10; ++i) if (std::hypot(i / 10.0, j / 7.0) < 1) metti(CX + l * 43 + i, 598 + j, tono(METALLO, 0.55 - 0.02 * (i + j), CX + i, 598 + j));      // le finestre sulla pedaliera
}

void Cabina::quadro_re8(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = BIANCO.in(6)) { piccole(t, x + dx, y + dy, q, c); };
    auto tubo = [&](std::initializer_list<std::pair<double, double>> l, double r, Rampa ra) {
        const std::pair<double, double>* prima = nullptr;
        for (const auto& q : l) { if (prima) f.push_back({prima->first + dx, prima->second + dy, r, q.first + dx, q.second + dy, r, -4, ra, 0.0, 0.8}); prima = &q; }
    };
    static const char* const GIRI[]{"4", "6", "8", "10", "12", "14", "16", "18", "20"};
    static const char* const MIGLIA[]{"40", "60", "80", "100", "120", "140", "160"};
    static const char* const PIEDI[]{"0", "4", "8", "12", "16", "20"};
    static const char* const LIBBRE[]{"0", "2", "4"};
    static const char* const OLIO[]{"0", "20", "40", "60"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size()), rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0;
    static const char* const GALLONI[]{"0", "", "20", "", "40"};
    tubo({{206, 470}, {214, 488}, {300, 484}, {380, 478}, {470, 482}, {556, 492}}, 2.0, METALLO), tubo({{312, 512}, {300, 492}, {330, 480}, {470, 474}, {556, 484}}, 1.8, METALLO);      // i tubicini che portano la pressione agli strumenti
    Q(4, 214, 452, 19, {false, -120, 120, 2, 4, LIBBRE, nullptr, METALLO}, aria / 0.276, 0.01), targhetta(214, 476, "AIR");
    Q(0, 198, 512, 36, {true, -120, 120, 4, 4, GALLONI, "PETROL", METALLO}, livello, 0.010);
    const double miglia = v.velocita * 3.6 / 1.609 * std::sqrt(isa(v.pos.z).rho / 1.225);      // l'anemometro legge la pressione: in alto segna meno di quello che si fa davvero
    Q(6, 338, 449, 36, {true, 40, 320, 6, 4, MIGLIA, nullptr, METALLO}, (miglia - 40) / 120, 0.004), targhetta(338, 436, "AIR SPEED"), targhetta(338, 461, "M.P.H.");
    Q(1, 338, 511, 29, {true, -145, 145, 8, 2, GIRI, "R.P.M.", METALLO}, (giri - 400) / 1600, scossa);
    Q(5, 424, 510, 25, {false, -140, 140, 3, 4, OLIO, nullptr, METALLO}, m.olio_p / 4.2, 0.02 + 0.05 * m.batte), targhetta(424, 526, "OIL", NERO.in(2));
    Q(3, 730, 463, 20, {true, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod((9.4 + v.tempo / 3600) / 12, 1.0));
    if (!v.quadro_rotto[3]) { const double g = std::fmod(9.4 + v.tempo / 3600, 1.0) * 2 * PI, cx = 730.0 + dx, cy = 463.0 + dy; segmento(t, cx, cy, cx + std::sin(g) * 15, cy - std::cos(g) * 15, 0.8, 0.5, BIANCO.in(7)); }
    // l'altimetro nella fotografia manca: qui sta a destra, oltre la cassetta delle luci, coi piedi in migliaia [S]
    Q(2, 784, 512, 24, {true, 0, 300, 5, 4, PIEDI, "FEET", METALLO}, std::clamp(v.pos.z / 0.3048 / 20000, 0.0, 1.0));
    {   // la culla della bussola: un anello d'alluminio grande quanto due mani, le spine ai lati, la valigetta della luce in cima [M]
        const double cx = 480.0 + dx, cy = 451.0 + dy;
        for (int y = -46; y <= 46; ++y)
            for (int x = -46; x <= 46; ++x) {
                const double d = std::hypot(x, y);
                const int X = static_cast<int>(cx) + x, Y = static_cast<int>(cy) + y;
                if (d > 45 || d < 37 || X < 0 || Y < 0 || X >= W || Y >= H) continue;
                t.pixel(X, Y, tono(METALLO, std::clamp(0.44 - 0.16 * (x + y) / d - 0.10 * std::abs(d - 41) / 4, 0.05, 0.9), X, Y));
            }
        for (int l : {-1, 1}) f.push_back({cx + l * 27, cy, 4, cx + l * 40, cy, 5.5, 2, METALLO, 0.05, 0.9});
        f.push_back({cx - 11, cy - 44, 6, cx + 11, cy - 44, 6, 5, METALLO, -0.02, 0.8}), f.push_back({cx - 7, cy - 32, 3, cx + 7, cy - 32, 3, 3, OCRA, 0.0, 0.7});
        bussola(t, v, 480 + dx, 451 + dy, 25);
    }
    {   // l'inclinometro Elliott: un tubo ad arco con la bolla, venti gradi per parte [M]
        const double pende = std::clamp(v.beta * 1.6 + 0.02 * std::sin(v.tempo * 7.3) * std::min(1.0, m.giri / 60), -0.27, 0.27);
        for (int y = 520; y < 552; ++y)
            for (int x = 408; x <= 552; ++x) {
                const double d = std::hypot(x - 480, y - 760) - 229, a = std::atan2(x - 480.0, 760.0 - y);
                const int X = x + dx, Y = y + dy;
                if (std::abs(d) > 9 || std::abs(a) > 0.30 || X < 0 || Y < 0 || X >= W || Y >= H) continue;
                const bool vetro = d > 1.5 && d < 7 && std::abs(a) < 0.285;
                std::uint8_t c = vetro ? tono(TELA, 0.86 - 0.04 * d, X, Y) : tono(NERO, 0.24, X, Y);
                if (vetro && std::hypot((a - pende) * 229 / 9.0, (d - 4.2) / 3.0) < 1) c = d > 5 ? NUBE.in(11) : NUBE.in(7);
                if (!vetro && d < 0 && d > -6 && std::abs(a) < 0.282) { const double g = std::remainder(a, 0.028); if (std::abs(g) < 0.0032 && (d > -3.5 || std::abs(std::remainder(a, 0.14)) < 0.0032)) c = BIANCO.in(7); }
                t.pixel(X, Y, c);
            }
    }
    {   // il blocco d'ottone della benzina: tre tubi in alto, quattro rubinetti, la presa della pompa a mano
        const double x = 612.0 + dx, y = 505.0 + dy;
        tubo({{590, 494}, {590, 474}, {586, 440}}, 2.6, METALLO), tubo({{634, 494}, {640, 470}, {646, 432}, {660, 414}}, 2.6, METALLO), tubo({{594, 520}, {592, 552}, {590, 590}}, 2.4, METALLO), tubo({{630, 520}, {632, 556}, {632, 590}}, 2.4, METALLO);
        for (double r : {-6.0, 0.0, 6.0}) f.push_back({x - 26, y + r, 5.5, x + 26, y + r, 5.5, 0, OCRA, 0.04, 0.9});
        for (double u : {-22.0, 22.0}) f.push_back({x + u, y - 13, 5, x + u, y + 14, 5, 1, OCRA, 0.0, 0.9});
        f.push_back({x - 34, y + 13, 9, x - 34, y + 13, 9, 3, OCRA, 0.02, 0.9}), f.push_back({x - 34, y + 13, 4.5, x - 34, y + 13, 4.5, 9, OCRA, -0.25, 0.4});
        auto levetta = [&](double u, double w, double g) { f.push_back({x + u, y + w, 4.0, x + u, y + w, 4.0, 5, OCRA, 0.05, 0.9}), f.push_back({x + u, y + w, 2.2, x + u + 19 * std::cos(g), y + w - 19 * std::sin(g), 2.4, 7, METALLO, 0.10, 0.9}); };
        levetta(28, -9, !v.comandi.benzina ? 1.57 : rub == 0 ? 0.0 : -0.9), levetta(28, 9, v.comandi.pompa ? 0.9 : 0.0), levetta(22, 24, 0.12);
        targhetta(612, 536 - 8, rub == 0 ? "MAIN" : "GRAVITY");
    }
    // la cassetta: otto levette per le luci e, sotto il coperchio, i due contatti dei magneti [M la cassetta; il loro ordine è S]
    for (int k = 0; k < 8; ++k) {
        const bool magnete = k < 2;
        const double x = 717.0 + dx, y = 492.0 + 7.4 * k + dy, su = magnete ? (v.comandi.contatto && m.magneti[S(k)] ? 1 : -1) : -1;
        f.push_back({x, y, 3.0, x + 8 * su, y - 1, 2.6, 3, k < 2 ? OCRA : METALLO, 0.08, 0.9});
    }
    targhetta(702, 494, "ON", NERO.in(1));
    if (v.scheda().bombe.quante) levette(f, v, 812.0 + dx, 560.0 + dy, 13), targhetta(812, 580, "BOMBS");
    (void)luce;
}

}  // namespace kots
