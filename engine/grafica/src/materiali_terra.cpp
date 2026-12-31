// I materiali di uomini e mezzi, punto per punto, e il disegno della scena a terra. Panno, cuoio, vernice, legno, ottone, fango, sangue, fuliggine.

#include <algorithm>
#include <optional>

#include "grafica/figura.hpp"
#include "raster.hpp"

namespace kots {

namespace {
using namespace rampa;
std::size_t S(int i) { return static_cast<std::size_t>(i); }

// Lettere 3×5 per targhe e marche
bool lettera(char c, int x, int y) {   // y dall'alto
    static const struct { char c; const char* r; } F[]{{'F', "7646444"}, {'0', "75557"}, {'1', "26227"}, {'2', "71747"}, {'3', "71717"}, {'4', "55711"}, {'5', "74717"}, {'6', "74757"}, {'7', "71122"}, {'8', "75757"}, {'9', "75717"},
        {'A', "25755"}, {'E', "74647"}, {'I', "72227"}, {'L', "44447"}, {'R', "65655"}, {'T', "72222"}, {'S', "74717"}, {'C', "74447"}, {'O', "75557"}, {'N', "57755"}};
    if (c == 'F') return x >= 0 && x < 3 && y >= 0 && y < 5 && (("74644"[y] - '0') >> (2 - x) & 1);
    for (const auto& f : F)
        if (f.c == c) return x >= 0 && x < 3 && y >= 0 && y < 5 && ((f.r[y] - '0') >> (2 - x) & 1);
    return false;
}
bool scritta(const char* s, double x, double y, double passo) {   // x da sinistra, y dall'alto, metri
    const int i = static_cast<int>(std::floor(x / passo)), j = static_cast<int>(std::floor(y / passo));
    if (i < 0 || j < 0 || j >= 5) return false;
    int n = 0;
    for (; s[n]; ++n) {}
    const int k = i / 4;
    return k < n && i % 4 < 3 && lettera(s[k], i % 4, j);
}

// La croce rossa: u e v dal centro. 0 niente, 1 bianco, 2 rosso. I bracci sono larghi un terzo
int croce_rossa(double u, double v, double mezzo, bool tonda) {
    const double a = std::abs(u), b = std::abs(v);
    if (tonda ? std::hypot(a, b) > mezzo : std::max(a, b) > mezzo) return 0;
    const double l = mezzo * (tonda ? 0.68 : 0.76), s = l / 3;
    return (a < s && b < l) || (b < s && a < l) ? 2 : 1;
}

struct Punto {
    V3 P, N;                       // disegno
    V3 Nm;                         // normale nel mondo
    double mpp;
    Stoffa s;
    int contorno;
};

// ---------------------------------------------------------------- uomini

// Un contadino vestito della festa, o quasi: giacca scura lisa, panciotto, calzoni di fustagno, zoccoli o scarponi vecchi [S]
void da_borghese(Tinta& t, const Punto& q, const Uomo& o, double tratto) {
    const double u = q.P.x, v = q.P.y;
    const auto se = static_cast<std::uint32_t>(o.seme % 1000);
    auto stoffa = [&](Rampa r, double chiaro) { t.r = r, t.lucido = 0, t.alb = chiaro + 0.08 * (trama(u * 5 + se, v * 0.9, 261) - 0.5) + 0.05 * (trama(u * 19 + se, v * 4.5, 263) - 0.5); };
    auto piega = [&](double fx, double fy) { if (q.mpp < 0.014) t.alb += 0.5 * (trama(u * fx + 0.1, v * fy, 243) - trama(u * fx, v * fy, 243)); };
    switch (q.s) {
        case Stoffa::giubba: {
            const double av = std::abs(v), y = v * 0.13, apre = 0.020 + 0.115 * liscio(0.10, 0.50, u);
            if (std::abs(y) < apre && u > 0.06) {           // panciotto e camicia senza colletto
                const bool camicia = std::abs(y) < apre * 0.55 * liscio(0.30, 0.50, u);
                stoffa(camicia ? TELA : LEGNO, camicia ? 0.02 : -0.10);
                if (!camicia && std::abs(y) < 0.007 && std::abs(std::remainder(u, 0.075)) < std::max(0.005, 0.5 * q.mpp)) t.r = METALLO, t.alb = 0.05;
            } else {
                stoffa(TERRA, -0.06), piega(2.6, 0.55);
                if (std::abs(std::abs(y) - apre) < tratto && u > 0.06) t.alb -= 0.12;
                if (std::abs(av - PI) * 0.12 < tratto) t.alb -= 0.08;
                if (av > 0.42 && av < 1.15 && u > -0.115 && u < -0.02 && (std::abs(u + 0.03) < tratto || av < 0.45 || av > 1.12)) t.alb -= 0.12;
            }
            if (u > 0.535) t.r = ROSSO, t.alb = -0.12;         // il fazzoletto al collo
            break;
        }
        case Stoffa::manica: stoffa(TERRA, -0.05), piega(3.4, 0.45); if (std::hypot(u - 0.285 * o.mis.k, (std::abs(v) - PI) * 0.05) < 0.035) t.r = CUOIO, t.alb = -0.02; break;      // la toppa al gomito
        case Stoffa::calzoni: case Stoffa::fasce: stoffa(LEGNO, -0.16), piega(2.8, 0.45); break;
        case Stoffa::gambali: stoffa(LEGNO, -0.16); break;
        case Stoffa::berretto: stoffa(NERO, 0.10); break;
        case Stoffa::visiera: stoffa(NERO, 0.04); break;
        default: break;
    }
}
Tinta tinta_uomo(const Punto& q, const Uomo& o) {
    const double u = q.P.x, v = q.P.y;
    const bool it = italiana(o.divisa), vola = o.divisa == Divisa::pilota_it || o.divisa == Divisa::pilota_au, art = o.divisa == Divisa::artigliere_it || o.divisa == Divisa::artigliere_au;
    const auto se = static_cast<std::uint32_t>(o.seme % 1000);
    const bool vicino = q.mpp < 0.008;
    const double tratto = std::max(0.0035, 0.55 * q.mpp);   // una cucitura non sparisce: larga almeno mezzo pixel
    Tinta t;
    // il panno: gli austro-ungarici hanno chi il grigio luccio di prima, chi il verde campo [F]
    const bool feld = !it && o.seme % 3 != 0;
    auto panno = [&](double chiaro) {
        t.r = it || feld ? GRIGIOVERDE : GRIGIOAZZURRO, t.alb = chiaro + (feld ? -0.05 : it ? 0.02 : 0.03);
        t.alb += 0.08 * (trama(u * 5 + se, v * 0.9, 201 + se) - 0.5) + 0.05 * (trama(u * 19 + se, v * 4.5, 203) - 0.5) - 0.03;
    };
    // le pieghe: un rilievo che prende luce da sopra; fx più grande, pieghe più fitte lungo il membro
    auto pieghe = [&](double fx, double fy, double quanto) {
        if (q.mpp > 0.014) return;
        const double a = u * fx + se * 0.31, b = v * fy + 0.55 * u * fx, e = 0.10;
        t.alb += quanto * (trama(a + e, b, 243) - trama(a, b, 243) + 0.6 * (trama(a * 2.3 + e, b * 1.9, 245) - trama(a * 2.3, b * 1.9, 245)));
    };
    auto fango = [&](double quanto, double a, double b) {
        const double n = trama(a * 6 + se * 0.7, b * 2.2, 207) + 0.35 * (trama(a * 31 + se, b * 7, 208) - 0.5), s_ = 0.24 + 0.40 * quanto * (0.4 + o.polvere);
        if (n < s_) t.r = CAMPO, t.alb = -0.22 + 0.12 * (trama(a * 21, b * 6, 209) - 0.5) - 0.10 * liscio(0, 0.15, s_ - n), t.lucido = 0;
    };
    if (o.divisa == Divisa::borghese && (q.s == Stoffa::giubba || q.s == Stoffa::manica || q.s == Stoffa::calzoni || q.s == Stoffa::fasce || q.s == Stoffa::gambali || q.s == Stoffa::berretto || q.s == Stoffa::visiera)) return da_borghese(t, q, o, tratto), t;
    if (marinaio(o.divisa) && (q.s == Stoffa::giubba || q.s == Stoffa::manica || q.s == Stoffa::calzoni || q.s == Stoffa::fasce || q.s == Stoffa::berretto)) {
        // tenuta da fatica: tela bianca sporca, il solino turchino con le stellette, le maniche rimboccate; in testa il berretto bianco [F63: le fotografie; i particolari sono S]
        // l'austro-ungarico ha la stessa tela e un berretto turchino piatto, col nastro nero e la scritta [S: le fonti lette parlano del nastro, non dei colori]
        const double av = std::abs(v);
        if (!it && q.s == Stoffa::berretto) {
            t.r = GRIGIOAZZURRO, t.alb = -0.36 + 0.05 * (trama(u * 22 + se, v * 6, 236) - 0.5);
            if (u < 0.030) { t.r = NERO, t.alb = 0.02; if (av < 0.75 && std::abs(u - 0.015) < 0.007 && trama(v * 26, 1.0, 237) > 0.42) t.r = OCRA, t.alb = 0.10; }
            return t;
        }
        t.r = BIANCO, t.alb = -0.13 + 0.09 * (trama(u * 5 + se, v * 0.9, 231 + se) - 0.5) + 0.06 * (trama(u * 19 + se, v * 4.5, 233) - 0.5);
        pieghe(2.8, 0.5, 0.60);
        if (q.s == Stoffa::giubba) {
            const double giu_ = 0.36 + 0.10 * liscio(1.2, 2.2, av);                          // il solino: a punta davanti, quadro sulla schiena
            const bool solino = av > 1.9 ? u > 0.33 : u > 0.36 + 0.26 * std::max(0.0, 0.75 - av);
            if (solino) t.r = GRIGIOAZZURRO, t.alb = -0.30 + 0.05 * (trama(u * 20, v * 5, 234) - 0.5);
            if (av > 1.9 && (std::abs(u - 0.345) < tratto * 0.8 || std::abs(u - 0.358) < tratto * 0.8)) t.r = BIANCO, t.alb = 0.0;
            if (av < 0.13 + 0.5 * std::max(0.0, giu_ + 0.02 - u) && u < giu_ + 0.02 && u > giu_ - 0.07) t.r = NERO, t.alb = 0.04;      // il fazzoletto
            if (u < 0.05) fango(0.20, u, v);
        } else if (q.s == Stoffa::manica && u > 0.36 * o.mis.k) t.r = PELLE, t.alb = 0.06 + o.carnagione;
        else if (q.s == Stoffa::calzoni || q.s == Stoffa::fasce) t.alb -= 0.05 + 0.06 * trama(u * 3 + se, v, 235);
        return t;
    }
    switch (q.s) {
        case Stoffa::giubba: {
            const double av = std::abs(v), y = v * 0.13;   // metri attorno al petto, circa
            panno(0.0);
            if (vola || o.divisa == Divisa::autiere_it) {   // giaccone di pelle a doppio petto
                t.r = it ? CUOIO : NERO, t.alb = (it ? -0.02 : 0.10) + 0.16 * (trama(u * 7 + se, v * 1.4, 211) - 0.5), t.lucido = 0.38, t.punta = 9;
                if (std::abs(y + 0.045 + 0.10 * std::max(0.0, u - 0.30)) < tratto && u < 0.46) t.alb -= 0.20;
                if (vicino && u > -0.05 && u < 0.42 && std::hypot(std::remainder(u, 0.11), std::min(std::abs(y + 0.065), std::abs(y - 0.045))) < 0.0095) t.r = NERO, t.alb = 0.10, t.lucido = 0.7;
                if (vola && u > 0.44) t.r = LEGNO, t.alb = 0.10 + 0.40 * (trama(u * 60, v * 9, 213) - 0.5), t.lucido = 0;   // collo di pelliccia
                if (std::abs(u - 0.11) < 0.020) t.alb -= 0.14;
                break;
            }
            pieghe(2.6, 0.55, 0.62);
            if (q.mpp < 0.012) t.alb += 0.075 * std::exp(-std::pow((u - 0.106) / 0.050, 2)) * std::sin(v * 17 + se + 3 * std::sin(v * 2.3));   // il cinturone arriccia il panno
            if (std::abs(y) < tratto && u < 0.53) t.alb -= 0.17;                        // abbottonatura coperta
            if (std::abs(av - PI) * 0.12 < tratto && u < 0.40) t.alb -= 0.10;             // cucitura della schiena
            if (!it && vicino && av > 0.30 && av < 1.00 && u > 0.255 && u < 0.360) {      // taschini con la pattina
                const double pa = 0.335 - 0.016 * std::cos((av - 0.65) * 9);
                if (std::abs(u - pa) < tratto || av < 0.33 || av > 0.97 || u < 0.262) t.alb -= 0.13;
                else if (std::hypot((av - 0.65) * 0.13, u - 0.315) < 0.006) t.r = METALLO, t.alb = 0.05;
            }
            if (vicino && av > 0.42 && av < 1.15 && u > -0.115 && u < -0.02 && (std::abs(u + 0.03) < tratto || av < 0.45 || av > 1.12)) t.alb -= 0.12;   // tasche basse
            if (u > 0.527) {                                                              // colletto con le mostrine
                t.alb += 0.05;
                if (av > 0.20 && av < 0.95) {
                    if (it) {
                        t.r = art ? NERO : (o.drappello % 2 ? ROSSO : BIANCO), t.alb = art ? 0.04 : -0.02;
                        if (!art && std::abs(av - 0.57) < 0.13) t.r = o.drappello % 2 ? BIANCO : ROSSO, t.alb = -0.05;
                        if (std::hypot((av - 0.62) * 0.06, u - 0.550) < std::max(0.0065, 0.7 * q.mpp)) t.r = BIANCO, t.alb = 0.10, t.lucido = 0.5;   // la stelletta
                    } else if (u > 0.532) t.r = art ? ROSSO : (o.seme / 7 % 2 ? OCRA : ROSSO), t.alb = 0.0;
                }
                if (std::abs(u - 0.527) < tratto) t.alb -= 0.15;
            }
            if (u > 0.084 && u < 0.128 && !(o.divisa == Divisa::autiere_it)) {            // cinturone
                t.r = it ? GRIGIOVERDE : CUOIO, t.alb = it ? -0.14 : 0.0, t.lucido = 0.35, t.punta = 10;
                if (std::abs(u - 0.084) < tratto * 0.7 || std::abs(u - 0.128) < tratto * 0.7) t.alb -= 0.16;
                if (av < 0.20) t.r = it ? METALLO : OCRA, t.alb = 0.02, t.lucido = 0.8;
            }
            if (o.zaino && u > 0.128 && u < 0.50 && std::abs(av - 0.52) < 0.115) {        // spallacci
                t.r = CUOIO, t.alb = 0.02 - (std::abs(std::abs(av - 0.52) - 0.115) < 0.03 ? 0.14 : 0.0), t.lucido = 0.2;
                if (std::abs(u - 0.33) < 0.012) t.r = METALLO, t.alb = 0.05;
            } else if (o.ha_fucile && !o.zaino && std::abs(y * 1.6 + (u - 0.30) * 0.80) < 0.017 && u > 0.128 && u < 0.5) t.r = OLIVA, t.alb = -0.02;   // tracolla del tascapane
            if (u < 0.05) fango(0.35 * liscio(0.05, -0.19, u), u, v);
            break;
        }
        case Stoffa::manica: {
            panno(0.01);
            if (vola || o.divisa == Divisa::autiere_it) t.r = it ? CUOIO : NERO, t.alb = (it ? -0.02 : 0.10) + 0.16 * (trama(u * 9 + se, v * 1.3, 215) - 0.5), t.lucido = 0.38, t.punta = 9;
            pieghe(3.4, 0.45, 0.60);
            const double g = 0.285 * o.mis.k, piega_ = std::exp(-std::pow((u - g) / 0.055, 2));
            if (q.mpp < 0.012) t.alb += 0.13 * piega_ * std::sin((u - g) * 165 + 1.6 * std::cos(v)) * (0.4 + 0.6 * std::cos(v));   // grinze al gomito
            const double pol = 0.505 * o.mis.k;
            if (std::abs(u - (pol - 0.075)) < tratto) t.alb -= 0.16;                      // paramano
            if (u > pol + 0.012) t.alb -= 0.20;
            if (o.divisa == Divisa::artigliere_it && std::abs(u - (pol - 0.070) + 0.018 * std::cos(v)) < tratto) t.r = OCRA, t.alb = 0.05;
            if (q.contorno == 201 && (o.divisa == Divisa::fante_it) && o.fila % 8 == 0 && u > pol - 0.12 && std::abs(std::remainder(u - (pol - 0.10) - 0.02 * std::abs(std::sin(v)), 0.022)) < 0.006 && u < pol - 0.076) t.r = NERO, t.alb = 0.15;   // i gradi del caporale
            break;
        }
        case Stoffa::calzoni: {
            panno(-0.05);
            if (vola) t.r = CUOIO, t.alb = -0.10 + 0.14 * (trama(u * 7, v * 1.5, 217) - 0.5), t.lucido = 0.2;
            pieghe(2.8, 0.45, 0.62);
            const double g = 0.42 * o.mis.k, piega_ = std::exp(-std::pow((u - g) / 0.07, 2));
            if (q.mpp < 0.012) t.alb += 0.12 * piega_ * std::sin((u - g) * 130 + 1.5 * std::cos(v));
            if (std::abs(std::abs(v) - PI / 2) * 0.08 < tratto) t.alb -= 0.09;
            fango(0.25 + 0.55 * piega_ * (std::cos(v) < 0 ? 1.0 : 0.3), u, v);
            break;
        }
        case Stoffa::fasce: {   // la fascia sale a spirale: ogni giro copre il bordo di quello sotto
            panno(-0.01);
            const double giro = (u + v / (2 * PI) * 0.046) / 0.046, f = giro - std::floor(giro);
            if (q.mpp < 0.013) t.alb += 0.10 * f - 0.06, t.alb -= f < std::max(0.16, 0.6 * q.mpp / 0.046) ? 0.18 : 0.0;
            fango(0.20 + 0.75 * liscio(0.12, 0.40, u), u, v);
            break;
        }
        case Stoffa::gambali:
            t.r = CUOIO, t.alb = 0.02, t.lucido = 0.75, t.punta = 12;
            if (std::abs(std::abs(v) - 1.9) < 0.10 && q.mpp < 0.012) t.alb -= 0.15;
            if (std::abs(u - 0.09) < 0.010 || std::abs(u - 0.33) < 0.010) t.alb -= 0.18;
            fango(0.55 * liscio(0.20, 0.42, u), u, v);
            break;
        case Stoffa::scarpa:
            t.r = CUOIO, t.alb = -0.15, t.lucido = 0.30, t.punta = 10;
            if (std::cos(v) < -0.72) t.r = NERO, t.alb = 0.02, t.lucido = 0;              // suola
            if (vicino && std::cos(v) > 0.6 && u > 0.02 && u < 0.10 && std::abs(std::remainder(u, 0.018)) < 0.004) t.alb += 0.22;   // lacci
            fango(0.80, u, v);
            break;
        case Stoffa::mano:
            t.r = PELLE, t.alb = 0.10 + o.carnagione;
            if (u > 0.066 && q.mpp < 0.006) {   // le dita
                const double l = std::sin(v) * 2;
                if (std::abs(l - std::round(l)) < std::max(0.16, 1.1 * q.mpp / 0.021) && std::abs(l) < 1.5) t.alb -= 0.26;
            }
            if (trama(u * 30, v * 3, 219 + se) < 0.40) t.alb -= 0.12;                      // grasso e polvere
            break;
        case Stoffa::collo: t.r = PELLE, t.alb = 0.03 + o.carnagione; break;
        case Stoffa::capelli: t.r = NERO; break;
        case Stoffa::viso: {
            const double az = u, el = v, aa = std::abs(az);
            const Rampa chioma = o.seme % 7 < 3 ? NERO : o.seme % 7 < 6 ? CUOIO : LEGNO;
            t.r = PELLE, t.alb = 0.19 + o.carnagione, t.lucido = 0.10, t.punta = 8;
            const bool sveglio = o.corpo.vivo && o.corpo.coscienza > 0.35;
            const double pallido = liscio(4.2, 2.8, o.corpo.sangue);
            t.alb += 0.12 * pallido;
            if ((el > 0.62 + 0.10 * std::cos(az * 3) || (aa > 1.15 && el > -0.28 - 0.42 * liscio(1.7, 2.3, aa) && !(std::abs(aa - 1.6) < 0.22 && std::abs(el - 0.02) < 0.30))) && !(aa < 0.9 && el < 0.55)) t.r = chioma, t.alb = 0.04 + 0.20 * (trama(az * 9, el * 9, 221) - 0.5);
            if (std::abs(el - 0.14) < 0.17 && aa > 0.16 && aa < 0.62) t.alb -= 0.13;                    // l'ombra dell'orbita
            if (el < -0.30 && aa < 1.2) t.alb -= 0.10 * (o.seme % 4 == 0 ? 1.6 : 0.8);                    // barba di tre giorni
            const double la = std::max(0.045, 0.75 * q.mpp / 0.09);
            if (q.mpp < 0.011) {
                if (std::abs(el - 0.255 - 0.05 * std::cos((aa - 0.36) * 5)) < la * 0.9 && aa > 0.15 && aa < 0.62) t.r = chioma, t.alb = 0.02;   // sopracciglia
                const double ex = (aa - 0.37) / 0.155, ey = (el - 0.105) / (sveglio ? 0.075 : 0.020);
                if (ex * ex + ey * ey < 1) {
                    t.lucido = 0;
                    if (!sveglio || q.mpp > 0.0055) t.r = NERO, t.alb = 0.08;
                    else {
                        t.r = BIANCO, t.alb = 0.02;
                        if (std::hypot((aa - 0.37) / 0.075, (el - 0.105) / 0.085) < 1) t.r = o.seme % 5 == 0 ? ACQUA : TERRA, t.alb = -0.20;
                    }
                }
                if (std::abs(el + 0.50) < la * 0.75 && aa < 0.27) t.r = PELLE, t.alb = -0.30;            // bocca
                if (aa < 0.20 && std::abs(el + 0.26) < 0.035) t.alb -= 0.20;                               // narici
            }
            if (o.baffi && std::abs(el + 0.375 + 0.10 * aa * aa * 4) < 0.085 && aa < 0.52) t.r = chioma, t.alb = 0.06;
            if (o.elmetto && el < 0.35 && std::abs(aa - (1.42 - 0.75 * liscio(-0.35, -1.05, el))) < std::max(0.05, 0.6 * q.mpp / 0.08)) t.r = CUOIO, t.alb = 0.0;   // soggolo
            if (el < -1.02 && o.elmetto && std::abs(std::cos(el) * std::cos(az) - 0.32) < 0.07) t.r = CUOIO, t.alb = 0.0;
            break;
        }
        case Stoffa::elmetto: case Stoffa::cresta: {
            t.r = it ? GRIGIOVERDE : TERRA, t.alb = it ? 0.0 : -0.13, t.lucido = it ? 0.45 : 0.28, t.punta = it ? 16 : 10;
            if (q.s == Stoffa::elmetto) {
                if (v < 0.35) t.alb -= 0.12;                                                              // orlo
                if (it && std::abs(v - 2.0) < std::max(0.10, 9 * q.mpp)) t.alb -= 0.16;
                if (it && vicino && std::abs(u) < 0.28 && v > 3.0 && v < 5.4) {                            // fregio nero a mascherina
                    const double x = u * 0.12, y = (v - 4.0) * 0.013;
                    if (std::hypot(x, y) < 0.010 || (y > 0.006 && y < 0.024 && std::abs(x) < 0.004 + 0.35 * (y - 0.006) && std::sin(x * 900) > -0.3) || (art && y < -0.006 && y > -0.020 && std::abs(std::abs(x) - std::abs(y) * 1.1) < 0.003)) t.r = NERO, t.alb = 0.10;
                }
                if (!it && vicino && std::hypot(std::remainder(std::abs(u) - 1.35, PI) * 0.11, (v - 2.6) * 0.02) < 0.006) t.alb -= 0.25;
            } else t.alb += 0.03;
            if (trama(u * 11 + se, v * 4.7, 223) > 0.755) t.r = METALLO, t.alb = -0.22, t.lucido = 0.2;       // vernice saltata
            if (trama(u * 5 + se, v * 2, 225) < 0.42 * (0.35 + o.polvere)) t.alb -= 0.09, t.lucido = 0;
            break;
        }
        case Stoffa::piume: {      // penne di gallo cedrone: nere, coi riflessi verdi
            const double barba = trama(u * 40 + se, v * 9, 229);
            t.r = barba > 0.62 ? VERDE : NERO, t.alb = (barba > 0.62 ? -0.34 : 0.03) + 0.10 * (barba - 0.5), t.lucido = 0.6, t.punta = 6;
            break;
        }
        case Stoffa::berretto:
            panno(0.03);
            if (std::abs(u - 0.028) < tratto) t.alb -= 0.14;
            if (std::abs(v) < 0.15 && u > 0.035 && u < 0.066) t.r = OCRA, t.alb = 0.10, t.lucido = 0.7;        // fregio, o coccarda
            break;
        case Stoffa::visiera: t.r = it ? NERO : CUOIO, t.alb = 0.10, t.lucido = 0.8; break;
        case Stoffa::casco_volo: {
            const double az = std::abs(u), el = v;
            if (az < 0.86 - 0.18 * std::max(0.0, -el) && el > -0.98 && el < 0.56) {
                t.buco = true;
                return t;
            }
            t.r = CUOIO, t.alb = -0.02 + 0.10 * (trama(u * 5, v * 5, 227) - 0.5), t.lucido = 0.45, t.punta = 9;
            if (std::abs(std::abs(u) - 1.05) < 0.035 || std::abs(u) < 0.03) t.alb -= 0.13;                    // cuciture
            if (vicino) {              // da vicino: gli spicchi del casco, i punti, il paraorecchi imbottito col suo bottone, la grana
                t.alb += 0.09 * (trama(u * 38, v * 46, 228) - 0.5);
                const double orecchio = std::hypot((az - 1.60) * 0.92, el + 0.10), dietro = std::abs(az - 2.35);
                if (orecchio < 0.36) t.alb += 0.05 * (1 - orecchio / 0.36) - (orecchio > 0.325 ? 0.13 : 0.0);
                else if (orecchio < 0.385 && std::fmod(std::atan2(el + 0.10, az - 1.60) * 9 + 40, 1.0) < 0.55) t.r = OCRA, t.alb = 0.05;
                if (dietro < 0.018 && el > 0.24) t.alb -= 0.12;
                else if (std::abs(dietro - 0.036) < 0.009 && el > 0.24 && std::fmod(el * 24 + 40, 1.0) < 0.55) t.r = OCRA, t.alb = 0.02;
                if (std::hypot((az - 1.60) * 0.92, el + 0.10) < 0.045) t.r = OCRA, t.alb = 0.10, t.lucido = 0.8;
            }
            if (const double e = std::abs(el - (o.occhiali_su ? 0.62 : 0.16)); e < 0.075 && az > (o.occhiali_su ? 0.3 : 0.8)) {      // elastico degli occhiali, con la fibbia
                t.r = NERO, t.alb = 0.14 + (vicino ? 0.10 * (std::fmod((el + 4) * 40, 1.0) < 0.5 ? 1 : -1) * (e < 0.055 ? 1 : 0) - (e > 0.062 ? 0.12 : 0.0) : 0.0);
                if (vicino && u > 2.62 && u < 2.84) t.r = METALLO, t.alb = (u < 2.66 || u > 2.80 || e > 0.052) ? 0.15 : -0.35, t.lucido = 0.7;
            }
            break;
        }
        case Stoffa::occhiali:
            if (u > 0.0315) {
                t.r = ACQUA, t.alb = -0.30 + 0.36 * std::pow(std::max(0.0, std::sin(v + 0.7)), 3), t.lucido = 0.9, t.punta = 30;
            } else t.r = CUOIO, t.alb = -0.12;
            break;
        case Stoffa::sciarpa: t.r = BIANCO, t.alb = -0.02 + 0.13 * std::sin(u * 260 + 3 * std::sin(v * 2)); break;
        case Stoffa::cinghia: t.r = CUOIO, t.alb = -0.02; break;
        case Stoffa::cuoio:
            t.r = it && !vola ? GRIGIOVERDE : CUOIO, t.alb = it && !vola ? -0.12 : 0.02, t.lucido = 0.35, t.punta = 10;
            if (std::abs(q.P.z - 0.004) < tratto) t.alb -= 0.20;
            if (std::hypot(q.P.y, q.P.z + 0.012) < 0.007 && vicino) t.r = OCRA, t.alb = 0.10;
            break;
        case Stoffa::zaino:
            t.r = OLIVA, t.alb = 0.02 + 0.10 * (trama(q.P.y * 11 + se, q.P.z * 11, 229) - 0.5);
            if (std::abs(q.P.z - 0.035 * o.mis.k) < tratto && q.N.x < 0.5) t.alb -= 0.20;
            if (std::abs(std::abs(q.P.y) - 0.075) < 0.011) {
                t.r = CUOIO, t.alb = 0.0;
                if (std::abs(q.P.z + 0.05) < 0.010) t.r = METALLO, t.alb = 0.05, t.lucido = 0.6;
            }
            fango(0.25, q.P.y * 2, q.P.z * 4);
            break;
        case Stoffa::coperta:
            t.r = it ? GRIGIOVERDE : GRIGIOAZZURRO, t.alb = -0.11 + 0.10 * std::sin(v * 3 + u * 8) + 0.08 * (trama(u * 14, v * 3, 231) - 0.5);
            if (std::abs(std::abs(u - 0.18) - 0.085) < 0.009) t.r = CUOIO, t.alb = 0;
            break;
        case Stoffa::borraccia:
            t.r = it ? LEGNO : GRIGIOAZZURRO, t.alb = it ? -0.02 + 0.10 * (trama(u * 60, v * 4, 233) - 0.5) : -0.05;
            if (std::abs(u - 0.037) < 0.010) t.r = it ? METALLO : CUOIO, t.alb = -0.05;
            break;
        case Stoffa::tascapane:
            t.r = OLIVA, t.alb = 0.05 + 0.10 * (trama(q.P.x * 12 + se, q.P.z * 12, 235) - 0.5);
            if (std::abs(q.P.z - 0.01) < tratto || std::abs(std::abs(q.P.x) - 0.123) < tratto) t.alb -= 0.16;
            if (vicino && std::hypot(std::abs(q.P.x) - 0.06, q.P.z - 0.0) < 0.008) t.r = METALLO, t.alb = 0;
            fango(0.45, q.P.x * 3, q.P.z * 4);
            break;
        case Stoffa::fucile_legno: t.r = LEGNO, t.alb = -0.15 + 0.16 * (trama(u * 5, v * 6 + u * 2, 237) - 0.5), t.lucido = 0.45; break;
        case Stoffa::fucile_ferro: t.r = METALLO, t.alb = -0.32, t.lucido = 0.85; break;
        case Stoffa::binocolo: t.r = NERO, t.alb = 0.12, t.lucido = 0.7; break;
        case Stoffa::sangue: t.r = ROSSO, t.alb = -0.62 + 0.14 * (trama(u * 70 + se, v * 5, 247) - 0.5), t.lucido = 0.10, t.punta = 12; break;
        case Stoffa::barella: t.r = TELA, t.alb = -0.16 + 0.10 * (trama(u * 14 + se, v * 6, 249) - 0.5) - (std::abs(v - 0.5) > 0.45 ? 0.12 : 0.0); break;
        case Stoffa::spallina: panno(0.08), t.alb += vicino ? 0.10 * std::sin(u * 380) : 0.0; break;
        default: t.r = METALLO;
    }
    // sangue: la macchia si allarga nel panno e cola
    // attorno a un arto: dove è entrato, e da lì in giù; solo una macchia grande gli gira attorno
    auto su_arto = [&](double lungo, double giro, double raggio) { return std::hypot(lungo * (lungo > 0 ? 0.62 : 1.1), std::remainder(v - giro, 2 * PI) * raggio); };
    if (ferite_viste > 0) for (const auto& m : o.macchie) {
        double d = 1e9;
        const int lato = q.contorno == 201 || q.contorno == 203 ? 1 : q.contorno == 202 || q.contorno == 204 ? -1 : 0;
        const double h1 = 0.285 * o.mis.k, h2 = 0.42 * o.mis.k;
        switch (m.membro) {
            case Membro::torace: case Membro::addome:
                if (q.s == Stoffa::giubba) {
                    const double h = m.membro == Membro::torace ? 0.47 * (1 - 0.52 * m.t) : 0.20 * m.t, dv = std::remainder(v - m.giro, 2 * PI) * 0.13;
                    d = std::hypot(u - h, dv);
                    if (u < h && u > h - 3.5 * m.r) d = std::min(d, std::abs(dv + 0.01 * std::sin(u * 60)) + 0.55 * m.r);
                }
                break;
            case Membro::braccio: if (q.s == Stoffa::manica && lato == m.lato) d = su_arto(u - h1 * m.t, m.giro, 0.050); break;
            case Membro::avambraccio: if (q.s == Stoffa::manica && lato == m.lato) d = su_arto(u - h1 - 0.245 * o.mis.k * m.t, m.giro, 0.042); break;
            case Membro::mano: if (q.s == Stoffa::mano && lato == m.lato) d = 0.03; break;
            case Membro::coscia: if (q.s == Stoffa::calzoni && lato == m.lato) d = su_arto(u - h2 * m.t, m.giro, 0.072); break;
            case Membro::gamba: if ((q.s == Stoffa::fasce || q.s == Stoffa::gambali) && lato == m.lato) d = su_arto(u - 0.405 * o.mis.k * m.t, m.giro, 0.048); break;
            case Membro::piede: if (q.s == Stoffa::scarpa && lato == m.lato) d = 0.04; break;
            case Membro::testa: if (q.s == Stoffa::viso) d = std::hypot((u - 0.7) * 0.08, (v - 0.35) * 0.05); break;
            case Membro::collo: if (q.s == Stoffa::collo || (q.s == Stoffa::giubba && u > 0.50)) d = 0.04; break;
            case Membro::nessuno: break;
        }
        if (d < 1e8 && d + 0.055 * (trama(u * 17 + se, v * 3.2, 239) - 0.5) < m.r) {      // bagnato al centro, l'orlo già secco; in un quarto d'ora il panno è rigido e bruno
            const double dentro = 1 - std::max(0.0, d) / std::max(0.01, m.r), secco = liscio(200, 1100, m.eta) * (1 - 0.35 * dentro), grana_ = 0.10 * (trama(u * 90, v * 14, 243) - 0.5);
            if (secco > 0.55 || (dentro < 0.12 && trama(u * 60, v * 9, 245) > 0.5)) t.r = CUOIO, t.alb = -0.34 + grana_, t.lucido = 0;
            else t.r = ROSSO, t.alb = -0.36 - 0.12 * dentro + grana_, t.lucido = 0.45 * dentro * (1 - secco), t.punta = 14;
        }
    }
    if (o.corpo.ustioni > 0.15 && trama(u * 8 + se, v * 1.6, 241) < 0.25 + 0.6 * o.corpo.ustioni) t.r = NERO, t.alb = 0.06, t.lucido = 0;
    return t;
}

void segna_croce(Tinta& t, int k, double grana_) {
    if (!k) return;
    t.r = k == 2 ? ROSSO : BIANCO, t.alb = (k == 2 ? 0.02 : -0.06) + 0.10 * (grana_ - 0.5), t.lucido = 0.12;
}
// La cassa dell'ambulanza: assi verniciate, feritoie a persiana in alto e in basso, il disco con la croce dietro la cabina, il numero; sul tetto il riquadro, largo quasi quanto il tetto [F: fotografie
// di Castions, 1915, e di Bologna, 1916]. Le tinte sono una stima: grigio chiaro la Croce Rossa Italiana, grigioverde l'esercito. x0 davanti, xc dietro, z0 il pianale, z1 la gronda
Tinta tinta_furgone(const V3& P, const V3& N, double mpp, double x0, double xc, double z0, double z1, std::uint64_t seme) {
    const bool cri = seme % 5 < 3;
    const auto se = static_cast<double>(seme % 100);
    const double g1 = trama(P.x * 1.3 + se, P.z * 1.7 + P.y * 1.1, 431), g2 = trama(P.x * 8 + P.y * 6, P.z * 9 - P.y * 3, 433), tratto = std::max(0.006, 0.55 * mpp);
    Tinta t;
    t.r = cri ? BIANCO : GRIGIOVERDE, t.alb = (cri ? -0.17 : -0.05) + 0.07 * (g1 - 0.5) + 0.05 * (g2 - 0.5), t.lucido = 0.25, t.punta = 12;
    const double xm = (x0 + xc) / 2;
    if (std::abs(N.z) > 0.7) {
        if (P.z > z1 - 0.02) {
            t.r = CAMPO, t.alb = -0.02 + 0.10 * (g1 - 0.5);                                               // la tela incatramata del tetto
            segna_croce(t, croce_rossa(P.x - xm, P.y, 0.74, false), g2);
            if (g1 + 0.3 * (g2 - 0.5) > 0.72) t.alb -= 0.10;
        }
        return t;
    }
    const bool fianco = std::abs(N.y) > 0.7;
    const double a = fianco ? P.x : P.y, sin_ = P.y > 0 ? -1.0 : 1.0;                                     // sin_: si legge da sinistra a destra sui due lati
    if (const double f = std::abs(std::remainder(a - (fianco ? x0 : 0.0), 0.145)); mpp < 0.05 && f < tratto) t.alb -= 0.09;       // le assi, in piedi
    if (fianco) {
        for (const auto& [za, zb] : {std::pair{z1 - 0.26, z1 - 0.10}, {z0 + 0.10, z0 + 0.22}})
            for (double c : {xm + 0.55, xm - 0.05, xm - 0.65})
                if (P.z > za && P.z < zb && std::abs(P.x - c) < 0.20) t.alb += mpp > 0.03 ? -0.10 : std::fmod((P.z - za) / 0.040, 1.0) < 0.45 ? -0.24 : 0.04;
        const double u = (P.x - (x0 - 0.42)) * sin_, v = P.z - (z0 + 0.80);
        segna_croce(t, croce_rossa(u, v, 0.27, true), g2);
        const char n[4]{static_cast<char>('1' + seme % 6), static_cast<char>('0' + seme * 7 % 10), static_cast<char>('0' + seme * 3 % 10), 0};
        if (mpp < 0.05 && scritta(n, (P.x - (xc + 0.62)) * sin_ * (1) + (sin_ > 0 ? 0.24 : 0.24), z0 + 0.46 - P.z, 0.042)) t.r = cri ? NERO : BIANCO, t.alb = cri ? 0.10 : -0.08;
        if (mpp < 0.04 && cri && scritta("CROCE ROSSA ITALIANA", (P.x - (xm - 0.33)) * sin_ + 0.78, z0 + 1.13 - P.z, 0.0195)) t.r = NERO, t.alb = 0.10;
        if (std::abs(P.z - (z0 + 0.30)) < tratto * 1.6 || std::abs(P.z - (z1 - 0.32)) < tratto * 1.6) t.alb -= 0.11;                // i listelli
    } else if (N.x < 0) {                                                                                 // dietro: due porte, e due dischi affiancati
        if (std::abs(P.y) < tratto * 1.4) t.alb -= 0.26;
        segna_croce(t, croce_rossa(P.y - 0.40, P.z - (z0 + 0.86), 0.25, true), g2), segna_croce(t, croce_rossa(P.y + 0.40, P.z - (z0 + 0.86), 0.25, true), g2);
        if (std::hypot(P.y - 0.07, P.z - (z0 + 0.62)) < 0.030) t.r = OCRA, t.alb = 0;
        for (double k : {0.30, 1.20}) if (std::abs(P.z - z0 - k) < 0.022 && std::abs(P.y) > 0.62) t.r = METALLO, t.alb = -0.25;                                  // i cardini
    } else if (std::abs(P.y) < 0.22 && std::abs(P.z - (z1 - 0.36)) < 0.13) t.r = NERO, t.alb = 0.0;                                                             // lo sportellino verso chi guida
    if (P.z < z0 + 0.55 && trama(P.x * 2.7 + se, P.z * 3.6 + P.y, 435) + 0.4 * (g2 - 0.5) < 0.46 - 0.5 * (P.z - z0)) t.r = CAMPO, t.alb = -0.20 + 0.14 * (g2 - 0.5), t.lucido = 0;      // fango
    return t;
}

// ---------------------------------------------------------------- mezzi

// Le lastre dell'autoblindo: file di chiodi lungo i bordi, il contorno delle porte, la fascia tricolore attorno alla torretta
template <class V>
void tinta_blindo(V3 P, V3 N, const Mezzo& k, const Componente& p, double mpp, double tratto, const V& vernice, Tinta& t) {
    const auto& s = k.scheda();
    const auto& h = s.scafo;
    vernice(0.02);
    if (t.r.base == TERRA.base && trama(P.x * 2.3 + P.y, P.z * 2.1 - P.y * 1.3, 363) < 0.62) t.r = GRIGIOVERDE, t.alb = -0.02, t.lucido = 0.34;      // nichel e cromo: arrugginisce poco
    const double chiodo = std::max(0.0085, 0.42 * mpp);
    auto fila = [&](double da_bordo, double lungo, double passo_) {      // la testa tonda del chiodo: luce sopra, ombra sotto
        if (mpp > 0.022) { if (std::abs(da_bordo - 0.032) < 0.012) t.alb += 0.035; return; }
        const double a = std::remainder(lungo, passo_), b = da_bordo - 0.032, r = std::hypot(a, b);
        if (r < chiodo) t.alb += 0.13, t.lucido = 0.6;
        else if (r < chiodo * 1.7) t.alb -= 0.09;
    };
    if (p.moto == Moto::torre && p.gira >= 0) {             // una torretta (nelle mitragliatrici «gira» è il numero dell'arma)
        const auto& T = k.torri[S(p.gira)];
        const double alta = p.gira == 0 ? h.torretta_h : h.torrettina_h, z = P.z - T.perno.z, g = std::atan2(P.y - T.perno.y, P.x - T.perno.x), R = T.raggio, r = std::hypot(P.x - T.perno.x, P.y - T.perno.y);
        if (std::abs(N.z) < 0.6 && r > R - 0.005) {
            if (p.gira == 0 && s.stile == "lancia_1zm" && z > 0.075 && z < alta - 0.075) {      // verde in alto, bianco, rosso in basso [F: la macchina di Trieste]
                const int f = std::clamp(static_cast<int>((z - 0.075) / (alta - 0.150) * 3), 0, 2);
                const double usura = trama(g * 5, P.z * 9, 361);
                t.r = f == 2 ? VERDE : f == 1 ? BIANCO : ROSSO, t.alb = (f == 1 ? -0.03 : 0.0) + 0.09 * (usura - 0.5), t.lucido = 0.28;
                if (usura > 0.80) t.r = GRIGIOVERDE, t.alb = 0.0;
                if (std::abs(z - 0.075) < tratto * 0.6 || std::abs(z - alta + 0.075) < tratto * 0.6) t.alb -= 0.08;
            }
            fila(std::min(z, alta - z), g * R, 0.062);
            const double giunto = std::abs(std::remainder(g - PI / 10, 2 * PI / 5)) * R;      // le lastre curve sono cinque: un coprigiunto per ciascuna
            if (giunto < 0.004 + tratto * 0.4) t.alb -= 0.12;
            if (z > 0.05 && z < alta - 0.05) fila(giunto + 0.004, z, 0.062);
        } else {
            fila(R - r, g * R, 0.070);
            if (const double q = std::remainder(g, PI / 2) * r; r < R * 0.98 && std::abs(q) < 0.003 + tratto * 0.4) t.alb -= 0.08;
        }
        return;
    }
    if (p.lamiera < 0) return;
    const Lamiera& L = k.lamiere[S(p.lamiera)];
    double vicino = 1e9, lungo = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        const V3 e = L.a[(i + 1) % 4] - L.a[i];
        const double n = norma(e);
        if (n < 1e-6) continue;
        const V3 u = e * (1 / n), r = P - L.a[i];
        const double x = punto(r, u), d = norma(r - u * x);
        if (d < vicino) vicino = d, lungo = x;
    }
    fila(vicino, lungo, 0.068);
    if (vicino < 0.003 + tratto * 0.4) t.alb -= 0.14;
    if (p.nome.starts_with("fiancata di guida")) {              // la porta: il suo bordo in ombra, i chiodi attorno
        const double x0 = -0.30, x1 = 0.16, z0 = 0.60, z1 = 1.30 + (s.misure.x_muso - 1.08 - P.x) / 1.18 * 0.60 - 0.10;
        const double d = std::min({P.x - x0, x1 - P.x, P.z - z0, z1 - P.z});
        if (std::abs(d) < 0.003 + tratto * 0.5) t.alb -= 0.20;
        else if (d < 0) { if (P.x > x0 - 0.06 && P.x < x1 + 0.06 && P.z > z0 - 0.06 && P.z < z1 + 0.06) fila(-d, P.x + P.z, 0.075); }
        else if (d < 0.02) t.alb += 0.05;
    }
    if (p.nome.starts_with("fiancata del cofano") && P.z > 0.80 && P.z < 1.08 && P.x < s.misure.x_muso - 0.26 && P.x > s.misure.x_muso - 0.92) {      // le prese d'aria del cofano
        const double f = (P.x - s.misure.x_muso) / 0.075 - std::floor((P.x - s.misure.x_muso) / 0.075);
        if (mpp < 0.026) t.alb += f < 0.34 ? -0.24 : f < 0.52 ? 0.12 : 0.0;
        else t.alb -= 0.05;
    }
}

Tinta tinta_mezzo(const Punto& q, const Mezzo& k, int parte) {
    const V3 &P = q.P, &N = q.N;
    const Componente& p = k.pezzi[S(parte)];
    const auto& s = k.scheda();
    const bool fiat = s.stile == "fiat_18bl" || s.sanita(), au = s.stile == "m5_8";
    const auto se = static_cast<std::uint32_t>(k.seme % 1000);
    const double tratto = std::max(0.004, 0.55 * q.mpp);
    const bool vicino = q.mpp < 0.010;
    Tinta t;
    bool legno = false, verniciato = false;
    const double gr1 = trama(P.x * 1.3 + se, P.z * 1.7 + P.y * 1.1, 301), gr2 = trama(P.x * 7 + P.y * 5, P.z * 8 - P.y * 3, 303), gr3 = trama(P.x * 19 + P.y * 13, P.z * 23 - P.y * 11, 304);
    auto fango = [&](double quanto) {
        if (trama(P.x * 2.7 + P.y * 1.9 + se, P.z * 3.6 + P.y * 0.8, 305) + 0.42 * (gr3 - 0.5) < 0.22 + 0.42 * quanto) t.r = CAMPO, t.alb = -0.21 + 0.16 * (gr2 - 0.5), t.lucido = 0;
    };
    const double basso = p.moto == Moto::ruota ? 0.62 : au ? 0.10 : liscio(1.15, 0.30, P.z) * 0.80;
    auto vernice = [&](double chiaro) {
        verniciato = true;
        t.r = au ? (gr1 > 0.60 ? OLIVA : GRIGIOVERDE) : GRIGIOVERDE, t.alb = chiaro - 0.085 + 0.09 * (gr1 - 0.5) + 0.05 * (gr2 - 0.5), t.lucido = 0.34, t.punta = 14;
        const double sc = gr3 + 0.45 * (gr2 - 0.5);
        if (sc > 0.80) t.r = TERRA, t.alb = -0.20, t.lucido = 0.1;                          // scrostata: sotto, ruggine
        else if (sc > 0.76) t.alb += 0.07;
        if (N.z > 0.75) t.alb += 0.03, t.lucido *= 0.5;                                       // polvere sui piani
    };
    switch (q.s) {
        case Stoffa::vernice: {
            vernice(0.03);
            if (p.tipo == Organo::cofano) {
                const double xm = s.misure.x_muso, a = std::abs(P.y);
                if (P.x > xm - 0.98 && P.x < xm - 0.32 && P.z > 0.86 && P.z < 1.13 && a > 0.2) {   // feritoie: labbro in luce, taglio in ombra
                    const double f = (P.x - xm) / 0.060 - std::floor((P.x - xm) / 0.060);
                    if (q.mpp < 0.022) t.alb += f < 0.38 ? -0.26 : f < 0.58 ? 0.13 : 0.0;
                    if (std::abs(P.z - 0.86) < tratto || std::abs(P.z - 1.13) < tratto) t.alb -= 0.10;
                }
                if (std::abs(P.x - (xm - 0.27)) < 0.011 || std::abs(P.x - (xm - 1.05)) < 0.011) t.alb -= 0.13;
                if (a < 0.014) t.r = METALLO, t.alb = -0.14, t.lucido = 0.6;                       // cerniera
                if (std::abs(P.z - 1.20) < tratto) t.alb -= 0.14;
                if (k.calore > 0.9 && gr2 > 0.6) t.r = TERRA, t.alb = -0.05;
            }
            if ((p.tipo == Organo::riservetta || p.tipo == Organo::serbatoio) && vicino) {   // lamiera chiodata
                const V3 l = P - p.cg;
                const double by = p.semi.y - std::abs(l.y), bz = p.semi.z - std::abs(l.z);
                if ((by < 0.030 && std::hypot(by - 0.015, std::remainder(l.z, 0.07)) < 0.006) || (bz < 0.030 && std::hypot(bz - 0.015, std::remainder(l.y, 0.07)) < 0.006)) t.alb += 0.13;
            }
            if (p.tipo == Organo::longherone && vicino && std::hypot(std::remainder(P.x, 0.12), std::abs(P.z - 0.74) - 0.045) < 0.009) t.alb += 0.14;
            if (p.tipo == Organo::canna) t.lucido = 0.5, t.alb -= 0.02;
            if (p.tipo != Organo::canna && p.tipo != Organo::ricuperatore) fango(basso);
            break;
        }
        case Stoffa::legno_verniciato: vernice(-0.03), legno = true; break;
        case Stoffa::cuffia: {
            if (fiat) vernice(0.07), t.lucido = 0.5;
            else t.r = OCRA, t.alb = -0.03, t.lucido = 0.95, t.punta = 18;
            if (!fiat) {   // targhetta ovale
                const double y = P.y / 0.085, z = (P.z - 1.355) / 0.026;
                if (N.x > 0.4 && y * y + z * z < 1) t.r = GRIGIOAZZURRO, t.alb = -0.12;
            }
            break;
        }
        case Stoffa::nucleo_radiatore: {   // nido d'ape
            const double c = 0.021, a = P.y / c, b = P.z / c * 1.1547;
            const int j = static_cast<int>(std::floor(b));
            const double fa = a + 0.5 * (j & 1) - std::floor(a + 0.5 * (j & 1)), fb = b - j;
            t.r = METALLO, t.alb = -0.20;
            if (q.mpp < 0.012) t.alb = std::hypot(fa - 0.5, (fb - 0.5) * 0.9) < 0.36 ? -0.40 : -0.10;
            if (fiat && scritta("FIAT", 0.185 + P.y, 1.20 - P.z, 0.0245)) t.r = OCRA, t.alb = 0.10, t.lucido = 0.8;   // le lettere d'ottone [S]
            if (k.perdita_acqua > 0.01 && trama(P.y * 9, P.z * 1.6, 307) < 0.42 && P.z < 1.1) t.alb -= 0.14, t.lucido = 0.9;
            break;
        }
        case Stoffa::ottone: t.r = OCRA, t.alb = -0.06 + 0.07 * (gr2 - 0.5), t.lucido = 0.95, t.punta = 18; break;
        case Stoffa::bossolo: t.r = OCRA, t.alb = 0.04, t.lucido = 0.95, t.punta = 16; break;
        case Stoffa::bronzo:   // canna in bronzo autofrettato: patina e striature del tornio
            t.r = gr1 > 0.58 ? TERRA : OCRA, t.alb = gr1 > 0.58 ? 0.02 : -0.14, t.alb += 0.06 * (trama(P.x * 26, P.y * 3 + P.z * 3, 309) - 0.5), t.lucido = 0.80, t.punta = 14;
            t.alb -= 0.30 * k.art.calore * liscio(0.9, 1.6, P.x);
            break;
        case Stoffa::acciaio: t.r = METALLO, t.alb = -0.04, t.lucido = 0.95; break;
        case Stoffa::ferro:
            t.r = METALLO, t.alb = -0.27 + 0.05 * (gr2 - 0.5), t.lucido = 0.40;
            if (gr3 > 0.68) t.r = TERRA, t.alb = -0.14, t.lucido = 0.1;                          // ruggine
            fango(basso * 0.9);
            break;
        case Stoffa::ghisa:
            t.r = METALLO, t.alb = -0.34 + 0.06 * (gr2 - 0.5), t.lucido = 0.45, t.punta = 10;
            if (gr1 > 0.55) t.r = NERO, t.alb = 0.06, t.lucido = 0.6;                              // olio
            break;
        case Stoffa::razza: t.r = NERO, t.alb = 0.10, t.lucido = 0.8; break;
        case Stoffa::gomma_piena:
            t.r = NERO, t.alb = 0.17 + 0.10 * (gr2 - 0.5), t.lucido = 0.12;
            fango(0.50);
            break;
        case Stoffa::foglia: t.r = METALLO, t.alb = -0.28, t.lucido = 0.35; if (gr2 > 0.6) t.r = TERRA, t.alb = -0.08; fango(0.45); break;
        case Stoffa::catena: {
            const double f = P.x / 0.050 - std::floor(P.x / 0.050);
            t.r = METALLO, t.alb = -0.22 + (q.mpp < 0.02 ? (f < 0.42 ? 0.10 : f < 0.55 || f > 0.92 ? -0.16 : -0.02) : 0.0), t.lucido = 0.5;
            if (p.sano < 0.15) t.buco = p.tipo == Organo::catena && P.x > -1.35;
            break;
        }
        case Stoffa::tela_cerata: {
            const V3 c = p.indice == 10 ? V3{P.x, 0, 1.6} : V3{P.x, 0, s.misure.altezza_pianale + 0.95};
            const bool dentro = punto(N, P - c) < 0 && !(p.indice == 10 && P.z < 2.2 && std::abs(N.x) > 0.7);
            t.r = CAMPO, t.alb = -0.09 + 0.10 * (gr1 - 0.5) + 0.07 * (trama(P.x * 9, P.z * 3 + P.y * 3, 311) - 0.5), t.passa = 0.22, t.lucido = 0.10, t.punta = 6;
            const V3 l = P - p.cg;
            if (std::abs(std::abs(l.x) - p.semi.x) < tratto * 1.3) t.alb -= 0.13;                   // cuciture dei teli
            if (vicino && p.lato != 0 && P.z < s.misure.altezza_pianale + s.misure.altezza_sponda + 0.03) {
                const double f = std::remainder(P.x, 0.30);
                if (std::abs(f) < 0.014) t.r = OCRA, t.alb = -0.05;                                  // occhielli
                else if (std::abs(P.z - (s.misure.altezza_pianale + s.misure.altezza_sponda - 0.055) - 0.05 * std::abs(f) / 0.15) < 0.010) t.r = LEGNO, t.alb = 0.05;   // la corda che la tende
            }
            t.alb -= 0.10 * liscio(0.52, 0.30, trama(P.x * 1.1 + 5, P.z * 0.6 + P.y * 0.5, 313));       // colature
            fango(0.45 * liscio(1.9, 1.3, P.z));
            if (dentro) t.scala = 0.55;
            break;
        }
        case Stoffa::assito: case Stoffa::piattaforma: {
            legno = true;
            const bool piano = std::abs(N.z) > 0.6;
            const double tr = piano ? P.y : P.z, passo_ = piano ? 0.150 : 0.155, i = std::floor(tr / passo_), f = tr / passo_ - i;
            const double vena = trama(P.x * 1.8 + i * 3.7, tr * 34, 315);
            if (p.tipo == Organo::sponda && !piano && !s.cannone.c_e) {   // assi verniciate, consumate agli spigoli
                vernice(0.03 + 0.05 * (grana(static_cast<int>(i), 3, 17) - 0.5)), t.lucido = 0.15;
                if (vena > 0.71) t.r = CAMPO, t.alb = -0.16;
            } else {
                t.r = LEGNO, t.alb = -0.13 + 0.20 * (vena - 0.5) + 0.09 * (grana(static_cast<int>(i), static_cast<int>(std::floor(P.x / 1.7 + 0.37 * i)), 19) - 0.5);
                if (piano && gr1 < 0.47) t.r = CAMPO, t.alb -= 0.04;                                    // terra degli scarponi
            }
            if (f < std::max(0.045, 0.6 * q.mpp / passo_)) t.alb -= 0.24;
            if (vicino && std::hypot(std::remainder(P.x, 0.62), (f - 0.5) * passo_) < 0.0065) t.r = METALLO, t.alb = -0.22;
            fango(basso * 0.8);
            break;
        }
        case Stoffa::furgone: {
            legno = true;
            const double xk = s.misure.x_muso - 2.37;
            t = tinta_furgone(P, N, q.mpp, xk - 0.08, s.misure.x_muso - s.misure.lunghezza, s.misure.altezza_pianale, s.misure.altezza_pianale + s.misure.altezza_sponda, k.seme);
            break;
        }
        case Stoffa::centina: legno = true, t.r = LEGNO, t.alb = -0.10 + 0.16 * (trama(P.x * 9 + P.y * 6, P.z * 6, 317) - 0.5); break;
        case Stoffa::cassa: {
            legno = true;
            const double f = P.z / 0.085 - std::floor(P.z / 0.085);
            t.r = LEGNO, t.alb = 0.0 + 0.16 * (trama(P.x * 2 + P.y * 2, P.z * 36, 319) - 0.5) + 0.08 * (grana(static_cast<int>(std::floor(P.z / 0.085)), p.indice, 21) - 0.5);
            if (f < 0.07 && std::abs(N.z) < 0.5) t.alb -= 0.18;
            if (std::abs(N.y) > 0.7 && scritta(au ? "8" : "75", (P.x - p.cg.x) * (N.y > 0 ? -1 : 1) + 0.12, p.cg.z + 0.10 - P.z, 0.016)) t.r = NERO, t.alb = 0.10;
            break;
        }
        case Stoffa::sacco: {   // iuta: trama grossa, umida in basso
            t.r = CAMPO, t.alb = 0.03 + 0.14 * (gr1 - 0.5) + 0.08 * (gr2 - 0.5);
            if (q.mpp < 0.006) t.alb += 0.045 * std::sin((P.x + P.y) * 520) * std::sin(P.z * 520);
            if (P.z < 0.20) t.alb -= 0.12 * (1 - P.z / 0.20);
            if (gr1 < 0.36) t.r = TERRA, t.alb = 0.02;
            break;
        }
        case Stoffa::pelle_sedile: {
            legno = true;
            t.r = CUOIO, t.alb = 0.0 + 0.12 * (gr1 - 0.5), t.lucido = 0.42, t.punta = 9;
            const double a = std::remainder(P.y, 0.104), b = std::remainder(p.indice == 1 ? P.z : P.x, 0.12);
            if (std::hypot(a, b) < 0.013) t.alb -= 0.26;
            else if (q.mpp < 0.012 && std::abs(std::abs(a) * 1.15 - std::abs(b)) < 0.006) t.alb -= 0.09;
            break;
        }
        case Stoffa::cuoio: t.r = CUOIO, t.alb = 0.0, t.lucido = 0.3; break;
        case Stoffa::targa: {
            t.r = BIANCO, t.alb = 0.02;
            const double x = 0.48 - P.y, y = s.misure.altezza_pianale + 0.19 - P.z;
            if (scritta("RE", x - 0.020, y - 0.030, 0.0125)) t.r = ROSSO, t.alb = 0.02;
            char n[6]{static_cast<char>('1' + k.seme % 5), static_cast<char>('0' + k.seme * 7 % 10), static_cast<char>('0' + k.seme * 3 % 10), static_cast<char>('0' + k.seme * 9 % 10), 0, 0};
            if (scritta(n, x - 0.155, y - 0.030, 0.0125)) t.r = NERO, t.alb = 0.08;
            fango(0.25);
            break;
        }
        case Stoffa::vetro_faro:
            t.r = ACQUA, t.alb = 0.12 + (vicino ? 0.10 * std::sin(P.y * 260) : 0.0), t.lucido = 1.3, t.punta = 30;
            break;
        case Stoffa::volantino: t.r = p.tipo == Organo::volante ? LEGNO : METALLO, t.alb = p.tipo == Organo::volante ? -0.14 : -0.18, t.lucido = 0.6; break;
        case Stoffa::granata: t.r = GRIGIOAZZURRO, t.alb = -0.08, t.lucido = 0.5; break;
        case Stoffa::spoletta: t.r = OCRA, t.alb = 0.05, t.lucido = 1.0; break;
        case Stoffa::blindo: tinta_blindo(P, N, k, p, q.mpp, tratto, [&](double c) { vernice(c); }, t); fango(basso * 0.75); break;
        case Stoffa::blindo_dentro: t.r = BIANCO, t.alb = -0.10 + 0.08 * (gr1 - 0.5), t.lucido = 0.15; break;      // dentro era dipinta di chiaro [F]
        case Stoffa::lamella: vernice(-0.01), t.lucido = 0.25; fango(basso * 0.8); break;
        case Stoffa::pneumatico: t.r = BIANCO, t.alb = -0.19 + 0.10 * (gr2 - 0.5) + 0.05 * (gr1 - 0.5), t.lucido = 0.10; fango(0.42); break;      // gomma chiara, senza nerofumo: nelle fotografie è quasi bianca [F]
        case Stoffa::buio: t.r = NERO, t.alb = -0.12, t.lucido = 0; break;
        default: t.r = METALLO;
    }
    // ---- danni
    const bool tela = p.tipo == Organo::telone;
    if (tela && p.pelle < 0.985) {
        const double n = trama(P.x * 1.9 + se, P.z * 1.9 + P.y * 1.6, 321 + static_cast<std::uint32_t>(parte)), soglia = 0.17 + 0.64 * p.pelle;
        if (n > soglia) {
            t.buco = true;
            return t;
        }
        if (n > soglia - 0.035) t.alb += p.bruciato > 0.01 ? -0.4 : 0.14;
        if (p.bruciato > 0.01 && n > soglia - 0.17) t.r = NERO, t.alb = 0.0;
        if (p.fuoco > 0.1 && n > soglia - 0.050) t.brace = 0.55 + 0.4 * p.fuoco;
    } else if (p.bruciato > 0.004) {
        const double n = trama(P.x * 1.6 + P.y + se, P.z * 1.8 - P.y * 0.7, 323), b = p.bruciato;
        if ((legno || q.s == Stoffa::gomma_piena) && n > 1.28 - 0.80 * b) {   // consumato
            t.buco = true;
            return t;
        }
        if (n < 0.28 + 1.25 * b) {
            if (!legno && b > 0.45 && gr2 > 0.52 && p.fuoco < 0.2) t.r = TERRA, t.alb = -0.04;     // lamiera cotta: ruggine viva
            else t.r = NERO, t.alb = 0.05 + (legno ? 0.12 * std::max(0.0, std::sin(P.x * 60 + P.z * 40)) : 0.0);
            t.lucido = 0;
        } else t.alb -= 0.25 * liscio(0, 0.4, b);
        if (p.fuoco > 0.2 && trama(P.x * 3 + k.tempo * 0.35, P.z * 3 - k.tempo * 0.5 + P.y, 325) > 0.86 - 0.26 * p.fuoco * (legno ? 1.0 : 0.6)) t.brace = 0.42 + 0.45 * p.fuoco;
    }
    if (!tela && p.pelle < 0.85 && legno && p.bruciato < 0.1)
        if (const double sch = trama(P.x * 6 + se, P.z * 20 + P.y * 20, 327) - 0.45 - 0.40 * p.pelle; sch > 0) t.r = LEGNO, t.alb = 0.10 - 0.8 * std::min(0.25, sch);   // schegge vive
    if (verniciato && p.sano < 0.7 && gr1 > 0.35 + 0.5 * p.sano) t.alb -= 0.12, t.lucido = 0.5;
    for (const auto& f : p.fori) {
        const V3 d0 = P - (p.cg + V3{static_cast<double>(f.u) * p.semi.x, static_cast<double>(f.v) * p.semi.y, static_cast<double>(f.w) * p.semi.z});
        const double nn = punto(d0, N);
        if (std::abs(nn) > 0.16) continue;
        const V3 g = d0 - N * nn;
        const double rr = std::max(static_cast<double>(f.r) * 1.6, 0.55 * q.mpp), d2 = punto(g, g);
        if (d2 > rr * rr * 6.5) continue;
        if (d2 < rr * rr) {
            if (tela || p.tipo == Organo::cofano || p.tipo == Organo::parafango) {
                t.buco = true;
                return t;
            }
            t.r = NERO, t.alb = -0.25, t.lucido = 0;
        } else if (q.mpp < 0.02) {
            if (tela) t.alb += 0.10;
            else if (q.s == Stoffa::sacco) t.r = CAMPO, t.alb = 0.18;
            else if (legno) t.r = LEGNO, t.alb = 0.20;
            else t.r = METALLO, t.alb = 0.16, t.lucido = 0.8;
        }
    }
    return t;
}

// ---------------------------------------------------------------- i campi di volo

bool gr_catrame(double g) { return g > 0.44; }
Tinta tinta_cosa(const Punto& q, const Cosa& c) {
    const V3 P = q.P, N = q.N;
    const auto se = static_cast<double>(c.seme % 1000);
    const double g1 = trama(P.x * 0.55 + se, P.y * 0.5 + P.z * 0.7, 331), g2 = trama(P.x * 3 + P.y * 2 + se, P.z * 4 - P.y * 1.5, 333), g3 = q.mpp < 0.03 ? trama(P.x * 13 + P.y * 9, P.z * 17 - P.y * 7, 335) : 0.5;
    const double tratto = std::max(0.018, 0.55 * q.mpp);
    Tinta t;
    switch (q.s) {
        case Stoffa::telo_hangar: {   // cotone grosso a teli cuciti, dipinto a macchie o lasciato chiaro; di dentro passa la luce
            const bool grande = c.tipo == Arredo::hangar, dipinto = c.seme % 3 == 0;
            const V3 centro{P.x, 0, c.semi.z * 0.9};
            const bool dentro = punto(N, P - centro) < 0 && std::abs(N.x) < 0.8;
            t.r = CAMPO, t.alb = 0.17 + 0.13 * (g1 - 0.5) + 0.08 * (g2 - 0.5), t.passa = 0.30, t.lucido = 0.08, t.punta = 6;
            if (dipinto && !dentro) {
                const double m = trama(P.x * 0.16 + se, (P.y + P.z) * 0.17, 337);
                if (m > 0.55) t.r = GRIGIOVERDE, t.alb = 0.05 + 0.10 * (g1 - 0.5);
                else if (m < 0.36) t.r = TERRA, t.alb = 0.18 + 0.10 * (g1 - 0.5);
            }
            const double w = grande ? 1.45 : 1.3, f = std::abs(std::remainder(std::abs(N.x) > 0.8 ? P.y : P.x, w));
            if (q.mpp < 0.12 && f < tratto) t.alb -= 0.12;                                         // cuciture
            if (q.mpp < 0.02 && std::abs(f - 0.05) < 0.008 && std::abs(std::remainder(P.z + P.y, 0.05)) < 0.012) t.alb += 0.10;
            const double cola = trama(P.x * 1.6 + se + P.y * 0.3, P.z * 0.25, 339);                  // acqua e polvere colate
            t.alb -= 0.14 * liscio(0.52, 0.28, cola) * (std::abs(N.z) < 0.6 ? 1.0 : 0.5);
            if (P.z < 0.55 && std::abs(N.z) < 0.7 && g2 + 0.25 * g3 > 0.42 + 0.9 * P.z) t.r = TERRA, t.alb = 0.02 + 0.1 * (g3 - 0.5);   // fango schizzato
            if (const double rx = std::floor(P.x / w), rz = std::floor((P.z + std::abs(P.y)) / 1.9); grana(static_cast<int>(rx) + 40, static_cast<int>(rz) + (P.y > 0 ? 9 : 3), 341 + c.seme % 50) > 0.965) {   // toppe
                const double a = std::abs(std::remainder(P.x - w / 2, w)), b = std::abs(std::remainder(P.z + std::abs(P.y) - 0.95, 1.9));
                if (a < 0.40 && b < 0.32) t.alb += (a > 0.37 || b > 0.29) ? -0.14 : 0.07;
            }
            if (dentro) t.scala = 0.62, t.passa = 0.5;
            if (c.rotta > 0.02) {
                const double n = trama(P.x * 0.9 + se, P.z * 0.9 + P.y * 0.6, 343);
                if (n > 1.02 - 0.45 * c.rotta) { t.buco = true; return t; }
                if (n > 0.97 - 0.45 * c.rotta) t.alb += 0.06;
                t.alb += c.rotta * (-0.34 + 0.62 * (trama(P.x * 1.9 + se, P.y * 1.9 + P.z * 2.4, 344) - 0.5) + 0.22 * (g2 - 0.5));       // a terra: pieghe, polvere, impronte
            }
            break;
        }
        case Stoffa::telo_manica: {
            const double u = std::atan2(N.y, N.z);
            const V3 l = P;
            const double lungo = norma(V3{l.x, l.y, 0}) + std::max(0.0, 2 * c.semi.z - 0.25 - l.z) * 0.7;
            t.r = static_cast<int>(std::floor(lungo / 0.55)) % 2 ? ROSSO : BIANCO, t.alb = (t.r.base == ROSSO.base ? 0.04 : 0.08) + 0.06 * std::sin(u * 5), t.passa = 0.5;
            break;
        }
        case Stoffa::legno_grezzo: {
            const bool piccolo = c.tipo == Arredo::cavalletto && c.semi.z < 0.2;
            const double tr = c.tipo == Arredo::baracca ? (q.contorno < 25 ? (std::abs(N.x) > 0.5 ? P.y : P.x) : 0.0) : P.z + P.y, i = std::floor(tr / 0.18), f = tr / 0.18 - i;
            const double vena = trama(P.z * 1.7 + i * 5.1, tr * 30 + P.x * 2, 345);
            t.r = LEGNO, t.alb = -0.06 + 0.20 * (vena - 0.5) + 0.08 * (g1 - 0.5);
            if (c.tipo == Arredo::baracca && q.contorno < 25) {   // tavole verticali catramate, scolorite
                t.r = gr_catrame(g1) ? TERRA : LEGNO, t.alb += t.r.base == TERRA.base ? 0.10 : -0.08;
                t.alb += 0.10 * (grana(static_cast<int>(i), 5, 347) - 0.5);
                if (f < std::max(0.05, 0.6 * q.mpp / 0.18)) t.alb -= 0.22;
                if (P.z < 0.35 && g2 > 0.4) t.r = TERRA, t.alb = -0.05;
            }
            if (piccolo && P.z > 2 * c.semi.z - 0.02) t.r = ROSSO, t.alb = 0.0;                   // il dorso dipinto: nell'erba si deve vedere
            break;
        }
        case Stoffa::carta_catramata: {
            const double f = std::remainder(P.y, 0.95);
            t.r = NERO, t.alb = 0.20 + 0.12 * (g1 - 0.5) + 0.08 * (g2 - 0.5), t.lucido = 0.25;
            if (std::abs(f) < tratto * 1.4) t.r = LEGNO, t.alb = -0.10;                              // i listelli che la tengono
            if (g1 > 0.62) t.r = TERRA, t.alb = 0.05;
            break;
        }
        case Stoffa::lamiera: {   // ondulata, zincata e poi imbrattata di grigio: fogli da ottanta centimetri, ruggine che cola dalle giunte
            const double tr = std::abs(N.x) > 0.6 ? P.y : P.x, giu_ = std::abs(N.z) > 0.3 ? P.y : P.z, foglio = std::floor(tr / 0.80), fila = std::floor(giu_ / 1.9), vivo = std::clamp(1.4 - 34 * q.mpp, 0.0, 1.0);
            t.r = GRIGIOAZZURRO, t.lucido = 0.35, t.punta = 9, t.alb = -0.04 + 0.10 * (grana(static_cast<int>(foglio), static_cast<int>(fila), 351) - 0.5) + 0.08 * (g2 - 0.5) + 0.13 * vivo * std::sin(tr * 2 * PI / 0.076);
            if (std::abs(std::remainder(tr, 0.80)) < std::max(0.012, 0.5 * q.mpp) && q.mpp < 0.12) t.alb -= 0.10;
            const double cola = trama(tr * 3.1, giu_ * 0.45, 352, 3), g = giu_ / 1.9 - fila;
            if (cola + 0.20 * g > 0.79) t.r = CUOIO, t.alb = -0.02 + 0.12 * (g1 - 0.5), t.lucido = 0.05;
            if (c.bruciato > 0.1 && g2 < 0.4 + c.bruciato) t.r = NERO, t.alb = 0.05, t.lucido = 0;
            break;
        }
        case Stoffa::latta: {   // fusti da benzina: vernice, ammaccature, scritte
            t.r = c.tipo == Arredo::vagone ? METALLO : c.tipo == Arredo::piazzola || c.tipo == Arredo::autolettiga || c.tipo == Arredo::autocarro ? GRIGIOVERDE : c.seme % 4 == 0 ? ROSSO : GRIGIOVERDE, t.alb = (c.tipo == Arredo::vagone ? -0.16 : -0.02) + 0.10 * (g2 - 0.5), t.lucido = 0.55, t.punta = 12;
            if (g3 + 0.4 * (g2 - 0.5) > 0.72) t.r = TERRA, t.alb = -0.06, t.lucido = 0.1;
            const double g = std::atan2(P.y, P.x) * c.semi.x;
            if (c.tipo == Arredo::fusto && std::abs(N.z) < 0.3 && c.rotta < 0.3 && scritta("175", g + 0.12, 0.62 - P.z, 0.021)) t.r = BIANCO, t.alb = 0.02;
            if (c.bruciato > 0.1 && g2 < 0.4 + c.bruciato) t.r = NERO, t.alb = 0.05, t.lucido = 0;
            break;
        }
        case Stoffa::cassa: t.r = LEGNO, t.alb = 0.02 + 0.14 * (trama(P.x * 2, P.z * 34 + P.y * 30, 349) - 0.5); break;
        case Stoffa::centina: {   // tronchi
            if (std::abs(N.x) > 0.6) { const double r = std::hypot(std::remainder(P.y, 0.28), std::remainder(P.z - 0.14, 0.24)); t.r = COMPENSATO, t.alb = 0.05 + 0.08 * std::sin(r * 190); }
            else t.r = TERRA, t.alb = -0.02 + 0.30 * (trama(P.x * 1.4, P.y * 14 + P.z * 14, 351) - 0.5);
            break;
        }
        case Stoffa::sacco: t.r = CAMPO, t.alb = 0.03 + 0.14 * (g1 - 0.5) + 0.10 * (g2 - 0.5); if (P.z < 0.09) t.alb -= 0.12; break;
        case Stoffa::vetro_faro: t.r = ACQUA, t.alb = -0.20 + 0.15 * g1, t.lucido = 1.1, t.punta = 20; break;
        case Stoffa::ferro: t.r = METALLO, t.alb = -0.25, t.lucido = 0.3; if (g2 > 0.5) t.r = TERRA, t.alb = -0.10; break;
        case Stoffa::telo_tenda: {     // la conica è di cotone écru, i teli austro-ungarici sono grigioverdi e abbottonati
            const bool au = c.tipo == Arredo::tendina;
            t.r = au ? GRIGIOVERDE : CAMPO, t.alb = (au ? 0.04 : 0.22) + 0.11 * (g1 - 0.5) + 0.07 * (g2 - 0.5), t.passa = 0.26, t.lucido = 0.06, t.punta = 6;
            if (au) {
                if (c.seme % 4 == 0) t.r = CAMPO, t.alb = 0.0 + 0.10 * (g1 - 0.5);
                const double f = std::abs(std::remainder(P.x + c.semi.x, 1.93));                    // la fila di bottoni fra un telo e l'altro
                if (q.mpp < 0.10 && f < tratto) t.alb -= 0.15;
                if (q.mpp < 0.015 && std::hypot(f - 0.05, std::remainder(P.z, 0.16)) < 0.011) t.r = METALLO, t.alb = 0.05;
            } else {
                const double g = std::atan2(P.y, P.x) / (2 * PI) * 16, r = std::max(0.2, std::hypot(P.x, P.y));
                if (q.mpp < 0.10 && std::abs(g - std::round(g)) * 2 * PI * r / 16 < tratto) t.alb -= 0.13;                 // le cuciture degli spicchi
                if (P.z > 2 * c.semi.z - 0.45) t.r = CUOIO, t.alb = 0.10;                                                 // il cappuccio di cuoio in cima
            }
            t.alb -= 0.12 * liscio(0.50, 0.28, trama(P.x * 1.6 + se + P.y * 1.1, P.z * 0.3, 361));
            if (P.z < 0.40 && g2 + 0.25 * g3 > 0.46 + 0.9 * P.z) t.r = TERRA, t.alb = 0.02;
            if (c.rotta > 0.02) { if (trama(P.x * 0.9 + se, P.z * 0.9 + P.y * 0.6, 343) > 1.02 - 0.4 * c.rotta) { t.buco = true; return t; } t.alb -= 0.16 * c.rotta; }
            break;
        }
        case Stoffa::rete_mimetica: {  // rafia e stracci annodati su una rete da pesca: da vicino ci si vede attraverso
            const double a1 = std::abs(N.x) > 0.6 ? P.z : P.x, a2 = std::abs(N.y) > 0.6 ? P.z : P.y;      // sui fianchi la trama segue la discesa, non la pianta
            const double m1 = trama(a1 * 0.9 + se, a2 * 0.9, 363), m2 = trama(a1 * 5 + se, a2 * 5, 365);
            if (q.mpp < 0.35 && m2 < 0.40 - 0.25 * (m1 - 0.5)) { t.buco = true; return t; }
            t.r = m1 > 0.56 ? PRATO : m1 < 0.38 ? TERRA : GRIGIOVERDE, t.alb = (m1 > 0.56 ? -0.02 : 0.0) + 0.24 * (m2 - 0.5) + 0.12 * (g3 - 0.5), t.passa = 0.35;
            break;
        }
        case Stoffa::terra_smossa: {
            const double z1 = trama(P.x * 2.1 + se, P.y * 2.1 + P.z * 1.3, 373), z2 = q.mpp < 0.12 ? trama(P.x * 8 + se, P.y * 8 + P.z * 6, 375) : 0.5;
            t.r = z1 + 0.5 * (z2 - 0.5) > 0.58 ? CAMPO : TERRA, t.alb = (t.r.base == CAMPO.base ? -0.10 : 0.10) + 0.20 * (z2 - 0.5) + 0.16 * (g3 - 0.5);
            if (c.tipo == Arredo::locomotiva) t.r = NERO, t.alb = 0.05 + 0.30 * (g2 - 0.5), t.lucido = 0.4;                       // carbone
            else if (c.tipo == Arredo::ricovero && g1 + 0.3 * (g2 - 0.5) > 0.44) t.r = PRATO, t.alb = -0.02 + 0.22 * (g2 - 0.5);     // zolle rimesse sopra
            else if (c.tipo == Arredo::mucchio) t.r = g2 > 0.55 ? NERO : TERRA, t.alb = -0.06 + 0.2 * (g3 - 0.5);
            break;
        }
        case Stoffa::bruno_ferrovia: {
            const double tr = std::abs(N.x) > 0.5 ? P.y : P.x, i = std::floor(tr / 0.16), f = tr / 0.16 - i;
            t.r = LEGNO, t.alb = -0.20 + 0.07 * (grana(static_cast<int>(i), static_cast<int>(c.seme % 97), 367) - 0.5) + 0.10 * (g1 - 0.5), t.lucido = 0.12;
            if (c.seme % 7 == 3) t.r = GRIGIOVERDE, t.alb += 0.08;
            if (f < std::max(0.06, 0.6 * q.mpp / 0.16)) t.alb -= 0.14;
            if (std::abs(N.y) > 0.7 && scritta(std::to_string(10000 + c.seme % 89999).c_str(), (N.y > 0 ? 1 : -1) * -P.x - 1.6, 2.6 - P.z, 0.036)) t.r = BIANCO, t.alb = -0.06;
            if (P.z < 1.5 && g2 > 0.55) t.r = TERRA, t.alb = -0.06;
            break;
        }
        case Stoffa::tela_cerata: {    // cotone passato all'olio di lino: verde scuro o ocra, unto, con le pieghe
            t.r = c.seme % 3 == 0 ? CAMPO : GRIGIOVERDE, t.alb = -0.08 + 0.16 * (g1 - 0.5) + 0.13 * (g2 - 0.5), t.lucido = 0.22, t.punta = 8, t.passa = c.tipo == Arredo::carro ? 0.18 : 0.0;
            if (q.mpp < 0.10 && std::abs(std::remainder(P.x, 1.35)) < tratto) t.alb -= 0.12;
            t.alb -= 0.12 * liscio(0.50, 0.30, trama(P.x * 1.3 + se, P.z * 0.4 + P.y * 0.4, 369));
            break;
        }
        case Stoffa::assito: {
            const double tr = std::abs(N.z) > 0.6 ? P.y : P.z, i = std::floor(tr / 0.15), f = tr / 0.15 - i;
            t.r = c.tipo == Arredo::autocarro ? GRIGIOVERDE : c.seme % 4 == 1 ? GRIGIOAZZURRO : c.seme % 4 == 2 ? GRIGIOVERDE : LEGNO, t.alb = -0.06 + 0.18 * (trama(P.x * 1.8 + i * 3.7, tr * 34, 371) - 0.5) + 0.08 * (g1 - 0.5);
            if (f < std::max(0.05, 0.6 * q.mpp / 0.15)) t.alb -= 0.20;
            if (g2 > 0.66) t.r = TERRA, t.alb = -0.02;
            break;
        }
        case Stoffa::furgone: t = tinta_furgone(P, N, q.mpp, 0.0, -2.45, 1.02, 2.48, c.seme); break;
        case Stoffa::telo_corsia: {   // lino impermeabile, chiaro; dentro, cotone verde chiaro. La tinta di fuori la fonte non la dice: écru [S]. La piccola del 1914 è grigia, col tetto bianco in mezzo [F]
            const double X = c.semi.x, Y = c.semi.y, gr = c.semi.z, xt = std::abs(P.x);
            const bool piccola = X < 3, testata = std::abs(N.x) > 0.7, falda = !testata && P.z > gr - 0.02, au = c.croce == 2;
            t.r = piccola ? GRIGIOAZZURRO : au ? GRIGIOVERDE : CAMPO, t.alb = (piccola ? 0.02 : au ? 0.10 : 0.26) + 0.09 * (g1 - 0.5) + 0.06 * (g2 - 0.5), t.passa = 0.28, t.lucido = 0.06, t.punta = 6;
            if (piccola && falda && xt < X * 0.62 && std::abs(P.y) < Y * 0.62) t.r = BIANCO, t.alb = -0.06 + 0.06 * (g1 - 0.5);
            if (q.mpp < 0.12 && std::abs(std::remainder(P.x, piccola ? 1.05 : 1.375)) < tratto && !testata) t.alb -= 0.12;
            t.alb -= 0.11 * liscio(0.50, 0.28, trama(P.x * 1.6 + se + P.y * 0.8, P.z * 0.3, 437));
            if (falda) segna_croce(t, croce_rossa(P.x, P.y * std::hypot(1.0, gr / Y), piccola ? 0.95 : au ? 1.45 : 1.65, false), g2);
            else if (testata) {
                const double la = piccola ? 0.55 : 1.0, al = piccola ? 1.75 : 2.0;
                if (std::abs(P.y) < la && P.z < al) t.r = NERO, t.alb = -0.02 + 0.05 * g1, t.passa = 0;                    // la porta: dentro è buio, e s'intravede il verde della fodera
                else if (!piccola && std::abs(std::abs(P.y) - Y * 0.62) < 0.36 && std::abs(P.z - 1.45) < 0.30) t.r = GRIGIOAZZURRO, t.alb = -0.24, t.lucido = 0.5;
                else segna_croce(t, croce_rossa(P.y, P.z - (piccola ? 2.25 : 2.85), piccola ? 0.28 : 0.45, true), g2);
            } else if (!piccola && P.z > 0.95 && P.z < 1.62) {                                                                  // le finestre, quattro per lato, e la tendina arrotolata sopra
                const double w = std::abs(std::remainder(P.x - X / 4, X / 2));
                if (w < 0.34) t.r = GRIGIOAZZURRO, t.alb = w > 0.34 - tratto * 1.3 || std::abs(P.z - 1.28) < tratto || w < tratto ? -0.02 : -0.22, t.lucido = 0.5;
                else if (w < 0.40) t.alb -= 0.13;
                if (w < 0.40 && P.z > 1.53) t.r = CAMPO, t.alb = 0.10, t.lucido = 0;
            }
            if (P.z < 0.40 && !falda && g2 + 0.25 * g3 > 0.48 + 0.9 * P.z) t.r = TERRA, t.alb = 0.02;
            if (c.rotta > 0.02) { if (trama(P.x * 0.9 + se, P.z * 0.9 + P.y * 0.6, 343) > 1.02 - 0.4 * c.rotta) { t.buco = true; return t; } t.alb -= 0.16 * c.rotta; }
            break;
        }
        case Stoffa::muro_villa: case Stoffa::muro_barchessa: {
            const bool villa = q.s == Stoffa::muro_villa, davanti_ = q.contorno == 21 || ((q.contorno == 26 || q.contorno == 27) && std::abs(N.x) > 0.5), fianco = std::abs(N.y) > 0.5, rilievo = q.contorno == 26 || q.contorno == 27;
            const double X = c.semi.x, Y = c.semi.y, gr = 2 * c.semi.z * (villa ? 0.76 : 0.70), a = fianco ? P.x : P.y, mezzo = fianco ? X : Y;
            static const Rampa COLORI[4]{OCRA, CAMPO, TELA, CAMPO};
            t.r = COLORI[c.seme % 4], t.alb = (t.r.base == OCRA.base ? 0.02 : 0.16) + 0.10 * (g1 - 0.5) + 0.05 * (g2 - 0.5), t.lucido = 0.04;
            const double n = trama(a * 0.35 + se, P.z * 0.26 + (fianco ? 9 : 3), 439);
            t.alb += 0.12 * (n - 0.5) - 0.12 * liscio(1.4, 0.2, P.z) - 0.14 * liscio(gr - 0.6, gr - 0.1, P.z);          // l'umido che sale, l'ombra della gronda
            if (n + 0.25 * (g2 - 0.5) < 0.27) t.r = TERRA, t.alb = 0.06 + (q.mpp < 0.03 && std::remainder(P.z, 0.075) > 0.022 ? 0.06 : -0.04);       // dove l'intonaco è caduto, i mattoni
            auto pietra = [&] { t.r = CAMPO, t.alb = 0.30 + 0.07 * (g2 - 0.5); };
            if (villa && q.contorno != 27) {
                if (std::abs(P.z - 3.62) < 0.10) pietra();                                                               // la fascia fra i piani
                if (mezzo - std::abs(a) < 0.32 && !rilievo) pietra(), t.alb -= std::fmod(P.z, 0.72) < 0.36 ? 0.0 : 0.07;   // i cantonali
                const double passo = fianco ? 2.75 : rilievo ? 1.75 : 2.35;
                const double c0 = std::round(a / passo) * passo, u = std::abs(a - c0);
                const bool c_e = std::abs(c0) < mezzo - 0.9 && (rilievo ? std::abs(c0) < 2.0 : !davanti_ || std::abs(a) > 2.75);
                const bool porta = rilievo && std::abs(a) < 0.75 && P.z < 3.35;
                auto vano = [&](double sotto, double sopra, double mezza, bool scuri) {
                    if (!c_e || P.z < sotto - 0.16 || P.z > sopra + 0.16 || u > mezza + (scuri ? 0.66 : 0.16)) return;
                    if (u < mezza && P.z > sotto && P.z < sopra) {
                        t.r = GRIGIOAZZURRO, t.alb = -0.30 + 0.06 * g1, t.lucido = 0.6;
                        if (q.mpp < 0.08 && (u < std::max(0.03, tratto) || std::abs(std::remainder(P.z - sotto, (sopra - sotto) / 3)) < std::max(0.02, tratto * 0.8))) t.r = BIANCO, t.alb = -0.20;
                    } else if (u < mezza + 0.14 && P.z > sotto - 0.14 && P.z < sopra + 0.14) pietra();
                    else if (scuri && P.z > sotto && P.z < sopra) t.r = GRIGIOVERDE, t.alb = -0.16 + (q.mpp < 0.03 && std::fmod(P.z, 0.075) < 0.03 ? -0.10 : 0.03);             // gli scuri aperti, a stecche
                };
                if (porta) {
                    t.r = std::abs(a) > 0.60 || P.z > 3.2 ? CAMPO : LEGNO, t.alb = t.r.base == CAMPO.base ? 0.30 : std::abs(a) < tratto * 1.3 ? -0.30 : -0.16 + 0.08 * (g2 - 0.5);
                } else vano(1.15, 2.95, 0.50, !rilievo || std::abs(c0) > 1), vano(rilievo && std::abs(c0) < 1 ? 4.0 : 4.25, 5.75, 0.48, true);
                if (P.z > 6.15 && c_e && std::hypot(u / 0.34, (P.z - 6.42) / 0.20) < 1) t.r = NERO, t.alb = 0.04;       // gli occhi del sottotetto
                if (rilievo && davanti_ && P.z > 5.9 && P.z < 6.85) segna_croce(t, croce_rossa(P.y, P.z - 6.36, 0.40, false), g2);        // un cartello, sopra il balcone [S]
            } else if (!villa && davanti_ && !rilievo) {                                                                       // cinque archi, dentro è ombra
                const double w = 2 * Y / 5, u = std::abs(std::remainder(P.y - 0.0, w)), arco = w * 0.5 - 0.42, imposta = gr * 0.42;
                const double z = P.z < imposta ? u / arco : std::hypot(u / arco, (P.z - imposta) / (arco * 0.92));
                if (z < 1) t.r = TERRA, t.alb = -0.32 + 0.16 * liscio(0.6, 0.0, P.z) + 0.05 * (g1 - 0.5);
                else if (z < 1.12) pietra();
            } else if (!villa && !rilievo && std::abs(std::remainder(a, 2.6)) < 0.42 && std::abs(P.z - 2.2) < 0.40) t.r = NERO, t.alb = 0.02;
            if (c.rotta > 0.02 && trama(a * 0.5 + se, P.z * 0.5, 441) < 0.75 * c.rotta) t.r = g2 > 0.55 ? TERRA : NERO, t.alb = 0.04 + 0.1 * (g3 - 0.5);
            break;
        }
        case Stoffa::tegole: {        // coppi: file lungo la pendenza, ognuna mezza in ombra
            const bool per_y = std::abs(N.x) > std::abs(N.y);
            const double lungo = per_y ? P.y : P.x, f = lungo / 0.21 - std::floor(lungo / 0.21), s_ = P.z / 0.17;
            t.r = CUOIO, t.alb = 0.02 + 0.12 * (g1 - 0.5) + 0.08 * (grana(static_cast<int>(std::floor(lungo / 0.21)), static_cast<int>(std::floor(s_)), 443) - 0.5);
            if (grana(static_cast<int>(std::floor(lungo / 0.21)), static_cast<int>(std::floor(s_)), 449) > 0.88 && q.mpp < 0.10) t.alb -= 0.13;
            if (g1 < 0.34) t.r = TERRA, t.alb = 0.04;                                                     // muschio, coppi vecchi
            if (q.mpp < 0.10) t.alb += 0.13 * std::sin(2 * PI * f) * liscio(0.10, 0.04, q.mpp);
            if (q.mpp < 0.05 && s_ - std::floor(s_) < 0.16) t.alb -= 0.10;
            if (c.rotta > 0.05 && trama(P.x * 0.5 + se, P.y * 0.5, 445) < 0.9 * c.rotta) { if (trama(P.x * 2, P.y * 2, 447) > 0.5) t.r = LEGNO, t.alb = -0.25; else t.r = NERO, t.alb = 0.02; }
            break;
        }
        case Stoffa::pietra_bianca: {
            t.r = CAMPO, t.alb = 0.30 + 0.08 * (g1 - 0.5) + 0.06 * (g2 - 0.5), t.lucido = 0.05;
            if (q.contorno == 51 && std::hypot(P.y, (P.z - 2 * c.semi.z * 0.76 - 0.55) * 1.0) < 0.30) t.r = NERO, t.alb = 0.05;        // l'occhio del timpano
            if (g1 < 0.30) t.alb -= 0.10;
            break;
        }
        case Stoffa::sangue: t.r = ROSSO, t.alb = -0.44 + 0.08 * (trama(P.x * 60, P.z * 60 + P.y * 31, 247) - 0.5), t.lucido = 0.35; break;
        case Stoffa::mantello: {       // baio, morello, sauro, grigio pomellato: ogni pariglia i suoi, e i due non sempre uguali
            const bool mulo = q.contorno >= 250;
            const auto chi = static_cast<std::uint32_t>(std::max(0, (q.contorno - (mulo ? 260 : 60)) / 10));      // quale bestia del gruppo
            const int quale = mulo ? 3 + static_cast<int>((c.seme / 7 + chi * 5) % 4) : static_cast<int>((c.seme / 7 + chi * (c.seme / 3 + 2)) % 7);
            const double lato = P.y > 0 ? 3.1 : 0, pelo = trama(P.x * 11 + lato, P.z * 34 + P.y * 9, 641), macchia = trama(P.x * 3.1 + lato + se, P.z * 3.4, 643);
            t.r = quale == 0 ? BIANCO : quale < 3 ? NERO : quale < 5 ? CUOIO : LEGNO, t.alb = (quale == 0 ? -0.16 : quale < 3 ? 0.01 : quale < 5 ? -0.16 : -0.14) + 0.13 * (macchia - 0.5) + 0.10 * (pelo - 0.5), t.lucido = 0.24, t.punta = 9;
            if (quale == 0 && P.z > 0.75) { const double p0 = trama(P.x * 10 + lato, P.z * 10 + P.y * 4, 645); if (p0 < 0.46) t.r = GRIGIOAZZURRO, t.alb = 0.06 + 0.10 * (pelo - 0.5); }                    // i pomelli
            const double ventre = liscio(1.02, 0.86, P.z);
            if (P.z > 0.70 && N.z < -0.2) t.alb -= 0.08 * ventre;
            if (P.z < 0.50 + 0.08 * (macchia - 0.5)) { t.r = quale ? NERO : GRIGIOAZZURRO, t.alb = (quale ? 0.06 : -0.02) + 0.08 * (pelo - 0.5); if (quale && (c.seme >> (q.contorno % 5)) % 3 == 0 && P.z < 0.30) t.r = BIANCO, t.alb = -0.14 + 0.06 * pelo; }      // arti scuri, qualche balzana
            if (mulo && (q.contorno - 260) % 10 == 2 && P.z > 0.2 && trama(P.x * 6, P.z * 6, 647) > 0.62) t.r = CAMPO, t.alb = 0.02;      // il muso chiaro
            if (P.z < 0.34 && g2 > 0.58) t.r = TERRA, t.alb = -0.02;                                 // fango
            break;
        }
        case Stoffa::criniera: t.r = NERO, t.alb = -0.03 + 0.10 * (g2 - 0.5); break;
        case Stoffa::finimento: t.r = CUOIO, t.alb = -0.26 + 0.08 * (g2 - 0.5), t.lucido = 0.35, t.punta = 12; break;
        case Stoffa::smalto:
            t.r = NERO, t.alb = 0.07 + 0.06 * (g2 - 0.5), t.lucido = 0.85, t.punta = 18;
            if (P.z < 0.62 && g1 + 0.35 * (g2 - 0.5) > 0.42 + 0.5 * P.z) t.r = TERRA, t.alb = 0.0, t.lucido = 0.1;      // la polvere bianca delle strade venete
            break;
        case Stoffa::serbatoio: t.r = GRIGIOVERDE, t.alb = 0.04 + 0.05 * (g2 - 0.5), t.lucido = 0.75, t.punta = 16; break;
        case Stoffa::pneumatico: t.r = GRIGIOAZZURRO, t.alb = -0.16 + 0.08 * (g2 - 0.5), t.lucido = 0.1; if (g1 > 0.45) t.r = TERRA, t.alb = 0.02; break;
        case Stoffa::piume: t.r = g2 > 0.55 ? VERDE : NERO, t.alb = (g2 > 0.55 ? -0.36 : 0.02) + 0.06 * (g1 - 0.5), t.lucido = 0.5, t.punta = 6; break;
        case Stoffa::elmetto: t.r = (c.seme >> 20 & 1) ? LEGNO : GRIGIOVERDE, t.alb = ((c.seme >> 20 & 1) ? -0.10 : 0.10) + 0.07 * (g1 - 0.5) + 0.10 * (g2 - 0.5), t.lucido = 0.10; break;
        case Stoffa::panno:
            if (c.tipo == Arredo::plotone) { t.r = (c.seme >> 20 & 1) && q.contorno / 10 % 3 == 1 ? GRIGIOAZZURRO : GRIGIOVERDE, t.alb = -0.05 + 0.12 * (g1 - 0.5) + 0.08 * (g2 - 0.5); break; }
            t.r = (c.seme >> 20 & 1) ? CAMPO : GRIGIOVERDE, t.alb = ((c.seme >> 20 & 1) ? -0.04 : -0.04) + 0.12 * (g1 - 0.5) + 0.08 * (g2 - 0.5); break;
        case Stoffa::volto: t.r = PELLE, t.alb = 0.20 + 0.06 * (g2 - 0.5); break;
        case Stoffa::bandiera: {
            const bool penna = c.tipo == Arredo::pennone, rossa = q.contorno == 28;
            const double lungo = (penna ? 1.7 : 0.75), alto = penna ? 1.25 : 0.55, x0 = penna ? 0 : c.semi.x, u = (x0 - P.x) / (lungo * 0.86), z0 = penna ? 2 * c.semi.z - 0.95 : 2 * c.semi.z + 1.05;
            const double v = (z0 - P.z - 0.32 * lungo * u * u) / alto;
            t.passa = 0.45, t.alb = 0.06 * (g2 - 0.5);
            if (rossa) segna_croce(t, std::max(1, croce_rossa((u - 0.5) * lungo, (v - 0.5) * alto, alto * 0.48, false)), g2);
            else if (c.croce == 1) {        // il tricolore, con lo scudo di Savoia
                t.r = u < 1 / 3.0 ? VERDE : u < 2 / 3.0 ? BIANCO : ROSSO, t.alb = u > 1 / 3.0 && u < 2 / 3.0 ? -0.06 : 0.0;
                const double a = std::abs(u - 0.5) * lungo / alto, b = v - 0.5;
                if (a < 0.17 - std::max(0.0, b) * 0.35 && std::abs(b) < 0.24) t.r = a < 0.045 || std::abs(b + 0.03) < 0.045 ? BIANCO : ROSSO, t.alb = t.r.base == BIANCO.base ? -0.02 : -0.02;
            } else t.r = v < 0.5 ? NERO : OCRA, t.alb = v < 0.5 ? 0.12 : 0.08;                                 // nero e giallo, i colori della casa d'Asburgo [S]
            break;
        }
        case Stoffa::acciaio: t.r = GRIGIOAZZURRO, t.alb = -0.10 + 0.08 * (g2 - 0.5), t.lucido = 0.7, t.punta = 14; break;
        case Stoffa::nucleo_radiatore: {   // nido d'ape, e la polvere della strada in basso
            const double p0 = std::max(0.024, 1.2 * q.mpp), b = P.z / p0 * 1.1547, a = P.y / p0 + 0.5 * (static_cast<int>(std::floor(b)) & 1);
            t.r = METALLO, t.alb = std::hypot(a - std::floor(a) - 0.5, (b - std::floor(b) - 0.5) * 0.9) < 0.34 ? -0.44 : -0.22, t.lucido = 0.3;
            if (P.z < 0.95 && g2 > 0.6) t.r = TERRA, t.alb = -0.10;
            break;
        }
        case Stoffa::ghisa: t.r = NERO, t.alb = 0.10 + 0.12 * (g2 - 0.5), t.lucido = 0.55, t.punta = 12; if (g1 > 0.62) t.r = METALLO, t.alb = -0.30; break;
        case Stoffa::ottone: t.r = OCRA, t.alb = 0.0, t.lucido = 1.0; break;
        case Stoffa::coperta: t.r = NERO, t.alb = 0.02 + 0.10 * (g2 - 0.5); break;
        default: t.r = LEGNO;
    }
    if (c.croce && c.tipo == Arredo::baracca && q.s == Stoffa::carta_catramata) segna_croce(t, croce_rossa(P.y, P.x * 1.2, 1.35, false), g2);      // sul tetto [S]
    if (c.croce && c.tipo == Arredo::carro && q.s == Stoffa::tela_cerata) {      // il carro dei feriti: telone chiaro, la croce sui fianchi e in cima [S]
        t.r = CAMPO, t.alb += 0.26;
        segna_croce(t, std::abs(N.z) > 0.72 ? croce_rossa(P.x, P.y * 1.15, 0.42, false) : croce_rossa(P.x, P.z - 1.55, 0.30, false), g2);
    }
    if (c.bruciato > 0.02 && q.s != Stoffa::latta) {
        const double n = trama(P.x * 0.8 + se, P.z * 0.9 + P.y * 0.6, 353);
        if ((q.s == Stoffa::telo_hangar || q.s == Stoffa::telo_tenda || q.s == Stoffa::rete_mimetica || q.s == Stoffa::tela_cerata) && n > 1.15 - c.bruciato) { t.buco = true; return t; }
        if (n > 0.95 - c.bruciato) t.r = NERO, t.alb = 0.05, t.lucido = 0;
        if (c.fuoco > 0.1 && n > 1.08 - c.bruciato) t.brace = 0.7;
    }
    return t;
}

// ---------------------------------------------------------------- palloni, passerelle, piazzole

Tinta tinta_pallone(const Punto& q, const Pallone& b, double tempo) {
    const V3 P = q.P, N = q.N;
    const bool dr = b.tipo == Pallone::Tipo::drachen;
    const auto se = static_cast<double>(b.seme % 997);
    const double g1 = trama(P.x * 0.35 + se, P.z * 0.5 + P.y * 0.3, 601), g2 = trama(P.x * 1.9 + P.y, P.z * 1.7 + se, 603), tratto = std::max(0.030, 0.6 * q.mpp);
    Tinta t;
    switch (q.s) {
        case Stoffa::seta: case Stoffa::seta_pinna: {   // cotone gommato: giallo di cromo stinto il Drachen, grigio d'alluminio l'italiano [S]
            t.r = dr ? OCRA : TELA, t.alb = dr ? 0.17 + 0.09 * (g1 - 0.5) : -0.06 + 0.10 * (g1 - 0.5), t.passa = 0.22, t.lucido = 0.22, t.punta = 7;
            if (q.s == Stoffa::seta_pinna) t.alb -= 0.06;
            else {
                const double lungo = std::remainder(P.x, 1.25), g = std::atan2(P.z, P.y), giro = std::remainder(g, 2 * PI / 14) * b.semi().y;
                if (q.mpp < 0.30 && (std::abs(lungo) < tratto || std::abs(giro) < tratto)) t.alb -= 0.09;       // i ferzi cuciti e incollati
                const double cola = trama(P.x * 1.3 + se, g * 2.0, 605);
                t.alb -= 0.10 * liscio(0.45, 0.25, cola) * liscio(0.6, -0.5, P.z / b.semi().z);
                if (P.z / b.semi().z > 0.55 && g2 > 0.62) t.alb -= 0.05;
                // i segni: la croce nera sui fianchi, il tricolore a disco [S]
                const double x = P.x - 0.12 * b.semi().x, z = P.z - 0.35;
                if (std::abs(N.y) > 0.55) {
                    if (dr) {
                        const double ax = std::abs(x), az = std::abs(z), br = 0.24 + 0.30 * std::pow(std::max(ax, az) / 1.7, 2);
                        if (std::max(ax, az) < 1.7 && std::min(ax, az) < br) t.r = NERO, t.alb = 0.04;
                        else if (std::max(ax, az) < 1.86 && std::min(ax, az) < br + 0.16) t.r = BIANCO, t.alb = 0.0;
                    } else if (const double r = std::hypot(x, z); r < 1.7) t.r = r < 0.57 ? VERDE : r < 1.13 ? BIANCO : ROSSO, t.alb = 0.02;
                }
            }
            if (b.gas < 0.97) t.alb += 0.20 * (1 - b.gas) * std::sin(P.x * 2.3 + 5 * g1);                                   // le pieghe della pancia vuota
            if (b.fuoco > 0) {   // comincia dove ha preso e corre verso il muso
                const double n = trama(P.x * 0.5 + se, P.z * 0.6 + P.y * 0.4, 607), fronte = b.bruciato * 1.9 - 0.45 * (P.x / b.semi().x + 1);
                if (n < fronte - 0.15) { t.buco = true; return t; }
                if (n < fronte + 0.10) t.r = NERO, t.alb = 0.05, t.lucido = 0, t.brace = 0.65 + 0.3 * std::sin(tempo * 9 + P.x * 3);
                else t.brace = 0.25 * b.fuoco * liscio(0.5, 0.1, n - fronte);
            }
            break;
        }
        case Stoffa::vela: t.r = BIANCO, t.alb = -0.02 - 0.10 * std::abs(std::sin(std::atan2(P.y, P.x) * 12)), t.passa = 0.55; break;
        case Stoffa::vimini: {
            const double f = std::remainder(P.z, 0.045), a = std::sin((P.x + P.y) * 75 + (std::fmod(std::abs(P.z), 0.09) < 0.045 ? PI : 0.0));
            t.r = OCRA, t.alb = -0.02 + (q.mpp < 0.02 ? 0.12 * a - (std::abs(f) < 0.006 ? 0.18 : 0.0) : 0.0) + 0.08 * (g2 - 0.5);
            break;
        }
        case Stoffa::cuoio: t.r = CUOIO, t.alb = 0.0, t.lucido = 0.3; break;
        case Stoffa::legno_verniciato: case Stoffa::vernice: t.r = b.nostro ? GRIGIOVERDE : GRIGIOAZZURRO, t.alb = -0.06 + 0.12 * (g2 - 0.5), t.lucido = 0.3; if (g2 < 0.30) t.r = TERRA, t.alb = 0; break;
        default: t.r = METALLO, t.alb = -0.22, t.lucido = 0.4;
    }
    return t;
}
Tinta tinta_scafo(const Punto& q, const Sommergibile& b) {      // il grigio della Marina, scuro e opaco; sopra il galleggiamento resta bagnato, e la ruggine cola dagli ombrinali [S]
    const V3 P = q.P;
    const double g1 = trama(P.x * 0.45 + 3, P.y * 0.8 + P.z, 621), g2 = trama(P.x * 5 + P.y * 3, P.z * 5 - P.y * 2, 623);
    Tinta t;
    t.r = METALLO, t.alb = -0.20, t.lucido = 0.35;
    switch (q.s) {
        case Stoffa::scafo: {
            const double bagna = liscio(0.55, 0.25, P.z);
            t.r = b.nostro ? GRIGIOVERDE : GRIGIOAZZURRO, t.alb = -0.27 + 0.14 * (g1 - 0.5) + 0.07 * (g2 - 0.5) - 0.10 * bagna, t.lucido = 0.25 + 0.5 * bagna;
            if (P.z < 0.10) t.r = CUOIO, t.alb = -0.16 + 0.10 * (g2 - 0.5);                                                     // sotto, il minio
            else if (q.mpp < 0.06 && trama(P.x * 7, P.z * 0.4, 625) > 0.74 && P.z < 1.0) t.r = CUOIO, t.alb = -0.06;           // ruggine
            if (q.mpp < 0.03 && std::abs(std::remainder(P.x, 1.9)) < 0.012) t.alb -= 0.10;                                    // le testate delle lamiere
            break;
        }
        case Stoffa::coperta_ferro: t.r = b.nostro ? GRIGIOVERDE : GRIGIOAZZURRO, t.alb = -0.10 + 0.16 * (g2 - 0.5) + 0.08 * (g1 - 0.5), t.lucido = 0.3; if (q.mpp < 0.05 && std::abs(std::remainder(P.y, 0.22)) < 0.03) t.alb -= 0.16; break;
        case Stoffa::bandiera: {
            const double u = std::clamp((-22.35 - P.x) / 1.5, 0.0, 1.0);
            t.passa = 0.45, t.alb = 0.06 * (g2 - 0.5);
            if (b.nostro) t.r = u < 1 / 3.0 ? VERDE : u < 2 / 3.0 ? BIANCO : ROSSO;
            else t.r = std::abs(P.z - 3.05) < 0.17 ? BIANCO : ROSSO;
            break;
        }
        case Stoffa::ottone: t.r = OCRA, t.alb = -0.06, t.lucido = 0.8; break;
        case Stoffa::buio: t.r = NERO, t.alb = -0.02, t.lucido = 0; break;
        default: t.alb = -0.20 + 0.10 * (g2 - 0.5);
    }
    return t;
}
Tinta tinta_opera(const Punto& q, bool nostro) {   // legno, barche, sacchi, armi
    const V3 P = q.P;
    const double g1 = trama(P.x * 0.9 + 3, P.y * 0.8 + P.z, 611), g2 = trama(P.x * 4 + P.y * 3, P.z * 5 - P.y * 2, 613);
    Tinta t;
    switch (q.s) {
        case Stoffa::legno_grezzo: t.r = g1 > 0.60 ? TERRA : LEGNO, t.alb = 0.02 + 0.16 * (trama(P.x * 24, P.y * 1.8, 615) - 0.5) + 0.10 * (g2 - 0.5) + (t.r.base == TERRA.base ? 0.08 : 0.0); break;
        case Stoffa::barca: t.r = nostro ? GRIGIOVERDE : GRIGIOAZZURRO, t.alb = -0.03 + 0.12 * (g1 - 0.5) - (P.z < 0.12 ? 0.14 : 0.0), t.lucido = P.z < 0.12 ? 0.7 : 0.2; if (q.mpp < 0.04 && std::abs(std::remainder(P.z, 0.16)) < 0.012) t.alb -= 0.12; break;
        case Stoffa::sacco: t.r = CAMPO, t.alb = 0.02 + 0.14 * (g1 - 0.5) + 0.10 * (g2 - 0.5) + (q.mpp < 0.01 ? 0.05 * std::sin(P.x * 160) * std::sin((P.y + P.z) * 160) : 0.0); if (P.z < 0.08) t.r = TERRA, t.alb -= 0.05; break;
        case Stoffa::vernice: t.r = nostro ? GRIGIOVERDE : GRIGIOAZZURRO, t.alb = -0.06, t.lucido = 0.5; if (g2 < 0.32) t.r = METALLO, t.alb = -0.05; break;
        case Stoffa::cassa: t.r = LEGNO, t.alb = -0.04 + 0.14 * (g2 - 0.5); break;
        case Stoffa::ottone: t.r = OCRA, t.alb = 0.04, t.lucido = 0.9, t.punta = 14; break;
        default: t.r = METALLO, t.alb = -0.28, t.lucido = 0.55;
    }
    return t;
}

Tinta tinta_attrezzo(Stoffa s) {
    Tinta t;
    if (s == Stoffa::granata) t.r = GRIGIOAZZURRO, t.alb = -0.08, t.lucido = 0.5;
    else if (s == Stoffa::legno_grezzo) t.r = LEGNO, t.alb = 0.10;
    else if (s == Stoffa::cassa) t.r = TERRA, t.alb = 0.12;                    // il cartone di un razzo
    else if (s == Stoffa::acciaio) t.r = METALLO, t.alb = 0.0, t.lucido = 0.8;
    else t.r = OCRA, t.alb = s == Stoffa::spoletta ? 0.08 : 0.03, t.lucido = 0.95, t.punta = 16;
    return t;
}
Tinta colora(const Figura& f, const Triangolo& t, V3 P, V3 Nm, double mpp, double tempo = 0) {
    const auto s = static_cast<Stoffa>(t.stoffa);
    if (t.chi < 0) return tinta_attrezzo(s);
    const Soggetto& g = f.chi[S(t.chi)];
    const Punto q{P, f.can[S(t.v[0])].n, Nm, mpp, s, t.contorno};
    if (g.pallone) return tinta_pallone(q, *g.pallone, tempo);
    if (g.sub) return tinta_scafo(q, *g.sub);
    if (g.ponte || g.nido) return tinta_opera(q, g.ponte ? g.ponte->nostro : g.nido->nostro);
    return g.cosa ? tinta_cosa(q, *g.cosa) : g.uomo ? tinta_uomo(q, *g.uomo) : tinta_mezzo(q, *g.mezzo, t.parte);
}
// i triangoli che possono avere un buco: teli strappati, legno bruciato, lamiere forate, il casco attorno al viso
bool puo_forare(const Figura& f, const Triangolo& t) {
    const auto s = static_cast<Stoffa>(t.stoffa);
    if (t.chi < 0) return false;
    const Soggetto& g = f.chi[S(t.chi)];
    if (g.pallone) return g.pallone->fuoco > 0 && (s == Stoffa::seta || s == Stoffa::seta_pinna);
    if (g.ponte || g.nido || g.sub) return false;
    if (g.cosa) return s == Stoffa::rete_mimetica || ((s == Stoffa::telo_hangar || s == Stoffa::telo_tenda || s == Stoffa::telo_corsia || s == Stoffa::tela_cerata) && (g.cosa->rotta > 0.02 || g.cosa->bruciato > 0.02));
    if (g.uomo) return s == Stoffa::casco_volo;
    const Componente& p = g.mezzo->pezzi[S(t.parte)];
    if (p.tipo == Organo::telone) return p.pelle < 0.985 || !p.fori.empty() || p.bruciato > 0.004;
    return p.bruciato > 0.004 || s == Stoffa::catena || ((p.tipo == Organo::cofano || p.tipo == Organo::parafango) && !p.fori.empty());
}
}  // namespace

