#include "foglio_impostazioni.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>

#include "aspetto.hpp"
#include "grafica/rumore.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo SINISTRA{12, 40, 588, 488}, DESTRA{614, 12, 334, 516}, FIGURA{628, 26, 306, 176};
constexpr int X0 = SINISTRA.x + 22, X1 = SINISTRA.x + SINISTRA.w - 22, PRIMA = SINISTRA.y + 58, FONDO = SINISTRA.y + SINISTRA.h - 34, VAL = 372;
constexpr int DX0 = DESTRA.x + 16, DX1 = DESTRA.x + DESTRA.w - 16;
const char* const FOGLI_[]{"Schermo", "Suono", "Comandi", "Tastiera", "Gioco", "Interfaccia", "Mod"};
const char* const TITOLI[]{"LO SCHERMO", "IL SUONO", "I COMANDI", "LA TASTIERA", "IL GIOCO", "L'INTERFACCIA", "LE MOD"};
constexpr int LINGUA = 82;
const std::uint8_t ink = NERO.in(1), grigio = SISTEMA.in(3), rosso = ROSSO.in(3), blu = 164;

void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
int paragrafo(Tela& t, const Carattere& c, int x, int y, int largo, const std::string& s, std::uint8_t col, int passo, int fondo = 520) {
    for (const auto& r : a_capo(c, s, largo)) {
        if (y > fondo) break;
        testo(t, c, x, y, r, col), y += passo;
    }
    return y;
}
// una linguetta di cartone che spunta dal foglio
void lingua(Tela& t, int x, int w, bool su, const Carattere& c, const char* s) {
    const int y0 = SINISTRA.y - (su ? 24 : 19);
    for (int y = y0; y < SINISTRA.y + (su ? 1 : 0); ++y)
        for (int q = x; q < x + w; ++q) {
            const int o = std::min(q - x, x + w - 1 - q), a = y - y0;
            if (o + a < 3) continue;
            const bool orlo = o == 0 || a == 0 || o + a == 3;
            t.pixel(q, y, orlo ? CUOIO.in(2) : tono(TELA, (su ? 0.90 : 0.66) + 0.05 * (trama(q / 2.0, y / 5.0, 641) - 0.5), q, y));
        }
    testo(t, c, x + w / 2, y0 + 6, s, su ? rosso : ink, Allinea::centro);
}
// una freccia piena: 0 sinistra, 1 destra, 2 su, 3 giù
void freccia(Tela& t, int x, int y, int verso, std::uint8_t c) {
    for (int k = 0; k < 5; ++k) for (int q = -k; q <= k; ++q) switch (verso) {
        case 0: t.pixel(x + k, y + q, c); break;
        case 1: t.pixel(x + 4 - k, y + q, c); break;
        case 2: t.pixel(x + q, y + k, c); break;
        default: t.pixel(x + q, y + 4 - k, c); break;
    }
}
// il tratto a matita con cui si riempie una casella
void croce(Tela& t, int x, int y, std::uint8_t c) {
    linea_spessa(t, x + 2, y + 3, x + 8, y + 9, c), linea_spessa(t, x + 9, y + 1, x + 2, y + 10, c);
}
void casella(Tela& t, int x, int y, bool si, std::uint8_t c) {
    t.cornice(x, y, 11, 11, c);
    if (si) croce(t, x, y - 1, rosso);
}
// uno strumento di ottone, col vetro
void quadrante(Tela& t, double cx, double cy, double r) {
    for (int y = static_cast<int>(cy - r - 7); y <= cy + r + 9; ++y)
        for (int x = static_cast<int>(cx - r - 7); x <= cx + r + 9; ++x) {
            const double a = x + 0.5 - cx, b = y + 0.5 - cy, d = std::hypot(a, b);
            if (d > r + 6) { if (std::hypot(a - 3, b - 4) < r + 6 && retino(x, y) < 0.5) t.pixel(x, y, CUOIO.in(1)); continue; }
            if (d > r + 5) t.pixel(x, y, NERO.in(0));
            else if (d > r) t.pixel(x, y, tono(OCRA, 0.55 - 0.34 * (a * 0.6 + b * 0.8) / r * (d > r + 2.5 ? 1 : -1), x, y));
            else t.pixel(x, y, tono(TELA, 0.95 - 0.16 * std::pow(d / r, 6.0) - (a + b < -r * 0.9 ? 0.10 : 0.0), x, y));
        }
}
}  // namespace

Tela sotto_i_fogli(const Tela& t, const Tavolozza& sua, const Tavolozza& pagina) {
    Tela r = t;
    Riporto(sua, pagina).applica(r);
    return r;
}

FoglioImpostazioni::FoglioImpostazioni(Impostazioni& i, std::string dove, const Tela& sotto)
    : i_(i), dove_mod_(std::move(dove)), elenco_(dati::Elenco::leggi(dove_mod_ + "/accese.txt")), partite_(dati::accese()), grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")),
      medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")),
      titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), foto_(288, 162) {
    legno(tavolo_);
    foglio_bianco(tavolo_, SINISTRA, 0.91, 640), foglio_bianco(tavolo_, DESTRA, 0.86, 650);
    for (int y = 0; y < 162; ++y) for (int x = 0; x < 288; ++x) foto_.pixel(x, y, sotto.at(x * 960 / 288 + (y & 1), y * 540 / 162 + (x & 1)));
    std::error_code e;
    for (const char* c : {"aerei", "mezzi", "teatro", "clima", "reparti", "duelli", "missioni", "enciclopedia"})
        for (const auto& f : std::filesystem::directory_iterator(dati::serie() + "/" + c, e)) if (f.path().extension() == ".toml") schede_.push_back(std::string(c) + "/" + f.path().filename().string());
    std::stable_sort(schede_.begin(), schede_.end());
    elenca();
}

void FoglioImpostazioni::rumore(Specie s, double p, double fr, double tra) {
    Impulso i;
    i.t = t_ + tra, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}
void FoglioImpostazioni::salva() { if (!i_.salva()) di("la scelta vale adesso, ma non si è salvata: la cartella non si lascia scrivere"); }

void FoglioImpostazioni::elenca() {
    using C = Voce::Che;
    voci_.clear();
    const auto& tutte = Impostazioni::tutte();
    auto regole = [&](Capitolo_ g) { for (std::size_t k = 0; k < tutte.size(); ++k) if (tutte[k].gruppo == g) voci_.push_back({C::regola, static_cast<int>(k), tutte[k].nome}); };
    switch (foglio_) {
        case schermo: regole(Capitolo_::video); break;
        case suoni: regole(Capitolo_::audio); break;
        case comandi: regole(Capitolo_::comandi), voci_.push_back({C::azione, alle_leve, "joystick, manette, pedaliere, gamepad"}); break;
        case tasti:
            for (int g = 0, k = 0; k < COMANDI; ++k) {
                const auto& r = Tastiera::riga(static_cast<Comando>(k));
                if (!k || r.gruppo != g) g = r.gruppo, voci_.push_back({C::titolo, g, Tastiera::gruppi()[S(g)]});
                voci_.push_back({C::comando, k, r.nome});
            }
            voci_.push_back({C::azione, tasti_di_serie, "tutti i tasti come di serie"});
            break;
        case gioco: regole(Capitolo_::gioco); break;
        case interfaccia: regole(Capitolo_::interfaccia); break;
        case mod:
            leggi_mod();
            if (mod_.empty()) voci_.push_back({C::titolo, 0, "Non ce n'è ancora nessuna"});
            for (std::size_t k = 0; k < mod_.size(); ++k) voci_.push_back({C::mod, static_cast<int>(k), mod_[k].nome});
            voci_.push_back({C::titolo, 1, "Per farne"});
            voci_.push_back({C::azione, mod_dati, "una scheda di serie, da guardare e copiare"});
            voci_.push_back({C::azione, mod_esempio, "crea una mod d'esempio"});
            voci_.push_back({C::azione, mod_cartella, "apri la cartella delle mod"});
            voci_.push_back({C::azione, mod_rileggi, "rileggi la cartella"});
            voci_.push_back({C::azione, mod_riavvia, "riavvia il gioco con queste mod"});
            leggi_scheda();
            break;
        default: break;
    }
    vai(std::clamp(riga_, 0, righe() - 1));
}

