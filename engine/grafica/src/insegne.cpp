#include "insegne.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace kots {

namespace {
using namespace rampa;
struct P2 { double x, y; };
template <std::size_t N> bool dentro(const std::array<P2, N>& p, double x, double y) {
    bool d = false;
    for (std::size_t i = 0, j = N - 1; i < N; j = i++)
        if ((p[i].y > y) != (p[j].y > y) && x < (p[j].x - p[i].x) * (y - p[i].y) / (p[j].y - p[i].y) + p[i].x) d = !d;
    return d;
}
double tratto(double x, double y, P2 a, P2 b) {      // distanza da un segmento
    const double ux = b.x - a.x, uy = b.y - a.y, k = std::clamp(((x - a.x) * ux + (y - a.y) * uy) / (ux * ux + uy * uy), 0.0, 1.0);
    return std::hypot(x - a.x - k * ux, y - a.y - k * uy);
}
double ovale(double x, double y, double cx, double cy, double rx, double ry) { return std::hypot((x - cx) / rx, (y - cy) / ry); }

// Tutte le figure guardano a sinistra, cioè verso il muso; x, y in −1…1
constexpr std::array CAVALLO{P2{-0.62, 0.60}, P2{-0.61, 0.71}, P2{-0.43, 0.88}, P2{-0.37, 1.00}, P2{-0.29, 0.89}, P2{-0.13, 0.79}, P2{0.00, 0.58}, P2{0.07, 0.36}, P2{0.20, 0.12}, P2{0.38, -0.04}, P2{0.50, -0.18}, P2{0.50, -0.37}, P2{0.37, -0.52},
                             P2{0.44, -0.66}, P2{0.35, -0.88}, P2{0.40, -1.00}, P2{0.18, -1.00}, P2{0.22, -0.86}, P2{0.25, -0.67}, P2{0.13, -0.53}, P2{0.03, -0.47}, P2{-0.02, -0.60}, P2{-0.13, -0.66}, P2{-0.12, -0.86}, P2{-0.31, -0.91}, P2{-0.31, -0.80},
                             P2{-0.24, -0.77}, P2{-0.27, -0.58}, P2{-0.10, -0.40}, P2{-0.16, -0.18}, P2{-0.25, 0.00}, P2{-0.42, -0.03}, P2{-0.61, -0.16}, P2{-0.60, -0.31}, P2{-0.75, -0.31}, P2{-0.78, -0.10}, P2{-0.50, 0.12}, P2{-0.36, 0.17}, P2{-0.50, 0.23},
                             P2{-0.73, 0.19}, P2{-0.80, 0.03}, P2{-0.93, 0.10}, P2{-0.84, 0.32}, P2{-0.52, 0.39}, P2{-0.31, 0.36}, P2{-0.29, 0.54}, P2{-0.38, 0.62}, P2{-0.52, 0.53}};
constexpr std::array CODA_CAVALLO{P2{0.42, -0.05}, P2{0.60, 0.03}, P2{0.79, -0.09}, P2{0.86, -0.34}, P2{0.76, -0.62}, P2{0.72, -0.40}, P2{0.66, -0.22}, P2{0.57, -0.13}, P2{0.48, -0.17}};
constexpr std::array GRIFONE{P2{-0.68, 0.52}, P2{-0.60, 0.72}, P2{-0.43, 0.85}, P2{-0.35, 1.00}, P2{-0.28, 0.84}, P2{-0.16, 0.70}, P2{-0.06, 0.46}, P2{0.02, 0.62}, P2{0.16, 0.86}, P2{0.46, 1.00}, P2{0.40, 0.84}, P2{0.64, 0.82}, P2{0.52, 0.66}, P2{0.72, 0.57},
                             P2{0.52, 0.46}, P2{0.65, 0.31}, P2{0.40, 0.22}, P2{0.24, 0.02}, P2{0.40, -0.16}, P2{0.46, -0.40}, P2{0.34, -0.62}, P2{0.46, -0.80}, P2{0.44, -1.00}, P2{0.13, -1.00}, P2{0.24, -0.84}, P2{0.10, -0.60}, P2{-0.04, -0.66}, P2{-0.10, -0.86},
                             P2{-0.35, -0.91}, P2{-0.22, -0.70}, P2{-0.20, -0.46}, P2{-0.14, -0.16}, P2{-0.26, 0.00}, P2{-0.50, -0.10}, P2{-0.66, -0.27}, P2{-0.79, -0.14}, P2{-0.60, 0.06}, P2{-0.36, 0.16}, P2{-0.60, 0.16}, P2{-0.80, 0.05}, P2{-0.89, 0.20},
                             P2{-0.66, 0.32}, P2{-0.34, 0.36}, P2{-0.30, 0.54}, P2{-0.44, 0.63}};
constexpr std::array CODA_GRIFONE{P2{0.42, -0.30}, P2{0.66, -0.30}, P2{0.80, -0.10}, P2{0.72, 0.10}, P2{0.86, 0.18}, P2{0.93, -0.08}, P2{0.78, -0.40}, P2{0.44, -0.44}};
constexpr std::array FALCO{P2{-0.97, 0.00}, P2{-0.87, 0.14}, P2{-0.70, 0.17}, P2{-0.50, 0.12}, P2{-0.34, 0.40}, P2{-0.06, 0.72}, P2{0.38, 0.94}, P2{0.31, 0.75}, P2{0.52, 0.73}, P2{0.37, 0.55}, P2{0.52, 0.48}, P2{0.31, 0.33}, P2{0.26, 0.12}, P2{0.60, 0.14}, P2{0.97, 0.28},
                           P2{0.88, 0.04}, P2{0.97, -0.16}, P2{0.56, -0.09}, P2{0.24, -0.14}, P2{0.31, -0.42}, P2{0.17, -0.37}, P2{0.11, -0.62}, P2{-0.02, -0.49}, P2{-0.14, -0.72}, P2{-0.26, -0.42}, P2{-0.40, -0.14}, P2{-0.60, -0.10}, P2{-0.80, -0.07}, P2{-0.89, -0.11}};

// La lupa della 79ª, ricalcata dalla fotografia dello schieramento [F, dossier 57]: magra, il muso alzato, la coda bassa. È lunga più di due volte la sua altezza
constexpr std::array LUPA{P2{-2.20, 0.55}, P2{-1.75, 0.78}, P2{-1.62, 1.02}, P2{-1.51, 0.84}, P2{-1.20, 0.85}, P2{-0.45, 0.79}, P2{0.31, 0.76}, P2{0.97, 0.78}, P2{1.33, 0.56}, P2{1.53, 0.13}, P2{1.95, -0.20}, P2{2.22, -0.24}, P2{2.16, -0.33}, P2{1.84, -0.33}, P2{1.47, -0.15}, P2{1.45, -0.40}, P2{1.60, -0.93}, P2{1.56, -1.00}, P2{1.35, -1.02}, P2{1.38, -0.89}, P2{1.24, -0.56}, P2{0.91, -0.18}, P2{0.20, -0.11}, P2{-0.20, -0.22}, P2{-0.33, -0.56}, P2{-0.25, -0.95}, P2{-0.27, -1.02}, P2{-0.47, -1.03}, P2{-0.45, -0.91}, P2{-0.56, -0.53}, P2{-0.82, -0.19}, P2{-1.18, 0.05}, P2{-1.40, 0.26}, P2{-1.76, 0.40}, P2{-2.07, 0.44}};

int teschio(double x, double y, bool tibie) {        // 0 niente, 1 osso, 2 vuoto
    x = std::abs(x);
    const bool cranio = ovale(x, y, 0, 0.34, 0.54, 0.52) < 1, mascella = x < 0.30 && y > -0.38 && y < 0.05;
    if (cranio || mascella) {
        if (ovale(x, y, 0.23, 0.24, 0.155, 0.15) < 1 || (y > -0.02 && y < 0.12 && x < 0.07 * (0.12 - y) / 0.12)) return 2;
        if (y < -0.12 && y > -0.38 && (std::abs(std::remainder(x, 0.12)) < 0.018 || std::abs(y + 0.24) < 0.018)) return 2;
        return 1;
    }
    if (!tibie) return 0;
    const double g = std::min(tratto(x, y, {-0.8, -0.12}, {0.8, -0.86}), tratto(x, y, {0.8, -0.12}, {-0.8, -0.86}));
    if (g < 0.075) return 1;
    for (const P2 k : {P2{0.82, -0.03}, P2{0.90, -0.17}, P2{0.90, -0.80}, P2{0.80, -0.93}}) if (std::hypot(x - k.x, y - k.y) < 0.105) return 1;
    return 0;
}
int seme(int quale, double x, double y) {            // i quattro semi delle carte: cuori, quadri, fiori, picche. 1: rosso, 2: nero
    const double a = std::abs(x);
    auto cuore = [](double u, double v) { v = v * 1.05 + 0.12; const double q = u * u + v * v - 0.42; return q * q * q - u * u * v * v * v * 1.25 < 0; };
    const bool gambo = a < 0.10 + 0.20 * std::max(0.0, -y - 0.55) && y > -0.95 && y < 0;
    if (quale == 0) return cuore(x, y) ? 1 : 0;
    if (quale == 1) return a / 0.62 + std::abs(y) / 0.85 < 1 ? 1 : 0;
    if (quale == 2) return std::hypot(x, y - 0.42) < 0.36 || std::hypot(a - 0.38, y + 0.14) < 0.36 || gambo ? 2 : 0;
    return cuore(x, -y - 0.10) || gambo ? 2 : 0;
}
bool cifra(char c, double x, double y) {             // a pennello, con la squadra: x, y in −1…1
    const double g = 0.19;
    auto anello = [&](double cy, double rx, double ry) { return std::abs(ovale(x, y, 0, cy, rx, ry) - 1) * std::min(rx, ry) < g * 0.95; };
    switch (c) {
        case 'L': return tratto(x, y, {-0.42, 0.85}, {-0.42, -0.80}) < g || tratto(x, y, {-0.42, -0.80}, {0.48, -0.80}) < g;
        case 'G': return (anello(0, 0.60, 0.82) && !(x > 0.05 && y > -0.02 && y < 0.40)) || tratto(x, y, {0.10, -0.12}, {0.58, -0.12}) < g * 0.8 || tratto(x, y, {0.58, -0.12}, {0.58, -0.55}) < g * 0.8;
        case '7': return tratto(x, y, {-0.50, 0.80}, {0.50, 0.80}) < g || tratto(x, y, {0.50, 0.80}, {-0.12, -0.80}) < g;
        case '6': return anello(-0.40, 0.42, 0.42) || (std::abs(ovale(x, y, 0.38, -0.36, 0.80, 1.18) - 1) * 0.80 < g && y > -0.35 && x < 0.40);
        case '8': return anello(0.42, 0.34, 0.38) || anello(-0.40, 0.42, 0.42);
        default: return false;
    }
}
bool stellina(double x, double y) {
    const double r = std::hypot(x, y), g = std::abs(std::remainder(std::atan2(x, y), 2 * PI / 5));
    const double nx = 0.40 * std::sin(PI / 5), ny = 0.40 * std::cos(PI / 5) - 1;
    return nx * (r * std::cos(g) - 1) - ny * r * std::sin(g) < 0;
}
struct Fianco_ { double x, z, r; };                    // il mezzo del fianco, dietro l'abitacolo
Fianco_ fianco_di(int tipo) {
    switch (tipo) {
        case 0: return {-1.72, 0.06, 0.27};
        case 1: return {-1.95, 0.02, 0.28};
        case 18: return {-1.92, 0.04, 0.27};
        case 6: return {-1.95, 0.03, 0.29};
        case 12: return {-1.80, 0.105, 0.25};
        case 14: return {-1.62, 0.075, 0.225};
        case 13: return {-1.85, 0.06, 0.27};
        case 8: return {-1.78, 0.085, 0.27};
        case 17: return {-2.14, -0.02, 0.24};
        case 22: return {-1.98, 0.085, 0.205};      // [M] sulla fotografia
        default: return {-1.85, 0.06, 0.29};
    }
}
// Lettere e cifre dipinte a pennello piatto: spezzate su una griglia di 3 × 5, «xy», y dal basso; la sbarra stacca il pennello
const char* TRATTI(char c) {
    switch (c) {
        case 'A': return "0003142320|0222"; case 'B': return "00041423120212211000"; case 'C': return "2314030110 21"; case 'D': return "000414232110 00"; case 'E': return "24040020|0212"; case 'F': return "240400|0212";
        case 'G': return "23140301102122 12"; case 'H': return "0004|2024|0222"; case 'I': return "1014"; case 'J': return "2421100 1"; case 'K': return "0004|2402|0220"; case 'L': return "040020"; case 'M': return "0004122420";
        case 'N': return "00042024"; case 'O': return "1403011021 2314"; case 'P': return "0004142322 1202"; case 'Q': return "14030110212314|1220"; case 'R': return "0004142322 1202|1220"; case 'S': return "2314030212211001"; case 'T': return "0424|1410";
        case 'U': return "040110 2124"; case 'V': return "041024"; case 'W': return "0400122024"; case 'X': return "0420|0024"; case 'Y': return "0412|2412|1210"; case 'Z': return "04240020";
        case '0': return "14030110212314"; case '1': return "031410"; case '2': return "031423220020"; case '3': return "0414231221100 0|1202"; case '4': return "14012 1|2320"; case '5': return "2404021221100 0"; case '6': return "24130110211202"; case '7': return "042410"; case '8': return "140312231 4|1201102112"; case '9': return "201123140312 22";
        default: return "";
    }
}
bool pennello(char c, double x, double y) {
    bool ho = false;
    P2 prima{};
    int meta = -1;
    for (const char* s = TRATTI(c); *s; ++s) {
        if (*s == ' ') continue;
        if (*s == '|') { ho = false, meta = -1; continue; }
        if (meta < 0) { meta = *s - '0'; continue; }
        const P2 q{(meta - 1) * 0.52, (*s - '0' - 2) * 0.42};
        if (ho && tratto(x, y, prima, q) < 0.155) return true;
        prima = q, ho = true, meta = -1;
    }
    return false;
}
// ---- i segni di chi gioca. x, y in −1…1, y in alto; letti da sinistra a destra
bool emblema(int quale, char lettera, double x, double y) {
    const double a = std::abs(x), r = std::hypot(x, y);
    switch (quale) {
        case 0: return stellina(x, y);
        case 1: return seme(0, x, y) != 0;
        case 2: return seme(1, x, y) != 0;
        case 3: return seme(2, x, y) != 0;
        case 4: return seme(3, x, y) != 0;
        case 5: return (std::abs(ovale(x, y, 0, 0.12, 0.62, 0.72) - 1) < 0.24 && y > -0.62) || (y > -0.80 && y <= -0.58 && std::abs(a - 0.50) < 0.20);      // ferro di cavallo, a punte in giù
        case 6: return dentro(std::array{P2{0.30, 1.0}, P2{-0.52, -0.06}, P2{-0.04, -0.02}, P2{-0.34, -1.0}, P2{0.54, 0.22}, P2{0.08, 0.18}}, x, y);              // fulmine
        case 7: return r < 0.90 && std::hypot(x - 0.38, y - 0.10) > 0.72;                                                                                   // luna
        case 8: { const double g = std::remainder(std::atan2(y, x), PI / 6); return r < 0.46 || (r > 0.54 && r < 0.98 && std::abs(g) < 0.17 * (1.05 - r) / 0.5); }    // sole
        case 9: return std::abs(std::hypot(x, y - 0.74) - 0.17) < 0.075 || (a < 0.085 && y < 0.58 && y > -0.86) || (std::abs(y - 0.36) < 0.07 && a < 0.40) || (std::abs(std::hypot(x, y + 0.16) - 0.68) < 0.10 && y < -0.30) || (a > 0.44 && a < 0.80 && std::abs(y + 0.32) < 0.16 * (1 - std::abs(a - 0.62) / 0.18));
        case 10: return (std::abs(y) < 0.11 && x > -0.45 && x < 0.95) || (x <= -0.35 && x > -1.0 && std::abs(y) < 0.50 * (x + 1.0) / 0.65) || (x > 0.55 && x < 1.0 && std::abs(std::abs(y) - (x - 0.55) * 0.7) < 0.12);       // freccia, verso sinistra
        case 11: { for (int k = 0; k < 4; ++k) { const double w = k * PI / 2 + PI / 4, cx = 0.44 * std::cos(w), cy = 0.12 + 0.44 * std::sin(w); if (std::hypot(x - cx, y - cy) < 0.40) return !(tratto(x, y, {0, 0.12}, {cx * 1.7, 0.12 + (cy - 0.12) * 1.7}) < 0.03 && r > 0.25); } return tratto(x, y, {0, 0}, {0.22, -0.95}) < 0.07; }
        case 12: return dentro(std::array{P2{-0.98, 0.10}, P2{-0.66, 0.26}, P2{-0.36, 0.20}, P2{0.10, 0.96}, P2{0.20, 0.90}, P2{0.08, 0.16}, P2{0.46, 0.06}, P2{1.0, 0.42}, P2{0.62, -0.02}, P2{0.98, -0.30}, P2{0.36, -0.14}, P2{0.00, -0.18}, P2{0.16, -0.86}, P2{0.05, -0.90}, P2{-0.40, -0.10}, P2{-0.70, -0.04}}, x, y);      // rondine
        case 13: return a < 0.86 && std::abs(y) < 0.86 && (static_cast<int>(std::floor((x + 0.86) / 0.43)) + static_cast<int>(std::floor((y + 0.86) / 0.43))) % 2 == 0;        // scacchi
        case 14: return r < 0.30 || (r > 0.52 && r < 0.68) || (r > 0.86 && r < 1.0);         // bersaglio
        case 15: return tratto(x, y, {-0.72, -0.72}, {0.72, 0.72}) < 0.20 || tratto(x, y, {-0.72, 0.72}, {0.72, -0.72}) < 0.20;      // ics
        case 16: return pennello(lettera, x, y);
        default: return false;
    }
}
// Il corvo della Jasta 39: posato, di profilo, il becco verso il muso [il fatto è F-d, dossier 46; la figura è S]. 1 penne, 2 becco e zampe, 3 l'occhio
int corvo(double x, double y) {
    static constexpr const char* A[]{
        "......######..............",
        "....##########............",
        "..o###..#######...........",
        "ooo####.########..........",
        "oooo############..........",
        "...oo############.........",
        ".....#############........",
        ".....###############......",
        ".....################.....",
        "......##############.###..",
        "......###############.##..",
        ".......################...",
        "........################..",
        "..........###############.",
        "............####.#########",
        "............o..o....######",
        "...........o..o.......###.",
        "..........ooooooo........."};
    const int i = static_cast<int>(std::floor((x + 1) * 13)), j = static_cast<int>(std::floor((1 - y) * 9));
    if (i < 0 || j < 0 || i > 25 || j > 17) return 0;
    if (std::hypot(x + 0.46, y - 0.68) < 0.075) return 3;
    return A[j][i] == '#' || A[j][i] == '.' ? A[j][i] == '#' : 2;
}
// La testa di diavolo di Boldt, Jasta 31: rossa, le corna più chiare, forse gialle [F, dossier 46; il disegno è S]. 1 rosso, 2 corna, 3 nero, 4 denti
int diavolo(double x, double y) {
    const double a = std::abs(x), faccia = ovale(a, y, 0, -0.10, 0.60, 0.80);
    if (y > 0.38 && std::hypot(a - 0.16, y - 0.52) > 0.46 && std::hypot(a - 0.36, y - 0.42) < 0.50 && a > 0.24) return 2;
    if (a > 0.52 && a < 0.92 && std::abs(y - 0.14 - 0.35 * (a - 0.52)) < 0.15 * (0.95 - a) / 0.4) return 1;                 // le orecchie
    if (y < -0.72 && y > -1.05 && a < 0.16 * (y + 1.05) / 0.33) return 3;                                                    // il pizzetto
    if (faccia > 1) return 0;
    if (std::abs(y - 0.24 - 0.42 * (a - 0.10)) < 0.055 && a > 0.08 && a < 0.50) return 3;                                    // le sopracciglia
    if (const double o = ovale(a, y, 0.27, 0.10, 0.15, 0.09); o < 1) return o < 0.45 ? 3 : 4;
    if (y < -0.08 && y > -0.24 && a < 0.11) return a > 0.045 && y < -0.16 ? 3 : 1;
    const double b = -0.46 + 0.34 * a * a;
    if (a < 0.40 && y > b - 0.13 * (1 - a / 0.42) - 0.02 && y < b + 0.05) return std::remainder(x, 0.16) > -0.055 && y > b - 0.06 ? 4 : 3;
    return 1;
}
const Rampa COLORE_R[]{BIANCO, NERO, ROSSO, OCRA, VERDE, BLU};
constexpr double COLORE_A[]{-0.02, 0.02, 0.00, 0.30, -0.02, 0.10};
}  // namespace

