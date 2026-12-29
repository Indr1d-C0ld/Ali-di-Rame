#pragma once
// Il cuore del pittore: carta delle ombre, triangoli con profondità, luce, retino. Il materiale lo decide chi chiama, punto per punto.
// Due giri: il primo trova per ogni pixel il triangolo più vicino, il secondo colora ogni pixel una volta sola.
// Solo i triangoli che possono avere buchi (`forato`) chiedono il materiale già al primo giro.

#include <algorithm>

#include "fili.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"

namespace kots {

inline double alla(double x, double p) {   // pow(x, p) per il riflesso: x fra 0 e 1, da una tabella
    struct Tavola {
        float d[41][258];
        Tavola() {
            for (int p_ = 0; p_ <= 40; ++p_)
                for (int i = 0; i < 258; ++i) d[p_][i] = static_cast<float>(std::pow(std::min(1.0, i / 256.0), p_));
        }
    };
    static const Tavola t;
    const float f = static_cast<float>(x) * 256;
    const int i = static_cast<int>(f);
    const float* r = t.d[static_cast<int>(p)];
    return static_cast<double>(r[i] + (r[i + 1] - r[i]) * (f - static_cast<float>(i)));
}

namespace raster {
// Un peso varia in linea retta lungo la riga: r + g·x. Dal suo passaggio per lo zero si sa da dove a dove è positivo, senza provare ogni pixel.
// `inv` è −1/g già pronto; 0 se il peso non cambia. Resta un pixel di margine: la prova vera la fa chi li percorre
inline float inverso(double g) { return std::abs(g) < 1e-7 ? 0.0f : static_cast<float>(-1 / g); }
inline void stringi(float r, float inv, int& x0, int& x1) {
    if (inv == 0) return;
    const int x = static_cast<int>(std::clamp(r * inv, -30000.0f, 30000.0f));
    if (inv < 0) x0 = std::max(x0, x - 1);
    else x1 = std::min(x1, x + 1);
}
}  // namespace raster

template <class Vede, class Ombra, class Colora, class Forato>
void Pittore::stendi(const Lavoro& l, const Vede& vede, const Ombra& fa_ombra, const Colora& colora, const Forato& forato) {
    auto S = [](auto i) { return static_cast<std::size_t>(i); };
    const std::vector<Vertice>& w = *l.pos;
    const std::vector<Triangolo>& tr = *l.t;
    const std::vector<bool>& usati = *l.usati;
    const V3 Ls = l.k.q.inversa(sole_), su = l.k.q.inversa({0, 0, 1}), occ = l.k.dentro(o_.pos), cg = l.k.cg;
    const double rg = l.raggio * 1.02;
    const int OMBRA = l.lato, nt = static_cast<int>(tr.size()), nv = static_cast<int>(w.size());
    const V3 sx = unita(vett(Ls, std::abs(Ls.z) > 0.9 ? V3{1, 0, 0} : V3{0, 0, 1})), sy = vett(Ls, sx);
    auto in_ombra = [&](V3 p, double& x, double& y, double& z) {
        const V3 r = p - cg;
        x = (punto(r, sx) / rg + 1) * 0.5 * OMBRA, y = (punto(r, sy) / rg + 1) * 0.5 * OMBRA, z = punto(r, Ls);
    };
    Squadra& squadra = Squadra::comune();
    constexpr int LOTTO = 3000;                       // triangoli preparati per volta
    const int nl = (nt + LOTTO - 1) / LOTTO;
    if (static_cast<int>(lotti_.size()) < nl) lotti_.resize(S(nl));
    auto& lotti = lotti_;
    if (l.ombre && l.rifai) {
        luce_.resize(S(nv));
        auto& luce = luce_;
        a_fette(nv, 4000, [&](int da, int a) {
            for (int i = da; i < a; ++i)
                if (usati[S(i)]) in_ombra(w[S(i)].p, luce[S(i)].x, luce[S(i)].y, luce[S(i)].z);
        });
        squadra.fai(nl, [&](int k) {
            auto& q = lotti[S(k)];
            q.ombre.clear(), q.lx0 = q.ly0 = 32000, q.lx1 = q.ly1 = -1;
            for (int i = k * LOTTO; i < std::min(nt, (k + 1) * LOTTO); ++i) {
                const auto& t = tr[S(i)];
                if (!fa_ombra(t)) continue;
                const V3 &a = luce[S(t.v[0])], &b = luce[S(t.v[1])], &c = luce[S(t.v[2])];
                const double ar = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
                if (std::abs(ar) < 1e-9) continue;
                Ombrato o;
                o.x0 = static_cast<short>(std::max(0.0, std::floor(std::min({a.x, b.x, c.x})))), o.x1 = static_cast<short>(std::min(OMBRA - 1.0, std::ceil(std::max({a.x, b.x, c.x}))));
                o.y0 = static_cast<short>(std::max(0.0, std::floor(std::min({a.y, b.y, c.y})))), o.y1 = static_cast<short>(std::min(OMBRA - 1.0, std::ceil(std::max({a.y, b.y, c.y}))));
                if (o.x0 > o.x1 || o.y0 > o.y1) continue;
                const double bx = (c.y - a.y) / ar, by = -(c.x - a.x) / ar, cx = -(b.y - a.y) / ar, cy = (b.x - a.x) / ar, ox = 0.5 - a.x, oy = 0.5 - a.y;
                o.b = {static_cast<float>(bx), static_cast<float>(by), static_cast<float>(bx * ox + by * oy)}, o.c = {static_cast<float>(cx), static_cast<float>(cy), static_cast<float>(cx * ox + cy * oy)};
                const double zb = b.z - a.z, zc = c.z - a.z;
                o.z = {static_cast<float>(bx * zb + cx * zc), static_cast<float>(by * zb + cy * zc), static_cast<float>(a.z + (bx * ox + by * oy) * zb + (cx * ox + cy * oy) * zc)};
                o.inv = {raster::inverso(bx), raster::inverso(cx), raster::inverso(-bx - cx)};
                q.lx0 = std::min(q.lx0, o.x0), q.lx1 = std::max(q.lx1, o.x1), q.ly0 = std::min(q.ly0, o.y0), q.ly1 = std::max(q.ly1, o.y1);
                q.ombre.push_back(o);
            }
        });
        a_fette(OMBRA, 32, [&](int da, int a) {
            std::fill(ombra_.begin() + da * OMBRA, ombra_.begin() + a * OMBRA, -1e9f);
            for (int k = 0; k < nl; ++k)
                for (const Ombrato& o : lotti[S(k)].ombre) {
                    for (int j = std::max<int>(da, o.y0); j <= std::min<int>(a - 1, o.y1); ++j) {
                        const float y = static_cast<float>(j), rb = o.b[1] * y + o.b[2], rc = o.c[1] * y + o.c[2], rz = o.z[1] * y + o.z[2];
                        int x0 = o.x0, x1 = o.x1;
                        if (x1 - x0 > 3) raster::stringi(rb + 0.02f, o.inv[0], x0, x1), raster::stringi(rc + 0.02f, o.inv[1], x0, x1), raster::stringi(1.02f - rb - rc, o.inv[2], x0, x1);
                        float* r = ombra_.data() + j * OMBRA;
                        for (int i = x0; i <= x1; ++i) {
                            const float x = static_cast<float>(i), b = rb + o.b[0] * x, c = rc + o.c[0] * x, z = rz + o.z[0] * x;
                            r[i] = ((b >= -0.02f) & (c >= -0.02f) & (b + c <= 1.02f) & (z > r[i])) ? z : r[i];
                        }
                    }
                }
        });
    }
    if (l.terra) {   // l'ombra sul terreno si legge dalla stessa carta: si oscurano i pixel che nessuna figura ha ancora preso
        int x0 = t_.larghezza(), x1 = -1, y0 = t_.altezza(), y1 = -1;
        int lx0 = OMBRA, lx1 = 0, ly0 = OMBRA, ly1 = 0;   // la parte di carta davvero usata
        for (int k = 0; k < nl; ++k) lx0 = std::min<int>(lx0, lotti[S(k)].lx0), lx1 = std::max<int>(lx1, lotti[S(k)].lx1), ly0 = std::min<int>(ly0, lotti[S(k)].ly0), ly1 = std::max<int>(ly1, lotti[S(k)].ly1);
        for (int k = 0; k < 4; ++k) {
            V3 a = l.k.mondo(cg + sx * (((k & 1 ? lx1 + 1 : lx0) * 2.0 / OMBRA - 1) * rg) + sy * (((k & 2 ? ly1 + 1 : ly0) * 2.0 / OMBRA - 1) * rg));
            a -= sole_ * ((a.z - l.quota) / sole_.z);
            double x, y, z;
            if (!o_.proietta(a, x, y, z)) {
                x0 = y0 = 0, x1 = t_.larghezza() - 1, y1 = t_.altezza() - 1;
                break;
            }
            x0 = std::min(x0, static_cast<int>(std::clamp(x, 0.0, 1e4))), x1 = std::max(x1, static_cast<int>(std::clamp(x, -1.0, t_.larghezza() - 1.0)));
            y0 = std::min(y0, static_cast<int>(std::clamp(y, 0.0, 1e4))), y1 = std::max(y1, static_cast<int>(std::clamp(y, -1.0, t_.altezza() - 1.0)));
        }
        // un punto del terreno, nella carta, è una funzione lineare di x e y del mondo
        const V3 ix = l.k.q.ruota(sx), iy = l.k.q.ruota(sy), iz = l.k.q.ruota(Ls), centro = l.k.mondo(cg);
        const V3 A = o_.q.ruota({1, 0, 0}), B = o_.q.ruota({0, 1, 0}), C = o_.q.ruota({0, 0, 1});
        const double alto = o_.pos.z - l.quota, m = 0.5 * OMBRA / rg;
        if (alto > 0 && y1 >= y0)
            a_fette(y1 - y0 + 1, 24, [&](int da, int a) {
                for (int y = y0 + da; y < y0 + a; ++y) {
                    std::uint8_t *gia = scurito_.data() + y * t_.larghezza(), *riga = t_.riga(y);
                    const std::uint16_t* chi = chi_.data() + y * t_.larghezza();
                    const float* const prof_ = z_.data() + y * t_.larghezza();
                    const V3 r0 = A + B * ((o_.cx - 0.5) / o_.f) + C * ((o_.cy - y - 0.5) / o_.f);
                    const V3 p0 = o_.pos - centro, b = B * (-1 / o_.f);
                    const double i0 = (punto(p0, ix) + rg) * m, id0 = punto(r0, ix) * m * alto, id1 = punto(b, ix) * m * alto, j0 = (punto(p0, iy) + rg) * m, jd0 = punto(r0, iy) * m * alto, jd1 = punto(b, iy) * m * alto;
                    const double z0 = punto(p0, iz) + 0.01, zd0 = punto(r0, iz) * alto, zd1 = punto(b, iz) * alto;
                    for (int x = x0; x <= x1; ++x) {
                        if (gia[x] || chi[x]) continue;
                        const double giu = -(r0.z + b.z * x);
                        if (giu < 1e-3) continue;
                        const double k = prof_[x] < 9000.f ? static_cast<double>(prof_[x]) / alto : 1 / giu, fi = i0 + (id0 + id1 * x) * k, fj = j0 + (jd0 + jd1 * x) * k;
                        if (!(fi >= 0 && fj >= 0 && fi < OMBRA && fj < OMBRA)) continue;
                        if (static_cast<double>(ombra_[S(static_cast<int>(fj) * OMBRA + static_cast<int>(fi))]) < z0 + (zd0 + zd1 * x) * k) continue;
                        gia[x] = 1, riga[x] = scuro(riga[x], 2);
                    }
                }
            });
    }
    occhi_.resize(S(nv));
    auto& cc = occhi_;
    // dal progetto all'occhio in un colpo solo: tre assi e un punto, senza ruotare due volte ogni vertice
    const V3 e0 = o_.q.inversa(l.k.mondo({0, 0, 0}) - o_.pos), ex = o_.q.inversa(l.k.q.ruota({1, 0, 0})), ey = o_.q.inversa(l.k.q.ruota({0, 1, 0})), ez = o_.q.inversa(l.k.q.ruota({0, 0, 1}));
    a_fette(nv, 4000, [&](int da, int a) {
        for (int i = da; i < a; ++i)
            if (usati[S(i)]) {
                const V3& p = w[S(i)].p;
                cc[S(i)] = {e0.x + ex.x * p.x + ey.x * p.y + ez.x * p.z, e0.y + ex.y * p.x + ey.y * p.y + ez.y * p.z, e0.z + ex.z * p.x + ey.z * p.y + ez.z * p.z};
            }
    });
    const auto corpo = static_cast<std::uint16_t>((prossimo_ & 0x7fffu) | (l.fine ? 0x8000u : 0u));   // il bit alto: figure da contornare fine
    prossimo_ = static_cast<std::uint16_t>((prossimo_ + 256) & 0x7fff);
    const int W = t_.larghezza(), H = t_.altezza();
    if (segno_ > 0xffffffffu - static_cast<std::uint32_t>(nt) - 2) std::fill(chi_t_.begin(), chi_t_.end(), 0u), segno_ = 0;
    const std::uint32_t segno = segno_ + 1;           // il triangolo i lascia segno + i: i segni vecchi non si confondono
    segno_ += static_cast<std::uint32_t>(nt) + 1;
    squadra.fai(nl, [&](int k) {
        auto& q = lotti[S(k)];
        q.pronti.clear(), q.tagli.clear(), q.alto = H, q.basso = -1;
        auto metti = [&](int i, const V3& a, const V3& b, const V3& c, int taglio) {
            const double ia = 1 / a.x, ib = 1 / b.x, ic = 1 / c.x;
            const double X[3]{o_.cx - o_.f * a.y * ia, o_.cx - o_.f * b.y * ib, o_.cx - o_.f * c.y * ic}, Y[3]{o_.cy - o_.f * a.z * ia, o_.cy - o_.f * b.z * ib, o_.cy - o_.f * c.z * ic};
            const double ar = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
            if (std::abs(ar) < 1e-6) return;
            const double x0 = std::max(0.0, std::ceil(std::min({X[0], X[1], X[2]}) - 0.5)), x1 = std::min(W - 1.0, std::floor(std::max({X[0], X[1], X[2]}) - 0.5));
            const double y0 = std::max(0.0, std::ceil(std::min({Y[0], Y[1], Y[2]}) - 0.5)), y1 = std::min(H - 1.0, std::floor(std::max({Y[0], Y[1], Y[2]}) - 0.5));
            if (x0 > x1 || y0 > y1) return;
            Pronto p;
            p.t = i, p.taglio = taglio, p.x0 = static_cast<short>(x0), p.x1 = static_cast<short>(x1), p.y0 = static_cast<short>(y0), p.y1 = static_cast<short>(y1), p.forato = forato(tr[S(i)]);
            const double ox = 0.5 - X[0], oy = 0.5 - Y[0], bx = (Y[2] - Y[0]) / ar, by = -(X[2] - X[0]) / ar, cx = -(Y[1] - Y[0]) / ar, cy = (X[1] - X[0]) / ar;
            p.b = {bx, by, bx * ox + by * oy}, p.c = {cx, cy, cx * ox + cy * oy}, p.ia = ia, p.ib = ib, p.ic = ic;
            p.q = {bx * (ib - ia) + cx * (ic - ia), by * (ib - ia) + cy * (ic - ia), ia + p.b[2] * (ib - ia) + p.c[2] * (ic - ia)}, p.inv = {raster::inverso(bx), raster::inverso(cx), raster::inverso(-bx - cx)};
            q.alto = std::min<int>(q.alto, p.y0), q.basso = std::max<int>(q.basso, p.y1);
            q.pronti.push_back(p);
        };
        for (int i = k * LOTTO; i < std::min(nt, (k + 1) * LOTTO); ++i) {
            const auto& t = tr[S(i)];
            if (!vede(t)) continue;
            const V3 &a = cc[S(t.v[0])], &b = cc[S(t.v[1])], &c = cc[S(t.v[2])];
            constexpr double QUI = 0.06;   // m: più vicino di così all'occhio non si dipinge
            if (a.x >= QUI && b.x >= QUI && c.x >= QUI) { metti(i, a, b, c, -1); continue; }
            if (a.x < QUI && b.x < QUI && c.x < QUI) continue;
            // il triangolo passa accanto all'occhio: se ne tiene la parte davanti, tre o quattro vertici
            const V3 v[3]{a, b, c};
            V3 g[4];
            double k_[4][3]{};
            int n = 0;
            for (int e = 0; e < 3; ++e) {
                const int f = (e + 1) % 3;
                if (v[e].x >= QUI) g[n] = v[e], k_[n][e] = 1, ++n;
                if ((v[e].x >= QUI) != (v[f].x >= QUI)) {
                    const double u = (QUI - v[e].x) / (v[f].x - v[e].x);
                    g[n] = v[e] + (v[f] - v[e]) * u, g[n].x = QUI, k_[n][e] = 1 - u, k_[n][f] = u, ++n;
                }
            }
            for (int e = 1; e + 1 < n; ++e) {
                Taglio m;
                const int chi[3]{0, e, e + 1};
                for (int r = 0; r < 3; ++r) for (int o = 0; o < 3; ++o) m.m[r][o] = k_[chi[r]][o];
                q.tagli.push_back(m), metti(i, g[0], g[e], g[e + 1], static_cast<int>(q.tagli.size()) - 1);
            }
        }
    });
    int alto = H, basso = -1;
    for (int k = 0; k < nl; ++k) alto = std::min(alto, lotti[S(k)].alto), basso = std::max(basso, lotti[S(k)].basso);
    if (basso < alto) return;
    // tutto ciò che serve a colorare un punto del triangolo
    struct Dove { V3 P, pos, vista, N; double z; };
    auto trova = [&](const Pronto& p, double k1, double k2) {
        const auto& t = tr[S(p.t)];
        const Vertice &A = w[S(t.v[0])], &B = w[S(t.v[1])], &C = w[S(t.v[2])];
        const Vertice &oA = (*l.can)[S(t.v[0])], &oB = (*l.can)[S(t.v[1])], &oC = (*l.can)[S(t.v[2])];
        const double k0 = 1 - k1 - k2, z = 1 / (k0 * p.ia + k1 * p.ib + k2 * p.ic);
        double f0 = k0 * p.ia * z, f1 = k1 * p.ib * z, f2 = k2 * p.ic * z;
        if (p.taglio >= 0) {
            const auto& m = lotti[S(p.t / LOTTO)].tagli[S(p.taglio)].m;
            const double g0 = f0 * m[0][0] + f1 * m[1][0] + f2 * m[2][0], g1 = f0 * m[0][1] + f1 * m[1][1] + f2 * m[2][1], g2 = f0 * m[0][2] + f1 * m[1][2] + f2 * m[2][2];
            f0 = g0, f1 = g1, f2 = g2;
        }
        Dove d;
        d.z = z, d.P = oA.p * f0 + oB.p * f1 + oC.p * f2, d.pos = A.p * f0 + B.p * f1 + C.p * f2, d.vista = unita(occ - d.pos), d.N = unita(A.n * f0 + B.n * f1 + C.n * f2);
        return d;
    };
    auto percorri = [&](const Pronto& p, int riga0, int riga1, const auto& f) {
        for (int y = std::max<int>(riga0, p.y0); y <= std::min<int>(riga1 - 1, p.y1); ++y) {
            const double r1 = p.b[1] * y + p.b[2], r2 = p.c[1] * y + p.c[2];
            int x0 = p.x0, x1 = p.x1;
            if (x1 - x0 > 3) raster::stringi(static_cast<float>(r1), p.inv[0], x0, x1), raster::stringi(static_cast<float>(r2), p.inv[1], x0, x1), raster::stringi(static_cast<float>(1 - r1 - r2), p.inv[2], x0, x1);
            const std::size_t riga = S(y) * S(W);
            for (int x = x0; x <= x1; ++x) f(x, y, riga + S(x), r1 + p.b[0] * x, r2 + p.c[0] * x);
        }
    };
    a_fette(basso - alto + 1, 24, [&](int da, int a) {
        const int riga0 = alto + da, riga1 = alto + a;
        for (int k = 0; k < nl; ++k) {
            if (lotti[S(k)].alto >= riga1 || lotti[S(k)].basso < riga0) continue;
            for (const Pronto& p : lotti[S(k)].pronti) {
                if (p.y0 >= riga1 || p.y1 < riga0) continue;
                percorri(p, riga0, riga1, [&](int x, int y, std::size_t id, double k1, double k2) {
                    if (k1 < 0 || k2 < 0 || k1 + k2 > 1) return;
                    const double q = p.q[0] * x + p.q[1] * y + p.q[2];
                    if (q * static_cast<double>(z_[id]) <= 1) return;   // più lontano di chi c'è già
                    const double z = 1 / q;
                    if (p.forato) {
                        Dove d = trova(p, k1, k2);
                        Tinta c_;
                        c_.chiede = true;
                        if (!colora(tr[S(p.t)], d.P, d.N, d.pos, d.vista, z / o_.f, x, y, c_) || c_.buco) return;
                    }
                    z_[id] = static_cast<float>(z), chi_t_[id] = segno + static_cast<std::uint32_t>(p.t);
                });
            }
        }
        for (int k = 0; k < nl; ++k) {
            if (lotti[S(k)].alto >= riga1 || lotti[S(k)].basso < riga0) continue;
            for (const Pronto& p : lotti[S(k)].pronti) {
                if (p.y0 >= riga1 || p.y1 < riga0) continue;
                const auto& t = tr[S(p.t)];
                const std::uint32_t mio = segno + static_cast<std::uint32_t>(p.t);
                percorri(p, riga0, riga1, [&](int x, int y, std::size_t id, double k1, double k2) {
                    if (chi_t_[id] != mio) return;
                    Dove d = trova(p, k1, k2);
                    Tinta c_;
                    colora(t, d.P, d.N, d.pos, d.vista, d.z / o_.f, x, y, c_);
                    // luce
                    const V3 N = punto(d.N, d.vista) < 0 ? -d.N : d.N;
                    double sole = std::max(0.0, punto(N, Ls)), contro = std::max(0.0, -punto(N, Ls));
                    if (l.ombre && (sole > 0 || contro > 0)) {
                        double ox, oy, oz;
                        in_ombra(d.pos + N * (l.sbieco * 0.4), ox, oy, oz);
                        const int i = static_cast<int>(ox + (retino(x + 1, y + 2) - 0.5) * 1.2), j = static_cast<int>(oy + (retino(x + 3, y + 1) - 0.5) * 1.2);
                        if (i >= 0 && j >= 0 && i < OMBRA && j < OMBRA && oz + l.sbieco < static_cast<double>(ombra_[S(j * OMBRA + i)])) sole = 0;
                    }
                    const double volta = 0.5 + 0.5 * punto(N, su);
                    sole *= diretta, contro *= diretta;
                    double L = 0.17 + (0.25 + 0.24 * (1 - diretta)) * volta + 0.56 * sole + c_.passa * contro + c_.alb;
                    if (c_.lucido > 0) {
                        const double radente = 1 - std::clamp(punto(N, d.vista), 0.0, 1.0);
                        L += c_.lucido * (sole > 0 ? alla(std::clamp(punto(N, unita(Ls + d.vista)), 0.0, 1.0), c_.punta) : 0.0) + c_.lucido * 0.10 * radente * radente * radente * volta;
                    }
                    L *= c_.scala;
                    if (c_.brace > 0) c_.r = rampa::FUOCO, L = c_.brace + 0.25 * grana(x, y, static_cast<std::uint32_t>(l.tempo * 20));
                    const int g = static_cast<int>(std::floor(L * c_.r.gradini + (retino(x, y) - 0.5) * 0.85));
                    chi_[id] = static_cast<std::uint16_t>(corpo + (t.contorno >= 0 ? t.contorno : t.parte % 250));
                    *(t_.riga(y) + x) = c_.r.in(g);
                });
            }
        }
    });
}

}  // namespace kots
