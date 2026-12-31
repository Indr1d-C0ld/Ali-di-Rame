// I disegni dell'enciclopedia che non sono scene: cartucce e proietti tagliati per il lungo, grafici fatti con i numeri della simulazione.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <stdexcept>

#include "grafica/carta.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/contraerea.hpp"
#include "nucleo/materia.hpp"
#include "nucleo/sortita.hpp"
#include "tavolo.hpp"
#include "veduta.hpp"

namespace kots {

using namespace rampa;

namespace {
std::string f(const char* s, double a = 0, double b = 0) {
    char r[120];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
const std::uint8_t INK = NERO.in(1);

void carta_da_disegno(Tela& t) {       // cartoncino chiaro, con la quadrettatura a matita appena visibile
    for (int y = 0; y < t.altezza(); ++y)
        for (int x = 0; x < t.larghezza(); ++x) t.pixel(x, y, tono(TELA, 0.88 + 0.08 * (trama(x / 60.0, y / 60.0, 910) - 0.5) + 0.04 * (trama(x / 2.0, y / 4.0, 911) - 0.5) - (x % 20 == 0 || y % 20 == 0 ? 0.05 : 0.0), x, y));
}
// il tratteggio a 45° delle superfici tagliate, come nei disegni meccanici
bool taglio(int x, int y, int passo) { return (x + y) % passo == 0; }

struct Nota { double x, r; std::string s; bool su = false; };    // mm lungo l'asse, parti di raggio, che cosa c'è; `su`: la scritta va sopra
void note(Tela& t, const Carattere& c, const std::vector<Nota>& n, double x0, double k, const std::function<double(double)>& raggio, int asse, int y_testo, bool alterna) {
    int libero[4]{-1000, -1000, -1000, -1000};
    int sopra = -1000;
    for (const auto& q : n) {
        if (q.su) {
            const int px = static_cast<int>(x0 + q.x * k), py = static_cast<int>(asse - q.r * raggio(q.x) * k), m = c.misura(q.s), ty = 2 * asse - y_testo - 8, tx = std::max(std::clamp(px - m / 2, 4, t.larghezza() - m - 4), sopra + 10);
            sopra = tx + m;
            for (int y = py; y > ty + 9; --y) if ((py - y) % 3 < 2 || py - y < 3) t.pixel(px, y, NERO.in(0));
            t.rettangolo_pieno(px - 1, py - 1, 3, 3, ROSSO.in(4)), c.disegna(t, tx, ty, q.s, INK);
            continue;
        }
        const int px = static_cast<int>(x0 + q.x * k), py = static_cast<int>(asse + q.r * raggio(q.x) * k), m = c.misura(q.s);
        int tx = std::clamp(px - m / 2, 4, t.larghezza() - m - 4), riga = 0;
        while (alterna && riga < 3 && tx < libero[riga] + 6) ++riga;
        libero[riga] = tx + m;
        const int ty = y_testo + riga * 11;
        for (int y = py; y < ty - 2; ++y) if ((y - py) % 3 < 2 || y - py < 3) t.pixel(px, y, NERO.in(0));
        t.rettangolo_pieno(px - 1, py - 1, 3, 3, ROSSO.in(4)), c.disegna(t, tx, ty, q.s, INK);
    }
}
}  // namespace

// quale: «303» (7,7 Vickers), «8x50R», «6,5x52»; come: che palla c'è dentro
void disegna_cartuccia(Tela& t, const std::string& quale, const std::string& come, const Carattere& c) {
    struct Misura { const char* chiave; const char* nome; double totale, bossolo, orlo, base, spalla, colletto, palla, lunga, inizio_spalla; bool sporge; Rampa camicia; const char* polvere; };
    static const Misura M[]{{"303", "7,7 × 56 R", 78.0, 56.4, 13.7, 11.7, 10.2, 8.6, 7.9, 32.5, 45.5, true, METALLO, "cordite in fili"},
                            {"8x50R", "8 × 50 R", 76.2, 50.4, 14.1, 12.5, 12.0, 9.0, 8.2, 31.8, 38.0, true, METALLO, "polvere senza fumo"},
                            {"6,5x52", "6,5 × 52", 76.5, 52.5, 11.4, 11.35, 10.85, 7.5, 6.8, 30.5, 42.5, false, OCRA, "polvere senza fumo"}};
    const Misura* m = nullptr;
    for (const auto& q : M) if (quale == q.chiave) m = &q;
    if (!m) throw std::runtime_error("cartuccia: non conosco «" + quale + "»");
    carta_da_disegno(t);
    const int w = t.larghezza(), h = t.altezza();
    const double k = std::min((w - 36) / m->totale, h * 0.27 / (m->orlo)), x0 = (w - k * m->totale) / 2;
    auto raggio = [&](double x) {      // mm: il profilo intero, dal fondello alla punta
        if (x < 0 || x > m->totale) return 0.0;
        if (x < 1.5) return m->orlo / 2;
        if (x < 3.6 && !m->sporge) return m->orlo / 2 - 1.1;       // la gola dell'estrattore
        if (x < m->inizio_spalla) return misto(m->base, m->spalla, (x - 1.5) / (m->inizio_spalla - 1.5)) / 2;
        if (x < m->inizio_spalla + 5) return misto(m->spalla, m->colletto, (x - m->inizio_spalla) / 5) / 2;
        if (x < m->bossolo) return m->colletto / 2;
        const double u = (x - (m->totale - 15)) / 15;
        return m->palla / 2 * (u <= 0 ? 1.0 : std::sqrt(std::max(0.0, 1 - u * u * (0.86 + 0.14 * u * u))));
    };
    const double fondo = m->totale - m->lunga;                     // dove comincia la palla, dentro il colletto
    for (int vista = 0; vista < 2; ++vista) {                      // sopra com'è, sotto tagliata
        const int asse = static_cast<int>(h * (vista ? 0.60 : 0.24));
        for (int px = static_cast<int>(x0) - 1; px <= x0 + k * m->totale + 1; ++px) {
            const double x = (px + 0.5 - x0) / k, R = raggio(x) * k;
            if (R <= 0) continue;
            const int r = static_cast<int>(R);
            for (int d = -r - 1; d <= r; ++d) {
                const int y = asse + d;
                const double u = (d + 0.5) / R, dm = std::abs(d + 0.5) / k;
                if (d == -r - 1 || d == r || raggio(x - 1.2 / k) * k < std::abs(d + 0.5) || raggio(x + 1.2 / k) * k < std::abs(d + 0.5)) { t.pixel(px, y, NERO.in(0)); continue; }
                const bool palla = x > m->bossolo;
                if (!vista) {          // tornito: luce dall'alto, un riflesso netto, il bordo che si scurisce
                    const double l = 0.62 - 0.42 * u - 0.30 * u * u + (std::abs(u + 0.42) < 0.09 ? 0.26 : 0.0) + (std::abs(u - 0.80) < 0.08 ? 0.10 : 0.0);
                    Rampa ra = palla ? m->camicia : OCRA;
                    double g = l;
                    if (palla && come == "tracciante" && x > m->totale - 6.5) ra = ROSSO;            // la punta verniciata, perché chi arma il nastro non si sbagli [S]
                    if (palla && come == "incendiaria" && x > m->totale - 6.5) ra = CIELO;
                    if (palla && come == "perforante" && x > m->totale - 6.5) ra = VERDE;
                    if (palla && come == "esplosiva" && x > m->totale - 5.0) ra = CUOIO, g -= 0.05;
                    if (x < 1.7 || (x > m->bossolo - 1.2 && x < m->bossolo)) g -= 0.12;
                    t.pixel(px, y, tono(ra, std::clamp(g, 0.05, 1.0), px, y));
                    continue;
                }
                const bool dentro_palla = x > fondo && dm < m->palla / 2;
                if (dentro_palla) {
                    const double bordo = m->palla / 2 - dm, punta = m->totale - x;
                    const bool camicia = bordo < 0.65 || punta < 1.6 || raggio(x + 0.9) < dm || (x < fondo + 0.8 && come != "tracciante");
                    if (camicia) { t.pixel(px, y, taglio(px, y, 3) ? m->camicia.in(4) : m->camicia.in(8)); continue; }
                    const double y1 = x - fondo;                    // mm dal fondo della palla
                    if (come == "perforante" && dm < m->palla * 0.31 && y1 > 2.5 && punta > 4 + 2.4 * dm) t.pixel(px, y, taglio(px, y, 4) ? GRIGIOAZZURRO.in(1) : GRIGIOAZZURRO.in(3));
                    else if (come == "tracciante" && y1 < 13 && bordo > 1.1) t.pixel(px, y, tono(FUOCO, 0.55 + 0.30 * trama(px / 2.2, y / 2.2, 921), px, y));
                    else if (come == "incendiaria" && y1 > 6 && y1 < 22 && bordo > 1.2) t.pixel(px, y, tono(NUBE, 0.70 + 0.25 * trama(px / 2.6, y / 2.6, 922), px, y));
                    else if (come == "esplosiva" && y1 > 17 && bordo > 1.2) t.pixel(px, y, tono(OCRA, 0.62 + 0.25 * trama(px / 1.8, y / 1.8, 923), px, y));
                    else t.pixel(px, y, taglio(px, y, 5) ? METALLO.in(2) : METALLO.in(4));                                                  // piombo
                    continue;
                }
                const double parete = x < 3.4 ? 99 : x < 8 ? misto(3.4, 0.9, (x - 3.4) / 4.6) : 0.62;
                if (x < 3.0 && dm < 2.5) { t.pixel(px, y, x < 0.5 ? OCRA.in(3) : dm < 1.0 && x > 1.4 ? VAMPA.in(1) : OCRA.in(7)); continue; }   // l'innesco
                if (raggio(x) - dm < parete) { t.pixel(px, y, taglio(px, y, 4) ? OCRA.in(3) : OCRA.in(8)); continue; }
                if (come == "ordinaria" || true) {
                    const bool fili = m->polvere[0] == 'c';
                    const double g = fili ? (static_cast<int>(std::floor((d + 400) / std::max(2.0, 0.95 * k))) % 2 ? 0.52 : 0.78) + 0.10 * (trama(px / 9.0, d / 2.0, 924) - 0.5) : 0.30 + 0.50 * trama(px / (0.55 * k), d / (0.55 * k), 925, 1);
                    t.pixel(px, y, tono(fili ? COMPENSATO : NERO, g, px, y));
                }
            }
        }
        if (vista) {
            std::vector<Nota> n{{1.0, 0.0, "innesco"}, {24, 0.45, m->polvere}, {m->inizio_spalla - 5, 0.93, "bossolo d'ottone"}};
            if (come == "perforante") n.push_back({m->totale - 15, 0.1, "nocciolo d'acciaio"});
            else if (come == "tracciante") n.push_back({fondo + 6, 0.1, "composto che brucia"});
            else if (come == "incendiaria") n.push_back({fondo + 14, 0.1, "fosforo"});
            else if (come == "esplosiva") n.push_back({m->totale - 9, 0.1, "carica detonante"});
            else n.push_back({m->totale - 16, 0.1, "piombo"});
            note(t, c, n, x0, k, raggio, asse, static_cast<int>(asse + k * m->orlo / 2 + 14), true);
        }
    }
    c.disegna(t, 6, 5, std::string(m->nome) + ", palla " + come, INK);
    const double y = h - 9.0, L = 20 * k;    // la scala: due centimetri
    linea_spessa(t, w - 12 - L, y, w - 12, y, INK, 1);
    for (int i = 0; i <= 2; ++i) linea_spessa(t, w - 12 - L * i / 2, y - 3, w - 12 - L * i / 2, y, INK, 1);
    c.disegna(t, static_cast<int>(w - 16 - L), static_cast<int>(y) - 6, "2 cm", INK, Allinea::destra);
}

// quale: «shrapnel» o «granata»: un proietto da 75 tagliato per il lungo [disposizione: F56; proporzioni: S]
void disegna_proietto(Tela& t, const std::string& quale, const Carattere& c) {
    const bool sh = quale == "shrapnel";
    if (!sh && quale != "granata") throw std::runtime_error("proietto: «shrapnel» o «granata»");
    carta_da_disegno(t);
    const int w = t.larghezza(), h = t.altezza();
    const double tot = sh ? 278 : 300, R0 = 37.5, spoletta = sh ? 62 : 52, k = std::min((w - 40) / tot, h * 0.52 / 75.0), x0 = (w - k * tot) / 2;
    const int asse = static_cast<int>(h * 0.42);
    const double corpo = tot - spoletta;
    auto raggio = [&](double x) {
        if (x < 0 || x > tot) return 0.0;
        if (x < 6) return R0 - 1.5 + x * 0.2;
        const double og = corpo - (sh ? 58 : 105);                 // dove comincia l'ogiva
        if (x < og) return R0;
        if (x < corpo) { const double u = (x - og) / (corpo - og); return misto(R0, sh ? 27.0 : 19.0, u * u); }
        const double u = (x - corpo) / spoletta;
        return u < 0.18 ? (sh ? 26.0 : 18.0) : misto(sh ? 25.0 : 17.0, 5.0, std::pow((u - 0.18) / 0.82, 1.15));
    };
    Casuale caso(33);
    std::vector<std::pair<double, double>> palle;                  // le pallette, a strati attorno al tubo
    if (sh) for (double x = 62; x < corpo - 14; x += 11.4) {
        const double rr = std::min(raggio(x - 6), raggio(x + 6)) - 7;
        const bool dispari = static_cast<int>(x / 11.4) % 2;
        for (double r = dispari ? 12.5 : 18.2; r < rr - 3; r += 12.0) for (int s = -1; s <= 1; s += 2) palle.push_back({x + caso.uniforme(-0.8, 0.8), s * r});
    }
    for (int px = static_cast<int>(x0) - 1; px <= x0 + k * tot + 1; ++px) {
        const double x = (px + 0.5 - x0) / k, R = raggio(x);
        if (R <= 0) continue;
        const int r = static_cast<int>(R * k);
        const bool corona = x > 26 && x < 37;                      // la corona di forzamento, rame, sporge
        for (int d = -r - (corona ? 2 : 1); d <= r + (corona ? 1 : 0); ++d) {
            const int y = asse + d;
            const double q = (d + 0.5) / k, dm = std::abs(q);
            if (corona && std::abs(d + 0.5) > r - 2.5 * k) { t.pixel(px, y, taglio(px, y, 3) ? CUOIO.in(3) : CUOIO.in(5)); continue; }
            if (d == -r - 1 || d == r || raggio(x - 1.2 / k) < dm || raggio(x + 1.2 / k) < dm) { t.pixel(px, y, NERO.in(0)); continue; }
            if (x > corpo) {           // la spoletta: anelli d'ottone graduati, il canale del fuoco
                const double u = (x - corpo) / spoletta;
                const bool anello = std::abs(u - 0.18) < 0.012 || std::abs(u - 0.36) < 0.012 || std::abs(u - 0.54) < 0.012;
                if (anello) t.pixel(px, y, NERO.in(0));
                else if (dm < 2.6 && u < 0.75) t.pixel(px, y, NERO.in(2));
                else if (u > 0.18 && u < 0.54 && R - dm > 3 && R - dm < 7) t.pixel(px, y, NERO.in(taglio(px, y, 2) ? 1 : 3));     // la miccia ad anello che brucia per il tempo graduato
                else t.pixel(px, y, taglio(px, y, 4) ? OCRA.in(3) : OCRA.in(8));
                continue;
            }
            const double parete = sh ? (x < 18 ? 99 : 5.0) : (x < 22 ? 99 : misto(11.5, 9.0, x / corpo));
            if (R - dm < parete) { t.pixel(px, y, taglio(px, y, 5) ? METALLO.in(3) : METALLO.in(7)); continue; }
            if (!sh) { if (x > corpo - 40 && dm < 9) t.pixel(px, y, R - dm > 0 && dm > 7 ? OCRA.in(4) : tono(NUBE, 0.55 + 0.2 * trama(px / 2.0, y / 2.0, 931), px, y)); else t.pixel(px, y, tono(OCRA, 0.62 + 0.22 * (trama(px / 5.0, y / 5.0, 932) - 0.5), px, y)); continue; }
            if (x < 46) { t.pixel(px, y, tono(NERO, 0.25 + 0.5 * trama(px / 2.4, y / 2.4, 933, 1), px, y)); continue; }   // la polvere nera nel fondello
            if (x < 53) { t.pixel(px, y, dm < 5 ? NERO.in(2) : taglio(px, y, 5) ? METALLO.in(2) : METALLO.in(6)); continue; }     // il diaframma
            if (dm < 5.2) { t.pixel(px, y, dm > 3.6 ? OCRA.in(6) : NERO.in(1)); continue; }                                   // il tubo che porta il fuoco
            bool palla = false;
            for (const auto& [bx, br] : palle) if (const double e = std::hypot(x - bx, q - br); e < 5.7) { palla = true, t.pixel(px, y, e > 5.0 ? NERO.in(1) : tono(METALLO, 0.55 - 0.05 * (x - bx) - 0.07 * (q - br), px, y)); break; }
            if (!palla) t.pixel(px, y, tono(CUOIO, 0.55 + 0.2 * (trama(px / 3.0, y / 3.0, 934) - 0.5), px, y));                  // la resina che le tiene ferme
        }
    }
    const std::vector<Nota> n = sh ? std::vector<Nota>{{31, 0.98, "corona di rame", true}, {38, 0.45, "80 g di polvere nera"}, {49.5, 0.6, "diaframma", true}, {90, 0.02, "tubo del fuoco"}, {150, 0.5, "circa 300 pallette nella resina"}, {tot - 30, 0.1, "spoletta a tempo"}}
                                   : std::vector<Nota>{{31, 0.98, "corona di rame", true}, {60, 0.86, "parete spessa: sono le schegge"}, {130, 0.3, "0,45 kg d'esplosivo"}, {corpo - 20, 0.1, "detonatore"}, {tot - 24, 0.1, "spoletta a doppio effetto"}};
    note(t, c, n, x0, k, raggio, asse, static_cast<int>(asse + k * R0 + 14), true);
    c.disegna(t, 6, 5, sh ? "Shrapnel da 75 mm, in sezione" : "Granata dirompente da 75 mm, in sezione", INK);
}

void disegna_grafico(Tela& t, const std::string& quale, const Carattere& medio, const Carattere& c) {
    carta_da_disegno(t);
    const int w = t.larghezza(), h = t.altezza();
    const std::uint8_t COL[]{VERDE.in(3), ROSSO.in(4), CIELO.in(2), OCRA.in(3), CUOIO.in(1), GRIGIOAZZURRO.in(1), FUOCO.in(6), ACQUA.in(2), NERO.in(4), PELLE.in(2), TERRA.in(4), OLIVA.in(5), ROSSO.in(7), VERDE.in(6), CUOIO.in(5), GRIGIOAZZURRO.in(5), OCRA.in(6), CIELO.in(5), PELLE.in(4), TERRA.in(2), COMPENSATO.in(5), LEGNO.in(4), VERDE.in(2), OLIVA.in(2), GRIGIOAZZURRO.in(3), ROSSO.in(2), METALLO.in(2), ACQUA.in(5), CUOIO.in(3), LEGNO.in(2)};
    static_assert(std::size(COL) >= static_cast<std::size_t>(AEREI_IN_VOLO));
    const std::string tipo = quale.substr(0, quale.find(':')), di = quale.find(':') == std::string::npos ? "" : quale.substr(quale.find(':') + 1);
    std::vector<Scheda> s;
    if (tipo == "salita" || tipo == "velocita" || tipo == "quote") for (int a = 0; a < AEREI_IN_VOLO; ++a) s.push_back(leggi(file_di(a)));
    auto corto = [](std::string n) {      // «Hansa-Brandenburg C.I (169) notturno» → «Brandenburg notte»
        const bool notte = n.ends_with(" notturno");
        for (const char* via : {"Hansa-", "SAVOIA-", "Ansaldo ", "Sopwith "}) if (n.starts_with(via)) n.erase(0, std::string_view(via).size());
        if (const auto k = n.find(" ("); k != std::string::npos) n.resize(k);
        return notte ? n.substr(0, n.find(' ')) + " notte" : n;
    };
    const int x0 = 44, y0 = h - (h > 400 ? 72 : 26), x1 = w - (tipo == "salita" ? 126 : 14), y1 = h > 400 ? 44 : 26;      // la salita ha la legenda a destra; ingrandita, sopra ci sono i tasti e sotto il cartellino
    auto assi = [&](double mx, double px, const char* ux, double my, double py, const char* uy) {
        for (double v = 0; v <= my + 1e-6; v += py) { const int y = static_cast<int>(y0 - v / my * (y0 - y1)); for (int x = x0; x < x1; x += 4) t.pixel(x, y, TERRA.in(6)); c.disegna(t, x0 - 5, y - 3, f("%.0f", v), INK, Allinea::destra); }
        for (double v = 0; v <= mx + 1e-6; v += px) { const int x = static_cast<int>(x0 + v / mx * (x1 - x0)); for (int y = y1; y < y0; y += 4) t.pixel(x, y, TERRA.in(6)); c.disegna(t, x, y0 + 5, f("%.0f", v), INK, Allinea::centro); }
        t.linea_orizzontale(x0, x1, y0, INK), t.linea_verticale(x0, y1, y0, INK), c.disegna(t, x1, y0 + 15, ux, INK, Allinea::destra), c.disegna(t, 5, y1 - 14, uy, INK);
    };
    if (tipo == "salita") {
        medio.disegna(t, w / 2, 6, "Tempi di salita", INK, Allinea::centro);
        assi(40, 5, "minuti", 5000, 1000, "metri");
        for (std::size_t i = 0; i < s.size(); ++i) {
            const bool lui = di.empty() || di == file_di(static_cast<int>(i));
            double px = x0, py = y0;
            for (const auto& q : s[i].storia.salita) {
                const double x = x0 + std::min(1.0, q[1] / 2400) * (x1 - x0), y = y0 - q[0] / 5000 * (y0 - y1);
                linea_spessa(t, px, py, x, y, COL[i], lui ? 2 : 1), t.rettangolo_pieno(static_cast<int>(x) - 1, static_cast<int>(y) - 1, 4, 4, INK), px = x, py = y;
            }
        }
        // la legenda ha una colonna sua, da chi arriva prima a duemila metri a chi arriva ultimo
        auto a_duemila = [](const Scheda& q) {
            double z = 0, sec = 0;
            for (const auto& p : q.storia.salita) { if (p[0] >= 2000) return sec + (p[1] - sec) * (2000 - z) / (p[0] - z); z = p[0], sec = p[1]; }
            return z > 0 ? sec * 2000 / z : 1e9;
        };
        std::vector<std::size_t> fila(s.size());
        for (std::size_t i = 0; i < s.size(); ++i) fila[i] = i;
        std::stable_sort(fila.begin(), fila.end(), [&](std::size_t a, std::size_t b) { return a_duemila(s[a]) < a_duemila(s[b]); });
        const int passo = std::min(18, (h - y1 - 4) / static_cast<int>(fila.size()));
        for (std::size_t k = 0; k < fila.size(); ++k) {
            const std::size_t i = fila[k];
            const int y = y1 - 6 + static_cast<int>(k) * passo;
            const bool lui = di.empty() || di == file_di(static_cast<int>(i));
            linea_spessa(t, x1 + 12, y + 3, x1 + 19, y + 3, COL[i], 2), c.disegna(t, x1 + 24, y, corto(s[i].nome), lui ? INK : CUOIO.in(3));
        }
    } else if (tipo == "velocita") {
        medio.disegna(t, w / 2, 6, "Velocità massima, km/h", INK, Allinea::centro);
        double cima = 1;
        for (const auto& q : s) cima = std::max(cima, q.storia.vmax_kmh);
        for (std::size_t i = 0; i < s.size(); ++i) {
            // il nome a sinistra, la barra a destra: gli aerei crescono, e una riga per il nome e una per la barra non ci stanno più
            const int passo = (h - (h > 400 ? 46 : 0) - y1 - 12) / static_cast<int>(s.size()), alto = std::min(16, passo - 4), y = y1 + 4 + static_cast<int>(i) * passo, xb = 180, L = static_cast<int>(s[i].storia.vmax_kmh / cima * (w - xb - 34));
            const bool lui = di.empty() || di == file_di(static_cast<int>(i));
            c.disegna(t, xb - 6, y + alto / 2 - 4, s[i].nome, INK, Allinea::destra);
            for (int j = 0; j < alto; ++j) for (int x = 0; x < L; ++x) t.pixel(xb + x, y + j, lui || taglio(x, j, 3) ? COL[i] : TELA.in(8));
            t.cornice(xb, y, L, alto, INK), c.disegna(t, xb + L + 5, y + alto / 2 - 4, f("%.0f", s[i].storia.vmax_kmh), INK);      // fuori dalla barra, che è più bassa del numero
        }
    } else if (tipo == "quote") {      // chi arriva dove
        medio.disegna(t, w / 2, 6, "Fin dove si arriva, metri", INK, Allinea::centro);
        struct Barra { std::string n; double a; Rampa r; };
        std::vector<Barra> b{{"pallone", 700, NUBE}, {"M 5/8", LFA_M5_8.tangenza, NERO}, {"75/27 C.K.", CK_75_27.tangenza, NERO}, {"M.14 R.", M14_R.tangenza, NERO}};
        for (std::size_t i = 0; i < s.size(); ++i) b.push_back({corto(s[i].nome), s[i].storia.tangenza, aereo_nostro(static_cast<int>(i)) ? GRIGIOVERDE : GRIGIOAZZURRO});
        std::stable_sort(b.begin(), b.end(), [](const Barra& p, const Barra& q) { return p.a > q.a; });
        // due colonne, dal più alto al più basso: in piedi, con ventisette barre, i nomi si accavallavano
        const int righe = static_cast<int>(b.size() + 1) / 2, passo = (h - (h > 400 ? 46 : 0) - y1 - 10) / righe, alto = std::clamp(passo - 5, 4, 16), col = w / 2, xb = 104;      // ingrandita, in basso c'è il cartellino
        for (std::size_t i = 0; i < b.size(); ++i) {
            const int x = static_cast<int>(i) / righe * col + xb, y = y1 + 4 + static_cast<int>(i) % righe * passo, l = static_cast<int>(b[i].a / b[0].a * (col - xb - 36));
            c.disegna(t, x - 6, y + alto / 2 - 4, b[i].n, INK, Allinea::destra);
            for (int q = 0; q < alto; ++q) for (int k = 0; k < l; ++k) t.pixel(x + k, y + q, tono(b[i].r, 0.62 - 0.30 * q / alto, x + k, y + q));
            t.cornice(x, y, l, alto, INK), c.disegna(t, x + l + 5, y + alto / 2 - 4, f("%.0f", b[i].a), INK);
        }
    } else if (tipo == "penetrazione") {   // dal modello, non da una tabella: la stessa funzione che fora i longheroni
        medio.disegna(t, w / 2, 6, "Quanto entra una palla da 7,7 mm", INK, Allinea::centro);
        const std::pair<Materia, const char*> M[]{{Materia::abete, "abete"}, {Materia::frassino, "frassino"}, {Materia::terra, "terra"}, {Materia::alluminio, "alluminio"}, {Materia::acciaio, "acciaio dolce"}, {Materia::corazza, "corazza"}};
        c.disegna(t, x1, y1 - 2, "ordinaria a 744 m/s, sotto a 450 m/s; perforante a 744 m/s", CUOIO.in(1), Allinea::destra);
        const int passo = (h - 50) / 6;
        for (int i = 0; i < 6; ++i) {
            const int y = y1 + 12 + i * passo;
            c.disegna(t, 8, y + 4, M[i].second, INK);
            const struct { double v; Munizione m; std::uint8_t c; } T[]{{744, Munizione::ordinaria, OCRA.in(4)}, {450, Munizione::ordinaria, TERRA.in(5)}, {744, Munizione::perforante, GRIGIOAZZURRO.in(2)}};
            for (int j = 0; j < 3; ++j) {
                Palla q;
                q.v = T[j].v, q.tipo = T[j].m, q.dir = {1, 0, 0};
                const double mm = penetra(q, M[i].first) * 1000, u = std::clamp(std::log10(std::max(1.0, mm)) / 3.5, 0.02, 1.0);   // scala logaritmica: dal millimetro ai tre metri
                const int L = static_cast<int>(u * (w - 150)), alto = std::max(4, passo / 3 - 2);
                t.rettangolo_pieno(84, y + j * (alto + 1), L, alto, T[j].c), t.linea_verticale(84 + L, y + j * (alto + 1), y + j * (alto + 1) + alto - 1, INK);
                c.disegna(t, 90 + L, y + j * (alto + 1) - 1, mm >= 100 ? f("%.2f m", mm / 1000) : f("%.0f mm", mm), INK);
            }
        }
    } else if (tipo == "nube") {       // il raggio di uno scoppio nel tempo, com'è nella simulazione
        medio.disegna(t, w / 2, 6, "Quanto si allarga uno scoppio", INK, Allinea::centro);
        assi(30, 5, "secondi", 20, 5, "raggio, m");
        const struct { const char* n; Proietto p; Carica c; double kg; std::uint8_t col; } T[]{{"granata, ammonal", Proietto::granata, Carica::ammonal, 0.45, OCRA.in(4)}, {"granata, tritolo", Proietto::granata, Carica::tritolo, 0.45, NERO.in(1)}, {"shrapnel", Proietto::shrapnel, Carica::nera, 0.08, CIELO.in(3)}};
        for (int i = 0; i < 3; ++i) {
            Scoppio b;
            b.p = {0, 0, 2000}, b.tipo = T[i].p, b.carica = T[i].c, b.kg = T[i].kg;
            const Nube n = Nube::di(b, Meteo::sereno());
            double px = 0, py = 0;
            for (double q = 0; q <= 30; q += 0.25) {
                const double x = x0 + q / 30 * (x1 - x0), y = std::max<double>(y1, y0 - n.largo(q) / 20 * (y0 - y1));
                if (q > 0 && n.coperta(q) > 0.05) linea_spessa(t, px, py, x, y, T[i].col, 2);
                px = x, py = y;
            }
            linea_spessa(t, x1 - 104, y0 - 40 + 11 * i, x1 - 96, y0 - 40 + 11 * i, T[i].col, 2), c.disegna(t, x1 - 90, y0 - 43 + 11 * i, T[i].n, INK);
        }
    } else throw std::runtime_error("grafico: non conosco «" + quale + "»");
}

// Una linea del tempo: «data testo | data testo», una riga per fatto
void disegna_tempo(Tela& t, const std::string& righe, const Carattere& medio, const Carattere& c) {
    carta_da_disegno(t);
    std::vector<std::string> r;
    for (std::size_t i = 0; i <= righe.size();) {
        const std::size_t j = std::min(righe.find('|', i), righe.size());
        std::string q = righe.substr(i, j - i);
        while (!q.empty() && q.front() == ' ') q.erase(0, 1);
        while (!q.empty() && q.back() == ' ') q.pop_back();
        if (!q.empty()) r.push_back(q);
        i = j + 1;
    }
    if (r.empty()) throw std::runtime_error("tempo: nessun fatto");
    int x = 96;                                             // la riga del tempo sta a destra della data più lunga
    for (const auto& q : r) if (const std::size_t d = q.find(": "); d != std::string::npos) x = std::max(x, medio.misura(q.substr(0, d)) + 18);
    const int h = t.altezza(), passo = std::min(30, (h - 16) / static_cast<int>(r.size()));
    linea_spessa(t, x, 8, x, h - 8, INK, 2);
    for (std::size_t i = 0; i < r.size(); ++i) {
        const int y = 14 + static_cast<int>(i) * passo;
        const std::size_t s = r[i].find(": ");
        const std::string data = s == std::string::npos ? "" : r[i].substr(0, s), che = s == std::string::npos ? r[i] : r[i].substr(s + 2);
        t.rettangolo_pieno(x - 3, y, 8, 8, INK), t.rettangolo_pieno(x - 1, y + 2, 4, 4, ROSSO.in(4));
        medio.disegna(t, x - 10, y - 1, data, ROSSO.in(3), Allinea::destra);
        int k = 0;
        for (const auto& q : a_capo(c, che, t.larghezza() - x - 24)) if (k < 2) c.disegna(t, x + 13, y + 1 + 10 * k++, q, INK);
    }
}

}  // namespace kots
