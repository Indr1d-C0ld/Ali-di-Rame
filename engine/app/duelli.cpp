#include "duelli.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "nucleo/clima.hpp"
#include "nucleo/teatro.hpp"
#include "set.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo LIBRO{12, 12, 574, 516}, PAGINA{598, 12, 350, 516}, FOTO{612, 58, 322, 136}, SCHIZZO{28, 334, 544, 164};
constexpr int X0 = 28, X1 = 572, PRIMA = 70, PASSO_RIGA = 23, PX0 = 612, PX1 = 934, PRIMO_ASSO = 84, PASSO_ASSO = 15, ASSI_IN_VISTA = 20, SCONTRI_IN_VISTA = 11, VOCI_Y = 404;
const char* const AEREO[]{"Hanriot HD.1", "Albatros D.III", "SAML S.2", "Brandenburg C.I", "Caproni Ca.3", "Brandenburg notturno", "Aviatik D.I", "UFAG C.I", "SPAD VII", "Phönix D.I", "Sopwith Camel", "Phönix C.I", "SPAD XIII", "Phönix D.II", "Nieuport 11", "Pomilio PE", "R.E.8", "SVA 5", "Albatros D.V", "DFW C.V", "SIA 7B", "SP.3", "Nieuport 27", "Bristol F.2b", "AEG G.IV", "Gotha G.IV", "Voisin", "Macchi M.5", "Brandenburg W.18", "Lohner L"};
static_assert(std::size(AEREO) == AEREI_IN_VOLO);
const char* const VOCE[]{"il vostro aereo", "giorno", "comincia", "quota", "gregari per parte"};

void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string f(const char* s, double a = 0, double b = 0) {
    char r[240];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
std::string data_breve(int g) {
    const Data d = data_di(g);
    return f("%2.0f.%.0f.", d.giorno, d.mese) + std::to_string(d.anno);
}
std::string minuscola(std::string s) {      // dopo i due punti
    if (!s.empty()) s[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[0])));
    return s;
}
std::string maiuscola(std::string s) {
    if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}
std::string ora_scritta(double h) { return f("%02.0f.%02.0f", std::floor(h), std::floor((h - std::floor(h)) * 60 + 1e-6)); }
void frenato(Tela& t, int x, int y, std::uint8_t col) {      // un Drachen di fianco, 11 × 11: il sigaro col muso alzato, il timone d'aria, il cavo e la cesta
    static constexpr const char* D[]{".......###.", ".....#####.", "...######..", ".#######...", "########...", "##.####....", "##...#.....", ".....#.....", "....#......", "...##......", "...##......"};
    for (int j = 0; j < 11; ++j) for (int i = 0; i < 11; ++i) if (D[j][i] == '#') t.pixel(x - 5 + i, y - 5 + j, col);
}
void segnaposto(Tela& t, int x, int y, bool nostro) {      // 7 × 7: verde bianco rosso, o croce
    for (int j = -3; j <= 3; ++j)
        for (int i = -3; i <= 3; ++i) {
            const double r = std::hypot(i, j);
            if (nostro ? r > 3.4 : std::abs(i) > 1 && std::abs(j) > 1) continue;
            t.pixel(x + i, y + j, nostro ? (r > 2.3 ? VERDE.in(4) : r > 1.1 ? BIANCO.in(6) : ROSSO.in(4)) : NERO.in(0));
        }
}
// Un aeroplanino visto dall'alto, con la prua dov'è
void sagoma(Tela& t, const Rettangolo& r, double x, double y, double prua, std::uint8_t c, bool grosso) {
    const double u = std::cos(prua), v = -std::sin(prua);
    auto riga = [&](double a0, double b0, double a1, double b1) { linea_spessa(t, x + a0 * u - b0 * v, y + a0 * v + b0 * u, x + a1 * u - b1 * v, y + a1 * v + b1 * u, c, grosso ? 2 : 1, &r); };
    riga(6, 0, -6, 0), riga(2, -7, 2, 7), riga(3, -7, 3, 7), riga(-6, -3, -6, 3);
}
std::string come_combatte(const Persona& p) {
    std::string s;
    auto piu = [&](const char* q) { s += (s.empty() ? "" : ", ") + std::string(q); };
    if (p.maniera.alto > 0.5) piu("aspetta in quota e scende");
    if (p.maniera.vicino > 0.5) piu("spara solo da vicino");
    if (p.maniera.sole > 0.5) piu("viene dal sole");
    if (p.maniera.accanito >= 0 && p.maniera.accanito < 0.25) piu("lascia andare chi è vinto");
    if (p.maniera.accanito > 0.75) piu("spara finché l'altro non è a terra");
    static constexpr const char* ALTO[]{"ottimo tiratore", "gran pilota", "molto coraggioso", "prudente", "disciplinato", "occhi buoni", "sa comandare"};
    static constexpr const char* BASSO[]{"tira male", "alla barra è mediocre", "poco ardito", "imprudente", "indisciplinato", "vede poco", "non sa comandare"};
    for (int i = 0; i < Indole::QUANTI; ++i)
        if (p.detti >> i & 1) { if (p.indole.di(i) >= 0.65) piu(ALTO[i]); else if (p.indole.di(i) <= 0.38) piu(BASSO[i]); }
    return s;
}
}  // namespace

