#include "editor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#include "nucleo/clima.hpp"
#include "nucleo/dati.hpp"
#include "nucleo/retrovie.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;
namespace fs = std::filesystem;

namespace {
using Volo = Scenario::Volo;
using Roba = Scenario::Roba;
using Scopo = Scenario::Scopo;
using Innesco = Scenario::Evento;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
template <class T> int N(const std::vector<T>& v) { return static_cast<int>(v.size()); }
constexpr Rettangolo CARTA{12, 40, 604, 432}, SOTTO{12, 480, 604, 48}, PANNO{628, 12, 320, 516}, LISTA{12, 40, 452, 488}, SCHEDA{476, 12, 472, 516}, PICCOLA{492, 64, 440, 208};
constexpr int X0 = PANNO.x + 12, X1 = PANNO.x + PANNO.w - 12, RIGHE_Y = 78, PASSO_R = 16, IN_VISTA = 17, SPIEGA_Y = 358, GUASTI_Y = 412, VOCI_IN_VISTA = 16, PASSO_V = 28;
const char* const AEREO[]{"Hanriot HD.1", "Albatros D.III", "SAML S.2", "Brandenburg C.I", "Caproni Ca.3", "Brandenburg notturno", "Aviatik D.I", "UFAG C.I", "SPAD VII", "Phönix D.I", "Sopwith Camel", "Phönix C.I", "SPAD XIII", "Phönix D.II", "Nieuport 11", "Pomilio PE", "R.E.8", "SVA 5", "Albatros D.V", "DFW C.V", "SIA 7B", "SP.3", "Nieuport 27", "Bristol F.2b", "AEG G.IV", "Gotha G.IV", "Voisin", "Macchi M.5", "Brandenburg W.18", "Lohner L"};
static_assert(std::size(AEREO) == AEREI_IN_VOLO);
const char* const TEMPO[]{"sempre sereno", "gelo, foschia", "tramontana", "pioggia, nubi basse", "afa", "quello del giorno"};
const char* const LINGUE[]{"Missione", "Voi", "Voli", "A terra", "Scopi", "Eventi"};
enum { T_VOLA, T_MODIFICA, T_NUOVA, T_IMPORTA, T_ESPORTA, T_COPIA, T_INCOLLA, T_CARTELLA, T_BUTTA, T_ELENCO, T_SALVA, T_ANNULLA, T_RIFAI, T_AGGIUNGE, T_TOGLIE, T_CHIUDE };

void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string f(const char* s, double a = 0, double b = 0) {
    char r[200];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
std::string ora_scritta(double h) { return f("%02.0f.%02.0f", std::floor(h + 1e-6), std::floor((h + 1e-6 - std::floor(h + 1e-6)) * 60)); }
std::string bussola(double prua) { return f("%03.0f gradi", std::fmod(std::round(90 - prua * 180 / PI) + 720, 360.0)); }
int gira(int x, int d, int n) { return n > 0 ? ((x + d) % n + n) % n : 0; }
double gira_prua(double p, int d) { return std::remainder(p - d * PI / 36, 2 * PI); }
std::string bravura_scritta(double b) { return (b < 0.25 ? "novellini" : b < 0.5 ? "discreti" : b < 0.75 ? "esperti" : "assi") + f(" (%.0f)", 100 * b); }
bool dentro(const Rettangolo& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }
int paragrafo(Tela& t, const Carattere& c, int x, int y, int largo, const std::string& s, std::uint8_t col, int passo, int al_piu) {
    for (const auto& r : a_capo(c, s, largo)) if (al_piu-- > 0) testo(t, c, x, y, r, col), y += passo;
    return y;
}
void sagoma(Tela& t, const Rettangolo& r, double x, double y, double prua, std::uint8_t c, bool grosso) {      // un aeroplanino visto dall'alto
    const double u = std::cos(prua), v = -std::sin(prua);
    auto riga = [&](double a0, double b0, double a1, double b1) { linea_spessa(t, x + a0 * u - b0 * v, y + a0 * v + b0 * u, x + a1 * u - b1 * v, y + a1 * v + b1 * u, c, grosso ? 2 : 1, &r); };
    riga(6, 0, -6, 0), riga(2, -7, 2, 7), riga(3, -7, 3, 7), riga(-6, -3, -6, 3);
}
bool ha_un_posto(const Scopo& q) { return q.che == Scopo::Che::raggiungi || q.che == Scopo::Che::rifornisci; }
// Le cose a terra come sulle carte dello stato maggiore: un segno per ciascuna, 11 × 11
void segno(Tela& t, const Rettangolo& r, int x, int y, Roba::Che c, std::uint8_t col, std::uint8_t carta) {
    static constexpr const char* D[][11]{
        {"...........", ".#...#...#.", ".#...#...#.", ".#...#...#.", ".#...#...#.", "###.###.###", "###.###.###", "...........", "###########", "...........", "..........."},
        {".....#.....", "....###....", "...#.#.#...", ".....#.....", ".....#.....", ".....#.....", ".#...#...#.", ".#...#...#.", "..#..#..#..", "...#####...", "..........."},
        {".......###.", ".....#####.", "...######..", ".#######...", "########...", "##.####....", "##...#.....", ".....#.....", "....#......", "...##......", "...##......"},
        {"...........", ".........##", ".......##..", ".....##....", "...###.....", "..####.....", "...##......", "..#..#.....", ".#....#....", "...........", "..........."},
        {"...........", "...#####...", "..#######..", ".#########.", "...........", ".####.####.", ".####.####.", "...........", "####.####.#", "####.####.#", "..........."},
        {"...........", "...#.......", "..###...#..", ".#####.###.", "#######.##.", "...........", "......#....", ".....###...", "....#####..", "...#######.", "..........."},
        {"...........", ".#########.", ".#########.", ".#########.", "...........", "..##...##..", ".#..#.#..#.", ".#..#.#..#.", "..##...##..", "...........", "..........."},
        {"...........", "..#........", ".###.......", ".###.#####.", ".###.#####.", "##########.", "##########.", ".#.#..#.#..", "...........", "###########", "..........."},
        {"...........", "....###....", "....###....", "....###....", ".#########.", ".#########.", ".#########.", "....###....", "....###....", "....###....", "..........."},
        {"...........", "..........#", "#........##", "##......##.", ".########..", "..#.##.#...", "..########.", ".##......##", "##........#", "#..........", "..........."},
        {"...........", "..........#", ".........##", "........#.#", "...........", "####.####..", "####.####..", ".##...##...", "...........", "...........", "..........."},
        {"...........", "..#..#..#..", "..#..#..#..", ".###.###.##", "..#..#..#..", ".#.##.##.#.", "...........", "......#....", "#######....", "......#....", "..........."},
        {"...........", "....###....", "....#####..", "...#####...", "..#######..", ".#########.", "##########.", "##########.", ".##....##..", ".##....##..", "..........."},
        {"...##......", "..###......", "...###.....", "...####....", "....##.#...", "..#..####..", ".###..#.##.", "#...###...#", "#.#.#.#.#.#", "#...#.#...#", ".###...###."}};
    static_assert(std::size(D) == static_cast<std::size_t>(Roba::Che::CHE), "ogni cosa a terra ha il suo segno");
    const auto& d = D[static_cast<std::size_t>(c)];
    for (int giro = 0; giro < 2; ++giro)       // prima un orlo del colore della carta: si stacca da strade e curve
        for (int j = 0; j < 11; ++j) for (int i = 0; i < 11; ++i) if (d[j][i] == '#')
            for (int b = giro ? 0 : -1; b <= (giro ? 0 : 1); ++b) for (int a = giro ? 0 : -1; a <= (giro ? 0 : 1); ++a)
                if (const int q = x - 5 + i + a, w = y - 5 + j + b; dentro(r, q, w)) t.pixel(q, w, giro ? col : carta);
}
void tratteggio(Tela& t, const Rettangolo& r, double x0, double y0, double x1, double y1, std::uint8_t c, double fase) {
    const double l = std::hypot(x1 - x0, y1 - y0);
    for (double s = -std::fmod(fase, 8.0); s < l; s += 8) {
        const double a = std::max(0.0, s) / std::max(1.0, l), b = std::min(l, s + 5) / std::max(1.0, l);
        if (b > a) linea_spessa(t, x0 + (x1 - x0) * a, y0 + (y1 - y0) * a, x0 + (x1 - x0) * b, y0 + (y1 - y0) * b, c, 1, &r);
    }
}
void cerchio(Tela& t, const Rettangolo& r, double x, double y, double raggio, std::uint8_t c, bool a_tratti) {
    const int n = std::max(12, static_cast<int>(raggio * 6.3));
    for (int i = 0; i < std::min(n, 4000); ++i) {
        const double g = 2 * PI * i / n;
        if (a_tratti && (i / 4) % 2) continue;
        if (const int q = static_cast<int>(std::lround(x + raggio * std::cos(g))), w = static_cast<int>(std::lround(y + raggio * std::sin(g))); dentro(r, q, w)) t.pixel(q, w, c);
    }
}
template <class T> std::string libero(const std::string& nome, const std::vector<T>& v) {     // il primo numero che nessuno ha
    for (int n = 1;; ++n) if (const std::string s = nome + std::to_string(n); std::none_of(v.begin(), v.end(), [&](const auto& x) { return x.nome == s; })) return s;
}
std::string senza_estensione(const std::string& p) { return fs::path(p).stem().string(); }

// Una passerella dove il fiume si stringe: dal punto indicato si cerca il braccio d'acqua più corto. a è la riva di chi la getta
bool attraversa(const Teatro& te, V3 p, bool nostra, V3& a, V3& b) {
    double meglio = 261;
    for (int k = 0; k < 36; ++k) {
        const V3 d{std::cos(k * PI / 36), std::sin(k * PI / 36), 0};
        double da = 0;
        bool in = false;
        for (double s = -420; s <= 420; s += 3) {
            const V3 q = p + d * s;
            const bool acqua = te.terreno(q.x, q.y) == Terreno::acqua;
            if (acqua && !in) da = s;
            if (!acqua && in && s - da > 24 && s - da + 0.25 * std::abs((s + da) / 2) < meglio && da > -417) meglio = s - da + 0.25 * std::abs((s + da) / 2), a = p + d * (da - 6), b = p + d * (s + 6);
            in = acqua;
        }
    }
    if (meglio > 260) return false;
    if (std::abs(te.dal_fronte(a.x, a.y) - te.dal_fronte(b.x, b.y)) > 1 && (te.dal_fronte(a.x, a.y) > te.dal_fronte(b.x, b.y)) != nostra) std::swap(a, b);
    return a.z = b.z = 0, true;
}
}  // namespace

TavoloMissioni::TavoloMissioni(std::string cartella, std::string libro)
    : dove_(std::move(cartella)), conti_(LibroDuelli::leggi(libro)), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")), grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")),
      medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")) {
    legno(legno_), m_ = Scenario::nuovo(), rileggi();
}

void TavoloMissioni::rumore(Specie s, double p, double fr) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

// ---------------------------------------------------------------- l'elenco

void TavoloMissioni::rileggi(const std::string& mostra) {
    elenco_.clear();
    auto cerca = [&](const std::string& d, Da da, const std::string& mod) {
        std::vector<Voce> v;
        std::error_code e;
        for (fs::directory_iterator i(d, e), fine; !e && i != fine && v.size() < 400; i.increment(e)) {
            if (i->path().extension() != ".toml") continue;
            Voce x;
            x.percorso = i->path().string(), x.da = da, x.mod = mod;
            try { x.s = Scenario::leggi(x.percorso); } catch (const std::exception& g) { x.guasto = g.what(), x.s.titolo = i->path().filename().string(); }
            x.s.id = (da == Da::gioco ? "gioco/" : da == Da::mod ? mod + "/" : "") + senza_estensione(x.percorso);      // due con lo stesso nome in posti diversi hanno conti diversi
            v.push_back(std::move(x));
        }
        std::sort(v.begin(), v.end(), [](const Voce& a, const Voce& b) { return a.s.titolo != b.s.titolo ? a.s.titolo < b.s.titolo : a.percorso < b.percorso; });
        std::move(v.begin(), v.end(), std::back_inserter(elenco_));
    };
    if (!dove_.empty()) cerca(dove_, Da::vostra, "");
    cerca(dati::serie() + "/missioni", Da::gioco, "");
    for (const auto& m : dati::accese()) cerca(m + "/missioni", Da::mod, fs::path(m).filename().string());
    for (int i = 0; i < quante(); ++i) if (!mostra.empty() && elenco_[S(i)].percorso == mostra) quale_ = i;
    quale_ = std::clamp(quale_, 0, std::max(0, quante() - 1)), cima_ = std::clamp(cima_, std::max(0, quale_ - VOCI_IN_VISTA + 1), std::max(0, quale_)), piccola_di_ = -1;
}

