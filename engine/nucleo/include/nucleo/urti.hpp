#pragma once
// Scatole che si toccano: un'ala contro un hangar, un aereo contro un altro. Dice dove, in che verso e di quanto si compenetrano.

#include <array>

#include "nucleo/mate.hpp"

namespace kots {

struct Scatola {                   // orientata, nel mondo
    V3 c;
    std::array<V3, 3> a{V3{1, 0, 0}, V3{0, 1, 0}, V3{0, 0, 1}};
    V3 semi;
    double lungo(V3 n) const { return std::abs(punto(a[0], n)) * semi.x + std::abs(punto(a[1], n)) * semi.y + std::abs(punto(a[2], n)) * semi.z; }
    V3 vicino(V3 p) const {        // il punto della scatola più vicino a p
        const V3 d = p - c;
        return c + a[0] * std::clamp(punto(d, a[0]), -semi.x, semi.x) + a[1] * std::clamp(punto(d, a[1]), -semi.y, semi.y) + a[2] * std::clamp(punto(d, a[2]), -semi.z, semi.z);
    }
};
struct Contatto {
    V3 n;                          // verso in cui la prima deve uscire dalla seconda
    double fondo = 0;              // m
    V3 p;                          // mondo
};
bool si_toccano(const Scatola& a, const Scatola& b, Contatto& c);

}  // namespace kots