LibroDeiDuelli::LibroDeiDuelli(std::string percorso)
    : conti_(LibroDuelli::leggi(percorso)), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")), grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")),
      medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")) {
    legno(tavolo_), foglio_bianco(tavolo_, LIBRO, 0.88, 830), foglio_bianco(tavolo_, PAGINA, 0.92, 840);
    const auto& sc = Schieramento::piave();
    for (std::size_t i = 0; i < sc.assi.size(); ++i)
        if (auto o = occasioni_di(sc.assi[i]); !o.empty()) assi_.push_back({static_cast<int>(i), std::move(o)});
    std::stable_sort(assi_.begin(), assi_.end(), [&](const Asso& a, const Asso& b) { return sc.assi[S(a.chi)].vere > sc.assi[S(b.chi)].vere; });
    primo_posto(), sistema();
}

void LibroDeiDuelli::primo_posto() {
    const auto& d = Duelli::tutti().v[S(quale_)];
    for (lato_ = 0; lato_ + 1 < static_cast<int>(d.chi.size()) && !d.chi[S(lato_)].si_vola; ++lato_) {}
}
const Occasione* LibroDeiDuelli::occasione() const {
    for (const auto& o : assi_[S(asso_)].quando) if (s_.giorno >= o.da && s_.giorno <= o.a) return &o;
    return nullptr;
}

// L'asso è cambiato, o il giorno: la data dev'essere una in cui c'era, e il nostro aereo uno che c'era anche lui, dall'altra parte
void LibroDeiDuelli::sistema() {
    const Asso& a = assi_[S(asso_)];
    s_.asso = a.chi;
    if (!occasione()) {
        const Occasione& o = *std::max_element(a.quando.begin(), a.quando.end(), [](const auto& x, const auto& y) { return x.a - x.da < y.a - y.da; });
        s_.giorno = (o.da + o.a) / 2;
    }
    auto va = [&](int k) { return !aereo_grande(k) && !aereo_notturno(k) && aereo_nostro(k) != aereo_nostro(occasione()->aereo) && in_servizio(k, s_.giorno); };
    if (va(s_.aereo)) return;
    for (int due = 0; due < 2; ++due)          // prima un caccia, se quel giorno ce n'era uno
        for (int i = 0; i < AEREI_IN_VOLO; ++i) if (va(i) && (due || !aereo_biposto(i))) return void(s_.aereo = i);
}

void LibroDeiDuelli::rumore(Specie s, double p, double fr) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

