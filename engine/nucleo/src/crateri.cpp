#include "nucleo/crateri.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/campagna.hpp"
#include "nucleo/rilievo.hpp"
#include "nucleo/rumore.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
double caso(std::uint32_t seme, int k) { return grana(static_cast<int>(seme & 0xffffu), static_cast<int>(seme >> 16), 7100u + static_cast<std::uint32_t>(k)); }
// L'argilla si apre a imbuto e resta in piedi; la ghiaia frana e la conca viene larga e bassa; la roccia si scheggia e basta [S, tarato sull'argilla del manuale del 1918]
struct Proporzioni { double largo, fondo, orlo, piega; };
Proporzioni proporzioni(Letto l) {
    switch (l) {
        case Letto::terra: return {1.00, 0.98, 0.22, 1.7};
        case Letto::prato: return {0.97, 0.92, 0.21, 1.7};
        case Letto::ghiaia: return {1.05, 0.56, 0.17, 1.35};
        case Letto::roccia: return {0.62, 0.55, 0.10, 1.2};
        case Letto::bosco: return {0.92, 0.88, 0.20, 1.6};
        case Letto::strada: return {0.90, 0.80, 0.18, 1.8};
    }
    return {1, 0.9, 0.2, 1.7};
}
}  // namespace

Cratere cratere(V3 p, double r, Letto letto, Spoletta come, double verso, double radente) {
    Cratere c;
    c.p = {p.x, p.y, 0}, c.letto = letto, c.verso = verso, c.radente = std::clamp(radente, 0.0, 1.0);
    c.seme = static_cast<std::uint32_t>(static_cast<std::int64_t>(std::floor(p.x * 10)) * 73856093LL ^ static_cast<std::int64_t>(std::floor(p.y * 10)) * 19349663LL);
    const Proporzioni k = proporzioni(letto);
    const double sotto = come == Spoletta::ritardo ? 1.0 : come == Spoletta::schianto ? 0.36 : 0.0;
    c.r = r * k.largo * (0.90 + 0.20 * caso(c.seme, 1));
    c.fondo = c.r * k.fondo * (come == Spoletta::schianto ? sotto : 1.05 - 0.10 * sotto) * (0.86 + 0.28 * caso(c.seme, 2)) * (1 - 0.35 * c.radente);
    c.orlo = c.r * k.orlo * (0.75 + 0.5 * caso(c.seme, 3)) * (come == Spoletta::ritardo ? 1.15 : 1.0);
    c.lungo = 1 + 0.42 * c.radente;
    if (come == Spoletta::schianto) c.lungo = 1.15;
    c.conti();
    return c;
}
void Cratere::conti() { cv = std::cos(verso), sv = std::sin(verso), piega = proporzioni(letto).piega - 1, fin = portata() * portata(); }

void invecchia(Cratere& c, double fresca) {
    const double f = std::clamp(fresca, 0.0, 1.0);
    c.orlo *= 0.25 + 0.75 * f, c.fondo *= 0.45 + 0.55 * f, c.r *= 1.06 - 0.06 * f, c.conti();
}

double Cratere::distanza(double X, double Y) const {
    const double x = X - p.x, y = Y - p.y, d2 = x * x + y * y;
    if (d2 > fin) return 9;
    const double u = (x * cv + y * sv) / lungo, v = -x * sv + y * cv, d = std::sqrt(u * u + v * v);
    if (d < 1e-6) return 0;
    // la seconda, la terza e la quinta armonica dell'angolo, senza trigonometria: l'orlo non è mai un cerchio
    const double a = u / d, b = v / d, c2 = a * a - b * b, s2 = 2 * a * b, c3 = c2 * a - s2 * b, s3 = s2 * a + c2 * b, c5 = c3 * c2 - s3 * s2, s5 = s3 * c2 + c3 * s2;
    auto k = [&](int i) { return static_cast<double>((seme >> i) & 63u) / 31.5 - 1; };
    return d / (r * (1 + 0.055 * (k(0) * c2 + k(4) * s2) + 0.05 * (k(8) * c3 + k(12) * s3) + 0.028 * (k(17) * c5 + k(22) * s5)));
}

