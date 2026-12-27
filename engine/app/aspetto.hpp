#pragma once
// Come la tela arriva sullo schermo: dove sta nella finestra, e con quale luce. Senza SDL, così si prova.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "grafica/tela.hpp"

namespace kots {

struct Aspetto {
    enum class Modo { proporzione, stirata, interi } modo = Modo::proporzione;
    bool netti = false;            // i punti ingranditi a misure non intere: netti, o tutti larghi uguali con un filo di sfumatura
    bool sincrono = true, intero = false;
    double luce = 0, contrasto = 0, colore = 1;      // −0.5…0.5, −0.5…0.5, 0…1.5
    bool operator==(const Aspetto&) const = default;
};

inline std::array<float, 4> riquadro(int w, int h, Aspetto::Modo m) {
    const float W = static_cast<float>(std::max(1, w)), H = static_cast<float>(std::max(1, h));
    if (m == Aspetto::Modo::stirata) return {0, 0, W, H};
    float k = std::min(W / LARGHEZZA_TELA, H / ALTEZZA_TELA);
    if (m == Aspetto::Modo::interi && k >= 1) k = std::floor(k);        // più piccola della tela non c'è un intero: si torna in proporzione
    const float x = std::round(LARGHEZZA_TELA * k), y = std::round(ALTEZZA_TELA * k);
    return {std::floor((W - x) / 2), std::floor((H - y) / 2), x, y};
}
inline std::array<std::uint8_t, 3> regola_colore(std::array<std::uint8_t, 3> c, const Aspetto& a) {
    if (a.luce == 0 && a.contrasto == 0 && a.colore == 1) return c;
    std::array<double, 3> v{};
    for (std::size_t i = 0; i < 3; ++i) v[i] = c[i] / 255.0;
    const double g = 0.299 * v[0] + 0.587 * v[1] + 0.114 * v[2];
    for (std::size_t i = 0; i < 3; ++i) {
        double x = std::clamp(g + (v[i] - g) * a.colore, 0.0, 1.0);
        x = std::pow(x, std::exp2(-1.6 * a.luce));
        x = std::clamp(0.5 + (x - 0.5) * (a.contrasto >= 0 ? 1 + 1.2 * a.contrasto : 1 + a.contrasto), 0.0, 1.0);
        c[i] = static_cast<std::uint8_t>(std::lround(x * 255));
    }
    return c;
}

}  // namespace kots
