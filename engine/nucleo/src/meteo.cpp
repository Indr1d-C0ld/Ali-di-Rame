#include "nucleo/meteo.hpp"
#include "nucleo/rilievo.hpp"

#include <algorithm>

#include "nucleo/rumore.hpp"

namespace kots {

namespace {
constexpr double MAGLIA = 1500;                  // m: al più un cumulo per maglia
}

namespace {
using Specie = Cumulo::Specie;
// La forma. Ogni specie ha la sua ricetta, ogni nube i suoi numeri: quanti mucchi, dove, quanto larghi. `su`: 0–1, quanto è cresciuta in alto; `w`: il verso del vento
void forma(Cumulo& c, double su, V3 w) {
    const auto g = [&](int k, std::uint32_t s) { return grana(k, static_cast<int>(c.seme & 0xffff), s + (c.seme >> 16)); };
    double alta = 0;
    auto lobo = [&](V3 d, double a, double piatto = 1) {
        if (c.quanti >= Cumulo::LOBI) return;
        c.lobi[static_cast<std::size_t>(c.quanti++)] = {c.pos + d, a, piatto}, alta = std::max(alta, d.z + a / piatto);
    };
    const double r = c.r, storta = 2 * PI * g(0, 21), largo = 0.62 + 0.38 * g(0, 22);          // in pianta non è mai un cerchio
    const V3 lato{-w.y, w.x, 0}, lungo{std::cos(storta), std::sin(storta), 0}, corto{-lungo.y, lungo.x, 0};
    auto pianta = [&](double f, double d) { return lungo * (d * std::cos(f)) + corto * (d * largo * std::sin(f)); };
    // una torre: mucchi uno sull'altro, che il vento in quota piega
    auto torre = [&](int k, V3 piede, double fino, double grosso, int quanti) {
        double z = 0.30 * r;
        V3 q = piede;
        for (int n = 0; n < quanti; ++n) {
            const double t = quanti > 1 ? static_cast<double>(n) / (quanti - 1) : 1.0, a = grosso * (1 - (0.10 + 0.34 * g(k, 33)) * t) * (0.78 + 0.44 * g(8 * k + n, 31));
            z = std::max(0.30 * r, 0.30 * r + (fino - 0.30 * r - a) * std::pow(t, 0.9));
            const V3 pende = w * (0.22 * fino * t * t);
            lobo(q + pende + pianta(2 * PI * g(8 * k + n, 32), 0.22 * grosso * t) + V3{0, 0, z}, a);
        }
    };
    switch (c.specie) {
        case Specie::straccio: {       // un brandello tirato dal vento
            const int n = 3 + static_cast<int>(4.99 * g(0, 1));
            lobo({0, 0, 0.26 * r}, 0.42 * r, 1.2 + 0.6 * g(0, 2));
            for (int k = 0; k < n; ++k) {
                const double t = (k + 0.3 + 0.4 * g(k, 3)) / n - 0.5;
                lobo(w * (1.7 * r * t) + lato * (0.55 * r * (g(k, 4) - 0.5)) + V3{0, 0, r * (0.12 + 0.34 * g(k, 5))}, r * (0.17 + 0.20 * g(k, 6)), 1.1 + 1.0 * g(k, 7));
            }
            c.gobbe = 0.30 * r, c.lega = 0.20 * r;
            break;
        }
        case Specie::piatto: {         // di bel tempo: una focaccia con qualche gobba
            const int n = 5 + static_cast<int>(3.99 * g(0, 1)), gobbe = static_cast<int>(3.99 * g(0, 2));
            const double schiaccia = 1.25 + 0.9 * g(0, 3);
            lobo({0, 0, 0.20 * r}, 0.56 * r, schiaccia);
            for (int k = 0; k < n; ++k) {
                const double a = r * (0.24 + 0.22 * g(k, 4));
                lobo(pianta(2 * PI * (k + 0.8 * g(k, 5)) / n, r * (0.34 + 0.36 * g(k, 6))) + V3{0, 0, 0.35 * a}, a, schiaccia);
            }
            for (int k = 0; k < gobbe; ++k) lobo(pianta(2 * PI * g(k, 7), 0.42 * r * g(k, 8)) + V3{0, 0, r * (0.30 + (0.10 + 0.20 * su) * g(k, 9))}, r * (0.18 + 0.14 * g(k, 10)));
            c.gobbe = 0.22 * r, c.lega = 0.28 * r;
            break;
        }
        case Specie::tondo: {          // il cumulo dei quadri: un cerchio di mucchi, il cuore, una o tre cime
            const int n = 4 + static_cast<int>(3.99 * g(0, 1)), cime = 1 + static_cast<int>(2.99 * g(0, 2));
            for (int k = 0; k < n; ++k) {
                const double a = r * (0.24 + 0.27 * g(k, 3));
                lobo(pianta(2 * PI * (k + 0.75 * g(k, 4)) / n, r * (0.32 + 0.38 * g(k, 5))) + V3{0, 0, a * (0.30 + 0.35 * g(k, 6))}, a);
            }
            lobo({0, 0, 0.26 * r}, 0.55 * r);
            for (int k = 0; k < cime; ++k) torre(k, pianta(2 * PI * (g(k, 7) + k * 0.37), r * (0.10 + 0.40 * g(k, 8))), r * (0.62 + 0.75 * su) * (k ? 0.55 + 0.4 * g(k, 9) : 1.0), r * (0.34 + 0.16 * g(k, 10)), 2 + (g(k, 11) > 0.5));
            c.gobbe = std::min(130.0, 0.26 * r), c.lega = 0.30 * r;
            break;
        }
        case Specie::torreggiante: {   // il cavolfiore che sale: più torri, ognuna alla sua altezza
            const int n = 5 + static_cast<int>(1.99 * g(0, 1)), torri = 2 + static_cast<int>(1.99 * g(0, 2));
            for (int k = 0; k < n; ++k) {
                const double a = r * (0.24 + 0.22 * g(k, 3));
                lobo(pianta(2 * PI * (k + 0.7 * g(k, 4)) / n, r * (0.42 + 0.30 * g(k, 5))) + V3{0, 0, a * (0.35 + 0.6 * g(k, 6))}, a);
            }
            lobo({0, 0, 0.28 * r}, 0.60 * r);
            const double alto = std::min(2150.0, r * (1.35 + 1.15 * su));
            for (int k = 0; k < torri; ++k) torre(k, pianta(2 * PI * (g(0, 7) + (k + 0.4 * g(k, 8)) / torri), r * (0.12 + 0.30 * g(k, 9))), alto * (k ? 0.45 + 0.50 * g(k, 10) : 1.0), r * (0.40 + 0.12 * g(k, 11)), k ? 3 : 5);
            c.gobbe = std::min(170.0, 0.20 * r), c.lega = 0.26 * r;
            break;
        }
        case Specie::banco: {          // una coperta bassa, lunga, spezzata; a volte ne spunta una torretta
            const int n = 9 + static_cast<int>(7.99 * g(0, 1));
            const double piatto = 2.2 + 1.4 * g(0, 2), stretto = 0.34 + 0.40 * g(0, 3);
            const V3 x = unita(w + lato * (1.2 * (g(0, 4) - 0.5))), y{-x.y, x.x, 0};
            for (int k = 0; k < n; ++k) {
                const double t = 2 * (k + g(k, 5)) / n - 1, a = r * (0.20 + 0.17 * g(k, 6)) * (1 - 0.35 * t * t);
                lobo(x * (0.95 * r * t) + y * (1.5 * stretto * r * (g(k, 7) - 0.5)) + V3{0, 0, 0.45 * a / piatto + 0.03 * r * g(k, 8)}, a, piatto);
            }
            lobo({0, 0, 0.10 * r}, 0.36 * r, piatto);
            if (su > 0.45) for (int k = 0; k < 2; ++k) if (g(k, 9) < su) lobo(x * (1.3 * r * (g(k, 10) - 0.5)) + V3{0, 0, r * (0.13 + 0.10 * su)}, r * (0.09 + 0.06 * g(k, 11)));
            c.gobbe = std::min(95.0, 0.085 * r), c.lega = 0.16 * r;
            break;
        }
        case Specie::temporale: break;             // Meteo::torre
    }
    c.h = alta;
}
}  // namespace

// La nube di una maglia, se c'è, in coordinate che camminano col vento. Nasce, cresce, si scioglie; dopo, al suo posto, ne viene un'altra che non le somiglia.
// Chi vola, chi cerca e chi disegna la chiede di continuo: si ricorda
static const Cumulo& in_maglia(const Meteo& m, int i, int j) {
    struct Ricordo { int i = 0, j = 0; std::uint32_t seme = 0; double ora = -1, nubi = -1, base = -1, slancio = -1, stesura = -1, vento = 0; Cumulo c; };
    static thread_local std::vector<Ricordo> ricordi(4096);
    Ricordo& r = ricordi[static_cast<std::size_t>((j & 63) * 64 + (i & 63))];
    if (r.i == i && r.j == j && r.seme == m.seme && r.ora == m.ora && r.nubi == m.nubi && r.base == m.base && r.slancio == m.slancio && r.stesura == m.stesura && r.vento == m.vento.x) return r.c;
    r = {i, j, m.seme, m.ora, m.nubi, m.base, m.slancio, m.stesura, m.vento.x, {}};
    Cumulo& c = r.c;
    const std::uint32_t seme = m.seme;
    // si raggruppano: dove l'aria sale ce ne sono molti, attorno il cielo è vuoto
    const double folto = nuvole(i * 0.23 + 3, j * 0.23 + 7, seme * 13u + 5u, 2), quanti = std::min(0.96, m.nubi / 0.34);
    if (grana(i, j, seme * 7u + 1u) > quanti * std::clamp(0.2 + 3.2 * (folto - 0.30), 0.0, 1.5)) return c;
    // la vita: da venti minuti a un'ora e mezza. A ogni giro una nube nuova
    const double dura = 0.35 + 1.15 * grana(i, j, seme + 11u) * grana(i, j, seme + 10u) + 0.25 * m.slancio, giro = m.ora / dura + grana(i, j, seme + 12u), quale = std::floor(giro), eta = giro - quale;
    const std::uint32_t suo = seme + 1009u * static_cast<std::uint32_t>(static_cast<int>(quale));
    auto g = [&](std::uint32_t k) { return grana(i, j, suo + k); };
    const double vita = std::pow(std::sin(PI * std::clamp(eta < 0.4 ? eta * 1.25 : 0.5 + (eta - 0.4) / 1.2, 0.0, 1.0)), 0.7);        // cresce in fretta, si scioglie piano
    c.seme = static_cast<std::uint32_t>(g(14) * 65535) * 65537u + static_cast<std::uint32_t>(i * 7 + j * 131);
    const double sorte = g(15), su = std::clamp(m.slancio * (0.35 + 1.05 * g(19)) + 0.35 * (folto - 0.5), 0.0, 1.0), taglia = g(13);
    if (sorte < m.stracci) c.specie = Specie::straccio, c.r = 80 + 210 * taglia * taglia, c.tira = 0.15;
    else if (sorte < m.stracci + (1 - m.stracci) * m.stesura) c.specie = Specie::banco, c.r = 520 + 780 * taglia, c.tira = 0.35;
    else if (su < 0.26) c.specie = Specie::piatto, c.r = 130 + 330 * taglia, c.tira = 0.7;
    else if (su < 0.60) c.specie = Specie::tondo, c.r = 190 + 400 * std::pow(taglia, 1.3), c.tira = 1.0;
    else c.specie = Specie::torreggiante, c.r = 380 + 480 * taglia, c.tira = 1.45;
    c.r *= (0.25 + 0.75 * vita) * (0.88 + 0.35 * std::min(0.6, m.nubi)), c.tira *= vita;
    if (vita < 0.12 || c.r < 55) return c = {}, c;
    c.sfatta = std::max(c.specie == Specie::straccio ? 0.65 : 0.0, liscio(0.60, 1.0, eta));
    c.pos = {(i + 0.15 + 0.7 * g(16)) * MAGLIA, (j + 0.15 + 0.7 * g(17)) * MAGLIA, m.base + 120 * (g(18) - 0.5)};
    const V3 w = std::hypot(m.vento.x, m.vento.y) > 0.3 ? unita(V3{m.vento.x, m.vento.y, 0}) : V3{0.8, 0.6, 0};
    forma(c, std::clamp((su - (su < 0.26 ? 0.0 : su < 0.60 ? 0.26 : 0.60)) / 0.36, 0.0, 1.0) * (0.45 + 0.55 * vita), w);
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
static double tetto(V3 p, double base) { return std::max(base, Rilievo::piave().attorno(p.x, p.y, 2500) + STACCO) + 2800; }      // più su di così un cumulo non arriva

void Meteo::presso(V3 p, double r, std::vector<Cumulo>& q) const {
    q.clear();
    if (!cumuli || coperto() || nubi < 0.03) return;
    const double x0 = p.x - deriva.x, y0 = p.y - deriva.y, R = r + 2300;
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

bool Meteo::rifugio(V3 p, V3 verso, double fino, V3& dove) const {
    const V3 o = unita(V3{verso.x, verso.y, 1e-6});
    if (coperto()) {                 // il soffitto: basta tirarsi su
        const double sale = base + 130 - p.z;
        if (sale > 0.13 * fino || p.z > cima()) return false;
        return dove = V3{p.x, p.y, 0} + V3{o.x, o.y, 0} * std::max(400.0, 8 * sale) + V3{0, 0, std::clamp(p.z, base + 130, cima() - 100)}, true;
    }
    if (!cumuli) return false;
    std::vector<Cumulo> q;
    presso(p, fino + 600, q);
    double meglio = 1e9;
    for (const auto& c : q) {
        if (c.r < 170 || c.h < 120 || c.sfatta > 0.4) continue;         // in uno straccio non ci si nasconde
        const double z = std::clamp(p.z, c.pos.z + 0.25 * c.h, c.pos.z + 0.55 * c.h);
        const V3 r{c.pos.x - p.x, c.pos.y - p.y, 0};
        const double d = norma(r), sale = z - p.z;
        if (d - 0.6 * c.r > fino || sale > 0.12 * d + 20 || -sale > 0.5 * d + 60) continue;
        const double costa = d - 0.5 * c.r + 260 * (1 - punto(o, unita(r + V3{0, 0, 1e-6}))) + 4 * std::max(0.0, sale);
        if (costa < meglio) meglio = costa, dove = {c.pos.x, c.pos.y, z};
    }
    return meglio < 1e8;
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
    n.specie = Cumulo::Specie::temporale, n.gobbe = std::min(420.0, 0.20 * R), n.lega = 0.20 * R, n.pos = {c.pos.x, c.pos.y, base}, n.r = R, n.h = alta, n.seme = s * 977u;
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
        presso(p, 1500, q);
        su = -0.18 * termica * forma;
        for (const auto& c : q) {
            const double d = std::hypot(p.x - c.pos.x, p.y - c.pos.y) / (0.75 * c.r);
            su += 1.7 * c.tira * termica * forma * std::exp(-d * d);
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