double Cratere::altezza(double s, double X, double Y) const {
    if (s >= FIN_DOVE) return 0;
    double su = orlo;
    if (radente > 0.02) {                                // di striscio la terra va ai lati e in avanti, poca indietro
        const double x = X - p.x, y = Y - p.y, d = std::max(1e-6, std::sqrt(x * x + y * y)), a = (x * cv + y * sv) / d;
        su *= 1 + radente * (a < 0 ? 0.25 + a : 0.25 - 0.35 * a);
    }
    su *= 0.70 + 0.60 * rumore((X + 4000) / (0.55 * r + 0.2), (Y + 4000) / (0.55 * r + 0.2), seme & 1023u);       // zolle grosse qua e là
    if (s < 1) return -fondo + (fondo + su) * s * (1 - piega + piega * s);
    const double t = (s - 1) / (FIN_DOVE - 1);
    return su * (1 - t) * (1 - t) * (1 - t);
}

double sovrapponi(double prima, const Cratere& c, double s, double X, double Y) {
    if (s >= Cratere::FIN_DOVE) return prima;
    return prima * liscio(0.55, 1.35, s) + c.altezza(s, X, Y);
}

// --- le buche della linea
namespace {
struct Linea {
    std::unordered_map<std::int64_t, Cratere> buche;      // r = 0: qui non ce n'è
    std::unordered_map<std::int64_t, bool> vicino;        // quadri di 128 m: la linea passa da queste parti?
    static std::int64_t k(int i, int j) { return (static_cast<std::int64_t>(i) << 32) ^ static_cast<std::uint32_t>(j); }
    std::int64_t ultimo = -1;
    bool si = false;
};
Linea& linea_() {
    static thread_local Linea l;
    return l;
}
bool nasce(int a, int b, Cratere& c) {
    const double k = grana(a, b, 233);
    if (k > 0.75) return false;
    const double x = (a + 0.15 + 0.70 * grana(a, b, 235)) * PASSO_LINEA, y = (b + 0.15 + 0.70 * grana(a, b, 236)) * PASSO_LINEA;
    const Teatro& te = Teatro::piave();
    const auto q = te.qui(x, y);
    const double fr = std::abs(q.fronte);
    if (fr > 2600 || q.campo >= 0 || q.strada < 7 || q.ferro < 6 || (q.area >= 0 && q.area < 100) || Campagna::in_paese(q, x, y)) return false;
    const double riva = q.fiume < 60 ? Teatro::riva(q, x, y) : q.fiume;
    if (riva < 6) return false;
    const double d = q.fiume < 1200 && q.largo > 60 ? riva : fr - 60, folti = 0.75 * std::exp(-std::max(0.0, d) / 520);
    if (folti < 0.02 || k >= folti) return false;
    const double g = grana(a, b, 234), r = (g > 0.95 ? 2.6 + 0.9 * grana(a, b, 237) : 0.55 + 1.9 * g * g) * std::sqrt(std::min(1.0, (folti - k) / 0.04));   // tanti colpi da campagna, pochi grossi, qualche bombarda [S]
    if (r < 0.4) return false;
    c = cratere({x, y, 0}, r, letto_di(x, y), g > 0.6 && grana(a, b, 238) < 0.5 ? Spoletta::ritardo : Spoletta::pronto, 2 * PI * grana(a, b, 239), 0.3 * grana(a, b, 240));
    invecchia(c, 0.15 + 0.7 * grana(a, b, 241));
    const double sotto = falda(x, y) * (0.55 + 0.7 * grana(a, b, 242));
    if (sotto < c.fondo) c.acqua = -std::max(sotto, 0.35 * c.fondo);
    return true;
}
const Cratere* una_di_linea(int a, int b) {
    auto [e, nuova] = linea_().buche.try_emplace(Linea::k(a, b));
    if (nuova && !nasce(a, b, e->second)) e->second.r = 0;
    return e->second.r > 0 ? &e->second : nullptr;
}
}  // namespace