Personale personale_di(const std::string& k) {
    Personale m;
    if (!k.starts_with("mio:")) return m;
    std::array<std::string, 6> v{};
    std::size_t i = 0;
    for (const char c : k.substr(4)) if (c == ':') { if (++i >= v.size()) return m; } else v[i] += c;
    static constexpr const char* E[]{"stella", "cuore", "quadri", "fiori", "picche", "ferro", "fulmine", "luna", "sole", "ancora", "freccia", "quadrifoglio", "rondine", "scacchi", "bersaglio", "ics"};
    static constexpr const char* C[]{"bianco", "nero", "rosso", "giallo", "verde", "blu"};
    auto colore = [&](const std::string& s) { for (int q = 0; q < 6; ++q) if (s == C[q]) return q; return -1; };
    for (int q = 0; q < 16; ++q) if (v[0] == E[q]) m.emblema = q;
    if (v[0].size() == 1 && ((v[0][0] >= 'A' && v[0][0] <= 'Z') || (v[0][0] >= '0' && v[0][0] <= '9'))) m.emblema = 16, m.lettera = v[0][0];
    m.c_e = true, m.colore = std::max(0, colore(v[1])), m.tondo = colore(v[2]), m.fascia = colore(v[3]), m.muso = colore(v[4]), m.sotto = insegna_di(v[5]);
    return m;
}

