#pragma once
// Colli e monti sullo schermo: i triangoli del rilievo (nucleo/rilievo) in una carta di profondità, a dettaglio calante con la distanza. I colori li mette paesaggio.cpp.

#include <vector>

#include "grafica/pittore.hpp"

namespace kots {

struct Monti {
    int W = 0, H = 0;
    bool niente = true;                // nel quadro non c'è un colle
    std::vector<float> inv;            // un pixel, l'inverso della profondità; zero: qui il rilievo non si vede
    void stendi(const Occhio& o, int larghezza, int altezza, double lontano);
    float in(int x, int y) const { return inv[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(x)]; }
    float& in(int x, int y) { return inv[static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(x)]; }

private:
    struct Faccia { float x[3], y[3]; double gx, gy, g0; float cima; short y0, y1; };
    struct Riquadro { int i, j, passo; std::vector<Faccia> f; std::vector<V3> v; short y0, y1; };
    std::vector<Riquadro> q_;
    std::size_t quanti_ = 0;
};

}  // namespace kots
