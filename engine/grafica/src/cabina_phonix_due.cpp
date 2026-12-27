// Il posto di pilotaggio del Phönix D.II. L'unica fotografia che abbiamo trovato è del D.III 947, conservato in Svezia: niente tavola degli strumenti, una traversa di legno scuro sotto
// l'orlo imbottito, la lamiera nuda del serbatoio con due grandi fori di alleggerimento, a destra uno scudo di compensato con un solo strumento grande, a sinistra una staffa rossiccia
// col manometro, due manopole di legno sulla barra. Che sul D.II fosse uguale è una stima [S]; gli strumenti che là mancano sono messi dove il posto c'era [dossier 31]
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 326, TRAVE = 27, PIASTRA = 146;
constexpr double ROTOLO = 21;
double scudo(double x) {                // il filo basso dello scudo di compensato, a destra
    const double u = x - (CX + PIASTRA + 12);
    return u < 0 ? 0 : 526 - 46 * std::pow(std::max(0.0, 1 - u / 62), 2.4);
}
}  // namespace

void Cabina::dipingi_phonix_due() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    auto sotto_orlo = [&](int x) { return bordo(x) + ROTOLO; };
    auto vite = [&](int x, int y, Rampa r, int raggio = 3) {
        for (int j = -raggio; j <= raggio; ++j)
            for (int i = -raggio; i <= raggio; ++i)
                if (i * i + j * j <= raggio * raggio) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(r.gradini * 6 / 10 - (i + j) / 2, 0, r.gradini - 1)));
    };
    // --- la lamiera del serbatoio: alluminio battuto e ossidato, i due fori in basso, le chiodature
    const int fondo = 524;
    for (int y = static_cast<int>(cima_); y < fondo + 16; ++y)
        for (int x = CX - PIASTRA - 6; x <= CX + PIASTRA + 6; ++x) {
            const double q = y - sotto_orlo(x) - TRAVE + 2, d = std::abs(x - CX), lato = PIASTRA - d;
            if (q < 0) continue;
            if (y > fondo || lato < 0) { if (y <= fondo + 14 && ret(x, y) > std::max((y - fondo) / 14.0, -lato / 7.0)) metti(x, y, NERO.in(0)); continue; }
            const double r = std::hypot(d - 104, y - 494);
            if (r < 23) { metti(x, y, tono(NERO, 0.10 + 0.16 * std::max(0.0, (y - 494) / 23.0) + 0.05 * (trama(x * 0.2, y * 0.2, 731, 2) - 0.5), x, y)); continue; }
            double l = 0.50 + 0.10 * (trama(x * 0.014, y * 0.019, 732, 3) - 0.5) + 0.10 * (trama(x * 0.5, y * 0.03, 733, 2) - 0.5) - 0.10 * (y - 420) / 100.0 - 0.34 * std::exp(-q / 10.0) + 0.05 * std::sin(PI * (x - CX + PIASTRA) / (2.0 * PIASTRA));
            if (r < 26.5) l += (y < 494 ? -0.22 : 0.24);                                            // il labbro ripiegato del foro
            if (std::abs(d - 3.0) < 1 || std::abs(y - 470) < 1) l -= 0.10;                                // la nervatura in croce, appena sbalzata
            if (std::abs(d - 5.0) < 1 || std::abs(y - 472) < 1) l += 0.07;
            if (lato < 2) l += 0.16;
            const bool verde = trama(x * 0.02 + 3, y * 0.03, 734, 3) + 0.35 * (ret(x, y) - 0.5) > 0.50;      // l'ossido, sfumato
            metti(x, y, tono(verde ? GRIGIOVERDE : METALLO, std::clamp(l, 0.04, 0.95), x, y));
        }
    for (int k = -7; k <= 7; ++k) if (std::abs(k) > 0) vite(CX + k * 19, fondo - 5, METALLO, 2);
    for (int l : {-1, 1}) for (int y = 440; y < 520; y += 17) vite(CX + l * (PIASTRA - 6), y, METALLO, 2);
    // --- lo scudo di compensato lucido, a destra
    for (int y = static_cast<int>(cima_); y < 545; ++y)
        for (int x = CX + PIASTRA + 12; x <= CX + MEZZA; ++x) {
            const double q = y - sotto_orlo(x) - TRAVE + 2, sotto = scudo(x);
            if (q < 0) continue;
            if (y > sotto) { if (y < sotto + 14 && ret(x, y) > (y - sotto) / 14) metti(x, y, NERO.in(0)); continue; }
            const double v = trama(x * 0.013, y * 0.06, 735, 3), e = std::min({sotto - y, x - (CX + PIASTRA + 12.0), CX + MEZZA - static_cast<double>(x)});
            double l = 0.58 + 0.13 * std::sin((x + 40 * v) * 0.34) * (0.3 + 0.7 * trama(x * 0.03, y * 0.02, 736, 2)) + 0.12 * (trama(x * 0.8, y * 0.05, 737, 2) - 0.5) - 0.30 * std::exp(-q / 9.0);
            l += 0.13 * std::exp(-std::pow((x - y * 0.5 - CX + 18) / 16.0, 2));                              // il riflesso della coppale
            if (e < 2) l += 0.17;
            else if (e < 4) l -= 0.14;
            metti(x, y, tono(COMPENSATO, std::clamp(l, 0.05, 0.96), x, y));
        }
    for (const auto& [x, y] : {std::pair{CX + 178, 440}, {CX + 312, 456}, {CX + 312, 514}, {CX + 206, 512}}) vite(x, y, OCRA);
    // --- la staffa rossiccia, a sinistra: due bracci e il disco che regge il manometro
    auto staffa = [&](double x0, double y0, double x1, double y1, double r) {
        for (int y = static_cast<int>(std::min(y0, y1) - r); y <= std::max(y0, y1) + r; ++y)
            for (int x = static_cast<int>(std::min(x0, x1) - r); x <= std::max(x0, x1) + r; ++x) {
                const double dx = x1 - x0, dy = y1 - y0, k = std::clamp(((x - x0) * dx + (y - y0) * dy) / std::max(1.0, dx * dx + dy * dy), 0.0, 1.0), ex = x - x0 - k * dx, ey = y - y0 - k * dy, e = std::hypot(ex, ey);
                if (e > r || y < sotto_orlo(x) + 4) continue;
                const double l = 0.40 + 0.20 * (-0.5 * ex - 0.8 * ey) / r + 0.10 * (trama(x * 0.09, y * 0.09, 738, 3) - 0.5) + (e > r - 1.5 ? -0.10 : 0.0);
                const bool nudo = trama(x * 0.11 + 9, y * 0.11, 739, 3) > 0.68;
                metti(x, y, tono(nudo ? METALLO : CUOIO, std::clamp(l + (nudo ? 0.0 : 0.05), 0.04, 0.95), x, y));
            }
    };
    staffa(CX - 196, 412, CX - 196, 452, 13), staffa(CX - 196, 452, CX - 196, 452, 29), staffa(CX - 196, 466, CX - 158, 486, 8), staffa(CX - 268, 420, CX - 268, 466, 9), staffa(CX - 268, 466, CX - 268, 466, 42);
    // --- la traversa: frassino tinto scuro, chiusa sotto l'orlo, coi bulloni d'ottone
    for (int x = CX - MEZZA; x <= CX + MEZZA; ++x)
        for (int k = 0; k < TRAVE; ++k) {
            const int y = static_cast<int>(sotto_orlo(x)) + k;
            const double n = (k - TRAVE * 0.5) / (TRAVE * 0.5), v = trama(x * 0.012, y * 0.2, 740, 3);
            double l = 0.40 + 0.24 * std::sqrt(std::max(0.0, 1 - n * n)) - 0.20 * n + 0.10 * std::sin((y + 20 * v) * 1.1) + 0.10 * (trama(x * 0.05, y * 1.1, 741, 2) - 0.5) - 0.30 * std::exp(-k / 5.0);
            metti(x, y, tono(LEGNO, std::clamp(l * 0.78, 0.03, 0.9), x, y));
        }
    for (int x : {CX - 304, CX - 232, CX - 150, CX - 112, CX + 112, CX + 150, CX + 232, CX + 304}) vite(x, static_cast<int>(sotto_orlo(x)) + 14, OCRA);
    // --- la placca a rombo dell'interruttore, bianca, sullo scudo
    for (int j = -17; j <= 17; ++j)
        for (int i = -17; i <= 17; ++i)
            if (const int e = 17 - std::abs(i) - std::abs(j); e >= 0) metti(CX + 288 + i, 492 + j, e < 1 ? NERO.in(2) : tono(BIANCO, 0.70 - 0.012 * (i + j) - 0.12 * std::max(0.0, trama(i * 0.2, j * 0.2, 742, 2) - 0.5), CX + i, j + 40));
}

