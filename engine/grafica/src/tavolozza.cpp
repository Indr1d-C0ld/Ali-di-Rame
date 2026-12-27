#include "grafica/tavolozza.hpp"

#include "grafica/tela.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {

namespace {
// Rampa per punti: le ombre scivolano verso il freddo, le luci verso il caldo. È la mano del disegnatore, non una scala di luminosità
void stendi(Tavolozza& t, Rampa r, const std::vector<std::uint32_t>& c) {
    for (int k = 0; k < r.gradini; ++k) {
        const double x = static_cast<double>(k) / (r.gradini - 1) * static_cast<double>(c.size() - 1);
        const auto i = std::min(static_cast<std::size_t>(x), c.size() - 2);
        const double f = x - static_cast<double>(i);
        std::uint32_t v = 0;
        for (int s : {16, 8, 0}) {
            const double a = (c[i] >> s) & 255u, b = (c[i + 1] >> s) & 255u;
            v |= static_cast<std::uint32_t>(std::lround(a + (b - a) * f)) << s;
        }
        t.imposta(r.base + k, v);
    }
}
}  // namespace

Tavolozza Tavolozza::piave() {
    Tavolozza t;
    const std::uint32_t s[8]{0x0b0b10, 0xf4efe2, 0x8d8a86, 0x4a4a50, 0xd23a2a, 0xe0b040, 0x4f9a50, 0x5a86b8};
    for (int i = 0; i < 8; ++i) t.imposta(i, s[i]);
    using namespace rampa;
    stendi(t, TELA, {0x2e2a2e, 0x5e5650, 0x97897a, 0xc4b79c, 0xe2d8bc, 0xfaf4de});
    stendi(t, OLIVA, {0x14201c, 0x263626, 0x3e5230, 0x5c7040, 0x84945a, 0xaeb87e});
    stendi(t, TERRA, {0x1c1416, 0x382420, 0x5a3a2a, 0x7c5438, 0xa27a54, 0xc8a47c});
    stendi(t, OCRA, {0x2a2018, 0x54401f, 0x86682e, 0xb08e42, 0xcfb062, 0xead494});
    stendi(t, COMPENSATO, {0x24140f, 0x4c2a14, 0x7e4a1c, 0xaa6c28, 0xcc9040, 0xe4b264, 0xf6d896, 0xfff0c8});
    stendi(t, METALLO, {0x15171e, 0x2f333c, 0x535a64, 0x7c8690, 0xa6b0b6, 0xccd4d6, 0xf2f6f4});
    stendi(t, ROSSO, {0x2a0c12, 0x5c141a, 0x94201f, 0xc03428, 0xda5a40, 0xf08c68});
    stendi(t, BIANCO, {0x4a4c5c, 0x7e8290, 0xacb0b6, 0xd2d4d0, 0xeceae0, 0xfffcf0});
    stendi(t, VERDE, {0x0c2018, 0x163a26, 0x1f5a34, 0x2f7c42, 0x54a05a, 0x8cc482});
    stendi(t, NERO, {0x08080c, 0x141419, 0x222228, 0x34343a, 0x4c4c50, 0x6c6a6a});
    stendi(t, CUOIO, {0x160c0a, 0x301b13, 0x50301e, 0x744a2c, 0x986840, 0xbe9062});
    stendi(t, PELLE, {0x4a2420, 0x84483a, 0xb87458, 0xdca07c, 0xf4c8a4});
    stendi(t, LEGNO, {0x24160e, 0x4a2f1a, 0x745030, 0xa0784a, 0xc8a470, 0xe8cc9c});
    stendi(t, FUOCO, {0x1a0a08, 0x4a100c, 0x8c1c0c, 0xcc3c0c, 0xf07014, 0xfca62c, 0xfede6c, 0xfffce0});
    stendi(t, FUMO, {0x0c0c0e, 0x1e1e22, 0x36363a, 0x525254, 0x747474, 0x9a9a98, 0xc0c0bc, 0xe6e6e0});
    stendi(t, CIELO, {0x274a80, 0x3a659c, 0x5684b6, 0x7ba4ca, 0xa3c1d8, 0xc8d8de, 0xe4e6de});
    stendi(t, PRATO, {0x1c2a22, 0x2c402a, 0x425a34, 0x5e7440, 0x7d8e52, 0x9ea66c, 0xb8bc92});
    stendi(t, CAMPO, {0x2e2622, 0x4e3e32, 0x705a44, 0x94795a, 0xb69c78, 0xd2be9c, 0xe8dcc4});
    stendi(t, MONTE, {0x34465c, 0x466078, 0x5e7a92, 0x7c95a8, 0x9cb0bc, 0xbcc8cc, 0xdadfdc});
    stendi(t, ACQUA, {0x1c3a4a, 0x2c5866, 0x487c86, 0x74a2a4, 0xa8c8c2});
    stendi(t, GRIGIOVERDE, {0x141819, 0x272f2b, 0x414b41, 0x60695a, 0x838b75, 0xa8ac93, 0xcbcbb3});
    stendi(t, GRIGIOAZZURRO, {0x161a24, 0x2c3543, 0x4a5665, 0x6e7b88, 0x98a3a8, 0xc6ccc8});
    stendi(t, NUBE, {0x6c7c92, 0x8c9aac, 0xacb6c0, 0xccd0d0, 0xe6e4dc, 0xf8f4ea, 0xfffefa});
    stendi(t, VAMPA, {0xffb040, 0xffe080, 0xfff6c8, 0xffffff});
    return t;
}

