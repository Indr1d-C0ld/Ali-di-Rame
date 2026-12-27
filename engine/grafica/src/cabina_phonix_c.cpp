// Il posto di pilotaggio del Phönix C.I. Fotografie della tavola non ne abbiamo trovate: è una ricostruzione dichiarata [S]. Dalle fonti vengono quello che c'era (una sola arma nel cofano,
// il serbatoio a caduta sull'ala destra, la bussola nel guscio sul fianco destro, le bombe sotto le ali) e la mano della ditta, che qui è la stessa del D.I: frassino e ottone. Dossier 27.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 338;
constexpr double GRANDE = 152, ALTA = 446;      // i due quadranti maggiori: ognuno sulla sua borchia, uno per parte
double fondo_tavola(double x) {        // un arco solo in mezzo, per la colonna del volantino, e due spalle basse
    const double d = std::abs(x - CX);
    return 519 - 26 * std::pow(std::max(0.0, 1 - std::pow(d / 62, 2)), 0.5) - 24 * liscio(262, 330, d);
}
}  // namespace

void Cabina::dipingi_phonix_c() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 19;
    for (int y = static_cast<int>(cima_); y < 560; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double q = y - bordo(x) - rotolo, sotto = fondo_tavola(x), lato = MEZZA - std::abs(x - CX);
            if (q < 0) continue;
            if (y > sotto) {
                if (y < sotto + 17 && ret(x, y) > (y - sotto) / 17) metti(x, y, NERO.in(0));
                continue;
            }
            const double e = std::min(sotto - y, lato), borchia = std::hypot(std::abs(x - CX) - GRANDE, y - ALTA);
            if (e < 5) {               // il bordo d'ottone, ribattuto, come sul D.I
                const double n = (e - 2.3) / 2.3, k = 0.42 + 0.34 * std::sqrt(std::max(0.0, 1 - n * n)) + 0.16 * n;
                metti(x, y, std::fmod(x + 700.0, 23.0) < 2.2 && e > 1.4 && e < 3.6 ? OCRA.in(9) : tono(OCRA, k, x, y));
                continue;
            }
            const double v = trama(x * 0.010, y * 0.08, 631, 3), fibra = trama(x * 0.07, y * 0.9, 632, 2) - 0.5;
            double l = 0.62 + 0.11 * std::sin((y + 30 * v) * 0.50) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 633, 2)) + 0.15 * fibra;
            l -= 0.28 * std::exp(-q / 9.0) + 0.10 * (y - 420) / 100.0 + (e < 9 ? 0.16 : 0.0);
            if (borchia < 56) {        // un disco di legno più scuro, riportato: l'orlo prende luce in alto a sinistra
                const double g = ((std::abs(x - CX) - GRANDE) * (x < CX ? -1 : 1) + (y - ALTA)) / std::max(1.0, borchia);
                l = 0.70 * l - 0.10 - (borchia > 53 ? 0.24 * g : 0.0);
            } else if (borchia < 60 && y > ALTA - 10) l -= 0.20 * (60 - borchia) / 4;
            metti(x, y, tono(LEGNO, std::clamp(l, 0.04, 0.97), x, y));
        }
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, METALLO.in(i == j ? 1 : std::clamp(6 - (i + j) / 2, 0, METALLO.gradini - 1)));
    };
    for (int x : {CX - 310, CX - 228, CX - 52, CX + 52, CX + 228, CX + 310}) vite(x, static_cast<int>(bordo(x) + rotolo) + 9);
    static Tela prova;                 // la targa: ditta, serie e matricola
    const char* const ditta = "PHOENIX  WIEN  121";
    const int w = targhetta_.misura(ditta) + 12, tx = CX + 152, ty = 497;
    for (int y = ty; y <= ty + 14; ++y)
        for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
            const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
            metti(x, y, tono(METALLO, std::clamp(0.60 + 0.10 * (trama(x * 0.035, y * 0.31, 634, 3) - 0.5) + (e == 0 ? (x == tx - w / 2 || y == ty ? 0.22 : -0.22) : 0.0), 0.02, 0.98), x, y));
        }
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, ditta, NERO.in(0));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 6 + i, ty + 3 + j - 1, k);
}

