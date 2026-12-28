#pragma once
// La forma vera di una nube: un mucchio di sfere fuse insieme, e sulla superficie i cavolfiori. È una sola per tutti: chi la dipinge, chi ci si nasconde,
// chi mira e la macchina fotografica devono trovarla nello stesso posto.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "nucleo/meteo.hpp"

namespace kots {

// Il rumore a bozzi, in tre dimensioni: celle rotonde divise da pieghe, tre grandezze una dentro l'altra. Un dado di 64 punti che si ripete
class Bozzi {
public:
    static const Bozzi& comune() {
        static const Bozzi b;
        return b;
    }
    static constexpr float MEDIO = 0.56f;
    float operator()(float x, float y, float z) const {            // un lato del dado per unità
        x *= L, y *= L, z *= L;
        const int i = static_cast<int>(x) - (x < 0), j = static_cast<int>(y) - (y < 0), k = static_cast<int>(z) - (z < 0);
        const float u = x - static_cast<float>(i), v = y - static_cast<float>(j), w = z - static_cast<float>(k);
        const std::array<std::uint8_t, 4>&a = d_[in(i, j, k)], &b = d_[in(i, j, k + 1)];
        auto piano = [&](const std::array<std::uint8_t, 4>& q) {
            const float e = q[0], f = q[1], g = q[2], h = q[3];
            return e + (f - e) * u + (g - e) * v + (e - f - g + h) * u * v;
        };
        const float p = piano(a);
        return (p + (piano(b) - p) * w) * (1.0f / 255);
    }

private:
    static constexpr int L = 64;
    std::vector<std::array<std::uint8_t, 4>> d_;
    static std::size_t in(int i, int j, int k) { return static_cast<std::size_t>(((k & (L - 1)) * L + (j & (L - 1))) * L + (i & (L - 1))); }
    Bozzi();
};
struct Nube_ {                     // una nube come la vede chi sta in un punto: metri da lì
    static constexpr int MAX = 24;
    float x[MAX], y[MAX], z[MAX], r[MAX], piatto[MAX];
    int n = 0;
    float base = 0, alto = 500, lega = 100, gobbe = 60, sx = 0, sy = 0, sz = 0, s1 = 0.001f, s2 = 0.006f;     // lega: quanto i lobi si fondono; gobbe: quanto sporgono i cavolfiori
    float sfatta = 0, peso = 0;    // quanto si scioglie; quanto è spessa, e quindi scura di sotto
    float vicino = 0;
    int x0 = 0, x1 = 0, y0 = 0, y1 = 0;
    bool cupa = false;
    static Nube_ vista(const Cumulo& c, V3 da);
};
struct Raggio {                    // i lobi che un raggio può toccare
    int chi[Nube_::MAX], n = 0;
    float da = 1e9f, a = 0;
};
struct Vicini { int chi[Nube_::MAX], n = 0; };                    // i lobi che contano per un gruppo di raggi
Vicini attorno(const Nube_& k, V3 d, float largo);                // largo: rad, quanto si scostano dal raggio di mezzo
Raggio scegli(const Nube_& k, V3 d, const Vicini* solo = nullptr);                              // d: un versore
float scorza(const Nube_& k, const Raggio& q, float x, float y, float z, bool fine, float* rilievo = nullptr);   // distanza dalla superficie, circa; negativa dentro

}  // namespace kots