int buche_di_linea(double x, double y, const Cratere* fuori[9]) {
    Linea& l = linea_();
    const std::int64_t q = Linea::k(static_cast<int>(std::floor(x / 128)), static_cast<int>(std::floor(y / 128)));
    if (q != l.ultimo) {
        if (l.buche.size() > 120000) l.buche.clear();
        if (l.vicino.size() > 60000) l.vicino.clear();
        auto [e, nuovo] = l.vicino.try_emplace(q);
        if (nuovo) e->second = std::abs(Teatro::piave().qui((std::floor(x / 128) + 0.5) * 128, (std::floor(y / 128) + 0.5) * 128).fronte) < 2800;
        l.ultimo = q, l.si = e->second;
    }
    if (!l.si) return 0;
    const int a = static_cast<int>(std::floor(x / PASSO_LINEA)), b = static_cast<int>(std::floor(y / PASSO_LINEA));
    int n = 0;
    for (int j = b - 1; j <= b + 1; ++j)
        for (int i = a - 1; i <= a + 1; ++i) if (const Cratere* c = una_di_linea(i, j)) fuori[n++] = c;
    return n;
}
bool in_buca_di_linea(double x, double y, double entro) {
    const Cratere* f[9];
    for (int i = 0, n = buche_di_linea(x, y, f); i < n; ++i) if (f[i]->distanza(x, y) < entro) return true;
    return false;
}

void Crateri::metti(const Cratere& c) {
    const int k = static_cast<int>(tutti_.size());
    tutti_.push_back(c);
    const double q = c.portata();
    for (int j = static_cast<int>(std::floor((c.p.y - q) / CASA)); j <= static_cast<int>(std::floor((c.p.y + q) / CASA)); ++j)
        for (int i = static_cast<int>(std::floor((c.p.x - q) / CASA)); i <= static_cast<int>(std::floor((c.p.x + q) / CASA)); ++i) caselle_[casa(i, j)].push_back(k);
}

int Crateri::di_linea(double x, double y, const Cratere* f[9]) const {
    if (!linea) return 0;
    const int n = buche_di_linea(x, y, f);
    if (!n || spianate_.empty()) return n;
    int m = 0;
    for (int i = 0; i < n; ++i) if (!spianate_.contains(casa(static_cast<int>(std::floor(f[i]->p.x / PASSO_LINEA)), static_cast<int>(std::floor(f[i]->p.y / PASSO_LINEA))))) f[m++] = f[i];
    return m;
}

void Crateri::spiana(V3 a, V3 b, double r) {
    const double q = r + PASSO_LINEA;
    const int passi = 1 + static_cast<int>(std::hypot(b.x - a.x, b.y - a.y) / PASSO_LINEA);
    for (int k = 0; k <= passi; ++k) {
        const double x = a.x + (b.x - a.x) * k / passi, y = a.y + (b.y - a.y) * k / passi;
        for (int j = static_cast<int>(std::floor((y - q) / PASSO_LINEA)); j <= static_cast<int>(std::floor((y + q) / PASSO_LINEA)); ++j)
            for (int i = static_cast<int>(std::floor((x - q) / PASSO_LINEA)); i <= static_cast<int>(std::floor((x + q) / PASSO_LINEA)); ++i) spianate_.insert(casa(i, j));
    }
}

void Crateri::vicine(V3 o, double lontano, std::vector<Cratere>& fuori) const {
    if (!linea) return;
    const int n = static_cast<int>(lontano / PASSO_LINEA), ci = static_cast<int>(std::floor(o.x / PASSO_LINEA)), cj = static_cast<int>(std::floor(o.y / PASSO_LINEA));
    for (int j = cj - n; j <= cj + n; j += 1)
        for (int i = ci - n; i <= ci + n; i += 1) {
            const Cratere* c = una_di_linea(i, j);
            if (c && !spianate_.contains(casa(i, j))) fuori.push_back(*c);
        }
}

