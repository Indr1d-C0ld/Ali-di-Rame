// La lastra. Ogni superficie assorbe un poco, di più dove la si prende di taglio: è quello che fa sembrare una radiografia la sagoma di un aereo.
// Quello che il colpo ha preso si accende; le ossa stanno sopra i visceri, i vasi sopra le ossa.

#include "nucleo/bestia.hpp"
#include "grafica/raggi.hpp"

#include <algorithm>
#include <cmath>

#include "grafica/figura.hpp"
#include "nucleo/mezzo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rampa OMBRA{8, 64}, OSSO{72, 32}, CALDO{104, 32}, ROSSO_{136, 24}, BLU{160, 24}, VISCERE{184, 24};
constexpr int TITOLO = 14, RIGA = 10;

Tavolozza lastrina() {
    Tavolozza t = Tavolozza::piave();
    auto rampa_ = [&](Rampa r, std::array<int, 3> a, std::array<int, 3> m, std::array<int, 3> b) {
        for (int i = 0; i < r.gradini; ++i) {
            const double k = static_cast<double>(i) / (r.gradini - 1);
            std::uint32_t c = 0;
            for (std::size_t j = 0; j < 3; ++j) c = (c << 8) | static_cast<std::uint32_t>(std::lround(k < 0.5 ? misto(a[j], m[j], 2 * k) : misto(m[j], b[j], 2 * k - 1)));
            t.imposta(r.base + i, c);
        }
    };
    rampa_(OMBRA, {14, 22, 30}, {64, 96, 108}, {188, 212, 210}), rampa_(OSSO, {40, 46, 48}, {150, 150, 132}, {250, 242, 214}), rampa_(CALDO, {90, 24, 12}, {214, 78, 24}, {255, 214, 120});
    rampa_(ROSSO_, {60, 16, 18}, {150, 34, 30}, {226, 74, 58}), rampa_(BLU, {22, 32, 62}, {54, 78, 140}, {120, 150, 214}), rampa_(VISCERE, {34, 32, 40}, {104, 74, 80}, {186, 140, 134});
    return t;
}
double grana(int x, int y) {
    static constexpr std::uint8_t B[4][4]{{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    return (B[y & 3][x & 3] + 0.5) / 16;
}
std::uint8_t in(Rampa r, double k, int x, int y) { return r.in(static_cast<int>(std::floor(std::clamp(k, 0.0, 1.0) * (r.gradini - 1) + grana(x, y)))); }
V3 mix(V3 a, V3 b, double k) { return a + (b - a) * k; }
std::string corto(const char* f, double v) {
    char b[64];
    std::snprintf(b, sizeof b, f, v);
    return b;
}
}  // namespace

struct SezioneX::Strato {
    int w, h;
    const Vista& v;
    std::vector<float> ombra, osso, caldo, rosso, blu, viscere;
    Strato(int w_, int h_, const Vista& v_) : w(w_), h(h_), v(v_) { for (auto* p : {&ombra, &osso, &caldo, &rosso, &blu, &viscere}) p->assign(S(w * h), 0.0f); }

    V3 su_lastra(V3 p) const { const V3 d = p - v.c; return {v.x + punto(d, v.r) * v.s, v.y - punto(d, v.u) * v.s, punto(d, v.f)}; }

    void triangolo(V3 a, V3 b, V3 c, double quanto, std::vector<float>& dove) {
        const V3 n = vett(b - a, c - a);
        const double nn = norma(n);
        if (nn < 1e-12) return;
        const auto k = static_cast<float>(quanto / std::max(0.16, std::abs(punto(n, v.f)) / nn));
        const V3 p = su_lastra(a), q = su_lastra(b), r = su_lastra(c);
        const double D = (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x);
        if (std::abs(D) < 1e-9) return;
        const int x0 = std::max(0, static_cast<int>(std::ceil(std::min({p.x, q.x, r.x}) - 0.5))), x1 = std::min(w - 1, static_cast<int>(std::floor(std::max({p.x, q.x, r.x}) - 0.5)));
        const int y0 = std::max(0, static_cast<int>(std::ceil(std::min({p.y, q.y, r.y}) - 0.5))), y1 = std::min(h - 1, static_cast<int>(std::floor(std::max({p.y, q.y, r.y}) - 0.5)));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const double X = x + 0.5 - p.x, Y = y + 0.5 - p.y, s = (X * (r.y - p.y) - Y * (r.x - p.x)) / D, t = (Y * (q.x - p.x) - X * (q.y - p.y)) / D;
                if (s >= 0 && t >= 0 && s + t < 1) dove[S(y * w + x)] += k;
            }
    }
    // Un uovo o una canna, con gli assi già lunghi quanto i semiassi. Come: 0 assorbe quanto è spesso, 1 tondo in luce, 2 guscio: chiaro sull'orlo
    void uovo(V3 c, V3 ex, V3 ey, V3 ez, bool canna, int come, double quanto, std::vector<float>& dove) {
        const double lx = punto(ex, ex), ly = punto(ey, ey), lz = punto(ez, ez);
        if (lx < 1e-12 || ly < 1e-12 || lz < 1e-12) return;
        const V3 o = su_lastra(c);
        auto largo = [&](V3 a) {
            const double x = punto(a, ex), y = punto(a, ey), z = punto(a, ez);
            return (canna ? std::abs(z) + std::hypot(x, y) : std::sqrt(x * x + y * y + z * z)) * v.s + 1;
        };
        const double bx = largo(v.r), by = largo(v.u);
        const V3 A{punto(v.r, ex) / lx, punto(v.r, ey) / ly, punto(v.r, ez) / lz}, B{punto(v.u, ex) / lx, punto(v.u, ey) / ly, punto(v.u, ez) / lz}, G{punto(v.f, ex) / lx, punto(v.f, ey) / ly, punto(v.f, ez) / lz};
        const double gg = G.x * G.x + G.y * G.y + (canna ? 0 : G.z * G.z);
        for (int y = std::max(0, static_cast<int>(o.y - by)); y <= std::min(h - 1, static_cast<int>(o.y + by)); ++y)
            for (int x = std::max(0, static_cast<int>(o.x - bx)); x <= std::min(w - 1, static_cast<int>(o.x + bx)); ++x) {
                const V3 p = A * ((x + 0.5 - o.x) / v.s) + B * ((o.y - y - 0.5) / v.s);
                double a = -1e9, b = 1e9;
                const double hh = p.x * G.x + p.y * G.y + (canna ? 0 : p.z * G.z), cc = p.x * p.x + p.y * p.y + (canna ? 0 : p.z * p.z) - 1;
                if (gg > 1e-9) {
                    const double D = hh * hh - gg * cc;
                    if (D <= 0) continue;
                    a = (-hh - std::sqrt(D)) / gg, b = (-hh + std::sqrt(D)) / gg;
                } else if (cc > 0) continue;
                const double pieno = b;
                if (canna) {
                    if (std::abs(G.z) < 1e-9) { if (std::abs(p.z) > 1) continue; }
                    else {
                        const double u = (-1 - p.z) / G.z, q = (1 - p.z) / G.z;
                        a = std::max(a, std::min(u, q)), b = std::min(b, std::max(u, q));
                    }
                }
                if (b <= a) continue;
                float& d = dove[S(y * w + x)];
                if (come == 0) { d += static_cast<float>((b - a) * quanto); continue; }
                double tondo = 1;
                if (gg > 1e-9) {               // quanto la faccia davanti guarda verso di noi
                    const V3 q = p + G * (b < pieno ? b : pieno);
                    const V3 n = ex * (q.x / lx) + ey * (q.y / ly) + ez * (canna ? 0.0 : q.z / lz);
                    tondo = norma(n) > 1e-9 ? std::abs(punto(n, v.f)) / norma(n) : 1;
                }
                d = std::max(d, static_cast<float>(quanto * (come == 1 ? 0.34 + 0.66 * tondo : 0.30 + 0.70 * (1 - tondo) * (1 - tondo))));
            }
    }
    void scava(V3 c, V3 ex, V3 ey, V3 ez, std::vector<float>& dove) {
        std::vector<float> m(dove.size(), 0.0f);
        uovo(c, ex, ey, ez, false, 1, 1, m);
        for (std::size_t i = 0; i < m.size(); ++i) if (m[i] > 0) dove[i] *= 0.45f;
    }
    void asta(V3 a, V3 b, double r, double quanto, std::vector<float>& dove, double sfuma = 1) {       // un ossicino, o il tubo caldo attorno a un colpo
        const V3 p = su_lastra(a), q = su_lastra(b);
        const double R = std::max(0.7, r * v.s), dx = q.x - p.x, dy = q.y - p.y, l2 = dx * dx + dy * dy;
        for (int y = std::max(0, static_cast<int>(std::min(p.y, q.y) - R)); y <= std::min(h - 1, static_cast<int>(std::max(p.y, q.y) + R)); ++y)
            for (int x = std::max(0, static_cast<int>(std::min(p.x, q.x) - R)); x <= std::min(w - 1, static_cast<int>(std::max(p.x, q.x) + R)); ++x) {
                const double X = x + 0.5 - p.x, Y = y + 0.5 - p.y, t = l2 > 1e-9 ? std::clamp((X * dx + Y * dy) / l2, 0.0, 1.0) : 0, d = std::hypot(X - t * dx, Y - t * dy) / R;
                if (d < 1) dove[S(y * w + x)] = std::max(dove[S(y * w + x)], static_cast<float>(quanto * std::pow(1 - d * d, 0.5 * sfuma)));
            }
    }
    void scatola(const Sagoma::Dentro& q, double quanto, std::vector<float>& dove) {
        const V3 e[3]{q.ax * q.semi.x, q.ay * q.semi.y, q.az * q.semi.z};
        for (int i = 0; i < 3; ++i)
            for (double g : {1.0, -1.0}) {
                const V3 c = q.c + e[i] * g, a = e[(i + 1) % 3], b = e[(i + 2) % 3];
                triangolo(c - a - b, c + a - b, c + a + b, quanto, dove), triangolo(c - a - b, c + a + b, c - a + b, quanto, dove);
            }
    }
    void stampa(Tela& t, int y0) const {
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const std::size_t i = S(y * w + x);
                const double o = 1 - std::exp(-static_cast<double>(ombra[i])), c = static_cast<double>(caldo[i]), r = static_cast<double>(rosso[i]), b = static_cast<double>(blu[i]), s = static_cast<double>(osso[i]), q = static_cast<double>(viscere[i]);
                std::uint8_t k = o < 0.004 ? OMBRA.in(2) : in(OMBRA, 0.03 + 0.80 * o, x, y);
                if (q > 0.02) k = in(VISCERE, 0.75 * q + 0.30 * o, x, y);
                if (s > 0.02) k = in(OSSO, 0.86 * s + 0.12 * o, x, y);
                if (b > 0.02) k = in(BLU, b, x, y);
                if (r > 0.02) k = in(ROSSO_, r, x, y);
                if (const double e = 1 - std::exp(-1.5 * c); e > 0.03 && e > grana(x, y) * 0.30) k = in(CALDO, 0.04 + 0.80 * e + 0.16 * std::max(s, o), x, y);
                t.riga(y + y0)[x] = k;
            }
    }
};