void Cabina::quadro_phonix_due(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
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
    Q(1, CX + 222, 464, 43, {true, -150, 150, 8, 4, GIRI, "X100", METALLO}, giri / 1600, scossa);                         // nel foro grande dello scudo
    Q(2, CX - 268, 466, 35, {false, -160, 160, 8, 5, QUOTA, nullptr, METALLO}, v.pos.z / 8000), targhetta(CX - 268, 478, "KM", NERO.in(3));
    Q(4, CX - 196, 452, 21, {false, -130, 130, 5, 2, ATM, nullptr, METALLO}, aria / 0.50, 0.008), targhetta(CX - 196, 480, "LUFT");
    Q(6, CX - 70, 452, 20, {false, -130, 130, 4, 2, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(CX - 70, 478, "WASSER", NERO.in(1));
    Q(5, CX + 70, 452, 20, {false, -60, 60, 3, 2, OEL, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(CX + 70, 478, "OEL", NERO.in(1));
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = CX + dx, cy = 442.0 + dy;
        Q(3, CX, 442, 18, {true, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 14, cy - std::cos(g) * 14, 0.8, 0.5, BIANCO.in(7));
    }
    Q(0, CX, 492, 20, {false, -120, 120, 4, 2, LIT, nullptr, OCRA}, livello, 0.01), targhetta(CX, 518, "BENZIN", NERO.in(1));      // il galleggiante, avvitato sulla lamiera del serbatoio
    {   // il tubo di vetro del serbatoio alto, fra la lamiera e lo scudo
        const bool c_e = nsb > 1 && v.parti[S(v.serbatoi[1].parte)].attiva;
        const double onda = 1.2 * std::sin(v.tempo * 11) * std::min(1.0, m.giri / 60), pieno = c_e ? 24 - 48 * alto + onda : 99;
        const int x = CX - 128 + dx, y = 454 + dy;
        for (int j = -28; j <= 28; ++j)
            for (int i = -5; i <= 5; ++i) {
                if (x + i < 0 || y + j < 0 || x + i >= W || y + j >= H) continue;
                std::uint8_t c;
                if (std::abs(j) > 24) c = tono(OCRA, 0.66 - 0.05 * i, x + i, y + j);
                else if (std::abs(i) == 5) c = tono(OCRA, i < 0 ? 0.75 : 0.35, x + i, y + j);
                else if (std::abs(i) > 2) c = NERO.in(0);
                else c = i == -2 ? NUBE.in(11) : j > pieno ? tono(ROSSO, (j < pieno + 1.5 ? 0.80 : 0.52) - 0.05 * i, x + i, y + j) : tono(GRIGIOAZZURRO, 0.70 - 0.04 * i, x + i, y + j);
                t.pixel(x + i, y + j, c);
            }
    }
    {   // la leva nera dell'interruttore: ritta col motore acceso, di traverso a contatto tolto
        const double g = v.comandi.contatto ? 0.0 : 1.2;
        const double x = CX + 288 + dx, y = 492 + dy;
        segmento(t, x, y, x + std::sin(g) * 12, y - std::cos(g) * 12, 2.6, 1.8, NERO.in(1)), segmento(t, x - 1, y - 1, x - 1 + std::sin(g) * 10, y - 1 - std::cos(g) * 10, 0.6, 0.5, NERO.in(5));
        targhetta(CX + 288, 512, "EIN");
    }
    (void)f, (void)luce;
}

}  // namespace kots