double Crateri::quota(double x, double y, bool* bagnato, const Cratere** quale) const {
    double h = 0;
    auto una = [&](const Cratere& c) {
        const double s = c.distanza(x, y);
        if (s >= Cratere::FIN_DOVE) return;
        h = sovrapponi(h, c, s, x, y);
        if (bagnato && s < 1.35) { *bagnato = h < c.acqua; if (quale && *bagnato) *quale = &c; }
    };
    const Cratere* f[9];
    for (int i = 0, n = di_linea(x, y, f); i < n; ++i) una(*f[i]);
    if (tutti_.empty()) return h;
    if (const auto e = caselle_.find(casa(static_cast<int>(std::floor(x / CASA)), static_cast<int>(std::floor(y / CASA)))); e != caselle_.end())
        for (int k : e->second) una(tutti_[static_cast<std::size_t>(k)]);
    return h;
}

V3 Crateri::pendenza(double x, double y) const {
    constexpr double E = 0.12;
    return unita({quota(x - E, y) - quota(x + E, y), quota(x, y - E) - quota(x, y + E), 2 * E});
}

bool Crateri::dentro(double x, double y) const {
    const Cratere* f[9];
    for (int i = 0, n = di_linea(x, y, f); i < n; ++i) if (f[i]->distanza(x, y) < 1.15) return true;
    if (tutti_.empty()) return false;
    const auto e = caselle_.find(casa(static_cast<int>(std::floor(x / CASA)), static_cast<int>(std::floor(y / CASA))));
    return e != caselle_.end() && std::any_of(e->second.begin(), e->second.end(), [&](int k) { return tutti_[static_cast<std::size_t>(k)].distanza(x, y) < 1.15; });
}

const Cratere* Crateri::davanti(V3 a, V3 u, double lungo, double largo, double minimo) const {
    if (tutti_.empty()) return nullptr;
    const Cratere* m = nullptr;
    double primo = 1e18;
    for (double l = 0; l <= lungo + CASA; l += CASA * 0.7)
        for (double t = -largo - 4; t <= largo + 4; t += 4) {
            const double x = a.x + u.x * l - u.y * t, y = a.y + u.y * l + u.x * t;
            const auto e = caselle_.find(casa(static_cast<int>(std::floor(x / CASA)), static_cast<int>(std::floor(y / CASA))));
            if (e == caselle_.end()) continue;
            for (int k : e->second) {
                const Cratere& c = tutti_[static_cast<std::size_t>(k)];
                const double dx = c.p.x - a.x, dy = c.p.y - a.y, avanti = dx * u.x + dy * u.y, lato = std::abs(dy * u.x - dx * u.y);
                if (c.r < minimo || c.fondo < 0.25 || avanti < -c.r || avanti - c.r > lungo || lato > largo + c.r || avanti >= primo) continue;
                primo = avanti, m = &c;
            }
        }
    return m;
}

Letto letto_di(double x, double y) {
    const Teatro& te = Teatro::piave();
    const auto q = te.qui(x, y);
    if (q.strada < 3.4) return Letto::strada;
    switch (te.terreno(x, y)) {
        case Terreno::ghiaia: return q.fiume < 40 ? Letto::ghiaia : versante(x, y) == Versante::roccia ? Letto::roccia : Letto::ghiaia;
        case Terreno::vigneto: return versante(x, y) == Versante::bosco ? Letto::bosco : Letto::terra;
        case Terreno::prato: return Letto::prato;
        default: return Letto::terra;
    }
}

double falda(double x, double y) {
    const auto q = Teatro::piave().qui(x, y);
    const double h = quota_vera(x, y);
    if (h > 25) return 30;                               // sui colli e sui monti l'acqua sta giù
    if (q.fiume < 0) return 0.5;                         // nel greto basta scavare con le mani
    return 1.1 + std::min(6.0, q.fiume / 260);
}

PuntoSuolo SuoloScavato::in(double x, double y) const {
    PuntoSuolo s = sotto->in(x, y);
    if (!buche || (!buche->quanti() && !buche->linea) || s.tipo == Terreno::acqua) return s;
    const double h = buche->quota(x, y);
    if (h == 0) return s;
    s.quota += h;
    const V3 n = buche->pendenza(x, y);
    s.normale = unita(V3{s.normale.x + n.x, s.normale.y + n.y, s.normale.z * n.z});
    if (s.tipo != Terreno::ghiaia && buche->dentro(x, y)) s.tipo = Terreno::trincee, s.strada = false;                  // terra smossa: ci si affonda
    return s;
}

}  // namespace kots
