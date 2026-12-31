#include "nucleo/teatro.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>

#include <toml.hpp>

#include "dati_toml.hpp"

#include "nucleo/campagna.hpp"
#include "nucleo/rumore.hpp"

namespace kots {

namespace {
constexpr double GRADO = 111195.0;       // metri per grado di latitudine

// curva che passa per tutti i punti: le carte non hanno spigoli
std::vector<Teatro::Nodo> liscia(const std::vector<Teatro::Nodo>& p, double passo) {
    std::vector<Teatro::Nodo> r;
    if (p.size() < 2) return p;
    for (std::size_t i = 0; i + 1 < p.size(); ++i) {
        const auto &a = p[i ? i - 1 : 0], &b = p[i], &c = p[i + 1], &d = p[std::min(i + 2, p.size() - 1)];
        const int n = std::max(1, static_cast<int>(std::hypot(c.x - b.x, c.y - b.y) / passo));
        for (int k = 0; k < n; ++k) {
            const double t = static_cast<double>(k) / n, t2 = t * t, t3 = t2 * t;
            auto q = [&](double A, double B, double C, double D) { return 0.5 * (2 * B + (C - A) * t + (2 * A - 5 * B + 4 * C - D) * t2 + (3 * B - A - 3 * C + D) * t3); };
            r.push_back({q(a.x, b.x, c.x, d.x), q(a.y, b.y, c.y, d.y), misto(b.largo, c.largo, t), misto(b.intreccio, c.intreccio, t), 0});
        }
    }
    r.push_back(p.back());
    for (std::size_t i = 1; i < r.size(); ++i) r[i].s = r[i - 1].s + std::hypot(r[i].x - r[i - 1].x, r[i].y - r[i - 1].y);
    return r;
}
struct Vicino { double d, t, lato; };
Vicino da_segmento(double x, double y, const Teatro::Nodo& a, const Teatro::Nodo& b) {
    const double ux = b.x - a.x, uy = b.y - a.y, l2 = std::max(1e-9, ux * ux + uy * uy), t = std::clamp(((x - a.x) * ux + (y - a.y) * uy) / l2, 0.0, 1.0);
    const double dx = x - a.x - ux * t, dy = y - a.y - uy * t;
    return {std::sqrt(dx * dx + dy * dy), t, ux * (y - a.y) - uy * (x - a.x) > 0 ? 1.0 : -1.0};
}
}  // namespace

bool Teatro::Area::dentro(double x, double y) const {
    if (x < x0 || x > x1 || y < y0 || y > y1) return false;
    bool d = false;
    for (std::size_t i = 0, j = n.size() - 1; i < n.size(); j = i++)
        if ((n[i].y > y) != (n[j].y > y) && x < (n[j].x - n[i].x) * (y - n[i].y) / (n[j].y - n[i].y) + n[i].x) d = !d;
    return d;
}

V3 Teatro::da_geo(double lat, double lon) const { return {(lon - lon0) * GRADO * std::cos(lat0 * GRADI), (lat - lat0) * GRADO, 0}; }
void Teatro::in_geo(V3 p, double& lat, double& lon) const { lat = lat0 + p.y / GRADO, lon = lon0 + p.x / (GRADO * std::cos(lat0 * GRADI)); }

Teatro Teatro::carica(const std::string& percorso) {
    toml::table r;
    try {
        r = dati::tabella(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    auto guasto = [&](const std::string& che) { return std::runtime_error(percorso + ": " + che); };
    auto numeri = [&](const toml::node_view<toml::node> v, std::size_t minimo) {
        std::vector<double> d;
        if (const auto* a = v.as_array())
            for (const auto& e : *a) d.push_back(e.value_or(0.0));
        if (d.size() < minimo) throw guasto("mancano dei numeri");
        return d;
    };
    Teatro t;
    t.nome = r["nome"].value_or("");
    const auto o = numeri(r["origine"], 2), b = numeri(r["bordi"], 4);
    t.lat0 = o[0], t.lon0 = o[1];
    const V3 so = t.da_geo(b[0], b[1]), ne = t.da_geo(b[2], b[3]);
    t.sud = so.y, t.ovest = so.x, t.nord = ne.y, t.est = ne.x;
    if (r["guerra"]) { const auto g = numeri(r["guerra"], 2); const V3 p = t.da_geo(g[0], g[1]); t.sud_guerra = p.y, t.est_guerra = p.x; }
    else t.sud_guerra = t.sud, t.est_guerra = t.est;
    auto tabelle = [&](const char* k, auto&& fa) {
        if (auto* a = r[k].as_array())
            for (auto& e : *a)
                if (auto* tab = e.as_table()) fa(*tab);
    };
    auto punti = [&](toml::table& tab) {
        std::vector<Nodo> n;
        if (auto* a = tab["punti"].as_array())
            for (auto& e : *a) {
                const auto* c = e.as_array();
                if (!c || c->size() < 2) throw guasto("un punto senza coordinate");
                const V3 p = t.da_geo(c->get(0)->value_or(0.0), c->get(1)->value_or(0.0));
                n.push_back({p.x, p.y, c->size() > 2 ? c->get(2)->value_or(0.0) : 0.0, c->size() > 3 ? c->get(3)->value_or(0.0) : 0.0, 0});
            }
        if (n.size() < 2) throw guasto("una linea con meno di due punti");
        return n;
    };
    auto punto_di = [&](toml::table& tab) {
        const auto d = numeri(tab["punto"], 2);
        return t.da_geo(d[0], d[1]);
    };
    auto area = [&](toml::table& tab) {
        Area a;
        a.nome = tab["nome"].value_or(""), a.laguna = tab["laguna"].value_or(false), a.lago = tab["lago"].value_or(false), a.monte = tab["monte"].value_or(false), a.colle = tab["colle"].value_or(0.0);
        auto n = punti(tab);
        n.push_back(n.front());
        a.n = liscia(n, 700);
        a.x0 = a.y0 = 1e18, a.x1 = a.y1 = -1e18;
        for (const auto& p : a.n) a.x0 = std::min(a.x0, p.x), a.x1 = std::max(a.x1, p.x), a.y0 = std::min(a.y0, p.y), a.y1 = std::max(a.y1, p.y);
        return a;
    };
    tabelle("fiume", [&](toml::table& x) {
        t.fiumi.push_back({x["nome"].value_or(""), liscia(punti(x), 350)});
        for (auto& n : t.fiumi.back().n) n.s += x["da"].value_or(0.0);      // a che metro comincia: canali e isole del greto si disegnano su questa misura, e così restano dov'erano se si allunga la valle
    });
    tabelle("strada", [&](toml::table& x) { t.strade.push_back({x["nome"].value_or(""), liscia(punti(x), 900)}); });
    tabelle("ferrovia", [&](toml::table& x) { t.ferrovie.push_back({x["nome"].value_or(""), liscia(punti(x), 900)}); });
    tabelle("fronte", [&](toml::table& x) { t.fronte = {"", liscia(punti(x), 350)}; });
    tabelle("acqua", [&](toml::table& x) { t.acque.push_back(area(x)); });
    tabelle("bosco", [&](toml::table& x) { t.boschi.push_back(area(x)); });
    tabelle("cima", [&](toml::table& x) { const V3 p = punto_di(x); t.cime.push_back({x["nome"].value_or(""), p.x, p.y}); });
    tabelle("paesi", [&](toml::table& x) { const V3 p = punto_di(x); t.paesi.push_back({x["nome"].value_or(""), p.x, p.y, x["raggio"].value_or(250.0), x["rovina"].value_or(false), x["laguna"].value_or(false)}); });
    tabelle("campi", [&](toml::table& x) { const V3 p = punto_di(x); t.campi.push_back({x["nome"].value_or(""), x["reparti"].value_or(""), p.x, p.y, x["prua"].value_or(0.0) * GRADI, x["nostro"].value_or(true), x["acqua"].value_or(false)}); });
    if (t.fiumi.empty() || t.fronte.n.empty() || t.paesi.empty() || t.campi.empty()) throw guasto("teatro senza fiumi, fronte, paesi o campi");
    t.prepara();
    return t;
}

const Teatro& Teatro::piave() {
    static const Teatro t = carica(std::string(KOTS_DATI) + "/teatro/piave.toml");
    return t;
}

void Teatro::prepara() {
    nx_ = static_cast<int>((est - ovest) / CELLA) + 1, ny_ = static_cast<int>((nord - sud) / CELLA) + 1;
    griglia_.assign(static_cast<std::size_t>(nx_) * static_cast<std::size_t>(ny_), {});
    auto metti = [&](double x0, double y0, double x1, double y1, double portata, Segno s) {
        const int i0 = std::max(0, static_cast<int>(std::floor((std::min(x0, x1) - portata - ovest) / CELLA))), i1 = std::min(nx_ - 1, static_cast<int>(std::floor((std::max(x0, x1) + portata - ovest) / CELLA)));
        const int j0 = std::max(0, static_cast<int>(std::floor((std::min(y0, y1) - portata - sud) / CELLA))), j1 = std::min(ny_ - 1, static_cast<int>(std::floor((std::max(y0, y1) + portata - sud) / CELLA)));
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) griglia_[static_cast<std::size_t>(j) * static_cast<std::size_t>(nx_) + static_cast<std::size_t>(i)].push_back(s);
    };
    auto linea = [&](const Linea& l, std::uint8_t tipo, int k, double oltre) {
        for (std::size_t i = 0; i + 1 < l.n.size(); ++i) metti(l.n[i].x, l.n[i].y, l.n[i + 1].x, l.n[i + 1].y, oltre + std::max(l.n[i].largo, l.n[i + 1].largo), {tipo, static_cast<std::int16_t>(k), static_cast<std::int32_t>(i)});
    };
    for (std::size_t k = 0; k < fiumi.size(); ++k) linea(fiumi[k], 0, static_cast<int>(k), 260);
    linea(fronte, 1, 0, 2600);
    for (std::size_t k = 0; k < strade.size(); ++k) linea(strade[k], 2, static_cast<int>(k), 120);
    for (std::size_t k = 0; k < ferrovie.size(); ++k) linea(ferrovie[k], 3, static_cast<int>(k), 120);
    for (std::size_t k = 0; k < paesi.size(); ++k) metti(paesi[k].x, paesi[k].y, paesi[k].x, paesi[k].y, paesi[k].raggio * 1.5, {4, static_cast<std::int16_t>(k), 0});
    for (std::size_t k = 0; k < campi.size(); ++k) metti(campi[k].x, campi[k].y, campi[k].x, campi[k].y, 620, {5, static_cast<std::int16_t>(k), 0});
    for (std::size_t k = 0; k < acque.size(); ++k) metti(acque[k].x0, acque[k].y0, acque[k].x1, acque[k].y1, 0, {6, static_cast<std::int16_t>(k), 0});
    for (std::size_t k = 0; k < boschi.size(); ++k) metti(boschi[k].x0, boschi[k].y0, boschi[k].x1, boschi[k].y1, 0, {7, static_cast<std::int16_t>(k), 0});
}

const std::vector<Teatro::Segno>* Teatro::cella(double x, double y) const {
    const int i = static_cast<int>(std::floor((x - ovest) / CELLA)), j = static_cast<int>(std::floor((y - sud) / CELLA));
    if (i < 0 || j < 0 || i >= nx_ || j >= ny_) return nullptr;
    return &griglia_[static_cast<std::size_t>(j) * static_cast<std::size_t>(nx_) + static_cast<std::size_t>(i)];
}

Teatro::Qui Teatro::qui(double x, double y) const {
    Qui q;
    const auto* c = cella(x, y);
    if (!c) return q;
    double vicino = 1e9;
    struct Ramo { std::size_t l; double d, asse, corso, largo, intreccio; };
    std::array<Ramo, 24> rami;
    std::size_t quanti = 0, mio = 0;
    double accanto = 1e9;
    for (const Segno& s : *c) {
        const auto l = static_cast<std::size_t>(s.linea), k = static_cast<std::size_t>(s.nodo);
        switch (s.tipo) {
            case 0: {
                const auto &a = fiumi[l].n[k], &b = fiumi[l].n[k + 1];
                const Vicino v = da_segmento(x, y, a, b);
                const double w = misto(a.largo, b.largo, v.t);
                const Ramo r{l, v.d, v.d * v.lato, a.s + (b.s - a.s) * v.t + 40000.0 * static_cast<double>(l), w, misto(a.intreccio, b.intreccio, v.t)};
                if (v.d - w < q.fiume) q.fiume = v.d - w, q.asse = r.asse, q.corso = r.corso, q.largo = r.largo, q.intreccio = r.intreccio, mio = l;
                if (w > 60 && quanti < rami.size()) rami[quanti++] = r;
                break;
            }
            case 1: {
                const Vicino v = da_segmento(x, y, fronte.n[k], fronte.n[k + 1]);
                if (v.d < vicino) vicino = v.d, q.fronte = v.d * v.lato;   // dalla foce al Grappa la parte nostra sta a sinistra
                break;
            }
            case 2: {
                const auto &a = strade[l].n[k], &b = strade[l].n[k + 1];
                if (const Vicino v = da_segmento(x, y, a, b); v.d < q.strada) q.strada = v.d, q.lungo_strada = a.s + (b.s - a.s) * v.t;
                break;
            }
            case 3: q.ferro = std::min(q.ferro, da_segmento(x, y, ferrovie[l].n[k], ferrovie[l].n[k + 1]).d); break;
            case 4: {
                const double d = std::hypot(x - paesi[l].x, y - paesi[l].y) / paesi[l].raggio;
                if (d < q.paese_d) q.paese_d = d, q.paese = s.linea;
                break;
            }
            case 5: {
                const auto& f = campi[l];
                const double cx = std::cos(f.prua), sx = std::sin(f.prua), u = (x - f.x) * cx + (y - f.y) * sx, v = -(x - f.x) * sx + (y - f.y) * cx;
                if (std::abs(u) < 420 && std::abs(v) < 230) q.campo = s.linea;
                break;
            }
            case 6: if (q.area < 0 && acque[l].dentro(x, y)) q.area = s.linea; break;
            case 7: if (q.area < 0 && boschi[l].dentro(x, y)) q.area = 100 + s.linea; break;
            default: break;
        }
    }
    // Nelle anse di un letto largo il tratto più vicino cambia di colpo, e con lui il corso: i tratti vicini si mescolano, perché i canali non si spezzino
    if (q.largo > 60 && q.fiume < 90) {
        for (std::size_t i = 0; i < quanti; ++i) if (rami[i].l == mio) accanto = std::min(accanto, rami[i].d);
        double n = 0, asse = 0, corso = 0;
        for (std::size_t i = 0; i < quanti; ++i) {
            const double k = rami[i].l == mio ? std::max(0.0, 1 - (rami[i].d - accanto) / 240) : 0.0, p = k * k;
            n += p, asse += p * rami[i].asse, corso += p * rami[i].corso;
        }
        if (n > 0) q.asse = asse / n, q.corso = corso / n;
    }
    return q;
}

double Teatro::riva(const Qui& q, double x, double y) {
    const double fine = nuvole(x / 160, y / 160, 71, 3) - 0.5;
    if (q.intreccio <= 0.3) return q.fiume + 7.0 * fine;
    return q.fiume + 60.0 * fine + 230.0 * std::max(0.0, nuvole(x / 430, y / 430, 73, 2) - 0.47);   // il greto si allarga e si stringe: lingue di prato entrano fra i rami, mai oltre l'argine
}
double Teatro::canale(const Qui& q) {
    if (q.intreccio < 0.25 || q.largo < 26) return 0;
    return std::abs(nuvole(q.corso / 620 + q.asse / 900, q.asse / 210, 72, 3) - 0.5) / (0.030 + 0.030 * q.intreccio) + 1.6 * liscio(-70, -8, q.fiume);   // verso l'argine i rami si perdono nella ghiaia
}

Terreno Teatro::terreno(double x, double y) const { return terreno(x, y, qui(x, y)); }
Terreno Teatro::terreno(double x, double y, const Qui& q) const {
    if (q.campo >= 0 && campi[static_cast<std::size_t>(q.campo)].acqua) {
        const Campo& c = campi[static_cast<std::size_t>(q.campo)];
        return Campo::isola(c.u(x, y), c.v(x, y)) ? Terreno::prato : Terreno::acqua;
    }
    if (q.area >= 0 && q.area < 100 && !(q.paese >= 0 && q.paese_d < 1)) return Terreno::acqua;
    if (q.fiume < 40 && riva(q, x, y) < 0) return canale(q) < 1 ? Terreno::acqua : Terreno::ghiaia;   // nel greto l'acqua occupa pochi canali, il resto è ghiaia
    if (q.campo >= 0) return Terreno::prato;
    if (std::abs(q.fronte) < 700 && q.fiume < 500) return Terreno::trincee;
    switch (versante(x, y)) {
        case Versante::bosco: return Terreno::vigneto;       // i fusti frenano come i filari
        case Versante::prato: return Terreno::prato;
        case Versante::ghiaione: case Versante::roccia: return Terreno::ghiaia;
        case Versante::coltivo: break;
    }
    const double f = Appezzamento::in(x, y).k;       // gli stessi campi che si vedono dall'alto
    return f < 0.30 ? Terreno::vigneto : f < 0.62 ? Terreno::prato : Terreno::arato;
}

double Teatro::dal_fronte(double x, double y) const {
    double d = 1e18, lato = 1;
    for (std::size_t i = 0; i + 1 < fronte.n.size(); ++i) {
        const Vicino v = da_segmento(x, y, fronte.n[i], fronte.n[i + 1]);
        if (v.d < d) d = v.d, lato = v.lato;
    }
    return d * lato;
}
bool Teatro::nostra(double x, double y) const { return dal_fronte(x, y) > 0; }

std::string Teatro::dove(double x, double y) const {
    const Qui q = qui(x, y);
    if (q.campo >= 0) return "sul campo di " + campi[static_cast<std::size_t>(q.campo)].nome;
    const Paese* p = nullptr;
    double d = 1e18;
    for (const auto& e : paesi) {
        const double l = std::hypot(x - e.x, y - e.y) - e.raggio;
        if (l < d) d = l, p = &e;
    }
    if (q.fiume < 0) {
        std::string f = "PIAVE";
        double m = 1e18;
        for (const auto& l : fiumi)
            for (std::size_t i = 0; i + 1 < l.n.size(); ++i) {
                const double e = da_segmento(x, y, l.n[i], l.n[i + 1]).d - l.n[i].largo;
                if (e < m) m = e, f = l.nome;
            }
        for (std::size_t i = 1; i < f.size(); ++i) f[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(f[i])));
        return "sul " + f + ", presso " + p->nome;
    }
    if (q.area >= 100 && boschi[static_cast<std::size_t>(q.area - 100)].nome == "MONTELLO") return "sul Montello";
    if (q.area >= 0 && q.area < 100) return acque[static_cast<std::size_t>(q.area)].laguna ? "sulla laguna" : acque[static_cast<std::size_t>(q.area)].lago ? "sul lago" : "sul mare";
    if (d < 0) return "sopra " + p->nome;
    if (d < 900) return "presso " + p->nome;
    static const char* const ROSA[]{"est", "nord-est", "nord", "nord-ovest", "ovest", "sud-ovest", "sud", "sud-est"};
    const int r = static_cast<int>(std::lround(std::atan2(y - p->y, x - p->x) / (PI / 4)) + 8) % 8;
    char s[120];
    std::snprintf(s, sizeof s, "%.0f km a %s di %s", std::max(1.0, d / 1000), ROSA[r], p->nome.c_str());
    return s;
}

}  // namespace kots
