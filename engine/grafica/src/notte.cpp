#include "grafica/notte.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "fili.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/astri.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/scena.hpp"

namespace kots {

namespace {
using namespace rampa;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double quadro(V3 a) { return punto(a, a); }

// Le stelle fino alla quarta grandezza che fanno le figure: ascensione retta in ore, declinazione in gradi, grandezza (catalogo al 2000; precessa() le riporta al 1918)
struct Stella { float ra, de, mag; };
constexpr Stella STELLE[]{
    // Orse, Drago, Cefeo, Cassiopea
    {11.062f, 61.75f, 1.79f}, {11.031f, 56.38f, 2.37f}, {11.897f, 53.69f, 2.44f}, {12.257f, 57.03f, 3.31f}, {12.900f, 55.96f, 1.77f}, {13.399f, 54.93f, 2.23f}, {13.792f, 49.31f, 1.86f}, {2.530f, 89.26f, 1.98f}, {14.845f, 74.16f, 2.08f}, {15.345f, 71.83f, 3.05f},
    {17.537f, 86.59f, 4.35f}, {16.766f, 82.04f, 4.23f}, {15.734f, 77.79f, 4.32f}, {16.292f, 75.76f, 4.95f}, {17.943f, 51.49f, 2.23f}, {17.507f, 52.30f, 2.79f}, {14.073f, 64.38f, 3.65f}, {16.400f, 61.51f, 2.74f}, {17.146f, 65.71f, 3.17f}, {15.415f, 58.97f, 3.29f}, {19.209f, 67.66f, 3.07f},
    {21.310f, 62.59f, 2.51f}, {21.478f, 70.56f, 3.23f}, {23.656f, 77.63f, 3.21f}, {22.828f, 66.20f, 3.52f}, {22.181f, 58.20f, 3.35f}, {0.675f, 56.54f, 2.23f}, {0.153f, 59.15f, 2.27f}, {0.945f, 60.72f, 2.47f}, {1.430f, 60.24f, 2.68f}, {1.907f, 63.67f, 3.37f},
    // Boote, Corona, Ercole, Cani da caccia
    {14.261f, 19.18f, -0.05f}, {14.750f, 27.07f, 2.37f}, {13.911f, 18.40f, 2.68f}, {14.535f, 38.31f, 3.03f}, {15.032f, 40.39f, 3.50f}, {15.258f, 33.31f, 3.47f}, {15.578f, 26.71f, 2.23f}, {15.464f, 29.11f, 3.68f}, {15.712f, 26.30f, 3.84f}, {15.549f, 31.36f, 4.14f}, {15.960f, 26.88f, 4.15f},
    {16.504f, 21.49f, 2.77f}, {16.688f, 31.60f, 2.81f}, {16.715f, 38.92f, 3.50f}, {17.251f, 36.81f, 3.16f}, {17.005f, 30.93f, 3.92f}, {17.251f, 24.84f, 3.14f}, {17.244f, 14.39f, 3.00f}, {12.934f, 38.32f, 2.89f},
    // Lira, Cigno, Aquila, Delfino
    {18.616f, 38.78f, 0.03f}, {18.835f, 33.36f, 3.45f}, {18.982f, 32.69f, 3.24f}, {20.690f, 45.28f, 1.25f}, {20.371f, 40.26f, 2.20f}, {20.770f, 33.97f, 2.46f}, {19.750f, 45.13f, 2.87f}, {19.512f, 27.96f, 3.08f}, {21.216f, 30.23f, 3.20f}, {19.846f, 8.87f, 0.77f}, {19.771f, 10.61f, 2.72f},
    {19.922f, 6.41f, 3.71f}, {19.090f, 13.86f, 2.99f}, {20.188f, -0.82f, 3.23f}, {19.425f, 3.11f, 3.36f}, {19.104f, -4.88f, 3.43f}, {20.626f, 14.60f, 3.60f}, {20.661f, 15.91f, 3.77f}, {20.777f, 16.12f, 3.90f}, {20.724f, 15.07f, 4.40f}, {20.554f, 11.30f, 4.03f},
    // Pegaso, Andromeda, Perseo, Ariete, Triangolo
    {23.079f, 15.21f, 2.48f}, {23.063f, 28.08f, 2.42f}, {0.221f, 15.18f, 2.83f}, {21.736f, 9.87f, 2.39f}, {22.691f, 10.83f, 3.40f}, {22.717f, 30.22f, 2.94f}, {0.140f, 29.09f, 2.06f}, {1.162f, 35.62f, 2.05f}, {2.065f, 42.33f, 2.26f}, {0.655f, 30.86f, 3.27f}, {3.405f, 49.86f, 1.79f},
    {3.136f, 40.96f, 2.12f}, {3.080f, 53.51f, 2.93f}, {3.715f, 47.79f, 3.01f}, {3.964f, 40.01f, 2.89f}, {3.902f, 31.88f, 2.85f}, {2.120f, 23.46f, 2.00f}, {1.911f, 20.81f, 2.64f}, {2.159f, 34.99f, 3.00f}, {1.885f, 29.58f, 3.42f},
    // Auriga, Toro, Pleiadi, Orione
    {5.278f, 46.00f, 0.08f}, {5.992f, 44.95f, 1.90f}, {5.995f, 37.21f, 2.62f}, {4.950f, 33.17f, 2.69f}, {5.033f, 43.82f, 2.99f}, {5.109f, 41.23f, 3.18f}, {4.599f, 16.51f, 0.85f}, {5.438f, 28.61f, 1.65f}, {5.627f, 21.14f, 3.00f}, {3.791f, 24.11f, 2.87f}, {3.819f, 24.05f, 3.63f}, {3.748f, 24.11f, 3.70f},
    {3.763f, 24.37f, 3.87f}, {3.772f, 23.95f, 4.18f}, {3.753f, 24.47f, 4.30f}, {4.478f, 15.87f, 3.40f}, {4.330f, 15.63f, 3.65f}, {4.382f, 17.54f, 3.76f}, {4.477f, 19.18f, 3.53f}, {5.919f, 7.41f, 0.50f}, {5.242f, -8.20f, 0.13f}, {5.419f, 6.35f, 1.64f}, {5.533f, -0.30f, 2.23f}, {5.604f, -1.20f, 1.70f},
    {5.679f, -1.94f, 1.77f}, {5.796f, -9.67f, 2.09f}, {5.591f, -5.91f, 2.77f}, {5.586f, 9.93f, 3.50f}, {5.545f, -17.82f, 2.58f}, {5.471f, -20.76f, 2.84f},
    // Cani, Gemelli, Leone, Idra
    {6.752f, -16.72f, -1.46f}, {6.378f, -17.96f, 1.98f}, {7.140f, -26.39f, 1.84f}, {6.977f, -28.97f, 1.50f}, {7.402f, -29.30f, 2.45f}, {7.655f, 5.22f, 0.34f}, {7.453f, 8.29f, 2.90f}, {7.577f, 31.89f, 1.58f}, {7.755f, 28.03f, 1.14f}, {6.629f, 16.40f, 1.93f}, {6.383f, 22.51f, 2.88f}, {6.732f, 25.13f, 2.98f},
    {7.068f, 20.57f, 3.90f}, {7.335f, 21.98f, 3.53f}, {10.140f, 11.97f, 1.35f}, {10.333f, 19.84f, 2.01f}, {11.818f, 14.57f, 2.14f}, {11.235f, 20.52f, 2.56f}, {9.764f, 23.77f, 2.98f}, {10.278f, 23.42f, 3.44f}, {10.122f, 16.76f, 3.52f}, {11.237f, 15.43f, 3.34f}, {9.460f, -8.66f, 1.98f},
    // Vergine, Corvo, Bilancia, Scorpione, Ofiuco, Sagittario, Capricorno, Acquario, Balena
    {13.420f, -11.16f, 1.04f}, {12.694f, -1.45f, 2.74f}, {13.036f, 10.96f, 2.83f}, {13.578f, -0.60f, 3.37f}, {12.927f, 3.40f, 3.38f}, {12.263f, -17.54f, 2.59f}, {12.573f, -23.40f, 2.65f}, {12.498f, -16.52f, 2.95f}, {12.169f, -22.62f, 3.00f}, {15.283f, -9.38f, 2.61f}, {14.848f, -16.04f, 2.75f},
    {16.490f, -26.43f, 1.06f}, {16.091f, -19.81f, 2.56f}, {16.006f, -22.62f, 2.29f}, {15.981f, -26.11f, 2.89f}, {16.598f, -28.22f, 2.82f}, {16.836f, -34.29f, 2.29f}, {17.560f, -37.10f, 1.62f}, {17.582f, 12.56f, 2.08f}, {17.173f, -15.72f, 2.43f}, {16.619f, -10.57f, 2.54f}, {16.239f, -3.69f, 2.73f},
    {17.725f, 4.57f, 2.76f}, {15.738f, 6.43f, 2.63f}, {18.403f, -34.38f, 1.79f}, {18.921f, -26.30f, 2.05f}, {19.044f, -29.88f, 2.60f}, {18.350f, -29.83f, 2.72f}, {18.466f, -25.42f, 2.82f}, {18.761f, -26.99f, 3.17f}, {18.097f, -30.42f, 2.98f}, {19.116f, -27.67f, 3.32f}, {21.784f, -16.13f, 2.85f},
    {20.350f, -14.78f, 3.05f}, {20.301f, -12.54f, 3.58f}, {21.526f, -5.57f, 2.90f}, {22.096f, -0.32f, 2.95f}, {22.961f, -29.62f, 1.16f}, {0.726f, -17.99f, 2.04f}, {3.038f, 4.09f, 2.54f}};
constexpr double RA_G = 12.857, DE_G = 27.13;                 // il polo della Via Lattea

struct Cielo_ {                    // le stelle in assi fissi: girano tutte insieme
    struct Punto { V3 d; float mag; };
    std::vector<Punto> q;
    V3 polo;
    Cielo_() {
        auto fermo = [](double ra, double de) { const double a = ra * 15 * GRADI, d = de * GRADI; return V3{std::cos(d) * std::cos(a), std::cos(d) * std::sin(a), std::sin(d)}; };
        for (const auto& s : STELLE) { const V3 k = precessa(static_cast<double>(s.ra), static_cast<double>(s.de), -82); q.push_back({fermo(k.x, k.y), s.mag}); }
        polo = fermo(RA_G, DE_G);
        for (int i = 0; i < 5200; ++i) {                      // le altre, fino alla sesta: a caso, più fitte lungo la Via Lattea
            const double z = 2 * grana(i, 1, 501) - 1, a = 2 * PI * grana(i, 2, 501), r = std::sqrt(1 - z * z);
            const V3 d{r * std::cos(a), r * std::sin(a), z};
            const double b = std::abs(punto(d, polo));
            if (grana(i, 3, 501) > 0.32 + 0.68 * std::exp(-b * b / 0.05)) continue;
            q.push_back({d, static_cast<float>(3.9 + 2.2 * std::pow(grana(i, 4, 501), 0.45))});
        }
    }
};
V3 gira(V3 d, double sid) {        // dagli assi fissi al cielo del Piave
    const double f = 45.75 * GRADI, c = std::cos(sid), s = std::sin(sid), x = d.x * c + d.y * s, y = d.y * c - d.x * s;      // x al meridiano, y a est
    return {y, std::cos(f) * d.z - std::sin(f) * x, std::sin(f) * d.z + std::cos(f) * x};
}
std::array<float, 256> chiarezze() {                          // quanto è chiara di giorno ogni voce della tavolozza: di notte la forma è la stessa, manca solo la luce
    std::array<float, 256> a{};
    const Tavolozza t = Tavolozza::piave();
    for (int i = 0; i < 256; ++i) { const auto c = t.rgb(i); a[S(i)] = static_cast<float>((0.30 * c[0] + 0.59 * c[1] + 0.11 * c[2]) / 255); }
    return a;
}
bool acceso(std::uint8_t c) { return c >= VAMPA.base || (c >= FUOCO.base && c < FUOCO.base + FUOCO.gradini); }
}  // namespace

std::uint8_t a_lume(std::uint8_t c, double I, int x, int y, bool bianca) {
    static const std::array<float, 256> chiaro = chiarezze();
    if (acceso(c)) return c;
    const double v = std::pow(static_cast<double>(chiaro[c]), 0.8) * std::min(1.25, 1.5 * I / (0.35 + I)) * LUME.gradini + (retino(x, y) - 0.5) * 1.2;
    if (bianca) {                  // i grigi del sistema, che la notte non scurisce: quattro toni e il retino in mezzo
        const double w = v / LUME.gradini * 3.6 + 1.5 * (retino(x, y) - 0.5) * 0.66;
        return w > 2.5 ? SISTEMA.in(1) : w > 1.5 ? SISTEMA.in(2) : w > 0.62 ? SISTEMA.in(3) : c;
    }
    return v > 1.6 ? LUME.in(static_cast<int>(v)) : c;
}

void firmamento(Pittore& p, const Meteo& m, double tempo) {
    if (m.buio() < 0.25) return;
    const bool nuvolo = m.coperto() && p.occhio().pos.z < m.base;
    if (nuvolo) return;
    static const Cielo_ c;
    Tela& t = p.tela();
    const Occhio& o = p.occhio();
    const int W = t.larghezza(), H = t.altezza(), n = m.giorno < 0 ? giorno_di(1918, 5, 24) : m.giorno;
    const double sid = siderale(n, m.ora), sfondo = 1.4 * m.lunare() + 3.2 * (1 - m.buio()) + 1.4 * std::clamp(1 - m.visibile_a(o.pos.z) / 30000, 0.0, 0.8);       // luna, crepuscolo e foschia si mangiano le più deboli
    auto libero = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= W || y >= H || p.prof(x, y) < 1e8f) return false;
        const std::uint8_t q = *(t.riga(y) + x);
        return (q >= CIELO.base && q < CIELO.base + CIELO.gradini) || q >= VAMPA.base || (q >= NUBE.base && q < NUBE.base + NUBE.gradini);
    };
    auto dove = [&](V3 d, double& x, double& y) {
        const V3 b = o.q.inversa(d);
        if (b.x < 0.05 || d.z < 0.004) return false;
        x = o.cx - o.f * b.y / b.x, y = o.cy - o.f * b.z / b.x;
        return x > -4 && y > -4 && x < W + 4 && y < H + 4 && std::asin(std::min(1.0, d.z)) > orlo_dei_monti(std::atan2(d.y, d.x));
    };
    // --- la Via Lattea: un chiarore che si vede solo senza luna. Un conto ogni otto punti, in mezzo si sfuma
    if (const double via = m.buio() * (1 - liscio(0.08, 0.45, m.lunare())) * liscio(9000, 26000, p.visibile); via > 0.05) {
        const V3 A = o.q.ruota({1, 0, 0}), B = o.q.ruota({0, 1, 0}), C = o.q.ruota({0, 0, 1}), polo = gira(c.polo, sid), centro = gira(V3{-0.0548755, -0.8734371, -0.4838350}, sid);
        const V3 e1 = unita(centro - polo * punto(centro, polo)), e2 = vett(polo, e1);
        a_fette(H, 8, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y) {
                std::uint8_t* const r = t.riga(y);
                double prima = 0, dopo = 0;
                auto forte = [&](int x) {
                    const V3 d = unita(A + B * ((o.cx - x) / o.f) + C * ((o.cy - y) / o.f));
                    if (d.z < 0.02) return 0.0;
                    const double b = punto(d, polo), l = std::atan2(punto(d, e2), punto(d, e1)), cuore = std::exp(-l * l / 0.5);
                    const double largo = 0.10 + 0.07 * cuore, k = std::exp(-b * b / (largo * largo)), nubi_ = trama(l * 5.2 + 9, b * 13 + 3, 511, 4), fessura = liscio(0.045, 0.0, std::abs(b - 0.012 + 0.05 * (nubi_ - 0.5))) * liscio(2.2, 1.2, std::abs(l - 0.6));
                    return via * k * (0.70 + 0.80 * cuore) * (0.10 + 1.9 * nubi_ * nubi_ + 0.5 * nubi_) * (1 - 0.65 * fessura) * liscio(0.02, 0.30, d.z);
                };
                dopo = forte(0);
                for (int x = 0; x < W; ++x) {
                    if (!(x & 7)) prima = dopo, dopo = forte(x + 8);
                    const double v = misto(prima, dopo, (x & 7) / 8.0) * 7.0;
                    if (v < 0.2 || !libero(x, y) || r[x] < CIELO.base || r[x] >= CIELO.base + CIELO.gradini) continue;
                    const V3 d = A + B * ((o.cx - x) / o.f) + C * ((o.cy - y) / o.f);
                    if (d.z < 0.17 * norma(d) && std::asin(d.z / norma(d)) < orlo_dei_monti(std::atan2(d.y, d.x))) continue;
                    r[x] = CIELO.in(r[x] - CIELO.base + static_cast<int>(v + retino(x, y) - 0.5));
                }
            }
        });
    }
    auto accendi = [&](V3 d, double mag, std::uint32_t seme, bool ferma) {
        double x, y;
        if (!dove(d, x, y)) return;
        const double basso = std::min(9.0, 1 / std::max(0.05, d.z)), trema = ferma ? 0.0 : 0.09 * basso * (trama(tempo * 7.0, seme * 1.7, 521) - 0.5);        // l'aria spenge e fa tremare quelle basse
        const double g = mag + 0.22 * (basso - 1) + sfondo + trema * 2;
        const int X = static_cast<int>(x), Y = static_cast<int>(y);
        if (g > 6.0 || !libero(X, Y)) return;
        const std::uint8_t q = g < 1.2 ? VAMPA.in(3) : g < 2.7 ? SISTEMA.in(1) : g < 3.9 ? SISTEMA.in(2) : g < 5.2 ? SISTEMA.in(3) : CIELO.in(18);      // i grigi del sistema non si scuriscono con la notte
        t.pixel(X, Y, q);
        if (g < 2.1) for (const auto& [i, j] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) if (libero(X + i, Y + j)) t.pixel(X + i, Y + j, g < 0.8 ? SISTEMA.in(2) : g < 1.5 ? SISTEMA.in(3) : CIELO.in(16));
        if (g < -0.6) for (const auto& [i, j] : {std::pair{2, 0}, {-2, 0}, {0, 2}, {0, -2}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}}) if (libero(X + i, Y + j)) t.pixel(X + i, Y + j, SISTEMA.in(g < -2.5 ? 2 : 3));
    };
    std::uint32_t k = 0;
    for (const auto& s : c.q) accendi(gira(s.d, sid), static_cast<double>(s.mag), ++k, false);
    for (const auto& s : pianeti_alle(n, m.ora)) accendi(s.verso, s.mag, 1, true);
    if (const double nova = nova_dell_aquila(n, m.ora); nova < 6) accendi(in_cielo(18.747, 0.5, sid), nova, 7777, false);
    // --- la luna: due volte il vero, come il sole; i mari al loro posto, il lembo acceso verso il sole che non c'è più
    if (m.luna.z > -0.01) {
        const V3 b = o.q.inversa(m.luna);
        if (b.x > 0.05) {
            const double x0 = o.cx - o.f * b.y / b.x, y0 = o.cy - o.f * b.z / b.x, R = 0.0088 * o.f;
            V3 s = m.sole - m.luna * punto(m.sole, m.luna);
            const V3 sc = o.q.inversa(norma(s) > 1e-6 ? unita(s) : V3{0, 0, 1}), nord = o.q.inversa(unita(gira({0, 0, 1}, sid) - m.luna * punto(gira({0, 0, 1}, sid), m.luna)));
            const double sx = -sc.y, sy = -sc.z, sl = std::max(1e-6, std::hypot(sx, sy)), nx = -nord.y, ny = -nord.z, nl = std::max(1e-6, std::hypot(nx, ny)), kf = 2 * m.piena - 1;
            struct Mare { double x, y, r; };
            static constexpr Mare MARI[]{{-0.42, 0.42, 0.34}, {0.10, 0.48, 0.22}, {0.34, 0.20, 0.26}, {0.62, 0.34, 0.14}, {0.58, -0.06, 0.18}, {-0.56, 0.02, 0.32}, {-0.28, -0.42, 0.24}, {-0.62, -0.38, 0.14}};
            for (int y = static_cast<int>(y0 - R - 1); y <= y0 + R + 1; ++y)
                for (int x = static_cast<int>(x0 - R - 1); x <= x0 + R + 1; ++x) {
                    const double dx = (x + 0.5 - x0) / R, dy = (y + 0.5 - y0) / R, d2 = dx * dx + dy * dy;
                    if (d2 > 1 || !libero(x, y) || m.luna.z + (y0 - y) / o.f < std::sin(orlo_dei_monti(std::atan2(m.luna.y, m.luna.x)))) continue;
                    const double a = (dx * sx + dy * sy) / sl, q = (-dx * sy + dy * sx) / sl, su = (dx * nx + dy * ny) / nl, de = (-dx * ny + dy * nx) / nl;     // su: il nord della luna; de: la sua destra
                    if (a < -kf * std::sqrt(std::max(0.0, 1 - q * q))) { if (m.piena < 0.75) t.pixel(x, y, CIELO.in(m.piena < 0.4 ? 13 : 10)); continue; }      // la luce della Terra sulla parte buia
                    double mare = 0;
                    for (const auto& w : MARI) mare = std::max(mare, 1.45 - std::hypot(de - w.x, su - w.y) / w.r - 0.9 * (trama(de * 4 + 7, su * 4 + 7, 541, 3) - 0.3));
                    const double l = 3.4 - 1.9 * liscio(0.0, 0.5, mare) - 0.7 * liscio(0.16, 0.04, m.luna.z) + 0.6 * (retino(x, y) - 0.5);
                    t.pixel(x, y, l < 0.9 ? LUME.in(11) : l < 1.7 ? NUBE.in(11) : VAMPA.in(m.luna.z < 0.10 ? 1 : l > 2.6 ? 3 : 2));
                }
        }
    }
}

