// Il serbatoio nel fuoco. Scoppia in due modi: il vapore che ha dentro è quello giusto e una fiamma o una palla lo trova,
// oppure le saldature all'asciutto cedono di colpo sulla benzina che bolle. I conti e le fonti sono nel dossier 53.

#include <algorithm>

#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr double RHO = 720;                // kg/m³
constexpr double FIAMMA = 6.0e4;           // W/m² che una fiamma di benzina dà alla lamiera che avvolge [S: fra 50 e 100 kW/m²]
constexpr double ASCIUTTA = 9;             // s perché l'ottone da 0,8 mm senza benzina dietro arrivi a 183 °C, dove lo stagno fonde [C]
constexpr double BAGNATA = 110;            // la benzina che bolle dall'altra parte tiene fredda la lamiera [S]
}  // namespace

double tensione_vapore(double gradi) { return 48 * std::exp(-3600 * (1 / (gradi + 273.15) - 1 / 310.95)); }      // kPa [C, dossier 07 §3.3]
double infiammabile(double vapore) { return liscio(0.013, 0.022, vapore) * (1 - liscio(0.045, 0.071, vapore)); }

void Velivolo::respira(Serbatoio& t, double dt) {
    if (t.gradi < -200) t.gradi = gradi_, t.vapore = -1;
    t.gradi += (gradi_ - t.gradi) * dt / (300 + 60 * t.kg);           // quaranta chili ci mettono tre quarti d'ora a raffreddarsi: la benzina porta in quota il caldo del campo [S]
    const double fuori = isa(pos.z).p / 1000 + (t.pressione ? t.aria * 101.3 : 0.0);
    const double satura = std::min(1.0, tensione_vapore(t.gradi) / fuori);
    if (t.vapore < 0) t.vapore = satura;
    const double vuoto = std::max(5e-4, (t.capienza - t.kg) / RHO);
    const double entra = t.perdita / RHO + 0.12 * t.sfiato * velocita;     // l'aria che prende il posto della benzina, e quella che il vento soffia nei fori [S]
    const double fa = t.kg > 0.05 ? dt / 25 : 0.0, porta_via = dt * entra / vuoto;
    t.vapore = (t.vapore + fa * satura) / (1 + fa + porta_via);
}

void Velivolo::cuoce(std::size_t k, double dt, Ambiente& a) {
    auto& t = serbatoi[k];
    auto& p = parti[S(t.parte)];
    if (t.aperto || t.capienza <= 0 || p.sano < 0.3) return;
    const double livello = std::clamp(t.kg / t.capienza, 0.0, 1.0);
    // la fiamma torna indietro da un foro: succede solo se dentro il vapore è quello giusto, cioè col freddo o a serbatoio quasi vuoto e bucato
    if (t.sfiato > 0 && a.caso->uniforme() < 0.5 * dt * p.fuoco * infiammabile(t.vapore) * std::min(1.0, t.sfiato / 5e-5)) {
        const double litri = (t.capienza - t.kg) / RHO * 1000;
        return scoppia_serbatoio(k, std::min(t.kg, 0.3 * t.kg + 0.2), 0.0004 * std::min(80.0, litri), a);
    }
    if (t.kg > 0.05) t.gradi = std::min(105.0, t.gradi + dt * FIAMMA * p.fuoco * 0.5 * t.superficie * std::max(0.1, livello) / (2100 * t.kg + 3000));
    if (t.regge <= 0) {                                               // quanta della lamiera sta nella fiamma: dipende dalle cappotte, dal foro, da dove brucia. Di solito poca [S]
        const double avvolta = a.caso->uniforme();
        t.regge = a.caso->uniforme(0.7, 1.3) / std::max(0.02, avvolta * avvolta);
    }
    const double lambita = misto(1.0, 0.33, liscio(10, 45, velocita));       // in volo il vento porta la fiamma dietro, a terra ci sta sotto: per questo a terra i serbatoi scoppiano più spesso [F, NACA TM 628]
    t.cotto += dt * p.fuoco * lambita * ((1 - livello) / ASCIUTTA + livello / BAGNATA);
    if (t.cotto < t.regge) return;
    t.aperto = true;
    if (t.kg < 0.3) return;                                           // vuoto: si apre e basta
    // quanta se ne va in vapore appena la lamiera cede: tanta di più quanto più bolle. I fori di prima l'hanno già lasciata sfogare
    const double sfogata = liscio(0.6e-4, 3.2e-4, t.sfiato), kg = t.kg * std::clamp(0.10 + 0.005 * (t.gradi - 25), 0.10, 0.45);
    if (a.caso->uniforme() < 0.92 * (1 - sfogata)) return scoppia_serbatoio(k, kg, 0.012, a);
    t.buchi.push_back({a.caso->uniforme(0.0, 0.5), 4.0e-4});
    if (a.cronaca) a.cronaca->scrivi(numero, "il fuoco apre le saldature: " + p.nome, Evento::Peso::grave);
    divampa(k, 0.4 * kg, a);
}

