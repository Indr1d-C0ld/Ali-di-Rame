// Il corpo: forza, ferite, sangue, coscienza, urti. Le regole sono le stesse per chi vola e per chi sta a terra. Le probabilità sono [S].

#include <algorithm>

#include "nucleo/anatomia.hpp"
#include "nucleo/sangue.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
}  // namespace

double Pilota::forza_braccia() const {
    const double s = braccio[0] * mano[0], d = braccio[1] * mano[1];
    return std::max(s, d) * 0.65 + std::min(s, d) * 0.35 - 0.25 * dolore * std::max(0.0, 1 - std::max(s, d));
}
double Pilota::polso() const {
    if (!vivo) return 0;
    const double manca = 1 - sangue / pieno;
    return (74 + 75 * liscio(0.08, 0.38, manca) + 25 * dolore) * (1 - 0.75 * liscio(0.40, 0.50, manca)) * liscio(0.0, 0.4, pompa);
}
double Pilota::forza_gamba(int lato) const {
    const std::size_t k = lato != 0 ? 1 : 0;
    return std::max(0.10, gamba[k] * piede[k]);   // l'altra gamba può tirare la staffa
}

const char* gravita(double J) { return J > 380 ? "ferita grave" : J > 140 ? "ferita" : "ferita leggera"; }
const char* gravita(double J, const Pilota& u) {
    const double perde = u.lesioni.empty() ? 0.0 : static_cast<double>(u.lesioni.back().flusso);      // a 0,008 litri al secondo si sviene in quattro o cinque minuti
    return perde > 0.008 ? "ferita grave" : perde > 0.003 && J <= 140 ? "ferita" : gravita(J);
}

const char* ferisci(Pilota& u, Membro m, int lato, double J, Casuale& c) {
    const double g = std::clamp(J / 600.0, 0.15, 1.4), x = c.uniforme();   // gravità
    const std::size_t k = lato > 0 ? 0 : 1;
    u.dolore = std::min(1.0, u.dolore + 0.35 * g);
    switch (m) {
        case Membro::testa:
            if (x < 0.25 + 0.75 * g) return "colpito alla testa";
            u.coscienza = std::min(u.coscienza, 0.1), u.emorragia += 0.002;
            break;
        case Membro::collo: u.emorragia += 0.020 * g; break;
        case Membro::torace:
            if (x < 0.30 * g) return "colpito al torace";
            u.emorragia += 0.013 * g, u.ossigeno = std::max(0.4, u.ossigeno - 0.25 * g);
            break;
        case Membro::addome: u.emorragia += 0.008 * g; break;
        case Membro::braccio: case Membro::avambraccio: u.braccio[k] = std::max(0.0, u.braccio[k] - c.uniforme(0.5, 1.1) * g), u.emorragia += (x < 0.15 ? 0.010 : 0.0015) * g; break;
        case Membro::mano: u.mano[k] = std::max(0.0, u.mano[k] - c.uniforme(0.6, 1.2) * g), u.emorragia += 0.0008; break;
        case Membro::coscia: u.gamba[k] = std::max(0.0, u.gamba[k] - c.uniforme(0.4, 1.0) * g), u.emorragia += (x < 0.18 ? 0.020 : 0.0025) * g; break;
        case Membro::gamba: u.gamba[k] = std::max(0.0, u.gamba[k] - c.uniforme(0.4, 1.0) * g), u.emorragia += 0.0018 * g; break;
        case Membro::piede: u.piede[k] = std::max(0.0, u.piede[k] - c.uniforme(0.5, 1.1) * g), u.emorragia += 0.0008; break;
        case Membro::nessuno: break;
    }
    return nullptr;
}

