// Il posto di pilotaggio dello SPAD VII. Letto sulle fotografie degli esemplari di San Diego, Praga e Parigi [dossier 19]: tavola di compensato rossiccio e lucido,
// l'orlo di pelle, la finestra a trapezio da cui spunta la Vickers, spostata a destra; da sinistra l'orologio nella sua custodia, il «tachymètre» bianco e grande,
// a destra l'altimetro e il termometro dell'acqua, in mezzo la livella ad arco, i rubinetti d'ottone coi settori, l'interruttore dei magneti in basso a destra.
// Le distanze esatte, e il posto di manometri e indicatore della benzina, sono una stima [S].
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 340, X0 = 508, X1 = 612;          // la finestra dell'arma, in alto; in basso si stringe
constexpr int FONDO_FINESTRA = 447;
bool tredici = false;                  // il XIII ha due armi fuori, davanti al parabrezza: la tavola è intera
double finestra(int x, int y) {        // sotto zero è dentro: quanto manca all'orlo
    if (tredici) return 1e3;
    const double k = (y - 390) / 57.0, stringe = 10 * std::clamp(k, 0.0, 1.0);
    return std::max({X0 + stringe - x, x - X1 + stringe, static_cast<double>(y - FONDO_FINESTRA)});
}
double fondo_tavola(int x) {
    const double d = std::abs(x - CX);
    return 560 - 14 * liscio(230, 330, d) - (d < 74 ? 30 * std::sqrt(1 - d * d / 5476.0) : 0.0);
}
}  // namespace