void LibroDeiDuelli::scegli(int riga) {
    riga = std::clamp(riga, 0, righe() - 1);
    if (riga != (sfide_ ? asso_ : quale_)) rumore(Specie::tasto, 0.25, 320);
    fermo_ = 0;
    if (!sfide_) return quale_ = riga, cima_scontri_ = std::clamp(cima_scontri_, std::max(0, riga - SCONTRI_IN_VISTA + 1), riga), primo_posto();
    asso_ = riga, cima_ = std::clamp(cima_, std::max(0, riga - ASSI_IN_VISTA + 1), riga), sistema();
}
void LibroDeiDuelli::cambia(int d) {
    rumore(Specie::tasto, 0.25, 420);
    fermo_ = 0;
    if (!sfide_) {                     // un altro posto nello stesso scontro
        const auto& c = Duelli::tutti().v[S(quale_)].chi;
        const int n = static_cast<int>(c.size());
        do lato_ = (lato_ + d + n) % n; while (!c[S(lato_)].si_vola);
        return;
    }
    switch (voce_) {
        case aereo: {
            const int nemico = occasione()->aereo;
            do s_.aereo = (s_.aereo + d + AEREI_IN_VOLO) % AEREI_IN_VOLO;
            while (aereo_grande(s_.aereo) || aereo_notturno(s_.aereo) || aereo_nostro(s_.aereo) == aereo_nostro(nemico) || !in_servizio(s_.aereo, s_.giorno));
            break;
        }
        case giorno: {                 // di settimana in settimana, solo quando c'era
            const auto& q = assi_[S(asso_)].quando;
            int g = s_.giorno + 7 * d;
            if (g > q.back().a) g = q.front().da;
            if (g < q.front().da) g = q.back().a;
            for (std::size_t i = 0; i + 1 < q.size(); ++i) if (g > q[i].a && g < q[i + 1].da) g = d > 0 ? q[i + 1].da : q[i].a;
            s_.giorno = g, sistema();
            break;
        }
        case come: s_.come = static_cast<Sfida::Come>((s_.come + d + Sfida::COME) % Sfida::COME); break;
        case quota: s_.quota = std::clamp(s_.quota + 500 * d, 1000.0, 4500.0); break;
        default: s_.suoi = (s_.suoi + d + 3) % 3;
    }
}
void LibroDeiDuelli::premi(Tasto k) {
    avviso_.clear();
    switch (k) {
        case Tasto::su: scegli((sfide_ ? asso_ : quale_) - 1); break;
        case Tasto::giu: scegli((sfide_ ? asso_ : quale_) + 1); break;
        case Tasto::prima: cambia(-1); break;
        case Tasto::dopo: cambia(1); break;
        case Tasto::foglio: sfide_ = !sfide_, fermo_ = 0, rumore(Specie::tasto, 0.3, 240); break;
        case Tasto::voce_prima: voce_ = (voce_ + VOCI - 1) % VOCI; break;
        case Tasto::voce_dopo: voce_ = (voce_ + 1) % VOCI; break;
    }
}
bool LibroDeiDuelli::mostra(const std::string& nome) {
    for (std::size_t i = 0; i < assi_.size(); ++i)
        if (Schieramento::piave().assi[S(assi_[i].chi)].nome == nome) return sfide_ = true, avviso_.clear(), scegli(static_cast<int>(i)), true;
    sfide_ = true, avviso_ = nome + " non si può sfidare: non è un nome dei libri, o il suo aereo non c'è ancora.";
    return false;
}
bool LibroDeiDuelli::clicca(int x, int y) {
    for (auto z = zone_.rbegin(); z != zone_.rend(); ++z) {
        if (x < z->r.x || y < z->r.y || x >= z->r.x + z->r.w || y >= z->r.y + z->r.h) continue;
        switch (z->che) {
            case 0: scegli(z->id); break;
            case 1: if (sfide_ != (z->id == 1)) premi(Tasto::foglio); break;
            case 2: lato_ = z->id, fermo_ = 0; break;
            case 3: voce_ = z->id, cambia(-1); break;
            case 4: voce_ = z->id, cambia(1); break;
            default: return true;
        }
        return false;
    }
    return false;
}

Ordine LibroDeiDuelli::ordine() const {
    const auto seme = 1 + static_cast<std::uint64_t>(conti_.fatte.size());       // non va mai due volte allo stesso modo
    return sfide_ ? s_.duello().ordine(0, seme) : Duelli::tutti().v[S(quale_)].ordine(lato_, seme);
}

std::string LibroDeiDuelli::chiave() const {
    if (sfide_) return std::to_string(occasione()->aereo) + pittura_di(Schieramento::piave().assi[S(s_.asso)], occasione()->aereo);
    const auto& c = Duelli::tutti().v[S(quale_)].chi[S(lato_)];
    return std::to_string(c.aereo) + c.pittura;
}
void LibroDeiDuelli::avanza(double dt) {
    t_ += dt, fermo_ += dt;
    suono_ = {}, suono_.t = t_;
    suono_.impulsi.swap(rumori_), rumori_.clear();
    if (fermo_ > 0.12 && !foto_.contains(chiave())) fotografa();
}

// L'aereo di quel pilota, coi suoi segni, preso da un altro aereo di fianco
void LibroDeiDuelli::fotografa() {
    const std::string k = chiave();
    const int a = std::atoi(k.c_str());
    if (foto_.size() > 40) foto_.clear();
    Set s(static_cast<std::uint64_t>(a) + 40, Terreno::prato);
    s.z.tempo_che_fa(Meteo::sereno());
    Velivolo v = Velivolo::costruisci(leggi(file_di(a)), 5);
    v.pittura = k.substr(1);
    s.z.metti(std::move(v), {0, 0, 1500}, 0.0, 45);
    auto& io = s.z.corpi[0];
    if (!modelli_.contains(a)) modelli_.emplace(a, Modello::costruisci(Velivolo::costruisci(io.scheda())));
    s.modelli.emplace(io.numero, modelli_.at(a));
    Tela q(FOTO.w - 12, FOTO.h - 12);
    Pittore p(q, pal_);
    const double largo = aereo_biposto(a) ? 1.25 : 1.0;
    Occhio o = Occhio::guarda(io.pos + V3{0.6, 9.6, 1.1} * largo, io.pos + V3{-1.45, 0, 0.10} * largo, 330);
    o.cx = q.larghezza() / 2.0, o.cy = q.altezza() * 0.50;
    s.foto(p, o, unita(V3{0.25, 0.75, 0.60}));
    in_seppia(q, pal_, 640 + static_cast<std::uint32_t>(a));
    foto_.emplace(k, std::move(q));
}

// ---------------------------------------------------------------- le pagine

