// Il posto di pilotaggio del Nieuport 11, e del 27 che gli somiglia: niente cupolino, un parabrezza a mezzaluna, e la Vickers sul dorso [del 27 le fotografie mostrano il parabrezza e l'orlo; il resto è S, dossier 57].
// Sul Bébé non c'era una tavola: gli strumenti stavano sparsi, legati a una traversa e agli incastri; le manette a sinistra, la bussola in basso,
// il pulsatore di vetro sul circuito del ricino. Sul Ni.1625 della 77ª si vedono il cupolino di lamiera col suo vetro e un quadrante solo lì sotto.
// È una ricostruzione: che cosa c'era viene dalle fonti, il posto esatto di ogni cosa è una stima [F, M, S; dossier 33]
#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

namespace {
constexpr int CUPOLA = 176;                                        // mezza larghezza del cupolino
double arco(double d) { return 74 * std::pow(std::max(0.0, 1 - std::pow(std::abs(d) / CUPOLA, 2.4)), 0.62); }
}  // namespace

void Cabina::dipingi_nieuport() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    // --- il cupolino visto da dietro: l'orlo arrotolato, la lamiera in ombra, il vetro nel suo telaio
    if (ni27_) for (int x = CX - 212; x <= CX + 212; ++x) {      // la mezzaluna di celluloide nel suo filo di ferro, avvitata al dorso con quattro linguette
        const double d = x - CX, b = bordo(x), k0 = std::max(0.0, 1 - std::pow(std::abs(d) / 212, 2.6)), su = b - 50 * std::pow(k0, 0.50);
        for (int y = static_cast<int>(su); y < b + 2; ++y) {
            const double lato = 212 - std::abs(d), q = std::min<double>(y - su, lato * 0.8);
            if (q < 6) metti(x, y, tono(METALLO, std::clamp(0.34 + 0.44 * std::sin(PI * (q + 0.5) / 6.5) + 0.10 * (d < 0), 0.04, 0.95), x, y));      // il filo
            else if (q < 8) metti(x, y, METALLO.in(1));
            else if (b - y < 5) metti(x, y, tono(METALLO, 0.30 + 0.05 * (b - y), x, y));      // la staffa in basso
            else if (q < 26 && ret(x, y) > 0.93 + 0.003 * q) metti(x, y, OCRA.in(7));      // ingiallita verso il bordo
            else if (std::abs(std::remainder(d * 0.8 + y * 1.1, 151.0) - 30) < 1.4 && ret(x, y) > 0.45) metti(x, y, NUBE.in(9));
            else if (std::abs(std::remainder(d * 0.8 + y * 1.1, 151.0) - 38) < 0.8 && ret(x, y) > 0.6) metti(x, y, NUBE.in(8));
        }
    }
    else for (int x = CX - CUPOLA; x <= CX + CUPOLA; ++x) {
        const double d = x - CX, b = bordo(x), su = b - arco(d);
        for (int y = static_cast<int>(su); y < b + 2; ++y) {
            const double q = y - su, k = (b - y) / 74.0;
            const bool vetro = k > 0.20 && k < 0.74 && std::abs(d) < 82 - 26 * (k - 0.20);
            const double orlo = std::min({k - 0.20, 0.74 - k, (82 - 26 * (k - 0.20) - std::abs(d)) / 74});
            if (vetro && orlo > 0.045) {                           // si guarda attraverso; solo due riflessi
                if (std::abs(std::remainder(d * 0.9 + y, 97.0) - 20) < 1.2 && ret(x, y) > 0.4) metti(x, y, NUBE.in(9));
                continue;
            }
            double l = 0.30 + 0.10 * (trama(x * 0.05, y * 0.4, 931, 2) - 0.5) + 0.12 * std::exp(-std::pow((d + 90) / 40, 2));
            if (q < 6) l = 0.42 + 0.42 * std::sin(PI * (q + 0.5) / 6.5);                        // il bordo girato sul filo di ferro
            else if (q < 9) l -= 0.18;
            if (vetro) l = 0.62 + 0.25 * (k < 0.4 ? -1 : 1) * 0.6;
            else if (orlo > -0.07 && static_cast<int>(d + 900) % 17 == 0) l += 0.35;             // i ribattini attorno
            metti(x, y, tono(METALLO, std::clamp(l, 0.04, 0.95), x, y));
        }
    }
    // --- dietro la traversa, il serbatoio stagnato con due reggette e la cucitura, e sopra il buio sotto il cupolino
    constexpr int MEZZA = 338, SERB = 268;
    for (int y = 390; y < 640; ++y)
        for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
            const double q = y - bordo(x) - 17, d = x - CX;
            if (q < 0) continue;
            const double k = (y - 548) / 92.0;
            if (std::abs(d) < SERB && std::abs(k) < 1) {
                double l = 0.20 + 0.52 * std::sqrt(1 - k * k) * (0.62 - 0.42 * k) + 0.12 * (trama(x * 0.02, y * 0.05, 932, 3) - 0.5);
                if (const double r = std::abs(std::abs(d) - 172); r < 13) l += 0.10 * std::sqrt(1 - r * r / 169) + 0.05 - (r > 11 ? 0.20 : 0.0);
                else if (std::abs(d - 40) < 1.5) l -= 0.18;
                else if (std::abs(d - 40) < 5 && ret(x, y) > 0.5) l += 0.12;                      // lo stagno colato sulla cucitura
                if (SERB - std::abs(d) < 7) l -= 0.20;
                metti(x, y, tono(METALLO, std::clamp(l - 0.35 * std::exp(-q / 14.0) - (y < 494 ? 0.24 * (494 - y) / 14.0 : 0.0), 0.03, 0.95), x, y));
            } else if (y < 600) metti(x, y, tono(NERO, std::clamp(0.16 + 0.10 * (trama(x * 0.03, y * 0.05, 933, 2) - 0.5) + 0.0010 * (y - 420), 0.0, 0.5), x, y));
        }
    // --- la traversa di frassino, dove si lega tutto: spigoli smussati, squadrette ai capi
    for (int x = CX - MEZZA; x <= CX + MEZZA; ++x) {
        const double alto = 454 + 0.00006 * (x - CX) * (x - CX);
        for (int y = static_cast<int>(alto); y < alto + 42; ++y) {
            const double q = y - alto;
            if (q >= 28) {                                         // la sua ombra sul serbatoio
                if (ret(x, y) > (q - 28) / 14) metti(x, y, NERO.in(1));
                continue;
            }
            const double v = trama(x * 0.007, y * 0.06, 934, 3), fibra = trama(x * 0.04, y * 0.8, 935, 2) - 0.5;
            double l = 0.60 + 0.09 * std::sin((y + 34 * v) * 0.7) + 0.16 * fibra;
            if (q < 4) l += 0.20;
            else if (q > 23) l -= 0.24;
            const double capo = MEZZA - std::abs(x - CX);
            if (capo < 30) metti(x, y, tono(METALLO, std::clamp(0.52 - 0.012 * q + (capo > 28 ? -0.2 : 0.0), 0.05, 0.9), x, y));
            else metti(x, y, tono(LEGNO, std::clamp(l, 0.05, 0.95), x, y));
        }
    }
    for (int s : {-1, 1}) for (int k : {0, 1}) vite(CX + s * (MEZZA - 9 - 13 * k), 474 + 6 * k, METALLO);
    auto lastra = [&](int x0, int y0, int x1, int y1, Rampa r, double l) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const int e = std::min({x - x0, x1 - x, y - y0, y1 - y});
                metti(x, y, tono(r, std::clamp(l + 0.08 * (trama(x * 0.035, y * 0.31, 936, 3) - 0.5) + (e == 0 ? (x == x0 || y == y0 ? 0.20 : -0.20) : 0.0), 0.02, 0.98), x, y));
            }
    };
    // le cinghie che appendono l'altimetro, la staffa del contagiri, la targa
    lastra(578, 452, 588, 484, CUOIO, 0.50), lastra(624, 452, 634, 484, CUOIO, 0.50), vite(583, 458, OCRA), vite(629, 458, OCRA);
    lastra(474, 440, 486, 468, METALLO, 0.40);
    {
        const char* q = ni27_ ? "NIEUPORT  TYPE 27" : "NIEUPORT-MACCHI";
        static Tela prova;
        const int w = targhetta_.misura(q);
        lastra(CX - w / 2 - 6, 462, CX + w / 2 + 6, 477, OCRA, 0.60);
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        targhetta_.disegna(prova, 1, 1, q, NERO.in(0));
        for (int j = 0; j < 14; ++j) for (int i = 0; i < w + 4; ++i) if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(CX - w / 2 + i - 1, 465 + j, k);
    }
    // la carta, piegata sotto la celluloide e fermata alla traversa con due puntine: il Piave, le strade, un segno rosso
    for (int y = 486; y <= 552; ++y)
        for (int x = 352; x <= 432; ++x) {
            const int e = std::min({x - 352, 432 - x, y - 486, 552 - y});
            const double u = (x - 392) / 40.0, v = (y - 519) / 33.0, fiume = u * 0.9 + 0.35 * std::sin(v * 2.4) + 0.25 * v, piega = std::abs(x - 392) < 1 ? 0.18 : 0.0;
            std::uint8_t c = tono(TELA, 0.74 + 0.10 * (trama(x * 0.09, y * 0.09, 937, 2) - 0.5) - piega, x, y);
            if (std::abs(fiume) < 0.07) c = ACQUA.in(5);
            else if (std::abs(v - 0.5 * u + 0.35) < 0.025 || std::abs(u + 0.8 * v - 0.55) < 0.02) c = CUOIO.in(3);
            else if (std::abs(std::hypot(u + 0.45, v + 0.25) - 0.16) < 0.04) c = ROSSO.in(4);
            if (e < 3) c = tono(METALLO, e == 1 ? 0.75 : 0.40, x, y);
            metti(x, y, c);
        }
    vite(362, 482, OCRA), vite(422, 482, OCRA);
    lastra(94, 556, 150, 566, METALLO, 0.45);
}