int TavoloMissioni::seguito(int di, const std::string& nome) const {      // prima fra quelle dello stesso posto, poi dovunque
    if (nome.empty()) return -1;
    int k = -1;
    for (int i = 0; i < quante(); ++i) {
        const Voce& v = elenco_[S(i)];
        if (!v.guasto.empty() || senza_estensione(v.percorso) != nome) continue;
        if (di >= 0 && di < quante() && v.da == elenco_[S(di)].da && v.mod == elenco_[S(di)].mod) return i;
        if (k < 0) k = i;
    }
    return k;
}
void TavoloMissioni::segna(const Partita& p) {
    conti_.aggiungi(p);
    if (in_carta_ || p.esito == 0) return;
    for (int i = 0; i < quante(); ++i) {
        const Scenario& s = elenco_[S(i)].s;
        if ("missione:" + s.id != p.id) continue;
        const std::string& nome = p.esito == 1 ? s.poi_bene : s.poi_male;
        if (nome.empty()) return s.poi_bene.empty() && s.poi_male.empty() ? void() : avvisa(p.esito == 1 ? "La storia finisce qui." : "Da qui non si va avanti: si può riprovare.");
        const int k = seguito(i, nome);
        if (k < 0) return avvisa("la storia continua con «" + nome + "», ma il file non c'è");
        quale_ = k, cima_ = std::clamp(cima_, std::max(0, quale_ - VOCI_IN_VISTA + 1), quale_), piccola_di_ = -1;
        return avvisa((p.esito == 1 ? "Riuscita. La storia continua: " : "Non è andata. La storia continua lo stesso: ") + elenco_[S(k)].s.titolo);
    }
}

std::string TavoloMissioni::da_copiare() const { return in_carta_ ? m_.a_testo() : elenco_.empty() ? "" : elenco_[S(quale_)].s.a_testo(); }
std::string TavoloMissioni::nome_proposto() const { return nome_file(scenario().titolo) + ".toml"; }
Ordine TavoloMissioni::ordine() const {
    Scenario s = scenario();
    if (in_carta_) s.id = percorso_.empty() ? "bozza" : senza_estensione(percorso_);
    return s.ordine(1 + static_cast<std::uint64_t>(conti_.somma("missione:" + s.id).volte));      // ogni volta gli stessi, ma non allo stesso modo
}
bool TavoloMissioni::esporta(const std::string& p) {
    const std::string dove = fs::path(p).extension() == ".toml" ? p : p + ".toml";
    const bool si = scenario().salva(dove);
    return avvisa(si ? "scritta in " + dove : "non si è potuta scrivere lì"), si;
}
bool TavoloMissioni::ricevi(const std::string& s) {
    try {
        const Scenario x = Scenario::da_testo(s);
        if (da_salvare()) return avvisa("prima salvate o lasciate quella che avete sulla carta"), false;
        if (dove_.empty()) return avvisa("non c'è una cartella dove metterla"), false;
        std::error_code e;
        std::string p = dove_ + "/" + nome_file(x.titolo);
        for (int n = 2; fs::exists(p + (n > 2 ? "_" + std::to_string(n - 1) : "") + ".toml", e) && n < 1000; ++n) if (!fs::exists(p + "_" + std::to_string(n) + ".toml", e)) { p += "_" + std::to_string(n); break; }
        p += ".toml";
        if (!x.salva(p)) return avvisa("la missione è buona, ma non si è potuta scrivere"), false;
        return in_carta_ = false, rileggi(p), rumore(Specie::timbro, 0.5), avvisa("arrivata: " + x.titolo), true;
    } catch (const std::exception& g) { return rumore(Specie::tonfo, 0.3), avvisa(std::string("non si può prendere: ") + g.what()), false; }
}
bool TavoloMissioni::ricevi_file(const std::string& p) {
    std::error_code e;
    if (!fs::is_regular_file(p, e) || fs::file_size(p, e) > Scenario::PESO || e) return avvisa("non è un file di missione"), false;
    std::ifstream in(p, std::ios::binary);
    return ricevi({std::istreambuf_iterator<char>(in), {}});
}

// ---------------------------------------------------------------- la carta

void TavoloMissioni::inquadra(Inquadratura& v, const Scenario& s) const {
    const Teatro& te = Teatro::piave();
    double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
    auto con = [&](V3 p) { x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), y0 = std::min(y0, p.y), y1 = std::max(y1, p.y); };
    if (!s.da_terra) con(s.p);
    else for (const auto& c : te.campi) if (c.nome == s.campo) con({c.x, c.y, 0});
    for (const auto& q : s.rotta) con(q.p);
    for (const auto& w : s.voli) { con(w.p); for (V3 p : w.rotta) con(p); }
    for (const auto& r : s.robe) con(r.p);
    for (const auto& q : s.scopi) if (ha_un_posto(q)) con(q.p);
    if (x0 > x1) con(te.da_geo(45.77, 12.38));
    v.mpp = std::clamp(std::max((x1 - x0) / (v.r.w - 70), (y1 - y0) / (v.r.h - 60)), 14.0, 160.0), v.cx = (x0 + x1) / 2, v.cy = (y0 + y1) / 2;
    const double mx = v.mpp * v.r.w / 2, my = v.mpp * v.r.h / 2;
    v.cx = te.est - te.ovest > 2 * mx ? std::clamp(v.cx, te.ovest + mx, te.est - mx) : (te.ovest + te.est) / 2, v.cy = te.nord - te.sud > 2 * my ? std::clamp(v.cy, te.sud + my, te.nord - my) : (te.sud + te.nord) / 2;
}
void TavoloMissioni::carta_dentro() {
    const Teatro& te = Teatro::piave();
    vista_.mpp = std::clamp(vista_.mpp, 6.0, std::min((te.est - te.ovest) / vista_.r.w, (te.nord - te.sud) / vista_.r.h));
    const double mx = vista_.mpp * vista_.r.w / 2, my = vista_.mpp * vista_.r.h / 2;
    // tutta allargata i due bordi coincidono, e l'arrotondamento può scambiarli: allora si sta nel mezzo
    auto fra = [](double q, double da, double a) { return da < a ? std::clamp(q, da, a) : (da + a) / 2; };
    vista_.cx = fra(vista_.cx, te.ovest + mx, te.est - mx), vista_.cy = fra(vista_.cy, te.sud + my, te.nord - my);
}
void TavoloMissioni::zoom(double q, double x, double y) {      // quello che sta sotto il topo ci resta
    const double X = vista_.X(x), Y = vista_.Y(y);
    vista_.mpp *= q, carta_dentro(), vista_.cx += X - vista_.X(x), vista_.cy += Y - vista_.Y(y), carta_dentro();
}

void TavoloMissioni::apri_carta(Scenario s, std::string percorso) {
    m_ = std::move(s), percorso_ = std::move(percorso), salvata_ = m_.a_testo();
    prima_.clear(), poi_.clear(), ultima_chiave_ = -1, foglio_ = missione, riga_ = cima_r_ = tappa_ = 0, posa_ = Posa::no, preso_ = {}, in_carta_ = true, scrive_ = false, sicuro_ = 0;
    for (int& q : quale_di_) q = 0;
    vista_.r = CARTA, inquadra(vista_, m_), guasti_ = m_.guasti(), rumore(Specie::carta, 0.5);
}

void TavoloMissioni::tocca(int chiave) {
    sicuro_ = 0;
    if (chiave >= 0 && chiave == ultima_chiave_ && t_ - ultima_t_ < 1.5) return void(ultima_t_ = t_);      // dieci scatti della stessa voce si annullano in una volta
    ultima_chiave_ = chiave, ultima_t_ = t_;
    if (prima_.size() >= 200) prima_.erase(prima_.begin());
    prima_.push_back(m_), poi_.clear();
}
void TavoloMissioni::cambiata() {
    for (const int g : {voli, terra, scopi, eventi}) scelto(g) = std::clamp(scelto(g), 0, std::max(0, quanti_in(g) - 1));
    const int n = foglio_ == voi ? N(m_.rotta) : foglio_ == voli && !m_.voli.empty() ? N(m_.voli[S(scelto(voli))].rotta) : 0;
    tappa_ = std::clamp(tappa_, 0, std::max(0, n - 1)), riga_ = std::clamp(riga_, 0, std::max(0, N(righe()) - 1));
    guasti_ = m_.guasti();
}
void TavoloMissioni::indietro(std::vector<Scenario>& da, std::vector<Scenario>& a) {
    if (da.empty()) return avvisa(&da == &prima_ ? "niente da annullare" : "niente da rifare");
    // quello che si stava posando o trascinando può non esserci più
    a.push_back(std::move(m_)), m_ = std::move(da.back()), da.pop_back(), ultima_chiave_ = -1, posa_ = Posa::no, preso_ = {}, cambiata(), rumore(Specie::carta, 0.3);
}
bool TavoloMissioni::chiede(int che, const std::string& frase) {
    if (sicuro_ == che && t_ < sicuro_t_) return sicuro_ = 0, true;
    return sicuro_ = che, sicuro_t_ = t_ + 5, avvisa(frase), false;
}
bool TavoloMissioni::salva() {
    if (dove_.empty()) return avvisa("non c'è una cartella dove salvarla"), false;
    if (percorso_.empty()) {
        std::error_code e;
        const std::string base = dove_ + "/" + nome_file(m_.titolo);
        percorso_ = base + ".toml";
        for (int n = 2; fs::exists(percorso_, e) && n < 1000; ++n) percorso_ = base + "_" + std::to_string(n) + ".toml";
    }
    if (!m_.salva(percorso_)) return avvisa("non si è potuta salvare: " + percorso_), false;
    salvata_ = m_.a_testo(), rumore(Specie::timbro, 0.5);
    const auto gravi = std::count_if(guasti_.begin(), guasti_.end(), [](const auto& g) { return g.grave; });
    return avvisa(gravi ? "salvata, ma non si può ancora volare" : "salvata"), rileggi(percorso_), true;
}

int TavoloMissioni::quanti_in(int g) const { return g == voli ? N(m_.voli) : g == terra ? N(m_.robe) : g == scopi ? N(m_.scopi) : g == eventi ? N(m_.eventi) : 0; }