void FoglioImpostazioni::leggi_mod() {
    mod_ = dati::cerca(dove_mod_);
    // le accese per prime, dalla meno alla più importante; poi le altre
    auto posto = [&](const Mod& m) { const auto k = std::find(elenco_.ordine.begin(), elenco_.ordine.end(), m.id); return k == elenco_.ordine.end() ? 100000 : static_cast<int>(k - elenco_.ordine.begin()); };
    std::stable_sort(mod_.begin(), mod_.end(), [&](const Mod& a, const Mod& b) { return posto(a) < posto(b); });
    std::vector<std::string> sotto;
    for (auto& m : mod_) {
        m.accesa = posto(m) < 100000;
        if (m.guasti.empty()) dati::prova(m, sotto);
        if (m.accesa && m.guasti.empty()) sotto.push_back(m.dove);
    }
}
bool FoglioImpostazioni::cambiate_le_mod() const {
    std::vector<std::string> ora;
    for (const auto& m : mod_) if (m.accesa && m.guasti.empty()) ora.push_back(m.dove);
    return !mod_.empty() ? ora != partite_ : false;
}
void FoglioImpostazioni::leggi_scheda() {
    testo_scheda_.clear(), scorri_scheda_ = 0;
    if (schede_.empty()) return;
    std::ifstream f(dati::serie() + "/" + schede_[S(scheda_)]);
    for (std::string r; std::getline(f, r) && testo_scheda_.size() < 4000;) testo_scheda_.push_back(r);
}
void FoglioImpostazioni::accendi(int k, bool si) {
    Mod& m = mod_[S(k)];
    if (si && !m.guasti.empty()) return di("non si accende: " + m.guasti[0]);
    if (si) elenco_.ordine.push_back(m.id);
    else std::erase(elenco_.ordine, m.id);
    if (!elenco_.salva(dove_mod_ + "/accese.txt")) di("l'elenco non si è salvato: la cartella non si lascia scrivere");
    const std::string id = m.id, nome = m.nome;
    elenca();
    for (int r = 0; r < righe(); ++r) if (voci_[S(r)].che == Voce::Che::mod && mod_[S(voci_[S(r)].n)].id == id) vai(r);
    rumore(Specie::timbro, 0.8), di(nome + (si ? ": accesa" : ": spenta") + ". Vale quando si riavvia il gioco");
}
void FoglioImpostazioni::sposta(int k, int d) {
    if (!mod_[S(k)].accesa) return di("prima si accende: conta solo l'ordine di quelle accese");
    auto& o = elenco_.ordine;
    const auto a = std::find(o.begin(), o.end(), mod_[S(k)].id);
    const auto q = a - o.begin() + d;
    if (q < 0 || q >= static_cast<std::ptrdiff_t>(o.size())) return;
    std::swap(*a, o[static_cast<std::size_t>(q)]);
    if (!elenco_.salva(dove_mod_ + "/accese.txt")) di("l'elenco non si è salvato");
    elenca(), vai(std::clamp(riga_ + d, 0, righe() - 1)), rumore(Specie::carta, 0.3);
}

void FoglioImpostazioni::vai(int r) {
    riga_ = r;
    if (const Voce* v = voce(); v && v->che == Voce::Che::titolo) {      // sui titoli non ci si ferma
        riga_ = r + 1 < righe() ? r + 1 : r;
        while (riga_ + 1 < righe() && voci_[S(riga_)].che == Voce::Che::titolo) ++riga_;
    }
    const int quante = (FONDO - PRIMA) / (foglio_ == tasti ? 15 : 24);
    prima_ = std::clamp(prima_, std::max(0, riga_ - quante + 1), std::max(0, std::min(riga_ - (riga_ && voci_[S(riga_ - 1)].che == Voce::Che::titolo), righe() - quante)));
}
void FoglioImpostazioni::muovi(int d) {
    int r = riga_;
    do r = (r + d + righe()) % righe(); while (voci_[S(r)].che == Voce::Che::titolo);
    riga_ = r, vai(r), rumore(Specie::tasto, 0.3), sicuro_ = -1;
}
bool FoglioImpostazioni::chiede_conferma(int che, const std::string& frase) {
    if (sicuro_ == che && sicuro_t_ > 0) return sicuro_ = -1, true;
    sicuro_ = che, sicuro_t_ = 5, di(frase);
    return false;
}

void FoglioImpostazioni::mostra_guasti() {
    foglio_ = mod, riga_ = prima_ = 0, elenca();
    for (int r = righe() - 1; r >= 0; --r) if (const Voce& v = voci_[S(r)]; v.che == Voce::Che::mod && mod_[S(v.n)].accesa && !mod_[S(v.n)].guasti.empty()) vai(r);
    di("una mod accesa è rimasta fuori. Invio la spegne");
}

FoglioImpostazioni::Fa FoglioImpostazioni::regola(int d) {
    const Voce* v = voce();
    if (!v) return Fa::niente;
    if (v->che == Voce::Che::regola) {
        const double era = i_.valore(v->n);
        i_.cambia(v->n, d);
        if (i_.valore(v->n) == era) return Fa::niente;
        salva(), rumore(Specie::tasto, 0.3);
        if (foglio_ == suoni) {
            const std::string k = Impostazioni::tutte()[S(v->n)].chiave;
            static const char* const F[]{"suono.motori", "suono.vento", "suono.armi", "suono.scoppi", "suono.danni", "suono.corpo", "suono.carte", "suono.segno"};
            for (int q = 0; q < 8; ++q) if (k == F[q]) prova_ = q, prova_t_ = 0;
            if (k == "suono.tutto") prova_ = 0, prova_t_ = 0;
        }
    } else if (v->che == Voce::Che::mod) sposta(v->n, d);
    else if (v->che == Voce::Che::azione && v->n == mod_dati && !schede_.empty()) scheda_ = (scheda_ + d + static_cast<int>(schede_.size())) % static_cast<int>(schede_.size()), leggi_scheda(), rumore(Specie::carta, 0.3);
    return Fa::niente;
}

