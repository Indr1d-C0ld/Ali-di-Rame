// Il posto di pilotaggio del Caproni Ca.3: due sedili affiancati, due volantini su colonne inclinate con la catena in vista, i rubinetti sui tubi e la bombola
// dell'aria per terra [foto dell'esemplare di Dayton in restauro]. Strumenti sicuri: bussola, contagiri, manometro della benzina [F A1]. La tavola che li porta,
// gli altri quadranti e il posto di ciascuno sono una stima [S]: lamiera d'alluminio lavorata a cerchietti, come gli schienali originali.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZO = 715, MEZZA = 396, FONDO_TAVOLA = 536;      // la tavola sta a cavallo dei due piloti: sullo schermo, a destra di chi siede a sinistra
constexpr double Y2 = -0.25;                                     // la mezzeria della navicella, vista dal sedile sinistro
// La lamiera tornita a cerchietti: spazzolate a ventaglio, una sull'altra
double cerchietti(double x, double y, double passo) {
    const double R = 0.72 * passo;
    for (int j = 1; j >= -1; --j)
        for (int i = 1; i >= -1; --i) {
            const double cx = (std::floor(x / passo) + i + 0.5) * passo, cy = (std::floor(y / passo) + j + 0.5) * passo, dx = x - cx, dy = y - cy, d = std::hypot(dx, dy);
            if (d > R) continue;
            return 0.17 * std::cos(2 * std::atan2(dy, dx) + 0.9) + (d > 0.86 * R ? -0.07 : 0.0) + 0.05 * std::cos(d * 9 / passo);
        }
    return 0;
}
}  // namespace

