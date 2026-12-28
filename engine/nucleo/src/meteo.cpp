#include "nucleo/meteo.hpp"
#include "nucleo/rilievo.hpp"

#include <algorithm>

#include "nucleo/rumore.hpp"

namespace kots {

namespace {
constexpr double MAGLIA = 1500;                  // m: al più un cumulo per maglia
}

// La nube di una maglia, se c'è, in coordinate che camminano col vento. Chi vola, chi cerca e chi disegna la chiede di continuo: si ricorda
static const Cumulo& in_maglia(const Meteo& m, int i, int j) {
    struct Ricordo { int i = 0, j = 0; std::uint32_t seme = 0; double ora = -1, nubi = -1, base = -1; Cumulo c; };
    static thread_local std::vector<Ricordo> ricordi(2048);
    Ricordo& r = ricordi[static_cast<std::size_t>((j & 31) * 64 + (i & 63))];
    if (r.i == i && r.j == j && r.seme == m.seme && r.ora == m.ora && r.nubi == m.nubi && r.base == m.base) return r.c;
    r = {i, j, m.seme, m.ora, m.nubi, m.base, {}};
    Cumulo& c = r.c;
    const std::uint32_t seme = m.seme;
    // si raggruppano: dove l'aria sale ce ne sono molti, attorno il cielo è vuoto
    const double folto = nuvole(i * 0.23 + 3, j * 0.23 + 7, seme * 13u + 5u, 2), quanti = std::min(0.96, m.nubi / 0.40);
    if (grana(i, j, seme * 7u + 1u) > quanti * std::clamp(0.2 + 3.2 * (folto - 0.30), 0.0, 1.5)) return c;
    const double vita = 0.55 + 0.45 * std::sin(2 * PI * (m.ora / (0.55 + 0.5 * grana(i, j, seme + 11u)) + grana(i, j, seme + 12u)));   // crescono e si sciolgono in mezz'ora, un'ora
    const double mole = (0.55 + 0.75 * grana(i, j, seme + 13u)) * (0.45 + 0.55 * vita) * (0.75 + 0.6 * std::min(0.6, m.nubi));
    if (mole < 0.32) return c;
    c.seme = static_cast<std::uint32_t>(grana(i, j, seme + 14u) * 65535) * 31u + static_cast<std::uint32_t>(i * 7 + j);
    c.r = 470 * mole, c.h = c.r * (0.10 + 0.95 * std::pow(grana(i, j, seme + 15u), 1.6)) * (0.6 + 0.6 * vita);
    c.pos = {(i + 0.25 + 0.5 * grana(i, j, seme + 16u)) * MAGLIA, (j + 0.25 + 0.5 * grana(i, j, seme + 17u)) * MAGLIA, m.base + 120 * (grana(i, j, seme + 18u) - 0.5)};
    // un cerchio di lobi larghi sulla base, il cuore, e due torri di lobi che si compenetrano: ognuna sale quanto la nube ha vita
    auto g = [&](int k, std::uint32_t s) { return grana(k, static_cast<int>(c.seme & 0xffff), s); };
    auto lobo = [&](V3 d, double a) { c.lobi[static_cast<std::size_t>(c.quanti++)] = {c.pos + d, a}, c.h = std::max(c.h, d.z + a); };
    const double su = c.h / c.r;
    c.h = 0;
    for (int k = 0; k < 6; ++k) {
        const double f = 2 * PI * (k + 0.6 * g(k, 1)) / 6, d = c.r * (0.34 + 0.34 * g(k, 2)), a = c.r * (0.30 + 0.20 * g(k, 3));
        lobo({d * std::cos(f), d * std::sin(f), 0.42 * a}, a);
    }
    lobo({0, 0, 0.26 * c.r}, 0.58 * c.r);
    for (int k = 0; k < 2; ++k) {
        const double f = 2 * PI * (g(k, 4) + 0.5 * k), d = c.r * (0.14 + 0.30 * g(k, 5)), alta = su * (k ? 0.35 + 0.5 * g(k, 6) : 1.0);
        double z = 0.30 * c.r;
        for (int n = 0; n < 3; ++n) {
            const double a = c.r * (0.46 - 0.07 * n) * (0.80 + 0.35 * g(3 * k + n, 7)), w = 0.30 * c.r * n;
            z += (n ? 0.30 : 0.10) * c.r * alta;
            lobo({d * std::cos(f) + w * (g(3 * k + n, 8) - 0.5), d * std::sin(f) + w * (g(3 * k + n, 9) - 0.5), z}, a);
        }
    }
    return c;
}

// Sopra i monti l'aria che sale parte da più in alto, e la base delle nubi si alza con lei: nessun cumulo posa sui prati [S]
static constexpr double STACCO = 320;
static double sollevata(double x, double y, double base) {
    const Rilievo& r = Rilievo::piave();
    if (r.attorno(x, y, 1500) + STACCO < base) return 0;
    double media = 0.2 * r.quota(x, y);
    for (int k = 0; k < 8; ++k) media += 0.1 * r.quota(x + 1100 * std::cos(k * PI / 4), y + 1100 * std::sin(k * PI / 4));
    return std::max(0.0, media + STACCO - base);
}
static double tetto(V3 p, double base) { return std::max(base, Rilievo::piave().attorno(p.x, p.y, 2500) + STACCO) + 1300; }      // più su di così un cumulo non arriva

void Meteo::presso(V3 p, double r, std::vector<Cumulo>& q) const {
    q.clear();
    if (!cumuli || coperto() || nubi < 0.03) return;
    const double x0 = p.x - deriva.x, y0 = p.y - deriva.y, R = r + 700;
    const V3 d{deriva.x, deriva.y, 0};
    for (int j = static_cast<int>(std::floor((y0 - R) / MAGLIA)); j <= static_cast<int>(std::floor((y0 + R) / MAGLIA)); ++j)
        for (int i = static_cast<int>(std::floor((x0 - R) / MAGLIA)); i <= static_cast<int>(std::floor((x0 + R) / MAGLIA)); ++i) {
            const Cumulo& c = in_maglia(*this, i, j);
            if (!c.quanti || std::hypot(c.pos.x - x0, c.pos.y - y0) > r + c.r * 1.6) continue;
            const V3 su = d + V3{0, 0, sollevata(c.pos.x + deriva.x, c.pos.y + deriva.y, c.pos.z)};
            q.push_back(c), q.back().pos += su;
            for (auto& l : q.back().lobi) l.c += su;
        }
}

bool Meteo::dentro_nube(V3 p) const {
    if (dentro_nube(p.z)) return true;
    if (p.z > base) for (int k = 0; k < quante_celle; ++k) if (torre(k).dentro(p)) return true;
    if (!cumuli || coperto() || p.z < base - 80 || p.z > tetto(p, base)) return false;
    static thread_local std::vector<Cumulo> q;
    presso(p, 10, q);
    for (const auto& c : q) if (p.z > c.pos.z && c.dentro(p)) return true;
    return false;
}

const Cumulo& Meteo::torre(int quale) const {
    struct Ricordo { V3 pos; double forza = -1, base = 0; std::uint32_t seme = 0; Cumulo n; };
    static thread_local std::array<Ricordo, 6> ricordi;
    const Cella& c = celle[static_cast<std::size_t>(quale)];
    Ricordo& r = ricordi[static_cast<std::size_t>(quale)];
    if (r.forza == c.forza && r.seme == seme && r.base == base && r.pos.x == c.pos.x && r.pos.y == c.pos.y) return r.n;
    r = {c.pos, c.forza, base, seme, {}};
    Cumulo& n = r.n;
    if (c.forza < 0.12) return n;
    // torri di cavolfiori di altezze diverse, e in cima l'incudine che il vento in quota stira [S]
    const std::uint32_t s = static_cast<std::uint32_t>(quale) + seme * 7u;
    const double alta = 2400 + 5200 * c.forza, R = c.raggio * 0.66;
    const V3 w = vento_a(6000), via = std::hypot(w.x, w.y) > 0.5 ? unita(V3{w.x, w.y, 0}) : V3{1, 0, 0};
    auto g = [&](int k, std::uint32_t q) { return grana(k, static_cast<int>(s & 0xffff), q); };
    n.pos = {c.pos.x, c.pos.y, base}, n.r = R, n.h = alta, n.seme = s * 977u;
    auto lobo = [&](V3 d, double a, double piatto = 1) { n.lobi[static_cast<std::size_t>(n.quanti++)] = {n.pos + d, a, piatto}; };
    for (int k = 0; k < 7; ++k) {                              // i fianchi: nubi che salgono attorno
        const double f = 2 * PI * (k + 0.7 * g(k, 1)) / 7, d = R * (0.50 + 0.22 * g(k, 2)), a = R * (0.24 + 0.17 * g(k, 3));
        lobo({d * std::cos(f), d * std::sin(f), a * (0.35 + 1.1 * g(k, 4))}, a);
    }
    lobo({0, 0, 0.25 * R}, 0.62 * R);
    for (int k = 0; k < 5; ++k) {                              // il tronco pende un poco nel verso del vento
        const double su = (k + 1) / 5.5, f = 2 * PI * g(k, 5), e = 0.16 * R;
        lobo(via * (0.30 * R * su * su) + V3{e * std::cos(f), e * std::sin(f), alta * su}, R * (0.50 - 0.13 * su + 0.10 * g(k, 6)));
    }
    if (c.forza > 0.45) {
        const double e = liscio(0.45, 0.9, c.forza);
        lobo(via * (0.55 * R) + V3{0, 0, alta * 0.95}, R * (0.75 + 0.45 * e), 3.6);
        lobo(via * (1.25 * R) + V3{0.2 * R * (g(1, 7) - 0.5), 0.3 * R * (g(2, 7) - 0.5), alta * 0.97}, R * (0.5 + 0.5 * e), 5.0);
    }
    return n;
}

double Meteo::rovescio(V3 p) const {
    double m = 0;
    for (int k = 0; k < quante_celle; ++k) {
        const Cella& c = celle[static_cast<std::size_t>(k)];
        m = std::max(m, c.forza * liscio(1.0, 0.45, std::hypot(p.x - c.pos.x, p.y - c.pos.y) / c.raggio));
    }
    return m;
}
double Meteo::pioggia_a(V3 p) const {
    if (coperto() && p.z > base) return 0;
    const double r = quante_celle ? rovescio(p) : 0.0;
    return pioggia + (p.z < base + 2500 ? 38 * r * r : 0.0);
}

V3 Meteo::bolla(V3 p) const {
    double su = 0;
    if (termica > 0.05 && p.z < zi * 1.1 && p.z > 0) {
        const double z = std::clamp(p.z / zi, 0.0, 1.0), forma = std::cbrt(z) * (1 - 0.85 * z) * 1.9;    // il profilo delle termiche: niente a terra, il massimo a un terzo
        static thread_local std::vector<Cumulo> q;
        presso(p, 900, q);
        su = -0.18 * termica * forma;
        for (const auto& c : q) {
            const double d = std::hypot(p.x - c.pos.x, p.y - c.pos.y) / (0.75 * c.r);
            su += 1.7 * termica * forma * std::exp(-d * d);
        }
    }
    if (quante_celle)                            // sotto la pioggia l'aria cade, e davanti alla cella sale
        for (int k = 0; k < quante_celle; ++k) {
            const Cella& c = celle[static_cast<std::size_t>(k)];
            const double d = std::hypot(p.x - c.pos.x, p.y - c.pos.y) / c.raggio;
            if (d < 1.6) su += c.forza * liscio(20, 700, p.z) * (4.5 * std::exp(-std::pow((d - 0.95) / 0.25, 2)) - 6.5 * std::exp(-std::pow(d / 0.6, 2)));
        }
    return {0, 0, su};
}

double Meteo::nube_fra(V3 a, V3 b, double basta) const {
    const V3 d = b - a;
    const double l = norma(d), zb = std::min(a.z, b.z), zh = std::max(a.z, b.z);
    if (l < 1) return 0;
    const V3 u = d * (1 / l);
    double q = 0;
    if (zh > base) for (int k = 0; k < quante_celle && q < basta; ++k) q += torre(k).corda(a, u, l);
    if (cumuli && !coperto() && q < basta && zh > base - 60 && zb < std::max({tetto(a, base), tetto(b, base), tetto((a + b) * 0.5, base)})) {
        static thread_local std::vector<Cumulo> vicini;
        presso((a + b) * 0.5, 0.5 * l + 10, vicini);
        for (const auto& c : vicini) if ((q += c.corda(a, u, l)) >= basta) break;
    }
    return q;
}

double Meteo::velo(V3 a, V3 b) const {
    const V3 d = b - a;
    const double l = norma(d);
    if (l < 1) return 0;
    if (Rilievo::piave().nasconde(a, b)) return 9;                    // un crinale nasconde meglio di qualunque nube
    const double zb = std::min(a.z, b.z), zh = std::max(a.z, b.z), alto = std::max(1.0, zh - zb);
    auto strato = [&](double da, double fino) { return fino <= da ? 0.0 : zh - zb < 1 ? (zb >= da && zb <= fino ? l : 0.0) : l * std::max(0.0, std::min(zh, fino) - std::max(zb, da)) / alto; };
    const double nebbia = nebbia_cima > 0 ? strato(0, nebbia_cima) : 0.0, nube = coperto() ? strato(base, cima()) : 0.0;
    double v = std::max(0.0, l - nebbia - nube) / visibile_fra(zb, zh) + nebbia / nebbia_vis + nube / 60;
    if (quante_celle && zb < base) v += strato(0, base) / 4000 * rovescio((a + b) * 0.5);      // la cortina di pioggia, sotto la base
    if (v < 1) v += nube_fra(a, b) / 60;
    return v;
}

}  // namespace kots
