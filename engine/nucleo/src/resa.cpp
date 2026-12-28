#include "nucleo/resa.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/avversario.hpp"

namespace kots {

const char* nome_di(Sentenza s) {
    static constexpr const char* N[]{"", "lo lascia andare", "lo segue giù senza sparare", "continua a colpirlo"};
    return N[static_cast<std::size_t>(s)];
}

bool avvitato(const Velivolo& v) { return !v.a_terra && std::abs(v.alfa) > 0.23 && std::abs(v.w.x) > 1.9; }
bool battuto(const Velivolo& v, double l) {
    if (v.a_terra || v.rottame || !v.comandabile() || v.fuoco_massimo() > 0.12) return true;
    if (v.senza_motore() || (l < 450 && v.motore.giri < 0.25 * v.motore.giri0 && !v.scheda().grande())) return true;
    if (l < 350 && v.cenno.che == Gesto::resa && v.cenno.in_corso(v.tempo)) return true;
    for (const auto& p : v.parti) if (p.tipo == Tipo::ala && !p.attiva) return true;
    return false;
}

bool Ripiego::pensa(const Velivolo& io, Scena& s, double male, double cuore, double prudenza) {
    if (scelto || io.a_terra) return scelto;
    if (s.t < prossimo_ || casa_m < -1e8) return false;
    prossimo_ = s.t + 1;
    if (umore_ < 0) umore_ = s.caso.uniforme();
    if (male < 0.45) return false;
    // quanto mi resta? Il sangue, l'acqua, l'olio, un'ala che cede: lo si giudica a occhio, e chi ha cuore si dà più tempo di quello che ha
    const auto& u = io.pilota;
    utile = 1e9;
    if (u.emorragia > 2e-4) utile = std::min(utile, std::max(0.0, u.sangue - 3.3) / u.emorragia);
    if (u.coscienza < 0.75) utile = std::min(utile, 45.0);
    if (u.ustioni > 0.25 || u.forza_braccia() < 0.45) utile = std::min(utile, 150.0);
    if (io.perde_acqua(0.04)) utile = std::min(utile, 170.0);
    if (io.olio_che_esce() > 0.02) utile = std::min(utile, 260.0);
    if (io.motore.resa() < 0.45) utile = std::min(utile, 140.0);
    if (io.motore.usura > 0.6) utile = std::min(utile, 120.0);
    for (const auto& p : io.parti)
        if (p.tipo == Tipo::ala) {
            const double regge = std::min(p.giunto.vivo[0], p.giunto.due ? p.giunto.vivo[1] : 1.0) * p.sano;
            if (!p.attiva) utile = std::min(utile, 20.0);
            else if (regge < 0.45) utile = std::min(utile, 60.0);
        }
    utile *= 0.65 + 0.7 * cuore + 0.3 * (umore_ - 0.5);
    serve = std::max(0.0, casa_m) / (0.72 * io.scheda().storia.vmax_kmh / 3.6);
    if (casa_m <= 0) return scelto = utile < 200 + 240 * prudenza;                     // sui propri campi si scende volentieri
    // di là vuol dire prigionia: ci si prova finché c'è una speranza, e i più ostinati anche oltre
    return scelto = utile < serve * (0.55 + 0.6 * prudenza) - 25 * cuore;
}

void Ripiego::mano(const Velivolo& io, double alto, double guida, Comandi& c) const {
    const double h = alto - io.sulle_ruote();
    if (io.a_terra || h > 70) return;
    const double debole = std::clamp(1.2 * (1 - io.pilota.coscienza) + 0.7 * (1 - io.pilota.forza_braccia()) + 0.6 * (1 - io.vista()), 0.0, 1.0);
    const double k = std::clamp(1.0 * (1 - guida) * (1 - guida) + 0.8 * debole, 0.0, 1.0) * liscio(70, 25, h), f = io.numero * 1.7, u = umore_ < 0 ? 0.5 : umore_;
    c.beccheggio += k * (0.34 * std::sin(io.tempo * 1.9 + f) + 0.75 * (u - 0.5) * liscio(16, 3, h));      // la richiamata: presto o tardi
    c.rollio += k * 0.55 * std::sin(io.tempo * 1.3 + 2 * f), c.imbardata += k * 0.45 * std::sin(io.tempo * 0.8 + 3 * f);
    c.rollio = std::clamp(c.rollio, -1.0, 1.0), c.beccheggio = std::clamp(c.beccheggio, -1.0, 1.0), c.imbardata = std::clamp(c.imbardata, -1.0, 1.0);
}

// Che cosa farne. Dipende da chi è, da quello che ha appena passato, e da quello che vede: nessuna regola valeva per tutti
void Avversario::giudica(const Velivolo& io, const Velivolo& lui, Scena& s, double l) {
    const double rabbia = std::min(1.0, rancore) + 0.22 * liscio(35, 150, mischia) + 0.10 * std::min(1.0, 0.1 * raffiche);        // il compagno caduto, i minuti a girare a vuoto, i nastri sprecati
    const bool resa = l < 350 && lui.cenno.che == Gesto::resa && lui.cenno.in_corso(lui.tempo);
    const bool perduto = lui.rottame || !lui.comandabile() || lui.fuoco_massimo() > 0.35;
    double voglia = 0.10 + 0.75 * accanimento + 0.45 * rabbia - 0.15 * disciplina;
    if (!perduto && !lui.a_terra) voglia += 0.12 * (1 - prudenza);                      // plana ancora: potrebbe tornare a casa, o averci ingannati
    if (perduto) voglia -= 0.18;                                                       // non c'è più niente da aggiungere
    if (resa) voglia -= 0.30 * (1 - accanimento);
    if (lui.a_terra) voglia = -1;
    voglia += s.caso.uniforme(-0.22, 0.22);
    if (voglia > 0.55) sentenza = Sentenza::finisce;
    else if (!lui.a_terra && s.caso.uniforme() < 0.22 + 0.35 * occhi() + 0.25 * accanimento && io.pos.z - s.terra(io.pos) > sotto + 250) sentenza = Sentenza::segue;     // per esserne sicuro, e perché la vittoria sia riconosciuta
    else sentenza = Sentenza::lascia;
    ++sentenze[static_cast<std::size_t>(sentenza)];
}

}  // namespace kots
