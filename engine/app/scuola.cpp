#include "scuola.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>

#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"
#include "ritratti.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;
using Tema = Lezione::Tema;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo ELENCO{12, 12, 392, 516}, PAGINA{416, 12, 532, 516}, LAVAGNA{434, 62, 496, 206}, PAGELLA{258, 56, 444, 428};
constexpr int X0 = 30, X1 = 386, PX0 = 434, PX1 = 930, RIGA = 32;
constexpr int Y_LEZIONI[]{92, 124, 156, 188, 220, 278, 310, 342, 374, 432};
void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
bool dentro(const Rettangolo& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }
const char* giudizio(int v) { return v >= 30 ? "senza una sbavatura" : v >= 27 ? "ottimo" : v >= 24 ? "buono" : v >= 21 ? "discreto" : v >= Lezione::SUFFICIENTE ? "sufficiente" : v > 0 ? "insufficiente" : "da rifare"; }
}  // namespace

LibroDiScuola::LibroDiScuola(std::string percorso)
    : percorso_(std::move(percorso)), voti_(Pagelle::leggi(percorso_)), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")),
      grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")),
      macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")) {
    legno(tavolo_);
    for (const auto r : {ELENCO, PAGINA}) ombra(tavolo_, r, 4, 4);
    foglio_bianco(tavolo_, ELENCO, 0.88, 880), foglio_bianco(tavolo_, PAGINA, 0.92, 881);
    for (int i = 0; i < Lezione::QUANTE; ++i)            // si riapre alla prima ancora da passare
        if (const Tema t = static_cast<Tema>(i); voti_.migliore(t) < Lezione::SUFFICIENTE && voti_.aperta(t)) { quale_ = i; break; }
}

void LibroDiScuola::rumore(Specie s, double p, double fr) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}
void LibroDiScuola::avanza(double dt) {
    t_ += dt, avviso_t_ = std::max(0.0, avviso_t_ - dt);
    suono_.t = t_, suono_.impulsi = std::exchange(rumori_, {});
}
void LibroDiScuola::scegli(int q) {
    quale_ = (q + Lezione::QUANTE) % Lezione::QUANTE, rumore(Specie::tasto, 0.25, 320);
    if (!Lezione::si_fa(tema(), aereo_)) altro_aereo(1);
}
void LibroDiScuola::altro_aereo(int d) {
    do aereo_ = (aereo_ + d + AEREI_IN_VOLO) % AEREI_IN_VOLO; while (!Lezione::si_fa(tema(), aereo_));
    rumore(Specie::tasto, 0.25, 420);
}
LibroDiScuola::Fa LibroDiScuola::parte() {
    if (!voti_.aperta(tema())) return avviso_ = "Il brevetto si tenta dopo le prime cinque lezioni, tutte almeno sufficienti.", avviso_t_ = 5, rumore(Specie::tasto, 0.3, 160), Fa::niente;
    return pagella_ = false, rumore(Specie::timbro, 0.6, 220), Fa::vola;
}
LibroDiScuola::Fa LibroDiScuola::tasto_pagella() {
    if (tasto_ == 0) return parte();
    pagella_ = false, rumore(Specie::carta, 0.5, 260);
    if (tasto_ == 1 && quale_ + 1 < Lezione::QUANTE) scegli(quale_ + 1);
    return Fa::niente;
}
LibroDiScuola::Fa LibroDiScuola::premi(Tasto k) {
    if (pagella_) {
        if (k == Tasto::esci) return pagella_ = false, Fa::niente;
        if (k == Tasto::apri) return tasto_pagella();
        tasto_ = (tasto_ + (k == Tasto::su || k == Tasto::prima ? 2 : 1)) % 3, rumore(Specie::tasto, 0.25, 320);
        return Fa::niente;
    }
    switch (k) {
        case Tasto::su: scegli(quale_ - 1); break;
        case Tasto::giu: scegli(quale_ + 1); break;
        case Tasto::prima: altro_aereo(-1); break;
        case Tasto::dopo: altro_aereo(1); break;
        case Tasto::apri: return parte();
        case Tasto::esci: return Fa::chiudi;
    }
    return Fa::niente;
}
LibroDiScuola::Fa LibroDiScuola::clicca(int x, int y) {
    for (auto i = zone_.rbegin(); i != zone_.rend(); ++i) {
        const Zona z = *i;
        if (!dentro(z.r, x, y)) continue;
        if (pagella_) { if (z.che != 4) continue; return tasto_ = z.id, tasto_pagella(); }
        if (z.che == 0) return z.id == quale_ ? parte() : (scegli(z.id), Fa::niente);
        if (z.che == 1 || z.che == 2) return altro_aereo(z.che == 1 ? -1 : 1), Fa::niente;
        if (z.che == 3) return parte();
    }
    return Fa::niente;
}

