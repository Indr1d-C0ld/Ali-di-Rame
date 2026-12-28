// Che cosa c'è dentro un uomo, e che cosa gli fa un colpo. Le fonti sono nel dossier 51: Fackler 1989 per le pallottole, la prova americana sul Carcano (R9) per la frenata.
// La palla tonda da 6,5 e 8 mm va dritta per più di mezzo metro di carne: fa un foro stretto, e decide tutto quello che c'è lungo quel foro. La scheggia è larga e sfilacciata.

#include "nucleo/anatomia.hpp"

#include <algorithm>
#include <array>

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
using M = Membro;
using T = Tessuto;

const std::vector<Viscere> TUTTI{
    // testa
    {"il cranio", M::testa, 0, T::guscio, {-0.005, 0, 0.030}, {0.088, 0.072, 0.085}, false, 0.0012},
    {"il cervello", M::testa, 0, T::cervello, {-0.005, 0, 0.035}, {0.078, 0.063, 0.070}, false, 0.0030},
    {"il tronco dell'encefalo", M::testa, 0, T::midollo, {-0.030, 0, -0.030}, {0.018, 0.016, 0.030}, false, 0.0020},
    {"l'occhio sinistro", M::testa, 1, T::occhio, {0.078, 0.032, 0.005}, {0.013, 0.013, 0.013}, false, 0.0002},
    {"l'occhio destro", M::testa, -1, T::occhio, {0.078, -0.032, 0.005}, {0.013, 0.013, 0.013}, false, 0.0002},
    {"la mascella", M::testa, 0, T::osso, {0.045, 0, -0.075}, {0.045, 0.045, 0.028}, false, 0.0016},
    // collo
    {"le vertebre del collo", M::collo, 0, T::osso, {-0.020, 0, 0}, {0.020, 0.022, 0.060}, true, 0.0006},
    {"il midollo", M::collo, 0, T::midollo, {-0.028, 0, 0}, {0.008, 0.008, 0.060}, true, 0},
    {"la trachea", M::collo, 0, T::aria, {0.030, 0, 0}, {0.012, 0.011, 0.060}, true, 0.0006},
    {"la carotide sinistra", M::collo, 1, T::arteria, {0.015, 0.028, 0}, {0.006, 0.006, 0.060}, true, 0.0160},
    {"la carotide destra", M::collo, -1, T::arteria, {0.015, -0.028, 0}, {0.006, 0.006, 0.060}, true, 0.0160},
    {"la giugulare sinistra", M::collo, 1, T::vena, {0.017, 0.039, 0}, {0.006, 0.007, 0.060}, true, 0.0080},
    {"la giugulare destra", M::collo, -1, T::vena, {0.017, -0.039, 0}, {0.006, 0.007, 0.060}, true, 0.0080},
    // torace
    {"lo sterno", M::torace, 0, T::osso, {0.110, 0, 0.040}, {0.008, 0.020, 0.090}, true, 0.0004},
    {"le vertebre", M::torace, 0, T::osso, {-0.075, 0, 0}, {0.022, 0.022, 0.200}, true, 0.0008},
    {"il midollo", M::torace, 0, T::midollo, {-0.095, 0, 0}, {0.008, 0.009, 0.200}, true, 0},
    {"la scapola sinistra", M::torace, 1, T::osso, {-0.100, 0.090, 0.080}, {0.007, 0.050, 0.065}, false, 0.0005},
    {"la scapola destra", M::torace, -1, T::osso, {-0.100, -0.090, 0.080}, {0.007, 0.050, 0.065}, false, 0.0005},
    {"il cuore", M::torace, 0, T::cuore, {0.045, 0.022, -0.030}, {0.042, 0.045, 0.055}, false, 0.0700},
    {"i grandi vasi", M::torace, 0, T::arteria, {0.010, 0.008, 0.060}, {0.020, 0.022, 0.045}, false, 0.0900},
    {"l'aorta", M::torace, 0, T::arteria, {-0.045, 0.018, -0.050}, {0.012, 0.012, 0.130}, true, 0.0900},
    {"il polmone sinistro", M::torace, 1, T::polmone, {-0.005, 0.088, 0.010}, {0.085, 0.058, 0.135}, false, 0.0024},
    {"il polmone destro", M::torace, -1, T::polmone, {-0.005, -0.088, 0.010}, {0.085, 0.063, 0.135}, false, 0.0024},
    {"la succlavia sinistra", M::torace, 1, T::arteria, {0.020, 0.110, 0.145}, {0.008, 0.050, 0.008}, false, 0.0200},
    {"la succlavia destra", M::torace, -1, T::arteria, {0.020, -0.110, 0.145}, {0.008, 0.050, 0.008}, false, 0.0200},
    {"il fegato", M::torace, -1, T::pieno, {0.020, -0.070, -0.150}, {0.070, 0.075, 0.045}, false, 0.0070},
    {"la milza", M::torace, 1, T::pieno, {-0.040, 0.110, -0.145}, {0.035, 0.025, 0.035}, false, 0.0060},
    // addome
    {"le vertebre dei lombi", M::addome, 0, T::osso, {-0.060, 0, 0}, {0.025, 0.025, 0.140}, true, 0.0008},
    {"il midollo", M::addome, 0, T::midollo, {-0.084, 0, 0.060}, {0.008, 0.010, 0.080}, true, 0},
    {"l'aorta", M::addome, 0, T::arteria, {-0.026, 0.012, 0.030}, {0.010, 0.010, 0.100}, true, 0.0800},
    {"la vena cava", M::addome, 0, T::vena, {-0.026, -0.016, 0.030}, {0.012, 0.012, 0.110}, true, 0.0400},
    {"il fegato", M::addome, -1, T::pieno, {0.030, -0.070, 0.100}, {0.065, 0.075, 0.040}, false, 0.0070},
    {"lo stomaco", M::addome, 1, T::cavo, {0.040, 0.050, 0.090}, {0.040, 0.050, 0.035}, false, 0.0020},
    {"il rene sinistro", M::addome, 1, T::pieno, {-0.055, 0.065, 0.070}, {0.022, 0.028, 0.050}, false, 0.0050},
    {"il rene destro", M::addome, -1, T::pieno, {-0.055, -0.065, 0.070}, {0.022, 0.028, 0.050}, false, 0.0050},
    {"l'intestino", M::addome, 0, T::cavo, {0.035, 0, -0.010}, {0.060, 0.110, 0.085}, false, 0.0018},
    {"la vescica", M::addome, 0, T::cavo, {0.050, 0, -0.100}, {0.030, 0.035, 0.025}, false, 0.0010},
    {"il bacino", M::addome, 1, T::osso, {-0.020, 0.110, -0.080}, {0.060, 0.016, 0.055}, false, 0.0025},
    {"il bacino", M::addome, -1, T::osso, {-0.020, -0.110, -0.080}, {0.060, 0.016, 0.055}, false, 0.0025},
    {"l'iliaca sinistra", M::addome, 1, T::arteria, {0.010, 0.045, -0.085}, {0.007, 0.010, 0.045}, true, 0.0250},
    {"l'iliaca destra", M::addome, -1, T::arteria, {0.010, -0.045, -0.085}, {0.007, 0.010, 0.045}, true, 0.0250},
    // arti: scritti per il sinistro
    {"l'omero", M::braccio, 0, T::osso, {0, 0, 0}, {0.011, 0.011, 0.160}, true, 0.0006},
    {"l'arteria brachiale", M::braccio, 0, T::arteria, {0.004, -0.022, 0}, {0.004, 0.004, 0.160}, true, 0.0070},
    {"il radio", M::avambraccio, 0, T::osso, {0, 0.015, 0}, {0.008, 0.008, 0.140}, true, 0.0003},
    {"l'ulna", M::avambraccio, 0, T::osso, {-0.004, -0.015, 0}, {0.008, 0.008, 0.140}, true, 0.0003},
    {"l'arteria radiale", M::avambraccio, 0, T::arteria, {0.018, 0.013, 0}, {0.003, 0.003, 0.140}, true, 0.0018},
    {"le ossa della mano", M::mano, 0, T::osso, {0, 0, 0}, {0.010, 0.036, 0.070}, false, 0.0004},
    {"il femore", M::coscia, 0, T::osso, {0, 0.008, 0}, {0.0145, 0.0145, 0.230}, true, 0.0018},
    {"l'arteria femorale", M::coscia, 0, T::arteria, {0.020, -0.032, 0.050}, {0.005, 0.005, 0.170}, true, 0.0160},
    {"la vena femorale", M::coscia, 0, T::vena, {0.010, -0.037, 0.050}, {0.006, 0.006, 0.170}, true, 0.0070},
    {"il nervo sciatico", M::coscia, 0, T::nervo, {-0.036, -0.004, 0}, {0.007, 0.007, 0.200}, true, 0},
    {"la tibia", M::gamba, 0, T::osso, {0.018, -0.012, 0}, {0.014, 0.014, 0.210}, true, 0.0007},
    {"il perone", M::gamba, 0, T::osso, {-0.008, 0.024, 0}, {0.007, 0.007, 0.200}, true, 0.0003},
    {"l'arteria tibiale", M::gamba, 0, T::arteria, {-0.018, 0, 0}, {0.0035, 0.0035, 0.200}, true, 0.0028},
    {"le ossa del piede", M::piede, 0, T::osso, {0, 0, 0}, {0.020, 0.032, 0.105}, false, 0.0004},
};

