#include <map>
#include <mutex>
#include <string>

#include "grafica/figura.hpp"
#include "grafica/cabina.hpp"
#include "grafica/modello.hpp"

#include "grafica/notte.hpp"

#include "cabina_comune.hpp"

namespace kots {

using namespace dentro_cabina;

void piccole(Tela& t, int x, int y, const char* s, std::uint8_t c, int allinea) {
    const int n = static_cast<int>(std::strlen(s)), l = n * 4 - 1;
    int px = allinea == 0 ? x - l / 2 : allinea < 0 ? x : x - l + 1;
    for (; *s; ++s, px += 4) {
        const std::uint16_t g = segno_(*s);
        for (int i = 0; i < 15; ++i)
            if (g & (1 << (14 - i)))
                if (const int X = px + i % 3, Y = y + i / 3; X >= 0 && Y >= 0 && X < W && Y < H) *(t.riga(Y) + X) = c;
    }
}

void plastica(Pittore& p, const std::vector<Capsula>& forme, double luce) {
    Tela& t = p.tela();
    modella(forme, luce, 0, 0, W, H, [&](int x, int y, std::uint8_t c) { *(t.riga(y) + x) = c; });
}

// L'orlo dell'apertura accanto alle spalle, misurato sull'aereo: di quanto scende per ogni metro di lato, visto dagli occhi di chi guida
static double fianco_di(const Scheda& s) {
    static std::map<std::string, double> gia;
    static std::mutex m;
    const std::lock_guard<std::mutex> l(m);
    if (const auto q = gia.find(s.nome); q != gia.end()) return q->second;
    const Velivolo v = Velivolo::costruisci(s);
    const Modello mo = Modello::costruisci(v);
    V3 occhio;
    for (const auto& p : v.parti) if (p.membro == Membro::testa && p.posto == 0) occhio = p.cg + V3{0.16, 0, 0.04};
    double somma = 0, n = 0;
    for (const auto& t : mo.t) {
        if (t.mat != Mat::fusoliera || t.scheletro) continue;
        const V3 A = mo.v[S(t.v[0])].p, B = mo.v[S(t.v[1])].p, C = mo.v[S(t.v[2])].p;
        if (std::max({A.y, B.y, C.y}) < 0.05 || std::max({A.x, B.x, C.x}) < occhio.x - 0.05 || std::min({A.x, B.x, C.x}) > occhio.x + 0.20 || std::max({A.z, B.z, C.z}) < 0.25) continue;
        for (int i = 0; i <= 24; ++i)
            for (int j = 0; i + j <= 24; ++j) {
                const V3 P = A + (B - A) * (i / 24.0) + (C - A) * (j / 24.0);
                if (P.y > 0.05 && P.z > 0.25 && P.x > occhio.x - 0.05 && P.x < occhio.x + 0.20 && std::abs(apertura(s, P.x, P.y) - 1) < 0.04) somma += (occhio.z - P.z) / P.y, n += 1;
            }
    }
    return gia[s.nome] = n > 0 ? std::clamp(somma / n, 0.45, 1.6) : 0.8;
}

double Cabina::bordo(double x) const {   // il profilo dell'apertura davanti al pilota
    if (gotha_) {                      // davanti a chi pilota l'orlo è dritto; a destra della tavola gira in avanti, lungo il passaggio, e poi segue il fianco [M]
        const double fuori = std::max({0.0, 262 - x, x - 1150});
        return cima_ + 6 + 0.00004 * (x - 480) * (x - 480) * (x < 790 ? 1.0 : 0.0) + (x >= 790 ? 3.8 + 16 * liscio(790, 830, x) : 0.0) + 0.0018 * fuori * fuori;
    }
    if (aeg_) {                        // il rotolo corre dritto da un fianco all'altro, e agli angoli scende [foto A]
        const double fuori = std::max({0.0, 270 - x, x - 1310});
        return cima_ + 0.000045 * (x - 790) * (x - 790) + 0.0016 * fuori * fuori;
    }
    if (fianco_a_fianco_) {            // una vasca sola, col pilota a sinistra: a destra l'orlo corre fino all'altro uomo [M]
        const double fuori = std::max({0.0, 262 - x, x - 1190});
        return cima_ + 0.00005 * (x - 740) * (x - 740) + 0.0016 * fuori * fuori;
    }
    if (grande_) {                     // un'apertura sola per due: dritta davanti, scende lungo i fianchi
        const double fuori = std::max({0.0, 330 - x, x - 1100});
        return cima_ + 0.00010 * (x - 715) * (x - 715) + 0.0012 * fuori * fuori;
    }
    const double d = std::abs(x - CX), curvo = cima_ + curva_ * d * d;
    return d < 480 ? curvo : misto(curvo, 208 + fianco_ * d, liscio(480, 900, d));       // davanti è il cruscotto a dirlo, di lato il fianco vero
}

Cabina::Cabina(const Scheda& s)
    : austriaca_(!e_italiana(s.nazione)), avi_(s.fusoliera.stile == "aviatik"), ufag_(s.fusoliera.stile == "ufag"), spad_(s.fusoliera.stile == "spad"), spad13_(s.spad13()), phx_(s.fusoliera.stile == "phonix"), phd_(s.phonix_due()), phc_(s.fusoliera.stile == "phonix_c"), camel_(s.fusoliera.stile == "camel"), nieuport_(s.fusoliera.stile == "nieuport"), ni27_(s.nieuport27()), pomilio_(s.fusoliera.stile == "pomilio"), re8_(s.fusoliera.stile == "re8"), bristol_(s.fusoliera.stile == "bristol"), sva_(s.fusoliera.stile == "sva"), dfw_(s.fusoliera.stile == "dfw"), sia_(s.fusoliera.stile == "sia"), sp3_(s.fusoliera.stile == "sp3"), voi_(s.voisin()), idro_(s.idro()), fianco_a_fianco_(s.affiancati()), aeg_(s.bimotore() && !s.gotha()), gotha_(s.gotha()), biposto_(s.biposto() || avi_), grande_(s.grande()), mx_(grande_ ? 300 : 560), md_(grande_ ? 1500 : 560), cw_(W + mx_ + md_), yp_(s.fusoliera.y_pilota), fianco_(grande_ ? 0.8 : fianco_di(s)), cima_(grande_ ? 382 : biposto_ ? (austriaca_ ? 362 : 376) : austriaca_ ? 350 : sva_ ? 372 : 384), curva_(biposto_ ? (austriaca_ ? 0.00058 : 0.00034) : austriaca_ ? 0.00075 : sva_ ? 0.00098 : 0.00042), armi_(s), corpo_(austriaca_, biposto_, s.bimotore() || s.affiancati() ? 0.0 : s.fusoliera.y_pilota, avi_, camel_, phd_, s.bimotore()), v0_(s.armi.empty() ? 740 : s.armi[0].v0), fondo_(S(cw_ * CH), 0), pieno_(S(cw_ * CH), 0), targhetta_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")) { if (gotha_) corpo_.razze(3), dipingi_gotha(); else if (aeg_) dipingi_aeg(); else if (grande_) dipingi_trimotore(); else dipingi_fondo(); }

// L'interno si calcola per davvero: da ogni pixel parte un raggio dall'occhio del pilota e trova fianco, pavimento o paratia, in metri.
// Quello che si vede poi e materia: tela che lascia passare la luce, compensato, correnti, crociere, chiodi.
void Cabina::dipingi_fondo() {
    auto metti = [&](int x, int y, std::uint8_t c) { if (x >= -mx_ && x < W + md_ && y >= 0 && y < CH) fondo_[S(y * cw_ + x + mx_)] = c, pieno_[S(y * cw_ + x + mx_)] = 1; };
    const double largo = avi_ ? 0.37 : biposto_ ? 0.43 : austriaca_ ? 0.37 : 0.36, basso = austriaca_ ? 0.76 : 0.78, avanti = austriaca_ ? 0.98 : 0.86, rotolo = biposto_ ? (austriaca_ ? 19 : 15) : austriaca_ ? 21 : 17;
    const bool bruno = (austriaca_ || biposto_ || spad_ || camel_) && !phd_;       // il cuoio dell'orlo
    for (int y = 330; y < CH; ++y)
        for (int x = -mx_; x < W + md_; ++x) {
            const double u = x - CX, d = std::abs(u), b = bordo(x), pend = d < 480 ? 2 * curva_ * d : bordo(CX + d + 1) - b, q = (y - b) / std::sqrt(1 + pend * pend);
            if (y < b) continue;
            if (q < rotolo) {          // il rotolo di cuoio imbottito: nero sull'Hanriot [F20], bruno sull'Albatros
                const double m = rotolo / 2, n = (q - m) / m, giro = std::sqrt(d * d + (y - 350) * (y - 350)) + q * 0.3;
                double l = 0.30 + 0.55 * std::sqrt(std::max(0.0, 1 - n * n)) * (0.55 - 0.45 * n);
                l += std::abs(std::remainder(giro, austriaca_ ? 61.0 : 23.0)) < 1.0 ? -0.15 : 0.12 * (trama(giro * 0.09, q * 0.12, 5, 3) - 0.5);
                const bool punto_ = austriaca_ ? q > 17.5 && q < 19.2 && static_cast<int>(giro) % 6 < 4 : q > 13 && q < 15 && static_cast<int>(giro) % 7 < 4;
                metti(x, y, punto_ ? TELA.in(6) : tono(bruno ? CUOIO : NERO, std::clamp(bruno ? l - (biposto_ && austriaca_ ? 0.12 : 0.0) : 0.85 * l + 0.05, 0.02, 0.98), x, y));
                continue;
            }
            const double vy = -u / 520, vz = -(y - 208) / 520.0;
            const double tw = (fianco_a_fianco_ ? (u < 0 ? 0.24 : 0.74) : largo) / std::max(1e-6, std::abs(vy)), tf = basso / std::max(1e-6, -vz), t = std::min({tw, tf, avanti});
            const V3 P{t, t * vy, t * vz};
            const double fondo = std::clamp((P.x - 0.30) / 0.75, 0.0, 1.0), giu = std::clamp(-P.z / basso, 0.0, 1.0);
            double l, luce = 0.92 - 0.42 * fondo - 0.34 * giu * giu;                       // la luce entra dall'alto e da dietro
            Rampa r = COMPENSATO;
            // gli angoli, dove la luce non arriva
            const double sa = std::min(std::abs(std::abs(P.y) - largo), std::abs(P.z + basso)) , sb = avanti - P.x;
            if (t == tf || t == tw) luce -= 0.20 * std::exp(-sa / 0.05) * (t == tf ? 1 : 0.6) + 0.22 * std::exp(-sb / 0.10);
            luce -= 0.34 * std::exp(-(q - rotolo) / 13.0);                                  // l'ombra del bordo
            if (t == tw && (biposto_ || camel_ || sva_ || idro_)) {                                                      // fianchi dritti di compensato su un'ossatura quadra [F45]; quella italiana ha le crociere di filo, l'altra saette di legno [S]
                r = COMPENSATO, l = (austriaca_ ? 0.50 : 0.62) + 0.18 * (trama(P.x * 8, P.z * 100 + (u > 0 ? 40 : 0), 131, 3) - 0.5);
                const double passo = austriaca_ ? 0.46 : 0.40, m = std::abs(std::remainder(P.x - 0.10, passo)), cx_ = std::remainder(P.x - 0.10 - passo / 2, passo) / (passo / 2), cz = (P.z + 0.45) / 0.25;
                if (std::abs(cz) < 0.96 && !sva_ && !idro_)      // la cassa dello SVA e lo scafo stanno su da sé: niente crociere
                    for (double s_ : {-1.0, 1.0}) {
                        const double c = std::abs(cx_ * s_ - cz) * 0.16;
                        if (austriaca_ && s_ > 0 && c < 0.011) r = LEGNO, l = 0.70 - 14 * c + 0.12 * (trama(P.x * 60 - P.z * 60, P.x * 14, 132, 2) - 0.5);
                        else if (austriaca_ && s_ > 0 && c < 0.019) l -= 0.18;
                        else if (!austriaca_ && c < 0.0030) r = METALLO, l = 0.74;
                        else if (!austriaca_ && std::abs(cx_ * s_ - cz + 0.09) * 0.16 < 0.004) l -= 0.14;
                    }
                for (double zc : {-0.20, -0.71}) {
                    const double c = P.z - zc;
                    if (std::abs(c) < 0.018) r = LEGNO, l = (austriaca_ ? 0.72 : 0.86) + 11 * c + 0.14 * (trama(P.x * 16, P.z * 190, 133, 2) - 0.5);
                    else if (c < 0 && c > -0.036) l -= 0.24;
                }
                if (m < 0.016 && P.z < -0.21) r = LEGNO, l = (austriaca_ ? 0.72 : 0.84) - 12 * m + 0.12 * (trama(P.x * 190, P.z * 16, 134, 2) - 0.5);
                else if (m < 0.028 && r.base == COMPENSATO.base) l -= 0.18;
                else if (m < 0.036 && r.base == COMPENSATO.base && std::abs(std::remainder(P.z, 0.030)) < 0.0035) l -= 0.28;   // i chiodini
                if (avi_)              // le due finestrelle tonde per fianco: da lì entra la luce per gli strumenti [A15]
                    for (double xf : {0.425, 0.535}) {
                        const double e = std::hypot(P.x - xf, P.z + 0.300) / 0.034;
                        if (e < 1) r = P.z + 0.300 > 0.004 * std::sin(P.x * 60) - 0.006 ? CIELO : PRATO, l = r.base == PRATO.base ? 0.52 : 0.74 + 3 * (P.z + 0.300), l += std::abs(std::remainder(P.x + P.z, 0.040)) < 0.0035 ? 0.20 : 0.0, luce = 0.95;     // fuori: un pezzo di cielo, un pezzo di terra
                        else if (e < 1.26) r = OCRA, l = 0.60 - 2.4 * (P.z + 0.300) - (e > 1.18 ? 0.25 : 0.0), luce = std::max(luce, 0.7);
                        else if (e < 2.3) luce += 0.20 * (2.3 - e) / 1.04;
                    }
                if (!austriaca_ && m < 0.034 && (std::abs(P.z + 0.20) < 0.032 || std::abs(P.z + 0.71) < 0.032)) r = METALLO, l = 0.62 - 6 * m + (std::hypot(m - 0.020, std::abs(P.z + 0.455) - 0.255) < 0.005 ? 0.25 : 0.0);
            } else if (t == tw && austriaca_) {                                                    // il guscio di compensato visto da dentro
                l = 0.66 + 0.20 * (trama(P.x * 9, P.z * 90 + (u > 0 ? 40 : 0), 91, 3) - 0.5);
                const double centina = std::abs(std::remainder(P.x - 0.12, 0.29));
                if (centina < 0.016) r = LEGNO, l = 0.80 - 12 * centina + 0.16 * (trama(P.x * 60, P.z * 14, 93, 2) - 0.5);
                else if (centina < 0.024) l -= 0.22;
                else if (centina < 0.031 && std::abs(std::remainder(P.z, 0.028)) < 0.0035) l -= 0.30;   // i chiodini
                for (double zc : {-0.30, -0.60}) {
                    const double c = std::abs(P.z - zc);
                    if (c < 0.014) r = LEGNO, l = 0.74 - 10 * (P.z - zc < 0 ? 1.6 * c : 0.4 * c) + 0.12 * (trama(P.x * 22, P.z * 160, 94, 2) - 0.5);
                    else if (P.z < zc && c < 0.028) l -= 0.20;
                }
            } else if (t == tw) {                                                           // la tela tesa sui correnti: controluce chiara
                r = TELA, l = 0.74 + 0.10 * (trama(P.x * 120, P.z * 120, 95, 2) - 0.5) + 0.12 * (trama(P.x * 5, P.z * 6, 96, 2) - 0.5);
                luce += 0.10;
                const double m = std::abs(std::remainder(P.x - 0.06, 0.42));                // montanti ogni 42 cm
                const double cx_ = std::remainder(P.x - 0.27, 0.42) / 0.21, cz = (P.z + 0.46) / 0.24;
                for (double zc : {-0.22, -0.70}) {
                    const double c = P.z - zc;
                    if (std::abs(c) < 0.017) r = LEGNO, l = 0.86 + 12 * c + 0.14 * (trama(P.x * 16, P.z * 190, 97, 2) - 0.5);   // correnti chiari [F21]
                    else if (c < 0 && c > -0.034) l -= 0.24;
                }
                if (m < 0.013 && P.z < -0.23) r = LEGNO, l = 0.84 - 14 * m + 0.12 * (trama(P.x * 190, P.z * 16, 98, 2) - 0.5);
                else if (m < 0.024) l -= 0.18;
                if (r.base == TELA.base && std::abs(cz) < 0.98)                             // la crociera di filo d'acciaio, con la sua ombra sulla tela
                    for (double s_ : {-1.0, 1.0}) {
                        if (const double c = std::abs(cx_ * s_ - cz) * 0.15; c < 0.0032) r = METALLO, l = 0.72;
                        else if (std::abs(cx_ * s_ - cz + 0.09) * 0.15 < 0.004) l -= 0.16;
                    }
                if (m < 0.030 && (std::abs(P.z + 0.22) < 0.030 || std::abs(P.z + 0.70) < 0.030)) r = METALLO, l = 0.62 - 6 * m + (std::hypot(m - 0.018, std::abs(P.z + 0.46) - 0.24) < 0.005 ? 0.25 : 0.0);   // la ferramenta dei nodi
            } else if (t == tf) {                                                           // il pavimento: tavole, talloniere consumate
                const double fessura = std::abs(std::remainder(P.y, 0.095));
                r = LEGNO, l = 0.62 + 0.24 * (trama(P.x * 7, P.y * 80, 99, 3) - 0.5) - (fessura < 0.003 ? 0.35 : 0.0);
                if (P.x > 0.52 && P.x < 0.78 && std::abs(std::abs(P.y) - 0.125) < 0.052) r = METALLO, l = 0.60 + 0.25 * (trama(P.x * 26, P.y * 90, 100, 2) - 0.5) + (P.x < 0.527 ? 0.2 : 0.0);
                l += 0.12 * (trama(P.x * 9, P.y * 9, 101, 2) - 0.5);                        // terra portata dagli stivali
            } else if (austriaca_) {                                                        // davanti e aperto: il serbatoio, e sopra il motore al buio
                if (biposto_ && P.z < -0.34) {                                              // il serbatoio d'ottone davanti ai piedi, con due reggette e le saldature
                    const double k = (P.z + 0.60) / 0.26;
                    r = OCRA, l = 0.30 + 0.42 * std::sqrt(std::max(0.0, 1 - 0.8 * k * k)) * (0.75 + 0.35 * k) + 0.10 * (trama(P.y * 6, P.z * 9, 135, 3) - 0.5);
                    const double y_ = std::abs(std::abs(P.y) - 0.21);
                    if (y_ < 0.016) r = METALLO, l = 0.50 + 0.25 * k - 8 * y_;
                    else if (y_ < 0.021) l -= 0.22;
                    if (std::abs(P.y) > 0.395 || std::abs(P.y - 0.02) < 0.0025) l -= 0.20;
                } else if (P.z < -0.44) r = METALLO, l = 0.52 + 0.10 * std::sin((P.z + 0.44) * 9) - 0.9 * std::pow(std::abs(P.y) / 0.37, 4) + (std::abs(std::abs(P.y) - 0.19) < 0.013 ? -0.22 : 0.0) + (std::abs(P.z + 0.60) < 0.004 ? 0.2 : 0.0);
                else r = NERO, l = 0.34 + 0.4 * (trama(P.y * 18, P.z * 22, 102, 3) - 0.5);
                luce = std::max(0.35, luce + 0.05);
            } else if (idro_) {                                                             // la prua vista da dentro: ordinate di frassino, e in mezzo il buio dove stanno le armi
                r = LEGNO, l = 0.52 + 0.14 * (trama(P.y * 5, P.z * 40, 1626, 3) - 0.5) - 0.30 * liscio(0.10, 0.02, std::abs(P.z + 0.20));
                if (std::abs(std::abs(P.y) - 0.20) < 0.014 || std::abs(P.z + 0.48) < 0.014) r = COMPENSATO, l = 0.74;
            } else {                                                                        // la paratia d'alluminio, ribattuta, col serbatoio dietro
                r = METALLO, l = 0.66 + 0.14 * (trama(P.y * 3, P.z * 40, 103, 3) - 0.5);
                if (std::abs(std::abs(P.y) - 0.24) < 0.005 || std::abs(P.z + 0.40) < 0.005) l -= 0.22;
                if (std::hypot(std::remainder(P.y, 0.04), std::abs(P.z + 0.40) - 0.016) < 0.005) l += 0.25;
            }
            metti(x, y, tono(r, std::clamp(l * std::max(0.12, luce), 0.0, 0.97), x, y));
        }
    auto forme = [&](const std::vector<Capsula>& c, double luce) { modella(c, luce, -mx_, 0, W + md_, CH, metti); };
    auto scritta = [&](int x, int y, const char* q, std::uint8_t c, bool grande) {        // si scrive su una tela a parte e si riporta
        static Tela prova;
        const int w = grande ? targhetta_.misura(q) : static_cast<int>(std::strlen(q)) * 4;
        for (int j = 0; j < 14; ++j) std::fill(prova.riga(j), prova.riga(j) + w + 4, std::uint8_t{255});
        if (grande) targhetta_.disegna(prova, 1, 1, q, c);
        else piccole(prova, 1, 1, q, c, -1);
        for (int j = 0; j < 14; ++j)
            for (int i = 0; i < w + 4; ++i)
                if (const std::uint8_t k = *(prova.riga(j) + i); k != 255) metti(x - w / 2 + i - 1, y + j - 1, k);
    };
    auto lastra = [&](int x0, int y0, int x1, int y1, Rampa r, double l, double grana_, double bordo_) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const int e = std::min({x - x0, x1 - x, y - y0, y1 - y});
                metti(x, y, tono(r, std::clamp(l + grana_ * (trama(x * 0.035, y * 0.31, 111, 3) - 0.5) - 0.10 * (y - y0) / std::max(1, y1 - y0) + (e == 0 ? (x == x0 || y == y0 ? bordo_ : -bordo_) : 0.0), 0.02, 0.98), x, y));
            }
    };
    auto vite = [&](int x, int y, Rampa r) {
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i)
                if (i * i + j * j <= 9) metti(x + i, y + j, r.in(i == j ? 1 : std::clamp(5 - (i + j) / 2, 0, r.gradini - 1)));
    };
    std::vector<Capsula> f;
    if (phc_) dipingi_phonix_c();
    else if (pomilio_) dipingi_pomilio();
    else if (re8_) dipingi_re8();
    else if (bristol_) dipingi_bristol();
    else if (dfw_) dipingi_dfw();
    else if (sia_) dipingi_sia();
    else if (sp3_) dipingi_sp3();
    else if (voi_) dipingi_voisin();
    else if (fianco_a_fianco_) dipingi_lohner();
    else if (biposto_) {
        // una tavola larga, da fianco a fianco: quercia scura sull'italiano, betulla verniciata sull'austro-ungarico, che lascia vedere sotto il serbatoio [S]
        const int mezza = avi_ ? 300 : austriaca_ ? 338 : 424, fondo_y = avi_ ? 530 : austriaca_ ? 522 : 548;
        auto sotto = [&](double d) { if (avi_) return fondo_y - 40 * std::pow(std::clamp(1 - std::pow((d - 165) / 95, 2), 0.0, 1.0), 0.5); return fondo_y - (austriaca_ ? 34 * liscio(230, 330, d) : 16 * liscio(330, 420, d)) - (!austriaca_ && d < 66 ? 24 * (1 - (d / 66) * (d / 66)) : 0.0); };
        for (int y = static_cast<int>(cima_); y < fondo_y + 18; ++y)
            for (int x = CX - mezza; x <= CX + mezza; ++x) {
                const double q = y - bordo(x) - rotolo, d = std::abs(x - CX), s_ = sotto(d);
                if (q < 0) continue;
                if (y > s_) {                                                                // l'ombra che la tavola getta dietro
                    if (y < s_ + 16 && ret(x, y) > (y - s_) / 16) metti(x, y, NERO.in(0));
                    continue;
                }
                const double v = trama(x * 0.009, y * 0.09, austriaca_ ? 141 : 142, 3), fibra = trama(x * (austriaca_ ? 0.05 : 0.10), y * 0.8, 143, 2) - 0.5;
                double l = (austriaca_ ? 0.60 : 0.30) + (austriaca_ ? 0.10 : 0.15) * std::sin((y + 30 * v) * (austriaca_ ? 0.45 : 0.62)) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 144, 2)) + 0.16 * fibra;
                l -= 0.26 * std::exp(-q / 9.0) + 0.10 * (y - 420) / 120.0;
                if (y > s_ - 2) l += 0.22;
                else if (y > s_ - 9 && y < s_ - 7) l -= 0.14;                                // un filetto lungo l'orlo
                if (mezza - d < 4) l -= 0.16;
                metti(x, y, tono(avi_ ? CUOIO : ufag_ ? LEGNO : austriaca_ ? COMPENSATO : LEGNO, std::clamp(avi_ ? 0.80 * l + 0.06 : ufag_ ? 0.86 * l - 0.04 : l, 0.03, 0.96), x, y));
            }
        for (int k = -(austriaca_ ? 3 : 4); k <= (austriaca_ ? 3 : 4); ++k) if (!avi_ || std::abs(k) < 3) vite(CX + k * (austriaca_ ? 100 : 98), static_cast<int>(bordo(CX + k * (austriaca_ ? 100 : 98))) + static_cast<int>(rotolo) + 9, austriaca_ ? METALLO : OCRA);
        const char* q = avi_ ? "AVIATIK  WIEN" : ufag_ ? "U.F.A.G.  BUDAPEST" : austriaca_ ? "BRANDENBURG" : "S.A.M.L.  MONZA";
        const int w = targhetta_.misura(q) + 14, ty = avi_ ? 440 : austriaca_ ? 503 : 528, tx = avi_ || ufag_ ? CX : austriaca_ ? 312 : 362;
        lastra(tx - w / 2, ty, tx - w / 2 + w, ty + 15, austriaca_ ? METALLO : OCRA, 0.62, 0.10, 0.22), scritta(tx, ty + 4, q, NERO.in(0), true);
    }
    if (phd_) dipingi_phonix_due();
    else if (phx_) dipingi_phonix();
    else if (idro_ && austriaca_ && !biposto_) dipingi_w18();
    else if (austriaca_ && !biposto_) {
        // il traverso tubolare che regge le armi, come nella fotografia d'epoca del D.III [F19]
        f = {{CX - 330.0, 446, 9, CX + 330.0, 446, 9, 0, METALLO, -0.14, 0.35}};
        for (int s_ : {-1, 1}) {
            f.push_back({CX + s_ * 128.0, 437, 13, CX + s_ * 128.0, 455, 13, 2, METALLO, -0.18, 0.4}), f.push_back({CX + s_ * 282.0, 440, 12, CX + s_ * 282.0, 452, 12, 2, METALLO, -0.18, 0.4});
            f.push_back({CX + s_ * 210.0, 700, 7, CX + s_ * 282.0, 452, 7, -4, METALLO, -0.22, 0.3});
        }
        forme(f, 0.72);
        for (int s_ : {-1, 1}) {       // le due Schwarzlose, sepolte: si vedono i castelli dal dietro (arma_pilota.cpp) e i cuscini di cuoio che proteggono il viso
            const int c = CX + s_ * 128;
            for (int y = 462; y < 604; ++y)   // il cuscino
                for (int x = c - 62; x <= c + 62; ++x) {
                    const double i = x - c, j = (y - 462) / 142.0, m = 58 - 13 * j * j - 9 * std::pow(std::max(0.0, 0.12 - j) / 0.12, 2) - 26 * std::pow(std::max(0.0, j - 0.80) / 0.20, 2), e = std::abs(i) / m;
                    if (e > 1) continue;
                    const double gonfio = std::sqrt(std::max(0.0, 1 - std::pow(e, 5))) * std::min(1.0, std::min(j, 1 - j) * 11 + 0.25);
                    double l = 0.20 + 0.44 * gonfio * (0.92 - 0.42 * j) - 0.10 * i / m * s_ * 0.0 - 0.13 * i / m + 0.16 * (trama(x * 0.045, y * 0.05, 65 + s_, 3) - 0.5);
                    for (double bx : {-0.42, 0.42})
                        for (double by : {0.30, 0.66}) {
                            const double k = std::hypot(i / m - bx, (j - by) * 2.3);
                            l -= 0.26 * std::exp(-k * k / 0.012);                            // i bottoni tirano il cuoio
                            if (k < 0.055) l += 0.34;
                        }
                    if (e > 0.88 && e < 0.92 && (x + y) % 5 < 3) { metti(x, y, TELA.in(5)); continue; }
                    metti(x, y, tono(CUOIO, std::clamp(l, 0.03, 0.95), x, y));
                }
        }
        // cassette delle cartucce e bossoli, in basso ai lati
        for (int s_ : {-1, 1}) {
            const int x0 = s_ < 0 ? CX - 214 : CX + 122;
            lastra(x0, 612, x0 + 92, 700, METALLO, 0.44, 0.16, 0.16), lastra(x0, 606, x0 + 92, 612, METALLO, 0.62, 0.1, 0.1);
            for (int k = 0; k < 4; ++k) vite(x0 + 10 + 24 * k, 622, METALLO);
        }
    }
    if (austriaca_) {
        // parete sinistra: il pannello di benzina e pressione [F18]; sul biposto e più basso, perché i manometri stanno sulla tavola
        const int alto = biposto_ || phx_ ? 548 : 494;
        lastra(CX - 462, alto, CX - 268, 742, NERO, 0.42, 0.22, 0.14);
        for (int x : {CX - 455, CX - 275})
            for (int y : {alto + 7, 735}) vite(x, y, OCRA);
        lastra(CX - 452, 566, CX - 344, 706, METALLO, 0.62, 0.16, 0.18);                       // la targa con i due rubinetti e la tabella
        lastra(CX - 440, 620, CX - 356, 700, BIANCO, 0.70, 0.12, 0.05);
        for (int k = 0; k <= 5; ++k)
            for (int x = CX - 438; x < CX - 358; ++x) metti(x, 632 + 13 * k, NERO.in(2));
        for (int x : {CX - 438, CX - 427, CX - 416})
            for (int y = 621; y < 698; ++y) metti(x, y, NERO.in(2));
        scritta(CX - 384, 624, "SCHALTUNG", NERO.in(1), false);
        static constexpr const char* RIGHE[]{"FALLB. FUELLEN", "DRUCK D.HANDP", "  ..  MOTORP", "FALLBENZIN", "ALLES ZU"};
        static constexpr double POS[5][2]{{4, 12}, {8, 4}, {4, 4}, {6, 8}, {6, 6}};          // ore del quadrante: Druck, Benzin
        for (int k = 0; k < 5; ++k) {
            scritta(CX - 387, 636 + 13 * k, RIGHE[k], NERO.in(1), false);
            for (int c = 0; c < 2; ++c) {
                const int x = CX - 432 + 11 * c, y = 638 + 13 * k;
                for (int a = 0; a < 24; ++a) metti(x + static_cast<int>(std::lround(4 * std::cos(a * PI / 12))), y + static_cast<int>(std::lround(4 * std::sin(a * PI / 12))), NERO.in(3));
                const double g = POS[k][c] * PI / 6;
                for (int q = 0; q < 4; ++q) metti(x + static_cast<int>(std::lround(q * std::sin(g))), y - static_cast<int>(std::lround(q * std::cos(g))), NERO.in(0));
            }
        }
        // parete destra: busta delle carte, col bordo della carta che spunta
        lastra(CX + 322, 742, CX + 470, 752, TELA, 0.86, 0.10, 0.1);
        for (int k = 0; k < 9; ++k)
            for (int q = 0; q < 16; ++q) metti(CX + 330 + q + 15 * k, 744 + (q * 5 + k * 3) % 7, k % 3 ? PRATO.in(6) : ACQUA.in(4));
        lastra(CX + 316, 752, CX + 476, 872, CUOIO, 0.50, 0.20, 0.16);
        for (int x = CX + 322; x < CX + 470; ++x)
            if (x % 6 < 4) metti(x, 758, TELA.in(6)), metti(x, 866, TELA.in(5));
        lastra(CX + 384, 752, CX + 404, 806, CUOIO, 0.62, 0.12, 0.2), vite(CX + 394, 798, OCRA);
        f = {{CX + 384.0, 640, 26, CX + 384.0, 640, 26, 0, METALLO, -0.20, 0.3}, {CX + 384.0, 640, 14, CX + 384.0, 640, 14, 18, METALLO, -0.05, 0.6}};   // il settore del gas
        forme(f, 0.8);
    } else if (spad_) dipingi_spad();
    else if (sva_) dipingi_sva();
    else if (camel_) dipingi_camel();
    else if (nieuport_) dipingi_nieuport();
    else if (idro_) dipingi_m5();
    else if (!biposto_) {
        // la tavola: compensato rossiccio, scontornata in basso [F21]
        for (int y = 380; y < 556; ++y)
            for (int x = CX - 338; x <= CX + 338; ++x) {
                const double q = y - bordo(x) - 17, d = std::abs(x - CX), sotto = 552 - 12 * liscio(70, 130, d) + 6 * liscio(250, 330, d) - (d < 62 ? 26 * (1 - (d / 62) * (d / 62)) : 0.0);   // l'incavo per la barra
                if (q < 0 || y > sotto) continue;
                const double v = trama(x * 0.011, y * 0.10, 81, 3);
                double l = 0.50 + 0.20 * std::sin((y + 26 * v) * 0.75) * (0.4 + 0.6 * trama(x * 0.03, y * 0.03, 82, 2)) + 0.18 * (trama(x * 0.06, y * 0.9, 83, 2) - 0.5);
                l -= 0.30 * std::exp(-q / 9.0) + 0.10 * (y - 420) / 120.0;
                if (y > sotto - 2) l += 0.20;                                                // lo spessore del compensato, che prende luce
                if (338 - d < 4) l -= 0.16;
                metti(x, y, tono(LEGNO, std::clamp(l, 0.04, 0.96), x, y));
            }
        for (int x = CX - 338; x <= CX + 338; ++x)                                           // la sua ombra su quello che sta dietro
            for (int y = 530; y < 580; ++y)
                if (const double d = std::abs(x - CX), sotto = 552 - 12 * liscio(70, 130, d) + 6 * liscio(250, 330, d) - (d < 62 ? 26 * (1 - (d / 62) * (d / 62)) : 0.0); y > sotto && y < sotto + 16 && ret(x, y) > (y - sotto) / 16) metti(x, y, NERO.in(0));
        for (int k = -4; k <= 4; ++k) vite(CX + k * 80, static_cast<int>(bordo(CX + k * 80)) + 27, OCRA);
        {   // la targa del costruttore; alla sua destra il pulsatore dell'olio [F17]
            const char* q = "NIEUPORT-MACCHI  VARESE";
            const int w = targhetta_.misura(q) + 14, x0 = CX - 18 - w / 2;
            lastra(x0, 414, x0 + w, 429, OCRA, 0.60, 0.10, 0.22), scritta(CX - 18, 418, q, NERO.in(0), true);
        }
        // lo scarico raccolto e mandato fuori dai due fianchi, sopra gli stinchi del pilota [F21]
        f = {{CX - 30.0, 640, 30, CX + 30.0, 640, 30, 0, METALLO, -0.10, 0.3}};   // il collettore: i due rami li disegna il corpo, perché ci passano sotto le gambe
        forme(f, 0.72);
        lastra(CX - 266, 580, CX - 240, 590, METALLO, 0.5, 0.1, 0.1);
    }
}