void LibroDiScuola::tornati(const Lezione& l) {
    if (!l.finita()) return;                             // lasciata a metà: non è successo niente
    esito_ = {l.voto(), voti_.di(l.tema, aereo_).voto, true, l.mostrata(), l.perche(), l.note()};
    if (!l.mostrata()) {
        voti_.segna(l.tema, aereo_, l.voto());
        if (!percorso_.empty() && !voti_.salva(percorso_)) avviso_ = "il registro della scuola non si è scritto", avviso_t_ = 6;
    }
    quale_ = static_cast<int>(l.tema), pagella_ = true, tasto_ = l.riuscita() && quale_ + 1 < Lezione::QUANTE ? 1 : 0, rumore(Specie::timbro, 0.8, 200);
}

const Tela& LibroDiScuola::foto() {
    static Hangar hangar;
    const auto i = foto_.find(aereo_);
    return i != foto_.end() ? i->second : foto_.emplace(aereo_, foto_aereo(aereo_, "", giorno_di(1918, 5, 15), 210, 118, pal_, hangar)).first->second;
}

void LibroDiScuola::elenco(Tela& t) {
    testo(t, titolo_, X0, 24, "SCUOLA DI VOLO", NERO.in(1));
    testo(t, piccolo_, X0, 52, "Con qualunque aereo. Il voto è in trentesimi: si passa con diciotto.", CUOIO.in(2));
    auto capo = [&](int y, const char* s) { testo(t, medio_, X0, y, s, ROSSO.in(2)), t.linea_orizzontale(X0, X1, y + 13, CUOIO.in(3)); };
    capo(72, "Allievo"), capo(258, "Perfezionamento"), capo(412, "Esame");
    testo(t, piccolo_, X1, 74, "voto migliore", CUOIO.in(2), Allinea::destra);
    for (int i = 0; i < Lezione::QUANTE; ++i) {
        const Tema q = static_cast<Tema>(i);
        const int y = Y_LEZIONI[i], v = voti_.migliore(q);
        const bool qui = i == quale_, aperta = voti_.aperta(q);
        if (qui) for (int j = y - 3; j < y + RIGA - 6; ++j) for (int x = X0 - 8; x < X1 + 8; ++x) if (retino(x, j) < 0.42) t.pixel(x, j, OCRA.in(8));
        testo(t, macchina_, X0, y + 4, std::to_string(i + 1), CUOIO.in(1));
        testo(t, grande_, X0 + 26, y + 1, Lezione::pagina(q).nome, !aperta ? CUOIO.in(5) : qui ? ROSSO.in(2) : NERO.in(1));
        if (v > 0) testo(t, stampo_, X1, y + 1, std::to_string(v), v >= Lezione::SUFFICIENTE ? VERDE.in(2) : ROSSO.in(3), Allinea::destra);
        else testo(t, piccolo_, X1, y + 7, aperta ? "mai volata" : "dopo le prime cinque", CUOIO.in(4), Allinea::destra);
        zone_.push_back({{X0 - 8, y - 3, X1 - X0 + 16, RIGA - 3}, 0, i});
    }
    int fatte = 0;
    for (int i = 0; i < Lezione::QUANTE; ++i) fatte += voti_.migliore(static_cast<Tema>(i)) >= Lezione::SUFFICIENTE;
    if (voti_.migliore(Tema::brevetto) >= Lezione::SUFFICIENTE) timbro(t, stampo_, X1 - 4, 478, "PILOTA BREVETTATO", VERDE.in(2), 91);
    else testo(t, medio_, X0, 482, std::to_string(fatte) + " lezioni passate su " + std::to_string(Lezione::QUANTE), CUOIO.in(1));
}

