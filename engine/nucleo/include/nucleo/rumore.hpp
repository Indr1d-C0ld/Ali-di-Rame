#pragma once
// Rumore a valori, intero e ripetibile. Serve a mimetiche, venature, strappi, nubi, fumi.

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace kots {

inline double grana(int x, int y, std::uint32_t s) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffffu) / 65535.0;
}
inline double rumore(double x, double y, std::uint32_t s) {
    const int i = static_cast<int>(x) - (x < 0), j = static_cast<int>(y) - (y < 0);   // senza chiamate: std::floor qui costa più del resto
    double u = x - i, v = y - j;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    const double a = grana(i, j, s), b = grana(i + 1, j, s), c = grana(i, j + 1, s), d = grana(i + 1, j + 1, s);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
inline double nuvole(double x, double y, std::uint32_t s, int ottave = 4) {   // 0…1
    double a = 0.5, t = 0, n = 0;
    for (int k = 0; k < ottave; ++k, a *= 0.5) t += a * rumore(x, y, s + static_cast<std::uint32_t>(k) * 101u), n += a, x = x * 2.03 + 17.1, y = y * 2.03 + 9.7;
    return t / n;
}

// La stessa grana già calcolata, che si ripete ogni 64 unità: per ciò che si dipinge su centinaia di migliaia di pixel a quadro
template <int LATO, int PER, int OTTAVE>   // lato della tabella, punti per unità, ottave
class Trama_ {
public:
    static const Trama_& comune() {
        static const Trama_ t;
        return t;
    }
    double operator()(double x, double y, std::uint32_t s) const {
        x = x * PER + (s * 37u % LATO), y = y * PER + (s * 91u % LATO);
        const int i = static_cast<int>(x) - (x < 0), j = static_cast<int>(y) - (y < 0);
        const float u = static_cast<float>(x - i), v = static_cast<float>(y - j);
        // i quattro angoli stanno insieme, un byte l'uno: una sola lettura in memoria
        const std::array<std::uint8_t, 4> q = d_[static_cast<std::size_t>((j & (LATO - 1)) * LATO + (i & (LATO - 1)))];
        const float a = q[0], b = q[1], c = q[2], d = q[3];
        return static_cast<double>((a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v) * (1.0f / 255));
    }

private:
    std::vector<std::array<std::uint8_t, 4>> d_;
    Trama_() : d_(static_cast<std::size_t>(LATO) * LATO) {
        auto in = [&](int i, int j) -> std::array<std::uint8_t, 4>& { return d_[static_cast<std::size_t>((j & (LATO - 1)) * LATO + (i & (LATO - 1)))]; };
        for (int j = 0; j < LATO; ++j)
            for (int i = 0; i < LATO; ++i) {
                double t = 0, n = 0, a = 0.5;
                for (int k = 0, per = LATO / PER; k < OTTAVE; ++k, a *= 0.5, per *= 2) {   // ogni ottava si chiude sul bordo
                    const double x = static_cast<double>(i) * per / LATO, y = static_cast<double>(j) * per / LATO;
                    const int xi = static_cast<int>(x), yi = static_cast<int>(y);
                    double u = x - xi, v = y - yi;
                    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
                    const std::uint32_t s = 500u + static_cast<std::uint32_t>(k);
                    const double e = grana(xi, yi, s), f = grana((xi + 1) % per, yi, s), g = grana(xi, (yi + 1) % per, s), h = grana((xi + 1) % per, (yi + 1) % per, s);
                    t += a * (e + (f - e) * u + (g - e) * v + (e - f - g + h) * u * v), n += a;
                }
                const auto k = static_cast<std::uint8_t>(t / n * 255 + 0.5);
                in(i, j)[0] = k, in(i - 1, j)[1] = k, in(i, j - 1)[2] = k, in(i - 1, j - 1)[3] = k;
            }
    }
};
using Trama = Trama_<512, 8, 4>;          // 1 MB: il tempo se ne va in letture, non in conti
using TramaFitta = Trama_<256, 4, 2>;   // per le grane minute: 256 KB, resta nella memoria veloce del processore anche saltando da un punto all'altro
inline double trama(double x, double y, std::uint32_t s, int = 4) { return Trama::comune()(x, y, s); }
inline double trama_fitta(double x, double y, std::uint32_t s) { return TramaFitta::comune()(x, y, s); }

inline constexpr std::uint8_t BAYER4[4][4]{{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
inline double retino(int x, int y) { return (BAYER4[y & 3][x & 3] + 0.5) / 16.0; }

}  // namespace kots