void Cabina::quadrante(Tela& t, const Velivolo& v, int k, int cx, int cy, int r, const Mostra& m, double valore, double trema) const {
    const bool rotto = v.quadro_rotto[S(k)], nero = m.nero;
    const std::uint8_t segno = nero ? BIANCO.in(6) : NERO.in(0), minore = nero ? BIANCO.in(4) : NERO.in(4);
    const int fuori = m.cuoio ? r + 12 : r + 5;
    if (cx + fuori < 0 || cy + fuori < 0 || cx - fuori >= W || cy - fuori >= H) return;
    auto dir = [&](double f) { const double a = (m.a0 + (m.a1 - m.a0) * f) * PI / 180; return std::pair{std::sin(a), -std::cos(a)}; };
    auto& fatta = facce_[S(k)];
    if (fatta.lato == 0) {             // la faccia si dipinge una volta sola: poi si muove solo la lancetta
        static Tela tela;
        for (int j = -fuori; j <= fuori + 4; ++j) std::fill_n(tela.riga(H / 2 + j) + CX - fuori, 2 * fuori + 5, std::uint8_t{0});
        for (int j = -fuori; j <= fuori + 4; ++j)
            for (int i = -fuori; i <= fuori + 3; ++i) {
                const int x = CX + i, y = H / 2 + j;
                const double d = std::hypot(i, j), g = (-0.5 * i - 0.75 * j) / std::max(1.0, d);
                std::uint8_t& c = *(tela.riga(y) + x);
                c = 0;
                if (d <= r) c = nero ? tono(NERO, 0.16 + 0.12 * g * d / r, x, y) : tono(BIANCO, 0.86 + 0.10 * g * d / r - (d > r - 2 ? 0.25 : 0.0) - 0.10 * std::max(0.0, trama(i * 0.07 + k, j * 0.07, 119, 2) - 0.6), x, y);
                else if (d <= r + 4.6) {   // ghiera: toroide d'ottone, o nichelata
                    const double n = (d - r - 2.3) / 2.3, l = 0.45 + 0.45 * g * n + 0.28 * std::sqrt(std::max(0.0, 1 - n * n));
                    c = tono(m.ghiera, std::clamp(l, 0.05, 1.0), x, y);
                } else if (m.cuoio && d <= r + 11.5) {   // la custodia di cuoio, cucita [F20]
                    const double n = (d - r - 8) / 3.6, giro = std::atan2(j, i) * d;
                    c = d > r + 7.4 && d < r + 8.6 && static_cast<int>(giro + 900) % 5 < 3 ? TELA.in(7) : tono(CUOIO, std::clamp(0.52 + 0.30 * g * n + 0.12 * (trama(i * 0.1, j * 0.1, 121, 2) - 0.5), 0.05, 1.0), x, y);
                } else if (std::hypot(i - 3, j - 4) < fuori - 1 && ret(x, y) < 0.8) c = 1;   // 0 niente, 1 l'ombra portata sulla tavola
            }
        const int tutte = m.tacche * m.mezze, giro_ = std::abs(m.a1 - m.a0) > 359 ? tutte - 1 : tutte;
        for (int i = 0; i <= giro_; ++i) {
            const auto [x, y] = dir(static_cast<double>(i) / tutte);
            const bool g = i % m.mezze == 0;
            for (double q = r * (g ? 0.80 : 0.87); q < r * 0.95; q += 0.5) tela.pixel(CX + static_cast<int>(std::lround(x * q)), H / 2 + static_cast<int>(std::lround(y * q)), g ? segno : minore);
            if (g && m.cifre && m.cifre[i / m.mezze]) piccole(tela, CX + static_cast<int>(std::lround(x * r * 0.65)), H / 2 - 2 + static_cast<int>(std::lround(y * r * 0.65)), m.cifre[i / m.mezze], segno);
        }
        if (m.cuoio) {                     // la scala barometrica interna e le tre parole dell'altimetro del 1917 [F20]
            for (int i = 0; i <= 26; ++i) {
                const double a = (0.55 - i * 0.165);
                for (double q = r * 0.46; q < r * (i % 5 ? 0.50 : 0.54); q += 0.5) tela.pixel(CX + static_cast<int>(std::lround(std::sin(a) * q)), H / 2 - static_cast<int>(std::lround(std::cos(a) * q)), minore);
            }
            piccole(tela, CX, H / 2 + 6, "AVIAZIONE", minore), piccole(tela, CX, H / 2 + 12, "MILITARE", minore);
        }
        if (m.scritta) piccole(tela, CX, H / 2 + (r < 30 ? r - 9 : r / 3 + 2), m.scritta, minore);
        fatta.lato = 2 * fuori + 5, fatta.c.resize(S(fatta.lato * fatta.lato));
        for (int j = 0; j < fatta.lato; ++j) std::copy_n(tela.riga(H / 2 - fuori + j) + CX - fuori, fatta.lato, fatta.c.begin() + j * fatta.lato);
    }
    for (int j = std::max(0, fuori - cy); j < std::min(fatta.lato, H - cy + fuori); ++j)
        for (int i = std::max(0, fuori - cx); i < std::min(fatta.lato, W - cx + fuori); ++i) {
            const std::uint8_t q = fatta.c[S(j * fatta.lato + i)];
            std::uint8_t& c = *(t.riga(cy - fuori + j) + cx - fuori + i);
            if (q > 1) c = q;
            else if (q == 1 && c >= LEGNO.base && c < LEGNO.base + LEGNO.gradini) c = LEGNO.in(std::max(0, c - LEGNO.base - 3));
        }
    const double f = rotto ? 0.08 : std::clamp(valore + trema * std::sin(v.tempo * 61 + k * 2.1), -0.03, 1.04);
    const auto [x, y] = dir(f);
    // l'ombra della lancetta sul quadrante, poi la lancetta
    segmento(t, cx - x * r * 0.16 + 1, cy - y * r * 0.16 + 2, cx + x * r * 0.74 + 1, cy + y * r * 0.74 + 2, 1.0, 0.5, nero ? NERO.in(0) : BIANCO.in(3));
    segmento(t, cx - x * r * 0.18, cy - y * r * 0.18, cx + x * r * 0.76, cy + y * r * 0.76, r < 20 ? 1.0 : 1.6, 0.5, nero ? BIANCO.in(7) : NERO.in(1));
    segmento(t, cx, cy, cx, cy, 2.6, 2.6, OCRA.in(4)), t.pixel(cx - 1, cy - 1, OCRA.in(8));
    if (rotto) {                       // vetro stellato, e un buco dove è passata
        const int px = cx + r / 4, py = cy - r / 5;
        for (int s = 0; s < 9; ++s) {
            double a = s * 0.7 + grana(s, k, 3), qx = px, qy = py;
            for (int q = 0; q < r; ++q) {
                a += (grana(s * 40 + q, k, 5) - 0.5) * 0.5, qx += std::cos(a), qy += std::sin(a);
                if (std::hypot(qx - cx, qy - cy) < r - 1) t.pixel(static_cast<int>(qx), static_cast<int>(qy), q % 5 ? NUBE.in(9) : NUBE.in(4));
            }
        }
        segmento(t, px, py, px, py, 3.4, 3.4, NERO.in(0));
    } else                             // il riflesso del cielo sul vetro: una falce più chiara di un gradino
        for (int j = -r; j < 0; ++j)
            for (int i = -r; i < r / 3; ++i) {
                const double d = std::hypot(i, j), e = std::hypot(i - r * 0.30, j - r * 0.42);
                if (cx + i < 0 || cy + j < 0 || cx + i >= W || cy + j >= H || d >= r - 2 || d <= r * 0.55 || e <= r * 1.12) continue;
                std::uint8_t& c = *(t.riga(cy + j) + cx + i);
                if (nero && c >= NERO.base && c < NERO.base + 4) c = NERO.in(c - NERO.base + 2);
                else if (!nero && c >= BIANCO.base + 4 && c < BIANCO.base + 8) c = BIANCO.in(7);
            }
}