// ---------------------------------------------------------------- di che cosa è fatto il bersaglio

Sagoma Sagoma::di(const Velivolo& v) {
    Sagoma s;
    s.m = Modello::costruisci(v);
    for (const auto& p : v.parti)
        s.pezzi.push_back({p.cg, p.ax, p.ay, p.az, p.semi, p.tipo == Tipo::serbatoio || p.tipo == Tipo::serbatoio_olio || p.tipo == Tipo::motore || p.tipo == Tipo::munizioni || p.tipo == Tipo::radiatore || p.tipo == Tipo::sedile, p.tipo == Tipo::corpo});
    return s;
}
Sagoma Sagoma::di(const Mezzo& k) {
    Sagoma s;
    s.m = ModelloMezzo::costruisci(k).m;
    for (const auto& p : k.pezzi) s.pezzi.push_back({p.cg, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, p.semi, false, false});
    return s;
}

// ---------------------------------------------------------------- la lastra

SezioneX::SezioneX() : mia_(lastrina()), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")) {}

// Di fianco alla corsa del colpo, un poco dall'alto e un poco da dietro: così la strada si vede tutta
void SezioneX::guarda(V3 d, double sbieco) {
    const V3 z{0, 0, 1};
    V3 h = vett(d, z);
    h = norma(h) > 0.3 ? unita(h) : V3{0, -1, 0};
    v_.f = unita(h * 0.90 + z * 0.34 - unita(V3{d.x, d.y, 1e-6}) * sbieco);
    v_.r = unita(vett(z, v_.f)), v_.u = vett(v_.f, v_.r);
}