void Cabina::dipingi_spad() {
    tredici = spad13_;
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 17;
    for (int y = 380; y < 580; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double q = y - bordo(x) - rotolo, sotto = fondo_tavola(x), e = finestra(x, y);
            if (q < 0) continue;
            if (y > sotto) {                                                        // l'ombra della tavola su ciò che sta dietro
                if (y < sotto + 16 && ret(x, y) > (y - sotto) / 16) metti(x, y, NERO.in(0));
                continue;
            }
            if (e < -1) {                                                           // dentro la finestra: buio, e un filo di luce sul fianco dell'arma
                metti(x, y, tono(NERO, 0.10 + 0.05 * (trama(x * 0.1, y * 0.1, 601, 2) - 0.5), x, y));
                continue;
            }
            if (e < 8) {                                                            // l'orlo di pelle nera, ribattuto con chiodini d'ottone
                const double n = (e - 3.5) / 4.5, l = 0.20 + 0.42 * std::sqrt(std::max(0.0, 1 - n * n)) * (x < CX + 80 ? 0.55 - 0.4 * n : 0.55 + 0.4 * n);
                const double giro = y > FONDO_FINESTRA - 4 ? x : y;
                metti(x, y, std::abs(e - 5.0) < 1.2 && std::fmod(giro, 15.0) < 2.4 ? OCRA.in(8) : tono(NERO, l, x, y));
                continue;
            }
            const double v = trama(x * 0.008, y * 0.07, 602, 3), fibra = trama(x * 0.05, y * 0.8, 603, 2) - 0.5;
            double l = 0.44 + 0.13 * std::sin((y + 34 * v) * 0.52) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 604, 2)) + 0.13 * fibra;
            l -= 0.28 * std::exp(-q / 9.0) + 0.16 * std::exp(-(e - 8) / 6.0) + 0.10 * (y - 420) / 130.0;
            l += 0.13 * std::exp(-std::pow((x + 0.7 * y - 700) / 46.0, 2)) + 0.09 * std::exp(-std::pow((x + 0.7 * y - 1040) / 60.0, 2));       // la vernice a specchio riflette il cielo
            if (y > sotto - 2) l += 0.24;
            else if (y > sotto - 5) l -= 0.10;
            if (MEZZA - std::abs(x - CX) < 4) l -= 0.18;
            metti(x, y, tono(tredici ? LEGNO : CUOIO, std::clamp(l + (tredici ? 0.04 : 0.10), 0.04, 0.97), x, y));        // sul XIII il compensato è chiaro [abitacolo dello Smith IV]
        }
    auto lastra = [&](int x0, int y0, int x1, int y1, Rampa r, double l, double bordo_) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const int e = std::min({x - x0, x1 - x, y - y0, y1 - y});
                metti(x, y, tono(r, std::clamp(l + 0.10 * (trama(x * 0.035, y * 0.31, 605, 3) - 0.5) - 0.08 * (y - y0) / std::max(1, y1 - y0) + (e == 0 ? (x == x0 || y == y0 ? bordo_ : -bordo_) : 0.0), 0.02, 0.98), x, y));
            }
    };
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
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
    if (tredici) {
        for (int x : {164, 236, 340, 420, 540, 640, 740, 800}) vite(x, static_cast<int>(bordo(x) + rotolo) + 9, METALLO);
        // la mensola d'alluminio del contagiri, imbullonata sulla tavola
        for (int y = 426; y < 534; ++y)
            for (int x = 634; x < 756; ++x) {
                const double e = std::pow(std::pow(std::abs(x - 694.5) / 60.0, 4) + std::pow(std::abs(y - 479.0) / 53.0, 4), 0.25);
                if (e < 1) metti(x, y, tono(METALLO, std::clamp(0.50 - 0.0016 * (x - 694 + y - 479) + 0.10 * (trama(x * 0.5, y * 0.02, 607, 2) - 0.5) + (e > 0.965 ? (x + y < 1173 ? 0.24 : -0.26) : 0.0), 0.02, 0.98), x, y));
            }
        for (int x : {646, 743}) for (int y : {438, 520}) vite(x, y, OCRA);
        lastra(449, 420, 511, 434, OCRA, 0.62, 0.22), scritta(480, 423, "S.P.A.D.", NERO.in(0), true);
        lastra(652, 540, 738, 565, BIANCO, 0.72, 0.10);
        scritta(695, 543, "EAU  65 - 80", NERO.in(1), false), scritta(695, 550, "HUILE 4 - 6", NERO.in(1), false), scritta(695, 557, "MAX 2100 T", ROSSO.in(3), false);
    } else for (int x : {164, 236, 356, 462, 640, 724, 796}) vite(x, static_cast<int>(bordo(x) + rotolo) + 9, OCRA);
    for (int x : {158, 802}) vite(x, 534, OCRA);
    // la targa della ditta, e il cartellino coi tempi del motore
    if (!tredici) {
    lastra(424, 418, 494, 432, OCRA, 0.62, 0.22), scritta(459, 421, "S.P.A.D.", NERO.in(0), true);
    lastra(626, 526, 712, 551, BIANCO, 0.72, 0.10);
    scritta(669, 529, "EAU  65 - 80", NERO.in(1), false), scritta(669, 536, "HUILE 4 - 6", NERO.in(1), false), scritta(669, 543, "MAX 1500 T", ROSSO.in(3), false);
    }
    // le due squadre che tengono la tavola ai longheroni
    for (int l : {-1, 1})
        for (int j = 0; j < 46; ++j)
            for (int i = 0; i < 46 - j; ++i) {
                const int x = CX + l * (MEZZA - 6 - i), y = 552 + j;
                metti(x, y, tono(LEGNO, 0.46 + (i > 43 - j ? 0.22 : 0.0) + 0.12 * (trama(x * 0.1, y * 0.4, 606, 2) - 0.5) - 0.004 * j, x, y));
            }
    // sul fianco sinistro il settore d'ottone della leva delle persiane
    for (int y = 588; y < 668; ++y)
        for (int x = 226; x < 312; ++x) {
            const double d = std::hypot(x - 268, y - 664), a = std::atan2(x - 268.0, 664.0 - y);
            if (d > 58 && d < 70 && std::abs(a) < 0.62) metti(x, y, tono(OCRA, 0.62 - 0.02 * (d - 58) + (std::abs(std::remainder(a, 0.31)) < 0.022 ? -0.35 : 0.0) + (d < 59.4 ? 0.2 : 0.0), x, y));
        }
}