void Velivolo::divampa(std::size_t k, double kg, Ambiente& a) {
    auto& t = serbatoi[k];
    auto& p = parti[S(t.parte)];
    kg = std::min(kg, t.kg);
    t.kg -= kg, vampata += kg, dove_vampa = in_mondo(p.cg), p.fuoco = 1;
    if (kg < 0.2) return;
    // una palla di fuoco larga 5,8 metri per radice cubica di chilo [F: Roberts, dossier 53]: chi sta a un metro ci sta dentro, per il tempo che il vento la porta via
    const double raggio = 2.9 * std::cbrt(kg), dura = 0.45 * std::cbrt(kg) * misto(1.0, 0.35, liscio(5, 40, velocita));
    for (std::size_t u = 0; u < id.toraci.size(); ++u) {
        Pilota& x = uomo(static_cast<int>(u));
        if ((u && id.toraci[u] < 0) || !x.presente || !x.vivo) continue;
        const double quanto = liscio(raggio, 0.4 * raggio, norma(in_mondo(parti[S(id.toraci[u])].cg) - dove_vampa));
        x.ustioni = std::min(0.98, x.ustioni + 0.45 * dura * quanto), x.dolore = std::min(1.0, x.dolore + quanto);
    }
    for (auto& r : parti)
        if (r.attiva && !r.interna && norma(in_mondo(r.cg) - dove_vampa) < 0.5 * raggio && a.caso->uniforme() < 0.5) r.tela = std::max(0.0, r.tela - 0.25), r.fuoco = std::max(r.fuoco, 0.38 * (1 - bagnato));
}

// Squarcia chi gli sta attorno: la fusoliera che lo porta, i montanti di cabina, l'attacco delle ali. Che cosa si stacca poi lo decidono i carichi
void Velivolo::scoppia_serbatoio(std::size_t k, double kg, double tritolo, Ambiente& a) {
    auto& t = serbatoi[k];
    auto& p = parti[S(t.parte)];
    if (a.cronaca) a.cronaca->scrivi(numero, "scoppia il " + p.nome, Evento::Peso::fine);
    ++scoppi, t.aperto = true, p.sano = 0.05, p.tela = 0;
    const double forte = std::clamp(tritolo / 0.02 + kg / 25, 0.25, 1.3);
    divampa(k, kg, a);
    pressione(in_mondo(p.cg), tritolo, a);
    for (auto& r : parti)
        if (r.attiva && r.tipo != Tipo::corpo && norma(r.cg - p.cg) < 0.9 + 0.3 * forte && (r.tipo == Tipo::fusoliera || r.tipo == Tipo::cabana || r.tipo == Tipo::ala)) {
            const double via = forte * a.caso->uniforme(0.15, 0.75);
            r.sano = std::max(0.0, r.sano - via), r.tela = std::max(0.0, r.tela - 0.4), r.fuoco = std::max(r.fuoco, 0.4);
            for (double& c : r.giunto.crepa) c = std::min(1.0, c + 0.6 * via);
        }
    for (std::size_t u = 0; u < id.toraci.size(); ++u) {
        Pilota& x = uomo(static_cast<int>(u));
        if ((u && id.toraci[u] < 0) || !x.presente || !x.vivo || norma(parti[S(id.toraci[u])].cg - p.cg) > 1.8) continue;
        x.dolore = 1, x.coscienza = std::min(x.coscienza, 0.4), x.svenuto = std::max(x.svenuto, a.caso->uniforme(-6, 20) * forte);
    }
}

// La benzina versata nell'urto arriva dopo qualche secondo su qualcosa di rovente [F, NACA 1133: da meno di un secondo a dodici]
void Velivolo::prende_a_terra(Ambiente& a) {
    covata = -1;
    for (std::size_t k = 0; k < serbatoi.size(); ++k)
        if (parti[S(serbatoi[k].parte)].attiva && serbatoi[k].kg > 0.3) {
            if (a.cronaca) a.cronaca->scrivi(numero, "la benzina versata arriva al motore caldo, e prende", Evento::Peso::grave);
            incendia(serbatoi[k].parte, 0.8);
            if (parti[S(id.fus)].attiva) incendia(id.fus, 0.6);
            return divampa(k, 0.10 * serbatoi[k].kg, a);
        }
}

}  // namespace kots
