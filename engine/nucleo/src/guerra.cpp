// Batterie, depositi, passerelle: chi spara, su che cosa, con quali granate. Fonti e stime in docs/ricerca/34_guerra_a_terra.md.

#include "nucleo/guerra.hpp"

#include <algorithm>
#include <cmath>
#include <mutex>

#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano_(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
double casuale(std::uint64_t a, std::uint64_t b, std::uint64_t c) { return Casuale(a * 6364136223846793005ull + b * 1442695040888963407ull + c * 12345678901ull + 77).uniforme(); }
constexpr double PORTATA_CAMPAGNA = 6800, PORTATA_MEDIA = 10500;       // m: 75/27 e 8 cm M.5; 149 e 15 cm [S, sotto il massimo delle tavole]
double portata(const Postazione& b) { return b.media ? PORTATA_MEDIA : PORTATA_CAMPAGNA; }

// L'anno intero, una volta sola: chi sta dove e da quando
const std::vector<Postazione>& anagrafe() {
    static const std::vector<Postazione> A = [] {
        std::vector<Postazione> v;
        for (const auto& r : retrovie_fra(Teatro::piave(), giorno_di(1917, 11, 10), giorno_di(1918, 11, 4))) {
            if (r.tipo != Retro::batteria && r.tipo != Retro::deposito) continue;
            Postazione b;
            b.chi = r.chi, b.deposito = r.tipo == Retro::deposito, b.nostra = r.nostra, b.finta = r.finta, b.coperta = r.coperta, b.p = r.p, b.prua = r.prua, b.quanti = r.quanti, b.dal = r.dal, b.al = r.al, b.seme = r.seme;
            b.linea = std::abs(Teatro::piave().dal_fronte(b.p.x, b.p.y)), b.media = !b.deposito && bocca_di(pezzo_di(b.nostra, b.quanti, b.seme)).pesante;           // un pezzo su quattro, o poco più [S]
            v.push_back(b);
        }
        std::sort(v.begin(), v.end(), [](const Postazione& a, const Postazione& b) { return a.dal != b.dal ? a.dal < b.dal : a.chi < b.chi; });
        return v;
    }();
    return A;
}
void caso_(std::vector<Caso>& f, Caso::Che che, double ora, V3 p, bool nostra, double quanto, std::string testo) { f.push_back({che, ora, p, nostra, quanto, std::move(testo)}); }
double nota_nuova(Postazione& b, double quanto, double ora) {
    const double prima = b.nota;
    b.nota = 1 - (1 - b.nota) * (1 - std::clamp(quanto, 0.0, 1.0));
    if (prima < 0.5 && b.nota >= 0.5) b.saputa = ora;
    return b.nota - prima;
}
}  // namespace

const char* nome_di(Fuoco f) {
    static constexpr const char* N[]{"tiro di disturbo", "tiro sulle trincee", "controbatteria", "sbarramento", "preparazione", "tiro sulle passerelle"};
    return N[static_cast<std::size_t>(f)];
}
double Tiro::volo() const { return piano_(da, su) / (kg > 2 ? 290.0 : 310.0) + 1.5; }
V3 Tiro::arrivo() const {
    const double d = piano_(da, su);
    if (d < 1) return {0, 0, -1};
    const double a = std::clamp((kg > 2 ? 0.16 : 0.10) + d / 10500, 0.12, 0.95);
    return V3{(su.x - da.x) / d * std::cos(a), (su.y - da.y) / d * std::cos(a), -std::sin(a)};
}
V3 sparsa(V3 centro, V3 verso, double largo, Casuale& k) {       // in gittata si sbaglia due o tre volte più che in direzione [S]
    const double n = std::hypot(verso.x, verso.y), a = k.uniforme(0, 2 * PI), l = 0.8 * largo * std::sqrt(-std::log(std::max(1e-4, k.uniforme())));
    const V3 d = n > 1e-6 ? V3{verso.x / n, verso.y / n, 0} : V3{1, 0, 0};
    return centro + d * (l * std::cos(a) * (n > 1e-6 ? 1.45 : 1.0)) + V3{-d.y, d.x, 0} * (l * std::sin(a) * (n > 1e-6 ? 0.55 : 1.0));
}
double Postazione::piena() const { return deposito ? quanti * (nostra ? 1200.0 : 260.0) : nostra ? 260 : 170; }
const Postazione* Linee::trova(std::int64_t chi) const {
    const auto i = std::lower_bound(v.begin(), v.end(), chi, [](const Postazione& b, std::int64_t c) { return b.chi < c; });
    return i != v.end() && i->chi == chi ? &*i : nullptr;
}
Postazione* Linee::trova(std::int64_t chi) { return const_cast<Postazione*>(static_cast<const Linee*>(this)->trova(chi)); }

