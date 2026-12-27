// Il posto di pilotaggio dello SVA 5. Viene da una fotografia di un esemplare conservato: un'apertura a U rovesciata col rotolo di cuoio nero, una tavola scura stretta e alta,
// il quadrante bianco grande in cima e in mezzo, i piccoli bianchi sotto, due selettori tondi a leva che scendono a destra, un rubinetto d'ottone, due maniglie ad anello in basso,
// la pompa a mano coricata a destra. Che cosa segni ciascun quadrante, e dove stia il contagiri, è una stima [S; dossier 44].
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int MEZZA = 238;
double sotto_tavola(double d) { return 604 - 92 * std::sqrt(std::max(0.0, 1 - std::pow(std::min(1.0, d / 122), 2.4))) - 30 * liscio(170, MEZZA, d); }      // in mezzo un arco grande: ci passano la barra e le ginocchia
}  // namespace

void Cabina::dipingi_sva() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    constexpr double rotolo = 17;
    for (int y = static_cast<int>(cima_); y < 624; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double d = std::abs(x - CX), q = y - bordo(x) - rotolo, sotto = sotto_tavola(d);
            if (q < 0) continue;
            if (y > sotto) {
                if (y < sotto + 16 && ret(x, y) > (y - sotto) / 16) metti(x, y, NERO.in(0));
                continue;
            }
            const double v = trama(x * 0.010, y * 0.09, 991, 3), fibra = trama(x * 0.05, y * 0.8, 992, 2) - 0.5;      // compensato verniciato quasi nero, che ai bordi si consuma
            double l = 0.21 + 0.07 * std::sin((y + 26 * v) * 0.60) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 993, 2)) + 0.10 * fibra - 0.16 * std::exp(-q / 10.0) - 0.05 * (y - 420) / 150.0;
            l += 0.10 * std::exp(-std::pow((x + 0.5 * y - 620) / 60.0, 2));      // il lucido della vernice
            const double consumo = trama(x * 0.08, y * 0.08, 994, 3);
            if (sotto - y < 2) l += 0.24; else if (sotto - y < 10 && consumo > 0.58) l += 0.18;
            if (MEZZA - d < 3) l -= 0.12;
            metti(x, y, tono(CUOIO, std::clamp(l, 0.03, 0.90), x, y));
        }
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    for (int l : {-1, 1}) for (int d : {74, 150, 222}) vite(CX + l * d, static_cast<int>(bordo(CX + d)) + 27, OCRA);
    for (int l : {-1, 1}) vite(CX + l * 140, 588, OCRA), vite(CX + l * 216, 566, OCRA);
    auto disco = [&](int cx, int cy, int r) {        // la mostra d'alluminio di un selettore, con tre tacche
        for (int j = -r - 4; j <= r + 5; ++j)
            for (int i = -r - 4; i <= r + 4; ++i) {
                const double d = std::hypot(i, j);
                if (d > r) { if (std::hypot(i - 2, j - 3) < r + 1 && ret(cx + i, cy + j) > 0.35) metti(cx + i, cy + j, NERO.in(0)); continue; }
                const double g = std::atan2(j, i);
                double l = 0.54 + 0.10 * std::sin(d * 2.2) - 0.22 * (i + j) / (1.4 * r);
                if (d > r - 2) l = i + j < 0 ? 0.88 : 0.20;
                metti(cx + i, cy + j, tono(METALLO, std::clamp(l, 0.05, 0.95), cx + i, cy + j));
                for (double a : {-PI / 2 - 0.9, -PI / 2, -PI / 2 + 0.9}) if (d > r * 0.66 && d < r - 3 && std::abs(std::remainder(g - a, 2 * PI)) * d < 1.0) metti(cx + i, cy + j, NERO.in(1));
            }
    };
    disco(634, 512, 24), disco(678, 566, 22);
    static Tela prova;                 // la targa della casa, d'ottone
    const char* const ditta = "ANSALDO  GENOVA";
    const int w = targhetta_.misura(ditta) + 12, tx = 300, ty = 566;
    for (int y = ty; y <= ty + 14; ++y)
        for (int x = tx - w / 2; x <= tx - w / 2 + w; ++x) {
            const int e = std::min({x - tx + w / 2, tx - w / 2 + w - x, y - ty, ty + 14 - y});
            metti(x, y, tono(OCRA, e == 0 ? (y == ty ? 0.85 : 0.25) : 0.56 + 0.10 * (trama(x * 0.05, y * 0.3, 995, 2) - 0.5), x, y));
        }
    for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
    targhetta_.disegna(prova, 1, 1, ditta, NERO.in(0));
    for (int j = 0; j < 14; ++j)
        for (int i = 0; i < w; ++i)
            if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(tx - w / 2 + 5 + i, ty + 2 + j, k);
}