void Cabina::rubinetto(Pittore& p, int x, int y, int r, const char* nome, const std::array<const char*, 5>& voci, double ore) const {
    // disco nero inciso in chiaro: cinque settori, una chiave d'ottone. Cosi li mostra la fotografia del D.III [F19], cosi li descrive il manuale [F18]
    Tela& t = p.tela();
    if (x + r < 0 || y + r + 12 < 0 || x - r >= W || y - r - 12 >= H) return;
    static constexpr double ORE[5]{12, 4, 6, 8, 10};
    for (int j = -r; j <= r; ++j)
        for (int i = -r; i <= r; ++i) {
            const double d = std::hypot(i, j);
            if (d > r || x + i < 0 || y + j < 0 || x + i >= W || y + j >= H) continue;
            const double a = std::atan2(i, -j) * 6 / PI, s_ = std::abs(std::remainder(a - 1, 2.0));
            t.pixel(x + i, y + j, d > r - 1.5 || std::abs(d - r * 0.42) < 0.8 || (d > r * 0.42 && s_ * d < 1.4) ? METALLO.in(9) : tono(NERO, 0.20 - 0.004 * (i + j), x + i, y + j));
        }
    for (std::size_t k = 0; k < 5; ++k)
        if (voci[k]) piccole(t, x + static_cast<int>(std::lround(r * 0.70 * std::sin(ORE[k] * PI / 6))), y - 2 - static_cast<int>(std::lround(r * 0.70 * std::cos(ORE[k] * PI / 6))), voci[k], BIANCO.in(6));
    piccole(t, x, y - r - 8, nome, BIANCO.in(6));
    const double g = ore * PI / 6;
    plastica(p, {{x - 5 * std::sin(g), y + 5 * std::cos(g), 3.4, x + r * 0.92 * std::sin(g), y - r * 0.92 * std::cos(g), 2.6, 8, OCRA, 0.04, 0.8}, {x + 0.0, y + 0.0, 5.5, x + 0.0, y + 0.0, 5.5, 9, OCRA, 0.08, 0.9}}, 0.85);
}