bool rive(V3 p, V3 verso, V3& a, V3& b) {
    const Teatro& te = Teatro::piave();
    const V3 l{-verso.y, verso.x, 0};
    double meglio = -1e9;
    for (int j = 0; j < 9; ++j)
        for (int g = 0; g < 4; ++g) {
            const V3 c = p + l * ((j % 2 ? 1 : -1) * ((j + 1) / 2) * 110.0), d = verso * std::cos((g - 1.5) * 0.16) + l * std::sin((g - 1.5) * 0.16);
            double da = -1e9;
            bool in = false;
            for (double s = -640; s <= 640; s += 8) {
                const V3 q = c + d * s;
                const bool acqua = te.terreno(q.x, q.y) == Terreno::acqua;
                if (acqua && !in) da = s;
                if (!acqua && in && da > -640) if (const double w = s - da, voto = (w < 100 ? w : 30 - (w - 100)) - 2.0 * j; w > 32 && voto > meglio) meglio = voto, a = c + d * (da - 9), b = c + d * (s + 5);
                in = acqua;
            }
        }
    return meglio > -1e8;
}
bool Passerella::gettata(int g, double ora) const {
    const double h = (g - giorno_di(1918, 10, 24)) * 24.0 + ora;
    return retta.empty() ? g >= dal : h >= retta.front()[0];
}
bool Passerella::in_piedi(int g, double ora) const {
    const double h = (g - giorno_di(1918, 10, 24)) * 24.0 + ora;
    return retta.empty() || std::any_of(retta.begin(), retta.end(), [&](const auto& x) { return h >= x[0] && h < x[1]; });
}
const std::vector<Passerella>& passaggi() {
    static const std::vector<Passerella> P = [] {
        const int a = giorno_di(1918, 6, 15), b = giorno_di(1918, 6, 23), c = giorno_di(1918, 10, 26), d = giorno_di(1918, 11, 1);
        std::vector<Passerella> v{{"Falzè", 45.858, 12.172, false, a, b, {}}, {"Villa Jacur", 45.848, 12.195, false, a, b, {}}, {"Nervesa", 45.822, 12.225, false, a, b, {}}, {"Tezze", 45.798, 12.290, false, a, b, {}},
            {"Cimadolmo", 45.782, 12.345, false, a, b, {}}, {"Salettuol", 45.774, 12.325, false, a, b, {}}, {"Candelù", 45.752, 12.405, false, a, b, {}}, {"Saletto", 45.735, 12.430, false, a, b, {}},
            {"Fagarè", 45.712, 12.462, false, a, b, {}}, {"Zenson", 45.684, 12.508, false, a, b, {}}, {"S. Donà", 45.632, 12.560, false, a, b, {}},
            {"Vidor", 45.858, 12.040, true, c, d, {}, 0, {{126, 240}}}, {"Fontana del Buoro", 45.862, 12.120, true, c, d, {}, 0, {{73.5, 80}, {122, 240}}}, {"Falzè", 45.858, 12.172, true, c, d, {}, 0, {{74, 74.6}, {130, 240}}},
            {"Nervesa", 45.822, 12.225, true, c, d, {}, 0, {{75, 76}, {136, 240}}}, {"Ponte della Priula", 45.812, 12.255, true, c, d, {}, 0, {{77, 78.5}, {129, 240}}},
            {"le grave di Papadopoli", 45.774, 12.365, true, c - 2, d, {}, 0, {{2, 30}, {69, 240}}},
            {"Pederobba", 45.875, 11.972, true, c, d, {}, 0, {{75, 81}, {100.5, 105.25}, {124, 240}}}, {"Casa Biadene", 45.857, 12.083, true, c, d, {}, 0, {{71.5, 81.5}, {97, 103.5}, {127, 240}}},
            {"Salettuol", 45.776, 12.322, true, c, d, {}, 0, {{84, 240}}}, {"Salgareda", 45.703, 12.478, true, c + 4, d, {}, 0, {{150, 240}}}, {"Romanziol", 45.668, 12.535, true, c + 4, d, {}, 0, {{150, 240}}},
            {"S. Donà", 45.632, 12.560, true, c + 4, d, {}, 0, {{150, 240}}}, {"Revedoli", 45.560, 12.660, true, c + 4, d, {}, 0, {{152, 240}}}};
        const Teatro& te = Teatro::piave();
        for (auto& x : v) {                              // sul filo della linea, che qui è il fiume
            const V3 q = te.da_geo(x.lat, x.lon);
            double meglio = 1e18;
            V3 corre{1, 0, 0};
            for (std::size_t i = 0; i + 1 < te.fronte.n.size(); ++i) {
                const V3 m{te.fronte.n[i].x, te.fronte.n[i].y, 0}, n{te.fronte.n[i + 1].x, te.fronte.n[i + 1].y, 0}, l = n - m;
                const V3 w = m + l * std::clamp(punto(V3{q.x, q.y, 0} - m, l) / std::max(1.0, punto(l, l)), 0.0, 1.0);
                if (const double e = piano_(w, q); e < meglio) meglio = e, x.p = w, x.metro = te.fronte.n[i].s + piano_(m, w), corre = unita(l);
            }
            V3 a_, b_;
            const V3 traverso = V3{-corre.y, corre.x, 0} * ((te.dal_fronte(x.p.x - 400 * corre.y, x.p.y + 400 * corre.x) > 0) == x.nostro ? -1.0 : 1.0);      // da casa verso il nemico
            if (rive(x.p, traverso, a_, b_)) x.a = a_, x.b = b_, x.p = (a_ + b_) * 0.5;
            else x.a = x.p - traverso * 30, x.b = x.p + traverso * 30;
        }
        return v;
    }();
    return P;
}