void Cabina::dipingi_trimotore() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double SIN = 0.34, DES = -0.84, BASSO = 0.78, AVANTI = 0.95, ROTOLO = 16;
    a_fette(CH - 330, 12, [&](int da, int a) {
        for (int y = 330 + da; y < 330 + a; ++y)
            for (int x = -mx_; x < W + md_; ++x) {
                const double b = bordo(x), pend = bordo(x + 1) - b, q = (y - b) / std::sqrt(1 + pend * pend);
                if (y < b) continue;
                if (q < ROTOLO) {                      // il rotolo di cuoio bruno, cucito
                    const double m = ROTOLO / 2, n = (q - m) / m, giro = x + 0.6 * y;
                    double l = 0.34 + 0.52 * std::sqrt(std::max(0.0, 1 - n * n)) * (0.55 - 0.45 * n) + (std::abs(std::remainder(giro, 47.0)) < 1.0 ? -0.15 : 0.12 * (trama(giro * 0.09, q * 0.12, 5, 3) - 0.5));
                    metti(x, y, q > 12 && q < 14 && static_cast<int>(giro + 4000) % 7 < 4 ? TELA.in(6) : tono(CUOIO, std::clamp(l, 0.02, 0.98), x, y));
                    continue;
                }
                const double vy = -(x - CX) / 520.0, vz = -(y - 208) / 520.0;
                const double tw = (vy > 0 ? SIN : DES) / (std::abs(vy) < 1e-6 ? 1e-6 : vy), tf = BASSO / std::max(1e-6, -vz);
                double t = std::min({tw, tf, AVANTI});
                V3 P{t, t * vy, t * vz};
                double l, luce = 0.94 - 0.40 * std::clamp((P.x - 0.30) / 0.75, 0.0, 1.0) - 0.32 * std::pow(std::clamp(-P.z / BASSO, 0.0, 1.0), 2);
                Rampa r = COMPENSATO;
                const double angolo = std::min({std::abs(P.y - SIN), std::abs(P.y - DES), std::abs(P.z + BASSO)});
                if (t < AVANTI) luce -= 0.20 * std::exp(-angolo / 0.05) * (t == tf ? 1 : 0.6) + 0.20 * std::exp(-(AVANTI - P.x) / 0.10);
                luce -= 0.34 * std::exp(-(q - ROTOLO) / 13.0);
                auto fianco = [&](V3 p, double lato) {           // compensato lucido su un'ossatura di frassino, con le crociere di filo
                    r = COMPENSATO, l = 0.64 + 0.18 * (trama(p.x * 8, p.z * 100 + (lato > 0 ? 40 : 0), 161, 3) - 0.5);
                    const double passo = 0.44, m = std::abs(std::remainder(p.x - 0.14, passo)), cx = std::remainder(p.x - 0.14 - passo / 2, passo) / (passo / 2), cz = (p.z + 0.46) / 0.25;
                    if (std::abs(cz) < 0.96)
                        for (double s : {-1.0, 1.0}) {
                            const double c = std::abs(cx * s - cz) * 0.17;
                            if (c < 0.0030) r = METALLO, l = 0.74;
                            else if (std::abs(cx * s - cz + 0.09) * 0.17 < 0.004) l -= 0.14;
                        }
                    for (double zc : {-0.21, -0.72}) {
                        const double c = p.z - zc;
                        if (std::abs(c) < 0.020) r = LEGNO, l = 0.86 + 10 * c + 0.14 * (trama(p.x * 16, p.z * 190, 163, 2) - 0.5);
                        else if (c < 0 && c > -0.038) l -= 0.24;
                    }
                    if (m < 0.017 && p.z < -0.22) r = LEGNO, l = 0.84 - 12 * m + 0.12 * (trama(p.x * 190, p.z * 16, 164, 2) - 0.5);
                    else if (m < 0.029 && r.base == COMPENSATO.base) l -= 0.18;
                    if (m < 0.036 && (std::abs(p.z + 0.21) < 0.034 || std::abs(p.z + 0.72) < 0.034)) r = METALLO, l = 0.62 - 6 * m + (std::hypot(m - 0.020, std::abs(p.z + 0.465) - 0.255) < 0.005 ? 0.25 : 0.0);
                };
                auto pavimento = [&](V3 p) {                     // tavole per il lungo, consumate davanti alle due pedaliere
                    const double fessura = std::abs(std::remainder(p.y, 0.105));
                    r = LEGNO, l = 0.62 + 0.24 * (trama(p.x * 7, p.y * 80, 165, 3) - 0.5) - (fessura < 0.003 ? 0.35 : 0.0) + 0.12 * (trama(p.x * 9, p.y * 9, 167, 2) - 0.5);
                    for (double c : {0.0, 2 * Y2})
                        if (p.x > 0.52 && p.x < 0.78 && std::abs(std::abs(p.y - c) - 0.125) < 0.052) r = METALLO, l = 0.60 + 0.25 * (trama(p.x * 26, p.y * 90, 166, 2) - 0.5) + (p.x < 0.527 ? 0.2 : 0.0);
                };
                if (t == tw) fianco(P, vy);
                else if (t == tf) pavimento(P);
                else {                                           // davanti: una paratia col passaggio per andare a prua, carponi, fra le due pedaliere
                    const double e = std::pow(std::pow(std::abs(P.y - Y2) / 0.215, 4) + std::pow(std::max(0.0, P.z + 0.62) / 0.26, 4), 0.25);
                    if (e < 1) {                                 // di là: il fondo della prua, con la luce che scende dall'apertura del mitragliere
                        const double ts = std::min({((vy > 0 ? 0.14 : -0.64)) / (std::abs(vy) < 1e-6 ? 1e-6 : vy), tf, 2.05});
                        P = {ts, ts * vy, ts * vz};
                        if (ts == tf) pavimento(P);
                        else if (ts < 2.05) fianco(P, vy);
                        else r = COMPENSATO, l = 0.55 + 0.16 * (trama(P.y * 6, P.z * 50, 168, 3) - 0.5);
                        luce = 0.34 + 0.46 * std::exp(-std::pow((P.x - 1.45) / 0.34, 2)) * (ts == tf ? 1.0 : 0.6) - 0.20 * liscio(0.86, 1.0, e);
                    } else {
                        r = COMPENSATO, l = 0.60 + 0.18 * (trama(P.y * 5, P.z * 60, 169, 3) - 0.5);
                        if (e < 1.10) r = LEGNO, l = 0.86 - 2.2 * std::abs(e - 1.05);
                        else if (e < 1.15) l -= 0.18;
                        else if (std::abs(std::remainder(P.y - Y2, 0.36)) < 0.014) r = LEGNO, l = 0.80;
                        else if (std::hypot(std::remainder(P.y, 0.05), std::abs(e - 1.19) * 0.2) < 0.004) l -= 0.3;
                        luce -= 0.14 * std::exp(-angolo / 0.06);
                    }
                }
                metti(x, y, tono(r, std::clamp(l * std::max(0.12, luce), 0.0, 0.97), x, y));
            }
    });
    auto forme = [&](const std::vector<Capsula>& c, double luce) { modella(c, luce, -mx_, 0, W + md_, CH, metti); };
    auto proietta = [](V3 p) { return std::pair{CX - 520 * p.y / p.x, 208 - 520 * p.z / p.x}; };
    auto tubo = [&](V3 a, V3 b, double ra, Rampa r, double alb, double lucido, double z = 0) {
        const auto [x0, y0] = proietta(a);
        const auto [x1, y1] = proietta(b);
        return Capsula{x0, y0, 520 * ra / a.x, x1, y1, 520 * ra / b.x, z, r, alb, lucido};
    };
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    // per terra, fra i due: la bombola dell'aria nelle sue reggette e i tubi della benzina che vanno ai tre motori
    std::vector<Capsula> f;
    f.push_back(tubo({0.86, Y2 - 0.075, -0.71}, {0.46, Y2 - 0.075, -0.71}, 0.060, VERDE, -0.16, 0.5, -30));
    for (double x : {0.78, 0.56}) f.push_back(tubo({x, Y2 - 0.020, -0.650}, {x, Y2 - 0.125, -0.650}, 0.010, METALLO, 0.0, 0.6, 24));
    for (int k = 0; k < 3; ++k) f.push_back(tubo({0.92, Y2 + 0.045 + 0.032 * k, -0.755}, {0.42, Y2 + 0.045 + 0.032 * k, -0.755}, 0.0085, OCRA, -0.05, 0.8, 4));
    forme(f, 0.70), f.clear();
    // la mensola fra i due sedili: una cassetta di compensato che porta i rubinetti e il settore delle manette
    for (int y = 548; y < 900; ++y)
        for (int x = MEZZO - 36; x < MEZZO + 118; ++x) {
            const double sin_ = MEZZO - 26 + 0.07 * (y - 548), des = MEZZO + 66 + 0.14 * (y - 548), k = (x - sin_) / (des - sin_);
            if (k < 0 || k > 1) { if (k > 1 && k < 1.10 && ret(x, y) > (k - 1) * 10) metti(x, y, NERO.in(0)); continue; }
            double l = 0.56 + 0.16 * (trama(x * 0.03, y * 0.4, 171, 3) - 0.5) - 0.12 * k - 0.0006 * (y - 548);
            if (x - sin_ < 2) l += 0.20;
            if (std::abs(k - 0.04) < 0.008 || std::abs(k - 0.96) < 0.008) l -= 0.12;
            metti(x, y, tono(LEGNO, std::clamp(l, 0.04, 0.95), x, y));
        }
    // la tavola: una lamiera sola da fianco a fianco, con due incavi per le colonne
    auto sotto = [&](double x) {
        double q = FONDO_TAVOLA - 22 * liscio(MEZZA - 90, MEZZA, std::abs(x - MEZZO));
        for (double c : {480.0, 950.0}) if (const double d = std::abs(x - c); d < 70) q -= 26 * (1 - (d / 70) * (d / 70));
        return q;
    };
    for (int y = static_cast<int>(cima_); y < FONDO_TAVOLA + 18; ++y)
        for (int x = MEZZO - MEZZA; x <= MEZZO + MEZZA; ++x) {
            const double q = y - bordo(x) - ROTOLO, s = sotto(x);
            if (q < 0) continue;
            if (y > s) {
                if (y < s + 16 && ret(x, y) > (y - s) / 16) metti(x, y, NERO.in(0));
                continue;
            }
            double l = 0.52 + cerchietti(x + 0.5, y + 0.5, 13) + 0.10 * (trama(x * 0.012, y * 0.02, 173, 2) - 0.5) - 0.26 * std::exp(-q / 8.0) - 0.10 * (y - 420) / 120.0;
            if (y > s - 2) l = 0.86;
            else if (y > s - 4) l -= 0.14;
            if (std::min(x - (MEZZO - MEZZA), MEZZO + MEZZA - x) < 3) l -= 0.18;
            metti(x, y, tono(METALLO, std::clamp(l, 0.04, 0.95), x, y));
        }
    for (int k = -4; k <= 4; ++k) vite(MEZZO + k * 94, static_cast<int>(bordo(MEZZO + k * 94)) + static_cast<int>(ROTOLO) + 8, OCRA);
    {
        static Tela prova;
        const char* q = "CAPRONI  MILANO";
        const int w = targhetta_.misura(q) + 14, x0 = 1018 - w / 2, y0 = 498;
        for (int y = 0; y <= 15; ++y)
            for (int x = 0; x <= w; ++x) metti(x0 + x, y0 + y, tono(OCRA, 0.62 + (x == 0 || y == 0 ? 0.2 : x == w || y == 15 ? -0.2 : 0.0) + 0.1 * (trama(x * 0.04, y * 0.3, 175, 2) - 0.5), x, y));
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        targhetta_.disegna(prova, 1, 1, q, NERO.in(0));
        for (int j = 0; j < 14; ++j)
            for (int i = 0; i < w; ++i)
                if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(x0 + 6 + i, y0 + 3 + j, k);
    }
}