int LibroDeiDuelli::scrive(Tela& t, const Carattere& c, int y, const std::string& s, std::uint8_t col, int al_piu, int passo) {
    for (const auto& r : a_capo(c, s, PX1 - PX0)) if (al_piu-- > 0) testo(t, c, PX0, y, r, col), y += passo ? passo : &c == &piccolo_ ? 10 : 13;
    return y;
}
int LibroDeiDuelli::stampa(Tela& t) {
    ombra(t, FOTO, 3, 3);
    for (int y = 0; y < FOTO.h; ++y)
        for (int x = 0; x < FOTO.w; ++x) t.pixel(FOTO.x + x, FOTO.y + y, tono(TELA, 0.96 - (std::min({x, y, FOTO.w - 1 - x, FOTO.h - 1 - y}) == 0 ? 0.25 : 0.0), x, y));
    if (const auto i = foto_.find(chiave()); i != foto_.end()) for (int y = 0; y < i->second.altezza(); ++y) std::memcpy(t.riga(FOTO.y + 6 + y) + FOTO.x + 6, i->second.riga(y), S(i->second.larghezza()));
    else t.rettangolo_pieno(FOTO.x + 6, FOTO.y + 6, FOTO.w - 12, FOTO.h - 12, TERRA.in(5));
    return FOTO.y + FOTO.h + 7;
}

// I due aerei uno accanto all'altro, coi numeri dell'epoca
int LibroDeiDuelli::confronto(Tela& t, int y, int noi, int loro, int quando) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const int c1 = PX0 + 200, c2 = PX1;
    t.linea_orizzontale(PX0, PX1, y, TERRA.in(6)), y += 5;
    testo(t, piccolo_, PX0, y, "i due aerei", grigio), testo(t, piccolo_, c1, y, "il vostro", ROSSO.in(2), Allinea::destra), testo(t, piccolo_, c2, y, "il suo", grigio, Allinea::destra), y += 12;
    const Scheda s[]{leggi(file_di(noi)).al(quando), leggi(file_di(loro)).al(quando)};
    auto riga = [&](const char* che, const std::string& a, const std::string& b, int meglio) {      // chi sta meglio, in nero
        testo(t, piccolo_, PX0, y, che, grigio), testo(t, piccolo_, c1, y, a, meglio > 0 ? grigio : ink, Allinea::destra), testo(t, piccolo_, c2, y, b, meglio < 0 ? grigio : ink, Allinea::destra), y += 11;
    };
    auto segno = [](double a, double b) { return std::abs(a - b) < 0.5 ? 0 : a > b ? -1 : 1; };
    auto sale = [](const Scheda& q) { for (const auto& k : q.storia.salita) if (std::abs(k[0] - 2000) < 60) return k[1] * 2000 / k[0]; return 0.0; };      // gli inglesi cronometravano a 6.500 piedi, 1.981 metri
    auto minuti = [](double x) { return x > 0 ? f("%.0f min %02.0f s", std::floor(x / 60), std::fmod(x, 60)) : std::string("non si sa"); };
    riga("aereo", AEREO[noi], AEREO[loro], 0);
    riga("velocità", f("%.0f km/h", s[0].storia.vmax_kmh), f("%.0f km/h", s[1].storia.vmax_kmh), segno(s[0].storia.vmax_kmh, s[1].storia.vmax_kmh));
    const double a = sale(s[0]), b = sale(s[1]);
    riga("a duemila metri in", minuti(a), minuti(b), a > 0 && b > 0 ? segno(b, a) : 0);
    riga("tangenza", f("%.0f m", s[0].storia.tangenza), f("%.0f m", s[1].storia.tangenza), segno(s[0].storia.tangenza, s[1].storia.tangenza));
    return y;
}

void LibroDeiDuelli::linguette(Tela& t) {
    testo(t, titolo_, X0, 22, "DUELLI", NERO.in(1));
    static const char* const N[]{"Gli scontri", "Sfida libera"};
    for (int i = 0; i < 2; ++i) {
        const bool qui = sfide_ == (i == 1);
        const int x = X0 + 128 + 96 * i, w = 92, su = qui ? 22 : 25;
        for (int y = su; y < 46; ++y)
            for (int q = x; q < x + w; ++q) {
                const int o = std::min(q - x, x + w - 1 - q);
                if (y - su + o < 3) continue;
                t.pixel(q, y, y - su + o == 3 || o == 0 || y == su ? CUOIO.in(1) : tono(TELA, qui ? 0.95 : 0.68, q, y));
            }
        testo(t, medio_, x + w / 2, su + 8, N[i], qui ? ROSSO.in(2) : CUOIO.in(1), Allinea::centro), zone_.push_back({{x, su, w, 46 - su}, 1, i});
    }
    int vinti = 0, persi = 0;
    for (const auto& p : conti_.fatte) vinti += p.esito == 1, persi += p.esito == 2;
    testo(t, piccolo_, X1, 24, conti_.fatte.empty() ? "nessun duello, finora" : f(conti_.fatte.size() == 1 ? "un duello" : "%.0f duelli", static_cast<double>(conti_.fatte.size())), CUOIO.in(1), Allinea::destra);
    if (!conti_.fatte.empty()) testo(t, piccolo_, X1, 35, f("vinti %.0f, persi %.0f", vinti, persi), CUOIO.in(2), Allinea::destra);
    t.linea_orizzontale(X0 - 6, X1 + 4, 46, CUOIO.in(1)), t.linea_orizzontale(X0 - 6, X1 + 4, 48, CUOIO.in(1));
}