unsigned segno_di(Membro m, int lato) { return 1u << (2 * static_cast<unsigned>(m) + (lato < 0 ? 1u : 0u)); }
}  // namespace

// segmento o + d·t contro l'organo allargato di r: entrata e uscita, in metri
bool taglia(const Viscere& g, V3 c, V3 o, V3 d, double r, double& a, double& b) {
    const V3 s = g.r + V3{r, r, r}, p{(o.x - c.x) / s.x, (o.y - c.y) / s.y, (o.z - c.z) / s.z}, q{d.x / s.x, d.y / s.y, d.z / s.z};
    const double zz = g.lungo ? 0 : 1, A = q.x * q.x + q.y * q.y + zz * q.z * q.z, B = p.x * q.x + p.y * q.y + zz * p.z * q.z, C = p.x * p.x + p.y * p.y + zz * p.z * p.z - 1;
    if (A < 1e-12) {
        if (C > 0) return false;
        a = -1e9, b = 1e9;
    } else {
        const double D = B * B - A * C;
        if (D <= 0) return false;
        const double e = std::sqrt(D);
        a = (-B - e) / A, b = (-B + e) / A;
    }
    if (g.lungo) {
        if (std::abs(q.z) < 1e-9) return std::abs(p.z) <= 1;
        double u = (-1 - p.z) / q.z, v = (1 - p.z) / q.z;
        if (u > v) std::swap(u, v);
        a = std::max(a, u), b = std::min(b, v);
    }
    return a < b;
}

