#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"

#include "fili.hpp"
#include <algorithm>

#include "ferite.hpp"
#include "insegne.hpp"
#include "raster.hpp"

namespace kots {

// Le matricole a mano, cinque per sette. u, v in altezze di lettera, da sinistra e dal basso
bool scritta(const char* testo, double u, double v) {
    static constexpr struct { char c; std::uint8_t r[7]; } F[]{
        {'0', {14, 17, 17, 17, 17, 17, 14}}, {'-', {0, 0, 0, 14, 0, 0, 0}}, {'1', {4, 12, 4, 4, 4, 4, 14}}, {'2', {14, 17, 1, 2, 4, 8, 31}}, {'3', {31, 2, 4, 2, 1, 17, 14}}, {'4', {2, 6, 10, 18, 31, 2, 2}}, {'C', {14, 17, 16, 16, 16, 17, 14}}, {'a', {0, 0, 14, 1, 15, 17, 15}}, {'5', {31, 16, 30, 1, 1, 17, 14}}, {'6', {6, 8, 16, 30, 17, 17, 14}},
        {'7', {31, 1, 2, 4, 4, 8, 8}}, {'8', {14, 17, 17, 14, 17, 17, 14}}, {'9', {14, 17, 17, 15, 1, 2, 12}}, {'B', {30, 17, 17, 30, 17, 17, 30}}, {'A', {4, 10, 17, 17, 31, 17, 17}}, {'V', {17, 17, 17, 17, 17, 10, 4}}, {'D', {30, 17, 17, 17, 17, 17, 30}}, {'N', {17, 25, 21, 21, 19, 17, 17}}, {'S', {15, 16, 16, 14, 1, 1, 30}}, {'Q', {14, 17, 17, 17, 21, 18, 13}}, {'U', {17, 17, 17, 17, 17, 17, 14}}, {'R', {30, 17, 17, 30, 20, 18, 17}}, {'G', {14, 17, 16, 23, 17, 17, 14}}, {'L', {16, 16, 16, 16, 16, 16, 31}}, {'i', {4, 0, 12, 4, 4, 4, 14}}, {'P', {30, 17, 17, 30, 16, 16, 16}}, {'M', {17, 27, 21, 21, 17, 17, 17}}, {'I', {14, 4, 4, 4, 4, 4, 14}}, {'Z', {31, 1, 2, 4, 8, 16, 31}}, {'.', {0, 0, 0, 0, 0, 12, 12}}};
    if (v < 0 || v >= 1 || u < 0) return false;
    const int riga = 6 - static_cast<int>(v * 7), col = static_cast<int>(u * 7), n = col / 6, k = col % 6;
    for (int i = 0; testo[i]; ++i)
        if (i == n) {
            if (k > 4) return false;
            for (const auto& f : F) if (f.c == testo[i]) return (f.r[riga] >> (4 - k)) & 1;
        }
    return false;
}

namespace {
using namespace rampa;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr int OMBRA = 512;   // lato massimo della carta delle ombre
const Rampa TUTTE[]{TELA, OLIVA, TERRA, OCRA, COMPENSATO, METALLO, ROSSO, BIANCO, VERDE, NERO, CUOIO, PELLE, LEGNO, FUOCO, FUMO, CIELO, PRATO, CAMPO, MONTE, ACQUA, GRIGIOVERDE, GRIGIOAZZURRO, NUBE, VAMPA};

// Croce patente austro-ungarica: bracci che si allargano. x, y in −1…1
bool patente(double x, double y) {
    x = std::abs(x), y = std::abs(y);
    if (std::max(x, y) > 1) return false;
    const double l = std::max(x, y), c = std::min(x, y);
    return c < 0.13 + 0.36 * l * l;
}

struct Pezza {                     // ciò che serve sapere del punto da dipingere
    V3 P, N;
    const Parte* p;
    int parte;
    Mat m;
    double mpp;                    // metri per pixel
    bool dentro;
    int px = 0, py = 0;            // il punto dello schermo: per i retini
    bool altrui = false;           // un altro reparto, o un altro aereo: senza i segni e la matricola di quello della livrea
};

Tinta mimetica_macchi(double x, double y) {
    const double v = trama(x * 1.7 + 3.1, y * 1.7, 11, 3), w = trama(x * 3.3, y * 3.3 + 7, 23, 2);
    Tinta t;
    t.r = v < 0.43 ? OLIVA : v < 0.57 ? OCRA : TERRA;
    if (w > 0.68) t.r = OLIVA;
    if (w < 0.27) t.r = TERRA;
    t.alb = 0.05 * (trama(x * 9, y * 9, 31, 2) - 0.5);
    return t;
}
Tinta mimetica_oeffag(double x, double y) {   // pennellate a ricciolo, una sull'altra
    Tinta t;
    t.r = OCRA, t.alb = 0.05;
    const double c = 0.17;
    const int i0 = static_cast<int>(std::floor(x / c)), j0 = static_cast<int>(std::floor(y / c));
    double alto = -1;
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i) {
            const int a = i0 + i, b = j0 + j;
            const double k = grana(a, b, 7), px = (a + 0.2 + 0.6 * grana(a, b, 1)) * c, py = (b + 0.2 + 0.6 * grana(a, b, 2)) * c;
            const double g = 2 * PI * grana(a, b, 3), dx = x - px, dy = y - py, d = std::hypot(dx, dy) / c;
            const double giro = std::remainder(std::atan2(dy, dx) - g, 2 * PI);
            if (d < 0.40 || d > 0.80 || std::abs(giro) > 1.7 || k < alto) continue;   // un arco grosso
            alto = k;
            t.r = k < 0.36 ? OLIVA : k < 0.70 ? TERRA : OCRA, t.alb = k < 0.70 ? 0.04 : 0.14;
        }
    return t;
}

// l'apertura sotto la pancia del Gotha: lunga tre metri e mezzo, si stringe verso la coda
bool galleria(const Scheda& s, V3 P) { return s.gotha() && P.x < -2.04 && P.x > -5.55 && P.z < 0.0 && std::abs(P.y) < 0.80 * misto(0.415, 0.232, std::clamp((-2.0 - P.x) / 3.55, 0.0, 1.0)) && P.z < misto(-0.50, -0.27, std::clamp((-2.0 - P.x) / 3.55, 0.0, 1.0)); }
bool bocca(const Scheda& s, V3 P) { return galleria(s, P) || (s.voisin() && P.z > -0.30 && apertura(s, P.x, P.y) < 1) || (P.z > (s.doppia() && P.x < (s.grande() ? -0.9 : 0.0) ? 0.08 : 0.30) && std::abs(P.y) < 1.2 && apertura(s, P.x, P.y) < 1); }

enum class Livrea : std::uint8_t { hanriot, oeffag, saml, brandenburg, brandenburg_notte, caproni, caproni_notte, aviatik, ufag, spad, phonix, camel, phonix_c, spad_91, phonix_due, nieuport, nieuport27, pomilio, re8, sva, albatros5, dfw, sia, sp3, bristol, aeg, gotha, voisin, scafo , marina_ku};
Livrea livrea_di(const Scheda& s) {
    if (s.livrea == "oeffag_153") return Livrea::oeffag;
    if (s.livrea == "albatros_d5") return Livrea::albatros5;
    if (s.livrea == "dfw_204") return Livrea::dfw;
    if (s.livrea == "sia_36") return Livrea::sia;
    if (s.livrea == "aeg_nuvole") return Livrea::aeg;
    if (s.livrea == "gotha_esagoni") return Livrea::gotha;
    if (s.livrea == "voisin_sit") return Livrea::voisin;
    if (s.livrea == "macchi_m5") return Livrea::scafo;
    if (s.livrea == "w18_a78" || s.livrea == "lohner_l127") return Livrea::marina_ku;
    if (s.livrea == "sp3_33" || s.livrea == "sp3_35") return Livrea::sp3;
    if (s.livrea == "aviatik_138") return Livrea::aviatik;
    if (s.livrea == "ufag_161") return Livrea::ufag;
    if (s.livrea == "phonix_128") return Livrea::phonix;
    if (s.livrea == "phonix_222") return Livrea::phonix_due;
    if (s.livrea == "phonix_121") return Livrea::phonix_c;
    if (s.livrea == "spad_77") return Livrea::spad;
    if (s.livrea == "pomilio_23") return Livrea::pomilio;
    if (s.livrea == "sva_87") return Livrea::sva;
    if (s.livrea == "re8_34") return Livrea::re8;
    if (s.livrea == "bristol_139") return Livrea::bristol;
    if (s.livrea == "nieuport_77") return Livrea::nieuport;
    if (s.livrea == "nieuport_79") return Livrea::nieuport27;
    if (s.livrea == "spad_91") return Livrea::spad_91;
    if (s.livrea == "camel_28") return Livrea::camel;
    if (s.livrea == "saml_s2958") return Livrea::saml;
    if (s.livrea == "brandenburg_169") return Livrea::brandenburg;
    if (s.livrea == "brandenburg_169_notte") return Livrea::brandenburg_notte;
    if (s.livrea == "caproni_ca3") return Livrea::caproni;
    if (s.livrea == "caproni_ca3_notte") return Livrea::caproni_notte;
    return Livrea::hanriot;
}

// L'aquila della 113ª, ad ali aperte, con lo scudo di Savoia sul petto [F41]. x, y in −1…1: 1 nero, 2 rosso, 3 bianco
int aquila(double x, double y) {
    static constexpr const char* A[]{
        "..........###..........", ".#.......####........#.", ".##......##.#.......##.", ".###......###......###.", ".####....#####....####.", ".######.#######.######.", "..###################..",
        "..######RRRWRRR######..", "...#####RRRWRRR#####...", "...#####WWWWWWW#####...", "....####RRRWRRR####....", ".....###RRRWRRR###.....", "......##.RRWRR.##......", ".......##.RWR.##.......", "........##.R.##........", ".......#.#####.#.......", "......##.#.#.#.##......", ".........##.##........."};
    const int i = static_cast<int>((x + 1) * 11.5), j = static_cast<int>((1 - y) * 9);
    if (i < 0 || j < 0 || i > 22 || j > 17) return 0;
    const char c = A[j][i];
    return c == '#' ? 1 : c == 'R' ? 2 : c == 'W' ? 3 : 0;
}

// Una stella a cinque punte: x, y in raggi
bool stella(double x, double y) {
    const double r = std::hypot(x, y), g = std::abs(std::remainder(std::atan2(x, y), 2 * PI / 5));
    static const double nx = 0.40 * std::sin(PI / 5), ny = 0.40 * std::cos(PI / 5) - 1;        // dalla punta alla rientranza
    return nx * (r * std::cos(g) - 1) - ny * r * std::sin(g) < 0;
}

// Il Caproni: tela verniciata in chiaro, compensato lucido, montanti di legno fasciati [foto dell'esemplare di Dayton]. Falso: vale la tinta di tutti
bool tinta_caproni(const Pezza& q, const Scheda& s, bool notte, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto scura = [&] { if (notte) t.r = trama(P.x * 0.7, P.y * 0.7 + P.z, 211, 3) > 0.5 ? OLIVA : TERRA, t.alb = t.alb * 0.8 - 0.30, t.lucido *= 0.4, t.passa *= 0.3; };     // la vernice scura dei reparti che volavano di notte [F A1]; la tinta esatta è [S]
    auto rosetta = [&](double r) { t.r = r > 0.70 ? VERDE : r > 0.35 ? BIANCO : ROSSO, t.alb = t.alb * 0.6 + 0.02; };
    auto tela = [&](double y, double passo, bool sotto) {
        const double e = std::remainder(y, passo);
        if (q.mpp > 0.055) return;
        t.alb += (sotto ? 0.030 : 0.045) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.08;
    };
    auto compensato = [&](double u, double v, double scuro_) {
        t.r = COMPENSATO, t.lucido = 0.42, t.alb = scuro_ + 0.13 * (trama(u * 1.5, v * 22, 41, 3) - 0.5);
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            t.r = TELA, t.alb = (sotto ? 0.0 : -0.04) + 0.07 * (trama(P.x * 0.8, P.y * 0.6, 19, 3) - 0.5);
            if (sotto) t.passa = 0.34;
            scura();
            if (sotto && !alta && y > a.medio_y) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = notte ? -0.16 : 0.04;     // [S: come sugli altri]
            tela(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.014, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (const double r = std::hypot(P.x - (a.x_attacco - 0.49 * a.corda), y - 5.55) / 0.96; alta && !sotto && r < 1) rosetta(r);        // sul trittico sta a metà della semiala
            if (!sotto && !alta && std::abs(y - s.travi.y) < 0.55 && c > 0.10) t.alb -= 0.16 * trama(P.x * 2, P.y * 7, 5, 2);       // l'olio dei motori, attorno alle travi
            return true;
        }
        case Mat::fusoliera: {
            const bool fianco = std::abs(q.N.y) > 0.55, sinistro = q.N.y > 0;
            const double u = sinistro ? -P.x : P.x;
            if (std::abs(P.y) > 1.2) {                    // le travi: compensato attorno al motore, tela verniciata dietro
                const double g = std::remainder(P.x + 0.80, 0.92);
                if (P.x > -0.80) compensato(P.x, P.z + P.y, -0.20), t.alb -= 0.20 * liscio(0.45, 0.8, trama(P.x * 1.6, P.z * 7, 77, 3));
                else {
                    t.r = OCRA, t.lucido = 0.16, t.alb = 0.16 + 0.07 * (trama(P.x * 1.1, P.z * 3, 13, 3) - 0.5);
                    if (std::abs(g) < std::max(0.010, 0.5 * q.mpp)) t.alb -= 0.13;
                    else if (std::abs(std::abs(g) - 0.030) < 0.008 && q.mpp < 0.012) t.alb -= 0.06;
                    if (fianco && q.mpp < 0.03) if (const double k = std::remainder(g, 0.92); std::abs(std::abs(P.z - 0.02 - 0.0) - std::abs(k) * 0.42) < 0.006) t.alb -= 0.05;       // le crociere di filo premono sulla tela
                }
                scura();
                if (fianco && stella((P.x + 1.75) / 0.23, (P.z + 0.03) / 0.23)) t.r = CIELO, t.alb = -0.16, t.lucido = 0.2;                        // le stelle azzurre della 7a squadriglia [F A1]
                return true;
            }
            if (P.z > (P.x < -0.9 ? 0.08 : 0.30)) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.09) return t.r = CUOIO, t.alb = 0.04, true;
            }
            compensato(P.x, P.z + P.y, P.x < s.fusoliera.x_posteriore ? -0.16 : 0.12);
            const double g = std::remainder(P.x - s.fusoliera.x_posteriore, 1.04);
            if (std::abs(g) < std::max(0.007, 0.5 * q.mpp)) t.alb -= 0.18;
            else if (std::abs(std::abs(g) - 0.030) < 0.009 && std::remainder(P.z + P.y, 0.06) > 0 && q.mpp < 0.012) t.alb -= 0.10;
            if (P.x < -0.6) t.alb -= 0.22 * liscio(0.40, 0.8, trama(P.x * 1.6, P.z * 7, 77, 3));
            scura();
            if (fianco && P.x > 1.0 && scritta(notte ? "Ca4218" : "Ca4177", (u - (sinistro ? -2.62 : 1.16)) / 0.24, (P.z + 0.10) / 0.24)) t.r = notte ? BIANCO : NERO, t.alb = notte ? -0.10 : 0.06, t.lucido = 0.2;       // 4218: 7a squadriglia, finitura scura [F A1]. 4177 è [S]
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            t.r = METALLO, t.lucido = 0.50, t.alb = -0.02 + 0.08 * (trama(P.x * 8, P.z * 8 + P.y * 5, 63, 2) - 0.5);
            if (k == Tipo::serbatoio) {                   // lamiera piombata: grigia, opaca, con le saldature
                t.r = GRIGIOAZZURRO, t.lucido = 0.28, t.alb = 0.12 + 0.14 * (trama(P.x * 5, P.z * 4 + P.y * 4, 65, 3) - 0.5);
                if (P.x > q.p->cg.x + q.p->semi.x - 0.004 && q.mpp < 0.02) t.r = METALLO, t.alb = 0.05 + 0.07 * std::sin(P.y * 120) * std::sin(P.z * 120);     // la testa, lavorata a cerchietti
                if (std::abs(P.z - q.p->cg.z) < std::max(0.005, fine)) t.alb -= 0.16;
            } else if (k == Tipo::sedile || (k == Tipo::fusoliera && std::abs(P.x - s.fusoliera.x_abitacolo - 0.02) < 0.012 && P.z < 0.45)) t.alb = 0.04 + (q.mpp < 0.02 ? 0.08 * std::sin(P.y * 120) * std::sin(P.z * 120) : 0.0);
            else if (k == Tipo::cofano) t.alb -= 0.04 + 0.26 * liscio(0.42, 0.75, trama(P.x * 2.2, P.z * 7 + P.y, 78, 3));
            else if (k == Tipo::fusoliera) t.r = NERO, t.alb = 0.12, t.lucido = 0.4;      // i puntoni d'acciaio
            return true;
        }
        case Mat::cilindro:
            t.r = GRIGIOAZZURRO, t.lucido = 0.45, t.alb = -0.02 + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5) - (q.mpp < 0.02 && std::abs(std::remainder(P.z, 0.11)) < 0.006 ? 0.16 : 0.0);
            return true;
        case Mat::radiatore:
            if (q.p->tipo == Tipo::radiatore) {
                if (std::abs(q.N.x) > 0.7 && std::abs(P.x - q.p->cg.x) < q.p->semi.x) return t.r = METALLO, t.alb = -0.30 + (q.mpp < 0.02 ? (std::remainder(P.z, 0.034) > 0 ? 0.10 : -0.04) + (std::remainder(P.y, 0.028) > 0 ? 0.05 : -0.05) : 0.0), true;
                return t.r = OCRA, t.lucido = 0.6, t.alb = 0.06, true;                      // il tubo d'ottone che scavalca il motore
            }
            if (P.z - q.p->cg.z > 0.60) return t.r = OCRA, t.lucido = 0.6, t.alb = -0.06, true;   // bilancieri e asse a camme
            t.r = trama(P.x * 5, P.z * 7 + P.y * 5, 125, 2) > 0.5 ? TERRA : CUOIO, t.alb = -0.02 + 0.16 * (trama(P.x * 11, P.z * 11, 126, 3) - 0.5);
            return true;
        case Mat::metallo:
            if (q.p->tipo == Tipo::gamba) return t.r = NERO, t.alb = 0.10, t.lucido = 0.5, true;      // gambe profilate, nere
            if (q.p->tipo == Tipo::montante || q.p->tipo == Tipo::cabana) return t.r = NERO, t.alb = 0.10, t.lucido = 0.4, true;
            return false;
        case Mat::legno: {
            if (const double xv = s.fusoliera.x_abitacolo - 0.12; q.p->tipo == Tipo::fusoliera && std::abs(P.x - xv) < 0.13 && P.z > 0.08 && P.z < 0.50 && std::abs(P.y) < 0.45) {      // la corona dei volantini, fasciata di spago
                const double g = std::atan2(P.z - 0.28, std::abs(P.y) - s.fusoliera.y_pilota);
                return t.r = OCRA, t.lucido = 0.12, t.alb = -0.06 + (q.mpp < 0.006 ? (std::fmod(g * 26 + 200, 1.0) < 0.4 ? -0.16 : 0.05) : 0.0), true;
            }
            if (q.p->tipo != Tipo::montante && q.p->tipo != Tipo::cabana && q.p->tipo != Tipo::gamba && q.p->tipo != Tipo::pattino) return false;
            t.r = OCRA, t.lucido = 0.45, t.alb = 0.02 + 0.13 * (trama(P.y * 30 + P.x * 20, P.z * 5, 3, 2) - 0.5);        // abete verniciato, con le fasciature di tela nera
            if (std::abs(std::remainder(P.z + 0.1, 0.42)) < std::max(0.014, 0.5 * q.mpp)) t.r = NERO, t.alb = 0.10, t.lucido = 0.2;
            if (notte) t.alb -= 0.25;
            return true;
        }
        case Mat::disco: t.r = METALLO, t.alb = 0.10, t.lucido = 0.5; return true;        // i raggi, scoperti
        case Mat::coda: {
            const bool sopra = q.N.z > 0;
            t.r = TELA, t.alb = (sopra ? -0.04 : 0.0) + 0.06 * (trama(P.x, P.y * 0.8, 20, 3) - 0.5), t.passa = sopra ? 0.0 : 0.34;
            scura(), tela(P.y, 0.27, !sopra);
            return true;
        }
        case Mat::timone: {
            const double u = (s.coda.x_deriva + 0.14 * s.coda.corda_timone - P.x) / s.coda.corda_timone;
            t.r = u < 0.36 ? VERDE : u < 0.68 ? BIANCO : ROSSO, t.alb = 0.02;                   // il verde davanti, il rosso in coda [foto dell'esemplare di Dayton]
            if (notte) t.alb -= 0.12;
            if (std::abs(std::remainder(P.z, 0.25)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}

// I due biposto. Falso: per quel materiale vale la tinta di tutti
bool tinta_biposto(const Pezza& q, const Scheda& s, bool it, bool notte, Tinta& t) {
    const V3& P = q.P;
    const auto& f = s.fusoliera;
    const double fine = 0.4 * q.mpp;
    auto centine = [&](double y, bool sotto) {
        const double e = std::remainder(y, 0.32);
        if (q.mpp > 0.055) return;
        t.alb += (sotto ? 0.035 : 0.05) * std::sin(2 * PI * e / 0.32) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.10 : 0.09;
    };
    auto rosetta = [&](double r) { t.r = r > 0.68 ? VERDE : r > 0.36 ? BIANCO : ROSSO, t.alb = t.alb * 0.6 + 0.02; };   // verde fuori, rosso al centro [F41]
    auto verde = [&](double a, double b) { t.r = OLIVA, t.alb = -0.02 + 0.10 * (trama(a * 2.2, b * 2.2, 15, 3) - 0.5); };
    // la vernice scura di chi volava di notte: data a pennello sopra tutto, più magra dove la mano correva. Che fosse scura lo dicono le fonti, la tinta è [S]
    auto scura = [&](double a, double b, double lucido) {
        const double v = trama(a * 0.7, b * 0.7, 311, 3), w = trama(a * 1.0, b * 8.0, 312, 2);
        t.r = OLIVA, t.alb = t.alb * 0.8 - 0.17 + 0.13 * (v - 0.5) + 0.10 * (w - 0.5), t.lucido = lucido, t.passa *= 0.25;
    };
    auto croce_nera = [&](double x, double y) {        // senza il bianco attorno: resta un filo, dove il pennello ci ha girato attorno
        if (patente(x / 1.05, y / 1.05)) t.r = TELA, t.alb = -0.42, t.lucido = 0;
        if (patente(x, y)) t.r = NERO, t.alb = 0.02;
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            t.r = TELA, t.alb = (sotto ? 0.0 : -0.05) + 0.07 * (trama(P.x * 0.9, P.y * 0.7, 19, 3) - 0.5);
            if (sotto) t.passa = 0.30;
            if (it && sotto && !alta && y > a.interno_y) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.05;   // [S: come sull'Hanriot]
            centine(P.y, sotto);
            for (double g : a.longheroni)
                if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            const double dx = P.x - (a.x_attacco - 0.50 * a.corda), dy = y - (a.semiapertura - 1.15);
            if (it) {
                if (const double r = std::hypot(dx, dy) / 0.62; alta && !sotto && r < 1) rosetta(r);        // [S]
            } else if (alta != sotto) {
                const double l = alta ? 0.68 : 0.56;
                if (notte) scura(P.x, P.y, 0.06), croce_nera(dx / l, dy / l);
                else if (patente(dx / (l * 1.10), dy / (l * 1.10))) t.r = BIANCO;
                if (!notte && patente(dx / l, dy / l)) t.r = NERO, t.alb = t.alb * 0.6 + 0.12;
            } else if (notte) scura(P.x, P.y, 0.06);
            if (!sotto && y < 0.7 && c > 0.15) t.alb -= 0.12 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.17) return t.r = CUOIO, t.alb = 0.05, true;                                        // l'orlo imbottito
            }
            const bool fianco = std::abs(q.N.y) > 0.55, sinistro = P.y > 0;
            const double u = sinistro ? -P.x : P.x;                                                          // le scritte si leggono da tutti e due i lati
            if (it) {
                const double orlo = 0.26 + 0.05 * std::sin(P.x * 2.1) + 0.05 * (trama(P.x * 3, 1.5, 8, 2) - 0.5) + 0.6 * liscio(-0.10, 0.45, P.x) * -1.6;
                if (P.z > orlo) verde(P.x, P.z + P.y);
                else {
                    t.r = TELA, t.alb = -0.02 + 0.08 * (trama(P.x * 1.3, P.z * 2.6, 13, 3) - 0.5);
                    if (P.z < -0.30) t.alb -= 0.06;
                    if (q.mpp < 0.04 && std::abs(std::remainder(P.x + 0.1, 0.56)) < std::max(0.009, fine)) t.alb -= 0.09;   // i montanti del traliccio sotto la tela
                }
                if (fianco) {
                    if (const double r = std::hypot(P.x + 2.86, P.z - 0.04) / 0.31; r < 1) rosetta(r);
                    if (scritta("S.2958", (u - (sinistro ? 3.28 : -4.30)) / 0.20, (P.z + 0.02) / 0.20)) t.r = NERO, t.alb = 0.10;
                    if (const int k = aquila((sinistro ? 1 : -1) * (P.x + 1.23) / 0.34, (P.z + 0.10) / 0.30); k) t.r = k == 1 ? NERO : k == 2 ? ROSSO : BIANCO, t.alb = 0.06;
                }
            } else {                   // compensato verniciato scuro, a pannelli
                const double v = trama(P.x * 1.4, P.z * 9 + P.y * 9, 43, 3);
                t.r = v > 0.46 ? CUOIO : COMPENSATO, t.lucido = 0.30, t.alb = (t.r.base == CUOIO.base ? 0.04 : -0.38) + 0.16 * (v - 0.5);
                const double g = std::remainder(P.x + 0.22, 1.02);
                if (std::abs(g) < std::max(0.007, 0.5 * q.mpp)) t.alb -= 0.15;
                else if (std::abs(std::abs(g) - 0.035) < 0.010 && std::remainder(P.z + P.y, 0.06) > 0 && q.mpp < 0.014) t.alb -= 0.09;
                if (std::abs(P.z - 0.02) < std::max(0.006, fine) && P.x > -4.4) t.alb -= 0.10;
                if (notte) {
                    t.r = CUOIO, scura(P.x, 3 * P.z + P.y, 0.14);
                    if (fianco && scritta("169.119", (u - (sinistro ? 2.92 : -4.14)) / 0.21, (P.z - 0.0) / 0.21)) t.r = TELA, t.alb = -0.30, t.lucido = 0.1;
                } else if (const double b = (P.x + 2.62) / 0.42; std::abs(b) < 0.5) t.r = std::abs(b) < 0.167 ? BIANCO : ROSSO, t.lucido = 0.2, t.alb = 0.02;   // la fascia del reparto [S]
                if (!notte && fianco && scritta("169.72", (u - (sinistro ? 2.98 : -4.02)) / 0.21, (P.z - 0.0) / 0.21)) t.r = BIANCO, t.alb = 0.04, t.lucido = 0.2;
            }
            if (P.x > -0.6) t.alb -= 0.16 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 71, 3));                // olio che scorre all'indietro
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore || k == Tipo::serbatoio) {
                t.r = it && k == Tipo::radiatore ? OCRA : METALLO, t.alb = it && k == Tipo::radiatore ? -0.12 : -0.04, t.lucido = 0.5;   // ottone brunito, latta
                t.alb += 0.10 * (trama(P.x * 8, P.z * 8 + P.y * 5, 63, 2) - 0.5);
                return true;
            }
            if (it) verde(P.x, P.z + P.y), t.lucido = 0.22;
            else t.r = METALLO, t.lucido = 0.35, t.alb = -0.14 + 0.18 * (trama(P.x * 9 + 3, P.z * 9 + P.y * 9, 141, 2) - 0.5);
            if (notte) t.alb -= 0.24, t.lucido = 0.18;
            if (std::abs(std::remainder(P.x - 0.10, 0.52)) < std::max(0.006, 0.5 * q.mpp)) t.alb -= 0.20;
            if (P.x > 0.85 && P.x < 1.95 && P.z > -0.26 && P.z < 0.02 && std::remainder(P.x, 0.075) > 0.010 && std::abs(q.N.y) > 0.5) t.alb -= 0.20;   // feritoie
            t.alb -= 0.20 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 77, 3));
            return true;
        }
        case Mat::cilindro: {
            t.r = METALLO, t.lucido = 0.5, t.alb = -0.05 - (std::abs(P.z - 0.46) < std::max(0.006, fine) ? 0.18 : 0.0) + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5);
            return true;
        }
        case Mat::radiatore:
            if (q.p->tipo == Tipo::radiatore) return false;
            t.r = trama(P.x * 5, P.z * 7 + P.y * 5, 125, 2) > 0.55 ? TERRA : CUOIO, t.alb = (t.r.base == TERRA.base ? -0.02 : 0.04) - (it ? 0.0 : 0.08) + 0.18 * (trama(P.x * 11, P.z * 11, 126, 3) - 0.5);   // lo scarico arrugginito [F41]
            if (s.tagliafiamma && P.z > 1.41 && P.z < 1.64 && q.mpp < 0.02) {      // i fori del tagliafiamma, a file sfalsate
                const double fila = (P.z - 1.41) / 0.030, a = std::atan2(q.N.y, q.N.x) / (2 * PI) * 16 + 0.5 * (static_cast<int>(std::floor(fila)) % 2);
                if (std::hypot((fila - std::floor(fila) - 0.5) * 1.0, (a - std::floor(a) - 0.5) * 1.35) < 0.30) t.r = NERO, t.alb = -0.2, t.lucido = 0;
            }
            return true;
        case Mat::metallo:
            if (q.p->tipo == Tipo::cabana || q.p->tipo == Tipo::gamba) return t.r = METALLO, t.alb = it ? 0.0 : -0.20, t.lucido = 0.3, true;
            return false;
        case Mat::legno:
            if (q.p->tipo == Tipo::montante) return t.r = METALLO, t.lucido = notte ? 0.1 : 0.25, t.alb = (it ? -0.02 : notte ? -0.40 : -0.18) + 0.05 * (trama(P.x * 30, P.z * 6, 3, 2) - 0.5), true;   // montanti grigi [F41]; quelli del Brandenburg [S]
            return false;
        case Mat::disco: {
            t.r = TELA, t.alb = it ? 0.04 : -0.10;
            if (notte) scura(P.x, P.z, 0.05);
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            else if (q.mpp < 0.02 && std::abs(std::remainder(std::atan2(P.z - s.carrello.z_asse, P.x - s.carrello.x), PI / 8)) * r < std::max(0.004, fine)) t.alb -= 0.06;   // i raggi sotto la tela
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            if (vert && it) return verde(P.x, P.z), true;
            if (vert) {
                t.r = BIANCO, t.alb = -0.04;
                if (notte) t.alb = 0, scura(P.x, P.z, 0.06);
                return true;
            }
            t.r = TELA, t.alb = sopra ? -0.05 : 0.0, t.passa = sopra ? 0.0 : 0.30;
            centine(P.y, !sopra);
            if (notte) scura(P.x, P.y, 0.06);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / s.coda.corda_timone;
            if (it) t.r = u < 0.32 ? VERDE : u < 0.65 ? BIANCO : ROSSO, t.alb = 0.04;
            else {
                t.r = BIANCO;
                if (notte) scura(P.x, P.z, 0.06), croce_nera((u - 0.40) / 0.42, (P.z - 0.12 - s.coda.altezza * 0.52) / (0.42 * s.coda.corda_timone));
                else if (patente((u - 0.40) / 0.42, (P.z - 0.12 - s.coda.altezza * 0.52) / (0.42 * s.coda.corda_timone))) t.r = NERO, t.alb = 0.12;
            }
            if (std::abs(std::remainder(P.z, 0.22)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
    (void)f;
}

// L'Aviatik della Flik 74/J: giallo bruno sabbia chiaro sotto e in coda, striature brune irregolari su fusoliera e ala alta [A15, da un esemplare catturato].
// Fascia e ruote bianche del reparto, e sulla fascia il nome che c'era davvero sul 138.55. Falso: vale la tinta di tutti
bool tinta_aviatik(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const auto& f = s.fusoliera;
    const double fine = 0.4 * q.mpp;
    auto sabbia = [&](double a, double b) { t.r = OCRA, t.alb = 0.20 + 0.07 * (trama(a * 1.1, b * 0.8, 21, 3) - 0.5), t.lucido = 0.12; };
    auto striata = [&](double a, double b) {       // date col pennello largo, di traverso: lunghe, sfrangiate, mai uguali
        sabbia(a, b);
        const double onda = a + 0.16 * std::sin(b * 2.3 + 1.7 * trama(b * 0.6, 3.1, 22, 2)), v = trama(onda * 8.0, b * 0.85, 23, 3), pelo = trama(onda * 42, b * 5, 24, 2) - 0.5;
        if (v + 0.10 * pelo > 0.525) t.r = CUOIO, t.alb = 0.03 + 0.12 * pelo + 0.05 * (trama(a * 2, b * 2, 25, 2) - 0.5);
    };
    auto centine = [&](double y, bool sotto) {
        const double e = std::remainder(y, 0.32);
        if (q.mpp > 0.055) return;
        t.alb += (sotto ? 0.035 : 0.05) * std::sin(2 * PI * e / 0.32) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.10 : 0.09;
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (alta && !sotto) striata(P.x, P.y);
            else sabbia(P.x, P.y);
            if (sotto) t.passa = 0.26;
            centine(P.y, sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            const double dx = P.x - (a.x_attacco - 0.48 * a.corda), dy = y - (a.semiapertura - 0.88);
            if (alta != sotto) {
                const double l = 0.54;
                if (patente(dx / (l * 1.11), dy / (l * 1.11))) t.r = BIANCO, t.alb *= 0.5;
                if (patente(dx / l, dy / l)) t.r = NERO, t.alb = t.alb * 0.6 + 0.12;
            }
            if (alta && P.y < -0.10 && P.y > -1.10 && c > 0.25) t.alb -= (sotto ? 0.34 : 0.12) * liscio(1.10, 0.45, std::abs(P.y)) * trama(P.x * 1.6, P.y * 7, 26, 2) * liscio(0.25, 0.6, c);      // il fumo dello scarico, a destra
            if (!alta && y < 0.7 && c > 0.15) t.alb -= 0.10 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.17) return t.r = CUOIO, t.alb = 0.02, true;
            }
            const bool fianco = std::abs(q.N.y) > 0.50, sinistro = P.y > 0;
            const double u = sinistro ? -P.x : P.x;
            striata(P.x * 1.25 + 7, 0.85 * std::atan2(P.y, P.z + 0.35)), t.lucido = 0.24;
            const double g = std::remainder(P.x - 0.30, 0.86);                                            // i giunti dei pannelli e i chiodini
            if (std::abs(g) < std::max(0.006, 0.5 * q.mpp)) t.alb -= 0.15;
            else if (std::abs(std::abs(g) - 0.032) < 0.010 && std::remainder(P.z + P.y, 0.06) > 0 && q.mpp < 0.014) t.alb -= 0.09;
            for (int l : {0, 1}) if (const double e = std::hypot(P.x - 0.02 + 0.17 * l, P.z - 0.545) / 0.050; fianco && e < 1) return t.r = e > 0.78 ? METALLO : NUBE, t.lucido = e > 0.78 ? 0.4 : 0.8, t.alb = e > 0.78 ? -0.05 : -0.22 + 0.25 * (P.z - 0.545) / 0.05, true;      // le finestrelle tonde che danno luce agli strumenti [A15]
            if (!q.altrui && P.x > -2.36 && P.x < -1.74) {                                                             // la fascia bianca della 74/J
                t.r = BIANCO, t.alb = 0.02 + 0.04 * (trama(P.x * 6, P.z * 6, 27, 2) - 0.5), t.lucido = 0.2;
                if (fianco && scritta("MIZZI", (u - (sinistro ? 1.77 : -2.33)) / 0.135, (P.z + 0.02) / 0.135)) t.r = NERO, t.alb = 0.10;
            }
            if (!q.altrui && fianco && scritta("138.55", (u - (sinistro ? 2.50 : -3.36)) / 0.17, (P.z - 0.0) / 0.17)) t.r = NERO, t.alb = 0.10;
            if (P.x > -0.6) t.alb -= 0.18 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 71, 3));
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore) return t.r = OCRA, t.alb = -0.02 + 0.10 * (trama(P.x * 9, P.z * 8 + P.y * 6, 28, 2) - 0.5), t.lucido = 0.6, true;          // ottone
            t.r = METALLO, t.lucido = 0.32, t.alb = -0.06 + 0.16 * (trama(P.x * 9 + 3, P.z * 9 + P.y * 9, 141, 2) - 0.5);
            if (std::abs(P.x - 1.46) < std::max(0.006, 0.5 * q.mpp) || std::abs(P.z - 0.16) < std::max(0.005, fine)) t.alb -= 0.20;
            if (P.x > 1.12 && P.x < 1.90 && P.z > -0.28 && P.z < 0.06 && std::remainder(P.x, 0.070) > 0.010 && std::abs(q.N.y) > 0.5) t.alb -= 0.22;     // feritoie: scaldava sempre
            t.alb -= 0.22 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 77, 3));
            return true;
        }
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.5, t.alb = -0.05 - (std::abs(P.z - 0.46) < std::max(0.006, fine) ? 0.18 : 0.0) + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5), true;
        case Mat::radiatore:
            if (q.p->tipo == Tipo::radiatore) {
                t.r = METALLO, t.alb = -0.26 + (q.mpp < 0.02 ? (std::remainder(P.y, 0.030) > 0 ? 0.05 : -0.05) + (std::remainder(P.z, 0.030) > 0 ? 0.05 : -0.05) : 0.0);
                return q.mpp > 0.0045;       // da vicino: i tubetti, come per tutti
            }
            t.r = trama(P.x * 5, P.z * 7 + P.y * 5, 125, 2) > 0.55 ? TERRA : CUOIO, t.alb = (t.r.base == TERRA.base ? -0.02 : 0.02) + 0.18 * (trama(P.x * 11, P.z * 11, 126, 3) - 0.5);
            return true;
        case Mat::legno:
            if (q.p->tipo != Tipo::montante) return false;
            t.r = OCRA, t.lucido = 0.3, t.alb = 0.06 + 0.12 * (trama(P.x * 30 + P.y * 8, P.z * 4, 3, 2) - 0.5);          // abete verniciato
            return true;
        case Mat::disco: {
            t.r = BIANCO, t.alb = -0.04 + 0.06 * (trama(P.x * 9, P.z * 9, 29, 2) - 0.5);                               // ruote bianche, della 74/J
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            t.alb -= 0.16 * liscio(0.20, 0.36, r) * trama(P.x * 7, P.z * 7, 30, 2);                                    // il fango
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            sabbia(P.x, vert ? P.z : P.y);
            if (vert) t.r = BIANCO, t.alb = -0.02;
            else { if (!sopra) t.passa = 0.26; centine(P.y, !sopra); }
            return true;
        }
        default: return false;
    }
    (void)f;
}