std::vector<std::pair<TavoloMissioni::Preso, V3>> TavoloMissioni::punti() const {
    std::vector<std::pair<Preso, V3>> r;
    if (!m_.da_terra) r.push_back({{Cosa::voi}, m_.p});
    for (int i = 0; i < N(m_.rotta); ++i) r.push_back({{Cosa::tappa, i}, m_.rotta[S(i)].p});
    for (int i = 0; i < N(m_.voli); ++i) {
        r.push_back({{Cosa::volo, i}, m_.voli[S(i)].p});
        for (int k = 0; k < N(m_.voli[S(i)].rotta); ++k) r.push_back({{Cosa::tappa_volo, i, k}, m_.voli[S(i)].rotta[S(k)]});
    }
    for (int i = 0; i < N(m_.robe); ++i) {
        r.push_back({{Cosa::roba, i}, m_.robe[S(i)].p});
        if (m_.robe[S(i)].che == Roba::Che::ponte || Scenario::in_marcia(m_.robe[S(i)].che)) r.push_back({{Cosa::riva, i}, m_.robe[S(i)].b});
    }
    for (int i = 0; i < N(m_.scopi); ++i) if (ha_un_posto(m_.scopi[S(i)])) r.push_back({{Cosa::scopo, i}, m_.scopi[S(i)].p});
    for (int i = 0; i < N(m_.eventi); ++i) if (m_.eventi[S(i)].quando == Innesco::Quando::vicino) r.push_back({{Cosa::evento, i}, m_.eventi[S(i)].p});
    return r;
}
TavoloMissioni::Preso TavoloMissioni::sotto(int x, int y) const {
    Preso m;
    double d = 11;
    auto suo = [&](Cosa c) { return c == Cosa::voi || c == Cosa::tappa ? voi : c == Cosa::volo || c == Cosa::tappa_volo ? voli : c == Cosa::roba || c == Cosa::riva ? terra : c == Cosa::scopo ? scopi : eventi; };
    for (const auto& [q, p] : punti()) {
        const double l = std::hypot(vista_.x(p.x) - x, vista_.y(p.y) - y) - (suo(q.c) == foglio_ ? 4 : 0);      // a parità di posto vince quello di cui si sta parlando
        if (l < d) d = l, m = q;
    }
    return m;
}
void TavoloMissioni::vai_a(const Preso& q) {
    const int g = q.c == Cosa::voi || q.c == Cosa::tappa ? voi : q.c == Cosa::volo || q.c == Cosa::tappa_volo ? voli : q.c == Cosa::roba || q.c == Cosa::riva ? terra : q.c == Cosa::scopo ? scopi : q.c == Cosa::evento ? eventi : foglio_;
    if (q.c == Cosa::niente) return;
    if (g != foglio_ || (g > voi && scelto(g) != q.i)) riga_ = cima_r_ = 0;
    foglio_ = g;
    if (g > voi) scelto(g) = q.i;
    tappa_ = q.c == Cosa::tappa ? q.i : q.c == Cosa::tappa_volo ? q.k : 0;
}
// Un punto fuori dalla carta il file non lo accetta: la missione non si rileggerebbe più
static V3 sulla_carta(V3 p) {
    const Teatro& te = Teatro::piave();
    return p.x = std::clamp(p.x, te.ovest + 50, te.est - 50), p.y = std::clamp(p.y, te.sud + 50, te.nord - 50), p;
}
void TavoloMissioni::sposta(const Preso& q, V3 p) {
    p = sulla_carta(p);
    auto va = [&](V3& a) { a.x = p.x, a.y = p.y; };
    switch (q.c) {
        case Cosa::voi: va(m_.p); break;
        case Cosa::tappa: va(m_.rotta[S(q.i)].p); break;
        case Cosa::volo: va(m_.voli[S(q.i)].p); break;
        case Cosa::tappa_volo: va(m_.voli[S(q.i)].rotta[S(q.k)]); break;
        case Cosa::roba: { Roba& r = m_.robe[S(q.i)]; const V3 d = r.b - r.p; va(r.p), r.b = sulla_carta(r.p + d); break; }
        case Cosa::riva: va(m_.robe[S(q.i)].b); break;
        case Cosa::scopo: va(m_.scopi[S(q.i)].p); break;
        case Cosa::evento: va(m_.eventi[S(q.i)].p); break;
        default: break;
    }
}
// Dove si è lasciata, una cosa a terra si sistema: il treno sui binari, la passerella da riva a riva, un campo dove c'è posto
void TavoloMissioni::sistema(Roba& r, bool nuova_) {
    const Teatro& te = Teatro::piave();
    const struct Bordo { Roba& r; ~Bordo() { r.p = sulla_carta(r.p); if (r.che == Roba::Che::ponte || Scenario::in_marcia(r.che)) r.b = sulla_carta(r.b); } } bordo{r};      // binari e rive si cercano anche oltre il margine
    if (nuova_) r.nostra = te.nostra(r.p.x, r.p.y);
    if (r.che == Roba::Che::blindate || r.che == Roba::Che::ciclisti) r.nostra = true;                 // solo il Regio Esercito
    if (r.che == Roba::Che::treno) { if (!sui_binari(te, r.p, r.prua, 2500)) avvisa("qui vicino non passa nessun binario"); return; }
    if (r.che == Roba::Che::ponte) { if (!attraversa(te, r.p, r.nostra, r.p, r.b)) r.b = sulla_carta(r.p + V3{80, 0, 0}), avvisa("qui non c'è un braccio d'acqua da passare"); return; }
    if (Scenario::in_marcia(r.che)) {          // cammina: gli serve un posto dove andare
        if (const double d = std::hypot(r.b.x - r.p.x, r.b.y - r.p.y); d < 400 || d > 30000) r.b = sulla_carta(r.p + V3{0, (r.nostra ? r.p.y + 2550 < te.nord : r.p.y - 2550 < te.sud) ? 2500.0 : -2500.0, 0}), avvisa("trascinate l'altro capo: è dove arriva");
        return;
    }
    if (nuova_) {                              // guarda la linea, dalla parte sua
        const double e = 400;
        const V3 g{te.dal_fronte(r.p.x + e, r.p.y) - te.dal_fronte(r.p.x - e, r.p.y), te.dal_fronte(r.p.x, r.p.y + e) - te.dal_fronte(r.p.x, r.p.y - e), 0};
        r.prua = std::atan2(r.nostra ? -g.y : g.y, r.nostra ? -g.x : g.x);
    }
    if (r.che == Roba::Che::pallone || r.che == Roba::Che::nido || r.che == Roba::Che::contraerea) return;
    for (int k = 0; k < 60; ++k) {
        const double g = 2.4 * k, l = 60 * std::sqrt(static_cast<double>(k));
        if (const V3 q = sulla_carta(r.p + V3{l * std::cos(g), l * std::sin(g), 0}); campo_libero(te, q, 60)) {
            if (k) avvisa(f("spostata di %.0f metri, dove c'è posto", l));
            return void(r.p = q);
        }
    }
}

// ---------------------------------------------------------------- le voci del foglio