const std::vector<Viscere>& organi() { return TUTTI; }

V3 sagoma(Membro m) {
    switch (m) {
        case M::testa: return {0.095, 0.078, 0.120};
        case M::collo: return {0.055, 0.060, 0.045};
        case M::torace: return {0.120, 0.170, 0.180};
        case M::addome: return {0.110, 0.160, 0.130};
        case M::braccio: return {0.048, 0.045, 0.150};
        case M::avambraccio: return {0.042, 0.040, 0.130};
        case M::mano: return {0.022, 0.045, 0.085};
        case M::coscia: return {0.080, 0.078, 0.210};
        case M::gamba: return {0.058, 0.052, 0.200};
        case M::piede: return {0.035, 0.045, 0.120};
        case M::nessuno: break;
    }
    return {0.1, 0.1, 0.1};
}

AssiMembro assi_membro(const Parte& p) {
    switch (p.membro) {
        case M::avambraccio: case M::mano: case M::coscia: case M::piede:      // seduto: stanno distesi in avanti, il tronco è dietro
            return {p.cg, p.az, p.ay, -p.ax, {p.semi.z, p.semi.y, p.semi.x}};
        case M::gamba: {                                                       // dal ginocchio in giù e in avanti, di sbieco nella sua scatola
            const V3 su = unita(p.az * p.semi.z - p.ax * p.semi.x);
            return {p.cg, unita(vett(p.ay, su)), p.ay, su, {0.058, p.semi.y, std::hypot(p.semi.x, p.semi.z) * 0.92}};
        }
        default: return {p.cg, p.ax, p.ay, p.az, p.semi};
    }
}

