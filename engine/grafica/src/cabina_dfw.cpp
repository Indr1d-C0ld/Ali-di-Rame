// Il posto di pilotaggio del DFW C.V. Della tavola le fonti dicono il legno naturale e il metallo dipinto di giallo-bruno chiaro [F, dossier 46]; della fotografia del cruscotto di un aereo della FA 2
// sappiamo che esiste, non che cosa mostra. Quali strumenti e dove è quindi una ricostruzione dichiarata [S]: quadranti tedeschi, neri e bianchi, su una mensola di lamiera. A sinistra la leva dell'artiglio.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 352, MENSOLA = 240;
double sotto_tavola(double d) { return 524 - 34 * std::sqrt(std::max(0.0, 1 - std::pow(d / 66, 2))) - 20 * liscio(262, 344, d); }
double cima_mensola(double d) { return 430 + 0.00040 * d * d; }
}  // namespace

void Cabina::dipingi_dfw() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 19;
    for (int y = static_cast<int>(cima_); y < 556; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_tavola(d), lato = MEZZA - d;
            if (q < 0) continue;
            if (y > sotto) {
                if (y < sotto + 16 && ret(x, y) > (y - sotto) / 16) metti(x, y, NERO.in(0));
                continue;
            }
            const double e = std::min({y - cima_mensola(d), sotto - 10 - y, MENSOLA - d});        // la mensola di lamiera, dipinta di giallo-bruno
            if (e > 0) {
                double l = 0.60 + 0.10 * (trama(x * 0.02, y * 0.05, 1061, 3) - 0.5) - 0.0016 * (y - 440) - 0.26 * std::exp(-q / 9.0);
                if (e < 2) l += y < cima_mensola(d) + 2 ? 0.20 : -0.18;
                const bool nudo = e < 5 && trama(x * 0.16, y * 0.16, 1062, 2) > 0.62;           // consumata sugli orli
                metti(x, y, nudo ? tono(METALLO, std::clamp(l, 0.04, 0.95), x, y) : tono(OCRA, std::clamp(0.80 * l, 0.04, 0.95), x, y));
                continue;
            }
            const double v = trama(x * 0.007, y * 0.07, 1063, 3), fibra = trama(x * 0.08, y * 0.8, 1064, 2) - 0.5;
            double l = 0.56 + 0.12 * std::sin((y + 36 * v) * 0.46) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 1065, 2)) + 0.14 * fibra - 0.28 * std::exp(-q / 9.0) - 0.10 * (y - 420) / 110.0;
            if (e > -5) l -= 0.20 * (5 + e) / 5;               // l'ombra della mensola
            if (sotto - y < 2) l += 0.20; else if (sotto - y < 9 && sotto - y > 7) l -= 0.14;
            if (lato < 4) l -= 0.16;
            metti(x, y, tono(COMPENSATO, std::clamp(l, 0.04, 0.96), x, y));
        }
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {40, 142, MENSOLA - 9}) vite(CX + l * d, static_cast<int>(cima_mensola(d)) + 8, METALLO);
    for (int l : {-1, 1}) vite(CX + l * 300, static_cast<int>(bordo(CX + l * 300.0)) + 28, METALLO), vite(CX + l * 336, static_cast<int>(sotto_tavola(336)) - 12, METALLO);
    static Tela prova;                 // la targa: chi l'ha costruito, su licenza di chi
    const char* const ditta = "AVIATIK  LEIPZIG";
    const int w = targhetta_.misura(ditta) + 12, tx = CX, ty = 396;
    for (int y = ty; y <= ty + 14; ++y)
        for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
            const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
            metti(x, y, tono(METALLO, std::clamp(0.62 + 0.10 * (trama(x * 0.035, y * 0.31, 1066, 3) - 0.5) + (e == 0 ? (x == tx - w / 2 || y == ty ? 0.22 : -0.22) : 0.0), 0.02, 0.98), x, y));
        }
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, ditta, NERO.in(0));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 6 + i, ty + 3 + j - 1, k);
}

void Cabina::quadro_dfw(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = NERO.in(0)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const GIRI[]{"2", "4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", "6", "7"};
    static const char* const ATM[]{"0", "1", "2", "3", "4", "5"};
    static const char* const OEL[]{"0", "1", "2", "3"};
    static const char* const LIT[]{"0", "", "100", "", "200"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0;
    Q(1, CX - 90, 464, 40, {true, -140, 140, 7, 4, GIRI, "X100", METALLO}, (giri - 200) / 1400, scossa);
    Q(2, CX + 90, 464, 40, {true, -150, 150, 7, 5, QUOTA, nullptr, METALLO}, std::clamp(v.pos.z / 7000, 0.0, 1.0)), targhetta(CX + 90, 480, "KM", BIANCO.in(6));
    Q(6, CX - 248, 474, 20, {false, -130, 130, 4, 5, GRADI_, nullptr, METALLO}, m.acqua_t / 100, 0.004), targhetta(CX - 262, 502, "WASSER");
    Q(5, CX + 248, 474, 20, {false, -120, 120, 3, 2, OEL, nullptr, METALLO}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX + 262, 502, "OEL");
    Q(0, CX - 194, 470, 27, {false, -120, 120, 4, 2, LIT, nullptr, METALLO}, livello * 209 / 200, 0.01), targhetta(CX - 194, 503, "BENZIN");
    Q(4, CX + 194, 470, 27, {false, -130, 130, 5, 2, ATM, nullptr, METALLO}, aria / 0.50, 0.008), targhetta(CX + 194, 503, "LUFT");
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + dx, cy = 464.0 + dy;
        Q(3, CX, 464, 22, {true, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 17, cy - std::cos(g) * 17, 0.8, 0.5, BIANCO.in(7));
    }
    {   // la leva dell'artiglio, a sinistra: si tira indietro a ruote ferme o quasi, e l'uncino morde l'erba
        const bool tirata = v.a_terra && v.comandi.manetta < 0.12 && v.comandi.beccheggio > 0.35;
        const double x = CX - 322.0 + dx, y = 520.0 + dy, h = tirata ? 26 : 44, g = tirata ? 0.55 : -0.15;
        f.push_back({x, y, 7, x, y, 7, 0, METALLO, -0.16, 0.4}), f.push_back({x, y, 4.2, x + h * std::sin(g), y - h * std::cos(g), 3.4, 5, METALLO, -0.05, 0.6});
        f.push_back({x + h * std::sin(g), y - h * std::cos(g), 6.5, x + (h + 9) * std::sin(g), y - (h + 9) * std::cos(g), 6.0, 7, LEGNO, 0.04, 0.5}), targhetta(CX - 318, 446, "BREMSE");
    }
    if (v.scheda().bombe.quante > 0) targhetta(CX + 246, 570, "BOMBEN", OCRA.in(9)), levette(f, v, CX + 246.0 + dx, 552.0 + dy, 15);
    (void)luce;
}

}  // namespace kots
