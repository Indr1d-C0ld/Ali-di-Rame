// I segni dei colpi, uno per uno: ogni materiale si rompe a modo suo. La tela si apre in un tondo sfilacciato o in un'asola a brani che sbattono,
// il legno mostra lo sfibrato chiaro, la lamiera si imbutisce e perde la vernice, chi rimbalza lascia una riga lucida. Sopra, l'olio che cola.

#include <algorithm>

#include "ferite.hpp"
#include "grafica/rumore.hpp"

namespace kots {

namespace {
using namespace rampa;
bool piana(Mat m) { return m == Mat::ala_sopra || m == Mat::ala_sotto || m == Mat::coda || m == Mat::timone; }
bool tesa(Mat m, bool compensato) { return piana(m) || (m == Mat::fusoliera && !compensato); }
bool lamiera(Mat m) { return m == Mat::cofano || m == Mat::metallo || m == Mat::ogiva || m == Mat::cilindro || m == Mat::arma || m == Mat::radiatore || m == Mat::persiana; }
}  // namespace

bool ferite(const Parte& p, Mat m, V3 P, double mpp, double tempo, bool compensato, Tinta& c) {
    if (p.fori.empty()) return true;
    const V3 lo = P - p.cg;
    const double lu = punto(lo, p.ax), lv = punto(lo, p.ay), lw = punto(lo, p.az);
    const bool piatto = piana(m), ala = m == Mat::ala_sopra || m == Mat::ala_sotto, tela = tesa(m, compensato), ferro = lamiera(m);
    for (std::size_t i = 0; i < p.fori.size(); ++i) {
        const Foro& h = p.fori[i];
        const double vero = static_cast<double>(h.r) * 1.35, r = std::max(vero, 0.52 * mpp);
        if (vero < 0.16 * mpp) continue;                                  // troppo lontano: non si vede
        const double du = lu - static_cast<double>(h.u) * p.semi.x, dv = lv - static_cast<double>(h.v) * p.semi.y, dw = piatto ? 0.0 : lw - static_cast<double>(h.w) * p.semi.z;
        const double lungo = std::min(7.0, static_cast<double>(h.lungo)), largo = r * (lungo + 2.6);
        if (std::abs(du) > largo || std::abs(dv) > largo || std::abs(dw) > largo) continue;
        if (ala && h.sopra != (m == Mat::ala_sopra) && h.segno != Segno::strappo && h.segno != Segno::bruciatura) continue;
        double a, b;                                                      // lungo e traverso rispetto alla corsa
        if (piatto) {
            const double cg = std::cos(static_cast<double>(h.giro)), sg = std::sin(static_cast<double>(h.giro));
            a = du * cg + dv * sg, b = -du * sg + dv * cg;
        } else a = du, b = std::copysign(std::hypot(dv, dw), dw + 0.4 * dv);
        const std::uint32_t seme = static_cast<std::uint32_t>(i) * 31u + 5u;
        const double x = a / (r * std::max(1.0, lungo)), y = b / r, d = std::hypot(x, y), angolo = std::atan2(y, x);
        const double morde = 1 + 0.75 * (trama(std::cos(angolo) * 2.3 + 9, std::sin(angolo) * 2.3 + 9, seme, 3) - 0.5);   // il bordo non è mai un cerchio
        switch (h.segno) {
            case Segno::foro:
                if (d < 1) {
                    if (tela && r > 2.2 * mpp && d < 0.8) return false;   // da vicino si vede attraverso
                    c.r = NERO, c.alb = ferro ? -0.12 : -0.22, c.lucido = 0, c.passa = 0;
                } else if (d < (ferro ? 1.9 : 1.55) && mpp < 0.022) {
                    if (ferro) c.r = METALLO, c.lucido = 0.6, c.alb = 0.34 * (y > 0 ? 1.0 : -0.7);   // labbro ripiegato, vernice saltata
                    else if (tela) c.alb += 0.16;                          // sfilacciato
                    else c.r = LEGNO, c.alb = 0.30;                       // compensato: l'anello chiaro del legno vivo
                }
                break;
            case Segno::strappo: {
                const double q = d / morde;
                if (q < 1) {
                    if (r > 1.6 * mpp) return false;
                    c.r = NERO, c.alb = -0.22, c.passa = 0;
                } else if (q < 1.28) c.r = TELA, c.alb = 0.20;            // il rovescio crudo della tela, sul labbro
                else if (piatto && du < 0 && du > -r * 2.5 && std::abs(dv) < r * 0.55 && r > mpp) {   // un brano che sbatte nel vento
                    const double onda = std::sin(tempo * 47 + static_cast<double>(seme) + du / r * 4);
                    if (std::abs(dv - 0.18 * r * onda) < r * (0.42 + 0.14 * du / r)) c.r = TELA, c.alb = 0.10 + 0.22 * onda;
                }
                break;
            }
            case Segno::scheggia: {
                const double fibra = piatto ? dv : a, trav = piatto ? du : b, e = std::hypot(fibra / (2.1 * r), trav / r) / morde;   // lo sfibrato corre con la venatura
                if (std::hypot(du, dv, dw) < 0.42 * r) c.r = NERO, c.alb = -0.20, c.lucido = 0;
                else if (e < 1) c.r = LEGNO, c.lucido = 0, c.passa = 0, c.alb = 0.26 + (std::remainder(trav + 0.2 * fibra, std::max(0.006, 1.6 * mpp)) > 0 ? 0.12 : -0.16);
                break;
            }
            case Segno::ammacco:
                if (d < 0.40) c.r = METALLO, c.lucido = 0.7, c.alb = 0.18;
                else if (d < 1.5) c.alb += 0.34 * (y > 0 ? -1.0 : 0.8) * (1.5 - d);   // conca: ombra sopra, luce sotto
                break;
            case Segno::striscio: {
                const double e = std::abs(b) / (0.35 * r);
                if (e < 1 && std::abs(a) < 2.4 * r) c.r = METALLO, c.lucido = 0.8, c.alb = 0.28 * (1 - std::abs(a) / (3 * r));
                break;
            }
            case Segno::bruciatura: {
                const double q = d / morde;
                if (q < 0.62) {
                    if (r > 1.6 * mpp) return false;
                    c.r = NERO, c.alb = -0.25;
                } else if (q < 0.95) c.r = NERO, c.alb = 0.04, c.lucido = 0;
                else if (q < 2.0) c.alb -= 0.30 * (2.0 - q);
                break;
            }
        }
    }
    return true;
}

void unto(double k, V3 P, V3 N, double mpp, double bagnato, Tinta& c) {
    if (k > 0.02) {   // rivoli stirati all'indietro, più fitti dove l'olio batte; sotto, un velo
        const double giro = std::abs(N.z) > 0.7 ? P.y : P.z + 0.6 * P.y;
        const double rivo = 0.65 * trama(giro * 13, P.x * 0.55, 611, 3) + 0.35 * trama(giro * 34, P.x * 1.3, 613, 2), soglia = 0.80 - 0.42 * k;
        c.alb -= 0.12 * k, c.lucido = std::max(c.lucido, 0.45 * k), c.passa *= 1 - k;
        if (rivo > soglia) {
            const double fondo = liscio(soglia, soglia + 0.14, rivo);
            if (fondo > 0.60 && mpp < 0.05) c.r = CUOIO, c.alb = -0.20 - 0.08 * k + 0.10 * (trama(giro * 60, P.x * 4, 617, 2) - 0.5), c.lucido = 0.8;
            else c.alb -= 0.20 * fondo;
        }
    }
    if (bagnato > 0.05) c.alb -= 0.13 * bagnato, c.lucido = std::max(c.lucido, 0.40 * bagnato), c.passa *= 1 - 0.5 * bagnato;
}

// Dal bordo dell'abitacolo il vento lo tira all'indietro in fili; da fermi scende dritto. Fresco è rosso scuro e lucido, in un quarto d'ora è bruno [S sui tempi]
void sangue_fuori(const Velivolo& v, V3 P, V3 N, double mpp, Tinta& c) {
    const auto& s = v.scheda();
    for (int k = 0; k < Velivolo::POSTI; ++k) {
        const Pilota& u = v.uomo(k);
        if (!u.presente || u.colato < 0.002) continue;
        double x = s.fusoliera.x_abitacolo - 0.30, y = (k ? -1 : 1) * s.fusoliera.y_pilota;
        if (k == 1 && s.fusoliera.x_osservatore != 0) x = s.fusoliera.x_osservatore - 0.25, y = s.fusoliera.y_osservatore;
        for (const auto& q : s.uomini) if (q.posto == k) x = q.x - 0.25, y = 0;
        const double tanto = std::sqrt(u.colato), dietro = x - P.x, w = u.nel_vento, giro = std::abs(N.z) > 0.7 ? P.y : P.z * (P.y > 0 ? 1.0 : -1.0) + 0.6 * P.y;
        const auto se = static_cast<std::uint32_t>(701 + 13 * k + v.numero % 97);
        const double lato = s.fusoliera.y_pilota > 0.05 && P.y * y < 0 ? 0.5 : 1.0;                   // due affiancati: soprattutto dalla sua parte
        // nel vento: fili lunghi, che si assottigliano; più in basso ne arriva poco
        const double lungo = 0.35 + 5.0 * tanto, alto = liscio(-0.45, 0.35, N.z + 0.10), via = dietro < 0 ? liscio(-0.14, 0.03, dietro) : 1 - 0.45 * liscio(0.0, 0.5 * lungo, dietro) - 0.55 * liscio(0.4 * lungo, lungo, dietro);
        const double filo = 0.55 * trama(giro * 30, P.x * 0.40, se, 2) + 0.45 * trama(giro * 85, P.x * 0.9, se + 1, 2);
        double q = w * lato * via * alto * std::min(0.80, 0.25 + 0.75 * tanto) - (1.02 - filo) * 0.80;
        // da fermi: scende dal bordo
        const double giu = 0.55 * trama(P.x * 30, giro * 0.6, se + 2, 2) + 0.45 * trama(P.x * 85, giro * 1.2, se + 3, 2), scende = 1 - liscio(0.05, 0.10 + 1.1 * tanto, 0.42 - P.z);
        q = std::max(q, (1 - w) * lato * (1 - liscio(0.20, 0.55, std::abs(dietro - 0.1))) * scende * std::min(0.80, 0.25 + 0.75 * tanto) - (1.02 - giu) * 0.80);
        // le gocce staccate, attorno
        if (mpp < 0.02 && dietro > -0.35 && dietro < lungo * 1.2 && trama(P.x * 26, giro * 70, se + 4) > 0.985 - 0.09 * tanto * alto * lato) q = std::max(q, 0.10);
        if (q <= 0) continue;
        const double secco = liscio(240, 1000, v.tempo - u.colato_t), pieno = liscio(0.0, 0.10, q) * (1 - 0.6 * std::clamp(v.bagnato, 0.0, 1.0));      // la pioggia lo lava
        if (pieno > 0.45) c.r = secco > 0.6 ? CUOIO : ROSSO, c.alb = (secco > 0.6 ? -0.34 : -0.42) + 0.08 * (trama(giro * 60, P.x * 5, se + 5, 2) - 0.5), c.lucido = 0.5 * (1 - secco);
        else c.alb -= 0.24 * pieno;
    }
}

double Flessione::alza(V3 p, bool sopra) const {
    const std::size_t k = p.y > 0 ? 0 : 1, w = sopra ? 0 : 1;
    const double y = std::abs(p.y);
    double z = curva * y * y;
    for (std::size_t j = 0; j < 4; ++j) z += piega[w][k][j] * std::max(0.0, y - giunti[w][j]);
    return z;
}

Flessione::Flessione(const Velivolo& v) {
    if (v.rottame) return;
    const double n = std::clamp(v.carico, -2.5, 6.0);
    curva = (v.scheda().grande() ? 0.00045 : 0.0011) * n;                 // sana, l'ala sale di due centimetri per g all'estremità, cinque se è lunga undici metri [S]
    for (std::size_t w = 0; w < 2; ++w)
        for (std::size_t k = 0; k < 2; ++k)
            for (std::size_t j = 0; j < 4; ++j) {
                const int i = w ? v.id.inf[k][j] : v.id.sup[k][j];
                if (i < 0) continue;
                const auto& p = v.parti[static_cast<std::size_t>(i)];
                giunti[w][j] = std::abs(p.giunto.pos.y);
                if (!p.attiva) continue;
                const double debole = std::min(p.giunto.vivo[0], p.giunto.due ? p.giunto.vivo[1] : 1.0) * p.sano;
                piega[w][k][j] = std::clamp(0.030 * n * (1 - debole) + 0.05 * std::max(0.0, p.giunto.uso - 0.6) * (n < 0 ? -1.0 : 1.0), -0.10, 0.14);
            }
    if (v.trema > 0.01) sbatte = 0.16 * v.trema, fase = v.trema_fase;
}

V3 Flessione::operator()(V3 p, bool sopra, double x_perno) const {
    V3 d{0, 0, alza(p, sopra)};
    if (!sopra && sbatte > 0) d.z += (p.x - x_perno) * sbatte * std::sin(fase + (p.y > 0 ? PI : 0.0)) * std::min(1.0, std::abs(p.y) / 2.5);   // torsione attorno al longherone unico
    return d;
}

}  // namespace kots
