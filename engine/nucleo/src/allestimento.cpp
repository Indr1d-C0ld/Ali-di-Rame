#include "nucleo/allestimento.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/clima.hpp"

namespace kots {

namespace {
constexpr double KG_LITRO = 0.72;
}

double capienza(const Scheda& s) { return (s.masse.capienza_l > 0 ? s.masse.capienza_l : s.masse.benzina_l) * KG_LITRO; }
int benzina_di_regola(const Scheda& s) { return s.masse.capienza_l > 0 ? static_cast<int>(std::lround(20 * s.masse.benzina_l / s.masse.capienza_l)) * 5 : 100; }

const char* nome_di(Allestimento::Nastro n) {
    static const char* const N[]{"di regola", "tutte ordinarie", "una perforante su due", "una tracciante su tre", "una incendiaria su due"};
    return N[static_cast<std::size_t>(n)];
}
std::vector<Munizione> nastro(Allestimento::Nastro n, bool dell_impero) {
    using M = Munizione;
    switch (n) {
        case Allestimento::Nastro::regola: return {};
        case Allestimento::Nastro::ordinarie: return {M::ordinaria};
        case Allestimento::Nastro::perforanti: return {M::perforante, M::ordinaria, M::perforante, M::tracciante};
        case Allestimento::Nastro::traccianti: return {M::ordinaria, M::ordinaria, M::tracciante};
        case Allestimento::Nastro::incendiarie: return dell_impero ? std::vector<M>{M::incendiaria, M::ordinaria, M::incendiaria, M::perforante} : std::vector<M>{M::incendiaria, M::ordinaria, M::incendiaria, M::tracciante};
    }
    return {};
}
bool ammesso(Allestimento::Nastro n, int giorno, bool) {     // le incendiarie contro gli aerei: sul nostro fronte dal 1917 inoltrato [S]
    return n != Allestimento::Nastro::incendiarie || giorno >= giorno_di(1917, 6, 1);
}

Allestimento corretto(Allestimento a, const Scheda& s, int giorno) {
    if (a.benzina >= 0) a.benzina = std::clamp(a.benzina, BENZINA_MINIMA, 100);
    if (a.benzina == benzina_di_regola(s)) a.benzina = -1;
    a.nastri = std::clamp(a.nastri, NASTRI_MINIMI, 100), a.dietro = std::clamp(a.dietro, NASTRI_MINIMI, 150), a.pilota = std::clamp(a.pilota, PILOTA_MINIMO, PILOTA_MASSIMO);
    if (std::none_of(s.armi.begin(), s.armi.end(), [](const SchedaArma& w) { return w.mobile; })) a.dietro = 100;
    if (std::all_of(s.armi.begin(), s.armi.end(), [](const SchedaArma& w) { return w.mobile; })) a.nastri = 100;
    a.razzi = a.razzi > 0 ? s.razzi.quanti : 0, a.treppiede = a.treppiede && s.due_sostegni();
    if (!ammesso(a.miscela, giorno, !e_italiana(s.nazione))) a.miscela = Allestimento::Nastro::regola;
    return a;
}

void allestisci(Velivolo& v, const Allestimento& a) {
    if (a.di_regola()) return;
    const Scheda& s = v.scheda();
    if (a.benzina >= 0) {
        // prima quello a caduta, che serve se la pressione se ne va; il resto nel principale
        double resta = capienza(s) * a.benzina / 100, posto = 0;
        for (const auto& t : v.serbatoi) posto += t.capienza;
        resta = std::min(resta, posto);
        std::vector<Serbatoio*> ordine;
        for (auto& t : v.serbatoi) ordine.push_back(&t);
        if (s.grande()) for (auto* t : ordine) t->kg = resta * t->capienza / posto;      // due tubi, due motori: si riempiono pari
        else {
            std::stable_sort(ordine.begin(), ordine.end(), [](const Serbatoio* x, const Serbatoio* y) { return x->capienza < y->capienza; });
            for (auto* t : ordine) t->kg = std::min(resta, t->capienza), resta -= t->kg;
        }
    }
    const auto miscela = nastro(a.miscela, !e_italiana(s.nazione));
    for (auto& w : v.armi) {
        const int k = w.mobile ? a.dietro : a.nastri;
        w.colpi = static_cast<int>(std::lround(w.colpi * k / 100.0));
        if (w.caricatore > 0) w.colpi = std::max(w.caricatore, w.colpi / w.caricatore * w.caricatore), w.dentro = std::min(w.caricatore, w.colpi);     // i caricatori sono interi
        else w.dentro = w.colpi;
        if (!miscela.empty()) w.cartucce = miscela;
    }
    v.pesa_nastri();
    v.arma_razzi(a.razzi);
    for (auto& p : v.parti) if (p.tipo == Tipo::corpo && p.posto == 0) p.massa *= static_cast<double>(a.pilota) / s.masse.pilota;
    v.ricalcola_masse(false);
}

double benzina_per(const Scheda& s, double km) {
    const double ore = km / (0.78 * s.storia.vmax_kmh) + 0.5 + 0.25;       // un quarto d'ora per salire e per il lavoro, mezz'ora di riserva [S]
    return ore * 0.8 * s.motore.consumo_kg_h * s.motori();
}

Prestazioni prestazioni(Velivolo v) {
    Prestazioni r;
    const Scheda& s = v.scheda();
    r.peso = v.massa(), r.baricentro = v.baricentro().x;
    for (const auto& t : v.serbatoi) r.benzina += t.kg;
    for (const auto& p : v.parti) {
        if (!p.attiva) continue;
        if (p.tipo == Tipo::corpo) r.equipaggio += p.massa;
        else if (p.nome == "rastrelliera delle bombe") r.bombe += p.massa;
        else if (p.tipo == Tipo::munizioni) r.munizioni += p.massa;
    }
    r.razzi = v.razzi * s.razzi.tubo_kg + v.razzi_su() * (Razzo::INERTE + Razzo::POLVERE);
    r.a_vuoto = r.peso - r.benzina - r.munizioni - r.bombe - r.razzi - r.equipaggio;
    double ala = 0;
    for (const auto& q : v.strisce) if (q.piano < 2) ala += q.area;
    r.alare = r.peso / std::max(1.0, ala), r.potenza = r.peso / (s.motore.cavalli * s.motori());
    const double vm = s.storia.vmax_kmh / 3.6;
    auto sale = [&](double h) { double b = -99; for (double k = 0.46; k < 0.88; k += 0.035) if (const auto e = v.equilibrio(vm * k, h, 1); e.trovato) b = std::max(b, e.salita); return b; };
    auto corre = [&](double h) {       // dove la salita si azzera
        double lo = 0.6 * vm, hi = 1.35 * vm;
        for (int i = 0; i < 12; ++i) { const double m = 0.5 * (lo + hi); if (const auto e = v.equilibrio(m, h, 1); e.trovato && e.salita > 0) lo = m; else hi = m; }
        return lo;
    };
    r.salita = sale(0), r.vmax = corre(0), r.vmax_2000 = corre(2000);
    double t = 0, prima = r.salita;
    r.curva = {0};
    for (double h = 0; h < 8500; h += 500) {
        const double dopo = sale(h + 500);
        if (h < 2000) r.minuti_2000 += 500 / std::max(0.05, 0.5 * (prima + dopo)) / 60;
        if (dopo < 0.5) { r.tangenza = h + 500 * std::clamp((prima - 0.5) / std::max(1e-6, prima - dopo), 0.0, 1.0); break; }
        t += 500 / (0.5 * (prima + dopo)), r.curva.push_back(t / 60);
        prima = dopo, r.tangenza = h + 500;
    }
    double vs = vm;                    // la più bassa a cui sta ancora su
    for (double k = 0.24; k < 0.75; k += 0.01) if (v.equilibrio(vm * k, 0, 1).trovato) { vs = vm * k; break; }
    r.stacco = 1.12 * vs;
    const auto e = v.equilibrio(std::max(vs * 1.05, 0.7 * r.stacco), 0, 1);
    const double tira = 1.12 * e.spinta - 0.45 * e.resistenza - 0.07 * r.peso * G0;       // sull'erba, col motore già a regime [S]
    r.corsa = tira > 0 ? r.peso * r.stacco * r.stacco / (2 * tira) : 9999;
    r.autonomia = 60 * r.benzina / (0.8 * s.motore.consumo_kg_h * s.motori());
    double regola = 0;                 // il peso con cui è scritto il limite della scheda: tutto pieno, senza bombe
    {
        Scheda q = s;
        q.appendi(s.carichi.empty() || !s.bombe.pesata ? -1 : 0);
        regola = Velivolo::costruisci(q, 1).massa();
    }
    r.g = s.tirabile() * regola / r.peso;
    return r;
}

}  // namespace kots