FoglioImpostazioni::Fa FoglioImpostazioni::apri() {
    const Voce* v = voce();
    if (!v) return Fa::niente;
    if (v->che == Voce::Che::regola) return regola(1);
    if (v->che == Voce::Che::comando) return aspetta_ = 8, di("premete il tasto nuovo; Esc per lasciare com'è"), Fa::niente;
    if (v->che == Voce::Che::mod) return accendi(v->n, !mod_[S(v->n)].accesa), Fa::niente;
    switch (v->n) {
        case alle_leve: return Fa::leve;
        case tasti_di_serie:
            if (chiede_conferma(1000, "ancora Invio per rimettere tutti i tasti com'erano")) i_.tastiera.ripristina(), Tastiera::in_uso() = i_.tastiera, salva(), rumore(Specie::timbro, 0.8), di("tutti i tasti sono come di serie");
            break;
        case mod_esempio: {
            const std::string d = dati::nuova(dove_mod_);
            elenca(), rumore(Specie::carta, 0.4), di(d.empty() ? "non si è scritta: la cartella non si lascia scrivere" : "scritta in " + std::filesystem::path(d).filename().string() + ": un aereo con meno benzina. Invio la accende");
            for (int r = 0; r < righe(); ++r) if (voci_[S(r)].che == Voce::Che::mod && mod_[S(voci_[S(r)].n)].dove == d) vai(r);
            break;
        }
        case mod_cartella: return Fa::cartella_mod;
        case mod_rileggi: elenca(), rumore(Specie::carta, 0.4), di(mod_.size() == 1 ? "c'è una mod" : "ci sono " + std::to_string(mod_.size()) + " mod"); break;
        case mod_dati: {
            if (schede_.empty()) break;
            const std::string casa = dove_mod_ + "/la-mia";
            std::error_code e;
            std::filesystem::create_directories(casa, e);
            if (!std::filesystem::exists(casa + "/mod.toml", e)) std::ofstream(casa + "/mod.toml") << "nome = \"La mia mod\"\nautore = \"\"\nversione = \"1\"\ntesto = \"\"\n";
            const std::string a = dati::copia(schede_[S(scheda_)], casa);
            const int tenuta = scheda_;
            elenca(), scheda_ = tenuta, rumore(Specie::carta, 0.4), di(a.empty() ? "non si è copiata" : "è in la-mia/" + schede_[S(scheda_)] + ": cambiatela con un editor qualunque");
            break;
        }
        case mod_riavvia:
            if (volo_ && !chiede_conferma(1001, "il volo in corso si perde: ancora Invio per riavviare")) break;
            return Fa::riavvia;
        default: break;
    }
    return Fa::niente;
}

FoglioImpostazioni::Fa FoglioImpostazioni::premi(Tasto k) {
    if (aspetta_ > 0) return premuto(-1), Fa::niente;
    const Voce* v = voce();
    switch (k) {
        case Tasto::su: muovi(-1); break;
        case Tasto::giu: muovi(1); break;
        case Tasto::prima: return regola(-1);
        case Tasto::dopo: return regola(1);
        case Tasto::foglio: case Tasto::foglio_prima:
            foglio_ = (foglio_ + (k == Tasto::foglio ? 1 : FOGLI - 1)) % FOGLI, riga_ = prima_ = 0, prova_ = -1, sicuro_ = -1, elenca(), rumore(Specie::carta, 0.35);
            break;
        case Tasto::apri: return apri();
        case Tasto::toglie: if (v && v->che == Voce::Che::comando) i_.tastiera.togli(static_cast<Comando>(v->n)), Tastiera::in_uso() = i_.tastiera, salva(), di(v->nome + ": senza tasto"); break;
        case Tasto::serie:
            if (v && v->che == Voce::Che::regola) i_.ripristina(v->n), salva(), rumore(Specie::tasto, 0.3), di(v->nome + ": come di serie");
            if (v && v->che == Voce::Che::comando) {
                const auto c = static_cast<Comando>(v->n);
                const int tolto = i_.tastiera.assegna(c, Tastiera::riga(c).serie);
                Tastiera::in_uso() = i_.tastiera, salva(), di(v->nome + ": come di serie" + (tolto >= 0 ? std::string("; resta senza tasto «") + Tastiera::riga(static_cast<Comando>(tolto)).nome + "»" : ""));
            }
            break;
        case Tasto::tutte_di_serie: {
            static const std::pair<int, Capitolo_> G[]{{schermo, Capitolo_::video}, {suoni, Capitolo_::audio}, {comandi, Capitolo_::comandi}, {gioco, Capitolo_::gioco}, {interfaccia, Capitolo_::interfaccia}};
            if (foglio_ == mod || !chiede_conferma(2000 + foglio_, "ancora Maiusc e R per rimettere tutto questo foglio com'era")) break;
            for (const auto& [f, g] : G) if (f == foglio_) i_.ripristina(g);
            if (foglio_ == tasti) i_.tastiera.ripristina(), Tastiera::in_uso() = i_.tastiera;
            salva(), rumore(Specie::timbro, 0.8), di("questo foglio è come di serie");
            break;
        }
        case Tasto::pagina_su: case Tasto::pagina_giu: rotella(v && v->che == Voce::Che::azione && v->n == mod_dati ? DESTRA.x : 0, k == Tasto::pagina_su ? 4 : -4); break;
        case Tasto::esci: salva(); return Fa::chiudi;
    }
    return Fa::niente;
}

void FoglioImpostazioni::premuto(int codice) {
    const Voce* v = voce();
    if (aspetta_ <= 0 || !v || v->che != Voce::Che::comando) return;
    aspetta_ = 0;
    if (codice < 0) return di("lasciato com'era");
    const auto c = static_cast<Comando>(v->n);
    const int tolto = i_.tastiera.assegna(c, codice);
    if (tolto == -2) return di("quel tasto serve sempre a un'altra cosa: sceglietene un altro");
    Tastiera::in_uso() = i_.tastiera, salva(), rumore(Specie::tasto, 0.5);
    di(v->nome + ": " + i_.tastiera.nome(c) + (tolto >= 0 ? std::string(". L'aveva «") + Tastiera::riga(static_cast<Comando>(tolto)).nome + "», che resta senza" : ""));
}

void FoglioImpostazioni::rotella(int x, double giri) {
    const int d = giri > 0 ? -static_cast<int>(std::ceil(giri)) : static_cast<int>(std::ceil(-giri));
    if (x >= DESTRA.x && foglio_ == mod) scorri_scheda_ = std::clamp(scorri_scheda_ + 3 * d, 0, std::max(0, static_cast<int>(testo_scheda_.size()) - 20));
    else for (int k = 0; k < std::abs(d); ++k) if (riga_ + (d > 0 ? 1 : -1) >= 0 && riga_ + (d > 0 ? 1 : -1) < righe() && !(d < 0 && riga_ == 1 && voci_[0].che == Voce::Che::titolo)) muovi(d > 0 ? 1 : -1);
}

FoglioImpostazioni::Fa FoglioImpostazioni::clicca(int x, int y) {
    if (aspetta_ > 0) return premuto(-1), Fa::niente;
    if (y < SINISTRA.y && x >= SINISTRA.x && x < SINISTRA.x + 6 + FOGLI * (LINGUA + 1)) {
        const int f = (x - SINISTRA.x - 6) / (LINGUA + 1);
        if (f >= 0 && f < FOGLI) foglio_ = f, riga_ = prima_ = 0, prova_ = -1, elenca(), rumore(Specie::carta, 0.35);
        return Fa::niente;
    }
    const int passo = foglio_ == tasti ? 15 : 24, r = (y - PRIMA) / passo + prima_;
    if (x < SINISTRA.x || x >= SINISTRA.x + SINISTRA.w || y < PRIMA || y >= FONDO || r >= righe() || voci_[S(r)].che == Voce::Che::titolo) return Fa::niente;
    const bool era = riga_ == r;
    vai(r), rumore(Specie::tasto, 0.3);
    const Voce v = voci_[S(r)];
    if (v.che == Voce::Che::regola && x >= VAL - 14) {
        const Regola& q = Impostazioni::tutte()[S(v.n)];
        if (!q.scelte.empty()) return regola(q.interruttore() || x > VAL + 90 ? 1 : -1);
        if (x >= VAL && x <= VAL + 130) {                      // sulla riga graduata si va dove si tocca
            const double era_ = i_.valore(v.n), n = std::round((x - VAL) / 130.0 * (q.massimo - q.minimo) / q.passo);
            i_.metti(v.n, q.minimo + n * q.passo);
            if (i_.valore(v.n) != era_) i_.cambia(v.n, 0), salva();
        }
        return Fa::niente;
    }
    if (v.che == Voce::Che::mod && x < X0 + 20) return apri();
    if (v.che == Voce::Che::azione && v.n == mod_dati && x >= VAL) return regola(x > VAL + 90 ? 1 : -1);
    return era || v.che == Voce::Che::azione ? apri() : Fa::niente;
}