std::vector<TavoloMissioni::Riga> TavoloMissioni::righe() {
    std::vector<Riga> r;
    auto scritta = [&](const char* n, std::string& s, std::size_t l, const char* sp) { r.push_back({n, s.empty() ? "..." : s, std::string(sp) + " Invio: si scrive.", {}, {}, &s, l}); };
    auto scelta = [&](const char* n, std::string v, const char* sp, std::function<void(int)> c) { r.push_back({n, std::move(v), sp, std::move(c), {}, nullptr, 0}); };
    auto azione = [&](const char* n, const char* sp, std::function<void()> c) { r.push_back({n, "", sp, {}, std::move(c), nullptr, 0}); };
    auto si = [](bool b) { return std::string(b ? "sì" : "no"); };
    auto quota = [&](double& z) { scelta("quota", f("%.0f m", z), "Metri sul livello del mare.", [&z](int d) { z = std::clamp(std::round((z + 100 * d) / 100) * 100, 200.0, 6000.0); }); };
    auto quale = [&](int g, const char* n) { scelta(n, f("%.0f di %.0f", scelto(g) + 1, quanti_in(g)), "Quale si sta guardando. N ne aggiunge uno, Canc toglie questo.", [this, g](int d) { scelto(g) = gira(scelto(g), d > 0 ? 1 : -1, quanti_in(g)), tappa_ = 0; }); };
    const bool noi = aereo_nostro(m_.aereo);
    const auto volo_detto = [&](int i) { return i >= 0 && i < N(m_.voli) ? m_.voli[S(i)].nome : std::string("?"); };
    const auto roba_detta = [&](int i) { return i >= 0 && i < N(m_.robe) ? m_.robe[S(i)].nome : std::string("?"); };
    // il prossimo che va bene, girando; −1 è una scelta anche lui, se si vuole
    auto prossimo = [](int da, int d, int n, bool anche_nessuno, const std::function<bool(int)>& va) {
        const int primo = anche_nessuno ? -1 : 0, tutti = n - primo;
        if (tutti <= 0) return da;
        int k = std::max(da, primo);
        for (int i = 0; i < tutti; ++i) if (k = gira(k - primo, d > 0 ? 1 : -1, tutti) + primo; k < 0 || va(k)) return k;
        return da;
    };
    if (foglio_ == missione) {
        scritta("titolo", m_.titolo, Scenario::TITOLO, "Come si chiama. Il file prende il nome da qui."), scritta("autore", m_.autore, Scenario::NOME, "Chi l'ha scritta: viaggia col file.");
        scritta("racconto", m_.racconto, Scenario::RACCONTO, "Quello che si legge prima di partire."), scritta("se riesce", m_.bene, Scenario::TESTO * 2, "Una frase per il rapporto, quando va bene."), scritta("se fallisce", m_.male, Scenario::TESTO * 2, "E una per quando va male.");
        scelta("giorno", data_scritta(m_.giorno), "Da che giorno dipendono gli aerei che ci sono, il cielo e la lunghezza del giorno. PagSu e PagGiù: di dieci in dieci.", [this](int d) { m_.giorno = std::clamp(m_.giorno + d, primo_giorno(), armistizio()); });
        scelta("ora", ora_scritta(m_.ora) + " del sole", "L'ora del sole; d'estate l'orologio di chi vola ne segna una di più.", [this](int d) { m_.ora = std::fmod(std::round(m_.ora * 4 + d) / 4 + 24, 24.0); });
        scelta("tempo", TEMPO[S(m_.tempo)], "Un tempo scelto, o quello che fece davvero quel giorno.", [this](int d) { m_.tempo = gira(m_.tempo, d > 0 ? 1 : -1, DEL_GIORNO + 1); });
        scelta("tempo limite", m_.limite > 0 ? f("%.0f minuti", m_.limite) : "nessuno", "Passato questo, gli scopi non raggiunti sono perduti. Tornare a casa non scade mai.", [this](int d) { m_.limite = std::clamp(std::round(m_.limite + d), 0.0, 180.0); });
        scelta("retrovie", m_.retrovie ? "come quel giorno" : "vuote", "Batterie, campi, depositi e treni che la carta mette lì quel giorno, oltre a quello che posate voi.", [this](int) { m_.retrovie = !m_.retrovie; });
    }
    if (foglio_ == missione) {
        std::vector<std::string> nomi, titoli;              // le missioni a cui si può andare: quelle proprie, poi quelle del gioco e delle mod
        for (const auto& v : elenco_) if (const std::string q = senza_estensione(v.percorso); v.guasto.empty() && v.percorso != percorso_ && nome_seguito(q) == q && std::find(nomi.begin(), nomi.end(), q) == nomi.end()) nomi.push_back(q), titoli.push_back(v.s.titolo);
        auto poi = [&](const char* nome, std::string& segue, const char* spiega) {
            const auto i = std::find(nomi.begin(), nomi.end(), segue);
            scelta(nome, segue.empty() ? "la storia finisce" : i == nomi.end() ? segue + " (manca)" : titoli[static_cast<std::size_t>(i - nomi.begin())], spiega, [nomi, &segue](int d) {
                const auto j = std::find(nomi.begin(), nomi.end(), segue);
                const int k = gira(segue.empty() || j == nomi.end() ? 0 : static_cast<int>(j - nomi.begin()) + 1, d > 0 ? 1 : -1, N(nomi) + 1);
                segue = k == 0 ? "" : nomi[S(k - 1)];
            });
        };
        poi("riuscita, poi", m_.poi_bene, "Le missioni si legano in una campagna: finita questa, l'elenco porta a quella."), poi("fallita, poi", m_.poi_male, "Anche una sconfitta può andare avanti, per un'altra strada.");
    }
    if (foglio_ == voi) {
        scelta("aereo", AEREO[S(m_.aereo)], "Quello di chi gioca. Decide anche da che parte si sta.", [this](int d) {
            const bool prima = aereo_nostro(m_.aereo), era_idro = aereo_idro(m_.aereo);
            m_.aereo = gira(m_.aereo, d > 0 ? 1 : -1, AEREI_IN_VOLO), m_.razzi = false, m_.carico = carichi_di(m_.aereo).empty() ? SENZA_BOMBE : 0;
            if (prima != aereo_nostro(m_.aereo) || era_idro != aereo_idro(m_.aereo)) m_.campo = casa_di(m_.aereo);
        });
        scelta("si comincia", m_.da_terra ? "sul campo" : "già in volo", "Dal campo si parte col motore spento, e gli avieri fanno il loro lavoro.", [this](int) { m_.da_terra = !m_.da_terra; });
        scelta("campo", m_.campo, "Da dove si parte, e dove si torna.", [this, noi, prossimo](int d) {
            const auto& c = Teatro::piave().campi;
            int k = 0;
            for (int i = 0; i < N(c); ++i) if (c[S(i)].nome == m_.campo) k = i;
            m_.campo = c[S(prossimo(k, d, N(c), false, [&](int i) { return c[S(i)].nostro == noi && c[S(i)].acqua == aereo_idro(m_.aereo); }))].nome;
        });
        if (!m_.da_terra) quota(m_.p.z), scelta("prua", bussola(m_.prua), "Verso dove si guarda all'inizio: 0 nord, 90 est.", [this](int d) { m_.prua = gira_prua(m_.prua, d); });
        if (const auto& c = carichi_di(m_.aereo); !c.empty())
            scelta("bombe", m_.carico < 0 || m_.carico >= N(c) ? "nessuna" : c[S(m_.carico)].nome, "Che cosa è appeso alla partenza.", [this](int d) { m_.carico = gira(m_.carico + 1, d > 0 ? 1 : -1, N(carichi_di(m_.aereo)) + 1) - 1; });
        scelta("razzi", si(m_.razzi), "I Le Prieur sui montanti, contro i palloni. Solo su chi li portava.", [this](int) { m_.razzi = !m_.razzi; });
        if (aereo_da_caccia(m_.aereo)) scelta("compagni", m_.compagni ? std::to_string(m_.compagni) : "nessuno", "La vostra pattuglia: siete voi il capo, e obbediscono ai segnali.", [this](int d) {
            int altri = 1;
            for (const auto& x : m_.voli) altri += x.quanti;
            m_.compagni = std::clamp(m_.compagni + d, 0, std::clamp(Scenario::IN_ARIA - altri, 0, 3));
        });
        azione("aggiungi una tappa", "Poi si indica sulla carta dove: una dopo l'altra, finché non si preme Esc.", [this] { posa_ = Posa::tappa; });
        if (!m_.rotta.empty()) {
            auto& q = m_.rotta[S(std::min(tappa_, N(m_.rotta) - 1))];
            scelta("tappa", f("%.0f di %.0f", tappa_ + 1, N(m_.rotta)), "Quale tappa della vostra rotta.", [this](int d) { tappa_ = gira(tappa_, d > 0 ? 1 : -1, N(m_.rotta)); });
            scritta("  nome", q.nome, Scenario::NOME, "Come la chiama la carta. Vuoto: lo dice il luogo."), scelta("  quota", f("%.0f m", q.p.z), "A che quota passarci.", [&q](int d) { q.p.z = std::clamp(std::round((q.p.z + 100 * d) / 100) * 100, 200.0, 6000.0); });
            azione("  togli la tappa", "Via dalla rotta.", [this] { tocca(), m_.rotta.erase(m_.rotta.begin() + tappa_), cambiata(); });
        }
    }
    if (foglio_ == voli && !m_.voli.empty()) {
        Volo& v = m_.voli[S(scelto(voli))];
        const bool suoi = aereo_nostro(v.aereo);
        quale(voli, "volo"), scritta("nome", v.nome, Scenario::NOME, "Come lo chiamano gli scopi e gli eventi.");
        scelta("aereo", AEREO[S(v.aereo)], "Il tipo dice anche la parte: è con voi, o contro di voi.", [&v](int d) { v.aereo = gira(v.aereo, d > 0 ? 1 : -1, AEREI_IN_VOLO); });
        scelta("quanti", std::to_string(v.quanti), "In tutto, in una missione, stanno in aria ventiquattro aerei.", [this, &v](int d) {
            int altri = 1 + m_.compagni - v.quanti;
            for (const auto& x : m_.voli) altri += x.quanti;
            v.quanti = std::clamp(v.quanti + d, 1, std::max(1, std::min(6, Scenario::IN_ARIA - altri)));
        });
        scelta("bravura", bravura_scritta(v.bravura), "Reazione, mira, sangue freddo. Non barano: un asso ha lo stesso aereo di un novellino.", [&v](int d) { v.bravura = std::clamp(std::round(v.bravura * 20 + d) / 20, 0.0, 1.0); });
        scelta("che cosa fa", nome_di(v.fa), "Va a caccia di chi incontra; segue la sua rotta e si difende; resta con qualcuno; o mitraglia una cosa a terra.", [this, &v, suoi, prossimo](int d) {
            v.fa = static_cast<Volo::Fa>(gira(static_cast<int>(v.fa), d > 0 ? 1 : -1, static_cast<int>(Volo::Fa::FA))), v.di = -1;
            if (v.fa == Volo::Fa::assalto) v.di = prossimo(-1, 1, N(m_.robe), true, [&](int i) { return m_.robe[S(i)].nostra != suoi; });
        });
        if (v.fa == Volo::Fa::scorta) scelta("  di chi", v.di < 0 ? "vostra" : volo_detto(v.di), "Chi accompagnano.", [this, &v, suoi, prossimo](int d) { const int io = scelto(voli); v.di = prossimo(v.di, d, N(m_.voli), true, [&](int i) { return i != io && aereo_nostro(m_.voli[S(i)].aereo) == suoi; }); });
        if (v.fa == Volo::Fa::assalto) scelta("  che cosa", roba_detta(v.di), "Il bersaglio: una cosa posata a terra dall'altra parte. I biposto ci lasciano le bombe.", [this, &v, suoi, prossimo](int d) { v.di = prossimo(v.di, d, N(m_.robe), false, [&](int i) { return m_.robe[S(i)].nostra != suoi; }); });
        scelta("entra", v.entra < 0 ? "quando lo chiama un evento" : v.entra == 0 ? "dall'inizio" : f("dopo %.1f minuti", v.entra), "Quando compare sulla scena.", [&v](int d) { v.entra = std::clamp((v.entra < 0 ? (d > 0 ? -0.5 : -1.0) : v.entra) + 0.5 * d, -1.0, 180.0), v.entra = v.entra < 0 ? -1 : v.entra; });
        quota(v.p.z), scelta("prua", bussola(v.prua), "Verso dove volano quando compaiono.", [&v](int d) { v.prua = gira_prua(v.prua, d); });
        azione("aggiungi una tappa", "Poi si indica sulla carta dove: una dopo l'altra, finché non si preme Esc.", [this] { posa_ = Posa::tappa_volo; });
        if (!v.rotta.empty()) {
            scelta("tappa", f("%.0f di %.0f", tappa_ + 1, N(v.rotta)), "Quale tappa della loro rotta.", [this, &v](int d) { tappa_ = gira(tappa_, d > 0 ? 1 : -1, N(v.rotta)); });
            double& z = v.rotta[S(std::min(tappa_, N(v.rotta) - 1))].z;
            scelta("  quota", f("%.0f m", z), "A che quota ci passano.", [&z](int d) { z = std::clamp(std::round((z + 100 * d) / 100) * 100, 200.0, 6000.0); });
            azione("  togli la tappa", "Via dalla rotta.", [this, &v] { tocca(), v.rotta.erase(v.rotta.begin() + tappa_), cambiata(); });
        }
    }
    if (foglio_ == terra && !m_.robe.empty()) {
        Roba& q = m_.robe[S(scelto(terra))];
        const int i = scelto(terra);
        quale(terra, "cosa"), scritta("nome", q.nome, Scenario::NOME, "Come la chiamano gli scopi.");
        scelta("che cos'è", nome_di(q.che), "Batterie e contraerea sparano, i depositi saltano, i treni stanno sui binari, le passerelle sul fiume.", [this, i](int d) {
            Roba& x = m_.robe[S(i)];
            const std::string prima = nome_di(x.che);
            x.che = ultima_roba_ = static_cast<Roba::Che>(gira(static_cast<int>(x.che), d > 0 ? 1 : -1, static_cast<int>(Roba::Che::CHE)));
            if (x.nome.rfind(prima + " ", 0) == 0) x.nome.clear(), x.nome = libero(std::string(nome_di(x.che)) + " ", m_.robe);
            x.quanti = std::clamp(x.quanti, 1, Scenario::massimo(x.che)), sistema(x, false);
        });
        scelta("di chi", q.nostra ? "italiana" : "austro-ungarica", "Chi la tiene, e a chi spara.", [&q](int) { q.nostra = !q.nostra || q.che == Roba::Che::blindate || q.che == Roba::Che::ciclisti; });
        if (Scenario::massimo(q.che) > 1) scelta("quanti", std::to_string(q.quanti), "Pezzi, tende, cataste, carri, vagoni, plotoni o autoblindo.", [&q](int d) { q.quanti = std::clamp(q.quanti + d, 1, Scenario::massimo(q.che)); });
        if (q.che == Roba::Che::pallone) scelta("cavo", f("%.0f m", q.quota), "Quanto è alto sopra il verricello.", [&q](int d) { q.quota = std::clamp(q.quota + 50 * d, 100.0, 1500.0); });
        else if (q.che != Roba::Che::ponte && q.che != Roba::Che::treno && !Scenario::in_marcia(q.che)) scelta("prua", bussola(q.prua), "Verso dove è rivolta.", [&q](int d) { q.prua = gira_prua(q.prua, d); });
    }
    if (foglio_ == scopi && !m_.scopi.empty()) {
        Scopo& q = m_.scopi[S(scelto(scopi))];
        quale(scopi, "scopo");
        scelta("che cosa", nome_di(q.che), "Che cosa vuol dire riuscire. Fatti tutti quelli necessari, si può tornare.", [this, &q, noi, prossimo](int d) {
            q.che = static_cast<Scopo::Che>(gira(static_cast<int>(q.che), d > 0 ? 1 : -1, static_cast<int>(Scopo::Che::CHE))), q.chi = -1, q.quanti = 1, q.cosa = false;
            if (q.che == Scopo::Che::proteggi) q.chi = prossimo(-1, 1, N(m_.voli), true, [&](int i) { return aereo_nostro(m_.voli[S(i)].aereo) == noi; });
            if (q.che == Scopo::Che::distruggi) q.chi = prossimo(-1, 1, N(m_.robe), true, [&](int i) { return m_.robe[S(i)].nostra != noi; });
            if (ha_un_posto(q) && q.p.x == 0 && q.p.y == 0) q.p = {vista_.cx, vista_.cy, 0};
        });
        if (q.che == Scopo::Che::abbatti) scelta("  chi", q.chi < 0 ? "chiunque dei nemici" : volo_detto(q.chi), "Un volo preciso, o il primo che capita.", [this, &q, noi, prossimo](int d) { q.chi = prossimo(q.chi, d, N(m_.voli), true, [&](int i) { return aereo_nostro(m_.voli[S(i)].aereo) != noi; }); });
        if (q.che == Scopo::Che::proteggi) scelta("  che cosa", q.cosa ? "una cosa a terra" : "un volo", "Un volo da riportare a casa, o una cosa vostra a terra che deve restare intera.", [this, &q, noi, prossimo](int) {
            q.cosa = !q.cosa, q.quanti = 1;
            q.chi = q.cosa ? prossimo(-1, 1, N(m_.robe), true, [&](int i) { return m_.robe[S(i)].nostra == noi; }) : prossimo(-1, 1, N(m_.voli), true, [&](int i) { return aereo_nostro(m_.voli[S(i)].aereo) == noi; });
        });
        if (q.che == Scopo::Che::proteggi && q.cosa) scelta("  quale", roba_detta(q.chi), "Una cosa posata a terra dalla vostra parte.", [this, &q, noi, prossimo](int d) { q.chi = prossimo(q.chi, d, N(m_.robe), false, [&](int i) { return m_.robe[S(i)].nostra == noi; }); });
        if (q.che == Scopo::Che::proteggi && !q.cosa) scelta("  chi", volo_detto(q.chi), "Il volo da riportare a casa.", [this, &q, noi, prossimo](int d) { q.chi = prossimo(q.chi, d, N(m_.voli), false, [&](int i) { return aereo_nostro(m_.voli[S(i)].aereo) == noi; }); });
        if (q.che == Scopo::Che::distruggi) scelta("  che cosa", roba_detta(q.chi), "Una cosa posata a terra dall'altra parte.", [this, &q, noi, prossimo](int d) { q.chi = prossimo(q.chi, d, N(m_.robe), false, [&](int i) { return m_.robe[S(i)].nostra != noi; }), q.quanti = 1; });
        if (q.che == Scopo::Che::rifornisci || (q.che <= Scopo::Che::proteggi && !q.cosa)) scelta("  quanti", std::to_string(q.quanti), "Quanti bastano: aerei da abbattere o da salvare, pezzi da mettere fuori uso, ceste da far arrivare.", [&q](int d) { q.quanti = std::clamp(q.quanti + d, 1, 60); });
        if (q.che == Scopo::Che::resisti) scelta("  quanto", f("%.1f minuti", q.minuti), "Per quanto restare in volo.", [&q](int d) { q.minuti = std::clamp(q.minuti + 0.5 * d, 0.5, 120.0); });
        if (ha_un_posto(q)) scelta("  raggio", f("%.0f m", q.raggio), "Quanto vicino bisogna passare, o far cadere. Il punto si trascina sulla carta.", [&q](int d) { q.raggio = std::clamp(q.raggio + 100 * d, 100.0, 10000.0); });
        scelta("necessario", si(!q.facoltativo), "Uno facoltativo si segna sul rapporto, ma non decide.", [&q](int) { q.facoltativo = !q.facoltativo; }), scritta("scritto", q.testo, Scenario::TESTO, "Come lo si legge sull'ordine. Vuoto: lo scrive il gioco.");
    }
    if (foglio_ == eventi && !m_.eventi.empty()) {
        Innesco& q = m_.eventi[S(scelto(eventi))];
        quale(eventi, "evento");
        scelta("succede", nome_di(q.quando), "Che cosa lo fa scattare. Ogni evento succede una volta sola.", [this, &q](int d) {
            q.quando = static_cast<Innesco::Quando>(gira(static_cast<int>(q.quando), d > 0 ? 1 : -1, static_cast<int>(Innesco::Quando::QUANDO)));
            q.chi = (q.quando == Innesco::Quando::scopo ? m_.scopi.empty() : m_.voli.empty()) ? -1 : 0;
            if (q.quando == Innesco::Quando::vicino && q.p.x == 0 && q.p.y == 0) q.p = {vista_.cx, vista_.cy, 0};
        });
        if (q.quando == Innesco::Quando::tempo) scelta("  dopo", f("%.1f minuti", q.minuti), "Contati dall'inizio.", [&q](int d) { q.minuti = std::clamp(q.minuti + 0.5 * d, 0.0, 180.0); });
        if (q.quando == Innesco::Quando::vicino) scelta("  raggio", f("%.0f m", q.raggio), "Quanto vicino al punto. Il punto si trascina sulla carta.", [&q](int d) { q.raggio = std::clamp(q.raggio + 250 * d, 250.0, 20000.0); });
        if (q.quando == Innesco::Quando::scopo) scelta("  quale", q.chi < 0 || q.chi >= N(m_.scopi) ? "?" : m_.detto(m_.scopi[S(q.chi)]), "Lo scopo che dev'essere raggiunto.", [this, &q](int d) { if (!m_.scopi.empty()) q.chi = gira(q.chi, d > 0 ? 1 : -1, N(m_.scopi)); });
        if (q.quando == Innesco::Quando::perduto) scelta("  quale", volo_detto(q.chi), "Il volo di cui non deve restare nessuno.", [this, &q](int d) { if (!m_.voli.empty()) q.chi = gira(q.chi, d > 0 ? 1 : -1, N(m_.voli)); });
        scelta("fa entrare", q.entra < 0 ? "nessuno" : volo_detto(q.entra), "Un volo che compare in quel momento, dov'è disegnato.", [this, &q, prossimo](int d) {
            q.entra = prossimo(q.entra, d, N(m_.voli), true, [](int) { return true; });
            if (q.entra >= 0) m_.voli[S(q.entra)].entra = -1;
        });
        scritta("dice", q.testo, Scenario::TESTO, "Quello che si legge in quel momento.");
    }
    return r;
}

