// Il posto di pilotaggio del Pomilio PE. Fotografie della tavola non ne abbiamo trovate: è una ricostruzione dichiarata [S]. Dalle fonti vengono la fusoliera di compensato, il cofano alto davanti al viso,
// i serbatoi sull'ala, le bombe ai fianchi; gli strumenti sono quelli di fabbrica italiana che si vedono sull'Hanriot, su una lastra d'alluminio avvitata al legno. Dossier 40.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 420, LASTRA = 252;
double sotto_tavola(double d) { return 550 - 30 * std::sqrt(std::max(0.0, 1 - std::pow(d / 72, 2))) - 22 * liscio(330, 416, d); }      // in mezzo un arco, per la barra
double cima_lastra(double d) { return 440 + 0.00030 * d * d; }
}  // namespace

void Cabina::dipingi_pomilio() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 15;
    for (int y = static_cast<int>(cima_); y < 572; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_tavola(d), lato = MEZZA - d;
            if (q < 0) continue;
            if (y > sotto) {
                if (y < sotto + 16 && ret(x, y) > (y - sotto) / 16) metti(x, y, NERO.in(0));
                continue;
            }
            const double fondo_l = sotto - 13, e = std::min({y - cima_lastra(d) + 14, fondo_l - y, LASTRA - d});      // la lastra d'alluminio in mezzo, spazzolata di traverso
            if (e > 0) {
                double l = 0.46 + 0.16 * (trama(x * 0.02, y * 0.9, 971, 3) - 0.5) + 0.10 * (trama(x * 0.012, y * 0.02, 972, 2) - 0.5) - 0.0012 * (y - 440) - 0.30 * std::exp(-q / 9.0);
                if (e < 2) l += y < cima_lastra(d) ? 0.22 : -0.16;
                metti(x, y, tono(METALLO, std::clamp(l, 0.04, 0.95), x, y));
                continue;
            }
            const double v = trama(x * 0.008, y * 0.08, 973, 3), fibra = trama(x * 0.09, y * 0.8, 974, 2) - 0.5;      // attorno, compensato verniciato chiaro
            double l = 0.52 + 0.10 * std::sin((y + 34 * v) * 0.52) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 975, 2)) + 0.14 * fibra - 0.28 * std::exp(-q / 9.0) - 0.10 * (y - 420) / 120.0;
            if (e > -4) l -= 0.16 * (4 + e) / 4;
            if (sotto - y < 2) l += 0.20; else if (sotto - y < 9 && sotto - y > 7) l -= 0.14;
            if (lato < 4) l -= 0.16;
            metti(x, y, tono(COMPENSATO, std::clamp(l, 0.04, 0.96), x, y));
        }
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == -j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {96, LASTRA - 9}) vite(CX + l * d, static_cast<int>(sotto_tavola(d)) - 21, NERO);
    for (int l : {-1, 1}) vite(CX + l * (LASTRA - 9), static_cast<int>(cima_lastra(LASTRA)) - 3, NERO), vite(CX + l * 400, static_cast<int>(bordo(CX + l * 400.0)) + 26, OCRA), vite(CX + l * 276, static_cast<int>(bordo(CX + l * 276.0)) + 24, OCRA);
    static Tela prova;                 // la targa della ditta, smaltata
    const char* const ditta = "POMILIO  TORINO";
    const int w = targhetta_.misura(ditta) + 12, tx = CX + 176, ty = 521;
    for (int y = ty; y <= ty + 14; ++y)
        for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
            const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
            metti(x, y, e == 0 ? OCRA.in(7) : tono(NERO, 0.16 + 0.05 * (trama(x * 0.05, y * 0.3, 976, 2) - 0.5), x, y));
        }
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, ditta, OCRA.in(9));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 3 + j - 1, k);
}

void Cabina::quadro_pomilio(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = BIANCO.in(6)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "75", "", "150"};
    static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16", "18"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0;
    Q(1, CX - 82, 474, 41, {true, -140, 140, 7, 2, GIRI6, "GIRI", OCRA}, (giri - 400) / 1400, scossa);
    Q(2, CX + 82, 474, 41, {false, 0, -360, 6, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 6000, 0.0, 0.995));
    Q(6, CX - 172, 474, 27, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 172, 507, "ACQUA");
    Q(5, CX - 228, 478, 18, {false, -120, 120, 3, 2, OLIO, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX - 228, 502, "OLIO");
    Q(0, CX + 172, 474, 27, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012), targhetta(CX + 172, 507, "BENZINA");
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + 0.0 + dx, cy = 446.0 + dy;
        Q(3, CX, 446, 22, {true, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 17, cy - std::cos(g) * 17, 0.8, 0.5, BIANCO.in(7));
    }
    if (v.scheda().bombe.quante > 0) targhetta(CX + 326, 516, "BOMBE"), levette(f, v, CX + 326.0 + dx, 502.0 + dy, 13);
    {   // in fondo alla lastra la chiavetta dei serbatoi: fusoliera, ala, chiuso
        const int rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
        const double x = CX + 224.0 + dx, y = 484.0 + dy, g = !v.comandi.benzina ? 0.0 : rub == 0 ? -0.9 : 0.9;
        targhetta(CX + 208, 457, "FUS"), targhetta(CX + 241, 457, "ALA");
        f.push_back({x, y, 10, x, y, 10, 0, OCRA, 0, 0.7}), f.push_back({x, y, 3.8, x + 21 * std::sin(g), y - 21 * std::cos(g), 2.8, 7, OCRA, 0.06, 0.8});
    }
    (void)luce;
}

}  // namespace kots