void Pittore::figura(const Figura& f, double quota, double tempo) {
    if (f.t.empty()) return;
    if (f.pelo > -1e8) {                   // chi sta nell'acqua: via quello che è tutto sotto, e quello che è a cavallo si ferma al pelo
        const double z = f.pelo - f.origine.z;
        Figura g(f.origine);
        g.raggio = f.raggio, g.can = f.can, g.pos = f.pos, g.chi = f.chi, g.t.reserve(f.t.size());
        for (const auto& t : f.t) if (std::max({f.pos[S(t.v[0])].p.z, f.pos[S(t.v[1])].p.z, f.pos[S(t.v[2])].p.z}) > z) g.t.push_back(t);
        for (auto& a : g.pos) a.p.z = std::max(a.p.z, z);
        return figura(g, quota, tempo);
    }
    static thread_local std::vector<bool> usati;
    usati.assign(f.pos.size(), false);
    for (const auto& t : f.t)
        for (int i : t.v) usati[S(i)] = true;
    const double z = std::max(0.5, norma(f.origine - o_.pos) - f.raggio), px = f.raggio / z * o_.f;
    Lavoro l;
    l.k = {Quat{}, f.origine, {}}, l.raggio = f.raggio, l.can = &f.can, l.pos = &f.pos, l.t = &f.t, l.usati = &usati, l.fine = true, l.tempo = tempo;
    l.ombre = px > 9, l.lato = std::clamp(static_cast<int>(px * 2.2) / 32 * 32, 64, 512), l.sbieco = 2.6 * f.raggio / l.lato + 0.006;
    l.terra = l.ombre && sole_.z > 0.1 && diretta > 0.3, l.quota = quota;
    stendi(l, [](const Triangolo&) { return true; }, [](const Triangolo&) { return true; }, [&](const Triangolo& t, V3 P, V3& N, V3, V3, double mpp, int, int, Tinta& c) {
        c = colora(f, t, P, N, mpp, tempo);
        return !c.buco;
    }, [&](const Triangolo& t) { return puo_forare(f, t); });
}