void TavoloMissioni::muovi_riga(int d) {
    const int n = N(righe());
    if (!n) return;
    riga_ = gira(riga_, d, n), cima_r_ = std::clamp(cima_r_, std::max(0, riga_ - IN_VISTA + 1), riga_), rumore(Specie::tasto, 0.2, 320);
}
void TavoloMissioni::regola(int d) {
    if (riga_ >= N(righe()) || !righe()[S(riga_)].cambia) return;
    const std::string nome = righe()[S(riga_)].nome;
    // guardare un altro volo, o un'altra tappa, non è cambiare la missione
    const bool guarda = nome == "volo" || nome == "cosa" || nome == "scopo" || nome == "evento" || nome == "tappa";
    if (!guarda) tocca(foglio_ * 100000 + (foglio_ > voi ? scelto(foglio_) : 0) * 1000 + riga_);
    righe()[S(riga_)].cambia(d), cambiata(), rumore(Specie::tasto, 0.25, 420);
}
void TavoloMissioni::apre_riga() {
    auto r = righe();
    if (riga_ >= N(r)) return aggiunge();
    const Riga q = r[S(riga_)];
    if (q.testo) scrive_ = true, penna_ = *q.testo, rumore(Specie::carta, 0.2);
    else if (q.apri) q.apri(), cx_ = CARTA.x + CARTA.w / 2, cy_ = CARTA.y + CARTA.h / 2;
    else regola(1);
}

void TavoloMissioni::aggiunge() {
    cx_ = CARTA.x + CARTA.w / 2, cy_ = CARTA.y + CARTA.h / 2;
    auto pieno = [&](int n) { return avvisa(f("ce ne stanno al massimo %.0f", n)); };
    if (foglio_ == voli) { if (N(m_.voli) >= Scenario::VOLI) return pieno(Scenario::VOLI); posa_ = Posa::volo; }
    else if (foglio_ == terra) { if (N(m_.robe) >= Scenario::ROBE) return pieno(Scenario::ROBE); posa_ = Posa::roba; }
    else if (foglio_ == scopi) {
        if (N(m_.scopi) >= Scenario::SCOPI) return pieno(Scenario::SCOPI);
        tocca(), m_.scopi.push_back({}), scelto(scopi) = N(m_.scopi) - 1, riga_ = 1, cambiata();
    } else if (foglio_ == eventi) {
        if (N(m_.eventi) >= Scenario::EVENTI) return pieno(Scenario::EVENTI);
        tocca(), m_.eventi.push_back({}), scelto(eventi) = N(m_.eventi) - 1, riga_ = 1, cambiata();
    } else foglio_ = voi, posa_ = Posa::tappa;
}
void TavoloMissioni::toglie() {
    if (foglio_ <= voi) {
        if (foglio_ == voi && !m_.rotta.empty()) tocca(), m_.rotta.erase(m_.rotta.begin() + std::min(tappa_, N(m_.rotta) - 1)), cambiata();
        return;
    }
    if (!quanti_in(foglio_)) return;
    tocca(), posa_ = Posa::no, preso_ = {};
    const int i = scelto(foglio_);
    if (foglio_ == voli) m_.togli_volo(i);
    if (foglio_ == terra) m_.togli_roba(i);
    if (foglio_ == scopi) m_.togli_scopo(i);
    if (foglio_ == eventi) m_.eventi.erase(m_.eventi.begin() + i);
    cambiata(), rumore(Specie::carta, 0.5);
}
void TavoloMissioni::posa(V3 p) {
    const bool noi = aereo_nostro(m_.aereo);
    if (posa_ == Posa::tappa || posa_ == Posa::tappa_volo) {
        const bool mia = posa_ == Posa::tappa;
        if ((mia ? N(m_.rotta) : N(m_.voli[S(scelto(voli))].rotta)) >= Scenario::TAPPE) return void(posa_ = Posa::no), avvisa(f("una rotta ha al massimo %.0f tappe", Scenario::TAPPE));
        tocca();
        if (mia) p.z = m_.rotta.empty() ? std::max(1000.0, m_.p.z) : m_.rotta.back().p.z, m_.rotta.push_back({p, ""}), tappa_ = N(m_.rotta) - 1;
        else {
            Volo& v = m_.voli[S(scelto(voli))];
            p.z = v.rotta.empty() ? v.p.z : v.rotta.back().z, v.rotta.push_back(p), tappa_ = N(v.rotta) - 1;
            if (v.fa == Volo::Fa::caccia && v.rotta.size() == 1 && aereo_biposto(v.aereo)) v.fa = Volo::Fa::rotta;
        }
    } else if (posa_ == Posa::volo) {
        int in_aria = 1 + m_.compagni;
        for (const auto& x : m_.voli) in_aria += x.quanti;
        posa_ = Posa::no;
        if (N(m_.voli) >= Scenario::VOLI) return avvisa(f("ce ne stanno al massimo %.0f", Scenario::VOLI));      // fra la scelta e il posto, «annulla» può averne riportati
        if (in_aria >= Scenario::IN_ARIA) return avvisa(f("in aria ce ne stanno al massimo %.0f", Scenario::IN_ARIA));
        tocca();
        Volo v;
        v.aereo = noi ? 1 : 0, v.p = {p.x, p.y, 2000}, v.prua = std::atan2(m_.p.y - p.y, m_.p.x - p.x), v.nome = libero("Volo ", m_.voli);
        m_.voli.push_back(std::move(v)), scelto(voli) = N(m_.voli) - 1, riga_ = 2;
    } else if (posa_ == Posa::roba) {
        posa_ = Posa::no;
        if (N(m_.robe) >= Scenario::ROBE) return avvisa(f("ce ne stanno al massimo %.0f", Scenario::ROBE));
        tocca();
        Roba r;
        r.che = ultima_roba_, r.p = {p.x, p.y, 0}, r.quanti = std::min(r.che == Roba::Che::deposito ? 12 : r.che == Roba::Che::accampamento ? 24 : r.che == Roba::Che::parco ? 14 : r.che == Roba::Che::treno ? 9 : r.che == Roba::Che::blindate ? 2 : r.che == Roba::Che::ciclisti ? 9 : Scenario::in_marcia(r.che) ? 10 : 4, Scenario::massimo(r.che));
        r.nome = libero(std::string(nome_di(r.che)) + " ", m_.robe), sistema(r, true);
        m_.robe.push_back(std::move(r)), scelto(terra) = N(m_.robe) - 1, riga_ = 2;
    }
    cambiata(), rumore(Specie::tasto, 0.4, 240);
}

// ---------------------------------------------------------------- tasti e topo

void TavoloMissioni::scrivi(const std::string& s) {
    std::size_t n = 0;
    for (const char c : penna_) n += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    const auto r = righe();
    const std::size_t massimo = riga_ < N(r) ? r[S(riga_)].lettere : 0;
    for (std::size_t i = 0; i < s.size();) {           // una lettera per volta, intera
        std::size_t k = i + 1;
        while (k < s.size() && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) ++k;
        if (static_cast<unsigned char>(s[i]) >= 32 && s[i] != 127 && n < massimo) penna_ += s.substr(i, k - i), ++n, rumore(Specie::tasto, 0.2, 500);
        i = k;
    }
}

TavoloMissioni::Fa TavoloMissioni::tasto(int id) {
    switch (id) {
        case T_VOLA: return premi(Tasto::vola);
        case T_MODIFICA: return premi(Tasto::modifica);
        case T_NUOVA: return in_carta_ = false, premi(Tasto::nuova);
        case T_IMPORTA: return premi(Tasto::importa);
        case T_ESPORTA: return premi(Tasto::esporta);
        case T_COPIA: return premi(Tasto::copia);
        case T_INCOLLA: return premi(Tasto::incolla);
        case T_CARTELLA: return premi(Tasto::cartella);
        case T_SALVA: return premi(Tasto::salva);
        case T_ANNULLA: return premi(Tasto::annulla);
        case T_RIFAI: return premi(Tasto::rifai);
        case T_AGGIUNGE: return premi(Tasto::nuova);
        case T_BUTTA: case T_TOGLIE: return premi(Tasto::toglie);
        default: return premi(Tasto::esci);
    }
}