bool perduto(const Pilota& u, Membro m, int lato) {
    auto via = [&](Membro x) { return (u.persi & segno_di(x, lato)) != 0; };
    switch (m) {
        case M::mano: return via(M::mano) || via(M::avambraccio) || via(M::braccio);
        case M::avambraccio: return via(M::avambraccio) || via(M::braccio);
        case M::braccio: return via(M::braccio);
        case M::piede: return via(M::piede) || via(M::gamba) || via(M::coscia);
        case M::gamba: return via(M::gamba) || via(M::coscia);
        case M::coscia: return via(M::coscia);
        default: return false;
    }
}

void stacca(Pilota& u, Membro m, int lato, Casuale& c) {
    if (m < M::braccio || perduto(u, m, lato)) return;
    const std::size_t k = lato > 0 ? 0 : 1;
    u.persi |= segno_di(m, lato), u.dolore = 1;
    // l'arteria strappata si ritira e si chiude in parte da sola: perde meno di una tagliata netta [S]
    double q = 0.0010;
    switch (m) {
        case M::braccio: u.braccio[k] = u.mano[k] = 0, q = 0.0055; break;
        case M::avambraccio: u.braccio[k] = std::min(u.braccio[k], 0.15), u.mano[k] = 0, q = 0.0030; break;
        case M::mano: u.mano[k] = 0; break;
        case M::coscia: u.gamba[k] = u.piede[k] = 0, q = 0.0120; break;
        case M::gamba: u.gamba[k] = std::min(u.gamba[k], 0.08), u.piede[k] = 0, q = 0.0050; break;
        case M::piede: u.piede[k] = 0; break;
        default: break;
    }
    q *= c.uniforme(0.7, 1.4), u.emorragia += q;
    Lesione l{m, lato, {0, 0, sagoma(m).z}, {}, 0.03f, 0, 0, Munizione::scheggia, false, false};
    l.flusso = static_cast<float>(q), l.moncone = true;
    u.annota(l);
}