void illumina(Pittore& p, const std::vector<Lampada>& tutte) {
    if (!p.notte() || tutte.empty()) return;
    Tela& t = p.tela();
    const Occhio& o = p.occhio();
    const int W = t.larghezza(), H = t.altezza();
    constexpr double SOGLIA = 0.05;            // sotto non si distingue dal buio
    struct Viva { V3 c, v; double f2, fc, cc, ampia; int x0, x1, y0, y1; bool fascio, bianca; };
    std::vector<Viva> l;
    for (const auto& a : tutte) {
        const V3 b = o.q.inversa(a.p - o.pos);
        const double R = std::sqrt(a.forza / SOGLIA);
        if (b.x < -R) continue;
        Viva w{b, o.q.inversa(a.verso), a.forza, std::cos(a.cono), std::cos(a.cono * 0.6), R, 0, W - 1, 0, H - 1, a.cono > 0, a.bianca};
        if (b.x > R * 1.05) {
            const double k = o.f / (b.x - R), x = o.cx - o.f * b.y / b.x, y = o.cy - o.f * b.z / b.x, r = R * k * (1 + std::max(std::abs(b.y), std::abs(b.z)) / b.x);
            w.x0 = std::max(0, static_cast<int>(x - r)), w.x1 = std::min(W - 1, static_cast<int>(x + r)), w.y0 = std::max(0, static_cast<int>(y - r)), w.y1 = std::min(H - 1, static_cast<int>(y + r));
        }
        if (w.x0 <= w.x1 && w.y0 <= w.y1) l.push_back(w);
    }
    if (l.empty()) return;
    const V3 giu = o.q.inversa({0, 0, 1});
    const double inv = 1 / o.f, quota = std::max(0.25, o.pos.z);
    a_fette(H, 12, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            std::uint8_t* const r = t.riga(y);
            const float* const z = &p.prof(0, y);
            const double fy = (o.cy - y - 0.5) * inv;
            int da = W, a = -1;
            for (const auto& w : l) if (y >= w.y0 && y <= w.y1) da = std::min(da, w.x0), a = std::max(a, w.x1);
            for (int x = da; x <= a; ++x) {
                if (z[x] == Pittore::COPERTO || acceso(r[x])) continue;
                const double fx = (o.cx - x - 0.5) * inv;
                double lontano = static_cast<double>(z[x]);
                if (lontano > 1e8) {                   // il prato non scrive la profondità
                    const double s = giu.x + giu.y * fx + giu.z * fy;
                    if (s > -1e-4) continue;
                    lontano = quota / -s;
                }
                const V3 q{lontano, lontano * fx, lontano * fy};
                double I = 0, B = 0;
                V3 n{0, 0, 0};                         // com'è girata la superficie: lo dicono le profondità accanto
                bool voltata = false;
                auto normale = [&] {
                    voltata = true;
                    if (z[x] > 1e8f) { n = giu; return; }
                    auto presso = [&](int i, int j) {
                        const int X = x + i, Y = y + j;
                        if (X < 0 || X >= W || Y < 0 || Y >= H) return V3{1e9, 0, 0};
                        const double l2 = static_cast<double>(p.prof(X, Y));
                        return V3{l2, l2 * (fx - i * inv), l2 * (fy - j * inv)};
                    };
                    const V3 a1 = presso(1, 0), a0 = presso(-1, 0), b1 = presso(0, 1), b0 = presso(0, -1);
                    const V3 lungo_x = std::abs(a1.x - q.x) < std::abs(a0.x - q.x) ? a1 - q : q - a0, lungo_y = std::abs(b1.x - q.x) < std::abs(b0.x - q.x) ? b1 - q : q - b0;
                    const V3 m = vett(lungo_x, lungo_y);
                    if (norma(m) < 1e-12 || std::abs(lungo_x.x) > 0.5 * lontano || std::abs(lungo_y.x) > 0.5 * lontano) return;
                    n = unita(m);
                    if (punto(n, q) > 0) n = n * -1.0;
                };
                for (const auto& w : l) {
                    if (x < w.x0 || x > w.x1 || y < w.y0 || y > w.y1) continue;
                    const V3 d = q - w.c;
                    const double d2 = quadro(d);
                    if (d2 > w.ampia * w.ampia) continue;
                    double k = w.f2 / (d2 + 0.02 * w.f2 + 0.0025);
                    if (w.fascio) k *= liscio(w.fc, w.cc, punto(d, w.v) / std::sqrt(std::max(1e-9, d2)));
                    k *= 1 - d2 / (w.ampia * w.ampia);
                    if (k < 0.01) continue;
                    if (!voltata) normale();
                    if (norma(n) > 0.5) k *= 0.16 + 0.84 * std::max(0.0, -punto(n, d) / std::sqrt(std::max(1e-9, d2)));     // chi le volta le spalle resta in ombra
                    (w.bianca ? B : I) += k;
                }
                if (I + B < 0.02) continue;
                r[x] = B > I ? a_lume(r[x], B + 0.4 * I, x, y, true) : a_lume(r[x], I + 0.4 * B, x, y);
            }
        }
    });
}

