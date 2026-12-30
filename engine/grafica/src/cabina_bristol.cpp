// Il posto di pilotaggio del Bristol F.2b, dalle tre fotografie dell'Imperial War Museum (Q70610, Q70611, Q70612): la tavola di compensato sagomata, con un lobo tondo a sinistra e la spalla alta a destra;
// l'anemometro e il contagiri ai lati del castello della Vickers, l'altimetro in alto a destra; l'arco di tubo d'acciaio che va da un corrente all'altro e regge l'arma, col suo ritto in mezzo.
// Il termometro dell'acqua e l'indice della benzina nelle fotografie non si vedono: il loro posto è una stima [S]. Dossier 58.
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
// il contorno della tavola [M]: il lobo, la rientranza, la spalla
double sopra_tavola(double x) {
    if (x < 268) { const double u = (x - 206) / 64; return 480 - 58 * std::sqrt(std::max(0.0, 1 - u * u)); }
    if (x < 344) return misto(464.0, 470.0, liscio(268, 300, x)) - 26 * liscio(312, 344, x);
    if (x < 448) return 444;
    if (x < 456) return misto(444.0, 404.0, (x - 448) / 8);
    return 404 + 0.00052 * std::max(0.0, x - 640) * std::max(0.0, x - 640) + 40 * liscio(744, 800, x);
}
double sotto_tavola(double x) {
    if (x < 268) { const double u = (x - 206) / 64; return 480 + 56 * std::sqrt(std::max(0.0, 1 - u * u)); }
    return misto(536.0, 556.0, liscio(268, 330, x)) - 46 * liscio(742, 800, x);
}
double arco(double d) { return 562 + 0.00092 * d * d; }      // l'asse del tubo che regge la Vickers
}  // namespace