void Pittore::aviatore(const Velivolo& v, V3 guarda, bool testa, int vuoto) {
    const double z = norma(v.pos - o_.pos);
    if (z / o_.f > 0.12) return;
    const bool bagna = v.scheda().idro() && v.pos.z - v.mare.pelo < 6;      // seduto in uno scafo, ha le gambe più basse del pelo dell'acqua: lì sotto lo scafo non si disegna, e neanche loro
    auto uno = [&](const Uomo& u, bool con_testa) {
        Figura f({});                  // negli assi dell'aereo: la carta delle ombre è già quella giusta
        metti_uomo(f, u, con_testa ? dettaglio(1.0 * o_.f / z) : 0, con_testa);
        std::vector<bool> usati(f.pos.size(), true);
        Lavoro l;
        l.k = {v.q, v.pos, v.baricentro()}, l.raggio = v.raggio(), l.can = &f.can, l.pos = &f.pos, l.t = &f.t, l.usati = &usati, l.fine = true, l.rifai = false, l.ombre = v.pezzi_attivi() > 3, l.sbieco = 0.09;
        stendi(l, [](const Triangolo&) { return true; }, [](const Triangolo&) { return true; }, [&](const Triangolo& t, V3 P, V3& N, V3 qui, V3, double mpp, int, int, Tinta& c) {      // P è nel disegno dell'arto, qui è negli assi dell'aereo
            if (bagna) if (const V3 w = v.in_mondo(qui); w.z < v.mare.pelo + v.onda(w.x, w.y)) return false;
            c = colora(f, t, P, N, mpp);
            return !c.buco;
        }, [&](const Triangolo& t) { return bagna || puo_forare(f, t); });
    };
    if (v.pilota.presente && v.id.torace >= 0 && v.parti[S(v.id.torace)].attiva) uno(kots::aviatore(v, guarda, v.tempo), testa);
    auto c_e = [&](int posto) { return posto != vuoto && v.uomo(posto).presente && v.id.toraci[S(posto)] >= 0 && v.parti[S(v.id.toraci[S(posto)])].attiva; };
    if (vuoto != 1 && v.osservatore.presente && v.id.torace2 >= 0 && v.parti[S(v.id.torace2)].attiva) uno(kots::osservatore(v, v.tempo), true);
    if (v.scheda().grande()) {
        if (c_e(2)) uno(kots::osservatore(v, v.tempo, 2), true);
        const double g = 0.7 * std::sin(v.tempo * 0.23) + 0.35 * std::sin(v.tempo * 0.61);       // il secondo si guarda attorno, e ogni tanto controlla i motori
        if (c_e(3)) uno(kots::aviatore(v, v.q.ruota({std::cos(g), std::sin(g), -0.15}), v.tempo, 3), true);
    }
}