void Cabina::quadro_phonix_c(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(9)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const GIRI[]{"0", "2", "4", "6", "8", "10", "12", "14", "16", "18"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", "6", "7", "8"};
    static const char* const ATM[]{"0", "1", "2", "3", "4", "5"};
    static const char* const OEL[]{"0", "1", "2", "3"};
    static const char* const LIT[]{"0", "", "60", "", "120"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size()), G = static_cast<int>(GRANDE), A = static_cast<int>(ALTA);
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0, alto = nsb > 1 ? v.serbatoi[1].kg / v.serbatoi[1].capienza : 0;
    Q(1, CX - G, A, 43, {true, -150, 150, 9, 4, GIRI, "X100", METALLO}, giri / 1800, scossa);
    Q(2, CX + G, A, 43, {false, -160, 160, 8, 5, QUOTA, nullptr, METALLO}, v.pos.z / 8000), targhetta(CX + G, A + 14, "KM", NERO.in(3));
    Q(6, CX, 418, 27, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX, 453, "WASSER");
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + 70.0 + dx, cy = 462.0 + dy;
        Q(3, CX + 70, 462, 20, {true, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 16, cy - std::cos(g) * 16, 0.8, 0.5, BIANCO.in(7));
    }
    Q(5, CX - 238, 462, 20, {false, -60, 60, 3, 2, OEL, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX - 238, 488, "OEL");
    Q(4, CX - 292, 472, 20, {false, -130, 130, 5, 2, ATM, nullptr, OCRA}, aria / 0.50, 0.008), targhetta(CX - 292, 498, "LUFT");
    Q(0, CX + 238, 462, 20, {false, -120, 120, 4, 2, LIT, nullptr, METALLO}, livello, 0.01), targhetta(CX + 238, 488, "BENZIN");
    {   // il tubo di vetro del serbatoio a caduta, che sta sull'ala da questa parte
        const bool c_e = nsb > 1 && v.parti[S(v.serbatoi[1].parte)].attiva;
        const double onda = 1.2 * std::sin(v.tempo * 11) * std::min(1.0, m.giri / 60), pieno = c_e ? 20 - 40 * alto + onda : 99;
        const int x = CX + 290 + dx, y = 466 + dy;
        for (int j = -26; j <= 26; ++j)
            for (int i = -6; i <= 6; ++i) {
                if (x + i < 0 || y + j < 0 || x + i >= W || y + j >= H) continue;
                std::uint8_t c;
                if (std::abs(j) > 21) c = tono(OCRA, 0.66 - 0.05 * i, x + i, y + j);
                else if (std::abs(i) == 6) c = tono(OCRA, i < 0 ? 0.75 : 0.35, x + i, y + j);
                else if (std::abs(i) > 3) c = NERO.in(0);
                else c = i == -2 ? NUBE.in(11) : j > pieno ? tono(ROSSO, (j < pieno + 1.5 ? 0.80 : 0.52) - 0.05 * i, x + i, y + j) : tono(GRIGIOAZZURRO, 0.70 - 0.04 * i, x + i, y + j);
                if (std::abs(i) == 6 && std::abs(j) < 21 && (j + 20) % 10 == 0) c = NERO.in(0);
                t.pixel(x + i, y + j, c);
            }
        targhetta(CX + 290, 496, "FALLB");
    }
    if (v.scheda().bombe.quante > 0) targhetta(CX + 246, 570, "BOMBEN"), levette(f, v, CX + 246.0 + dx, 552.0 + dy, 15);       // sulla fiancata destra, accanto al gas
    // la mitragliatrice è sotto il cofano, a sinistra: di qui le si tira solo l'otturatore, col cavo
    const double tira = !v.armi.empty() && v.armi[0].inceppata && v.armi[0].mani > 0 ? 12 * std::abs(std::sin(v.tempo * 6)) : 0, lx = CX - 72.0 + dx, ly = 456.0 + dy + tira;
    targhetta(CX - 72, 433, "M.G."), f.push_back({lx, 448.0 + dy, 5.5, lx, 448.0 + dy, 5.5, 0, METALLO, -0.14, 0.5}), f.push_back({lx, 448.0 + dy, 1.6, lx, ly + 4, 1.6, 4, METALLO, 0.10, 0.8}), f.push_back({lx - 9, ly + 5, 3.4, lx + 9, ly + 5, 3.4, 8, LEGNO, 0.04, 0.6});
    (void)luce;
}

}  // namespace kots