void Cabina::quadro_nieuport(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const {
    Tela& t = p.tela();
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa());
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(8)) { piccole(t, x + dx, y + dy, q, c); };
    static const char* const BENZ[]{"0", "", "30", "", "60"};
    static const char* const GIRI[]{"4", "6", "8", "10", "12", "14"};
    static const char* const QUOTA[]{"0", "1", "2", "3", "4", nullptr};
    static const char* const ARIA[]{"0", "1", "2", "3"};
    static const char* const ORE[]{"12", "3", "6", "9", nullptr};
    static const char* const PIENO[]{"0", "", "1/2", "", "1"};
    const int nsb = static_cast<int>(v.serbatoi.size()), rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0;
    Q(1, 480, 424, 34, {true, -130, 130, 5, 4, GIRI, "GIRI", OCRA}, (giri - 400) / 1000, scossa);      // l'unico al suo posto certo: sotto il cupolino [M]
    Q(0, 256, 466, 22, {false, -120, 120, 4, 2, ni27_ ? PIENO : BENZ, nullptr, OCRA}, livello, 0.012), targhetta(214, 465, "BENZ.", NERO.in(1));
    Q(2, 606, 500, 40, {false, 0, -360, 5, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 5000, 0.0, 0.995));      // appeso alle cinghie, che la vibrazione non lo prenda
    {
        const double ora = 9.4 + v.tempo / 3600, cx = 712 + dx, cy = 466 + dy;
        Q(3, 712, 466, 19, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (!v.quadro_rotto[3]) {
            const double g = std::fmod(ora, 1.0) * 2 * PI;
            segmento(t, cx, cy, cx + std::sin(g) * 14, cy - std::cos(g) * 14, 0.8, 0.5, NERO.in(0));
        }
    }
    {   // il pulsatore: finché la pompa batte, il ricino salta nella campana di vetro
        const int x = 324 + dx, y = 452 + dy;
        const double batte = m.olio_p > 0.12 ? 0.5 + 0.5 * std::sin(m.pompa_fase * 2 * PI) : 0.0;
        f.push_back({x + 0.0, y + 17.0, 8, x + 0.0, y + 17.0, 8, 0, OCRA, -0.05, 0.7}), f.push_back({x + 0.0, y + 24.0, 2.8, x - 3.0, y + 88.0, 2.8, -2, OCRA, -0.12, 0.6});
        if (!v.quadro_rotto[5]) {
            for (int j = -16; j <= 12; ++j)
                for (int i = -10; i <= 10; ++i) {
                    const double e = j < -4 ? std::hypot(i / 10.0, (j + 4) / 12.0) : std::abs(i) / 10.0;
                    if (e > 1 || x + i < 0 || y + j < 0 || x + i >= W || y + j >= H) continue;
                    const double pelo = 9.0 - (m.olio_p > 0.12 ? 4 + 13 * batte : 2.0);
                    std::uint8_t c = j > pelo ? tono(OCRA, 0.50 - 0.03 * i + (j < pelo + 1.5 ? 0.25 : 0.0), x + i, y + j) : tono(GRIGIOAZZURRO, 0.50 - 0.03 * i, x + i, y + j);
                    if (e > 0.88) c = GRIGIOAZZURRO.in(2);
                    if (i == -5 && j > -10 && j < 7) c = NUBE.in(11);
                    t.pixel(x + i, y + j, c);
                }
        } else f.push_back({x - 8.0, y + 8.0, 1.2, x + 5.0, y + 2.0, 0.8, 2, NUBE, 0.1, 0.9});
        targhetta(346, 465, "OLIO", NERO.in(1));
    }
    {   // l'interruttore dei magneti: porcellana e ottone
        const double x = 778.0 + dx, y = 466.0 + dy, g = v.comandi.contatto ? 0.75 : -0.75;
        f.push_back({x, y, 12, x, y, 12, 0, BIANCO, -0.10, 0.6}), f.push_back({x, y, 3.4, x + 11 * std::sin(g), y - 13 * std::cos(g), 2.8, 8, OCRA, 0.05, 0.9});
        targhetta(748, 465, "CONT.", NERO.in(1));
    }
    {   // il rubinetto, sul serbatoio
        const double x = 520.0 + dx, y = 574.0 + dy, g = !v.comandi.benzina ? PI / 2 : rub == 0 ? 0.0 : PI;
        f.push_back({x, y, 9, x, y, 9, 0, OCRA, -0.06, 0.7}), f.push_back({x - 13 * std::cos(g), y - 13 * std::sin(g), 2.8, x + 13 * std::cos(g), y + 13 * std::sin(g), 2.8, 7, OCRA, 0.08, 0.8});
        targhetta(520, 592, v.comandi.benzina ? "APERTO" : "CHIUSO");
    }
    plastica(p, f, luce), f.clear();
    if (v.razzi) {                      // l'interruttore dei Le Prieur, avvitato in fretta sulla traversa
        const double x = 672.0 + dx, y = 468.0 + dy, giu = v.razzi_su() && v.comandi.bombe ? 1 : -1;
        f.push_back({x, y, 7, x, y, 7, 0, NERO, 0.10, 0.4}), f.push_back({x, y, 2.4, x, y + 9 * giu, 2.2, 6, OCRA, 0.06, 0.9});
        targhetta(672, 456, "RAZZI", NERO.in(1));
    }
    bussola(t, v, CX + 246 + dx, 796 + dy, 36);                    // sul pavimento, a destra: per leggerla bisogna abbassare la testa
    Q(4, 252, 604, 19, {false, -110, 110, 3, 2, ARIA, nullptr, OCRA}, aria / 0.30, 0.01), targhetta(252, 630, "ARIA");
    const double corsa = v.comandi.pompa ? 13 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0, px = 180.0 + dx, py = 650.0 + dy;
    f.push_back({px, py + 22, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
    f.push_back({109.0 + dx, 532.0 + dy, 22, 109.0 + dx, 532.0 + dy, 22, -18, METALLO, -0.18, 0.5}), targhetta(110, 548, "GAS  ARIA", BIANCO.in(6));
}

}  // namespace kots
