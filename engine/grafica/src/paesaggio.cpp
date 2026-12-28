// Cielo, monti e pianura del Piave. Fiumi, paesi, strade, campi di volo e linea vengono dalla carta (nucleo/teatro); il minuto fra l'uno e l'altro è disegnato qui.

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <vector>

#include "fili.hpp"
#include "grafica/cielo.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/campagna.hpp"
#include "nucleo/campo.hpp"
#include "monti.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
double neve_da_ = 1e9;                   // la quota della neve di oggi: si scrive prima di dividere il quadro fra i fili
using namespace rampa;
std::uint8_t tono(Rampa r, double l, int x, int y) { return r.in(static_cast<int>(std::floor(l * r.gradini + (retino(x, y) - 0.5) * 0.95))); }

// da vicino il terreno ha grana: zolle, ciuffi, sassi
struct Lento {                     // i rumori che cambiano piano: da vicino bastano ai capi di ogni blocco di 8 pixel
    double zolle, ciuffi, altezza, bordo;
    static Lento in(double X, double Y, double mpp, bool erba, bool chiazze) {   // solo quelli che a questa distanza si vedono
        return {mpp < 0.05 ? trama(X * 1.1, Y * 1.1, 61) : mpp < 0.25 ? trama_fitta(X * 1.1, Y * 1.1, 61) : 0.5, mpp < 0.06 ? trama_fitta(X * 0.6, Y * 0.6, 63) : 0.5, erba ? trama_fitta(X * 0.45, Y * 0.45, 65) : 0.5, chiazze ? trama(X * 0.8, Y * 0.8, 77) : 0.5};
    }
    static Lento misto(const Lento& a, const Lento& b, double t) { return {a.zolle + (b.zolle - a.zolle) * t, a.ciuffi + (b.ciuffi - a.ciuffi) * t, a.altezza + (b.altezza - a.altezza) * t, a.bordo + (b.bordo - a.bordo) * t}; }
};
double vicino(double X, double Y, double mpp, double k, const Lento& n) { return k * (0.34 * (n.zolle - 0.5) + (mpp < 0.06 ? 0.42 * (trama_fitta(X * 14 + Y * 3, Y * 19, 62) - 0.5) * (0.35 + n.ciuffi) : 0.0)); }

struct Zolla { Rampa r; double l; };   // materiale e luce: il retino si mette sullo schermo

Rampa coppi(double q, double X, double Y, double mpp) {   // terracotta: cuoio con qualche punto rosso; i tetti vecchi, terra
    return q > 0.75 ? TERRA : grana(static_cast<int>(std::floor(X / mpp)), static_cast<int>(std::floor(Y / mpp)), 210) < 0.25 ? ROSSO : CUOIO;
}
// case, cortili e strade di un abitato: gli stessi lotti che da vicino si alzano in rilievo (nucleo/campagna); quelli battuti dai cannoni hanno muri senza tetto
Zolla abitato(double X, double Y, double mpp, const Teatro::Paese& p) {
    if (mpp >= 7) {                // di lontano: una grana di tetti
        const double q = grana(static_cast<int>(std::floor(X / mpp)), static_cast<int>(std::floor(Y / mpp)), 202);
        if (p.rovina && q < 0.70) return Zolla{q < 0.35 ? TERRA : CAMPO, q < 0.35 ? 0.34 : 0.70};
        return q < 0.62 ? Zolla{coppi(q / 0.62, X, Y, mpp), 0.42 + 0.34 * q} : q < 0.84 ? Zolla{CAMPO, 0.62} : Zolla{PRATO, 0.36};
    }
    const Borgo::Dove d = Borgo(p).dove(X, Y);
    switch (d.che) {
        case Borgo::Che::via: return p.laguna ? Zolla{ACQUA, 0.44 + 0.2 * trama(X / 9, Y / 9, 203)} : Zolla{CAMPO, 0.62 + 0.20 * (trama(X / 6, Y / 6, 204) - 0.5) + (mpp < 0.5 ? 0.12 * (trama_fitta(X, Y, 204) - 0.5) : 0.0)};
        case Borgo::Che::piazza: return Zolla{CAMPO, 0.66 + 0.2 * (trama(X / 8, Y / 8, 205) - 0.5)};
        case Borgo::Che::orto: {
            const double n = trama(X / 5, Y / 5, 206);
            if (mpp < 0.8 && n < 0.42) return Zolla{TERRA, 0.38 + 0.10 * std::sin(Y * 5.2) + 0.2 * n};   // le vanghe
            return Zolla{PRATO, 0.30 + 0.35 * n};
        }
        case Borgo::Che::vuoto: return Zolla{TERRA, 0.36 + 0.2 * (trama(X / 5, Y / 5, 206) - 0.5)};
        case Borgo::Che::rudere: {
            if (std::abs(d.di_lato) > d.semi_lato - 0.7) return Zolla{CAMPO, 0.72};
            const double n = trama(X / 2.2, Y / 2.2, 207);
            return Zolla{n > 0.5 ? TERRA : CAMPO, 0.26 + 0.30 * trama(X / 3, Y / 3, 208)};
        }
        case Borgo::Che::casa: break;
    }
    const bool sole_ = d.di_lato < 0;                                                // la falda verso il sole è chiara
    return Zolla{coppi(std::fmod(d.caso * 37, 1.0), X, Y, mpp), (sole_ ? 0.62 : 0.38) + 0.14 * (d.caso - 0.5) + (mpp < 0.8 ? 0.14 * (trama(X * 0.6, Y * 0.6, 209) - 0.5) : 0.0)};
}

// Dall'alto: i tetti nei posti dove stanno davvero (nucleo/campo.cpp), l'ombra accanto, l'erba consumata dalle ruote. Da vicino i tetti lasciano il posto alle figure
Zolla campo_di_volo(double X, double Y, double mpp, const Teatro::Campo& c) {
    static const std::vector<std::vector<Cosa>> piante = [] {
        std::vector<std::vector<Cosa>> r;
        for (const auto& k : Teatro::piave().campi) r.push_back(Base::pianta(k));
        return r;
    }();
    const double cx = std::cos(c.prua), sx = std::sin(c.prua), u = (X - c.x) * cx + (Y - c.y) * sx, v = -(X - c.x) * sx + (Y - c.y) * cx;
    if (v > 140 && v < 222) {
        const auto& te = Teatro::piave().campi;
        double sporco = 0;
        for (const Cosa& o : piante[static_cast<std::size_t>(&c - te.data())]) {
            if (o.tipo > Arredo::baracca) continue;
            const double dx = X - o.pos.x, dy = Y - o.pos.y;
            if (std::abs(dx) + std::abs(dy) > 60) continue;
            const double a = dx * std::cos(o.prua) + dy * std::sin(o.prua), b = -dx * std::sin(o.prua) + dy * std::cos(o.prua);
            if (std::abs(a) < o.semi.x && std::abs(b) < o.semi.y) {
                if (mpp < 0.6) return Zolla{TERRA, 0.36 + 0.2 * (trama(X / 1.5, Y / 1.5, 215) - 0.5)};   // il pavimento
                const bool sole_ = -(o.pos.x - X) * 0.35 + (o.pos.y - Y) * 0.70 < 0;
                return o.tipo == Arredo::baracca ? Zolla{TERRA, sole_ ? 0.40 : 0.22} : Zolla{CAMPO, sole_ ? 0.94 : 0.70};
            }
            if (mpp >= 0.6 && std::abs(a) < o.semi.x + 2.0 * o.semi.z && std::abs(b) < o.semi.y + 2.0 * o.semi.z) {   // l'ombra, dalla parte opposta al sole
                const double t = 2 * o.semi.z / 0.62, xs = X + 0.35 * t * 0.6, ys = Y - 0.70 * t * 0.6, as = (xs - o.pos.x) * std::cos(o.prua) + (ys - o.pos.y) * std::sin(o.prua), bs = -(xs - o.pos.x) * std::sin(o.prua) + (ys - o.pos.y) * std::cos(o.prua);
                if (std::abs(as) < o.semi.x && std::abs(bs) < o.semi.y) return Zolla{PRATO, 0.20};
            }
            if (a > 0 && a < o.semi.x + 26) sporco = std::max(sporco, liscio(o.semi.y + 3, o.semi.y - 3, std::abs(b)) * liscio(o.semi.x + 26, o.semi.x + 4, a));   // il passaggio degli aerei
        }
        const double n = trama(X / 9, Y / 9, 216);
        if (sporco * 1.15 > n + 0.15) return Zolla{CAMPO, 0.52 + 0.35 * (trama(X / 2.5, Y / 2.5, 217) - 0.5)};
        if (std::abs(v - 164) < 2.3 + 2 * (n - 0.5) && std::abs(u) < 262) return Zolla{CAMPO, 0.66 + 0.2 * (n - 0.5)};   // la pista battuta davanti alle tende
    }
    const double e = std::hypot(u / 330, (v - 20) / 95), n = trama(X / 30, Y / 30, 211);
    if (e < 0.55 + 0.6 * n) return Zolla{n > 0.52 ? CAMPO : PRATO, (n > 0.52 ? 0.55 : 0.52) + 0.26 * (trama(X / 6, Y / 11, 213) - 0.5) + 0.5 * (n - 0.5)};   // l'erba consumata dalle ruote
    return Zolla{PRATO, 0.58 + 0.05 * (std::sin(u / 9) > 0 ? 1 : -1) + 0.22 * (trama(X / 14, Y / 14, 212, mpp < 3 ? 4 : 2) - 0.5)};
}