void Cabina::dipingi_bristol() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    auto vite = [&](int x, int y, Rampa r, int g = 3) {
        for (int j = -g; j <= g; ++j)
            for (int i = -g; i <= g; ++i)
                if (i * i + j * j <= g * g) metti(x + i, y + j, r.in(i == j && std::abs(i) < g ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    constexpr double rotolo = 13;
    // dietro la tavola, il fondo di lamiera del serbatoio davanti: scuro, coi due tappi rivettati e le squadrette lungo gli orli [M]
    for (int y = static_cast<int>(cima_); y < 640; ++y)
        for (int x = CX - 316; x <= CX + 322; ++x) {
            const double q = y - bordo(x) - rotolo, d = std::abs(x - CX), largo = 316 - 0.10 * std::max(0, 560 - y);
            if (q < 0 || d > largo || y > 600) { if (q >= 0 && d <= largo && ret(x, y) > (y - 600) / 40.0) metti(x, y, NERO.in(0)); continue; }
            double l = 0.20 + 0.08 * (trama(x * 0.03, y * 0.05, 1321, 3) - 0.5) - 0.12 * std::exp(-q / 12.0) - 0.0006 * (y - 420) + 0.07 * std::exp(-std::pow((x - 300 - 0.4 * (y - 400)) / 34.0, 2));
            if (largo - d < 3) l += 0.12;
            metti(x, y, tono(METALLO, std::clamp(l, 0.02, 0.7), x, y));
        }
    // la tavola: compensato di betulla sotto una vernice bruna, lo spessore chiaro lungo l'orlo
    for (int y = 400; y < 570; ++y)
        for (int x = 142; x <= 800; ++x) {
            const double su = sopra_tavola(x), giu = sotto_tavola(x), q = std::min(y - su, giu - y), p = y - bordo(x) - rotolo;
            if (p < 0) continue;
            if (q < 0) { if (y > giu && y - giu < 12 && ret(x, y) > (y - giu) / 12) metti(x, y, NERO.in(0)); continue; }
            const double fibra = trama(x * 0.013, y * 0.42, 1322, 3) - 0.5, onda = trama(x * 0.004, y * 0.02, 1323, 2) - 0.5;
            double l = 0.40 + 0.22 * fibra + 0.10 * onda - 0.16 * std::exp(-p / 9.0) - 0.0007 * (y - 440);
            if (q < 1.8) l += y - su < 1.8 ? 0.26 : -0.16;
            metti(x, y, tono(LEGNO, std::clamp(l, 0.03, 0.92), x, y));
        }
    for (int x : {680, 728}) for (int j = -7; j <= 7; ++j) for (int i = -9; i <= 9; ++i) metti(x + i, 536 + j, std::abs(j) == 7 || std::abs(i) == 9 ? LEGNO.in(2) : NERO.in(0));      // i due fori squadrati [M]
    for (const auto& [x, y] : {std::pair{160, 480}, {300, 484}, {360, 452}, {476, 416}, {560, 414}, {640, 416}, {784, 462}, {776, 506}, {560, 548}, {400, 548}, {300, 540}}) vite(x, y, OCRA);
    for (const auto& [x, y, r] : {std::tuple{206, 480, 40}, {392, 500, 52}, {588, 500, 50}, {716, 466, 45}, {272, 566, 30}, {640, 446, 27}, {792, 548, 27}})      // la piastra tonda dietro ogni strumento
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i)
                if (const double d = std::hypot(i, j); d <= r && y + j > bordo(x + i) + rotolo)
                    metti(x + i, y + j, tono(NERO, std::clamp(0.30 - 0.12 * (i + j) / r + (d > r - 1.5 ? (i + j < 0 ? 0.20 : -0.14) : 0.0), 0.02, 0.8), x + i, y + j));
    // il castello della Vickers: due bandelle d'acciaio imbullonate, che scendono dal tunnel all'arco [M]
    for (int l : {-1, 1})
        for (int y = 392; y < 566; ++y) {
            const double c = CX + l * (y < 470 ? 24.0 : misto(24.0, 32.0, liscio(470, 545, y)));
            for (int i = -5; i <= 5; ++i) { const int x = static_cast<int>(std::lround(c)) + i; if (y > bordo(x) + rotolo) metti(x, y, tono(METALLO, std::clamp(0.52 - 0.05 * i + (i == -5 ? 0.18 : i == 5 ? -0.25 : 0.0) + 0.08 * (trama(x * 0.2, y * 0.05, 1324, 2) - 0.5), 0.03, 0.95), x, y)); }
        }
    for (int y : {418, 470}) for (int l : {-1, 1}) {
        for (int j = -7; j <= 7; ++j) for (int i = -10; i <= 10; ++i) if (std::abs(i) + 0.5 * std::abs(j) < 11 && y + j > bordo(CX) + rotolo) metti(CX + l * 30 + i, y + j, tono(METALLO, std::clamp(0.60 - 0.035 * (i + j) - (std::abs(i) == 4 ? 0.2 : 0.0), 0.03, 0.95), CX + i, y + j));
    }
    for (int j = -4; j <= 4; ++j) for (int i = -26; i <= 26; ++i) metti(CX + i, 530 + j, tono(METALLO, 0.50 - 0.07 * j, CX + i, 530 + j));
    // l'arco di tubo e il suo ritto: acciaio consumato dai guanti
    auto tubo = [&](double cx, double cy, double nx, double ny, double r) {      // un punto dell'asse, la normale verso l'alto a sinistra
        for (double k = -r; k <= r; k += 0.5) {
            const int x = static_cast<int>(std::lround(cx + nx * k)), y = static_cast<int>(std::lround(cy + ny * k));
            metti(x, y, tono(METALLO, std::clamp(0.44 + 0.36 * std::sin(PI * (0.15 + 0.40 * (1 + k / r))) - 0.30 * std::max(0.0, -k / r) + 0.10 * (trama(x * 0.05, y * 0.05, 1325, 3) - 0.5), 0.03, 0.97), x, y));
        }
    };
    for (double y = arco(0); y < 760; y += 0.5) tubo(CX, y, -1, 0, 9.0);
    for (double x = CX - 372; x <= CX + 372; x += 0.5) { const double d = x - CX, g = std::atan(2 * 0.00092 * d); tubo(x, arco(d), std::sin(g) * -1, -std::cos(g), 11.0); }
    for (int l : {-1, 1}) for (int j = -13; j <= 13; ++j) for (int i = -6; i <= 6; ++i) metti(CX + l * 32 + i, static_cast<int>(arco(32)) + j, tono(METALLO, std::clamp(0.56 - 0.04 * i - 0.02 * j - (std::abs(i) == 6 ? 0.25 : 0.0), 0.02, 0.95), CX + i, 560 + j));      // le fascette
}

void Cabina::quadro_bristol(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = BIANCO.in(6)) { piccole(t, x + dx, y + dy, q, c); };
    auto tubo = [&](std::initializer_list<std::pair<double, double>> l, double r, Rampa ra) {
        const std::pair<double, double>* prima = nullptr;
        for (const auto& q : l) { if (prima) f.push_back({prima->first + dx, prima->second + dy, r, q.first + dx, q.second + dy, r, -4, ra, 0.0, 0.8}); prima = &q; }
    };
    static const char* const GIRI[]{"4", "6", "8", "10", "12", "14", "16", "18", "20", "22", "24"};
    static const char* const MIGLIA[]{"40", "60", "80", "100", "120", "140", "160"};
    static const char* const PIEDI[]{"0", "4", "8", "12", "16", "20"};
    static const char* const LIBBRE[]{"0", "2", "4"};
    static const char* const OLIO[]{"0", "20", "40", "60"};
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    static const char* const GALLONI[]{"0", "", "13", "", "26"};
    const int nsb = static_cast<int>(v.serbatoi.size()), rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0;
    tubo({{206, 520}, {212, 560}, {232, 600}, {226, 640}}, 2.2, METALLO), tubo({{272, 594}, {284, 612}, {270, 634}, {236, 646}}, 2.2, METALLO), tubo({{306, 538}, {312, 566}, {330, 584}, {338, 612}}, 2.2, OCRA);
    Q(4, 206, 480, 30, {true, -62, 62, 2, 4, LIBBRE, nullptr, METALLO}, aria / 0.276, 0.01), targhetta(206, 494, "AIR");
    const double miglia = v.velocita * 3.6 / 1.609 * std::sqrt(isa(v.pos.z).rho / 1.225);      // l'anemometro legge la pressione: in alto segna meno di quello che si fa davvero
    Q(6, 392, 500, 43, {true, -150, 150, 6, 4, MIGLIA, "M.P.H.", METALLO}, (miglia - 40) / 120, 0.004);
    Q(1, 588, 500, 42, {true, -150, 150, 10, 2, GIRI, "R.P.M.", METALLO}, (giri - 400) / 2000, scossa);
    Q(2, 716, 466, 37, {true, 0, 300, 5, 4, PIEDI, "HEIGHT", METALLO}, std::clamp(v.pos.z / 0.3048 / 20000, 0.0, 1.0));
    Q(5, 272, 566, 23, {true, -140, 140, 3, 4, OLIO, nullptr, METALLO}, m.olio_p / 4.2, 0.02 + 0.05 * m.batte), targhetta(272, 580, "OIL");
    Q(3, 640, 446, 21, {true, -130, 130, 4, 2, GRADI_, nullptr, METALLO}, m.acqua_t / 100, 0.004), targhetta(640, 459, "RAD.");
    Q(0, 792, 548, 21, {true, -120, 120, 4, 2, GALLONI, nullptr, METALLO}, livello, 0.012), targhetta(792, 562, "PETROL");
    {   // la pompetta dell'innesco, un cilindretto d'ottone col suo pomello [M]
        const double x = 316.0 + dx, y = 506.0 + dy;
        f.push_back({x, y - 6, 8, x, y + 28, 8, 0, OCRA, -0.02, 0.8}), f.push_back({x, y - 14, 3.2, x, y - 26, 3.2, 2, METALLO, 0.05, 0.9}), f.push_back({x - 6, y - 28, 3.4, x + 6, y - 28, 3.4, 3, OCRA, 0.05, 0.9});
    }
    {   // il rubinetto a tre vie Dewrance: serbatoio davanti, serbatoio dietro, chiuso [F]
        const double x = 346.0 + dx, y = 628.0 + dy, g = !v.comandi.benzina ? PI : rub == 0 ? -0.9 : 0.9;
        targhetta(326, 604, "FRONT"), targhetta(368, 604, "REAR"), targhetta(346, 654, "OFF");
        f.push_back({x, y, 10, x, y, 10, 0, OCRA, 0, 0.8}), f.push_back({x, y, 3.8, x + 19 * std::sin(g), y - 19 * std::cos(g), 2.8, 7, OCRA, 0.06, 0.9});
    }
    bussola(t, v, 858 + dx, 520 + dy, 25);             // l'aereo della collezione Shuttleworth la porta sull'ala [F]; qui resta a portata d'occhio [S]
    if (v.scheda().bombe.quante) levette(f, v, 640.0 + dx, 606.0 + dy, 11), targhetta(640, 622, "BOMBS");
}

}  // namespace kots
