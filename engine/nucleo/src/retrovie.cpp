#include "nucleo/retrovie.hpp"
#include "nucleo/linea.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/campagna.hpp"
#include "nucleo/casuale.hpp"
#include "nucleo/rumore.hpp"

namespace kots {

namespace {
constexpr double CELLA = 900;          // m
constexpr const char* NUMERI[]{"nessuno", "uno", "due", "tre", "quattro", "cinque", "sei", "sette", "otto", "nove", "dieci", "undici", "dodici"};
std::string in_lettere(int n) { return n >= 0 && n <= 12 ? NUMERI[n] : std::to_string(n); }
bool vicino_a_un_campo(const Teatro& te, V3 p, double r) { return std::any_of(te.campi.begin(), te.campi.end(), [&](const auto& c) { return std::hypot(c.x - p.x, c.y - p.y) < r; }); }
}  // namespace

// Gli ospedali da campo: dietro il Piave quasi sempre una villa con le sue barchesse, e le tende nel parco [F]. Non si spostano di tre settimane in tre settimane come il resto.
// Tre luoghi vengono dalle fonti (Montebelluna, Casella d'Asolo, Conegliano); gli altri, le distanze fra cinque e tredici chilometri e la pianta sono stime. Possono stare
// a due passi da una batteria: capitava, e chi li dirigeva se ne lamentava [F: il n. 092 a Romans]. docs/ricerca/32
static void ospedali(const Teatro& te, std::vector<Retrovia>& r) {
    const std::size_t altre = r.size();
    auto prova = [&](V3 qui, Casuale& k, int numero, const char* dove, double largo, bool chi) {
        for (int t = 0; t < 40; ++t) {
            const double g = 2.4 * t + k.uniforme(0, 0.6), l = largo * std::sqrt(t / 40.0);
            const V3 p = qui + V3{l * std::cos(g), l * std::sin(g), 0};
            const auto q = te.qui(p.x, p.y);
            const double d0 = te.dal_fronte(p.x, p.y);
            if (q.fiume < 85 || q.strada < 58 || q.strada > 900 || q.ferro < 80 || q.paese_d < 1.12 || te.terreno(p.x, p.y) == Terreno::acqua || vicino_a_un_campo(te, p, 640) || (d0 > 0) != chi || std::abs(d0) < 4200) continue;
            if (std::any_of(r.begin(), r.end(), [&](const Retrovia& x) { return std::hypot(x.p.x - p.x, x.p.y - p.y) < x.raggio + 75; })) continue;
            Retrovia x;
            x.tipo = Retro::ospedale, x.p = p, x.raggio = 62, x.nostra = chi, x.numero = numero, x.dove = dove, x.quanti = 4 + 2 * static_cast<int>(k.uniforme(0, 3)), x.seme = static_cast<std::uint32_t>(k.prossimo() >> 33);
            const Appezzamento a = Appezzamento::in(p.x, p.y);
            x.prua = std::atan2(a.sx, a.cx) + PI / 2 * std::floor(k.uniforme(0, 4));
            r.push_back(std::move(x));
            return;
        }
    };
    const struct { double lat, lon; int numero; const char* dove; bool chi; } NOTI[]{{45.775, 12.045, 184, "di Montebelluna", true}, {45.790, 11.945, 42, "di Casella d'Asolo", true}, {45.887, 12.297, 0, "di Conegliano", false}};
    for (const auto& n : NOTI) {
        Casuale k(static_cast<std::uint64_t>(n.lon * 1e4));
        const auto q = te.da_geo(n.lat, n.lon);
        prova({q.x, q.y, 0}, k, n.numero, n.dove, 2600, n.chi);
    }
    double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
    for (const auto& n : te.fronte.n) x0 = std::min(x0, n.x), x1 = std::max(x1, n.x), y0 = std::min(y0, n.y), y1 = std::max(y1, n.y);
    constexpr double PASSO_O = 5600;
    for (int j = static_cast<int>(std::floor((y0 - 13000) / PASSO_O)); j * PASSO_O < y1 + 13000; ++j)
        for (int i = static_cast<int>(std::floor((x0 - 13000) / PASSO_O)); i * PASSO_O < x1 + 13000; ++i) {
            Casuale k(static_cast<std::uint64_t>(i + 512) * 7127 + static_cast<std::uint64_t>(j + 512) * 31 + 5);
            const V3 qui{(i + k.uniforme(0.2, 0.8)) * PASSO_O, (j + k.uniforme(0.2, 0.8)) * PASSO_O, 0};
            const double d0 = te.dal_fronte(qui.x, qui.y), dado = k.uniforme();
            if (std::abs(d0) < 5000 || std::abs(d0) > 13000 || dado > 0.55 || qui.x < te.ovest || qui.x > te.est_guerra || qui.y < te.sud_guerra || qui.y > te.nord) continue;
            if (std::any_of(r.begin() + static_cast<std::ptrdiff_t>(altre), r.end(), [&](const Retrovia& x) { return std::hypot(x.p.x - qui.x, x.p.y - qui.y) < 3000; })) continue;
            prova(qui, k, 0, "", 900, d0 > 0);
        }
}

namespace {
constexpr double LONTANO = 13000;
constexpr int RESTA = 21;                                          // giorni: ogni gruppo resta tre settimane, e non si muovono tutti insieme
struct Celle { int i0, i1, j0, j1; };
Celle celle(const Teatro& te) {
    double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
    for (const auto& n : te.fronte.n) x0 = std::min(x0, n.x), x1 = std::max(x1, n.x), y0 = std::min(y0, n.y), y1 = std::max(y1, n.y);
    return {static_cast<int>(std::floor((std::max(te.ovest, x0 - LONTANO)) / CELLA)), static_cast<int>(std::floor((std::min(te.est_guerra, x1 + LONTANO)) / CELLA)),
            static_cast<int>(std::floor((std::max(te.sud_guerra, y0 - LONTANO)) / CELLA)), static_cast<int>(std::floor((std::min(te.nord, y1 + LONTANO)) / CELLA))};
}
bool buono(const Teatro& te, V3 p, double largo) {
    const auto q = te.qui(p.x, p.y);
    return q.fiume > largo + 25 && q.strada > largo * 0.6 + 12 && q.ferro > largo + 12 && q.paese_d > 1.12 && te.terreno(p.x, p.y) != Terreno::acqua && !vicino_a_un_campo(te, p, 620);
}
double verso_il_nemico(const Teatro& te, V3 p, bool nostra) {
    const double e = 400;
    V3 g{te.dal_fronte(p.x + e, p.y) - te.dal_fronte(p.x - e, p.y), te.dal_fronte(p.x, p.y + e) - te.dal_fronte(p.x, p.y - e), 0};
    g = norma(g) > 1 ? unita(g) * (nostra ? -1.0 : 1.0) : V3{1, 0, 0};
    return std::atan2(g.y, g.x);
}
std::uint64_t cella_(int i, int j) { return static_cast<std::uint64_t>(i + 4096) * 8209 + static_cast<std::uint64_t>(j + 4096); }
double sfasa_(std::uint64_t cella) { return static_cast<double>(cella * 2654435761u % RESTA); }

bool nella_cella(const Teatro& te, int i, int j, std::uint64_t periodo, Retrovia& x, bool solo_fuoco = false) {
    const std::uint64_t cella = cella_(i, j);
    Casuale k(cella * 6151 + periodo);
    const V3 qui{(i + k.uniforme(0.15, 0.85)) * CELLA, (j + k.uniforme(0.15, 0.85)) * CELLA, 0};
    const double dado = k.uniforme();
    if (solo_fuoco && dado >= 0.59) return false;      // né batteria né deposito, dovunque sia: inutile misurare quanto è lontana la linea
    const double d0 = te.dal_fronte(qui.x, qui.y), d = std::abs(d0);
    if (d < 900 || d > LONTANO) return false;
    const double pb = d < 1400 ? 0.12 : d < 5200 ? 0.38 : d < 7000 ? 0.12 : 0.0, pa = d < 3200 ? 0.0 : 0.13, pd = d < 4200 ? 0.0 : 0.07, pp = d < 2800 ? 0.0 : 0.09;
    if (dado < pb) x.tipo = Retro::batteria, x.raggio = 62, x.quanti = k.uniforme() < 0.72 ? 4 : 6, x.finta = k.uniforme() < 0.14, x.coperta = !x.finta && k.uniforme() < 0.38;
    else if (dado < pb + pa) x.tipo = Retro::accampamento, x.raggio = 85, x.quanti = 16 + 4 * static_cast<int>(k.uniforme(0, 8));
    else if (dado < pb + pa + pd) x.tipo = Retro::deposito, x.raggio = 80, x.quanti = 8 + 2 * static_cast<int>(k.uniforme(0, 5));
    else if (dado < pb + pa + pd + pp) x.tipo = Retro::parco, x.raggio = 60, x.quanti = 10 + 2 * static_cast<int>(k.uniforme(0, 9));
    else return false;
    if (solo_fuoco && x.tipo != Retro::batteria && x.tipo != Retro::deposito) return false;
    x.nostra = d0 > 0, x.seme = static_cast<std::uint32_t>(k.prossimo() >> 33);
    for (int t = 0; t < 14; ++t) {
        const double g = k.uniforme(0, 2 * PI), l = 26.0 * t;
        x.p = qui + V3{l * std::cos(g), l * std::sin(g), 0};
        if (buono(te, x.p, x.raggio * 0.72)) break;
        x.p.z = -1;
    }
    if (x.p.z < 0) return false;
    x.prua = verso_il_nemico(te, x.p, x.nostra) + k.uniforme(-0.25, 0.25);
    if (x.tipo != Retro::batteria) {               // campi e depositi si allineano ai fossi del campo in cui stanno
        const Appezzamento a = Appezzamento::in(x.p.x, x.p.y);
        const double solchi = std::atan2(a.sx, a.cx);
        x.prua = solchi + PI / 2 * std::round((x.prua - solchi) / (PI / 2));
    }
    const double inizio = static_cast<double>(periodo) * RESTA - sfasa_(cella);
    x.chi = static_cast<std::int64_t>(cella * 4096 + periodo), x.dal = static_cast<int>(std::ceil(inizio)), x.al = static_cast<int>(std::ceil(inizio + RESTA));
    return true;
}
}  // namespace

std::vector<Retrovia> retrovie_fra(const Teatro& te, int da, int a) {
    std::vector<Retrovia> r;
    const Celle c = celle(te);
    for (int j = c.j0; j <= c.j1; ++j)
        for (int i = c.i0; i <= c.i1; ++i) {
            const double s = sfasa_(cella_(i, j));
            if (std::abs(te.dal_fronte((i + 0.5) * CELLA, (j + 0.5) * CELLA)) > LONTANO + CELLA) continue;
            for (auto p = static_cast<std::uint64_t>((da + s) / RESTA); p <= static_cast<std::uint64_t>((a + s) / RESTA); ++p)
                if (Retrovia x; nella_cella(te, i, j, p, x, true)) r.push_back(std::move(x));
        }
    return r;
}

bool campo_libero(const Teatro& te, V3 p, double raggio) { return buono(te, p, raggio * 0.72); }

bool altre_piazzole(const Teatro& te, Retrovia& r, int volta, const Linea* linea) {
    Casuale k(r.seme * 10007ull + static_cast<std::uint64_t>(volta) * 7919 + 3);
    for (int t = 0; t < 40; ++t) {
        const double g = k.uniforme(0, 2 * PI), l = k.uniforme(420, 1300);
        const V3 p = r.p + V3{l * std::cos(g), l * std::sin(g), 0};
        const double d = linea ? linea->dal(p.x, p.y) : te.dal_fronte(p.x, p.y);
        if ((d > 0) != r.nostra || std::abs(d) < 1000 || std::abs(d) > 7000 || !buono(te, p, r.raggio * 0.72)) continue;
        r.p = p, r.prua = verso_il_nemico(te, p, r.nostra) + k.uniforme(-0.25, 0.25);
        return true;
    }
    return false;
}

std::vector<Retrovia> retrovie_del(const Teatro& te, int giorno) {
    std::vector<Retrovia> r;
    const Celle c = celle(te);
    for (int j = c.j0; j <= c.j1; ++j)
        for (int i = c.i0; i <= c.i1; ++i)
            if (Retrovia x; nella_cella(te, i, j, static_cast<std::uint64_t>((giorno + sfasa_(cella_(i, j))) / RESTA), x)) r.push_back(std::move(x));
    // i treni: ogni giorno altri, sui binari a più di quattro chilometri dalla linea
    for (std::size_t f = 0; f < te.ferrovie.size(); ++f) {
        const auto& n = te.ferrovie[f].n;
        double corsa = 0, prossimo = 1500 + 6000 * grana(static_cast<int>(f), giorno, 661);
        for (std::size_t i = 0; i + 1 < n.size(); ++i) {
            const V3 a{n[i].x, n[i].y, 0}, b{n[i + 1].x, n[i + 1].y, 0};
            const double l = norma(b - a);
            while (prossimo < corsa + l) {
                const double u = (prossimo - corsa) / l;
                const V3 p = a + (b - a) * u;
                const double d = te.dal_fronte(p.x, p.y);
                Retrovia x;
                x.tipo = Retro::treno, x.p = p, x.prua = std::atan2(b.y - a.y, b.x - a.x), x.nostra = d > 0;
                x.quanti = 7 + static_cast<int>(8 * grana(static_cast<int>(i), giorno, 663)), x.raggio = 5.2 * x.quanti;
                x.seme = static_cast<std::uint32_t>(grana(static_cast<int>(prossimo), giorno, 665) * 1e6) + 3;
                if (std::abs(d) > 4000 && std::abs(d) < 22000 && u * l > x.raggio + 12 && (1 - u) * l > x.raggio + 12 && te.qui(p.x, p.y).fiume > x.raggio + 20) r.push_back(std::move(x));
                prossimo += 5000 + 7000 * grana(static_cast<int>(i), static_cast<int>(f) + giorno, 667);
            }
            corsa += l;
        }
    }
    ospedali(te, r);
    return r;
}

void Retrovia::sgombra(Campagna& camp) const {      // dove si è scavato non restano alberi
    for (const auto& c : cose) if (c.tipo == Arredo::piazzola || c.tipo == Arredo::fossa || c.tipo == Arredo::mucchio) camp.sgombra(c.pos, c.pos, std::hypot(c.semi.x, c.semi.y) + 0.6);
}
// La fila com'è all'inizio; poi la muove Scena::marcia
int Retrovia::uomini_a_terra() const {
    int n = 0;
    for (const auto& c : cose) if (c.tipo == Arredo::plotone) n += std::popcount(c.caduti);
    return n;
}
void Retrovia::in_fila() {
    if (marcia.fanti)
        for (int i = 0; i < quanti; ++i) {
            Cosa c;
            c.tipo = Arredo::plotone, c.sparsi = marcia.sparsi, c.sella = marcia.sella, c.semi = marcia.sparsi ? V3{7.0, 32.0, 0.92} : c.sella == Sella::bici ? V3{10.0, 1.0, 0.92} : c.sella != Sella::piedi ? V3{1.1, 0.8, 0.75} : V3{2.6, 1.35, 0.92}, c.pos = p, c.prua = prua, c.fase = 0.41 * i;
            c.seme = seme * 41 + static_cast<std::uint32_t>(i) * 13, c.seme = (c.seme & ~(1u << 20)) | (nostra ? 0 : 1u << 20);
            cose.push_back(c);
            if (marcia.sparsi) dietro.push_back(55.0 * (i / 4) + 9.0 * (i % 2)), di_lato.push_back((i % 4 - 1.5) * 68.0);      // quattro plotoni affiancati, un'ondata dietro l'altra
            else if (marcia.sella == Sella::bici) dietro.push_back(24.0 * i + 10.0 * (i / 3));      // tre plotoni per compagnia
            else if (marcia.sella != Sella::piedi) dietro.push_back(18.0 * i);
            else dietro.push_back(7.2 * i + 9.0 * (i / 4));      // ogni quattro plotoni un distacco: le compagnie [S]
        }
    if (marcia.fanti) return;
    const double capo = marcia.treno ? 6.4 : 0, passo_ = marcia.treno ? 9.8 : marcia.motori ? 21.0 : 13.5;
    for (int i = 0; i < quanti + (marcia.treno ? 1 : 0); ++i) {
        Cosa c;
        c.tipo = marcia.treno ? (i ? Arredo::vagone : Arredo::locomotiva) : marcia.motori ? Arredo::autocarro : Arredo::traino;
        c.semi = c.tipo == Arredo::vagone ? V3{4.4, 1.35, 1.75} : c.tipo == Arredo::locomotiva ? V3{6.0, 1.4, 1.95} : c.tipo == Arredo::autocarro ? V3{2.78, 0.95, 1.35} : V3{3.25, 0.95, 1.10};
        c.seme = seme * 31 + static_cast<std::uint32_t>(i) * 7 + (nostra ? 0 : 1u << 20), c.fase = 0.37 * i;
        c.pos = p, c.prua = prua;
        cose.push_back(c), dietro.push_back(capo * (i > 0) + passo_ * i);
    }
    if (marcia.treno || marcia.motori) return;
    for (int i = 0, n = static_cast<int>(seme % 4) * 2; i < n; ++i) {        // in coda, i muli col basto: il rancio e le cartucce per chi sta dove i carri non arrivano. Quanti, è una stima [S]
        Cosa c;
        c.tipo = Arredo::soma, c.semi = {1.25, 0.75, 0.95}, c.seme = seme * 37 + static_cast<std::uint32_t>(i) * 11, c.seme = (c.seme & ~(1u << 20)) | (nostra ? 0 : 1u << 20), c.fase = 0.53 * i, c.pos = p, c.prua = prua;
        cose.push_back(c), dietro.push_back(passo_ * (quanti - 1) + 9.0 + 4.2 * i);
    }
}
// Un colpo vicino, un motore addosso: la pariglia si impunta e scarta. Una su dodici finisce nel fosso col carro [S]
bool Retrovia::spaventa(std::size_t i, double quanto, Casuale& k) {
    auto& c = cose[i];
    if (!c.bestie() || c.rotta > 0.6) return false;
    const bool nuova = c.paura <= 0;
    c.paura = std::max(c.paura, quanto);
    if (!nuova || c.tipo != Arredo::traino || k.uniforme() > 1 / 12.0) return false;
    c.rotta = 0.7;
    return true;
}
void Retrovia::monta(const Teatro& te, Campagna& camp) {
    if (montata) return;
    montata = true;
    if (tipo == Retro::convoglio) return in_fila();
    Casuale k(seme * 7919ull + 13);
    const V3 ax{std::cos(prua), std::sin(prua), 0}, ay{-ax.y, ax.x, 0};
    auto qui = [&](double u, double v) { return p + ax * u + ay * v; };
    auto sgombro = [&](V3 q, double r) {               // non dentro una casa, non attraverso un tronco
        for (int j = Campagna::quadro(q.y - r - 10); j <= Campagna::quadro(q.y + r + 10); ++j)
            for (int i = Campagna::quadro(q.x - r - 10); i <= Campagna::quadro(q.x + r + 10); ++i) {
                const Quadro& c = camp.in(i, j);
                for (const auto& s : c.case_) if (std::hypot(s.pos.x - q.x, s.pos.y - q.y) < std::hypot(s.semi.x, s.semi.y) + r) return false;
                for (const auto& a : c.piante) if (std::hypot(a.p.x - q.x, a.p.y - q.y) < (a.tipo == Verde::siepe ? 1.2 : a.r * 0.5) + r) return false;
            }
        return te.qui(q.x, q.y).fiume > r + 3 && te.terreno(q.x, q.y) != Terreno::acqua;
    };
    auto libera_da_case = [&](V3 q, double r) {        // per una catasta gli alberi si tagliano, le case no
        for (int j = Campagna::quadro(q.y - r - 10); j <= Campagna::quadro(q.y + r + 10); ++j)
            for (int i = Campagna::quadro(q.x - r - 10); i <= Campagna::quadro(q.x + r + 10); ++i)
                for (const auto& s : camp.in(i, j).case_) if (std::hypot(s.pos.x - q.x, s.pos.y - q.y) < std::hypot(s.semi.x, s.semi.y) + r) return false;
        return te.terreno(q.x, q.y) != Terreno::acqua;
    };
    auto metti = [&](Arredo t, double u, double v, double giro, V3 semi, bool comunque = false) {
        V3 q = qui(u, v);
        const double r = std::hypot(semi.x, semi.y);
        if (comunque) camp.sgombra(q, q, r + 0.6);
        else if (!sgombro(q, 0.85 * r)) {              // un albero o una siepe: ci si sposta di qualche passo
            bool trovato = false;
            for (int i = 0; i < 12 && !trovato; ++i) {
                const double g = i * PI / 3 + 0.4, l = i < 6 ? 2.0 : 4.0;
                if (const V3 w = qui(u + l * std::cos(g), v + l * std::sin(g)); sgombro(w, 0.85 * r) && std::none_of(cose.begin(), cose.end(), [&](const Cosa& c) { return std::hypot(c.pos.x - w.x, c.pos.y - w.y) < 0.75 * (std::hypot(c.semi.x, c.semi.y) + r); })) q = w, trovato = true;
            }
            if (!trovato) return false;
        }
        cose.push_back({t, a_terra(q), prua + giro, semi, static_cast<std::uint32_t>(k.prossimo() >> 40)});
        return true;
    };
    auto di_chi = [&] { auto& s = cose.back().seme; s = (s & ~(1u << 20)) | (nostra ? 0 : 1u << 20); };
    // Cavalli e muli legati alla corda, sei per filare, in disparte e lontani dalla strada; la terra attorno è pesta
    auto alla_corda = [&](double u, double v, int file) {
        for (int i = 0; i < file; ++i) {
            const V3 q = qui(u - 7.0 * i, v);
            if (const auto z = te.qui(q.x, q.y); z.strada < 9 || z.fiume < 12) continue;
            if (!metti(Arredo::filare, u - 7.0 * i, v, PI / 2, {5.2, 1.9, 0.95})) continue;
            di_chi();
            const V3 a = cose.back().pos, l = cose.back().asse() * 5.0, dietro_ = cose.back().fianco() * -1.6;
            sentieri.push_back({a - l + dietro_, a + l + dietro_, 1.7});
        }
    };
    auto cucina = [&](double u, double v, double giro) { if (metti(Arredo::cucina, u, v, giro, {1.7, 0.95, 1.15})) di_chi(); };
    auto pista = [&](V3 a, V3 b, double r) { sentieri.push_back({a, b, r}); };
    auto alla_strada = [&](V3 da) {                    // la via più corta fino alla strada maestra, se ce n'è una a tiro
        double meglio = te.qui(da.x, da.y).strada;
        V3 q = da, prima = da;
        for (int passo = 0; passo < 9 && meglio > 6 && meglio < 1e8; ++passo) {
            V3 scelto = q;
            for (int i = 0; i < 16; ++i) {
                const double g = i * PI / 8, l = std::clamp(meglio * 0.8, 6.0, 70.0);
                const V3 w = q + V3{l * std::cos(g), l * std::sin(g), 0};
                if (const auto z = te.qui(w.x, w.y); z.strada < meglio && z.fiume > 3) meglio = z.strada, scelto = w;
            }
            if (norma(scelto - q) < 1) break;
            prima = q, q = scelto, pista(prima, q, 1.5);
        }
    };
    switch (tipo) {
        case Retro::batteria: {
            const Pezzo che = pezzo_di(nostra, quanti, seme);
            const bool pesante = bocca_di(che).pesante;
            const double passo = quanti > 4 ? 16 : 20, da = -passo * (quanti - 1) / 2;
            V3 indietro = qui(-15, da - 8);
            for (int i = 0; i < quanti; ++i) {
                const double v = da + passo * i + k.uniforme(-2, 2), u = k.uniforme(-3.5, 3.5);
                metti(finta ? Arredo::fossa : Arredo::piazzola, u, v, k.uniforme(-0.06, 0.06), !finta && pesante ? V3{4.3, 4.1, 0.95} : V3{3.3, 3.3, 0.95}, true);
                cose.back().pezzo = che, di_chi();
                if (coperta) cose.push_back({Arredo::rete, a_terra(qui(u, v)), prua + k.uniforme(-0.1, 0.1), pesante ? V3{6.4, 5.4, 2.3} : V3{5.0, 4.6, 1.55}, static_cast<std::uint32_t>(k.prossimo() >> 40)});
                if (finta) continue;
                if (!coperta || i % 2) pista(qui(u + 5.0, v), qui(u + 10.5, v + k.uniforme(-0.6, 0.6)), coperta ? 1.1 : 2.1);       // l'erba bruciata davanti alla bocca
                const V3 q = qui(-14 + k.uniforme(-1.5, 1.5), v);
                pista(indietro, q, coperta ? 0.55 : 1.0), pista(q, qui(u - 3.5, v), 0.5), indietro = q;
                metti(Arredo::cassa, u - 4.6, v + 1.8, 0.2 * i, {0.55, 0.35, 0.30}), metti(Arredo::cassa, u - 4.9, v - 1.4, 0.3 * i, {0.55, 0.35, 0.30});
            }
            for (int i = 0; i < 3; ++i) metti(Arredo::ricovero, -22 + k.uniforme(-3, 3), da + passo * (0.4 + i * (quanti - 1) / 2.0 * 0.8), PI, {2.6, 1.9, 0.9});
            if (!finta) alla_strada(indietro);
            break;
        }
        case Retro::accampamento: {
            const int per_fila = 8, file = (quanti + per_fila - 1) / per_fila;
            const double du = 11.5, dv = 9.0;
            int n = 0;
            for (int f = 0; f < file; ++f) {
                const double u = (f - (file - 1) / 2.0) * du;
                for (int i = 0; i < per_fila && n < quanti; ++i, ++n) {
                    const double v = (i - 3.5) * dv + k.uniforme(-0.5, 0.5);
                    if (nostra) metti(Arredo::conica, u + k.uniforme(-0.5, 0.5), v, k.uniforme(-0.3, 0.3), {2.45, 2.45, 1.45});
                    else metti(Arredo::tendina, u + k.uniforme(-0.4, 0.4), v, k.uniforme(-0.06, 0.06), {2.9, 1.9, 1.05});
                }
                pista(qui(u + du / 2, -4.2 * dv), qui(u + du / 2, 4.2 * dv), 0.9);
            }
            const double fondo = -(file / 2.0 + 0.9) * du;
            for (int i = 0; i < 2; ++i) metti(Arredo::baracca, fondo - 6, -16 + 28 * i, 0, {2.6, 5.5, 1.75});
            for (int i = 0; i < 4; ++i) metti(Arredo::carro, fondo - 7, 22 + 4.2 * i, k.uniforme(-0.1, 0.1), {2.1, 0.95, 1.15});
            cucina(fondo - 6, -2.5, 0.2), alla_corda(fondo - 17, 8, quanti > 28 ? 2 : 1);
            pista(qui(fondo, -4.2 * dv), qui(fondo, 4.4 * dv), 1.6), pista(qui(fondo, 0), qui((file / 2.0) * du, 0), 1.2);
            alla_strada(qui(fondo, 4.4 * dv));
            break;
        }
        case Retro::deposito: {
            const int per = quanti / 2;
            for (int f = 0; f < 2; ++f)
                for (int i = 0; i < per; ++i) metti(Arredo::mucchio, f ? 13.0 : -13.0, (i - (per - 1) / 2.0) * 15.5 + k.uniforme(-0.6, 0.6), k.uniforme(-0.04, 0.04), {3.2, 4.4, 1.1}, te.qui(qui(f ? 13.0 : -13.0, (i - (per - 1) / 2.0) * 15.5).x, qui(f ? 13.0 : -13.0, (i - (per - 1) / 2.0) * 15.5).y).fiume > 12 && libera_da_case(qui(f ? 13.0 : -13.0, (i - (per - 1) / 2.0) * 15.5), 6.0));        // lontane una dall'altra: se ne salta una…
            const double l = per * 15.5 / 2 + 6;
            pista(qui(0, -l), qui(0, l), 2.2), pista(qui(-24, -l), qui(24, -l), 1.5), pista(qui(-24, l), qui(24, l), 1.5);
            metti(Arredo::baracca, -26, -l + 10, 0, {2.6, 5.5, 1.75});
            for (int i = 0; i < 3; ++i) metti(Arredo::carro, 1.8 * (i % 2 ? 1 : -1), -l + 8 + 9 * i, PI / 2, {2.1, 0.95, 1.15});
            alla_corda(-32, 6, 1);
            alla_strada(qui(0, l));
            break;
        }
        case Retro::parco: {
            const int file = quanti > 16 ? 3 : 2, per = (quanti + file - 1) / file;
            for (int i = 0; i < quanti; ++i) metti(Arredo::carro, (i / per - (file - 1) / 2.0) * 9.0 + k.uniforme(-0.3, 0.3), (i % per - (per - 1) / 2.0) * 3.4, k.uniforme(-0.05, 0.05), {2.1, 0.95, 1.15});
            for (int i = 0; i < 2; ++i) metti(Arredo::baracca, -24, -12 + 24 * i, 0, {2.6, 5.5, 1.75});
            const double l = per * 1.7 + 6;
            for (int i = 0; i < 12; ++i) metti(Arredo::fusto, 21 + 0.95 * (i % 3), l - 3.0 + 0.95 * (i / 3), 0, {0.30, 0.30, 0.45}, true);      // la benzina per gli autocarri: in disparte, come si doveva
            for (int f = 0; f <= file; ++f) pista(qui((f - file / 2.0) * 9.0, -l), qui((f - file / 2.0) * 9.0, l), 1.7);
            for (int i = 0; i < std::clamp(quanti / 6, 2, 4); ++i) alla_corda(-34 - 7.0 * (i / 2), i % 2 ? 8.5 : -8.5, 1);       // una pariglia per carro sarebbe di più: le altre sono al lavoro [S]
            cucina(-24, 0, 0);
            alla_strada(qui(0, l));
            break;
        }
        case Retro::treno: {
            const double L = 9.8;
            for (int i = 0; i <= quanti; ++i) {
                const double u = (quanti / 2.0 - i) * L;
                cose.push_back({i ? Arredo::vagone : Arredo::locomotiva, qui(i ? u : u + 1.6, 0), prua, i ? V3{4.4, 1.35, 1.75} : V3{6.0, 1.4, 1.95}, static_cast<std::uint32_t>(k.prossimo() >> 40)});
            }
            break;
        }
        case Retro::convoglio: break;                      // in_fila()
        case Retro::ospedale: {                            // la villa in fondo alla corte, le barchesse ai lati, le tende nel parco; appartata, la tenda dell'isolamento [F: l'ospedale 211 e la pianta della CRI]
            auto muro = [&](Arredo t, double u, double v, double giro, V3 semi) { if (const V3 q = qui(u, v); libera_da_case(q, 0.9 * std::hypot(semi.x, semi.y))) metti(t, u, v, giro, semi, true); };
            muro(Arredo::villa, -30, 0, 0, {5.6, 8.4, 4.5});
            for (double l : {1.0, -1.0}) muro(Arredo::barchessa, -27, l * 20.5, 0, {3.3, 9.0, 2.7});
            const V3 larga = nostra ? V3{5.5, 4.5, 2.1} : V3{4.6, 3.0, 1.6};
            for (int i = 0; i < quanti; ++i) metti(Arredo::corsia, 12.0 + 15.5 * (i / 4), (i % 4 < 2 ? -1 : 1) * (i % 2 ? 22.0 : 9.0) + k.uniforme(-0.3, 0.3), k.uniforme(-0.02, 0.02), larga, true);
            metti(Arredo::corsia, -6, 12, PI / 2, {2.1, 2.1, 1.45}, true);                                             // la medicazione, vicino all'ingresso
            metti(nostra ? Arredo::conica : Arredo::tendina, 41, -34, 0.3, nostra ? V3{2.45, 2.45, 1.45} : V3{2.9, 1.9, 1.05});
            metti(Arredo::baracca, -9, -33, PI / 2, {2.6, 5.5, 1.75});                                                      // cucina e lavanderia
            metti(Arredo::pennone, -15, 0, 0, {0.08, 0.08, 4.8}, true);
            const int mezzi = nostra ? 2 + static_cast<int>(k.uniforme(0, 2.99)) : 3;
            for (int i = 0; i < mezzi; ++i) nostra ? metti(Arredo::autolettiga, -11 + 0.3 * i, -7.5 - 3.1 * i, k.uniforme(-0.05, 0.05), {2.45, 0.87, 1.27}) : metti(Arredo::carro, -11, -7.5 - 3.2 * i, k.uniforme(-0.06, 0.06), {2.1, 0.95, 1.15});
            if (nostra && k.uniforme() < 0.6) metti(Arredo::carro, -12, -21, 0.1, {2.1, 0.95, 1.15});
            for (int i = 0; i < 4; ++i) metti(Arredo::cassa, -3.5 + 0.9 * (i % 2), 15.2 + 0.8 * (i / 2), 0.1 * i, {0.42, 0.30, 0.22});
            const double fondo = 12.0 + 15.5 * ((quanti - 1) / 4) + 8;
            pista(qui(-22, 0), qui(fondo, 0), 1.9), pista(qui(-13, -24), qui(-13, 22), 1.7), pista(qui(4, -28), qui(4, 28), 1.0);
            if (quanti > 4) pista(qui(19.8, -28), qui(19.8, 28), 0.9);
            if (!nostra) alla_corda(-20, -40, 1);                                                           // i cavalli dei carri dei feriti
            for (auto& c : cose) c.croce = nostra ? 1 : 2;
            alla_strada(qui(fondo, 0));
            break;
        }
    }
    if (resto < 1) {                                       // le cataste consumate, o bruciate la settimana prima: si toglie dal fondo, le altre restano dov'erano
        int via = static_cast<int>((1 - resto) * quanti + 0.5);
        for (std::size_t i = cose.size(); i-- > 0 && via > 0;) if (cose[i].tipo == Arredo::mucchio) cose.erase(cose.begin() + static_cast<std::ptrdiff_t>(i)), --via;
    }
    gia = guasti;
    for (int n = guasti; auto& c : cose) if (n > 0 && c.tipo == Arredo::piazzola) c.rotta = 0.85, --n;
    const Arredo di[]{finta ? Arredo::fossa : Arredo::piazzola, nostra ? Arredo::conica : Arredo::tendina, Arredo::mucchio, Arredo::carro, Arredo::vagone, Arredo::corsia, Arredo::traino};      // quante ce ne sono stanno davvero
    quanti = std::max(1, static_cast<int>(std::count_if(cose.begin(), cose.end(), [&](const Cosa& c) { return c.tipo == di[static_cast<std::size_t>(tipo)]; })));
}

int Retrovia::fuori() const {
    int n = 0;
    for (const auto& c : cose)
        n += (c.tipo == Arredo::piazzola || c.tipo == Arredo::mucchio || c.tipo == Arredo::vagone || c.tipo == Arredo::locomotiva || c.tipo == Arredo::traino || c.tipo == Arredo::autocarro) && (c.rotta > 0.6 || c.bruciato > 0.5);
    return n;
}

std::string Retrovia::nome() const {
    switch (tipo) {
        case Retro::batteria: return finta ? "una batteria finta, con le piazzole vuote" : "una batteria di " + in_lettere(quanti) + (quanti == 1 ? " pezzo da " : " pezzi da ") + bocca_di(pezzo_di(nostra, quanti, seme)).nome + (coperta ? " sotto le reti" : "");
        case Retro::accampamento: return "un accampamento di " + std::to_string(quanti) + " tende";
        case Retro::deposito: return "un deposito di munizioni con " + in_lettere(quanti) + " cataste";
        case Retro::parco: return "un parco di " + std::to_string(quanti) + " carri";
        case Retro::treno: return "un treno di " + in_lettere(quanti) + " vagoni";
        case Retro::convoglio:
            if (marcia.sella == Sella::bici) return "una colonna di bersaglieri ciclisti, " + std::to_string(quanti * Cosa::FANTI) + " uomini";
            if (marcia.sella == Sella::moto) return quanti == 1 ? "un portaordini in motocicletta" : in_lettere(quanti) + " portaordini in motocicletta";
            if (marcia.sella == Sella::mitraglia) return "una sezione di " + in_lettere(quanti) + " motomitragliatrici";
            if (marcia.fanti) return (marcia.sparsi ? "un attacco di fanteria in ordine sparso, " : "una colonna di fanteria in marcia, ") + std::to_string(quanti * Cosa::FANTI) + " uomini";
            return cose.empty() || cose[0].tipo == Arredo::locomotiva ? "un treno in marcia" : "una colonna di " + in_lettere(quanti) + (cose[0].tipo == Arredo::autocarro ? " autocarri" : " carri");
        case Retro::ospedale: return numero ? "l'ospedale da campo n. " + std::string(numero < 100 ? "0" : "") + std::to_string(numero) + " " + dove : dove.empty() ? "un ospedale da campo, con la croce rossa sui tetti delle tende" : "l'ospedale " + dove;
    }
    return "";
}
double Retrovia::minuto() const {
    switch (tipo) {
        case Retro::batteria: return finta ? 0.9 : coperta ? 0.75 : 1.1;
        case Retro::accampamento: return 1.5;
        case Retro::deposito: return 1.6;
        case Retro::parco: return 1.2;
        case Retro::treno: return 2.0;
        case Retro::ospedale: return 1.7;
        case Retro::convoglio: return 1.4;
    }
    return 1;
}

std::vector<Lettura> leggi_lastre(const std::vector<Lastra>& l, const std::vector<Retrovia>& r, bool nostre) {
    std::vector<Lettura> v;
    for (std::size_t i = 0; i < r.size(); ++i) {
        const Retrovia& x = r[i];
        if (x.nostra == nostre || x.tipo == Retro::convoglio) continue;      // chi è in marcia, quando la lastra è asciutta, è già altrove
        int meglio = -1, viste = 0;
        double fine = 1e9;
        V3 da;
        bool rilievo = false;
        for (std::size_t j = 0; j < l.size(); ++j) {
            if (!l[j].buona() || !l[j].vede({x.p.x, x.p.y, l[j].suolo})) continue;
            // quanto terreno sta in un ventesimo di millimetro, la grana della lastra: il mosso e la foschia lo allargano
            const double g = l[j].scala() * (0.05 + 0.8 * l[j].mosso) * 1e-3 / std::max(0.2, 1 - 0.8 * l[j].velo);
            if (viste++ && norma(l[j].p - da) > 0.12 * l[j].alta()) rilievo = true;
            if (g < fine) fine = g, meglio = static_cast<int>(j);
            if (viste == 1) da = l[j].p;
        }
        if (meglio < 0 || fine > x.minuto() * (rilievo ? 1.25 : 1.0) || (x.coperta && !rilievo)) continue;
        Lettura a;
        a.quale = static_cast<int>(i), a.tipo = x.tipo, a.p = x.p, a.raggio = x.raggio, a.lastra = meglio, a.rilievo = rilievo, a.finta = x.finta && rilievo;
        Retrovia detto = x;
        detto.finta = a.finta;             // chi non l'ha vista in rilievo ci casca
        a.testo = detto.nome();
        v.push_back(std::move(a));
    }
    return v;
}

std::string elenco(const std::vector<Lettura>& l) {
    std::string s;
    auto quante = [&](auto&& quali, const char* una, const char* tante) {
        const int n = static_cast<int>(std::count_if(l.begin(), l.end(), quali));
        if (n) s += (s.empty() ? "" : ", ") + (n == 1 ? std::string(una) : in_lettere(n) + " " + tante);
    };
    quante([](const Lettura& a) { return a.tipo == Retro::batteria && !a.finta; }, "una batteria", "batterie");
    quante([](const Lettura& a) { return a.tipo == Retro::batteria && a.finta; }, "una batteria finta", "batterie finte");
    quante([](const Lettura& a) { return a.tipo == Retro::accampamento; }, "un accampamento", "accampamenti");
    quante([](const Lettura& a) { return a.tipo == Retro::deposito; }, "un deposito di munizioni", "depositi di munizioni");
    quante([](const Lettura& a) { return a.tipo == Retro::parco; }, "un parco di carri", "parchi di carri");
    quante([](const Lettura& a) { return a.tipo == Retro::treno; }, "un treno fermo", "treni fermi");
    quante([](const Lettura& a) { return a.tipo == Retro::ospedale; }, "un ospedale con la croce rossa", "ospedali con la croce rossa");
    return s;
}

}  // namespace kots