// La lavagna: la manovra col gesso, e un aeroplanino che la fa
void LibroDiScuola::lavagna(Tela& t, Rettangolo r) const {
    for (int y = r.y - 6; y < r.y + r.h + 6; ++y)
        for (int x = r.x - 6; x < r.x + r.w + 6; ++x) {
            const int o = std::min({x - r.x + 6, y - r.y + 6, r.x + r.w + 5 - x, r.y + r.h + 5 - y});
            if (o < 6) t.pixel(x, y, tono(LEGNO, 0.30 + 0.05 * o + 0.14 * trama(x / 30.0, y / 5.0, 5), x, y));
            else t.pixel(x, y, tono(NERO, 0.20 + 0.16 * trama(x / 60.0, y / 24.0, 9) + 0.05 * trama(x / 7.0, y / 3.0, 10), x, y));      // cancellata tante volte
        }
    const double w = r.w, h = r.h;
    struct Pt { double x, y; };
    auto gesso = [&](Pt a, Pt b, int grosso, double forza) {
        const double l = std::hypot(b.x - a.x, b.y - a.y);
        for (int i = 0; i <= static_cast<int>(l * 1.5); ++i) {
            const double k = i / std::max(1.0, l * 1.5), x = r.x + a.x + (b.x - a.x) * k, y = r.y + a.y + (b.y - a.y) * k;
            for (int j = 0; j < grosso; ++j) for (int q = 0; q < grosso; ++q) {
                const int px = static_cast<int>(x) + q, py = static_cast<int>(y) + j;
                if (dentro(r, px, py) && trama(px / 1.7, py / 1.7, 77) < forza) t.pixel(px, py, BIANCO.in(trama(px / 2.3, py / 2.3, 78) < 0.5 ? 6 : 4));
            }
        }
    };
    auto scrive = [&](double x, double y, const char* s, Allinea a = Allinea::sinistra) { testo(t, piccolo_, r.x + static_cast<int>(x), r.y + static_cast<int>(y), s, BIANCO.in(6), a); };
    using Traccia_ = std::function<Pt(double)>;
    auto linea = [&](const Traccia_& p, double a, double b, bool tratti = true) {
        Pt q = p(a);
        for (int i = 1; i <= 160; ++i) { const Pt n = p(a + (b - a) * i / 160); if (!tratti || i % 6 < 4) gesso(q, n, 1, 0.85); q = n; }
    };
    auto dove = [&](const Traccia_& p, double u, bool alto, double scala = 1, bool rovescio = false) {        // l'aeroplanino, nel verso in cui va
        const Pt a = p(u), b = p(std::min(1.0, u + 0.004)), c = p(std::max(0.0, u - 0.004));
        const double g = std::atan2(b.y - c.y, b.x - c.x), cg = std::cos(g), sg = std::sin(g), su = rovescio ? -1 : 1;
        auto m = [&](double x, double y) { y *= su; return Pt{a.x + scala * (x * cg - y * sg), a.y + scala * (x * sg + y * cg)}; };
        gesso(m(9, 0), m(-10, 0), 2, 1);
        if (alto) gesso(m(3, -13), m(3, 13), 2, 1), gesso(m(0, -13), m(0, 13), 1, 1), gesso(m(-9, -4), m(-9, 4), 1, 1);
        else gesso(m(6, -5), m(-1, -5), 2, 1), gesso(m(5, 3), m(-2, 3), 2, 1), gesso(m(3, -5), m(2, 3), 1, 1), gesso(m(-10, 0), m(-9, -5), 1, 1), gesso(m(10, -4), m(10, 4), 1, 0.8), gesso(m(3, 3), m(3, 7), 1, 1);
    };
    auto prato = [&](double y) { gesso({12, y}, {w - 12, y}, 2, 0.8); for (int i = 0; i < 22; ++i) gesso({20 + i * 21.0, y + 3}, {14 + i * 21.0, y + 9}, 1, 0.6); };
    auto ti = [&](double x, double y) { gesso({x - 11, y}, {x + 11, y}, 2, 1), gesso({x + 11, y - 5}, {x + 11, y + 5}, 2, 1); };
    auto freccia = [&](Pt a, Pt b) { const double g = std::atan2(b.y - a.y, b.x - a.x); gesso(a, b, 1, 1), gesso(b, {b.x - 7 * std::cos(g - 0.5), b.y - 7 * std::sin(g - 0.5)}, 1, 1), gesso(b, {b.x - 7 * std::cos(g + 0.5), b.y - 7 * std::sin(g + 0.5)}, 1, 1); };
    auto quota = [&](double x, double y0, double y1, const char* s) { freccia({x, (y0 + y1) / 2}, {x, y0}), freccia({x, (y0 + y1) / 2}, {x, y1}), scrive(x + 6, (y0 + y1) / 2 - 4, s); };
    const double u = std::fmod(t_ / 9, 1.0);
    auto passo = [](double a, double b, double x) { return std::clamp((x - a) / (b - a), 0.0, 1.0); };
    switch (tema()) {
        case Tema::rullaggio: {
            const Traccia_ p = [&](double q) { return Pt{40 + (w - 90) * q, h * 0.52 + h * 0.24 * std::sin(q * 2 * PI) * (q < 0.92 ? 1 : (1 - q) / 0.08)}; };
            linea(p, 0, 1), dove(p, u, true);
            for (const auto& [q, d] : {std::pair{0.25, 14.0}, std::pair{0.75, -14.0}, std::pair{1.0, -16.0}}) { const Pt a = p(q); gesso({a.x, a.y + d}, {a.x, a.y + d - 17}, 1, 1), gesso({a.x, a.y + d - 17}, {a.x + 10, a.y + d - 13}, 2, 1), gesso({a.x + 10, a.y + d - 13}, {a.x, a.y + d - 10}, 1, 1); }
            scrive(20, 14, "a passo d'uomo, barra al petto"), scrive(w - 16, h - 18, "gas chiuso, e ci pensa l'erba", Allinea::destra);
            break;
        }
        case Tema::decollo: {
            const Traccia_ p = [&](double q) { const double k = passo(0.42, 1, q); return Pt{30 + (w - 60) * q, h * 0.80 - 8 - h * 0.55 * k * k * (3 - 2 * k) * 0.95}; };
            prato(h * 0.80), linea(p, 0.02, 1), dove(p, u, false);
            scrive(34, h * 0.60, "tutto gas, piede pronto"), scrive(w * 0.34, h * 0.60, "coda su"), scrive(w * 0.62, h * 0.66, "si stacca da solo"), quota(w - 62, h * 0.24, h * 0.78, "250 m");
            break;
        }
        case Tema::virate: {
            const Traccia_ p = [&](double q) { const double g = 4 * PI * q; return g < 2 * PI ? Pt{w * 0.33 - h * 0.34 * std::cos(g) + h * 0.0, h * 0.5 + h * 0.34 * std::sin(g)} : Pt{w * 0.33 - h * 0.34 - h * 0.18 + h * 0.18 * std::cos(g), h * 0.5 + h * 0.18 * std::sin(g)}; };
            linea(p, 0, 1), dove(p, u, true, 0.9);
            for (const auto& [x, g, s] : {std::tuple{w * 0.66, 0.52, "30°, il giro largo"}, std::tuple{w * 0.87, 0.92, "oltre 50°"}}) {
                gesso({x - 34 * std::cos(g), h * 0.42 - 34 * std::sin(g)}, {x + 34 * std::cos(g), h * 0.42 + 34 * std::sin(g)}, 2, 1);
                gesso({x - 34 * std::cos(g) - 9 * std::sin(g), h * 0.42 - 34 * std::sin(g) + 9 * std::cos(g)}, {x + 34 * std::cos(g) - 9 * std::sin(g), h * 0.42 + 34 * std::sin(g) + 9 * std::cos(g)}, 2, 1);
                gesso({x - 40, h * 0.42}, {x + 40, h * 0.42}, 1, 0.45), scrive(x, h * 0.75, s, Allinea::centro);
            }
            scrive(16, 12, "barra e piede insieme");
            break;
        }
        case Tema::atterraggio: {
            const Traccia_ p = [&](double q) { const double k = passo(0, 0.62, q), m = passo(0.62, 0.80, q); return Pt{26 + (w - 60) * q, h * 0.18 + h * 0.52 * k + h * 0.08 * m * (2 - m) - 2}; };
            prato(h * 0.82), linea(p, 0, 1), dove(p, u, false), ti(w * 0.80, h * 0.92);
            freccia({w - 16, h * 0.30}, {w - 74, h * 0.30}), scrive(w - 16, h * 0.30 - 14, "vento", Allinea::destra);
            scrive(w * 0.24, h * 0.24, "gas via, si plana"), scrive(w * 0.56, h * 0.50, "a un metro si tira piano"), scrive(w * 0.60, h * 0.90, "e si aspetta");
            break;
        }
        case Tema::spento: {
            const Traccia_ p = [&](double q) { const double g = 2 * PI * std::min(1.0, q / 0.72) * 1.25, k = passo(0.72, 1, q); return k <= 0 ? Pt{w * 0.42 + w * 0.22 * std::sin(g), h * 0.20 + h * 0.40 * q / 0.72 + h * 0.10 * (1 - std::cos(g))} : Pt{w * 0.42 + w * 0.22 * (1 - k) + w * 0.30 * k * 0.9 + w * 0.12 * k, h * 0.70 + h * 0.10 * k}; };
            prato(h * 0.84), linea(p, 0, 1), dove(p, u, false, 0.9), ti(w * 0.84, h * 0.93);
            scrive(18, 14, "l'elica si ferma: muso giù subito"), scrive(w * 0.68, h * 0.30, "un giro, e si guarda il campo"), scrive(18, h * 0.66, "mai allungare la planata");
            break;
        }
        case Tema::stallo: {
            const Traccia_ p = [&](double q) {
                if (q < 0.30) return Pt{24 + w * 0.30 * q / 0.30, h * 0.34 - h * 0.18 * std::sin(q / 0.30 * PI / 2)};
                if (q < 0.42) { const double k = passo(0.30, 0.42, q); return Pt{24 + w * (0.30 + 0.06 * std::sin(k * PI / 2)), h * 0.16 + h * 0.14 * k}; }
                if (q < 0.78) { const double k = passo(0.42, 0.78, q); return Pt{24 + w * 0.36 + 22 * std::sin(k * 6 * PI), h * 0.30 + h * 0.40 * k}; }
                const double k = passo(0.78, 1, q);
                return Pt{24 + w * 0.36 + w * 0.40 * k * k, h * 0.70 + h * 0.16 * std::sin(k * PI / 2)};
            };
            linea(p, 0, 1), dove(p, u, false, 0.9);
            scrive(20, h * 0.46, "gas chiuso, muso su"), scrive(w * 0.47, h * 0.18, "cede, e cade"), scrive(w * 0.47, h * 0.46, "la vite: piede contrario, barra avanti"), scrive(w * 0.62, h * 0.68, "si richiama con dolcezza");
            break;
        }
        case Tema::acrobazia: {
            const double R = h * 0.31;
            const Traccia_ p = [&](double q) {
                if (q < 0.12) return Pt{16 + w * 0.22 * q / 0.12, h * 0.84};
                if (q < 0.55) { const double g = 2 * PI * passo(0.12, 0.55, q); return Pt{16 + w * 0.22 + R * std::sin(g), h * 0.84 - R + R * std::cos(g)}; }
                if (q < 0.76) { const double k = passo(0.55, 0.76, q); return Pt{16 + w * (0.22 + 0.48 * k), h * (0.84 - 0.62 * k * k * (3 - 2 * k))}; }
                if (q < 0.92) { const double g = PI * passo(0.76, 0.92, q); return Pt{16 + w * 0.70 + R * std::sin(g), h * 0.22 + R - R * std::cos(g)}; }
                return Pt{16 + w * (0.70 - 0.14 * passo(0.92, 1, q)), h * 0.22 + 2 * R};
            };
            linea(p, 0, 1), dove(p, u, false, 0.9, u > 0.72 && u < 0.92);
            scrive(w * 0.25, h * 0.48, "il giro", Allinea::centro), scrive(w * 0.58, h * 0.12, "rovesciati..."), scrive(w * 0.70, h * 0.62, "...e si tira"), scrive(16, h * 0.91, "prima la velocità");
            break;
        }
        case Tema::formazione: {
            const Traccia_ p = [&](double q) { return Pt{w * 0.16 + w * 0.68 * q, h * 0.60 - h * 0.30 * std::sin(q * PI) * 0.8}; };
            linea(p, 0, 1), dove(p, 0.18 + u * 0.80, true, 1.0), dove(p, std::max(0.0, u * 0.80 + 0.02 + 0.02 * std::sin(t_ * 2)), true, 1.0);
            scrive(20, 14, "da 25 a 130 metri"), scrive(w - 18, h * 0.80, "se gira, si taglia dentro", Allinea::destra), scrive(20, h * 0.80, "gas a piccoli tocchi");
            break;
        }
        case Tema::tiro: {
            const Traccia_ p = [&](double q) { const double k = passo(0, 0.66, q), m = passo(0.66, 1, q); return Pt{24 + (w - 60) * q, h * 0.16 + h * 0.50 * k - (m > 0 ? h * 0.40 * m * m - h * 0.10 * std::sin(m * PI) * 0.8 : 0)}; };
            prato(h * 0.84), linea(p, 0, 1), dove(p, u, false);
            const double x = w * 0.78;
            gesso({x - 22, h * 0.84}, {x + 22, h * 0.84}, 3, 1);
            if (u > 0.42 && u < 0.64) for (int i = 0; i < 5; ++i) if (const double k = std::fmod(t_ * 3 + i * 0.2, 1.0); true) { const Pt a = p(u); gesso({a.x + (x - a.x) * k, a.y + (h * 0.84 - a.y) * k}, {a.x + (x - a.x) * (k + 0.03), a.y + (h * 0.84 - a.y) * (k + 0.03)}, 1, 1); }
            scrive(w * 0.30, h * 0.16, "picchiata dolce"), scrive(w * 0.26, h * 0.66, "raffiche corte, da vicino"), scrive(w - 14, h * 0.12, "e via, prima degli alberi", Allinea::destra);
            break;
        }
        default: {
            const Traccia_ p = [&](double q) {
                if (q < 0.30) return Pt{20 + w * 0.30 * q / 0.30, h * 0.80 - h * 0.58 * passo(0.06, 0.30, q)};
                if (q < 0.50) { const double g = 2 * PI * passo(0.30, 0.50, q); return Pt{20 + w * 0.30 + w * 0.07 * std::sin(g), h * 0.22 + h * 0.10 * (1 - std::cos(g)) + h * 0.05 * passo(0.30, 0.50, q)}; }
                if (q < 0.80) { const double g = 2 * PI * passo(0.50, 0.80, q); return Pt{20 + w * 0.30 + w * 0.36 * std::sin(g / 2) * 1.0, h * 0.27 + h * 0.13 * std::sin(g * 1.0) + h * 0.10 * passo(0.50, 0.80, q)}; }
                const double k = passo(0.80, 1, q);
                return Pt{20 + w * 0.30 + w * 0.52 * k, h * 0.37 + h * 0.42 * std::sin(k * PI / 2)};
            };
            prato(h * 0.84), linea(p, 0, 1), dove(p, u, false, 0.8), ti(w * 0.84, h * 0.93);
            scrive(18, 14, "1200 m"), scrive(w * 0.40, h * 0.08, "la spirale"), scrive(w * 0.72, h * 0.20, "l'otto"), scrive(w * 0.74, h * 0.62, "e giù, accanto alla T");
        }
    }
}

