// Il posto di pilotaggio dell'AEG G.IV, dalla fotografia A del rapporto britannico del 1918: la tavola nera da fianco a fianco, il gran volante a quattro razze a sinistra, le due manette accanto,
// i quadranti attorno al volante, in mezzo la cassetta bianca del termometro elettrico col suo commutatore, a destra sette rubinetti a targhetta d'ottone e i tre interruttori dell'avviamento.
// Sotto la tavola, a destra, è aperto: di lì si va carponi a prua. Quale quadrante sia quale, a parte i contagiri, il termometro e i rubinetti, è una stima [S]
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr double Y2 = -0.33;                                     // la mezzeria della fusoliera, vista dal sedile
constexpr int MEZZO = 790, MEZZA = 575;                          // e sullo schermo, alla distanza della tavola
constexpr int ALTI[4]{734, 796, 858, 920}, BASSI[3]{700, 756, 812};      // i rubinetti
constexpr int Y_ALTI = 446, Y_BASSI = 520, X_INTER = 1002;
double fondo_tavola(double x) { return x < 850 ? 580 - 44 * liscio(250, 200, x) : misto(580, 498, liscio(850, 892, x)); }      // a sinistra scende; a destra finisce prima, per chi passa sotto
}  // namespace

void Cabina::dipingi_aeg() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double SIN = 0.31, DES = -0.97, BASSO = 0.80, AVANTI = 0.95, ROTOLO = 21;
    a_fette(CH - 330, 12, [&](int da, int a) {
        for (int y = 330 + da; y < 330 + a; ++y)
            for (int x = -mx_; x < W + md_; ++x) {
                const double b = bordo(x), pend = bordo(x + 1) - b, q = (y - b) / std::sqrt(1 + pend * pend);
                if (y < b) continue;
                if (q < ROTOLO) {                      // un salsicciotto di cuoio scuro, grosso, da un fianco all'altro
                    const double m = ROTOLO / 2, n = (q - m) / m, giro = x + 0.6 * y;
                    const double l = 0.24 + 0.46 * std::sqrt(std::max(0.0, 1 - n * n)) * (0.55 - 0.45 * n) + (std::abs(std::remainder(giro, 118.0)) < 1.0 ? -0.12 : 0.11 * (trama(giro * 0.05, q * 0.10, 1405, 3) - 0.5)) + 0.05 * std::sin(giro * 0.055 + 3 * trama(giro * 0.01, 2, 1406, 2));
                    metti(x, y, tono(CUOIO, std::clamp(l, 0.02, 0.98), x, y));
                    continue;
                }
                const double vy = -(x - CX) / 520.0, vz = -(y - 208) / 520.0;
                const double tw = (vy > 0 ? SIN : DES) / (std::abs(vy) < 1e-6 ? 1e-6 : vy), tf = BASSO / std::max(1e-6, -vz);
                const bool passa = vy * AVANTI < -0.30;                              // dove si va a prua non c'è paratia
                const double fin = passa ? 2.05 : AVANTI;
                const double tw2 = passa ? std::min(tw, -0.90 / (vy - 0.0)) : tw;
                const double t = std::min({tw2, tf, fin});
                V3 P{t, t * vy, t * vz};
                double l, luce = 0.90 - 0.36 * std::clamp((P.x - 0.30) / 0.75, 0.0, 1.0) - 0.32 * std::pow(std::clamp(-P.z / BASSO, 0.0, 1.0), 2);
                if (P.x > 0.95) luce = 0.30 + 0.52 * std::exp(-std::pow((P.x - 1.62) / 0.30, 2)) * (t == tf ? 1.0 : 0.65);      // di là scende la luce dalla torretta
                Rampa r = COMPENSATO;
                const double angolo = std::min({std::abs(P.y - SIN), std::abs(P.y - DES), std::abs(P.z + BASSO)});
                luce -= 0.18 * std::exp(-angolo / 0.05), luce -= 0.34 * std::exp(-(q - ROTOLO) / 13.0);
                if (t == tf) {                         // il pavimento di tavole; a destra il coperchio di legno sulla rastrelliera delle bombe fa da corridoio [F]
                    const double fessura = std::abs(std::remainder(P.y, 0.12));
                    r = LEGNO, l = 0.56 + 0.24 * (trama(P.x * 7, P.y * 80, 1411, 3) - 0.5) - (fessura < 0.003 ? 0.35 : 0.0) + 0.12 * (trama(P.x * 9, P.y * 9, 1412, 2) - 0.5);
                    if (P.x > 0.52 && P.x < 0.80 && std::abs(std::abs(P.y) - 0.13) < 0.055) r = METALLO, l = 0.54 + 0.25 * (trama(P.x * 26, P.y * 90, 1413, 2) - 0.5);
                    if (P.y < -0.46 && P.y > -0.90) { l += 0.10; if (std::abs(P.y + 0.46) < 0.006 || std::abs(P.y + 0.90) < 0.006 || std::abs(std::remainder(P.x - 0.2, 0.62)) < 0.004) l -= 0.32; }
                } else if (t == tw2) {                 // la tela tesa sul tubo d'acciaio: la luce ci passa, e fuori ci sono le macchie scure della vernice
                    const double macchia = trama(P.x * 1.9 + (vy > 0 ? 3 : 9), P.z * 1.9, 1414, 3);
                    r = TELA, l = 0.40 + 0.10 * (macchia - 0.5) - (macchia > 0.54 ? 0.13 : 0.0) + 0.05 * (trama(P.x * 90, P.z * 90, 1415, 2) - 0.5);
                    const double passo = 0.62, m = std::remainder(P.x - 0.30, passo), cx = std::remainder(P.x - 0.30 - passo / 2, passo) / (passo / 2), cz = (P.z + 0.45) / 0.34;
                    if (std::abs(cz) < 1) for (double s : {-1.0, 1.0}) if (std::abs(cx * s - cz) * 0.22 < 0.0032) r = METALLO, l = 0.70;      // le crociere
                    auto tubo_ = [&](double d, double R) { if (std::abs(d) < R) { const double n = d / R; r = GRIGIOVERDE, l = 0.30 + 0.45 * std::sqrt(1 - n * n) * (0.62 + 0.40 * n); } else if (d < 0 && d > -1.9 * R) l -= 0.14; };
                    tubo_(m, 0.012), tubo_(P.z + 0.11, 0.015), tubo_(P.z + 0.77, 0.015);
                    if (P.x > 0.95) l -= 0.06, r = r.base == TELA.base ? COMPENSATO : r;                            // il muso è di compensato
                } else if (passa) r = COMPENSATO, l = 0.44 + 0.16 * (trama(P.y * 6, P.z * 50, 1416, 3) - 0.5);
                else {                                 // davanti ai piedi, la paratia di tela e i due serbatoi più in basso no: qui c'è solo la pedaliera
                    r = COMPENSATO, l = 0.42 + 0.16 * (trama(P.y * 5, P.z * 60, 1417, 3) - 0.5);
                    if (std::abs(std::remainder(P.y - 0.05, 0.36)) < 0.013) r = GRIGIOVERDE, l = 0.55;
                    luce -= 0.12 * std::exp(-angolo / 0.06);
                }
                metti(x, y, tono(r, std::clamp(l * std::max(0.12, luce), 0.0, 0.97), x, y));
            }
    });
    auto proietta = [](V3 p) { return std::pair{CX - 520 * p.y / p.x, 208 - 520 * p.z / p.x}; };
    auto tubo = [&](V3 a, V3 b, double ra, Rampa r, double alb, double lucido, double z = 0) { const auto [x0, y0] = proietta(a); const auto [x1, y1] = proietta(b); return Capsula{x0, y0, 520 * ra / a.x, x1, y1, 520 * ra / b.x, z, r, alb, lucido}; };
    std::vector<Capsula> f;
    // il sedile pieghevole dell'aiuto, a destra, e in fondo al passaggio il palo inclinato col sellino tondo di chi spara [foto C]
    f.push_back(tubo({1.62, Y2, -0.78}, {1.55, Y2, -0.30}, 0.020, GRIGIOVERDE, -0.10, 0.5, 0)), f.push_back(tubo({1.52, Y2 + 0.12, -0.28}, {1.52, Y2 - 0.12, -0.28}, 0.050, CUOIO, -0.10, 0.3, 6));
    f.push_back(tubo({0.40, -0.80, -0.44}, {0.40, -0.52, -0.44}, 0.030, CUOIO, -0.04, 0.3, 20)), f.push_back(tubo({0.40, -0.66, -0.46}, {0.52, -0.62, -0.79}, 0.012, GRIGIOVERDE, 0.0, 0.5, 18));
    modella(f, 0.62, -mx_, 0, W + md_, CH, metti), f.clear();
    // la tavola: legno verniciato di nero, coi bordi consumati
    for (int y = static_cast<int>(cima_); y < 600; ++y)
        for (int x = MEZZO - MEZZA; x <= MEZZO + MEZZA; ++x) {
            const double q = y - bordo(x) - ROTOLO, s = fondo_tavola(x);
            if (q < 0) continue;
            if (y > s) { if (y < s + 16 && ret(x, y) > (y - s) / 16) metti(x, y, NERO.in(0)); continue; }
            double l = 0.26 + 0.12 * (trama(x * 0.010, y * 0.18, 1421, 3) - 0.5) + 0.05 * (trama(x * 0.05, y * 0.05, 1422, 2) - 0.5) - 0.16 * std::exp(-q / 9.0);
            const bool orlo = y > s - 2;
            if (orlo) l = 0.55;
            if (std::min(x - (MEZZO - MEZZA), MEZZO + MEZZA - x) < 3) l -= 0.08;
            const bool scheggia = trama(x * 0.11, y * 0.13, 1423, 3) > 0.80;
            metti(x, y, tono(scheggia ? LEGNO : NERO, std::clamp(scheggia ? 0.30 : l, 0.02, 0.95), x, y));
        }
    // la cassetta bianca del termometro
    for (int y = 412; y < 504; ++y) for (int x = 638; x < 714; ++x) {
        const bool cornice = x < 640 || x > 711 || y < 414 || y > 501;
        metti(x, y, tono(cornice ? METALLO : BIANCO, cornice ? 0.52 : 0.74 + 0.10 * (trama(x * 0.03, y * 0.05, 1424, 2) - 0.5) - 0.0016 * (y - 412), x, y));
    }
    // le targhette d'ottone dei rubinetti: la fessura in cui scorre la leva, le scritte incise in cima
    auto placca = [&](int cx, int cy, const char* q) {
        for (int j = -30; j <= 30; ++j) for (int i = -14; i <= 14; ++i) {
            const double e = std::pow(std::pow(std::abs(i) / 14.0, 6) + std::pow(std::abs(j) / 30.0, 10), 1 / 6.0);
            if (e > 1) { if (e < 1.12) metti(cx + i, cy + j, NERO.in(0)); continue; }
            const bool fessura = std::abs(i) < 4 && j > -14 && j < 24;
            metti(cx + i, cy + j, fessura ? NERO.in(0) : tono(OCRA, 0.66 - 0.006 * (i + j) + (e > 0.90 ? 0.12 : 0.0) + 0.08 * (trama((cx + i) * 0.12, (cy + j) * 0.12, 1425, 2) - 0.5), cx + i, cy + j));
        }
        (void)q;
        for (int l : {-1, 1}) metti(cx + 9 * l, cy + 26, OCRA.in(2)), metti(cx + 9 * l, cy - 26, OCRA.in(2));
    };
    for (int x : ALTI) placca(x, Y_ALTI, "");
    for (int x : BASSI) placca(x, Y_BASSI + 12, "");
    // il bollo della casa, sulla destra
    {
        static Tela prova;
        const char* q = "A E G  FLUGZEUGFABRIK";
        const int w = targhetta_.misura(q) + 14, x0 = 1150 - w / 2, y0 = 452;
        for (int y = 0; y <= 15; ++y) for (int x = 0; x <= w; ++x) metti(x0 + x, y0 + y, tono(METALLO, 0.60 + (x == 0 || y == 0 ? 0.2 : x == w || y == 15 ? -0.2 : 0.0) + 0.1 * (trama(x * 0.04, y * 0.3, 1426, 2) - 0.5), x, y));
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        targhetta_.disegna(prova, 1, 1, q, NERO.in(0));
        for (int j = 0; j < 14; ++j) for (int i = 0; i < w; ++i) if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(x0 + 6 + i, y0 + 3 + j, k);
    }
}