void FoglioImpostazioni::avanza(double dt) {
    t_ += dt, avviso_t_ = std::max(0.0, avviso_t_ - dt), sicuro_t_ = std::max(0.0, sicuro_t_ - dt);
    if (aspetta_ > 0 && (aspetta_ -= dt) <= 0) di("nessun tasto: lasciato com'era");
    lancetta_ += dt * i_["gioco.velocita"] / 100;
    suono_.t = t_, suono_.motori.clear(), suono_.fili.clear(), suono_.soffi.clear();
    if (prova_ >= 0) {                 // si fa sentire la famiglia che si sta regolando, come in cabina
        const double era = prova_t_;
        prova_t_ += dt;
        auto a = [&](double q) { return era <= q && prova_t_ > q; };
        const auto f = static_cast<Famiglia>(prova_);
        if (f == Famiglia::motori) {
            VoceMotore m;
            m.chi = 9100, m.giri = 126, m.forza = 0.9f, m.scarico = 9, m.canna.fill(1), m.scia = 1.5f, suono_.motori.push_back(m);
        }
        if (f == Famiglia::vento) suono_.soffi.push_back({9101, Timbro::vento, 5, 420, 10, {}}), suono_.fili.push_back({9102, 610, 30, {1.6f, 1.2f}});
        if (f == Famiglia::armi) { for (int k = 0; k < 7; ++k) if (a(0.05 + k * 0.13)) rumore(Specie::bocca, 60, 900); }
        if (f == Famiglia::scoppi && a(0.05)) rumore(Specie::cannone, 40, 90), rumore(Specie::scoppio, 60, 120, 0.7);
        if (f == Famiglia::danni) { if (a(0.05)) rumore(Specie::tela, 14, 380); if (a(0.35)) rumore(Specie::legno, 18, 520); if (a(0.7)) rumore(Specie::metallo, 12, 1400); }
        if (f == Famiglia::corpo) { for (int k = 0; k < 4; ++k) if (a(0.05 + k * 0.38)) rumore(Specie::cuore, 3, 60); }
        if (f == Famiglia::segno) { for (int k = 0; k < 5; ++k) if (a(0.05 + k * 0.13)) rumore(Specie::segno, 14, k == 3 ? 260 : 190); }
        if (f == Famiglia::carte) { if (a(0.05)) rumore(Specie::carta, 1.0); if (a(0.5)) rumore(Specie::timbro, 1.4); }
        if (prova_t_ > 1.6) prova_ = -1;
    }
    suono_.soffi.push_back({9001, Timbro::fronte, 0.03f, 48, 1, {}});
    suono_.impulsi.swap(rumori_), rumori_.clear();
}

// ---------------------------------------------------------------- il disegno

void FoglioImpostazioni::controllo(Tela& t, int y, const Voce& v, bool qui) {
    const std::uint8_t c = qui ? rosso : ink;
    if (v.che == Voce::Che::comando) {
        const auto k = static_cast<Comando>(v.n);
        const int tasto = i_.tastiera.tasto(k);
        if (qui && aspetta_ > 0) { if (std::fmod(t_, 0.6) < 0.4) testo(t, medio_, VAL, y, "premete un tasto…", rosso); return; }
        const std::string s = i_.tastiera.nome(k);
        const int w = medio_.misura(s) + 12;
        if (tasto) {                   // un tasto vero: il cappuccio, e l'ombra sotto
            for (int q = y - 3; q < y + 12; ++q) for (int x = VAL; x < VAL + w; ++x) t.pixel(x, q, q > y + 9 ? CUOIO.in(3) : tono(TELA, 1.02 - 0.03 * (q - y), x, q));
            t.cornice(VAL, y - 3, w, 15, CUOIO.in(1));
        }
        testo(t, medio_, VAL + 6, y - 1, s, tasto ? c : grigio);
        if (!i_.tastiera.di_serie(k)) testo(t, piccolo_, X1, y + 1, "di serie " + Tastiera::nome_di(Tastiera::riga(k).serie), grigio, Allinea::destra);
        return;
    }
    if (v.che == Voce::Che::mod) {
        const Mod& m = mod_[S(v.n)];
        testo(t, piccolo_, X1, y + 1, !m.guasti.empty() ? "non si può usare" : m.accesa ? "conta per " + std::to_string(v.n + 1) + "ª" : "spenta", !m.guasti.empty() ? rosso : grigio, Allinea::destra);
        return;
    }
    if (v.che == Voce::Che::azione) {
        if (v.n == mod_dati && !schede_.empty()) freccia(t, VAL - 12, y + 4, 0, c), testo(t, piccolo_, VAL, y + 1, taglia(piccolo_, schede_[S(scheda_)], X1 - VAL - 16), c), freccia(t, X1 - 5, y + 4, 1, c);
        else if (v.n == mod_riavvia && cambiate_le_mod()) testo(t, piccolo_, X1, y + 1, "serve: l'elenco è cambiato", rosso, Allinea::destra);
        else if (v.n == alle_leve) testo(t, piccolo_, X1, y + 1, "Invio, o F2 da ogni pagina", grigio, Allinea::destra);
        return;
    }
    const Regola& r = Impostazioni::tutte()[S(v.n)];
    if (r.interruttore()) {
        casella(t, VAL, y - 1, i_.valore(v.n) > 0.5, c), testo(t, medio_, VAL + 19, y, i_.scritto(v.n), c);
    } else if (!r.scelte.empty()) {
        freccia(t, VAL - 12, y + 4, 0, c), testo(t, medio_, VAL, y, i_.scritto(v.n), c), freccia(t, VAL + 8 + medio_.misura(i_.scritto(v.n)), y + 4, 1, c);
    } else {                           // una riga graduata, e il segno a matita
        const double u = (i_.valore(v.n) - r.minimo) / (r.massimo - r.minimo), s = (r.serie - r.minimo) / (r.massimo - r.minimo);
        for (int k = 0; k <= 10; ++k) t.linea_verticale(VAL + 13 * k, y + (k % 5 ? 5 : 2), y + 8, k % 5 ? CUOIO.in(4) : CUOIO.in(2));
        t.linea_orizzontale(VAL, VAL + 130, y + 9, CUOIO.in(1));
        const int xs = VAL + static_cast<int>(std::lround(130 * s)), x = VAL + static_cast<int>(std::lround(130 * u));
        for (int k = 0; k < 3; ++k) t.linea_orizzontale(xs - k, xs + k, y + 10 + k, grigio);              // il triangolino: dov'era di serie
        linea_spessa(t, x - 1, y - 2, x + 1, y + 10, qui ? rosso : NERO.in(0));
        testo(t, medio_, X1, y, i_.scritto(v.n), c, Allinea::destra);
    }
}