void SezioneX::traccia(V3 a, V3 b, double da, double fine, int come) {
    auto su = [&](V3 p) { const V3 d = p - v_.c; return V3{v_.x + punto(d, v_.r) * v_.s, v_.y - punto(d, v_.u) * v_.s, 0}; };
    const V3 p = su(a), q = su(b);
    segni_.push_back({static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(da), static_cast<float>(fine), static_cast<std::uint8_t>(come)});
}

void SezioneX::macchina(Strato& a, const Radiografia& x, const Sagoma& s) {
    std::vector<double> preso(s.pezzi.size(), 0);        // quanto si accende: chi ha solo un foro nella tela, appena
    for (const auto& p : x.pezzi) if (p.parte >= 0 && S(p.parte) < preso.size()) preso[S(p.parte)] = 0.30 + 0.70 * std::min(1.0, p.J / 900);
    for (const auto& t : s.m.t) {
        const bool lui = t.parte >= 0 && S(t.parte) < preso.size() && preso[S(t.parte)] > 0;
        const bool denso = t.mat == Mat::metallo || t.mat == Mat::cilindro || t.mat == Mat::arma || t.mat == Mat::legno, tela = t.mat == Mat::ala_sopra || t.mat == Mat::ala_sotto || t.mat == Mat::coda || t.mat == Mat::timone;
        const double k = t.mat == Mat::disco || t.mat == Mat::vetro ? 0.01 : denso ? 0.11 : tela ? 0.045 : 0.06;
        const V3 u = s.m.v[S(t.v[0])].p, v = s.m.v[S(t.v[1])].p, w = s.m.v[S(t.v[2])].p;
        a.triangolo(u, v, w, k, a.ombra);
        if (lui) a.triangolo(u, v, w, (tela ? 0.030 : denso ? 0.060 : 0.045) * preso[S(t.parte)], a.caldo);
    }
    for (std::size_t i = 0; i < s.pezzi.size(); ++i) {
        const auto& p = s.pezzi[i];
        if (p.carne) a.uovo(p.c, p.ax * p.semi.x, p.ay * p.semi.y, p.az * p.semi.z, false, 1, preso[i] > 0 ? 0.8 : 0.42, preso[i] > 0 ? a.caldo : a.viscere);
        else if (p.si) a.scatola(p, preso[i] > 0 ? 0.13 * preso[i] : 0.10, preso[i] > 0 ? a.caldo : a.ombra);
    }
    for (const auto& w : x.vie) {
        double tutta = 0, fatta = 0;
        for (const auto& q : w.tratti) if (!q.scheggia) tutta += norma(q.a - q.da) + 0.02;
        const Attraversato* prima = nullptr;
        for (const auto& q : w.tratti) {
            if (q.scheggia) { traccia(q.da, q.a, 0.5 + 0.4 * fatta / std::max(tutta, 0.01), 1, 2); continue; }
            const double l = norma(q.a - q.da) + 0.02, t0 = 0.15 + 0.75 * fatta / tutta, t1 = 0.15 + 0.75 * (fatta + l) / tutta;
            if (!prima) {
                const V3 d = [&] {          // da dove veniva: la direzione del primo tratto lungo
                    for (const auto& k : w.tratti) if (!k.scheggia && norma(k.a - q.da) > 0.05) return unita(k.a - q.da);
                    return v_.r;
                }();
                traccia(q.da - d * 1.6, q.da, 0, 0.15, 1), traccia(q.da, q.da, 0.15, 0.15, 5);
            } else if (norma(q.da - prima->a) > 0.01) traccia(prima->a, q.da, t0 - 0.02, t0, 0);
            traccia(q.da, q.a, t0, t1, q.parte < 0 ? 1 : 0);
            if (q.sorte == Sorte::conficca) traccia(q.a, q.a, t1, t1, 3);
            if (q.sorte == Sorte::rimbalza) traccia(q.a, q.a, t1, t1, 4);
            fatta += l, prima = &q;
        }
    }
}

