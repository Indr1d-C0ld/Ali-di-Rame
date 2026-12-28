#include <algorithm>
#include <cmath>

#include "nucleo/bestia.hpp"
#include "nucleo/sangue.hpp"

namespace kots {

using T = Tessuto;
using M = Membro;

// Il lato qui serve alle gambe: 1…4, nell'ordine di Bestia::gamba. Misure [S] su tavole di anatomia veterinaria, per un metro e cinquantacinque al garrese
static const std::vector<Viscere> DENTRO{
    {"il cranio", M::testa, 0, T::guscio, {1.06, 0, 1.73}, {0.115, 0.080, 0.095}, false, 0.0010},
    {"il cervello", M::testa, 0, T::cervello, {1.03, 0, 1.76}, {0.065, 0.045, 0.045}, false, 0.006},
    {"la spina del collo", M::collo, 0, T::midollo, {0.76, 0, 1.46}, {0.24, 0.022, 0.05}, false, 0.002},
    {"la giugulare", M::collo, 0, T::vena, {0.78, 0.055, 1.40}, {0.22, 0.011, 0.030}, false, 0.10},
    {"la carotide", M::collo, 0, T::arteria, {0.78, -0.050, 1.42}, {0.22, 0.008, 0.028}, false, 0.16},
    {"la spina dorsale", M::torace, 0, T::midollo, {-0.10, 0, 1.42}, {0.62, 0.020, 0.022}, false, 0.002},
    {"il cuore", M::torace, 0, T::cuore, {0.36, 0.03, 1.02}, {0.12, 0.085, 0.13}, false, 0.28},
    {"il polmone sinistro", M::torace, 1, T::polmone, {0.24, 0.14, 1.22}, {0.30, 0.10, 0.19}, false, 0.018},
    {"il polmone destro", M::torace, -1, T::polmone, {0.24, -0.14, 1.22}, {0.30, 0.10, 0.19}, false, 0.018},
    {"l'aorta", M::torace, 0, T::arteria, {-0.02, 0.01, 1.35}, {0.42, 0.018, 0.018}, false, 0.55},
    {"il fegato", M::addome, 0, T::pieno, {0.00, -0.08, 1.14}, {0.10, 0.17, 0.15}, false, 0.030},
    {"l'intestino", M::addome, 0, T::cavo, {-0.30, 0, 1.08}, {0.32, 0.23, 0.21}, false, 0.008},
    {"la spalla", M::braccio, 2, T::osso, {0.50, 0.16, 1.02}, {0.040, 0.026, 0.17}, false, 0.003},
    {"la spalla", M::braccio, 4, T::osso, {0.50, -0.16, 1.02}, {0.040, 0.026, 0.17}, false, 0.003},
    {"il femore", M::coscia, 1, T::osso, {-0.60, 0.16, 1.00}, {0.055, 0.028, 0.18}, false, 0.006},
    {"il femore", M::coscia, 3, T::osso, {-0.60, -0.16, 1.00}, {0.055, 0.028, 0.18}, false, 0.006},
    {"lo stinco", M::gamba, 2, T::osso, {0.51, 0.16, 0.40}, {0.024, 0.020, 0.36}, true, 0.002},
    {"lo stinco", M::gamba, 4, T::osso, {0.51, -0.16, 0.40}, {0.024, 0.020, 0.36}, true, 0.002},
    {"lo stinco", M::gamba, 1, T::osso, {-0.64, 0.17, 0.42}, {0.026, 0.021, 0.38}, true, 0.002},
    {"lo stinco", M::gamba, 3, T::osso, {-0.64, -0.17, 0.42}, {0.026, 0.021, 0.38}, true, 0.002},
};
static const std::vector<Viscere> FUORI{
    {"il tronco", M::torace, 0, T::osso, {0.02, 0, 1.16}, {0.70, 0.29, 0.33}, false, 0},
    {"la groppa", M::addome, 0, T::osso, {-0.52, 0, 1.22}, {0.38, 0.30, 0.35}, false, 0},
    {"il petto", M::torace, 0, T::osso, {0.50, 0, 1.20}, {0.32, 0.26, 0.37}, false, 0},
    {"il collo", M::collo, 0, T::osso, {0.78, 0, 1.48}, {0.26, 0.12, 0.24}, false, 0},
    {"la testa", M::testa, 0, T::osso, {1.17, 0, 1.60}, {0.24, 0.10, 0.20}, false, 0},
    {"una zampa dietro", M::gamba, 1, T::osso, {-0.64, 0.17, 0.46}, {0.075, 0.062, 0.46}, true, 0},
    {"una zampa davanti", M::gamba, 2, T::osso, {0.51, 0.16, 0.46}, {0.062, 0.055, 0.46}, true, 0},
    {"una zampa dietro", M::gamba, 3, T::osso, {-0.64, -0.17, 0.46}, {0.075, 0.062, 0.46}, true, 0},
    {"una zampa davanti", M::gamba, 4, T::osso, {0.51, -0.16, 0.46}, {0.062, 0.055, 0.46}, true, 0},
};
const std::vector<Viscere>& organi_bestia() { return DENTRO; }
const std::vector<Viscere>& corpo_bestia() { return FUORI; }

V3 sdraiata(V3 p, const Bestia& b) {
    const double k = liscio(0, 1, b.caduta), s = b.fianco;
    const V3 giu{p.x, 0.95 * (p.z - 0.55) * s, std::max(0.03, 0.28 - s * 0.72 * p.y)};
    // prima cedono le ginocchia, poi il corpo si rovescia
    return {p.x, misto(p.y, giu.y, k * k), misto(p.z, giu.z, k)};
}
V3 rialzata(V3 p, const Bestia& b) { return b.caduta < 0.5 ? p : V3{p.x, (0.28 - p.z) / (0.72 * b.fianco), p.y / (0.95 * b.fianco) + 0.55}; }

bool trafiggi(Bestia& u, Palla& b, Casuale& c, std::string& che) {
    // la carne che incontra: l'unione delle forme
    double da = 1e9, a = -1e9, carne = 0;
    int dove = -1;
    const V3 o = b.p, d = b.dir;
    for (std::size_t i = 0; i < FUORI.size(); ++i) {
        double x, y;
        if (!taglia(FUORI[i], FUORI[i].c, o, d, b.calibro / 2, x, y) || y < 0) continue;
        carne = std::max(carne, 0.0) + (y - x) * (y > a && x < a ? (y - a) / (y - x) : a > y ? 0.0 : 1.0);
        if (x < da) da = x, dove = static_cast<int>(i);
        a = std::max(a, y);
    }
    if (dove < 0) return false;
    struct Tappa { double a, b; std::size_t chi; };
    std::vector<Tappa> via;
    for (std::size_t i = 0; i < DENTRO.size(); ++i) {
        double x, y;
        if (taglia(DENTRO[i], DENTRO[i].c, o, d, b.calibro * b.schiaccia * 0.5, x, y) && y > da && x < a) via.push_back({std::max(x, da), std::min(y, a), i});
    }
    std::sort(via.begin(), via.end(), [](const Tappa& p, const Tappa& q) { return p.a < q.a; });
    const double E0 = b.energia(), prima = u.emorragia;
    double x = da, peso = 0;
    std::uint64_t presi = 0;
    che = FUORI[static_cast<std::size_t>(dove)].nome;
    attraversa(b, Materia::cuoio, 0.005, d, c);
    for (const auto& w : via) {
        const Viscere& g = DENTRO[w.chi];
        if (w.a > x) attraversa(b, Materia::carne, w.a - x, d, c), x = w.a;
        if (b.v <= 5) break;
        const double lungo = std::max(1e-3, w.b - std::max(x, w.a)), foro = b.foro_lungo();
        const bool osso = g.tessuto == T::osso || g.tessuto == T::guscio;
        const double J = attraversa(b, osso ? Materia::osso : Materia::carne, osso ? std::min(0.018, lungo) : g.tessuto == T::polmone ? 0.25 * lungo : lungo, d, c).ceduta;
        x = std::max(x, w.b), presi |= std::uint64_t{1} << w.chi;
        double conta = 4, esce = g.flusso;
        switch (g.tessuto) {
            case T::cervello: conta = 50, u.vivo = u.vivo && !(c.uniforme() < 0.75 + J / 500), u.coscienza = 0; if (!u.vivo && u.causa.empty()) u.causa = "colpito alla testa"; break;
            case T::midollo: conta = 40, u.paralisi = true; break;
            case T::cuore: conta = 45, u.pompa = std::min(u.pompa, 0.15 + 0.3 * c.uniforme()); break;
            case T::polmone: conta = 14, u.polmone[g.lato > 0 ? 0 : 1] *= std::max(0.05, 0.85 - 18 * foro), esce *= 0.6 + 40 * foro; break;
            case T::osso: conta = 12; if (g.lato) u.gamba[static_cast<std::size_t>(g.lato - 1)] = J > 40 ? 0.0 : 0.5; break;
            case T::arteria: case T::vena: conta = 30, esce *= std::clamp(foro / (3.2 * g.r.y), 0.2, 1.0); break;
            default: conta = 10, esce *= 0.6 + 35 * foro; break;
        }
        u.emorragia += esce;
        if (conta > peso) peso = conta, che = g.nome;
    }
    if (b.v > 5 && x < a) attraversa(b, Materia::carne, std::min(a - x, std::max(0.02, carne)), d, c);
    const double J = E0 - b.energia(), foro = b.foro_lungo();
    u.emorragia += 0.0008 + 0.006 * std::min(1.5, J / 900) * (0.5 + 40 * foro), u.dolore = std::min(1.0, u.dolore + 0.2 + J / 3000);
    if (u.lesioni.size() < 16) {
        Lesione l{FUORI[static_cast<std::size_t>(dove)].membro, FUORI[static_cast<std::size_t>(dove)].lato, o + d * da, o + d * (b.v > 5 ? a : x), static_cast<float>(foro / 2), static_cast<float>(J), presi, b.tipo, b.v > 5, false};
        l.quando = u.eta, l.flusso = static_cast<float>(u.emorragia - prima), u.lesioni.push_back(l);
    }
    ++u.stato;
    return true;
}

Passo_b vive(Bestia& u, double dt) {
    u.eta += dt;
    if (u.giu && u.caduta < 1) u.caduta = std::min(1.0, u.caduta + dt / 0.75), ++u.stato;
    if (u.emorragia > 0 && (u.vivo || (u.morto_da += dt) < 120)) {
        const double pieno = std::clamp((u.sangue / u.pieno - 0.24) / 0.70, 0.12, 1.0), esce = std::min(u.sangue, u.emorragia * dt * (u.vivo ? pieno * liscio(0, 0.5, u.pompa + 0.1) : 0.10 * (1 - u.morto_da / 120)));
        u.sangue -= esce;
        float tutte = 0;
        for (const auto& l : u.lesioni) tutte += l.flusso;
        if (tutte > 0) for (auto& l : u.lesioni) l.versati += static_cast<float>(esce) * l.flusso / tutte;
        u.emorragia *= std::exp(-dt / 500);
    }
    if (!u.vivo) { if (!u.giu) { u.giu = true; return Passo_b::cade; } return Passo_b::niente; }
    const double fiato = 0.15 + 0.425 * (u.polmone[0] + u.polmone[1]);
    if (u.pompa < 0.5 && (u.pompa -= 0.012 * dt) <= 0) u.vivo = false, u.causa = "colpito al cuore";
    else if (u.sangue < 0.55 * u.pieno) u.vivo = false, u.causa = "dissanguato";
    if (!u.vivo) { u.coscienza = 0, ++u.stato; if (!u.giu) { u.giu = true; } return Passo_b::muore; }
    const double meta = liscio(0.56, 0.72, u.sangue / u.pieno) * liscio(0.12, 0.45, fiato) * liscio(0, 0.4, u.pompa);
    u.coscienza += (meta - u.coscienza) * std::min(1.0, dt / 4);
    if (!u.giu && (u.rotta() || u.paralisi || u.coscienza < 0.35)) { u.giu = true, ++u.stato; return Passo_b::cade; }
    return Passo_b::niente;
}

}  // namespace kots
