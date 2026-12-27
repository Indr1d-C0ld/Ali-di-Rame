#pragma once
// Gli attrezzi di chi dipinge gli abitacoli: retino, cifre minute, fili, forme piene
#include <algorithm>
#include <cstring>
#include <vector>

#include "fili.hpp"
#include "grafica/cabina.hpp"
#include "grafica/rumore.hpp"

namespace kots::dentro_cabina {
using namespace rampa;
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA, CX = W / 2;
inline std::size_t S(int i) { return static_cast<std::size_t>(i); }
// Matrice di Bayer 4×4, come il resto del gioco
inline double ret(int x, int y) {
    static constexpr int B[16]{0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    return (B[S((y & 3) * 4 + (x & 3))] + 0.5) / 16.0;
}
inline std::uint8_t tono(Rampa r, double l, int x, int y) { return r.in(static_cast<int>(std::floor(l * (r.gradini - 1) + ret(x, y)))); }
constexpr int CH = 1300;           // fin dove arriva il foglio: sessantacinque gradi sotto lo sguardo dritto
constexpr std::uint16_t CIFRE[]{0b111101101101111, 0b010110010010111, 0b111001111100111, 0b111001111001111, 0b101101111001001, 0b111100111001111, 0b111100111101111, 0b111001010010010, 0b111101111101111, 0b111101111001111};
inline std::uint16_t segno_(char c) {
    if (c >= '0' && c <= '9') return CIFRE[c - '0'];
    switch (c) {
        case 'A': return 0b010101111101101; case 'B': return 0b110101110101110; case 'C': return 0b011100100100011; case 'D': return 0b110101101101110;
        case 'E': return 0b111100110100111; case 'F': return 0b111100110100100; case 'G': return 0b011100101101011; case 'H': return 0b101101111101101;
        case 'I': return 0b111010010010111; case 'K': return 0b101101110101101; case 'L': return 0b100100100100111; case 'M': return 0b101111111101101;
        case 'N': return 0b110101101101101; case 'O': return 0b010101101101010; case 'P': return 0b110101110100100; case 'Q': return 0b010101101111011; case 'J': return 0b001001001101010; case 'Y': return 0b101101010010010; case 'R': return 0b110101110101101;
        case 'S': return 0b011100010001110; case 'T': return 0b111010010010010; case 'U': return 0b101101101101111; case 'V': return 0b101101101101010;
        case 'W': return 0b101101111111101; case 'X': return 0b101101010101101; case 'Z': return 0b111001010100111; case '.': return 0b000000000000010;
        case '-': return 0b000000111000000; case '/': return 0b001001010100100; default: return 0;
    }
}
inline void segmento(Tela& t, double x0, double y0, double x1, double y1, double r0, double r1, std::uint8_t c, int sx = 0, int sy = 0, const Pittore* scura = nullptr) {
    const double dx = x1 - x0, dy = y1 - y0, l2 = std::max(1e-9, dx * dx + dy * dy), m = std::max(r0, r1) + 1;
    for (int y = static_cast<int>(std::min(y0, y1) - m); y <= static_cast<int>(std::max(y0, y1) + m); ++y)
        for (int x = static_cast<int>(std::min(x0, x1) - m); x <= static_cast<int>(std::max(x0, x1) + m); ++x) {
            const double k = std::clamp(((x - x0) * dx + (y - y0) * dy) / l2, 0.0, 1.0);
            if (std::hypot(x - x0 - k * dx, y - y0 - k * dy) > misto(r0, r1, k)) continue;
            const int X = x + sx, Y = y + sy;
            if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
            std::uint8_t& u = *(t.riga(Y) + X);
            u = scura ? scura->scuro(u, 2) : c;
        }
}
// Il modellato delle capsule, dove si vuole: sullo schermo o sul fondo dipinto
template <class M>
void modella(const std::vector<Capsula>& forme, double luce, int lx0, int ly0, int lx1, int ly1, M metti) {
    if (forme.empty()) return;
    double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
    for (const auto& c : forme) {
        const double r = std::max(c.r0, c.r1) + 1;
        x0 = std::min({x0, c.x0 - r, c.x1 - r}), x1 = std::max({x1, c.x0 + r, c.x1 + r}), y0 = std::min({y0, c.y0 - r, c.y1 - r}), y1 = std::max({y1, c.y0 + r, c.y1 + r});
    }
    const int X0 = std::max(lx0, static_cast<int>(x0)), X1 = std::min(lx1 - 1, static_cast<int>(x1)), Y0 = std::max(ly0, static_cast<int>(y0)), Y1 = std::min(ly1 - 1, static_cast<int>(y1)), largo = X1 - X0 + 1;
    if (X1 < X0 || Y1 < Y0) return;
    struct Cima { double alto; int chi; };      // per ogni pixel, chi sporge di più: ogni forma guarda solo nel suo riquadro
    static thread_local std::vector<Cima> cime;
    static thread_local std::vector<std::pair<int, int>> tratti;
    cime.assign(S(largo) * S(Y1 - Y0 + 1), {-1e9, -1}), tratti.assign(S(Y1 - Y0 + 1), {X1 + 1, X0 - 1});
    for (std::size_t n = 0; n < forme.size(); ++n) {
        const auto& c = forme[n];
        const double R = std::max(c.r0, c.r1) + 1, dx = c.x1 - c.x0, dy = c.y1 - c.y0, l2 = std::max(1e-9, dx * dx + dy * dy);
        const int xa = std::max(X0, static_cast<int>(std::min(c.x0, c.x1) - R)), xb = std::min(X1, static_cast<int>(std::max(c.x0, c.x1) + R)), ya = std::max(Y0, static_cast<int>(std::min(c.y0, c.y1) - R)), yb = std::min(Y1, static_cast<int>(std::max(c.y0, c.y1) + R));
        if (xa > xb) continue;
        for (int y = ya; y <= yb; ++y) {
            auto& t = tratti[S(y - Y0)];
            t.first = std::min(t.first, xa), t.second = std::max(t.second, xb);
            for (int x = xa; x <= xb; ++x) {
                const double k = std::clamp(((x - c.x0) * dx + (y - c.y0) * dy) / l2, 0.0, 1.0), r = misto(c.r0, c.r1, k), ex = x - c.x0 - k * dx, ey = y - c.y0 - k * dy, d2 = ex * ex + ey * ey;
                if (d2 > r * r) continue;
                Cima& m = cime[S(y - Y0) * S(largo) + S(x - X0)];
                if (const double h = c.z + std::sqrt(r * r - d2); h > m.alto) m = {h, static_cast<int>(n)};
            }
        }
    }
    for (int y = Y0; y <= Y1; ++y)
        for (int x = tratti[S(y - Y0)].first; x <= tratti[S(y - Y0)].second; ++x) {
            const int quale = cime[S(y - Y0) * S(largo) + S(x - X0)].chi;
            if (quale < 0) continue;
            const Capsula* const chi = &forme[S(quale)];
            const double dx = chi->x1 - chi->x0, dy = chi->y1 - chi->y0, l2 = std::max(1e-9, dx * dx + dy * dy), k = std::clamp(((x - chi->x0) * dx + (y - chi->y0) * dy) / l2, 0.0, 1.0);
            const double r = misto(chi->r0, chi->r1, k), ex = x - chi->x0 - k * dx, ey = y - chi->y0 - k * dy, d2 = ex * ex + ey * ey, nx = ex / r, ny = ey / r, nz = std::sqrt(std::max(0.0, r * r - d2)) / r, orlo = std::sqrt(d2) / r, lungo = k * std::sqrt(l2);
            const double l = std::max(0.0, -0.46 * nx - 0.62 * ny + 0.64 * nz), spec = chi->lucido * std::pow(std::max(0.0, -0.36 * nx - 0.50 * ny + 0.79 * nz), 26);
            double g = 0.10 * (trama(x * 0.21, y * 0.21, static_cast<std::uint32_t>(std::abs(chi->z) * 7) & 255u, 2) - 0.5);
            if (chi->pieghe > 0) {     // panno e cuoio: pieghe di traverso, piu fitte alle giunture
                const double f = trama(lungo * 0.055 + 2.2 * nx, nx * 1.3 + chi->z, 611, 3);
                g += chi->pieghe * ((f - 0.5) * 0.9 - 0.30 * std::max(0.0, 1 - std::abs(f - 0.36) * 22));
            } else if (chi->pieghe < 0) g += -chi->pieghe * std::sin(lungo * 0.9) ;   // tubo flessibile: a spire
            metti(x, y, tono(chi->r, std::clamp((0.10 + 0.78 * l) * luce + chi->alb + g + spec - (orlo > 0.93 ? 0.16 : 0.0), 0.0, 1.0), x, y));
        }
}
}  // namespace kots::dentro_cabina