// L'UFAG. Tutte e due le mimetiche nascono dallo stesso reticolo di esagoni, dipinto a mano: sulla 161.37 ogni casella ha il suo colore, sulla 161.106 le caselle
// fanno grandi fasce verdi e bruno-rosse coi bordi a gradini [foto e profili: dossier 18]. Falso: vale la tinta di tutti
struct Casella { int a = 0, b = 0; double x = 0, y = 0, orlo = 0; };
Casella esagono(double x, double y, double lato) {
    const double w = std::sqrt(3.0) * lato, h = 3 * lato;
    const double i0 = std::round(x / w), j0 = std::round(y / h), i1 = std::floor(x / w) + 0.5, j1 = std::floor(y / h) + 0.5;
    const bool primo = std::hypot(x - i0 * w, y - j0 * h) < std::hypot(x - i1 * w, y - j1 * h);
    Casella c;
    c.x = (primo ? i0 : i1) * w, c.y = (primo ? j0 : j1) * h;
    c.a = static_cast<int>(std::lround(2 * (primo ? i0 : i1))), c.b = static_cast<int>(std::lround(2 * (primo ? j0 : j1)));
    const double u = std::abs(x - c.x), v = std::abs(y - c.y);
    c.orlo = w / 2 - std::max(u, 0.5 * u + 0.8660254 * v);
    return c;
}
bool tinta_ufag(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const auto& f = s.fusoliera;
    const double fine = 0.4 * q.mpp;
    const bool prima = s.senza_deriva;           // la 161.37, col timone compensato
    auto mimetica = [&](double a, double b) {
        a += 0.012 * (trama(a * 9, b * 9, 401, 2) - 0.5), b += 0.012 * (trama(a * 9 + 40, b * 9, 402, 2) - 0.5);      // la mano non tira righe col righello
        const Casella c = esagono(a, b, 0.20);
        const double pelo = 0.10 * (trama(a * 14, b * 5, 403, 2) - 0.5) + 0.06 * (trama(a * 1.3, b * 1.3, 404, 3) - 0.5);
        if (prima) {
            const double k = grana(c.a, c.b, 405);
            t.r = k < 0.20 ? BIANCO : k < 0.42 ? OCRA : k < 0.62 ? CUOIO : k < 0.82 ? OLIVA : GRIGIOAZZURRO;
            t.alb = (k < 0.20 ? -0.10 : k < 0.42 ? 0.06 : k < 0.62 ? 0.02 : k < 0.82 ? -0.12 : -0.22) + pelo;
        } else {
            const double k = std::sin(1.75 * c.x + 1.20 * c.y + 2.2 * trama(c.x * 0.45, c.y * 0.45, 406, 2)) + 0.5 * (trama(c.x * 0.8, c.y * 0.8, 407, 2) - 0.5);
            t.r = k > 0 ? OLIVA : CUOIO, t.alb = (k > 0 ? -0.16 : -0.10) + pelo;
        }
        t.lucido = 0.10;
    };
    auto centine = [&](double y, bool sotto) {
        const double e = std::remainder(y, 0.32);
        if (q.mpp > 0.055) return;
        t.alb += (sotto ? 0.035 : 0.05) * std::sin(2 * PI * e / 0.32) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.10 : 0.08;
    };
    auto croce = [&](double x, double y) {       // prima la patente sul bianco, poi quella diritta, sottile, orlata
        const double u = std::max(std::abs(x), std::abs(y)), w = std::min(std::abs(x), std::abs(y));
        if (prima) {
            if (patente(x / 1.10, y / 1.10)) t.r = BIANCO, t.alb = 0;
            if (patente(x, y)) t.r = NERO, t.alb = 0.12;
        } else if (u < 1.08 && w < 0.24) t.r = u < 1 && w < 0.155 ? NERO : BIANCO, t.alb = t.r.base == NERO.base ? 0.12 : 0.0;
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) t.r = TELA, t.alb = 0.07 * (trama(P.x * 0.9, P.y * 0.7, 19, 3) - 0.5), t.passa = 0.30;
            else mimetica(P.x + (alta ? 0.0 : 3.1), P.y);
            centine(P.y, sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (alta != sotto) croce((P.x - (a.x_attacco - 0.47 * a.corda)) / 0.58, (y - (a.semiapertura - 0.98)) / 0.58);
            if (P.y > 0.15 && P.y < 1.0 && c > 0.10) t.alb -= 0.22 * liscio(1.0, 0.45, P.y) * trama(P.x * 1.6, P.y * 7, 26, 2);      // il fumo dei sei tronchetti, a sinistra
            else if (!sotto && y < 0.7 && c > 0.15) t.alb -= 0.08 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.15) return t.r = CUOIO, t.alb = 0.02, true;
            }
            const bool fianco = std::abs(q.N.y) > 0.55, sinistro = P.y > 0;
            const double u = sinistro ? -P.x : P.x;
            if (fianco) for (double xc : {0.27, 0.0, -0.27}) {        // le tre asole sotto il cerchio: ci si infilano le mani per girarlo [M]
                const double a = std::max(0.0, std::abs(P.x - f.x_osservatore - xc) - 0.065), e = std::hypot(a, P.z - 0.560) / 0.032;
                if (e < 1) return t.r = NERO, t.alb = -0.02, t.lucido = 0, true;
                if (e < 1.35) return t.r = CUOIO, t.alb = -0.12, true;
            }
            const double giro = P.z + 0.40 - std::abs(P.y);
            mimetica(P.x + 1.7, sinistro ? giro : giro + 7.3);
            t.lucido = 0.22;
            const double g = std::remainder(P.x + 0.10, 0.94);          // compensato a pannelli, sotto la vernice
            if (std::abs(g) < std::max(0.006, 0.5 * q.mpp)) t.alb -= 0.13;
            else if (std::abs(std::abs(g) - 0.032) < 0.010 && std::remainder(P.z + P.y, 0.06) > 0 && q.mpp < 0.014) t.alb -= 0.08;
            if (fianco) {
                const double h = 0.215, zn = P.z - 0.31;
                const char* n = prima ? "161.37" : "161.106";
                const double lungo = prima ? 5.9 / 7 * 6 : 5.9, u0 = sinistro ? 1.98 : -1.98 - lungo * h;
                if (scritta(n, (u - u0) / h, zn / h)) t.r = NERO, t.alb = 0.04, t.lucido = 0.3;
                else if (zn > -0.05 && zn < h + 0.05 && u - u0 > -0.06 && u - u0 < lungo * h + 0.04 && !prima) t.alb += 0.10;       // il fondo un poco schiarito, o non si leggerebbe [S]
                if (const double w = std::hypot(P.x + 1.62, P.z - 0.02); !prima && w < 0.035 && q.mpp < 0.02) t.r = NERO, t.alb = 0.05;       // la staffa per salire
            }
            if (P.x > -0.6) t.alb -= 0.18 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 71, 3)) * (sinistro ? 1.5 : 1.0);
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore || k == Tipo::serbatoio) return t.r = k == Tipo::radiatore ? GRIGIOAZZURRO : METALLO, t.alb = -0.06 + 0.10 * (trama(P.x * 8, P.z * 8 + P.y * 5, 63, 2) - 0.5), t.lucido = 0.45, true;
            t.r = METALLO, t.lucido = 0.34, t.alb = -0.10 + 0.16 * (trama(P.x * 9 + 3, P.z * 9 + P.y * 9, 141, 2) - 0.5);      // il muso resta di lamiera nuda, grigia [F]
            for (double x : {1.78, 1.28, 0.86}) if (std::abs(P.x - x) < std::max(0.006, 0.5 * q.mpp)) t.alb -= 0.22;
            if (std::abs(P.z - 0.05) < std::max(0.005, fine) && std::abs(q.N.y) > 0.4) t.alb -= 0.20;
            if (q.mpp < 0.012 && std::abs(std::abs(P.z - 0.05) - 0.022) < 0.006 && std::abs(std::remainder(P.x, 0.09)) < 0.007) t.alb -= 0.18;
            if (P.x > 0.90 && P.x < 1.72 && P.z > -0.34 && P.z < -0.06 && std::remainder(P.x, 0.082) > 0.012 && std::abs(q.N.y) > 0.5) t.alb -= 0.22;       // feritoie
            if (P.y > 0.2 && std::abs(P.x - 1.17) < 0.085 && std::abs(P.z - 0.19) < 0.036) return t.r = NERO, t.alb = -0.05, t.lucido = 0, true;      // di qui escono i bossoli [M]
            t.alb -= 0.24 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 77, 3)) * (P.y > 0 ? 1.2 : 0.8);
            return true;
        }
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.5, t.alb = -0.03 - (std::abs(P.z - 0.44) < std::max(0.006, fine) || std::abs(P.z - 0.60) < std::max(0.005, fine) ? 0.18 : 0.0) + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5), true;
        case Mat::radiatore:
            if (q.p->tipo == Tipo::radiatore) return false;
            t.r = trama(P.x * 9, P.z * 9 + P.y * 9, 125, 2) > 0.52 ? METALLO : TERRA, t.alb = -0.20 + 0.18 * (trama(P.x * 11, P.z * 11, 126, 3) - 0.5) - 0.22 * liscio(0.40, 0.50, P.y);
            return true;
        case Mat::metallo:
            if (q.p->tipo == Tipo::montante || q.p->tipo == Tipo::cabana || q.p->tipo == Tipo::gamba || q.p->tipo == Tipo::stabilizzatore) return t.r = METALLO, t.alb = -0.20 + 0.05 * (trama(P.x * 20, P.z * 5, 3, 2) - 0.5), t.lucido = 0.35, true;       // tubi d'acciaio, verniciati di grigio
            return false;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            if (prima) t.r = TELA, t.alb = -0.06;
            else t.r = P.z > s.carrello.z_asse ? ROSSO : BIANCO, t.alb = t.r.base == ROSSO.base ? 0.0 : -0.04;       // rosso sopra e bianco sotto: così la 161.106 a Gajarine [F]
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            else if (q.mpp < 0.02 && std::abs(std::remainder(std::atan2(P.z - s.carrello.z_asse, P.x - s.carrello.x), PI / 8)) * r < std::max(0.004, fine)) t.alb -= 0.06;
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            if (vert) return mimetica(P.x + 1.7, P.z + 0.40 + (P.y > 0 ? 0.0 : 7.3)), t.lucido = 0.18, true;
            if (sopra) mimetica(P.x + 5.3, P.y);
            else t.r = TELA, t.passa = 0.30;
            centine(P.y, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / s.coda.corda_timone;
            if (prima) t.r = BIANCO, t.alb = -0.02;
            else mimetica(P.x + 1.7, P.z + 0.40 + (P.y > 0 ? 0.0 : 7.3));
            croce((u - 0.42) * s.coda.corda_timone / 0.25, (P.z - 0.90) / (prima ? 0.25 : 0.31));
            if (std::abs(std::remainder(P.z, 0.22)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}

// Il Phönix 128.12 della Flik 30/J: fusoliera e deriva brune, tamponate a macchie; bruni anche i dorsi delle ali e dei piani di coda, chiari i rovesci; una stella rossa a tre punte dentro
// una bianca a sei, sopra la matricola; ruote mezze bianche e mezze azzurre [fotografia dell'agosto 1918 e profili: dossier 20]. Falso: vale la tinta di tutti
bool tre_punte(double x, double y) {             // i lati rientrano: x, y in raggi, una punta in alto
    const double r = std::hypot(x, y), g = std::abs(std::remainder(std::atan2(x, y), 2 * PI / 3));
    const double nx = 0.36 * std::sin(PI / 3), ny = 0.36 * std::cos(PI / 3) - 1;
    return nx * (r * std::cos(g) - 1) - ny * r * std::sin(g) < 0;
}
// Il D.II della Flik 68/J: verde, la X bianca sul fianco, i dischi delle ruote metà verdi e metà bianchi. La X viene dalla fotografia del relitto, i toni di verde da un profilo che si dice ipotetico [dossier 31]
bool tinta_phonix(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    const bool due = s.phonix_due();
    auto bruna = [&](double a, double b) {
        if (due) {                               // verde a spugna: una mano scura, e sopra tamponi più chiari e qualche ombra bruna
            const double v = trama(a * 19, b * 19, 712, 3) + 0.10 * (trama(a * 50, b * 50, 718, 2) - 0.5), w = trama(a * 14 + 31, b * 14, 713, 3), da_vicino = 1 - 0.6 * liscio(0.02, 0.07, q.mpp);
            t.r = OLIVA, t.lucido = 0.16, t.alb = -0.23 + 0.10 * (trama(a * 1.1, b * 1.1, 711, 3) - 0.5) + 0.06 * (trama(a * 55, b * 55, 714, 2) - 0.5) * da_vicino;
            if (v > 0.612) t.r = VERDE, t.alb -= 0.10;
            else if (w > 0.575) t.alb += 0.045 * da_vicino;
            else if (w < 0.420) t.alb -= 0.040 * da_vicino;
            return;
        }       // una mano di bruno, e sopra i colpi di spugna: fitti e minuti, più scuri e più chiari; da lontano è un bruno solo
        const double v = trama(a * 15 + 0.7 * std::sin(b * 6), b * 15, 702, 3), w = trama(a * 13 + 31, b * 13 + 0.6 * std::sin(a * 7), 703, 3), pelo = trama(a * 60, b * 60, 704, 2) - 0.5, da_vicino = 1 - 0.65 * liscio(0.02, 0.07, q.mpp);
        t.r = TERRA, t.lucido = 0.16, t.alb = -0.13 + 0.10 * (trama(a * 1.2, b * 1.2, 701, 3) - 0.5) + 0.08 * pelo * da_vicino;
        if (v + 0.25 * pelo > 0.560) t.alb -= 0.13 * da_vicino;
        else if (w + 0.25 * pelo > 0.575) t.r = CUOIO, t.alb += 0.05 * da_vicino;
    };
    auto tela = [&](double a, double b, bool sotto) { t.r = TELA, t.lucido = 0.16, t.alb = (sotto ? -0.02 : 0.02) + 0.08 * (trama(a * 0.9, b * 0.7, 705, 3) - 0.5); if (sotto) t.passa = 0.30; };
    auto centine = [&](double y, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, 0.32);
        t.alb += (sotto ? 0.035 : 0.05) * std::sin(2 * PI * e / 0.32) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.10 : 0.07;
    };
    auto croce = [&](double x, double y) {
        if (due) {                               // bracci appena svasati, e un filo bianco tutto attorno [fotografia del relitto]
            x = std::abs(x), y = std::abs(y);
            auto dentro = [&](double orlo) { const double l = std::max(x, y), c = std::min(x, y); return l < 1 + orlo && c < 0.17 + 0.17 * l * l * l + orlo; };
            if (dentro(0.09)) t.r = BIANCO, t.alb *= 0.4;
            if (dentro(0.0)) t.r = NERO, t.alb = t.alb * 0.6 + 0.04;
            return;
        }
        if (patente(x / 1.12, y / 1.12)) t.r = BIANCO, t.alb *= 0.4;
        if (patente(x, y)) t.r = NERO, t.alb = t.alb * 0.6 + 0.10;
    };
    auto riga = [&](double d, double largo = 0.005) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.16; };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto || c < 0.018) tela(P.x, P.y, sotto);                 // la tinta chiara del rovescio gira sul bordo d'entrata [profilo]
            else bruna(P.x + (alta ? 11.0 : 23.0), P.y);
            centine(P.y, sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (alta != sotto) { const double l = alta ? 0.60 : 0.44; croce((P.x - (a.x_attacco - 0.47 * a.corda)) / l, (y - (a.semiapertura - 1.12)) / l); }
            if (P.y > 0.10 && P.y < 0.9 && c > 0.10) t.alb -= (alta ? sotto ? 0.20 : 0.06 : 0.24) * liscio(0.95, 0.35, P.y) * trama(P.x * 1.6, P.y * 7, 26, 2);      // il fumo dei tronchetti, a sinistra
            if (!alta && !sotto && y < 0.8 && c > 0.1) t.alb -= 0.10 * trama(P.x * 2, P.y * 9, 5, 2);                          // dove si sale
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30 && P.x < s.fusoliera.x_abitacolo && P.z < 0.66) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.16) return t.r = CUOIO, t.alb = 0.04, true;
            }
            const bool fianco = std::abs(q.N.y) > 0.55, sinistro = P.y > 0;
            const double u = sinistro ? -P.x : P.x, giro = P.z + 0.40 - std::abs(P.y);
            bruna(P.x + 1.3, sinistro ? giro : giro + 5.1), t.lucido = 0.24;
            if (due) {                           // zone di verde tagliate di sbieco: più chiaro in coda e sul dorso, quasi nero attorno al pilota
                const double sb = P.x - 0.42 * (P.z - 0.05) + 0.03 * (trama(P.x * 9, P.z * 9, 715, 2) - 0.5);
                t.alb += sb < -2.72 ? 0.07 : sb < -1.02 ? 0.02 : sb < 0.10 ? -0.07 : 0.03;
                if (P.z > 0.27 && sb < -1.02) t.alb += 0.05;
            }
            const double g = std::remainder(P.x + 0.32, 0.90);           // compensato a pannelli, col giunto sul corrente a mezza altezza [M]
            riga(g), riga(P.z - 0.225 - 0.045 * std::min(0.0, P.x + 0.4) / 3.8 * 3);
            if (q.mpp < 0.014 && std::abs(std::abs(g) - 0.032) < 0.010 && std::remainder(P.z + P.y, 0.06) > 0) t.alb -= 0.08;
            if (fianco) {
                for (const auto& [x, z, r] : {std::array{0.37, 0.14, 0.075}, std::array{0.28, -0.38, 0.070}, std::array{-1.98, -0.22, 0.070}}) {          // gli sportelli tondi [M]
                    const double e = std::hypot(P.x - x, P.z - z);
                    if (e < r) t.r = METALLO, t.lucido = 0.4, t.alb = -0.16 + 0.10 * (trama(P.x * 12, P.z * 12, 706, 2) - 0.5);
                    if (std::abs(e - r) < std::max(0.005, 0.5 * q.mpp)) t.alb -= 0.20;
                }
                if (sinistro && std::abs(P.x - 0.23) < 0.024 && std::abs(P.z + 0.10) < 0.11) return t.r = NERO, t.alb = 0.0, t.lucido = 0, true;       // la feritoia per il piede [M]
                const double X = P.x + 1.40, Z = P.z - 0.30;                // la stella rossa a tre punte, dentro una bianca a sei
                if (!due && !q.altrui && (tre_punte(X / 0.205, Z / 0.205) || tre_punte(X / 0.165, -Z / 0.165))) {
                    t.r = BIANCO, t.alb = -0.02 + 0.04 * (trama(P.x * 9, P.z * 9, 707, 2) - 0.5);
                    if (tre_punte(X / 0.158, Z / 0.158)) t.r = ROSSO, t.alb = 0.04;
                }
                const double h = 0.215, lungo = 5.0 * h, u0 = (sinistro ? 1.40 : -1.40) - 0.5 * lungo, zn = P.z + 0.17;
                if (!due) t.alb += 0.10 * liscio(0.10, 0.0, std::max(std::abs(zn - 0.5 * h) - 0.5 * h, std::abs(u - u0 - 0.5 * lungo) - 0.5 * lungo) + 0.02 * trama(P.x * 9, P.z * 9, 709, 2));       // qui la spugna è passata più leggera, o non si leggerebbe [S]
                if (due && !q.altrui) {          // la X, alta quasi quanto il fianco, coi bracci di larghezza diversa: è dipinta a mano [fotografia]
                    const double zx = P.z - 0.06, xx = u - (sinistro ? 2.32 : -2.32) - 0.05 * zx, meta = 0.385;
                    if (std::abs(zx) < meta && (std::abs(xx - 0.50 * zx) < 0.070 || std::abs(xx + 0.50 * zx) < 0.060)) t.r = BIANCO, t.alb = -0.05 + 0.07 * (trama(P.x * 9, P.z * 9, 716, 2) - 0.5), t.lucido = 0.12;
                }
                for (double e : {-0.007, 0.007}) if (!due && !q.altrui && scritta("128.12", (u - u0 + e) / h, (zn + 0.5 * e) / h)) t.r = NERO, t.alb = -0.12, t.lucido = 0.1;
            }
            if (P.x > -0.3) t.alb -= 0.16 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 71, 3)) * (sinistro ? 1.5 : 0.8);
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore) return t.r = METALLO, t.alb = -0.14 + 0.10 * (trama(P.x * 8, P.z * 8 + P.y * 5, 63, 2) - 0.5), t.lucido = 0.4, true;
            const double giro = P.z + 0.40 - std::abs(P.y);
            bruna(P.x + 1.3, P.y > 0 ? giro : giro + 5.1), t.lucido = 0.34;
            if (due) t.alb += 0.05 + 0.07 * liscio(1.05, 1.60, P.x);
            if (trama(P.x * 7 + 5, P.z * 7 + P.y * 5, 708, 3) > (due ? 0.74 - 0.16 * liscio(1.1, 1.65, P.x) : 0.74)) t.r = METALLO, t.alb = -0.12;        // dove la vernice si è scrostata esce la lamiera
            for (double x : {1.52, 1.16, 0.80}) riga(P.x - x);
            if (std::abs(q.N.y) > 0.4) {
                riga(P.z - 0.02);
                if (q.mpp < 0.012 && std::abs(std::abs(P.z - 0.02) - 0.022) < 0.006 && std::abs(std::remainder(P.x, 0.09)) < 0.007) t.alb -= 0.16;
                const double e = std::hypot(P.x - 0.97, P.z + 0.23);
                if (e < 0.085) t.r = METALLO, t.alb = -0.16;
                riga(e - 0.085);
                if (std::hypot((P.x - 1.28) / 0.078, (P.z - 0.235) / 0.040) < 1) return t.r = NERO, t.alb = 0.02, t.lucido = 0, true;      // la presa ovale, sotto i cilindri [M]
                if (P.x > 0.84 && P.x < 1.12 && P.z > 0.06 && P.z < 0.22 && std::remainder(P.x, 0.062) > 0.012) t.alb -= 0.20;             // feritoie, accanto alle culatte che scaldano [S]
            }
            t.alb -= 0.24 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 77, 3)) * (P.y > 0 ? 1.3 : 0.8);
            return true;
        }
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.5, t.alb = -0.03 - (std::abs(P.z - 0.44) < std::max(0.006, fine) || std::abs(P.z - 0.60) < std::max(0.005, fine) ? 0.18 : 0.0) + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5), true;
        case Mat::radiatore:
            if (q.p->tipo == Tipo::radiatore) return false;
            t.r = trama(P.x * 9, P.z * 9 + P.y * 9, 125, 2) > 0.52 ? METALLO : TERRA, t.alb = -0.18 + 0.18 * (trama(P.x * 11, P.z * 11, 126, 3) - 0.5) - 0.24 * liscio(0.46, 0.40, P.z);
            return true;
        case Mat::metallo:
            if (q.p->tipo == Tipo::montante || q.p->tipo == Tipo::cabana || q.p->tipo == Tipo::gamba || q.p->tipo == Tipo::stabilizzatore) return t.r = NERO, t.alb = 0.10 + 0.05 * (trama(P.x * 20, P.z * 5, 3, 2) - 0.5), t.lucido = 0.40, true;       // tubi profilati, verniciati scuri [fotografie]
            return false;
        case Mat::disco: {
            const double x = P.x - s.carrello.x, z = P.z - s.carrello.z_asse, r = std::hypot(x, z);
            const bool bianca = (P.y > 0 ? x : -x) + 0.55 * z > 0;       // tagliate di sbieco [profilo del 128.12]
            t.r = bianca ? BIANCO : due ? VERDE : ACQUA, t.alb = bianca ? -0.04 : due ? -0.08 : -0.16;
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            t.alb -= 0.14 * liscio(0.20, 0.34, r) * trama(P.x * 7, P.z * 7, 30, 2);
            return true;
        }
        case Mat::coda: {
            const bool sopra = q.N.z > 0;
            if (q.p->tipo == Tipo::deriva) return bruna(P.x + 1.3, P.z + 0.40 + (P.y > 0 ? 0.0 : 5.1)), t.lucido = 0.18, true;
            if (sopra) bruna(P.x + 37, P.y); else tela(P.x + 5.3, P.y, true);
            centine(P.y, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2;
            bruna(P.x + 1.3, P.z + 0.40 + (P.y > 0 ? 0.0 : 5.1)), t.lucido = 0.18;
            if (due) { t.alb += 0.05; if (trama(P.x * 13, P.z * 13, 717, 3) > 0.60 + 0.5 * (P.x - xt + 0.62)) t.r = TELA, t.alb = -0.16; }      // il bordo sfregiato, dove la vernice se n'è andata
            croce((xt - P.x - 0.27) / 0.25, (P.z - 0.47) / 0.27);
            if (std::abs(std::remainder(P.z - 0.05, 0.19)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}

// Il Phönix C.I 121.17 della Flik 28/D: bruno dorato a macchie minute su tutti i dorsi, ali comprese; più scuri il muso, fin dietro il pilota, e la coda, tagliati di sbieco; crema i rovesci;
// stella nera a cinque punte orlata di bianco davanti alla matricola [profilo, pianta e fotografia: dossier 27]
bool cinque_punte(double x, double y) {          // x, y in raggi, una punta in alto
    const double r = std::hypot(x, y), g = std::abs(std::remainder(std::atan2(x, y), 2 * PI / 5));
    const double nx = 0.40 * std::sin(PI / 5), ny = 0.40 * std::cos(PI / 5) - 1;
    return nx * (r * std::cos(g) - 1) - ny * r * std::sin(g) < 0;
}
bool tinta_phonix_c(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const auto& f = s.fusoliera;
    const double fine = 0.4 * q.mpp;
    auto dorata = [&](double a, double b, double scura) {       // spugna su spugna: ocra bruciata, e sopra macchie brune; scura: 0 il mezzo della fusoliera, 1 il muso e la coda
        const double da_vicino = 1 - 0.6 * liscio(0.02, 0.07, q.mpp), v = trama(a * 6 + 0.8 * std::sin(b * 5), b * 6, 712, 4), w = trama(a * 13 + 31, b * 13 + 0.6 * std::sin(a * 7), 713, 3), pelo = trama(a * 60, b * 60, 714, 2) - 0.5;
        t.lucido = 0.16;
        if (v + 0.10 * scura + 0.12 * pelo > 0.545) t.r = TERRA, t.alb = -0.03 - 0.07 * scura - 0.10 * std::max(0.0, v - 0.6) * da_vicino;
        else t.r = scura > 0.5 ? CUOIO : OCRA, t.alb = (scura > 0.5 ? -0.05 : -0.24) + (w > 0.56 ? 0.05 : 0.0) * da_vicino;
        t.alb += 0.08 * (trama(a * 1.1, b * 1.1, 711, 3) - 0.5) + 0.07 * pelo * da_vicino;
    };
    auto crema = [&](double a, double b, bool sotto) { t.r = TELA, t.lucido = 0.16, t.alb = (sotto ? -0.01 : 0.03) + 0.08 * (trama(a * 0.9, b * 0.7, 715, 3) - 0.5); if (sotto) t.passa = 0.30; };
    auto centine = [&](double y, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, 0.32);
        t.alb += (sotto ? 0.035 : 0.05) * std::sin(2 * PI * e / 0.32) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.10 : 0.09;
    };
    auto croce = [&](double x, double y) {
        if (patente(x / 1.10, y / 1.10)) t.r = BIANCO, t.alb = 0;
        if (patente(x, y)) t.r = NERO, t.alb = 0.10;
    };
    auto riga = [&](double d, double largo = 0.005) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.16; };
    // i due tagli obliqui della fusoliera, misurati sul profilo
    auto quanto_scura = [&](double x, double z) { const double k = (z + 0.6) / 1.3; return x > misto(-1.08, -0.37, k) || x < misto(-2.72, -3.22, k) ? 1.0 : 0.0; };
    auto pelle = [&](bool sinistro) { const double giro = P.z + 0.40 - std::abs(P.y); dorata(P.x + 1.3, sinistro ? giro : giro + 5.1, quanto_scura(P.x, P.z)); };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) crema(P.x, P.y, true); else dorata(P.x + (alta ? 11.0 : 23.0), P.y, 0.25);
            centine(P.y, sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (alta != sotto) { const double l = alta ? 0.64 : 0.52; croce((P.x - (a.x_attacco - 0.48 * a.corda)) / l, (y - (alta ? 3.05 : 3.02)) / l); }
            if (P.y > 0.15 && P.y < 1.1 && c > 0.05) t.alb -= (alta ? sotto ? 0.18 : 0.05 : 0.18) * liscio(1.1, 0.5, P.y) * trama(P.x * 1.6, P.y * 7, 26, 2);      // il fumo dei tromboncini, a sinistra
            if (!alta && !sotto && y < 0.8 && c > 0.1) t.alb -= 0.10 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.55 && q.N.z > 0.35) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.12 && P.x > f.x_osservatore + 0.45) return t.r = CUOIO, t.alb = -0.10, true;
            }
            const bool fianco = std::abs(q.N.y) > 0.55, sinistro = P.y > 0;
            const double u = sinistro ? -P.x : P.x;
            pelle(sinistro), t.lucido = 0.22;
            // le tre finestrelle nel collare del cerchio: ci si infilano le mani per girarlo [M]
            if (P.z > 0.52 && std::abs(P.y) > 0.30) for (double xc : {0.21, 0.0, -0.21}) {
                const double a = std::max(0.0, std::abs(P.x - f.x_osservatore - xc) - 0.040), e = std::hypot(a, P.z - 0.655) / 0.034;
                if (e < 1) return t.r = NERO, t.alb = -0.02, t.lucido = 0, true;
                if (e < 1.35) t.alb -= 0.10;
            }
            const double g = std::remainder(P.x + 0.22, 1.02);           // compensato a pannelli grandi
            riga(g);
            if (q.mpp < 0.014 && std::abs(std::abs(g) - 0.032) < 0.010 && std::remainder(P.z + P.y, 0.06) > 0) t.alb -= 0.08;
            if (fianco) {
                for (const auto& [x, z, r] : {std::array{0.42, -0.42, 0.075}, std::array{-3.42, 0.52, 0.070}}) {          // gli sportelli tondi [M]
                    const double e = std::hypot(P.x - x, P.z - z);
                    riga(e - r);
                    if (e < r) t.alb += 0.04;
                }
                if (sinistro && std::abs(P.x - 0.10) < 0.045 && std::abs(P.z + 0.40) < 0.020) return t.r = NERO, t.alb = 0.0, t.lucido = 0, true;       // la staffa per salire
                if (!q.altrui) {
                    const double X = P.x + 1.62, Z = P.z - 0.24, h = 0.20, lungo = 5.0 * h, u0 = sinistro ? 1.83 : -1.83 - lungo;
                    if (cinque_punte(X / 0.205, Z / 0.205)) t.r = BIANCO, t.alb = -0.02;
                    if (cinque_punte(X / 0.150, Z / 0.150)) t.r = NERO, t.alb = 0.06;
                    for (double e : {-0.006, 0.006}) if (scritta("121.17", (u - u0 + e) / h, (P.z - 0.13 + 0.5 * e) / h)) t.r = NERO, t.alb = -0.04, t.lucido = 0.1;
                }
            }
            if (P.x > -0.9) t.alb -= 0.14 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 71, 3)) * (sinistro ? 1.5 : 0.8);
            if (P.x < -4.0) croce((P.x + 4.74) / 0.31, (P.z - 0.46) / 0.31);                    // la croce sta a cavallo fra la lama e il timone [M]
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::radiatore || k == Tipo::serbatoio) return t.r = k == Tipo::radiatore ? GRIGIOAZZURRO : METALLO, t.alb = -0.10 + 0.10 * (trama(P.x * 8, P.z * 8 + P.y * 5, 63, 2) - 0.5), t.lucido = 0.42, true;
            if (P.x < 0.7) return t.r = P.z > 0.1 ? METALLO : CUOIO, t.alb = -0.12, t.lucido = 0.35, true;       // il guscio della bussola, la presa sotto
            pelle(P.y > 0), t.lucido = 0.34;
            if (trama(P.x * 7 + 5, P.z * 7 + P.y * 5, 718, 3) > 0.76) t.r = METALLO, t.alb = -0.12;        // dove la vernice si è scrostata esce la lamiera
            for (double x : {1.90, 1.44}) riga(P.x - x);
            if (std::abs(q.N.y) > 0.4) {
                riga(P.z - 0.03);
                if (q.mpp < 0.012 && std::abs(std::abs(P.z - 0.03) - 0.022) < 0.006 && std::abs(std::remainder(P.x, 0.09)) < 0.007) t.alb -= 0.16;
                for (double x : {1.72, 1.32, 0.95}) {             // tre portelli tondi in basso [M]
                    const double e = std::hypot(P.x - x, P.z + 0.17);
                    riga(e - 0.095);
                    if (e < 0.095) t.alb += 0.05;
                }
                if (std::abs(P.x - 1.14) < 0.034 && P.z > -0.50 && P.z < -0.12) { t.alb -= 0.10; riga(std::abs(P.x - 1.14) - 0.034, 0.004); if (std::remainder(P.z, 0.055) > 0.008) t.alb -= 0.16; }      // la feritoia alta e stretta [M]
            }
            t.alb -= 0.24 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 77, 3)) * (P.y > 0 ? 1.3 : 0.8);
            return true;
        }
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.5, t.alb = -0.03 - (std::abs(P.z - 0.44) < std::max(0.006, fine) || std::abs(P.z - 0.60) < std::max(0.005, fine) ? 0.18 : 0.0) + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5), true;
        case Mat::radiatore:
            if (q.p->tipo == Tipo::radiatore) return false;
            t.r = trama(P.x * 9, P.z * 9 + P.y * 9, 125, 2) > 0.45 ? CUOIO : METALLO, t.alb = -0.16 + 0.18 * (trama(P.x * 11, P.z * 11, 126, 3) - 0.5) - 0.22 * liscio(0.42, 0.50, P.y);      // la ruggine del calore
            return true;
        case Mat::metallo:
            if (q.p->tipo == Tipo::montante || q.p->tipo == Tipo::cabana || q.p->tipo == Tipo::gamba || q.p->tipo == Tipo::stabilizzatore) return t.r = NERO, t.alb = 0.10 + 0.05 * (trama(P.x * 20, P.z * 5, 3, 2) - 0.5), t.lucido = 0.40, true;       // tubi profilati, verniciati scuri [fotografie]
            return false;
        case Mat::cuoio:
            if (P.x < -0.35 && P.x > -0.85 && P.y < -0.40) return t.r = std::fmod(std::floor((P.x + 2) / 0.032), 3.0) < 1 ? ROSSO : std::fmod(std::floor((P.x + 2) / 0.032), 3.0) < 2 ? BIANCO : PRATO, t.alb = P.z > 0.43 ? 0.12 : -0.04, true;      // le cartucce da segnalazione, col colore sul fondello
            return false;
        case Mat::disco: {
            const double x = P.x - s.carrello.x, z = P.z - s.carrello.z_asse, r = std::hypot(x, z);
            dorata(P.x + 3, P.z + (P.y > 0 ? 0 : 5), 0.3);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb -= 0.14 * liscio(0.20, 0.34, r) * trama(P.x * 7, P.z * 7, 30, 2);
            return true;
        }
        case Mat::coda: {
            const bool sopra = q.N.z > 0;
            if (sopra) dorata(P.x + 37, P.y, 0.25); else crema(P.x + 5.3, P.y, true);
            centine(P.y, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2;
            dorata(P.x + 1.3, P.z + 0.40 + (P.y > 0 ? 0.0 : 5.1), 0.25), t.lucido = 0.18;
            for (double z : {0.12, 0.28, 0.48, 0.69, 0.88, 1.05}) if (std::abs(P.z - z) < std::max(0.007, fine) && q.mpp < 0.04) t.alb += 0.07;
            riga(P.x - xt + 0.02);
            croce((P.x + 4.74) / 0.31, (P.z - 0.46) / 0.31);
            return true;
        }
        default: return false;
    }
}