Trafitto trafiggi(Pilota& u, Membro m, int lato, const AssiMembro& t, Palla& b, Casuale& c) {
    Trafitto r;
    if (perduto(u, m, lato)) return r;
    const V3 s = sagoma(m), k{s.x / t.semi.x, s.y / t.semi.y, s.z / t.semi.z}, da = b.p - t.c;
    const bool arto = m >= M::braccio;
    const double specchio = arto && lato < 0 ? -1.0 : 1.0;                     // il destro è il sinistro allo specchio
    auto qui = [&](V3 v) { return V3{punto(v, t.ax) * k.x, punto(v, t.ay) * k.y * specchio, punto(v, t.az) * k.z}; };
    const V3 o = qui(da), d = unita(qui(b.dir));
    // la pelle: una canna ellittica, la testa un uovo
    const Viscere pelle{"", m, 0, T::osso, {}, s, m != M::testa, 0};
    double ta, tb;
    if (!taglia(pelle, {}, o, d, 0, ta, tb)) {
        if (!taglia(pelle, {}, o, d, 0.006 + b.calibro / 2, ta, tb)) return r;  // passa accanto
        r.striscio = true;
    }
    r.preso = true;
    const double E0 = b.energia(), prima = u.emorragia;
    const std::size_t lx = lato > 0 ? 0 : 1;
    if (r.striscio) {
        attraversa(b, Materia::carne, std::min(0.03, tb - ta), b.dir, c);
        r.ceduta = E0 - b.energia(), u.emorragia += 0.0004, u.dolore = std::min(1.0, u.dolore + 0.08);
        u.annota({m, lato, o + d * ta, o + d * tb, static_cast<float>(b.foro() / 2), static_cast<float>(r.ceduta), 0, b.tipo, false, true, 0, 0.0004f});
        return r;
    }
    // che cosa c'è sulla strada, in ordine
    struct Tappa { double a, b; int chi; };
    std::array<Tappa, 40> via;
    std::size_t n = 0;
    const double largo = b.calibro * b.schiaccia * 0.5;
    for (std::size_t i = 0; i < TUTTI.size(); ++i) {
        const Viscere& g = TUTTI[i];
        double x, y;
        if (g.membro != m || n >= via.size() || !taglia(g, g.c, o, d, largo, x, y) || y < ta || x > tb) continue;
        x = std::max(x, ta), y = std::min(y, tb);
        if (g.tessuto == T::guscio) {
            via[n++] = {x, x + 0.007, static_cast<int>(i)};
            if (n < via.size()) via[n++] = {y, y + 0.007, static_cast<int>(i)};
        } else via[n++] = {x, y, static_cast<int>(i)};
    }
    std::sort(via.begin(), via.begin() + static_cast<std::ptrdiff_t>(n), [](const Tappa& p, const Tappa& q) { return p.a < q.a; });

    double grave = 0;
    auto prendi = [&](int i, double quanto, double J) {          // quanto: 1 in pieno, meno se lo stira soltanto
        const Viscere& g = TUTTI[S(i)];
        const bool nuovo = !(r.presi & (std::uint64_t{1} << i));
        r.presi |= std::uint64_t{1} << i;
        const double x = c.uniforme(), foro = b.foro_lungo();
        double peso = 0, esce = g.flusso * quanto * (nuovo ? 1.0 : 0.4);
        switch (g.tessuto) {
            case T::osso: case T::guscio: {
                peso = 2 + 6 * g.flusso * 100;
                if (!nuovo || quanto < 0.5) break;
                u.dolore = std::min(1.0, u.dolore + 0.30);
                const bool rotto = J > 25;                        // un osso lungo trapassato si spezza in schegge; quello piatto si buca
                if (m == M::braccio) u.braccio[lx] = rotto ? std::min(u.braccio[lx], 0.05) : u.braccio[lx] * 0.6;
                if (m == M::avambraccio) u.braccio[lx] *= rotto ? 0.45 : 0.8, u.mano[lx] *= rotto ? 0.35 : 0.8;
                if (m == M::mano) u.mano[lx] = rotto ? std::min(u.mano[lx], 0.15 * x) : u.mano[lx] * 0.5;
                if (m == M::coscia) u.gamba[lx] = rotto ? 0.0 : u.gamba[lx] * 0.5;
                if (m == M::gamba) u.gamba[lx] = rotto ? std::min(u.gamba[lx], g.r.x > 0.01 ? 0.05 : 0.45) : u.gamba[lx] * 0.6;
                if (m == M::piede) u.piede[lx] = rotto ? std::min(u.piede[lx], 0.2 * x) : u.piede[lx] * 0.5;
                if (m == M::torace && g.lato) u.braccio[g.lato > 0 ? 0 : 1] *= 0.55;
                if (m == M::addome && g.lato) u.gamba[g.lato > 0 ? 0 : 1] *= 0.35;
                if (g.tessuto == T::guscio) u.coscienza = std::min(u.coscienza, 0.30), peso = 6;
                break;
            }
            case T::cervello:                                     // il cranio è chiuso: quello che si stira non ha dove andare
                peso = 30;
                if (x < 0.55 + J / 350) r.fine = "colpito alla testa";
                u.coscienza = std::min(u.coscienza, 0.02), u.svenuto = std::max(u.svenuto, 3600.0);
                break;
            case T::midollo:
                peso = 28;
                if (quanto < 0.5 && x > 0.3) break;
                if (m == M::testa) r.fine = "colpito alla testa";
                else if (m == M::collo) r.fine = "spezzata la spina dorsale";
                else u.gamba = {0, 0}, u.paralisi = true;
                break;
            case T::cuore:
                peso = 40, u.pompa = std::min(u.pompa, quanto > 0.5 ? 0.10 + 0.2 * x : 0.75);
                break;
            case T::polmone:                                      // il foro stretto si chiude quasi da sé; quello largo fa entrare l'aria e il polmone si affloscia
                peso = 14, u.polmone[g.lato > 0 ? 0 : 1] = std::min(u.polmone[g.lato > 0 ? 0 : 1], std::max(0.0, 0.85 - 22 * foro - 0.25 * x) * quanto + (1 - quanto));
                esce *= 0.6 + 40 * foro;
                break;
            case T::pieno: peso = 16, esce *= std::min(3.0, 0.5 + J / 160 + 25 * foro); break;       // fegato, milza, reni: non cedono, si spaccano
            case T::cavo: peso = 12, u.ventre = true, esce *= 0.6 + 35 * foro; break;
            case T::arteria: case T::vena: {
                peso = 12 + 400 * g.flusso;
                const double tronca = std::clamp(foro / (1.6 * std::min(g.r.x, g.r.y)), 0.35, 1.0);
                esce *= tronca;
                if (m == M::collo && g.tessuto == T::arteria) u.coscienza = std::min(u.coscienza, 0.55);
                break;
            }
            case T::aria: peso = 13, u.trachea = std::min(u.trachea, 0.35 + 0.4 * x); break;
            case T::nervo: peso = 5, u.piede[lx] = std::min(u.piede[lx], 0.1), u.gamba[lx] *= 0.6; break;
            case T::occhio: peso = 15, u.occhio[g.lato > 0 ? 0 : 1] = 0; break;
        }
        u.emorragia += esce;
        if (peso * quanto > grave) grave = peso * quanto, r.peggio = i;
    };

    attraversa(b, Materia::cuoio, 0.003, b.dir, c);               // panno, cuoio, pelle
    if (m == M::torace && c.uniforme() < 0.42) attraversa(b, Materia::osso, 0.006, b.dir, c), u.dolore = std::min(1.0, u.dolore + 0.1);       // fra una costola e l'altra, o no
    double x = ta, fermo = tb;
    auto carne = [&](double lungo, double denso) {
        const double v = b.v;
        const Passaggio p = attraversa(b, Materia::carne, lungo * denso, b.dir, c);
        if (b.v <= 5) fermo = x + (v > 0 ? p.profonda / denso : 0.0);
        x += lungo;
        return p.ceduta;
    };
    double muscolo = 0;
    for (std::size_t i = 0; i < n && b.v > 5; ++i) {
        const Tappa& w = via[i];
        const Viscere& g = TUTTI[S(w.chi)];
        if (w.a > x) muscolo += carne(w.a - x, 1);
        if (b.v <= 5) break;
        double J = 0;
        const double lungo = std::max(1e-4, w.b - std::max(x, w.a));
        if (g.tessuto == T::osso || g.tessuto == T::guscio) J = attraversa(b, Materia::osso, std::min(g.tessuto == T::guscio ? 0.007 : 0.013, lungo), b.dir, c).ceduta, x = std::max(x, w.b);
        else J = carne(lungo, g.tessuto == T::polmone ? 0.25 : g.tessuto == T::aria ? 0.1 : 1.0);
        if (b.v <= 5) fermo = std::min(fermo, x);
        prendi(w.chi, 1.0, J);
    }
    if (b.v > 5 && x < tb) muscolo += carne(tb - x, 1);
    r.ceduta = E0 - b.energia();

    // la cavità che si apre un istante: il muscolo è elastico e torna a posto, gli organi pieni no. 3,8·10⁵ Pa rende i 22 cm di diametro misurati da Fackler [C]
    const double lungo = std::max(0.01, std::min(fermo, tb) - ta), Rt = std::sqrt(r.ceduta / lungo / (PI * 3.8e5));
    for (std::size_t i = 0; i < TUTTI.size(); ++i) {
        const Viscere& g = TUTTI[i];
        if (g.membro != m || (r.presi & (std::uint64_t{1} << i))) continue;
        const bool rigido = g.tessuto == T::pieno || g.tessuto == T::cervello || g.tessuto == T::cuore, vaso = g.tessuto == T::arteria || g.tessuto == T::vena || g.tessuto == T::midollo;
        if (!rigido && !vaso) continue;
        double p, q;
        if (taglia(g, g.c, o, d, Rt * (rigido ? 0.55 : 0.16), p, q) && q > ta && p < fermo) prendi(static_cast<int>(i), 0.35, r.ceduta * 0.3);
    }
    // i muscoli: quanto ne ha rovinato, e quanto sangue ne viene
    const double g = std::clamp(muscolo / 500, 0.03, 1.2), foro = b.foro_lungo();
    u.emorragia += 0.0004 + 0.0016 * g * (0.5 + 40 * foro), u.dolore = std::min(1.0, u.dolore + 0.12 + 0.30 * g);
    if (m == M::braccio || m == M::avambraccio) u.braccio[lx] = std::max(0.0, u.braccio[lx] - 0.15 - 0.45 * g);
    if (m == M::mano) u.mano[lx] = std::max(0.0, u.mano[lx] - 0.25 - 0.4 * g);
    if (m == M::coscia || m == M::gamba) u.gamba[lx] = std::max(0.0, u.gamba[lx] - 0.15 - 0.45 * g);
    if (m == M::piede) u.piede[lx] = std::max(0.0, u.piede[lx] - 0.25 - 0.4 * g);
    if (r.peggio < 0) grave = 1;
    // una scheggia grossa e lesta porta via l'arto; una pallottola di fucile mai
    const float flusso = static_cast<float>(u.emorragia - prima);
    if (arto && !b.lunga() && b.massa > 0.030 && b.calibro > 0.28 * 2 * std::min(s.x, s.y) && r.ceduta > 900 && r.presi) stacca(u, m, lato, c), r.peggio = -2;
    u.annota({m, lato, o + d * ta, o + d * std::min(tb, fermo), static_cast<float>(foro / 2), static_cast<float>(r.ceduta), r.presi, b.tipo, b.v > 5, false, 0, flusso});
    return r;
}

