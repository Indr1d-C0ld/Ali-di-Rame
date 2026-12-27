#include "nucleo/classifica.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>

namespace kots {

const char* nome_di(Gara g) {
    static const char* const N[]{"vittorie", "palloni", "ore di volo", "voli", "scontri", "lastre", "tiri diretti", "bombe, kg"};
    return N[static_cast<std::size_t>(g)];
}

namespace classifica {

static int di_conto(const Conto& c, int gia, Gara g) {
    switch (g) {
        case Gara::palloni: return c.palloni;
        case Gara::ore: return c.minuti / 60;
        case Gara::voli: return c.voli;
        case Gara::scontri: return c.scontri;
        case Gara::lastre: return c.lastre;
        case Gara::tiri: return c.tiri;
        case Gara::bombe: return c.bombe;
        default: return gia + c.riconosciute;
    }
}

int valore(const Persona& p, Gara g) { return di_conto(p.conto, p.gia, g); }
int valore_prima(const Persona& p, Gara g, int giorno) {
    const int q = (giorno + 1) % 8;    // l'alba di sette giorni fa: i posti sono otto, e si riscrivono in tondo
    return p.c_era >> q & 1 ? di_conto(p.sette[static_cast<std::size_t>(q)], p.gia, g) : 0;
}
int vittorie_al(const Persona& p, int giorno) { return p.gia + static_cast<int>(std::upper_bound(p.vinti.begin(), p.vinti.end(), giorno) - p.vinti.begin()); }

std::vector<Piazza> di(const Fronte& f, Gara g, int parte, bool solo_in_forza) {
    std::set<int> su;
    for (const auto& u : f.oggi()) if (u.in_volo(f.ora()) && !u.interrotta) for (const auto* v : {&u.piloti, &u.dietro}) for (int id : *v) su.insert(id);
    std::vector<Piazza> r;
    std::vector<int> prima;
    for (const auto& p : f.gente()) {
        if (p.stato == Stato::atteso || (parte >= 0 && static_cast<int>(p.parte) != parte)) continue;
        if (solo_in_forza && p.stato != Stato::attivo && p.stato != Stato::licenza && p.stato != Stato::ferito) continue;
        const int q = valore(p, g), era = valore_prima(p, g, f.giorno());
        if (era > 0) prima.push_back(era);
        if (q <= 0) continue;
        Piazza z;
        z.chi = &p, z.quanto = q, z.settimana = q - era, z.prima = era, z.vola = p.stato == Stato::attivo && su.contains(p.id);
        r.push_back(z);
    }
    std::sort(prima.begin(), prima.end(), std::greater<>());
    // a pari numero viene prima chi ci è arrivato prima; dove la data non c'è, chi ha volato meno
    auto ultima = [&](const Persona& p) { return g == Gara::vittorie && !p.vinti.empty() ? static_cast<int>(p.vinti.back()) : -10000; };
    std::sort(r.begin(), r.end(), [&](const Piazza& a, const Piazza& b) {
        if (a.quanto != b.quanto) return a.quanto > b.quanto;
        if (const int x = ultima(*a.chi), y = ultima(*b.chi); x != y) return x < y;
        return a.chi->conto.minuti != b.chi->conto.minuti ? a.chi->conto.minuti < b.chi->conto.minuti : a.chi->id < b.chi->id;
    });
    for (std::size_t i = 0; i < r.size(); ++i) {
        r[i].posto = i && r[i].quanto == r[i - 1].quanto ? r[i - 1].posto : static_cast<int>(i) + 1;
        if (r[i].prima > 0) r[i].prima = 1 + static_cast<int>(std::lower_bound(prima.begin(), prima.end(), r[i].prima, std::greater<>()) - prima.begin());
    }
    return r;
}

const Piazza* di_chi(const std::vector<Piazza>& v, int persona) {
    for (const auto& z : v) if (z.chi->id == persona) return &z;
    return nullptr;
}

double passo(const Persona& p, int giorno) { return (vittorie_al(p, giorno) - vittorie_al(p, giorno - 28)) / 28.0; }

int giorni_per(const Persona& chi, const Persona& davanti, int giorno) {
    auto vola = [](const Persona& p) { return p.stato == Stato::attivo || p.stato == Stato::licenza || p.stato == Stato::ferito; };
    const int manca = davanti.vittorie() - chi.vittorie();
    if (manca <= 0) return 0;
    if (!vola(chi)) return -1;
    const double v = passo(chi, giorno) - (vola(davanti) ? passo(davanti, giorno) : 0);
    return v < 0.004 ? -1 : static_cast<int>(std::ceil(manca / v));
}

}  // namespace classifica
}  // namespace kots