namespace {
double guizza(V3 q, double t) { return 0.80 + 0.40 * trama(t * 5.5, q.x * 0.37 + q.y * 0.11, 561, 2); }
}  // namespace

void accese(Pittore& p, const Scena& z) { accese(p, Accesi{z.basi, z.lumi, z.fari, z.t}); }
void accese(Pittore& p, const Accesi& z) {
    const V3 o = p.occhio().pos;
    for (const auto& b : z.basi)
        if (b.accesi && std::hypot(b.campo->x - o.x, b.campo->y - o.y) < 14000)
            for (const V3 q : b.fuochi()) lucciola(p, q + V3{0, 0, 0.45}, 13 * guizza(q, z.t));
    for (const auto& q : z.lumi) if (q.acceso(z.t)) lucciola(p, q.p + V3{0, 0, 0.3}, q.forza * 6);
    for (const auto& q : z.fari)
        if (q.luce > 0) {
            const V3 d = o - q.pos;
            const double l = norma(d), dritto = liscio(std::cos(0.30), std::cos(0.03), punto(d, q.verso) / std::max(1.0, l));       // chi ci guarda dentro resta accecato
            lucciola(p, q.pos + V3{0, 0, 1.6}, q.luce * (60 + 9000 * dritto));
        }
}

void luci_del_fronte(std::vector<Lampada>& l, std::vector<Lampada>& punti, const Occhio& o, const Linea& dove, const Meteo& m, double t, double quanto) {
    static std::vector<V3> linea;
    static Linea era;
    if (linea.empty() || era.avanti != dove.avanti) {
        era = dove, linea.clear();
        const auto& n = Teatro::piave().fronte.n;
        for (double q = 400; q < n.back().s; q += 800) linea.push_back(dove.punto(q)), linea.push_back(dove.punto(q, 1));
    }
    const auto dado = [](int i, int j, std::uint32_t s) { return grana(i, j, 570u + s); };
    for (int i = 0; i + 1 < static_cast<int>(linea.size()); i += 2) {
        const V3 c = linea[S(i)], via = linea[S(i + 1)] - c, lungo_{-via.y, via.x, 0};
        const double d = std::hypot(c.x - o.pos.x, c.y - o.pos.y);
        if (d > 26000) continue;
        // un razzo: sale in due secondi, arde otto o dieci mentre scende col vento
        const double giro = 31 + 24 * dado(i, 0, 1), u = t / giro + dado(i, 0, 2), k = std::floor(u), da = (u - k) * giro;
        const int n = static_cast<int>(k);
        if (da < 12 && dado(i, n, 3) < 0.34 * quanto) {
            const double sx = dado(i, n, 4) < 0.5 ? -1 : 1, alto = 90 + 50 * dado(i, n, 5);
            const V3 piede = c + via * (sx * (90 + 160 * dado(i, n, 6))) + lungo_ * (780 * (dado(i, n, 7) - 0.5));
            const double su = std::min(1.0, da / 2.2), dopo = std::max(0.0, da - 2.2);
            const V3 q = piede + V3{0, 0, 2 + alto * su * (2 - su) - 5.5 * dopo} + m.vento * (0.6 * dopo) - via * (sx * 60 * su);
            const double f = (da < 2.2 ? 0.04 : liscio(0, 0.5, dopo) * liscio(9.8, 8.6, dopo)) * (0.88 + 0.24 * trama(t * 9, i * 1.3, 578, 2));
            if (f > 0.01 && q.z > 1) {
                if (d < 9000) l.push_back({q, 5200 * f, {}, 0, true});
                punti.push_back({q, 5200 * f});
            }
        }
        // un cannone lontano: un lampo basso, due o tre chilometri dietro
        const double passo = 5.0 + 6 * dado(i, 1, 9), w = t / passo + dado(i, 1, 10), kk = std::floor(w), eta = (w - kk) * passo;
        if (const int nn = static_cast<int>(kk); eta < 0.16 && dado(i, nn, 11) < 0.20 * quanto) {
            const double sx = dado(i, nn, 12) < 0.5 ? -1 : 1;
            const V3 q = c + via * (sx * (2200 + 2200 * dado(i, nn, 13))) + lungo_ * (700 * (dado(i, nn, 14) - 0.5)) + V3{0, 0, 3};
            punti.push_back({q, 3000 * (1 - eta / 0.16)});
            if (std::hypot(q.x - o.pos.x, q.y - o.pos.y) < 6000) l.push_back({q, 2600 * (1 - eta / 0.16)});
        }
    }
}

