#include "monti.hpp"

#include <algorithm>
#include <cmath>

#include "fili.hpp"
#include "nucleo/rilievo.hpp"

namespace kots {

void Monti::stendi(const Occhio& o, int larghezza, int altezza, double lontano) {
    const Rilievo& ri = Rilievo::piave();
    constexpr int Q = Rilievo::QUADRO;
    constexpr double VICINO = 0.3;
    W = larghezza, H = altezza, niente = true, quanti_ = 0;
    inv.assign(static_cast<std::size_t>(W) * static_cast<std::size_t>(H), 0.0f);
    const V3 A = o.q.ruota({1, 0, 0}), B = o.q.ruota({0, 1, 0}), C = o.q.ruota({0, 0, 1});
    const double lato = ri.passo() * Q, destra = (W - o.cx) / o.f, sinistra = o.cx / o.f, su = o.cy / o.f, giu = (H - o.cy) / o.f;
    // --- quali riquadri: quelli con dentro un colle, davanti all'occhio, a distanza utile
    for (int j = 0; j < ri.quadri_y(); ++j)
        for (int i = 0; i < ri.quadri_x(); ++i) {
            const double cima = ri.cima(i, j);
            if (cima <= 0) continue;
            const double x0 = ri.x0() + i * lato, y0 = ri.y0() + j * lato, dx = std::max({x0 - o.pos.x, o.pos.x - x0 - lato, 0.0}), dy = std::max({y0 - o.pos.y, o.pos.y - y0 - lato, 0.0}), d = std::sqrt(dx * dx + dy * dy);
            if (d > lontano) continue;
            const V3 c = V3{x0 + lato / 2, y0 + lato / 2, cima / 2} - o.pos;
            const double R = std::sqrt(lato * lato / 2 + cima * cima / 4) + 60, a = punto(c, A), b = punto(c, B), e = punto(c, C);
            if (a < -R || b - a * sinistra > R * std::sqrt(1 + sinistra * sinistra) || -b - a * destra > R * std::sqrt(1 + destra * destra) || e - a * su > R * std::sqrt(1 + su * su) || -e - a * giu > R * std::sqrt(1 + giu * giu)) continue;
            const double q = d * 614.4 / o.f;
            if (quanti_ == q_.size()) q_.emplace_back();
            Riquadro& r = q_[quanti_++];
            r.i = i, r.j = j, r.passo = q < 9000 ? 1 : q < 20000 ? 2 : q < 45000 ? 4 : 8;
        }
    if (!quanti_) return;
    // --- i triangoli
    a_fette(static_cast<int>(quanti_), 2, [&](int da, int a_) {
        for (int k = da; k < a_; ++k) {
            Riquadro& r = q_[static_cast<std::size_t>(k)];
            const int s = r.passo, n = Q / s, m = n + 1;
            r.f.clear(), r.v.resize(static_cast<std::size_t>(m * m)), r.y0 = 32000, r.y1 = -1;
            auto quota = [&](int a, int b) { return ri.nodo(std::min(r.i * Q + a * s, ri.nx() - 1), std::min(r.j * Q + b * s, ri.ny() - 1)); };
            auto occhio = [&](V3 p) { const V3 d = p - o.pos; return V3{punto(d, A), punto(d, B), punto(d, C)}; };
            auto dove = [&](int a, int b) { return V3{ri.x0() + std::min(r.i * Q + a * s, ri.nx() - 1) * ri.passo(), ri.y0() + std::min(r.j * Q + b * s, ri.ny() - 1) * ri.passo(), quota(a, b)}; };
            for (int b = 0; b < m; ++b) for (int a = 0; a < m; ++a) r.v[static_cast<std::size_t>(b * m + a)] = occhio(dove(a, b));
            auto faccia = [&](V3 p0, V3 p1, V3 p2, bool due_lati) {
                if (p0.x < VICINO && p1.x < VICINO && p2.x < VICINO) return;
                const V3 N = vett(p1 - p0, p2 - p0);
                const double c = punto(N, p0);          // negativo: l'occhio sta dalla parte del cielo
                if (std::abs(c) < 1e-9 || (c > 0 && !due_lati)) return;
                V3 t[4];
                int q = 0;
                const V3 g[3]{p0, p1, p2};
                for (int e = 0; e < 3; ++e) {           // si taglia sul piano vicino
                    const V3 &u = g[e], &w = g[(e + 1) % 3];
                    if (u.x >= VICINO) t[q++] = u;
                    if ((u.x >= VICINO) != (w.x >= VICINO)) t[q++] = u + (w - u) * ((VICINO - u.x) / (w.x - u.x));
                }
                Faccia f;
                const double ic = 1 / c, kf = ic / o.f;
                f.gx = -N.y * kf, f.gy = -N.z * kf, f.g0 = N.x * ic + (N.y * o.cx + N.z * o.cy) * kf;
                for (int e = 2; e < q; ++e) {
                    const V3 h[3]{t[0], t[e - 1], t[e]};
                    double alto = 1e9, basso = -1e9, sin = 1e9, des = -1e9, cima = 0;
                    for (int w = 0; w < 3; ++w) {
                        const double iz = 1 / h[w].x, x = o.cx - o.f * h[w].y * iz, y = o.cy - o.f * h[w].z * iz;
                        f.x[w] = static_cast<float>(x), f.y[w] = static_cast<float>(y), cima = std::max(cima, iz);
                        alto = std::min(alto, y), basso = std::max(basso, y), sin = std::min(sin, x), des = std::max(des, x);
                    }
                    if (basso < 0 || alto > H || des < 0 || sin > W) continue;
                    f.y0 = static_cast<short>(std::clamp(static_cast<int>(std::ceil(alto - 0.5)), 0, H)), f.y1 = static_cast<short>(std::clamp(static_cast<int>(std::ceil(basso - 0.5)), 0, H));
                    if (f.y0 >= f.y1) continue;
                    f.cima = static_cast<float>(cima);
                    r.y0 = std::min(r.y0, f.y0), r.y1 = std::max(r.y1, f.y1), r.f.push_back(f);
                }
            };
            for (int b = 0; b < n; ++b)
                for (int a = 0; a < n; ++a) {
                    if (quota(a, b) + quota(a + 1, b) + quota(a, b + 1) + quota(a + 1, b + 1) <= 0) continue;
                    const V3 &p = r.v[static_cast<std::size_t>(b * m + a)], &q = r.v[static_cast<std::size_t>(b * m + a + 1)], &u = r.v[static_cast<std::size_t>((b + 1) * m + a)], &w = r.v[static_cast<std::size_t>((b + 1) * m + a + 1)];
                    faccia(p, q, w, false), faccia(p, w, u, false);
                }
            // un orlo che scende attorno al riquadro: dove il vicino è più grossolano, non si vede fra l'uno e l'altro
            const V3 fondo = V3{A.z, B.z, C.z} * (-14.0 * s);
            auto orlo = [&](int a, int b, int c, int d) {
                if (quota(a, b) + quota(c, d) <= 0) return;
                const V3 p = r.v[static_cast<std::size_t>(b * m + a)], q = r.v[static_cast<std::size_t>(d * m + c)];
                faccia(p, q, q + fondo, true), faccia(p, q + fondo, p + fondo, true);
            };
            for (int a = 0; a < n; ++a) orlo(a, 0, a + 1, 0), orlo(a, n, a + 1, n), orlo(0, a, 0, a + 1), orlo(n, a, n, a + 1);
        }
    });
    // --- la carta di profondità, a strisce di righe
    a_fette(H, 12, [&](int y0, int y1) {
        for (std::size_t k = 0; k < quanti_; ++k) {
            const Riquadro& r = q_[k];
            if (r.y0 >= y1 || r.y1 <= y0) continue;
            for (const Faccia& f : r.f) {
                const int a = std::max<int>(y0, f.y0), b = std::min<int>(y1, f.y1);
                for (int y = a; y < b; ++y) {
                    const double yc = y + 0.5;
                    double sin = 1e9, des = -1e9;
                    for (int e = 0; e < 3; ++e) {
                        int p = e, q = (e + 1) % 3;
                        if (f.y[p] > f.y[q] || (f.y[p] == f.y[q] && f.x[p] > f.x[q])) std::swap(p, q);        // sempre dallo stesso capo: due triangoli vicini fanno lo stesso conto
                        const double ya = static_cast<double>(f.y[p]), yb = static_cast<double>(f.y[q]);
                        if (!(yc >= ya && yc < yb)) continue;
                        const double x = static_cast<double>(f.x[p]) + (yc - ya) * (static_cast<double>(f.x[q]) - static_cast<double>(f.x[p])) / (yb - ya);
                        sin = std::min(sin, x), des = std::max(des, x);
                    }
                    if (des <= sin) continue;
                    const int x0 = std::max(0, static_cast<int>(std::ceil(std::max(sin, -1.0) - 0.5))), x1 = std::min(W, static_cast<int>(std::ceil(std::min(des, W + 1.0) - 0.5)));
                    float* const d = &in(0, y);
                    const double g = f.g0 + f.gy * yc;
                    for (int x = x0; x < x1; ++x) {
                        const float z = std::min(static_cast<float>(g + f.gx * (x + 0.5)), f.cima);
                        if (z > d[x]) d[x] = z;
                    }
                }
            }
        }
    });
    niente = false;
}

}  // namespace kots