// Lo SPAD della 77a: tela ingiallita dalla vernice, lamiere bruno-oliva, l'anello del muso nudo, il cuore rosso nel disco bianco [fotografie dell'S.1420 e dell'S.1353, dossier 19]
bool cuore(double x, double y) { y = y * 1.05 + 0.12; const double q = x * x + y * y - 0.42; return q * q * q - x * x * y * y * y * 1.25 < 0; }
bool tinta_spad(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = OCRA, t.lucido = 0.16, t.alb = 0.12 + 0.10 * (trama(u * 0.9, v * 0.8, 501, 3) - 0.5) + 0.05 * (trama(u * 7, v * 7, 502, 2) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.030 : 0.045) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.08;
    };
    auto rosetta = [&](double r) { t.r = r > 0.72 ? VERDE : r > 0.36 ? BIANCO : ROSSO, t.alb = t.alb * 0.4 - (t.r.base == BIANCO.base ? 0.05 : 0.0), t.passa *= 0.5; };      // verde fuori [prescrizione italiana, dossier 19]
    auto oliva = [&] { t.r = OLIVA, t.lucido = 0.22, t.alb = -0.13 + 0.10 * (trama(P.x * 2.2, P.z * 2.2 + P.y * 2.2, 503, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.20; };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            tela(P.x + (alta ? 0 : 5), P.y);
            if (sotto) t.passa = 0.26, t.alb += 0.03, t.lucido = 0.05;
            if (sotto && !alta && y > 2.05) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.03;      // rosso a sinistra, verde a destra
            centine(P.y, a.centina(), sotto);
            if (c < 0.12 && !sotto) t.alb += 0.03;                                             // il compensato del bordo d'attacco
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (const double r = std::hypot(P.x - (a.x_attacco - 0.50 * a.corda), y - (a.semiapertura - 0.92)) / 0.50; alta && !sotto && r < 1) rosetta(r);
            if (alta && y < 0.42 && !sotto && std::hypot(P.x - 0.30, P.y + 0.10) < 0.045) t.r = METALLO, t.alb = -0.05, t.lucido = 0.5;       // il tappo del serbatoio di caduta
            if (alta && q.p->tipo != Tipo::alettone && y < s.superiore.svaso && c > 0.965 - (1 - y / s.superiore.svaso) * 0.01) t.r = CUOIO, t.alb = -0.02, t.lucido = 0.1;    // l'orlo di cuoio dello scavo
            if (!sotto && !alta && y < 0.95 && c > 0.15) t.alb -= 0.16 * liscio(0.95, 0.5, y) * trama(P.x * 1.6, P.y * 8, 504, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.16) return t.r = CUOIO, t.alb = 0.04 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
            if (P.x > -0.10) {                                       // fin qui lamiera, a pannelli avvitati
                oliva();
                riga(P.x - 0.485, 0.006), riga(P.x + 0.09, 0.006);
                if (fianco) riga(P.z - 0.30), riga(P.z + 0.26);
                if (q.mpp < 0.010 && fianco && std::abs(std::min(std::abs(P.z - 0.275), std::abs(P.z + 0.235))) < 0.006 && std::abs(std::remainder(P.x, 0.075)) < 0.006) t.alb += 0.16;
                t.alb -= 0.16 * liscio(0.45, 0.75, trama(P.x * 1.4, P.z * 7, 505, 3));
                if (P.z < -0.42 && P.x > 0.385 && std::remainder(P.x, 0.066) > 0.012) t.alb -= 0.14;           // il ventre a feritoie
                if (q.p->tipo == Tipo::serbatoio) {                  // la pancia che si butta: l'orlo, e le due fasce che la reggono
                    if (std::abs(P.x - 0.375) < std::max(0.007, fine) || std::abs(P.y) > 0.300 - 0.5 * fine) t.alb -= 0.16;
                    if (std::min(std::abs(P.x - 0.24), std::abs(P.x + 0.04)) < 0.017) t.r = METALLO, t.alb = -0.12, t.lucido = 0.4;
                }
                return true;
            }
            tela(P.x + 2, P.z + P.y);
            t.lucido = 0.12;
            for (double z0 : {0.34, 0.20, 0.04, -0.12, -0.26}) {      // i listelli tendono la tela
                const double k = std::clamp((-0.8 - P.x) / 3.0, 0.0, 1.0), z = z0 * (1 - 0.50 * k) + 0.07 * k;
                if (fianco && q.mpp < 0.03 && std::abs(P.z - z) < std::max(0.007, fine)) t.alb += 0.07;
                else if (fianco && q.mpp < 0.02 && std::abs(P.z - z + 0.022) < 0.016) t.alb -= 0.06;
            }
            const double lungo_ = std::clamp((-0.10 - P.x) / 3.74, 0.0, 1.0);      // la fettuccia cucita lungo i due longheroni
            if (fianco && (std::abs(P.z - misto(0.43, 0.215, lungo_)) < std::max(0.007, fine) || std::abs(P.z - misto(-0.45, 0.03, std::pow(lungo_, 0.8))) < std::max(0.007, fine))) t.r = ROSSO, t.alb = -0.14, t.lucido = 0.1;
            if (const double x = P.x + 1.78, z = P.z - 0.085, r = std::hypot(x, z) / 0.265; !q.altrui && fianco && r < 1) {
                t.r = BIANCO, t.alb = t.alb * 0.4 - 0.05;
                if (cuore(x / 0.215, z / 0.215)) t.r = ROSSO, t.alb = -0.14;
                if (r > 0.955 && q.mpp < 0.02) t.alb -= 0.10;
            }
            if (fianco && !q.altrui) {
                const double u = sinistro ? -P.x : P.x, h = 0.115, u0 = sinistro ? 2.52 : -2.52 - 5.9 * h;
                if (scritta("S.1420", (u - u0) / h, (P.z - 0.055) / h)) t.r = NERO, t.alb = 0.05;
            }
            if (P.x > -1.6 && fianco && P.z < 0.25) t.alb -= 0.14 * liscio(-1.6, -0.9, P.x) * trama(P.x * 1.4, P.z * 8, 506, 3);      // il fumo dei due tubi
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.18, t.lucido = 0.4, true;
            oliva();
            const bool fianco = std::abs(q.N.y) > 0.5;
            riga(P.x - 1.44, 0.006), riga(P.x - 0.53, 0.006);
            if (q.mpp < 0.012 && (std::abs(std::abs(P.x - 1.465) - 0.012) < 0.0055) && std::remainder(std::atan2(P.z, P.y), 0.11) > 0.028) t.alb += 0.22;
            if (std::abs(P.y) > 0.05) riga(std::abs(P.y) < 0.15 ? 1.0 : P.z - 0.34);
            const double ov = std::pow(std::pow(std::abs(P.x - 0.98) / 0.40, 4) + std::pow(std::abs(P.z + 0.085) / 0.185, 4), 0.25);
            if (fianco && ov < 1) {                                  // lo sportello ovale, giallo, con tre file di feritoie
                t.r = OCRA, t.alb = 0.02 + 0.08 * (trama(P.x * 3, P.z * 3, 507, 2) - 0.5);
                if (ov > 0.94) t.alb -= 0.26;
                else if (ov < 0.86) {
                    const double z = std::remainder(P.z + 0.085, 0.105), x = std::remainder(P.x, 0.052);
                    if (std::abs(z) < 0.040 && std::abs(x) < 0.013) t.r = NERO, t.alb = 0.02, t.lucido = 0;
                    else if (std::abs(z) < 0.040 && x > 0.013 && x < 0.021) t.alb += 0.14;
                }
            } else if (P.z < -0.36 && std::remainder(P.x, 0.066) > 0.012) t.alb -= 0.16;
            t.alb -= 0.20 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 508, 3));
            return true;
        }
        case Mat::ogiva:               // l'anello e le bugne: alluminio nudo quello, bucherellate queste perché respirino
            t.r = METALLO, t.lucido = 0.50, t.alb = 0.02 + 0.12 * (trama(P.x * 9, std::atan2(P.z, P.y) * 4, 509, 2) - 0.5);
            if (P.x < 1.40) {
                t.alb -= 0.24, t.lucido = 0.30;
                const double a = std::remainder(P.x, 0.050), b = std::remainder(std::abs(P.y) - 0.262, 0.040);
                if (q.mpp < 0.014 && P.x > 0.60 && P.x < 1.25 && std::hypot(a, b) < 0.011) t.r = NERO, t.alb = 0;
            }
            return true;
        case Mat::vetro: {             // il telaio di ferro nero coi suoi rivetti, la lastra piana in mezzo, le due curve
            const double y = std::abs(P.y), k = (P.z - s.z_vetro() + 0.02) / 0.24, b = std::max(0.040, 1.3 * q.mpp / 0.24), telaio = std::max(0.007, 0.6 * q.mpp);
            if (k < b || k > 1 - b - 0.18 * std::max(0.0, y / 0.215 - 0.36) || std::abs(y - 0.078) < telaio || y > 0.195 - telaio) t.r = NERO, t.alb = 0.10 + (q.mpp < 0.004 && std::hypot(std::remainder(P.y, 0.040), std::remainder(k, 0.5) * 0.24 - 0.004) < 0.005 ? 0.25 : 0.0), t.lucido = 0.4;
            else if (std::abs(std::remainder(P.y * 2.2 + k * 0.6, 0.55) - 0.10) < 0.014) t.r = NUBE, t.alb = 0.25, t.passa = 0.3, t.buco = std::fmod(P.y * 900 + P.z * 700, 2.0) > 0.45;
            else t.buco = true;
            return true;
        }
        case Mat::persiana: t.r = METALLO, t.lucido = 0.45, t.alb = -0.04 + 0.10 * (trama(P.y * 40, P.z * 5, 510, 2) - 0.5) - (std::abs(std::remainder(P.y, 0.070)) < 0.004 ? 0.10 : 0.0); return true;
        case Mat::radiatore:
            if (q.p->tipo == Tipo::radiatore) return false;
            t.r = trama(P.x * 7, P.z * 9 + P.y * 9, 511, 2) > 0.60 ? TERRA : METALLO, t.alb = -0.26 + 0.16 * (trama(P.x * 11, P.z * 11, 512, 3) - 0.5), t.lucido = 0.12;
            if (P.x < -1.14 && q.mpp < 0.02 && std::remainder(P.z, 0.026) > 0.004 && std::abs(P.x + 1.24) < 0.065) t.r = NERO, t.alb = -0.02;        // le fessure in fondo al tubo
            return true;
        case Mat::legno:
            if (q.p->tipo != Tipo::montante && q.p->tipo != Tipo::cabana && q.p->tipo != Tipo::gamba && q.p->tipo != Tipo::stabilizzatore && q.p->tipo != Tipo::asse) return false;
            t.r = COMPENSATO, t.lucido = 0.36, t.alb = 0.06 + 0.12 * (trama(P.x * 34 + P.y * 9, P.z * 4, 513, 3) - 0.5);
            if (q.p->tipo != Tipo::asse && std::abs(std::remainder(P.z - 0.05, 0.285)) < std::max(0.016, fine) && q.mpp < 0.03) t.r = BIANCO, t.alb = -0.14 + (std::remainder(P.z, 0.008) > 0 ? 0.06 : 0.0);       // le fasciature
            return true;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = BIANCO, t.alb = -0.06 + 0.06 * (trama(P.x * 5, P.z * 5, 514, 2) - 0.5);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            else if (q.mpp < 0.02 && std::abs(std::remainder(std::atan2(P.z - s.carrello.z_asse, P.x - s.carrello.x), PI / 9)) * r < std::max(0.004, fine)) t.alb -= 0.06;
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            tela(P.x + 9, vert ? P.z : P.y);
            if (!vert) centine(P.y, 0.21, !sopra);
            if (!vert && !sopra) t.passa = 0.26;
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / s.coda.corda_timone;
            t.r = u < 0.33 ? VERDE : u < 0.66 ? BIANCO : ROSSO, t.alb = 0.02 + 0.06 * (trama(P.x * 4, P.z * 4, 515, 2) - 0.5);
            if (std::abs(std::remainder(P.z, 0.24)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}

// Lo SPAD XIII della 91ª: la mimetica francese a macchie larghe sopra e sui fianchi, giallina sotto, lamiere brune, tricolore col timone [tavola e fotografie, dossier 28].
// Il tracciato vero delle macchie cambiava da officina a officina: questo è nostro
Tinta mimetica_francese(double x, double y, double seme = 0) {
    Tinta t;
    const double a = x + 0.22 * std::sin(1.7 * y + seme) + 0.55 * (trama(x * 0.8 + seme, y * 0.8, 521, 2) - 0.5), b = y + 0.55 * (trama(x * 0.8, y * 0.8 + seme, 522, 2) - 0.5);
    const double v = std::sin(1.9 * a + 1.15 * b + seme) + 0.75 * std::sin(1.35 * b - 2.3 * a + 1.3 + 2 * seme), w = std::sin(2.6 * a - 1.0 * b + 2.1 * seme) * std::sin(1.6 * b + 0.8);
    if (w > 0.66) t.r = NERO, t.alb = -0.07;                          // le macchie nere, poche
    else if (v < -0.62) t.r = OLIVA, t.alb = -0.20;                  // verde scuro
    else if (v < 0.10) t.r = CUOIO, t.alb = -0.20;                   // castagno
    else if (v < 0.80) t.r = GRIGIOVERDE, t.alb = -0.09;             // verde chiaro
    else t.r = OCRA, t.alb = -0.05;                                  // sabbia
    t.alb += 0.07 * (trama(x * 6, y * 6, 523, 2) - 0.5), t.lucido = 0.14;
    return t;
}
bool tinta_spad13(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto gialla = [&](double u, double v) { t.r = OCRA, t.lucido = 0.12, t.alb = 0.15 + 0.08 * (trama(u * 0.9, v * 0.8, 524, 3) - 0.5) + 0.04 * (trama(u * 7, v * 7, 525, 2) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.030 : 0.045) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.08;
    };
    auto rosetta = [&](double r) { t.r = r > 0.72 ? VERDE : r > 0.36 ? BIANCO : ROSSO, t.alb = t.alb * 0.3 - (t.r.base == BIANCO.base ? 0.05 : 0.0), t.passa *= 0.5, t.lucido = 0.16; };
    auto bruna = [&] { t.r = LEGNO, t.lucido = 0.24, t.alb = -0.30 + 0.10 * (trama(P.x * 2.2, P.z * 2.2 + P.y * 2.2, 526, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.18; };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) gialla(P.x + (alta ? 0 : 5), P.y), t.passa = 0.24, t.lucido = 0.05;
            else t = mimetica_francese(P.x, P.y, alta ? 0.4 : 2.9);
            if (sotto && !alta && y > 2.35) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.03;      // come sul VII
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (const double r = std::hypot(P.x - (a.x_attacco - 0.46 * a.corda), y - (a.semiapertura - 0.98)) / 0.50; alta && !sotto && r < 1) rosetta(r);
            if (alta && y < 0.42 && !sotto && std::hypot(P.x - 0.34, P.y + 0.10) < 0.045) t.r = METALLO, t.alb = -0.05, t.lucido = 0.5;
            if (alta && q.p->tipo != Tipo::alettone && y < s.superiore.svaso) {                // il bordo imbottito dello scavo, di cuoio, per la testa di chi vola
                const double k = y / s.superiore.svaso, orlo = 1 - a.fondo_svaso * std::pow(1 - std::pow(k, 2.6), 0.75);
                if (c > orlo - 0.045 && k < 0.93) t.r = CUOIO, t.alb = 0.02 + (std::remainder(P.y, 0.075) > 0.030 ? -0.14 : 0.0), t.lucido = 0.12;
            }
            if (!sotto && !alta && y < 0.95 && c > 0.15) t.alb -= 0.14 * liscio(0.95, 0.5, y) * trama(P.x * 1.6, P.y * 8, 527, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.17) return t.r = CUOIO, t.alb = 0.05 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const bool fianco = std::abs(q.N.y) > 0.5;
            const double giu = -0.20 - 0.20 * liscio(-3.6, -0.4, P.x) + 0.03 * std::sin(P.x * 3.1);                        // dove finisce la mimetica
            const bool pancia = P.z < giu;
            if (P.x > 0.02) {                                        // lamiera, a pannelli avvitati
                bruna();
                riga(P.x - 0.485, 0.006), riga(P.x - 0.03, 0.006);
                if (fianco) riga(P.z - 0.30), riga(P.z + 0.26);
                if (q.mpp < 0.010 && fianco && std::abs(std::min(std::abs(P.z - 0.275), std::abs(P.z + 0.235))) < 0.006 && std::abs(std::remainder(P.x, 0.075)) < 0.006) t.alb += 0.16;
                t.alb -= 0.14 * liscio(0.45, 0.75, trama(P.x * 1.4, P.z * 7, 528, 3));
                if (P.z < -0.44 && P.x > 0.465 && std::remainder(P.x, 0.066) > 0.012) t.alb -= 0.14;
                if (q.p->tipo == Tipo::serbatoio) {
                    if (std::abs(P.x - 0.455) < std::max(0.007, fine) || std::abs(P.y) > 0.330 - 0.5 * fine) t.alb -= 0.16;
                    if (std::min(std::abs(P.x - 0.34), std::abs(P.x - 0.10)) < 0.017) t.r = METALLO, t.alb = -0.12, t.lucido = 0.4;
                }
                return true;
            }
            if (pancia) gialla(P.x + 2, P.z + P.y);
            else t = mimetica_francese(P.x, 0.62 * std::atan2(P.y, P.z - 0.05) + 0.9, 1.7);
            t.lucido = 0.12;
            for (double z0 : {0.36, 0.20, 0.04, -0.12, -0.28}) {      // i listelli tendono la tela
                const double k = std::clamp((-0.8 - P.x) / 3.0, 0.0, 1.0), z = z0 * (1 - 0.50 * k) + 0.07 * k;
                if (fianco && q.mpp < 0.03 && std::abs(P.z - z) < std::max(0.007, fine)) t.alb += 0.07;
                else if (fianco && q.mpp < 0.02 && std::abs(P.z - z + 0.022) < 0.016) t.alb -= 0.06;
            }
            if (const double r = std::hypot(P.x + 1.80, P.z - 0.105) / 0.285; !q.altrui && fianco && r < 1) t.r = BIANCO, t.alb = -0.05 - (r > 0.955 && q.mpp < 0.02 ? 0.10 : 0.0);      // il tondo bianco del segno
            if (const double r = std::hypot(P.x + 2.52, P.z - 0.145) / 0.205; fianco && r < 1) rosetta(r);
            if (P.x > -1.75 && fianco && P.z < 0.30) t.alb -= 0.13 * liscio(-1.75, -1.0, P.x) * trama(P.x * 1.4, P.z * 8, 529, 3);
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.18, t.lucido = 0.4, true;
            bruna();
            const bool fianco = std::abs(q.N.y) > 0.5;
            riga(P.x - 1.225, 0.006), riga(P.x - 0.53, 0.006);
            const double y = std::abs(P.y);
            if (P.z > 0.36 && y > 0.20 && P.x > 0.50 && P.x < 1.04) {          // le feritoie delle guance
                const double e = std::remainder(P.x, 0.052);
                if (std::abs(e) < 0.013) t.r = NERO, t.alb = 0.02, t.lucido = 0;
                else if (e > 0.013 && e < 0.021) t.alb += 0.13;
            }
            const double ov = std::pow(std::pow(std::abs(P.x - 0.86) / 0.33, 4) + std::pow(std::abs(P.z + 0.10) / 0.180, 4), 0.25);
            if (fianco && ov < 1) {                                  // lo sportello ovale, sotto lo scarico
                if (ov > 0.94) t.alb -= 0.22;
                else if (ov < 0.86) {
                    const double z = std::remainder(P.z + 0.10, 0.105), x = std::remainder(P.x, 0.052);
                    if (std::abs(z) < 0.040 && std::abs(x) < 0.013) t.r = NERO, t.alb = 0.02, t.lucido = 0;
                    else if (std::abs(z) < 0.040 && x > 0.013 && x < 0.021) t.alb += 0.14;
                }
            } else if (P.z < -0.34 && std::remainder(P.x, 0.066) > 0.012) t.alb -= 0.16;
            t.alb -= 0.16 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 530, 3));
            return true;
        }
        case Mat::ogiva: t.r = P.x > 1.19 ? METALLO : LEGNO, t.lucido = 0.42, t.alb = (P.x > 1.19 ? -0.04 : -0.10) + 0.10 * (trama(P.x * 9, std::atan2(P.z, P.y) * 4, 531, 2) - 0.5); return true;
        case Mat::vetro: {             // tre lastre in un telaio di ferro, con due cerniere
            const double y = std::abs(P.y), k = (P.z - s.z_vetro() + 0.01) / 0.215, b = std::max(0.040, 1.3 * q.mpp / 0.24), telaio = std::max(0.007, 0.6 * q.mpp);
            if (k < b || k > 1 - b || std::abs(y - 0.40 * (0.205 - 0.030 * k)) < telaio * 0.7 || y > 0.205 - 0.030 * k - telaio) t.r = OLIVA, t.alb = -0.12, t.lucido = 0.3;
            else if (std::abs(std::remainder(P.y * 2.2 + k * 0.6, 0.55) - 0.10) < 0.014) t.r = NUBE, t.alb = 0.25, t.passa = 0.3, t.buco = std::fmod(P.y * 900 + P.z * 700, 2.0) > 0.45;
            else t.buco = true;
            return true;
        }
        case Mat::radiatore:
            if (q.p->tipo == Tipo::cofano) {                        // la rete davanti alle guance
                t.r = NERO, t.alb = 0.03, t.lucido = 0;
                if (q.mpp < 0.010 && (std::abs(std::remainder(P.y + P.z, 0.022)) < 0.0035 || std::abs(std::remainder(P.y - P.z, 0.022)) < 0.0035)) t.r = METALLO, t.alb = -0.18;
                return true;
            }
            break;
        case Mat::legno:
            if (q.p->tipo != Tipo::montante && q.p->tipo != Tipo::cabana && q.p->tipo != Tipo::gamba && q.p->tipo != Tipo::stabilizzatore) break;
            t = Tinta{}, t.r = OLIVA, t.lucido = 0.24, t.alb = -0.10 + 0.08 * (trama(P.x * 20 + P.y * 9, P.z * 4, 532, 3) - 0.5);      // aste verniciate, coi ferri bruni ai capi [abitacolo dello Smith IV]
            if (std::abs(std::remainder(P.z - 0.05, 0.40)) < std::max(0.022, fine) && q.mpp < 0.03) t.r = CUOIO, t.alb = -0.08;
            return true;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = LEGNO, t.alb = -0.24 + 0.06 * (trama(P.x * 5, P.z * 5, 533, 2) - 0.5);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            else if (q.mpp < 0.02 && std::abs(std::remainder(std::atan2(P.z - s.carrello.z_asse, P.x - s.carrello.x), PI / 9)) * r < std::max(0.004, fine)) t.alb += 0.05;
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            if (vert) t = mimetica_francese(P.x, 0.9 + (P.y > 0 ? 0.3 : -0.3) * (1.3 - P.z), 1.7);
            else if (sopra) t = mimetica_francese(P.x, P.y, 5.2);
            else gialla(P.x + 9, P.y), t.passa = 0.26;
            if (!vert) centine(P.y, 0.21, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / s.coda.corda_timone, h = 0.24;
            t.r = u < 0.33 ? VERDE : u < 0.66 ? BIANCO : ROSSO, t.alb = 0.02 + 0.06 * (trama(P.x * 4, P.z * 4, 534, 2) - 0.5);
            if (const double largo = 6.0 / 7 * h, x0 = xt - 0.495 * s.coda.corda_timone; scritta("S", (P.y > 0 ? x0 + largo / 2 - P.x : P.x - x0 + largo / 2) / h, (P.z - s.z_deriva - 0.40) / h)) t.r = NERO, t.alb = 0.05;      // la S degli SPAD [tavola]
            if (std::abs(std::remainder(P.z, 0.24)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: break;
    }
    return tinta_spad(q, s, t);        // il resto è quello del VII
}

// Il Camel: PC10 sopra, un solo bruno oliva, che il sole schiarisce a zone; sotto tela chiara; le lamiere grigie; il timone blu, bianco e rosso [Flight 1918, dossier 22]
bool tinta_camel(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto pc10 = [&](double u, double v) {      // ocra gialla e un po' di nero: è tutta la ricetta
        t.r = OCRA, t.lucido = 0.14, t.alb = -0.38 + 0.04 * (trama(u * 0.8, v * 0.7, 803, 3) - 0.5) + 0.035 * (trama(u * 8, v * 8, 804, 2) - 0.5);
    };
    auto lino = [&](double u, double v) { t.r = TELA, t.lucido = 0.05, t.passa = 0.28, t.alb = 0.02 + 0.07 * (trama(u * 0.9, v * 0.8, 805, 3) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.030 : 0.040) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    auto lamiera = [&] { t.r = METALLO, t.lucido = 0.30, t.alb = -0.06 + 0.10 * (trama(P.x * 6, P.z * 6 + P.y * 5, 806, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.20; };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (alta && y < FORO_CAMEL_Y && c > FORO_CAMEL_0 && c < FORO_CAMEL_1) return t.buco = true;      // il foro sopra la testa
            if (sotto) lino(P.x + (alta ? 0 : 5), P.y); else pc10(P.x + (alta ? 0 : 5), P.y);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            const double r = std::hypot(P.x - (a.x_attacco - 0.47 * a.corda), y - (a.semiapertura - 0.98));
            if (alta && !sotto) coccarda_raf(r / 0.53, true, t);
            if (!alta && sotto) coccarda_raf(r / 0.47, false, t);
            if (alta && y < 0.36 && c > 0.10 && c < 0.66 && !sotto) riga(y - 0.30), riga(c - 0.655);
            if (!sotto && !alta && y < 1.0 && c > 0.10) t.alb -= 0.14 * liscio(1.0, 0.45, y) * trama(P.x * 1.6, P.y * 8, 807, 2);
            if (sotto && !alta && y < 0.9) t.alb -= 0.20 * liscio(0.9, 0.3, y) * liscio(0.42, 0.66, trama(P.x * 1.3, P.y * 9, 808, 3));      // il ricino che cola indietro
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.20) return t.r = CUOIO, t.lucido = 0, t.alb = 0.04 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const bool fianco = std::abs(q.N.y) > 0.5, ventre = q.N.z < -0.62;
            if (P.x > 0.06) {                          // fin qui lamiera, con lo sportello tondo per arrivare al motore
                lamiera();
                riga(P.x - 0.07, 0.006), riga(P.x - 0.40);
                if (fianco) {
                    riga(P.z - 0.38);
                    const double e = std::pow(std::pow(std::abs(P.x - 0.235) / 0.115, 3) + std::pow(std::abs(P.z - 0.08) / 0.20, 3), 1 / 3.0);
                    riga((e - 1) * 0.115);
                    if (e < 1) t.alb += 0.05;
                    if (q.mpp < 0.010 && std::hypot(std::remainder(P.z, 0.09), P.x - 0.083) < 0.0055) t.alb += 0.18;
                }
                t.alb -= 0.26 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 809, 3)) * (P.z < 0.1 ? 1.2 : 0.5);
                return true;
            }
            if (ventre) lino(P.x, P.y), t.passa = 0.10, t.alb -= 0.05; else pc10(P.x + 3, P.z * 1.2 + P.y);
            if (P.x > -0.74) {                         // compensato attorno al posto: la fibra si vede sotto la vernice, e le viti lungo gli orli
                t.lucido = 0.26, t.passa = 0;
                t.alb += 0.05 * (trama(P.x * 2, P.z * 26 + P.y * 20, 810, 3) - 0.5);
                riga(P.x + 0.735, 0.006);
                if (q.mpp < 0.010 && fianco && std::abs(P.x + 0.715) < 0.006 && std::abs(std::remainder(P.z, 0.07)) < 0.006) t.alb += 0.14;
                if (fianco && P.y > 0 && std::abs(P.x + 0.32) < 0.075 && std::abs(P.z + 0.235) < 0.045) return t.r = NERO, t.alb = 0.0, t.lucido = 0, true;      // la staffa per salire, a sinistra [S]
            } else {
                t.lucido = 0.12;
                const double k = std::clamp((-0.74 - P.x) / 3.2, 0.0, 1.0);
                const double corrente = misto(0.40, 0.175, k), fondo = misto(-0.345, -0.095, k);
                if (fianco) for (double z : {corrente, fondo + 0.02}) if (std::abs(P.z - z) < std::max(0.010, fine) && q.mpp < 0.04) t.alb += 0.07;
                const double g = std::remainder(P.x + 1.29, 0.60);      // i montanti del traliccio, dove la tela s'appoggia
                if (fianco && std::abs(g) < std::max(0.009, fine) && q.mpp < 0.03) t.alb += 0.05;
                else if (fianco && std::abs(g) < 0.030 && q.mpp < 0.02) t.alb -= 0.05;
                if (!fianco && !ventre) for (double y : {-0.5, 0.0, 0.5}) if (std::abs(P.y - y * misto(0.30, 0.10, k)) < std::max(0.006, fine) && q.mpp < 0.03) t.alb += 0.06;      // i listelli del dorso
                if (fianco && q.mpp < 0.012 && std::abs(P.z - corrente - 0.028) < 0.004 && std::abs(std::remainder(P.x, 0.055)) < 0.016) t.alb += 0.10;      // l'allacciatura della tela
            }
            if (P.x > -1.8 && P.z < 0.10) t.alb -= 0.16 * liscio(-1.8, -0.3, P.x) * trama(P.x * 1.4, P.z * 8, 811, 3);
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.18, t.lucido = 0.4, true;
            lamiera();
            if (k == Tipo::fusoliera) return t.alb -= 0.05, true;          // la gobba sulle armi
            const double g = std::atan2(P.z - 0.02, P.y);
            t.lucido = 0.45, t.alb = 0.0 + 0.07 * (trama(P.x * 8, g * 5, 812, 2) - 0.5);
            riga(P.x - 0.600, 0.005);
            if (q.mpp < 0.012 && std::abs(P.x - 0.618) < 0.006 && std::remainder(g, 0.13) > 0.045) t.alb += 0.16;
            t.alb -= 0.34 * liscio(0.44, 0.74, trama(g * 3.2, P.x * 2.4, 813, 3)) * (P.z < 0.0 ? 1.0 : 0.30);      // il ricino bruciato
            return true;
        }
        case Mat::metallo:
            if (q.p->tipo == Tipo::gamba) return t.r = GRIGIOVERDE, t.alb = -0.02, t.lucido = 0.3, true;
            return false;
        case Mat::legno:
            if (q.p->tipo == Tipo::montante || q.p->tipo == Tipo::cabana) {       // abete pieno, lucidato; fasciato di tela ai capi
                t.r = LEGNO, t.lucido = 0.40, t.alb = 0.10 + 0.13 * (trama(P.x * 34 + P.y * 6, P.z * 3, 814, 2) - 0.5);
                const V3 d = P - q.p->cg;
                if (std::abs(std::abs(punto(d, q.p->az)) - q.p->semi.z + 0.10) < 0.018) t.r = METALLO, t.alb = -0.10;
                return true;
            }
            return false;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = q.altrui ? OCRA : BIANCO, t.alb = q.altrui ? -0.355 : -0.06;       // bianchi al 28 [F]
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            t.alb -= 0.14 * liscio(0.20, 0.34, r) * trama(P.x * 7, P.z * 7, 815, 2);
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            if (vert || sopra) pc10(P.x + 9, vert ? P.z : P.y); else lino(P.x + 9, P.y);
            if (!vert) centine(P.y, 0.22, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / s.coda.corda_timone;
            t.r = u < 0.345 ? BLU : u < 0.675 ? BIANCO : ROSSO, t.alb = (t.r.base == BLU.base ? -0.10 : t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.06 * (trama(P.x * 4, P.z * 4, 816, 2) - 0.5);
            if (std::abs(std::remainder(P.z - 0.04, 0.20)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}

// Un R.E.8 del 34 Squadron: PC10 sui dorsi e sui fianchi, rovesci di lino chiaro, vasca del motore di alluminio verniciato in grigio, coccarde piccole col filo bianco sulla fusoliera [fotografie: dossier 41].
// La matricola è inventata, dentro un lotto che di R.E.8 era davvero [S]
bool tinta_re8(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto pc10 = [&](double u, double v) { t.r = OCRA, t.lucido = 0.14, t.alb = -0.39 + 0.045 * (trama(u * 0.8, v * 0.7, 981, 3) - 0.5) + 0.035 * (trama(u * 8, v * 8, 982, 2) - 0.5); };
    auto lino = [&](double u, double v) { t.r = TELA, t.lucido = 0.05, t.passa = 0.28, t.alb = 0.02 + 0.07 * (trama(u * 0.9, v * 0.8, 983, 3) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.030 : 0.040) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.07;
    };
    auto grigio = [&] { t.r = GRIGIOVERDE, t.lucido = 0.28, t.alb = 0.02 + 0.08 * (trama(P.x * 5, P.z * 6 + P.y * 5, 984, 3) - 0.5); };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.18; };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) lino(P.x + (alta ? 0 : 5), P.y); else pc10(P.x + (alta ? 0 : 5), P.y);
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            const double xm = a.x_attacco - 0.50 * a.corda;
            if (alta && !sotto) coccarda_raf(std::hypot(P.x - xm, y - 5.50) / 0.76, true, t);
            if (!alta && sotto) coccarda_raf(std::hypot(P.x - xm, y - 4.02) / 0.66, false, t);
            if (alta) t.alb -= 0.16 * liscio(0.40, 0.05, std::abs(y - 0.36)) * trama(P.x * 1.4, P.y * 9, 985, 2) * (c > 0.02);      // la fuliggine dei due camini
            if (!sotto && !alta && y < 0.75 && c > 0.10) t.alb -= 0.10 * trama(P.x * 1.8, P.y * 9, 986, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.20) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.13) return t.r = CUOIO, t.lucido = 0, t.alb = 0.0 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const bool fianco = std::abs(q.N.y) > 0.5, ventre = q.N.z < -0.62, sinistro = P.y > 0;
            if (ventre) lino(P.x, P.y), t.passa = 0.10, t.alb -= 0.05; else pc10(P.x + 3, P.z * 1.2 + P.y);
            const double cor = P.x > -1.1 ? 0.16 : misto(0.16, 0.38, std::clamp((-1.1 - P.x) / 3.2, 0.0, 1.0));
            if (P.x > -1.96) {                         // fin dietro l'osservatore compensato e lamiera, a pannelli avvitati
                t.lucido = 0.24, t.passa = 0;
                for (double x : {0.62, -0.18, -1.02, -1.955}) if (fianco) riga(P.x - x);
                if (fianco) {
                    riga(P.z - cor, 0.005);
                    if (q.mpp < 0.010 && std::abs(P.z - cor + 0.022) < 0.005 && std::abs(std::remainder(P.x, 0.075)) < 0.006) t.alb += 0.14;
                }
                if (P.x > 0.30) t.alb -= 0.22 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 987, 3)) * liscio(0.30, 1.05, P.x);
                if (fianco && std::abs(P.x + 0.92) < 0.062 && std::abs(P.z + 0.27) < 0.040) return t.r = NERO, t.alb = 0, t.lucido = 0, true;      // il foro del predellino
            } else {
                t.lucido = 0.12;
                if (fianco && std::abs(P.z - cor) < std::max(0.010, fine) && q.mpp < 0.04) t.alb += 0.07;
                const double g = std::remainder(P.x + 1.96, 0.66);
                if (fianco && std::abs(g) < std::max(0.009, fine) && q.mpp < 0.03) t.alb += 0.05;
                else if (fianco && std::abs(g) < 0.030 && q.mpp < 0.02) t.alb -= 0.05;
                if (!fianco && !ventre) for (double y : {-0.15, 0.0, 0.15}) if (std::abs(P.y - y * std::clamp((P.x + 5.4) / 3.4, 0.2, 1.0)) < std::max(0.006, fine) && q.mpp < 0.03) t.alb += 0.06;      // i listelli del dorso
            }
            if (fianco) {
                if (coccarda_raf(std::hypot(P.x + 1.68, P.z + 0.12) / 0.32, true, t)) return true;
                if (!q.altrui && P.x < -3.0) {
                    const double u = sinistro ? -P.x : P.x, h = 0.17;
                    if (scritta("A3794", (u - (sinistro ? 3.62 : -4.50)) / h, (P.z - 0.24) / h)) t.r = BIANCO, t.alb = -0.06, t.lucido = 0.1;
                }
            }
            return true;
        }
        case Mat::cofano: {
            if (q.p->tipo == Tipo::arma) return pc10(P.x, P.z), t.lucido = 0.3, true;
            if (q.p->tipo == Tipo::fusoliera) return pc10(P.x, P.z), true;
            grigio();
            if (P.z > 0.30) { riga(P.z - 0.36, 0.004); if (std::abs(P.x - 2.055) < 0.012) t.alb += 0.12; return true; }      // la presa d'aria, col bordo voltato
            riga(P.x - 1.115, 0.006), riga(P.x - 2.10);
            if (std::abs(q.N.y) > 0.5) {
                riga(P.z + 0.10);
                if (q.mpp < 0.010 && std::abs(P.z + 0.075) < 0.005 && std::abs(std::remainder(P.x, 0.09)) < 0.006) t.alb += 0.16;
                const double e = std::pow(std::pow(std::abs(P.x - 1.62) / 0.13, 3) + std::pow(std::abs(P.z + 0.29) / 0.075, 3), 1 / 3.0);      // lo sportello
                riga((e - 1) * 0.10);
            }
            t.alb -= 0.24 * liscio(0.46, 0.76, trama(P.x * 2.2, P.z * 7 + P.y * 3, 988, 3)) * (P.z < 0 ? 1.0 : 0.4);
            return true;
        }
        case Mat::legno:
            if (q.p->tipo == Tipo::montante || q.p->tipo == Tipo::cabana) {       // abete, verniciato in grigio chiaro
                t.r = LEGNO, t.lucido = 0.38, t.alb = 0.06 + 0.12 * (trama(P.x * 34 + P.y * 6, P.z * 3, 989, 2) - 0.5);
                if (std::abs(std::abs(punto(P - q.p->cg, q.p->az)) - q.p->semi.z + 0.10) < 0.018) t.r = METALLO, t.alb = -0.10;
                return true;
            }
            return false;
        case Mat::metallo:
            if (q.p->tipo == Tipo::gamba) return t.r = GRIGIOVERDE, t.alb = -0.02, t.lucido = 0.3, true;
            return false;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            t.r = OCRA, t.alb = -0.37;
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb -= 0.08 * liscio(0.20, 0.36, r) * trama(P.x * 7, P.z * 7, 990, 2);
            return true;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva || q.p->tipo == Tipo::fusoliera, sopra = q.N.z > 0;
            if (vert || sopra) pc10(P.x + 9, vert ? P.z : P.y); else lino(P.x + 9, P.y);
            if (!vert) centine(P.y, 0.30, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / 0.695;
            t.r = u < 0.335 ? BLU : u < 0.665 ? BIANCO : ROSSO, t.alb = (t.r.base == BLU.base ? -0.10 : t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.06 * (trama(P.x * 4, P.z * 4, 991, 2) - 0.5);
            if (std::abs(std::remainder(P.z - 0.10, 0.27)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}

// Il Nieuport 11 della 77ª. La mimetica a riccioli e il numero sul fianco sono quelli del Ni.1625 fotografato ad Aiello; il cofano tricolore si legge, in bianco e nero, sull'aereo di Ancillotto.
// Le tinte vere non le dice nessuno: verde e bruno sulla tela ingiallita sono una stima, come la matricola [dossier 33]
Tinta ricciolo_nieuport(double x, double y) {
    Tinta t;
    t.r = OCRA, t.lucido = 0.14, t.alb = 0.08 + 0.08 * (trama(x * 0.9, y * 0.8, 901, 3) - 0.5);
    const double c = 0.34;                                        // pennellate larghe un palmo, a virgola, mai due uguali
    const int i0 = static_cast<int>(std::floor(x / c)), j0 = static_cast<int>(std::floor(y / c));
    double alto = -1;
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i) {
            const int a = i0 + i, b = j0 + j;
            const double k = grana(a, b, 907), px = (a + 0.15 + 0.7 * grana(a, b, 901)) * c, py = (b + 0.15 + 0.7 * grana(a, b, 902)) * c;
            const double g = 2 * PI * grana(a, b, 903), verso = grana(a, b, 904) > 0.5 ? 1 : -1, dx = x - px, dy = (y - py) * verso, giro = std::remainder(std::atan2(dy, dx) - g, 2 * PI);
            const double r = std::hypot(dx, dy) / c, spira = 0.44 + 0.10 * giro, largo = 0.17 * std::sqrt(std::max(0.0, 1 - std::pow(giro / 2.5, 2))) * (0.75 + 0.5 * grana(a, b, 905));      // si apre come una chiocciola e finisce a punta
            const double d = std::abs(r - spira) + 0.05 * (trama(x * 14, y * 14, 906, 2) - 0.5);
            if (d > largo || k < alto) continue;
            alto = k, t.r = k < 0.58 ? OLIVA : TERRA, t.alb = (k < 0.58 ? 0.02 : 0.00) + 0.05 * std::sin((r - spira) * 90) - (d > largo * 0.86 ? 0.04 : 0.0);      // le setole
        }
    return t;
}
bool tinta_nieuport(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto tela = [&](double u, double v) { t.r = OCRA, t.lucido = 0.16, t.alb = 0.20 + 0.09 * (trama(u * 0.9, v * 0.8, 911, 3) - 0.5) + 0.05 * (trama(u * 7, v * 7, 912, 2) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.055) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.08;
    };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.20; };
    auto nudo = [&](double u, double v) { t.r = METALLO, t.lucido = 0.45, t.alb = 0.04 + 0.12 * (trama(u * 7, v * 7, 913, 2) - 0.5); };
    auto smalto = [&](Rampa r, double alb) { t.r = r, t.lucido = 0.30, t.alb = alb + 0.05 * (trama(P.x * 6, P.y * 6 + P.z * 6, 914, 2) - 0.5); };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - a.indietro(y) - P.x) / a.corda;
            if (sotto) tela(P.x + 5, P.y), t.passa = 0.28, t.lucido = 0.05;
            else t = ricciolo_nieuport(P.x + (alta ? 0 : 7), P.y);
            if (sotto && !alta && y > 1.55) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.04;      // il tricolore sotto l'ala bassa: rosso a sinistra, verde a destra
            else if (sotto && !alta && y > 0.55) t.r = BIANCO, t.alb = -0.02;
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (!sotto && y < 0.55 && c > 0.25) t.alb -= 0.13 * liscio(0.55, 0.2, y) * trama(P.x * 1.6, P.y * 8, 915, 2);      // l'olio
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.30) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.14) return t.r = CUOIO, t.alb = -0.02 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
            const double dietro = misto(0.655, 0.475, std::clamp((P.z + 0.36) / 0.80, 0.0, 1.0));      // la guancia di lamiera finisce in obliquo, larga in alto [M]
            if (P.x > dietro) {
                nudo(P.x, P.z + P.y), riga(P.x - dietro - 0.004, 0.006);
                if (q.mpp < 0.010 && std::abs(P.x - dietro - 0.018) < 0.005 && std::abs(std::remainder(P.z, 0.06)) < 0.005) t.alb -= 0.20;
                t.alb -= 0.24 * liscio(0.42, 0.72, trama(P.x * 1.5, P.z * 7, 916, 3));
                return true;
            }
            if (P.x > -0.16 && P.z > 0.34 && !fianco) {              // il dorso davanti al pilota: lamiera sopra il serbatoio
                nudo(P.x + 3, P.y), riga(P.x - 0.18, 0.005), riga(std::abs(P.y) - 0.27, 0.005);
                return true;
            }
            if (P.z < -0.05 && !fianco && q.N.z < 0) tela(P.x + 2, P.y);
            else t = ricciolo_nieuport(P.x + 11, fianco ? P.z + (sinistro ? 0.0 : 4.3) : P.y + 8.6);
            const double lungo_ = std::clamp((-0.10 - P.x) / 3.4, 0.0, 1.0), alto = misto(0.385, 0.245, lungo_), basso = misto(-0.375, 0.045, std::pow(lungo_, 0.9));
            for (double z0 : {alto, basso}) if (fianco && q.mpp < 0.04 && std::abs(P.z - z0) < std::max(0.008, fine)) t.alb += 0.07;      // i correnti che tendono la tela
            if (fianco && P.x > -0.72 && q.mpp < 0.012) {             // il telo del fianco è allacciato, come una scarpa
                if (const double d = P.z - alto + 0.030; std::abs(d) < 0.013) {
                    if (std::abs(std::abs(std::remainder(P.x, 0.036)) / 0.018 * 0.026 - 0.013 - d) < std::max(0.0025, 0.6 * q.mpp)) t.r = BIANCO, t.alb = -0.05;
                    else t.alb -= 0.10;
                }
            }
            if (fianco) riga(P.x + 0.72, 0.006);
            if (const double w = std::max(std::abs(P.x - 0.24) / 0.145, std::abs(P.z - 0.09) / 0.135); fianco && w < 1 && !(w > 0.99)) if (w > 1 - std::max(0.03, 5 * q.mpp)) t.alb -= 0.16;      // lo sportello per arrivare al serbatoio [M]
            if (const double x = P.x + 1.62, z = P.z - 0.075, r = std::hypot(x, z) / 0.225; !q.altrui && fianco && r < 1) {      // il cuore della squadriglia
                smalto(BIANCO, -0.04);
                if (cuore(x / 0.180, z / 0.180)) smalto(ROSSO, -0.12);
            }
            if (fianco && !q.altrui) {
                const double u = sinistro ? -P.x : P.x, h = 0.120, u0 = sinistro ? 0.80 : -0.80 - 3.4 * h;
                if (scritta("1650", (u - u0) / h, (P.z - 0.02) / h)) t.r = BIANCO, t.alb = 0.0;
            }
            if (P.x > -1.5) t.alb -= 0.16 * liscio(-1.5, 0.3, P.x) * trama(P.x * 1.4, P.z * 8, 917, 3) * (P.z < 0.1 ? 1.0 : 0.5);      // il ricino vola via da sotto il cofano, che lì è aperto
            return true;
        }
        case Mat::cofano: {
            if (q.p->tipo == Tipo::arma) return t.r = METALLO, t.alb = -0.18, t.lucido = 0.4, true;
            if (P.x < 0.60) {                                         // il cupolino
                nudo(P.x + 9, P.y);
                if (P.x < -0.090) t.alb -= 0.20;
                return true;
            }
            const double g = std::atan2(P.y, P.z - 0.02);             // zero in cima; a sinistra è positivo
            if (std::abs(g) < 0.62) smalto(BIANCO, -0.03); else g > 0 ? smalto(ROSSO, -0.08) : smalto(VERDE, -0.04);
            if (P.x > 1.085) nudo(P.x, g);                            // il labbro resta di metallo, consumato
            riga(P.x - 0.70, 0.005);
            if (q.mpp < 0.012 && std::abs(P.x - 0.715) < 0.005 && std::abs(std::remainder(g, 0.13)) < 0.012) t.alb -= 0.22;
            t.alb -= 0.24 * liscio(0.46, 0.74, trama(g * 3, P.x * 3, 918, 3)) * (P.z < 0.0 ? 1.0 : 0.35);
            return true;
        }
        case Mat::legno:
            if (q.p->tipo != Tipo::montante) return false;
            t.r = COMPENSATO, t.lucido = 0.36, t.alb = 0.04 + 0.12 * (trama(P.x * 34 + P.y * 9, P.z * 4, 919, 3) - 0.5);
            if (std::abs(std::remainder(P.z - 0.05, 0.30)) < std::max(0.022, fine) && q.mpp < 0.03) t.r = TELA, t.alb = 0.02 + (std::remainder(P.z, 0.008) > 0 ? 0.05 : 0.0);       // le fasciature di nastro incollato: non si fora il legno
            return true;
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            tela(P.x, P.z);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            t.alb -= 0.12 * liscio(0.18, 0.26, r) * trama(P.x * 7, P.z * 7, 920, 2);      // fango
            return true;
        }
        case Mat::coda: {
            const bool sopra = q.N.z > 0;
            if (sopra) t = ricciolo_nieuport(P.x + 21, P.y); else tela(P.x + 9, P.y), t.passa = 0.28;
            centine(P.y, 0.27, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt + 0.143 - P.x) / (s.coda.corda_timone + 0.143);
            smalto(u < 0.36 ? VERDE : u < 0.68 ? BIANCO : ROSSO, 0.0), t.lucido = 0.16;
            for (double z : {0.16, 0.30, 0.46, 0.62, 0.78}) if (std::abs(P.z - z) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.08;
            return true;
        }
        default: return false;
    }
}

