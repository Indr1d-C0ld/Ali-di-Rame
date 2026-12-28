#include "nucleo/nube.hpp"

#include <thread>

#include "nucleo/rumore.hpp"

namespace kots {

Bozzi::Bozzi() : d_(static_cast<std::size_t>(L) * L * L) {
    std::vector<float> t(d_.size(), 0.0f);
    auto fetta = [&](int k0, int k1) {
        for (int k = k0; k < k1; ++k)
            for (int j = 0; j < L; ++j)
                for (int i = 0; i < L; ++i) {
                    float somma = 0, peso = 0.62f;
                    for (int per = 4; per <= 16; per *= 2, peso *= 0.42f) {
                        const float x = static_cast<float>(i * per) / L, y = static_cast<float>(j * per) / L, z = static_cast<float>(k * per) / L;
                        const int cx = static_cast<int>(x), cy = static_cast<int>(y), cz = static_cast<int>(z);
                        float m = 9;
                        for (int c = -1; c <= 1; ++c)
                            for (int b = -1; b <= 1; ++b)
                                for (int a = -1; a <= 1; ++a) {
                                    const int qx = (cx + a + per) % per, qy = (cy + b + per) % per, qz = (cz + c + per) % per;
                                    const auto g = [&](std::uint32_t n) { return static_cast<float>(grana(qx + qz * 37, qy + qz * 101, n + static_cast<std::uint32_t>(per))); };
                                    const float dx = static_cast<float>(cx + a) + g(7001) - x, dy = static_cast<float>(cy + b) + g(7101) - y, dz = static_cast<float>(cz + c) + g(7201) - z;
                                    m = std::min(m, dx * dx + dy * dy + dz * dz);
                                }
                        somma += peso * std::max(0.0f, 1 - m * 1.15f);              // il quadrato della distanza: cupole tonde, pieghe strette
                    }
                    t[in(i, j, k)] = std::min(1.0f, somma);
                }
    };
    {                              // una volta sola, all'avvio: una fetta per filo, e ognuna scrive solo il suo
        const int quanti = std::clamp(static_cast<int>(std::thread::hardware_concurrency()), 1, 8);
        std::vector<std::jthread> fili;
        for (int i = 0; i < quanti; ++i) fili.emplace_back(fetta, L * i / quanti, L * (i + 1) / quanti);
    }
    for (int k = 0; k < L; ++k)
        for (int j = 0; j < L; ++j)
            for (int i = 0; i < L; ++i) {
                auto b = [&](int a, int c) { return static_cast<std::uint8_t>(t[in(i + a, j + c, k)] * 255 + 0.5f); };
                d_[in(i, j, k)] = {b(0, 0), b(1, 0), b(0, 1), b(1, 1)};
            }
}

Nube_ Nube_::vista(const Cumulo& n, V3 da) {
    Nube_ k;
    k.cupa = n.specie == Cumulo::Specie::temporale, k.sfatta = static_cast<float>(n.sfatta), k.peso = static_cast<float>(std::clamp((n.h - 250) / 1700, 0.0, 1.0)), k.base = static_cast<float>(n.pos.z - da.z), k.alto = static_cast<float>(std::max(140.0, n.h));
    k.lega = static_cast<float>(std::max(1.0, n.lega)), k.gobbe = static_cast<float>(std::max(1.0, n.gobbe));
    k.s1 = 1 / (k.gobbe * 7.5f), k.s2 = 1 / 150.0f;
    // il disegno dei cavolfiori sta attaccato alla nube, e cammina con lei
    const auto se = [&](int giro) { return static_cast<float>(n.seme >> giro & 255u) / 256.0f; };
    const auto resto = [&](double x, float s) { return static_cast<float>(std::fmod(x * static_cast<double>(s), 1.0)); };
    k.sx = se(0) + resto(da.x - n.pos.x, k.s1), k.sy = se(8) + resto(da.y - n.pos.y, k.s1), k.sz = se(4) + resto((da.z - n.pos.z) * 1.1, k.s1);
    for (; k.n < std::min(n.quanti, MAX); ++k.n) {
        const auto& l = n.lobi[static_cast<std::size_t>(k.n)];
        k.x[k.n] = static_cast<float>(l.c.x - da.x), k.y[k.n] = static_cast<float>(l.c.y - da.y), k.z[k.n] = static_cast<float>(l.c.z - da.z);
        k.r[k.n] = static_cast<float>(l.r), k.piatto[k.n] = static_cast<float>(l.piatto);
    }
    return k;
}

Vicini attorno(const Nube_& k, V3 d, float largo) {
    Vicini q;
    const float dx = static_cast<float>(d.x), dy = static_cast<float>(d.y), dz = static_cast<float>(d.z), m = k.gobbe * 0.62f + k.lega * 0.30f;
    for (int i = 0; i < k.n; ++i) {                // un lobo schiacciato sta dentro la sua sfera: si prende quella
        const float t = std::max(0.0f, k.x[i] * dx + k.y[i] * dy + k.z[i] * dz), a = k.x[i] - dx * t, b = k.y[i] - dy * t, c = k.z[i] - dz * t;
        const float R = k.r[i] + m + 1 + largo * std::sqrt(k.x[i] * k.x[i] + k.y[i] * k.y[i] + k.z[i] * k.z[i]);
        if (a * a + b * b + c * c <= R * R) q.chi[q.n++] = i;
    }
    return q;
}
Raggio scegli(const Nube_& k, V3 d, const Vicini* solo) {          // d: un versore
    Raggio q;
    const float dx = static_cast<float>(d.x), dy = static_cast<float>(d.y), dz = static_cast<float>(d.z), m = k.gobbe * 0.62f + k.lega * 0.30f;
    for (int n = 0, quanti = solo ? solo->n : k.n; n < quanti; ++n) {
        const int i = solo ? solo->chi[n] : n;
        const float g = k.piatto[i], ez = dz * g, cz = k.z[i] * g, R = k.r[i] + m;                            // un lobo piatto è una sfera in un mondo più alto
        const float aa = dx * dx + dy * dy + ez * ez, b = k.x[i] * dx + k.y[i] * dy + cz * ez, c = k.x[i] * k.x[i] + k.y[i] * k.y[i] + cz * cz - R * R, disc = b * b - aa * c;
        if (disc <= 0) continue;
        const float s = std::sqrt(disc), t1 = (b + s) / aa;
        if (t1 <= 0) continue;
        q.chi[q.n++] = i, q.da = std::min(q.da, std::max(0.0f, (b - s) / aa)), q.a = std::max(q.a, t1);
    }
    return q;
}
float scorza(const Nube_& k, const Raggio& q, float x, float y, float z, bool fine, float* rilievo) {
    static const Bozzi& boz = Bozzi::comune();
    float d = 1e9f;
    for (int j = 0; j < q.n; ++j) {
        const int i = q.chi[j];
        const float g = k.piatto[i], a = x - k.x[i], b = y - k.y[i], c = (z - k.z[i]) * g, l = std::sqrt(a * a + b * b + c * c);
        float e = l - k.r[i];
        if (g > 1 && e > 0) e /= std::sqrt(1 + (g * g - 1) * c * c / (l * l));         // schiacciata: la distanza vera, non quella del mondo stirato
        const float h = std::max(0.0f, k.lega - std::abs(d - e)) / k.lega;
        d = std::min(d, e) - h * h * k.lega * 0.25f;
    }
    if (d > k.gobbe * 1.2f + 25) return d - k.gobbe * 0.62f;
    const float n1 = boz(x * k.s1 + k.sx, y * k.s1 + k.sy, z * k.s1 * 1.1f + k.sz) - Bozzi::MEDIO;
    float n2 = 0;
    if (fine) n2 = boz(x * k.s2 + k.sy, y * k.s2 + k.sz, z * k.s2 + k.sx) - Bozzi::MEDIO;
    d -= k.gobbe * (n1 * (1.5f + 1.1f * k.sfatta) + n2 * (0.34f + 0.5f * k.sfatta) - 0.62f * k.sfatta);        // chi si scioglie perde i bordi e si buca
    if (rilievo) *rilievo = n1 + 0.45f * n2;
    const float sotto = k.base + k.gobbe * (0.5f + 1.3f * k.sfatta) * n1 - z, o = 0.35f * k.lega, h = std::max(0.0f, o - std::abs(d - sotto)) / o;    // la base: quasi piana, lo spigolo tondo
    return std::max(d, sotto) + h * h * o * 0.25f;
}

bool Cumulo::dentro(V3 p, double m) const {
    const double gonfia = 0.30 * r + m;            // più in là di così i cavolfiori non arrivano
    if (p.z < pos.z - m - 0.10 * r || p.z > pos.z + h + gonfia) return false;
    const Nube_ k = Nube_::vista(*this, p);
    Raggio q;
    for (int i = 0; i < k.n; ++i) {
        const float c = k.z[i] * k.piatto[i], R = k.r[i] + static_cast<float>(gonfia);
        if (k.x[i] * k.x[i] + k.y[i] * k.y[i] + c * c < R * R) q.chi[q.n++] = i;
    }
    return q.n && static_cast<double>(scorza(k, q, 0, 0, 0, true)) < m;
}

double Cumulo::corda(V3 a, V3 u, double l) const {       // si cammina lungo il raggio, come fa chi dipinge
    const Nube_ k = Nube_::vista(*this, a);
    const Raggio q = scegli(k, u);
    if (!q.n) return 0;
    const auto ux = static_cast<float>(u.x), uy = static_cast<float>(u.y), uz = static_cast<float>(u.z), fino = std::min(q.a, static_cast<float>(l));
    float s = q.da, somma = 0;
    for (int passo = 0; passo < 160 && s < fino && somma < 600; ++passo) {
        const float e = scorza(k, q, ux * s, uy * s, uz * s, false), va = std::min(e < 0 ? std::max(5.0f, -0.7f * e) : std::max(4.0f, 0.72f * e), fino - s);
        if (e < 0) somma += va;
        s += va + 1e-3f;
    }
    return static_cast<double>(somma);
}

}  // namespace kots