double chioma(double X, double Y) {                                                 // le chiome viste da sopra: palline illuminate di fianco
    double l = 0.02;
    const int ci = static_cast<int>(std::floor(X / 6.5)), cj = static_cast<int>(std::floor(Y / 6.5));
    double vicino_ = 1;
    for (int k = 0; k < 9; ++k) {
        const int i = ci + k % 3 - 1, j = cj + k / 3 - 1;
        const double r = 2.7 + 1.9 * grana(i, j, 261), dx = X - (i + 0.2 + 0.6 * grana(i, j, 262)) * 6.5, dy = Y - (j + 0.2 + 0.6 * grana(i, j, 263)) * 6.5, e = (dx * dx + dy * dy) / (r * r);
        if (e < vicino_) vicino_ = e, l = 0.24 + 0.15 * (dx * 0.45 - dy * 0.89) / r - 0.14 * e + 0.14 * (grana(i, j, 264) - 0.5);
    }
    return l;
}

Zolla suolo(double X, double Y, double mpp) {
    const Teatro& te = Teatro::piave();
    const Teatro::Qui q = te.qui(X, Y);
    const Teatro::Paese* paese = q.paese >= 0 ? &te.paesi[static_cast<std::size_t>(q.paese)] : nullptr;
    const bool in_paese = paese && Campagna::in_paese(q, X, Y);
    if (in_paese && q.fiume > 4) {
        if (q.strada < std::max(4.0, 0.45 * mpp) && !paese->laguna) return Zolla{CAMPO, 0.82};
        return abitato(X, Y, mpp, *paese);
    }
    // --- mare e laguna
    const bool acqua = q.area >= 0 && q.area < 100;
    if (acqua && te.acque[static_cast<std::size_t>(q.area)].laguna) {
        const double b = trama(X / 420, Y / 420, 221, 4), c = std::abs(trama(X / 900, Y / 900, 222, 3) - 0.5);
        if (b > 0.60 && c > 0.03) return Zolla{PRATO, 0.42 + 0.35 * trama(X / 30, Y / 30, 223)};   // barene
        return Zolla{ACQUA, 0.52 + 0.30 * (b - 0.4) - (c < 0.03 ? 0.16 : 0.0) + 0.06 * trama(X / 18, Y / 7, 224)};
    }
    if (acqua) return Zolla{ACQUA, 0.30 + 0.10 * trama(X / 700, Y / 500, 225) + 0.10 * trama(X / 26, Y / 9, 226, 2)};
    if (!te.acque.empty() && te.acque[0].dentro(X + 55, Y - 55)) return Zolla{CAMPO, 0.90 + 0.08 * trama(X / 12, Y / 12, 227)};   // la spiaggia
    // --- fiumi
    const double riva = q.fiume < 60 ? Teatro::riva(q, X, Y) : q.fiume, asse = q.asse;
    if (riva < 0) {
        if (q.intreccio < 0.25) return Zolla{ACQUA, 0.44 + 0.12 * trama(X / 14, Y / 14, 73, 2) + 0.14 * liscio(-8, 0, riva)};
        const double canale = Teatro::canale(q);
        if (canale < 1) return Zolla{ACQUA, 0.60 - 0.30 * (1 - canale * canale) + 0.10 * trama(X / 14, Y / 14, 73, 2)};
        const double isola = trama(X / 210, Y / 120, 74, 3) + 0.10 * liscio(900, 300, std::abs(asse)) * (q.largo > 850 ? 1.0 : 0.0);   // le Grave di Papadopoli
        if (isola > 0.62) return Zolla{PRATO, 0.42 + 0.35 * trama(X / 12, Y / 12, 75, 2)};
        return Zolla{CAMPO, 0.70 + 0.35 * (trama(X / 45, Y / 30, 76, mpp < 4 ? 4 : 2) - 0.4) + (canale < 1.5 ? -0.12 : 0)};
    }
    if (q.fiume < 60 && q.largo > 60 && q.intreccio < 0.3 && riva > 28 && riva < 46) return Zolla{PRATO, riva < 37 ? 0.70 : 0.30};   // l'argine
    // --- la guerra: due linee per riva, camminamenti, crateri sempre più radi
    const double fr = std::abs(q.fronte);
    if (fr < 2600) {
        const bool fiume_fronte = q.fiume < 1200 && q.largo > 60;
        const double d = fiume_fronte ? riva : fr - 60, lungo_ = 0.75 * X - 0.66 * Y;   // il verso medio della linea: lungo il fiume le anse farebbero nodi
        const double zig = 5.0 * std::abs(std::remainder(lungo_ / 17.0, 2.0)) - 2.5 + 26 * (trama(lungo_ / 240, 3, 231, 2) - 0.5);
        for (const double linea : {54.0, 470.0}) {
            const double t = std::abs(d - linea - zig);
            if (t < std::max(1.1, 0.34 * mpp) && mpp < 9) return Zolla{TERRA, 0.20};
            if (t < 2.8 && mpp < 3) return Zolla{CAMPO, 0.72 + 0.2 * trama(X / 3, Y / 3, 232)};
        }
        if (d > 54 && d < 470 && mpp < 6 && std::abs(std::remainder(lungo_ + 9 * std::sin(d / 11), 390)) < std::max(0.9, 0.3 * mpp)) return Zolla{TERRA, 0.24};
        const double folti = 0.62 * std::exp(-std::max(0.0, d) / 520);
        if (mpp < 5 && folti > 0.02) {
            // un cratere può sporgere dalla sua casella: si guardano anche le otto vicine, e vince quello in cui si è più dentro
            const int ci = static_cast<int>(std::floor(X / 17)), cj = static_cast<int>(std::floor(Y / 17));
            double e = 9, r = 1, dx = 0, dy = 0, c = 1;
            for (int b = cj - 1; b <= cj + 1; ++b)
                for (int a = ci - 1; a <= ci + 1; ++a) {
                    const double k = grana(a, b, 233);
                    if (k >= folti) continue;
                    const double r_ = (1.6 + 5.0 * grana(a, b, 234)) * std::sqrt(std::min(1.0, (folti - k) / 0.04));   // dove si diradano sono anche più piccoli: nessuno resta tagliato a metà
                    const double x_ = X - (a * 17 + 4 + 9 * grana(a, b, 235)), y_ = Y - (b * 17 + 4 + 9 * grana(a, b, 236));
                    if (r_ < 0.4 || std::max(std::abs(x_), std::abs(y_)) > 1.9 * r_) continue;
                    if (const double e_ = std::sqrt(x_ * x_ + y_ * y_) / r_; e_ < e) e = e_, r = r_, dx = x_, dy = y_, c = k;
                }
            if (e < 1) return Zolla{e < 0.40 && c < folti * 0.14 ? ACQUA : TERRA, e < 0.40 && c < folti * 0.14 ? 0.26 : 0.34 + 0.26 * (dy - dx) / r + 0.16 * (trama(X * 1.3, Y * 1.3, 242, 2) - 0.5)};
            if (e < 1.18 + 0.7 * trama(X / 2.2, Y / 2.2, 237)) return Zolla{CAMPO, 0.50 + 0.22 * trama(X / 2, Y / 2, 237)};
        }
        if (trama(X / 75, Y / 75, 238, mpp < 6 ? 4 : 2) < 0.28 + 0.42 * folti) return Zolla{trama(X / 20, Y / 20, 239) > 0.55 ? TERRA : CAMPO, 0.42 + 0.22 * trama(X / 9, Y / 9, 240, 2)};   // la terra rivoltata
    }
    // --- campi di volo, ferrovie, strade maestre coi loro pioppi
    if (q.campo >= 0) return campo_di_volo(X, Y, mpp, te.campi[static_cast<std::size_t>(q.campo)]);
    if (q.ferro < std::max(2.6, 0.32 * mpp) && mpp < 40) return Zolla{TERRA, mpp < 0.4 && std::abs(q.ferro - 0.75) < 0.10 ? 0.85 : 0.34};
    if (q.strada < std::max(3.4, 0.45 * mpp) && (mpp < 9 || grana(static_cast<int>(X / mpp), static_cast<int>(Y / mpp), 64) > 0.35)) return Zolla{CAMPO, 0.84};
    if (q.strada > 4.8 && q.strada < 11.6 && mpp < 4 && versante(X, Y) == Versante::coltivo && std::hypot(std::remainder(q.lungo_strada, 11.0), q.strada - 8.2) < 2.6 + trama(X / 2, Y / 2, 241)) return Zolla{PRATO, 0.20 + 0.18 * trama(X / 2, Y / 2, 241)};
    // --- i colli e i monti: bosco, pascolo, ghiaione e roccia secondo la quota e la pendenza. Qui c'è solo la materia: la luce del versante si aggiunge sullo schermo
    const Rilievo& ri = Rilievo::piave();
    if (const double h = ri.quota(X, Y); h >= 4) {
        const double rip = ri.ripido(X, Y);
        if (h > 40 && h < 420 && q.area >= 100 && mpp < 12 && te.boschi[static_cast<std::size_t>(q.area - 100)].nome == "MONTELLO" && std::abs(std::remainder(X + 0.12 * Y, 610)) < std::max(2.4, 0.45 * mpp)) return Zolla{CAMPO, 0.72};   // le «prese», diritte da nord a sud
        const Versante che = versante(X, Y, h, rip);
        if (const double su = h - neve_da_ + 190 * (trama(X / 260, Y / 260, 980, 3) - 0.5) - 260 * liscio(0.7, 1.5, rip); su > 0 && che != Versante::coltivo) {      // la neve: a chiazze al limite, e sulle pareti non si ferma
            const double qui_ = trama(X / 19, Y / 19, 981, mpp < 6 ? 3 : 1), piena = liscio(0, 260, su);
                        if (che == Versante::bosco ? (mpp < 3 ? chioma(X, Y) < 0.13 && qui_ < 0.30 + 0.5 * piena : qui_ < 0.30 + 0.15 * piena) : qui_ < 0.30 + 0.75 * piena - (che == Versante::roccia ? 0.25 : 0.0))
                return Zolla{NUBE, 0.74 + 0.16 * (trama(X / 45, Y / 45, 982, 2) - 0.5) + (mpp < 2 ? 0.08 * (trama(X / 3, Y / 3, 983, 2) - 0.5) : 0.0)};
        }
        switch (che) {
            case Versante::bosco: return Zolla{PRATO, 0.17 - 0.07 * abeti(X, Y, h) + (mpp < 3 ? chioma(X, Y) : 0.26 * trama(X / 9, Y / 9, 259, 2)) + 0.16 * (trama(X / 170, Y / 170, 253) - 0.5)};
            case Versante::prato:
                if (mpp < 1.2 && h > 250) {                                    // il pascolo da vicino: sassi che affiorano, ciuffi, sentieri delle bestie
                    const double s = trama(X / 1.9, Y / 1.9, 971, 2), dove_ = trama(X / 47, Y / 47, 972);
                    if (s > 0.80 - 0.16 * dove_) return Zolla{GRIGIOVERDE, 0.66 + 0.9 * (s - 0.7)};
                    if (mpp < 0.6 && std::abs(trama(X / 38, Y / 38, 973) - 0.5) < 0.007 && dove_ > 0.52) return Zolla{CAMPO, 0.56};
                }
                return Zolla{PRATO, 0.52 + (mpp < 1.2 ? 0.22 * (trama(X / 2.6, Y / 2.6, 974, 2) - 0.5) : 0.0) + 0.24 * (trama(X / 90, Y / 90, 254, 3) - 0.5) + 0.16 * (trama(X / 11, Y / 11, 255, 2) - 0.5) + 0.05 * liscio(1300, 1900, h)};
            case Versante::ghiaione: { const double n = trama(X / 60, Y / 60, 256, 3); return n > 0.60 ? Zolla{PRATO, 0.56} : Zolla{CAMPO, 0.66 + 0.30 * (n - 0.4) + 0.14 * (trama(X / 8, Y / 8, 257, 2) - 0.5)}; }
            case Versante::roccia: {                                           // calcare: bancate chiare, colature scure, crepe; il giallo dove si è staccata da poco
                const double strato = trama(X / 240, Y / 240, 251, 2), n = trama(X / 34, Y / 34, 252, mpp < 8 ? 4 : 2), storta = h + 9 * (trama(X / 60, Y / 60, 975, 2) - 0.5);
                if (n < 0.36 && h < 1900) return Zolla{PRATO, 0.22 + 0.2 * n + (mpp < 2 ? 0.20 * (trama(X / 2.2, Y / 2.2, 976, 2) - 0.5) : 0.0)};      // mughi e ciuffi fra le cenge
                double l = 0.60 + 0.42 * (n - 0.5);
                if (mpp < 6) {
                    const double banco = storta / 6.5 - std::floor(storta / 6.5);
                    l += banco < 0.13 ? -0.20 : banco > 0.86 ? 0.10 : 0.0;                                                 // il labbro della bancata prende luce, sotto c'è l'ombra
                    l -= 0.16 * liscio(0.62, 0.80, trama((X - Y) / 5.5, storta / 34, 977, 2));                             // colature d'acqua, dritte in giù
                }
                if (mpp < 2) {
                    if (std::abs(trama(X / 7, Y / 7, 978, 2) - 0.5) < 0.016) l -= 0.22;
                    l += 0.26 * (trama(X / 1.3, (Y + 1.7 * h) / 1.3, 979, 2) - 0.5);
                }
                return strato + 0.5 * (n - 0.5) > 0.66 ? Zolla{CAMPO, l} : strato + 0.6 * (n - 0.5) < 0.58 ? Zolla{GRIGIOVERDE, l + 0.06} : Zolla{NUBE, l - 0.30};
            }
            case Versante::coltivo: break;
        }
    }
    if (q.area >= 100) {
        const auto& b = te.boschi[static_cast<std::size_t>(q.area - 100)];
        if (!b.monte && b.colle <= 0 && bosco_fitto(X, Y)) return Zolla{PRATO, 0.16 + (mpp < 3 ? chioma(X, Y) : 0.26 * trama(X / 7, Y / 7, 259, 2) + 0.10)};   // i boschi della pianura
    }
    // appezzamenti lunghi e stretti, girati a blocchi
    const Appezzamento ap = Appezzamento::in(X, Y);
    const double k = ap.k, v = ap.v;
    if (strada_bianca(X, Y) < std::max(2.6, 0.45 * mpp) && (mpp < 9 || grana(static_cast<int>(X / mpp), static_cast<int>(Y / mpp), 64) > 0.45)) return Zolla{CAMPO, 0.80};
    if (mpp < 12)                  // cascinali: l'aia battuta e i tre tetti
        if (const Cascina c = Cascina::presso(X, Y); c.c_e && c.distanza(X, Y) < 1.5 * (trama(X / 3, Y / 3, 84) - 0.2)) {
            for (const Cosa& o : c.case_) {
                const double a = (X - o.pos.x) * std::cos(o.prua) + (Y - o.pos.y) * std::sin(o.prua), b = -(X - o.pos.x) * std::sin(o.prua) + (Y - o.pos.y) * std::cos(o.prua);
                if (std::abs(a) > o.semi.x || std::abs(b) > o.semi.y) continue;
                if (o.tipo == Arredo::rudere) return std::abs(a) > o.semi.x - 0.7 || std::abs(b) > o.semi.y - 0.7 ? Zolla{CAMPO, 0.72} : Zolla{TERRA, 0.36};
                return Zolla{coppi((o.seme % 97) / 97.0, X, Y, mpp), b * std::cos(o.prua) + a * std::sin(o.prua) < 0 ? 0.62 : 0.40};
            }
            const double n = trama(X / 4, Y / 4, 89);
            return n > 0.66 ? Zolla{PRATO, 0.40 + 0.3 * (n - 0.6)} : Zolla{CAMPO, 0.56 + 0.30 * (n - 0.5) + (mpp < 0.4 ? 0.14 * (trama_fitta(X * 1.3, Y * 1.3, 89) - 0.5) : 0.0)};
        }
    const double bordo = ap.bordo(), siepe = trama(X / 9, Y / 9, 85, 2);
    if (bordo < std::max(mpp < 0.8 ? 1.2 : 2.2, 0.5 * mpp) + (mpp < 0.8 ? 1.4 : 3) * siepe && k > 0.25) return Zolla{PRATO, 0.26 + 0.20 * siepe};   // siepi e gelsi: da vicino solo il piede
    const double grano = trama(X / 24, Y / 24, 86, mpp < 3 ? 4 : 2) - 0.5;
    if (k < 0.30) {   // viti maritate: filari
        const double f = std::remainder(v, 9.0);
        const bool filare = mpp < 7 ? std::abs(f) < 1.7 : false;
        if (mpp >= 7) return Zolla{PRATO, 0.47 + 0.22 * grano};
        return filare ? Zolla{PRATO, 0.34 + 0.20 * grano} : Zolla{PRATO, 0.56 + 0.25 * grano};
    }
    if (k < 0.62) return Zolla{PRATO, 0.50 + 0.40 * (k - 0.45) + 0.30 * grano};
    const double solco = mpp < 1.2 ? 0.05 * std::sin(v * 3.0) : 0.0;
    return Zolla{CAMPO, 0.44 + 0.60 * (k - 0.62) + 0.24 * grano + solco};
}
}  // namespace