const char* scoppio_addosso(Pilota& u, double kpa, double kg, Casuale& c) {
    if (kpa > 34) u.timpani = std::min(u.timpani, 1 - 0.8 * liscio(34, 110, kpa));          // soglia di 5 psi: la revisione americana degli anni Sessanta
    const double ms = 2.0 * std::cbrt(std::max(0.05, kg)), soglia = 90 * (1 + 2.2 / ms);   // sotto la soglia i polmoni reggono; tre volte tanto ne uccide metà [S sulla forma delle curve di Bowen]
    const double p = kpa / soglia;
    if (kpa > 45) u.coscienza = std::min(u.coscienza, 1 - 0.95 * liscio(0.35, 1.6, p)), u.dolore = std::min(1.0, u.dolore + 0.3), u.svenuto = std::max(u.svenuto, 60 * liscio(0.6, 2.0, p));
    if (p > 1) {
        const double g = liscio(1, 4.2, p);
        for (auto& x : u.polmone) x = std::min(x, 1 - 0.9 * g * c.uniforme(0.7, 1.1));
        u.emorragia += 0.006 * g;
        if (c.uniforme() < liscio(2.0, 4.4, p)) return "lo scoppio";
    }
    if (kpa > 1300) {                                                                      // a ridosso della carica [S]
        for (int l : {1, -1})
            for (Membro m : {M::gamba, M::avambraccio, M::coscia, M::braccio})
                if (c.uniforme() < 0.55 * liscio(1300, 6000, kpa)) stacca(u, m, l, c);
        return "lo scoppio";
    }
    return nullptr;
}