void Cabina::quadro_spad(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(9)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const GIRI[]{"0", "2", "4", "6", "8", "10", "12", "14", "16", "18", "20"};
    static const char* const GIRI24[]{"0", "2", "4", "6", "8", "10", "12", "14", "16", "18", "20", "22", "24"};
    const bool t13 = spad13_;
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", "6", nullptr};
    static const char* const ARIA[]{"0", "1", "2", "3"};
    static const char* const OLIO[]{"0", "2", "4", "6", "8"};
    static const char* const BENZ[]{"0", "", "1/2", "", "1"};
    static const char* const ACQUA_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size()), rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0, corsa = v.comandi.pompa ? 13 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0;
    const int xb_ = t13 ? 198 : 186, xo = t13 ? 262 : 251;
    Q(0, xb_, 482, 20, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012), targhetta(xb_, 509, "ESSENCE");
    {   // l'orologio nella sua custodia nera
        const double ora = 9.4 + v.tempo / 3600, cx = xo + dx, cy = 472 + dy;
        plastica(p, {{cx, cy, 27, cx, cy, 27, -20, NERO, 0.02, 0.4}, {cx, cy - 26, 5, cx, cy - 31, 4, -10, NERO, 0.05, 0.5}}, luce);
        Q(3, xo, 472, 17, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) {
            const double g = std::fmod(ora, 1.0) * 2 * PI;
            segmento(t, cx, cy, cx + std::sin(g) * 13, cy - std::cos(g) * 13, 0.8, 0.5, NERO.in(0));
        }
    }
    Q(4, 316, 480, 20, {false, -120, 120, 3, 2, ARIA, nullptr, OCRA}, aria / 0.30, 0.01), targhetta(316, 507, "AIR");
    if (t13) {
        Q(1, 694, 479, 43, {false, -145, 145, 12, 4, GIRI24, "TACHYMETRE", OCRA}, giri / 2400, scossa);
        Q(2, 384, 484, 37, {false, 0, -360, 7, 5, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 7000, 0.0, 0.995));
        Q(6, 562, 474, 20, {false, -130, 130, 4, 5, ACQUA_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(562, 499, "EAU");
        Q(5, 609, 477, 20, {false, -120, 120, 4, 2, OLIO, nullptr, OCRA}, m.olio_p / 4.0, 0.02 + 0.05 * m.batte), targhetta(609, 502, "HUILE");
    } else {
    Q(1, 400, 486, 43, {false, -145, 145, 10, 4, GIRI, "TACHYMETRE", OCRA}, giri / 2000, scossa);
    Q(2, 672, 482, 37, {false, 0, -360, 7, 5, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 7000, 0.0, 0.995));
    Q(6, 744, 480, 23, {false, -130, 130, 4, 5, ACQUA_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(744, 510, "EAU");
    Q(5, 795, 492, 18, {false, -120, 120, 4, 2, OLIO, nullptr, OCRA}, m.olio_p / 4.0, 0.02 + 0.05 * m.batte), targhetta(795, 517, "HUILE");
    }
    const int xl = t13 ? 480 : 560;
    {   // la livella: un tubo di vetro ad arco, con la bolla
        const double pende = std::clamp(v.beta * 1.6 + 0.02 * std::sin(v.tempo * 7.3) * std::min(1.0, m.giri / 60), -0.30, 0.30);
        for (int y = 456; y < 480; ++y)
            for (int x = xl - 52; x <= xl + 52; ++x) {
                const double d = std::hypot(x - xl, y - 621) - 155, a = std::atan2(static_cast<double>(x - xl), 621.0 - y);
                const int X = x + dx, Y = y + dy;
                if (std::abs(d) > 7 || std::abs(a) > 0.32 || X < 0 || Y < 0 || X >= W || Y >= H) continue;
                std::uint8_t c = std::abs(d) > 4.8 || std::abs(a) > 0.30 ? tono(OCRA, 0.62 - 0.05 * d, X, Y) : tono(PRATO, 0.62 - 0.05 * d, X, Y);
                if (std::abs(d) <= 4.8 && std::hypot((a - pende) * 155 / 9.0, d / 4.2) < 1) c = d < -1 ? NUBE.in(11) : NUBE.in(8);
                if (std::abs(d) <= 4.8 && std::abs(std::abs(a) - 0.075) < 0.004) c = NERO.in(1);
                t.pixel(X, Y, c);
            }
    }
    auto chiave = [&](int x, int y, double g, const char* su, const char* sinistra, const char* destra) {      // un rubinetto d'ottone sul suo settore inciso
        const double X = x + dx, Y = y + dy;
        for (int j = -17; j <= 3; ++j)
            for (int i = -17; i <= 17; ++i) {
                const int a = static_cast<int>(X) + i, b = static_cast<int>(Y) + j;
                if (std::hypot(i, j) > 17 || a < 0 || b < 0 || a >= W || b >= H) continue;
                t.pixel(a, b, tono(METALLO, 0.66 - 0.012 * (i + j) + (std::hypot(i, j) > 15.8 ? -0.25 : 0.0), a, b));
            }
        if (su) targhetta(x, y - 25, su);
        targhetta(x - 14, y + 7, sinistra), targhetta(x + 14, y + 7, destra);
        f.push_back({X, Y, 6, X, Y, 6, 0, OCRA, 0, 0.8}), f.push_back({X, Y, 3.2, X + 17 * std::sin(g), Y - 17 * std::cos(g), 2.6, 7, OCRA, 0.08, 0.8});
    };
    const bool c_e = nsb && v.parti[S(v.serbatoi[0].parte)].attiva;
    chiave(290, 538, !v.comandi.benzina ? 0.0 : rub == 0 ? -1.0 : 1.0, nullptr, "BAS", "HAUT");      // da quale serbatoio
    chiave(t13 ? 586 : 505, t13 ? 532 : 516, !v.comandi.pompa ? -1.0 : 1.0, nullptr, "MOT", "MAIN");                         // l'aria: dalla pompa del motore, o a mano
    {   // l'interruttore dei magneti: un disco d'ottone con la sua levetta
        const int xm = t13 ? 790 : 752, ym = t13 ? 500 : 536;
        const double x = xm + dx, y = ym + dy, g = v.comandi.contatto ? (m.magneti[0] && m.magneti[1] ? 0.9 : m.magneti[0] ? -0.3 : 0.3) : -0.9;
        f.push_back({x, y, 13, x, y, 13, 0, OCRA, -0.04, 0.8}), f.push_back({x - 4 * std::sin(g), y + 4 * std::cos(g), 3.0, x + 13 * std::sin(g), y - 13 * std::cos(g), 2.6, 11, METALLO, 0.05, 0.9});
        targhetta(xm - 19, ym - 16, "0"), targhetta(xm - 5, ym - 20, "1"), targhetta(xm + 5, ym - 20, "2"), targhetta(xm + 19, ym - 16, "D");
    }
    {   // la leva delle persiane: avanti sono aperte
        const double g = misto(0.52, -0.52, v.persiana), x = 268.0 + dx, y = 664.0 + dy;
        f.push_back({x, y, 7, x, y, 7, 0, METALLO, -0.10, 0.5}), f.push_back({x, y, 3.4, x + 74 * std::sin(g), y - 74 * std::cos(g), 2.8, 6, METALLO, 0.04, 0.8}), f.push_back({x + 74 * std::sin(g), y - 74 * std::cos(g), 7, x + 74 * std::sin(g), y - 74 * std::cos(g), 7, 10, LEGNO, 0.05, 0.6});
        targhetta(232, 580, "OUV"), targhetta(305, 580, "FER"), targhetta(268, 676, "VOLETS", BIANCO.in(6));
    }
    if (c_e) {   // la maniglia rossa che butta il serbatoio [che ci fosse una maniglia, e dove, è S: che il serbatoio si buttasse è F]
        const double x = 700.0 + dx, y = 626.0 + dy;
        f.push_back({x, y - 40, 3, x, y - 8, 3, 0, METALLO, -0.05, 0.7}), f.push_back({x - 13, y, 4.6, x + 13, y, 4.6, 6, ROSSO, 0.05, 0.6}), f.push_back({x - 12, y, 3, x, y - 11, 3, 4, METALLO, 0.05, 0.7}), f.push_back({x + 12, y, 3, x, y - 11, 3, 4, METALLO, 0.05, 0.7});
        targhetta(700, 638, "RESERVOIR", BIANCO.in(6));
    }
    bussola(t, v, 858 + dx, 520 + dy, 25);
    const double px = 180 + dx, py = 650 + dy;       // la pompa a mano, come sull'altro caccia italiano: la mano la trova allo stesso posto
    f.push_back({px, py + 22, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
    f.push_back({109.0 + dx, 532.0 + dy, 22, 109.0 + dx, 532.0 + dy, 22, -18, OCRA, -0.10, 0.5}), targhetta(110, 562, "GAZ  AIR", BIANCO.in(6));
}

}  // namespace kots