void FoglioImpostazioni::figura_schermo(Tela& t, Rettangolo r) {     // la finestra com'è adesso, col gioco dentro
    const double f = std::clamp(forma_, 0.6, 3.6);
    int w = r.w - 18, h = static_cast<int>(w / f);
    if (h > r.h - 18) h = r.h - 18, w = static_cast<int>(h * f);
    const int x0 = r.x + (r.w - w) / 2, y0 = r.y + (r.h - h) / 2;
    for (int y = y0 - 6; y < y0 + h + 6; ++y) for (int x = x0 - 6; x < x0 + w + 6; ++x) {
        const int o = std::min({x - x0 + 6, x0 + w + 5 - x, y - y0 + 6, y0 + h + 5 - y});
        if (o < 6) t.pixel(x, y, o == 0 ? NERO.in(0) : tono(LEGNO, 0.55 + 0.10 * (x + y < x0 + y0 + (w + h) / 2 ? 1 : -1) + 0.10 * (trama(x / 9.0, y / 2.0, 655) - 0.5), x, y));
        else t.pixel(x, y, NERO.in(0));
    }
    const auto modo = static_cast<Aspetto::Modo>(static_cast<int>(i_["schermo.modo"]));
    // quanto spazio resta attorno ai multipli interi si mostra come in una finestra una volta e mezza più grande della tela
    const auto q = riquadro(static_cast<int>(1440 * std::max(1.0, f * 9 / 16)), static_cast<int>(1440 * std::max(1.0, f * 9 / 16) / f), modo);
    const double k = w / (1440 * std::max(1.0, f * 9 / 16));
    const int px = x0 + static_cast<int>(q[0] * k), py = y0 + static_cast<int>(q[1] * k), pw = std::max(1, static_cast<int>(q[2] * k)), ph = std::max(1, static_cast<int>(q[3] * k));
    for (int y = 0; y < ph && py + y < y0 + h; ++y) for (int x = 0; x < pw && px + x < x0 + w; ++x) t.pixel(px + x, py + y, foto_.at(std::min(287, x * 288 / pw), std::min(161, y * 162 / ph)));
}

void FoglioImpostazioni::figura_suoni(Tela& t, Rettangolo r) {       // otto canne d'organo: quanto forte esce ogni famiglia
    static const char* const N[]{"motori", "vento", "armi", "scoppi", "danni", "corpo", "carte", "a segno"};
    static const char* const K[]{"suono.motori", "suono.vento", "suono.armi", "suono.scoppi", "suono.danni", "suono.corpo", "suono.carte", "suono.segno"};
    const int base = r.y + r.h - 26, alto = r.h - 50, passo = (r.w - 34) / 8;
    for (int k = 0; k <= 3; ++k) { const int y = base - alto * k / 3; for (int x = r.x + 2; x < r.x + r.w - 2; x += 3) t.pixel(x, y, CUOIO.in(4)); testo(t, piccolo_, r.x + r.w - 2, y - 9, std::to_string(k * 50) + " %", grigio, Allinea::destra); }
    const double tutto = i_["suono.tutto"] / 100;
    for (int i = 0; i < 8; ++i) {
        const double v = i_[K[i]] / 150, trema = prova_ == i ? 0.03 * std::sin(t_ * 47) : 0;
        const int x = r.x + passo * i + passo / 2 - 9, h = static_cast<int>(alto * std::max(0.0, v + trema)), dentro = static_cast<int>(alto * v * tutto);
        for (int y = base - h; y < base; ++y) for (int q = 0; q < 18; ++q) {
            const double u = (q - 8.5) / 9;
            t.pixel(x + q, y, q == 0 || q == 17 || y == base - h ? NERO.in(0) : tono(METALLO, 0.86 - 0.55 * std::abs(u + 0.35) - (base - y > dentro ? 0.22 : 0.0), x + q, y));
        }
        if (h > 26) for (int y = base - 20; y < base - 12; ++y) for (int q = 5; q < 13; ++q) if (y > base - 20 + std::abs(q - 9)) t.pixel(x + q, y, NERO.in(0));      // la bocca della canna
        testo(t, piccolo_, x + 9, base + 6, N[i], prova_ == i ? rosso : ink, Allinea::centro);
    }
    t.linea_orizzontale(r.x + 2, r.x + r.w - 3, base, NERO.in(1));
}

void FoglioImpostazioni::figura_topo(Tela& t, Rettangolo r) {        // dall'alto: dieci centimetri di topo, e quanto gira la testa
    const double cx = r.x + r.w * 0.60, cy = r.y + r.h - 40, giro = std::min(Topo::TESTA * i_.topo.svelto * 400, 2.6), via = i_.topo.guarda ? std::sin(t_ * 1.3) : 0;
    for (int y = r.y + 4; y < r.y + r.h - 4; ++y) for (int x = r.x + 90; x < r.x + r.w - 4; ++x) {
        const double a = std::atan2(x - cx, cy - y), d = std::hypot(x - cx, y - cy);
        if (d < 118 && d > 24 && std::abs(a) < giro / 2 && retino(x, y) < 0.42 * (1 - d / 150)) t.pixel(x, y, OCRA.in(7));
    }
    for (int s = -1; s <= 1; s += 2) linea_spessa(t, cx, cy, cx + s * 116 * std::sin(giro / 2), cy - 116 * std::cos(giro / 2), CUOIO.in(2), 1);
    const double g = via * giro / 2;
    for (int k = 0; k < 24; ++k) { const double u = 26 + k * 4.0; if (k % 2) linea_spessa(t, cx + u * std::sin(g), cy - u * std::cos(g), cx + (u + 3) * std::sin(g), cy - (u + 3) * std::cos(g), rosso, 1); }
    for (int y = -24; y <= 24; ++y) for (int x = -40; x <= 40; ++x) {          // le spalle, e il casco di cuoio
        const double sp = std::hypot(x / 38.0, (y - 6) / 13.0), xr = x * std::cos(g) + y * std::sin(g), yr = -x * std::sin(g) + y * std::cos(g), te = std::hypot(xr / 14.0, yr / 17.0);
        const int px = static_cast<int>(cx) + x, py = static_cast<int>(cy) + y;
        if (te < 1) t.pixel(px, py, te > 0.92 ? NERO.in(0) : yr < -11 && std::abs(xr) < 11 ? (std::abs(xr) > 1.5 && std::abs(xr) < 9 ? METALLO.in(9) : NERO.in(2)) : tono(CUOIO, 0.66 - 0.30 * (xr + yr) / 22 - (std::abs(xr) < 1 ? 0.12 : 0), px, py));
        else if (sp < 1) t.pixel(px, py, sp > 0.94 ? NERO.in(0) : tono(GRIGIOVERDE, 0.55 - 0.25 * (x * 0.4 + y) / 20, px, py));
    }
    const double mx = r.x + 46 + 26 * via, my = r.y + r.h - 62;              // il topo sul tavolo
    for (int y = -15; y <= 17; ++y) for (int x = -10; x <= 10; ++x) {
        const double d = std::pow(std::abs(x) / 10.0, 2.6) + std::pow(std::abs(y - 1) / 16.0, 2.6);
        if (d > 1) continue;
        t.pixel(static_cast<int>(mx) + x, static_cast<int>(my) + y, d > 0.86 || (y < -3 && x == 0) || y == -3 ? NERO.in(0) : tono(METALLO, 0.80 - 0.02 * (x + y), x + 40, y + 40));
    }
    linea_spessa(t, mx, my - 15, r.x + 46, r.y + 24, NERO.in(1), 1);
    linea_spessa(t, r.x + 20, my + 26, r.x + 72, my + 26, CUOIO.in(2), 1), testo(t, piccolo_, r.x + 46, static_cast<int>(my) + 31, i_.topo.guarda ? "un palmo" : "libero", grigio, Allinea::centro);
    char b[60];
    std::snprintf(b, sizeof b, "la testa gira di %.0f°", giro * 180 / PI);
    testo(t, piccolo_, static_cast<int>(cx), r.y + r.h - 12, i_.topo.guarda ? b : "la testa si gira coi tasti", ink, Allinea::centro);
}

