#pragma once
// Gesti di base, da cui partono quelli di chi serve al pezzo e di chi lavora attorno a un aereo.

#include "nucleo/uomo.hpp"

namespace kots {

inline Quat giro_z(double a) { return Quat::asse({0, 0, 1}, a); }
inline V3 mix(V3 a, V3 b, double t) { return a + (b - a) * t; }
struct Corpo {   // un uomo in piedi, da cui partire
    Intento i;
    Quat z;
    V3 piedi;
    double k;
    V3 loc(V3 p) const { return piedi + z.ruota(p * k); }
};
inline Corpo in_piedi(V3 piedi, double prua, double cala, double inclina, const Misure& m, double r) {
    Corpo c{{}, giro_z(prua), piedi, m.k};
    auto& i = c.i;
    const double o = std::sin(r * 0.5);
    i.prua = prua, i.inclina = inclina;
    const double alto = m.coscia + m.gamba + m.caviglia + 0.006 - 0.010 * std::abs(o);
    if (cala < 0.36) {
        i.bacino = c.loc({-0.10 * inclina - 0.35 * cala, 0.02 * o, alto - cala});
        i.piede[0] = c.loc({0.11 + 0.15 * cala, 0.14, m.caviglia}), i.piede[1] = c.loc({-0.10 - 0.15 * cala, -0.14, m.caviglia}), i.apertura = {0.25, -0.35};
    } else {   // un ginocchio a terra
        i.bacino = c.loc({-0.04, 0.0, std::max(0.44, alto - cala)});
        i.piede[0] = c.loc({0.30, 0.12, m.caviglia}), i.piede[1] = c.loc({-0.38, -0.13, 0.10}), i.punta[1] = 1.2, i.ginocchio[1] = {0.7, -0.3, -1}, i.ginocchio[0] = {0.6, 0.2, 1};
    }
    i.mano[0] = c.loc({0.10, 0.27, alto - cala - 0.02}), i.mano[1] = c.loc({0.08, -0.27, alto - cala - 0.02});
    i.sguardo = c.z.ruota({1, 0, -0.05});
    return c;
}

}  // namespace kots
