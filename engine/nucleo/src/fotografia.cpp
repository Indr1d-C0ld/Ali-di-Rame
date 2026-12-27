#include "nucleo/fotografia.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/velivolo.hpp"

namespace kots {

double Lastra::pende() const { return std::acos(std::clamp(asse.ruota({0, 0, 1}).z, -1.0, 1.0)); }

double Lastra::leggibile() const {
    return (1 - liscio(0.10, 0.36, mosso)) * (1 - liscio(9 * GRADI, 24 * GRADI, pende())) * (1 - liscio(0.45, 1.0, velo)) * (1 - liscio(0.45, 0.95, annuvolata())) * (1 - 0.9 * liscio(1.0, 2.8, std::abs(posa))) * (1 - liscio(15000, 30000, scala()));
}

std::string Lastra::difetto() const {      // il peggiore
    const std::array<std::pair<double, const char*>, 6> q{{{liscio(0.10, 0.36, mosso), "mossa"}, {liscio(9 * GRADI, 24 * GRADI, pende()), "storta"}, {std::max(liscio(0.45, 1.0, velo), liscio(0.45, 0.95, annuvolata())), "velata"},
                                                           {posa > 0 ? 0.9 * liscio(1.0, 2.8, posa) : 0.0, "bruciata"}, {posa < 0 ? 0.9 * liscio(1.0, 2.8, -posa) : 0.0, "buia"}, {liscio(15000, 30000, scala()), "troppo alta"}}};
    const auto m = std::max_element(q.begin(), q.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    return buona() ? "" : m->second;
}

bool Lastra::prende(V3 terra) const {
    const V3 d = asse.inversa(terra - p);
    return d.z < -1 && std::abs(d.x / d.z) * focale <= corto / 2 && std::abs(d.y / d.z) * focale <= lungo / 2;
}

int Lastra::riquadro(V3 terra) const {
    if (!prende(terra)) return -1;
    const V3 d = asse.inversa(terra - p);
    const int i = std::clamp(static_cast<int>((0.5 - d.y / -d.z * focale / lungo) * 12), 0, 11), j = std::clamp(static_cast<int>((0.5 - d.x / -d.z * focale / corto) * 8), 0, 7);
    return j * 12 + i;
}
bool Lastra::vede(V3 terra) const {
    const int k = riquadro(terra);
    return k >= 0 && !nubi[static_cast<std::size_t>(k)];
}
double Lastra::annuvolata() const { return static_cast<double>(nubi.count()) / 96; }

std::array<V3, 4> Lastra::impronta() const {
    std::array<V3, 4> a;
    const double sx[]{1, 1, -1, -1}, sy[]{1, -1, -1, 1};
    for (std::size_t i = 0; i < 4; ++i) {
        V3 d = asse.ruota({sx[i] * corto / 2 / focale, sy[i] * lungo / 2 / focale, -1});
        d.z = std::min(d.z, -0.15);
        a[i] = p + d * (alta() / -d.z);
    }
    return a;
}

MacchinaAerea MacchinaAerea::di(bool nostra) {
    MacchinaAerea m;
    if (nostra) return m.nome = "Lamperti 13×18", m;           // la focale della Lamperti non è nota: 25 cm [S]
    m.nome = "da 50 cm", m.per_gravita = false, m.focale = 0.50, m.magazzino = m.dentro = 6, m.magazzini = 4, m.cambio = 2.4, m.scambio = 8;     // i tempi [S]
    return m;
}

double MacchinaAerea::luce(const Meteo& m, double quota) {     // [S]: lastre ortocromatiche con filtro giallo, a mezzogiorno d'estate f/12 a 1/150
    const double alto = std::max(0.02, m.sole.z / std::max(1e-6, norma(m.sole))), sotto = m.coperto() && quota < m.cima() ? 0.30 : 1.0;
    const double E = (0.18 + 0.82 * m.diretta()) * std::pow(alto, 0.9) * sotto * (1 + 0.6 * std::min(1.0, m.neve / 5));
    return std::clamp(3.1 + std::log2(E / 0.80), -1.0, 5.5);
}

void MacchinaAerea::passo(double dt, const Velivolo& v, double mani) {
    da_scatto += dt, incastrata = false;
    if (manca <= 0) return;
    const double svelto = std::max(0.12, mani) / (1 + 0.7 * std::max(0.0, std::abs(v.carico - 1) - 0.3));
    const Assetto q = assetto_di(v.q);
    if (per_gravita && manca < 0.55 * cambio && (std::abs(q.rollio) > 0.38 || std::abs(q.beccheggio) > 0.35 || v.carico < 0.55 || v.carico > 1.7)) { incastrata = true; return; }
    if ((manca -= dt * svelto) > 0) return;
    manca = 0;
    if (nuovo_magazzino) nuovo_magazzino = false, dentro = magazzino, ++usati;
}

bool MacchinaAerea::scatta(Lastra& l, const Velivolo& v, const Meteo& m, double t, double suolo) {
    if (!pronta()) return false;
    l.t = t, l.p = v.pos, l.prua = assetto_di(v.q).prua, l.asse = v.q * Quat::asse({0, 0, 1}, deriva), l.focale = focale, l.suolo = suolo;
    // il mosso, in millimetri: quanto corre l'immagine mentre l'otturatore è aperto
    const V3 u = v.q.inversa(v.vel), w = v.w;
    const double alta = std::max(20.0, l.alta()), fermo = 0.75;                      // il pavimento sospeso della culla toglie un quarto delle scosse [S]
    const double x = focale * (u.x / alta + w.y), y = focale * (u.y / alta - w.x), giro = 0.08 * std::abs(w.z), trema = 0.35 * v.motore.batte + (v.comandi.fuoco_dietro ? 0.12 : 0.0);
    l.mosso = 1000 * tempo * (std::hypot(x, y) * fermo + giro) + 0.06 * trema;
    // aria sporca e nubi, riquadro per riquadro: una nube sola ne copre qualcuno e lascia buono il resto
    double aria = 0;
    int limpidi = 0;
    for (int k = 0; k < 96; ++k) {
        V3 d = l.asse.ruota({(0.5 - (k / 12 + 0.5) / 8) * l.corto / l.focale, (0.5 - (k % 12 + 0.5) / 12) * l.lungo / l.focale, -1});
        d.z = std::min(d.z, -0.15);
        const V3 giu = l.p + d * ((l.p.z - suolo) / -d.z);
        const double nube = m.nube_fra(l.p, giu), q = m.velo(l.p, giu);
        if (nube > 6 || q > 0.75) l.nubi.set(static_cast<std::size_t>(k));
        else aria += q, ++limpidi;
    }
    l.velo = limpidi ? aria / limpidi : 1.0, l.posa = luce(m, v.pos.z) - diaframma;
    ++scatti, --dentro, da_scatto = 0;
    if (dentro > 0) manca = cambio;
    else if (usati < magazzini) nuovo_magazzino = true, manca = scambio;
    return true;
}

}  // namespace kots