// Il Pomilio PE della 23ª Squadriglia, estate 1918: grandi chiazze brune, ocra e verdi su tutti i dorsi, muso bruno, il 23 bianco e stretto davanti alla coccarda orlata di bianco, timone tricolore,
// rovesci color tela. La disposizione viene dal profilo e dalla fotografia; che le tinte fossero queste lo suppone chi l'ha disegnato, e noi con lui [S; dossier 40]
bool cifre_23(double u, double z) {              // metri: u da sinistra, z dal piede; alte 78 centimetri, larghe 25, il tratto di otto [M]
    static const auto PEZZI = [] {
        std::vector<std::array<double, 4>> r;
        auto arco = [&](double cx, double cz, double rx, double rz, double g0, double g1) {
            for (int i = 0; i < 14; ++i) { const double a = (g0 + (g1 - g0) * i / 14) * GRADI, b = (g0 + (g1 - g0) * (i + 1) / 14) * GRADI; r.push_back({cx + rx * std::cos(a), cz + rz * std::sin(a), cx + rx * std::cos(b), cz + rz * std::sin(b)}); }
        };
        arco(0.125, 0.605, 0.085, 0.135, 185, -22), r.push_back({0.204, 0.555, 0.045, 0.060}), r.push_back({0.045, 0.040, 0.215, 0.040});
        arco(0.425, 0.605, 0.085, 0.135, 180, -90), arco(0.425, 0.255, 0.085, 0.215, 90, -180);
        return r;
    }();
    for (const auto& s : PEZZI) {
        const double dx = s[2] - s[0], dz = s[3] - s[1], k = std::clamp(((u - s[0]) * dx + (z - s[1]) * dz) / (dx * dx + dz * dz), 0.0, 1.0);
        if (std::hypot(u - s[0] - k * dx, z - s[1] - k * dz) < 0.040) return true;
    }
    return false;
}
bool tinta_pomilio(const Pezza& q, const Scheda& s, Tinta& t) {
    const V3& P = q.P;
    const double fine = 0.4 * q.mpp;
    auto vernice = [&](int quale, double u, double v) {      // 0 bruno, 1 ocra, 2 verde
        t.r = quale == 0 ? CUOIO : quale == 1 ? OCRA : OLIVA, t.lucido = 0.20;
        t.alb = (quale == 0 ? -0.10 : quale == 1 ? -0.10 : -0.07) + 0.09 * (trama(u * 1.1, v * 1.1, 951, 3) - 0.5) + 0.05 * (trama(u * 9, v * 9, 952, 2) - 0.5);
    };
    auto tela = [&](double u, double v) { t.r = TELA, t.lucido = 0.10, t.alb = -0.02 + 0.08 * (trama(u * 0.9, v * 0.8, 953, 3) - 0.5); };
    auto centine = [&](double y, double passo, bool sotto) {
        if (q.mpp > 0.055) return;
        const double e = std::remainder(y, passo);
        t.alb += (sotto ? 0.035 : 0.050) * std::sin(2 * PI * e / passo) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
        if (std::abs(e) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.09 : 0.09;
    };
    auto riga = [&](double d, double largo = 0.004) { if (std::abs(d) < std::max(largo, 0.5 * q.mpp)) t.alb -= 0.18; };
    auto coccarda = [&](double r) { t.r = r > 0.92 ? BIANCO : r > 0.64 ? VERDE : r > 0.33 ? BIANCO : ROSSO, t.alb = t.alb * 0.4 - (t.r.base == BIANCO.base ? 0.03 : 0.0), t.passa *= 0.4; };
    auto chiazze = [&](double x, double y, int seme) {       // sulle ali non c'è un disegno da copiare: chiazze grandi come quelle dei fianchi
        const double a = trama(x * 0.75, y * 0.80, 960 + seme, 2), b = trama(x * 0.70 + 9, y * 0.75, 964 + seme, 2);
        vernice(a > 0.56 ? 0 : b > 0.50 ? 1 : 2, x, y);
    };
    auto fianco_ = [&](double x, double z) {                 // i confini misurati sul profilo, uno per uno
        const double onda = 0.05 * std::sin(z * 9 + 1), k = std::clamp((z + 0.6) / 1.3, 0.0, 1.0);
        if (x > 0.02 + 0.22 * std::sin(PI * k * 1.2 + 0.5) - 0.30 * liscio(0.10, 0.36, z) * liscio(0.62, 0.36, z)) return 0;
        if (x > misto(-0.55, -1.02, k) + onda) return 1;
        if (x > misto(-1.45, -2.25, k) + onda) return 2;
        if (x > -2.98 + onda) return 1;
        if (x > -3.72 + onda) return 2;
        return x < -4.66 && z > 0.02 + 0.10 * std::sin(x * 3) ? 1 : 0;
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) tela(P.x + 5, P.y), t.passa = 0.28, t.lucido = 0.05; else chiazze(P.x + (alta ? 0 : 13), P.y, alta ? 0 : 1);
            if (sotto && !alta && y > 3.1) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.04;      // rosso a sinistra, verde a destra
            else if (sotto && !alta && y > 1.6) t.r = BIANCO, t.alb = -0.03;
            centine(P.y, a.centina(), sotto);
            for (double g : a.longheroni) if (std::abs(c - g) * a.corda < std::max(0.012, fine) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            if (const double r = std::hypot(P.x - (a.x_attacco - 0.48 * a.corda), y - 4.55) / 0.64; alta && !sotto && r < 1) coccarda(r);
            if (alta && !sotto && y > 3.3 && y < 3.37 && c > 0.70) t.alb -= 0.06;
            if (P.y < -0.35 && P.y > -1.5 && (alta == sotto)) t.alb -= 0.16 * liscio(1.5, 0.6, y) * trama(P.x * 1.5, P.y * 8, 955, 2);      // il fumo dei tronchetti, a destra
            if (!sotto && !alta && y < 0.8 && c > 0.1) t.alb -= 0.09 * trama(P.x * 2, P.y * 9, 5, 2);
            return true;
        }
        case Mat::fusoliera: {
            if (P.z > 0.40 && q.N.z > -0.2) {
                const double e = apertura(s, P.x, P.y);
                if (e < 1) return t.buco = true;
                if (e < 1.10) return t.r = CUOIO, t.alb = -0.16 + 0.05 * std::sin(P.x * 60 + P.y * 40), true;
            }
            const bool fianco = std::abs(q.N.y) > 0.5, sinistro = P.y > 0;
            if (q.N.z < -0.6 && P.x > -4.1) tela(P.x + 3, P.y), t.alb -= 0.05; else vernice(fianco_(P.x, P.z), P.x, P.z + P.y);
            if (P.x < 0.24) {          // compensato: i fogli si accostano, coi chiodini
                for (double x : {-1.37, -2.76, -4.16}) {
                    riga(P.x - x, 0.005);
                    if (q.mpp < 0.012 && std::abs(std::abs(P.x - x) - 0.020) < 0.005 && std::abs(std::remainder(P.z + P.y, 0.055)) < 0.006) t.alb -= 0.13;
                }
                const double lungo_ = std::clamp((-1.4 - P.x) / 4.6, 0.0, 1.0);
                if (fianco && std::abs(P.z - misto(0.385, 0.345, lungo_)) < std::max(0.008, fine)) t.alb += 0.07;
            }
            if (P.z < 0 && std::abs(P.x - 0.24) < std::max(0.006, fine)) t.alb -= 0.16;
            if (fianco && !q.altrui) {
                const double u = sinistro ? -P.x : P.x, u0 = sinistro ? 1.36 : -1.91;
                if (cifre_23(u - u0, P.z + 0.45)) t.r = BIANCO, t.alb = -0.03;
            }
            if (const double r = std::hypot(P.x + 2.53, P.z - 0.00) / 0.375; fianco && r < 1) coccarda(r);
            if (fianco) {              // le staffe per salire: due mezze lune
                for (const auto& [x, z] : {std::pair{-1.21, 0.02}, std::pair{-2.13, -0.37}}) if (const double e = std::hypot(P.x - x, P.z - z); P.z > z - 0.012 && e < 0.10) { t.alb -= e > 0.085 || P.z < z ? 0.0 : 0.22; riga(e - 0.095, 0.005); }
            }
            if (q.N.z < -0.6) {        // sotto: due finestre tonde per guardare giù e la botola della macchina fotografica [M]
                const double e = std::hypot(P.x + 1.29, std::abs(P.y) - 0.28);
                if (e < 0.085) t.r = GRIGIOAZZURRO, t.alb = -0.12, t.lucido = 0.6;
                riga(e - 0.095, 0.006), riga(std::max(std::abs(P.x + 1.88) / 0.17, std::abs(P.y) / 0.24) * 0.17 - 0.17, 0.005);
            }
            if (P.y < 0 && P.x > -1.6 && P.z > 0.1) t.alb -= 0.14 * liscio(-1.6, 0.3, P.x) * trama(P.x * 1.5, P.z * 8, 956, 3);
            return true;
        }
        case Mat::cofano: {
            const Tipo k = q.p->tipo;
            if (k == Tipo::arma) return t.r = METALLO, t.alb = -0.20, t.lucido = 0.4, true;
            if (k == Tipo::serbatoio) return t.r = METALLO, t.alb = -0.02 + 0.10 * (trama(P.x * 8, P.y * 8, 957, 2) - 0.5), t.lucido = 0.42, true;
            if (k == Tipo::radiatore) return t.r = OCRA, t.alb = -0.16 + 0.08 * (trama(P.x * 8, P.z * 8 + P.y * 5, 958, 2) - 0.5), t.lucido = 0.45, true;
            const bool fianco = std::abs(q.N.y) > 0.5;
            vernice(0, P.x, P.z + P.y), t.lucido = 0.34;
            if (trama(P.x * 7 + 5, P.z * 7 + P.y * 5, 959, 3) > 0.80) t.r = METALLO, t.alb = -0.14;
            riga(P.x - 1.70, 0.005);
            if (fianco && std::abs(P.z - 0.37) < std::max(0.006, fine)) t.alb -= 0.16;
            if (fianco && std::abs(P.z - misto(0.13, 0.30, std::clamp((1.8 - P.x) / 1.6, 0.0, 1.0))) < std::max(0.006, fine)) t.alb -= 0.18;      // la cerniera, che sale verso dietro
            if (fianco && P.z < -0.02 && P.z > -0.39 && P.x < 1.66 && P.x > 0.40) {       // sette feritoie a persiana, piegate in fuori [M]
                const double e = std::remainder(P.x - 1.61 - 0.06 * (P.z + 0.2), 0.195);
                if (std::abs(e) < 0.030) t.alb += e > 0 ? 0.08 : -0.30;
            }
            if (P.z > 0.18 && P.z < 0.36 && fianco && P.x > 1.30 && P.x < 1.68 && std::abs(std::remainder(P.z - 0.27, 0.085)) < 0.028 && std::remainder(P.x, 0.048) > 0.004) t.alb -= 0.24;      // due file di fessure
            if (P.z > 0.42 && P.z < 0.54 && P.y > 0 && P.x < 1.66 && std::abs(std::remainder(P.x - 1.60, 0.217)) < 0.045) t.r = NERO, t.alb = -0.05;       // e i fori a sinistra, uno per cilindro
            if (P.z > 0.70 && std::abs(P.y) < std::max(0.006, fine)) t.alb -= 0.2;
            t.alb -= 0.22 * liscio(0.45, 0.75, trama(P.x * 1.6, P.z * 7, 961, 3)) * (P.y < 0 ? 1.3 : 0.7);
            return true;
        }
        case Mat::cilindro: return t.r = METALLO, t.lucido = 0.5, t.alb = -0.04 + 0.12 * (trama(P.x * 9, P.z * 12, 91, 2) - 0.5), true;
        case Mat::legno: case Mat::metallo: {
            const Tipo k = q.p->tipo;
            if (k != Tipo::montante && k != Tipo::cabana && k != Tipo::gamba && k != Tipo::stabilizzatore) return false;
            t.r = GRIGIOAZZURRO, t.lucido = 0.30, t.alb = -0.05 + 0.07 * (trama(P.x * 20, P.z * 5, 962, 2) - 0.5);      // tutti i montanti grigi
            if (std::abs(std::remainder(P.z - 0.05, 0.42)) < std::max(0.010, fine) && q.mpp < 0.02) t.alb -= 0.14;
            return true;
        }
        case Mat::disco: {
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            tela(P.x, P.z), t.alb += 0.02;
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.12;
            t.alb -= 0.13 * liscio(0.18, 0.28, r) * trama(P.x * 7, P.z * 7, 963, 2);
            return true;
        }
        case Mat::coda: {
            if (q.p->tipo == Tipo::deriva) { vernice(2, P.x, P.z); if (std::abs(P.x + 5.44) < std::max(0.006, fine)) t.alb += 0.07; return true; }
            const bool sopra = q.N.z > 0;
            if (sopra) chiazze(P.x + 31, P.y, 2); else tela(P.x + 9, P.y), t.passa = 0.28;
            centine(P.y, 0.225, !sopra);
            return true;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = xt - P.x;
            t.r = u < 0.27 ? VERDE : u < 0.56 ? BIANCO : ROSSO, t.lucido = 0.16, t.alb = (t.r.base == BIANCO.base ? -0.05 : -0.02) + 0.05 * (trama(P.x * 5, P.z * 5, 965, 2) - 0.5);
            for (int k = 1; k < 6; ++k) if (std::abs(P.z - 0.02 - 0.19 * k * (1 + 0.12 * u)) < std::max(0.007, fine) && q.mpp < 0.04) t.alb -= 0.07;
            return true;
        }
        default: return false;
    }
}