void SezioneX::corpo(Strato& a, const Radiografia::Corpo& c, const Radiografia& x) {
    auto preso = [&](const Radiografia::Osso& o, std::size_t i) {
        for (const auto& f : c.ferite) if (f.membro == o.membro && f.lato == o.lato && (f.presi >> i & 1)) return true;
        return false;
    };
    for (const auto& o : c.membri) {
        const AssiMembro& t = o.dove;
        const V3 s = sagoma(o.membro);
        const double verso = o.membro >= Membro::braccio && o.lato < 0 ? -1 : 1;
        const V3 X = t.ax * (t.semi.x / s.x), Y = t.ay * (verso * t.semi.y / s.y), Z = t.az * (t.semi.z / s.z);        // un metro del disegno, qui
        auto qui = [&](V3 p) { return t.c + X * p.x + Y * p.y + Z * p.z; };
        if (o.perso) {             // non c'è più: ne resta il contorno
            a.uovo(t.c, X * s.x, Y * s.y, Z * s.z, false, 2, 0.28, a.caldo);
            continue;
        }
        const bool tronco = o.membro == Membro::torace || o.membro == Membro::addome;
        a.uovo(t.c, X * s.x, Y * s.y, Z * (s.z * (o.membro == Membro::testa ? 1.0 : tronco ? 1.30 : 1.18)), false, 0, 4.2, a.ombra);
        const auto& tutti = organi();
        for (std::size_t i = 0; i < tutti.size(); ++i) {
            const Viscere& g = tutti[i];
            if (g.membro != o.membro) continue;
            const bool si = preso(o, i), osso = g.tessuto == Tessuto::osso, guscio = g.tessuto == Tessuto::guscio, art = g.tessuto == Tessuto::arteria, ven = g.tessuto == Tessuto::vena;
            const bool mano = (o.membro == Membro::mano || o.membro == Membro::piede) && osso, vertebre = osso && g.lungo && !g.lato && (tronco || o.membro == Membro::collo) && g.c.x < 0;
            const V3 p = qui(g.c), ex = X * g.r.x, ey = Y * g.r.y, ez = Z * g.r.z;
            auto& dove = si ? a.caldo : osso || guscio ? a.osso : art ? a.rosso : ven ? a.blu : a.viscere;
            if (mano) {            // cinque raggi, e le nocche
                const bool m = o.membro == Membro::mano;
                for (int k = -2; k <= 2; ++k) {
                    const double y = 0.010 * k * (m ? 1.0 : 0.75), l = m ? (k == 2 ? 0.6 : 1.0 - 0.05 * k * k) : 1 - 0.06 * std::abs(k + 1);
                    const V3 b0 = qui({0, 0.5 * y, 0.045}), b1 = qui({0, 1.2 * y, -0.005}), b2 = qui({0, 1.7 * y + (k == 2 && m ? 0.018 : 0), -0.005 - 0.075 * l});
                    a.asta(b0, b1, 0.0045, si ? 0.9 : 0.8, dove), a.asta(mix(b1, b2, 0.06), mix(b1, b2, 0.50), 0.0040, si ? 0.9 : 0.8, dove), a.asta(mix(b1, b2, 0.58), b2, 0.0034, si ? 0.8 : 0.7, dove);
                }
                a.uovo(qui({0, 0, 0.055}), X * 0.010, Y * 0.022, Z * 0.018, false, 1, 0.75, dove);
            } else if (vertebre) {
                const int n = o.membro == Membro::collo ? 5 : o.membro == Membro::torace ? 11 : 5;
                const double alto = std::min(g.r.z, s.z * 1.05);
                for (int k = 0; k < n; ++k) {
                    const double z = g.c.z + alto * (2 * (k + 0.5) / n - 1), h = 0.80 * alto / n;
                    a.uovo(qui({g.c.x, g.c.y, z}), ex, ey, Z * h, true, 1, si ? 0.95 : 0.85, dove), a.asta(qui({g.c.x - 0.5 * g.r.x, g.c.y, z}), qui({g.c.x - g.r.x - 0.022, g.c.y, z - 0.012}), 0.004, 0.6, dove);
                }
            } else if (osso && g.lungo && !tronco) {      // un osso lungo: la canna, e i capi più larghi
                const double alto = std::min(g.r.z, s.z * 1.02);
                a.uovo(p, ex, ey, Z * alto, true, 1, si ? 1.0 : 0.9, dove);
                for (double q : {1.0, -1.0}) a.uovo(qui({g.c.x, g.c.y, g.c.z + q * alto}), ex * 1.55, ey * 1.75, Z * (g.r.x * 1.5), false, 1, si ? 1.0 : 0.9, dove);
            } else a.uovo(p, ex, ey, g.lungo ? Z * std::min(g.r.z, s.z * 1.1) : ez, g.lungo, osso ? 1 : guscio || !(art || ven) ? 2 : 1, si ? 0.95 : osso || guscio ? 0.85 : art || ven ? 0.8 : g.tessuto == Tessuto::cervello ? 0.35 : 0.6, dove);
        }
        if (o.membro == Membro::torace)            // le costole, dieci per parte, che scendono verso lo sterno
            for (int l : {1, -1})
                for (int k = 0; k < 10; ++k) {
                    const double z = 0.165 - 0.030 * k, sc = 0.60 + 0.42 * std::sin(0.5 * PI * std::min(1.0, (k + 1.2) / 6.0));
                    V3 prima;
                    for (int j = 0; j <= 12; ++j) {
                        const double g = PI - (PI - 0.42 - (k > 7 ? 0.5 * (k - 7) : 0.0)) * j / 12.0;
                        const V3 q = qui({0.100 * sc * std::cos(g) + 0.004, l * 0.152 * sc * std::sin(g), z - 0.055 * std::pow(j / 12.0, 1.3)});
                        if (j) a.asta(prima, q, 0.0048, punto(mix(prima, q, 0.5) - t.c, v_.f) > 0 ? 0.62 : 0.36, a.osso);
                        prima = q;
                    }
                }
        if (o.membro == Membro::torace) for (int l : {1, -1}) a.asta(qui({0.095, l * 0.015, 0.135}), qui({-0.02, l * 0.165, 0.165}), 0.0065, 0.75, a.osso);        // clavicole
        if (o.membro == Membro::testa) for (int l : {1, -1}) a.scava(qui({0.080, l * 0.032, 0.004}), X * 0.020, Y * 0.018, Z * 0.018, a.osso);       // le orbite
        if (o.membro == Membro::testa)             // i denti
            for (int k = -3; k <= 3; ++k) a.asta(qui({0.088 - 0.004 * k * k, 0.009 * k, -0.052}), qui({0.086 - 0.004 * k * k, 0.009 * k, -0.068}), 0.0035, 1.0, a.osso);
    }
    int n = 0;
    for (const auto& f : c.ferite) {
        const auto o = std::find_if(c.membri.begin(), c.membri.end(), [&](const Radiografia::Osso& q) { return q.membro == f.membro && q.lato == f.lato; });
        if (o == c.membri.end()) continue;
        const AssiMembro& t = o->dove;
        const V3 s = sagoma(f.membro);
        const double verso = f.membro >= Membro::braccio && f.lato < 0 ? -1 : 1;
        auto qui = [&](V3 p) { return t.c + t.ax * (p.x * t.semi.x / s.x) + t.ay * (verso * p.y * t.semi.y / s.y) + t.az * (p.z * t.semi.z / s.z); };
        const V3 e = qui(f.da), u = qui(f.a), d = norma(u - e) > 1e-4 ? unita(u - e) : v_.r;
        const double lungo = std::max(0.02, norma(u - e)), Rt = std::sqrt(static_cast<double>(f.ceduta) / lungo / (PI * 3.8e5));
        if (!f.striscio) a.asta(e, u, std::min(0.10, Rt), 0.40, a.caldo, 2.4);          // la carne che si è aperta per un istante
        const double t0 = std::min(0.5, 0.06 * n++);
        traccia(e - d * 0.42, e, t0, t0 + 0.15, 1), traccia(e, e, t0 + 0.15, t0 + 0.15, 5), traccia(e, u, t0 + 0.15, t0 + 0.40, 0);
        if (f.passa) traccia(u, u + d * 0.28, t0 + 0.40, t0 + 0.50, 1);
        else traccia(u, u, t0 + 0.40, t0 + 0.40, 3);
    }
    (void)x;
}