// Le lancette e le leve: i tre motori hanno ciascuno il suo contagiri, il suo termometro, il suo manometro; il primo è quello di mezzo
void Cabina::quadro_trimotore(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    static const char* const GIRI[]{"4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", nullptr};
    static const char* const ARIA[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const LITRI[]{"0", "1", "2", "3", "4"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    static constexpr const char* NOME[]{"C", "S", "D"};
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = NERO.in(0)) { piccole(t, x + dx, y + dy, q, c); };
    double kg = 0, tutta = 0, aria = 0;
    for (const auto& s : v.serbatoi) kg += s.kg, tutta += s.capienza, aria = std::max(aria, s.aria);
    const double ora = 9.4 + v.tempo / 3600;
    Q(3, 352, 444, 20, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
    if (!v.quadro_rotto[3]) {
        const double g = std::fmod(ora, 1.0) * 2 * PI;
        segmento(t, 352 + dx, 444 + dy, 352 + dx + std::sin(g) * 15.6, 444 + dy - std::cos(g) * 15.6, 0.8, 0.5, NERO.in(0));
    }
    Q(2, 428, 456, 33, {false, 0, -360, 5, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 5000, 0.0, 0.995));
    static constexpr int POSTO[3]{1, 0, 2}, GI[3]{1, 7, 8}, AC[3]{6, 11, 12}, OL[3]{5, 9, 10};      // dove sta ciascuno, da sinistra; e il numero del suo quadrante
    for (int n = 0; n < v.quanti_motori(); ++n) {
        const Motore& m = v.motore_n(n);
        const int x = 520 + 70 * POSTO[n], xp = 786 + 43 * POSTO[n];
        const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
        Q(GI[n], x, 448, 30, {true, -130, 130, 6, 2, GIRI, NOME[n], OCRA}, (giri - 400) / 1200, scossa);
        Q(AC[n], xp, 434, 16, {false, -130, 130, 4, 2, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004);
        Q(OL[n], xp, 480, 16, {false, -120, 120, 3, 2, ARIA, nullptr, METALLO}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte);
        
        const bool da = v.comandi.contatto && !v.comandi.escluso[S(n)];                                                     // l'interruttore del magnete, sotto il suo contagiri: su, contatto
        const double X = x + 24.0 + dx, Y = 497.0 + dy, su = da ? -9 : 8;
        f.push_back({X, Y, 7, X, Y, 7, 0, NERO, 0.10, 0.5}), f.push_back({X, Y, 2.6, X, Y + su, 2.2, 6, METALLO, 0.08, 0.9}), f.push_back({X, Y + su, 3.6, X, Y + su, 3.6, 9, da ? ROSSO : OCRA, 0.05, 0.7});
        const double kx = MEZZO + 6 + 34 * POSTO[n] + dx, ky = 774 + dy, g = v.comandi.benzina && !v.comandi.escluso[S(n)] ? 0.0 : PI / 2;      // i rubinetti della benzina: la chiave in fila col tubo dà, di traverso chiude
        f.push_back({kx, ky - 40, 5, kx, ky + 40, 5, 0, OCRA, -0.06, 0.7}), f.push_back({kx, ky, 11, kx, ky, 11, 1, OCRA, 0.0, 0.8});
        f.push_back({kx - 14 * std::sin(g), ky - 14 * std::cos(g), 4, kx + 14 * std::sin(g), ky + 14 * std::cos(g), 4, 12, OCRA, 0.10, 0.9});
        targhetta(MEZZO + 6 + 34 * POSTO[n], 824, NOME[n], BIANCO.in(6));
    }
    Q(0, 722, 434, 19, {false, -120, 120, 4, 2, LITRI, nullptr, OCRA}, kg / 0.72 / 400, 0.012);
    Q(4, 940, 446, 21, {false, -110, 110, 3, 2, ARIA, nullptr, OCRA}, aria / 0.30, 0.010);
    targhetta(352, 471, "ORE"), targhetta(829, 455, "S   ACQUA   D"), targhetta(829, 502, "S    OLIO    D"), targhetta(940, 475, "PRESSIONE");
    for (int k = 0; k < v.scheda().bombe.quante; ++k) {      // una levetta per bomba, su due file: su, è ancora appesa
        const int riga = v.scheda().bombe.quante > 10 ? 6 : 5;
        const double x = 352 + (k % riga - 0.5 * (riga - 1)) * (riga > 5 ? 10.0 : 12.0) + dx, y = 489.0 + 23 * (k / riga) + dy, su = k < v.bombe ? -8 : 5;
        f.push_back({x, y, 4.0, x, y, 4.0, 0, METALLO, -0.16, 0.4}), f.push_back({x, y, 1.8, x, y + su, 1.5, 4, METALLO, 0.06, 0.8}), f.push_back({x, y + su, 2.7, x, y + su * 1.1, 2.7, 6, su < 0 ? ROSSO : OCRA, 0.05, 0.6});
    }
    targhetta(396, 499, "BOMBE");
    // la bussola in mezzo, su una staffa: la leggono in due
    f.push_back({MEZZO + 1.0 + dx, 505.0 + dy, 33, MEZZO + 1.0 + dx, 509.0 + dy, 33, -20, METALLO, -0.18, 0.5});
    for (double s : {-1.0, 1.0}) f.push_back({MEZZO + 1.0 + 36 * s + dx, 492.0 + dy, 3, MEZZO + 1.0 + 34 * s + dx, 510.0 + dy, 3, 14, OCRA, 0.0, 0.8});
    plastica(p, f, luce), f.clear();
    bussola(t, v, MEZZO + 1 + dx, 505 + dy, 28);
    // la pompa a mano, a sinistra, per quando il compressore non ce la fa
    const double px = 180.0 + dx, py = 650.0 + dy, corsa = v.comandi.pompa ? 13 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0;
    f.push_back({px, py + 22, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
    targhetta(180, 690, "ARIA", BIANCO.in(6));
}

}  // namespace kots