#include "tinta_sva.inc"
#include "tinta_albatros5.inc"
#include "tinta_dfw.inc"
#include "tinta_sia.inc"
#include "tinta_sp3.inc"
#include "tinta_nieuport27.inc"
#include "tinta_bristol.inc"
#include "tinta_aeg.inc"
#include "tinta_gotha.inc"
#include "tinta_voisin.inc"
#include "tinta_m5.inc"
#include "tinta_ku.inc"

Tinta tinta(const Pezza& q, const Scheda& s, Livrea come) {
    const V3& P = q.P;
    Tinta t;
    if (come == Livrea::albatros5) {
        if (tinta_albatros5(q, s, t)) return t;
    } else if (come == Livrea::dfw) {
        if (tinta_dfw(q, s, t)) return t;
    } else if (come == Livrea::aeg) {
        if (tinta_aeg(q, s, t)) return t;
    } else if (come == Livrea::gotha) {
        if (tinta_gotha(q, s, t)) return t;
    } else if (come == Livrea::voisin) {
        if (tinta_voisin(q, s, t)) return t;
    } else if (come == Livrea::scafo) {
        if (tinta_m5(q, s, t)) return t;
    } else if (come == Livrea::marina_ku) {
        if (tinta_ku(q, s, t)) return t;
    } else if (come == Livrea::sia) {
        if (tinta_sia(q, s, t)) return t;
    } else if (come == Livrea::sp3) {
        if (tinta_sp3(q, s, t)) return t;
    } else if (come == Livrea::aviatik) {
        if (tinta_aviatik(q, s, t)) return t;
    } else if (come == Livrea::ufag) {
        if (tinta_ufag(q, s, t)) return t;
    } else if (come == Livrea::phonix || come == Livrea::phonix_due) {
        if (tinta_phonix(q, s, t)) return t;
    } else if (come == Livrea::phonix_c) {
        if (tinta_phonix_c(q, s, t)) return t;
    } else if (come == Livrea::spad) {
        if (tinta_spad(q, s, t)) return t;
    } else if (come == Livrea::spad_91) {
        if (tinta_spad13(q, s, t)) return t;
    } else if (come == Livrea::nieuport) {
        if (tinta_nieuport(q, s, t)) return t;
    } else if (come == Livrea::nieuport27) {
        if (tinta_nieuport27(q, s, t)) return t;
    } else if (come == Livrea::pomilio) {
        if (tinta_pomilio(q, s, t)) return t;
    } else if (come == Livrea::sva) {
        if (tinta_sva(q, s, t)) return t;
    } else if (come == Livrea::camel || come == Livrea::re8 || come == Livrea::bristol) {
        if (come == Livrea::re8 ? tinta_re8(q, s, t) : come == Livrea::bristol ? tinta_bristol(q, s, t) : tinta_camel(q, s, t)) {
            if (t.r.base == OCRA.base && t.alb < -0.15) t.scala = 0.56, t.alb = -0.04 + (t.alb + 0.38) / 0.56;      // una vernice scura rende meno luce, non ne toglie una quota fissa: così in ombra si leggono ancora centine e cuciture
            return t;
        }
    } else if (come >= Livrea::caproni) {
        if (tinta_caproni(q, s, come == Livrea::caproni_notte, t)) return t;
    } else if (come >= Livrea::saml && tinta_biposto(q, s, come == Livrea::saml, come == Livrea::brandenburg_notte, t)) return t;
    const bool macchi = come == Livrea::hanriot || come == Livrea::saml || come == Livrea::spad || come == Livrea::spad_91 || come == Livrea::camel || come == Livrea::nieuport || come == Livrea::nieuport27 || come == Livrea::pomilio || come == Livrea::re8 || come == Livrea::bristol || come == Livrea::sva || come == Livrea::sia || come == Livrea::voisin || come == Livrea::scafo;
    auto tela_ = [&](double y, bool sotto) {   // centine sotto la tela
        const double f = std::remainder(y, 0.32), passo_ = 0.32;
        if (q.mpp < 0.055) {
            t.alb += (sotto ? 0.035 : 0.055) * std::sin(2 * PI * f / passo_) * (1 - 0.4 * liscio(0.02, 0.05, q.mpp));
            if (std::abs(f) < std::max(0.010, 0.45 * q.mpp)) t.alb += sotto ? -0.10 : 0.09;
        }
    };
    switch (q.m) {
        case Mat::ala_sopra: case Mat::ala_sotto: {
            const bool alta = q.p->piano > 0, sotto = q.m == Mat::ala_sotto;
            const auto& a = alta ? s.superiore : s.inferiore;
            const double y = std::abs(P.y), c = (a.x_attacco - P.x) / a.corda;
            if (sotto) t.r = TELA, t.passa = 0.30;
            else t = macchi ? mimetica_macchi(P.x, P.y) : mimetica_oeffag(P.x, P.y);
            if (macchi && sotto && !alta && y > 1.35) t.r = P.y > 0 ? ROSSO : VERDE, t.alb = 0.05;   // tricolore sotto l'ala [S: lati da verificare]
            tela_(P.y, sotto);
            for (double f : a.longheroni)
                if (std::abs(c - f) * a.corda < std::max(0.012, 0.4 * q.mpp) && q.mpp < 0.05) t.alb += sotto ? -0.07 : 0.03;
            const double dx = P.x - (a.x_attacco - 0.50 * a.corda), dy = y - (a.semiapertura - 0.95);
            if (macchi) {
                const double r = std::hypot(dx, dy) / 0.50;
                if ((alta && !sotto) && r < 1) t.r = r > 0.68 ? ROSSO : r > 0.36 ? BIANCO : VERDE, t.alb *= 0.6;
            } else if (alta != sotto) {
                const double l = alta ? 0.60 : 0.42;
                if (std::max(std::abs(dx), std::abs(dy)) < l * 1.12) t.r = BIANCO, t.alb *= 0.6;
                if (patente(dx / l, dy / l)) t.r = NERO, t.alb = t.alb * 0.6 + 0.12;
            }
            if (!sotto && y < 0.7 && c > 0.2) t.alb -= 0.10 * trama(P.x * 2, P.y * 9, 5, 2);   // olio e fumo dal motore
            break;
        }
        case Mat::fusoliera: {
            const auto& f = s.fusoliera;
            const double xa = P.x - (f.x_abitacolo - 0.52);
            if (bocca(s, P)) {
                t.buco = true;
                return t;
            }
            if (xa * xa / (0.52 * 0.52) + P.y * P.y / (0.325 * 0.325) < 1 && P.z > 0.30) {   // bordo imbottito
                t.r = CUOIO, t.alb = 0.05;
                return t;
            }
            if (macchi) {
                if (P.x > 0.62) {
                    t.r = METALLO, t.lucido = 0.35, t.alb = 0.06;
                    if (q.mpp < 0.012) {   // la lamiera damascata a occhi di pernice, come sull'esemplare di Vigna di Valle [F20]: dischi spazzolati che si sovrappongono
                        const double L = 0.024, giu = std::abs(P.y) > std::abs(P.z - 0.1) ? P.z : P.y;
                        const double fila = std::floor(giu / (L * 0.55)), cx = P.x / L + 0.5 * std::fmod(std::abs(fila), 2.0), a = (cx - std::floor(cx) - 0.5) * L, b = giu - (fila + 0.5) * L * 0.55;
                        const double d = std::hypot(a, b) / (L * 0.56), g = std::atan2(b, a);
                        t.alb += std::clamp(1.5 - q.mpp / 0.008, 0.0, 1.0) * (d < 0.92 ? 0.13 * std::cos(2 * g - 0.9) : -0.12);
                    }
                    if (std::abs(std::abs(P.z - 0.02) - 0.36) < std::max(0.005, 0.4 * q.mpp) || (q.mpp < 0.006 && std::hypot(std::remainder(P.x, 0.05), std::abs(P.z - 0.02) - 0.345) < 0.005)) t.alb -= 0.20;   // giunto e viti del pannello
                    if (std::abs(P.x - 0.62) < std::max(0.012, 0.5 * q.mpp)) t.alb = -0.25;
                    t.alb -= 0.22 * liscio(0.45, 0.75, trama(P.x * 1.5, P.z * 7, 77, 3));
                } else {
                    t = mimetica_macchi(P.x * 1.15 + 9, P.z * 1.15 + P.y);
                    if (P.z < -0.30) t.r = TELA;
                    if (std::abs(std::remainder(P.x + 0.1, 0.45)) < std::max(0.009, 0.4 * q.mpp) && q.mpp < 0.04) t.alb -= 0.09;
                }
            } else {
                t.r = COMPENSATO, t.lucido = 0.30;
                t.alb = 0.13 * (trama(P.x * 1.6, P.z * 24 + P.y * 24, 41, 3) - 0.5);
                const double g = std::remainder(P.x - 0.15, 0.92);
                if (std::abs(g) < std::max(0.007, 0.5 * q.mpp)) t.alb -= 0.17;
                else if (std::abs(std::abs(g) - 0.035) < 0.010 && std::remainder(P.z + P.y, 0.06) > 0 && q.mpp < 0.014) t.alb -= 0.10;   // chiodini
                t.alb += 0.05 * (grana(static_cast<int>(std::floor((P.x - 0.15) / 0.92 + 0.5)), 3, 9) - 0.5);
                if (std::abs(P.z - 0.02) < std::max(0.006, 0.4 * q.mpp) && P.x > -3.6) t.alb -= 0.12;
                if (P.x > -0.2) t.alb -= 0.16 * liscio(0.5, 0.8, trama(P.x * 1.2, P.z * 6, 71, 3));
            }
            break;
        }
        case Mat::cofano:
            t.r = METALLO, t.lucido = 0.5;
            if (macchi) {
                t.alb = 0.06 + 0.05 * std::sin(P.y * 95) * std::sin(P.z * 95);
                t.alb -= 0.30 * liscio(0.42, 0.72, trama(std::atan2(P.z, P.y) * 3, P.x * 3, 55, 3)) * (P.z < 0.1 ? 1.0 : 0.4);
            } else {
                if (q.p->tipo == Tipo::radiatore) {   // la lamiera sopra il radiatore
                    t.alb = 0.10, t.lucido = 0.35;
                    break;
                }
                // muso e pannelli in lamiera d'alluminio al naturale, maculata dalla spazzola [F25]
                t.r = METALLO, t.lucido = 0.30, t.alb = -0.07 + 0.22 * (trama(P.x * 9 + 3, P.z * 9 + P.y * 9, 141, 2) - 0.5);
                if (std::abs(std::remainder(P.x, 0.40)) < std::max(0.006, 0.5 * q.mpp)) t.alb -= 0.2;
                if (P.x < 1.9 && P.x > 1.25 && P.z > -0.12 && P.z < 0.10 && std::remainder(P.x, 0.055) > 0.008) t.alb -= 0.22;   // feritoie
            }
            break;
        case Mat::ogiva: t.r = METALLO, t.alb = -0.05 + 0.20 * (trama(P.x * 9, std::atan2(P.z, P.y) * 3, 143, 2) - 0.5), t.lucido = 0.50; break;
        case Mat::metallo:
            t.r = METALLO, t.lucido = 0.4, t.alb = -0.12;
            if (q.p->tipo == Tipo::cabana || q.p->tipo == Tipo::gamba) {
                if (macchi) t.alb = 0.10;                      // tubi verniciati d'alluminio [F20]
                else t.r = NERO, t.alb = 0.10, t.lucido = 0.5;   // montanti neri [F18]
            }
            if (q.mpp < 0.006) {       // tubi vicini all'occhio: vernice consumata, colature, una fascetta
                const double v = trama(P.z * 5 + P.y * 2, (P.x + P.y) * 26, 121, 3);
                t.alb += 0.20 * (v - 0.5) + (v > 0.66 ? 0.14 : 0.0);
                if ((q.p->tipo == Tipo::cabana || q.p->tipo == Tipo::gamba) && std::abs(std::remainder(P.z, 0.23)) < 0.006) t.alb = 0.10, t.r = OCRA;
            }
            break;
        case Mat::radiatore:
            t.r = METALLO, t.alb = -0.24 + (std::remainder(P.x + P.z, 0.03) > 0 && q.mpp < 0.02 ? 0.08 : 0.0);
            if (q.p->tipo == Tipo::radiatore) {   // il nido d'ape: tubetti d'ottone in file sfalsate; allontanandosi i fori si confondono e resta la loro tinta media
                const double a = (std::abs(q.N.x) > 0.5 ? P.y : P.x) / 0.013, b = (std::abs(q.N.z) > 0.7 ? P.y : P.z) / 0.011, fila = std::floor(b), c = a - std::floor(a + 0.5 * std::fmod(std::abs(fila), 2.0)) + 0.5 * std::fmod(std::abs(fila), 2.0) - 0.5, d = std::hypot(c, b - fila - 0.5);
                t.r = OCRA, t.alb = misto(d < 0.34 ? -0.40 : d < 0.46 ? 0.16 : -0.10, -0.15, liscio(0.0034, 0.0062, q.mpp));
            } else if (q.mpp < 0.006) t.alb += 0.16 * (trama(P.x * 9, std::atan2(P.y, P.z) * 6, 123, 3) - 0.5), t.r = trama(P.x * 4, P.z * 5, 125, 2) > 0.56 ? TERRA : METALLO;   // lo scarico arrugginisce
            break;
        case Mat::vetro: {   // celluloide: la cornice, un riflesso di sbieco, il resto è aria
            const double xb = s.fusoliera.x_abitacolo + 0.02, k = (P.z - s.z_vetro()) / 0.20, u = std::abs(P.y) / 0.17, b = std::max(0.028, 1.3 * q.mpp / 0.17);
            if (!macchi) {             // l'Oeffag: un arco di tubo, celluloide tesa dentro [F18]
                const double e = std::hypot(u, std::max(0.0, k - 0.05) / 0.95);
                if (e > 1) t.buco = true;
                else if (e > 1 - 1.5 * b || k < b) t.r = METALLO, t.alb = -0.14, t.lucido = 0.5;
                else if (std::abs(std::remainder(P.y * 2.2 + k * 0.5, 0.55) - 0.10) < 0.014) t.r = NUBE, t.alb = 0.25, t.passa = 0.3, t.buco = std::fmod(P.y * 900 + P.z * 700, 2.0) > 0.45;
                else t.buco = true;
                break;
            }
            if (u > 1 - b || k > 1 - b || k < b * 0.8) t.r = METALLO, t.alb = 0.05, t.lucido = 0.4;
            else if (std::abs(std::remainder(P.y * 2.2 + (xb - P.x) * 3 + P.z, 0.55) - 0.10) < 0.018) t.r = NUBE, t.alb = 0.25, t.passa = 0.3, t.buco = std::fmod(P.y * 900 + P.z * 700, 2.0) > 0.45;
            else t.buco = true;
            break;
        }
        case Mat::persiana: t.r = METALLO, t.lucido = 0.4; break;
        case Mat::arma: t.r = METALLO, t.alb = -0.32, t.lucido = 0.5; break;
        case Mat::cilindro: {
            const double g = s.motore.rotativo ? std::hypot(P.y, P.z - 0.02) : P.z;
            t.r = METALLO, t.lucido = 0.3, t.alb = -0.16 + (q.mpp < 0.012 ? (std::remainder(g, 0.024) > 0 ? 0.10 : -0.12) : 0.0);
            break;
        }
        case Mat::legno:
            if (!macchi && q.p->tipo == Tipo::montante) {       // sull'Oeffag anche i montanti d'ala sono neri [F18]
                t.r = NERO, t.alb = 0.10 + 0.05 * (trama(P.x * 30, P.z * 6, 3, 2) - 0.5), t.lucido = 0.45;
                break;
            }
            t.r = LEGNO, t.alb = 0.10 * (trama(P.x * 30 + P.y * 3, P.z * 6, 3, 2) - 0.5); break;
        case Mat::scheletro:           // le ordinate si interrompono dove siedono gli uomini
            if (P.z < 0.95 && bocca(s, P)) return t.buco = true, t;
            t.r = LEGNO, t.alb = 0.04 * std::sin(P.x * 60); break;
        case Mat::pala: t.r = LEGNO, t.lucido = 0.4, t.alb = std::remainder(P.x * 1.0 + P.y * 0.4, 0.028) > 0 ? 0.05 : -0.07; break;
        case Mat::gomma: t.r = NERO, t.alb = 0.12; break;
        case Mat::disco: {
            t.r = macchi ? OCRA : TELA, t.alb = -0.02;
            const double r = std::hypot(P.x - s.carrello.x, P.z - s.carrello.z_asse);
            if (r < 0.05) t.r = METALLO, t.alb = -0.1;
            else if (std::abs(r - s.carrello.raggio_ruota * 0.72) < 0.008) t.alb -= 0.15;
            break;
        }
        case Mat::coda: {
            const bool vert = q.p->tipo == Tipo::deriva, sopra = q.N.z > 0;
            if (vert && !macchi) t.r = COMPENSATO, t.lucido = 0.25, t.alb = 0.12 * (trama(P.x * 3, P.z * 20, 41, 3) - 0.5);
            else if (vert) t = mimetica_macchi(P.x * 1.2, P.z * 1.2);
            else if (!sopra) t.r = TELA, t.passa = 0.30;
            else t = macchi ? mimetica_macchi(P.x + 4, P.y) : mimetica_oeffag(P.x + 4, P.y);
            if (!vert) tela_(P.y, !sopra);
            break;
        }
        case Mat::timone: {
            const double xt = s.coda.x_deriva - s.coda.corda_deriva / 2, u = (xt - P.x) / s.coda.corda_timone;
            if (macchi) t.r = u < 0.30 ? VERDE : u < 0.64 ? BIANCO : ROSSO, t.alb = 0.04;
            else {
                t.r = BIANCO;
                if (patente((u - 0.42) / 0.40, (P.z - 0.12 - s.coda.altezza * 0.52) / (0.40 * s.coda.corda_timone))) t.r = NERO, t.alb = 0.12;
            }
            if (std::abs(std::remainder(P.z, 0.22)) < std::max(0.007, 0.4 * q.mpp) && q.mpp < 0.04) t.alb -= 0.08;
            break;
        }
        case Mat::cuoio: t.r = CUOIO, t.alb = -0.02; break;
        case Mat::abito: t.r = CUOIO, t.alb = -0.10 + 0.10 * (trama(P.x * 14, P.z * 14, 6, 2) - 0.5); break;
        case Mat::sciarpa: t.r = BIANCO, t.alb = 0.04 + 0.12 * std::sin(P.z * 130 + P.y * 40); break;
        case Mat::pelle: t.r = PELLE; break;
        case Mat::testa: {
            const V3 d = P - q.p->cg;
            t.r = CUOIO, t.alb = 0.05;
            if (d.x > 0.045 && d.z < 0.035 && std::abs(d.y) < 0.065) t.r = PELLE, t.alb = 0.05;
            if (d.x > 0.030 && d.z > -0.012 && d.z < 0.042) t.r = std::abs(std::abs(d.y) - 0.038) < 0.026 ? NERO : CUOIO, t.lucido = 0.9, t.alb = 0.0;
            break;
        }
    }
    return t;
}
bool rivestito(Mat m) { return m == Mat::ala_sopra || m == Mat::ala_sotto || m == Mat::fusoliera || m == Mat::coda || m == Mat::timone; }
}  // namespace