TavoloMissioni::Fa TavoloMissioni::premi(Tasto k) {
    if (k != Tasto::esci && k != Tasto::toglie) sicuro_ = 0;
    if (scrive_) {
        if (k == Tasto::cancella) {
            while (!penna_.empty() && (static_cast<unsigned char>(penna_.back()) & 0xC0) == 0x80) penna_.pop_back();
            if (!penna_.empty()) penna_.pop_back();
        } else if (k == Tasto::apri) {
            scrive_ = false;
            while (!penna_.empty() && penna_.back() == ' ') penna_.pop_back();      // gli spazi in fondo il file non li tiene
            if (auto r = righe(); riga_ < N(r) && r[S(riga_)].testo && *r[S(riga_)].testo != penna_) tocca(), *righe()[S(riga_)].testo = penna_, cambiata();
        } else if (k == Tasto::esci) scrive_ = false;
        return Fa::niente;
    }
    if (k == Tasto::vola) {
        if (!in_carta_ && elenco_.empty()) return Fa::niente;
        if (!in_carta_ && !elenco_[S(quale_)].guasto.empty()) return avvisa(elenco_[S(quale_)].guasto), Fa::niente;
        const auto g = scenario().guasti();        // chi vola è sempre una missione che regge: qui passa anche quella arrivata da fuori
        if (!g.empty() && g.front().grave) return avvisa("non si può volare: " + g.front().testo), rumore(Specie::tonfo, 0.3), Fa::niente;
        return posa_ = Posa::no, rumore(Specie::timbro, 0.6), Fa::vola;
    }
    if (k == Tasto::importa) return Fa::importa;
    if (k == Tasto::incolla) return Fa::incolla;
    if (k == Tasto::cartella) return Fa::cartella;
    if (k == Tasto::esporta || k == Tasto::copia) return in_carta_ || (!elenco_.empty() && elenco_[S(quale_)].guasto.empty()) ? (k == Tasto::esporta ? Fa::esporta : Fa::copia) : Fa::niente;
    if (!in_carta_) {
        const int n = quante();
        auto va = [&](int q) { if (n) quale_ = std::clamp(q, 0, n - 1), cima_ = std::clamp(cima_, std::max(0, quale_ - VOCI_IN_VISTA + 1), quale_), rumore(Specie::tasto, 0.25, 320); };
        switch (k) {
            case Tasto::su: va(quale_ - 1); break;
            case Tasto::giu: va(quale_ + 1); break;
            case Tasto::meno: va(quale_ - 10); break;
            case Tasto::piu: va(quale_ + 10); break;
            case Tasto::apri: return premi(Tasto::vola);
            case Tasto::nuova: apri_carta(Scenario::nuovo(), ""); break;
            case Tasto::modifica:
                if (n && elenco_[S(quale_)].guasto.empty()) {
                    const Voce v = elenco_[S(quale_)];     // quelle del gioco e delle mod non si toccano: se ne fa una copia
                    apri_carta(v.s, v.da == Da::vostra ? v.percorso : "");
                    if (v.da != Da::vostra) avvisa("è una copia: salvandola diventa vostra");
                } else if (n) avvisa(elenco_[S(quale_)].guasto);
                break;
            case Tasto::toglie:
                if (!n) break;
                if (elenco_[S(quale_)].da != Da::vostra) { avvisa("questa è del gioco o di una mod: resta dov'è"); break; }
                if (chiede(2, "ancora una volta, e va nel cestino della cartella")) {
                    std::error_code e;
                    const fs::path da = elenco_[S(quale_)].percorso, in = fs::path(dove_) / "cestino";
                    fs::create_directories(in, e);
                    fs::path a = in / da.filename();
                    for (int i = 2; fs::exists(a, e); ++i) a = in / (da.stem().string() + "_" + std::to_string(i) + ".toml");
                    fs::rename(da, a, e), avvisa(e ? "non si è potuta spostare" : "è nel cestino, dentro la cartella delle missioni"), rileggi();
                }
                break;
            case Tasto::esci: return Fa::chiudi;
            default: break;
        }
        return Fa::niente;
    }
    if (posa_ != Posa::no) {                       // la crocetta: si muove con le frecce, Invio posa
        const double l = 6;
        switch (k) {
            case Tasto::su: cy_ -= l; break;
            case Tasto::giu: cy_ += l; break;
            case Tasto::prima: cx_ -= l; break;
            case Tasto::dopo: cx_ += l; break;
            case Tasto::apri: posa({vista_.X(cx_), vista_.Y(cy_), 0}); return Fa::niente;
            case Tasto::esci: posa_ = Posa::no; return Fa::niente;
            case Tasto::avvicina: zoom(0.8, cx_, cy_); return Fa::niente;
            case Tasto::allontana: zoom(1.25, cx_, cy_); return Fa::niente;
            default: break;
        }
        if (k == Tasto::su || k == Tasto::giu || k == Tasto::prima || k == Tasto::dopo) {      // sull'orlo è la carta che scorre
            if (cx_ < CARTA.x + 20 || cx_ > CARTA.x + CARTA.w - 20) vista_.cx += (cx_ < CARTA.x + 20 ? -30 : 30) * vista_.mpp;
            if (cy_ < CARTA.y + 20 || cy_ > CARTA.y + CARTA.h - 20) vista_.cy += (cy_ < CARTA.y + 20 ? 30 : -30) * vista_.mpp;
            cx_ = std::clamp(cx_, CARTA.x + 20.0, CARTA.x + CARTA.w - 20.0), cy_ = std::clamp(cy_, CARTA.y + 20.0, CARTA.y + CARTA.h - 20.0), carta_dentro();
            return Fa::niente;
        }
    }
    const double passo_ = 60 * vista_.mpp;
    switch (k) {
        case Tasto::su: muovi_riga(-1); break;
        case Tasto::giu: muovi_riga(1); break;
        case Tasto::prima: regola(-1); break;
        case Tasto::dopo: regola(1); break;
        case Tasto::meno: regola(-10); break;
        case Tasto::piu: regola(10); break;
        case Tasto::foglio: case Tasto::foglio_prima: posa_ = Posa::no, foglio_ = gira(foglio_, k == Tasto::foglio ? 1 : -1, FOGLI), riga_ = cima_r_ = tappa_ = 0, rumore(Specie::carta, 0.3); break;
        case Tasto::apri: apre_riga(); break;
        case Tasto::nuova: aggiunge(); break;
        case Tasto::toglie: toglie(); break;
        case Tasto::annulla: indietro(prima_, poi_); break;
        case Tasto::rifai: indietro(poi_, prima_); break;
        case Tasto::salva: salva(); break;
        case Tasto::avvicina: zoom(0.8, CARTA.x + CARTA.w / 2.0, CARTA.y + CARTA.h / 2.0); break;
        case Tasto::allontana: zoom(1.25, CARTA.x + CARTA.w / 2.0, CARTA.y + CARTA.h / 2.0); break;
        case Tasto::carta_su: vista_.cy += passo_, carta_dentro(); break;
        case Tasto::carta_giu: vista_.cy -= passo_, carta_dentro(); break;
        case Tasto::carta_sinistra: vista_.cx -= passo_, carta_dentro(); break;
        case Tasto::carta_destra: vista_.cx += passo_, carta_dentro(); break;
        case Tasto::esci:
            if (da_salvare() && !chiede(1, "non è salvata: Ctrl+S la salva, Esc ancora la lascia")) break;
            if (da_salvare() && !dove_.empty()) m_.salva(dove_ + "/cestino/ultima_bozza.toml");       // lasciata non vuol dire persa
            in_carta_ = false, rileggi(percorso_);
            break;
        default: break;
    }
    return Fa::niente;
}

TavoloMissioni::Fa TavoloMissioni::premuto(int x, int y, bool destro) {
    if (scrive_) premi(Tasto::apri);                   // si clicca altrove: quello che si è scritto resta
    if (destro) return posa_ = Posa::no, Fa::niente;
    for (auto z = zone_.rbegin(); z != zone_.rend(); ++z) {
        if (!dentro(z->r, x, y)) continue;
        const Zona q = *z;
        switch (q.che) {
            case Z_VOCE: if (q.id == quale_ || q.id >= quante()) return Fa::niente; quale_ = q.id, sicuro_ = 0, rumore(Specie::tasto, 0.25, 320); return Fa::niente;
            case Z_TASTO: return tasto(q.id);
            case Z_LINGUA: foglio_ = q.id, riga_ = cima_r_ = tappa_ = 0, posa_ = Posa::no, rumore(Specie::carta, 0.3); return Fa::niente;
            case Z_RIGA: { const bool gia = riga_ == q.id; riga_ = q.id; if (const auto r = righe(); riga_ < N(r) && (r[S(riga_)].apri || (gia && r[S(riga_)].testo))) apre_riga(); return Fa::niente; }
            case Z_MENO: case Z_PIU: riga_ = q.id, regola(q.che == Z_PIU ? 1 : -1); return Fa::niente;
            default: {
                if (q.id >= N(guasti_)) return Fa::niente;      // le zone sono quelle dell'ultimo disegno: intanto l'elenco può essersi accorciato
                const auto g = guasti_[S(q.id)];
                vai_a(g.volo >= 0 ? Preso{Cosa::volo, g.volo} : g.roba >= 0 ? Preso{Cosa::roba, g.roba} : g.scopo >= 0 ? Preso{Cosa::scopo, g.scopo} : g.evento >= 0 ? Preso{Cosa::evento, g.evento} : Preso{});
                return Fa::niente;
            }
        }
    }
    if (!in_carta_ || !dentro(CARTA, x, y)) return Fa::niente;
    px_ = x, py_ = y, mosso_ = false;
    if (posa_ != Posa::no) return posa({vista_.X(x), vista_.Y(y), 0}), Fa::niente;
    preso_ = sotto(x, y);
    if (preso_.c == Cosa::niente) trascina_carta_ = true;
    else vai_a(preso_), rumore(Specie::tasto, 0.2, 260);
    return Fa::niente;
}
void TavoloMissioni::mosso(int x, int y) {
    if (posa_ != Posa::no && dentro(CARTA, x, y)) cx_ = x, cy_ = y;
    if (trascina_carta_) return vista_.cx -= (x - px_) * vista_.mpp, vista_.cy += (y - py_) * vista_.mpp, px_ = x, py_ = y, carta_dentro();
    if (preso_.c == Cosa::niente || (!mosso_ && std::hypot(x - px_, y - py_) < 4)) return;       // un clic con la mano che trema non sposta niente
    if (!mosso_) mosso_ = true, tocca();
    sposta(preso_, {vista_.X(std::clamp(x, CARTA.x, CARTA.x + CARTA.w)), vista_.Y(std::clamp(y, CARTA.y, CARTA.y + CARTA.h)), 0});
}
void TavoloMissioni::lasciato() {
    if (mosso_ && preso_.c == Cosa::roba) sistema(m_.robe[S(preso_.i)], false);
    if (mosso_) cambiata();
    preso_ = {}, trascina_carta_ = mosso_ = false;
}
TavoloMissioni::Fa TavoloMissioni::rotella(int x, int y, double giri) {
    if (in_carta_ && dentro(CARTA, x, y)) return zoom(giri > 0 ? 0.8 : 1.25, x, y), Fa::niente;
    return scrive_ ? Fa::niente : premi(giri > 0 ? Tasto::su : Tasto::giu);
}

void TavoloMissioni::avanza(double dt) {
    t_ += dt, avviso_t_ -= dt;
    suono_ = {}, suono_.t = t_;
    suono_.impulsi.swap(rumori_), rumori_.clear();
}

// ---------------------------------------------------------------- si disegna

int TavoloMissioni::bottone(Tela& t, int x, int y, const char* s, int id, bool acceso) {
    const int w = piccolo_.misura(s) + 14, h = 17;
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        const int o = std::min(i, w - 1 - i), a = std::min(j, h - 1 - j);
        if (o + a < 2) continue;
        t.pixel(x + i, y + j, o == 0 || a == 0 || o + a == 2 ? CUOIO.in(1) : tono(TELA, acceso ? 0.92 - 0.10 * j / h : 0.62, x + i, y + j));
    }
    testo(t, piccolo_, x + 7, y + 5, s, acceso ? NERO.in(1) : CUOIO.in(3));
    zone_.push_back({{x, y, w, h}, Z_TASTO, id});
    return x + w + 4;
}