void luci_della_scena(std::vector<Lampada>& l, const Scena& z, const Fumi& f) { luci_della_scena(l, Accesi{z.basi, z.lumi, z.fari, z.t}, f); }
void luci_della_scena(std::vector<Lampada>& l, const Accesi& z, const Fumi& f) {
    // ogni fiamma che si vede è anche una luce; quelle vicine fra loro contano per una, e si tengono le più forti
    struct Mucchio { V3 p; double q = 0; };
    std::vector<Mucchio> m;
    auto metti = [&](V3 p, double forza, double presso) {
        for (auto& k : m) if (quadro(k.p - p) < presso * presso) { k.p = (k.p * k.q + p * forza) * (1 / (k.q + forza)), k.q += forza; return; }
        m.push_back({p, forza});
    };
    for (const auto& a : f.s) {
        if (a.eta < 0 || a.eta > a.vita) continue;
        const double k = a.eta / a.vita, r = a.r0 + (a.r1 - a.r0) * k;
        if (a.tipo == Fumo::fiamma) metti(a.p, 1.1 * r * r * a.denso * (1 - 0.7 * k) * (0.85 + 0.3 * grana(static_cast<int>(a.eta * 30), static_cast<int>(a.seme & 1023u), 531)), 1.5 + r);
        else if (a.tipo == Fumo::vampa || a.tipo == Fumo::lampo) metti(a.p, 26 * r * r * a.denso * (1 - k), 3 + r);
    }
    std::sort(m.begin(), m.end(), [](const Mucchio& a, const Mucchio& b) { return a.q > b.q; });
    if (m.size() > 24) m.resize(24);
    for (const auto& k : m) l.push_back({k.p + V3{0, 0, 0.3}, std::min(k.q, 4000.0)});
    for (const auto& b : z.basi)
        if (b.accesi) for (const V3 q : b.fuochi()) l.push_back({q + V3{0, 0, 0.7}, 13 * guizza(q, z.t)});
    for (const auto& q : z.lumi) if (q.acceso(z.t)) l.push_back({q.p + V3{0, 0, 0.35}, q.forza * (q.forza > 0.5 ? guizza(q.p, z.t) : 1.0)});
    for (const auto& q : z.fari) if (q.luce > 0) l.push_back({q.pos + V3{0, 0, 1.6}, 1.6e6 * q.luce, q.verso, q.cono * 1.25, true});
}