Occhio Occhio::guarda(V3 da, V3 a, double focale, double rollio) {
    Occhio o;
    const V3 d = a - da;
    o.pos = da, o.f = focale;
    o.q = Quat::assetto(std::atan2(d.y, d.x), std::atan2(d.z, std::hypot(d.x, d.y)), rollio);
    return o;
}

Pittore::Pittore(Tela& t, const Tavolozza& p) : t_(t), z_(static_cast<std::size_t>(t.larghezza()) * static_cast<std::size_t>(t.altezza())), chi_(z_.size()), ombra_(OMBRA * OMBRA), scurito_(z_.size()), chi_t_(z_.size()) {
    for (int i = 0; i < 256; ++i)
        for (int k = 0; k < 4; ++k) scuro_[S(k)][S(i)] = static_cast<std::uint8_t>(i);
    for (const Rampa& r : TUTTE)
        for (int k = 0; k < r.gradini; ++k)
            for (int j = 1; j < 4; ++j) scuro_[S(j)][S(r.base + k)] = r.in(k - (r.gradini >= 14 ? j * 2 : r.gradini >= 10 ? j + j / 2 : j));
    cambia(p);
}

void Pittore::cambia(const Tavolozza& p) {       // foschia: verso il celeste polveroso dell'orizzonte; nube: verso il suo bianco; pioggia: verso il suo grigio
    struct Verso { std::array<std::array<std::uint8_t, 256>, 16>* t; std::uint8_t a; };
    notte_ = p.notte;
    auto acceso = [](int i) { return (i >= LUME.base && i < LUME.base + LUME.gradini) || (i >= FUOCO.base && i < FUOCO.base + FUOCO.gradini); };
    for (const Verso& w : {Verso{&nebbia_, notte_ ? GRIGIOAZZURRO.in(3) : MONTE.in(10)}, Verso{&bianca_, NUBE.in(8)}, Verso{&scura_, NUBE.in(1)}}) {
        const auto h = p.rgb(w.a);
        a_fette(256, 16, [&](int da, int a) {
            for (int i = da; i < a; ++i) {
                const auto c = p.rgb(i);
                for (int l = 0; l < 16; ++l) {
                    const double f = l / 15.0;
                    int best = i;
                    double bd = l == 0 ? -1 : 1e18;
                    for (int j = 8; j < 252 && l > 0; ++j) {
                        if (notte_ && acceso(j) && !acceso(i)) continue;      // la foschia non accende niente
                        const auto e = p.rgb(j);
                        double d = 0;
                        for (std::size_t k = 0; k < 3; ++k) {
                            const double x = c[k] + (h[k] - c[k]) * f - e[k];
                            d += x * x * (k == 1 ? 1.6 : 1.0);
                        }
                        if (d < bd) bd = d, best = j;
                    }
                    (*w.t)[S(l)][S(i)] = static_cast<std::uint8_t>(best);
                }
            }
        });
    }
}