void FoglioImpostazioni::figura_tastiera(Tela& t, Rettangolo r) {
    // codice, larghezza in quarti di tasto; −1 è un vuoto
    static const std::vector<std::vector<std::pair<int, int>>> FILE_{
        {{41, 4}, {-1, 2}, {58, 4}, {59, 4}, {60, 4}, {61, 4}, {-1, 1}, {62, 4}, {63, 4}, {64, 4}, {65, 4}, {-1, 1}, {66, 4}, {67, 4}, {68, 4}, {69, 4}, {-1, 2}, {70, 4}, {71, 4}, {72, 4}},
        {{53, 4}, {30, 4}, {31, 4}, {32, 4}, {33, 4}, {34, 4}, {35, 4}, {36, 4}, {37, 4}, {38, 4}, {39, 4}, {45, 4}, {46, 4}, {42, 8}, {-1, 2}, {73, 4}, {74, 4}, {75, 4}},
        {{43, 6}, {20, 4}, {26, 4}, {8, 4}, {21, 4}, {23, 4}, {28, 4}, {24, 4}, {12, 4}, {18, 4}, {19, 4}, {47, 4}, {48, 4}, {40, 6}, {-1, 2}, {76, 4}, {77, 4}, {78, 4}},
        {{57, 7}, {4, 4}, {22, 4}, {7, 4}, {9, 4}, {10, 4}, {11, 4}, {13, 4}, {14, 4}, {15, 4}, {51, 4}, {52, 4}, {49, 4}, {40, 5}},
        {{225, 5}, {100, 4}, {29, 4}, {27, 4}, {6, 4}, {25, 4}, {5, 4}, {17, 4}, {16, 4}, {54, 4}, {55, 4}, {56, 4}, {229, 11}, {-1, 6}, {82, 4}},
        {{224, 5}, {227, 5}, {226, 5}, {44, 25}, {230, 5}, {231, 5}, {228, 5}, {-1, 7}, {80, 4}, {81, 4}, {79, 4}}};
    static const Rampa COLORI[]{OCRA, ROSSO, VERDE, METALLO, CIELO, CUOIO};
    const Voce* v = voce();
    const int scelto = v && v->che == Voce::Che::comando ? i_.tastiera.tasto(static_cast<Comando>(v->n)) : 0;
    const int x0 = r.x;
    const double passo = 16.5;
    int y = r.y + 14;
    for (int yy = y - 8; yy < y + 6 * 19 + 10; ++yy) for (int x = r.x - 4; x < r.x + r.w + 4; ++x) t.pixel(x, yy, tono(NERO, 0.55 - 0.25 * (yy - y) / 120.0 + (yy == y - 8 ? 0.3 : 0), x, yy));
    for (const auto& f : FILE_) {
        double x = x0;
        for (const auto& [k, q] : f) {
            const double w = q * passo / 4;
            if (k > 0) {
                const int c = i_.tastiera.di(k), a = static_cast<int>(x), b = static_cast<int>(x + w) - 1;
                const bool giu = k == scelto, serve = Tastiera::di_servizio(k);
                const Rampa ra = c >= 0 ? COLORI[Tastiera::riga(static_cast<Comando>(c)).gruppo] : serve ? BIANCO : TELA;
                const double l = c >= 0 ? 0.72 : serve ? 0.45 : 0.34;
                for (int yy = y + (giu ? 2 : 0); yy < y + 16; ++yy) for (int xx = a; xx < b; ++xx) {
                    const bool orlo = xx == a || xx == b - 1 || yy == y + (giu ? 2 : 0) || yy >= y + 14;
                    t.pixel(xx, yy, giu && std::fmod(t_, 0.8) < 0.5 ? (orlo ? FUOCO.in(4) : FUOCO.in(9)) : orlo ? ra.in(1) : tono(ra, l, xx, yy));
                }
                if (const std::string n = Tastiera::nome_di(k); decodifica_utf8(n).size() == 1) testo(t, piccolo_, (a + b) / 2, y + (giu ? 6 : 4), n, NERO.in(0), Allinea::centro);
            }
            x += w;
        }
        y += 19;
    }
    for (int g = 0; g < 6; ++g) {
        const int gx = r.x + (g % 2) * 156, gy = r.y + r.h - 34 + (g / 2) * 12;
        t.rettangolo_pieno(gx, gy, 8, 8, tono(COLORI[g], 0.72, 0, 0)), t.cornice(gx, gy, 8, 8, COLORI[g].in(1)), testo(t, piccolo_, gx + 13, gy, Tastiera::gruppi()[S(g)], ink);
    }
}

void FoglioImpostazioni::figura_orologio(Tela& t, Rettangolo r) {    // due cronometri: il tempo di chi gioca, e quello del gioco
    char b[40];
    for (int k = 0; k < 2; ++k) {
        const double cx = r.x + r.w * (k ? 0.75 : 0.25), cy = r.y + 78, R = 54, s = std::fmod(k ? lancetta_ : t_, 60.0) / 60 * 2 * PI;
        for (int y = 0; y < 14; ++y) for (int x = -5; x <= 5; ++x) t.pixel(static_cast<int>(cx) + x, static_cast<int>(cy - R - 18) + y, std::abs(x) == 5 ? NERO.in(0) : tono(OCRA, 0.7 - 0.05 * x, x + 9, y));      // la corona
        quadrante(t, cx, cy, R);
        for (int i = 0; i < 60; ++i) { const double a = i * PI / 30; linea_spessa(t, cx + (R - 3) * std::sin(a), cy - (R - 3) * std::cos(a), cx + (R - (i % 5 ? 6 : 11)) * std::sin(a), cy - (R - (i % 5 ? 6 : 11)) * std::cos(a), ink, 1); }
        for (int i = 1; i <= 4; ++i) testo(t, piccolo_, static_cast<int>(cx + 36 * std::sin(i * PI / 2)), static_cast<int>(cy - 36 * std::cos(i * PI / 2)) - 3, std::to_string(i * 15), ink, Allinea::centro);
        linea_spessa(t, cx - 10 * std::sin(s), cy + 10 * std::cos(s), cx + (R - 9) * std::sin(s), cy - (R - 9) * std::cos(s), k ? rosso : NERO.in(0), k ? 2 : 1);
        for (int y = -2; y <= 2; ++y) for (int x = -2; x <= 2; ++x) if (x * x + y * y < 7) t.pixel(static_cast<int>(cx) + x, static_cast<int>(cy) + y, NERO.in(0));
        std::snprintf(b, sizeof b, k ? "nel gioco, al %.0f %%" : "per voi", i_["gioco.velocita"]);
        testo(t, piccolo_, static_cast<int>(cx), r.y + r.h - 24, b, k ? rosso : ink, Allinea::centro);
    }
}