void Cabina::levette(std::vector<Capsula>& f, const Velivolo& v, double x, double y, double passo) const {
    const int tutte = v.scheda().bombe.quante;
    if (tutte > 6) passo *= tutte > 10 ? 0.52 : 0.68;       // la cassetta è quella: con tante bombe le leve si stringono
    for (int k = 0; k < tutte; ++k) {
        const double px = x + (k - 0.5 * (tutte - 1)) * passo, su = k < v.bombe ? -1 : 0.55;
        f.push_back({px, y, 4.6, px, y, 4.6, 0, METALLO, -0.16, 0.4}), f.push_back({px, y, 2.0, px, y + 11 * su, 1.7, 4, METALLO, 0.06, 0.8}), f.push_back({px, y + 11 * su, 3.0, px, y + 12 * su, 3.0, 6, su < 0 ? ROSSO : OCRA, 0.05, 0.6});
    }
}

void Cabina::bussola(Tela& t, const Velivolo& v, int x, int y, int R) const {   // a liquido: la rosa gira, e sbanda con le virate
    const V3 a = v.q.ruota({1, 0, 0});
    const double rotta = std::atan2(a.x, a.y) + 0.30 * std::sin(v.tempo * 0.9) * std::min(1.0, std::abs(v.w.z)) + 0.25 * v.w.z;
    for (int j = -R; j <= R; ++j)
        for (int i = -R - 4; i <= R + 4; ++i) {
            const double d = std::hypot(i / 1.12, j);
            if (d > R || y + j >= H || y + j < 0 || x + i < 0 || x + i >= W) continue;
            const double g = std::atan2(i, -j) + rotta, e = std::abs(std::remainder(g, PI / 2)), h = std::abs(std::remainder(g, PI / 8));
            std::uint8_t c = d > R - 4 ? tono(OCRA, 0.55 - 0.3 * (i + j) / R, x + i, y + j) : tono(BIANCO, 0.72, x + i, y + j);
            if (d < R - 5 && d > R * 0.62 && h * d < 0.9) c = NERO.in(1);
            if (d < R * 0.56 && e * d < 2.4 * (1 - d / (R * 0.56))) c = std::abs(std::remainder(g, 2 * PI)) < 0.8 ? ROSSO.in(3) : NERO.in(1);
            t.pixel(x + i, y + j, c);
        }
    static constexpr const char* NSEO[]{"N", "E", "S", nullptr};
    for (int k = 0; k < 4; ++k) {
        const double g = k * PI / 2 - rotta;
        piccole(t, x + static_cast<int>(std::lround(R * 0.70 * 1.12 * std::sin(g))), y - 2 - static_cast<int>(std::lround(R * 0.70 * std::cos(g))), k == 3 ? (austriaca_ || camel_ ? "W" : "O") : k == 1 && austriaca_ ? "O" : NSEO[k], k ? NERO.in(1) : ROSSO.in(3));
    }
    t.linea(x, y - R + 4, x, y - R + 9, ROSSO.in(5));
}