void LibroDeiDuelli::pagina_scontri(Tela& t) {
    const auto& D = Duelli::tutti();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    testo(t, piccolo_, X0, 55, "quando", grigio), testo(t, piccolo_, X0 + 104, 55, "dove", grigio), testo(t, piccolo_, X1, 55, "volati   vinti", grigio, Allinea::destra);
    int y = PRIMA;
    if (const int n = righe(); n > SCONTRI_IN_VISTA) {         // più di quanti ce ne stanno: la striscia a destra dice dove si è
        const int h = PASSO_RIGA * SCONTRI_IN_VISTA - 4, a = h * SCONTRI_IN_VISTA / n, b = PRIMA + (h - a) * cima_scontri_ / (n - SCONTRI_IN_VISTA);
        t.linea_verticale(X1 + 8, PRIMA, PRIMA + h, TERRA.in(6)), t.rettangolo_pieno(X1 + 7, b, 3, a, CUOIO.in(2));
    }
    for (int i = cima_scontri_; i < std::min(righe(), cima_scontri_ + SCONTRI_IN_VISTA); ++i, y += PASSO_RIGA) {
        const auto& d = D.v[S(i)];
        if (i == quale_) t.rettangolo_pieno(X0 - 6, y - 3, X1 - X0 + 11, PASSO_RIGA - 1, OCRA.in(8));
        testo(t, macchina_, X0, y + 3, data_breve(d.giorno), CIELO.in(1));
        testo(t, medio_, X0 + 104, y - 1, d.titolo, i == quale_ ? ROSSO.in(2) : ink), testo(t, piccolo_, X0 + 104, y + 10, taglia(piccolo_, d.luogo, 250), grigio);
        int a = 0, b = 0;
        for (const auto& c : d.chi) (aereo_nostro(c.aereo) ? a : b)++;
        for (int k = 0; k < a; ++k) segnaposto(t, 404 + 9 * k, y + 4, true);
        for (int k = 0; k < b; ++k) segnaposto(t, 404 + 9 * k, y + 13, false);
        for (std::size_t k = 0; k < d.palloni.size(); ++k) frenato(t, 404 + 12 * static_cast<int>(k + S(b)), y + 13, NERO.in(1));
        const auto s = conti_.somma(d.id);
        testo(t, macchina_, X1 - 48, y + 3, s.volte ? std::to_string(s.volte) : "-", s.volte ? ink : grigio, Allinea::destra), testo(t, macchina_, X1 - 6, y + 3, s.volte ? std::to_string(s.vinti) : "-", s.vinti ? ROSSO.in(2) : grigio, Allinea::destra);
        zone_.push_back({{X0 - 6, y - 3, X1 - X0 + 11, PASSO_RIGA}, 0, i});
    }
    if (!D.manca.empty()) y += 4, t.linea_orizzontale(X0, X1, y - 5, TERRA.in(6)), testo(t, piccolo_, X0, y, "Questi non si possono ancora rifare: con un altro aereo sarebbero un'altra cosa.", grigio), y += 12;
    std::vector<const Mancante*> manca;
    for (const auto& m : D.manca) manca.push_back(&m);
    std::sort(manca.begin(), manca.end(), [](auto* a, auto* b) { return a->giorno < b->giorno; });
    for (const auto* q : manca) testo(t, piccolo_, X0, y, data_scritta(q->giorno), grigio), testo(t, piccolo_, X0 + 104, y, q->titolo, CUOIO.in(1)), testo(t, piccolo_, X1, y, "serve " + q->serve, grigio, Allinea::destra), y += 10;
    // --- com'erano messi, sulla carta
    const auto& d = D.v[S(quale_)];
    if (carta_di_ != quale_) {
        double x0 = d.punto.x, x1 = x0, y0 = d.punto.y, y1 = y0;
        auto con = [&](V3 p) { x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), y0 = std::min(y0, p.y), y1 = std::max(y1, p.y); };
        for (const auto& c : d.chi) con(d.punto + c.posto);
        for (const auto& b : d.palloni) con(b.dove);
        const auto& te = Teatro::piave();
        vista_.r = SCHIZZO, vista_.mpp = std::max({(x1 - x0) / (SCHIZZO.w - 160), (y1 - y0) / (SCHIZZO.h - 54), 9.0});
        const double mx = vista_.mpp * SCHIZZO.w / 2, my = vista_.mpp * SCHIZZO.h / 2;
        vista_.cx = std::clamp((x0 + x1) / 2, te.ovest + mx, te.est - mx), vista_.cy = std::clamp((y0 + y1) / 2, te.sud + my, te.nord - my), carta_di_ = quale_;
        disegna_carta(carta_, vista_, te, {&grande_, &medio_, &piccolo_});
    }
    for (int q = SCHIZZO.y; q < SCHIZZO.y + SCHIZZO.h; ++q) std::memcpy(t.riga(q) + SCHIZZO.x, carta_.riga(q) + SCHIZZO.x, S(SCHIZZO.w));
    t.cornice(SCHIZZO.x - 1, SCHIZZO.y - 1, SCHIZZO.w + 2, SCHIZZO.h + 2, NERO.in(1));
    for (std::size_t i = 0; i < d.palloni.size(); ++i) {
        const int x = static_cast<int>(vista_.x(d.palloni[i].dove.x)), yy = static_cast<int>(vista_.y(d.palloni[i].dove.y));
        frenato(t, x, yy, NERO.in(0)), testo(t, piccolo_, x + 9, yy - 5, d.palloni[i].luogo, i ? grigio : ROSSO.in(2));
    }
    for (std::size_t i = 0; i < d.chi.size(); ++i) {
        const V3 p = d.punto + d.chi[i].posto;
        const bool io = static_cast<int>(i) == lato_;
        for (std::size_t k = 0; k < d.chi[i].rotta.size(); ++k) {                    // la strada del ricognitore, a trattini
            const V3 a = k ? p + d.chi[i].rotta[k - 1] : p, b = p + d.chi[i].rotta[k];
            for (double u = 0; u < 1; u += 9.0 / std::max(9.0, norma(b - a) / vista_.mpp)) {
                const V3 q0 = a + (b - a) * u, q1 = q0 + unita(b - a) * (5 * vista_.mpp);
                if (vista_.dentro(vista_.x(q1.x), vista_.y(q1.y), 4)) linea_spessa(t, vista_.x(q0.x), vista_.y(q0.y), vista_.x(q1.x), vista_.y(q1.y), CUOIO.in(1), 1, &SCHIZZO);
            }
        }
        sagoma(t, SCHIZZO, vista_.x(p.x), vista_.y(p.y), d.chi[i].prua, aereo_nostro(d.chi[i].aereo) ? VERDE.in(1) : NERO.in(0), io);
        if (io) for (int k = 0; k < 40; ++k) { const double g = k * PI / 20; t.pixel(static_cast<int>(vista_.x(p.x) + 13 * std::cos(g)), static_cast<int>(vista_.y(p.y) + 13 * std::sin(g)), ROSSO.in(3)); }
    }
}