void prepara_terra(Pittore& p, const Scena& z) {
    p.chiazze.clear();
    const V3 o = p.occhio().pos;
    for (const auto& s : z.strade) p.chiazze.push_back({Chiazza::Tipo::strada, s.a, s.b, s.mezza});
    for (const auto& m : z.mezzi)
        if (m.scheda().fisso) p.chiazze.push_back({Chiazza::Tipo::battuta, m.pos, m.pos, m.scheda().misure.raggio_piazzola + 1.1});
    for (const auto& c : segni_in_vista(z.terreno(), o, p.visibile, 1e18, &z.crateri)) p.chiazze.push_back(c);
    if (ferite_viste > 0) for (const auto& q : z.sangue.pozze)
        if (const double r = q.raggio(), d = norma(q.p - o); r > 5e-4 * d && d < 400) p.chiazze.push_back({Chiazza::Tipo::sangue, {q.p.x, q.p.y, 0}, {q.p.x, q.p.y, 0}, r, std::exp(-(z.t - q.nata) / 700)});
}

std::vector<Chiazza> segni_in_vista(const std::vector<Cicatrice>& segni, V3 o, double lontano, double fino, const Crateri* linea) {
    constexpr std::size_t QUANTI = 320;
    struct Una { double grande; int quando; Chiazza c; };
    std::vector<Una> t;
    auto uno = [&](Chiazza::Tipo tipo, V3 a, V3 b, double r, double fresca, const Cratere& forma) {
        a.z = b.z = 0;
        const double d = std::max(1.0, norma((a + b) * 0.5 - o)), grande = (r + 0.5 * norma(b - a)) / d;
        if (d < lontano && grande > 6e-4) t.push_back({grande, static_cast<int>(t.size()), {tipo, a, b, r, fresca, forma}});      // sotto mezzo pixel non c'è niente da vedere
    };
    using T = Chiazza::Tipo;
    if (linea && o.z - quota_vera(o.x, o.y) < 260) {
        std::vector<Cratere> di_linea;
        linea->vicine(o, 150, di_linea);
        for (const auto& c : di_linea) if (c.r * 614 > 9 * norma(c.p - o)) uno(T::cratere, c.p, c.p, c.r, 0.6, c);      // le altre bastano dipinte
    }
    for (const auto& c : segni) if (c.nata <= fino) uno(c.che == Cicatrice::Che::cratere ? T::cratere : c.che == Cicatrice::Che::bruciata ? T::bruciata : T::macerie, c.a, c.b, c.r, c.fresca, c.forma);
    std::sort(t.begin(), t.end(), [](const Una& a, const Una& b) { return a.grande > b.grande; });
    if (t.size() > QUANTI) t.resize(QUANTI);
    std::sort(t.begin(), t.end(), [](const Una& a, const Una& b) { return a.quando < b.quando; });      // una buca dentro l'altra: l'ordine è quello dei colpi
    std::vector<Chiazza> r;
    for (int giro = 0; giro < 2; ++giro)                   // prima la cenere, poi le buche: chi viene dopo sta sopra
        for (const auto& [g, q, c] : t) if ((c.tipo == T::bruciata) == (giro == 0)) r.push_back(c);
    return r;
}

