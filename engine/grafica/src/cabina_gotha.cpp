// Il posto di pilotaggio del Gotha G.IV, da una fotografia di un esemplare tedesco del 1917: la tavola di legno sta solo davanti a chi pilota, a sinistra; il gran volante a tre razze, i due contagiri affiancati con l'aquila in mezzo,
// lo strumento a mezzaluna col capillare arrotolato, la cassetta con la chiavetta, le ruote coi raggi in fila sul fianco sinistro. A destra non c'è tavola: è il passaggio per il posto di prua [F Putnam, M].
// Quale quadrante sia quale, a parte i contagiri, è una stima [S]. Il rosso delle ghiere non c'è: la fotografia è in bianco e nero
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr double SIN = 0.255, DES = -0.70, BASSO = 0.86, AVANTI = 0.95, SPONDA = -0.325;      // m, dal mezzo degli occhi: i due fianchi, il pavimento, la paratia, la sponda fra la tavola e il passaggio
constexpr int SINISTRA = 226, DESTRA = 786, RUBINETTI[7]{606, 630, 654, 678, 702, 726, 750}, Y_RUB = 505;
double fondo_tavola(double x) { return 584 - 40 * liscio(262, 226, x) - 30 * liscio(730, 786, x); }
}  // namespace

void Cabina::dipingi_gotha() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double ROTOLO = 19;
    a_fette(CH - 330, 12, [&](int da, int a) {
        for (int y = 330 + da; y < 330 + a; ++y)
            for (int x = -mx_; x < W + md_; ++x) {
                const double b = bordo(x), pend = bordo(x + 1) - b, q = (y - b) / std::sqrt(1 + pend * pend);
                if (y < b) continue;
                if (q < ROTOLO) {
                    const double m = ROTOLO / 2, n = (q - m) / m, giro = x + 0.6 * y;
                    const double l = 0.22 + 0.46 * std::sqrt(std::max(0.0, 1 - n * n)) * (0.55 - 0.45 * n) + (std::abs(std::remainder(giro, 74.0)) < 1.0 ? -0.12 : 0.11 * (trama(giro * 0.05, q * 0.10, 1805, 3) - 0.5));
                    metti(x, y, tono(CUOIO, std::clamp(l, 0.02, 0.98), x, y));
                    continue;
                }
                const double vy = -(x - CX) / 520.0, vz = -(y - 208) / 520.0;
                const bool passa = vy * 0.56 < SPONDA;                               // di là dalla sponda si vede fino in fondo al muso
                const double tw = (vy > 0 ? SIN : DES) / (std::abs(vy) < 1e-6 ? 1e-6 : vy), tf = BASSO / std::max(1e-6, -vz), fin = passa ? 2.15 : AVANTI;
                double tw2 = tw;
                if (passa && tw > 0.95) { const double r = std::clamp((tw - 0.95) / 1.2, 0.0, 1.0); tw2 = misto(tw, misto(0.70, 0.55, r) / std::max(1e-6, -vy), r); }      // il muso si stringe
                const double t = std::min({tw2, tf, fin});
                const V3 P{t, t * vy, t * vz};
                double l, luce = 0.88 - 0.34 * std::clamp((P.x - 0.30) / 0.75, 0.0, 1.0) - 0.32 * std::pow(std::clamp(-P.z / BASSO, 0.0, 1.0), 2);
                if (passa && P.x > 0.80) luce = 0.34 + 0.50 * std::exp(-std::pow((P.x - 1.50) / 0.34, 2)) * (t == tf ? 1.0 : 0.7);      // la luce del tondo di prua, e delle finestre
                Rampa r = COMPENSATO;
                const double angolo = std::min({std::abs(P.y - SIN), std::abs(P.y - DES), std::abs(P.z + BASSO)});
                luce -= 0.18 * std::exp(-angolo / 0.05), luce -= 0.34 * std::exp(-(q - ROTOLO) / 13.0);
                if (t == tf) {                         // tavole per il lungo
                    const double fessura = std::abs(std::remainder(P.y, 0.11));
                    r = LEGNO, l = 0.52 + 0.24 * (trama(P.x * 7, P.y * 80, 1811, 3) - 0.5) - (fessura < 0.003 ? 0.35 : 0.0) + 0.12 * (trama(P.x * 9, P.y * 9, 1812, 2) - 0.5);
                    if (P.x > 0.50 && P.x < 0.86 && std::abs(P.y - 0.0) < 0.20 && std::abs(P.x - 0.68) < 0.030) r = METALLO, l = 0.52 + 0.25 * (trama(P.x * 26, P.y * 90, 1813, 2) - 0.5);      // la barra dei piedi, con le staffe [F]
                } else if (t == tw2) {                 // compensato sull'ossatura: correnti di frassino, ordinate, chiodini d'ottone
                    l = 0.46 + 0.16 * (trama(P.x * 8, P.z * 70 + (vy > 0 ? 40 : 0), 1814, 3) - 0.5);
                    const double m = std::abs(std::remainder(P.x - 0.22, 0.44));
                    for (double zc : {-0.14, -0.74}) { const double c = P.z - zc; if (std::abs(c) < 0.020) r = LEGNO, l = 0.66 + 10 * c + 0.14 * (trama(P.x * 16, P.z * 190, 1815, 2) - 0.5); else if (c < 0 && c > -0.040) l -= 0.20; }
                    if (m < 0.018) r = LEGNO, l = 0.68 - 11 * m; else if (m < 0.032 && r.base == COMPENSATO.base) l -= 0.16; else if (m < 0.040 && std::abs(std::remainder(P.z, 0.035)) < 0.004) r = OCRA, l = 0.62;
                    // la finestra rettangolare: fuori c'è chiaro, e la mica ingiallisce
                    const double xf = vy > 0 ? 0.74 : 0.80;
                    if (std::abs(P.x - xf) < 0.17 && std::abs(P.z + 0.55) < 0.15) { const double e = std::max(std::abs(P.x - xf) / 0.17, std::abs(P.z + 0.55) / 0.15); if (e > 0.90) r = LEGNO, l = 0.60; else r = P.z > -0.56 ? CIELO : PRATO, l = r.base == CIELO.base ? 0.66 : 0.46, luce = 0.90; }
                } else if (passa) {                    // in fondo al passaggio, la paratia bassa del posto di prua
                    r = COMPENSATO, l = 0.44 + 0.16 * (trama(P.y * 6, P.z * 50, 1816, 3) - 0.5);
                } else {
                    r = COMPENSATO, l = 0.40 + 0.16 * (trama(P.y * 5, P.z * 60, 1817, 3) - 0.5);
                    if (std::abs(std::remainder(P.y - 0.05, 0.36)) < 0.015) r = LEGNO, l = 0.52;
                    luce -= 0.12 * std::exp(-angolo / 0.06);
                }
                metti(x, y, tono(r, std::clamp(l * std::max(0.12, luce), 0.0, 0.97), x, y));
            }
    });
    auto proietta = [](V3 p) { return std::pair{CX - 520 * p.y / p.x, 208 - 520 * p.z / p.x}; };
    auto tubo = [&](V3 a, V3 b, double ra, Rampa r, double alb, double lucido, double z = 0) { const auto [x0, y0] = proietta(a); const auto [x1, y1] = proietta(b); return Capsula{x0, y0, 520 * ra / a.x, x1, y1, 520 * ra / b.x, z, r, alb, lucido}; };
    std::vector<Capsula> f;
    // il sedile ripiegabile accanto [F Putnam], e in fondo al passaggio la cassetta delle bombe piccole
    f.push_back(tubo({0.42, -0.64, -0.46}, {0.42, -0.40, -0.46}, 0.030, CUOIO, -0.04, 0.3, 20)), f.push_back(tubo({0.42, -0.52, -0.48}, {0.52, -0.50, -0.84}, 0.012, METALLO, -0.05, 0.6, 18));
    modella(f, 0.62, -mx_, 0, W + md_, CH, metti), f.clear();
    // la tavola: una sola asse di legno verniciato a tampone
    for (int y = static_cast<int>(cima_); y < 600; ++y)
        for (int x = SINISTRA; x <= DESTRA + 8; ++x) {
            const double q = y - bordo(x) - ROTOLO, s = fondo_tavola(std::min(x, DESTRA));
            if (q < 0) continue;
            if (x > DESTRA) { if (y < s) metti(x, y, tono(LEGNO, 0.20 - 0.018 * (x - DESTRA), x, y)); continue; }      // lo spessore della sponda
            if (y > s) { if (y < s + 16 && ret(x, y) > (y - s) / 16) metti(x, y, NERO.in(0)); continue; }
            const double vena = trama(x * 0.006 + 0.4 * trama(x * 0.004, y * 0.02, 1822, 2), y * 0.11, 1821, 4);
            double l = 0.40 + 0.34 * (vena - 0.5) + 0.05 * (trama(x * 0.05, y * 0.4, 1823, 2) - 0.5) - 0.20 * std::exp(-q / 9.0);
            if (y > s - 2) l = 0.62;
            if (DESTRA - x < 3) l += 0.12;
            metti(x, y, tono(LEGNO, std::clamp(l, 0.02, 0.95), x, y));
        }
    // l'aquila di metallo sbalzato fra i due contagiri
    static constexpr const char* AQUILA[]{"..........#..........", ".........###.........", "...#......##......#...", ".####.....##.....####.", "######...####...######", ".######.######.######.", "..##################..", "...################...", "....##############....", ".....############.....", "......##########......", ".......########.......", "........######........", ".......##.##.##.......", "......##..##..##......", ".........####.........", "........######........"};
    for (int j = 0; j < 17; ++j) for (int i = 0; AQUILA[j][i]; ++i) if (AQUILA[j][i] == '#') metti(CX - 11 + i + 1, 437 + j + 1, NERO.in(0));
    for (int j = 0; j < 17; ++j) for (int i = 0; AQUILA[j][i]; ++i) if (AQUILA[j][i] == '#') metti(CX - 11 + i, 437 + j, tono(METALLO, 0.80 - 0.018 * j - 0.010 * std::abs(i - 11) + ((i + j) % 3 == 0 ? -0.12 : 0.0), i, j));
    // la cassetta della chiavetta
    for (int y = 424; y < 480; ++y) for (int x = 676; x < 768; ++x) {
        const bool orlo = x < 678 || x > 765 || y < 426 || y > 477;
        metti(x, y, tono(METALLO, orlo ? (x < 678 || y < 426 ? 0.72 : 0.30) : 0.52 + 0.10 * (trama(x * 0.05, y * 0.05, 1824, 2) - 0.5), x, y));
    }
    for (int x : RUBINETTI) for (int j = -20; j <= 20; ++j) for (int i = -8; i <= 8; ++i) {
        const double e = std::pow(std::pow(std::abs(i) / 8.0, 6) + std::pow(std::abs(j) / 20.0, 10), 1 / 6.0);
        if (e > 1) { if (e < 1.15) metti(x + i, Y_RUB + j, NERO.in(0)); continue; }
        metti(x + i, Y_RUB + j, std::abs(i) < 3 && std::abs(j) < 14 ? NERO.in(0) : tono(OCRA, 0.62 - 0.008 * (i + j), x + i, Y_RUB + j));
    }
    {
        static Tela prova;
        const char* q = "GOTHAER WAGGONFABRIK  LIZENZ L.V.G.";
        const int w = targhetta_.misura(q) + 12, x0 = 480 - w / 2, y0 = 562;
        for (int y = 0; y <= 14; ++y) for (int x = 0; x <= w; ++x) metti(x0 + x, y0 + y, tono(METALLO, 0.60 + (x == 0 || y == 0 ? 0.2 : x == w || y == 14 ? -0.2 : 0.0) + 0.1 * (trama(x * 0.04, y * 0.3, 1826, 2) - 0.5), x, y));
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        targhetta_.disegna(prova, 1, 1, q, NERO.in(0));
        for (int j = 0; j < 14; ++j) for (int i = 0; i < w; ++i) if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(x0 + 5 + i, y0 + 2 + j, k);
    }
}