Esito_f dissangua(Pilota& u, double dt, double meta, double aiuto) {
    u.orologio += dt, u.svenuto = std::max(0.0, u.svenuto - dt);
    if (u.emorragia > 0) {                                   // meno sangue, meno pressione, meno ne esce; ogni ferita ha la sua parte
        const double esce = std::min(u.sangue, u.emorragia * dt * std::max(0.15, pressione(u)));
        u.sangue -= esce;
        float tutte = 0;
        for (const auto& l : u.lesioni) tutte += l.flusso;
        if (tutte > 0) for (auto& l : u.lesioni) l.versati += static_cast<float>(esce) * l.flusso / tutte;
    }
    if (u.pompa < 0.35 && (u.pompa -= 0.012 * dt) <= 0) return u.causa = "colpito al cuore", Esito_f::muore;       // il cuore bucato batte ancora per qualche secondo
    if (const double aria = u.respiro(); aria < u.ossigeno) u.ossigeno += (aria - u.ossigeno) * dt / 45.0;       // il polmone si affloscia in un minuto o due
    if (u.ossigeno < 0.20) return u.causa = "soffocato", Esito_f::muore;
    meta *= liscio(0.05, 0.55, u.pompa) * liscio(0.12, 0.50, u.ossigeno);
    if (u.svenuto > 0) meta = std::min(meta, 0.05);
    u.emorragia *= std::exp(-dt * aiuto / 400.0);   // coagula, e si preme sulla ferita
    if (u.sangue < 2.6) return u.causa = "dissanguato", Esito_f::muore;
    const double prima = u.coscienza;
    u.coscienza += (meta * liscio(2.9, 3.9, u.sangue) - u.coscienza) * dt / (meta * liscio(2.9, 3.9, u.sangue) > u.coscienza ? 9.0 : 3.0);
    return prima > 0.25 && u.coscienza <= 0.25 ? Esito_f::sviene : Esito_f::niente;
}

void Velivolo::ferita(int parte, double J, Ambiente& a) {
    const auto& p = parti[S(parte)];
    Pilota& u = uomo(p.posto);
    if (!u.presente) return;
    if (a.cronaca && u.vivo) a.cronaca->scrivi(numero, std::string(gravita(J)) + (p.posto ? ": " : " del pilota: ") + p.nome, Evento::Peso::grave);
    const char* fine = ferisci(u, p.membro, p.lato, J, *a.caso);
    if (!fine || !u.vivo) return;
    u.vivo = false, u.coscienza = 0, u.causa = fine;
    if (a.cronaca) a.cronaca->scrivi(numero, std::string(nome_uomo(p.posto)) + " è morto: " + fine, Evento::Peso::fine);
}

double Velivolo::trafitto(int parte, Palla& b, V3 entra, Ambiente& a) {
    const auto& p = parti[S(parte)];
    Pilota& u = uomo(p.posto);
    const V3 prima = b.p;
    b.p = entra;
    const Trafitto t = trafiggi(u, p.membro, p.lato, assi_membro(p), b, *a.caso);
    b.p = prima;
    if (!t.preso) return -1;
    if (!u.presente || !u.vivo) return t.ceduta;
    if (a.cronaca) a.cronaca->scrivi(numero, std::string(t.striscio ? "ferita leggera" : gravita(t.ceduta, u)) + (p.posto ? ": " : " del pilota: ") + p.nome + (t.peggio != -1 ? ", " + racconta(t, p.membro, p.lato) : ""), Evento::Peso::grave);
    if (t.fine) {
        u.vivo = false, u.coscienza = 0, u.causa = t.fine;
        if (a.cronaca) a.cronaca->scrivi(numero, std::string(nome_uomo(p.posto)) + " è morto: " + t.fine, Evento::Peso::fine);
    }
    return t.ceduta;
}

void Velivolo::alza_prua(double quanto) {      // si alza o si siede: con lui si sposta quello che un colpo può trovare
    const double z = scheda_->alzata() * (quanto - ritto);
    ritto = quanto;
    for (auto& p : parti) if (p.tipo == Tipo::corpo && p.posto == 1) p.cg.z += z, p.giunto.pos.z += z;
}