Tavolozza Tavolozza::col_tempo(double nubi, double pioggia, double gradi, double umido, double sole, double neve, double inverno, double buio, double luna) {
    // di notte il colore se ne va: resta l'azzurro che l'occhio al buio crede di vedere. La luna piena dà forma, le stelle appena il contorno [S]
    Tavolozza t = piave();
    using namespace rampa;
    const double grigio = std::clamp((nubi - 0.55) / 0.40, 0.0, 1.0), bagna = std::clamp(pioggia / 6.0, 0.0, 1.0), gelo = std::clamp((4 - gradi) / 9.0, 0.0, 1.0), afa = std::clamp((gradi - 22) / 8.0, 0.0, 1.0) * umido;
    const double sera = liscio(0.30, 0.03, sole) * (1 - 0.8 * grigio), notte = liscio(0.06, -0.14, sole) * (1 - buio), bianca = liscio(0.3, 5.0, neve);
    for (int i = 8; i < 252; ++i) {
        if (i >= FUOCO.base && i < FUOCO.base + FUOCO.gradini) continue;   // il fuoco resta fuoco
        const auto c = t.rgb(i);
        double r = c[0], g = c[1], b = c[2];
        const double l = 0.30 * r + 0.59 * g + 0.11 * b;
        const bool cielo = (i >= CIELO.base && i < CIELO.base + CIELO.gradini) || (i >= NUBE.base && i < NUBE.base + NUBE.gradini), lontano = i >= MONTE.base && i < MONTE.base + MONTE.gradini, terra = i >= PRATO.base && i < CAMPO.base + CAMPO.gradini;
        auto verso = [&](double k, double R, double G, double B) { r += (R - r) * k, g += (G - g) * k, b += (B - b) * k; };
        verso(0.42 * grigio, l * 0.96, l * 0.99, l * 1.05);
        if (cielo) verso(0.72 * grigio, 128 - 26 * bagna, 136 - 26 * bagna, 146 - 24 * bagna);
        if (lontano) verso(0.55 * grigio, 116, 124, 134);
        if (terra) verso(0.38 * gelo, l * 1.10 + 14, l * 1.05 + 12, l * 1.02 + 12);   // la brina sui campi
        if (cielo || lontano) verso(0.30 * afa, 226, 214, 184);
        else verso(0.12 * afa, 224, 206, 160);
        if (i >= PRATO.base && i < PRATO.base + PRATO.gradini) verso(0.52 * inverno, l * 1.10 + 6, l * 0.98 + 3, l * 0.70);     // l'erba d'inverno è paglia
        if (terra) verso(0.88 * bianca, 146 + 0.42 * l, 152 + 0.41 * l, 164 + 0.36 * l);      // la neve prende la luce del cielo
        // l'alba e il tramonto: la rampa del cielo va dallo zenit all'orizzonte, e a scaldarsi è l'orizzonte
        if (i >= CIELO.base && i < CIELO.base + CIELO.gradini) {
            const double u = static_cast<double>(i - CIELO.base) / (CIELO.gradini - 1), caldo_ = liscio(0.45, 1.0, u);
            verso(sera * 0.85 * caldo_, 250, 190 - 14 * (1 - u) * 5, 128), verso(sera * 0.45 * (1 - caldo_), 62, 74, 124);
        } else if (i >= NUBE.base && i < NUBE.base + NUBE.gradini) {
            const double u = static_cast<double>(i - NUBE.base) / (NUBE.gradini - 1);
            verso(sera * 0.55 * u, 255, 206, 160), verso(sera * 0.50 * (1 - u), 104, 96, 128);
        } else if (lontano) verso(0.42 * sera, 206, 160, 140);
        else {
            const double chiaro = l / 255;
            verso(0.30 * sera * chiaro, 255, 186, 116), verso(0.26 * sera * (1 - chiaro), 40, 36, 66);
        }
        verso(0.72 * notte, 0.20 * l, 0.24 * l, 0.42 * l + 10);
        const double k = 1 - 0.13 * grigio - 0.14 * bagna;
        if (buio > 0) {
            const double f = 0.20 + 0.80 * std::pow(std::clamp(luna, 0.0, 1.0), 0.7), L = std::clamp((0.30 * r + 0.59 * g + 0.11 * b) / 255, 0.0, 1.0);
            if (i >= CIELO.base && i < CIELO.base + CIELO.gradini) {
                const double u = static_cast<double>(i - CIELO.base) / (CIELO.gradini - 1), q = u * u * (1 - 0.45 * grigio);
                verso(buio, 3 + 9 * f + q * (13 + 46 * f), 5 + 15 * f + q * (18 + 57 * f), 15 + 33 * f + std::pow(u, 1.6) * (20 + 56 * f));
            } else {
                const double e = std::pow(L, 1.18), resta_ = 0.20;
                verso(buio, (1 - resta_) * (e * (26 + 156 * f)) + resta_ * r * (0.10 + 0.44 * f) + 1, (1 - resta_) * (e * (34 + 186 * f)) + resta_ * g * (0.12 + 0.46 * f) + 2, (1 - resta_) * (e * (52 + 204 * f)) + resta_ * b * (0.16 + 0.52 * f) + 6);
            }
        }
        auto m = [&](double x) { return static_cast<std::uint32_t>(std::clamp(std::lround(x * k), 0L, 255L)); };
        t.imposta(i, m(r) << 16 | m(g) << 8 | m(b));
    }
    if (buio > 0.5) t.notte = true, stendi(t, LUME, {0x140d0a, 0x2c1c12, 0x523420, 0x805434, 0xb07c4c, 0xd8a86c, 0xf6d49c});
    return t;
}