void Pittore::comincia(const Occhio& o, V3 s) {
    o_ = o, sole_ = unita(s), prossimo_ = 1;
    std::fill(z_.begin(), z_.end(), 1e9f), std::fill(chi_.begin(), chi_.end(), std::uint16_t{0}), std::fill(scurito_.begin(), scurito_.end(), std::uint8_t{0});
}

// I fianchi dell'abitacolo dove finisce il foglio dipinto (cabina.cpp): stesse stoffe, stessi correnti, stesse misure dall'occhio
static void fianco_da_dentro(V3 P, bool austriaca, bool compensato, Tinta& c) {
    double l = 0;
    const double giu = std::clamp(-P.z / 0.78, 0.0, 1.0), luce = 0.92 - 0.34 * giu * giu;
    if (austriaca || compensato) {
        c.r = COMPENSATO, l = (austriaca && !compensato ? 0.66 : austriaca ? 0.50 : 0.62) + 0.18 * (trama(P.x * 9, P.z * 90 + (P.y > 0 ? 40 : 0), 91, 3) - 0.5);
        const double passo = !compensato ? 0.29 : austriaca ? 0.46 : 0.40, m = std::abs(std::remainder(P.x - 0.12, passo));
        if (m < 0.016) c.r = LEGNO, l = 0.80 - 12 * m;
        else if (m < 0.026) l -= 0.20;
        else if (m < 0.033 && std::abs(std::remainder(P.z, 0.029)) < 0.0035) l -= 0.28;
        for (double z : {compensato ? -0.20 : -0.30, compensato ? -0.71 : -0.60}) {
            const double d = P.z - z;
            if (std::abs(d) < 0.016) c.r = LEGNO, l = 0.76 + 10 * d;
            else if (d < 0 && d > -0.032) l -= 0.22;
        }
    } else {
        c.r = TELA, l = 0.74 + 0.10 * (trama(P.x * 120, P.z * 120, 95, 2) - 0.5) + 0.12 * (trama(P.x * 5, P.z * 6, 96, 2) - 0.5);
        const double m = std::abs(std::remainder(P.x - 0.06, 0.42)), u = std::remainder(P.x - 0.27, 0.42) / 0.21, k = (P.z + 0.46) / 0.24;
        for (double z : {-0.22, -0.70}) {
            const double d = P.z - z;
            if (std::abs(d) < 0.017) c.r = LEGNO, l = 0.86 + 12 * d;
            else if (d < 0 && d > -0.034) l -= 0.24;
        }
        if (m < 0.013 && P.z < -0.23) c.r = LEGNO, l = 0.84 - 14 * m;
        else if (m < 0.024) l -= 0.18;
        if (c.r.base == TELA.base && std::abs(k) < 0.98)
            for (double s : {-1.0, 1.0}) if (std::abs(u * s - k) * 0.15 < 0.0032) c.r = METALLO, l = 0.72;
    }
    c.lucido = 0, c.passa = 0, c.alb = std::clamp(l * luce, 0.05, 0.92) - 0.33;       // il cielo ci mette il resto
}