void LibroDeiDuelli::pagina_sfide(Tela& t) {
    const auto& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    testo(t, piccolo_, X0, 55, avviso_.empty() ? "Chi c'era davvero sul Piave, quando c'era, e con l'aereo che volava. Solo quelli che sappiamo costruire." : avviso_, avviso_.empty() ? grigio : ROSSO.in(3));
    using A = Allinea;
    testo(t, piccolo_, 44, 69, "nome", grigio), testo(t, piccolo_, 226, 69, "reparto", grigio), testo(t, piccolo_, 324, 69, "aereo", grigio), testo(t, piccolo_, 462, 69, "vittorie vere", grigio, A::destra), testo(t, piccolo_, X1, 69, "sfidato   battuto", grigio, A::destra);
    for (int i = 0; i < ASSI_IN_VISTA && cima_ + i < righe(); ++i) {
        const int k = cima_ + i, y = PRIMO_ASSO + i * PASSO_ASSO;
        const Persona& p = sc.assi[S(assi_[S(k)].chi)];
        const Occasione& o = assi_[S(k)].quando.back();
        if (k == asso_) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, PASSO_ASSO - 1, OCRA.in(8));
        segnaposto(t, X0 + 4, y + 4, aereo_nostro(o.aereo)), testo(t, macchina_, 44, y, taglia(macchina_, p.nome, 178), k == asso_ ? ROSSO.in(2) : ink);
        testo(t, piccolo_, 226, y + 2, taglia(piccolo_, sc.reparti[S(o.reparto)].nome, 94), ink), testo(t, piccolo_, 324, y + 2, AEREO[o.aereo], ink);
        testo(t, macchina_, 462, y, p.vere ? std::to_string(p.vere) : "-", p.vere >= 5 ? ROSSO.in(2) : grigio, A::destra);
        const auto s = conti_.somma("sfida:" + p.nome);
        testo(t, macchina_, X1 - 60, y, s.volte ? std::to_string(s.volte) : "-", s.volte ? ink : grigio, A::destra), testo(t, macchina_, X1 - 6, y, s.volte ? std::to_string(s.vinti) : "-", s.vinti ? ROSSO.in(2) : grigio, A::destra);
        zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, PASSO_ASSO}, 0, k});
    }
    if (const int n = righe(); n > ASSI_IN_VISTA) {
        const int h = PASSO_ASSO * ASSI_IN_VISTA, a = std::max(12, h * ASSI_IN_VISTA / n), b = PRIMO_ASSO + (h - a) * cima_ / (n - ASSI_IN_VISTA);
        t.linea_verticale(X1 + 8, PRIMO_ASSO, PRIMO_ASSO + h, TERRA.in(6)), t.rettangolo_pieno(X1 + 7, b, 3, a, CUOIO.in(2));
    }
    // --- le condizioni
    t.linea_orizzontale(X0, X1, VOCI_Y - 10, TERRA.in(6));
    const std::string valori[]{AEREO[s_.aereo], data_scritta(s_.giorno), Sfida::nome(s_.come), f("%.0f metri", s_.quota), s_.suoi == 0 ? "nessuno: uno contro uno" : s_.suoi == 1 ? "uno" : "due"};
    for (int k = 0; k < VOCI; ++k) {
        const int y = VOCI_Y + 19 * k, vx = X0 + 150, fine = X0 + 420;
        const bool questa = k == voce_;
        if (questa) t.rettangolo_pieno(X0 - 6, y - 4, fine - X0 + 14, 18, TELA.in(8));
        testo(t, piccolo_, X0, y + 1, VOCE[k], questa ? ROSSO.in(3) : grigio), testo(t, macchina_, vx, y - 1, valori[k], ink);
        for (int i = vx - 4; i < fine - 16; i += 3) t.pixel(i, y + 11, TERRA.in(5));
        for (int j = 0; j < 5; ++j) t.linea_verticale(vx - 15 + j, y + 4 - j, y + 4 + j, questa ? ROSSO.in(3) : TERRA.in(6)), t.linea_verticale(fine - j, y + 4 - j, y + 4 + j, questa ? ROSSO.in(3) : TERRA.in(6));
        zone_.push_back({{vx - 20, y - 4, 60, 18}, 3, k}), zone_.push_back({{fine - 60, y - 4, 66, 18}, 4, k});
    }
}

