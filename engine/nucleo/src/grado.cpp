#include "nucleo/grado.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/scena.hpp"

namespace kots {

Regole Regole::grado(int n) {
    Regole r;
    if (n <= 0) r = {0.45, 0.35, Mano::istruttore, Segni::anticipo, false, true};
    else if (n == 1) r = {0.75, 0.70, Mano::piede, Segni::nomi, true, false};
    else if (n >= 3) r.nemici = 1.25, r.cannoni = 1.25;
    return r;
}
int Regole::quale() const {
    for (int i = 0; i < GRADI; ++i) if (*this == grado(i)) return i;
    return GRADI;
}
const char* Regole::nome(int n) {
    static constexpr const char* N[]{"allievo", "pilota", "guerra vera", "senza sconti", "a modo vostro"};
    return N[std::clamp(n, 0, GRADI)];
}

void Mano::aiuta(Comandi& c, const Velivolo& v, Regole::Mano quanto, double dt) {
    avviso = 0;
    if (quanto == Regole::Mano::nessuna || v.a_terra || v.pos.z - quota_vera(v.pos.x, v.pos.y) < 4) { libera_ = false, integ_ = 0; return; }
    const Assetto a = assetto_di(v.q);
    // il piede: tiene il naso nel vento, finché chi gioca non ha un'idea sua
    if (std::abs(c.imbardata) < 0.05) c.imbardata = std::clamp(v.w.z * 0.4 - v.beta * 2.4, -0.7, 0.7);
    const double vs = Automatico::stacco(v), n = std::max(0.3, std::abs(v.carico)), margine = v.velocita / (vs * std::sqrt(n));
    if (margine < 1.12) avviso = 1;
    if (quanto != Regole::Mano::istruttore) return;
    // le ali tornano in piano a barra ferma; oltre i sessanta gradi non si va
    if (std::abs(c.rollio) < 0.05) c.rollio = std::clamp(-a.rollio * 1.3 - v.w.x * 0.45, -0.6, 0.6);
    else if (std::abs(a.rollio) > 1.05 && c.rollio * a.rollio > 0) c.rollio = std::clamp(-(a.rollio - (a.rollio > 0 ? 1.05 : -1.05)) * 2.0 - v.w.x * 0.45, -0.6, 0.6);
    // il muso resta dove lo si lascia; se manca velocità scende da sé
    if (std::abs(c.beccheggio) < 0.05) {
        if (!libera_) tiene_ = std::clamp(a.beccheggio, -0.35, 0.22), integ_ = 0;
        libera_ = true;
        if (margine < 1.25) tiene_ -= dt * 0.12 * (1.25 - margine) / 0.25;
        const double e = tiene_ - a.beccheggio;
        integ_ = std::clamp(integ_ + e * dt * 0.7, -0.5, 0.5);
        c.beccheggio = std::clamp(e * 2.2 + integ_ + v.w.y * 0.9, -0.6, 0.6);
    } else libera_ = false;
    // davanti allo stallo la barra non viene più indietro, e davanti alla rottura nemmeno
    const double stallo = liscio(1.02, 1.15, margine), legno = 1 - liscio(0.50, 0.72, std::abs(v.carico) / std::max(3.0, v.scheda().limiti.rottura_g));
    if (c.beccheggio > 0) c.beccheggio *= std::min(stallo, legno);
    else if (v.carico < -1) c.beccheggio *= 0.3;
    if (v.velocita * 3.6 > 0.86 * v.scheda().limiti.picchiata_rottura_kmh) c.beccheggio = std::max(c.beccheggio, 0.10);      // picchiata lunga: si rialza piano
}

}  // namespace kots