void dipingi_mio(const Personale& m, int tipo, Pelle_ dove, V3 P, V3 N, Tinta& t) {
    if (t.buco || (t.r.base == CUOIO.base && t.lucido <= 0)) return;
    auto tinge = [&](int c) { t.r = COLORE_R[c], t.alb = COLORE_A[c] + 0.35 * std::clamp(t.alb, -0.2, 0.2), t.lucido = std::max(t.lucido, 0.18); };
    if (dove == Pelle_::cofano) { if (m.muso >= 0) tinge(m.muso); return; }
    if (dove != Pelle_::fianco) return;
    const Fianco_ q = tipo == 10 ? Fianco_{-2.58, 0.08, 0.20} : fianco_di(tipo);        // sul Camel lì c'è la coccarda: si sta dietro, e la fascia ancora più indietro
    if (m.fascia >= 0 && std::abs(P.x - (tipo == 10 ? -2.98 : q.x - 1.02)) < (tipo == 10 ? 0.07 : 0.10)) tinge(m.fascia);       // dietro l'emblema, davanti alla coda
    if (m.emblema < 0 || std::abs(N.y) < 0.5) return;
    const double avanti = (q.x - P.x) / q.r, y = (P.z - q.z) / q.r;
    if (std::abs(avanti) > 1.2 || std::abs(y) > 1.2) return;
    const bool simbolo = m.emblema == 10 || m.emblema == 12;        // chi ha un verso guarda il muso, su tutti e due i lati
    const double x = simbolo || P.y > 0 ? avanti : -avanti, k = m.tondo >= 0 ? 0.66 : 0.98;
    if (m.tondo >= 0 && std::hypot(avanti, y) < 1) tinge(m.tondo);
    if (emblema(m.emblema, m.lettera, x / k, y / k)) tinge(m.colore);
}