void LibroDeiDuelli::scheda_scontro(Tela& t) {
    const auto& d = Duelli::tutti().v[S(quale_)];
    const auto& io = d.chi[S(lato_)];
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    testo(t, grande_, PX0, 20, d.titolo, ink);
    const Ordine o = d.ordine(lato_);
    testo(t, piccolo_, PX0, 38, data_scritta(d.giorno) + ", ore " + ora_scritta(o.ora) + f(", quota %.0f metri", d.punto.z), CIELO.in(1));
    int y = stampa(t);
    y = scrive(t, medio_, y, d.racconto, ink, 8, 12) + 7;
    // --- i posti
    testo(t, piccolo_, PX0, y, "chi volete essere", grigio), testo(t, piccolo_, PX1, y, "di lato: si cambia posto", grigio, Allinea::destra), y += 11;
    for (std::size_t i = 0; i < d.chi.size(); ++i, y += 12) {
        const auto& c = d.chi[i];
        const bool qui = static_cast<int>(i) == lato_;
        if (qui) t.rettangolo_pieno(PX0 - 4, y - 2, PX1 - PX0 + 8, 12, OCRA.in(8));
        segnaposto(t, PX0 + 4, y + 4, aereo_nostro(c.aereo));
        testo(t, piccolo_, PX0 + 13, y, taglia(piccolo_, c.nome, 200), qui ? ROSSO.in(2) : c.si_vola ? ink : grigio), testo(t, piccolo_, PX1, y, AEREO[c.aereo], c.si_vola ? ink : grigio, Allinea::destra);
        if (c.si_vola) zone_.push_back({{PX0 - 4, y - 2, PX1 - PX0 + 8, 12}, 2, static_cast<int>(i)});
    }
    for (std::size_t i = 0; i < d.palloni.size(); ++i, y += 12) {       // non si sceglie: è quello che si va a prendere
        const auto& b = d.palloni[i];
        frenato(t, PX0 + 4, y + 4, NERO.in(1)), testo(t, piccolo_, PX0 + 13, y, (i ? "Un altro, a " : "Il pallone di ") + b.luogo, grigio), testo(t, piccolo_, PX1, y, f("Drachen, %.0f metri di cavo", b.quota), grigio, Allinea::destra);
    }
    y += 4, y = scrive(t, medio_, y, d.compito(lato_), ROSSO.in(2), 2, 12);
    if (!io.nota.empty()) y = scrive(t, piccolo_, y + 1, io.nota, ink, 3);
    if (!io.dietro.empty()) y = scrive(t, piccolo_, y, "Dietro: " + io.dietro + ".", ink, 1);
    if (io.asso >= 0) if (const std::string c = come_combatte(Schieramento::piave().assi[S(io.asso)]); !c.empty()) y = scrive(t, piccolo_, y, "Di chi era quel posto si dice: " + c + ".", grigio, 2);
    y = scrive(t, piccolo_, y + 4, "Le fonti non lo dicono, l'abbiamo stimato noi: " + minuscola(d.stima), CUOIO.in(1), 6) + 4;
    const auto s = conti_.somma(d.id);
    y = scrive(t, piccolo_, y, s.volte ? "Andò così. " + d.fine : "Come andò davvero si legge dopo averlo volato.", s.volte ? CIELO.in(1) : grigio, 5) + 5;
    int loro = -1;                     // il primo di quelli da cui guardarsi
    for (const bool mete : {true, false}) for (const auto& c : d.chi) if (loro < 0 && aereo_nostro(c.aereo) != aereo_nostro(io.aereo) && (c.meta || !mete)) loro = c.aereo;
    if (loro >= 0 && y < 436) confronto(t, y, io.aereo, loro, d.giorno);
}