void TavoloMissioni::disegna_missione(Tela& t, const Inquadratura& v, const Scenario& s, bool viva) {
    const std::uint8_t noi_ = VERDE.in(2), loro = NERO.in(0), mio = ROSSO.in(3), carta = TELA.in(10);
    const auto& r = v.r;
    auto X = [&](V3 p) { return v.x(p.x); };
    auto Y = [&](V3 p) { return v.y(p.y); };
    auto scelta = [&](int g, int i) { return viva && foglio_ == g && scelto(g) == i; };
    std::vector<Rettangolo> scritti;
    auto nome = [&](V3 p, const std::string& n, std::uint8_t c, int dx = 10, int dy = -4) {
        if (n.empty() || !v.dentro(X(p), Y(p), 2)) return;
        const std::string q = taglia(piccolo_, n, 150);
        const int w = piccolo_.misura(q), cx = static_cast<int>(X(p)), cy = static_cast<int>(Y(p));
        int x = cx + dx, y = cy + dy;
        // a destra, a sinistra, sotto, sopra: il primo posto dove non copre un altro nome
        for (const auto& [a, b] : {std::pair{cx + dx, cy + dy}, {cx - dx - w, cy + dy}, {cx + dx, cy + dy + 11}, {cx + dx, cy + dy - 11}, {cx - w / 2, cy + dx}, {cx - w / 2, cy - dx - 8}, {cx - dx - w, cy + dy + 11}, {cx + dx, cy + dy + 22}}) {
            if (a < r.x + 2 || a + w > r.x + r.w - 2 || b < r.y + 2 || b + 9 > r.y + r.h) continue;
            if (std::any_of(scritti.begin(), scritti.end(), [&](const Rettangolo& z) { return a < z.x + z.w && z.x < a + w && b < z.y + z.h && z.y < b + 9; })) continue;
            x = a, y = b;
            break;
        }
        scritti.push_back({x - 2, y - 1, w + 4, 10});
        for (int j = -1; j < 8; ++j) for (int i = -2; i < w + 2; ++i) if (dentro(r, x + i, y + j)) t.pixel(x + i, y + j, tono(TELA, 0.95, x + i, y + j));
        testo(t, piccolo_, x, y, q, c);
    };
    auto rotta = [&](V3 da, const V3* p, std::size_t n, std::uint8_t c, bool cammina) {
        for (std::size_t i = 0; i < n; ++i) tratteggio(t, r, X(da), Y(da), X(p[i]), Y(p[i]), c, cammina ? 8 - std::fmod(t_ * 12, 8.0) : 0), da = p[i];
    };
    // prima quello che sta sotto: cerchi, bersagli, poi le rotte, poi chi vola
    for (int i = 0; i < N(s.eventi); ++i) if (const auto& e = s.eventi[S(i)]; e.quando == Innesco::Quando::vicino && viva) {
        const std::uint8_t c = scelta(eventi, i) ? mio : CUOIO.in(2);
        cerchio(t, r, X(e.p), Y(e.p), e.raggio / v.mpp, c, true), cerchio(t, r, X(e.p), Y(e.p), 3, c, false), nome(e.p, f("evento %.0f", i + 1), c, 7);
    }
    for (int i = 0; i < N(s.scopi); ++i) if (const auto& q = s.scopi[S(i)]; ha_un_posto(q)) {
        cerchio(t, r, X(q.p), Y(q.p), q.raggio / v.mpp, mio, !scelta(scopi, i)), cerchio(t, r, X(q.p), Y(q.p), 2, mio, false), nome(q.p, f("scopo %.0f", i + 1), mio, 7);
    }
    for (int i = 0; i < N(s.robe); ++i) {
        const auto& q = s.robe[S(i)];
        const std::uint8_t c = q.nostra ? noi_ : loro;
        const bool su = scelta(terra, i);
        if (q.che == Roba::Che::ponte) linea_spessa(t, X(q.p), Y(q.p), X(q.b), Y(q.b), su ? mio : c, 3, &r);
        if (Scenario::in_marcia(q.che)) tratteggio(t, r, X(q.p), Y(q.p), X(q.b), Y(q.b), su ? mio : c, 0);
        const V3 m = q.che == Roba::Che::ponte ? (q.p + q.b) * 0.5 : q.p;
        if (v.dentro(X(m), Y(m), -8)) segno(t, r, static_cast<int>(X(m)), static_cast<int>(Y(m)), q.che, su ? mio : c, carta);
        if (std::any_of(s.scopi.begin(), s.scopi.end(), [&](const Scopo& z) { return (z.che == Scopo::Che::distruggi || (z.che == Scopo::Che::proteggi && z.cosa)) && z.chi == i; })) cerchio(t, r, X(m), Y(m), 10, mio, false);
        if (su || v.mpp < 45) nome(m, q.nome, su ? mio : c, 12);
    }
    std::vector<V3> mia;
    for (const auto& q : s.rotta) mia.push_back(q.p);
    V3 da = s.p;
    if (s.da_terra) for (const auto& c : Teatro::piave().campi) if (c.nome == s.campo) da = {c.x, c.y, 0};
    rotta(da, mia.data(), mia.size(), mio, viva && foglio_ == voi);
    for (int i = 0; i < N(s.rotta); ++i) {
        cerchio(t, r, X(mia[S(i)]), Y(mia[S(i)]), viva && foglio_ == voi && tappa_ == i ? 5 : 3, mio, false);
        if (viva) nome(mia[S(i)], s.rotta[S(i)].nome.empty() ? std::to_string(i + 1) : s.rotta[S(i)].nome, mio, 8);
    }
    for (int i = 0; i < N(s.voli); ++i) {
        const auto& w = s.voli[S(i)];
        const bool su = scelta(voli, i);
        const std::uint8_t c = aereo_nostro(w.aereo) ? noi_ : loro;
        rotta(w.p, w.rotta.data(), w.rotta.size(), su ? mio : c, su);
        for (int k = 0; k < N(w.rotta); ++k) cerchio(t, r, X(w.rotta[S(k)]), Y(w.rotta[S(k)]), su && tappa_ == k ? 4 : 2, su ? mio : c, false);
        const V3 *verso = nullptr;             // chi scorta e chi mitraglia: una riga fino a lui
        if (w.fa == Volo::Fa::scorta) verso = w.di < 0 ? &da : w.di < N(s.voli) ? &s.voli[S(w.di)].p : nullptr;
        if (w.fa == Volo::Fa::assalto && w.di >= 0 && w.di < N(s.robe)) verso = &s.robe[S(w.di)].p;
        if (verso && su) tratteggio(t, r, X(w.p), Y(w.p), X(*verso), Y(*verso), OCRA.in(3), t_ * -8 + 8000);
        for (int k = std::min(w.quanti, 6) - 1; k >= 0; --k) {
            const double fila = (k + 1) / 2 * 9.0, lato = (k % 2 ? 1 : -1) * ((k + 1) / 2) * 9.0;
            sagoma(t, r, X(w.p) - fila * std::cos(w.prua) - lato * std::sin(w.prua), Y(w.p) + fila * std::sin(w.prua) - lato * std::cos(w.prua), w.prua, su ? mio : c, k == 0);
        }
        if (std::any_of(s.scopi.begin(), s.scopi.end(), [&](const Scopo& z) { return (z.che == Scopo::Che::abbatti || (z.che == Scopo::Che::proteggi && !z.cosa)) && z.chi == i; })) cerchio(t, r, X(w.p), Y(w.p), 12, mio, false);
        if (viva) nome(w.p, w.nome + (w.entra > 0 ? f(" (%.1f min)", w.entra) : w.entra < 0 ? " (evento)" : ""), su ? mio : c, 13);
    }
    if (s.da_terra) cerchio(t, r, X(da), Y(da), 6, mio, false), nome(da, s.campo, mio, 9);
    else sagoma(t, r, X(s.p), Y(s.p), s.prua, mio, true), nome(s.p, viva ? "voi" : "", mio, 12);
}

void TavoloMissioni::pagina_elenco(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2), rosso = ROSSO.in(2);
    foglio_bianco(t, LISTA, 0.90, 901), foglio_bianco(t, SCHEDA, 0.93, 902);
    int x = 12;
    x = bottone(t, x, 14, "N  Nuova", T_NUOVA), x = bottone(t, x, 14, "I  Importa", T_IMPORTA), x = bottone(t, x, 14, "Ctrl+V  Incolla", T_INCOLLA), x = bottone(t, x, 14, "O  Cartella", T_CARTELLA), bottone(t, x, 14, "Esc  Chiudi", T_CHIUDE);
    testo(t, stampo_, LISTA.x + 14, LISTA.y + 12, "MISSIONI", ink), testo(t, piccolo_, LISTA.x + LISTA.w - 14, LISTA.y + 18, f("%.0f in tutto", quante()), grigio, Allinea::destra);
    t.linea_orizzontale(LISTA.x + 10, LISTA.x + LISTA.w - 10, LISTA.y + 32, CUOIO.in(1));
    int y = LISTA.y + 40;
    for (int i = cima_; i < std::min(quante(), cima_ + VOCI_IN_VISTA); ++i, y += PASSO_V) {
        const Voce& v = elenco_[S(i)];
        if (i == quale_) t.rettangolo_pieno(LISTA.x + 8, y - 3, LISTA.w - 16, PASSO_V - 2, OCRA.in(8));
        testo(t, medio_, LISTA.x + 16, y - 1, taglia(medio_, v.s.titolo, 300), !v.guasto.empty() ? grigio : i == quale_ ? rosso : ink);
        const std::string di = v.da == Da::vostra ? (v.s.autore.empty() ? "vostra" : "di " + v.s.autore) : v.da == Da::gioco ? "del gioco" : "mod " + v.mod;
        testo(t, piccolo_, LISTA.x + 16, y + 14, v.guasto.empty() ? taglia(piccolo_, di + "   " + data_scritta(v.s.giorno) + "   " + AEREO[S(v.s.aereo)], 330) : "il file non si legge", grigio);
        if (const auto s = conti_.somma("missione:" + v.s.id); s.volte) testo(t, piccolo_, LISTA.x + LISTA.w - 16, y + 14, f("volata %.0f, riuscita %.0f", s.volte, s.vinti), s.vinti ? VERDE.in(2) : grigio, Allinea::destra);
        zone_.push_back({{LISTA.x + 8, y - 3, LISTA.w - 16, PASSO_V}, Z_VOCE, i});
    }
    if (quante() > VOCI_IN_VISTA) {
        const int h = PASSO_V * VOCI_IN_VISTA - 4, a = std::max(12, h * VOCI_IN_VISTA / quante()), b = LISTA.y + 38 + (h - a) * cima_ / (quante() - VOCI_IN_VISTA);
        t.linea_verticale(LISTA.x + LISTA.w - 5, LISTA.y + 38, LISTA.y + 38 + h, TERRA.in(6)), t.rettangolo_pieno(LISTA.x + LISTA.w - 6, b, 3, a, CUOIO.in(2));
    }
    if (elenco_.empty()) return testo(t, medio_, SCHEDA.x + 16, SCHEDA.y + 20, "Non c'è ancora nessuna missione: N ne comincia una.", ink);
    const Voce& v = elenco_[S(quale_)];
    const int x0 = SCHEDA.x + 16, x1 = SCHEDA.x + SCHEDA.w - 16;
    testo(t, grande_, x0, SCHEDA.y + 14, taglia(grande_, v.s.titolo, x1 - x0), ink);
    if (!v.guasto.empty()) {
        y = paragrafo(t, medio_, x0, SCHEDA.y + 44, x1 - x0, "Questo file non si può leggere: " + v.guasto + ".", rosso, 14, 5);
        paragrafo(t, piccolo_, x0, y + 8, x1 - x0, v.percorso, grigio, 10, 4);
        return;
    }
    testo(t, piccolo_, x0, SCHEDA.y + 36, taglia(piccolo_, data_scritta(v.s.giorno) + ", ore " + ora_scritta(v.s.ora) + " del sole   " + AEREO[S(v.s.aereo)] + "   " + (v.s.da_terra ? "dal campo di " + v.s.campo : "già in volo"), x1 - x0), grigio);
    if (piccola_di_ != quale_) vista_piccola_.r = PICCOLA, inquadra(vista_piccola_, v.s), disegna_carta(piccola_, vista_piccola_, Teatro::piave(), {&grande_, &medio_, &piccolo_}), piccola_di_ = quale_;
    for (int q = PICCOLA.y; q < PICCOLA.y + PICCOLA.h; ++q) std::memcpy(t.riga(q) + PICCOLA.x, piccola_.riga(q) + PICCOLA.x, S(PICCOLA.w));
    disegna_missione(t, vista_piccola_, v.s, false), t.cornice(PICCOLA.x - 1, PICCOLA.y - 1, PICCOLA.w + 2, PICCOLA.h + 2, ink);
    y = paragrafo(t, medio_, x0, PICCOLA.y + PICCOLA.h + 10, x1 - x0, v.s.racconto, ink, 13, 7) + 6;
    testo(t, piccolo_, x0, y, "CHE COSA SI DEVE FARE", grigio), y += 12;
    for (const auto& q : v.s.scopi) if (y < 456) testo(t, medio_, x0 + 4, y, taglia(medio_, "- " + v.s.detto(q) + (q.facoltativo ? " (se si può)" : ""), x1 - x0 - 4), ink), y += 13;
    for (const auto& [come, nome] : {std::pair<const char*, const std::string&>{"Se riesce, poi: ", v.s.poi_bene}, {"Se fallisce, poi: ", v.s.poi_male}})
        if (!nome.empty() && y < 456) { const int k = seguito(quale_, nome); testo(t, piccolo_, x0 + 4, y + 2, taglia(piccolo_, come + (k < 0 ? nome + " (manca)" : elenco_[S(k)].s.titolo), x1 - x0 - 4), k < 0 ? rosso : CIELO.in(1)), y += 12; }
    if (const auto s = conti_.somma("missione:" + v.s.id); s.svelto && y < 462) testo(t, piccolo_, x0, y + 4, f("la più svelta: %.0f minuti e %.0f secondi", std::floor(s.svelto / 60.0), s.svelto % 60), VERDE.in(2));
    if (const auto g = v.s.guasti(); !g.empty() && g.front().grave) testo(t, piccolo_, x0, 474, taglia(piccolo_, "non si può volare: " + g.front().testo, x1 - x0), rosso);
    x = x0, x = bottone(t, x, 500, "Invio  Si vola", T_VOLA), x = bottone(t, x, 500, v.da == Da::vostra ? "M  Modifica" : "M  Copia e modifica", T_MODIFICA), x = bottone(t, x, 500, "E  Esporta", T_ESPORTA), x = bottone(t, x, 500, "Ctrl+C  Copia il testo", T_COPIA);
    if (v.da == Da::vostra) bottone(t, x, 500, "Canc", T_BUTTA);
}

