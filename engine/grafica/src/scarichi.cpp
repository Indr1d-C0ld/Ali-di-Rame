// Quello che di notte tradisce un aereo: la fiamma agli scarichi. E quello che si accende apposta: le luci sotto l'ala, per vedere il prato prima di toccarlo.
// Le bocche sono dove finiscono i tubi del modello (fabbrica.hpp, modello_trimotore.cpp); la fiamma è lunga quanto il motore spinge, e trema a ogni scoppio.

#include <algorithm>
#include <cmath>

#include "fili.hpp"
#include "grafica/notte.hpp"
#include "grafica/rumore.hpp"

namespace kots {

namespace {
using namespace rampa;
double quanto(const Velivolo& v, int n) {              // 0–1: come tira quel motore
    const auto& m = v.motore_n(n);
    const double g = m.giri / std::max(1.0, m.giri0);
    if (v.rottame || g < 0.25 || !v.comandi.contatto || v.comandi.escluso[static_cast<std::size_t>(n)]) return 0;
    return std::min(1.0, g) * (0.16 + 0.84 * v.comandi.manetta * m.resa());
}
}  // namespace

namespace {
double rovente(const Velivolo& v) { return v.scheda().silenziatore.c_e && !v.rottame ? liscio(0.22, 0.95, v.silenziatore_caldo) : 0.0; }      // quanto è rosso il silenziatore
}  // namespace

std::vector<Bocca> scarichi_di(const Velivolo& v) {
    const Scheda& s = v.scheda();
    std::vector<Bocca> b;
    if (s.gotha()) {                   // un barile per motore, a destra, con la bocca in fuori [M, vista di fronte]
        for (int n = 0; n < v.quanti_motori(); ++n) b.push_back({v.sede_n(n).dove + V3{-0.51, -0.66, 0.65}, unita(V3{-0.45, -0.85, 0.05}), 0.048, n});
        return b;
    }
    if (s.voisin()) {                  // a scarico libero esce dal gomito, prima del barile; col silenziatore dalla bocca in fondo, senza fiamma [S]
        const V3 o = v.sede_n(0).dove;
        if (v.silenziato && !v.silenziatore_sfondato) b.push_back({o + V3{-0.47, -0.51, 0.05}, unita(V3{-0.56, -0.56, -0.60}), 0.020, 0});
        else b.push_back({o + V3{0.55, -0.27, 0.33}, unita(V3{0.10, -0.95, 0.10}), 0.055, 0});
        return b;
    }
    if (s.idro() && !e_italiana(s.nazione)) {      // lo Hiero e il Daimler: sei tubi corti a destra, uno per cilindro (con_scafo.hpp)
        const V3 o = v.sede_n(0).dove;
        const bool due = s.affiancati();
        for (int k = 0; k < 6; ++k) b.push_back({o + V3{(due ? 0.45 - 0.178 * k : 0.40 - 0.160 * k) - 0.055, -0.222, due ? 0.435 : 0.415}, unita(V3{-0.5, -0.8, 0.3}), 0.026, 0});
        return b;
    }
    if (s.idro()) {                    // sei tromboncini a destra della gondola, voltati all'indietro [S]
        const V3 o = v.sede_n(0).dove;
        for (int k = 0; k < 6; ++k) b.push_back({o + V3{0.44 - 0.172 * k - 0.075, -0.240, 0.445}, unita(V3{-0.6, -0.7, 0.35}), 0.028, 0});
        return b;
    }
    if (s.bimotore()) {                // un collettore solo per motore, a destra, con la campana voltata all'indietro [F, foto]
        for (int n = 0; n < v.quanti_motori(); ++n) b.push_back({{-1.20, v.sede_n(n).dove.y - 0.264, 1.07}, {-1, 0, 0}, 0.060, n});
        return b;
    }
    if (s.grande()) {                  // sei tubi corti per motore, voltati all'indietro
        for (int n = 0; n < v.quanti_motori(); ++n) {
            const auto& sd = v.sede_n(n);
            const double av = sd.spinge ? -1 : 1;
            for (int k = 0; k < 6; ++k) {
                const double u = 0.315 - 0.315 * (k / 2) + (k % 2 ? -0.073 : 0.073);
                b.push_back({sd.dove + V3{av * u - 0.085, -av * 0.205, 0.580}, unita(V3{-0.8, -av * 0.55, 0.25}), 0.029, n});
            }
        }
        return b;
    }
    const auto& d = s.motore;
    if (d.rotativo) {                  // lo scarico esce dalla cappottatura, sotto, dopo aver girato coi cilindri
        for (double y : {-0.20, 0.0, 0.20}) b.push_back({{d.x - 0.20, y, -std::sqrt(std::max(0.0, 0.52 * 0.52 - y * y))}, unita(V3{-0.9, 0, -0.35}), 0.035, 0});
        return b;
    }
    const double x0 = d.x - d.lungo + 0.16, x1 = d.x + d.lungo - 0.20;
    if (s.fusoliera.stile == "ufag") {  // sei bocche a sinistra
        const double passo = (x1 - x0) / (d.cilindri - 1);
        for (int i = 0; i < d.cilindri; ++i) b.push_back({{x1 - passo * i - 0.23, 0.50, 0.68 - 0.11 - 0.19}, unita(V3{-0.50, 0.72, -0.47}), 0.036, 0});
    } else if (s.fusoliera.stile == "phonix") {    // sei, a filo del cofano, voltate in giù
        const double passo = (x1 - x0) / (d.cilindri - 1);
        for (int i = 0; i < d.cilindri; ++i) b.push_back({{x1 - passo * i - 0.09, 0.27, 0.68 - 0.11 - 0.19}, unita(V3{-0.35, 0.45, -0.80}), 0.036, 0});
    } else if (s.fusoliera.stile == "phonix_c") {  // sei tromboncini, in fuori
        const double passo = (x1 - x0) / (d.cilindri - 1);
        for (int i = 0; i < d.cilindri; ++i) b.push_back({{x1 - passo * i - 0.145, 0.515, 0.68 - 0.11 - 0.023}, unita(V3{-0.36, 0.92, -0.16}), 0.050, 0});
    } else if (s.fusoliera.stile == "pomilio" || s.fusoliera.stile == "sia") {   // sei coppie corte, a destra, dalla spalla del cofano
        const double passo = (x1 - x0) / (d.cilindri - 1);
        for (int i = 0; i < d.cilindri; ++i) b.push_back({{x1 - passo * i - 0.02, -0.42, 0.575}, unita(V3{-0.30, -0.95, 0}), 0.036, 0});
    } else if (s.fusoliera.stile == "sp3") {       // sei coppie corte, a sinistra, allo scoperto
        for (int i = 0; i < d.cilindri; ++i) b.push_back({{d.x + 0.525 - 0.205 * i - 0.015, 0.18, 0.585}, unita(V3{-0.12, 0.98, 0.12}), 0.040, 0});
    } else if (s.fusoliera.stile == "sva") {       // sei, a destra, a filo del cofano
        for (int i = 0; i < d.cilindri; ++i) b.push_back({{1.33 - 0.17 * i, -0.40, 0.50}, unita(V3{-0.35, -0.93, 0.05}), 0.036, 0});
    } else if (s.fusoliera.stile == "re8") {       // due camini, uno per fila, che portano il fumo sopra l'ala
        for (int l : {1, -1}) b.push_back({{0.955, l * 0.33, 1.36}, unita(V3{-0.25, 0, 1}), 0.056, 0});
    } else if (s.fusoliera.stile == "bristol") {   // due tubi lunghi ai lati del cofano, che finiscono all'altezza del pilota
        for (int l : {1, -1}) b.push_back({{0.02, l * 0.475, 0.26}, unita(V3{-0.99, l * 0.12, -0.03}), 0.045, 0});
    } else if (s.fusoliera.stile == "spad") {      // due tubi lunghi: il fumo esce dietro il pilota, ed è per questo che si sente poco
        for (int l : {1, -1}) b.push_back({{s.spad13() ? -1.41 : -1.38, l * (s.spad13() ? 0.42 : 0.40), s.spad13() ? 0.165 : 0.12}, unita(V3{-0.98, l * 0.17, -0.05}), 0.050, 0});
    } else if (s.fusoliera.stile == "aviatik") b.push_back({{x0 - 0.11, -0.080 - 0.085 - 0.150, 0.68 - 0.11 + 0.13}, unita(V3{-0.70, -0.60, 0.38}), 0.058, 0});
    else if (s.fusoliera.stile == "saml") b.push_back({{x0 - 0.50, -0.084 - 0.085 - 0.27, 0.70 - 0.11 - 0.03}, unita(V3{-0.93, -0.36, 0}), 0.060, 0});
    else if (s.biposto()) {            // il camino, sopra l'ala; col tagliafiamma i buchi sono tutt'attorno, e la fiamma resta dentro
        const double passo = (x1 - x0) / (d.cilindri - 1), xc = x0 + (s.fusoliera.stile == "dfw" ? 3.2 : 1.5) * passo, ys = -(0.080 + 0.085);
        b.push_back({{xc - (s.tagliafiamma ? 0.15 : 0.12), ys - (s.tagliafiamma ? 0.046 : 0.05), s.tagliafiamma ? 1.66 : 1.50}, unita(V3{-0.22, 0, 1}), 0.058, 0});
    } else b.push_back({{0.35, -0.40, 0.40}, unita(V3{-0.96, -0.28, 0}), 0.055, 0});
    return b;
}

void luci_di_bordo(std::vector<Lampada>& l, const Velivolo& v, double t) {
    const double damper = v.scheda().tagliafiamma || (v.silenziato && !v.silenziatore_sfondato) ? 0.0 : 1.0;
    if (const double k = rovente(v); k > 0) l.push_back({v.in_mondo(v.sede_n(0).dove + V3{0, -0.50, 0.23}), 0.030 * k});
    int primo = -1;
    for (const auto& b : scarichi_di(v)) {             // una luce per motore: rischiara l'ala e il cofano di rosso
        if (b.motore == primo) continue;
        primo = b.motore;
        if (const double k = quanto(v, b.motore) * damper; k > 0.02) l.push_back({v.in_mondo(b.p + b.d * 0.14), 0.045 * k * (0.7 + 0.6 * grana(static_cast<int>(t * 43), v.numero + 17 * b.motore, 701))});
    }
    const auto& f = v.scheda().faretto;
    for (int k = 0; k < 2; ++k)
        if (v.acceso_faretto(k)) l.push_back({v.in_mondo({f.x + 0.10, (k ? -1 : 1) * f.y, f.z}), f.forza, v.q.ruota({std::cos(f.in_giu), 0, -std::sin(f.in_giu)}), f.cono, false});
}

void accese(Pittore& p, const Velivolo& v, double t) {
    if (!p.notte() || v.lontano) return;
    const Occhio& o = p.occhio();
    const double via = norma(v.pos - o.pos);
    Tela& te = p.tela();
    const auto& f = v.scheda().faretto;
    for (int k = 0; k < 2; ++k)
        if (v.acceso_faretto(k)) {     // la lente: di fronte abbaglia, di lato è un cerchietto
            const V3 q = v.in_mondo({f.x + 0.10, (k ? -1 : 1) * f.y, f.z}), d = v.q.ruota({std::cos(f.in_giu), 0, -std::sin(f.in_giu)});
            const double c = punto(d, unita(o.pos - q));
            lucciola(p, q, c > std::cos(1.6 * f.cono) ? 30.0 : c > 0 ? 0.5 : 0.0);
        }
    if (const double k = rovente(v); k > 0 && via < 2200) {      // «una lampada rossa che vaga nel cielo» [F: De Carlo]
        const V3 o1 = v.sede_n(0).dove;
        double x, y, z;
        for (int i = 0; i <= 40; ++i) {                          // il barile, a fette; più rosso dove entra il gas
            const double u = i / 40.0, caldo = k * (1.0 - 0.45 * u);
            if (caldo < 0.08 || !o.proietta(v.in_mondo(o1 + V3{0.45 - 0.86 * u, -0.36, 0.235}), x, y, z)) continue;
            const double m = 0.086 * o.f / z;
            if (m < 0.8) { if (i == 0) lucciola(p, v.in_mondo(o1 + V3{0.2, -0.36, 0.235}), 0.10 * k); break; }
            for (int dy = static_cast<int>(-m - 1); dy <= m + 1; ++dy)
                for (int dx = static_cast<int>(-m - 1); dx <= m + 1; ++dx) {
                    const int X = static_cast<int>(std::floor(x)) + dx, Y = static_cast<int>(std::floor(y)) + dy;
                    const double e = std::hypot(X + 0.5 - x, Y + 0.5 - y) / m, vivo = caldo * (1 - 0.40 * e * e);
                    if (e > 1 || X < 0 || Y < 0 || X >= te.larghezza() || Y >= te.altezza() || std::abs(z - static_cast<double>(p.prof(X, Y))) > 0.13 || retino(X, Y) > 0.25 + 1.6 * vivo) continue;
                    te.pixel(X, Y, FUOCO.in(std::clamp(static_cast<int>(1 + 6 * vivo + retino(X, Y)), 1, 7)));
                }
        }
    }
    if (via > 900) return;
    const V3 aria = unita(v.q.inversa(v.vel) * -1.0 + V3{-6, 0, 0});       // in volo la fiamma si piega nel vento; da fermi il soffio dell'elica fa quasi lo stesso
    int j = 0;
    for (const auto& b : scarichi_di(v)) {
        ++j;
        const int scatto = static_cast<int>(t * 47) + 5 * j;
        const double k = quanto(v, b.motore), r = grana(scatto, v.numero * 7 + j, 702), L = k * (0.12 + 0.42 * k) * (0.55 + 0.75 * r) * (b.r > 0.04 ? 1.0 : 0.6);
        if (L < 0.008) continue;
        const V3 q0 = v.in_mondo(b.p);
        if (v.silenziato && !v.silenziatore_sfondato) continue;
        if (v.scheda().tagliafiamma) {                 // niente lingua: dai fori trapela un rossore, che da cento metri non c'è più
            if (via > 90) continue;
            for (int i = 0; i < 112; ++i) {            // le stesse file di fori che disegna il pittore: sette, sfalsate, sedici per giro
                const int fila = i / 16;
                const double h = 1.41 + 0.030 * (fila + 0.5), g = 2 * PI * (i % 16 + 0.5 - 0.5 * (fila % 2)) / 16, caldo = k * (0.30 + 0.45 * grana(i, j, 704) + 0.25 * grana(scatto, i, 705));
                double x, y, z;
                if (caldo < 0.50 || !o.proietta(v.in_mondo({b.p.x + 0.05 - 0.185 * (h - 1.39) + 0.105 * std::cos(g), b.p.y + 0.105 * std::sin(g), h}), x, y, z)) continue;
                const int X = static_cast<int>(std::floor(x)), Y = static_cast<int>(std::floor(y)), m = std::max(1, static_cast<int>(0.010 * o.f / z));
                for (int dy = 0; dy < m; ++dy)
                    for (int dx = 0; dx < m; ++dx)
                        if (X + dx >= 0 && Y + dy >= 0 && X + dx < te.larghezza() && Y + dy < te.altezza() && z < static_cast<double>(p.prof(X + dx, Y + dy)) + 0.03) te.pixel(X + dx, Y + dy, FUOCO.in(caldo > 0.85 ? 5 : caldo > 0.65 ? 4 : 3));
            }
            continue;
        }
        if (via > 55) { if (j % 3 == 1 || v.quanti_motori() == 1) lucciola(p, q0 + v.q.ruota(b.d * (0.4 * L)), 0.055 * L / 0.5 * (0.6 + 0.8 * r)); if (via > 160) continue; }
        double x, y, z;
        if (!o.proietta(q0, x, y, z)) continue;
        const double mpp = z / o.f;
        const int n = std::clamp(static_cast<int>(L / std::max(0.004, 0.6 * mpp)), 1, 90);
        for (int i = 0; i <= n; ++i) {
            const double u = static_cast<double>(i) / n, s = u * L;
            const V3 q = b.p + b.d * s + aria * (0.9 * s * s / std::max(0.05, L)) + V3{0, 0.02 * u * std::sin(37 * u + scatto), 0.02 * u * std::cos(29 * u + scatto)};
            if (!o.proietta(v.in_mondo(q), x, y, z)) continue;
            const double g = b.r * (0.95 - 0.10 * u) * std::sqrt(std::max(0.0, 1 - u)) / mpp, m = std::max(0.5, g);
            for (int dy = static_cast<int>(-m - 1); dy <= m + 1; ++dy)
                for (int dx = static_cast<int>(-m - 1); dx <= m + 1; ++dx) {
                    const int X = static_cast<int>(std::floor(x)) + dx, Y = static_cast<int>(std::floor(y)) + dy;
                    const double e = std::hypot(X + 0.5 - x, Y + 0.5 - y) / m;
                    if (e > 1 || X < 0 || Y < 0 || X >= te.larghezza() || Y >= te.altezza() || z > static_cast<double>(p.prof(X, Y)) + 0.06) continue;
                    const double caldo = 1 - 0.75 * u - 0.45 * e + 0.25 * (r - 0.5);         // il cuore giallo in bocca, i bordi e la punta rossi, sfrangiati
                    if (caldo < 0.42 && retino(X, Y) > 0.35 + 1.4 * caldo) continue;
                    te.pixel(X, Y, caldo > 0.80 ? VAMPA.in(1) : caldo > 0.62 ? VAMPA.in(0) : FUOCO.in(std::clamp(static_cast<int>(3 + 11 * caldo), 2, FUOCO.gradini - 1)));
                }
        }
    }
}

}  // namespace kots
