// Si lascia l'aereo. Gli imperiali, dall'estate del 1918, avevano il Tubus: la seta impacchettata sul fondo della fusoliera, lo strappo vincolato, l'imbracatura già addosso.
// Sull'UFAG salvò almeno tre aviatori [F, dossier 18]. Gli italiani non l'avevano. Quanto spesso funzionasse, e quanto ci si metta a decidere, è una stima [S].

#include <algorithm>
#include <cmath>

#include "nucleo/rumore.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
constexpr double SI_DECIDE = 2.2, FRA_I_DUE = 1.5;      // s
double alto(const Scena& z, V3 p) { return p.z - z.amb.suolo->in(p.x, p.y).quota; }
}  // namespace

void salta(Scena& z, Velivolo& v, int posto) {
    const auto& f = v.scheda().fusoliera;
    Lancio l;
    const int numero = v.origine ? v.origine : v.numero;
    const double lato = v.scheda().affiancati() ? (posto ? -1 : 1) : (numero + posto) % 2 ? 1 : -1, x = posto ? f.x_osservatore : f.x_abitacolo - 0.52;
    l.che = Lancio::Che::uomo, l.p = v.in_mondo({x, 0.75 * lato, 0.75}), l.v = v.vel + v.q.ruota({-0.6, 2.2 * lato, 0.8});
    l.prua = assetto_di(v.q).prua, l.seme = static_cast<std::uint64_t>(numero) * 31 + static_cast<std::uint64_t>(posto) + 7, l.corpo = numero, l.posto = posto;
    const double brucia = std::max(v.id.abitacolo >= 0 ? v.parti[static_cast<std::size_t>(v.id.abitacolo)].fuoco : 0.0, v.id.fus >= 0 ? v.parti[static_cast<std::size_t>(v.id.fus)].fuoco : 0.0);
    if (z.caso.uniforme() < 0.02 + 0.55 * liscio(0.25, 0.9, brucia)) l.seta = 0;       // il pacco sta sul fondo, e il fuoco ci arriva prima dell'uomo
    if (z.amb.cronaca) z.amb.cronaca->scrivi(numero, posto ? "l'osservatore si lancia" : "il pilota si lancia", Evento::Peso::grave);
    z.lanci.push_back(l), v.scende(posto);
}

const Lancio* Sortita::il_nostro_salto(const Scena& z) const {
    if (!saltato_) return nullptr;
    for (const auto& l : z.lanci) if (l.posto == 0 && l.corpo == z.corpi[0].numero) return &l;
    return nullptr;
}

std::string Sortita::si_lancia(Scena& z) {
    auto& v = z.corpi[0];
    if (saltato_ || salto_da_ >= 0) return "";
    if (!v.scheda().paracadute) return "a bordo non ci sono paracadute";
    if (v.rottame || !v.pilota.presente) return "";
    if (v.a_terra || alto(z, v.pos) < 12) return "siamo a terra: si scende e basta";
    if (!v.puo_lanciarsi(0)) return "le forze non bastano per scavalcare il bordo";
    if (z.t - avviso_salto_ > 4) return avviso_salto_ = z.t, alto(z, v.pos) < 130 ? "troppo bassi: la seta non farebbe in tempo. Ancora una volta per lanciarsi lo stesso" : "ancora una volta per lanciarsi: l'aereo è perduto";
    salto_da_ = z.t;
    if (v.puo_lanciarsi(1)) salta(z, v, 1), salto_da_ += FRA_I_DUE;         // prima l'osservatore: è l'uso, e gli si libera la via
    fatti.push_back({Azione::servizio, 3, "Si abbandona l'aereo", Teatro::piave().dove(v.pos.x, v.pos.y)});
    return v.osservatore.presente ? (v.osservatore.vivo ? "l'osservatore non può muoversi. Tocca a noi" : "fuori!") : "l'osservatore è fuori. Tocca a noi";
}

void Sortita::salti(Scena& z) {
    if (salto_da_ >= 0 && !saltato_ && z.t >= salto_da_) {
        auto& v = z.corpi[0];
        if (v.puo_lanciarsi(0) && !v.a_terra) salta(z, v, 0), saltato_ = true;
        else salto_da_ = -1;
    }
    // gli altri: quando l'aereo non si guida più, o brucia
    for (std::size_t i = 1; i < z.corpi.size(); ++i) {
        auto& v = z.corpi[i];
        if (!v.scheda().paracadute || v.lontano || v.rottame || v.a_terra || (!v.pilota.presente && !v.osservatore.presente)) continue;
        const bool perduto = v.fuoco_massimo() > 0.35 || !v.comandabile();
        auto q = std::find_if(perduti_.begin(), perduti_.end(), [&](const auto& x) { return x.first == v.numero; });
        if (!perduto) { if (q != perduti_.end()) perduti_.erase(q); continue; }
        if (q == perduti_.end()) { perduti_.push_back({v.numero, z.t}); continue; }
        for (int posto : {1, 0}) {
            if (z.t - q->second < SI_DECIDE + (posto ? 0 : FRA_I_DUE) || !v.puo_lanciarsi(posto) || alto(z, v.pos) < 90) continue;
            if (norma(v.w) > 3.2 || grana(v.numero, posto, static_cast<std::uint32_t>(ordine.seme) + 91) > 0.62) continue;       // chi gira così forte non si stacca dal sedile; e non tutti si decidono
            salta(z, v, posto);
            if (norma(v.pos - z.corpi[0].pos) < 1500) dillo(posto ? "uno si è buttato!" : "si è buttato anche il pilota!");
        }
    }
    for (auto& l : z.lanci) {
        if (l.posto < 0 || !l.a_terra() || l.contato) continue;
        l.contato = true;
        if (l.intero()) continue;
        for (auto& c : z.corpi)
            if (c.numero == l.corpo) {
                auto& u = c.uomo(l.posto);
                u.vivo = false, u.coscienza = 0, u.causa = l.seta > 0 ? "lanciato troppo basso" : "il paracadute non si è aperto";
            }
    }
}

bool Sortita::saltato(const Scena& z, int numero, int posto, V3* dove) {
    for (const auto& l : z.lanci)
        if (l.corpo == numero && l.posto == posto) {
            if (dove) *dove = l.p;
            return true;
        }
    return false;
}

// Chi è rimasto su un aereo senza pilota, e chi ha toccato terra: due parole per il rapporto
void Sortita::righe_salto(std::vector<std::string>& r, const Scena& z) const {
    const auto& v = z.corpi[0];
    for (int posto : {0, 1}) {
        V3 p;
        if (!saltato(z, v.numero, posto, &p)) {
            if (saltato_ && posto && v.scheda().biposto() && v.osservatore.presente && v.osservatore.vivo) r.push_back("L'osservatore è rimasto a bordo.");
            continue;
        }
        const Lancio* l = nullptr;
        for (const auto& q : z.lanci) if (q.corpo == v.numero && q.posto == posto) l = &q;
        const std::string chi = posto ? "L'osservatore" : "Il pilota";
        const bool di_qua = ordine.linea.nostra(p.x, p.y) == aereo_nostro(ordine.aereo);
        if (!l->a_terra()) r.push_back(chi + " scende col paracadute.");
        else if (l->intero()) r.push_back(chi + (di_qua ? " è sceso col paracadute dalla nostra parte." : " è sceso col paracadute dietro le loro linee: prigioniero."));
        else if (!posto) r.push_back(chi + ": " + v.pilota.causa + ".");
    }
}

}  // namespace kots