void Cabina::quadro_gotha(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    static const char* const GIRI[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", nullptr};
    static const char* const ARIA[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const LITRI[]{"0", "", "350", "", "700"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = BIANCO.in(5)) { piccole(t, x + dx, y + dy, q, c); };
    double kg = 0, aria = 0;
    for (const auto& s : v.serbatoi) kg += s.kg, aria = std::max(aria, s.aria);
    const double ora = 9.4 + v.tempo / 3600;
    Q(3, 256, 436, 14, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
    if (!v.quadro_rotto[3]) { const double g = std::fmod(ora, 1.0) * 2 * PI; segmento(t, 256 + dx, 436 + dy, 256 + dx + std::sin(g) * 11.0, 436 + dy - std::cos(g) * 11.0, 0.8, 0.5, NERO.in(0)); }
    static constexpr int XG[2]{428, 532}, XO[2]{258, 294};
    static constexpr const char* SD[2]{"L", "R"};
    std::size_t legge = 0;
    for (int n = 0; n < v.quanti_motori() && n < 2; ++n) {
        const Motore& m = v.motore_n(n);
        const double giri = m.giri * 60 / (2 * PI), scossa = 0.006 + 0.03 * m.batte + 0.01 * (1 - m.resa());      // vibra tutto, e le lancette con lui [F GHS]
        Q(n ? 7 : 1, XG[n], 466, 33, {false, -130, 130, 6, 2, GIRI, SD[n], METALLO}, (giri - 400) / 1200, scossa);
        Q(n ? 9 : 5, XO[n], 514, 15, {n == 0, -120, 120, 3, 2, ARIA, SD[n], METALLO}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte);
        if (m.acqua_t > v.motore_n(static_cast<int>(legge)).acqua_t + 0.5) legge = S(n);
        const bool da = v.comandi.contatto && !v.comandi.escluso[S(n)];
        const double X = 700.0 + 44 * n + dx, Y = 452.0 + dy, g = da ? 0.0 : 1.2;       // la chiavetta: ritta dà, girata toglie
        f.push_back({X, Y, 11, X, Y, 11, 0, OCRA, -0.06, 0.7}), f.push_back({X - 8 * std::sin(g), Y + 8 * std::cos(g), 3, X + 8 * std::sin(g), Y - 8 * std::cos(g), 4, 9, METALLO, 0.10, 0.9});
        targhetta(700 + 44 * n, 468, n ? "RECHTS" : "LINKS", NERO.in(0));
    }
    targhetta(722, 430, "ZUENDUNG", NERO.in(0));
    // la mezzaluna: il termometro a distanza, un arco di scala, sotto la targhetta e sopra il capillare arrotolato
    Q(6, 306, 466, 25, {false, -80, 80, 4, 2, GRADI_, nullptr, OCRA}, v.motore_n(static_cast<int>(legge)).acqua_t / 100, 0.003);
    for (int j = 7; j <= 25; ++j) for (int i = -25; i <= 25; ++i) if (i * i + j * j <= 25 * 25) { const int X = 306 + i + dx, Y = 466 + j + dy; if (X >= 0 && Y >= 0 && X < W && Y < H) t.pixel(X, Y, tono(OCRA, 0.50 + (j == 7 ? 0.25 : 0.0) - 0.006 * i, X, Y)); }
    piccole(t, 306 + dx, 478 + dy, legge ? "WASSER R" : "WASSER L", NERO.in(0));
    f.push_back({290.0 + dx, 436.0 + dy, 3.4, 322.0 + dx, 436.0 + dy, 3.4, 4, OCRA, 0.0, 0.8, -0.3}), f.push_back({322.0 + dx, 437.0 + dy, 1.6, 326.0 + dx, 452.0 + dy, 1.6, 3, OCRA, 0.0, 0.8});
    // nel mezzo del volante il quadrante bianco grande: l'altimetro [S]
    Q(2, 480, 508, 27, {false, 0, 360, 6, 5, QUOTA, nullptr, METALLO}, std::clamp(v.pos.z / 6000, 0.0, 0.995));
    Q(4, 390, 516, 15, {true, -110, 110, 3, 2, ARIA, nullptr, METALLO}, aria / 0.30, 0.010);
    Q(0, 640, 452, 19, {false, -120, 120, 4, 2, LITRI, nullptr, METALLO}, kg / 0.72 / 700);
    targhetta(256, 454, "UHR"), targhetta(276, 534, "OEL"), targhetta(390, 535, "DRUCK"), targhetta(640, 475, "BENZIN");
    // i rubinetti: i due serbatoi grandi, i due sull'ala, i due motori, la pompa. La leva in su dà
    static constexpr const char* NOMI[7]{"V", "H", "FL", "FR", "ML", "MR", "P"};
    for (std::size_t k = 0; k < 7; ++k) {
        const bool da = k < 4 ? v.comandi.benzina && k < v.serbatoi.size() && (static_cast<int>(k) == v.comandi.rubinetto || k > 1) && v.parti[S(v.serbatoi[k].parte)].attiva : k < 6 ? v.comandi.benzina && !v.comandi.escluso[k - 4] : v.comandi.pompa;
        const double X = RUBINETTI[k] + dx, Y = Y_RUB + dy + (da ? -9.0 : 9.0);
        f.push_back({X, Y, 4.6, X, Y, 4.6, 8, da ? OCRA : ROSSO, 0.10, 0.8});
        targhetta(RUBINETTI[k], Y_RUB + 24, NOMI[k]);
    }
    plastica(p, f, luce), f.clear();
    bussola(t, v, 572 + dx, 514 + dy, 19);
    // sul fianco sinistro tre ruote a raggi, in fila: le persiane dei due radiatori, e la terza il compenso del timone, che nel gioco sta ferma [S]
    for (int k = 0; k < 3; ++k) {
        const double X = 168.0 - 58 * k + dx, Y = 520.0 + 44 * k + dy, R = 21.0 + 3 * k, giro = k < 2 ? 4.0 * v.persiana : 0.4;
        for (int i = 0; i < 16; ++i) { const double a = 2 * PI * i / 16, b = 2 * PI * (i + 1) / 16; f.push_back({X + 0.72 * R * std::cos(a), Y + R * std::sin(a), 3.0, X + 0.72 * R * std::cos(b), Y + R * std::sin(b), 3.0, 4, LEGNO, 0.05, 0.6}); }
        for (int i = 0; i < 5; ++i) { const double a = giro + 2 * PI * i / 5; f.push_back({X, Y, 2.2, X + 0.70 * R * std::cos(a), Y + 0.97 * R * std::sin(a), 1.8, 2, METALLO, 0.05, 0.8}); }
        f.push_back({X, Y, 4.6, X, Y, 4.6, 6, OCRA, 0.05, 0.9});
    }
    targhetta(140, 578, "KUEHLER");
    const double px = CX + 232.0 + dx, py = 650.0 + dy, corsa = v.comandi.pompa ? 13 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0;
    f.push_back({px, py + 26, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
}

}  // namespace kots