void sbatte(Pilota& u, double g, Casuale& c) {
    const double f = liscio(28, 70, g);                            // [S]: le soglie sono quelle di sempre, qui si dice che cosa si rompe
    u.dolore = 1, u.coscienza = std::min(u.coscienza, g > 45 ? 0.05 : 0.5), u.svenuto = std::max(u.svenuto, 90 * liscio(38, 65, g));
    auto rompe = [&](Membro m, int lato, double sangue) { sangue *= c.uniforme(0.6, 1.4), u.emorragia += sangue, u.annota({m, lato, {}, {}, 0.0f, static_cast<float>(40 * g), 0, Munizione::ordinaria, false, false}); };      // sangue che resta dentro: flusso 0
    bool uno = false;
    for (int l : {1, -1}) {
        const std::size_t k = l > 0 ? 0 : 1;
        if (c.uniforme() < 0.45 + 0.4 * f) u.gamba[k] = std::min(u.gamba[k], 0.05), rompe(Membro::gamba, l, 0.0008), uno = true;
        if (c.uniforme() < 0.50 * f) u.gamba[k] = 0, rompe(Membro::coscia, l, 0.0018), uno = true;
        if (c.uniforme() < 0.45 * f) u.braccio[k] = std::min(u.braccio[k], 0.15), rompe(Membro::avambraccio, l, 0.0004);
        if (c.uniforme() < 0.55 * f) u.polmone[k] *= c.uniforme(0.45, 0.9), rompe(Membro::torace, l, 0.0015);
    }
    if (!uno) u.gamba[c.uniforme() < 0.5 ? 0 : 1] *= 0.3;
    if (c.uniforme() < 0.75 * f) rompe(Membro::testa, 0, 0.0012);
    if (c.uniforme() < 0.18 * f) u.paralisi = true, u.gamba = {0, 0};
    if (c.uniforme() < 0.30 * f) rompe(Membro::addome, 0, 0.0070);        // la milza, il fegato: si muore dopo, in barella
}

std::string racconta(const Trafitto& t, Membro m, int lato) {
    static const char* const NOMI[]{"", "la testa", "il collo", "il torace", "l'addome", "il braccio", "l'avambraccio", "la mano", "la coscia", "la gamba", "il piede"};
    std::string s = t.peggio >= 0 ? TUTTI[S(t.peggio)].nome : NOMI[S(static_cast<int>(m))];
    const bool lei = s.starts_with("la ") || s.starts_with("l'a") ? !s.starts_with("l'avam") && !s.starts_with("l'add") : s.starts_with("l'ulna") || s.ends_with("mano");
    if (m >= M::braccio) s += lato > 0 ? lei ? " sinistra" : " sinistro" : lei ? " destra" : " destro";
    if (t.peggio == -2) return (lei ? "portata via " : "portato via ") + s;
    if (t.striscio) return "di striscio " + s;
    return s;
}

}  // namespace kots