namespace guerra {

// Nella battaglia del Solstizio l'artiglieria italiana sparò circa tre milioni e mezzo di colpi, trecentocinquantamila al giorno, con settemila pezzi: cinquanta a testa [F].
// Di là le munizioni erano poche e l'offensiva poteva solo essere breve [F]. Gli altri mesi sono una proporzione nostra [S]
double razione(int g, bool nostra) {
    struct Tratto { int da; double noi, loro; };
    static const std::vector<Tratto> T{{giorno_di(1917, 11, 10), 16, 20}, {giorno_di(1917, 12, 28), 5, 4}, {giorno_di(1918, 1, 27), 7, 5}, {giorno_di(1918, 2, 5), 4, 3}, {giorno_di(1918, 5, 1), 6, 4}, {giorno_di(1918, 6, 10), 10, 6},
        {giorno_di(1918, 6, 15), 60, 60}, {giorno_di(1918, 6, 18), 50, 45}, {giorno_di(1918, 6, 24), 20, 10}, {giorno_di(1918, 7, 8), 7, 4}, {giorno_di(1918, 10, 1), 6, 3}, {giorno_di(1918, 10, 24), 55, 32}, {giorno_di(1918, 10, 30), 25, 6}, {giorno_di(1918, 11, 2), 8, 1}};
    double r = 5;
    for (const auto& t : T) if (g >= t.da) r = nostra ? t.noi : t.loro;
    return r;
}
// Quello che arriva dalle retrovie lontane, per pezzo e al giorno [S]
static double arrivi(int g, bool nostra) { return nostra ? 42 : g < giorno_di(1918, 1, 1) ? 19 : g < giorno_di(1918, 7, 1) ? 5.5 : g < giorno_di(1918, 10, 1) ? 5 : 3.5; }

bool aperta(const Linee& t, int i, int g) {
    const auto& p = passaggi()[S(i)];
    return g >= p.dal && (g <= p.al || (!p.nostro && g <= p.al + 15 && t.linea.avanti_a(p.metro) < -300));
}
bool su(const Linee& t, int i, int g, double ora) {
    const auto& p = passaggi();
    if (i < 0 || S(i) >= p.size() || !aperta(t, i, g)) return false;
    return p[S(i)].in_piedi(g, ora) && (S(i) >= t.rotto.size() || t.rotto[S(i)] <= g * 24.0 + ora);
}

const Postazione* vicino(const Linee& t, V3 p, double entro, bool degli_alleati, bool deposito, double nota) {
    const Postazione* m = nullptr;
    for (const auto& b : t.v)
        if (b.nostra == degli_alleati && b.deposito == deposito && b.nota >= nota && b.in_piedi() > 0.5)
            if (const double d = piano_(b.p, p); d < entro) entro = d, m = &b;
    return m;
}

int vista(Linee& t, V3 p, double r, double quanto, bool alleati, double ora, int chi) {
    int n = 0;
    for (auto& b : t.v) {
        if (b.nostra == alleati || std::abs(b.p.x - p.x) > r || piano_(b.p, p) > r) continue;
        const bool prima = b.nota >= 0.5;
        nota_nuova(b, quanto * (b.coperta ? 0.4 : 1.0), ora);
        if (!prima && b.nota >= 0.5) b.trovata = chi;
        if (!prima && b.nota >= 0.5) ++n, ++t.conti[static_cast<int>(ora / 24)].viste[alleati ? 1 : 0];
    }
    return n;
}

void colpita(Linee& t, V3 p, double danno, bool alleati, int g, double ora, std::vector<Caso>& f) {
    Postazione* b = nullptr;
    double d = 140;
    for (auto& x : t.v) if (x.nostra != alleati) if (const double e = piano_(x.p, p); e < d) d = e, b = &x;
    if (!b || danno <= 0 || b->finta) return;
    danno = std::min(1.0, danno);
    const int chi = b->nostra ? 0 : 1;
    const std::string dove = Teatro::piave().dove(b->p.x, b->p.y);
    if (b->deposito) {
        b->scorta *= 1 - danno, b->fuori = std::min<double>(b->quanti, b->fuori + danno * b->quanti);
        if (danno > 0.25) ++t.conti[g].depositi[chi], caso_(f, Caso::Che::deposito, ora, b->p, b->nostra, danno, std::string("Salta un deposito di munizioni ") + (b->nostra ? "italiano" : "austro-ungarico") + ", " + dove + "."), f.back().trovata = b->trovata;
    } else {
        const double prima = b->fuori;
        b->fuori = std::min<double>(b->quanti, b->fuori + danno * b->quanti), t.conti[g].pezzi[chi] += b->fuori - prima;
        nota_nuova(*b, 0.7, g * 24.0 + ora);
        if (prima < 0.5 * b->quanti && b->fuori >= 0.5 * b->quanti) caso_(f, Caso::Che::batteria, ora, b->p, b->nostra, danno, std::string("Una batteria ") + (b->nostra ? "italiana" : "austro-ungarica") + " è ridotta al silenzio, " + dove + "."), f.back().trovata = b->trovata;
    }
}

void bombe(Linee& t, V3 p, double kg, bool alleati, int g, double ora, Casuale& k, std::vector<Caso>& f) {
    for (std::size_t i = 0; i < passaggi().size(); ++i)
        if (passaggi()[i].nostro != alleati && su(t, static_cast<int>(i), g, ora) && piano_(passaggi()[i].p, p) < 400) {
            if (k.uniforme() < 1 - std::exp(-kg / 260)) spezza(t, passaggi()[i].p, g, ora, k.uniforme(8, 20), f);
            return;
        }
    const Postazione *d = vicino(t, p, 450, !alleati, true), *b = vicino(t, p, 450, !alleati, false);
    if (d && b) (piano_(d->p, p) < piano_(b->p, p) ? b : d) = nullptr;
    // un deposito è grande e brucia; una piazzola vuole una bomba dentro [S: come succede con la fisica intera, dossier 25]
    if (d) { if (k.uniforme() < 1 - std::exp(-kg / 350)) colpita(t, d->p, k.uniforme(0.08, 0.55), alleati, g, ora, f); }
    else if (b) if (k.uniforme() < 1 - std::exp(-kg / 420)) colpita(t, b->p, k.uniforme(0.6, 1.4) / b->quanti, alleati, g, ora, f);
}

void spezza(Linee& t, V3 p, int g, double ora, double ore, std::vector<Caso>& f) {
    t.rotto.resize(passaggi().size(), -1);
    for (std::size_t i = 0; i < passaggi().size(); ++i) {
        const auto& x = passaggi()[i];
        if (!su(t, static_cast<int>(i), g, ora) || piano_(x.p, p) > 1600) continue;
        t.rotto[i] = g * 24.0 + ora + ore, ++t.conti[g].ponti[x.nostro ? 0 : 1];
        caso_(f, Caso::Che::ponte, ora, x.p, x.nostro, ore, std::string("Spezzata la passerella di ") + x.dove + ".");
        return;
    }
}

// Gli ordini di fuoco di un giorno, com'è il mondo adesso. Ogni batteria ha i suoi dadi: se una scoperta cambia il bersaglio di una, le altre fanno quello che avrebbero fatto
static std::vector<Tiro> ordini(const Linee& t, int g, std::uint64_t seme, bool conti);      // conti: basta sapere quanto e contro chi, non dove cade ogni granata
std::vector<Tiro> tiri(const Linee& t, int g, std::uint64_t seme) { return ordini(t, g, seme, false); }
// Fra quelle che si conoscono e sono a tiro: la più sicura, un po' a caso; e quella che il comando ha segnato in rosso passa davanti
static const Postazione* scegli_(const Postazione& b, const std::vector<const Postazione*>& note, const Disegno* dis, int g, int n) {
    const Postazione* m = nullptr;
    double meglio = 0;
    for (const Postazione* x : note)
        if (piano_(x->p, b.p) < portata(b))
            if (const double voto = x->nota * (0.4 + casuale(static_cast<std::uint64_t>(b.chi), static_cast<std::uint64_t>(x->chi), static_cast<std::uint64_t>(g * 16 + n))) * (dis && dis->batteria == x->chi ? 1.6 : 1.0); voto > meglio) meglio = voto, m = x;
    return m;
}
static std::vector<Tiro> ordini(const Linee& t, int g, std::uint64_t seme, bool conti) {
    std::vector<Tiro> r;
    std::vector<const Postazione*> note[2];                       // quelle che si conoscono, per parte di chi le ha
    for (const auto& b : t.v) if (!b.deposito && b.nota >= 0.5 && b.in_piedi() > 0.5) note[b.nostra ? 0 : 1].push_back(&b);
    const Meteo &mattina = cielo_di(g, 9), &sera = cielo_di(g, 17);
    const double vista_ = std::clamp((mattina.visibile + sera.visibile) / 16000, 0.15, 1.0);
    const bool solstizio = g == giorno_di(1918, 6, 15), veneto = g == giorno_di(1918, 10, 24);
    std::vector<int> ponti_su;
    for (std::size_t i = 0; i < passaggi().size(); ++i) if (aperta(t, static_cast<int>(i), g)) ponti_su.push_back(static_cast<int>(i));
    for (const auto& b : t.v) {
        if (b.deposito || b.finta || b.in_piedi() < 0.5) continue;
        Casuale k(seme * 2862933555777941757ull + static_cast<std::uint64_t>(g) * 3037000493ull + static_cast<std::uint64_t>(b.chi) * 40014 + 11);
        const Disegno* dis = b.settore >= 0 ? comandi::di(t.comandi, b.nostra, b.settore) : nullptr;       // che cosa vuole il comando di quel settore
        const Mira mira = dis ? dis->che : Mira::vedere;
        const double vuole = razione(g, b.nostra) * (k.uniforme(0.15, 1.85)) * (mira == Mira::risparmiare ? 0.6 : 1.0);
        const double puo = b.scorta < 0.2 * b.piena() ? 0.35 * b.scorta : 0.75 * b.scorta;      // chi è a corto tiene da parte i colpi per lo sbarramento
        int restano = static_cast<int>(std::min(vuole, puo) * b.in_piedi());
        const bool battaglia = razione(g, b.nostra) > 14;
        const int pezzi = std::max(1, static_cast<int>(b.in_piedi() + 0.5));
        const double linea = b.linea;
        const V3 dir{std::cos(b.prua), std::sin(b.prua), 0}, lato{-dir.y, dir.x, 0};
        for (int n = 0; restano >= pezzi && n < 9; ++n) {
            Tiro o;
            o.chi = b.chi, o.nostra = b.nostra, o.da = b.p, o.kg = b.media ? 5.5 : 0.75, o.pezzi = pezzi;
            o.colpi = std::min(restano, static_cast<int>(battaglia ? k.uniforme(16, 80) : k.uniforme(6, 26))), restano -= o.colpi;
            const double dado = k.uniforme(), dado2 = k.uniforme(), quando = k.uniforme(), oltre = k.uniforme(), storto = k.uniforme(-1, 1);
            o.ora = quando < 0.42 ? std::fmod(20.5 + quando / 0.42 * 8.0, 24.0) : 4.5 + (quando - 0.42) / 0.58 * 16.0;             // metà di notte, sulle strade e sugli incroci [S]
            o.minuti = std::max(1.0, o.colpi / static_cast<double>(pezzi) * (battaglia ? 0.5 : 0.9));
            const bool buio = o.ora < alba_di(g) || o.ora > tramonto_di(g);
            if (n == 0 && (solstizio || veneto)) {                                              // le tre del mattino: comincia uno, l'altro risponde dopo pochi minuti [F]
                o.che = b.nostra == veneto ? Fuoco::preparazione : Fuoco::sbarramento, o.ora = b.nostra == veneto ? 3.0 : 3.08 + 0.2 * quando, o.minuti = 180;
                o.colpi = std::max(o.colpi, static_cast<int>(0.45 * std::min(vuole, puo) * b.in_piedi()));
                // chi sa l'ora comincia prima, sulle batterie che conosce: in qualche settore il fuoco italiano precedette quello nemico [F]
                if (solstizio && b.nostra && dis && dis->batterie >= 4)
                    if (const Postazione* m = scegli_(b, note[1], dis, g, n)) o.che = Fuoco::controbatteria, o.contro = m->chi, o.su = m->p, o.largo = misto(170, 45, m->nota) * (b.media ? 0.8 : 1), o.ora = 2.35 + 0.4 * quando;
            } else if (dado < (battaglia ? 0.45 : mira == Mira::battere || mira == Mira::prepararsi ? 0.55 : 0.36) * vista_) {                               // qualcuno dei loro che si conosce ed è a tiro
                if (const Postazione* m = scegli_(b, note[b.nostra ? 1 : 0], dis, g, n)) {
                    o.che = Fuoco::controbatteria, o.contro = m->chi, o.su = m->p, o.largo = misto(170, 45, m->nota) * (b.media ? 0.8 : 1);
                    if (const double dopo = m->saputa - g * 24.0; dopo > 0) o.ora = std::min(23.6, std::max(o.ora, dopo + 0.6 + 2.5 * quando));      // la notizia deve arrivare
                }
            } else if (!ponti_su.empty() && dado2 < 0.4) {
                for (int i : ponti_su) if (const auto& p = passaggi()[S(i)]; p.nostro != b.nostra && piano_(p.p, b.p) < portata(b) && su(t, i, g, o.ora)) { o.che = Fuoco::ponti, o.su = p.p, o.largo = 75; break; }
            }
            if (o.che != Fuoco::controbatteria && o.che != Fuoco::ponti) {
                if (o.che == Fuoco::disturbo && !buio) o.che = battaglia && dado2 > 0.5 ? Fuoco::sbarramento : Fuoco::trincee;
                if (!conti) {
                const double fondo = std::max(200.0, portata(b) - linea), dove = buio && o.che == Fuoco::disturbo ? misto(500, std::min(fondo, b.media ? 5200.0 : 2600.0), oltre) : misto(80, std::min(700.0, fondo), oltre);
                o.su = b.p + dir * (linea + dove) + lato * (storto * 0.35 * (linea + dove)), o.largo = o.che == Fuoco::disturbo ? 110 : 150;
                const double d = t.linea.dal(o.su.x, o.su.y);
                if ((d > 0) == b.nostra) o.su += dir * (std::abs(d) + 120);                       // la linea fa gomito: un poco più lungo, mai sui propri
                if (t.linea.nostra(o.su.x, o.su.y) == b.nostra) o.su += dir * 900;
                for (int q = 0; q < 8 && t.linea.nostra(o.su.x, o.su.y) == b.nostra; ++q) o.su = t.linea.punto(comandi::metro_di(o.su), (b.nostra ? 1 : -1) * (150.0 + 350 * q));      // dove la linea nuova gira all'indietro
                }
            }
            r.push_back(o);
        }
    }
    if (!conti) std::sort(r.begin(), r.end(), [](const Tiro& a, const Tiro& b) { return a.ora != b.ora ? a.ora < b.ora : a.chi < b.chi; });
    return r;
}

// Il fuoco di ieri: quanto è costato, a chi l'ha preso e a chi l'ha fatto
static void ieri(Linee& t, std::uint64_t seme, std::vector<Caso>& f) {
    const int g = t.giorno;
    auto& conto = t.conti[g];
    for (const auto& o : ordini(t, g, seme, true)) {
        Postazione* b = t.trova(o.chi);
        b->scorta = std::max(0.0, b->scorta - o.colpi / std::max(0.5, b->in_piedi()));
        conto.colpi[o.nostra ? 0 : 1] += o.colpi;
        if (b->settore >= 0 && b->settore < 5) conto.settori[static_cast<std::size_t>(b->settore)] += o.colpi;
        Casuale k(seme * 97 + static_cast<std::uint64_t>(o.chi) * 31 + static_cast<std::uint64_t>(g) * 7 + static_cast<std::uint64_t>(o.ora * 3600));
        nota_nuova(*b, 0.0030 * std::sqrt(static_cast<double>(o.colpi)) * (b->media ? 1.5 : 1.0), g * 24.0 + o.ora);      // chi spara si fa sentire e vedere: vampe e fonotelemetria [F il metodo, S il numero]
        if (o.che == Fuoco::controbatteria) {
            Postazione* x = t.trova(o.contro);
            if (!x || x->finta) continue;
            const double danno = o.colpi * std::sqrt(o.kg / 0.75) * 0.0009 * x->nota * (x->coperta ? 0.8 : 1.0) * k.uniforme(0, 2);
            const double prima = x->fuori;
            x->fuori = std::min<double>(x->quanti, x->fuori + danno), conto.pezzi[x->nostra ? 0 : 1] += x->fuori - prima;
            if (k.uniforme() < 0.02 * danno * x->quanti) x->scorta *= 0.3;                      // le riservette
            if (prima < 0.5 * x->quanti && x->fuori >= 0.5 * x->quanti)
                caso_(f, Caso::Che::batteria, o.ora, x->p, x->nostra, x->fuori, std::string("Una batteria ") + (x->nostra ? "italiana" : "austro-ungarica") + " è ridotta al silenzio dai cannoni, " + Teatro::piave().dove(x->p.x, x->p.y) + "."), f.back().trovata = x->trovata;
        } else if (o.che == Fuoco::ponti) {
            if (k.uniforme() < 1 - std::exp(-o.colpi * std::sqrt(o.kg / 0.75) / 900)) spezza(t, o.su, g, std::min(23.9, o.fine()), k.uniforme(6, 18), f);
        }
    }
}

void alba(Linee& t, int g, std::uint64_t seme, const std::vector<V3>& pn, const std::vector<V3>& pl, std::vector<Caso>& f) {
    const Teatro& te = Teatro::piave();
    if (t.rotto.size() != passaggi().size()) t.rotto.assign(passaggi().size(), -1);
    if (t.giorno >= 0) ieri(t, seme, f);
    // --- chi se ne va, chi arriva
    const bool primo = t.giorno < 0;
    std::erase_if(t.v, [&](const Postazione& b) { return b.al <= g; });
    const auto& A = anagrafe();
    const int da = primo ? -1000 : t.giorno + 1;
    for (auto i = std::lower_bound(A.begin(), A.end(), da, [](const Postazione& b, int x) { return b.dal < x; }); i != A.end() && i->dal <= g; ++i) {
        if (i->al <= g) continue;
        Postazione b = *i;
        // chi dà il cambio si porta dietro quello che i suoi hanno davvero: se il settore è a secco, arriva a secco
        double c = 0, n = 0;
        for (const auto& x : t.v) if (x.nostra == b.nostra && x.deposito == b.deposito) c += x.scorta / x.piena(), ++n;
        b.scorta = b.piena() * (n > 5 ? c / n : b.nostra ? 0.80 : b.deposito ? 0.35 : 0.75);
        t.v.push_back(b);
    }
    std::sort(t.v.begin(), t.v.end(), [](const Postazione& a, const Postazione& b) { return a.chi < b.chi; });
    if (std::none_of(t.conti.begin(), t.conti.end(), [&](const auto& x) { return x.first == g; })) t.conti[g] = {};
    // --- i treni: dal fondo alle cataste
    std::vector<Postazione*> dep[2];
    double pezzi[2]{};
    for (auto& b : t.v) {
        if (b.deposito) dep[b.nostra ? 0 : 1].push_back(&b);
        else if (!b.finta) pezzi[b.nostra ? 0 : 1] += b.quanti;
    }
    for (int s : {0, 1})
        for (Postazione* d : dep[s]) {
            d->fuori = std::max(0.0, d->fuori - 0.12 * d->quanti);
            d->scorta = std::min(d->piena() * (1 - 0.7 * d->fuori / d->quanti), d->scorta + arrivi(g, s == 0) * pezzi[s] / static_cast<double>(dep[s].size()));
        }
    // --- la notte: carri ai pezzi, riparazioni, traslochi
    auto& conto = t.conti[g];
    for (auto& b : t.v) {
        if (b.deposito) { b.nota *= 0.95; continue; }
        Casuale k(seme * 130363 + static_cast<std::uint64_t>(b.chi) * 17 + static_cast<std::uint64_t>(g) * 104729);
        const double colpiti = b.fuori;
        b.fuori = std::max(0.0, b.fuori - 0.10), b.nota *= 0.90;
        if (b.finta) continue;
        const bool lotta = razione(g, b.nostra) > 14;
        if (b.nota > 0.5 && k.uniforme() < (0.10 + 0.35 * std::min(1.0, colpiti)) * (lotta ? 0.4 : 1.0)) {
            Retrovia r;
            r.p = b.p, r.prua = b.prua, r.nostra = b.nostra, r.seme = b.seme, r.raggio = 62;
            if (altre_piazzole(te, r, b.mosse + 1, &t.linea)) b.prima = b.p, b.p = r.p, b.linea = std::abs(t.linea.dal(b.p.x, b.p.y)), b.prua = r.prua, ++b.mosse, b.nota = 0.06, b.saputa = -1, b.settore = -1, b.trovata = -1, b.da = 0, b.scorta *= 0.8, ++conto.spostate[b.nostra ? 0 : 1];
        }
        Postazione* d = b.da ? t.trova(b.da) : nullptr;
        // bruciato il deposito, i carri partono da un altro solo dopo tre notti: strade, ordini e turni nuovi [S]
        if (d && d->fuori > 0.35 * d->quanti) b.da = 0, b.attesa = 3, d = nullptr;
        if (b.attesa > 0) --b.attesa;
        else if (!d || d->scorta < 60) {
            double meglio = 24000;
            d = nullptr;
            for (Postazione* x : dep[b.nostra ? 0 : 1]) if (const double l = piano_(x->p, b.p); x->scorta > 400 && x->fuori < 0.35 * x->quanti && l < meglio) meglio = l, d = x;
            b.da = d ? d->chi : 0;
        }
        if (d) {
            const double lontano = misto(1.0, 0.35, liscio(4000, 15000, piano_(d->p, b.p))), fango = 1 - 0.35 * cielo_di(g, 2).fango;
            const double dati = std::min({b.piena() - b.scorta, (b.nostra ? 95.0 : 45.0) * lontano * fango, d->scorta / b.quanti});
            b.scorta += std::max(0.0, dati), d->scorta = std::max(0.0, d->scorta - std::max(0.0, dati) * b.quanti);
        }
        b.digiuno = b.scorta < 0.15 * b.piena() ? b.digiuno + 1 : 0;
        conto.digiune[b.nostra ? 0 : 1] += b.digiuno > 0;
    }
    // --- dai palloni si vede lontano, finché l'aria è chiara
    const double chiaro = liscio(4000, 12000, cielo_di(g, 10).visibile);
    for (const V3 p : pn) vista(t, p, 9500, 0.05 * chiaro, true, g * 24.0 + 12);
    for (const V3 p : pl) vista(t, p, 9500, 0.05 * chiaro, false, g * 24.0 + 12);
    // --- le passerelle: la piena del diciotto giugno le porta via tutte [F]
    if (g == giorno_di(1918, 6, 18)) {
        for (std::size_t i = 0; i < passaggi().size(); ++i) if (passaggi()[i].dal <= g && passaggi()[i].al >= g) t.rotto[i] = std::max(t.rotto[i], g * 24.0 + 30);
        caso_(f, Caso::Che::piena, 5, passaggi()[2].p, false, 1, "Il Piave in piena porta via le passerelle austro-ungariche.");
    }
    if (g >= giorno_di(1918, 6, 15) && (g <= giorno_di(1918, 6, 24) || (g < giorno_di(1918, 7, 15) && t.linea.mossa()))) {
        if (g == giorno_di(1918, 6, 15)) t.testa = 1.5;
        int intere = 0, tutte = 0;
        for (std::size_t i = 0; i < passaggi().size(); ++i) if (!passaggi()[i].nostro && aperta(t, static_cast<int>(i), g)) ++tutte, intere += su(t, static_cast<int>(i), g, 1);
        const bool prima = t.testa > 0.5;
        t.testa = std::clamp(t.testa + (tutte ? 1.40 * intere / tutte : 0.0) - 1, 0.0, 3.0);      // con tutte le passerelle in piedi passa più di quel che si consuma [S]
        t.fame = t.testa <= 0.5 ? t.fame + 1 : t.testa > 0.9 ? 0 : std::max(0, t.fame - 1);
        if (prima && t.testa <= 0.5) caso_(f, Caso::Che::fame, 6, passaggi()[2].p, false, t.testa, "Di qua dal Piave gli austro-ungarici sono senza viveri né munizioni.");
    }
    t.giorno = g;
}

}  // namespace guerra
}  // namespace kots