// quanta luce della lampadina arriva in un punto del foglio
double Cabina::luce_li(double X, double Y, double trema) const {
    const double u = (X - 480) / 250, w = (Y - cima_ - 22) / 118;
    return trema * 0.62 * liscio(-0.35, 0.15, w) / (0.55 + u * u + w * w);
}
double Cabina::tremolio(const Velivolo& v, double acceso) const {       // la dinamo la fa la ventola: col motore che batte la luce balla
    return acceso * (0.92 + 0.16 * trama(v.tempo * 9, 0.5, 551) - 0.5 * v.motore.batte * trama(v.tempo * 31, 0.5, 552));
}

void Cabina::lume(Pittore& p, const Velivolo& v, int dx, int dy, double acceso) const {
    if (!p.notte() || acceso <= 0) return;
    Tela& t = p.tela();
    const double trema = tremolio(v, acceso);
    a_fette(std::max(0, H - std::max(0, 330 + dy)), 16, [&](int da, int a) {
        for (int y = std::max(0, 330 + dy) + da; y < std::max(0, 330 + dy) + a; ++y) {
            std::uint8_t* const r = t.riga(y);
            const std::size_t riga = S(std::min(CH - 1, y - dy) * cw_);
            for (int x = std::max(0, dx - mx_); x < std::min(W, dx - mx_ + cw_); ++x) {
                if (!pieno_[riga + S(x - dx + mx_)]) continue;
                r[x] = a_lume(r[x], luce_li(x - dx, y - dy, trema), x, y);
            }
        }
    });
}