void Velivolo::fisiologia(double dt, Ambiente& a) {
    if (scheda_->a_prua() && osservatore.presente)
        if (const double vuole = in_piedi && in_se(1) ? 1.0 : 0.0; vuole != ritto) alza_prua(vuole > ritto ? std::min(vuole, ritto + dt / 0.9) : std::max(vuole, ritto - dt / 0.7));
    for (std::size_t k = 0; k < id.toraci.size(); ++k)
        if (k == 0 || id.toraci[k] >= 0) vive(uomo(static_cast<int>(k)), id.toraci[k], nome_uomo(static_cast<int>(k)), dt, a);
    if (const int g = chi_guida(); g != guida_ && !rottame) {     // due piloti affiancati: se uno si abbandona, l'altro ha già il volante in mano
        guida_ = g;
        if (a.cronaca && in_se(g)) a.cronaca->scrivi(numero, g ? "prende il volante il secondo pilota" : "il pilota riprende il volante", Evento::Peso::grave);
    }
}

void Velivolo::vive(Pilota& u, int torace, const char* chi, double dt, Ambiente& a) {
    if (!u.presente || !u.vivo) return;
    const std::string lui = chi;
    auto muore = [&](const std::string& s) {
        u.vivo = false, u.coscienza = 0, u.causa = s;
        if (a.cronaca) a.cronaca->scrivi(numero, lui + " è morto: " + s, Evento::Peso::fine);
    };
    const double alta = isa(pos.z).p < 54000 ? 0.75 : 1.0;   // oltre 5.000 m senza ossigeno
    const double g = std::abs(carico);
    u.fatica = std::max(0.0, u.fatica + dt * (g > 4.5 ? g - 4.5 : -1.0));
    const Esito_f e = dissangua(u, dt, alta * misto(0.5, 1.0, u.ossigeno) * (1 - 0.8 * liscio(4, 8, u.fatica)) * (1 - 0.15 * u.dolore));
    if (!u.lesioni.empty()) {                                // quello che il vento porta via dal bordo dell'abitacolo: chi è preso alla testa sta fuori, chi è preso alle gambe sanguina sul pavimento [S]
        double fuori = 0;
        for (const auto& l : u.lesioni) {
            const double parte = l.membro == Membro::testa || l.membro == Membro::collo ? 0.35 : l.membro == Membro::torace ? 0.10 : l.membro == Membro::braccio || l.membro == Membro::avambraccio ? 0.14 : l.membro == Membro::mano ? 0.10 : 0.0;
            fuori += parte * (static_cast<double>(l.versati) + (l.striscio ? 0.004 : 0.03));      // lo spruzzo del colpo, e poi quello che cola
        }
        if (fuori > u.colato + 1e-7) {
            const double nuovo = (fuori - u.colato) / fuori;
            u.nel_vento += (liscio(8, 25, norma(vel)) - u.nel_vento) * nuovo, u.colato = fuori, u.colato_t = tempo;
        }
    }
    if (e == Esito_f::muore) return muore(u.causa);
    if (e == Esito_f::sviene && a.cronaca) a.cronaca->scrivi(numero, lui + " perde conoscenza", Evento::Peso::grave);
    // urti
    if (torace < 0) return;
    const double x = u.urto_max;
    u.urto_max = 0;
    if (x < 12) return;
    const double schiaccia = parti[S(id.abitacolo)].attiva ? parti[S(id.abitacolo)].corsa_schiacciata : 0.3;
    // c'è chi esce sulle sue gambe da un rottame e chi muore in un atterraggio storto: come è preso, dove batte, quanto è robusto [S: uno su tre sta oltre un quarto in più o in meno]
    if (u.tempra <= 0) u.tempra = std::exp(0.5 * (a.caso->uniforme(-1, 1) + a.caso->uniforme(-1, 1) + a.caso->uniforme(-1, 1)) * 0.5);
    const double g2 = x * (1 + 2.5 * schiaccia) / u.tempra;
    if (g2 > 75) return muore("l'urto");
    if (g2 > 28) {
        sbatte(u, g2, *a.caso);
        if (a.cronaca) a.cronaca->scrivi(numero, lui + (g2 > 45 ? " è ferito gravemente nell'urto" : " è ferito nell'urto"), Evento::Peso::grave);
    }
}

}  // namespace kots