Riporto::Riporto(const Tavolozza& scena, const Tavolozza& pagina) {
    std::array<std::array<double, 3>, 256> sua{};
    for (int i = 0; i < 256; ++i) for (int k = 0; k < 3; ++k) sua[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] = pagina.rgb(i)[static_cast<std::size_t>(k)];
    for (int c = 0; c < 256; ++c) {
        const auto q = scena.rgb(c);
        std::array<double, 3> e{};
        for (int k = 0; k < 4; ++k) {            // il più vicino, poi quello che corregge lo scarto, e così via; mai troppo lontano, o si vede la grana
            double meglio = 1e18;
            std::size_t chi = 8;
            for (std::size_t i = 8; i < 256; ++i) {
                const double r = q[0] + 0.7 * e[0] - sua[i][0], g = q[1] + 0.7 * e[1] - sua[i][1], b = q[2] + 0.7 * e[2] - sua[i][2];
                const double r0 = q[0] - sua[i][0], g0 = q[1] - sua[i][1], b0 = q[2] - sua[i][2], l = 0.30 * r + 0.59 * g + 0.11 * b, d = 2 * r * r + 4 * g * g + 3 * b * b + 6 * l * l + 0.5 * (2 * r0 * r0 + 4 * g0 * g0 + 3 * b0 * b0);
                if (d < meglio) meglio = d, chi = i;
            }
            if (c < 8) chi = static_cast<std::size_t>(c);                                              // i grigi del sistema non cambiano mai: sono le stelle
            else if (c >= 252 && k > 0) chi = c_[static_cast<std::size_t>(c)][0];                      // le luci sono punti di un solo pixel: col retino si spegnerebbero a caso
            c_[static_cast<std::size_t>(c)][static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(chi);
            for (std::size_t n = 0; n < 3; ++n) e[n] += q[n] - sua[chi][n];
        }
    }
}
void Riporto::applica(Tela& t) const {
    static constexpr std::uint8_t RETINO[4][4]{{0, 2, 1, 3}, {3, 1, 2, 0}, {1, 3, 0, 2}, {2, 0, 3, 1}};
    for (int y = 0; y < t.altezza(); ++y) {
        std::uint8_t* r = t.riga(y);
        for (int x = 0; x < t.larghezza(); ++x) r[x] = c_[r[x]][RETINO[y & 3][x & 3]];
    }
}

}  // namespace kots
