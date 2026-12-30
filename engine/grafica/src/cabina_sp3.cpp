// Il posto di pilotaggio dell'SP.3: di dentro non c'è fotografia né descrizione, è una ricostruzione dichiarata [S]. Dalle fonti vengono la navicella larga 87 centimetri a fianchi dritti,
// il ponte di lamiera chiara davanti agli occhi, l'osservatore più avanti, il motore alle spalle e i due serbatoi. Quadranti di fabbrica italiana su una lastra verniciata, avvitata a un telaio di frassino. Dossier 56.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 392;
double sotto_tavola(double d) { return 538 - 30 * std::sqrt(std::max(0.0, 1 - std::pow(d / 82, 2))) - 26 * liscio(250, 388, d); }
}  // namespace

void Cabina::dipingi_sp3() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 15;
    for (int y = static_cast<int>(cima_); y < 560; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_tavola(d), lato = MEZZA - d, giu = sotto - y;
            if (q < 0) continue;
            if (giu < 0) {
                if (giu > -16 && ret(x, y) > -giu / 16) metti(x, y, NERO.in(0));
                continue;
            }
            const double orlo = std::min({q, giu, lato});
            if (orlo < 13) {           // il telaio di frassino, coi suoi incastri
                double l = 0.60 + 0.16 * (trama(x * 0.05, y * 0.7, 1221, 3) - 0.5) - 0.20 * std::exp(-q / 7.0);
                if (orlo < 1.5) l += giu == orlo ? -0.18 : 0.12; else if (orlo > 11.5) l -= 0.24;
                metti(x, y, tono(LEGNO, std::clamp(l, 0.03, 0.95), x, y));
                continue;
            }
            double l = 0.52 + 0.08 * (trama(x * 0.03, y * 0.03, 1222, 3) - 0.5) - 0.22 * std::exp(-(q - 13) / 8.0) - 0.07 * (y - 430) / 100.0;      // la lastra: vernice grigia, consumata dove passano i guanti
            if (const double u = trama(x * 0.09, y * 0.13, 1223, 3); u > 0.74 && giu < 34) { metti(x, y, tono(METALLO, std::clamp(l + 0.12, 0.0, 0.9), x, y)); continue; }
            if (orlo < 15) l += 0.13;
            metti(x, y, tono(GRIGIOAZZURRO, std::clamp(l, 0.03, 0.92), x, y));
        }
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, METALLO.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, METALLO.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {104, 232, 364}) vite(CX + l * d, static_cast<int>(sotto_tavola(d)) - 19);
    for (int l : {-1, 1}) for (int d : {130, 364}) vite(CX + l * d, static_cast<int>(bordo(CX + l * static_cast<double>(d))) + 34);
    static Tela prova;                 // la targa della ditta: ottone inciso
    const char* const ditta = "SAVOIA-POMILIO  SP.3";
    const int w = targhetta_.misura(ditta) + 12, tx = CX, ty = 484;
    for (int y = ty; y <= ty + 14; ++y)
        for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
            const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
            metti(x, y, e == 0 ? OCRA.in(2) : tono(OCRA, 0.64 + 0.10 * (trama(x * 0.05, y * 0.6, 1224, 2) - 0.5) - 0.012 * (y - ty), x, y));
        }
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, ditta, NERO.in(1));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 3 + j - 1, k);
}

void Cabina::quadro_sp3(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = NERO.in(1)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "110", "", "220"};
    static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16", "18"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0;
    Q(1, CX - 104, 462, 42, {true, -140, 140, 7, 2, GIRI6, "GIRI", OCRA}, (giri - 400) / 1400, scossa);
    Q(2, CX + 104, 462, 42, {false, 0, -360, 5, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 5000, 0.0, 0.995));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + 0.0 + dx, cy = 446.0 + dy;
        Q(3, CX, 446, 26, {true, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 20, cy - std::cos(g) * 20, 0.8, 0.5, BIANCO.in(7));
    }
    Q(6, CX - 190, 466, 26, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 190, 497, "ACQUA");
    Q(5, CX - 254, 474, 19, {false, -120, 120, 3, 2, OLIO, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX - 254, 498, "OLIO");
    Q(0, CX + 190, 466, 26, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012), targhetta(CX + 190, 497, "BENZINA");
    if (v.scheda().bombe.quante > 0) targhetta(CX + 322, 503, "BOMBE"), levette(f, v, CX + 322.0 + dx, 490.0 + dy, 11);
    {   // la chiavetta dei due serbatoi: dietro il sedile, sull'ala; in giù è chiuso
        const int rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
        const double x = CX + 254.0 + dx, y = 476.0 + dy, g = !v.comandi.benzina ? PI : rub == 0 ? -0.9 : 0.9;
        targhetta(CX + 236, 455, "NAV"), targhetta(CX + 272, 455, "ALA");
        f.push_back({x, y, 9, x, y, 9, 0, OCRA, 0, 0.7}), f.push_back({x, y, 3.6, x + 18 * std::sin(g), y - 18 * std::cos(g), 2.6, 7, OCRA, 0.06, 0.8});
    }
}

}  // namespace kots