void LibroDiScuola::lezione(Tela& t) {
    const auto& p = Lezione::pagina(tema());
    testo(t, titolo_, PX0, 24, maiuscole(p.nome), NERO.in(1));
    lavagna(t, LAVAGNA);
    int y = LAVAGNA.y + LAVAGNA.h + 18;
    for (const auto& r : a_capo(medio_, p.serve, PX1 - PX0)) testo(t, medio_, PX0, y, r, NERO.in(1)), y += 15;
    y += 5;
    for (const auto& r : a_capo(piccolo_, std::string("Che cosa si fa. ") + p.come, PX1 - PX0)) testo(t, piccolo_, PX0, y, r, CUOIO.in(1)), y += 11;
    const int fy = 374;
    const Tela& q = foto();
    ombra(t, {PX0 - 1, fy - 5, q.larghezza() + 10, q.altezza() + 10}, 3, 3);
    for (int j = -5; j < q.altezza() + 5; ++j) for (int i = -5; i < q.larghezza() + 5; ++i) t.pixel(PX0 + 5 + i, fy + j, tono(TELA, 0.97, i + 500, j + 500));
    for (int j = 0; j < q.altezza(); ++j) std::memcpy(t.riga(fy + j) + PX0 + 5, q.riga(j), S(q.larghezza()));
    const int ax = PX0 + 236;
    testo(t, piccolo_, ax, fy - 2, "Con che aereo", CUOIO.in(2));
    testo(t, grande_, ax, fy + 14, "<", ROSSO.in(3)), testo(t, grande_, PX1 - 4, fy + 14, ">", ROSSO.in(3), Allinea::destra), testo(t, grande_, (ax + PX1) / 2, fy + 14, nome_aereo(aereo_), NERO.in(1), Allinea::centro);
    zone_.push_back({{ax - 6, fy + 8, 40, 28}, 1, 0}), zone_.push_back({{PX1 - 40, fy + 8, 46, 28}, 2, 0});
    const auto riga = voti_.di(tema(), aereo_);
    testo(t, piccolo_, ax, fy + 42, riga.volte == 0 ? "con questo, mai provata" : "con questo: " + std::to_string(riga.voto) + " su 30, " + (riga.volte == 1 ? "una volta" : std::to_string(riga.volte) + " volte"), CUOIO.in(1));
    if (aereo_solitario(aereo_)) testo(t, piccolo_, ax, fy + 54, "È svelto e atterra lungo: non è il primo da provare.", CUOIO.in(2));
    else if (aereo_ == 29) testo(t, piccolo_, ax, fy + 54, "Lento, largo, paziente: ci hanno imparato in tanti.", CUOIO.in(2));
    else if (aereo_idro(aereo_)) testo(t, piccolo_, ax, fy + 54, "Parte dall'acqua: qui si impara un altro mestiere.", CUOIO.in(2));
    else if (aereo_ == 10) testo(t, piccolo_, ax, fy + 54, "Il Camel non perdona: meglio dopo l'Hanriot.", CUOIO.in(2));
    else if (aereo_grande(aereo_)) testo(t, piccolo_, ax, fy + 54, "Tre motori e ventidue metri d'ala: tutto più lento.", CUOIO.in(2));
    const Rettangolo b{ax, fy + 76, PX1 - ax, 30};
    const bool si = voti_.aperta(tema());
    t.rettangolo_pieno(b.x, b.y, b.w, b.h, si ? OCRA.in(8) : TELA.in(8)), t.cornice(b.x, b.y, b.w, b.h, si ? ROSSO.in(3) : CUOIO.in(4));
    testo(t, stampo_, b.x + b.w / 2, b.y + 7, si ? "SI VOLA" : "NON ANCORA", si ? ROSSO.in(2) : CUOIO.in(4), Allinea::centro), zone_.push_back({b, 3, 0});
    testo(t, piccolo_, PX0, 510, avviso_t_ > 0 ? avviso_ : "frecce: lezione e aereo    Invio: si vola    Esc: indietro    in volo, l'automatico fa vedere come si fa", avviso_t_ > 0 ? ROSSO.in(3) : CUOIO.in(2));
}