// Il terreno a tessere: 64×64 punti per tessera, livelli di dettaglio a potenze di due (il più fine, 1/16 di metro). Si dipingono solo le tessere
// che la camera vede e non ha già; poi lo schermo le rilegge.
namespace {
struct Punto_t { std::uint8_t rampa; std::int8_t luce; };   // luce in centesimi − 0,5
constexpr int LATO_T = 64, FINE = -4;
const Rampa MATERIE[]{ACQUA, PRATO, CAMPO, ROSSO, TERRA, MONTE, CUOIO, GRIGIOVERDE, NUBE};
struct Tessera {
    std::array<Punto_t, static_cast<std::size_t>(LATO_T) * LATO_T> p;
    int liv = 0, i = 0, j = 0;
    unsigned usata = 0;
};
using Chiave = std::uint64_t;
Chiave chiave(int liv, int i, int j) { return (static_cast<Chiave>(liv + 16) << 56) | (static_cast<Chiave>(static_cast<std::uint32_t>(i) & 0xfffffffu) << 28) | (static_cast<std::uint32_t>(j) & 0xfffffffu); }
struct Mescola { std::size_t operator()(Chiave k) const { return static_cast<std::size_t>((k ^ (k >> 31)) * 0x9E3779B97F4A7C15ull); } };
struct Tessere {
    std::unordered_map<Chiave, std::unique_ptr<Tessera>, Mescola> t;
    unsigned quadro = 0;
};
void dipingi_tessera(Tessera& t) {
    const double m = std::ldexp(1.0, t.liv);
    for (int b = 0; b < LATO_T; ++b)
        for (int a = 0; a < LATO_T; ++a) {
            const Zolla z = suolo((t.i * static_cast<double>(LATO_T) + a + 0.5) * m, (t.j * static_cast<double>(LATO_T) + b + 0.5) * m, m);
            std::uint8_t r = 0;
            while (r + 1u < std::size(MATERIE) && MATERIE[r].base != z.r.base) ++r;
            t.p[static_cast<std::size_t>(b * LATO_T + a)] = {r, static_cast<std::int8_t>(std::clamp(static_cast<int>(std::lround((z.l - 0.5) * 100)), -127, 127))};
        }
}
struct Pennellata {                     // una chiazza coi conti già fatti: distanza dall'asse senza divisioni né radici, salvo oltre i capi
    const Chiazza* c;
    double ux, uy, lungo;          // versore e lunghezza dell'asse
    explicit Pennellata(const Chiazza& q) : c(&q), ux(q.b.x - q.a.x), uy(q.b.y - q.a.y), lungo(std::sqrt(ux * ux + uy * uy)) {
        if (lungo > 0) ux /= lungo, uy /= lungo;
    }
    double scarto(double X, double Y) const {
        const double x = X - c->a.x, y = Y - c->a.y, t = x * ux + y * uy;
        if (t >= 0 && t <= lungo && lungo > 0) return std::abs(ux * y - uy * x);
        const double k = std::clamp(t, 0.0, lungo), dx = x - ux * k, dy = y - uy * k;
        return std::sqrt(dx * dx + dy * dy);
    }
};
// Le chiazze in una griglia: crateri, strade e sentieri possono essere centinaia, e ogni blocco di pixel guarda solo quelle del suo riquadro
struct Casellario {
    const std::vector<Pennellata>& q;
    double x0 = 0, y0 = 0, lato = 64;
    int nx = 0, ny = 0;
    std::vector<int> da, chi;
    static double tocca(const Chiazza& c) { return std::max(c.r * 1.5, c.r + (c.tipo == Chiazza::Tipo::macerie ? 2.0 : 0.0)); }
    explicit Casellario(const std::vector<Pennellata>& s) : q(s) {
        if (q.size() < 12) return;              // poche: si guardano tutte
        double x1 = -1e18, y1 = -1e18;
        x0 = y0 = 1e18;
        for (const auto& p : q) {
            const double r = tocca(*p.c);
            x0 = std::min({x0, p.c->a.x - r, p.c->b.x - r}), x1 = std::max({x1, p.c->a.x + r, p.c->b.x + r});
            y0 = std::min({y0, p.c->a.y - r, p.c->b.y - r}), y1 = std::max({y1, p.c->a.y + r, p.c->b.y + r});
        }
        lato = std::max(64.0, std::max(x1 - x0, y1 - y0) / 192);
        nx = static_cast<int>((x1 - x0) / lato) + 1, ny = static_cast<int>((y1 - y0) / lato) + 1;
        da.assign(static_cast<std::size_t>(nx * ny) + 1, 0);
        auto ognuna = [&](auto f) {
            for (std::size_t k = 0; k < q.size(); ++k) {
                const Chiazza& c = *q[k].c;
                const double r = tocca(c), oltre = r + lato * 0.7072;
                const int i0 = casa(std::min(c.a.x, c.b.x) - r - x0, nx), i1 = casa(std::max(c.a.x, c.b.x) + r - x0, nx), j0 = casa(std::min(c.a.y, c.b.y) - r - y0, ny), j1 = casa(std::max(c.a.y, c.b.y) + r - y0, ny);
                for (int j = j0; j <= j1; ++j)
                    for (int i = i0; i <= i1; ++i)
                        if ((i0 == i1 && j0 == j1) || q[k].scarto(x0 + (i + 0.5) * lato, y0 + (j + 0.5) * lato) <= oltre) f(static_cast<std::size_t>(j * nx + i), static_cast<int>(k));
            }
        };
        ognuna([&](std::size_t n, int) { ++da[n + 1]; });
        for (std::size_t n = 1; n < da.size(); ++n) da[n] += da[n - 1];
        chi.resize(static_cast<std::size_t>(da.back()));
        std::vector<int> dove(da.begin(), da.end() - 1);
        ognuna([&](std::size_t n, int k) { chi[static_cast<std::size_t>(dove[n]++)] = k; });
    }
    int casa(double v, int n) const { return std::clamp(static_cast<int>(std::floor(v / lato)), 0, n - 1); }
    // le prime otto, nell'ordine in cui sono state date, che un cerchio può toccare
    int sotto(double X, double Y, double R, double mpp, const Pennellata** via) const {
        int n = 0;
        auto prova = [&](const Pennellata& p) {
            if (p.c->r < 0.10 * mpp || p.scarto(X, Y) >= tocca(*p.c) + R) return;      // più sottile di un quinto di pixel: non si vede
            int k = n;
            while (k > 0 && via[k - 1] > &p) --k;
            if ((k > 0 && via[k - 1] == &p) || k == 8) return;
            for (int m = std::min(n, 7); m > k; --m) via[m] = via[m - 1];
            via[k] = &p, n = std::min(8, n + 1);
        };
        if (da.empty()) {
            for (const auto& p : q) prova(p);
            return n;
        }
        if (X + R < x0 || Y + R < y0 || X - R > x0 + nx * lato || Y - R > y0 + ny * lato) return 0;
        const int i0 = casa(X - R - x0, nx), i1 = casa(X + R - x0, nx), j0 = casa(Y - R - y0, ny), j1 = casa(Y + R - y0, ny);
        if ((i1 - i0 + 1) * (j1 - j0 + 1) > 30) {
            for (const auto& p : q) prova(p);
            return n;
        }
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i)
                for (int k = da[static_cast<std::size_t>(j * nx + i)], f = da[static_cast<std::size_t>(j * nx + i) + 1]; k < f; ++k) prova(q[static_cast<std::size_t>(chi[static_cast<std::size_t>(k)])]);
        return n;
    }
};
void modifica(const Pennellata& q_, double X, double Y, double mpp, V3 sole, double bordo_, Rampa& ra, double& luce, double& folta) {
    const Chiazza& c = *q_.c;
    if (c.tipo == Chiazza::Tipo::telo) {   // teli bianchi stesi e fermati coi picchetti: angoli vivi
        const double x = X - c.a.x, y = Y - c.a.y, t_ = x * q_.ux + y * q_.uy, l = q_.ux * y - q_.uy * x;
        if (t_ < 0 || t_ > q_.lungo || std::abs(l) > c.r) return;
        ra = BIANCO, folta = 0, luce = 0.90 + 0.16 * (bordo_ - 0.5) + (mpp < 0.04 ? 0.05 * std::sin(l * 21) : 0.0);
        if (mpp < 0.05 && std::abs(std::remainder(t_, 3.0)) < 0.05) luce -= 0.25;   // le giunte
        return;
    }
    const double d = q_.scarto(X, Y);
    if (d > (c.tipo == Chiazza::Tipo::cratere ? 1.92 * c.r : c.tipo == Chiazza::Tipo::macerie ? c.r + 2.7 : c.r + 1.0)) return;   // fuori anche nel caso più largo
    const double n = bordo_ - 0.5, n2 = mpp < 0.08 ? trama_fitta(X * 5, Y * 5, 78) - 0.5 : 0.0, n3 = mpp < 0.02 ? trama_fitta(X * 31, Y * 31, 79) - 0.5 : 0.0;
    if (c.tipo == Chiazza::Tipo::strada) {
        const double bordo = c.r + 0.9 * n;
        if (d > bordo) return;
        ra = CAMPO, folta = d > bordo - 0.5 ? 0.35 : 0.0;
        const double solco = std::exp(-std::pow((d - 0.78) / 0.20, 2));                      // due solchi di ruota, più chiari
        luce = 0.66 + 0.10 * solco + 0.24 * n + 0.22 * n2 + 0.34 * n3 - 0.10 * liscio(0.6, 0.0, bordo - d);
        if (d < 0.36 + 0.3 * n && n2 > -0.03) ra = PRATO, luce = 0.42 + 0.3 * n2, folta = 0.45;   // l'erba in mezzo
        if (n3 > 0.17) luce += 0.16;                                                             // ghiaia
    } else if (c.tipo == Chiazza::Tipo::battuta) {
        if (d > c.r + 1.5 * n + 0.5 * n2) return;
        ra = CAMPO, folta = d > c.r * 0.86 ? 0.30 : 0.0, luce = 0.42 + 0.30 * n + 0.26 * n2 + 0.24 * n3;
    } else if (c.tipo == Chiazza::Tipo::bruciata) {   // cenere e stoppie nere; l'erba ricresce a ciuffi, dal bordo
        const double q = d / c.r + 0.45 * n + 0.22 * n2;
        if (q > 1.05 || n2 + 0.5 * n + 0.5 > c.fresca * 1.35 - 0.25 * q * (1 - c.fresca)) return;
        const bool cenere = q < 0.55 && c.fresca > 0.7 && n2 > 0.12;
        ra = cenere ? GRIGIOAZZURRO : TERRA, folta = q > 0.85 ? 0.25 : 0.0, luce = cenere ? 0.46 + 0.3 * n3 : 0.07 + 0.16 * liscio(0.6, 1.05, q) + 0.14 * n2 + 0.10 * n3 + 0.12 * (1 - c.fresca);
    } else if (c.tipo == Chiazza::Tipo::macerie) {    // la pianta della casa: calcinacci dentro, coppi rotti anche fuori. L'asse va da testata a testata
        const double x = X - c.a.x, y = Y - c.a.y, fuori = std::max(std::abs(x * q_.ux + y * q_.uy - q_.lungo / 2) - q_.lungo / 2, std::abs(q_.ux * y - q_.uy * x) - c.r);
        const double k = trama_fitta(X * 2.3, Y * 2.3, 80);
        if (fuori > 0 && k < 0.60 + 0.16 * fuori - 0.3 * n) return;
        if (fuori > 2.6) return;
        const bool muro = fuori < 0 && fuori > -std::max(0.6, 0.6 * mpp);
        ra = muro ? CAMPO : k > 0.60 ? CUOIO : k > 0.47 ? CAMPO : TERRA, folta = 0, luce = (muro ? 0.66 : k > 0.60 ? 0.46 : k > 0.47 ? 0.56 : 0.34) + 0.26 * n + 0.24 * n2 + 0.25 * n3;
    } else {   // cratere: la conca prende luce dal lato opposto al sole, l'orlo dal lato del sole
        const double q = d / c.r + 0.35 * n + 0.16 * n2;
        if (q > 1.65 || (c.fresca < 1 && n2 + 0.6 * n + 0.5 > 0.15 + 1.2 * c.fresca - 0.25 * q)) return;                 // sull'orlo l'erba torna per prima
        const double dx = (X - c.a.x) / std::max(0.05, d), dy = (Y - c.a.y) / std::max(0.05, d), v = dx * sole.x + dy * sole.y, conca = q < 1 ? -std::sin(PI * std::min(1.0, q)) : std::sin(PI * (q - 1) / 0.65);
        if (q > 1.25 && n2 + n3 < 0.05) return;                                                    // zolle sparse
        ra = TERRA, folta = 0, luce = 0.34 - 0.10 * liscio(0.7, 0.0, q) + 0.42 * v * conca + 0.26 * n2 + 0.24 * n3;
    }
}
struct Vista_t {                       // il punto di terra sotto un pixel
    double X, Y, lungo, mpp;
    int liv;
};
Vista_t a_terra(const Occhio& o, V3 d) {
    Vista_t v;
    const double h = std::max(0.25, o.pos.z);
    v.lungo = h / -d.z, v.X = o.pos.x + d.x * v.lungo, v.Y = o.pos.y + d.y * v.lungo, v.mpp = v.lungo / o.f;
    v.liv = std::clamp(std::ilogb(v.mpp * std::sqrt(v.lungo / h) * 1.15), FINE, 10);   // media geometrica fra largo e lungo
    return v;
}
}  // namespace