void TavoloMissioni::pannello(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2), rosso = ROSSO.in(2);
    foglio_bianco(t, PANNO, 0.92, 911);
    int x = PANNO.x + 8;
    for (int i = 0; i < FOGLI; ++i) {
        const int n = quanti_in(i), w = piccolo_.misura(LINGUE[i]) + (n ? piccolo_.misura(std::to_string(n)) + 3 : 0) + 9;
        const bool qui = i == foglio_;
        for (int j = 0; j < 20; ++j) for (int k = 0; k < w; ++k) {
            const int o = std::min(k, w - 1 - k);
            if (o + j < 3) continue;
            t.pixel(x + k, PANNO.y + 8 + j, o == 0 || j == 0 || o + j == 3 ? CUOIO.in(1) : tono(TELA, qui ? 0.97 : 0.70, x + k, PANNO.y + 8 + j));
        }
        testo(t, piccolo_, x + 5, PANNO.y + 15, LINGUE[i], qui ? rosso : ink);
        if (n) testo(t, piccolo_, x + w - 4, PANNO.y + 15, std::to_string(n), grigio, Allinea::destra);
        zone_.push_back({{x, PANNO.y + 8, w, 20}, Z_LINGUA, i}), x += w + 1;
    }
    t.linea_orizzontale(PANNO.x + 8, PANNO.x + PANNO.w - 9, PANNO.y + 28, CUOIO.in(1));
    const auto r = righe();
    if (foglio_ > missione) {
        static const char* const A[]{"", "N  Aggiungi una tappa", "N  Aggiungi un volo", "N  Aggiungi una cosa a terra", "N  Aggiungi uno scopo", "N  Aggiungi un evento"};
        const int k = bottone(t, X0 - 4, PANNO.y + 36, A[foglio_], T_AGGIUNGE);
        if (foglio_ == voi ? !m_.rotta.empty() : quanti_in(foglio_) > 0) bottone(t, k, PANNO.y + 36, foglio_ == voi ? "Canc  Togli la tappa" : "Canc  Togli questo", T_TOGLIE);
    } else testo(t, stampo_, X0, PANNO.y + 36, "LA MISSIONE", ink);
    if (r.empty()) paragrafo(t, medio_, X0, RIGHE_Y + 6, X1 - X0, foglio_ == voli ? "Nessun altro in aria. Premete N e indicate sulla carta dove comincia un volo." : foglio_ == terra ? "Niente di vostro a terra. Premete N e indicate dove." : foglio_ == scopi ? "Senza uno scopo non si sa quando è riuscita: N ne aggiunge uno." : "Gli eventi sono frasi e rinforzi che arrivano al momento giusto: N ne aggiunge uno.", ink, 14, 6);
    int y = RIGHE_Y;
    for (int i = cima_r_; i < std::min(N(r), cima_r_ + IN_VISTA); ++i, y += PASSO_R) {
        const Riga& q = r[S(i)];
        const bool qui = i == riga_;
        if (qui) t.rettangolo_pieno(X0 - 5, y - 3, X1 - X0 + 10, PASSO_R - 1, OCRA.in(8));
        zone_.push_back({{X0 - 5, y - 3, X1 - X0 + 10, PASSO_R}, Z_RIGA, i});
        testo(t, medio_, X0, y - 1, q.nome, q.apri ? CIELO.in(1) : qui ? rosso : ink);
        if (q.apri) continue;
        const int xv = X0 + 92, largo = X1 - xv - (q.cambia ? 22 : 0);
        if (qui && scrive_) {                  // si vede la fine di quello che si scrive
            std::string s = penna_;
            while (medio_.misura(s) > largo - 6) { std::size_t k = 1; while (k < s.size() && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) ++k; s.erase(0, k); }
            t.rettangolo_pieno(xv - 3, y - 2, X1 - xv + 6, PASSO_R - 3, TELA.in(11));
            const int fine = medio_.disegna(t, xv, y - 1, s, ink);
            if (std::fmod(t_, 0.9) < 0.5) t.linea_verticale(fine + 1, y - 1, y + 9, rosso);
            continue;
        }
        testo(t, medio_, q.cambia ? xv + 11 : xv, y - 1, taglia(medio_, q.valore, largo), q.testo && q.testo->empty() ? grigio : ink);
        if (q.cambia) {
            for (int k = 0; k < 4; ++k) for (int j = -k; j <= k; ++j) t.pixel(xv + k, y + 4 + j, qui ? rosso : grigio), t.pixel(X1 - k, y + 4 + j, qui ? rosso : grigio);
            zone_.push_back({{xv - 4, y - 3, 14, PASSO_R}, Z_MENO, i}), zone_.push_back({{X1 - 9, y - 3, 14, PASSO_R}, Z_PIU, i});
        }
    }
    t.linea_orizzontale(X0, X1, SPIEGA_Y - 6, TERRA.in(6));
    if (riga_ < N(r)) {
        const Riga& q = r[S(riga_)];
        paragrafo(t, piccolo_, X0, SPIEGA_Y, X1 - X0, scrive_ ? penna_ : q.testo && !q.testo->empty() ? *q.testo : q.spiega, scrive_ ? ink : grigio, 10, 5);
    }
    t.linea_orizzontale(X0, X1, GUASTI_Y - 6, TERRA.in(6));
    if (guasti_.empty()) testo(t, medio_, X0, GUASTI_Y, "Tutto torna: si può volare.", VERDE.in(2));
    y = GUASTI_Y;
    for (int i = 0; i < N(guasti_); ++i) {
        const auto& g = guasti_[S(i)];
        const auto capo = a_capo(piccolo_, g.testo, X1 - X0 - 12);
        if (y + 10 * N(capo) > 494) { testo(t, piccolo_, X0 + 12, y, f("e altri %.0f", N(guasti_) - i), grigio); break; }
        t.rettangolo_pieno(X0, y + 1, 5, 5, g.grave ? ROSSO.in(3) : OCRA.in(4)), zone_.push_back({{X0 - 4, y - 2, X1 - X0 + 8, 10 * N(capo)}, Z_GUASTO, i});
        for (const auto& c : capo) testo(t, piccolo_, X0 + 12, y, c, g.grave ? rosso : ink), y += 10;
        y += 2;
    }
    const bool vola_ = guasti_.empty() || !guasti_.front().grave;
    x = bottone(t, X0 - 4, 504, "F5  Prova in volo", T_VOLA, vola_), x = bottone(t, x, 504, "Ctrl+S  Salva", T_SALVA, percorso_.empty() || da_salvare()), bottone(t, x, 504, "Esc  Elenco", T_ELENCO);
}

void TavoloMissioni::pagina_carta(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    if (carta_cx_ != vista_.cx || carta_cy_ != vista_.cy || carta_mpp_ != vista_.mpp) disegna_carta(carta_, vista_, Teatro::piave(), {&grande_, &medio_, &piccolo_}), carta_cx_ = vista_.cx, carta_cy_ = vista_.cy, carta_mpp_ = vista_.mpp;
    for (int q = CARTA.y; q < CARTA.y + CARTA.h; ++q) std::memcpy(t.riga(q) + CARTA.x, carta_.riga(q) + CARTA.x, S(CARTA.w));
    disegna_missione(t, vista_, m_, true);
    if (posa_ != Posa::no) {
        const int x = static_cast<int>(cx_), y = static_cast<int>(cy_);
        for (int k = 4; k < 14; ++k) for (const auto& [a, b] : {std::pair{k, 0}, {-k, 0}, {0, k}, {0, -k}}) if (dentro(CARTA, x + a, y + b)) t.pixel(x + a, y + b, ROSSO.in(3));
        if (posa_ == Posa::roba) segno(t, CARTA, x, y, ultima_roba_, ROSSO.in(3), TELA.in(10));
    }
    t.cornice(CARTA.x - 1, CARTA.y - 1, CARTA.w + 2, CARTA.h + 2, ink);
    int x = 12;
    x = bottone(t, x, 14, "Ctrl+Z  Annulla", T_ANNULLA, !prima_.empty()), x = bottone(t, x, 14, "Ctrl+Y  Rifai", T_RIFAI, !poi_.empty()), x = bottone(t, x, 14, "Ctrl+E  Esporta", T_ESPORTA), x = bottone(t, x, 14, "Ctrl+C  Copia il testo", T_COPIA);
    const std::string titolo = taglia(medio_, m_.titolo, 614 - x - 20) + (da_salvare() ? " *" : "");
    testo(t, medio_, 614, 17, titolo, TELA.in(10), Allinea::destra);
    foglio_bianco(t, SOTTO, 0.88, 912);
    // la riga che dice dove si è, e la scala
    const double sx = posa_ != Posa::no ? cx_ : CARTA.x + CARTA.w / 2.0, sy = posa_ != Posa::no ? cy_ : CARTA.y + CARTA.h / 2.0;
    const char* const che = posa_ == Posa::tappa || posa_ == Posa::tappa_volo ? "Indicate la prossima tappa: clic o Invio. Esc, o il tasto destro: basta così." : posa_ == Posa::volo ? "Indicate da dove comincia il volo: clic, o frecce e Invio. Esc: niente." : posa_ == Posa::roba ? "Indicate dove posarla: clic, o frecce e Invio. Esc: niente." : "";
    testo(t, medio_, SOTTO.x + 12, SOTTO.y + 9, *che ? che : "Trascinate le cose per spostarle, la carta per scorrerla; la rotella avvicina.", *che ? ROSSO.in(2) : ink);
    testo(t, piccolo_, SOTTO.x + 12, SOTTO.y + 25, taglia(piccolo_, (posa_ != Posa::no ? "" : "al centro: ") + Teatro::piave().dove(vista_.X(sx), vista_.Y(sy)), 400), grigio);
    testo(t, piccolo_, SOTTO.x + 12, SOTTO.y + 36, "Tab: foglio   su, giù: voce   di lato: si cambia   PagSu, PagGiù: di dieci   Maiusc+frecce: la carta   +, -: più vicino", grigio);
    pannello(t);
}

void TavoloMissioni::disegna(Tela& t) {
    zone_.clear();
    for (int y = 0; y < t.altezza(); ++y) std::memcpy(t.riga(y), legno_.riga(y), S(t.larghezza()));
    in_carta_ ? pagina_carta(t) : pagina_elenco(t);
    if (avviso_t_ > 0 && !avviso_.empty()) {
        const std::string s = taglia(medio_, avviso_, 560);
        const int w = medio_.misura(s) + 24, x = in_carta_ ? CARTA.x + (CARTA.w - w) / 2 : LISTA.x + std::max(0, (LISTA.w - w) / 2), y = 442;
        ombra(t, {x, y, w, 22}, 3, 4), foglio_bianco(t, {x, y, w, 22}, 0.98, 913), t.cornice(x, y, w, 22, ROSSO.in(2)), testo(t, medio_, x + 12, y + 6, s, ROSSO.in(2));
    }
}

}  // namespace kots
