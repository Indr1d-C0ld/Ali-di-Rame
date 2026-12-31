#include "icone.hpp"

#include <algorithm>
#include <cmath>

#include "grafica/caratteri.hpp"
#include "grafica/tavolozza.hpp"
#include "nucleo/rumore.hpp"

namespace kots {

using namespace rampa;

namespace {
struct Q { double x, y; };
// --- figure per distanza: negativa dentro. y in alto, il campo è ±1 dentro lo smalto
double cerchio(Q p, double x, double y, double r) { return std::hypot(p.x - x, p.y - y) - r; }
double ovale(Q p, double x, double y, double a, double b) { return (std::hypot((p.x - x) / a, (p.y - y) / b) - 1) * std::min(a, b); }
double cassa(Q p, double x, double y, double a, double b, double tondo = 0) {
    const double u = std::abs(p.x - x) - a + tondo, v = std::abs(p.y - y) - b + tondo;
    return std::hypot(std::max(u, 0.0), std::max(v, 0.0)) + std::min(std::max(u, v), 0.0) - tondo;
}
double asta(Q p, double x0, double y0, double x1, double y1, double r) {
    const double ux = x1 - x0, uy = y1 - y0, k = std::clamp(((p.x - x0) * ux + (p.y - y0) * uy) / std::max(1e-9, ux * ux + uy * uy), 0.0, 1.0);
    return std::hypot(p.x - x0 - k * ux, p.y - y0 - k * uy) - r;
}
double anello(Q p, double x, double y, double r, double g) { return std::abs(std::hypot(p.x - x, p.y - y) - r) - g; }
double punta(Q p, double x, double y, double a, double h) {       // triangolo col vertice in alto
    const double u = std::abs(p.x - x), v = p.y - y;
    return std::max(-v, (v - h) * a / std::hypot(a, h) + u * h / std::hypot(a, h));
}
double stella(Q p, double x, double y, double r, int punte = 5) {
    const double X = p.x - x, Y = p.y - y, g = std::abs(std::remainder(std::atan2(X, Y), 2 * PI / punte)), l = std::hypot(X, Y);
    const double cx = 0.42 * r * std::sin(PI / punte), cy = 0.42 * r * std::cos(PI / punte) - r;
    return (cx * (l * std::cos(g) - r) - cy * l * std::sin(g)) / std::hypot(cx, cy);
}
Q gira(Q p, double a) { return {p.x * std::cos(a) + p.y * std::sin(a), -p.x * std::sin(a) + p.y * std::cos(a)}; }
Q la(Q p, double x, double y, double k = 1) { return {(p.x - x) / k, (p.y - y) / k}; }

struct Tinta_ { Rampa r = SISTEMA; double l = -1; };       // l < 0: niente, resta lo smalto
// Una figura con un po' di rilievo: la luce viene da in alto a sinistra, e l'orlo è scuro
struct Pennello {
    Q p;
    Tinta_ t;
    void figura(double d, Rampa r, double l, double rilievo = 0.0) {
        if (d > 0.035) return;
        if (d > -0.035) { t = {NERO, 0.06}; return; }
        t = {r, std::clamp(l + rilievo * (p.y - p.x) * 0.5, 0.02, 0.98)};
    }
    void segno(double d, Rampa r, double l) { if (d <= 0) t = {r, l}; }       // senza orlo
};

struct Forma { double a, b, apre, x, muso, coda, tozzo, stab; int motori; bool doppia; };       // un aereo visto dall'alto, ognuno coi suoi rapporti
Forma forma_di(int a) {
    switch (a) {
        case 0: return {0.80, 0.150, 0.02, 0.22, 0.52, -0.62, 0.115, 0.27, 1, false};
        case 1: return {0.84, 0.160, 0.05, 0.16, 0.66, -0.66, 0.095, 0.29, 1, false};
        case 2: return {0.94, 0.155, 0.04, 0.16, 0.64, -0.64, 0.090, 0.27, 1, false};
        case 3: return {0.95, 0.150, 0.09, 0.16, 0.62, -0.62, 0.085, 0.27, 1, false};
        case 4: return {0.98, 0.120, 0.00, 0.16, 0.34, -0.50, 0.075, 0.44, 3, true};
        case 5: return {0.95, 0.150, 0.09, 0.16, 0.62, -0.62, 0.085, 0.27, 1, false};
        case 6: return {0.78, 0.165, 0.03, 0.18, 0.62, -0.62, 0.105, 0.26, 1, false};
        case 7: return {0.86, 0.150, 0.06, 0.18, 0.62, -0.62, 0.095, 0.26, 1, false};
        case 8: return {0.78, 0.160, 0.00, 0.18, 0.56, -0.58, 0.100, 0.27, 1, false};
        case 9: return {0.84, 0.155, 0.05, 0.18, 0.64, -0.62, 0.095, 0.28, 1, false};
        case 12: return {0.82, 0.170, 0.00, 0.19, 0.55, -0.60, 0.110, 0.29, 1, false};
        case 11: return {0.94, 0.155, 0.05, 0.19, 0.62, -0.62, 0.095, 0.30, 1, false};
        case 14: return {0.82, 0.165, 0.03, 0.105, 0.56, -0.60, 0.110, 0.29, 1, false};      // l'ala bassa è larga la metà dell'altra
        case 18: return {0.80, 0.150, 0.02, 0.17, 0.62, -0.60, 0.115, 0.27, 1, false};      // il guscio tondo
        case 19: return {0.94, 0.165, 0.00, 0.20, 0.60, -0.62, 0.095, 0.33, 1, false};      // l'ala grande, il piano di coda a cuore
        case 20: return {0.96, 0.165, 0.00, 0.18, 0.60, -0.62, 0.080, 0.27, 1, false};      // ali lunghe e diritte
        case 21: return {0.98, 0.150, 0.00, 0.08, 0.40, -0.56, 0.095, 0.38, 1, true};       // due travi, la navicella in avanti
        case 22: return {0.84, 0.160, 0.03, 0.115, 0.54, -0.60, 0.115, 0.29, 1, false};      // come il Bébé, col muso più grosso
        case 23: return {0.92, 0.160, 0.00, 0.17, 0.62, -0.62, 0.100, 0.31, 1, false};      // due campate, il muso squadrato
        case 24: return {0.98, 0.140, 0.07, 0.15, 0.36, -0.52, 0.085, 0.24, 2, false};      // due motori fra le ali, il muso lungo
        case 25: return {0.98, 0.145, 0.04, 0.17, 0.34, -0.56, 0.080, 0.20, 2, false};      // spingenti: ali larghissime, il muso corto
        case 26: return {0.98, 0.165, 0.00, 0.17, 0.44, -0.60, 0.090, 0.36, 1, true};      // le travi si chiudono a V, la navicella sporge
        case 27: return {0.92, 0.160, 0.05, 0.13, 0.66, -0.66, 0.110, 0.27, 1, false};      // uno scafo che finisce a punta, l'elica in mezzo
        case 28: return {0.86, 0.160, 0.02, 0.17, 0.60, -0.64, 0.110, 0.25, 1, false};      // lo scafo a punta davanti e dietro, il piano di coda tondo
        case 29: return {0.99, 0.150, 0.11, 0.16, 0.62, -0.66, 0.105, 0.24, 1, false};      // sedici metri d'ala, a freccia
        case 17: return {0.84, 0.155, 0.00, 0.14, 0.66, -0.62, 0.085, 0.27, 1, false};      // lungo e sottile
        default: return {0.80, 0.160, 0.00, 0.26, 0.50, -0.54, 0.110, 0.25, 1, false};
    }
}
void aereo(Pennello& b, int quale) {
    const Q q = gira(b.p, 0.62);                    // sale verso destra
    const Forma f = forma_di(quale);
    const bool nostro = aereo_nostro(quale);
    const Rampa tela = quale == 1 ? COMPENSATO : quale == 5 ? NERO : quale == 6 ? CUOIO : quale == 9 || quale == 11 ? OCRA : quale == 10 || quale == 23 ? OLIVA : quale == 12 ? CUOIO : quale == 13 ? VERDE : quale == 14 ? OCRA : quale == 22 ? OLIVA : quale == 18 ? COMPENSATO : quale == 19 ? OLIVA : quale == 24 || quale == 25 ? GRIGIOAZZURRO : nostro ? (quale == 4 || quale == 20 || quale == 21 ? TELA : VERDE) : TELA;
    const double lu = quale == 5 ? 0.40 : quale == 6 ? 0.55 : quale == 10 || quale == 23 ? 0.55 : quale == 12 || quale == 22 ? 0.50 : quale == 19 ? 0.55 : quale == 24 ? 0.45 : quale == 25 ? 0.30 : quale == 0 || quale == 8 ? 0.62 : 0.74;
    if (quale == 26) for (int s : {1, -1}) b.figura(asta(q, s * 0.27, 0.10, 0, f.coda, 0.030), METALLO, 0.55);
    else if (f.doppia) for (int s : {1, -1}) b.figura(cassa(q, s * 0.26, -0.10, 0.055, 0.46, 0.03), tela, lu - 0.1);
    if (quale == 11) b.figura(asta(q, 0, f.coda - 0.02, 0, f.coda + 0.22, 0.20 * std::sqrt(std::clamp((f.coda + 0.36 - q.y) / 0.40, 0.0, 1.0))), tela, lu);      // il cuore del piano di coda
    b.figura(cassa(q, 0, f.coda + 0.05, f.stab, 0.075, 0.05), tela, lu);
    if (!f.doppia) b.figura(asta(q, 0, f.coda, 0, f.muso - f.tozzo, f.tozzo * (q.y > 0 ? 1.0 : 1.0 + 0.75 * q.y / 0.7)), tela, lu + 0.10);
    const double freccia = f.x - f.apre * std::abs(q.x) * 1.6;
    b.figura(cassa(q, 0, freccia, f.a, f.b, 0.07), tela, lu, 0.35);
    if (quale == 26) {                               // una navicella di lamiera, i due radiatori a tetto, l'elica subito dietro
        b.figura(cassa(q, 0, 0.30, f.tozzo, 0.30, 0.03), METALLO, 0.80), b.segno(cassa(q, 0, 0.34, 0.060, 0.11), NERO, 0.10);
        for (int s : {1, -1}) b.segno(cassa(q, s * 0.045, 0.14, 0.030, 0.05), OCRA, 0.45);
        b.figura(cassa(q, 0, -0.03, 0.18, 0.020), LEGNO, 0.6), b.segno(cassa(q, 0.10, 0.03, 0.022, 0.07), FUOCO, 0.75);      // e il silenziatore, rosso
    } else if (quale == 21) {                               // la navicella sta davanti, e l'elica dietro
        b.figura(cassa(q, 0, 0.27, f.tozzo, 0.30, 0.07), tela, lu + 0.10), b.segno(cassa(q, 0, 0.06, 0.055, 0.07), METALLO, 0.45);
        for (int s : {1, -1}) b.segno(cassa(q, s * 0.115, 0.20, 0.022, 0.05), METALLO, 0.80);
        b.figura(cassa(q, 0, -0.10, 0.18, 0.020), LEGNO, 0.6), b.segno(cerchio(q, 0, 0.42, 0.055), NERO, 0.10);
    } else if (quale == 27) {                        // la prua con la fascia, la gondola sopra l'ala, i galleggianti
        for (int s : {1, -1}) b.figura(asta(q, s * 0.50, -0.06, s * 0.50, 0.16, 0.040), LEGNO, 0.55);
        b.segno(cassa(q, 0, f.muso - 0.13, f.tozzo * 0.75, 0.030), ROSSO, 0.6), b.segno(cassa(q, 0, f.muso - 0.20, f.tozzo * 0.85, 0.025), BIANCO, 0.95);
        b.figura(cassa(q, 0, 0.02, 0.055, 0.15, 0.03), METALLO, 0.80), b.figura(cassa(q, 0, -0.17, 0.20, 0.022), LEGNO, 0.75);
    } else if (quale == 28 || quale == 29) {         // le punte rosse e bianche, il motore fra le ali, i galleggianti
        const double y0 = f.x - f.apre * f.a * 0.93 * 1.6;
        for (int s : {1, -1}) {
            b.figura(asta(q, s * f.a * 0.66, -0.07, s * f.a * 0.66, 0.13, 0.036), LEGNO, 0.50);
            b.segno(cassa(q, s * f.a * 0.95, y0, 0.045, f.b), ROSSO, 0.60), b.segno(cassa(q, s * f.a * 0.87, y0 + 0.01, 0.035, f.b), BIANCO, 0.95);
        }
        if (quale == 29) b.segno(cassa(q, 0, f.muso - 0.06, f.tozzo * 0.95, 0.10), BIANCO, 0.92), b.segno(std::min(cassa(q, 0, f.muso - 0.06, 0.07, 0.020), cassa(q, 0, f.muso - 0.06, 0.020, 0.07)), NERO, 0.05);
        else for (int s : {1, -1}) b.segno(asta(q, s * 0.075, 0.24, s * 0.075, 0.46, 0.018), NERO, 0.15);      // le due Schwarzlose
        b.figura(cassa(q, 0, 0.02, 0.055, 0.14, 0.03), METALLO, 0.55), b.figura(cassa(q, 0, -0.16, 0.20, 0.022), LEGNO, 0.70);
    } else if (f.motori == 2) {                      // le navicelle dei motori, e niente elica sul muso
        for (int s : {1, -1}) b.figura(cassa(q, s * 0.26, 0.20, 0.055, 0.16, 0.03), METALLO, 0.70), b.figura(cassa(q, s * 0.26, quale == 25 ? 0.00 : 0.38, 0.16, 0.018), LEGNO, 0.6);
        b.segno(cerchio(q, 0, f.muso - 0.04, 0.050), NERO, 0.10);
    } else if (f.motori == 3) {
        b.figura(cassa(q, 0, 0.12, 0.07, 0.26, 0.05), tela, lu + 0.10);
        for (int s : {1, -1}) b.figura(cassa(q, s * 0.26, 0.32, 0.05, 0.09, 0.03), METALLO, 0.8);
    } else {
        b.segno(cassa(q, 0, f.muso - 0.06, f.tozzo * 0.8, 0.07), METALLO, 0.82);
        b.figura(cassa(q, 0, f.muso + 0.05, 0.20, 0.022), LEGNO, 0.6);
    }
    for (int s : {1, -1}) {                          // i segni sulle ali
        const double x = s * f.a * 0.74, y = f.x - f.apre * f.a * 0.74 * 1.6;
        if (nostro) { b.segno(cerchio(q, x, y, 0.125), aereo_britannico(quale) ? CIELO : VERDE, aereo_britannico(quale) ? 0.10 : 0.62), b.segno(cerchio(q, x, y, 0.082), BIANCO, 0.95), b.segno(cerchio(q, x, y, 0.045), ROSSO, 0.6); }
        else { b.segno(cassa(q, x, y, 0.11, 0.11), BIANCO, 0.92), b.segno(std::min(cassa(q, x, y, 0.09, 0.028), cassa(q, x, y, 0.028, 0.09)), NERO, 0.05); }
    }
    b.segno(cerchio(q, 0, f.x - f.b - 0.06, 0.05), CUOIO, 0.15);
}
void elica(Pennello& b, Q p, double a, double r) {
    const Q q = gira(p, a);
    b.figura(ovale(q, 0.5 * r, 0.03, 0.5 * r, 0.10 * r + 0.03), LEGNO, 0.62, 0.5), b.figura(ovale(q, -0.5 * r, -0.03, 0.5 * r, 0.10 * r + 0.03), LEGNO, 0.48, 0.5);
    b.figura(cerchio(p, 0, 0, 0.15 * r + 0.02), METALLO, 0.75, 0.5), b.segno(cerchio(p, 0, 0, 0.05), NERO, 0.1);
}
void medaglia(Pennello& b, double x, double y, double k, Rampa nastro, Rampa riga) {
    const Q p = la(b.p, x, y, k);
    b.figura(cassa(p, 0, 0.46, 0.24, 0.34), nastro, 0.55), b.segno(cassa(p, 0, 0.46, 0.07, 0.31), riga, 0.85);
    b.figura(cerchio(p, 0, -0.26, 0.38), OCRA, 0.72, 0.6), b.figura(stella(p, 0, -0.26, 0.26), OCRA, 0.95);
}
void bombetta(Pennello& b, double x, double y, double k, double a) {
    const Q p = gira(la(b.p, x, y, k), a);
    for (int s : {1, -1}) b.figura(cassa(p, s * 0.16, 0.56, 0.10, 0.18), METALLO, 0.42);
    b.figura(ovale(p, 0, -0.10, 0.28, 0.62), METALLO, 0.55, 0.7), b.segno(cassa(p, 0, 0.05, 0.27, 0.05), OCRA, 0.7), b.segno(cassa(p, 0, 0.62, 0.05, 0.12), NERO, 0.3);
}
void fiume(Pennello& b, double y) { const double o = std::sin(b.p.x * 6) * 0.05; b.segno(b.p.y - (y + o), CIELO, 0.25 + (std::abs(b.p.y - y + 0.16 - o) < 0.03 || std::abs(b.p.y - y + 0.36 + o) < 0.03 ? 0.45 : 0.0)); }

void disegna(Pennello& b, const Obiettivo& o) {
    const Q p = b.p;
    using I = Icona;
    switch (o.icona) {
        case I::aereo: aereo(b, o.dato); break;
        case I::croce: case I::coppia: case I::terno: {          // un nemico che cade, una scia di fumo per uno
            const int n = o.icona == I::croce ? 1 : o.icona == I::coppia ? 2 : 3;
            for (int i = 0; i < n; ++i) {
                const double x = n == 1 ? 0 : n == 2 ? (i ? 0.36 : -0.36) : (i - 1) * 0.55, y = n == 1 ? 0.05 : n == 2 ? (i ? 0.22 : -0.12) : i == 1 ? 0.28 : -0.12, k = n == 1 ? 1 : n == 2 ? 0.62 : 0.48;
                const Q q = la(p, x, y, k);
                for (int j = 0; j < 4; ++j) b.figura(cerchio(q, 0.12 * std::sin(j * 2.0), 0.18 + 0.23 * j, 0.13 + 0.045 * j), FUMO, 0.30 + 0.09 * j);
                const Q r = gira(q, 0.35);
                b.figura(cassa(r, 0, -0.18, 0.62, 0.13, 0.05), TELA, 0.72), b.figura(asta(r, 0, -0.55, 0, 0.30, 0.09), TELA, 0.62), b.figura(cassa(r, 0, 0.30, 0.24, 0.06, 0.03), TELA, 0.70);
                for (int s : {1, -1}) b.segno(std::min(cassa(r, s * 0.42, -0.18, 0.10, 0.032), cassa(r, s * 0.42, -0.18, 0.032, 0.10)), NERO, 0.05);
                b.segno(ovale(r, 0, -0.30, 0.10, 0.16), FUOCO, 0.85);
            }
            break;
        }
        case I::pallone: {
            const Q q = gira(p, -0.25);
            for (int s : {-1, 0, 1}) b.segno(asta(p, s * 0.28, -0.05, 0, -0.62, 0.018), CUOIO, 0.2);
            b.figura(ovale(q, -0.60, 0.02, 0.22, 0.18), OCRA, 0.55), b.figura(ovale(q, 0.02, 0.22, 0.70, 0.38), OCRA, 0.72, 0.6);
            for (double x : {-0.25, 0.1, 0.42}) b.segno(std::abs(q.x - x) < 0.015 && ovale(q, 0.02, 0.22, 0.66, 0.34) < 0 ? -1 : 1, OCRA, 0.35);
            b.figura(cassa(p, 0, -0.72, 0.13, 0.11, 0.03), LEGNO, 0.5);
            b.segno(std::max(punta(la(p, 0.42, 0.34), 0, 0, 0.22, 0.55), -cerchio(p, 0.50, 0.30, 0.02)), FUOCO, 0.72), b.segno(punta(p, 0.42, 0.36, 0.11, 0.30), FUOCO, 0.95);
            break;
        }
        case I::macchina:
            b.figura(cassa(p, -0.05, 0.30, 0.52, 0.34, 0.05), LEGNO, 0.50, 0.4), b.figura(cassa(p, -0.05, 0.70, 0.36, 0.08, 0.02), CUOIO, 0.45);
            b.figura(std::max(std::abs(p.x + 0.05) - (0.22 + 0.16 * (-0.02 - p.y)), std::max(p.y + 0.02, -0.78 - p.y)), METALLO, 0.42, 0.5), b.figura(cassa(p, -0.05, -0.74, 0.40, 0.07, 0.03), OCRA, 0.68), b.segno(ovale(p, -0.05, -0.74, 0.25, 0.035), CIELO, 0.8);
            for (double x : {-0.35, 0.25}) b.segno(cerchio(p, x, 0.40, 0.045), OCRA, 0.85);
            b.figura(asta(p, 0.47, 0.30, 0.72, 0.42, 0.05), METALLO, 0.7), b.figura(cerchio(p, 0.74, 0.44, 0.09), OCRA, 0.6);
            break;
        case I::bomba: bombetta(b, 0, 0.05, 1.1, 0.35); break;
        case I::fusto:                                   // il bidone cerchiato, e la fiamma che esce dal tappo
            b.figura(cassa(p, 0, -0.36, 0.40, 0.44, 0.10), ROSSO, 0.42, 0.7);
            for (double y : {-0.10, -0.62}) b.figura(cassa(p, 0, y, 0.44, 0.045, 0.02), METALLO, 0.62, 0.5);
            b.segno(cassa(p, 0, -0.36, 0.20, 0.10), TELA, 0.85);
            b.figura(ovale(p, 0.02 + 0.06 * std::sin(6 * p.y), 0.42, 0.30 - 0.22 * std::max(0.0, p.y - 0.36), 0.44), FUOCO, 0.55), b.segno(ovale(p, 0.02, 0.28, 0.15, 0.25), FUOCO, 0.95);
            break;
        case I::catasta:                                 // le casse, e la colonna col cappello
            b.figura(cassa(p, 0, 0.02, 0.13, 0.42, 0.05), FUMO, 0.40, 0.4);
            for (Q q : {Q{-0.40, 0.52}, Q{0.40, 0.50}, Q{0, 0.66}}) b.figura(cerchio(p, q.x, q.y, 0.29), FUMO, 0.50, 0.7);
            b.figura(stella(p, 0, -0.38, 0.56, 9), FUOCO, 0.62), b.segno(stella(p, 0, -0.40, 0.32, 7), FUOCO, 0.96);
            for (int k = -1; k <= 1; ++k) b.figura(cassa(p, 0.46 * k, -0.72, 0.20, 0.14, 0.02), LEGNO, 0.55, 0.4);
            break;
        case I::vapore:                                  // la locomotiva di fianco, e lo sfiato bianco
            b.segno(p.y + 0.62, TERRA, 0.35), b.figura(cassa(p, 0.10, -0.12, 0.56, 0.20, 0.10), NERO, 0.55, 0.7), b.figura(cassa(p, -0.54, 0.02, 0.24, 0.38, 0.03), NERO, 0.45, 0.5);
            b.segno(cassa(p, -0.54, 0.16, 0.12, 0.10), OCRA, 0.8), b.figura(cassa(p, 0.50, 0.18, 0.075, 0.18, 0.02), NERO, 0.40);
            for (double x : {-0.50, -0.06, 0.38}) b.figura(anello(p, x, -0.44, 0.17, 0.05), ROSSO, 0.5), b.segno(cerchio(p, x, -0.44, 0.05), METALLO, 0.8);
            for (int k = 0; k < 4; ++k) b.segno(cerchio(p, 0.10 - 0.10 * k, 0.16 + 0.18 * k, 0.07 + 0.045 * k), BIANCO, 0.95);
            break;
        case I::razzo: {                                 // il tubo, la lama, la bacchetta, il fuoco
            const Q q = gira(p, -0.75);
            b.segno(asta(q, 0.10, -0.86, 0.10, 0.10, 0.026), LEGNO, 0.55);
            b.segno(punta(gira(q, PI), 0, 0.22, 0.17, 0.56), FUOCO, 0.60), b.segno(punta(gira(q, PI), 0, 0.22, 0.09, 0.34), FUOCO, 0.97);
            for (Q c : {Q{-0.10, -0.62}, Q{0.02, -0.78}, Q{-0.20, -0.80}}) b.segno(cerchio(q, c.x, c.y, 0.09), BIANCO, 0.85);
            b.figura(cassa(q, 0, 0.12, 0.135, 0.34, 0.02), OCRA, 0.62, 0.7), b.figura(punta(q, 0, 0.46, 0.15, 0.26), LEGNO, 0.55, 0.5), b.figura(punta(q, 0, 0.62, 0.085, 0.30), METALLO, 0.92, 0.4);
            for (double y : {-0.10, 0.34}) b.segno(cassa(q, 0, y, 0.135, 0.028), ROSSO, 0.55);
            break;
        }
        case I::vampa: {                                 // il muro di fuoco, e l'aereo che ne esce di fronte
            for (Q c : {Q{-0.52, 0.42}, Q{0.52, 0.46}, Q{0, 0.80}, Q{-0.27, 0.62}, Q{0.27, 0.58}}) b.figura(punta(la(p, c.x, -0.84), 0, 0, 0.30, c.y + 0.84), FUOCO, 0.42);
            for (Q c : {Q{-0.46, 0.16}, Q{0.46, 0.18}, Q{0, 0.52}, Q{-0.22, 0.34}, Q{0.24, 0.30}}) b.segno(punta(la(p, c.x, -0.84), 0, 0, 0.22, c.y + 0.84), FUOCO, 0.70);
            b.segno(ovale(p, 0, -0.30, 0.42, 0.30), FUOCO, 0.88);
            b.segno(std::min({cassa(p, 0, 0.04, 0.66, 0.050, 0.02), cassa(p, 0, -0.30, 0.58, 0.045, 0.02), cassa(p, -0.42, -0.13, 0.022, 0.17), cassa(p, 0.42, -0.13, 0.022, 0.17), cassa(p, -0.17, -0.52, 0.045, 0.085, 0.02), cassa(p, 0.17, -0.52, 0.045, 0.085, 0.02), cassa(p, 0, -0.46, 0.17, 0.022)}), NERO, 0.10);
            b.figura(cerchio(p, 0, -0.17, 0.155), NERO, 0.30), b.segno(cerchio(p, 0, -0.17, 0.05), METALLO, 0.85);
            break;
        }
        case I::moschetto: {                             // il calcio in basso a sinistra, la canna su; un bossolo che salta
            const Q q = gira(p, -0.80);
            b.figura(std::min({cassa(q, -0.075, -0.60, 0.115, 0.26, 0.05), cassa(gira(la(q, -0.03, -0.30), 0.12), 0, 0, 0.065, 0.16, 0.03), cassa(q, 0, 0.06, 0.070, 0.36, 0.03)}), LEGNO, 0.58, 0.6);
            b.figura(cassa(q, 0.035, 0.44, 0.048, 0.42, 0.01), METALLO, 0.72, 0.5), b.figura(cassa(q, 0.045, -0.08, 0.045, 0.16, 0.02), METALLO, 0.80, 0.5);
            b.figura(cassa(q, -0.10, -0.02, 0.055, 0.085, 0.015), NERO, 0.35), b.segno(asta(q, 0.05, -0.16, 0.24, -0.20, 0.028), METALLO, 0.85), b.figura(cerchio(q, 0.25, -0.20, 0.055), METALLO, 0.95);
            b.segno(cassa(q, 0.075, 0.82, 0.018, 0.035), NERO, 0.3), b.segno(cassa(q, 0, 0.30, 0.080, 0.025), NERO, 0.35);
            const Q z = gira(la(p, -0.38, 0.46), 0.5);
            b.figura(cassa(z, 0, 0, 0.055, 0.15, 0.015), OCRA, 0.85, 0.5), b.segno(cassa(z, 0, -0.14, 0.068, 0.018), OCRA, 0.4);
            break;
        }
        case I::treno: for (int i = 0; i < 3; ++i) bombetta(b, -0.46 + 0.46 * i, 0.30 - 0.30 * i, 0.62, 0.2); break;
        case I::ponte:
            fiume(b, -0.35);
            for (int s : {-1, 1}) { b.figura(cassa(p, s * 0.62, -0.18, 0.34, 0.075), LEGNO, 0.6); for (double x : {0.42, 0.66, 0.88}) b.figura(cassa(p, s * x, -0.42, 0.035, 0.26), LEGNO, 0.42); }
            b.figura(cassa(gira(la(p, 0.10, -0.40), 0.7), 0, 0, 0.17, 0.05), LEGNO, 0.55);
            b.figura(stella(p, 0, 0.12, 0.52, 9), FUOCO, 0.62), b.segno(stella(p, 0, 0.10, 0.34, 7), FUOCO, 0.95);
            for (Q c : {Q{-0.35, 0.62}, Q{0.30, 0.68}, Q{0.0, 0.76}}) b.segno(cassa(p, c.x, c.y, 0.06, 0.03), LEGNO, 0.4);
            break;
        case I::campo: case I::tenda:
            b.segno(p.y + 0.42, PRATO, 0.55);
            b.figura(std::max(punta(p, 0, -0.50, 0.86, 0.95), 0.0 - 1.0), TELA, 0.62, 0.8), b.figura(punta(p, 0, -0.50, 0.42, 0.62), NERO, 0.16);
            b.segno(asta(p, 0, 0.42, 0, 0.88, 0.022), LEGNO, 0.35), b.figura(std::max(cassa(p, 0.20, 0.74, 0.18, 0.12), p.x - 0.36), o.icona == I::campo ? ROSSO : VERDE, 0.55);
            if (o.icona == I::campo) b.figura(stella(p, 0.40, -0.30, 0.36, 8), FUOCO, 0.72), b.segno(cerchio(p, 0.40, -0.30, 0.13), FUOCO, 0.98);
            else b.figura(cassa(p, 0, -0.44, 0.30, 0.05, 0.02), VERDE, 0.6), b.figura(cassa(p, 0, -0.42, 0.06, 0.09, 0.02), METALLO, 0.8);
            break;
        case I::foglio:
            for (int i : {2, 1, 0}) {
                const Q q = gira(la(p, -0.24 + 0.24 * i, 0.12 * (1 - i)), 0.30 - 0.28 * i);
                b.figura(cassa(q, 0, 0, 0.36, 0.52), TELA, 0.92 - 0.10 * i);
                for (int r = 0; r < 5; ++r) b.segno(cassa(q, r == 0 ? 0 : -0.03, 0.34 - 0.17 * r, r == 0 ? 0.18 : 0.25 - 0.05 * (r % 3), 0.026), r == 0 ? ROSSO : NERO, r == 0 ? 0.45 : 0.3);
            }
            break;
        case I::piccione:
            b.figura(punta(gira(la(p, -0.62, -0.20), 1.9), 0, -0.10, 0.16, 0.40), GRIGIOAZZURRO, 0.5);
            b.figura(ovale(gira(p, 0.45), 0.02, -0.06, 0.50, 0.28), GRIGIOAZZURRO, 0.68, 0.5), b.figura(cerchio(p, 0.46, 0.38, 0.19), GRIGIOAZZURRO, 0.60);
            b.figura(ovale(gira(la(p, -0.12, 0.30), -0.95), 0, 0, 0.46, 0.17), GRIGIOAZZURRO, 0.86);
            b.segno(ovale(p, 0.34, 0.20, 0.12, 0.09), VERDE, 0.6), b.segno(cerchio(p, 0.50, 0.42, 0.045), OCRA, 0.8), b.figura(punta(gira(la(p, 0.66, 0.36), -1.57), 0, 0, 0.06, 0.16), NERO, 0.35);
            for (double x : {0.02, 0.16}) b.segno(asta(p, x, -0.34, x + 0.06, -0.66, 0.025), ROSSO, 0.5);
            b.figura(cassa(p, 0.20, -0.56, 0.07, 0.055), OCRA, 0.85);
            break;
        case I::paracadute: case I::seta: {
            const double cy = 0.18, giu = -0.62;
            for (double x : {-0.62, -0.31, 0.0, 0.31, 0.62}) b.segno(asta(p, x, cy, 0, giu + 0.16, 0.016), CUOIO, 0.15);
            const double onda = cy + 0.07 * std::abs(std::sin(p.x * 10.1));
            b.figura(std::max(cerchio(p, 0, cy, 0.70), onda - p.y), o.icona == I::seta ? TELA : NERO, (o.icona == I::seta ? 0.90 : 0.55) - 0.16 * (static_cast<int>(std::floor((p.x + 0.70) / 0.28)) % 2), 0.2);
            b.figura(cerchio(p, 0, giu + 0.10, 0.10), PELLE, 0.7), b.figura(cassa(p, 0, giu - 0.10, 0.11, 0.13, 0.04), o.icona == I::seta ? CUOIO : GRIGIOVERDE, 0.5);
            if (o.icona == I::paracadute) b.segno(cerchio(p, 0.62, 0.72, 0.13), TELA, 0.98);
            break;
        }
        case I::spia:
            b.figura(std::max(ovale(p, 0, -0.92, 0.72, 0.62), 0.0 - 9), NERO, 0.40, 0.4), b.figura(ovale(p, 0, 0.02, 0.29, 0.36), PELLE, 0.66, 0.4);
            b.figura(std::max(cassa(p, 0, -0.28, 0.36, 0.16, 0.05), 0.0 - 9), CUOIO, 0.45), b.figura(ovale(p, 0, 0.26, 0.66, 0.11), NERO, 0.28), b.figura(cassa(p, 0, 0.45, 0.33, 0.19, 0.10), NERO, 0.36, 0.4), b.segno(cassa(p, 0, 0.33, 0.33, 0.05), CUOIO, 0.6);
            b.segno(cassa(p, 0, 0.10, 0.26, 0.07), NERO, 0.12);
            for (int s : {1, -1}) b.segno(cerchio(p, s * 0.11, 0.08, 0.035), BIANCO, 0.95);
            break;
        case I::segnali:
            if (o.gruppo == 5) {                         // le ali che dondolano
                for (int g : {1, 0}) { const Q q = gira(p, g ? 0.40 : -0.30); b.figura(cassa(q, 0, 0.16, 0.82, 0.055, 0.03), TELA, g ? 0.45 : 0.85), b.figura(cassa(q, 0, -0.12, 0.62, 0.05, 0.03), TELA, g ? 0.38 : 0.75); }
                b.figura(cerchio(p, 0, 0.0, 0.21), METALLO, 0.72, 0.6), b.segno(cerchio(p, 0, 0, 0.08), NERO, 0.2);
                for (int s : {1, -1}) for (double r : {0.86, 0.98}) if (std::abs(std::atan2(p.y, p.x * s)) > 0.62 && std::abs(std::atan2(p.y, p.x * s)) < 0.95) b.segno(anello(p, 0, 0, r, 0.02), TELA, 0.95);
            } else {
                b.segno(1.0 - 2.0, PRATO, 0.50 + 0.10 * std::sin(p.y * 12));
                b.figura(cassa(gira(p, 0.25), -0.30, 0.18, 0.11, 0.52), BIANCO, 0.95), b.figura(cassa(gira(p, 0.25), 0.12, -0.24, 0.52, 0.11), BIANCO, 0.90), b.figura(cassa(gira(p, 0.25), 0.36, 0.42, 0.20, 0.10), BIANCO, 0.92);
            }
            break;
        case I::cannone:
            b.segno(p.y + 0.52, TERRA, 0.45), b.figura(asta(p, -0.15, -0.10, -0.88, -0.52, 0.07), GRIGIOVERDE, 0.45), b.figura(cassa(gira(la(p, 0.10, 0.10), 0.42), 0.24, 0, 0.62, 0.095, 0.03), GRIGIOVERDE, 0.68, 0.5), b.figura(cassa(p, 0.02, 0.06, 0.07, 0.34, 0.03), GRIGIOVERDE, 0.55);
            b.figura(anello(p, -0.02, -0.26, 0.30, 0.055), LEGNO, 0.5), b.figura(cerchio(p, -0.02, -0.26, 0.08), METALLO, 0.6);
            for (int k = 0; k < 4; ++k) b.segno(asta(p, -0.02 - 0.27 * std::cos(k * PI / 4), -0.26 - 0.27 * std::sin(k * PI / 4), -0.02 + 0.27 * std::cos(k * PI / 4), -0.26 + 0.27 * std::sin(k * PI / 4), 0.02), LEGNO, 0.6);
            b.figura(stella(p, 0.80, 0.52, 0.27, 7), FUOCO, 0.9);
            break;
        case I::luna:
            for (Q s : {Q{0.55, 0.60}, Q{-0.72, 0.10}, Q{0.66, -0.05}, Q{0.30, 0.86}, Q{-0.40, -0.74}}) b.segno(stella(p, s.x, s.y, 0.11, 4), TELA, 0.98);
            b.figura(std::max(cerchio(p, -0.08, 0.10, 0.60), -cerchio(p, 0.22, 0.26, 0.50)), OCRA, 0.92, 0.2);
            if (o.metallo == 2) {                        // il gufo sul ramo
                b.figura(cassa(p, 0.34, -0.74, 0.46, 0.05, 0.03), LEGNO, 0.55);
                for (int e : {1, -1}) b.figura(punta(p, 0.36 + e * 0.20, 0.14, 0.10, 0.22), CUOIO, 0.5);
                b.figura(ovale(p, 0.36, -0.26, 0.34, 0.48), CUOIO, 0.55, 0.4), b.figura(ovale(p, 0.36, -0.42, 0.20, 0.27), TELA, 0.7);
                for (int e : {1, -1}) b.figura(cerchio(p, 0.36 + e * 0.15, 0.0, 0.14), OCRA, 0.95), b.segno(cerchio(p, 0.36 + e * 0.15, 0.0, 0.06), NERO, 0);
                b.segno(punta(la(p, 0.36, -0.10, -1), 0, 0, 0.06, 0.12), OCRA, 0.5);
            }
            break;
        case I::neve: for (int k = 0; k < 3; ++k) { const Q q = gira(p, k * PI / 3); double d = cassa(q, 0, 0, 0.78, 0.055); for (int s : {1, -1}) for (double x : {0.42, 0.62}) for (int l : {1, -1}) d = std::min(d, asta(q, s * x, 0, s * (x + 0.16), l * 0.17, 0.045)); b.segno(d, BIANCO, 0.96); } break;
        case I::pioggia:
            for (Q g : {Q{-0.45, -0.42}, Q{-0.08, -0.60}, Q{0.30, -0.40}, Q{0.58, -0.66}, Q{-0.62, -0.78}, Q{0.18, -0.86}}) b.segno(asta(p, g.x, g.y, g.x + 0.07, g.y + 0.20, 0.04), CIELO, 0.85);
            for (Q c : {Q{-0.38, 0.16}, Q{0.40, 0.14}}) b.figura(cerchio(p, c.x, c.y, 0.30), FUMO, 0.55);
            b.figura(cerchio(p, 0.02, 0.36, 0.40), FUMO, 0.70, 0.4), b.segno(cassa(p, 0, 0.06, 0.48, 0.16, 0.1), FUMO, 0.52);
            break;
        case I::sole:
            for (int k = 0; k < 12; ++k) b.segno(cassa(gira(p, k * PI / 6), 0.70, 0, 0.13, 0.035), OCRA, 0.9);
            b.figura(cerchio(p, 0, 0, 0.44), OCRA, 0.88, 0.3), b.figura(asta(p, 0.30, 0.34, -0.50, -0.52, 0.055), ROSSO, 0.55), b.figura(punta(gira(la(p, -0.50, -0.52), 2.35), 0, -0.05, 0.17, 0.26), ROSSO, 0.6);
            break;
        case I::quota:
            b.figura(punta(p, 0.30, -0.80, 0.72, 1.20), MONTE, 0.42, 0.4), b.figura(punta(p, -0.28, -0.80, 0.80, 1.55), MONTE, 0.62, 0.5);
            if (p.y > 0.30 + 0.10 * std::sin(p.x * 16)) b.segno(punta(p, -0.28, -0.80, 0.76, 1.48), BIANCO, 0.95);
            b.figura(asta(p, 0.58, -0.05, 0.58, 0.66, 0.045), ROSSO, 0.6), b.figura(punta(p, 0.58, 0.58, 0.18, 0.28), ROSSO, 0.62);
            break;
        case I::peso:
            b.figura(anello(p, 0, 0.52, 0.17, 0.06), METALLO, 0.6), b.figura(std::max(std::abs(p.x) - (0.42 + 0.26 * (0.36 - p.y)), std::max(p.y - 0.36, -0.62 - p.y)), METALLO, 0.42, 0.7);
            b.segno(std::min({asta(p, 0.14, 0.12, -0.14, -0.08, 0.045), anello(p, 0, -0.18, 0.15, 0.045)}), OCRA, 0.95);
            break;
        case I::tempo:
            b.figura(cassa(p, 0, 0.78, 0.11, 0.09, 0.03), OCRA, 0.7), b.figura(cerchio(p, 0, -0.04, 0.72), OCRA, 0.66, 0.6), b.figura(cerchio(p, 0, -0.04, 0.56), BIANCO, 0.94);
            for (int k = 0; k < 12; ++k) { const Q q = gira(la(p, 0, -0.04), k * PI / 6); b.segno(cassa(q, 0, 0.47, 0.02, k % 3 ? 0.03 : 0.06), NERO, 0.1); }
            b.segno(asta(p, 0, -0.04, 0, 0.32, 0.035), NERO, 0.1), b.segno(asta(p, 0, -0.04, 0.24, -0.16, 0.045), NERO, 0.1), b.segno(cerchio(p, 0, -0.04, 0.07), ROSSO, 0.5);
            break;
        case I::strada: {
            fiume(b, 9);
            b.t = {}; const double x = 0.34 * std::sin(p.y * 3.1);
            b.segno(-1, PRATO, 0.48 + 0.08 * std::sin(p.x * 9)), b.segno(std::abs(p.x - x) - 0.20, CIELO, 0.45), b.segno(std::abs(p.x - x - 0.10) - 0.02, CIELO, 0.8);
            for (int k = -4; k < 5; ++k) b.segno(asta(p, 0.62 - 0.30 * std::cos(k * 0.6), k * 0.20, 0.62 - 0.30 * std::cos(k * 0.6 + 0.35), k * 0.20 + 0.11, 0.035), ROSSO, 0.55);
            b.figura(cerchio(p, 0.50, 0.62, 0.13), ROSSO, 0.65), b.figura(cerchio(p, -0.60, -0.50, 0.13), BIANCO, 0.95);
            break;
        }
        case I::elica_ferma: elica(b, p, 0.9, 0.84); break;
        case I::ruota:
            b.figura(std::max(anello(p, 0, 0, 0.56, 0.16), -std::max(std::abs(p.y - p.x * 0.5 - 0.1) - 0.10, 0.1 - p.x)), NERO, 0.35, 0.5);
            for (int k = 0; k < 6; ++k) if (k != 0) { const double a = k * PI / 3 + 0.4; b.segno(asta(p, 0, 0, 0.42 * std::cos(a), 0.42 * std::sin(a), 0.028), METALLO, 0.8); }
            b.figura(cerchio(p, 0, 0, 0.13), METALLO, 0.7), b.segno(asta(p, 0.10, 0.06, 0.34, 0.02, 0.028), METALLO, 0.8), b.segno(p.y + 0.76 + 0.03 * std::sin(p.x * 20), TERRA, 0.5);
            break;
        case I::toppe:
            b.segno(-1, TELA, 0.72 + 0.05 * std::sin(p.x * 14) * std::sin(p.y * 14));
            for (Q c : {Q{-0.5, 0.5}, Q{0.55, 0.35}, Q{0.1, -0.7}, Q{-0.68, -0.25}, Q{0.05, 0.74}}) b.segno(cerchio(p, c.x, c.y, 0.09), NERO, 0.06);
            for (int k = 0; k < (o.metallo == 2 ? 2 : 1); ++k) { const Q q = gira(la(p, k ? 0.42 : -0.12, k ? -0.36 : 0.02), k ? 0.4 : -0.25); b.figura(cassa(q, 0, 0, 0.30, 0.28), k ? ROSSO : VERDE, 0.55); if (std::fmod(std::abs(q.x * 1.0 + q.y) + 9, 0.16) < 0.08) b.segno(std::abs(cassa(q, 0, 0, 0.23, 0.21)) - 0.02, TELA, 0.95); }
            break;
        case I::cerotto: b.figura(cerchio(p, 0, 0, 0.76), BIANCO, 0.92), b.figura(std::min(cassa(p, 0, 0, 0.17, 0.50), cassa(p, 0, 0, 0.50, 0.17)), ROSSO, 0.62, 0.3); break;
        case I::proiettile:
            for (int i = 0; i < 3; ++i) { const Q q = la(p, -0.48 + 0.48 * i, i == 1 ? 0.08 : -0.06); b.figura(std::max(ovale(q, 0, 0.18, 0.135, 0.52), -q.y + 0.10), i == 1 ? ROSSO : CUOIO, 0.65, 0.5), b.figura(cassa(q, 0, -0.22, 0.16, 0.34, 0.02), OCRA, 0.72, 0.5), b.figura(cassa(q, 0, -0.60, 0.18, 0.045), OCRA, 0.5); }
            break;
        case I::mirino:
            for (double r : {0.70, 0.40}) b.segno(anello(p, 0, 0, r, 0.045), METALLO, 0.92);
            b.segno(std::min(cassa(p, 0, 0, 0.74, 0.022), cassa(p, 0, 0, 0.022, 0.74)), METALLO, 0.85);
            if (o.gruppo == 1) b.figura(cerchio(p, 0, 0, 0.14), ROSSO, 0.65); else b.figura(cassa(gira(p, 0.4), 0, 0, 0.30, 0.055, 0.02), NERO, 0.3), b.figura(asta(gira(p, 0.4), 0, -0.18, 0, 0.12, 0.035), NERO, 0.3);
            break;
        case I::cuneo: case I::capo: {
            const int n = o.metallo == 2 && o.icona == I::cuneo ? 6 : 3;
            for (int i = 0; i < n; ++i) {
                const double lato = i % 2 ? 1 : -1, giro = (i + 1) / 2, k = n == 6 ? 0.25 : 0.36;
                const Q q = la(p, i ? lato * giro * (n == 6 ? 0.30 : 0.50) : 0, (n == 6 ? 0.62 : 0.42) - giro * (n == 6 ? 0.36 : 0.52), k);
                const bool capo = i == 0 && o.icona == I::capo, noi = i == 1 && o.icona == I::cuneo && n == 3;
                const Rampa r = capo || noi ? ROSSO : TELA;
                b.figura(asta(q, 0, -0.72, 0, 0.55, 0.13), r, 0.6), b.figura(cassa(q, 0, 0.18, 0.95, 0.20, 0.08), r, capo || noi ? 0.66 : 0.80), b.figura(cassa(q, 0, -0.70, 0.36, 0.11, 0.05), r, 0.7);
            }
            if (o.icona == I::capo && o.metallo == 2) b.figura(stella(p, 0, -0.52, 0.30), OCRA, 0.9);
            break;
        }
        case I::occhio:
            if (o.gruppo == 2) { aereo(b, 2); b.figura(anello(p, 0, 0, 0.86, 0.045), OCRA, 0.8); break; }
            for (int s : {1, -1}) b.figura(cassa(la(p, s * 0.33, -0.06), 0, 0, 0.22, 0.52, 0.08), NERO, 0.38, 0.6), b.figura(cerchio(p, s * 0.33, -0.56, 0.25), OCRA, 0.6), b.segno(cerchio(p, s * 0.33, -0.56, 0.17), CIELO, 0.8), b.segno(cerchio(p, s * 0.33 - 0.06, -0.50, 0.05), BIANCO, 0.98), b.figura(cassa(p, s * 0.33, 0.52, 0.16, 0.08, 0.03), OCRA, 0.6);
            b.figura(cassa(p, 0, 0.08, 0.13, 0.11, 0.03), OCRA, 0.55);
            break;
        case I::carta: {                       // la carta del comando: il fiume, la strada, e il cerchio rosso
            const Q q = la(p, 0, -0.02);
            b.figura(cassa(gira(q, 0.10), 0, 0, 0.84, 0.64, 0.03), TELA, 0.86, 0.3);
            const auto dentro = [&](double d) { return std::max(d, cassa(gira(q, 0.10), 0, 0, 0.78, 0.58)); };
            for (double x : {-0.28, 0.28}) b.segno(dentro(std::abs(gira(q, 0.10).x - x) - 0.012), TELA, 0.66);        // le pieghe
            b.segno(dentro(std::abs(q.y + 0.10 - 0.16 * std::sin(q.x * 4.2)) - 0.075), CIELO, 0.62);
            b.segno(dentro(std::abs(q.y - 0.55 * q.x - 0.22) - 0.022), LEGNO, 0.45);
            for (Q c : {Q{-0.52, 0.32}, Q{0.52, -0.36}, Q{-0.40, -0.42}}) b.segno(cassa(q, c.x, c.y, 0.055, 0.055), NERO, 0.25);
            b.segno(cassa(q, 0.20, 0.30, 0.075, 0.05), NERO, 0.2);
            b.segno(anello(q, 0.20, 0.30, 0.24, 0.045), ROSSO, 0.72);
            if (o.metallo == 2) b.figura(cassa(gira(la(p, -0.44, -0.46), -0.35), 0, 0, 0.24, 0.19, 0.02), NERO, 0.3, 0.5), b.segno(cassa(gira(la(p, -0.44, -0.46), -0.35), 0, 0, 0.18, 0.13), OCRA, 0.7), b.segno(cerchio(gira(la(p, -0.44, -0.46), -0.35), 0.02, 0.0, 0.07), NERO, 0.3);      // e la lastra che l'ha trovata
            else b.figura(asta(p, 0.36, 0.44, 0.74, 0.86, 0.05), ROSSO, 0.55);      // o la matita che l'ha segnato
            break;
        }
        case I::lavagna: {                    // la lavagna della scuola: un giro della morte col gesso
            b.figura(cassa(p, 0, 0.04, 0.84, 0.64, 0.03), LEGNO, 0.55, 0.4), b.figura(cassa(p, 0, 0.04, 0.74, 0.54), NERO, 0.24);
            const auto dentro = [&](double d) { return std::max(d, cassa(p, 0, 0.04, 0.70, 0.50)); };
            if (o.metallo == 0) b.segno(dentro(asta(p, -0.60, -0.28, -0.05, -0.28, 0.030)), TELA, 0.9), b.segno(dentro(asta(p, -0.05, -0.28, 0.56, 0.34, 0.030)), TELA, 0.9);
            else b.segno(dentro(asta(p, -0.66, -0.34, 0.66, -0.34, 0.026)), TELA, 0.9), b.segno(anello(p, 0, 0.03, 0.36, 0.030), TELA, 0.9);
            const Q q = o.metallo == 0 ? gira(la(p, 0.24, 0.02), -0.8) : la(p, 0, 0.39);
            b.segno(std::min({asta(q, -0.13, 0, 0.13, 0, 0.032), asta(q, 0.04, -0.15, 0.04, 0.15, 0.032), asta(q, -0.12, -0.06, -0.12, 0.06, 0.026)}), ROSSO, 0.8);
            b.figura(cassa(p, 0.30, -0.62, 0.40, 0.035), LEGNO, 0.7), b.segno(cassa(p, 0.24, -0.56, 0.10, 0.030), BIANCO, 0.95);
            break;
        }
        case I::sommergibile: {               // sotto il pelo, di fianco, con la bomba che gli scende accanto
            if (o.metallo == 2) {                  // costretto a galla: la prua che sbuca di sbieco, la schiuma, la nafta attorno
                const Q r = gira(la(p, 0.02, 0.02), -0.32);
                b.figura(std::max(ovale(r, 0, 0, 0.80, 0.17), -(p.y + 0.36)), GRIGIOVERDE, 0.58, 0.7), b.figura(cassa(r, 0.02, 0.22, 0.15, 0.13), GRIGIOVERDE, 0.48);
                b.segno(asta(r, 0.06, 0.34, 0.06, 0.62, 0.024), METALLO, 0.75), b.segno(asta(r, 0.34, 0.15, 0.56, 0.24, 0.030), METALLO, 0.35);
                b.segno(p.y + 0.20 + 0.03 * std::sin(p.x * 11), ACQUA, 0.40), b.segno(ovale(p, -0.30, -0.52, 0.52, 0.10), NERO, 0.22);
                b.segno(std::max(std::abs(p.y + 0.20 + 0.03 * std::sin(p.x * 11)) - 0.045, std::abs(p.x + 0.10) - 0.62), BIANCO, 0.85);
                for (Q c : {Q{-0.55, 0.02}, Q{-0.40, 0.12}, Q{0.36, -0.06}}) b.segno(std::hypot(p.x - c.x, p.y - c.y) - 0.04, BIANCO, 0.75);
                break;
            }
            b.segno(p.y - 0.34, ACQUA, 0.42), b.segno(std::abs(p.y - 0.34 - 0.03 * std::sin(p.x * 13)) - 0.022, BIANCO, 0.8);
            b.figura(std::max(ovale(p, -0.04, -0.22, 0.84, 0.17), p.y + 0.10), METALLO, 0.46, 0.6), b.figura(ovale(p, -0.04, -0.20, 0.80, 0.12), GRIGIOVERDE, 0.55, 0.5);
            b.figura(cassa(p, 0.10, 0.02, 0.15, 0.15), GRIGIOVERDE, 0.48), b.segno(asta(p, 0.14, 0.14, 0.14, 0.50, 0.024), METALLO, 0.7), b.segno(asta(p, 0.14, 0.50, 0.24, 0.50, 0.024), METALLO, 0.7);
            b.figura(asta(p, -0.52, 0.18, -0.52, 0.40, 0.085), METALLO, 0.35, 0.6), b.segno(asta(p, -0.62, 0.52, -0.42, 0.52, 0.022), METALLO, 0.3);
            for (Q c : {Q{-0.36, 0.05}, Q{-0.24, 0.18}, Q{0.52, 0.06}, Q{0.60, 0.20}}) b.segno(std::hypot(p.x - c.x, p.y - c.y) - 0.035, BIANCO, 0.7);
            break;
        }
        case I::aquila:                       // l'aquila da pilota: ali aperte, corona sopra
            for (int s : {1, -1}) {
                double d = asta(p, s * 0.10, 0.20, s * 0.80, 0.34, 0.09);
                for (int k = 0; k < 5; ++k) d = std::min(d, asta(p, s * (0.18 + 0.155 * k), 0.24, s * (0.22 + 0.165 * k), -0.34 + 0.115 * k, 0.085));
                b.figura(d, OCRA, 0.74, 0.5);
                for (int k = 0; k < 4; ++k) b.segno(asta(p, s * (0.265 + 0.155 * k), 0.12, s * (0.30 + 0.165 * k), -0.26 + 0.115 * k, 0.018), OCRA, 0.30);
            }
            b.figura(std::min({asta(p, 0, -0.30, -0.20, -0.72, 0.09), asta(p, 0, -0.30, 0, -0.78, 0.09), asta(p, 0, -0.30, 0.20, -0.72, 0.09)}), OCRA, 0.58, 0.5);
            b.figura(ovale(p, 0, -0.04, 0.19, 0.36), OCRA, 0.78, 0.7);
            b.figura(std::min(cerchio(p, 0.02, 0.36, 0.15), asta(p, 0.10, 0.36, 0.26, 0.31, 0.05)), OCRA, 0.88, 0.5), b.segno(cerchio(p, 0.06, 0.40, 0.03), NERO, 0.1);
            b.figura(std::min({cassa(p, 0, 0.66, 0.24, 0.06), punta(p, -0.17, 0.68, 0.10, 0.24), punta(p, 0, 0.68, 0.10, 0.28), punta(p, 0.17, 0.68, 0.10, 0.24)}), OCRA, 0.92);
            b.segno(cerchio(p, 0, -0.06, 0.12), ROSSO, 0.60), b.segno(std::min(cassa(p, 0, -0.06, 0.03, 0.09), cassa(p, 0, -0.06, 0.09, 0.03)), BIANCO, 0.95);
            break;
        case I::medaglia:
            if (o.metallo == 2) for (int i = 0; i < 4; ++i) medaglia(b, -0.60 + 0.40 * i, i % 2 ? -0.10 : 0.06, 0.52, i == 0 ? CIELO : i == 1 ? ROSSO : i == 2 ? VERDE : NERO, i == 1 ? BIANCO : OCRA);
            else medaglia(b, 0, 0, 1.0, CIELO, CIELO);
            break;
        case I::spalline:
            b.figura(cassa(p, 0, 0, 0.42, 0.74, 0.16), o.metallo == 2 ? NERO : GRIGIOVERDE, 0.5, 0.3), b.segno(std::abs(cassa(p, 0, 0, 0.33, 0.65, 0.12)) - 0.028, OCRA, 0.8);
            for (int i = 0; i < (o.metallo == 2 ? 3 : 1); ++i) b.figura(stella(p, 0, o.metallo == 2 ? 0.36 - 0.38 * i : -0.08, o.metallo == 2 ? 0.19 : 0.26), OCRA, 0.95);
            b.figura(cerchio(p, 0, 0.60, 0.07), OCRA, 0.7);
            break;
        case I::comando:
            b.figura(cassa(p, 0, 0.0, 0.76, 0.56, 0.03), LEGNO, 0.5), b.figura(cassa(p, 0, 0.0, 0.66, 0.46), NERO, 0.22);
            for (int i = 0; i < 4; ++i) b.segno(cassa(p, -0.22, 0.30 - 0.20 * i, 0.30 - 0.05 * (i % 2), 0.03), TELA, 0.9), b.segno(cassa(p, 0.34, 0.30 - 0.20 * i, 0.14, 0.03), i == 0 ? ROSSO : TELA, i == 0 ? 0.75 : 0.8);
            for (int s : {1, -1}) b.figura(asta(p, s * 0.42, -0.56, s * 0.56, -0.92, 0.05), LEGNO, 0.45);
            b.figura(stella(p, 0, 0.72, 0.24), OCRA, 0.95);
            break;
        case I::licenza:
            b.segno(asta(p, -1, -0.66, 1, -0.66, 0.03), METALLO, 0.7), b.figura(cassa(p, 0.10, -0.06, 0.52, 0.22, 0.08), VERDE, 0.42, 0.6), b.figura(cassa(p, -0.50, 0.10, 0.24, 0.38, 0.03), VERDE, 0.5), b.segno(cassa(p, -0.50, 0.20, 0.12, 0.12), OCRA, 0.9), b.figura(cassa(p, 0.46, 0.28, 0.08, 0.18, 0.02), NERO, 0.3);
            for (int i = 0; i < 3; ++i) b.figura(cerchio(p, 0.40 - 0.28 * i, 0.60 + 0.08 * i, 0.11 + 0.05 * i), FUMO, 0.75);
            for (double x : {-0.50, -0.06, 0.34}) b.figura(anello(p, x, -0.44, 0.15, 0.045), ROSSO, 0.55);
            b.figura(punta(gira(la(p, 0.62, -0.46), -1.57), 0, -0.10, 0.14, 0.26), ROSSO, 0.5);
            break;
        case I::valigia:
            if (o.gruppo == 4) {                         // gli stivali di chi torna a piedi
                for (int i : {1, 0}) { const Q q = la(p, i ? 0.32 : -0.30, i ? 0.10 : -0.08); b.figura(cassa(q, -0.06, 0.22, 0.16, 0.46, 0.05), CUOIO, 0.55, 0.6), b.figura(cassa(q, 0.07, -0.30, 0.30, 0.13, 0.10), CUOIO, 0.45, 0.4), b.figura(cassa(q, 0.07, -0.45, 0.31, 0.045), NERO, 0.25); }
                break;
            }
            b.figura(anello(p, 0, 0.36, 0.20, 0.05), CUOIO, 0.4), b.figura(cassa(p, 0, -0.14, 0.74, 0.46, 0.08), CUOIO, 0.60, 0.5);
            for (int s : {1, -1}) b.segno(cassa(p, s * 0.40, -0.14, 0.055, 0.43), CUOIO, 0.25), b.segno(cassa(p, s * 0.40, 0.06, 0.075, 0.05), OCRA, 0.9);
            b.figura(cassa(gira(p, 0.2), -0.02, -0.18, 0.19, 0.13), TELA, 0.95), b.segno(cassa(gira(p, 0.2), -0.02, -0.18, 0.12, 0.025), ROSSO, 0.5);
            break;
        case I::pace: {
            for (int s : {1, -1}) for (int k = 0; k < 6; ++k) { const double a = -1.35 + 0.42 * k; const Q q = gira(la(p, s * 0.62 * std::cos(a), 0.66 * std::sin(a)), s > 0 ? a + 1.2 : PI - a - 1.2); b.figura(ovale(q, 0, 0, 0.19, 0.085), VERDE, 0.62, 0.4); }
            b.figura(std::max(cerchio(p, 0, 0.08, 0.34), -0.20 - p.y), OCRA, 0.78, 0.6), b.figura(cassa(p, 0, -0.22, 0.43, 0.07, 0.03), OCRA, 0.6), b.figura(cerchio(p, 0.06, -0.36, 0.09), OCRA, 0.45), b.figura(cassa(p, 0, 0.47, 0.07, 0.07), LEGNO, 0.5);
            break;
        }
        case I::elenco:
            b.figura(cassa(p, 0, 0, 0.56, 0.76, 0.02), TELA, 0.93);
            b.figura(stella(p, 0, 0.50, 0.17), OCRA, 0.8);
            for (int i = 0; i < 5; ++i) b.segno(cassa(p, -0.10, 0.20 - 0.18 * i, 0.32, 0.028), i == 2 ? ROSSO : NERO, i == 2 ? 0.5 : 0.35), b.segno(cassa(p, 0.38, 0.20 - 0.18 * i, 0.06, 0.028), i == 2 ? ROSSO : NERO, i == 2 ? 0.5 : 0.35);
            b.figura(cerchio(p, 0.42, -0.70, 0.18), ROSSO, 0.5, 0.5);
            break;
        case I::asso:
            for (int i : {1, 0}) { const Q q = gira(la(p, i ? -0.16 : 0.10, i ? 0.06 : -0.02), i ? 0.35 : -0.12); b.figura(cassa(q, 0, 0, 0.44, 0.66, 0.06), i ? ROSSO : BIANCO, i ? 0.45 : 0.95); if (!i) { const Q c = la(q, 0, -0.02, 0.40); b.segno(std::min({cerchio(c, 0.32, -0.10, 0.36), cerchio(c, -0.32, -0.10, 0.36), punta(c, 0, 0.02, 0.62, 0.86), punta(c, 0, -0.80, 0.24, 0.70)}), NERO, 0.08); } }
            break;
        case I::secchio:
            if (o.gruppo == 4) b.figura(punta(p, 0.10, 0.16, 0.34, 0.80), FUOCO, 0.55), b.segno(punta(p, 0.10, 0.16, 0.18, 0.46), FUOCO, 0.95);
            else for (int s : {1, -1}) { const Q q = gira(la(p, 0, 0.38), s * 0.6); b.figura(cassa(q, 0, 0.06, 0.07, 0.42, 0.03), s > 0 ? LEGNO : METALLO, 0.65); b.figura(s > 0 ? cassa(q, 0, 0.44, 0.22, 0.11, 0.03) : std::max(cerchio(q, 0, 0.46, 0.17), -cassa(q, 0, 0.58, 0.06, 0.14)), METALLO, 0.6); }
            b.figura(std::max(std::abs(p.x) - (0.40 + 0.20 * (p.y + 0.70)), std::max(p.y - 0.16, -0.74 - p.y)), o.gruppo == 4 ? ROSSO : METALLO, 0.55, 0.6), b.figura(ovale(p, 0, 0.16, 0.57, 0.08), o.gruppo == 4 ? CIELO : NERO, o.gruppo == 4 ? 0.7 : 0.25);
            break;
        case I::pennello: {
            const Q q = gira(p, -0.75);
            b.segno(std::max(cerchio(p, -0.35, -0.42, 0.42 + 0.05 * std::sin(std::atan2(p.y + 0.42, p.x + 0.35) * 5)), -9.0), ROSSO, 0.60);
            b.figura(cassa(q, 0, 0.48, 0.065, 0.46, 0.04), LEGNO, 0.65), b.figura(cassa(q, 0, 0.00, 0.13, 0.13, 0.02), METALLO, 0.8), b.figura(std::max(ovale(q, 0, -0.18, 0.17, 0.40), q.y + 0.10), ROSSO, 0.45, 0.4);
            break;
        }
        case I::spade:
            for (int s : {1, -1}) { const Q q = gira(p, s * 0.72); b.figura(std::min(cassa(q, 0, 0.22, 0.055, 0.60, 0.02), punta(q, 0, 0.80, 0.055, 0.12)), METALLO, s > 0 ? 0.92 : 0.75), b.figura(cassa(q, 0, -0.40, 0.22, 0.045, 0.02), OCRA, 0.8), b.figura(cassa(q, 0, -0.60, 0.05, 0.16, 0.02), CUOIO, 0.45), b.figura(cerchio(q, 0, -0.80, 0.075), OCRA, 0.8); }
            break;
        case I::rosa:
            if (o.gruppo == 4) {                         // un fiore nella canna
                b.figura(cassa(p, -0.02, -0.44, 0.13, 0.46, 0.02), METALLO, 0.45, 0.6), b.segno(asta(p, 0, 0.0, 0.06, 0.34, 0.035), VERDE, 0.6), b.figura(ovale(gira(la(p, 0.20, 0.10), 0.6), 0, 0, 0.17, 0.07), VERDE, 0.7);
                for (int k = 0; k < 7; ++k) b.figura(cerchio(p, 0.07 + 0.22 * std::cos(k * 0.9), 0.52 + 0.22 * std::sin(k * 0.9), 0.12), BIANCO, 0.95);
                b.figura(cerchio(p, 0.07, 0.52, 0.13), OCRA, 0.9);
                break;
            }
            for (int k = 0; k < 4; ++k) { const Q q = gira(p, k * PI / 2); b.figura(punta(q, 0, 0, 0.17, 0.80), k == 0 ? ROSSO : BIANCO, q.x < 0 ? 0.92 : 0.60); }
            for (int k = 0; k < 4; ++k) { const Q q = gira(p, k * PI / 2 + PI / 4); b.figura(punta(q, 0, 0.16, 0.09, 0.32), OCRA, 0.8); }
            b.figura(cerchio(p, 0, 0, 0.11), OCRA, 0.9);
            break;
        case I::bandiera:
            for (int i : {0, 2, 1}) {
                const double x = -0.62 + 0.42 * i, y = i == 1 ? 0.52 : 0.26, w = (p.x - x) / 0.52, o_ = 0.05 * std::sin(w * 5 + i);
                b.figura(asta(p, x, y + 0.26, x, -0.80, 0.03), LEGNO, 0.5);
                const double d = cassa(p, x + 0.27, y + o_, 0.25, 0.20), v = (p.y - y - o_) / 0.20;
                if (i == 0) b.figura(d, w < 0.35 ? VERDE : w < 0.68 ? BIANCO : ROSSO, w < 0.35 ? 0.6 : w < 0.68 ? 0.95 : 0.6);
                else if (i == 1) b.figura(d, std::min({std::abs(v), std::abs(w - 0.5) * 2.4}) < 0.26 ? ROSSO : std::min({std::abs(v), std::abs(w - 0.5) * 2.4, std::abs(std::abs(v) - std::abs(w - 0.5) * 2)}) < 0.45 ? BIANCO : CIELO, std::min(std::abs(v), std::abs(w - 0.5) * 2.4) < 0.26 ? 0.6 : std::min({std::abs(v), std::abs(w - 0.5) * 2.4, std::abs(std::abs(v) - std::abs(w - 0.5) * 2)}) < 0.45 ? 0.95 : 0.12);
                else b.figura(d, v > 0.33 || (v < -0.33 && w < 0.5) ? ROSSO : v < -0.33 ? VERDE : BIANCO, v > 0.33 || v < -0.33 ? 0.55 : 0.95);
            }
            break;
    }
}
}  // namespace

void icona(Tela& t, int x0, int y0, const Obiettivo& o, bool presa) {
    static const Rampa SMALTO[]{CIELO, ROSSO, VERDE, TERRA, NERO, ACQUA, GRIGIOVERDE};
    static constexpr double BUIO[]{0.06, 0.10, 0.12, 0.22, 0.20, 0.25, 0.30};
    const Rampa metallo = o.metallo == 0 ? CUOIO : o.metallo == 1 ? METALLO : OCRA;
    constexpr double R = LATO_ICONA / 2.0;
    static const Carattere cifre = Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt");
    for (int j = 0; j < LATO_ICONA; ++j)
        for (int i = 0; i < LATO_ICONA; ++i) {
            const double x = (i + 0.5 - R) / R, y = (R - j - 0.5) / R, r = std::hypot(x, y);
            if (r > 1) continue;
            Tinta_ c;
            if (r > 0.86) {                          // il cerchio di metallo, tornito
                const double luce = 0.52 + 0.42 * (y - x) * 0.7 * (r > 0.93 ? 1 : -1);
                c = r > 0.965 || r < 0.89 ? Tinta_{NERO, 0.05} : Tinta_{metallo, std::clamp(luce, 0.12, 0.98)};
            } else {
                Pennello b{{x / 0.86, y / 0.86}, {}};
                disegna(b, o);
                c = b.t;
                if (c.l < 0) c = {SMALTO[o.gruppo], BUIO[o.gruppo] + 0.16 + 0.14 * y};
            }
            if (!presa) c = {METALLO, r > 0.86 ? 0.12 + 0.30 * c.l : 0.16 + 0.42 * c.l * (c.r.base == SMALTO[o.gruppo].base ? 0.35 : 1)};      // ancora da prendere: un conio di ferro
            t.pixel(x0 + i, y0 + j, c.r.in(static_cast<int>(std::floor(std::clamp(c.l, 0.0, 0.999) * c.r.gradini + (retino(i, j) - 0.5) * 0.5))));
        }
    if (o.dato && o.icona != Icona::aereo) {       // quanti, su una targhetta
        const std::string s = std::to_string(o.dato);
        const int w = cifre.misura(s) + 5, x = x0 + LATO_ICONA - w, y = y0 + LATO_ICONA - 11;
        t.rettangolo_pieno(x, y, w, 11, presa ? metallo.in(metallo.gradini - 2) : NERO.in(3)), t.cornice(x, y, w, 11, NERO.in(0));
        cifre.disegna(t, x + 3, y + 2, s, NERO.in(0));
    }
}

// ---------------------------------------------------------------- l'avviso

namespace { constexpr double DURA = 5.5, SCENDE = 0.35; }

void Avvisi::avanza(double dt) {
    if (quale_ >= 0 && (t_ += dt) > DURA) quale_ = -1;
    if (quale_ < 0 && !o_.nuovi.empty()) quale_ = o_.nuovi.front(), o_.nuovi.erase(o_.nuovi.begin()), t_ = 0;
}

void Avvisi::disegna(Tela& t) const {
    if (quale_ < 0) return;
    static const Carattere grande = Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt"), piccolo = Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt");
    const Obiettivo& o = Obiettivi::tutti()[static_cast<std::size_t>(quale_)];
    const std::string testa = std::string("Obiettivo: ") + Obiettivi::gruppi()[static_cast<std::size_t>(o.gruppo)];
    const int w = std::max({grande.misura(o.nome), piccolo.misura(o.testo), piccolo.misura(testa)}) + 72, h = 54, x = (t.larghezza() - w) / 2;
    const double k = std::clamp(std::min(t_ / SCENDE, (DURA - t_) / SCENDE), 0.0, 1.0);
    const int y = static_cast<int>(std::lround(-h - 4 + (h + 12) * k * (2 - k)));
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const int a = std::min({i, j, w - 1 - i, h - 1 - j});
            if (std::min(i, w - 1 - i) + std::min(j, h - 1 - j) < 3) continue;         // gli angoli smussati
            const double l = 0.92 - 0.05 * j / h + 0.03 * (rumore(static_cast<double>(i) / 3, static_cast<double>(j) / 3, 610) - 0.5);
            if (y + j >= 0) t.pixel(x + i, y + j, a == 0 ? CUOIO.in(1) : a == 2 ? OCRA.in(5) : TELA.in(static_cast<int>(std::floor(std::clamp(l, 0.0, 0.999) * TELA.gradini + (retino(i, j) - 0.5) * 0.5))));
        }
    icona(t, x + 10, y + 7, o, true);
    piccolo.disegna(t, x + 60, y + 8, testa, ROSSO.in(3)), grande.disegna(t, x + 60, y + 18, o.nome, NERO.in(1)), piccolo.disegna(t, x + 60, y + 37, o.testo, CUOIO.in(2));
}

}  // namespace kots