// Il cavallo in piedi, di fianco: lo scheletro, i vasi, gli organi
void SezioneX::bestia(Strato& a, const Radiografia::Corpo& c) {
    const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    auto preso = [&](std::size_t i) { return std::any_of(c.ferite.begin(), c.ferite.end(), [&](const Lesione& f) { return f.presi >> i & 1; }); };
    const auto& tutti = organi_bestia();
    auto rotto = [&](Membro m, int lato) { for (std::size_t i = 0; i < tutti.size(); ++i) if (tutti[i].membro == m && tutti[i].lato == lato && tutti[i].tessuto == Tessuto::osso && preso(i)) return true; return false; };
    for (const auto& f : corpo_bestia())
        if (f.membro == Membro::collo) a.asta({0.58, 0, 1.30}, {1.02, 0, 1.70}, 0.17, 0.5, a.ombra, 1.2);
        else if (f.membro == Membro::testa) a.asta({1.00, 0, 1.75}, {1.40, 0, 1.40}, 0.095, 0.5, a.ombra, 1.2);
        else a.uovo(f.c, X * f.r.x, Y * f.r.y, Z * f.r.z, f.lungo, 0, 1.8, a.ombra);
    for (std::size_t i = 0; i < tutti.size(); ++i) {       // gli organi e i vasi
        const Viscere& g = tutti[i];
        const bool si = preso(i), art = g.tessuto == Tessuto::arteria, ven = g.tessuto == Tessuto::vena;
        if (g.tessuto == Tessuto::osso || g.tessuto == Tessuto::midollo || g.tessuto == Tessuto::guscio) continue;
        if (g.membro == Membro::collo) a.asta({0.56, g.c.y, 1.26}, {1.00, g.c.y, 1.62}, 0.011, 0.8, si ? a.caldo : art ? a.rosso : a.blu);
        else a.uovo(g.c, X * g.r.x, Y * g.r.y, Z * g.r.z, false, art || ven ? 1 : 2, si ? 0.95 : art || ven ? 0.8 : 0.45, si ? a.caldo : art ? a.rosso : ven ? a.blu : a.viscere);
    }
    auto osso = [&](V3 p, V3 q, double r, bool si) { a.asta(p, q, r, si ? 1.0 : 0.85, si ? a.caldo : a.osso), a.asta(p, p, 1.7 * r, 0.9, si ? a.caldo : a.osso), a.asta(q, q, 1.6 * r, 0.9, si ? a.caldo : a.osso); };
    auto schiena = [](double u) { return u < 0.24 ? mix(V3{1.00, 0, 1.70}, V3{0.60, 0, 1.36}, u / 0.24) - V3{0, 0, 0.05 * std::sin(PI * u / 0.24)} : u < 0.86 ? V3{misto(0.60, -0.72, (u - 0.24) / 0.62), 0, 1.40 + 0.035 * std::sin(PI * (u - 0.24) / 0.62)} : mix(V3{-0.72, 0, 1.40}, V3{-0.95, 0, 1.12}, (u - 0.86) / 0.14); };
    bool collo = false, dorso = false, cranio = false;
    for (std::size_t i = 0; i < tutti.size(); ++i) if (preso(i)) collo |= tutti[i].tessuto == Tessuto::midollo && tutti[i].membro == Membro::collo, dorso |= tutti[i].tessuto == Tessuto::midollo && tutti[i].membro == Membro::torace, cranio |= tutti[i].tessuto == Tessuto::guscio;
    for (int k = 0; k < 46; ++k) {                         // le vertebre, dal collo alla coda
        const double u = (k + 0.5) / 46;
        const V3 p = schiena(u), q = schiena(u + 0.013);
        const bool si = u < 0.24 ? collo : u < 0.86 && dorso;
        a.asta(p, q, u < 0.24 ? 0.030 : u < 0.86 ? 0.024 : 0.012, si ? 0.95 : 0.85, si ? a.caldo : a.osso);
        if (u > 0.22 && u < 0.84) a.asta(p, p + V3{-0.02, 0, u < 0.40 ? 0.13 : 0.075}, 0.008, 0.6, a.osso);
    }
    for (int l : {1, -1}) {
        for (int k = 0; k < 16; ++k) {                     // sedici costole, dalla schiena allo sterno
            const double x = 0.48 - 0.058 * k, giu = k < 8 ? 0.83 + 0.008 * k : 0.90 + 0.022 * (k - 8), largo = 0.17 + 0.07 * std::sin(PI * std::min(1.0, (k + 1) / 11.0));
            V3 prima;
            for (int j = 0; j <= 10; ++j) {
                const double g = PI * j / 10.0, z = misto(1.39, giu, 0.5 - 0.5 * std::cos(g));
                const V3 q{x - 0.10 * j / 10.0, l * largo * std::sin(g * 0.86 + 0.12), z};
                if (j) a.asta(prima, q, 0.0085, punto(mix(prima, q, 0.5), v_.f) > punto(V3{x, 0, 1.1}, v_.f) ? 0.60 : 0.32, a.osso);
                prima = q;
            }
        }
        const double y = 0.16 * l;
        const bool sp = rotto(Membro::braccio, l > 0 ? 2 : 4), sd = rotto(Membro::gamba, l > 0 ? 2 : 4), fe = rotto(Membro::coscia, l > 0 ? 1 : 3), st = rotto(Membro::gamba, l > 0 ? 1 : 3);
        a.asta({0.42, y, 1.38}, {0.58, y, 1.10}, 0.034, sp ? 0.9 : 0.6, sp ? a.caldo : a.osso);        // la scapola
        osso({0.58, y, 1.08}, {0.44, y, 0.90}, 0.026, sp), osso({0.45, y, 0.86}, {0.51, y, 0.52}, 0.022, sd), osso({0.51, y, 0.47}, {0.51, y, 0.20}, 0.017, sd), osso({0.52, y, 0.16}, {0.55, y, 0.07}, 0.018, false);
        a.uovo({0.565, y, 0.04}, X * 0.06, Y * 0.05, Z * 0.04, false, 1, 0.7, a.osso);
        a.asta({-0.52, y * 0.8, 1.36}, {-0.80, y * 0.8, 1.22}, 0.034, 0.7, a.osso);                     // il bacino
        osso({-0.68, y, 1.20}, {-0.54, y, 0.92}, 0.028, fe), osso({-0.55, y, 0.88}, {-0.72, y, 0.58}, 0.022, st), osso({-0.72, y, 0.52}, {-0.66, y, 0.20}, 0.018, st), osso({-0.65, y, 0.16}, {-0.60, y, 0.07}, 0.018, false);
        a.asta({-0.72, y, 0.56}, {-0.78, y, 0.63}, 0.014, 0.7, a.osso), a.uovo({-0.585, y, 0.04}, X * 0.06, Y * 0.05, Z * 0.04, false, 1, 0.7, a.osso);
    }
    auto& t = cranio ? a.caldo : a.osso;                   // il cranio lungo, la mandibola, i denti
    a.uovo({1.04, 0, 1.74}, V3{0.10, 0, -0.03}, Y * 0.075, V3{0.02, 0, 0.075}, false, 2, 0.85, t), a.asta({1.08, 0, 1.72}, {1.37, 0, 1.46}, 0.045, 0.75, t), a.asta({1.03, 0, 1.64}, {1.33, 0, 1.41}, 0.020, 0.75, t);
    a.scava({1.12, 0.04, 1.70}, X * 0.026, Y * 0.02, Z * 0.024, a.osso);
    for (int k = 0; k < 9; ++k) { const V3 p = mix(V3{1.14, 0, 1.60}, V3{1.38, 0, 1.40}, k / 8.0); a.asta(p, p + V3{0.014, 0, 0.022}, 0.007, 1.0, a.osso); }
    int n = 0;
    for (const auto& f : c.ferite) {
        const V3 d = norma(f.a - f.da) > 1e-4 ? unita(f.a - f.da) : v_.r;
        const double Rt = std::sqrt(static_cast<double>(f.ceduta) / std::max(0.02, norma(f.a - f.da)) / (PI * 3.8e5)), t0 = std::min(0.5, 0.06 * n++);
        a.asta(f.da, f.a, std::min(0.12, Rt), 0.40, a.caldo, 2.4);
        traccia(f.da - d * 0.9, f.da, t0, t0 + 0.15, 1), traccia(f.da, f.da, t0 + 0.15, t0 + 0.15, 5), traccia(f.da, f.a, t0 + 0.15, t0 + 0.40, 0);
        if (f.passa) traccia(f.a, f.a + d * 0.6, t0 + 0.40, t0 + 0.50, 1); else traccia(f.a, f.a, t0 + 0.40, t0 + 0.40, 3);
    }
}