Insegna insegna_di(const std::string& k) {
    static constexpr const char* N[]{"", "senza", "cavallino", "grifone", "teschio", "quattro_assi", "civetta", "falco", "lettera_l", "lettera_g", "brumowski", "anello", "tre_anelli", "numero_7", "numero_6", "astolfi", "corvo_bianco", "corvo_nero", "strisce", "diavolo", "lupa", "sq28", "sq45", "sq66", "barker", "barker_139", "b5648", "b7283", "b6424", "d8101"};
    for (std::size_t i = 0; i < std::size(N); ++i) if (k == N[i]) return static_cast<Insegna>(i);
    return Insegna::senza;
}

void dipingi(Insegna i, int tipo, Pelle_ dove, V3 P, V3 N, double mpp, Tinta& t) {
    if (i <= Insegna::senza || i >= Insegna::sq28 || t.buco) return;
    const bool cuoio = t.r.base == CUOIO.base && t.lucido <= 0;      // l'orlo dell'abitacolo
    auto tinge = [&](Rampa r, double alb) { t.r = r, t.alb = alb + 0.35 * std::clamp(t.alb, -0.2, 0.2), t.lucido = std::max(t.lucido, 0.18); };
    if (cuoio) return;
    if (i == Insegna::brumowski && t.r.base != BIANCO.base && t.r.base != NERO.base && t.r.base != METALLO.base) t.r = ROSSO, t.alb = 0.8 * t.alb + 0.02, t.lucido = std::max(t.lucido, 0.2);
    if (dove != Pelle_::fianco) return;
    if (i == Insegna::anello || i == Insegna::tre_anelli) {       // attorno alla fusoliera, davanti alla coda
        for (int k = 0; k < (i == Insegna::anello ? 1 : 3); ++k)
            if (std::abs(P.x + (i == Insegna::anello ? 3.05 : 2.70 + 0.32 * k)) < (i == Insegna::anello ? 0.13 : 0.075)) tinge(BIANCO, -0.02);
        return;
    }
    if (i == Insegna::strisce) {                                // Loeser: tutto il fusto a strisce bianche e d'un colore scuro, rosso o nero. La fotografia non decide [dossier 46]; qui è rosso [S]
        if (P.x < -1.42 && t.r.base == COMPENSATO.base) tinge(std::remainder(P.x + 1.42, 0.36) > 0 ? BIANCO : ROSSO, -0.02);
        return;
    }
    if (std::abs(N.y) < 0.5) return;
    const Fianco_ q = fianco_di(tipo);
    const bool sinistro = P.y > 0;
    const double avanti = (q.x - P.x) / q.r, y = (P.z - q.z) / q.r, letto = sinistro ? avanti : -avanti;      // avanti: −1 verso il muso. letto: da sinistra a destra per chi guarda
    const double u = sinistro ? -P.x : P.x;
    auto matricola = [&](const char* s, double coda, double h) {
        const double lungo = 6.0 / 7 * h * static_cast<double>(std::char_traits<char>::length(s)), u0 = sinistro ? -coda : coda - lungo;
        if (scritta(s, (u - (sinistro ? -coda - 0.0 : u0)) / h, (P.z - q.z + 0.5 * h) / h)) t.r = NERO, t.alb = 0.06;
    };
    if (i == Insegna::civetta) matricola("153.221", -2.50, 0.17);
    if (i == Insegna::lettera_l) matricola("115.32", -2.50, 0.17);
    if (std::abs(avanti) > 2.6 || std::abs(y) > 1.25) return;
    const bool nitido = mpp < 0.02;
    switch (i) {
        case Insegna::cavallino:                     // a sinistra il cavallino, a destra il grifone della squadriglia
            if (sinistro ? dentro(CAVALLO, avanti, y) || dentro(CODA_CAVALLO, avanti, y) : dentro(GRIFONE, avanti, y) || dentro(CODA_GRIFONE, avanti, y)) tinge(NERO, -0.14);
            break;
        case Insegna::grifone: if (dentro(GRIFONE, avanti, y) || dentro(CODA_GRIFONE, avanti, y)) tinge(NERO, -0.14); break;
        case Insegna::corvo_bianco: case Insegna::corvo_nero:
            if (const int k = corvo(avanti / 1.25, y); k) k == 1 ? tinge(i == Insegna::corvo_nero ? NERO : BIANCO, i == Insegna::corvo_nero ? 0.02 : -0.03) : tinge(k == 2 ? OCRA : i == Insegna::corvo_nero ? BIANCO : NERO, 0.0);
            break;
        case Insegna::lupa: if (dentro(LUPA, avanti, y)) tinge(NERO, 0.0); break;
        case Insegna::diavolo:
            if (const int k = diavolo(avanti, y); k) k == 1 ? tinge(ROSSO, 0.0) : k == 2 ? tinge(OCRA, 0.20) : k == 3 ? tinge(NERO, 0.0) : tinge(BIANCO, -0.03);
            break;
        case Insegna::teschio: if (teschio(avanti, y, true) == 1) tinge(NERO, -0.14); break;
        case Insegna::brumowski: if (const int k = teschio(avanti, y - 0.05, false); k) k == 1 ? tinge(BIANCO, -0.03) : tinge(NERO, 0.0); break;
        case Insegna::falco:
            if (const double a = avanti / 1.55, b = y / 1.35; dentro(FALCO, a, b)) {
                tinge(NERO, -0.12);
                if (nitido && b > 0.30 && std::remainder(a * 0.8 - b * 0.55, 0.16) > 0.045) t.r = CUOIO, t.alb = -0.30;       // le penne
                if (std::hypot(a + 0.82, b - 0.07) < 0.035) tinge(BIANCO, 0.0);
            }
            break;
        case Insegna::civetta: {
            const double x = std::abs(avanti);
            const bool corpo = ovale(x, y, 0, -0.18, 0.52, 0.72) < 1, testa = ovale(x, y, 0, 0.42, 0.50, 0.42) < 1, ciuffo = y > 0.62 && y < 1.0 && std::abs(x - 0.36) < 0.16 * (1.0 - y) / 0.38;
            if (corpo || testa || ciuffo) {
                tinge(BIANCO, -0.06);
                if (std::abs(ovale(x, y, 0, -0.18, 0.52, 0.72) - 0.93) < 0.09 && !testa) tinge(NERO, 0.10);
                else if (corpo && !testa && y < 0.05 && std::hypot(std::remainder(x + (static_cast<int>(std::floor((y + 2) / 0.17)) % 2 ? 0.085 : 0), 0.17), std::remainder(y, 0.17)) < 0.045) tinge(CUOIO, 0.05);
                if (corpo && x > 0.34 && y < 0.05) tinge(CUOIO, 0.0);                   // le ali chiuse
                const double o = std::hypot(x - 0.21, y - 0.42);
                if (o < 0.20) tinge(OCRA, 0.12);
                if (o < 0.10 || std::abs(o - 0.20) < 0.035) tinge(NERO, 0.0);
                if (x < 0.07 * (y - 0.10) / 0.16 && y > 0.10 && y < 0.30) tinge(NERO, 0.0);
            }
            if (y < -0.84 && y > -0.96 && x < 0.75) tinge(LEGNO, -0.2);                 // il ramo
            break;
        }
        case Insegna::lettera_l: if (cifra('L', letto, y)) tinge(NERO, -0.12); break;
        case Insegna::lettera_g: if (cifra('G', letto, y)) tinge(BIANCO, -0.02); break;
        case Insegna::numero_7: if (cifra('7', letto, y)) tinge(NERO, -0.14); break;
        case Insegna::numero_6: if (cifra('6', letto, y)) tinge(NERO, -0.14); break;
        case Insegna::astolfi:
            if (cifra('8', (letto - 0.72) / 0.85, y / 0.85)) tinge(BIANCO, -0.02);
            if (stellina((letto + 0.72) / 0.62, (y + 0.03) / 0.62)) tinge(BIANCO, -0.02);
            break;
        case Insegna::quattro_assi:
            for (int k = 0; k < 4; ++k) {
                const double x = (letto - (k - 1.5) * 0.98) / 0.42, z = y / 0.66;          // quattro carte in fila
                if (std::abs(x) > 1 || std::abs(z) > 1) continue;
                tinge(BIANCO, -0.02);
                if (const int s = seme(k, x / 0.72, z * 1.55); s) s == 1 ? tinge(ROSSO, -0.02) : tinge(NERO, 0.0);
                if (nitido && (std::abs(x) > 0.93 || std::abs(z) > 0.955)) t.alb -= 0.25;
            }
            break;
        default: break;
    }
}

}  // namespace kots
