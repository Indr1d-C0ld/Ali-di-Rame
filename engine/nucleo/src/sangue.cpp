#include <algorithm>
#include <cmath>

#include "nucleo/anatomia.hpp"
#include "nucleo/sangue.hpp"

namespace kots {

double Pozza::raggio() const { return std::sqrt(litri * 1e-3 / (0.0035 * PI)); }     // tre millimetri e mezzo: su terra e erba il resto lo beve il suolo [S]

void Sangue::versa(V3 terra, double litri, double t, std::uint32_t seme) {
    if (litri <= 0) return;
    for (std::size_t i = pozze.size(); i-- > 0 && pozze.size() - i < 40;)
        if (auto& q = pozze[i]; std::hypot(q.p.x - terra.x, q.p.y - terra.y) < 0.10 + 0.7 * q.raggio()) {
            const double k = litri / (q.litri + litri);
            q.p += (terra - q.p) * k, q.nata += (t - q.nata) * k, q.litri += litri;
            return;
        }
    if (pozze.size() >= 320) pozze.erase(pozze.begin(), pozze.begin() + 40);
    pozze.push_back({terra, litri, t, seme});
}
void Sangue::schizza(const Schizzo& s) {
    if (schizzi.size() >= 200) schizzi.erase(schizzi.begin(), schizzi.begin() + 100);
    schizzi.push_back(s), ++usciti;
}

double pressione(const Pilota& u) { return std::clamp((u.sangue - 1.2) / 3.5, 0.0, 1.0) * liscio(0.0, 0.6, u.pompa); }

bool arteriosa(const Lesione& l) {
    if (l.moncone) return true;
    const auto& o = organi();
    for (std::size_t i = 0; i < o.size(); ++i) if ((l.presi >> i & 1) && o[i].tessuto == Tessuto::arteria) return true;
    return false;
}

double perde(const Pilota& u, const Lesione& l) {
    double tutte = 0;
    for (const auto& x : u.lesioni) tutte += static_cast<double>(x.flusso);
    return tutte > 1e-9 ? u.emorragia * static_cast<double>(l.flusso) / tutte * std::max(0.15, pressione(u)) : 0.0;
}
int peggiore(const Pilota& u) {
    int k = -1;
    float q = 0;
    for (std::size_t i = 0; i < u.lesioni.size(); ++i) if (u.lesioni[i].flusso > q) q = u.lesioni[i].flusso, k = static_cast<int>(i);
    return k;
}
int stadio(const Pilota& u) {
    const double manca = 1 - u.sangue / u.pieno;
    return manca < 0.03 ? 0 : manca < 0.15 ? 1 : manca < 0.30 ? 2 : manca < 0.40 ? 3 : 4;
}
const char* come_sta(const Pilota& u) {
    if (!u.vivo) return "morto";
    if (u.coscienza < 0.25) return "privo di sensi";
    static const char* const COME[]{"cosciente", "cosciente, pallido", "pallido e sudato, il polso corre", "confuso, le mani fredde", "allo stremo"};
    return COME[static_cast<std::size_t>(stadio(u))];
}

bool lega(Pilota& u, int lesione) {
    if (lesione < 0 || lesione >= static_cast<int>(u.lesioni.size())) return false;
    const Lesione q = u.lesioni[static_cast<std::size_t>(lesione)];
    if (q.membro < Membro::braccio) return false;                 // sul tronco e sul collo non c'è laccio che tenga
    const bool su = q.membro <= Membro::mano;
    double tutte = 0, resta = 0;
    for (auto& l : u.lesioni) {
        tutte += static_cast<double>(l.flusso);
        if (l.lato == q.lato && l.membro >= q.membro && (l.membro <= Membro::mano) == su) l.flusso *= 0.08f, l.legata = true;
        resta += static_cast<double>(l.flusso);
    }
    if (tutte > 0) u.emorragia *= resta / tutte;
    (su ? u.mano : u.piede)[q.lato > 0 ? 0 : 1] *= 0.3;           // sotto il laccio non si sente più niente
    u.dolore = std::min(1.0, u.dolore + 0.1);
    return true;
}

double inzuppa(const Lesione& l) { return std::min(0.24, 0.012 + std::sqrt(static_cast<double>(l.versati) * 1e-3 / (0.0028 * PI))); }      // il panno ne tiene quasi tre litri per metro quadro, in due strati di lana [S]

}  // namespace kots
