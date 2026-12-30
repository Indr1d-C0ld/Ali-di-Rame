// Il fuoco: cresce, corre sottovento, mangia la tela e indebolisce il legno, arriva al pilota. I ritmi sono [S].

#include <algorithm>

#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
}  // namespace

void Velivolo::fiamme(double dt, Ambiente& a) {
    bool brucia = false;
    for (const auto& p : parti) brucia |= p.attiva && p.fuoco > 0;
    if (!brucia) return;
    const double lato = std::sin(beta) * velocita, fila = liscio(20, 60, velocita);
    const double riparo = 1 - 0.75 * liscio(2, 7, std::abs(lato));   // scivolando d'ala la fiamma esce di fianco
    for (std::size_t k = 0; k < serbatoi.size(); ++k)
        if (parti[S(serbatoi[k].parte)].attiva && parti[S(serbatoi[k].parte)].fuoco > 0.1) cuoce(k, dt, a);
    static thread_local std::vector<double> cresce;
    cresce.assign(parti.size(), 0.0);
    for (std::size_t i = 0; i < parti.size(); ++i) {
        auto& p = parti[i];
        if (!p.attiva || p.fuoco <= 0) continue;
        const bool tela = p.tipo == Tipo::ala || p.tipo == Tipo::fusoliera || p.tipo == Tipo::alettone || p.tipo == Tipo::equilibratore || p.tipo == Tipo::stabilizzatore ||
                          p.tipo == Tipo::deriva || p.tipo == Tipo::timone;
        double esca = std::max(0.0, 0.55 - p.bruciato) * (p.interna && p.tipo != Tipo::serbatoio ? 0.3 : 1.0) * (1 - 0.45 * bagnato) + 0.22 * p.unto * (1 - p.bruciato);   // la tela fradicia stenta, quella unta corre
        for (auto& t : serbatoi)
            if (t.parte == static_cast<int>(i)) esca += t.kg > 0 ? 0.9 : 0.0, t.kg = std::max(0.0, t.kg - 0.10 * p.fuoco * dt);
        if (p.tipo == Tipo::motore) esca = comandi.benzina && !comandi.escluso[S(p.gruppo)] && benzina() > 0 ? 0.6 : 0.05;
        if (static_cast<int>(i) == id.fus && fumo_benzina > 0.002) esca += 0.7;
        if (auto& m = motore_n(p.gruppo); p.tipo == Tipo::serbatoio_olio && m.olio_kg > 0.1) esca += 0.45, m.olio_kg = std::max(0.0, m.olio_kg - 0.05 * p.fuoco * dt);
        // l'aria forte alimenta il fuoco grande e spegne quello piccolo
        const double soffio = p.fuoco < 0.35 ? -0.30 * fila : 0.12 * fila;
        p.fuoco = std::clamp(p.fuoco + dt * ((esca - 0.30) * 0.45 + soffio * 0.4), 0.0, 1.0);
        p.bruciato = std::min(1.0, p.bruciato + dt * p.fuoco * (tela ? 0.030 : p.tipo == Tipo::serbatoio ? 0.045 : 0.012));
        p.tela = std::max(0.0, p.tela - dt * p.fuoco * 0.22 * (1 - 0.4 * bagnato));
        if (p.tipo != Tipo::motore && p.tipo != Tipo::corpo && p.tipo != Tipo::serbatoio) p.sano = std::max(0.0, std::min(p.sano, 1.05 - p.bruciato * 1.25));
        for (std::size_t j = 0; j < parti.size(); ++j) {   // a contatto e sottovento
            const auto& r = parti[j];
            if (j == i || !r.attiva || r.tipo == Tipo::corpo) continue;
            const V3 s = r.cg - p.cg;
            const double d = std::max(0.0, norma(s) - norma(p.semi) - norma(r.semi) * 0.6);
            if (d > 0.7) continue;
            const double poppa = s.x < 0 ? (1.0 + 1.2 * fila) * (std::abs(s.y) < 0.6 ? riparo : 1.0) : 0.35, traverso = 1 + std::clamp(-s.y * lato * 0.05, -0.8, 1.2);
            const double presa = r.tipo == Tipo::ala || r.tipo == Tipo::alettone ? 0.35 : 1.0;   // l'aria porta le fiamme indietro, non lungo l'ala
            cresce[j] = std::max(cresce[j], p.fuoco * poppa * traverso * (1 - d / 0.7) * 0.10 * presa * (1 - 0.5 * bagnato) * (1 + 0.8 * r.unto));
        }
    }
    for (std::size_t j = 0; j < parti.size(); ++j) {
        auto& r = parti[j];
        if (cresce[j] <= 0 || r.fuoco > 0 || r.bruciato > 0.5) continue;
        if (a.caso->uniforme() < cresce[j] * dt * 2.0) {
            r.fuoco = 0.36;
            if (a.cronaca && (r.tipo == Tipo::ala || r.tipo == Tipo::fusoliera || r.tipo == Tipo::serbatoio)) a.cronaca->scrivi(numero, "il fuoco raggiunge: " + r.nome, Evento::Peso::grave);
        }
    }
    // le fiamme dal davanti arrivano addosso al pilota, a meno di scivolare d'ala; chi sta dietro ne prende meno
    const double davanti = std::max(parti[S(id.fus)].attiva ? parti[S(id.fus)].fuoco : 0.0, parti[S(serbatoi[0].parte)].attiva ? parti[S(serbatoi[0].parte)].fuoco : 0.0) * fila * riparo;
    const double qui = parti[S(id.abitacolo)].attiva ? parti[S(id.abitacolo)].fuoco : 0.0;
    if (!scheda_->larga()) {
        scotta(pilota, "il pilota", davanti, qui, dt, a);
        if (id.torace2 >= 0) scotta(osservatore, "l'osservatore", 0.6 * davanti, qui, dt, a);
        return;
    }
    if (scheda_->bimotore()) {     // i motori stanno sulle ali, e il loro fuoco passa di fianco; ma i serbatoi stanno sotto i piloti, e la vampa corre indietro verso il mitragliere
        double taniche = 0;
        for (const auto& t : serbatoi) if (parti[S(t.parte)].attiva && parti[S(t.parte)].genitore != id.centro) taniche = std::max(taniche, parti[S(t.parte)].fuoco);
        const double muso = parti[S(id.fus)].attiva ? parti[S(id.fus)].fuoco : 0.0, poppa = id.castello >= 0 && parti[S(id.castello)].attiva ? parti[S(id.castello)].fuoco : 0.0;
        if (scheda_->gotha()) {    // qui i serbatoi stanno alle spalle di chi pilota: la vampa gli scappa via, e corre addosso a chi sta a poppa
            scotta(pilota, nome_uomo(0), muso * fila * riparo, std::max(qui, 0.25 * taniche), dt, a), scotta(osservatore, nome_uomo(1), 0, muso, dt, a);
            scotta(seguito[0], nome_uomo(2), std::max(taniche, qui) * fila * riparo, poppa, dt, a);
            return;
        }
        scotta(pilota, nome_uomo(0), davanti, std::max(qui, 0.7 * taniche), dt, a), scotta(seguito[1], nome_uomo(3), davanti, std::max(qui, 0.7 * taniche), dt, a);
        scotta(osservatore, nome_uomo(1), 0, muso, dt, a), scotta(seguito[0], nome_uomo(2), 0.7 * std::max(taniche, qui) * fila * riparo, poppa, dt, a);
        return;
    }
    // sulla navicella è il contrario: motori e serbatoi stanno dietro i piloti, e la vampa va addosso a chi sta in piedi sul castello di poppa
    auto arde = [&](int i) { return i >= 0 && parti[S(i)].attiva ? parti[S(i)].fuoco : 0.0; };
    double taniche = 0;
    for (const auto& t : serbatoi) taniche = std::max(taniche, arde(t.parte));
    const double sotto = std::max({taniche, arde(id.fus), arde(id.motore)});
    scotta(pilota, nome_uomo(0), 0.15 * taniche * (1 - fila), qui, dt, a), scotta(seguito[1], nome_uomo(3), 0.15 * taniche * (1 - fila), qui, dt, a);
    scotta(osservatore, nome_uomo(1), 0, arde(id.prua), dt, a), scotta(seguito[0], nome_uomo(2), sotto * misto(0.6, 1.0, fila) * riparo, arde(id.castello), dt, a);
}

void Velivolo::scotta(Pilota& u, const char* chi, double davanti, double qui, double dt, Ambiente& a) {
    if (!u.presente || !u.vivo) return;
    const double prima = u.ustioni;
    u.ustioni += dt * (0.020 * davanti + 0.075 * qui);
    u.dolore = std::min(1.0, u.dolore + dt * 0.3 * (qui + 0.4 * davanti));
    if (prima < 0.2 && u.ustioni >= 0.2 && a.cronaca) a.cronaca->scrivi(numero, std::string(chi) + " è ustionato", Evento::Peso::grave);
    if (qui > 0.35) u.trachea = std::max(0.1, u.trachea - dt * 0.022 * qui);      // chi sta nelle fiamme le respira
    if (u.ustioni > 0.35)
        for (auto& m : u.mano) m = std::min(m, std::max(0.0, 1.3 - 1.6 * u.ustioni));
    if (u.ustioni >= 1) {
        u.vivo = false, u.coscienza = 0, u.causa = "le ustioni";
        if (a.cronaca) a.cronaca->scrivi(numero, std::string(chi) + " è morto: le ustioni", Evento::Peso::fine);
    }
}

}  // namespace kots
