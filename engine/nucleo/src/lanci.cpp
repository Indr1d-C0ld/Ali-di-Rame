#include "nucleo/lanci.hpp"

#include <algorithm>
#include <cmath>

namespace kots {

namespace {
// Lo strappo è vincolato all'aereo: quattro metri di corda, poi la seta esce e si gonfia [F, dossier 10 §6.1]; i tempi sono [S]
struct Seta { double da, a, scende; };
constexpr Seta SETA[3]{{1.4, 3.6, 5.4}, {0.9, 2.2, 5.8}, {0, 0, 0}};
}  // namespace

double Lancio::aperta() const {
    const Seta& s = SETA[static_cast<std::size_t>(che)];
    return che == Che::pacco || a_terra() ? 0.0 : seta * liscio(s.da, s.a, eta);
}

void Lancio::passo(double dt, const Meteo& m, const Suolo& s) {
    eta += dt;
    if (a_terra()) { giu_da += dt; return; }
    const Seta& q = SETA[static_cast<std::size_t>(che)];
    const V3 tira = m.vento_a(std::max(2.0, p.z - s.in(p.x, p.y).quota)), w = v - tira;
    const double k = 0.0036 + (q.scende > 0 ? G0 / (q.scende * q.scende) * aperta() * aperta() : 0.0);      // la bocca si allarga piano, poi tutta insieme
    v += (w * (-std::min(k * norma(w), 0.5 / dt)) + V3{0, 0, -G0}) * dt, p += v * dt, aria = v - tira, prua += 0.25 * std::sin(eta * 0.4) * dt;
    if (const double t = s.in(p.x, p.y).quota; p.z <= t) botta = -v.z, p.z = t, v = {}, giu_da = 0;
}

void Manifestini::passo(double dt, const Meteo& m, const Suolo& s) {
    eta += dt;
    if (giu_da >= 0) { giu_da += dt; return; }
    const V3 w = m.vento_a(std::max(2.0, p.z - s.in(p.x, p.y).quota));
    const double corre = std::hypot(w.x, w.y);
    p += V3{w.x, w.y, -CADE_UN_FOGLIO} * dt;
    largo += 3.4 / largo * dt;                         // la turbolenza li sparge come fumo: 2Kt, con K di 3,4 m²/s [S]
    lungo += 0.16 * corre * dt;
    if (corre > 0.2) giro = std::atan2(w.y, w.x);
    if (const double t = s.in(p.x, p.y).quota; p.z <= t) p.z = t, giu_da = 0;
}

V3 dove_cade(Lancio l, const Meteo& m, const Suolo& s) {
    for (int i = 0; i < 8000 && !l.a_terra(); ++i) l.passo(0.05, m, s);
    return l.p;
}
V3 dove_cade(Manifestini l, const Meteo& m, const Suolo& s) {
    for (int i = 0; i < 4000 && l.giu_da < 0; ++i) l.passo(0.5, m, s);
    return l.p;
}

}  // namespace kots
