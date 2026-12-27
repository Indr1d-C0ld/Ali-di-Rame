// Il posto di pilotaggio del Phönix D.I. Che fosse profondo e spazioso, che davanti si vedesse poco e che alle armi non si arrivasse è documentato [dossier 20]; fotografie
// della tavola non ne abbiamo trovate. È una ricostruzione dichiarata [S]: quadranti in uso ai reparti austro-ungarici, una tavola di frassino bordata d'ottone col contagiri in mezzo,
// e a destra il tubo di vetro che dice quanta benzina resta nel serbatoio superiore, che le sta subito dietro.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 322;
double fondo_tavola(double x) {        // tre lobi: quello di mezzo scende col contagiri, poi due archi per le ginocchia
    const double d = std::abs(x - CX);
    return 506 + 18 * (1 - liscio(58, 96, d)) - 14 * std::sin(PI * std::clamp((d - 90) / 150, 0.0, 1.0)) + 6 * liscio(240, 300, d);
}
}  // namespace

void Cabina::dipingi_phonix() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 21;
    for (int y = static_cast<int>(cima_); y < 560; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double q = y - bordo(x) - rotolo, sotto = fondo_tavola(x), lato = MEZZA - std::abs(x - CX);
            if (q < 0) continue;
            if (y > sotto) {
                if (y < sotto + 18 && ret(x, y) > (y - sotto) / 18) metti(x, y, NERO.in(0));
                continue;
            }
            const double v = trama(x * 0.010, y * 0.08, 621, 3), fibra = trama(x * 0.07, y * 0.9, 622, 2) - 0.5, e = std::min(sotto - y, lato);
            double l = 0.56 + 0.12 * std::sin((y + 32 * v) * 0.55) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 623, 2)) + 0.16 * fibra;
            l -= 0.28 * std::exp(-q / 9.0) + 0.10 * (y - 420) / 100.0;
            if (e < 5) {               // il bordo d'ottone, ribattuto
                const double n = (e - 2.3) / 2.3, k = 0.42 + 0.34 * std::sqrt(std::max(0.0, 1 - n * n)) + 0.16 * n;
                metti(x, y, std::fmod(x + 700.0, 23.0) < 2.2 && e > 1.4 && e < 3.6 ? OCRA.in(9) : tono(OCRA, k, x, y));
                continue;
            }
            if (e < 9) l -= 0.18;
            metti(x, y, tono(LEGNO, std::clamp(l, 0.04, 0.96), x, y));
        }
    auto lastra = [&](int x0, int y0, int x1, int y1, Rampa r, double l, double bordo_) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const int e = std::min({x - x0, x1 - x, y - y0, y1 - y});
                metti(x, y, tono(r, std::clamp(l + 0.10 * (trama(x * 0.035, y * 0.31, 624, 3) - 0.5) - 0.08 * (y - y0) / std::max(1, y1 - y0) + (e == 0 ? (x == x0 || y == y0 ? bordo_ : -bordo_) : 0.0), 0.02, 0.98), x, y));
            }
    };
    auto vite = [&](int x, int y) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, METALLO.in(i == j ? 1 : std::clamp(6 - (i + j) / 2, 0, METALLO.gradini - 1)));
    };
    for (int x : {CX - 290, CX - 212, CX - 58, CX + 58, CX + 160, CX + 292}) vite(x, static_cast<int>(bordo(x) + rotolo) + 10);
    static Tela prova;                 // la targa della ditta, sotto l'orologio
    const char* const ditta = "PHOENIX  WIEN";
    const int w = targhetta_.misura(ditta) + 12, tx = CX - 172, ty = 483;
    lastra(tx - w / 2, ty, tx - w / 2 + w, ty + 14, METALLO, 0.62, 0.22);
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, ditta, NERO.in(0));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 6 + i, ty + 3 + j - 1, k);
    // dietro la tavola, le due guide del nastro che scendono dalle armi: è tutto quello che se ne vede
    for (int s_ : {-1, 1})
        for (int y = 520; y < 640; ++y)
            for (int i = -17; i <= 17; ++i) {
                const int x = CX + s_ * 196 + i - s_ * (y - 520) / 9;
                if (y < fondo_tavola(x) + 10) continue;
                const double giu = (y - 520) / 120.0;
                metti(x, y, tono(METALLO, std::clamp(0.46 - 0.30 * giu - 0.012 * i * s_ + (std::abs(i) == 17 ? 0.14 : 0.0) + 0.10 * (trama(x * 0.3, y * 0.04, 625, 2) - 0.5) - (std::abs(std::remainder(y, 34.0)) < 1 ? 0.18 : 0.0), 0.02, 0.9), x, y));
            }
}

