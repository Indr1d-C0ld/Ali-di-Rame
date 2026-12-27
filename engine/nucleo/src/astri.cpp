#include "nucleo/astri.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "nucleo/clima.hpp"

namespace kots {

namespace {
constexpr double LAT = 45.75, LON = 12.35;     // gradi: il medio Piave
double giro(double g) { g = std::fmod(g, 360.0); return g < 0 ? g + 360 : g; }
double sen(double g) { return std::sin(g * GRADI); }
double secoli(int n, double ora) { return (giuliano(n, ora) - 2451545.0) / 36525; }
double inclina(double T) { return (23.4393 - 0.0130 * T) * GRADI; }
struct Equatore { double retta, decl; };       // rad
Equatore da_eclittica(double lon, double lat, double T) {
    const double e = inclina(T), x = std::cos(lat) * std::cos(lon), y = std::cos(e) * std::cos(lat) * std::sin(lon) - std::sin(e) * std::sin(lat), z = std::sin(e) * std::cos(lat) * std::sin(lon) + std::cos(e) * std::sin(lat);
    return {std::atan2(y, x), std::asin(std::clamp(z, -1.0, 1.0))};
}
V3 dritto(Equatore q, double sid) {
    const double f = LAT * GRADI, h = sid - q.retta;
    return {-std::cos(q.decl) * std::sin(h), std::cos(f) * std::sin(q.decl) - std::sin(f) * std::cos(q.decl) * std::cos(h), std::sin(f) * std::sin(q.decl) + std::cos(f) * std::cos(q.decl) * std::cos(h)};
}
double sole_lungo(double T) {                  // gradi sull'eclittica della data
    const double g = 357.529 + 35999.050 * T;
    return giro(280.459 + 36000.770 * T + 1.915 * sen(g) + 0.020 * sen(2 * g));
}
struct Posto { double lon, lat, lontana; };    // gradi, gradi, raggi terrestri
Posto luna_dov_e(double T) {
    const double l = 218.32 + 481267.881 * T + 6.29 * sen(135.0 + 477198.87 * T) - 1.27 * sen(259.3 - 413335.36 * T) + 0.66 * sen(235.7 + 890534.22 * T) + 0.21 * sen(269.9 + 954397.74 * T) - 0.19 * sen(357.5 + 35999.05 * T) - 0.11 * sen(186.5 + 966404.03 * T);
    const double b = 5.13 * sen(93.3 + 483202.02 * T) + 0.28 * sen(228.2 + 960400.89 * T) - 0.28 * sen(318.3 + 6003.15 * T) - 0.17 * sen(217.6 - 407332.21 * T);
    const double p = 0.9508 + 0.0518 * sen(135.0 + 477198.87 * T + 90) + 0.0095 * sen(259.3 - 413335.36 * T + 90) + 0.0078 * sen(235.7 + 890534.22 * T + 90) + 0.0028 * sen(269.9 + 954397.74 * T + 90);
    return {giro(l), b, 1 / std::sin(p * GRADI)};
}
struct Orbita { const char* nome; double a, e, i, l, w, o, dl, dw, d_o, luce; };       // elementi medi al 2000 e variazioni per secolo; luce: grandezza a distanza uno
constexpr Orbita TERRA_{"", 1.00000261, 0.01671123, 0, 100.46457166, 102.93768193, 0, 35999.37244981, 0.32327364, 0, 0};
constexpr Orbita PIANETI[]{{"Venere", 0.72333566, 0.00677672, 3.39467605, 181.97909950, 131.60246718, 76.67984255, 58517.81538729, 0.00268329, -0.27769418, -4.40},
                           {"Marte", 1.52371034, 0.09339410, 1.84969142, -4.55343205, -23.94362959, 49.55953891, 19140.30268499, 0.44441088, -0.29257343, -1.52},
                           {"Giove", 5.20288700, 0.04838624, 1.30439695, 34.39644051, 14.72847983, 100.47390909, 3034.74612775, 0.21252668, 0.20469106, -9.40},
                           {"Saturno", 9.53667594, 0.05386179, 2.48599187, 49.95424423, 92.59887831, 113.66242448, 1222.49362201, -0.41897216, -0.28867794, -8.88}};
V3 attorno_al_sole(const Orbita& q, double T) {
    const double w = (q.w + q.dw * T) * GRADI, o = (q.o + q.d_o * T) * GRADI, M = std::remainder((q.l + q.dl * T) * GRADI - w, 2 * PI), i = q.i * GRADI, arg = w - o;
    double E = M + q.e * std::sin(M);
    for (int k = 0; k < 6; ++k) E -= (E - q.e * std::sin(E) - M) / (1 - q.e * std::cos(E));
    const double x = q.a * (std::cos(E) - q.e), y = q.a * std::sqrt(1 - q.e * q.e) * std::sin(E), c = std::cos(arg), s = std::sin(arg), C = std::cos(o), Z = std::sin(o);
    return {(c * C - s * Z * std::cos(i)) * x + (-s * C - c * Z * std::cos(i)) * y, (c * Z + s * C * std::cos(i)) * x + (-s * Z + c * C * std::cos(i)) * y, s * std::sin(i) * x + c * std::sin(i) * y};
}
}  // namespace

double giuliano(int n, double ora) {
    const Data d = data_di(n);
    const int a = (14 - d.mese) / 12, y = d.anno + 4800 - a, m = d.mese + 12 * a - 3;
    return d.giorno + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045 - 0.5 + (ora - 1) / 24;       // l'ora dell'Europa centrale è un'ora avanti su Greenwich
}
double siderale(int n, double ora) { return giro(280.46062 + 360.98564736629 * (giuliano(n, ora) - 2451545.0) + LON) * GRADI; }
V3 in_cielo(double retta_h, double decl, double sid) { return dritto({retta_h * 15 * GRADI, decl * GRADI}, sid); }
V3 precessa(double retta_h, double decl, double anni) {      // formule brevi: 46 e 20 secondi d'arco l'anno. Vicino al polo si passa dai vettori
    const double A = retta_h * 15 * GRADI, D = decl * GRADI, zeta = 0.640616 * GRADI * anni / 100, th = 0.556753 * GRADI * anni / 100;
    const double a = std::cos(D) * std::sin(A + zeta), b = std::cos(th) * std::cos(D) * std::cos(A + zeta) - std::sin(th) * std::sin(D), c = std::sin(th) * std::cos(D) * std::cos(A + zeta) + std::cos(th) * std::sin(D);
    return {giro((std::atan2(a, b) + zeta) / GRADI) / 15, std::asin(std::clamp(c, -1.0, 1.0)) / GRADI, 0};
}

Luna luna_alle(int n, double ora) {
    const double T = secoli(n, ora), sid = siderale(n, ora);
    const Posto p = luna_dov_e(T);
    Luna l;
    l.verso = dritto(da_eclittica(p.lon * GRADI, p.lat * GRADI, T), sid);
    l.verso.z -= std::sqrt(std::max(0.0, 1 - l.verso.z * l.verso.z)) / p.lontana;        // è vicina: chi la guarda dalla superficie la vede fino a un grado più bassa
    l.verso = unita(l.verso);
    l.eta = giro(p.lon - sole_lungo(T)) * GRADI;
    const double c = std::cos(p.lat * GRADI) * std::cos(l.eta);
    l.piena = 0.5 * (1 - c);
    return l;
}
const char* fase_della_luna(double e) {
    const double g = e / GRADI;
    return g < 14 || g > 346 ? "luna nuova" : g < 76 ? "falce crescente" : g < 104 ? "primo quarto" : g < 166 ? "gibbosa crescente" : g < 194 ? "luna piena" : g < 256 ? "gibbosa calante" : g < 284 ? "ultimo quarto" : "falce calante";
}
Veglia veglia_della_luna(int n) {
    Veglia v;
    auto alta = [n](double h) { return luna_alle(n + (h >= 24), h >= 24 ? h - 24 : h).verso.z + 0.0099; };       // rifrazione e bordo: 0,57 gradi
    double prima = alta(12);
    for (double h = 12.25; h <= 36.001; h += 0.25) {
        const double q = alta(h);
        if ((q > 0) != (prima > 0)) {
            double a = h - 0.25, b = h;
            for (int k = 0; k < 12; ++k) { const double m = 0.5 * (a + b); ((alta(m) > 0) == (prima > 0) ? a : b) = m; }
            if (double& chi = q > 0 ? v.sorge : v.tramonta; chi < 0) chi = b;
        }
        prima = q;
    }
    return v;
}
std::string luna_a_parole(int n, double fuso) {
    const Luna l = luna_alle(n, 23);
    const Veglia v = veglia_della_luna(n);
    std::string s = fase_della_luna(l.eta);
    auto quando = [&](const char* che, double h) {
        char r[48];
        const int m = static_cast<int>(std::lround((h + fuso) * 60)) % 1440;
        std::snprintf(r, sizeof r, ", %s alle %d.%02d", che, m / 60, m % 60), s += r;
    };
    if (v.sorge >= 0 && (v.tramonta < 0 || v.sorge < v.tramonta)) quando("sorge", v.sorge);
    if (v.tramonta >= 0) quando("tramonta", v.tramonta);
    if (v.sorge >= 0 && v.tramonta >= 0 && v.sorge > v.tramonta) quando("sorge", v.sorge);
    return s;
}

std::array<Pianeta, 4> pianeti_alle(int n, double ora) {
    const double T = secoli(n, ora), sid = siderale(n, ora), pre = 1.3969713 * T * GRADI;    // gli elementi stanno sull'eclittica del 2000: la si porta a quel giorno
    const V3 t = attorno_al_sole(TERRA_, T);
    std::array<Pianeta, 4> r{};
    for (std::size_t k = 0; k < 4; ++k) {
        const V3 p = attorno_al_sole(PIANETI[k], T), g = p - t;
        const double d = norma(g), s = norma(p), fase = std::acos(std::clamp(punto(p, g) / d / s, -1.0, 1.0)) / GRADI;
        const double cala = k == 0 ? 0.0009 * fase + 0.000239 * fase * fase - 0.00000065 * fase * fase * fase : k == 1 ? 0.016 * fase : k == 2 ? 0.005 * fase : 0.0;
        r[k] = {PIANETI[k].nome, dritto(da_eclittica(std::atan2(g.y, g.x) + pre, std::asin(g.z / d), T), sid), PIANETI[k].luce + 5 * std::log10(d * s) + cala};
    }
    return r;
}
double nova_dell_aquila(int n, double ora) {   // il massimo il 9 giugno; poi tre grandezze in dodici giorni [F63], e giù piano
    const double g = n + ora / 24 - giorno_di(1918, 6, 9) - 0.9;
    if (g < -2.6) return 99;
    if (g < 0) return -0.5 + 6 * std::pow(-g / 2.6, 1.6);
    return -0.5 + 2.30 * std::log10(1 + 1.6 * g);
}

}  // namespace kots