void lucciola(Pittore& p, V3 q, double forza) {
    double x, y, z;
    if (!p.occhio().proietta(q, x, y, z)) return;
    Tela& t = p.tela();
    const double I = forza / std::max(1.0, z * z), r = std::clamp(0.45 + 0.27 * std::log2(1 + I * 4e5), 0.0, 8.0);
    if (I < 2e-7) return;
    for (int j = static_cast<int>(-r - 1); j <= r + 1; ++j)
        for (int i = static_cast<int>(-r - 1); i <= r + 1; ++i) {
            const int X = static_cast<int>(x) + i, Y = static_cast<int>(y) + j;
            const double d = std::hypot(i, j);
            if (d > r || X < 0 || Y < 0 || X >= t.larghezza() || Y >= t.altezza() || z > static_cast<double>(p.prof(X, Y)) + 0.5) continue;
            const double u = d / std::max(0.5, r);
            if (u > 0.62 && retino(X, Y) < u) continue;
            t.pixel(X, Y, u < 0.34 ? VAMPA.in(I > 1e-4 ? 3 : I > 4e-6 ? 2 : 1) : u < 0.66 ? FUOCO.in(10) : FUOCO.in(6));
        }
}

void fascio(Pittore& p, V3 da, V3 verso, double lungo, double cono, const Meteo& m) {
    if (!p.notte()) return;
    // la luce si vede di lato perché l'aria non è pulita: più foschia, più colonna. Si integra lungo ogni raggio dentro il cono
    Tela& t = p.tela();
    const Occhio& o = p.occhio();
    const int W = t.larghezza(), H = t.altezza();
    const V3 a = o.q.inversa(da - o.pos), v = o.q.inversa(unita(verso));
    const double tg = std::tan(cono), torbida = std::clamp(9000 / std::max(2500.0, m.visibile), 0.5, 2.0), inv = 1 / o.f;
    double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
    bool tutto = false;
    for (int k = 0; k <= 12; ++k) {
        const double s = lungo * k / 12, r = 1 + s * tg;
        const V3 b = a + v * s;
        if (b.x < r + 1) { tutto |= b.x > -r; continue; }
        const double x = o.cx - o.f * b.y / b.x, y = o.cy - o.f * b.z / b.x, q = o.f * r / b.x + 2;
        x0 = std::min(x0, x - q), x1 = std::max(x1, x + q), y0 = std::min(y0, y - q), y1 = std::max(y1, y + q);
    }
    if (tutto) x0 = y0 = 0, x1 = W - 1, y1 = H - 1;
    if (x0 > x1) return;
    const int X0 = std::max(0, static_cast<int>(x0)), X1 = std::min(W - 1, static_cast<int>(x1)), Y0 = std::max(0, static_cast<int>(y0)), Y1 = std::min(H - 1, static_cast<int>(y1));
    if (X0 > X1 || Y0 > Y1) return;
    a_fette(Y1 - Y0 + 1, 10, [&](int f0, int f1) {
        for (int y = Y0 + f0; y < Y0 + f1; ++y) {
            std::uint8_t* const r = t.riga(y);
            for (int x = X0; x <= X1; ++x) {
                if (acceso(r[x])) continue;
                const V3 d = unita({1, (o.cx - x - 0.5) * inv, (o.cy - y - 0.5) * inv});
                // la distanza più corta fra il raggio dell'occhio e l'asse del fascio
                const double b = punto(d, v), den = 1 - b * b;
                if (den < 1e-7) continue;
                const double sa = std::clamp((b * punto(d, a) - punto(v, a)) / den, 0.0, lungo), so = punto(a + v * sa, d);
                if (so < 0.5 || so * d.x > static_cast<double>(p.prof(x, y))) continue;
                const double dist = norma(a + v * sa - d * so), largo = 0.8 + sa * tg, u = dist / largo;
                if (u > 1) continue;
                const double q = torbida * 11.0 * std::sqrt(1 - u * u) * std::pow(1 - sa / lungo, 0.8) * std::min(1.0, 260 / (largo * 14 + 60)) / std::max(0.30, std::sqrt(den)) + retino(x, y) - 0.5;
                if (q < 0.6) continue;
                const int c = r[x];
                if (c >= CIELO.base && c < CIELO.base + CIELO.gradini) { const int k = c - CIELO.base + static_cast<int>(3 * q); r[x] = k < CIELO.gradini ? CIELO.in(k) : NUBE.in(std::min(11, 5 + (k - CIELO.gradini) / 2)); }
                else r[x] = p.velato(r[x], std::min(12, static_cast<int>(2.4 * q)));
            }
        }
    });
}

}  // namespace kots