void Cabina::quadro_phonix(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(9)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const GIRI[]{"0", "2", "4", "6", "8", "10", "12", "14", "16"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", "6", "7", "8"};
    static const char* const ATM[]{"0", "1", "2", "3", "4", "5"};
    static const char* const OEL[]{"0", "1", "2", "3"};
    static const char* const LIT[]{"0", "", "50", "", "100"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size());
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0, alto = nsb > 1 ? v.serbatoi[1].kg / v.serbatoi[1].capienza : 0;
    Q(1, CX, 442, 45, {true, -150, 150, 8, 4, GIRI, "X100", METALLO}, giri / 1600, scossa);
    Q(2, CX + 114, 442, 36, {false, -160, 160, 8, 5, QUOTA, nullptr, METALLO}, v.pos.z / 8000), targhetta(CX + 114, 454, "KM", NERO.in(3));
    Q(6, CX - 104, 442, 32, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 104, 456, "WASSER", NERO.in(3));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX - 182.0 + dx, cy = 456.0 + dy;
        Q(3, CX - 182, 456, 19, {true, 0, 360, 4, 3, ORE, nullptr, OCRA}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 15, cy - std::cos(g) * 15, 0.8, 0.5, BIANCO.in(7));
    }
    Q(0, CX - 244, 472, 20, {false, -120, 120, 4, 2, LIT, nullptr, METALLO}, livello, 0.01), targhetta(CX - 244, 498, "BENZIN");
    Q(4, CX + 195, 458, 20, {false, -130, 130, 5, 2, ATM, nullptr, OCRA}, aria / 0.50, 0.008), targhetta(CX + 195, 484, "LUFT");
    Q(5, CX + 246, 470, 20, {false, -60, 60, 3, 2, OEL, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX + 246, 496, "OEL");
    {   // il tubo di livello: la benzina del serbatoio superiore si vede, e sbatte
        const bool c_e = nsb > 1 && v.parti[S(v.serbatoi[1].parte)].attiva;
        const double onda = 1.2 * std::sin(v.tempo * 11) * std::min(1.0, m.giri / 60), pieno = c_e ? 24 - 48 * alto + onda : 99;
        const int x = CX + 292 + dx, y = 478 + dy;
        for (int j = -30; j <= 30; ++j)
            for (int i = -6; i <= 6; ++i) {
                if (x + i < 0 || y + j < 0 || x + i >= W || y + j >= H) continue;
                std::uint8_t c;
                if (std::abs(j) > 25) c = tono(OCRA, 0.66 - 0.05 * i, x + i, y + j);
                else if (std::abs(i) == 6) c = tono(OCRA, i < 0 ? 0.75 : 0.35, x + i, y + j);
                else if (std::abs(i) > 3) c = NERO.in(0);
                else c = i == -2 ? NUBE.in(11) : j > pieno ? tono(ROSSO, (j < pieno + 1.5 ? 0.80 : 0.52) - 0.05 * i, x + i, y + j) : tono(GRIGIOAZZURRO, 0.70 - 0.04 * i, x + i, y + j);
                if (std::abs(i) == 6 && std::abs(j) < 25 && (j + 24) % 12 == 0) c = NERO.in(0);
                t.pixel(x + i, y + j, c);
            }
        targhetta(CX + 292, 512, "FALLB");
    }
    (void)f, (void)luce;
}

}  // namespace kots