// Le lancette: un contagiri per motore, un manometro dell'olio per motore; il termometro dell'acqua è uno solo, elettrico, e un commutatore dice quale motore legge
void Cabina::quadro_aeg(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    static const char* const GIRI[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", nullptr};
    static const char* const ARIA[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const LITRI[]{"0", "", "300", "", "600"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = BIANCO.in(5)) { piccole(t, x + dx, y + dy, q, c); };
    double kg = 0, aria = 0;
    for (const auto& s : v.serbatoi) kg += s.kg, aria = std::max(aria, s.aria);
    const double ora = 9.4 + v.tempo / 3600;
    Q(2, 284, 440, 28, {false, 0, 360, 6, 5, QUOTA, nullptr, METALLO}, std::clamp(v.pos.z / 6000, 0.0, 0.995));
    Q(3, 456, 450, 17, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
    if (!v.quadro_rotto[3]) { const double g = std::fmod(ora, 1.0) * 2 * PI; segmento(t, 456 + dx, 450 + dy, 456 + dx + std::sin(g) * 13.0, 450 + dy - std::cos(g) * 13.0, 0.8, 0.5, NERO.in(0)); }
    Q(4, 504, 450, 17, {false, -110, 110, 3, 2, ARIA, nullptr, OCRA}, aria / 0.30, 0.010);
    static constexpr int XG[2]{350, 600}, XO[2]{290, 334}, YO[2]{506, 506};
    static constexpr const char* SD[2]{"L", "R"};
    std::size_t legge = 0;
    for (int n = 0; n < v.quanti_motori() && n < 2; ++n) {
        const Motore& m = v.motore_n(n);
        const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
        Q(n ? 7 : 1, XG[n], 444, 31, {n == 0, -130, 130, 6, 2, GIRI, SD[n], OCRA}, (giri - 400) / 1200, scossa);
        Q(n ? 9 : 5, XO[n], YO[n], 18, {true, -120, 120, 3, 2, ARIA, SD[n], METALLO}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte);
        if (v.motore_n(n).acqua_t > v.motore_n(static_cast<int>(legge)).acqua_t + 0.5) legge = S(n);      // il pilota tiene il commutatore sul motore che scalda di più
        // gli interruttori dell'avviamento, a destra: uno per motore
        const bool da = v.comandi.contatto && !v.comandi.escluso[S(n)];
        const double X = X_INTER + dx, Y = 430.0 + 32 * n + dy, g = da ? 0.9 : -0.9;
        f.push_back({X, Y, 12, X, Y, 12, 0, METALLO, -0.10, 0.6}), f.push_back({X - 9 * std::sin(g), Y + 9 * std::cos(g), 3, X + 9 * std::sin(g), Y - 9 * std::cos(g), 3, 9, OCRA, 0.05, 0.8});
        targhetta(X_INTER - 32, 428 + 32 * n, n ? "RECHTS" : "LINKS");
    }
    f.push_back({X_INTER + 0.0 + dx, 494.0 + dy, 12, X_INTER + 0.0 + dx, 494.0 + dy, 12, 0, METALLO, -0.10, 0.6}), f.push_back({X_INTER + 0.0 + dx, 494.0 + dy, 5, X_INTER + 0.0 + dx, 494.0 + dy, 5, 8, NERO, 0.10, 0.7});
    targhetta(X_INTER - 36, 492, "ANLASSER");
    Q(6, 676, 446, 25, {false, -130, 130, 4, 2, GRADI_, nullptr, METALLO}, v.motore_n(static_cast<int>(legge)).acqua_t / 100, 0.003);
    { const double g = legge ? 0.8 : -0.8, X = 676.0 + dx, Y = 486.0 + dy; f.push_back({X, Y, 8, X, Y, 8, 0, NERO, 0.08, 0.5}), f.push_back({X, Y, 2.4, X + 10 * std::sin(g), Y - 10 * std::cos(g), 2.0, 8, METALLO, 0.10, 0.9}); piccole(t, 658 + dx, 478 + dy, "L", NERO.in(0)), piccole(t, 694 + dx, 478 + dy, "R", NERO.in(0)); }
    Q(0, 432, 494, 17, {false, -120, 120, 4, 2, LITRI, nullptr, OCRA}, kg / 0.72 / 600);
    // i sette rubinetti: i quattro serbatoi in alto, i due motori e la pompa in basso. La leva in su dà
    static constexpr const char* SOPRA[4]{"TANK L", "TANK R", "FALL L", "FALL R"};
    static constexpr const char* SOTTO[3]{"MOTOR L", "MOTOR R", "PUMPE"};
    auto leva = [&](int x, int y, bool da) { const double X = x + dx, Y = y + dy + (da ? -9.0 : 18.0); f.push_back({X, Y, 5.4, X, Y, 5.4, 8, da ? OCRA : ROSSO, 0.10, 0.8}), f.push_back({X, Y, 2.4, X, Y + 1, 2.4, 13, METALLO, 0.14, 0.9}); };
    for (std::size_t k = 0; k < 4; ++k) leva(ALTI[k], Y_ALTI, v.comandi.benzina && k < v.serbatoi.size() && (static_cast<int>(k) == v.comandi.rubinetto || k > 1) && v.parti[S(v.serbatoi[std::min(k, v.serbatoi.size() - 1)].parte)].attiva), targhetta(ALTI[k], Y_ALTI + 36, SOPRA[k]);
    for (std::size_t k = 0; k < 2; ++k) leva(BASSI[k], Y_BASSI + 12, v.comandi.benzina && !v.comandi.escluso[k]);
    leva(BASSI[2], Y_BASSI + 12, v.comandi.pompa);
    for (std::size_t k = 0; k < 3; ++k) targhetta(BASSI[k], Y_BASSI + 48, SOTTO[k]);
    targhetta(284, 474, "HOEHE X1000"), targhetta(504, 470, "DRUCK"), targhetta(432, 514, "BENZIN"), targhetta(312, 530, "OEL"), piccole(t, 676 + dx, 417 + dy, "WASSER", NERO.in(0));
    plastica(p, f, luce), f.clear();
    bussola(t, v, 500 + dx, 510 + dy, 27);         // dietro il mozzo del volante, dove nella foto si vede una ghiera grande [S]
    // le leve delle persiane, una per motore, sul fianco sinistro
    const double g = misto(0.7, -0.6, v.persiana);
    for (int k = 0; k < 2; ++k) { const double kx = 196.0 + 16 * k + dx, ky = 640.0 + dy; f.push_back({kx, ky + 10, 4, kx - 40 * std::sin(g), ky - 40 * std::cos(g), 3, 3.0 + k, METALLO, -0.05, 0.7}), f.push_back({kx - 40 * std::sin(g), ky - 40 * std::cos(g), 6.5, kx - 40 * std::sin(g), ky - 40 * std::cos(g), 6.5, 7.0 + k, LEGNO, 0.05, 0.6}); }
    targhetta(204, 660, "KUEHLER");
    // la pompa a mano, sotto la tavola
    const double px = CX + 232.0 + dx, py = 650.0 + dy, corsa = v.comandi.pompa ? 13 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0;
    f.push_back({px, py + 26, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
}

}  // namespace kots