void disegna_terra(Pittore& p, const Scena& z, Parco& q) { disegna_terra(p, z.mezzi, z.uomini, *z.amb.suolo, z.t, q); }
void disegna_terra(Pittore& p, const std::deque<Mezzo>& mezzi, const std::vector<Uomo>& uomini, const Suolo& suolo, double tempo, Parco& q) {
    const Occhio& o = p.occhio();
    std::vector<Figura> figure;
    std::vector<double> quote;
    figure.reserve(mezzi.size() + uomini.size());
    for (std::size_t i = q.mezzi.size(); i < mezzi.size(); ++i) q.mezzi.push_back(ModelloMezzo::costruisci(mezzi[i]));
    auto si_vede = [&](V3 c, double r, double& pix) {
        const V3 l = o.q.inversa(c - o.pos);
        pix = 0;
        if (l.x < -r) return false;
        const double d = std::max(0.3, l.x);
        pix = r * o.f / std::max(0.3, norma(l));
        return pix > 0.35 && std::abs(l.y) - r * 1.8 < d * largo_di(o, p.tela()) && std::abs(l.z) - r * 1.8 < d * alto_di(o, p.tela());
    };
    // prima si decide che cosa c'è, poi ogni corpo si costruisce per conto suo, tutti insieme; alla fine chi sta su un mezzo si unisce al mezzo
    struct Corpo { const Uomo* u; std::size_t mezzo, figura; bool minuzie; Figura f; };
    std::vector<Corpo> corpi;
    std::vector<int> figura_di(mezzi.size(), -1);
    for (std::size_t i = 0; i < mezzi.size(); ++i) {
        const auto& m = mezzi[i];
        double pix = 0;
        if (!si_vede(m.pos, m.raggio() + 1, pix)) continue;
        figura_di[i] = static_cast<int>(figure.size());
        corpi.push_back({nullptr, i, figure.size(), pix > 20, Figura(m.pos)});
        figure.emplace_back(m.pos), figure.back().raggio = m.raggio() + 0.2, quote.push_back(suolo.in(m.pos.x, m.pos.y).quota);
    }
    for (const auto& u : uomini) {
        double pix = 0;
        if (u.mezzo >= 0) {
            if (const int k = figura_di[S(u.mezzo)]; k >= 0) corpi.push_back({&u, 0, S(k), false, Figura(figure[S(k)].origine)});
        } else if (si_vede(u.centro(), 1.2, pix)) {
            corpi.push_back({&u, 0, figure.size(), false, Figura(u.centro())});
            figure.emplace_back(u.centro()), figure.back().raggio = 1.35, quote.push_back(suolo.in(u.pos.x, u.pos.y).quota);
            if (suolo.in(u.pos.x, u.pos.y).tipo == Terreno::acqua) figure.back().pelo = quote.back();
        }
    }
    Squadra::comune().fai(static_cast<int>(corpi.size()), [&](int k) {
        Corpo& c = corpi[S(k)];
        if (c.u) {
            const double alto = 1.7 * o.f / std::max(0.5, norma(c.u->centro() - o.pos));
            const bool seduto = c.u->mezzo >= 0 && !mezzi[S(c.u->mezzo)].art.c_e;   // sotto il telone se ne vede un pezzo: basta meno
            return metti_uomo(c.f, *c.u, dettaglio(seduto ? alto * 0.6 : alto));
        }
        const Mezzo& m = mezzi[c.mezzo];
        metti_mezzo(c.f, m, q.mezzi[c.mezzo]);
        if (!c.minuzie) return;
        for (const auto& g : m.granate) metti_granata(c.f, m, g.p, g.asse, false);
        for (const auto& b : m.bossoli) metti_granata(c.f, m, b.p, b.asse, true);
    });
    Squadra::comune().fai(static_cast<int>(figure.size()), [&](int k) {
        Figura& f = figure[S(k)];
        std::size_t nv = 0, nt = 0;
        for (const auto& c : corpi)
            if (c.figura == S(k)) nv += c.f.pos.size(), nt += c.f.t.size();
        bool primo = true;
        for (auto& c : corpi) {
            if (c.figura != S(k)) continue;
            if (primo && c.f.pos.size() == nv) {   // da solo: non si copia niente
                f.can.swap(c.f.can), f.pos.swap(c.f.pos), f.t.swap(c.f.t), f.chi.swap(c.f.chi);
                break;
            }
            if (primo) f.can.reserve(nv), f.pos.reserve(nv), f.t.reserve(nt), primo = false;
            const int base = static_cast<int>(f.pos.size()), chi = static_cast<int>(f.chi.size());
            f.can.insert(f.can.end(), c.f.can.begin(), c.f.can.end()), f.pos.insert(f.pos.end(), c.f.pos.begin(), c.f.pos.end()), f.chi.insert(f.chi.end(), c.f.chi.begin(), c.f.chi.end());
            for (Triangolo t : c.f.t) {
                for (int& v : t.v) v += base;
                if (t.chi >= 0) t.chi = static_cast<std::int16_t>(t.chi + chi);
                f.t.push_back(t);
            }
        }
    });
    for (std::size_t i = 0; i < figure.size(); ++i) p.figura(figure[i], quote[i], tempo);
}

}  // namespace kots