void LibroDiScuola::pagella(Tela& t) {
    for (int y = 0; y < ALTEZZA_TELA; ++y) for (int x = 0; x < LARGHEZZA_TELA; ++x) if (retino(x, y) < 0.40) t.pixel(x, y, NERO.in(0));
    ombra(t, PAGELLA, 5, 5), foglio_bianco(t, PAGELLA, 0.94, 882);
    const int x0 = PAGELLA.x + 26, x1 = PAGELLA.x + PAGELLA.w - 26;
    int y = PAGELLA.y + 20;
    testo(t, piccolo_, (x0 + x1) / 2, y, aereo_britannico(aereo_) ? "Royal Flying Corps, Training Division" : aereo_idro(aereo_) ? aereo_nostro(aereo_) ? "Regia Marina, Scuola idrovolanti" : "k.u.k. Kriegsmarine, Seeflugschule" : aereo_nostro(aereo_) ? "Regio Esercito Italiano, Scuole Aviatori" : aereo_tedesco(aereo_) ? "Deutsche Luftstreitkräfte, Fliegerschule" : "k.u.k. Luftfahrtruppen, Fliegerschule", CUOIO.in(2), Allinea::centro), y += 16;
    testo(t, titolo_, (x0 + x1) / 2, y, "PAGELLA", NERO.in(1), Allinea::centro), y += 34;
    t.linea_orizzontale(x0, x1, y, CUOIO.in(2)), y += 12;
    testo(t, piccolo_, x0, y + 3, "lezione", CUOIO.in(2)), testo(t, grande_, x0 + 66, y, Lezione::pagina(tema()).nome, CIELO.in(1)), y += 24;
    testo(t, piccolo_, x0, y + 3, "aereo", CUOIO.in(2)), testo(t, grande_, x0 + 66, y, nome_aereo(aereo_), CIELO.in(1)), y += 34;
    const bool passa = !esito_.mostrata && esito_.voto >= Lezione::SUFFICIENTE;
    if (esito_.mostrata) testo(t, stampo_, x0, y, "L'HA FATTA L'ISTRUTTORE", ROSSO.in(3)), testo(t, piccolo_, x0, y + 22, "Si impara anche guardando, ma il voto lo prende chi tiene la barra.", CUOIO.in(1));
    else {
        testo(t, titolo_, x0, y - 2, std::to_string(esito_.voto) + " / 30", passa ? VERDE.in(2) : ROSSO.in(3));
        testo(t, grande_, x0 + 118, y + 3, giudizio(esito_.voto), CIELO.in(1));
        testo(t, piccolo_, x0, y + 28, esito_.prima == 0 ? "la prima volta che si scrive un voto qui" : esito_.voto > esito_.prima ? "meglio di prima: era " + std::to_string(esito_.prima) : "il migliore resta " + std::to_string(std::max(esito_.prima, esito_.voto)), CUOIO.in(1));
    }
    if (!esito_.mostrata && t_ > 0) timbro(t, stampo_, x1 - 2, y + 2, passa ? "PROMOSSO" : "SI RIPETE", passa ? VERDE.in(2) : ROSSO.in(3), 92);
    y += 52;
    testo(t, medio_, x0, y, "Osservazioni", ROSSO.in(2)), y += 18;
    if (!esito_.perche.empty()) for (const auto& r : a_capo(medio_, esito_.perche, x1 - x0)) testo(t, medio_, x0, y, r, NERO.in(1)), y += 15;
    int n = 0;
    for (const auto& q : esito_.note) {
        if (++n > 6) break;
        testo(t, medio_, x0, y, taglia(medio_, q.testo, x1 - x0 - 44), CIELO.in(1));
        char s[24];
        std::snprintf(s, sizeof s, "−%.0f", std::max(1.0, std::round(q.punti)));
        testo(t, medio_, x1, y, s, ROSSO.in(3), Allinea::destra), y += 15;
    }
    if (esito_.perche.empty() && esito_.note.empty()) testo(t, medio_, x0, y, "Niente da dire. L'istruttore ha già acceso la pipa.", CIELO.in(1));
    static const char* const TASTI[]{"Un'altra volta", "La prossima", "Al registro"};
    int x = x0;
    for (int i = 0; i < 3; ++i) {
        const int w = (x1 - x0 - 16) / 3, by = PAGELLA.y + PAGELLA.h - 44;
        const bool qui = tasto_ == i;
        if (qui) t.rettangolo_pieno(x, by, w, 24, OCRA.in(8));
        t.cornice(x, by, w, 24, qui ? ROSSO.in(3) : CUOIO.in(3)), testo(t, medio_, x + w / 2, by + 7, TASTI[i], qui ? ROSSO.in(2) : NERO.in(1), Allinea::centro);
        zone_.push_back({{x, by, w, 24}, 4, i}), x += w + 8;
    }
}

void LibroDiScuola::disegna(Tela& t) {
    t = tavolo_, zone_.clear();
    elenco(t), lezione(t);
    if (pagella_) pagella(t);
}

}  // namespace kots