// Cielo, nubi e monti non cambiano da un quadro all'altro: si dipingono una volta su un panorama (azimut × elevazione) e si rileggono.
// Il panorama tiene la luce con la virgola, così il retino resta quello dello schermo.
namespace {
struct Panorama {
    static constexpr int AZ = 6144, EL = 1536;
    static constexpr double PASSO_AZ = 2 * PI / AZ, BASSO = -0.005, PASSO_EL = (PI / 2 - BASSO) / EL;
    struct Punto { std::uint8_t rampa = 0, foschia = 0; std::int16_t luce = 0; };
    std::vector<Punto> d;
    V3 sole;
};
// file di cumuli: ogni banco ha la sua base. L'azimut entra come punto su un cerchio, così il panorama si chiude senza cucitura
double cumulo(double az, double e) {
    const double cx = std::cos(az), cy = std::sin(az), banco = nuvole(cx * 2.4 + 9, cy * 2.4 + 9, 96, 2), base = 0.055 + 0.10 * rumore(cx * 1.4 + 5, cy * 1.4 + 5, 98), h = 0.02 + 0.26 * std::max(0.0, banco - 0.42);
    const double z = (e - base) / h;
    if (z < 0 || z > 2.2) return -1.0;
    const double k = az < -PI + 0.35 ? liscio(-PI, -PI + 0.35, az) : 1.0;   // in quest'arco le due estremità si fondono
    auto corpo = [&](double q) { return 0.62 * nuvole(q * 13, e * 21, 97, 5) + 0.38 * nuvole(q * 34, e * 48, 99, 3); };
    const double c = k < 1 ? corpo(az) * k + corpo(az + 2 * PI) * (1 - k) : corpo(az);
    return c - 0.34 - 0.10 * z * z - 0.35 * (1 - liscio(0.0, 0.10, z));
}
const Panorama& panorama(V3 sole, bool nudo) {     // nudo: solo cielo e monti; il sole e le nubi li mette chi sa dove sono
    static Panorama due[2];
    Panorama& p = due[nudo];
    if (!p.d.empty() && (nudo || norma(p.sole - sole) < 1e-6)) return p;
    p.sole = sole, p.d.assign(static_cast<std::size_t>(Panorama::AZ) * Panorama::EL, {});
    const double as = std::atan2(sole.y, sole.x), es = std::asin(sole.z);
    a_fette(Panorama::AZ, 256, [&](int da, int a) {
        for (int i = da; i < a; ++i) {
            const double az = -PI + (i + 0.5) * Panorama::PASSO_AZ;
            const double verso = std::remainder(as - az, 2 * PI) > 0 ? 0.012 : -0.012;
            for (int j = 0; j < Panorama::EL; ++j) {
                const double el = Panorama::BASSO + (j + 0.5) * Panorama::PASSO_EL, e2 = std::max(0.0, el);
                Rampa r = CIELO;
                double l = 0.99 - 0.92 * std::pow(std::min(1.0, e2 / 1.15), 0.55);
                int neb = 0;
                if (!nudo && e2 > 0.05 && e2 < 0.85) {
                    const double n = cumulo(az, e2);
                    if (n > 0) r = NUBE, l = 0.60 + 2.2 * (n - std::max(-0.05, cumulo(az + verso, e2 + 0.016))) + 0.25 * liscio(0.05, 0.3, e2) - 0.35 * n, neb = static_cast<int>(6 * (1 - liscio(0.03, 0.16, e2)));
                }
                if (!nudo && r.base == CIELO.base) {   // il sole e il suo alone
                    const double d = std::hypot(std::remainder(az - as, 2 * PI) * std::cos(el), el - es);
                    if (d < 0.0095) r = VAMPA, l = 0.95;
                    else l += 0.55 * std::exp(-d * 9);
                }
                p.d[static_cast<std::size_t>(j) * Panorama::AZ + static_cast<std::size_t>(i)] = {static_cast<std::uint8_t>(r.base == CIELO.base ? 0 : r.base == NUBE.base ? 1 : r.base == MONTE.base ? 2 : 3), static_cast<std::uint8_t>(neb), static_cast<std::int16_t>(std::clamp(l, -2.0, 3.0) * 4096)};
            }
        }
    });
    return p;
}
}  // namespace