std::vector<std::string> SezioneX::righe(const Radiografia& x, int corpo) {
    std::vector<std::string> r;
    if (corpo < 0) {
        for (const auto& c : x.corpi) r.push_back(c.chi + (c.morto ? ": morto, " + c.causa : c.ferite.size() == 1 ? ": una ferita" : ": " + std::to_string(c.ferite.size()) + " ferite"));
        for (const auto& p : x.pezzi) {
            if (p.carne) continue;
            const char* come = p.sorte == Sorte::conficca ? ", il colpo resta lì" : p.sorte == Sorte::rimbalza ? ", di rimbalzo" : "";
            r.push_back(p.nome + (p.volte > 1 ? ", " + std::to_string(p.volte) + " volte" : "") + come + (p.J >= 1 ? corto("   %.0f J", p.J) : ""));
        }
        return r;
    }
    const auto& c = x.corpi[S(corpo)];
    const bool animale = c.posto < -1;
    const auto& tutti = animale ? organi_bestia() : organi();
    auto grave = [&](std::size_t i) {
        switch (tutti[i].tessuto) {
            case Tessuto::cervello: return 9; case Tessuto::cuore: return 10; case Tessuto::midollo: return 8; case Tessuto::arteria: return 7; case Tessuto::pieno: return 6; case Tessuto::polmone: return 6;
            case Tessuto::cavo: return 4; case Tessuto::vena: return 4; case Tessuto::aria: return 5; case Tessuto::occhio: return 5; case Tessuto::nervo: return 3; case Tessuto::guscio: return 5; default: return 3;
        }
    };
    std::vector<std::pair<int, std::string>> voci;         // la peggiore in cima
    for (const auto& f : c.ferite) {
        std::vector<std::size_t> q;
        for (std::size_t i = 0; i < tutti.size(); ++i) if (f.presi >> i & 1) q.push_back(i);
        std::stable_sort(q.begin(), q.end(), [&](std::size_t a, std::size_t b) { return grave(a) > grave(b); });
        std::string s;
        std::vector<std::string> detti;
        for (std::size_t i : q) {
            Trafitto t;
            t.peggio = static_cast<int>(i);
            const std::string n = animale ? tutti[i].nome : racconta(t, f.membro, f.lato);
            if (detti.size() < 3 && std::find(detti.begin(), detti.end(), n) == detti.end()) detti.push_back(n), s += (s.empty() ? "" : ", ") + n;
        }
        if (s.empty() && animale) s = f.membro == Membro::gamba ? "una zampa, di carne" : f.membro == Membro::collo ? "il collo, di carne" : f.membro == Membro::testa ? "il muso" : "il tronco, di carne";
        if (s.empty()) {
            static const char* const DOVE[]{"", "la testa", "il collo", "il torace", "l'addome", "il braccio", "l'avambraccio", "la mano", "la coscia", "la gamba", "il piede"};
            static const char* const LATO[][2]{{" sinistro", " destro"}, {" sinistra", " destra"}};
            const auto m = static_cast<std::size_t>(f.membro);
            s = std::string(DOVE[m]) + (f.membro >= Membro::braccio ? LATO[f.membro == Membro::mano || f.membro == Membro::coscia || f.membro == Membro::gamba][f.lato < 0] : "") + (f.striscio ? ", di striscio" : ", solo muscolo");
        }
        voci.push_back({q.empty() ? 0 : grave(q.front()), s + (f.ceduta >= 1 ? corto("   %.0f J", static_cast<double>(f.ceduta)) : "")});
    }
    std::stable_sort(voci.begin(), voci.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (auto& v : voci) r.push_back(std::move(v.second));
    return r;
}

void SezioneX::disegna(Tela& t, Rettangolo r, const Radiografia& x, const Sagoma* s, const Tavolozza& pagina, Quanto quanto, double eta, int chi) {
    if (quanto == Quanto::niente || r.w < 40 || r.h < 60) return;
    if (x.che == Radiografia::Che::uomo || x.che == Radiografia::Che::bestia) chi = 0;
    if (chi >= 0 && (quanto != Quanto::tutto || S(chi) >= x.corpi.size())) return;
    if (chi < 0 && !s) return;
    const bool rifai = pronta_.larghezza() != r.w || pronta_.altezza() != r.h || t_ != x.t || colpi_ != x.colpi || morti_ != std::count_if(x.corpi.begin(), x.corpi.end(), [](const Radiografia::Corpo& c) { return c.morto; }) || quale_ != chi || chi_ != x.numero;
    if (rifai) {
        t_ = x.t, colpi_ = x.colpi, quale_ = chi, chi_ = x.numero, morti_ = std::count_if(x.corpi.begin(), x.corpi.end(), [](const Radiografia::Corpo& c) { return c.morto; }), pronta_ = Tela(r.w, r.h), segni_.clear();
        const auto dette = righe(x, chi);
        const int n = std::min(chi < 0 ? 3 : 4, static_cast<int>(dette.size())) + (chi >= 0 && x.corpi[S(chi)].morto ? 1 : 0), H = r.h - TITOLO - 4 - n * RIGA;
        // dove si guarda
        V3 lungo{1, 0, 0}, basso{1e9, 1e9, 1e9}, alto = basso * -1.0;
        auto prendi = [&](V3 p) { basso = {std::min(basso.x, p.x), std::min(basso.y, p.y), std::min(basso.z, p.z)}, alto = {std::max(alto.x, p.x), std::max(alto.y, p.y), std::max(alto.z, p.z)}; };
        if (chi < 0) {
            V3 d;
            for (const auto& w : x.vie) if (!w.tratti.empty()) d += unita(w.tratti.back().a - w.tratti.front().da + V3{1e-6, 0, 0});
            if (norma(d) > 0.1) lungo = unita(d);
        } else {
            V3 d;
            const auto& c = x.corpi[S(chi)];
            for (const auto& f : c.ferite)
                for (const auto& o : c.membri)
                    if (o.membro == f.membro && o.lato == f.lato) { const V3 v = f.a - f.da; d += unita(o.dove.ax * v.x + o.dove.ay * (v.y * (o.membro >= Membro::braccio && o.lato < 0 ? -1 : 1)) + o.dove.az * v.z + V3{1e-6, 0, 0}); }
            if (norma(d) > 0.1) lungo = unita(d);
        }
        if (x.che == Radiografia::Che::bestia) lungo = {1, 0, 0};        // un cavallo si guarda di fianco
        guarda(lungo, x.che == Radiografia::Che::mezzo ? 0.62 : 0.28);
        auto piano = [&](V3 p) { prendi({punto(p, v_.r), punto(p, v_.u), punto(p, v_.f)}); };
        double minimo = 0;
        if (chi < 0) {
            for (const auto& w : x.vie) for (const auto& q : w.tratti) if (q.parte >= 0) piano(q.da), piano(q.a);
            minimo = x.che == Radiografia::Che::mezzo ? 3.4 : 4.6;
        } else if (x.che == Radiografia::Che::bestia) piano({1.42, 0, 1.3}), piano({-0.98, 0, 1.0}), piano({0.9, 0, 1.92}), piano({0.5, 0.2, 0}), piano({-0.6, -0.2, 0});
        else
            for (const auto& o : x.corpi[S(chi)].membri) for (double k : {1.0, -1.0}) piano(o.dove.c + o.dove.az * (k * o.dove.semi.z)), piano(o.dove.c + v_.r * (k * 0.08)), piano(o.dove.c + v_.u * (k * 0.10));
        const V3 m = (basso + alto) * 0.5;
        const double lx = std::max(minimo, (alto.x - basso.x) * (chi < 0 ? 1.5 : 1.08)), ly = std::max(minimo * 0.62, (alto.y - basso.y) * (chi < 0 ? 1.6 : 1.06));
        v_.c = v_.r * m.x + v_.u * m.y + v_.f * m.z, v_.s = std::min(r.w / lx, H / ly), v_.x = 0.5 * r.w, v_.y = 0.5 * H;
        Strato a(r.w, H, v_);
        if (chi < 0) macchina(a, x, *s);
        else if (x.che == Radiografia::Che::bestia) bestia(a, x.corpi[0]);
        else corpo(a, x.corpi[S(chi)], x);
        pronta_.riempi(OMBRA.in(1)), a.stampa(pronta_, TITOLO);
        for (auto& q : segni_) q.y0 += TITOLO, q.y1 += TITOLO;
        // le parole
        const std::string titolo = chi < 0 ? x.nome : x.corpi[S(chi)].chi, colpi = x.colpi == 1 ? "un colpo" : std::to_string(x.colpi) + " colpi";
        auto stretto = [&](const Carattere& f, std::string q, int largo) {
            if (f.misura(q) <= largo) return q;
            while (!q.empty() && f.misura(q + "…") > largo) { do q.pop_back(); while (!q.empty() && (static_cast<unsigned char>(q.back()) & 0xC0) == 0x80); if (!q.empty() && static_cast<unsigned char>(q.back()) >= 0xC0) q.pop_back(); }
            return q + "…";
        };
        pronta_.rettangolo_pieno(0, 0, r.w, TITOLO, OMBRA.in(8)), pronta_.linea_orizzontale(0, r.w - 1, TITOLO - 1, OMBRA.in(26));
        const int dx = chi < 0 ? piccolo_.misura(colpi) + 10 : 6;
        medio_.disegna(pronta_, 5, 2, stretto(medio_, titolo, r.w - 8 - dx), OSSO.in(29));
        if (chi < 0) piccolo_.disegna(pronta_, r.w - 5, 4, colpi, OMBRA.in(50), Allinea::destra);
        int y = r.h - 3 - n * RIGA;
        if (n) pronta_.linea_orizzontale(0, r.w - 1, y - 2, OMBRA.in(20));
        if (chi >= 0 && x.corpi[S(chi)].morto) piccolo_.disegna(pronta_, 5, y, stretto(piccolo_, (x.corpi[S(chi)].dopo > 60 ? "morto dopo " + corto("%.0f minuti: ", std::ceil(x.corpi[S(chi)].dopo / 60)) : x.corpi[S(chi)].dopo > 3 ? "morto dopo " + corto("%.0f secondi: ", x.corpi[S(chi)].dopo) : std::string("morto: ")) + x.corpi[S(chi)].causa, r.w - 10), CALDO.in(26)), y += RIGA;
        for (int i = 0; y < r.h - 6 && i < static_cast<int>(dette.size()); ++i, y += RIGA) piccolo_.disegna(pronta_, 5, y, stretto(piccolo_, dette[S(i)], r.w - 10), i ? OSSO.in(22) : OSSO.in(29));
        pronta_.cornice(0, 0, r.w, r.h, OMBRA.in(30));
    }
    std::array<std::uint8_t, 768> pg{};
    for (int i = 0; i < 256; ++i) { const auto c = pagina.rgb(i); for (std::size_t k = 0; k < 3; ++k) pg[S(3 * i) + k] = c[k]; }
    if (!riporto_ || (rifai && pg != per_)) riporto_ = std::make_unique<Riporto>(mia_, pagina), per_ = pg;
    static thread_local Tela q(8, 8);
    q = pronta_;
    // i colpi, che corrono la loro strada davanti a chi guarda
    const int y0 = TITOLO, y1 = r.h - 3 - RIGA * std::min(5, static_cast<int>(righe(x, chi).size()));
    q.imposta_ritaglio({1, y0, r.w - 2, std::max(10, y1 - y0 + RIGA)});
    const double k = std::clamp(eta / 0.55, 0.0, 1.0);
    auto croce = [&](int X, int Y, std::uint8_t c, int come) {
        if (come == 5) for (int i = 0; i < 12; ++i) q.pixel(X + static_cast<int>(std::lround(3 * std::cos(i * PI / 6))), Y + static_cast<int>(std::lround(3 * std::sin(i * PI / 6))), c);
        if (come == 3) q.rettangolo_pieno(X - 1, Y - 1, 3, 3, c), q.pixel(X, Y, OSSO.in(31));
        if (come == 4) for (int i = -3; i <= 3; ++i) q.pixel(X + i, Y, c), q.pixel(X, Y + i, c);
    };
    for (int giro = 0; giro < 2; ++giro)
        for (const auto& g : segni_) {
            const double da = static_cast<double>(g.da), fine = static_cast<double>(g.a);
            if (k < da) continue;
            const double f = fine > da ? std::clamp((k - da) / (fine - da), 0.0, 1.0) : 1.0;
            const int X0 = static_cast<int>(std::lround(g.x0)), Y0 = static_cast<int>(std::lround(g.y0)), X1 = static_cast<int>(std::lround(misto(static_cast<double>(g.x0), static_cast<double>(g.x1), f))), Y1 = static_cast<int>(std::lround(misto(static_cast<double>(g.y0), static_cast<double>(g.y1), f)));
            if (std::max(std::abs(X0), std::abs(X1)) > 4000 || std::max(std::abs(Y0), std::abs(Y1)) > 4000) continue;
            if (g.come >= 3) { if (giro) croce(X0, Y0, g.come == 5 ? OSSO.in(31) : CALDO.in(30), g.come); continue; }
            if (giro == 0) {       // un orlo scuro, perché si legga anche sul chiaro
                if (g.come == 0) for (int o : {-1, 1}) q.linea(X0 + o, Y0, X1 + o, Y1, OMBRA.in(0)), q.linea(X0, Y0 + o, X1, Y1 + o, OMBRA.in(0));
                continue;
            }
            if (g.come == 1) {     // fuori dal bersaglio, a tratti
                const int n = std::max(std::abs(X1 - X0), std::abs(Y1 - Y0));
                for (int i = 0; i <= n; ++i) if (i % 5 < 3) q.pixel(X0 + (X1 - X0) * i / std::max(1, n), Y0 + (Y1 - Y0) * i / std::max(1, n), CALDO.in(24));
            } else q.linea(X0, Y0, X1, Y1, g.come == 2 ? CALDO.in(18) : CALDO.in(31));
        }
    q.togli_ritaglio();
    riporto_->applica(q);
    for (int y = 0; y < r.h; ++y)
        for (int X = 0; X < r.w; ++X) t.pixel(r.x + X, r.y + y, q.riga(y)[X]);
}

}  // namespace kots