void Cabina::quadro_sva(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = BIANCO.in(6)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "70", "", "140"};
    static const char* const GIRI6[]{"4", "8", "12", "16", "20"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", "6", "7", nullptr};
    static const char* const OLIO[]{"0", "1", "2", "3"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const ARIA[]{"0", "1", "2", "3"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    const int nsb = static_cast<int>(v.serbatoi.size()), rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0;
    Q(2, 480, 439, 44, {false, 0, -360, 8, 5, QUOTA, nullptr, METALLO}, std::clamp(v.pos.z / 8000, 0.0, 0.995));      // il grande, in mezzo: gira a rovescio, come gli altri altimetri italiani
    Q(1, 390, 456, 34, {true, -140, 140, 4, 4, GIRI6, "GIRI", OCRA}, (giri - 400) / 1600, scossa);
    Q(5, 324, 484, 19, {false, -120, 120, 3, 2, OLIO, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), targhetta(324, 509, "OLIO");
    Q(4, 396, 516, 17, {false, -110, 110, 3, 2, ARIA, nullptr, OCRA}, aria / 0.30, 0.01), targhetta(396, 539, "ARIA");
    Q(6, 563, 452, 25, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), targhetta(563, 483, "ACQUA");
    Q(0, 628, 466, 18, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello, 0.012);
    {
        const double ora = 9.4 + v.tempo / 3600, g = std::fmod(ora, 1.0) * 2 * PI, cx = 556.0 + dx, cy = 512.0 + dy;
        Q(3, 556, 512, 18, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) segmento(t, cx, cy, cx + std::sin(g) * 14, cy - std::cos(g) * 14, 0.8, 0.5, NERO.in(0));
    }
    auto leva = [&](double x, double y, double g, double lunga) {      // la leva di un selettore, col pomolo
        x += dx, y += dy;
        f.push_back({x, y, 6.5, x, y, 6.5, 0, OCRA, -0.02, 0.8}), f.push_back({x, y, 2.8, x + lunga * std::sin(g), y - lunga * std::cos(g), 2.2, 7, METALLO, 0.06, 0.9}), f.push_back({x + lunga * std::sin(g), y - lunga * std::cos(g), 4.6, x + lunga * std::sin(g), y - lunga * std::cos(g), 4.6, 10, NERO, 0.20, 0.9});
    };
    targhetta(612, 534, "FUS"), targhetta(657, 534, "ALA"), targhetta(634, 541, "BENZINA");
    leva(634, 512, !v.comandi.benzina ? 0.0 : rub == 0 ? -0.9 : 0.9, 25);
    targhetta(655, 588, "MOT"), targhetta(702, 588, "MANO"), leva(678, 566, v.comandi.pompa ? 0.9 : -0.9, 23);
    {   // il rubinettino d'ottone, sotto
        const double x = 604.0 + dx, y = 562.0 + dy;
        f.push_back({x, y - 10, 3.4, x, y + 12, 3.0, 0, OCRA, -0.08, 0.7}), f.push_back({x, y, 6.0, x, y, 6.0, 3, OCRA, -0.02, 0.8}), f.push_back({x - 9, y, 2.4, x + 9, y, 2.4, 8, OCRA, 0.08, 0.8});
    }
    for (int k = 0; k < 2; ++k) {      // le due maniglie ad anello che armano le Vickers: le armi sono lontane, col braccio non ci si arriva [S che servissero a questo]
        const bool tira = k < static_cast<int>(v.armi.size()) && v.armi[S(k)].inceppata && v.armi[S(k)].mani > 0;
        const double x = (k ? 528.0 : 432.0) + dx, y0 = 496.0 + dy, y = y0 + (tira ? 12 * std::abs(std::sin(v.tempo * 6)) : 0.0);
        f.push_back({x, y0, 5.2, x, y0, 5.2, 0, OCRA, -0.06, 0.7}), f.push_back({x, y0, 1.7, x, y + 9, 1.7, 3, METALLO, 0.10, 0.8});
        for (int i = 0; i < 10; ++i) { const double a = i * PI / 5, b = (i + 1) * PI / 5; f.push_back({x + 8.5 * std::sin(a), y + 17 - 8.5 * std::cos(a), 2.3, x + 8.5 * std::sin(b), y + 17 - 8.5 * std::cos(b), 2.3, 6, METALLO, 0.02, 0.8}); }
    }
    {   // l'interruttore del magnete, a sinistra
        const double x = 296.0 + dx, y = 528.0 + dy, su = v.comandi.contatto ? -1 : 1;
        f.push_back({x, y, 9, x, y, 9, 0, NERO, 0.10, 0.6}), f.push_back({x, y, 2.6, x, y + 10 * su, 2.4, 8, OCRA, 0.08, 0.9}), f.push_back({x, y + 11 * su, 3.6, x, y + 11 * su, 3.6, 10, OCRA, 0.10, 0.9});
    }
    bussola(t, v, 812 + dx, 548 + dy, 25);
    if (v.scheda().bombe.quante > 0) targhetta(344, 578, "BOMBE"), levette(f, v, 344.0 + dx, 566.0 + dy, 14);
    // la pompa a mano, coricata in basso a destra col suo stelo
    const double corsa = v.comandi.pompa ? 15 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0, px = 762.0 + dx, py = 676.0 + dy;
    f.push_back({px + 34, py, 12, px - 14, py, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px - 14, py, 3, px - 36 - corsa, py, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 38 - corsa, py - 13, 4.8, px - 38 - corsa, py + 13, 4.8, 6, LEGNO, 0.05, 0.4});
    f.push_back({109.0 + dx, 532.0 + dy, 22, 109.0 + dx, 532.0 + dy, 22, -18, OCRA, -0.10, 0.5}), targhetta(110, 548, "GAS  ARIA");
    (void)luce;
}

}  // namespace kots
