// Nubi, nebbia, pioggia. Una nube è un mucchio di sfere fuse insieme, e sulla superficie ci sono i cavolfiori: si cammina lungo il raggio finché non la si tocca.
// Il resto è un conto solo: quanta aria sporca c'è fra l'occhio e quello che c'è dietro.
#include "grafica/cielo.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "fili.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/nube.hpp"

namespace kots {

namespace {
using namespace rampa;
constexpr double PARETE = 60;                    // m: quanto ci si vede dentro una nube
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double opaco(double tau) { return 1 - 1 / (1 + tau * (1 + tau * (0.5 + tau * 0.16667))); }     // 1 − e^−τ, senza chiamare exp
int velo_di(double lungo, double visibile) {     // la stessa foschia del terreno (paesaggio.cpp)
    const double u = lungo / (11000 * std::clamp(visibile / 40000, 0.05, 1.5));
    return static_cast<int>(15.0 * (1 - 0.90 / (1 + u * (1 + u * (0.5 + u * (0.16667 + u * 0.05))))));
}
double piega(double n) { return 1 - std::abs(2 * n - 1); }
}  // namespace

void metti_tempo(Pittore& p, const Meteo& m) { p.visibile = m.visibile_fra(0, p.occhio().pos.z), p.cielo = &m, p.diretta = m.diretta(); }

V3 luce_di(const Meteo& m) {
    V3 s = m.sole;
    if (m.buio() > 0.5) {          // di notte: la luna, o il chiarore di tutto il cielo
        if (m.luna.z < 0.02 || m.piena < 0.06) return unita({0.25, 0.35, 0.9});
        s = m.luna;
    }
    const double z = std::sin(6 * GRADI), piano = std::hypot(s.x, s.y);
    if (s.z >= z || piano < 1e-6) return unita(s);
    const double k = std::sqrt(1 - z * z) / piano;
    return {s.x * k, s.y * k, z};
}

const OmbreDiNubi& OmbreDiNubi::per(const Meteo& m, V3 occhio) {
    static OmbreDiNubi o;
    const double meta = N * PASSO_M / 2;
    const bool vicino = std::abs(occhio.x - o.x0_ - meta) < 2500 && std::abs(occhio.y - o.y0_ - meta) < 2500;
    if (vicino && o.seme_ == m.seme && std::abs(m.ora - o.ora_) < 1.9 / 3600) return o;
    o.x0_ = std::floor((occhio.x - meta) / PASSO_M) * PASSO_M, o.y0_ = std::floor((occhio.y - meta) / PASSO_M) * PASSO_M, o.ora_ = m.ora, o.seme_ = m.seme;
    o.c_.assign(static_cast<std::size_t>(N) * N, 0), o.vuota_ = true;
    const V3 astro = m.sole.z < -0.05 ? m.luna : m.sole;
    if (astro.z < 0.08 || m.coperto()) return o;
    static std::vector<Cumulo> q;
    m.presso({occhio.x, occhio.y, 0}, meta * 1.35, q);
    for (int k = 0; k < m.quante_celle; ++k) if (m.torre(k).quanti) q.push_back(m.torre(k));
    for (const auto& n : q)
        for (int k = 0; k < n.quanti; ++k) {
            const auto& l = n.lobi[S(k)];
            const double s = l.c.z / astro.z, x = (l.c.x - astro.x * s - o.x0_) / PASSO_M, y = (l.c.y - astro.y * s - o.y0_) / PASSO_M, r = l.r / PASSO_M;
            for (int j = std::max(0, static_cast<int>(y - r)); j <= std::min(N - 1, static_cast<int>(y + r + 1)); ++j)
                for (int i = std::max(0, static_cast<int>(x - r)); i <= std::min(N - 1, static_cast<int>(x + r + 1)); ++i) {
                    const double d = std::hypot(i + 0.5 - x, j + 0.5 - y) / r;
                    if (d < 1) o.vuota_ = false, o.c_[S(j) * N + S(i)] = std::max(o.c_[S(j) * N + S(i)], static_cast<std::uint8_t>(255 * std::min(1.0, 2.6 * std::sqrt(1 - d * d))));
                }
        }
    return o;
}

void cumuli(Pittore& p, const Meteo& m, double tempo) {
    (void)tempo;
    static std::vector<Cumulo> q;
    static std::vector<Nube_> nubi;
    const Occhio& o = p.occhio();
    const double lontano = std::clamp(p.visibile * 0.85, 4000.0, 24000.0);
    p.in_nube = 0;
    m.presso(o.pos, lontano, q);
    for (int k = 0; k < m.quante_celle; ++k)
        if (std::hypot(m.celle[S(k)].pos.x - o.pos.x, m.celle[S(k)].pos.y - o.pos.y) < 2.2 * p.visibile && m.torre(k).quanti) q.push_back(m.torre(k));
    if (q.empty()) return;
    Tela& t = p.tela();
    const int W = t.larghezza(), H = t.altezza();
    nubi.clear();
    for (const auto& n : q) {
        Nube_ k = Nube_::vista(n, o.pos);
        double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9, vicino = 1e18;
        bool tutto = false;
        for (int j = 0; j < k.n; ++j) {
            const auto& l = n.lobi[S(j)];
            const V3 d = l.c - o.pos, b = o.q.inversa(d);
            const double r = l.r + 0.62 * static_cast<double>(k.gobbe) + 0.30 * static_cast<double>(k.lega);
            vicino = std::min(vicino, std::max(0.0, norma(d) - r));
            if (b.x < -r) continue;
            if (b.x <= r * 1.02) { tutto = true; continue; }
            const double g = std::max(b.x - r, 0.02 * b.x), kx = o.f * r / g, sx = o.cx - o.f * b.y / b.x, sy = o.cy - o.f * b.z / b.x, largo = kx * (1 + std::max(std::abs(b.y), std::abs(b.z)) / b.x);
            x0 = std::min(x0, sx - largo), x1 = std::max(x1, sx + largo), y0 = std::min(y0, sy - largo), y1 = std::max(y1, sy + largo);
        }
        if (tutto) x0 = y0 = 0, x1 = W - 1, y1 = H - 1;
        if (x1 < 0 || y1 < 0 || x0 > W - 1 || y0 > H - 1 || x0 > x1) continue;
        k.x0 = std::max(0, static_cast<int>(x0)), k.x1 = std::min(W - 1, static_cast<int>(x1) + 1), k.y0 = std::max(0, static_cast<int>(y0)), k.y1 = std::min(H - 1, static_cast<int>(y1) + 1);
        k.vicino = static_cast<float>(vicino);
        Raggio tutti;
        for (int j = 0; j < k.n; ++j) tutti.chi[tutti.n++] = j;
        if (vicino <= 0)
            if (const float e = scorza(k, tutti, 0, 0, 0, true); e < 0) {       // ci siamo dentro: ci pensa il bianco tutt'attorno, più fitto verso il cuore
                const auto pende = [&](float x, float y, float z) { return static_cast<double>(scorza(k, tutti, x, y, z, true) - e); };
                const V3 n_{pende(6, 0, 0), pende(0, 6, 0), pende(0, 0, 6)};
                if (static_cast<double>(-e) > p.in_nube) p.in_nube = static_cast<double>(-e), p.uscita = norma(n_) > 1e-6 ? unita(n_) : V3{0, 0, 1}, p.su_nube = std::clamp(static_cast<double>(-k.base / k.alto), 0.0, 1.0);
                continue;
            }
        nubi.push_back(k);
    }
    std::sort(nubi.begin(), nubi.end(), [](const Nube_& a, const Nube_& b) { return a.vicino < b.vicino; });
    const V3 A = o.q.ruota({1, 0, 0}), B = o.q.ruota({0, 1, 0}), C = o.q.ruota({0, 0, 1}), sole = luce_di(m);
    const double inv = 1 / o.f, basso = liscio(0.30, 0.05, m.sole.z), copre = liscio(0.45, 0.78, m.nubi);
    const auto sx = static_cast<float>(sole.x), sy = static_cast<float>(sole.y), sz = static_cast<float>(sole.z);
    struct Punto { float t = 0, l = 0, al = 0; };       // t: metri lungo il raggio; al: quanto copre
    constexpr int FETTA = 12;
    a_fette((H + FETTA - 1) / FETTA, 1, [&](int f0, int f1) {
        static thread_local std::vector<Punto> griglia;
        const int LG = W / 2 + 2;
        for (int fetta = f0; fetta < f1; ++fetta) {
            const int y0 = fetta * FETTA, y1 = std::min(H, y0 + FETTA);
            for (const auto& a : nubi) {
                if (a.y1 < y0 || a.y0 >= y1) continue;
                // sedici pixel per dodici alla volta: quasi tutto il riquadro di una nube è cielo, e lo si salta senza contare un raggio per volta
                constexpr int BL = 16;
                static thread_local std::vector<Vicini> blocchi;
                const int b0 = a.x0 / BL, b1 = std::min(a.x1 + 2, W + 1) / BL;
                blocchi.assign(S(b1 - b0 + 1), {});
                bool niente = true;
                for (int b = b0; b <= b1; ++b) {
                    const V3 v = A + B * ((o.cx - b * BL - 0.5 * BL) * inv) + C * ((o.cy - y0 - 0.5 * FETTA) * inv);
                    niente &= !(blocchi[S(b - b0)] = attorno(a, unita(v), static_cast<float>(13.5 * inv))).n;
                }
                if (niente) continue;
                auto guarda = [&](int x, int y, float fondo) {        // cammina fino alla nube, e la illumina
                    Punto r;
                    const Vicini& solo = blocchi[S(std::clamp(x / BL, b0, b1) - b0)];
                    if (!solo.n) return r;
                    const V3 v = A + B * ((o.cx - x - 0.5) * inv) + C * ((o.cy - y - 0.5) * inv);
                    const double lungo = std::sqrt(punto(v, v));
                    const V3 d = v * (1 / lungo);
                    fondo *= static_cast<float>(lungo);
                    const Raggio q_ = scegli(a, d, &solo);
                    if (!q_.n || q_.da >= fondo) return r;
                    const auto dx = static_cast<float>(d.x), dy = static_cast<float>(d.y), dz = static_cast<float>(d.z), px = static_cast<float>(inv / lungo);
                    float s = q_.da;
                    if (dz * s < a.base - 0.5f * a.gobbe) {           // da sotto si arriva dalla base
                        if (dz <= 0) return r;
                        s = (a.base - 0.5f * a.gobbe) / dz;
                    }
                    const float fine_ = std::min(q_.a, fondo);
                    const bool minuto = (a.vicino + 0.3f * s) * px < 22;
                    float meglio = 1e9f, dove = 0;
                    bool preso = false;
                    int passo = 0;
                    for (; passo < 40 && s < fine_; ++passo) {
                        const float e = scorza(a, q_, dx * s, dy * s, dz * s, minuto), grana_ = std::max(1.2f, 0.6f * px * s);
                        if (e < grana_) { preso = true, dove = s; break; }
                        if (e < meglio) meglio = e, dove = s;
                        s += std::max(e * 0.72f, 1.6f * grana_);
                    }
                    if (passo == 40 && s < fine_) preso = true, dove = s;   // di striscio non si finisce mai: ci siamo addosso
                    const float morbido = std::max(1.3f * px * dove, a.cupa ? 30.0f : 9.0f + 0.35f * a.sfatta * a.gobbe);           // l'orlo sfuma: qualche metro di brandelli
                    r.al = preso ? 1.0f : std::max(0.0f, 1 - meglio / morbido);
                    if (r.al <= 0) return r;
                    r.t = dove;
                    const float x_ = dx * dove, y_ = dy * dove, z_ = dz * dove;
                    float n = 0;
                    const float e0 = scorza(a, q_, x_, y_, z_, minuto, &n);
                    const float h1 = std::max(0.22f * a.gobbe, 2.5f * px * dove), h2 = 1.5f * a.gobbe + 0.30f * a.lega;
                    Raggio tutti;                                    // verso il sole possono contare anche i lobi che il raggio non tocca: ma solo quelli lì attorno
                    const float xm = x_ + 0.5f * sx * h2, ym = y_ + 0.5f * sy * h2, zm = z_ + 0.5f * sz * h2, giro = 0.5f * h2 + a.lega + 0.7f * a.gobbe;
                    for (int j = 0; j < a.n; ++j) {
                        const float u = xm - a.x[j], v_ = ym - a.y[j], w = zm - a.z[j], R = a.r[j] + giro;
                        if (u * u + v_ * v_ + w * w < R * R) tutti.chi[tutti.n++] = j;
                    }
                    if (!tutti.n) tutti = q_;
                    const float l1 = std::clamp((scorza(a, tutti, x_ + sx * h1, y_ + sy * h1, z_ + sz * h1, minuto) - e0) / h1, -1.0f, 1.0f);
                    const float l2 = std::clamp((scorza(a, tutti, x_ + sx * h2, y_ + sy * h2, z_ + sz * h2, false) - e0) / h2, -1.0f, 1.0f);
                    const float su = std::clamp((z_ - a.base) / a.alto, 0.0f, 1.0f);
                    float l = 0.47f + 0.21f * l1 + 0.23f * l2 + 0.62f * n + 0.16f * (su - 0.4f);
                    l -= (a.cupa ? 0.30f : 0.20f * a.peso) * (1 - su) * (1 - su);
                    const float contro = dx * sx + dy * sy + dz * sz;
                    if (contro > 0.80f) l += (contro - 0.80f) * (preso ? 0.35f : 2.0f) * (1 - 0.6f * std::abs(l2));             // controluce s'accende l'orlo
                    l -= static_cast<float>(0.10 * copre + 0.10 * basso) * (1 - 0.5f * su);
                    const float ombra = (a.cupa ? 0.10f : 0.20f) + 0.24f * n, o_ = std::max(0.0f, 0.22f - std::abs(l - ombra)) / 0.22f;      // all'ombra arriva la luce del cielo e dei campi: i bozzi si vedono ancora
                    r.l = std::max(l, ombra) + o_ * o_ * 0.055f;
                    return r;
                };
                const int gx0 = a.x0 / 2, gx1 = a.x1 / 2 + 1, gy0 = std::max(y0, a.y0) / 2, gy1 = std::min(y1 - 1, a.y1) / 2 + 1;
                griglia.assign(S(gy1 - gy0 + 1) * S(LG), {});
                auto g = [&](int gx, int gy) -> Punto& { return griglia[S(gy - gy0) * S(LG) + S(gx)]; };
                for (int gy = gy0; gy <= gy1; ++gy)                  // un punto ogni due: dove tutti e quattro dicono la stessa cosa, in mezzo si sfuma
                    for (int gx = gx0; gx <= gx1; ++gx) {
                        const int x = std::min(W - 1, 2 * gx), y = std::min(H - 1, 2 * gy);
                        const float fondo = p.prof(x, y);
                        g(gx, gy) = fondo < a.vicino * 0.7f ? Punto{0, 0, -1} : guarda(2 * gx, 2 * gy, 1e9f);
                    }
                for (int y = std::max(y0, a.y0); y <= std::min(y1 - 1, a.y1); ++y) {
                    float* const z = &p.prof(0, y);
                    std::uint8_t* const r = t.riga(y);
                    for (int x = a.x0; x <= a.x1; ++x) {
                        if (z[x] < a.vicino * 0.7f) continue;
                        const Punto &a0 = g(x / 2, y / 2), &a1 = g(x / 2 + (x & 1), y / 2), &a2 = g(x / 2, y / 2 + (y & 1)), &a3 = g(x / 2 + (x & 1), y / 2 + (y & 1));
                        Punto h;
                        const float amin = std::min({a0.al, a1.al, a2.al, a3.al}), amax = std::max({a0.al, a1.al, a2.al, a3.al}), tmin = std::min({a0.t, a1.t, a2.t, a3.t}), tmax = std::max({a0.t, a1.t, a2.t, a3.t});
                        if (amin >= 0 && amax <= 0) continue;
                        if (!(x & 1) && !(y & 1) && a0.al >= 0) h = a0;
                        else if (amin > 0 && amax - amin < 0.4f && tmax - tmin < 0.02f * tmin + 6) h = {0.25f * (a0.t + a1.t + a2.t + a3.t), 0.25f * (a0.l + a1.l + a2.l + a3.l), 0.25f * (a0.al + a1.al + a2.al + a3.al)};
                        else h = guarda(x, y, 1e9f);
                        if (h.al <= 0) continue;
                        const double fx = (o.cx - x - 0.5) * inv, fy = (o.cy - y - 0.5) * inv, lungo = std::sqrt(1 + fx * fx + fy * fy), t0 = static_cast<double>(h.t) / lungo;
                        if (t0 >= static_cast<double>(z[x])) continue;
                        const double dietro = (static_cast<double>(z[x]) - t0) * lungo, al = static_cast<double>(h.al) * (dietro > 260 ? 1.0 : opaco(3 * dietro / PARETE));     // chi è appena entrato si vede ancora
                        if (al < 0.97 && al <= retino(x + 1, y)) continue;
                        const std::uint8_t c = NUBE.in(static_cast<int>(std::floor(std::clamp(static_cast<double>(h.l), 0.0, 0.999) * NUBE.gradini + (retino(x, y) - 0.5) * 0.95)));
                        r[x] = p.foschia(c, std::min(15, static_cast<int>(velo_di(static_cast<double>(h.t), p.visibile) * 0.8 + retino(x + 2, y + 1))));
                        if (al >= 0.97) z[x] = static_cast<float>(t0);
                    }
                }
            }
        }
    });
}

void aria(Pittore& p, const Meteo& m, double tempo) {
    const Occhio& o = p.occhio();
    Tela& t = p.tela();
    const int W = t.larghezza(), H = t.altezza();
    struct Strato { double giu, su, vede, onda; bool soffitto; };
    Strato s[2];
    int quanti = 0;
    if (m.nebbia_cima > 0) s[quanti++] = {-50, m.nebbia_cima, m.nebbia_vis, std::min(45.0, 0.3 * m.nebbia_cima), false};
    if (m.coperto()) s[quanti++] = {m.base, m.cima(), PARETE, 110, true};
    if (quanti == 2 && o.pos.z > m.base) std::swap(s[0], s[1]);      // si dipinge prima quello più lontano, poi quello vicino
    if (quanti == 2) std::swap(s[0], s[1]);
    const V3 A = o.q.ruota({1, 0, 0}), B = o.q.ruota({0, 1, 0}), C = o.q.ruota({0, 0, 1}), sole = luce_di(m);
    const double inv = 1 / o.f;
    Trama::comune();
    const V3 piede = V3{sole.x, sole.y, 0} * 90;
    if (quanti || m.quante_celle)
        a_fette(H, 12, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y) {
                const V3 riga = A + B * ((o.cx - 0.5) * inv) + C * ((o.cy - y - 0.5) * inv);
                std::uint8_t* const r = t.riga(y);
                const float* const z = &p.prof(0, y);
                for (int x = 0; x < W; ++x) {
                    if (z[x] == Pittore::COPERTO) continue;
                    const V3 d = riga - B * (x * inv);
                    const double ld = std::sqrt(punto(d, d)), fine = d.z < -1e-5 ? std::min(static_cast<double>(z[x]), std::max(0.25, o.pos.z) / -d.z) : std::min(static_cast<double>(z[x]), 6e4);
                    const bool vuoto = z[x] > 1e8f;
                    for (int k = 0; k < m.quante_celle; ++k) {       // le colonne di pioggia sotto i temporali
                        const Cella& c = m.celle[S(k)];
                        const double ox = o.pos.x - c.pos.x, oy = o.pos.y - c.pos.y, R = 0.62 * c.raggio, a = d.x * d.x + d.y * d.y, b = ox * d.x + oy * d.y, disc = b * b - a * (ox * ox + oy * oy - R * R);
                        if (disc <= 0 || a < 1e-9) continue;
                        const double q = std::sqrt(disc), t0 = std::max(0.0, (-b - q) / a);
                        double t1 = std::min((-b + q) / a, fine);
                        if (d.z > 1e-6) t1 = std::min(t1, (m.base - o.pos.z) / d.z);
                        else if (o.pos.z > m.base && d.z < -1e-6 && (m.base - o.pos.z) / d.z > t1) continue;
                        if (t1 <= t0) continue;
                        const double az = std::atan2(d.y, d.x), righe = 0.25 + 1.5 * piega(trama(az * 34 - 5 * d.z / ld, 0.3 + tempo * 0.02, 411)) * trama(az * 9, 1.7, 412);
                        const int l = static_cast<int>(12.0 * opaco((t1 - t0) * (t1 - t0) * ld * ld / 9e6 * c.forza * righe) + retino(x, y));
                        r[x] = p.piovasco(r[x], std::min(15, l));
                    }
                    for (int k = 0; k < quanti; ++k) {
                        const Strato& q = s[k];
                        const bool da_sopra = o.pos.z > q.su;
                        if (q.soffitto && vuoto && d.z > 0 && o.pos.z < q.giu) continue;      // il soffitto visto da sotto l'ha già dipinto il paesaggio
                        double su = q.su, n = 0.5, te = 0;
                        if (da_sopra) {
                            if (d.z >= -1e-5) continue;
                            te = (q.su - o.pos.z) / d.z;
                            if (te >= fine) continue;
                            const double X = o.pos.x + d.x * te - m.deriva.x, Y = o.pos.y + d.y * te - m.deriva.y;
                            n = 0.62 * trama(X / 820, Y / 640, 421) + 0.38 * (te * ld < 9000 ? trama(X / 210, Y / 170, 422) : 0.5), su -= q.onda * (1 - n);
                        }
                        double t0 = 0, t1 = fine;
                        if (std::abs(d.z) > 1e-6) {
                            double a = (q.giu - o.pos.z) / d.z, b = (su - o.pos.z) / d.z;
                            if (a > b) std::swap(a, b);
                            t0 = std::max(t0, a), t1 = std::min(t1, b);
                        } else if (o.pos.z < q.giu || o.pos.z > su) continue;
                        if (t1 <= t0) continue;
                        const double al = opaco(3 * (t1 - t0) * ld / q.vede);
                        if (al < 0.02) continue;
                        if (al > 0.80 + 0.17 * retino(x + 3, y + 1)) {
                            double l = 0.72;
                            if (da_sopra) {          // il mare di nubi: onde lunghe, e il sole che le prende di lato
                                const double X = o.pos.x + d.x * te - m.deriva.x, Y = o.pos.y + d.y * te - m.deriva.y;
                                const double n2 = 0.62 * trama((X + piede.x) / 820, (Y + piede.y) / 640, 421) + 0.38 * (te * ld < 9000 ? trama((X + piede.x) / 210, (Y + piede.y) / 170, 422) : 0.5);
                                l = 0.70 + 1.5 * (n - n2) + 0.30 * (n - 0.5);
                            } else if (q.soffitto) l = 0.42 + 0.30 * liscio(q.giu, q.su, o.pos.z) + 0.10 * d.z / ld;
                            else l = 0.64 + 0.16 * d.z / ld;
                            const std::uint8_t c = NUBE.in(static_cast<int>(std::floor(std::clamp(l, 0.0, 0.999) * NUBE.gradini + (retino(x, y) - 0.5) * 0.95)));
                            r[x] = da_sopra ? p.foschia(c, std::min(12, static_cast<int>(velo_di(t0 * ld, p.visibile) * 0.7 + retino(x + 2, y + 1)))) : c;
                        } else r[x] = p.velato(r[x], std::min(15, static_cast<int>(15 * al + retino(x + 1, y + 2))));
                    }
                }
            }
        });
    if (p.in_nube > 0) Fumi::nube(p, tempo);
}

}  // namespace kots
