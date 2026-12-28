// Case, campanili, alberi, siepi e filari in rilievo. Ogni pixel tira il suo raggio contro forme semplici (un ellissoide, un prisma col tetto, una torre) e la grana fa il resto:
// foglie, coppi, finestre, crepe. Stanno dove li mette nucleo/campagna: gli stessi punti che il terreno dipinge dall'alto e contro cui si va a sbattere.

#include <algorithm>
#include <memory>

#include "fili.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/campagna.hpp"

namespace kots {

namespace {
using namespace rampa;
std::size_t S(int i) { return static_cast<std::size_t>(i); }

struct Cosino {                    // una forma pronta da disegnare; `o` è il suo centro rispetto all'occhio, assi del mondo
    enum class Che : std::uint8_t { chioma, fusto, casa, rudere, torre, camino } che = Che::chioma;
    Verde verde = Verde::siepe;
    float fronde = 1, autunno = 0;             // la stagione: rami nudi d'inverno, foglie gialle in ottobre
    Cosa::Foggia foggia = Cosa::Foggia::casa;
    std::uint32_t seme = 0;
    V3 o, semi;                    // chioma: semiassi. casa: semi.z è la gronda intera
    double c = 1, s = 0;           // il verso
    double base = 0;               // quota del piede rispetto all'occhio
    double mpp = 1, rotta = 0, alto = 1, arsa = 0, brucia = 0;      // arsa: fuliggine e tetto bucato; brucia: il fuoco che si vede dentro
    float z = 0;                   // la profondità minima
    short x0 = 0, x1 = 0, y0 = 0, y1 = 0;
    V3 dentro(V3 d) const { return {d.x * c + d.y * s, -d.x * s + d.y * c, d.z}; }   // una direzione nei suoi assi
};
struct Tocco { Rampa r = PRATO; double l = 0.5, t = 1e18; bool cotto = false; };   // t in ingresso: oltre non si vede. cotto: un punto su quattro più rosso

// --- le foglie
// L'abete: un cono a palchi. Le punte dei rami bucano il profilo, sotto ogni palco c'è buio
bool abete(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {
    const double H = 2 * k.semi.z, m = k.semi.x / H, zc = k.semi.z - o.z, m2 = m * m;       // raggio = m · (cima − z)
    const double a = d.x * d.x + d.y * d.y - m2 * d.z * d.z, b = o.x * d.x + o.y * d.y + m2 * zc * d.z, c = o.x * o.x + o.y * o.y - m2 * zc * zc, disc = b * b - a * c;
    if (disc < 0 || std::abs(a) < 1e-9) return false;
    const double r = std::sqrt(disc), t1 = (-b - r) / a, t2 = (-b + r) / a;
    const double seme = (k.seme & 1023) * 0.37;
    for (double t : {std::min(t1, t2), std::max(t1, t2)}) {
        if (t < 0.2 || t >= q.t) continue;
        const V3 P = o + d * t;
        if (P.z > k.semi.z || P.z < -k.semi.z) continue;
        const double R = std::max(0.05, m * (k.semi.z - P.z)), nx = P.x / R, ny = P.y / R, giro = std::abs(nx) > std::abs(ny) ? ny + (nx > 0 ? 3 : 0) : nx + (ny > 0 ? 6 : 9);
        const double n1 = k.mpp < 0.5 ? trama(giro * 1.9 + seme, P.z * 0.9, 961) : 0.5, n2 = k.mpp < 0.12 ? trama_fitta(giro * 6 * std::max(0.4, R) + seme, P.z * 3.2, 962) : 0.5;
        const double palco = (k.semi.z - P.z) / (0.55 + 0.05 * H) + 0.9 * n1, f = palco - std::floor(palco);      // 0 appena sotto un palco, 1 sulle punte
        const double taglio = std::abs(d.x * nx + d.y * ny) / std::sqrt(d.x * d.x + d.y * d.y + 1e-12);           // 0 sul profilo
        if (k.mpp < 0.5 && taglio < 0.62 * (1 - f) * (0.4 + 0.9 * n2)) continue;
        q.t = t, q.r = PRATO;
        q.l = 0.05 + 0.26 * std::max(0.0, nx * sole.x * 0.9 + ny * sole.y * 0.9 + 0.35 * sole.z) + 0.15 * (f - 0.5) + 0.16 * (n1 - 0.5) + 0.26 * (n2 - 0.5);
        return true;
    }
    return false;
}
bool foglie(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {   // d: raggio, o: occhio, nei suoi assi e in metri
    const V3 i{1 / k.semi.x, 1 / k.semi.y, 1 / k.semi.z}, D{d.x * i.x, d.y * i.y, d.z * i.z}, O{o.x * i.x, o.y * i.y, o.z * i.z};
    const double a = punto(D, D), b = punto(O, D), c = punto(O, O), orlo = c - b * b / a;   // quanto il raggio passa lontano dal centro, al quadrato
    if (k.verde == Verde::abete) return abete(k, d, o, sole, q);
    if (orlo >= 1) return false;
    const double t = (-b - std::sqrt((1 - orlo) * a)) / a;
    if (t < 0.2 || t >= q.t) return false;
    const V3 N{O.x + D.x * t, O.y + D.y * t, O.z + D.z * t}, P{N.x * k.semi.x, N.y * k.semi.y, N.z * k.semi.z};
    // la grana si stende sulla faccia che guarda di più dalla parte giusta
    const double ax = std::abs(N.x), ay = std::abs(N.y), az = std::abs(N.z), se = (k.seme & 1023) * 0.37;
    const double u = (ax > ay && ax > az ? P.y : P.x) + se, v = (az >= ax && az >= ay ? P.y : P.z) + se * 0.7;
    const double g = k.verde == Verde::pioppo ? 0.62 : k.verde == Verde::vite || k.verde == Verde::siepe ? 0.42 : 0.80;
    const double n1 = k.mpp < 0.7 ? trama(u / g * 0.5, v / g * (k.verde == Verde::pioppo ? 0.28 : 0.5), 861) : 0.5;
    if (orlo > (k.verde == Verde::bosco || k.verde == Verde::gelso ? 0.22 + 1.25 * n1 : 0.42 + 0.95 * n1)) return false;
    const double n2 = k.mpp < 0.12 ? trama_fitta(u / g * 2.1, v / g * 2.1, 862) : 0.5;
    const double n3 = k.mpp < 0.045 ? 0.5 + liscio(0.045, 0.02, k.mpp) * (trama_fitta(u * 5.5 + v, v * 5.5 - u, 865) - 0.5) : 0.5;   // da vicinissimo, le foglie una per una
    if (k.mpp < 0.12 && orlo > 0.62 && n2 + 0.7 * (n3 - 0.5) < 0.36) return false;
    if (orlo > 0.30 && n3 < 0.34 && n1 < 0.45) return false;
    if (k.verde == Verde::vite && k.mpp < 0.2 && n1 + 0.4 * n2 < 0.46) return false;      // fra un tralcio e l'altro si vede di là
    bool nudo = false;
    if (k.fronde < 1) {            // dove le foglie sono cadute restano i rami: nervature che salgono dal basso, e fra l'uno e l'altro si vede di là
        const double qua = k.mpp < 0.12 ? n2 : trama(u * 0.9, v * 0.9, 866);
        if (nudo = 0.18 + 0.64 * qua > static_cast<double>(k.fronde); nudo) {
            const double sbieco = u * 0.75 + 0.35 * std::abs(v), r1 = std::abs(trama(sbieco * 1.9, v * 0.55, 867) - 0.5), r2 = k.mpp < 0.10 ? std::abs(trama_fitta(sbieco * 5.2 + v, v * 1.7, 868) - 0.5) : 0.5;
            const double largo = 0.035 + 0.35 * std::min(0.35, k.mpp);
            if (r1 > largo * 1.5 && r2 > largo) return false;
        }
    }
    const double sotto = k.mpp < 0.7 ? trama((u + 0.22 * sole.x) / g * 0.5, (v + 0.30) / g * (k.verde == Verde::pioppo ? 0.28 : 0.5), 861) : 0.5;
    const V3 M = unita({N.x * i.x, N.y * i.y, N.z * i.z});
    q.t = t, q.r = PRATO;
    q.l = 0.13 + 0.30 * std::max(0.0, punto(M, sole)) + 0.07 * M.z + 0.75 * (n1 - sotto) + 0.24 * (n1 - 0.5) + 0.30 * (n2 - 0.5) + 0.55 * (n3 - 0.5);
    switch (k.verde) {
        case Verde::pioppo: q.l += 0.02; break;
        case Verde::salice: q.r = GRIGIOVERDE, q.l += 0.12; break;
        case Verde::gelso: q.l += 0.08; break;
        case Verde::vite: q.l += 0.10; break;
        case Verde::bosco: case Verde::siepe: case Verde::tronco: case Verde::abete: break;
        case Verde::abbattuta: q.l -= 0.03; break;
    }
    // l'autunno comincia: qualche ramo ingiallito, le viti rosse
    if (nudo) {
        q.r = TERRA, q.l = 0.24 + 0.26 * std::max(0.0, punto(M, sole)) + 0.22 * (n2 - 0.5);
        return true;
    }
    const double secco = std::min(1.3, (k.seme >> 4 & 255) / 255.0 + 0.9 * static_cast<double>(k.autunno)), m = 0.6 * n2 + 0.4 * n1 + 0.30 * static_cast<double>(k.autunno);
    const double estate = 1 - static_cast<double>(k.autunno);              // d'estate la vigna è verde, e di rami secchi se ne vede uno ogni tanto
    if (k.verde == Verde::vite ? m > 0.60 - 0.12 * secco + 0.32 * estate : secco > 0.62 && m > 0.66 - 0.16 * (secco - 0.62) + 0.12 * estate) q.r = k.verde == Verde::vite && (k.seme & 3) == 0 ? CUOIO : OCRA, q.l += 0.10;
    return true;
}
bool tronco(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {   // dritto; se è stato spezzato, in cima è scheggiato. o.z: l'occhio rispetto al piede
    const double r = std::max(k.semi.x, 0.55 * k.mpp), a = d.x * d.x + d.y * d.y, b = o.x * d.x + o.y * d.y, c = o.x * o.x + o.y * o.y - r * r, disc = b * b - a * c;
    if (disc < 0 || a < 1e-9) return false;
    const double t = (-b - std::sqrt(disc)) / a;
    if (t < 0.2 || t >= q.t) return false;
    const double z = o.z + d.z * t, x = (o.x + d.x * t) / r, y = (o.y + d.y * t) / r, giro = std::abs(x) > std::abs(y) ? y : x;
    const double cima = k.verde == Verde::tronco ? k.alto * (0.80 + 0.30 * trama(giro * 1.6 + (k.seme & 255), 3, 863)) : k.alto;
    if (z < 0 || z > cima) return false;
    const double n = k.mpp < 0.06 ? trama(giro * 2.5 + (k.seme & 255), z * 0.7, 864) : 0.5;
    q.t = t, q.r = k.verde == Verde::tronco && z > cima - 0.5 ? LEGNO : TERRA, q.l = 0.22 + 0.26 * std::max(0.0, x * sole.x + y * sole.y) + 0.5 * (n - 0.5) + (k.verde == Verde::tronco && z > cima - 0.5 ? 0.30 : 0.0);
    return true;
}

// --- le mura
struct Muro { double a, z, lungo; int faccia; };   // lungo la parete dal suo centro, quota, mezza lunghezza; 0/1: i fianchi lunghi, 2/3: le testate
void intonaco(const Cosino& k, const Muro& m, double luce, Tocco& q) {
    const std::uint32_t s = k.seme;
    const double g = k.semi.z, alto = 2 * g;
    static const Rampa COLORE[8]{CAMPO, OCRA, TELA, CAMPO, TERRA, TELA, LEGNO, CAMPO};
    static const double CHIARO[8]{0.36, 0.30, 0.34, 0.28, 0.34, 0.42, 0.40, 0.40};
    const auto tinta = S(static_cast<int>(s >> 5 & 7));
    const bool chiesa = k.foggia == Cosa::Foggia::chiesa, stalla = k.foggia == Cosa::Foggia::stalla, rustico = k.foggia == Cosa::Foggia::rustico;
    q.r = chiesa ? CAMPO : stalla || rustico ? TERRA : COLORE[tinta], q.l = (chiesa ? 0.36 : stalla || rustico ? 0.34 : CHIARO[tinta]) + luce;
    if (k.mpp > 1.2) {
        q.l -= 0.06;
        return;
    }
    const double n = trama(m.a * 0.33 + (s & 511), m.z * 0.24 + m.faccia * 7, 871), f = k.mpp < 0.10 ? trama_fitta(m.a * 2.3, m.z * 2.3 + m.faccia * 5, 872) : 0.5;
    q.l += 0.20 * (n - 0.5) + 0.12 * (f - 0.5);
    if (!stalla && k.mpp < 0.3 && n < 0.28 + 0.10 * (s >> 9 & 1)) q.r = TERRA, q.l = 0.34 + luce + 0.2 * (f - 0.5) + (k.mpp < 0.035 && std::remainder(m.z, 0.14) > 0.05 ? 0.08 : 0.0);   // l'intonaco caduto scopre i mattoni
    if (m.z < 0.7 + 0.8 * (n - 0.4)) q.l -= 0.09;                       // l'umido che sale
    if (m.z > alto - 0.55 && m.faccia < 2) q.l -= 0.14;                 // l'ombra della gronda
    if (k.mpp > 0.75) return;
    const double velo = liscio(0.75, 0.35, k.mpp);                      // di lontano le finestre sbiadiscono, non spariscono
    auto scuro = [&](Rampa r, double l) {
        if (velo > 0.6) q.r = r, q.l = l;
        else q.l -= 0.22 * velo + 0.05;
    };
    if (chiesa) {
        if (m.faccia >= 2) {                                            // la facciata: portale, rosone, lesene
            if (std::abs(m.a) < 0.95 && m.z < 2.9 + 0.5 * std::sqrt(std::max(0.0, 1 - m.a * m.a))) scuro(LEGNO, 0.26);
            else if (std::hypot(m.a, m.z - 6.6) < 0.95) scuro(NERO, 0.35);
            else if (std::abs(std::abs(m.a) - 4.6) < 0.35 || std::abs(m.z - 4.6) < 0.16) q.l += 0.10;
        } else if (const double c = std::remainder(m.a, 4.4); std::abs(c) < 0.55 && m.z > 4.6 && m.z < 7.4 + std::sqrt(std::max(0.0, 0.3 - c * c))) scuro(NERO, 0.35);
        return;
    }
    if (stalla) {
        if (m.faccia == 1 || m.faccia >= 2) {
            const double c = std::remainder(m.a, 3.5);                  // le arcate del portico
            if (m.faccia == 1 && std::abs(m.a) < m.lungo - 0.5 && std::abs(c) < 1.28 && m.z < 2.35 + std::sqrt(std::max(0.0, 1.64 - c * c)) * 0.75) scuro(NERO, 0.10 + 0.25 * std::max(0.0, 0.6 - m.z * 0.3));
            else if (m.z > 3.6 && std::remainder(m.a + m.z, 0.5) > 0.02 && std::abs(m.a) < 2.2 && m.z < 4.9) scuro(TERRA, 0.16);   // la gelosia di mattoni del fienile
        }
        return;
    }
    const int piani = std::max(1, static_cast<int>(alto / 2.75 + 0.3)), quante = std::max(1, static_cast<int>(2 * m.lungo / (rustico ? 3.2 : 2.6)));
    const double hp = alto / piani, passo = 2 * m.lungo / quante;
    const int piano = static_cast<int>(m.z / hp), j = std::clamp(static_cast<int>((m.a + m.lungo) / passo), 0, quante - 1);
    const double c = m.a + m.lungo - (j + 0.5) * passo, z = m.z - piano * hp, caso = grana(j + 9 * piano, m.faccia, 873 + (s & 0xffff));
    if (piano >= piani) return;                                         // il timpano
    if (m.faccia >= 2 && caso < 0.45) return;                           // le testate ne hanno poche
    if (piano == 0 && m.faccia == static_cast<int>(s >> 11 & 1) && j == quante / 2) {
        if (std::abs(c) < 0.55 && z < 2.15) scuro(LEGNO, 0.22 + (std::abs(c) < 0.04 ? -0.12 : 0.0));
        else if (std::abs(c) < 0.72 && z < 2.32) q.l += 0.10;
        return;
    }
    const double b = 0.95, h = rustico ? 1.55 : 2.30;
    if (z < b - 0.12 || z > h + 0.1) return;
    const Rampa scuri = (s >> 12 & 3) == 0 ? LEGNO : (s >> 12 & 3) == 1 ? GRIGIOVERDE : VERDE;
    const double cupo = scuri.base == VERDE.base ? -0.10 : 0.0;
    if (std::abs(c) < 0.44 && z > b && z < h) {
        if (caso > 0.80) scuro(scuri, cupo + 0.32 + (k.mpp < 0.05 && std::remainder(z, 0.12) > 0.02 ? 0.10 : 0.0));   // chiusa
        else scuro(NERO, caso > 0.60 && !(k.mpp < 0.06 && (std::abs(c) < 0.035 || std::abs(z - (b + h) / 2) < 0.035)) ? 0.52 : k.mpp < 0.06 && (std::abs(c) < 0.035 || std::abs(z - (b + h) / 2) < 0.035) ? 0.75 : 0.22);
    } else if (!rustico && caso <= 0.80 && std::abs(c) < 0.90 && z > b && z < h) scuro(scuri, cupo + 0.36 + luce * 0.5 + (k.mpp < 0.05 && std::remainder(z, 0.12) > 0.02 ? 0.10 : 0.0));   // gli scuri aperti contro il muro
    else if (std::abs(c) < 0.62 && z <= b) q.l += 0.14;                 // il davanzale
}
void coppi(const Cosino& k, double x, double giu, double luce, Tocco& q) {   // x lungo il colmo, giu dalla cima verso la gronda
    const double n = trama(x * 0.30 + (k.seme & 1023), giu * 0.42, 881), f = k.mpp < 0.16 ? trama_fitta(x * 1.7, giu * 2.6, 882) : 0.5;
    q.r = CUOIO, q.cotto = (k.seme >> 6 & 3) != 0, q.l = 0.56 + luce + 0.30 * (n - 0.5) + 0.26 * (f - 0.5);
    if (n < 0.34) q.r = TERRA, q.cotto = false;                         // muschio e coppi vecchi
    if (k.mpp < 0.07) q.l += 0.13 * std::sin(x * (2 * PI / 0.30)) * liscio(0.07, 0.03, k.mpp) - (std::remainder(giu + 0.04 * std::sin(x * 21), 0.42) < -0.15 ? 0.08 : 0.0);
    else if (k.mpp < 0.35) q.l += 0.05 * std::sin(x * (2 * PI / 1.2));
    if (giu < 0.16) q.l += 0.12;                                        // il colmo
}
// Una casa colpita ma in piedi: brecce nei muri, buchi nel tetto coi travicelli a nudo, e attorno le scheggiature. Tante quante ne dice il danno, sempre al loro posto
void breccia(const Cosino& k, int faccia, double a, double z, double lungo, double alto, double luce, Tocco& q) {
    if (k.rotta < 0.05 || k.mpp > 0.9) return;
    const bool tetto = faccia >= 4;
    const int quante = 1 + static_cast<int>(k.rotta * 11);
    double e = 9;
    const double riga = std::floor(z / 0.14), am = tetto || k.mpp > 0.2 ? a : (std::floor(a / 0.26 + 0.5 * std::fmod(riga, 2.0)) + 0.5) * 0.26, zm = tetto || k.mpp > 0.2 ? z : (riga + 0.5) * 0.14;      // si rompe a mattoni interi
    for (int i = 0; i < quante; ++i) {
        const std::uint32_t s = k.seme + 977u * static_cast<std::uint32_t>(i);
        const double c = grana(i, 1, s);
        const int sua = i == 1 ? 4 + (k.seme >> 3 & 1) : c < 0.34 ? 0 : c < 0.66 ? 1 : c < 0.83 ? 2 : 3;     // la seconda granata entra quasi sempre dal tetto
        if (sua != faccia) continue;
        const double r = (0.55 + 0.9 * grana(i, 2, s)) * (0.7 + 1.2 * k.rotta), a0 = (2 * grana(i, 3, s) - 1) * std::max(0.1, lungo - r), z0 = r * 0.6 + grana(i, 4, s) * std::max(0.1, alto - 1.4 * r);
        const double x = am - a0, y = (zm - z0) * (tetto ? 1.0 : 0.85 + 0.5 * grana(i, 5, s)) + 0.35 * (grana(i, 6, s) - 0.5) * x, l = std::sqrt(x * x + y * y);
        if (l > 2.6 * r) continue;
        e = std::min(e, l / (r * (0.42 + 1.20 * trama(am * 0.95 + (s & 255), zm * 0.95 + 3 * faccia, 874, 2))));
    }
    if (e < 1) {                                                        // di là è buio; in basso il mucchio di mattoni caduti dentro
        q.cotto = false;
        if (tetto && std::abs(std::remainder(a, 0.62)) < std::max(0.07, 0.7 * k.mpp) && k.mpp < 0.3) q.r = LEGNO, q.l = 0.30 + 0.5 * luce;
        else q.r = NERO, q.l = 0.10 + 0.16 * e;
    } else if (e < 1.28) q.r = tetto ? LEGNO : (std::remainder(z, 0.14) > 0 || k.mpp > 0.06) ? CUOIO : TERRA, q.cotto = false, q.l = 0.46 + luce;      // il taglio vivo dei mattoni
    else {
        if (e < 2.0) q.l -= 0.12 * (2.0 - e);
        if (!tetto && k.mpp < 0.12) {                                    // le schegge
            const int i = static_cast<int>(std::floor(a / 0.42)), j = static_cast<int>(std::floor(z / 0.42)), ii = i + 300 * faccia;
            if (grana(ii, j, k.seme ^ 875u) < k.rotta * (e < 4 ? 1.5 : 0.7)) {
                const double t = 0.025 + 0.075 * std::pow(grana(ii, j, k.seme ^ 876u), 2.0), x = a - (i + 0.2 + 0.6 * grana(ii, j, k.seme ^ 877u)) * 0.42, y = z - (j + 0.2 + 0.6 * grana(ii, j, k.seme ^ 878u)) * 0.42, d = std::sqrt(x * x + y * y);
                if (d < t) q.l -= 0.22;
                else if (d < 1.9 * t && grana(static_cast<int>(a * 40), static_cast<int>(z * 40), 879) < 0.6) q.l += 0.09;      // l'intonaco saltato attorno
            }
        }
    }
}
bool casa(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {   // o.z: l'occhio rispetto a terra
    const double X = k.semi.x, Y = k.semi.y, g = 2 * k.semi.z, colmo = g + Y * FALDA, nz = 1 / std::sqrt(1 + FALDA * FALDA);
    double meglio = q.t, a = 0, z = 0;
    int che = -1;
    for (int i = 0; i < 2; ++i) {                                       // le falde, con la gronda che sporge
        const double v = i ? -1 : 1, den = d.z + v * d.y * FALDA;
        if (std::abs(den) < 1e-9) continue;
        const double t = (colmo - o.z - v * o.y * FALDA) / den;
        if (t < 0.2 || t >= meglio) continue;
        const double y = v * (o.y + d.y * t), x = o.x + d.x * t;
        if (y < 0 || y > Y + 0.45 || std::abs(x) > X + 0.30) continue;
        meglio = t, che = 4 + i, a = x, z = y;
    }
    for (int i = 0; i < 4; ++i) {                                       // i muri che guardano l'occhio
        const bool testa = i >= 2;
        const double v = i & 1 ? -1 : 1, den = testa ? d.x : d.y, dove = testa ? o.x : o.y, lim = testa ? X : Y;
        if (den * v >= 0) continue;
        const double t = (v * lim - dove) / den;
        if (t < 0.2 || t >= meglio) continue;
        const double w = testa ? o.y + d.y * t : o.x + d.x * t, h = o.z + d.z * t;
        if (std::abs(w) > (testa ? Y : X) || h < 0 || h > (testa ? colmo - std::abs(w) * FALDA : g + 0.02)) continue;
        meglio = t, che = i, a = w, z = h;
    }
    if (che < 0) return false;
    q.t = meglio;
    if (che >= 4) {
        const double v = che == 4 ? 1 : -1;
        const V3 N{0, v * FALDA * nz, nz};
        const bool sotto = d.z + v * d.y * FALDA > 0;                   // la gronda vista da sotto
        coppi(k, a, z / nz, sotto ? -0.30 : 0.46 * (std::max(0.0, punto(N, sole)) - 0.62), q);
        if (sotto) q.r = LEGNO;
        breccia(k, che, a, z / nz, X, Y / nz, 0.2, q);
        return true;
    }
    const double v = che & 1 ? -1 : 1, luce = 0.36 * std::max(0.0, v * (che >= 2 ? sole.x : sole.y));
    intonaco(k, {a, z, che >= 2 ? Y : X, che}, luce, q);
    breccia(k, che, a, z, che >= 2 ? Y : X, g, luce, q);
    return true;
}
double smozzico(const Cosino& k, double a, int faccia) {   // fin dove arriva il muro di una rovina
    const double g = 2 * k.semi.z, n = trama(a * 0.21 + faccia * 3.7 + (k.seme & 1023), 0.5, 883), f = grana(static_cast<int>(std::floor(a / 0.45)) + 50 * faccia, 7, k.seme);
    return g * std::clamp(0.10 + 1.25 * (n - 0.18) + 0.10 * (f - 0.5) - 0.45 * k.rotta, 0.06, 1.0);
}
bool rudere(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {
    const double X = k.semi.x, Y = k.semi.y, g = 2 * k.semi.z;
    double meglio = q.t, a = 0, z = 0;
    int che = -1;
    bool dentro = false;
    const int piani = std::max(1, static_cast<int>(g / 2.75 + 0.3));
    for (int i = 0; i < 8; ++i) {                                       // facce di fuori e di dentro
        const bool testa = i & 2, interno = i & 4;
        const double v = i & 1 ? -1 : 1, den = testa ? d.x : d.y, lim = (testa ? X : Y) - (interno ? 0.42 : 0.0);
        if (std::abs(den) < 1e-9 || (den * v < 0) == interno) continue;
        const double t = (v * lim - (testa ? o.x : o.y)) / den;
        if (t < 0.2 || t >= meglio) continue;
        const double w = testa ? o.y + d.y * t : o.x + d.x * t, h = o.z + d.z * t, lungo = testa ? Y : X;
        if (std::abs(w) > lungo || h < 0 || h > smozzico(k, w, i & 3)) continue;
        const int quante = std::max(1, static_cast<int>(2 * lungo / 2.6));
        const double passo = 2 * lungo / quante, c = std::remainder(w + lungo - passo / 2, passo), hp = g / piani, y = h - std::floor(h / hp) * hp;
        if (std::abs(c) < 0.46 && y > 0.95 && y < 2.3 && !(testa && (k.seme >> (i & 1) & 1))) continue;   // dalle finestre vuote si vede di là
        meglio = t, che = i & 3, a = w, z = h, dentro = interno;
    }
    if (d.z < -1e-6)                                                    // il pavimento di macerie
        if (const double t = (0.22 - o.z) / d.z; t > 0.2 && t < meglio && std::abs(o.x + d.x * t) < X && std::abs(o.y + d.y * t) < Y) {
            const double x = o.x + d.x * t, y = o.y + d.y * t, n = trama(x * 0.6 + (k.seme & 511), y * 0.6, 884), f = trama_fitta(x * 1.6, y * 1.6, 885);
            q.t = t, q.r = f > 0.62 ? CUOIO : n > 0.52 ? CAMPO : TERRA, q.l = 0.36 + 0.5 * (f - 0.5) + 0.3 * (n - 0.5);
            return true;
        }
    if (che < 0) return false;
    const double v = (che & 1 ? -1 : 1) * (dentro ? -1 : 1), luce = 0.36 * std::max(0.0, v * (che >= 2 ? sole.x : sole.y));
    const double n = trama(a * 0.4 + (k.seme & 511), z * 0.4 + che * 5, 886), f = k.mpp < 0.12 ? trama_fitta(a * 2.2, z * 2.2, 887) : 0.5;
    q.t = meglio, q.r = n > 0.50 ? CAMPO : TERRA, q.l = (n > 0.50 ? 0.32 : 0.36) + luce + 0.22 * (n - 0.5) + 0.20 * (f - 0.5) - (dentro ? 0.08 : 0.0);
    if (n < 0.34) q.r = NERO, q.l = 0.30 + 0.5 * luce;                    // affumicato
    if (smozzico(k, a, che) - z < std::max(0.18, 0.9 * k.mpp) && k.mpp < 0.8) q.r = CAMPO, q.l = 0.62 + 0.3 * (f - 0.5);   // la rottura, chiara
    return true;
}
bool torre(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {   // il campanile: cella campanaria e cuspide; dove è passata l'artiglieria, un moncone
    const double L = k.semi.x, H = 2 * k.semi.z, cuspide = 6.5;
    const bool mozzo = k.rotta >= 0.45;
    double meglio = q.t, a = 0, z = 0;
    int che = -1;
    for (int i = 0; i < 4; ++i) {
        const bool testa = i >= 2;
        const double v = i & 1 ? -1 : 1, den = testa ? d.x : d.y;
        if (den * v < 0) {
            const double t = (v * L - (testa ? o.x : o.y)) / den, w = testa ? o.y + d.y * t : o.x + d.x * t, h = o.z + d.z * t;
            if (t > 0.2 && t < meglio && std::abs(w) <= L && h >= 0 && h < (mozzo ? H * (0.70 + 0.55 * trama(w * 0.35 + i * 3.1 + (k.seme & 255), 1, 888)) : H)) meglio = t, che = i, a = w, z = h;
        }
        if (mozzo) continue;
        const double p = L / cuspide, dn = v * den + p * d.z;             // le quattro falde della cuspide
        if (std::abs(dn) < 1e-9) continue;
        const double t = (L - v * (testa ? o.x : o.y) - p * (o.z - H)) / dn, h = o.z + d.z * t - H, w = testa ? o.y + d.y * t : o.x + d.x * t, r = L * (1 - h / cuspide);
        if (t > 0.2 && t < meglio && h >= 0 && h <= cuspide && std::abs(w) <= r + 1e-6 && dn < 0) meglio = t, che = 4 + i, a = w, z = h;
    }
    if (che < 0) return false;
    q.t = meglio;
    const double v = che & 1 ? -1 : 1, giorno = std::max(0.0, v * ((che & 3) >= 2 ? sole.x : sole.y));
    const double n = trama(a * 0.4 + (k.seme & 511), z * 0.25 + (che & 3) * 5, 889);
    if (che >= 4) {
        q.r = (k.seme & 32) ? CUOIO : GRIGIOVERDE, q.l = 0.36 + 0.34 * giorno + 0.24 * (n - 0.5);
        return true;
    }
    q.r = TERRA, q.l = 0.40 + 0.34 * giorno + 0.20 * (n - 0.5);
    if (n > 0.58) q.r = CUOIO;
    if (k.mpp > 0.9) return true;
    if (std::abs(a) > L - 0.45 || (!mozzo && (std::abs(z - (H - 5.2)) < 0.22 || z > H - 0.35))) q.r = CAMPO, q.l = 0.42 + 0.34 * giorno;   // cantonali e cornici
    else if (!mozzo && z > H - 4.6 && z < H - 1.7 + std::sqrt(std::max(0.0, 0.5 - std::pow(std::abs(a) - 0.85, 2))) && std::abs(std::abs(a) - 0.85) < 0.62) q.r = NERO, q.l = 0.12;   // le bifore
    else if (std::abs(a) < 0.2 && z > 4 && std::abs(std::remainder(z, 4.5)) < 0.55) q.r = NERO, q.l = 0.2;
    return true;
}
bool camino(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {
    double t0 = 0.2, t1 = q.t;
    int faccia = 0;
    const double D[3]{d.x, d.y, d.z}, O[3]{o.x, o.y, o.z}, M[3]{k.semi.x, k.semi.y, k.semi.z};
    for (int i = 0; i < 3; ++i) {
        if (std::abs(D[i]) < 1e-12) {
            if (std::abs(O[i]) > M[i]) return false;
            continue;
        }
        const double a = (-M[i] - O[i]) / D[i], b = (M[i] - O[i]) / D[i];
        if (std::min(a, b) > t0) t0 = std::min(a, b), faccia = i;
        t1 = std::min(t1, std::max(a, b));
    }
    if (t0 > t1) return false;
    const double v = D[faccia] < 0 ? 1 : -1;
    q.t = t0, q.r = TERRA, q.l = faccia == 2 ? 0.20 : 0.42 + 0.3 * std::max(0.0, v * (faccia ? sole.y : sole.x)) + (o.z + d.z * t0 > M[2] - 0.12 ? 0.12 : 0.0);
    return true;
}
bool fabbricato(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {
    if (!(k.che == Cosino::Che::casa ? casa(k, d, o, sole, q) : rudere(k, d, o, sole, q))) return false;
    if (k.arsa < 0.05 && k.brucia < 0.05) return true;
    const V3 a = o + d * q.t;            // la fuliggine sale dalle finestre e annerisce sotto la gronda; poi il tetto si apre
    const double su = std::clamp(a.z / std::max(1.0, 2 * k.semi.z), 0.0, 1.4), n = trama((a.x + a.y) * 0.8 + (k.seme & 255), a.z * 0.55, 893);
    const double nero = std::clamp(1.5 * k.arsa * (0.35 + 0.75 * su) + 0.8 * (n - 0.5), 0.0, 1.0);
    const bool aperto = k.che == Cosino::Che::casa && su > 1.02 && trama(a.x * 0.7 + (k.seme & 127), a.y * 0.7, 894) < 0.12 + 0.75 * k.arsa && k.arsa > 0.1;
    if (aperto || (q.r.base == NERO.base && k.brucia > 0.25)) {
        if (k.brucia > 0.15) q.r = FUOCO, q.l = 0.35 + 0.5 * k.brucia * n;
        else q.r = NERO, q.l = 0.10 + 0.15 * n;
        return true;
    }
    q.l *= 1 - 0.72 * nero;
    if (nero > 0.55) q.r = FUMO, q.l = 0.05 + 0.5 * q.l;
    return true;
}
bool tocca(const Cosino& k, V3 d, V3 o, V3 sole, Tocco& q) {
    switch (k.che) {
        case Cosino::Che::chioma: return foglie(k, d, o, sole, q);
        case Cosino::Che::fusto: return tronco(k, d, o, sole, q);
        case Cosino::Che::casa: return fabbricato(k, d, o, sole, q);
        case Cosino::Che::rudere: return fabbricato(k, d, o, sole, q);
        case Cosino::Che::torre: return torre(k, d, o, sole, q);
        case Cosino::Che::camino: return camino(k, d, o, sole, q);
    }
    return false;
}
// Il sole visto da un punto del terreno: c'è di mezzo qualcosa? p nei suoi assi, dal piede; s il sole, nei suoi assi
template <class G>
bool ripara(const Cosino& k, V3 p, V3 s, const G& grana_) {   // la grana si chiede solo sul bordo
    if (k.che == Cosino::Che::chioma) {
        const V3 o{p.x, p.y, -(k.o.z - k.base)}, i{1 / k.semi.x, 1 / k.semi.y, 1 / k.semi.z}, D{s.x * i.x, s.y * i.y, s.z * i.z}, O{o.x * i.x, o.y * i.y, o.z * i.z};
        const double b = punto(O, D);
        const double orlo = punto(O, O) - b * b / punto(D, D), certo = k.verde == Verde::vite ? 0.25 : 0.45;
        return orlo < certo || (orlo < certo + 0.8 && orlo < certo + 0.8 * grana_());
    }
    if (k.che == Cosino::Che::fusto) {
        const double l = std::max(1e-6, std::hypot(s.x, s.y)), t = -(p.x * s.x + p.y * s.y) / (l * l);
        return std::abs(p.x * s.y - p.y * s.x) / l < std::max(k.semi.x, 0.5 * k.mpp) && t > 0 && t * s.z < k.alto;
    }
    double t0 = 0, t1 = 1e18;
    for (int i = 0; i < 2; ++i) {
        const double d = i ? s.y : s.x, o = i ? p.y : p.x, m = (i ? k.semi.y : k.semi.x) + (k.che == Cosino::Che::casa ? 0.3 : 0.0);
        if (std::abs(d) < 1e-9) {
            if (std::abs(o) > m) return false;
            continue;
        }
        const double a = (-m - o) / d, b = (m - o) / d;
        t0 = std::max(t0, std::min(a, b)), t1 = std::min(t1, std::max(a, b));
    }
    if (t0 > t1) return false;
    const double g = 2 * k.semi.z;
    if (k.che == Cosino::Che::torre) return t0 * s.z < (k.rotta >= 0.45 ? g * 0.95 : g + 3);
    if (k.che == Cosino::Che::rudere) return t0 * s.z < g * (0.25 + 0.7 * grana_());
    auto sotto = [&](double t) { return t * s.z < g + (k.semi.y - std::abs(p.y + s.y * t)) * FALDA; };
    const double cima = std::abs(s.y) > 1e-9 ? std::clamp(-p.y / s.y, t0, t1) : t0;
    return sotto(t0) || sotto(cima);
}

struct Magazzino {                 // i quadri già generati: quelli lontani hanno solo case e pioppi
    Campagna vicini, lontani;
};
}  // namespace

void Pittore::campagna(const Campagna* viva, bool ombre) {
    static Magazzino mag;
    const Teatro& te = Teatro::piave();
    const int W = t_.larghezza(), H = t_.altezza();
    const V3 e = o_.pos, A = o_.q.ruota({1, 0, 0}), B = o_.q.ruota({0, 1, 0}), C = o_.q.ruota({0, 0, 1});
    const double lontano = std::min(2700.0, visibile * 0.8);
    const Rilievo& ril = Rilievo::piave();
    const double sopra = std::max(0.0, e.z - ril.attorno(e.x, e.y, lontano));       // sopra la terra più alta che c'è a tiro
    if (sopra > lontano || e.x < te.ovest - 3000 || e.x > te.est + 3000 || e.y < te.sud - 3000 || e.y > te.nord + 3000) return;
    Trama::comune(), TramaFitta::comune();
    // --- quali quadri si vedono
    const double raso = std::sqrt(lontano * lontano - sopra * sopra), lx = std::max(o_.cx, W - o_.cx) / o_.f, ly = std::max(o_.cy, H - o_.cy) / o_.f;
    struct Q { int i, j; bool minuti; const Quadro* q; };
    std::vector<Q> qui;
    for (int j = Campagna::quadro(e.y - raso); j <= Campagna::quadro(e.y + raso); ++j)
        for (int i = Campagna::quadro(e.x - raso); i <= Campagna::quadro(e.x + raso); ++i) {
            const V3 m{(i + 0.5) * Campagna::LATO - e.x, (j + 0.5) * Campagna::LATO - e.y, 8 - e.z + ril.quota((i + 0.5) * Campagna::LATO, (j + 0.5) * Campagna::LATO)};
            const double R = Campagna::LATO * 0.7072 * (1 + ril.ripido((i + 0.5) * Campagna::LATO, (j + 0.5) * Campagna::LATO)) + 22;
            const double z = punto(m, A), d = norma(m);
            if (d > lontano + R || z < -R || std::abs(punto(m, B)) > std::max(0.0, z) * lx + R * std::sqrt(1 + lx * lx) || std::abs(punto(m, C)) > std::max(0.0, z) * ly + R * std::sqrt(1 + ly * ly)) continue;
            qui.push_back({i, j, d < 900 + R, nullptr});
        }
    if (mag.lontani.quanti() > 24000) mag.lontani.vuota();
    if (mag.vicini.quanti() > 6000) mag.vicini.vuota();
    std::vector<int> mancano;
    for (std::size_t k = 0; k < qui.size(); ++k) {
        Q& q = qui[k];
        q.q = viva ? viva->pronto(q.i, q.j) : nullptr;
        if (!q.q) q.q = mag.vicini.pronto(q.i, q.j);
        if (!q.q && !q.minuti) q.q = mag.lontani.pronto(q.i, q.j);
        if (!q.q) mancano.push_back(static_cast<int>(k));
    }
    if (!mancano.empty()) {
        std::vector<Quadro> nuovi(mancano.size());
        a_fette(static_cast<int>(mancano.size()), 2, [&](int da, int a) {
            for (int k = da; k < a; ++k) nuovi[S(k)] = Campagna::genera(qui[S(mancano[S(k)])].i, qui[S(mancano[S(k)])].j, qui[S(mancano[S(k)])].minuti);
        });
        for (std::size_t k = 0; k < mancano.size(); ++k) {
            Q& q = qui[S(mancano[k])];
            Campagna& c = q.minuti ? mag.vicini : mag.lontani;
            c.metti(q.i, q.j, std::move(nuovi[k]));
        }
        for (int k : mancano) qui[S(k)].q = (qui[S(k)].minuti ? mag.vicini : mag.lontani).pronto(qui[S(k)].i, qui[S(k)].j);
    }
    // --- le forme, coi loro riquadri sullo schermo
    static thread_local std::vector<Cosino> forme;
    forme.clear();
    auto metti = [&](Cosino k) {
        const double z = punto(k.o, A), R = k.che == Cosino::Che::chioma ? std::max({k.semi.x, k.semi.y, k.semi.z}) : norma(k.semi) + (k.che == Cosino::Che::torre ? 7.0 : k.che == Cosino::Che::casa ? 1.0 + k.semi.y * FALDA : 0.6);
        if (z < -R || std::abs(punto(k.o, B)) > z * lx + R * std::sqrt(1 + lx * lx) || std::abs(punto(k.o, C)) > z * ly + R * std::sqrt(1 + ly * ly)) return;   // fuori dal campo visivo
        const bool terra_ = k.che != Cosino::Che::chioma && k.che != Cosino::Che::camino;
        const double giu = terra_ ? k.base - k.o.z : -k.semi.z, su = k.che == Cosino::Che::torre ? k.semi.z + 6.6 : k.che == Cosino::Che::casa ? k.semi.z + k.semi.y * FALDA + 0.1 : k.semi.z;
        double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9, zm = 1e9;
        const double ex = k.che == Cosino::Che::casa ? 0.35 : k.che == Cosino::Che::fusto ? 0.6 * k.mpp : 0.0, sx = k.semi.x + ex, sy = k.semi.y + ex + (k.che == Cosino::Che::casa ? 0.15 : 0.0);
        bool tagliata = false;
        for (int n = 0; n < 8; ++n) {
            const double a = n & 1 ? sx : -sx, b = n & 2 ? sy : -sy;
            const V3 p = k.o + V3{a * k.c - b * k.s, a * k.s + b * k.c, n & 4 ? su : giu};
            const double f = punto(p, A);
            zm = std::min(zm, f);
            if (f < 0.3) {
                tagliata = true;
                continue;
            }
            const double x = o_.cx - o_.f * punto(p, B) / f, y = o_.cy - o_.f * punto(p, C) / f;
            x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
        }
        if (tagliata) x0 = 0, x1 = W, y0 = 0, y1 = H;
        if (x1 < 0 || y1 < 0 || x0 >= W || y0 >= H) return;
        k.z = static_cast<float>(std::max(0.2, zm));
        k.x0 = static_cast<short>(std::max(0.0, x0 - 1)), k.x1 = static_cast<short>(std::min(W - 1.0, x1 + 1)), k.y0 = static_cast<short>(std::max(0.0, y0 - 1)), k.y1 = static_cast<short>(std::min(H - 1.0, y1 + 1));
        forme.push_back(k);
    };
    for (const Q& q : qui) {
        if (!q.q) continue;
        for (const Pianta& p : q.q->piante) {
            const V3 r = p.p - e;
            const double d2 = r.x * r.x + r.y * r.y + r.z * r.z;
            static constexpr double PORTATA[]{2700, 1500, 900, 620, 340, 540, 800, 620, 620};   // pioppo, tronco, gelso, siepe, vite, bosco, salice, abete, abbattuta
            const double L = std::min(PORTATA[static_cast<std::size_t>(p.tipo)], lontano);
            if (d2 > L * L) continue;
            const double d = std::sqrt(d2), cresce = p.tipo == Verde::pioppo ? 1.0 : liscio(L, 0.80 * L, d), h = p.h * cresce;
            Cosino k;
            if (cielo) k.fronde = static_cast<float>(cielo->fronde()), k.autunno = static_cast<float>(cielo->autunno());
            k.mpp = d / o_.f, k.verde = p.tipo, k.seme = p.seme, k.base = r.z;
            if (h < 0.9 * k.mpp) continue;
            const double raggio = p.r * (0.35 + 0.65 * cresce);
            auto fusto = [&](double grosso, double alto) {
                if (grosso < (p.tipo == Verde::bosco ? 0.45 : 0.10) * k.mpp) return;   // dentro il bosco i tronchi li coprono le chiome
                Cosino t = k;
                t.che = Cosino::Che::fusto, t.semi = {grosso, grosso, alto / 2}, t.o = r + V3{0, 0, alto / 2}, t.alto = alto;
                metti(t);
            };
            auto chioma = [&](double z, V3 semi) {
                k.semi = semi, k.o = r + V3{0, 0, z};
                if (norma(V3{k.o.x / semi.x, k.o.y / semi.y, k.o.z / semi.z}) > 1.05) metti(k);
            };
            switch (p.tipo) {
                case Verde::pioppo: fusto(0.24, h * 0.2), chioma(h * 0.55, {raggio, raggio, h * 0.45}); break;
                case Verde::tronco: fusto(p.r, h); break;
                case Verde::abbattuta: k.c = std::cos(p.verso), k.s = std::sin(p.verso), chioma(p.h * 0.30, {p.r, p.h * 0.55, p.h * 0.42}); break;
                case Verde::bosco: fusto(0.20, h * 0.5), chioma(h * 0.66, {raggio, raggio, h * 0.36}); break;
                case Verde::abete: fusto(0.17, h * 0.16), chioma(h * 0.55, {raggio, raggio, h * 0.45}); break;
                case Verde::gelso: fusto(0.19, h * 0.45), chioma(h * 0.66, {raggio, raggio, h * 0.36}); break;
                case Verde::salice: chioma(h * 0.5, {raggio, raggio, h * 0.5}); break;
                case Verde::siepe: k.c = std::cos(p.verso), k.s = std::sin(p.verso), chioma(h * 0.46, {p.r, 0.95, h * 0.54}); break;
                case Verde::vite: k.c = std::cos(p.verso), k.s = std::sin(p.verso), fusto(0.08, h * 0.6), chioma(h * 0.66, {p.r, 0.62, h * 0.36}); break;
            }
        }
        for (const Cosa& c : q.q->case_) {
            const V3 r = c.pos - e;
            const double d = norma(r);
            if (d > lontano || c.rotta > 0.97) continue;
            Cosino k;
            k.mpp = d / o_.f, k.seme = c.seme, k.base = r.z, k.semi = c.semi, k.c = std::cos(c.prua), k.s = std::sin(c.prua), k.rotta = c.rotta, k.arsa = c.bruciato, k.brucia = c.fuoco, k.foggia = c.foggia, k.o = r + V3{0, 0, c.semi.z};
            k.che = c.tipo == Arredo::campanile ? Cosino::Che::torre : c.tipo == Arredo::rudere ? Cosino::Che::rudere : Cosino::Che::casa;
            metti(k);
            if (k.che == Cosino::Che::casa && c.foggia == Cosa::Foggia::casa && k.mpp < 0.45) {
                Cosino f = k;
                const double x = (c.seme >> 7 & 1 ? 0.55 : -0.4) * c.semi.x, y = (c.seme >> 8 & 1 ? 0.3 : -0.3) * c.semi.y, alto = 2 * c.semi.z + (c.semi.y - std::abs(y)) * FALDA + 0.45;
                f.che = Cosino::Che::camino, f.semi = {0.32, 0.26, 0.75}, f.o = r + V3{x * k.c - y * k.s, x * k.s + y * k.c, alto};
                metti(f);
            }
        }
    }
    if (forme.empty()) return;
    std::sort(forme.begin(), forme.end(), [](const Cosino& a, const Cosino& b) { return a.z < b.z; });
    // --- a strisce: ogni striscia legge solo le forme che la toccano
    constexpr int ALTA = 12;
    const int strisce = (H + ALTA - 1) / ALTA;
    static thread_local std::vector<std::vector<int>> pile, buio;
    pile.resize(S(strisce)), buio.resize(S(strisce));
    for (auto& p : pile) p.clear();
    for (auto& p : buio) p.clear();
    for (std::size_t k = 0; k < forme.size(); ++k)
        for (int s = forme[k].y0 / ALTA; s <= forme[k].y1 / ALTA; ++s) pile[S(s)].push_back(static_cast<int>(k));
    // le ombre sul terreno: il piede della forma, steso dalla parte opposta al sole
    struct Riquadro { short x0, x1, y0, y1; };
    static thread_local std::vector<Riquadro> stese;
    const bool sole_c_e = ombre && sole_.z > 0.12 && e.z > 0.5;
    if (sole_c_e) {
        // anche ciò che sta appena fuori dallo schermo può gettarci l'ombra: qui basta chi si vede, e chi si vede ha l'ombra intera
        stese.assign(forme.size(), {0, -1, 0, -1});
        for (std::size_t k = 0; k < forme.size(); ++k) {
            const Cosino& f = forme[k];
            if (f.mpp > 1.5 || f.che == Cosino::Che::camino) continue;
            const double alto = f.o.z - f.base + f.semi.z + (f.che == Cosino::Che::casa ? f.semi.y * FALDA : f.che == Cosino::Che::torre ? 3 : 0), r = std::hypot(f.semi.x, f.semi.y) + 0.5;
            const V3 giu{-sole_.x / sole_.z * alto, -sole_.y / sole_.z * alto, 0}, p{f.o.x, f.o.y, f.base};
            const double bx0 = std::min(0.0, giu.x) - r, bx1 = std::max(0.0, giu.x) + r, by0 = std::min(0.0, giu.y) - r, by1 = std::max(0.0, giu.y) + r;
            const V3 q[4]{p + V3{bx0, by0, 0}, p + V3{bx1, by0, 0}, p + V3{bx1, by1, 0}, p + V3{bx0, by1, 0}};
            double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
            auto conta = [&](V3 v) {
                const double z = std::max(0.3, punto(v, A)), x = o_.cx - o_.f * punto(v, B) / z, y = o_.cy - o_.f * punto(v, C) / z;
                x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
            };
            for (int n = 0; n < 4; ++n) {                               // il rettangolo, tagliato davanti all'occhio
                const V3 a = q[n], b = q[(n + 1) & 3];
                const double za = punto(a, A) - 0.3, zb = punto(b, A) - 0.3;
                if (za >= 0) conta(a);
                if ((za >= 0) != (zb >= 0)) conta(a + (b - a) * (za / (za - zb)));
            }
            if (x1 < 0 || y1 < 0 || x0 >= W || y0 >= H || x1 < x0) continue;
            stese[k] = {static_cast<short>(std::max(0.0, x0)), static_cast<short>(std::min(W - 1.0, x1 + 1)), static_cast<short>(std::max(0.0, y0)), static_cast<short>(std::min(H - 1.0, y1 + 1))};
            for (int s = stese[k].y0 / ALTA; s <= stese[k].y1 / ALTA; ++s) buio[S(s)].push_back(static_cast<int>(k));
        }
    }
    const auto &cose = forme;
    const auto &pila_ = pile, &buio_ = buio;
    const auto& stese_ = stese;
    const double scala = 11000 * std::clamp(visibile / 40000, 0.05, 1.5);
    a_fette(strisce, 1, [&](int da, int a) {
        for (int st = da; st < a; ++st) {
            const int ya = st * ALTA, yb = std::min(H, ya + ALTA);
            for (int k : buio_[S(st)]) {
                const Cosino& f = cose[S(k)];
                const Riquadro& r = stese_[S(k)];
                const V3 s = f.dentro(sole_);
                for (int y = std::max<int>(ya, r.y0); y < yb && y <= r.y1; ++y) {
                    std::uint8_t* riga = t_.riga(y);
                    const std::size_t i0 = S(y) * S(W);
                    const V3 v = A + B * ((o_.cx - r.x0 - 0.5) / o_.f) + C * ((o_.cy - y - 0.5) / o_.f), passo = B * (-1 / o_.f);
                    for (int x = r.x0; x <= r.x1; ++x) {
                        if (scurito_[i0 + S(x)] || chi_[i0 + S(x)] || z_[i0 + S(x)] == COPERTO) continue;
                        const V3 d = v + passo * (x - r.x0);
                        double X, Y;
                        if (const double zv = static_cast<double>(z_[i0 + S(x)]); zv < 9000) {      // la terra è lì davvero: si torna, lungo il sole, all'altezza del piede
                            const double k_ = (d.z * zv - f.base) / sole_.z;
                            if (std::abs(k_ * sole_.z) > 60) continue;
                            X = d.x * zv - sole_.x * k_, Y = d.y * zv - sole_.y * k_;
                        } else {
                            if (d.z > -1e-5) continue;
                            const double t = f.base / d.z;
                            X = d.x * t, Y = d.y * t;
                        }
                        const V3 p = f.dentro({X - f.o.x, Y - f.o.y, 0});
                        if (!ripara(f, p, s, [&] { return f.mpp < 0.6 ? trama((e.x + X) * 0.7, (e.y + Y) * 0.7, 891) : 0.5; })) continue;
                        const Rampa smossa = riga[x] >= CAMPO.base ? CAMPO : TERRA;
                        const int bruno = riga[x] - smossa.base;                         // la terra smossa già buia non diventa un buco nero: le zolle si leggono ancora
                        scurito_[i0 + S(x)] = 1, riga[x] = bruno >= 0 && bruno < 4 ? smossa.in(bruno > 1 ? bruno - 1 : bruno) : scuro(riga[x], 2);
                    }
                }
            }
            for (int k : pila_[S(st)]) {
                const Cosino& f = cose[S(k)];
                const bool da_terra = f.che != Cosino::Che::chioma && f.che != Cosino::Che::camino;
                const V3 o = f.dentro({-f.o.x, -f.o.y, da_terra ? -f.base : -f.o.z}), s = f.dentro(sole_);
                const double u = f.mpp * o_.f / scala, neb = 15.0 * (1 - 0.90 / (1 + u * (1 + u * (0.5 + u * (0.16667 + u * 0.05))))) + 0.5;   // la stessa foschia del terreno
                const V3 passo = f.dentro(B * (-1 / o_.f));
                for (int y = std::max<int>(ya, f.y0); y < yb && y <= f.y1; ++y) {
                    std::uint8_t* riga = t_.riga(y);
                    const std::size_t i0 = S(y) * S(W);
                    const V3 v = f.dentro(A + B * ((o_.cx - f.x0 - 0.5) / o_.f) + C * ((o_.cy - y - 0.5) / o_.f));
                    for (int x = f.x0; x <= f.x1; ++x) {
                        float& z = z_[i0 + S(x)];
                        if (z <= f.z) continue;
                        Tocco q;
                        q.t = static_cast<double>(z);
                        if (!tocca(f, v + passo * (x - f.x0), o, s, q)) continue;
                        if (q.cotto && retino(x + 1, y + 2) < 0.25) q.r = ROSSO, q.l -= 0.02;
                        z = static_cast<float>(q.t), chi_[i0 + S(x)] = VERDE_;
                        const int n = std::clamp(static_cast<int>(neb + retino(x + 2, y + 1) - 0.5), 0, 15);
                        riga[x] = foschia(q.r.in(static_cast<int>(std::floor(q.l * q.r.gradini + (retino(x, y) - 0.5) * 0.95))), n);
                    }
                }
            }
        }
    });
}

}  // namespace kots
