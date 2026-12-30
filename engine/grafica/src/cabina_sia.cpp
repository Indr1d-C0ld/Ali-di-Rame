// Il posto di pilotaggio del SIA 7B. Della tavola non c'è fotografia né descrizione: è una ricostruzione dichiarata [S]. Dalle fonti vengono la cassa stretta di compensato, il cofano alto davanti al viso,
// i tre serbatoi, la luce fra le due semiali; gli strumenti sono quelli di fabbrica italiana che si vedono sull'Hanriot, avvitati a un'asse di noce lucidata. Dossier 54.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 346;
double sotto_tavola(double d) { return 540 - 26 * std::sqrt(std::max(0.0, 1 - std::pow(d / 70, 2))) - 34 * liscio(200, 340, d); }      // in mezzo un arco, per la barra; ai lati sale verso i fianchi
}  // namespace

void Cabina::dipingi_sia() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 15;
    for (int y = static_cast<int>(cima_); y < 560; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_tavola(d), lato = MEZZA - d;
            if (q < 0) continue;
            if (y > sotto) {
                if (y < sotto + 16 && ret(x, y) > (y - sotto) / 16) metti(x, y, NERO.in(0));
                continue;
            }
            const double onda = 7 * trama(x * 0.006, y * 0.02, 1121, 3), anelli = std::sin((y * 0.9 + 26 * trama(x * 0.004, y * 0.012, 1122, 3) + onda) * 0.62);      // noce: vene larghe, che si aprono
            double l = 0.30 + 0.085 * anelli + 0.13 * (trama(x * 0.07, y * 0.9, 1123, 2) - 0.5) - 0.24 * std::exp(-q / 9.0) - 0.08 * (y - 430) / 100.0;
            l += 0.13 * std::exp(-std::pow((q - 24 - 0.03 * (x - CX)) / 9.0, 2));                 // la vernice prende la luce dall'alto
            if (sotto - y < 2) l += 0.22; else if (sotto - y < 8 && sotto - y > 6) l -= 0.12;        // il bordo smussato
            if (lato < 4) l -= 0.14;
            metti(x, y, tono(CUOIO, std::clamp(l, 0.03, 0.92), x, y));
        }
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, OCRA.in(i == -j ? 1 : std::clamp(5 - (i + j) / 2, 0, OCRA.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {84, 330}) vite(CX + l * d, static_cast<int>(sotto_tavola(d)) - 13);
    for (int l : {-1, 1}) vite(CX + l * 322, static_cast<int>(bordo(CX + l * 322.0)) + 25);
    static Tela prova;                 // la targa della ditta: ottone inciso
    const char* const ditta = "S.I.A.  TORINO";
    const int w = targhetta_.misura(ditta) + 12, tx = CX - 150, ty = 509;
    for (int y = ty; y <= ty + 14; ++y)
        for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
            const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
            metti(x, y, e == 0 ? OCRA.in(2) : tono(OCRA, 0.64 + 0.10 * (trama(x * 0.05, y * 0.6, 1124, 2) - 0.5) - 0.012 * (y - ty), x, y));
        }
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, ditta, NERO.in(1));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 3 + j - 1, k);
}

void Cabina::quadro_sia(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(9)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "90", "", "180"};
    static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16", "18"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0;
    Q(1, CX, 463, 43, {true, -140, 140, 7, 2, GIRI6, "GIRI", OCRA}, (giri - 400) / 1400, scossa);      // il contagiri in mezzo, grande: la vista in avanti è cofano
    Q(2, CX + 112, 472, 38, {false, 0, -360, 6, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 6000, 0.0, 0.995));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX - 104.0 + dx, cy = 470.0 + dy;
        Q(3, CX - 104, 470, 28, {true, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 22, cy - std::cos(g) * 22, 0.8, 0.5, BIANCO.in(7));
    }
    Q(6, CX - 176, 470, 25, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 176, 500, "ACQUA");
    Q(5, CX - 232, 474, 18, {false, -120, 120, 3, 2, OLIO, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX - 232, 497, "OLIO");
    Q(0, CX + 196, 470, 26, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012), targhetta(CX + 196, 501, "BENZINA");
    if (v.scheda().bombe.quante > 0) targhetta(CX + 306, 501, "BOMBE"), levette(f, v, CX + 306.0 + dx, 488.0 + dy, 11);
    {   // la chiavetta dei tre serbatoi: sotto il sedile, davanti, sull'ala; in giù è chiuso
        const int rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
        const double x = CX + 256.0 + dx, y = 478.0 + dy, g = !v.comandi.benzina ? PI : rub == 0 ? -1.05 : rub == 1 ? 0.0 : 1.05;
        targhetta(CX + 236, 457, "FUS"), targhetta(CX + 256, 447, "ANT"), targhetta(CX + 277, 457, "ALA");
        f.push_back({x, y, 9, x, y, 9, 0, OCRA, 0, 0.7}), f.push_back({x, y, 3.6, x + 18 * std::sin(g), y - 18 * std::cos(g), 2.6, 7, OCRA, 0.06, 0.8});
    }
    (void)luce;
}

}  // namespace kots