void Pittore::aereo(const Velivolo& v, const Modello& m, const std::vector<int>& senza) {
    {
        double x, y, z;
        const V3 c = o_.q.inversa(v.pos - o_.pos);
        if (c.x < -v.raggio()) return;
        if (o_.proietta(v.pos, x, y, z) && v.raggio() / z * o_.f < 0.7) {
            if (x >= 0 && y >= 0 && x < t_.larghezza() && y < t_.altezza()) t_.pixel(static_cast<int>(x), static_cast<int>(y), NERO.in(2));
            return;
        }
    }
    const V3 occhio_ = v.q.inversa(o_.pos - v.pos), guarda_ = v.q.inversa(o_.q.ruota({1, 0, 0}));
    const bool ci_guarda = norma(occhio_ - V3{v.scheda().fusoliera.x_abitacolo - 0.35, 0, 0.80}) < 0.40 && guarda_.x > 0.9996;      // chi vola, con la testa dritta
    const bool a_bordo = norma(occhio_ - V3{v.scheda().fusoliera.x_abitacolo - 0.35, 0, 0.80}) < 0.70 && !v.scheda().grande();       // chi guarda ci sta dentro: i fianchi li vede da un palmo
    const Livrea come = livrea_di(v.scheda());
    const Personale mio = personale_di(v.pittura);
    Insegna segno = mio.c_e ? mio.sotto : insegna_di(v.pittura);
    if (come == Livrea::nieuport27 && segno == Insegna::lupa && mio.c_e && mio.emblema >= 0) segno = Insegna::senza;      // il segno di chi vola va dov'era la lupa
    if (come == Livrea::spad_91 && segno == Insegna::niente) segno = mio.c_e && mio.emblema >= 0 ? Insegna::niente : Insegna::grifone;      // la livrea del XIII è quella della 91ª, col suo grifone
    const int tipo = come == Livrea::hanriot ? 0 : come == Livrea::oeffag ? 1 : come == Livrea::aviatik ? 6 : come == Livrea::spad ? 8 : come == Livrea::spad_91 ? 12 : come == Livrea::phonix ? 9 : come == Livrea::phonix_due ? 13 : come == Livrea::camel ? 10 : come == Livrea::nieuport ? 14 : come == Livrea::nieuport27 ? 22 : come == Livrea::sva ? 17 : come == Livrea::albatros5 ? 18 : come == Livrea::dfw ? 19 : -1;
    const bool macchi = come == Livrea::hanriot || come == Livrea::saml || come == Livrea::spad || come == Livrea::spad_91 || come == Livrea::camel || come == Livrea::nieuport || come == Livrea::nieuport27 || come == Livrea::pomilio || come == Livrea::re8 || come == Livrea::bristol || come == Livrea::sva || come == Livrea::sia || come == Livrea::voisin || come == Livrea::scafo;
    // posizioni mosse: superfici mobili, elica, stella dei cilindri
    static thread_local std::vector<Vertice> w;
    static thread_local std::vector<bool> fatto;
    w = m.v;
    fatto.assign(w.size(), false);
    auto gira = [&](Vertice& a, V3 perno, const Quat& q) { a.p = perno + q.ruota(a.p - perno), a.n = q.ruota(a.n); };
    const Quat qe = Quat::asse({0, 1, 0}, v.equilibratore * 0.40), qt = Quat::asse({0, 0, 1}, v.timone * 0.45);
    const int motori = v.quanti_motori();
    Quat qp[3];
    V3 mozzo[3];
    bool rapida[3]{};
    for (int n = 0; n < motori; ++n) qp[n] = Quat::asse({1, 0, 0}, v.fase_n(n)), mozzo[n] = v.parti[S(v.mozzo_n(n))].cg, rapida[n] = v.motore_n(n).giri > 25;
    auto suo = [&](const Parte& p) { return std::clamp(p.gruppo, 0, motori - 1); };      // di quale motore è un'elica
    const bool compensato = !macchi, grande = v.scheda().grande(), doppia = v.scheda().doppia();
    auto asse_y = [&](double y) { return grande && !doppia && std::abs(y) > 1.2 && !v.scheda().gruppi.empty() ? std::copysign(v.scheda().gruppi[0].y, y) : grande && std::abs(y) > 1.2 ? std::copysign(v.scheda().travi.y, y) : 0.0; };      // attorno a che cosa gira la pelle: la navicella, o una trave
    std::vector<const Arma*> mobile(v.parti.size(), nullptr);
    for (const auto& a : v.armi)
        if (a.mobile) mobile[S(a.parte)] = &a;
    std::vector<const Arma*> ribalta(v.parti.size(), nullptr);      // la Lewis sull'ala, mentre chi pilota le cambia il tamburo
    for (const auto& a : v.armi) if (a.cambio > 0 && a.mani > 0 && !a.inceppata) ribalta[S(a.parte)] = &a, a.nastro >= 0 ? void(ribalta[S(a.nastro)] = &a) : void();
    const Flessione flette(v);
    bool sanguinano = false;
    for (int k = 0; k < Velivolo::POSTI && ferite_viste > 0; ++k) sanguinano |= v.uomo(k).presente && v.uomo(k).colato >= 0.002;
    const bool sporca = v.olio_addosso > 0.004 || v.bagnato > 0.05;
    const double x_perno = v.scheda().inferiore.x_attacco - v.scheda().inferiore.corda * (v.scheda().inferiore.longheroni.empty() ? 0.3 : v.scheda().inferiore.longheroni[0]);
    for (const auto& t : m.t) {
        const auto& p = v.parti[S(t.parte)];
        if (!p.attiva) continue;
        for (int i : t.v) {
            if (fatto[S(i)]) continue;
            fatto[S(i)] = true;
            auto& a = w[S(i)];
            if (t.mat == Mat::persiana && v.scheda().gotha()) {      // sette stecche, ognuna sul suo filo
                const auto& r = v.parti[S(v.sede_n(a.p.y > 0 ? 0 : 1).radiatore)];
                gira(a, {r.cg.x + r.semi.x + 0.026, r.cg.y + persiana_gotha * std::round((a.p.y - r.cg.y) / persiana_gotha), a.p.z}, Quat::asse({0, 0, 1}, 1.32 * v.persiana));
            } else if (t.mat == Mat::persiana && v.scheda().bimotore()) {      // quattro stecche per ogni mezzo radiatore
                const auto& r = v.parti[S(v.sede_n(a.p.y > 0 ? 0 : 1).radiatore)];
                const double dy = a.p.y - r.cg.y, meta = std::copysign(0.022 + 0.5 * (r.semi.y - 0.022), dy), k = std::clamp(std::floor((dy - meta) / persiana_aeg + 2), 0.0, 3.0);
                gira(a, {r.cg.x + r.semi.x + 0.028, r.cg.y + meta + (k - 1.5) * persiana_aeg, a.p.z}, Quat::asse({0, 0, 1}, 1.32 * v.persiana));
            } else if (t.mat == Mat::persiana) gira(a, {v.scheda().fusoliera.sezioni.front().x - 0.058, 0.070 * std::round(a.p.y / 0.070), a.p.z}, Quat::asse({0, 0, 1}, 1.32 * v.persiana));      // ognuna attorno al suo filo
            if (p.tipo == Tipo::alettone) gira(a, p.giunto.pos, Quat::asse(p.ay, -p.lato * v.alettoni * 0.36));
            else if (p.tipo == Tipo::equilibratore) gira(a, p.giunto.pos, qe);
            else if (p.tipo == Tipo::timone) gira(a, p.giunto.pos, qt);
            else if (const Arma* g = mobile[S(t.parte)]; g) {   // il modello è a giro e alzo zero: si alza attorno alla culla, si gira attorno al cerchio
                gira(a, g->perno + V3{g->raggio, 0, 0}, Quat::asse({0, 1, 0}, -g->alzo));
                gira(a, g->perno, Quat::asse({0, 0, 1}, g->giro));
            }
            else if (const Arma* rb = ribalta[S(t.parte)]; rb) {      // gira sul perno di dietro: la culatta scende verso le mani, la canna va in alto
                const V3 c = v.parti[S(rb->parte)].cg;
                gira(a, {c.x - 0.07, 0, c.z - 0.045}, Quat::asse({0, 1, 0}, -rb->ribaltata()));
            }
            else if (p.tipo == Tipo::pala || p.tipo == Tipo::mozzo || (p.tipo == Tipo::motore && v.motore.rotativo)) gira(a, {a.p.x, mozzo[suo(p)].y, mozzo[suo(p)].z}, qp[suo(p)]);
            if (p.tipo == Tipo::ala || p.tipo == Tipo::alettone) a.p += flette(a.p, p.piano >= 0, x_perno);
            else if (p.tipo == Tipo::montante) a.p += misto(0.0, 1.0, std::clamp((a.p.z - (p.cg.z - p.semi.z)) / (2 * p.semi.z), 0.0, 1.0)) * flette(a.p, true, x_perno) + misto(1.0, 0.0, std::clamp((a.p.z - (p.cg.z - p.semi.z)) / (2 * p.semi.z), 0.0, 1.0)) * flette(a.p, false, x_perno);
            if (p.sano < 0.6 && p.tipo != Tipo::corpo) {   // ammaccato
                const double k = 0.22 * (0.6 - p.sano);
                a.p += V3{trama(a.p.y * 3, a.p.z * 3, 1, 2) - 0.5, trama(a.p.x * 3, a.p.z * 3, 2, 2) - 0.5, trama(a.p.x * 3, a.p.y * 3, 3, 2) - 0.5} * k;
            }
        }
    }
    std::vector<char> nudo_di(v.parti.size(), 0);   // chi mostra lo scheletro
    for (std::size_t i = 0; i < v.parti.size(); ++i) {
        const auto& p = v.parti[i];
        nudo_di[i] = p.tela < 0.97 || !p.fori.empty() || (p.genitore >= 0 && !v.parti[S(p.genitore)].attiva);
    }
    for (const auto& p : v.parti)
        if (p.genitore >= 0 && !p.attiva) nudo_di[S(p.genitore)] = 1;
    for (std::size_t i = 0; i < v.parti.size(); ++i) {   // serbatoi e cassette si vedono da qualunque strappo della fusoliera
        const auto& p = v.parti[i];
        if (p.tipo == Tipo::serbatoio || p.tipo == Tipo::serbatoio_olio || p.tipo == Tipo::munizioni) nudo_di[i] = nudo_di[i] || nudo_di[S(v.id.fus)] || nudo_di[S(v.id.fus + 1)];
    }
    const bool bagna = v.scheda().idro() && v.pos.z - v.mare.pelo < 6;      // l'acqua copre quello che sta sotto il pelo, onda per onda
    auto immerso = [&](V3 P) { const V3 w_ = v.in_mondo(P); return w_.z < v.mare.pelo + v.onda(w_.x, w_.y); };
    Lavoro l;
    l.k = {v.q, v.pos, v.baricentro()}, l.raggio = v.raggio(), l.can = &m.v, l.pos = &w, l.t = &m.t, l.usati = &fatto, l.ombre = v.pezzi_attivi() > 3, l.tempo = v.tempo;
    stendi(l,
        [&](const Triangolo& t) {
            const auto& p = v.parti[S(t.parte)];   // l'elica in moto è un disco; lo scheletro serve solo dove la pelle è rotta o dove manca il vicino
            return p.attiva && (senza.empty() || std::find(senza.begin(), senza.end(), static_cast<int>(t.parte)) == senza.end()) && p.tipo != Tipo::corpo && appeso(t.chi, v) && !(p.tipo == Tipo::pala && rapida[suo(p)]) && !(t.scheletro && !nudo_di[S(t.parte)]);
        },
        [&](const Triangolo& t) {
            const auto& p = v.parti[S(t.parte)];
            return p.attiva && !t.scheletro && (t.chi == TUBO_DI_MIRA ? !ci_guarda : appeso(t.chi, v)) && t.mat != Mat::vetro && !(rivestito(t.mat) && p.tela < 0.35) && !(p.tipo == Tipo::pala && rapida[suo(p)]);
        },
        [&](const Triangolo& t, V3 P, V3& N, V3, V3 vista, double mpp, int px_, int py_, Tinta& c_) {
            const auto& p = v.parti[S(t.parte)];
            if (bagna && immerso(P)) return false;
            const bool intera = p.tela >= 0.985 && p.bruciato <= 0 && p.fori.empty();
            if (c_.chiede && intera && t.mat == Mat::fusoliera) return !bocca(v.scheda(), P);   // pelle sana: l'unico buco è l'abitacolo
            Pezza f;
            f.px = px_, f.py = py_, f.P = P, f.N = N, f.p = &p, f.parte = t.parte, f.m = t.mat, f.mpp = mpp, f.dentro = false, f.altrui = come == Livrea::spad_91 ? segno == Insegna::senza : segno != Insegna::niente && segno != Insegna::sq28;
            V3 fuori = f.N;
            if (t.mat == Mat::ala_sopra) fuori = f.N.z < 0 ? -f.N : f.N;
            else if (t.mat == Mat::ala_sotto) fuori = f.N.z > 0 ? -f.N : f.N;
            else if (t.mat == Mat::fusoliera || t.mat == Mat::cofano || t.mat == Mat::ogiva) fuori = f.N.y * (f.P.y - asse_y(f.P.y)) + f.N.z * (f.P.z - (v.scheda().gotha() ? (std::abs(f.P.y) > 1.2 ? -0.05 : 0.02) : grande && !doppia && f.P.x > 1.9 ? 0.23 : grande && !doppia && std::abs(f.P.y) > 1.2 ? 0.45 : v.scheda().voisin() ? v.scheda().fusoliera.z_centro : 0.03)) + (t.mat == Mat::ogiva ? f.N.x * 0.1 : 0.0) < 0 ? -f.N : f.N;
            f.dentro = punto(fuori, vista) < 0 && (t.mat == Mat::ala_sopra || t.mat == Mat::ala_sotto || t.mat == Mat::fusoliera || (t.mat == Mat::cofano && v.motore.rotativo));
            f.N = fuori;
            N = fuori, c_ = tinta(f, v.scheda(), come);
            if (c_.buco) return false;
            if (tipo == 10) {
                if (!f.dentro && (rivestito(t.mat) || t.mat == Mat::cofano) && t.mat != Mat::timone) segni_camel(segno, t.mat == Mat::cofano ? Pelle_::cofano : t.mat == Mat::fusoliera ? Pelle_::fianco : t.mat == Mat::coda ? Pelle_::coda : Pelle_::ala, f.P, f.N, mpp, c_);
            } else if (segno > Insegna::senza && tipo >= 0 && !f.dentro && (rivestito(t.mat) || (segno == Insegna::brumowski && t.mat == Mat::cofano)))
                dipingi(segno, tipo, t.mat == Mat::fusoliera ? Pelle_::fianco : t.mat == Mat::coda || t.mat == Mat::timone ? Pelle_::coda : Pelle_::ala, f.P, f.N, mpp, c_);
            if (mio.c_e && !f.dentro && (t.mat == Mat::cofano || t.mat == Mat::fusoliera)) dipingi_mio(mio, tipo, t.mat == Mat::cofano ? Pelle_::cofano : Pelle_::fianco, f.P, f.N, c_);
            if (rivestito(t.mat)) {
                // strappi e bruciature mangiano la pelle a brani; i fori sono dove i colpi sono passati
                const double u = t.mat == Mat::fusoliera ? f.P.x : f.P.x * 1.6, r = t.mat == Mat::fusoliera || t.mat == Mat::timone ? f.P.z + f.P.y : f.P.y;
                if (p.tela < 0.985 || p.bruciato > 0) {
                    const double n = trama(u * 2.4, r * 2.4, static_cast<std::uint32_t>(t.parte) * 7u + 1u, 4), soglia = 0.17 + 0.62 * p.tela;
                    if (n > soglia) return false;
                    if (n > soglia - 0.035) c_.alb += p.bruciato > 0.01 ? -0.45 : 0.16;
                    if (p.bruciato > 0.01 && n > soglia - 0.16) c_.r = NERO, c_.alb = 0.0;
                    if (p.fuoco > 0.1 && n > soglia - 0.045) c_.brace = 0.55 + 0.4 * p.fuoco;
                    c_.alb -= 0.35 * liscio(0, 0.5, p.bruciato);
                }
            }
            if (sporca) unto(v.olio_addosso > 0.004 ? v.bagna_d_olio(f.P) : 0.0, f.P, f.N, f.mpp, v.bagnato, c_);
            if (sanguinano && !f.dentro && t.mat == Mat::fusoliera) sangue_fuori(v, f.P, f.N, f.mpp, c_);
            if (!f.dentro && !ferite(p, t.mat, f.P, f.mpp, v.tempo, compensato, c_)) return false;
            if (f.dentro && a_bordo && t.mat == Mat::fusoliera && P.x > occhio_.x - 0.9) fianco_da_dentro(P - occhio_, !macchi, v.scheda().biposto() || come == Livrea::camel || come == Livrea::aviatik, c_);
            else if (f.dentro) {
                c_.scala = 0.42, c_.r = t.mat == Mat::fusoliera ? (macchi ? TELA : COMPENSATO) : t.mat == Mat::cofano ? METALLO : TELA;
                if (t.mat == Mat::fusoliera && !macchi) {     // da dentro non si vedono i numeri dipinti fuori: legno nudo, correntini e ordinate
                    c_.scala = 0.55, c_.lucido = 0, c_.alb = 0.09 * (trama(P.x * 7, P.z * 60 + P.y * 40, 5, 3) - 0.5);
                    const double o = std::abs(std::remainder(P.x + 0.11, 0.46)), corrente = std::min(std::abs(P.z - 0.12), std::abs(P.z + 0.30));
                    if (o < 0.011 || corrente < 0.012) c_.alb += 0.10;                        // il listello prende un po' di luce
                    else if (o < 0.017 || corrente < 0.018) c_.alb -= 0.16;
                }
            }
            return true;
        },
        [&](const Triangolo& t) {   // dove la pelle può mancare: l'abitacolo, la celluloide, gli strappi
            const auto& p = v.parti[S(t.parte)];
            if (bagna && std::min({v.in_mondo(m.v[S(t.v[0])].p).z, v.in_mondo(m.v[S(t.v[1])].p).z, v.in_mondo(m.v[S(t.v[2])].p).z}) < v.mare.pelo + 0.12) return true;
            if (t.mat == Mat::vetro || (rivestito(t.mat) && (p.tela < 0.985 || p.bruciato > 0 || !p.fori.empty()))) return true;
            if (tipo == 10 && t.parte == v.id.centro && (t.mat == Mat::ala_sopra || t.mat == Mat::ala_sotto)) return true;
            if (t.mat != Mat::fusoliera && t.mat != Mat::scheletro) return false;
            const double a = m.v[S(t.v[0])].p.x, b = m.v[S(t.v[1])].p.x, c = m.v[S(t.v[2])].p.x;
            return vicino_apertura(v.scheda(), std::min({a, b, c}), std::max({a, b, c}));
        });
    if (std::any_of(rapida, rapida + motori, [](bool r) { return r; })) dischi_eliche(v);
    if (doppia && !v.scheda().voisin()) {      // i tre timoni si muovono insieme (il Voisin ne ha uno solo): un filo fra una squadretta e l'altra
        const char* quale[]{"timone sinistro", "timone centrale", "timone destro"};
        for (int j = 0; j < 2; ++j) {
            const auto &p = v.parti[S(v.trova(quale[j]))], &q = v.parti[S(v.trova(quale[j + 1]))];
            if (!p.attiva || !q.attiva) continue;
            const V3 d = grande ? V3{-0.02, 0, 0.26} : V3{-0.03, 0, 0.71 - p.giunto.pos.z};      // la quota delle squadrette
            const double fuori = grande ? 0.15 : 0.235;
            filo(v.in_mondo(p.giunto.pos + qt.ruota(d + V3{0, -fuori, 0})), v.in_mondo(q.giunto.pos + qt.ruota(d + V3{0, fuori, 0})));
        }
    }
    if (v.nastri && !v.a_terra) {      // i nastri di chi comanda, legati ai montanti più esterni [F: Piccio, Bishop]
        double y = 0;
        V3 dove;
        for (const auto& q : v.parti) if (q.attiva && q.tipo == Tipo::montante && std::abs(q.cg.y) > y) y = std::abs(q.cg.y), dove = q.cg;
        if (y > 1)
            for (int lato : {-1, 1}) {
                V3 a{dove.x - 0.05, lato * y, dove.z};
                const double f = v.tempo * 23 + lato;
                for (int i = 1; i <= 7; ++i) {
                    const V3 b{dove.x - 0.05 - 0.16 * i, lato * y + 0.018 * i * std::sin(f - i * 1.1), dove.z - 0.012 * i + 0.014 * i * std::cos(f * 0.8 - i * 1.3)};
                    for (double g : {0.0, 0.025, 0.05}) filo(v.in_mondo(a + V3{0, 0, g}), v.in_mondo(b + V3{0, 0, g}), true, ROSSO.in(6 + (i & 1)));
                    a = b;
                }
            }
    }
    // fili: tiranti e rinvii, solo all'esterno
    auto teso = [&](V3 q) { return q + flette(q, q.z > 0.5, x_perno); };
    if (v.razzi && 0.015 * o_.f / std::max(1.0, norma(v.pos - o_.pos)) < 1.6)          // la bacchetta è più sottile di un punto: a triangoli si vedrebbe a pezzi
        for (int k = 0; k < v.razzi; ++k) {
            if (v.miccia[S(k)] == Velivolo::VIA || v.montante_del(k) < 0 || !v.parti[S(v.montante_del(k))].attiva) continue;
            const V3 q = v.tubo(k), x = v.asse_razzo();
            filo(v.in_mondo(q - x * (Razzo::BACCHETTA - 0.2)), v.in_mondo(q - x * 0.6), false, LEGNO.in(6));
        }
    for (const auto& c : v.cavi) {
        if (c.tipo == Fune::equilibratore || c.tipo == Fune::timone) {   // l'ultimo tratto dei rinvii esce dalla fusoliera e finisce sulla squadretta, che gira col piano mobile
            const bool a_sinistra = doppia ? c.lato > 0 : c.verso > 0;
            const auto& su = v.parti[S(v.trova(c.tipo == Fune::timone ? (!doppia || v.scheda().voisin() ? "timone" : a_sinistra ? "timone sinistro" : "timone destro") : a_sinistra ? "equilibratore sinistro" : "equilibratore destro"))];
            if (!su.attiva) continue;
            const V3 capo = su.giunto.pos + (c.tipo == Fune::timone ? qt : qe).ruota(c.punti.back() - su.giunto.pos), prima = c.punti[c.punti.size() - 2];
            if (c.integro) filo(v.in_mondo(prima), v.in_mondo(capo));
            else filo(v.in_mondo(capo), v.in_mondo(capo + V3{-0.34, 0.05 * std::sin(v.tempo * 29), -0.12 + 0.06 * std::sin(v.tempo * 23)}));
            continue;
        }
        if (c.tipo != Fune::volo && c.tipo != Fune::atterraggio && c.tipo != Fune::alettone) continue;
        if (c.asta && c.tipo == Fune::volo) continue;          // un tubo d'acciaio: sta nel modello, e quando cede non c'è più
        if (c.integro) {
            for (std::size_t j = c.tipo == Fune::alettone ? 1 : 0; j + 1 < c.punti.size(); ++j) filo(v.in_mondo(teso(c.punti[j])), v.in_mondo(teso(c.punti[j + 1])));
        } else if (!c.passa.empty() && c.tipo != Fune::alettone) {   // spezzato: un capo sventola
            const auto& ala = v.parti[S(c.passa.back())];
            if (!ala.attiva) continue;
            V3 q = teso(c.punti.back());
            const V3 d = unita(V3{-1.0, 0.25 * c.lato, -0.35});
            for (int k = 0; k < 6; ++k) {
                const V3 e = q + (d + V3{0, 0.25 * std::sin(v.tempo * 23 + k), 0.30 * std::sin(v.tempo * 31 + k * 1.7)}) * 0.17;
                filo(v.in_mondo(q), v.in_mondo(e)), q = e;
            }
        }
    }
}

void Pittore::dischi_eliche(const Velivolo& v) {         // dal più lontano al più vicino
    std::vector<std::pair<double, int>> n;
    for (int k = 0; k < v.quanti_motori(); ++k)
        if (v.motore_n(k).giri > 25) n.push_back({-norma(v.in_mondo(v.parti[S(v.mozzo_n(k))].cg) - o_.pos), k});
    std::sort(n.begin(), n.end());
    for (const auto& [d, k] : n) disco_elica(v, k);
}
void Pittore::disco_elica(const Velivolo& v, int quale) {
    const auto& mz = v.parti[S(v.mozzo_n(quale))];
    int pale = 0;
    for (int k : v.pale_n(quale)) pale += v.parti[S(k)].attiva;
    if (!mz.attiva || pale == 0) return;
    const double R = v.motore_n(quale).raggio_elica;
    double cx, cy, cz;
    if (!o_.proietta(v.in_mondo(mz.cg), cx, cy, cz)) return;
    const double r = R * o_.f / cz + 2;
    const V3 o = v.in_progetto(o_.pos), n{1, 0, 0};
    const int y0 = std::max(0, static_cast<int>(cy - r)), y1 = std::min(t_.altezza() - 1, static_cast<int>(cy + r)), x0 = std::max(0, static_cast<int>(cx - r)), x1 = std::min(t_.larghezza() - 1, static_cast<int>(cx + r));
    if (y1 < y0 || x1 < x0) return;
    const V3 A = v.q.inversa(o_.q.ruota({1, 0, 0})), B = v.q.inversa(o_.q.ruota({0, 1, 0})), C = v.q.inversa(o_.q.ruota({0, 0, 1})), luce = v.q.inversa(sole_), oc = o - mz.cg;
    const double num = punto(mz.cg - o, n), fase = v.fase_n(quale), giro = pale == 2 ? PI : 2 * PI, iR2 = 1 / (R * R);
    const bool velo = r < 60;              // da lontano il disco è un velo scuro, non una manciata di puntini
    a_fette(y1 - y0 + 1, 14, [&](int da, int a) {
        for (int y = y0 + da; y < y0 + a; ++y)
            for (int x = x0; x <= x1; ++x) {
                const V3 d = A + B * ((o_.cx - x - 0.5) / o_.f) + C * ((o_.cy - y - 0.5) / o_.f);
                if (std::abs(d.x) < 1e-6) continue;
                const double t = num / d.x;
                if (t < 0.2) continue;
                const V3 h = oc + d * t;
                const double q2 = (h.y * h.y + h.z * h.z) * iR2;
                if (q2 > 1 || q2 < 0.08 * 0.08 || t > static_cast<double>(prof(x, y))) continue;
                const double ra = retino(x, y), q = std::sqrt(q2);
                std::uint8_t& c = *(t_.riga(y) + x);
                if (velo ? q > 0.93 : q > 0.965) {
                    if (ra < (velo ? 0.40 : 0.5)) c = velo ? scuro(c, 0) : LEGNO.in(8);
                    continue;
                }
                if (ra >= (velo ? 0.555 : 0.37)) continue;      // più denso di così il disco non è mai: niente conti
                // la pala, mossa, lascia due settori più densi; la punta un filo chiaro
                const double g = std::remainder(std::atan2(h.y, h.z) + fase, giro), denso = 0.07 + (g * g > 2 ? 0.0 : 0.30 * std::exp(-g * g / 0.10) * (1 - 0.4 * q));
                if (ra >= (velo ? 1.5 * denso : denso)) continue;
                c = velo ? scuro(c, 1) : punto(h, luce) > 0 ? LEGNO.in(7) : LEGNO.in(4);
            }
    });
}

void Pittore::ombra_a_terra(const Velivolo& v, const Modello& m, double quota) {
    const double alto = v.pos.z - quota;
    if (alto > 60 || sole_.z < 0.1) return;
    static thread_local std::vector<bool> fatto;
    fatto.assign(z_.size(), false);
    const int W = t_.larghezza(), H = t_.altezza(), quanto = alto < 12 ? 2 : 1;
    for (const auto& t : m.t) {
        const auto& p = v.parti[S(t.parte)];
        if (!p.attiva || t.scheletro || p.tipo == Tipo::corpo || (rivestito(t.mat) && p.tela < 0.3)) continue;
        double x[3], y[3], z[3];
        bool ok = true;
        for (int k = 0; k < 3 && ok; ++k) {
            V3 a = v.in_mondo(m.v[S(t.v[k])].p);
            a -= sole_ * ((a.z - quota) / sole_.z), a.z = quota;
            ok = o_.proietta(a, x[k], y[k], z[k]);
        }
        if (!ok) continue;
        const double ar = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
        if (std::abs(ar) < 1e-9) continue;
        for (int j = std::max(0, static_cast<int>(std::min({y[0], y[1], y[2]}))); j <= std::min(H - 1, static_cast<int>(std::max({y[0], y[1], y[2]}))); ++j)
            for (int i = std::max(0, static_cast<int>(std::min({x[0], x[1], x[2]}))); i <= std::min(W - 1, static_cast<int>(std::max({x[0], x[1], x[2]}))); ++i) {
                const double b = ((i + 0.5 - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (j + 0.5 - y[0])) / ar, c = ((x[1] - x[0]) * (j + 0.5 - y[0]) - (i + 0.5 - x[0]) * (y[1] - y[0])) / ar;
                const std::size_t id = S(j * W + i);
                if (b < -0.01 || c < -0.01 || b + c > 1.01 || fatto[id]) continue;
                fatto[id] = true;
                if (const double qui = 1 / ((1 - b - c) / z[0] + b / z[1] + c / z[2]); static_cast<double>(prof(i, j)) < qui - (chi_[id] == VERDE_ ? 2.0 : 0.25)) continue;     // lì davanti c'è qualcuno: l'ombra sta per terra, non addosso a lui
                std::uint8_t& u = *(t_.riga(j) + i);
                u = scuro(u, quanto);
            }
    }
}

void Pittore::filo(V3 a, V3 b, bool chiaro, std::uint8_t tinta) {
    double x0, y0, z0, x1, y1, z1;
    if (!o_.proietta(a, x0, y0, z0) || !o_.proietta(b, x1, y1, z1)) return;
    const int n = std::min(4000, static_cast<int>(std::max(std::abs(x1 - x0), std::abs(y1 - y0))) + 1);
    const double lontano = std::min(z0, z1);
    for (int i = 0; i <= n; ++i) {
        const double t = static_cast<double>(i) / n, z = 1 / misto(1 / z0, 1 / z1, t);
        const int x = static_cast<int>(misto(x0, x1, t)), y = static_cast<int>(misto(y0, y1, t));
        if (x < 0 || y < 0 || x >= t_.larghezza() || y >= t_.altezza() || z > static_cast<double>(prof(x, y)) + 0.01) continue;
        if (lontano > 45 && ((x + y) & 1)) continue;
        std::uint8_t& c = *(t_.riga(y) + x);
        c = tinta ? tinta : chiaro ? METALLO.in(9) : lontano < 22 ? scuro(c, 3) : scuro(c, 2);
    }
}

void Pittore::contorni() {
    const int W = t_.larghezza(), H = t_.altezza();
    static thread_local std::vector<std::uint8_t> segna;
    segna.assign(z_.size(), 0);
    auto& seg = segna;                     // `segna` è di questo filo: gli altri devono scrivere proprio in questo
    a_fette(H - 2, 24, [&](int da, int a) {
        for (int y = 1 + da; y < 1 + a; ++y)
            for (int x = 1; x < W - 1; ++x) {
                const std::size_t i = S(y * W + x);
                if (!chi_[i] || chi_[i] == VERDE_) continue;
                const float z = z_[i];
                for (std::size_t j : {i + 1, i - 1, i + S(W), i - S(W)}) {
                    if (chi_[j] == chi_[i]) continue;
                    // la sagoma si scurisce dal lato in ombra; dalla parte del sole resta la luce
                    const bool sotto = j == i + S(W) || j == i + 1;
                    if (!chi_[j]) seg[i] = z_[j] < z ? seg[i] : std::max<std::uint8_t>(seg[i], sotto ? 2 : 1);   // un filo d'erba davanti non è un bordo
                    else if (z_[j] > z + ((chi_[i] & 0x8000) ? 0.035f : 0.12f)) seg[i] = std::max<std::uint8_t>(seg[i], z_[j] > z + 0.5f ? 2 : 1);
                }
                if (seg[i]) {
                    std::uint8_t& c = *(t_.riga(y) + x);
                    c = scuro(c, seg[i]);
                }
            }
    });
}

}  // namespace kots