void paesaggio(Pittore& p, double) {
    Tela& t = p.tela();
    const Occhio& o = p.occhio();
    const int W = t.larghezza(), H = t.altezza();
    const V3 A = o.q.ruota({1, 0, 0}), B = o.q.ruota({0, 1, 0}), C = o.q.ruota({0, 0, 1});
    const Panorama& pan = panorama(p.sole(), p.cielo != nullptr);
    // --- il cielo di oggi
    const Meteo* const oggi = p.cielo;
    const bool soffitto = oggi && oggi->coperto() && o.pos.z < oggi->base;
    const bool notte = p.notte();
    const V3 astro = !oggi ? p.sole() : notte ? oggi->luna : oggi->sole;
    const double tramonta = oggi && !notte ? liscio(0.28, 0.02, astro.z) : 0.0, torbido = oggi ? std::clamp(1 - p.visibile / 40000, 0.0, 0.9) : 0.0;
    const double fiori = !oggi ? 0.9965 : oggi->neve > 1 ? 2.0 : 1.0005 - 0.0045 * liscio(105, 135, oggi->anno) * liscio(200, 165, oggi->anno);   // papaveri da maggio a giugno
    const OmbreDiNubi* const ombre = oggi && oggi->cumuli && !oggi->coperto() ? &OmbreDiNubi::per(*oggi, o.pos) : nullptr;
    std::array<float, 512> alone{};     // luce in più secondo la distanza dal sole, fino a 1,2 radianti
    if (oggi && !oggi->coperto())
        for (std::size_t k = 0; k < alone.size(); ++k) {
            const double a = (static_cast<double>(k) + 0.5) * 1.2 / 512;
            alone[k] = static_cast<float>((0.50 + 0.25 * torbido) * std::exp(-a * (9 - 5 * torbido)) + 0.16 * tramonta * std::exp(-a * 1.6) * (1 - liscio(0.45, 1.2, a))) * (notte ? static_cast<float>(0.75 * oggi->lunare()) : 1.0f);   // sfuma prima della fine della tabella: se no nel cielo si vede il taglio
        }
    Trama::comune(), TramaFitta::comune();
    const std::vector<Pennellata> segni(p.chiazze.begin(), p.chiazze.end());
    const Casellario caselle(segni);
    const Rampa rampe[4]{CIELO, NUBE, notte ? CIELO : MONTE, VAMPA};
    auto verso = [&](double x, double y) { return A + B * ((o.cx - x) / o.f) + C * ((o.cy - y) / o.f); };
    // primo giro, un pixel ogni otto: quali tessere servono e mancano
    static Tessere te;
    if (const double su = oggi ? oggi->neve_da : 1e9; su != neve_da_) neve_da_ = su, te.t.clear();      // un altro giorno, un'altra neve
    ++te.quadro;
    std::vector<Tessera*> nuove;
    auto serve = [&](int liv, int i, int j) {
        auto& u = te.t[chiave(liv, i, j)];
        if (!u) u = std::make_unique<Tessera>(), u->liv = liv, u->i = i, u->j = j, nuove.push_back(u.get());
        u->usata = te.quadro;
    };
    const double scala_ = 11000 * std::clamp(p.visibile / 40000, 0.05, 1.5), lontano = 5.2 * scala_;   // oltre è tutta foschia
    // --- i colli e i monti: prima la forma, poi si sa quali tessere servono
    static Monti monti;
    monti.stendi(o, W, H, 10.5 * scala_);
    const double quota = std::max(0.25, o.pos.z), inv = 1 / o.f;
    if (!monti.niente)
        a_fette(H, 16, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y) {
                float* const m = &monti.in(0, y);
                const float* const pr = &p.prof(0, y);
                const V3 riga = A + B * (o.cx * inv) + C * ((o.cy - y - 0.5) * inv);
                for (int x = 0; x < W; ++x) {
                    if (!(m[x] > 0)) continue;
                    const double dz = riga.z - B.z * ((x + 0.5) * inv), i = static_cast<double>(m[x]);
                    if (pr[x] == Pittore::COPERTO || i * quota < -dz * 0.9995) { m[x] = 0; continue; }          // coperto dall'abitacolo, o sotto la pianura
                    if (soffitto && o.pos.z + dz / i > oggi->base + 30 * (retino(x, y) - 0.5)) m[x] = 0;          // la cima è dentro le nubi
                }
            }
        });
    const int bx = (W + 7) / 8, by = (H + 7) / 8;
    static std::vector<signed char> livelli;
    livelli.assign(static_cast<std::size_t>(bx * by), 127);
    if (!monti.niente)
        for (int j = 0; j < by; ++j)
            for (int i = 0; i < bx; ++i) {
                float vicino_ = 0;
                int visti[5][2], n = 0;
                for (const auto& [a, b] : {std::pair{0, 0}, {7, 0}, {0, 7}, {7, 7}, {3, 4}}) {
                    const int x = std::min(W - 1, i * 8 + a), y = std::min(H - 1, j * 8 + b);
                    if (const float k = monti.in(x, y); k > 0) visti[n][0] = x, visti[n++][1] = y, vicino_ = std::max(vicino_, k);
                }
                for (int y = j * 8; !n && y < std::min(H, j * 8 + 8); ++y) for (int x = i * 8; !n && x < std::min(W, i * 8 + 8); ++x) if (const float k = monti.in(x, y); k > 0) visti[n][0] = x, visti[n++][1] = y, vicino_ = k;
                if (!n) continue;
                const int liv = std::clamp(std::ilogb(1.7 * inv / static_cast<double>(vicino_)), FINE, 9);
                livelli[static_cast<std::size_t>(j * bx + i)] = static_cast<signed char>(liv);
                const double m = std::ldexp(1.0, liv) * LATO_T;
                for (int k = 0; k < n; ++k) {
                    const V3 q = o.pos + verso(visti[k][0] + 0.5, visti[k][1] + 0.5) * (1 / static_cast<double>(monti.in(visti[k][0], visti[k][1])));
                    serve(liv, static_cast<int>(std::floor(q.x / m)), static_cast<int>(std::floor(q.y / m)));
                }
            }
    auto di_monte = [&](int x, int y) { return !monti.niente && monti.in(std::clamp(x, 0, W - 1), std::clamp(y, 0, H - 1)) > 0; };
    // ogni quadretto chiede le tessere dei suoi quattro angoli; dove il livello cambia, le chiede a tutti i livelli in gioco: nessun pixel dipende da ciò che si era disegnato prima
    const int nx = W / 8 + 2;
    std::vector<Vista_t> sopra(static_cast<std::size_t>(nx)), qui(static_cast<std::size_t>(nx));
    for (int y = 0; y < H + 8; y += 8) {
        for (int k = 0; k < nx; ++k) {
            const V3 d = unita(verso(k * 8 + 0.5, y + 0.5));
            qui[static_cast<std::size_t>(k)] = a_terra(o, {d.x, d.y, std::min(d.z, -0.004)});
        }
        for (int k = 0; y > 0 && k + 1 < nx; ++k) {
            if (di_monte(k * 8, y) && di_monte(k * 8 + 8, y) && di_monte(k * 8, y - 8) && di_monte(k * 8 + 8, y - 8)) continue;
            const Vista_t* v[4]{&sopra[static_cast<std::size_t>(k)], &sopra[static_cast<std::size_t>(k + 1)], &qui[static_cast<std::size_t>(k)], &qui[static_cast<std::size_t>(k + 1)]};
            int lo = 99, hi = -99;
            for (const auto* a : v)
                if (a->lungo <= lontano) lo = std::min(lo, a->liv), hi = std::max(hi, a->liv);
            for (int liv = lo; liv <= hi; ++liv)
                for (const auto* a : v) {
                    if (a->lungo > 1.3 * lontano) continue;
                    const double m = std::ldexp(1.0, liv) * LATO_T;
                    serve(liv, static_cast<int>(std::floor(a->X / m)), static_cast<int>(std::floor(a->Y / m)));
                }
        }
        std::swap(sopra, qui);
    }
    a_fette(static_cast<int>(nuove.size()), 4, [&](int da, int a) {
        for (int k = da; k < a; ++k) dipingi_tessera(*nuove[static_cast<std::size_t>(k)]);
    });
    if (te.t.size() > 9000) std::erase_if(te.t, [&](const auto& e) { return te.quadro - e.second->usata > 120; });
    const V3 sole = p.sole();
    constexpr int B8 = 8;
    const bool specchia = oggi && !soffitto && p.diretta > 0.05;
    constexpr double SOGLIA = -0.004;
    // la foschia sta in basso: chi guarda una cima attraversa meno aria sporca. Vale uno al piede dei monti, così non c'è un salto fra la pianura e il versante
    std::array<float, 512> aria{};
    if (!monti.niente) {
        constexpr double ALTA = 900;
        auto media = [&](double a, double b) { return std::abs(a - b) < 1 ? std::exp(-a / ALTA) : ALTA * (std::exp(-b / ALTA) - std::exp(-a / ALTA)) / (a - b); };
        const double piede = media(quota, 0);
        for (std::size_t k = 0; k < aria.size(); ++k) aria[k] = static_cast<float>(media(quota, 8.0 * static_cast<double>(k)) / piede / scala_);
    }
    const Rilievo& ri = Rilievo::piave();
    const double forza_sole = (0.30 + 0.70 * std::clamp(p.diretta, 0.0, 1.0)) * (notte ? 0.5 : 1.0);
    a_fette(H, 12, [&](int y0, int y1) {
        const Tessera* ultima = nullptr;
        Chiave quale = ~Chiave{0};
        auto cielo = [&](std::uint8_t* r, int x, int y, double az, double el, double xs) {
            int i = static_cast<int>((az + PI) * (1 / Panorama::PASSO_AZ));
            i = i < 0 ? i + Panorama::AZ : i >= Panorama::AZ ? i - Panorama::AZ : i;
            const int j = std::clamp(static_cast<int>((el - Panorama::BASSO) * (1 / Panorama::PASSO_EL)), 0, Panorama::EL - 1);
            const auto& q = pan.d[static_cast<std::size_t>(j) * Panorama::AZ + static_cast<std::size_t>(std::clamp(i, 0, Panorama::AZ - 1))];
            double l = q.luce * (1 / 4096.0);
            if (oggi) {
                const V3 d = A + B * ((o.cx - xs) * inv) + C * ((o.cy - y - 0.5) * inv);
                const double ld = std::sqrt(punto(d, d));
                if (soffitto && d.z > 1e-4 * ld) {     // il soffitto di nubi: una lastra che si allontana, più chiara dov'è sottile
                    const double k = (oggi->base - o.pos.z) / d.z, X = o.pos.x + d.x * k - oggi->deriva.x, Y = o.pos.y + d.y * k - oggi->deriva.y, s = k * ld;
                    if (q.rampa == 2 && s > 14000) { r[x] = notte ? tono(CIELO, 0.30 + 0.2 * l, x, y) : p.foschia(tono(MONTE, l, x, y), 9); return; }
                    const double n = 0.55 * trama(X / 1500, Y / 900, 431) + 0.30 * (s < 14000 ? trama(X / 380, Y / 240, 432) : 0.5) + 0.15 * (s < 4000 ? trama(X / 90, Y / 60, 433) : 0.5);
                    const double u = s / scala_, neb = 15.0 * (1 - 0.90 / (1 + u * (1 + u * (0.5 + u * (0.16667 + u * 0.05)))));
                    r[x] = p.foschia(tono(NUBE, 0.36 + 0.95 * (n - 0.48), x, y), std::clamp(static_cast<int>(neb + retino(x + 2, y + 1)), 0, 13));
                    return;
                }
                if (q.rampa == 0 && !soffitto) {
                    const double c = punto(d, astro) / ld;
                    if (c > 0.36) {
                        const double a2 = 2 * std::max(0.0, 1 - c), a = std::sqrt(a2) * (1 + a2 / 24);
                        if (a < 0.0088 && !notte) { r[x] = VAMPA.in(tramonta > 0.6 ? 1 : 3); return; }
                        if (a < 1.2) l += static_cast<double>(alone[static_cast<std::size_t>(a * (512 / 1.2))]);
                    }
                    l -= 0.10 * tramonta * (1 - c);     // la parte opposta è già notte
                    if (torbido > 0) l = misto(l, 0.92, 0.6 * torbido * liscio(0.55, 0.0, d.z / ld));
                }
            }
            if (notte && q.rampa == 2) { r[x] = tono(CIELO, 0.16 + 0.34 * l, x, y); return; }     // i monti di notte: una sagoma più scura del cielo che hanno dietro
            r[x] = p.foschia(tono(rampe[q.rampa], l, x, y), std::max<int>(q.foschia, q.rampa == 2 ? static_cast<int>(11 * torbido + retino(x + 1, y + 3) * (torbido > 0)) : 0));
        };
        for (int y = y0; y < y1; ++y) {
            std::uint8_t* r = t.riga(y);
            const V3 riga = A + B * (o.cx * inv) + C * ((o.cy - y - 0.5) * inv);
            auto raggio = [&](double x) { return riga - B * (x * inv); };
            // trigonometria e radici solo ai capi di ogni blocco di 8 pixel; in mezzo si interpola
            V3 d0 = raggio(0.5);
            double l0 = norma(d0), z0 = d0.z / l0;
            Vista_t v0 = a_terra(o, {0, 0, std::min(z0, SOGLIA)});
            int prima = 0;             // fino a dove v0 è già pronto
            float* const pr = &p.prof(0, y);
            const float* const mo = monti.niente ? nullptr : &monti.in(0, y);
            auto nascosto = [pr, mo](int xb, int xf) { for (int x = xb; x < xf; ++x) if (pr[x] != Pittore::COPERTO && !(mo && mo[x] > 0)) return false; return true; };
            for (int xb = 0; xb < W; xb += B8) {
                const V3 d1 = raggio(xb + B8 + 0.5);
                const double l1 = norma(d1), z1 = d1.z / l1;
                const int xf = std::min(W, xb + B8);
                if (nascosto(xb, xf)) {        // sotto la tavola dell'abitacolo non si vede niente
                    d0 = d1, l0 = l1, z0 = z1;
                    continue;
                }
                if (z0 > SOGLIA && z1 > SOGLIA) {
                    const double a0 = std::atan2(d0.y, d0.x), e0 = std::asin(z0), da = std::remainder(std::atan2(d1.y, d1.x) - a0, 2 * PI) / B8, de = (std::asin(z1) - e0) / B8;
                    if (z0 < 0.97)
                        for (int x = xb; x < xf; ++x) cielo(r, x, y, a0 + da * (x - xb), e0 + de * (x - xb), x + 0.5);
                    else   // allo zenit l'azimut gira troppo in fretta
                        for (int x = xb; x < xf; ++x) {
                            const V3 d = unita(raggio(x + 0.5));
                            cielo(r, x, y, std::atan2(d.y, d.x), std::asin(d.z), x + 0.5);
                        }
                } else {
                    if (prima != xb) v0 = a_terra(o, {0, 0, std::min(z0, SOGLIA)});
                    const Vista_t v1 = a_terra(o, {0, 0, std::min(z1, SOGLIA)});
                    prima = xb + B8;
                    auto neb = [scala_](double lungo) { const double u = lungo / scala_; return 15.0 * (1 - 0.90 / (1 + u * (1 + u * (0.5 + u * (0.16667 + u * 0.05))))) + 0.5; };
                    const double n0 = neb(v0.lungo), dn = (neb(v1.lungo) - n0) / B8;
                    const Vista_t& vm = v0.lungo > v1.lungo ? v0 : v1;
                    const double m = std::ldexp(1.0, vm.liv), im = 1 / m, sfr = vm.mpp < m ? 0.9 : 0.0;
                    const bool fitto = vm.mpp < 0.25, via = std::min(v0.lungo, v1.lungo) > lontano;
                    // le chiazze che questo blocco di pixel può toccare
                    const Pennellata* sotto[8];
                    int quante = 0;
                    if (!segni.empty()) {
                        const V3 e0{o.pos.x + d0.x / l0 * v0.lungo, o.pos.y + d0.y / l0 * v0.lungo, 0}, e1{o.pos.x + d1.x / l1 * v1.lungo, o.pos.y + d1.y / l1 * v1.lungo, 0}, me = (e0 + e1) * 0.5;
                        const double me_ = 0.5 * norma(e1 - e0) + 0.8;
                        quante = caselle.sotto(me.x, me.y, me_, vm.mpp, sotto);
                    }
                    const double erba = 1 - liscio(0.022, 0.048, vm.mpp), icella = 1 / (0.013 * (vm.mpp * 1.05 <= 0.013 ? 1 : vm.mpp * 1.05 <= 0.026 ? 2 : 4));   // il filo d'erba non è mai più stretto di un pixel
                    const double kv = fitto ? 1 - liscio(0.04, 0.25, vm.mpp) : 0.0;
                    const V3 c0{o.pos.x + d0.x * (quota / -std::min(d0.z, -1e-3)), o.pos.y + d0.y * (quota / -std::min(d0.z, -1e-3)), 0}, c1{o.pos.x + d1.x * (quota / -std::min(d1.z, -1e-3)), o.pos.y + d1.y * (quota / -std::min(d1.z, -1e-3)), 0};
                    const bool steso = fitto && std::abs(c1.x - c0.x) + std::abs(c1.y - c0.y) < 0.22;
                    Lento n_0{}, n_1{};
                    if (steso) n_0 = Lento::in(c0.x, c0.y, vm.mpp, erba > 0.02, quante > 0), n_1 = Lento::in(c1.x, c1.y, vm.mpp, erba > 0.02, quante > 0);
                    const int fette = std::clamp(static_cast<int>(0.13 * erba / vm.mpp), 2, 6);   // da lontano l'erba è alta pochi pixel
                    for (int x = xb; x < xf; ++x) {
                        const V3 d = raggio(x + 0.5);
                        const double l = l0 + (l1 - l0) * (x - xb) * 0.125;
                        if (d.z > SOGLIA * l) {
                            cielo(r, x, y, std::atan2(d.y, d.x), std::asin(d.z / l), x + 0.5);
                            continue;
                        }
                        const int n = std::clamp(static_cast<int>(n0 + dn * (x - xb) + retino(x + 2, y + 1) - 0.5), 0, 15);
                        if (n == 15 || via) {
                            r[x] = p.foschia(notte ? GRIGIOAZZURRO.in(3) : MONTE.in(10), 15);
                            continue;
                        }
                        const double k = quota / -d.z, Xm = o.pos.x + d.x * k, Ym = o.pos.y + d.y * k;
                        // da vicino il punto della tessera è più grande del pixel: il retino ne sfrangia i bordi invece di lasciare quadretti
                        const double X = Xm * im + (retino(x, y + 1) - 0.5) * sfr, Y = Ym * im + (retino(x + 3, y + 2) - 0.5) * sfr;
                        const int xi = static_cast<int>(X) - (X < 0), yi = static_cast<int>(Y) - (Y < 0);
                        const Chiave ch = chiave(vm.liv, xi >> 6, yi >> 6);
                        if (ch != quale) {
                            const auto e = te.t.find(ch);
                            ultima = e == te.t.end() ? nullptr : e->second.get(), quale = ch;
                        }
                        Rampa ra = CAMPO;
                        double luce = 0.5;
                        if (ultima) {
                            const auto& q = ultima->p[static_cast<std::size_t>((yi & 63) * LATO_T + (xi & 63))];
                            ra = MATERIE[q.rampa], luce = 0.5 + q.luce * 0.01;
                            if (notte && q.rampa == 5) ra = CAMPO;
                        } else {   // la tessera non c'è (capita ai bordi): il punto si calcola sul momento
                            const Zolla z = suolo(Xm, Ym, m);
                            ra = z.r, luce = z.l;
                        }
                        const Lento len = steso ? Lento::misto(n_0, n_1, (x - xb) * 0.125) : fitto || quante ? Lento::in(Xm, Ym, vm.mpp, erba > 0.02, quante > 0) : Lento{};
                        if (fitto && ra.base != ACQUA.base) luce += vicino(Xm, Ym, vm.mpp, kv, len);
                        if (specchia && ra.base == ACQUA.base) {       // l'acqua ferma dei fiumi: la striscia di sole o di luna, spezzata dalle increspature. Di notte è la strada di chi vola
                            const V3 f_{d.x / l + 0.05 * (trama(Xm / 1.7, Ym / 1.1, 446) - 0.5), d.y / l + 0.05 * (trama(Xm / 1.3, Ym / 1.9, 447) - 0.5), -d.z / l};
                            const double sp = std::max(0.0, punto(f_, sole) / norma(f_)), s2 = sp * sp, s8 = s2 * s2 * s2 * s2;
                            luce += p.diretta * (0.85 * s8 * s8 * s8 * s8 + 0.18 * s8) + (notte ? 0.20 * (1 + d.z / l) : 0.0);
                        }
                        if (ombre) luce -= 0.17 * ombre->in(Xm + 70 * (retino(x + 1, y + 2) - 0.5), Ym + 70 * (retino(x + 2, y) - 0.5));   // l'ombra delle nubi cammina sui campi
                        double folta = ra.base == PRATO.base ? 1.0 : ra.base == CAMPO.base ? 0.32 : 0.0;
                        for (int c = 0; c < quante; ++c) modifica(*sotto[c], Xm, Ym, vm.mpp, sole, len.bordo, ra, luce, folta);
                        if (erba > 0.02 && folta > 0.02) {   // i fili d'erba: fette di prato una sopra l'altra, dalla cima al suolo
                            const double alta = 0.150 * folta * erba * (0.45 + 0.85 * len.altezza), giu = 1 / -d.z;
                            for (int s = fette - 1; s >= 0; --s) {
                                const double h = alta * (s + 0.5) / fette, ks = (quota - h) * giu, piega = 0.35 * h * h / 0.15;
                                const double xe = (o.pos.x + d.x * ks - piega) * icella, ye = (o.pos.y + d.y * ks + 0.4 * piega) * icella;
                                const int ix = static_cast<int>(std::floor(xe)), iy = static_cast<int>(std::floor(ye));
                                const double g = grana(ix, iy, 66);
                                if (g * g * (folta < 0.5 ? grana(ix >> 3, iy >> 3, 68) * 1.5 : 1.15) * alta < h) continue;
                                const double g2 = grana(ix, iy, 67);
                                luce += -0.10 + 0.32 * h / 0.15 + 0.20 * (g2 - 0.5);
                                if (g2 > fiori && 2 * s >= fette && folta > 0.6) ra = grana(ix, iy, 69) > 0.45 ? ROSSO : BIANCO, luce = 0.62;   // papaveri e margherite
                                else if (g2 < 0.16) ra = CAMPO, luce += 0.08;                                                              // steli secchi
                                p.prof(x, y) = static_cast<float>(ks);
                                break;
                            }
                        }
                        r[x] = p.foschia(tono(ra, luce, x, y), n);
                    }
                    v0 = v1;
                }
                d0 = d1, l0 = l1, z0 = z1;
            }
            // --- i versanti
            for (int x = 0; mo && x < W; ++x) {
                if (!(mo[x] > 0)) continue;
                const V3 d = raggio(x + 0.5), P = o.pos + d * (1 / static_cast<double>(mo[x]));
                const double k = 1 / static_cast<double>(mo[x]), l = norma(d), lungo = k * l, mpp = k * inv;
                p.prof(x, y) = static_cast<float>(k);
                const double u = lungo * static_cast<double>(aria[static_cast<std::size_t>(std::clamp(static_cast<int>(P.z * 0.125), 0, 511))]);
                const int n = std::clamp(static_cast<int>(15.0 * (1 - 0.94 / (1 + u * (1 + u * (0.5 + u * (0.16667 + u * 0.05))))) + retino(x + 2, y + 1)), 0, 15);
                if (n == 15) { r[x] = p.foschia(notte ? GRIGIOAZZURRO.in(3) : MONTE.in(10), 15); continue; }
                const int liv = std::min<int>(9, livelli[static_cast<std::size_t>((y / 8) * bx + x / 8)]);
                const double m = std::ldexp(1.0, liv), im = 1 / m, sfr = mpp < m ? 0.9 : 0.0;
                const double X = P.x * im + (retino(x, y + 1) - 0.5) * sfr, Y = P.y * im + (retino(x + 3, y + 2) - 0.5) * sfr;
                const int xi = static_cast<int>(std::floor(X)), yi = static_cast<int>(std::floor(Y));
                if (const Chiave ch = chiave(liv, xi >> 6, yi >> 6); ch != quale) {
                    const auto e = te.t.find(ch);
                    ultima = e == te.t.end() ? nullptr : e->second.get(), quale = ch;
                }
                Rampa ra = CAMPO;
                double luce = 0.5;
                if (ultima) {
                    const auto& q = ultima->p[static_cast<std::size_t>((yi & 63) * LATO_T + (xi & 63))];
                    ra = MATERIE[q.rampa], luce = 0.5 + q.luce * 0.01;
                } else {
                    const Zolla z = suolo((xi + 0.5) * m, (yi + 0.5) * m, m);      // la stessa zolla che avrebbe la tessera: il quadro non dipende da quelli di prima
                    ra = z.r, luce = 0.5 + std::clamp(static_cast<int>(std::lround((z.l - 0.5) * 100)), -127, 127) * 0.01;
                }
                const V3 N = ri.liscia(P.x, P.y);
                luce += (0.16 + 1.15 * std::clamp(luce, 0.0, 0.75)) * (forza_sole * 0.95 * (std::max(-0.12, punto(N, sole)) - sole.z) - 0.12 * (1 - N.z));      // il bosco è scuro anche al sole
                const bool fitto = mpp < 0.25;
                const Pennellata* sotto[8];
                const int quante = segni.empty() || lungo > 9000 ? 0 : caselle.sotto(P.x, P.y, 0.8, mpp, sotto);
                const double erba = 1 - liscio(0.022, 0.048, mpp);
                const Lento len = fitto || quante ? Lento::in(P.x, P.y, mpp, erba > 0.02, quante > 0) : Lento{};
                if (fitto && ra.base != ACQUA.base) luce += vicino(P.x, P.y, mpp, 1 - liscio(0.04, 0.25, mpp), len);
                if (ombre) luce -= 0.17 * ombre->in(P.x + 70 * (retino(x + 1, y + 2) - 0.5), P.y + 70 * (retino(x + 2, y) - 0.5));
                double folta = ra.base == PRATO.base ? 1.0 : ra.base == CAMPO.base ? 0.32 : 0.0;
                for (int c = 0; c < quante; ++c) modifica(*sotto[c], P.x, P.y, mpp, sole, len.bordo, ra, luce, folta);
                if (erba > 0.02 && folta > 0.02) {       // i fili d'erba, dove il versante è quasi piano: gli stessi della pianura
                    const double alta = 0.150 * folta * erba * (0.45 + 0.85 * len.altezza), piano_ = o.pos.z - P.z, giu = 1 / std::max(1e-3, -d.z), icella = 1 / (0.013 * (mpp * 1.05 <= 0.013 ? 1 : mpp * 1.05 <= 0.026 ? 2 : 4));
                    const int fette = std::clamp(static_cast<int>(0.13 * erba / mpp), 2, 6);
                    for (int s = fette - 1; s >= 0 && d.z < 0; --s) {
                        const double h = alta * (s + 0.5) / fette, ks = (piano_ - h) * giu, piega = 0.35 * h * h / 0.15;
                        if (ks < 0.1) continue;
                        const int ix = static_cast<int>(std::floor((o.pos.x + d.x * ks - piega) * icella)), iy = static_cast<int>(std::floor((o.pos.y + d.y * ks + 0.4 * piega) * icella));
                        const double g = grana(ix, iy, 66);
                        if (g * g * (folta < 0.5 ? grana(ix >> 3, iy >> 3, 68) * 1.5 : 1.15) * alta < h) continue;
                        const double g2 = grana(ix, iy, 67);
                        luce += -0.10 + 0.32 * h / 0.15 + 0.20 * (g2 - 0.5);
                        if (g2 > fiori && 2 * s >= fette && folta > 0.6) ra = grana(ix, iy, 69) > 0.45 ? ROSSO : BIANCO, luce = 0.62;
                        else if (g2 < 0.16) ra = CAMPO, luce += 0.08;
                        p.prof(x, y) = static_cast<float>(std::min(ks, k));
                        break;
                    }
                }
                r[x] = p.foschia(tono(ra, luce, x, y), n);
            }
        }
    });
}

}  // namespace kots