void FoglioImpostazioni::figura_scritte(Tela& t, Rettangolo r) {     // il quadro in piccolo, e dove cade ogni scritta
    const int x0 = r.x + 9, y0 = r.y + 4;
    for (int y = 0; y < 162; ++y) for (int x = 0; x < 288; ++x) t.pixel(x0 + x, y0 + y, retino(x, y) < 0.5 ? foto_.at(x, y) : TELA.in(9));
    t.cornice(x0 - 1, y0 - 1, 290, 164, NERO.in(0));
    const Voce* v = voce();
    auto pezzo = [&](const char* chiave, int x, int y, int w, int h, const char* s) {
        const bool si = i_.si(chiave), qui = v && v->che == Voce::Che::regola && std::string(Impostazioni::tutte()[S(v->n)].chiave) == chiave;
        for (int q = y; q < y + h; ++q) for (int p = x; p < x + w; ++p) if (si || retino(p, q) < 0.8) t.pixel(x0 + p, y0 + q, TELA.in(si ? 11 : 8));
        for (int p = x; p < x + w; p += si ? 1 : 3) t.pixel(x0 + p, y0 + y, qui ? rosso : ink), t.pixel(x0 + p, y0 + y + h, qui ? rosso : ink);
        for (int q = y; q <= y + h; q += si ? 1 : 3) t.pixel(x0 + x, y0 + q, qui ? rosso : ink), t.pixel(x0 + x + w, y0 + q, qui ? rosso : ink);
        testo(t, piccolo_, x0 + x + w / 2, y0 + y + h / 2 - 3, s, qui ? rosso : si ? ink : grigio, Allinea::centro);
    };
    pezzo("vista.cronaca", 4, 4, 92, 38, "che succede"), pezzo("vista.aiuto", 150, 4, 134, 30, "i tasti"), pezzo("vista.obiettivi", 92, 46, 104, 24, "obiettivi"), pezzo("vista.numeri", 4, 138, 118, 18, "numeri"), pezzo("vista.cartelli", 104, 112, 80, 16, "cartelli"), pezzo("vista.segni", 104, 90, 80, 16, "segni");
}

void FoglioImpostazioni::pagina_mod(Tela& t, Rettangolo r) {
    const Voce* v = voce();
    int y = r.y + 4;
    if (v && v->che == Voce::Che::mod) {
        const Mod& m = mod_[S(v->n)];
        testo(t, grande_, DX0, y, taglia(grande_, m.nome, DX1 - DX0), ink), y += 20;
        const std::string chi = (m.autore.empty() ? "" : "di " + m.autore) + (m.versione.empty() ? "" : (m.autore.empty() ? "versione " : ", versione ") + m.versione);
        if (!chi.empty()) testo(t, piccolo_, DX0, y, taglia(piccolo_, chi, DX1 - DX0), grigio), y += 13;
        testo(t, piccolo_, DX0, y, "cartella " + taglia(piccolo_, m.id, DX1 - DX0 - 60), grigio), y += 18;
        if (!m.testo.empty()) y = paragrafo(t, medio_, DX0, y, DX1 - DX0, m.testo, ink, 15, 230) + 8;
        for (const auto& g : m.guasti) { y = paragrafo(t, medio_, DX0, y, DX1 - DX0, g, rosso, 14, 330) + 4; if (y > 330) break; }
        testo(t, medio_, DX0, y, m.file.size() == 1 ? "Tocca un file" : "Tocca " + std::to_string(m.file.size()) + " file", ink), y += 16;
        for (std::size_t k = 0; k < m.file.size(); ++k) {
            if (y > 440) { testo(t, piccolo_, DX0 + 8, y, "e altri " + std::to_string(m.file.size() - k), grigio); break; }
            std::string anche;                                 // chi altro lo tocca, fra le accese
            for (const auto& q : mod_) if (q.id != m.id && q.accesa && q.guasti.empty() && std::find(q.file.begin(), q.file.end(), m.file[k]) != q.file.end()) anche = q.nome;
            testo(t, piccolo_, DX0 + 8, y, taglia(piccolo_, m.file[k] + (anche.empty() ? "" : "   anche " + anche), DX1 - DX0 - 8), anche.empty() ? ink : rosso), y += 11;
        }
        return;
    }
    if (v && v->che == Voce::Che::azione && v->n == mod_dati && !schede_.empty()) {
        testo(t, medio_, DX0, y, taglia(medio_, schede_[S(scheda_)], DX1 - DX0 - 60), rosso), testo(t, piccolo_, DX1, y + 2, std::to_string(scorri_scheda_ + 1) + " / " + std::to_string(testo_scheda_.size()), grigio, Allinea::destra), y += 18;
        for (std::size_t k = S(scorri_scheda_); k < testo_scheda_.size() && y < 462; ++k, y += 11) {
            const std::string& s = testo_scheda_[k];
            testo(t, piccolo_, DX0, y, taglia(piccolo_, s, DX1 - DX0), !s.empty() && s[0] == '[' ? blu : !s.empty() && s[0] == '#' ? grigio : ink);
        }
        return;
    }
    testo(t, grande_, DX0, y, "Che cos'è una mod", ink), y += 24;
    for (const char* s : {"Una cartella con dentro mod.toml e gli stessi file del gioco: aerei, mezzi, reparti, duelli, clima, carta, enciclopedia, caratteri.",
                          "Un file può contenere solo le righe che cambiano. Il resto viene dalla scheda di serie, che non si tocca mai.",
                          "Se due mod cambiano la stessa cosa ha ragione quella più in basso nell'elenco. Destra e sinistra la spostano.",
                          "Una mod scritta male non si accende, e qui si legge la riga da correggere. La guida è in data/MOD.md."}) y = paragrafo(t, medio_, DX0, y, DX1 - DX0, s, ink, 15, 460) + 9;
}

void FoglioImpostazioni::figura(Tela& t, Rettangolo r) {
    switch (foglio_) {
        case schermo: figura_schermo(t, r); break;
        case suoni: figura_suoni(t, r); break;
        case comandi: figura_topo(t, r); break;
        case tasti: figura_tastiera(t, r); break;
        case gioco: figura_orologio(t, r); break;
        case interfaccia: figura_scritte(t, r); break;
        default: break;
    }
}