void LibroDeiDuelli::scheda_sfida(Tela& t) {
    const auto& sc = Schieramento::piave();
    const Persona& p = sc.assi[S(s_.asso)];
    const Occasione& o = *occasione();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    testo(t, grande_, PX0, 20, p.nome, ink);
    testo(t, piccolo_, PX0, 38, maiuscola(grado_al(p, s_.giorno)) + ", " + sc.reparti[S(o.reparto)].nome + ". " + AEREO[o.aereo], CIELO.in(1));
    int y = stampa(t);
    if (!p.insegna.empty()) y = scrive(t, piccolo_, y, "Il segno: " + p.insegna + (pittura_di(p, o.aereo) == "senza" ? ", che su questo aereo non c'era." : "."), grigio, 2) + 2;
    if (!p.nota.empty()) y = scrive(t, medio_, y, p.nota, ink, 6, 12) + 4;
    const std::string c = come_combatte(p);
    y = scrive(t, medio_, y, c.empty() ? "Come combattesse, le fonti non lo dicono: il carattere è stimato." : "Dalle fonti: " + c + ".", c.empty() ? grigio : ROSSO.in(2), 3, 12) + 6;
    // quanto vale, a barre: rosso quello che una fonte dice, bruno la stima
    static constexpr const char* TR[]{"mira", "guida", "coraggio", "prudenza", "disciplina", "occhi"};
    for (int i = 0; i < 6; ++i) {
        const int x = PX0 + 164 * (i % 2), yy = y + 13 * (i / 2), w = static_cast<int>(std::lround(76 * p.indole.di(i)));
        testo(t, piccolo_, x, yy, TR[i], grigio), t.cornice(x + 66, yy + 1, 80, 8, TERRA.in(6)), t.rettangolo_pieno(x + 68, yy + 3, w, 4, p.detti >> i & 1 ? ROSSO.in(3) : CUOIO.in(3));
    }
    y += 45, y = scrive(t, piccolo_, y, "In rosso quello che dicono le fonti, in bruno la stima.", grigio, 1) + 6;
    y = scrive(t, piccolo_, y, "Potete incontrarlo dal " + data_scritta(assi_[S(asso_)].quando.front().da) + " al " + data_scritta(assi_[S(asso_)].quando.back().a) + ". Lo scontro è inventato: lui, il giorno e il suo aereo no.", ink, 3) + 4;
    const auto s = conti_.somma("sfida:" + p.nome);
    if (s.volte) y = scrive(t, piccolo_, y, f(s.volte == 1 ? "Una sfida" : "%.0f sfide", s.volte) + f(", vinte %.0f, perse %.0f", s.vinti, s.persi) + (s.svelto ? f(". La più breve vinta in %.0f secondi.", s.svelto) : ".") + (s.svelto_lento ? f(" Al rallentatore o con gli aiuti, in %.0f.", s.svelto_lento) : ""), CIELO.in(1), 2) + 4;
    if (y < 436) confronto(t, y, s_.aereo, o.aereo, s_.giorno);
}

void LibroDeiDuelli::disegna(Tela& t) {
    zone_.clear();
    for (int y = 0; y < ALTEZZA_TELA; ++y) std::memcpy(t.riga(y), tavolo_.riga(y), S(LARGHEZZA_TELA));
    linguette(t);
    if (sfide_) pagina_sfide(t), scheda_sfida(t);
    else pagina_scontri(t), scheda_scontro(t);
    timbro(t, stampo_, PX1, PAGINA.y + PAGINA.h - 26, "IN VOLO: INVIO", ROSSO.in(3), 531), zone_.push_back({{PX1 - 140, PAGINA.y + PAGINA.h - 30, 144, 26}, 5, 0});
    testo(t, piccolo_, X0 - 4, 510, sfide_ ? "su e giù: chi    PagSu, PagGiù: la voce    di lato: si cambia    Tab: gli scontri    Invio: si parte    F3: si chiude" : "su e giù: lo scontro    di lato: il vostro posto    Tab: sfida libera    Invio: si parte    F3: si chiude", CUOIO.in(2));
}

}  // namespace kots
