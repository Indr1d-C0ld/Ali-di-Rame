#include "nucleo/fari.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/rumore.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

double si_sente(const Velivolo& v) {
    if (v.rottame || !v.gira_qualcosa(5)) return v.velocita > 30 ? 260 : 0;             // il vento nei tiranti
    double forte = 0;
    int quanti = 0;
    for (int n = 0; n < v.quanti_motori(); ++n) {
        const double k = std::min(1.2, v.motore_n(n).giri / std::max(1.0, v.motore_n(n).giri0));
        forte = std::max(forte, k * k), quanti += k > 0.3;
    }
    if (v.silenziato && !v.silenziatore_sfondato) forte *= v.scheda().silenziatore.sente;
    return 5200 * forte * (0.35 + 0.65 * v.comandi.manetta) * (1 + 0.20 * std::max(0, quanti - 1));      // tre motori non si sentono tre volte più lontano: l'aria si mangia il resto [S]
}

bool Lume::acceso(double t) const {
    if (t < da || t > fino) return false;
    if (!segno) return true;
    const double u = std::fmod(t - da, 5.0);
    return u < 2.7 && std::fmod(u, 0.9) < 0.45;
}

void Faro::passo(double dt, double t, std::deque<Velivolo>& cielo, const std::vector<Rombo>& rombi, const Meteo& m) {
    if (guasto || m.buio() < 0.6) { luce = std::max(0.0, luce - dt * 2), preso = -1, voglio_ = -1; return; }
    const double lunga = portata * std::clamp(m.visibile / 14000, 0.25, 1.15);
    // --- l'orecchio: ogni secondo e mezzo un'altra stima, e il suono arriva in ritardo
    if (t > ascolta_) {
        ascolta_ = t + 1.5;
        double meglio = 0;
        int chi = -1;
        V3 dove;
        auto senti = [&](V3 p, V3 v, double udito, int i) {
            const double d = norma(p - pos);
            if (d > std::min(udito, 5600.0) || p.z < pos.z + 60) return;
            if (const double f = udito / std::max(200.0, d) * (i == voglio_ ? 1.4 : 1.0); f > meglio) meglio = f, chi = i, dove = p - v * (d / 340);
        };
        for (std::size_t i = 0; i < cielo.size(); ++i) {
            const auto& c = cielo[i];
            if (c.lontano || c.rottame || c.a_terra || static_cast<int>(i) == riconosciuto) continue;
            senti(c.pos, c.vel, si_sente(c), static_cast<int>(i));
        }
        for (std::size_t i = 0; i < rombi.size(); ++i) if (rombi[i].nostro != nostro) senti(rombi[i].p, rombi[i].v, 5000, 100000 + static_cast<int>(i));
        if (chi != voglio_) preso = -1, cerca_ = 0, accende_ = t + 2.5 + 4 * grana(static_cast<int>(seme & 0xffff), static_cast<int>(t), 61);
        voglio_ = chi;
        if (chi >= 0) {
            const V3 r = dove - pos;
            const double sb = 0.085, a = 2 * PI * grana(static_cast<int>(t * 2), static_cast<int>(seme & 0xffff), 62), q = sb * std::sqrt(grana(static_cast<int>(t * 2), static_cast<int>(seme & 0xffff), 63));
            const V3 l = unita(vett({0, 0, 1}, r)), s = vett(unita(r), l);
            stima_ = unita(unita(r) + l * (q * std::cos(a)) + s * (q * std::sin(a)));
            riposa_ = t + 9;
        }
    }
    const bool vuole = voglio_ >= 0 ? t > accende_ : t < riposa_ && luce > 0;
    luce = std::clamp(luce + (vuole ? dt * 2 : -dt * 2), 0.0, 1.0);
    if (luce < 0.5) { preso = -1, da = 0; return; }
    cerca_ += dt;
    V3 mira = stima_;
    auto dentro = [&](const Velivolo& c, double largo) {
        const V3 r = c.pos - pos;
        const double d = norma(r);
        return d < lunga && punto(r, verso) > d * std::cos(cono * largo + c.raggio() / std::max(50.0, d)) && m.velo(pos, c.pos) < 0.75;
    };
    if (preso >= 0) {
        auto& c = cielo[static_cast<std::size_t>(preso)];
        if (c.lontano || c.rottame || !dentro(c, 1.15)) preso = -1, da = 0, cerca_ = 3;     // perso: la spirale riparte larga
        else {
            da += dt, c.in_luce = 0.5;
            const V3 e = c.pos - segue_;                                                            // a mano si tiene dietro a chi va dritto; chi vira stretto scappa: in virata si resta indietro di a/0,22 metri [S]
            segue_ += (corre_ + e * 0.9) * dt, corre_ += e * (0.22 * dt);
            const V3 r = segue_ - pos;
            mira = unita(r), stima_ = mira;
            if (e_italiana(c.scheda().nazione) == nostro && da > 3.5) riconosciuto = preso, voglio_ = -1, preso = -1, riposa_ = t;      // viste le coccarde, si spegne
        }
    } else {                       // una spirale attorno a dove si sente
        const double g = cerca_ * 1.9, q = 0.028 * (1 + std::fmod(cerca_, 9.0) * 0.45);
        const V3 l = unita(vett({0, 0, 1}, stima_)), s = vett(stima_, l);
        mira = unita(stima_ + l * (q * std::cos(g)) + s * (q * std::sin(g)));
        for (std::size_t i = 0; i < cielo.size(); ++i)
            if (const auto& c = cielo[i]; !c.lontano && !c.rottame && !c.a_terra && static_cast<int>(i) != riconosciuto && dentro(c, 1.0)) { preso = static_cast<int>(i), da = 0, segue_ = c.pos, corre_ = c.vel * 0.7; break; }
    }
    const double svolta = std::acos(std::clamp(punto(mira, verso), -1.0, 1.0)), passo_ = (preso >= 0 ? 0.13 : 0.22) * dt;
    verso = svolta < passo_ + 1e-6 ? mira : unita(verso + (mira - verso) * (passo_ / svolta));
}

}  // namespace kots