void FoglioImpostazioni::disegna(Tela& t) {
    t = tavolo_;
    for (int f = 0; f < FOGLI; ++f) if (f != foglio_) lingua(t, SINISTRA.x + 6 + f * (LINGUA + 1), LINGUA, false, piccolo_, FOGLI_[f]);
    lingua(t, SINISTRA.x + 6 + foglio_ * (LINGUA + 1), LINGUA, true, piccolo_, FOGLI_[foglio_]);
    testo(t, titolo_, X0 - 4, SINISTRA.y + 16, TITOLI[foglio_], ink);
    t.linea_orizzontale(X0 - 4, X1 + 4, SINISTRA.y + 46, NERO.in(2));
    const int passo = foglio_ == tasti ? 15 : 24;
    int y = PRIMA;
    for (int k = prima_; k < righe() && y + passo <= FONDO + 4; ++k, y += passo) {
        const Voce& v = voci_[S(k)];
        const bool qui = k == riga_;
        const int yt = y + (passo - 10) / 2;
        if (v.che == Voce::Che::titolo) { testo(t, piccolo_, X0 - 4, yt + 2, maiuscole(v.nome), rosso); continue; }
        if (qui) for (int q = y + 1; q < y + passo - 1; ++q) for (int x = X0 - 10; x < X1 + 10; ++x) if (retino(x, q) < 0.40) t.pixel(x, q, OCRA.in(8));
        int x = X0;
        if (v.che == Voce::Che::mod) casella(t, X0, yt - 1, mod_[S(v.n)].accesa, qui ? rosso : ink), x += 19;
        testo(t, medio_, x, yt, taglia(medio_, v.nome, (v.che == Voce::Che::mod || v.che == Voce::Che::azione ? 320 : VAL - 30 - x)), qui ? rosso : ink);
        controllo(t, yt, v, qui);
    }
    if (prima_ > 0) freccia(t, X1 + 2, PRIMA - 8, 2, grigio);
    if (prima_ + (FONDO - PRIMA) / passo < righe()) freccia(t, X1 + 2, FONDO + 4, 3, grigio);
    const Voce* v = voce();
    if (foglio_ == mod) pagina_mod(t, {DX0, FIGURA.y, DX1 - DX0, 440});
    else {
        figura(t, FIGURA);
        t.linea_orizzontale(DX0, DX1, FIGURA.y + FIGURA.h + 10, CUOIO.in(4));
        int yy = FIGURA.y + FIGURA.h + 24;
        if (v) {
            testo(t, grande_, DX0, yy, v->nome, rosso), yy += 24;
            if (v->che == Voce::Che::regola) {
                const Regola& q = Impostazioni::tutte()[S(v->n)];
                yy = paragrafo(t, medio_, DX0, yy, DX1 - DX0, q.spiega, ink, 15) + 10;
                std::string s;
                if (q.scelte.empty()) {
                    auto n = [&](double w) { Impostazioni& i = i_; const double era = i.valore(v->n); i.metti(v->n, w); const std::string r_ = i.scritto(v->n); i.metti(v->n, era); return r_; };
                    s = "da " + n(q.minimo) + " a " + n(q.massimo) + ", di serie " + n(q.serie);
                } else s = std::string("di serie: ") + q.scelte[S(static_cast<int>(q.serie))];
                testo(t, piccolo_, DX0, yy, s, grigio);
            } else if (v->che == Voce::Che::comando) paragrafo(t, medio_, DX0, yy, DX1 - DX0, Tastiera::riga(static_cast<Comando>(v->n)).spiega, ink, 15);
            else if (v->n == alle_leve) paragrafo(t, medio_, DX0, yy, DX1 - DX0, "La prova dei comandi: ogni joystick, manetta, pedaliera o gamepad attaccato ha il suo profilo, e ne potete fare quanti ne volete. Si assegnano i pulsanti, si tarano gli assi, si guarda che le ali dell'aereo rispondano dalla parte giusta.", ink, 15);
            else if (v->n == tasti_di_serie) paragrafo(t, medio_, DX0, yy, DX1 - DX0, "Esc, Invio, F1, F2, F4, F10, F11, le cifre, più e meno restano sempre dove sono.", ink, 15);
        }
    }
    if (avviso_t_ > 0) {
        const auto r = a_capo(medio_, avviso_, DX1 - DX0);
        int yy = 478 - 14 * (static_cast<int>(std::min<std::size_t>(3, r.size())) - 1);
        for (std::size_t k = 0; k < r.size() && k < 3; ++k, yy += 14) testo(t, medio_, DX0, yy, r[k], rosso);
    }
    static const char* const AIUTO[]{"su e giù: la voce    di lato: si cambia    R: come di serie    Maiusc R: tutto il foglio", "su e giù: il comando    Invio: si cambia tasto    Canc: si toglie    R: come di serie    Maiusc R: tutti", "su e giù: la voce    Invio: accende, spegne    di lato: l'ordine, o la scheda    PagSu, PagGiù: scorre la scheda"};
    testo(t, piccolo_, X0 - 4, SINISTRA.y + SINISTRA.h - 18, AIUTO[foglio_ == tasti ? 1 : foglio_ == mod ? 2 : 0], grigio);
    testo(t, piccolo_, DX1, DESTRA.y + DESTRA.h - 18, "Tab: foglio    F10, Esc: chiude", grigio, Allinea::destra);
}

// ---------------------------------------------------------------- la pausa

const std::array<FoglioPausa::Riga, 9> FoglioPausa::VOCI{{
    {"Si riprende", "", Fa::riprendi},
    {"Impostazioni", "F10", Fa::impostazioni},
    {"Joystick e gamepad", "F2", Fa::leve},
    {"Enciclopedia", "F1", Fa::enciclopedia},
    {"Albo del fronte", "F4", Fa::albo},
    {"Il rapporto fin qui", "Invio, in volo", Fa::rapporto},
    {"Da capo", "", Fa::da_capo},
    {"Si lascia il volo", "e non conta", Fa::ordini},
    {"Si chiude il gioco", "", Fa::esci},
}};
namespace { constexpr Rettangolo PAUSA{330, 116, 300, 306}; }

FoglioPausa::FoglioPausa(const Tela& s, const std::string& v, bool r)
    : sotto_(s), volo_(v), ricomincia_(r), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")) {
    for (int y = 0; y < ALTEZZA_TELA; ++y) for (int x = 0; x < LARGHEZZA_TELA; ++x) if (retino(x, y) < 0.34) sotto_.pixel(x, y, NERO.in(0));      // la luce si abbassa, e si vede ancora dov'eravamo
    foglio_bianco(sotto_, PAUSA, 0.92, 660);
    testo(sotto_, titolo_, PAUSA.x + PAUSA.w / 2, PAUSA.y + 18, "PAUSA", ink, Allinea::centro);
    testo(sotto_, piccolo_, PAUSA.x + PAUSA.w / 2, PAUSA.y + 46, taglia(piccolo_, volo_, PAUSA.w - 30), grigio, Allinea::centro);
    sotto_.linea_orizzontale(PAUSA.x + 20, PAUSA.x + PAUSA.w - 21, PAUSA.y + 60, NERO.in(2));
}
void FoglioPausa::muovi(int d) {
    const int n = static_cast<int>(VOCI.size());
    do quale_ = (quale_ + d + n) % n; while (!ricomincia_ && VOCI[S(quale_)].fa == Fa::da_capo);
    passo_ = true;
}
FoglioPausa::Fa FoglioPausa::clicca(int x, int y) {
    const int r = (y - PAUSA.y - 70) / 24;
    if (x < PAUSA.x || x >= PAUSA.x + PAUSA.w || y < PAUSA.y + 70 || r >= static_cast<int>(VOCI.size()) || (!ricomincia_ && VOCI[S(r)].fa == Fa::da_capo)) return Fa::niente;
    return quale_ = r, VOCI[S(r)].fa;
}
void FoglioPausa::avanza(double dt) {
    t_ += dt, suono_.t = t_, suono_.impulsi.clear();
    if (std::exchange(passo_, false)) {
        Impulso i;
        i.t = t_, i.specie = Specie::tasto, i.p = 0.3f, i.f = 300, i.seme = static_cast<std::uint64_t>(t_ * 6007) + 1, suono_.impulsi.push_back(i);
    }
}
void FoglioPausa::disegna(Tela& t) {
    t = sotto_;
    for (std::size_t k = 0; k < VOCI.size(); ++k) {
        const int y = PAUSA.y + 70 + 24 * static_cast<int>(k);
        const bool qui = static_cast<int>(k) == quale_, si = ricomincia_ || VOCI[k].fa != Fa::da_capo;
        if (qui) for (int q = y + 1; q < y + 23; ++q) for (int x = PAUSA.x + 14; x < PAUSA.x + PAUSA.w - 14; ++x) if (retino(x, q) < 0.40) t.pixel(x, q, OCRA.in(8));
        testo(t, medio_, PAUSA.x + 26, y + 7, VOCI[k].nome, !si ? CUOIO.in(5) : qui ? rosso : ink);
        testo(t, piccolo_, PAUSA.x + PAUSA.w - 26, y + 8, si ? VOCI[k].spiega : "qui non si può", grigio, Allinea::destra);
    }
}

}  // namespace kots