void Cabina::tavola(Pittore& p, const Velivolo& v, const Mani& mani, int dx, int dy) const {
    Tela& t = p.tela();
    // la luce: piena se il sole e alle spalle, scarsa se l'ala lo copre
    const V3 s = v.q.inversa(p.sole());
    const double chiaro = std::clamp(0.35 + 0.75 * -s.x + 0.35 * std::abs(s.y), 0.0, 1.0);
    std::array<int, 16> quanto{};
    for (int k = 0; k < 16; ++k) quanto[S(k)] = (chiaro < ret(k & 3, k >> 2) * 0.9 ? 1 : 0) + (chiaro < 0.25 && ret(k & 3, k >> 2) > 0.5 ? 1 : 0);
    const int xa = std::max(0, dx - mx_), xb = std::min(W, dx - mx_ + cw_);
    for (int y = std::max(0, 330 + dy); y < H; ++y) {
        const std::size_t riga = S(std::min(CH - 1, y - dy) * cw_);
        std::uint8_t* const r = t.riga(y);
        for (int x = xa; x < xb; ++x)
            if (const std::size_t i = riga + S(x - dx + mx_); pieno_[i]) r[x] = p.scuro(fondo_[i], quanto[S((y & 3) * 4 + (x & 3))]);
    }
    armi_.nel_cruscotto(p, v, dx, dy);
    const auto& m = v.motore;
    const double giri = m.giri * 60 / (2 * PI), scossa = 0.002 + 0.03 * m.batte + 0.01 * (1 - m.resa()), luce = 0.75 + 0.35 * chiaro;
    auto Q = [&](int k, int cx, int cy, int r, const Mostra& q, double val, double tr = 0) { quadrante(t, v, k, cx + dx, cy + dy, r, q, val, tr); };
    auto targhetta = [&](int x, int y, const char* q, std::uint8_t c = OCRA.in(8)) { piccole(t, x + dx, y + dy, q, c); };
    auto orologio = [&](int cx, int cy, int r) {   // l'ora vera del volo
        static const char* const ORE[]{"12", "3", "6", "9", nullptr};
        const double ora = 9.4 + v.tempo / 3600;
        Q(3, cx, cy, r, {false, 0, 360, 4, 3, ORE, nullptr, METALLO}, std::fmod(ora / 12, 1.0));
        if (v.quadro_rotto[3]) return;
        const double g = std::fmod(ora, 1.0) * 2 * PI;
        segmento(t, cx + dx, cy + dy, cx + dx + std::sin(g) * r * 0.78, cy + dy - std::cos(g) * r * 0.78, 0.8, 0.5, NERO.in(0));
    };
    std::vector<Capsula> f;
    const int nsb = static_cast<int>(v.serbatoi.size()), rub = std::clamp(v.comandi.rubinetto, 0, std::max(0, nsb - 1));
    const double livello = nsb ? v.serbatoi[0].kg / v.serbatoi[0].capienza : 0, aria = nsb ? v.serbatoi[0].aria : 0, corsa = v.comandi.pompa ? 13 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0;
    const V3 a = v.q.ruota({1, 0, 0});
    static const char* const GRADI_[]{"0", "", "50", "", "100"};
    if (gotha_) quadro_gotha(p, v, f, luce, dx, dy);
    else if (aeg_) quadro_aeg(p, v, f, luce, dx, dy);
    else if (grande_) quadro_trimotore(p, v, f, luce, dx, dy);
    else if (spad_) quadro_spad(p, v, f, luce, dx, dy);
    else if (sva_) quadro_sva(p, v, f, luce, dx, dy);
    else if (camel_) quadro_camel(p, v, f, luce, dx, dy);
    else if (nieuport_) quadro_nieuport(p, v, f, luce, dx, dy);
    else if (idro_ && austriaca_) biposto_ ? quadro_lohner(p, v, f, luce, dx, dy) : quadro_w18(p, v, f, luce, dx, dy);
    else if (!austriaca_) {
        static const char* const BENZ[]{"0", "", "40", "", "80"};
        static const char* const GIRI[]{"4", "6", "8", "10", "12", "14"};
        static const char* const QUOTA[]{"0", "1", "2", "3", "4", nullptr};
        static const char* const ARIA[]{"0", "1", "2", "3"};
        static const char* const GIRI6[]{"4", "6", "8", "10", "12", "14", "16"};
        // da sinistra: benzina, rubinetto, contagiri, altimetro, orologio [F17]
        if (pomilio_) quadro_pomilio(p, v, f, luce, dx, dy);
        else if (sia_) quadro_sia(p, v, f, luce, dx, dy);
        else if (sp3_) quadro_sp3(p, v, f, dx, dy);
        else if (voi_) quadro_voisin(p, v, f, luce, dx, dy);
        else if (idro_) quadro_m5(p, v, f, luce, dx, dy);
        else if (re8_) quadro_re8(p, v, f, luce, dx, dy);
        else if (bristol_) quadro_bristol(p, v, f, dx, dy);
        else if (biposto_) {           // da fianco a fianco: benzina, aria, giri, olio, quota, ora, acqua [S], coi quadranti di fabbrica italiana dell'Hanriot [F17, F20]
            Q(0, 262, 474, 25, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello * 0.94, 0.012);
            Q(1, 362, 476, 42, {true, -130, 130, 6, 2, GIRI6, "GIRI", OCRA}, (giri - 400) / 1200, scossa);
            Q(5, 480, 430, 21, {false, -120, 120, 3, 2, ARIA, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte);
            Q(2, 610, 476, 41, {false, 0, -360, 5, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 5000, 0.0, 0.995));
            orologio(706, 472, 22);
            Q(6, 776, 474, 25, {false, -130, 130, 4, 2, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004);
            targhetta(262, 509, "BENZINA"), targhetta(480, 460, "OLIO"), targhetta(706, 503, "ORE"), targhetta(776, 509, "ACQUA"), targhetta(706, 541, "BOMBE");
            levette(f, v, 706.0 + dx, 530.0 + dy, 16);
        } else {
        Q(0, 238, 474, 26, {false, -120, 120, 4, 2, BENZ, nullptr, OCRA}, livello * 0.94, 0.012);
        Q(1, 392, 482, 41, {true, -130, 130, 5, 4, GIRI, "GIRI", OCRA}, (giri - 400) / 1000, scossa);
        Q(2, 580, 482, 41, {false, 0, -360, 5, 10, QUOTA, nullptr, METALLO, true}, std::clamp(v.pos.z / 5000, 0.0, 0.995));   // l'altimetro italiano gira a rovescio [F20]
        orologio(680, 470, 22);
        targhetta(238, 509, "BENZINA"), targhetta(392, 532, "CONTAGIRI"), targhetta(580, 540, "ALTIMETRO");
        {   // rubinetto dei serbatoi: una chiavetta d'ottone su tre posizioni
            const int x = 312 + dx, y = 480 + dy;
            const double g = (!v.comandi.benzina ? 0.0 : rub == 0 ? -0.9 : 0.9);
            targhetta(290, 460, "PRI"), targhetta(335, 460, "RIS"), targhetta(312, 453, "CH");
            f.push_back({x + 0.0, y + 0.0, 9, x + 0.0, y + 0.0, 9, 0, OCRA, 0, 0.7}), f.push_back({x + 0.0, y + 0.0, 3.6, x + 19 * std::sin(g), y - 19 * std::cos(g), 2.6, 7, OCRA, 0.06, 0.8});
        }
        {   // il pulsatore: una campanella di vetro, l'olio ci batte dentro finche la pompa spinge
            const int x = 552 + dx, y = 422 + dy;
            const double batte = m.olio_p > 0.12 ? 0.5 + 0.5 * std::sin(m.pompa_fase * 2 * PI) : 0.0;
            for (int j = -11; j <= 9; ++j)
                for (int i = -8; i <= 8; ++i) {
                    const double e = j < 0 ? std::hypot(i, j * 0.8) : std::abs(i);
                    if (e > 8) continue;
                    const double pieno = 7.0 - (m.olio_p > 0.12 ? 4 + 9 * batte : 2.0);
                    std::uint8_t c = tono(GRIGIOAZZURRO, 0.45 + 0.05 * -i, x + i, y + j);
                    if (j > pieno) c = tono(CUOIO, 0.30 + 0.05 * -i + (j < pieno + 1.5 ? 0.35 : 0.0), x + i, y + j);
                    if (e > 7) c = GRIGIOAZZURRO.in(1);
                    if (i == -4 && j > -7 && j < 5) c = NUBE.in(11);
                    if (j > 6) c = tono(OCRA, 0.65 - 0.04 * i, x + i, y + j);
                    t.pixel(x + i, y + j, c);
                }
            targhetta(552, 434, "OLIO");
        }
        }
        if (!re8_ && !bristol_) bussola(t, v, 858 + dx, 520 + dy, 25);
        // il manometro dell'aria e la pompa a mano, in basso a sinistra: la pompa c'era [F22]; il posto è una stima [S], a portata della mano che non tiene la barra
        if (!re8_ && !bristol_) Q(4, 252, 604, 19, {false, -110, 110, 3, 2, ARIA, nullptr, OCRA}, aria / 0.30, 0.01), targhetta(252, 630, "ARIA");
        const double px = 180 + dx, py = 650 + dy;
        f.push_back({px, py + 22, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
        // le due manette, gas e aria, sul fianco sinistro [F22]
        const int x = 96 + dx, y = 520 + dy;
        f.push_back({x + 13.0, y + 12.0, 22, x + 13.0, y + 12.0, 22, -18, OCRA, -0.10, 0.5});
        targhetta(110, 548, re8_ || bristol_ ? "GAS  AIR" : "GAS  ARIA", BIANCO.in(6));
    } else {
        static const char* const GIRI[]{"0", "2", "4", "6", "8", "10", "12", "14", "16"};
        static const char* const QUOTA[]{"0", "1", "2", "3", "4", "5", "6", "7", "8"};
        static const char* const ATM[]{"0", "1", "2", "3", "4", "5"};
        static const char* const OEL[]{"0", "1", "2", "3"};
        static const char* const LIT[]{"0", "", "40", "", "80"};
        if (avi_) {                    // giri e quota ai due lati, l'ora in mezzo; il termometro dell'acqua è il più in vista dei piccoli, perché il motore scaldava [S]
            Q(1, CX - 108, 444, 40, {true, -150, 150, 8, 4, GIRI, "X100", METALLO}, giri / 1600, scossa), Q(2, CX + 108, 444, 40, {false, -160, 160, 8, 5, QUOTA, nullptr, METALLO}, v.pos.z / 8000);
            orologio(CX, 412, 20), Q(6, CX + 196, 458, 28, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), Q(0, CX + 262, 472, 19, {false, -120, 120, 4, 2, LIT, nullptr, METALLO}, livello, 0.01);
            Q(5, CX - 188, 456, 20, {false, -60, 60, 3, 2, OEL, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte), Q(4, CX - 246, 468, 20, {false, -130, 130, 5, 2, ATM, nullptr, OCRA}, aria / 0.50, 0.008);
            targhetta(CX + 108, 457, "KM", NERO.in(3));
            targhetta(CX - 188, 482, "OEL"), targhetta(CX - 246, 494, "LUFT"), targhetta(CX + 196, 492, "WASSER"), targhetta(CX + 262, 497, "BENZIN");
        } else if (phd_) quadro_phonix_due(p, v, f, luce, dx, dy);
        else if (phx_) quadro_phonix(p, v, f, luce, dx, dy);
        else if (phc_) quadro_phonix_c(p, v, f, luce, dx, dy);
        else if (dfw_) quadro_dfw(p, v, f, luce, dx, dy);
        else if (ufag_) {              // i due grandi in mezzo, l'ora sopra: posti e misure sono una stima [S]; i quadranti sono quelli dell'Albatros [F18]
            static const char* const GIRI9[]{"0", "2", "4", "6", "8", "10", "12", "14", "16", "18"};
            Q(1, 392, 446, 40, {true, -150, 150, 9, 4, GIRI9, "X100", METALLO}, giri / 1800, scossa), Q(2, 568, 446, 40, {false, -160, 160, 8, 5, QUOTA, nullptr, METALLO}, v.pos.z / 8000);
            orologio(CX, 418, 20), Q(4, 214, 462, 19, {false, -130, 130, 5, 2, ATM, nullptr, OCRA}, aria / 0.50, 0.008), Q(5, 272, 452, 19, {false, -60, 60, 3, 2, OEL, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte);
            Q(6, 676, 458, 25, {false, -130, 130, 4, 5, GRADI_, nullptr, OCRA}, m.acqua_t / 100, 0.004), Q(0, 742, 474, 20, {false, -120, 120, 4, 2, LIT, nullptr, METALLO}, livello, 0.01);
            targhetta(568, 459, "KM", NERO.in(3)), targhetta(214, 487, "LUFT"), targhetta(272, 477, "OEL"), targhetta(676, 488, "WASSER"), targhetta(742, 500, "BENZIN");
            targhetta(604, 512, "BOMBEN"), levette(f, v, 604.0 + dx, 501.0 + dy, 17);
            // la mitragliatrice è sepolta in basso a sinistra, fuori vista: sulla tavola arriva la maniglia che tira l'otturatore, col suo cavo [S]
            const double tira = !v.armi.empty() && v.armi[0].inceppata && v.armi[0].mani > 0 ? 12 * std::abs(std::sin(v.tempo * 6)) : 0, lx = 334.0 + dx, ly = 494.0 + dy + tira;
            targhetta(334, 514, "M.G."), f.push_back({lx, 486.0 + dy, 5.5, lx, 486.0 + dy, 5.5, 0, METALLO, -0.14, 0.5}), f.push_back({lx, 486.0 + dy, 1.6, lx, ly + 4, 1.6, 4, METALLO, 0.10, 0.8}), f.push_back({lx - 9, ly + 5, 3.4, lx + 9, ly + 5, 3.4, 8, LEGNO, 0.04, 0.6});
        } else if (biposto_) {         // sulla tavola di betulla: aria, olio, quota, giri, ora, acqua, benzina [S], coi quadranti dell'Albatros [F18]
            Q(4, 204, 456, 19, {false, -130, 130, 5, 2, ATM, nullptr, OCRA}, aria / 0.50, 0.008), Q(5, 262, 448, 19, {false, -60, 60, 3, 2, OEL, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte);
            Q(2, 350, 458, 37, {false, -160, 160, 8, 5, QUOTA, nullptr, METALLO}, v.pos.z / 8000), Q(1, CX, 424, 38, {true, -150, 150, 8, 4, GIRI, "X100", METALLO}, giri / 1600, scossa);
            orologio(604, 452, 22), Q(6, 676, 462, 24, {false, -130, 130, 4, 2, GRADI_, nullptr, METALLO}, m.acqua_t / 100, 0.004), Q(0, 742, 474, 20, {false, -120, 120, 4, 2, LIT, nullptr, METALLO}, livello, 0.01);
            targhetta(350, 470, "KM", NERO.in(3)), targhetta(204, 481, "LUFT", NERO.in(1)), targhetta(262, 473, "OEL", NERO.in(1)), targhetta(604, 480, "UHR", NERO.in(1)), targhetta(676, 492, "WASSER", NERO.in(1)), targhetta(742, 500, "BENZIN", NERO.in(1));
            targhetta(604, 513, "BOMBEN", NERO.in(1)), levette(f, v, 604.0 + dx, 501.0 + dy, 13);
        } else {
        // [F18]: benzina appesa in alto al centro, altimetro a sinistra, contagiri a destra, ai due lati delle armi
        Q(0, CX, 393, 21, {false, -120, 120, 4, 2, LIT, nullptr, METALLO}, livello, 0.01);
        f.push_back({CX - 40.0 + dx, 374.0 + dy, 4, CX + 40.0 + dx, 374.0 + dy, 4, 2, METALLO, 0.05, 0.6});
        plastica(p, f, luce), f.clear();
        Q(2, CX - 236, 474, 45, {false, -160, 160, 8, 5, QUOTA, nullptr, METALLO}, v.pos.z / 8000);
        Q(1, CX + 236, 474, 45, {false, -150, 150, 8, 4, GIRI, "X100", METALLO}, giri / 1600, scossa);
        targhetta(CX - 236, 487, "HOEHE", NERO.in(3)), targhetta(CX - 236, 494, "KM", NERO.in(3));
        orologio(CX + 324, 486, 17);
        {   // la lampadina di cabina, spenta di giorno
            const double x = CX - 306.0 + dx, y = 476.0 + dy;
            f.push_back({x, y - 6, 11, x + 5, y + 10, 8, 4, METALLO, 0.0, 0.8}), f.push_back({x + 6, y + 15, 6, x + 6, y + 15, 6, 8, NUBE, -0.15, 0.6});
        }
        // il pannello di sinistra
        Q(5, CX - 420, 526, 18, {false, -60, 60, 3, 2, OEL, nullptr, OCRA}, m.olio_p / 3.0, 0.02 + 0.05 * m.batte);
        Q(4, CX - 370, 526, 18, {false, -130, 130, 5, 2, ATM, nullptr, OCRA}, aria / 0.50, 0.008);
        targhetta(CX - 420, 549, "OEL", BIANCO.in(5)), targhetta(CX - 370, 549, "LUFT", BIANCO.in(5));
        }
        const bool aperta = v.comandi.benzina;
        rubinetto(p, CX - 304 + dx, 562 + dy, 30, "BENZIN", {"FUELL", "HPT", "ZU", "FALLB", nullptr}, !aperta ? 6 : rub == 0 ? 4 : 8);
        rubinetto(p, CX - 304 + dx, 662 + dy, 30, "DRUCK", {nullptr, "MOTOR", "ZU", "HAND", "AUS"}, !aperta || rub ? 6 : v.comandi.pompa ? 8 : 4);
        for (int k = 0; k < 2 && !biposto_ && !phx_; ++k) {  // i rubinetti del manometro d'olio e d'aria
            const double x = CX - 425.0 + 52 * k + dx, y = 580.0 + dy;
            targhetta(CX - 412 + 52 * k, 578, "AUF", NERO.in(1)), targhetta(CX - 412 + 52 * k, 588, "ZU", NERO.in(1));
            f.push_back({x, y, 5, x, y, 5, 4, OCRA, 0.05, 0.8}), f.push_back({x, y, 2.6, x - 3, y + 26, 2.2, 6, OCRA, 0.0, 0.7});
        }
        if (!biposto_) {   // l'inclinometro: liquido nero e aria chiara, e il tubo del beccheggio
            const int x = CX + 254 + dx, y = 560 + dy, R = 21;
            const double pende = std::clamp(-v.beta * 1.6, -0.8, 0.8);
            for (int j = -R - 3; j <= R + 3; ++j)
                for (int i = -R - 3; i <= R + 3; ++i) {
                    const double e = std::hypot(i, j);
                    if (e > R + 3.5 || x + i < 0 || y + j < 0 || x + i >= W || y + j >= H) continue;
                    t.pixel(x + i, y + j, e > R ? tono(METALLO, 0.6 - 0.018 * (i + j), x + i, y + j) : j > i * std::tan(pende) ? tono(NERO, 0.16, x + i, y + j) : tono(BIANCO, 0.85 - 0.006 * (i + j), x + i, y + j));
                }
            const double bec = std::clamp(std::asin(std::clamp(a.z, -1.0, 1.0)) / 0.7, -1.0, 1.0);
            const int tx = CX + 432 + dx;
            for (int j = -46; j <= 46; ++j)
                for (int i = -5; i <= 5; ++i) {
                    const int X = tx + i + static_cast<int>(10 * (1 - (j / 46.0) * (j / 46.0))), Y = 624 + j + dy;
                    if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                    t.pixel(X, Y, std::abs(i) == 5 ? METALLO.in(4) : i == -2 ? NUBE.in(11) : j > -bec * 40 ? tono(ROSSO, 0.45 - 0.05 * i, X, Y) : tono(GRIGIOAZZURRO, 0.60, X, Y));
                }
        }
        {   // chiave dei magneti Bosch, manovella d'avviamento, settore di gas e anticipo sulla parete destra
            const double x = CX + 326.0 + dx, y = 560.0 + dy, g = v.comandi.contatto ? (m.magneti[0] && m.magneti[1] ? 0.9 : m.magneti[0] ? -0.3 : 0.3) : -0.9;
            targhetta(CX + 308, 540, "0"), targhetta(CX + 319, 535, "1"), targhetta(CX + 333, 535, "2"), targhetta(CX + 346, 540, "M"), targhetta(CX + 326, 580, "BOSCH");
            f.push_back({x, y, 13, x, y, 13, 0, NERO, 0.10, 0.5}), f.push_back({x - 10 * std::sin(g), y + 10 * std::cos(g), 3, x + 15 * std::sin(g), y - 15 * std::cos(g), 3, 11, METALLO, 0.05, 0.9});
            const double ax = CX + 322.0 + dx, ay = 632.0 + dy;
            f.push_back({ax, ay, 17, ax, ay, 17, 0, NERO, 0.06, 0.5}), f.push_back({ax, ay, 4, ax + 16, ay + 18, 3.4, 15, METALLO, 0.0, 0.8}), f.push_back({ax + 16, ay + 18, 5.5, ax + 16, ay + 18, 5.5, 17, LEGNO, 0.05, 0.5});
            const double gx = CX + 384.0 + dx, gy = 640.0 + dy;
            for (int k = 1; k < 2; ++k) {      // l'anticipo; la leva del gas la muove la mano, e sta con lei
                const double q = 0.85 - 1.30 * 0.8, L = 70;
                f.push_back({gx + 8.0 * k, gy, 4, gx + 8.0 * k - L * std::sin(q), gy - L * std::cos(q), 3, 6.0 + k, METALLO, -0.05, 0.7}), f.push_back({gx + 8.0 * k - L * std::sin(q), gy - L * std::cos(q), 6.0, gx + 8.0 * k - L * std::sin(q), gy - L * std::cos(q), 6.0, 12, OCRA, 0.12, 0.8});
            }
            targhetta(CX + 386, 676, "GAS  ZUENDUNG", BIANCO.in(5));
        }
        const double px = CX + 232.0 + dx, py = 650.0 + dy;       // la pompa a mano
        f.push_back({px, py + 26, 12, px, py - 14, 12, 0, OCRA, -0.06, 0.7}), f.push_back({px, py - 14, 3, px, py - 34 - corsa, 3, 2, METALLO, 0.1, 0.9}), f.push_back({px - 12, py - 36 - corsa, 4.8, px + 12, py - 36 - corsa, 4.8, 6, LEGNO, 0.05, 0.4});
        const double g = misto(0.7, -0.6, v.comandi.persiana), kx = CX - 236.0 + dx, ky = 640.0 + dy;   // le persiane del radiatore
        f.push_back({kx, ky + 10, 4, kx - 40 * std::sin(g), ky - 40 * std::cos(g), 3, 3, METALLO, -0.05, 0.7}), f.push_back({kx - 40 * std::sin(g), ky - 40 * std::cos(g), 7, kx - 40 * std::sin(g), ky - 40 * std::cos(g), 7, 7, LEGNO, 0.05, 0.6});
        targhetta(CX - 236, 658, "KUEHLER", BIANCO.in(5));
        plastica(p, f, luce), f.clear();
        bussola(t, v, CX + 266 + dx, 800 + dy, 38);
    }
    for (const auto& [q, w] : v.fori_quadro) {   // i fori: legno sfibrato sull'Hanriot, cuoio e lamiera sull'Albatros
        const int x = CX - static_cast<int>((q - yp_) * 940) + dx, y = 474 - static_cast<int>((w - 0.36) * 640) + dy;
        for (int j = -7; j <= 7; ++j)
            for (int i = -9; i <= 9; ++i) {
                const double e = std::hypot(i * 0.8, j) / (0.75 + 0.6 * trama(i * 0.4 + x, j * 0.4 + y, 17, 2));
                if (e < 6.5 && x + i >= 0 && x + i < W && y + j >= 0 && y + j < H) t.pixel(x + i, y + j, e < 3 ? NERO.in(0) : grande_ && !aeg_ && !gotha_ ? METALLO.in(i + j > 0 ? 4 : 10) : (austriaca_ && !biposto_ && !phx_ ? CUOIO : LEGNO).in((austriaca_ && !biposto_ && !phx_ ? 6 : 9) - (i + j > 0 ? 3 : 0)));
            }
    }
    plastica(p, f, luce);
    for (int k = 0; k < std::min(2, static_cast<int>(v.armi.size())); ++k)
        if (const auto& w = v.armi[S(k)]; !w.mobile) corpo_.pomello[S(k)] = armi_.manovella(v, k, w.inceppata && w.mani > 0 ? std::abs(std::sin(v.tempo * 6)) : 0.0);
    if (ferite_viste > 0 && !v.pilota.lesioni.empty()) {      // il sangue di chi vola, schizzato e gocciolato sul quadro: scende un poco, poi secca
        double tanto = 0;
        for (const auto& l : v.pilota.lesioni) tanto += static_cast<double>(l.versati) * (l.membro <= Membro::avambraccio || l.membro == Membro::mano ? 1.0 : 0.25);
        const int quante = static_cast<int>(std::min(70.0, 90 * tanto));
        for (int k = 0; k < quante; ++k) {
            const double qa = grana(k, v.numero, 701), qb = grana(k, v.numero, 702), qc = grana(k, v.numero, 703), R = 0.8 + 2.6 * qc * qc * qc;
            const int x0 = CX + static_cast<int>(620 * (qa - 0.5) * (0.4 + qb)), y0 = 420 + static_cast<int>(230 * qb), cola = qc > 0.72 ? static_cast<int>(26 * (qc - 0.7) * 3 * qa) : 0;
            for (int j = -4; j <= cola + 4; ++j)
                for (int i = -4; i <= 4; ++i) {
                    const double d = std::hypot(i, j > 0 ? std::max(0, j - cola) : j), r = j > 0 && j < cola ? 0.55 * R : R;
                    const int X = x0 + i + dx, Y = y0 + j + dy, px = x0 + i + mx_, py = y0 + j;
                    if (d > r || X < 0 || Y < 0 || X >= W || Y >= H || px < 0 || px >= cw_ || py < 0 || py >= CH || !pieno_[S(py * cw_ + px)]) continue;
                    t.pixel(X, Y, tono(ROSSO, (i + j < 0 && R > 2 ? 0.26 : 0.15) * (0.7 + 0.6 * chiaro), X, Y));
                }
        }
    }
    if (!senza_corpo_) corpo_.disegna(p, v, mani, dx, dy, chiaro, pieno_, mx_, cw_, CH);   // barra, manette, pedaliera e chi le tiene: tutto in tre dimensioni
}

void Cabina::mirino(Pittore& p, const Velivolo& v) const {
    if (v.armi.empty() || grande_ || sp3_ || voi_ || idro_ || armi_.con_anello()) return;       // chi guida un Caproni o un SP.3 non ha armi; dove l'anello è un pezzo vero lo disegna chi disegna l'arma
    // anello e tacca. Il raggio è l'anticipo su un bersaglio che attraversa a 160 km/h: si legge, non si indovina
    Tela& t = p.tela();
    const auto& o = p.occhio();
    double X, Y, Z;
    if (!o.proietta(o.pos + v.q.ruota({10, 0, 0}), X, Y, Z)) return;       // l'arma guarda avanti anche quando chi vola guarda altrove
    const double r = o.f * 44.4 / v0_;
    const int cx = static_cast<int>(std::lround(X)), cy = static_cast<int>(std::lround(Y)) - 2;
    if (cx < -r - 80 || cx > W + r + 80 || cy < -r - 140 || cy > H + r) return;
    if (camel_) return aldis(p, cx, cy, r);
    for (int j = -static_cast<int>(r) - 2; j <= r + 2; ++j)
        for (int i = -static_cast<int>(r) - 2; i <= r + 2; ++i) {
            const double d = std::hypot(i, j);
            const bool filo = std::abs(d - r) < 1.1 || (std::abs(d - r * 0.33) < 0.6) || ((i == 0 || j == 0) && d > r * 0.33 && d < r);
            if (!filo || cx + i < 0 || cy + j < 0 || cx + i >= W || cy + j >= H) continue;
            t.pixel(cx + i, cy + j, std::abs(d - r) < 1.1 && -i - j > 0 ? METALLO.in(6) : METALLO.in(2));
        }
    for (int y = cy + static_cast<int>(r); y < cy + 86; ++y) t.pixel(cx, y, METALLO.in(2)), t.pixel(cx + 1, y, METALLO.in(4));   // lo stelo
    segmento(t, cx, cy, cx, cy, 1.4, 1.4, OCRA.in(7));
}

namespace {
bool gela(const Pittore& p, const Velivolo& v) { return p.cielo && p.cielo->nevica && p.cielo->gradi(v.pos.z) < 0.8; }
// una goccia: rovescia quello che le sta dietro, con un orlo chiaro
void goccia(Tela& t, const std::vector<std::uint8_t>& dietro, double x, double y, double r) {
    for (int j = static_cast<int>(-r - 1); j <= r + 1; ++j)
        for (int i = static_cast<int>(-r - 1); i <= r + 1; ++i) {
            const double d = std::hypot(i, j * 0.86);
            const int X = static_cast<int>(x) + i, Y = static_cast<int>(y) + j;
            if (d > r || X < 0 || Y < 0 || X >= W || Y >= H) continue;
            const int xs = std::clamp(X - static_cast<int>(2.6 * i), 0, W - 1), ys = std::clamp(Y - static_cast<int>(3.4 * j), 0, H - 1);
            std::uint8_t c = dietro[S(ys * W + xs)];
            if (r > 2 && d > r - 1.1) c = i + j < 0 ? NUBE.in(10) : GRIGIOAZZURRO.in(2);
            t.pixel(X, Y, c);
        }
}
}  // namespace

void Cabina::copri(Pittore& p, const Velivolo& v, int dx, int dy) const {
    // un margine sotto l'orlo resta dipinto: il disegno dei bordi guarda i vicini, le gocce riflettono un po' più in là
    const int margine = v.sporco.vetro_acqua > 0.015 || v.sporco.lenti_acqua > 0.02 ? 64 : 4;
    const int xa = std::max(0, dx - mx_), xb = std::min(W, dx - mx_ + cw_), cima = std::max(0, 330 + dy);
    a_fette(std::max(0, H - cima - margine), 24, [&](int da, int a) {
        for (int y = cima + margine + da; y < cima + margine + a; ++y) {
            const std::uint8_t* const qui = pieno_.data() + S(std::min(CH - 1, y - dy) * cw_) + (mx_ - dx), * const su = pieno_.data() + S(std::min(CH - 1, y - margine - dy) * cw_) + (mx_ - dx);
            for (int x = xa; x < xb; ++x)
                if (qui[x] && su[x]) p.prof(x, y) = Pittore::COPERTO;
        }
    });
}

void Cabina::parabrezza(Pittore& p, const Velivolo& v) const {
    const auto& s = v.sporco;
    if (grande_) return;               // qui il parabrezza non c'è
    if (s.vetro_olio < 0.01 && s.vetro_acqua < 0.02) return;
    Tela& t = p.tela();
    const auto& o = p.occhio();
    static thread_local std::vector<std::uint8_t> dietro;
    dietro.assign(t.riga(0), t.riga(0) + W * H);
    const double xb = v.scheda().fusoliera.x_abitacolo + (spad13_ ? -0.06 : 0.02), zv = (spad_ ? 0.60 : 0.58) + v.scheda().fusoliera.z_pilota, hv = spad_ ? 0.24 : 0.20;
    const V3 oc = v.in_progetto(o.pos), n = unita(V3{0.20, 0, 0.10}), base{xb, 0, zv};   // il piano della celluloide, inclinato
    auto vetro = [&](int x, int y, double& u, double& k) {
        const V3 d = v.q.inversa(o.q.ruota({1, (o.cx - x - 0.5) / o.f, (o.cy - y - 0.5) / o.f}));
        const double den = punto(d, n);
        if (std::abs(den) < 1e-6) return false;
        const V3 P = oc + d * (punto(base - oc, n) / den);
        u = P.y / 0.17, k = (P.z - zv) / hv;
        return std::abs(u) < 0.97 && k > 0.02 && k < 0.96 && punto(base - oc, n) / den > 0;
    };
    a_fette(H, 14, [&](int da, int a) {
        double u, k;
        for (int y = da; y < a; ++y)
            for (int x = 0; x < W; ++x) {
                if (p.prof(x, y) == Pittore::COPERTO || !vetro(x, y, u, k)) continue;
                std::uint8_t& c = *(t.riga(y) + x);
                const double olio = s.vetro_olio, n1 = 0.55 * trama(u * 5.5 + 3, k * 0.9 - v.tempo * 0.01, 401, 3) + 0.45 * trama(u * 19, k * 3.5, 403, 3), soglia = 0.86 - 0.50 * olio;
                if (olio > 0.01 && n1 > soglia) {   // rivoli spinti in su dalla corrente
                    const double e = (n1 - soglia) / 0.10;
                    if (e > ret(x, y)) c = e < 0.8 ? tono(CUOIO, 0.42, x, y) : tono(CUOIO, 0.16 + 0.18 * trama(u * 40, k * 40, 405, 2), x, y);
                } else if (ret(x, y) < 0.55 * olio) c = p.scuro(c, 1);   // il velo
            }
    });
    if (s.vetro_acqua > 0.02 && gela(p, v)) {        // la neve s'attacca: una crosta che cresce dagli orli, e i fiocchi schiacciati qua e là
        a_fette(H, 14, [&](int da, int a) {
            double u, k;
            for (int y = da; y < a; ++y)
                for (int x = 0; x < W; ++x) {
                    if (p.prof(x, y) == Pittore::COPERTO || !vetro(x, y, u, k)) continue;
                    const double orlo = std::min({k, 1.15 * (1 - k), 0.9 * (1 - std::abs(u))}), g = 0.6 * trama(u * 6 + 9, k * 5, 417, 3) + 0.4 * trama(u * 31, k * 27, 418, 2);
                    const double e = (s.vetro_acqua * (0.45 + 0.8 * g) - orlo) / 0.08, f = (trama_fitta(u * 24, k * 22, 419) - 0.86 + 0.34 * s.vetro_acqua) / 0.05;
                    if (const double m = std::max(e, f); m > ret(x, y)) *(t.riga(y) + x) = NUBE.in(static_cast<int>(NUBE.gradini * (0.62 + 0.30 * g + 0.10 * std::min(1.0, m)) + ret(x + 1, y) - 0.5));
                }
        });
    } else if (s.vetro_acqua > 0.02)   // gocce che risalgono il vetro
        for (int j = 0; j < 11; ++j)
            for (int i = 0; i < 22; ++i) {
                const double g = grana(i, j, 411);
                if (g > s.vetro_acqua * 1.1) continue;
                const double vita = std::fmod(v.tempo * (0.10 + 0.25 * grana(i, j, 412)) + grana(i, j, 413), 1.0), uu = (i + grana(i, j, 414)) / 11.0 - 1, kk = (j + grana(i, j, 415)) / 11.0 + 0.12 * vita;
                if (std::abs(uu) > 0.94 || kk > 0.93 || kk < 0.05) continue;
                const V3 P = v.in_mondo({xb - 0.10 * kk, uu * 0.17, zv + hv * kk});
                double X, Y, Z;
                if (o.proietta(P, X, Y, Z)) goccia(t, dietro, X, Y, (1.6 + 4.2 * grana(i, j, 416)) * std::min(1.0, 4 * vita));
            }
}

void Cabina::occhiali(Pittore& p, const Velivolo& v, bool dietro_) const {
    Sporco s = v.sporco;
    if (dietro_) s.lenti_olio *= 0.45, s.lenti_acqua = std::min(1.0, 1.3 * s.lenti_acqua), s.pulisce = 0, s.guanto = 0;     // dietro arriva meno olio, ma non c'è parabrezza [S]
    Tela& t = p.tela();
    const auto& u = dietro_ ? v.osservatore : v.pilota;
    // prima il corpo: chi perde sangue o è schiacciato dai g vede il mondo restringersi
    const double cala = std::clamp((u.vivo ? 1.25 * (1 - u.coscienza) : 1.0) + 0.75 * liscio(4.6, 7.5, v.carico), 0.0, 1.0);
    if (!dietro_) corpo_.rimetti(t);
    static thread_local std::vector<std::uint8_t> dietro;
    const double olio = s.lenti_olio, acqua = s.lenti_acqua, giro = s.pulisce > 0 ? 1 - s.pulisce / 1.3 : -1.0;
    const double gx = -50 + 1060 * (CorpoInCabina::strofina(s.pulisce) - 170) / 720, resta = 0.12 + 0.55 * s.guanto;
    const bool gelo = gela(p, v);
    if (olio > 0.015 || acqua > 0.03) {
        dietro.assign(t.riga(0), t.riga(0) + W * H);
        for (int j = 0; j < 9; ++j)
            for (int i = 0; i < 15; ++i) {
                const double x = (i + grana(i, j, 501)) * 68 - 20, y = (j + grana(i, j, 502)) * 66 - 20, g = grana(i, j, 503), k = giro >= 0 && x < gx ? resta : 1.0;
                if (g < olio * k * 1.25) {   // schizzi d'olio, vicini all'occhio e quindi sfocati
                    const double r = (7 + 34 * grana(i, j, 504) * std::min(1.0, 0.4 + olio)) * (0.6 + 0.4 * std::min(1.0, (olio * k * 1.25 - g) * 5));
                    for (int b = static_cast<int>(-r * 1.4); b <= r * 1.4; ++b)
                        for (int a = static_cast<int>(-r * 1.2); a <= r * 1.2; ++a) {
                            const int X = static_cast<int>(x) + a, Y = static_cast<int>(y) + b;
                            if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                            const double d = std::hypot(a, b * (b > 0 ? 0.72 : 1.0)) / r / (0.75 + 0.5 * trama(a * 0.05 + i, b * 0.05 + j, 505, 2)), e = 1.7 * (1 - d);
                            if (e <= ret(X, Y)) continue;
                            std::uint8_t& c = *(t.riga(Y) + X);
                            c = e < 0.75 ? p.scuro(c, 2) : tono(CUOIO, 0.10 + 0.16 * trama(X * 0.04, Y * 0.04, 506, 2) + (a < -r * 0.2 && b < -r * 0.3 && d < 0.6 ? 0.16 : 0.0), X, Y);
                        }
                }
                if (grana(i, j, 507) < acqua * k * (gelo ? 0.22 : 0.55)) goccia(t, dietro, x + 30 * grana(i, j, 508), y, (4 + 13 * grana(i, j, 509)) * (gelo ? 0.5 : 1.0));   // sulle lenti, col fiato caldo, il fiocco si scioglie
            }
    }
    if (s.guanto > 0.05 && olio < 0.9)   // la strisciata unta che il guanto lascia
        a_fette(H, 14, [&](int da, int a) {
            for (int y = da; y < a; ++y)
                for (int x = 0; x < W; ++x)
                    if (ret(x, y) < 0.55 && trama(x * 0.0035 + y * 0.0012, y * 0.055 - x * 0.006, 511, 3) > 0.70 - 0.16 * s.guanto) *(t.riga(y) + x) = p.scuro(*(t.riga(y) + x), 1);
        });
    // la montatura: due lenti, e il buio negli angoli
    const double q0 = 1.25 - 1.45 * cala, q02 = cala <= 0.02 ? 1e9 : q0 > 0 ? q0 * q0 : -1.0;     // dentro questi due ovali non c'è niente da scurire
    a_fette(H, 14, [&](int da, int fino) {
        for (int y = da; y < fino; ++y) {
            std::uint8_t* const r = t.riga(y);
            const double b = (y - 262) / 335.0, b2 = b * b, e = (y - 270) / 330.0, e2 = e * e;
            for (int x = 0; x < W; ++x) {
                const double a = std::max(0.0, (std::abs(x - CX) - 190) / 395.0), f = (x - CX) / 560.0, d2 = a * a + b2, qq = f * f + e2;
                if (d2 <= 0.86 * 0.86 && qq <= q02) continue;
                const double buio = std::max(liscio(0.86, 1.04, std::sqrt(d2)) * 2.6, cala > 0.02 ? 3.4 * liscio(q0, 1.75 - 1.30 * cala, std::sqrt(qq)) : 0.0);
                const int k = static_cast<int>(buio + ret(x, y));
                if (k > 0) r[x] = k >= 3 ? NERO.in(0) : p.scuro(r[x], k);
            }
        }
    });
}

}  // namespace kots
