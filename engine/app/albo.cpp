#include "albo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "grafica/rumore.hpp"
#include "nucleo/avieri.hpp"
#include "nucleo/bollettino.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/sortita.hpp"
#include "ritratti.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo LIBRO{12, 12, 574, 516}, MATRICOLA{598, 12, 350, 516}, FOTO{612, 26, 126, 150}, AFFISSO{26, 84, 542, 202};
constexpr int X0 = 28, X1 = 572, PRIMA = 116, PASSO_RIGA = 15, RIGHE = 25, MX0 = 612, MX1 = 934;
const char* const FOGLI_[]{"Piloti", "Classifica", "Reparti", "Cronaca", "Bollettini", "Comandi", "Bilancio"};
const char* const PARTI[]{"tutti", "italiani", "britannici", "austro-ungarici", "tedeschi"};
const char* const STATI[]{"tutti", "in forza", "perduti", "assi"};
const char* const MESI[]{"nov", "dic", "gen", "feb", "mar", "apr", "mag", "giu", "lug", "ago", "set", "ott", "nov"};

void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string f(const char* s, double a = 0, double b = 0, double c = 0, double d = 0) {
    char r[240];
    std::snprintf(r, sizeof r, s, a, b, c, d);
    return r;
}
std::string data_breve(int g) {
    const Data d = data_di(g);
    return f("%.0f.%.0f.%02.0f", d.giorno, d.mese, d.anno % 100);
}
std::string ora_scritta(double h) { return f("%02.0f.%02.0f", std::floor(h), std::floor((h - std::floor(h)) * 60)); }
std::string migliaia(int n) { return n < 10000 ? std::to_string(n) : std::to_string(n / 1000) + "." + f("%03.0f", n % 1000); }
bool perduto(Stato s) { return s == Stato::caduto || s == Stato::prigioniero || s == Stato::disperso; }
bool in_forza(Stato s) { return s == Stato::attivo || s == Stato::licenza || s == Stato::ferito; }
std::uint8_t tinta(Stato s) { return perduto(s) ? ROSSO.in(3) : s == Stato::ferito ? OCRA.in(2) : s == Stato::attivo ? VERDE.in(1) : CUOIO.in(2); }

void bandierina(Tela& t, int x, int y, Bandiera b) {       // 9 × 7: tricolore, coccarda britannica, croce
    for (int j = 0; j < 7; ++j)
        for (int i = 0; i < 9; ++i) {
            const double r = std::hypot(i - 4, j - 3);
            std::uint8_t c = 0;
            if (b == Bandiera::italiana) c = i < 3 ? VERDE.in(4) : i < 6 ? BIANCO.in(6) : ROSSO.in(4);
            else if (b == Bandiera::britannica) { if (r > 3.7) continue; c = r > 2.4 ? CIELO.in(1) : r > 1.1 ? BIANCO.in(6) : ROSSO.in(4); }
            else if (b == Bandiera::tedesca) c = j < 2 ? NERO.in(0) : j < 5 ? BIANCO.in(6) : ROSSO.in(4);      // nero, bianco, rosso
            else c = (i == 4 || j == 3 || ((j == 0 || j == 6) && std::abs(i - 4) < 2) || ((i == 0 || i == 8) && std::abs(j - 3) < 2)) ? NERO.in(0) : BIANCO.in(6);
            t.pixel(x + i, y + j, c);
        }
}
// Che cos'è successo, in nove pixel
void segno(Tela& t, int x, int y, Notizia::Che c, std::uint8_t col) {
    using C = Notizia::Che;
    switch (c) {
        case C::abbattuto: case C::morto: t.linea(x, y, x + 6, y + 6, col), t.linea(x, y + 6, x + 6, y, col), t.linea(x + 1, y, x + 6, y + 5, col), t.linea(x + 1, y + 6, x + 6, y + 1, col); break;
        case C::costretto: case C::preso: case C::incidente: t.linea_verticale(x + 3, y, y + 5, col), t.linea(x, y + 3, x + 3, y + 6, col), t.linea(x + 6, y + 3, x + 3, y + 6, col); break;
        case C::pallone: for (int j = 0; j < 7; ++j) for (int i = 0; i < 7; ++i) if (std::hypot(i - 3, (j - 2.4) * 1.2) < 3.3) t.pixel(x + i, y + j, col); t.pixel(x + 3, y + 6, col); break;
        case C::contraerea: case C::bombe: for (int k = 0; k < 8; ++k) t.linea(x + 3, y + 3, x + 3 + static_cast<int>(std::lround(3 * std::cos(k * PI / 4))), y + 3 + static_cast<int>(std::lround(3 * std::sin(k * PI / 4))), col); break;
        case C::medaglia: case C::promosso: case C::classifica: t.rettangolo_pieno(x + 2, y, 3, 3, ROSSO.in(3)), t.rettangolo_pieno(x + 1, y + 3, 5, 4, OCRA.in(6)), t.cornice(x + 1, y + 3, 5, 4, OCRA.in(2)); break;
        case C::ferito: t.rettangolo_pieno(x + 2, y, 3, 7, col), t.rettangolo_pieno(x, y + 2, 7, 3, col); break;
        case C::comando: case C::arrivo: t.linea_orizzontale(x, x + 6, y + 1, col), t.linea_orizzontale(x, x + 6, y + 3, col), t.linea_orizzontale(x, x + 6, y + 5, col); break;
        case C::batteria: t.linea(x + 1, y + 4, x + 6, y, col), t.linea(x + 1, y + 5, x + 6, y + 1, col), t.linea(x + 3, y + 4, x, y + 6, col), t.rettangolo_pieno(x + 3, y + 4, 3, 3, col), t.pixel(x + 4, y + 5, BIANCO.in(6)); break;      // un pezzo sulla sua ruota
        case C::deposito: for (int k = 0; k < 3; ++k) t.linea_verticale(x + 3 * k, y + 2, y + 6, col), t.pixel(x + 3 * k, y, col), t.pixel(x + 3 * k, y + 1, col), t.linea_verticale(std::min(x + 6, x + 3 * k + 1), y + 2, y + 6, col); break;     // tre granate in piedi
        case C::linea: t.linea_verticale(x + 1, y, y + 6, col), t.rettangolo_pieno(x + 2, y, 5, 4, col), t.pixel(x + 6, y + 1, BIANCO.in(6)), t.pixel(x + 6, y + 2, BIANCO.in(6)); break;      // una bandiera piantata
        case C::ponte: t.linea_orizzontale(x, x + 2, y + 2, col), t.linea_orizzontale(x + 5, x + 6, y + 2, col), t.linea_verticale(x + 1, y + 2, y + 5, col), t.linea_verticale(x + 6, y + 2, y + 5, col), t.pixel(x + 3, y + 3, col), t.pixel(x + 4, y + 4, col), t.linea_orizzontale(x, x + 6, y + 6, col); break;      // una campata in acqua
        default: t.linea(x, y + 5, x + 6, y + 1, col), t.linea(x, y + 1, x + 6, y + 5, col); break;
    }
}
std::vector<int> per_linea() {         // i settori, dalla foce ai monti
    const auto& s = Schieramento::piave().settori;
    std::vector<int> v;
    for (std::size_t i = 0; i < s.size(); ++i) v.push_back(static_cast<int>(i));
    std::sort(v.begin(), v.end(), [&](int a, int b) { return s[S(a)].da + s[S(a)].a < s[S(b)].da + s[S(b)].a; });
    return v;
}
int minuscola(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
std::string piana(const std::string& s) {      // per cercare: minuscolo, e senza accenti («šuica» si trova con «suica»)
    std::string r;
    for (char32_t c : decodifica_utf8(s)) {
        static const std::u32string DA = U"àáâäãèéêëìíîòóôöőùúûüűçčćđňńřšśťýžźłÀÁÄÈÉÍÓÖŐÚÜŰČĆĐŘŠŽŁ";
        static const std::string IN = "aaaaaeeeeiiiooooouuuuucccdnnrsstyzzlaaaeeiooouuuccdrszl";
        if (c < 128) r += static_cast<char>(minuscola(static_cast<int>(c)));
        else if (const auto k = DA.find(c); k != std::u32string::npos && k < IN.size()) r += IN[k];
    }
    return r;
}
}  // namespace

Albo::Albo(Fronte& fr, std::string diario)
    : f_(fr), diario_(std::move(diario)), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")),
      grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")),
      macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")) {
    legno(tavolo_), foglio_bianco(tavolo_, LIBRO, 0.88, 810), foglio_bianco(tavolo_, MATRICOLA, 0.92, 820);
    for (int s : {0, 1})               // i due fogli affissi: carta da manifesto, e carta di guerra, più grigia e ruvida
        for (int j = 0; j < AFFISSO.h; ++j) for (int i = 0; i < AFFISSO.w; ++i) {
            const int x = AFFISSO.x + 6 * s + i, y = AFFISSO.y + 212 * s + j;
            const double orlo = std::min({i, j, AFFISSO.w - 1 - i, AFFISSO.h - 1 - j}) == 0 ? 0.25 : 0, fibra = s ? 0.05 * trama(x / 3.0, y / 1.5, 77) : 0;
            affissi_.pixel(x, y, tono(TELA, (s ? 0.84 : 0.98) - 0.05 * trama(x / 11.0, y / 11.0, 51 + s) - fibra - orlo, x, y));
        }
    apri();
}

void Albo::apri() {
    const Schieramento& sc = Schieramento::piave();
    if (f_.giorno() < 0) f_.porta(giorno_di(1917, 11, 10), 12);
    somme_.assign(sc.reparti.size(), {}), elenco_.clear();
    for (const auto& p : f_.gente()) {
        if (p.reparto < 0 || p.stato == Stato::atteso) continue;
        Somma& s = somme_[S(p.reparto)];
        s.vinte += p.conto.riconosciute, s.forza += p.pilota && in_forza(p.stato), s.voli += p.pilota ? p.conto.voli : 0, s.persi += p.pilota ? p.conto.abbattuto : 0;
    }
    for (std::size_t i = 0; i < sc.reparti.size(); ++i) if (f_.conta(sc.reparti[i], f_.giorno()) || somme_[i].voli > 0) elenco_.push_back(static_cast<int>(i));
    if (std::find(elenco_.begin(), elenco_.end(), quale_) == elenco_.end() && !elenco_.empty()) quale_ = elenco_.front();
    giorno_ = f_.giorno(), notizia_ = 0, carta_di_ = -1, foto_.clear(), vita_ = 0;
    ordina(), giornata();
    if (!f_.persona(chi_) || f_.persona(chi_)->stato == Stato::atteso) {       // la prima volta si apre sul proprio foglio, se c'è
        const Persona *a = f_.persona(VOI_ALLEATI), *b = f_.persona(VOI_IMPERIALI);
        chi_ = a && a->stato != Stato::atteso ? a->id : b && b->stato != Stato::atteso ? b->id : lista_.empty() ? -1 : lista_.front()->id;
    }
    metti(riga());
}

void Albo::ordina() {
    const Schieramento& sc = Schieramento::piave();
    lista_.clear();
    const std::string q = piana(cerca_);
    for (const auto& p : f_.gente()) {
        if (p.stato == Stato::atteso || (parte_ && static_cast<int>(p.parte) != parte_ - 1)) continue;
        if ((stato_ == 1 && !in_forza(p.stato)) || (stato_ == 2 && !perduto(p.stato)) || (stato_ == 3 && p.vittorie() < 5)) continue;
        if (!q.empty() && piana(p.firma()).find(q) == std::string::npos && (p.reparto < 0 || piana(sc.reparti[S(p.reparto)].nome).find(q) == std::string::npos)) continue;
        lista_.push_back(&p);
    }
    auto prima = [&](const Persona* a, const Persona* b) {
        auto num = [&](int x, int y) { return x > y ? 1 : x < y ? -1 : 0; };
        auto tipo = [&](const Persona* p) { const int k = p->preferito(); return k < 0 ? std::string("~") : sc.tipi[S(k)].nome; };
        int c = 0;
        switch (per_) {
            case Colonna::nome: c = -piana(a->cognome()).compare(piana(b->cognome())); break;
            case Colonna::reparto: c = num(b->reparto, a->reparto); break;
            case Colonna::aereo: c = -tipo(a).compare(tipo(b)); break;
            case Colonna::scontri: c = num(a->conto.scontri, b->conto.scontri); break;
            case Colonna::voli: c = num(a->conto.voli, b->conto.voli); break;
            case Colonna::stato: c = num(static_cast<int>(b->stato), static_cast<int>(a->stato)); break;
            default: break;
        }
        if (c == 0) c = num(a->vittorie(), b->vittorie());
        if (c == 0) c = num(a->conto.minuti, b->conto.minuti);
        return c != 0 ? c > 0 : a->id < b->id;
    };
    std::sort(lista_.begin(), lista_.end(), prima);
    in_fila();
}

void Albo::in_fila() { piazze_ = kots::classifica::di(f_, gara_, parte_ - 1, solo_); }

void Albo::giornata() {
    del_giorno_.clear();
    for (const auto& n : f_.cronaca()) if (n.giorno == giorno_ && n.peso > 0) del_giorno_.push_back(&n);
    std::stable_sort(del_giorno_.begin(), del_giorno_.end(), [](const Notizia* a, const Notizia* b) { return a->ora < b->ora; });
    notizia_ = 0, cima_[cronaca] = 0, carta_di_ = foglio_ == cronaca ? -1 : carta_di_;
}

int Albo::righe() const { return foglio_ == primi ? static_cast<int>(piazze_.size()) : foglio_ == bollettini ? 0 : foglio_ == piloti ? static_cast<int>(lista_.size()) : foglio_ == reparti ? static_cast<int>(elenco_.size()) : foglio_ == cronaca ? static_cast<int>(del_giorno_.size()) : foglio_ == decisioni ? static_cast<int>(per_linea().size()) : 0; }

int Albo::riga() const {
    if (foglio_ == primi) for (std::size_t i = 0; i < piazze_.size(); ++i) if (piazze_[i].chi->id == chi_) return static_cast<int>(i);
    if (foglio_ == piloti) for (std::size_t i = 0; i < lista_.size(); ++i) if (lista_[i]->id == chi_) return static_cast<int>(i);
    if (foglio_ == reparti) for (std::size_t i = 0; i < elenco_.size(); ++i) if (elenco_[i] == quale_) return static_cast<int>(i);
    return foglio_ == cronaca ? notizia_ : foglio_ == decisioni ? settore_ : 0;
}

void Albo::metti(int r) {
    const int n = righe();
    if (n == 0) return;
    r = std::clamp(r, 0, n - 1);
    int& c = cima_[foglio_];
    c = std::clamp(std::clamp(c, r - RIGHE + 1, r), 0, std::max(0, n - RIGHE));
    if (foglio_ == primi) chi_ = piazze_[S(r)].chi->id, vita_ = 0;
    else if (foglio_ == piloti) { if (chi_ != lista_[S(r)]->id) chi_ = lista_[S(r)]->id, vita_ = 0, fermo_ = 0; }
    else if (foglio_ == reparti) { if (quale_ != elenco_[S(r)]) quale_ = elenco_[S(r)], carta_di_ = -1; }
    else if (foglio_ == cronaca) notizia_ = r;
    else if (foglio_ == decisioni) { if (settore_ != r) settore_ = r, carta_di_ = -1; }
}

void Albo::vai(Foglio k) {
    if (k == bollettini && giorno_ == f_.giorno() && giorno_ > giorno_di(1917, 11, 10)) --giorno_, giornata();      // quello di oggi esce domani
    foglio_ = k, carta_di_ = -1, metti(riga()), rumore(Specie::tasto, 0.3, 240);
}
void Albo::mostra(int persona) {
    if (!f_.persona(persona)) return;
    chi_ = persona, vita_ = 0, fermo_ = 0;
    if (std::none_of(lista_.begin(), lista_.end(), [&](const Persona* p) { return p->id == persona; })) cerca_.clear(), parte_ = stato_ = 0, ordina();
    vai(piloti);
}

void Albo::rumore(Specie s, double p, double fr) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

bool Albo::premi(Tasto k) {
    using T = Tasto;
    const int r = riga();
    switch (k) {
        case T::su: metti(r - 1); break;
        case T::giu: metti(r + 1); break;
        case T::pagina_su: metti(r - RIGHE + 1); break;
        case T::pagina_giu: metti(r + RIGHE - 1); break;
        case T::capo: metti(0); break;
        case T::fine: metti(righe() - 1); break;
        case T::prima: case T::dopo: {
            const int d = k == T::prima ? -1 : 1;
            if (foglio_ == piloti) per_ = static_cast<Colonna>((static_cast<int>(per_) + d + 7) % 7), ordina(), cima_[piloti] = 0, metti(riga());
            else if (foglio_ == primi) gara_ = static_cast<Gara>((static_cast<int>(gara_) + d + static_cast<int>(Gara::QUANTE)) % static_cast<int>(Gara::QUANTE)), in_fila(), cima_[primi] = 0, metti(riga());
            else if (foglio_ == cronaca || foglio_ == bollettini) giorno_ = std::clamp(giorno_ + d, giorno_di(1917, 11, 10), f_.giorno()), giornata();
            else if (foglio_ == decisioni) di_la_ = !di_la_, carta_di_ = -1;
            break;
        }
        case T::foglio: return vai(static_cast<Foglio>((foglio_ + 1) % FOGLI)), true;
        case T::foglio_prima: return vai(static_cast<Foglio>((foglio_ + FOGLI - 1) % FOGLI)), true;
        case T::parte: parte_ = (parte_ + 1) % (BANDIERE + 1), ordina(), cima_[piloti] = cima_[primi] = 0; if (foglio_ != piloti && foglio_ != primi) vai(piloti); metti(riga()); break;
        case T::stato: if (foglio_ == primi) { solo_ = !solo_, in_fila(), cima_[primi] = 0, metti(riga()); break; }
            stato_ = (stato_ + 1) % 4, ordina(), cima_[piloti] = 0; if (foglio_ != piloti) vai(piloti); metti(riga()); break;
        case T::cancella: {
            while (!cerca_.empty() && (static_cast<unsigned char>(cerca_.back()) & 0xC0) == 0x80) cerca_.pop_back();
            if (!cerca_.empty()) cerca_.pop_back();
            ordina(), cima_[piloti] = 0, metti(riga());
            break;
        }
        case T::apri:
            if (foglio_ == primi) mostra(chi_);
            else if (foglio_ == cronaca && !del_giorno_.empty() && del_giorno_[S(notizia_)]->chi >= 0) mostra(del_giorno_[S(notizia_)]->chi);
            else if (foglio_ == reparti) parte_ = stato_ = 0, cerca_ = Schieramento::piave().reparti[S(quale_)].nome, ordina(), chi_ = lista_.empty() ? chi_ : lista_.front()->id, vai(piloti);
            else if (const Persona* p = f_.persona(chi_); foglio_ == piloti && p && p->reparto >= 0) quale_ = p->reparto, vai(reparti);
            return true;
        case T::destino:
            if (!si_sceglie) return true;
            f_.destino(diario_, !f_.storico), f_.porta(f_.giorno(), f_.ora()), apri();
            break;
        case T::esci:
            if (cerca_.empty()) return false;
            cerca_.clear(), ordina(), metti(riga());
            break;
    }
    rumore(Specie::tasto, 0.25, 320);
    return true;
}

void Albo::scrivi(const std::string& s) {
    if (foglio_ != piloti) vai(piloti);
    if (cerca_.size() > 24) return;
    cerca_ += s, ordina(), cima_[piloti] = 0;
    if (!lista_.empty() && std::none_of(lista_.begin(), lista_.end(), [&](const Persona* p) { return p->id == chi_; })) metti(0);
    rumore(Specie::tasto, 0.3, 300);
}

void Albo::clicca(int x, int y) {
    for (const auto& z : std::vector<Zona>(zone_)) {
        if (x < z.r.x || y < z.r.y || x >= z.r.x + z.r.w || y >= z.r.y + z.r.h) continue;
        switch (z.che) {
            case 0: if (riga() == z.id && foglio_ != piloti) premi(Tasto::apri); else metti(z.id), rumore(Specie::tasto, 0.25, 320); break;
            case 1: vai(static_cast<Foglio>(z.id)); break;
            case 2: per_ = static_cast<Colonna>(z.id), ordina(), cima_[piloti] = 0, metti(riga()), rumore(Specie::tasto, 0.25, 320); break;
            case 10: gara_ = static_cast<Gara>(z.id), in_fila(), cima_[primi] = 0, metti(riga()), rumore(Specie::tasto, 0.25, 320); break;
            case 11: premi(Tasto::stato); break;
            case 3: parte_ = z.id, ordina(), cima_[piloti] = cima_[primi] = 0, metti(riga()), rumore(Specie::tasto, 0.25, 320); break;
            case 4: stato_ = z.id, ordina(), cima_[piloti] = 0, metti(riga()), rumore(Specie::tasto, 0.25, 320); break;
            case 5: mostra(z.id); break;
            case 6: quale_ = z.id, vai(reparti); break;
            case 7: premi(z.id < 0 ? Tasto::prima : Tasto::dopo); break;
            case 8: premi(Tasto::destino); break;
            case 9: di_la_ = z.id == 1, carta_di_ = -1, rumore(Specie::tasto, 0.25, 320); break;
            default: break;
        }
        return;
    }
}

void Albo::rotella(int x, int, double d) {
    const int k = d > 0 ? -3 : 3;
    if (x >= MATRICOLA.x && foglio_ == piloti) vita_ = std::max(0, vita_ + (d > 0 ? 2 : -2));
    else cima_[foglio_] = std::clamp(cima_[foglio_] + k, 0, std::max(0, righe() - RIGHE));
}

void Albo::avanza(double dt) {
    t_ += dt, fermo_ += dt;
    suono_ = {}, suono_.t = t_;
    suono_.impulsi.swap(rumori_), rumori_.clear();
    if (foglio_ == piloti && fermo_ > 0.22 && !foto_.contains(chi_)) if (const Persona* p = f_.persona(chi_)) ritratto(*p);
}

void Albo::ritratto(const Persona& p) {
    if (foto_.size() > 60) foto_.clear();
    foto_.emplace(p.id, kots::ritratto(p, f_.giorno(), FOTO.w - 12, FOTO.h - 12, pal_, modelli_));
}

// ---------------------------------------------------------------- si disegna

void Albo::bottone(Tela& t, int& x, int y, const std::string& s, bool acceso, int che, int id) {
    const int w = piccolo_.misura(s) + 10;
    if (acceso) t.rettangolo_pieno(x, y - 3, w, 13, OCRA.in(8));
    t.cornice(x, y - 3, w, 13, acceso ? ROSSO.in(3) : TERRA.in(6));
    testo(t, piccolo_, x + 5, y, s, acceso ? ROSSO.in(2) : CUOIO.in(1)), zone_.push_back({{x, y - 3, w, 13}, che, id}), x += w + 3;
}

void Albo::colonna(Tela& t, int x, int y, const std::string& s, Colonna c, Allinea a) {
    const int w = piccolo_.misura(s), sx = a == Allinea::destra ? x - w : x;
    testo(t, piccolo_, sx, y, s, per_ == c ? ROSSO.in(2) : CUOIO.in(2));
    if (per_ == c) for (int k = 0; k < 3; ++k) t.linea_orizzontale(sx + w / 2 - 2 + k, sx + w / 2 + 2 - k, y + 9 + k, ROSSO.in(3));
    zone_.push_back({{sx - 3, y - 3, w + 6, 14}, 2, static_cast<int>(c)});
}

void Albo::linguette(Tela& t) {
    testo(t, titolo_, X0, 22, "ALBO", NERO.in(1));
    testo(t, medio_, X1 + 4, 23, data_breve(f_.giorno()), CIELO.in(1), Allinea::destra);
    testo(t, piccolo_, X1 + 4, 36, "ore " + ora_scritta(f_.ora() + legale(f_.giorno()) >= 24 ? 23.99 : f_.ora() + legale(f_.giorno())), CIELO.in(1), Allinea::destra);
    for (int i = 0, x = X0 + 78, w = 0; i < FOGLI; x += w + 2, ++i) {
        w = medio_.misura(FOGLI_[i]) + 11;
        const int su = foglio_ == i ? 22 : 25;
        for (int y = su; y < 46; ++y)
            for (int q = x; q < x + w; ++q) {
                const int o = std::min(q - x, x + w - 1 - q);
                if (y - su + o < 3) continue;
                t.pixel(q, y, y - su + o == 3 || o == 0 || y == su ? CUOIO.in(1) : tono(TELA, foglio_ == i ? 0.95 : 0.68, q, y));
            }
        testo(t, medio_, x + w / 2, su + 8, FOGLI_[i], foglio_ == i ? ROSSO.in(2) : CUOIO.in(1), Allinea::centro), zone_.push_back({{x, su, w, 46 - su}, 1, i});
    }
    t.linea_orizzontale(X0 - 6, X1 + 4, 46, CUOIO.in(1)), t.linea_orizzontale(X0 - 6, X1 + 4, 48, CUOIO.in(1));
}

void Albo::pagina_piloti(Tela& t) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    int x = X0;
    for (int i = 0; i <= BANDIERE; ++i) bottone(t, x, 60, PARTI[i], parte_ == i, 3, i);
    x += 12;
    for (int i = 0; i < 4; ++i) bottone(t, x, 60, STATI[i], stato_ == i, 4, i);
    testo(t, piccolo_, X0, 80, "cerca", grigio), t.linea_orizzontale(X0 + 30, X0 + 236, 90, TERRA.in(5));
    testo(t, macchina_, X0 + 34, 78, cerca_ + (std::fmod(t_, 0.8) < 0.4 ? "_" : ""), CIELO.in(1));
    testo(t, piccolo_, X1, 80, std::to_string(lista_.size()) + (lista_.size() == 1 ? " persona" : " persone"), grigio, Allinea::destra);
    using A = Allinea;
    constexpr int Y = 98;
    colonna(t, 66, Y, "nome", Colonna::nome, A::sinistra), colonna(t, 262, Y, "reparto", Colonna::reparto, A::sinistra), colonna(t, 344, Y, "aereo", Colonna::aereo, A::sinistra);
    colonna(t, 446, Y, "vittorie", Colonna::vittorie, A::destra), colonna(t, 484, Y, "scontri", Colonna::scontri, A::destra), colonna(t, 510, Y, "voli", Colonna::voli, A::destra), colonna(t, 518, Y, "stato", Colonna::stato, A::sinistra);
    if (lista_.empty()) testo(t, macchina_, 66, PRIMA + 6, "nessuno con questo nome", grigio);
    for (int i = 0; i < RIGHE && cima_[piloti] + i < static_cast<int>(lista_.size()); ++i) {
        const int k = cima_[piloti] + i, y = PRIMA + i * PASSO_RIGA;
        const Persona& p = *lista_[S(k)];
        const bool qui = p.id == chi_, voi = p.id == VOI_ALLEATI || p.id == VOI_IMPERIALI;
        if (qui) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA - 1, OCRA.in(8));
        const std::uint8_t c = voi ? ROSSO.in(2) : in_forza(p.stato) ? ink : grigio;
        testo(t, piccolo_, 47, y + 2, std::to_string(k + 1), grigio, A::destra), bandierina(t, 52, y + 1, p.parte);
        testo(t, macchina_, 66, y, taglia(macchina_, p.nome, 192), c);
        if (p.reparto >= 0) testo(t, piccolo_, 262, y + 2, taglia(piccolo_, sc.reparti[S(p.reparto)].nome, 80), c);
        if (const int a = p.preferito(); a >= 0) testo(t, piccolo_, 344, y + 2, taglia(piccolo_, sc.tipi[S(a)].nome, 76), c);
        testo(t, macchina_, 442, y, std::to_string(p.vittorie()), p.vittorie() >= 5 ? ROSSO.in(2) : c, A::destra);
        testo(t, piccolo_, 484, y + 2, std::to_string(p.conto.scontri), c, A::destra), testo(t, piccolo_, 510, y + 2, std::to_string(p.conto.voli), c, A::destra);
        testo(t, piccolo_, 518, y + 2, nome_di(p.stato), tinta(p.stato));
        zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA}, 0, k});
    }
}

void Albo::pagina_reparti(Tela& t) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    const auto T = f_.totali();
    testo(t, medio_, X0, 62, f("%.0f reparti sul fronte, dal mare all'altopiano", static_cast<double>(elenco_.size())), ink);
    testo(t, piccolo_, X0, 80, f("voli dal 10 novembre 1917: %.0f", T.voli[0] + T.voli[1] + T.voli[2] + T.voli[3]), grigio);
    struct Testa { int x; const char* s; A a; };
    for (const auto& q : {Testa{66, "reparto", A::sinistra}, Testa{180, "lavoro", A::sinistra}, Testa{276, "campo", A::sinistra}, Testa{372, "aereo", A::sinistra}, Testa{486, "piloti", A::destra}, Testa{516, "voli", A::destra}, Testa{544, "vinte", A::destra}, Testa{572, "persi", A::destra}})
        testo(t, piccolo_, q.x, 98, q.s, grigio, q.a);
    for (int i = 0; i < RIGHE && cima_[reparti] + i < static_cast<int>(elenco_.size()); ++i) {
        const int k = cima_[reparti] + i, y = PRIMA + i * PASSO_RIGA, r = elenco_[S(k)];
        const Reparto& q = sc.reparti[S(r)];
        if (r == quale_) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA - 1, OCRA.in(8));
        const bool c_e = f_.conta(q, f_.giorno());
        const std::uint8_t c = c_e ? ink : grigio;
        bandierina(t, 52, y + 1, q.parte), testo(t, medio_, 66, y, q.nome, c), testo(t, piccolo_, 180, y + 2, taglia(piccolo_, nome_di(q.lavoro), 92), c);
        testo(t, piccolo_, 276, y + 2, c_e && q.campo(f_.giorno()) >= 0 ? taglia(piccolo_, sc.luoghi[S(q.campo(f_.giorno()))].nome, 92) : "partito", c);
        if (const int a = q.tipo(f_.giorno()); a >= 0) testo(t, piccolo_, 372, y + 2, taglia(piccolo_, sc.tipi[S(a)].nome, 90), c);
        const Somma& s = somme_[S(r)];
        testo(t, piccolo_, 486, y + 2, std::to_string(s.forza), c, A::destra), testo(t, piccolo_, 516, y + 2, std::to_string(s.voli), c, A::destra), testo(t, macchina_, 544, y, std::to_string(s.vinte), s.vinte ? ROSSO.in(2) : c, A::destra);
        testo(t, piccolo_, 572, y + 2, std::to_string(s.persi), c, A::destra), zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA}, 0, k});
    }
}

void Albo::pagina_cronaca(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    int x = X0;
    bottone(t, x, 64, "<", false, 7, -1), testo(t, grande_, x + 6, 60, data_scritta(giorno_), ink), x += grande_.misura(data_scritta(giorno_)) + 14, bottone(t, x, 64, ">", false, 7, 1);
    const auto& b = f_.bollettino(giorno_);
    testo(t, piccolo_, X1, 58, f("voli %.0f, scontri %.0f, bombe %.0f kg", b.voli, b.scontri, b.bombe), grigio, Allinea::destra);
    testo(t, piccolo_, X1, 70, f("perduti: alleati %.0f, imperiali %.0f; palloni in fiamme %.0f", b.alleati_giu, b.imperiali_giu, b.palloni), grigio, Allinea::destra);
    const Meteo m = Clima::piave().alle(giorno_, 12);
    testo(t, piccolo_, X0, 82, "a mezzogiorno: " + m.nome, grigio);
    testo(t, piccolo_, X0, 98, "ora", grigio), testo(t, piccolo_, 86, 98, "che cosa si è saputo", grigio);
    if (del_giorno_.empty()) testo(t, macchina_, 86, PRIMA, "Nessun avvenimento notevole.", grigio);
    for (int i = 0; i < RIGHE && cima_[cronaca] + i < static_cast<int>(del_giorno_.size()); ++i) {
        const int k = cima_[cronaca] + i, y = PRIMA + i * PASSO_RIGA;
        const Notizia& n = *del_giorno_[S(k)];
        if (k == notizia_) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA - 1, OCRA.in(8));
        const std::uint8_t c = n.nostro ? ROSSO.in(2) : n.peso >= 2 ? ink : CUOIO.in(1);
        testo(t, macchina_, X0, y, ora_scritta(n.ora + legale(n.giorno)), CIELO.in(1)), segno(t, 70, y + 1, n.che, n.che == Notizia::Che::scontro ? grigio : ROSSO.in(3));
        testo(t, piccolo_, 86, y + 2, taglia(piccolo_, n.testo, X1 - 86), c), zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA}, 0, k});
    }
}

const Disegno* Albo::comando(int posto) const {
    const auto v = per_linea();
    return posto >= 0 && S(posto) < v.size() ? comandi::di(f_.terra().comandi, !di_la_, v[S(posto)]) : nullptr;
}

// Che cosa vuole ogni comando, settore per settore, dalla foce ai monti; e quello che sa, che è molto meno di quello che c'è
void Albo::pagina_comandi(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const Schieramento& sc = Schieramento::piave();
    int x = X0;
    bottone(t, x, 62, "comandi alleati", !di_la_, 9, 0), bottone(t, x, 62, "comandi austro-ungarici", di_la_, 9, 1);
    testo(t, piccolo_, X1, 62, "ogni mattina si decide con quello che si sa", grigio, Allinea::destra);
    const auto v = per_linea();
    constexpr int ALTO = 84;
    for (int i = 0; i < static_cast<int>(v.size()); ++i) {
        const Disegno* d = comando(i);
        if (!d) continue;
        const int y = 82 + i * ALTO;
        if (i == settore_) t.rettangolo_pieno(X0 - 6, y, X1 - X0 + 11, ALTO - 5, OCRA.in(8));
        t.cornice(X0 - 6, y, X1 - X0 + 11, ALTO - 5, i == settore_ ? ROSSO.in(3) : TERRA.in(6)), zone_.push_back({{X0 - 6, y, X1 - X0 + 11, ALTO - 5}, 0, i});
        std::string dove = comandi::sul(sc.settori[S(d->settore)].nome);
        dove[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(dove[0])));
        testo(t, grande_, X0 + 2, y + 4, dove, ink), testo(t, stampo_, X1 - 4, y + 4, maiuscole(nome_di(d->che)), ROSSO.in(2), Allinea::destra);
        testo(t, piccolo_, X1 - 4, y + 22, d->dal == f_.giorno() ? "da stamattina" : f(f_.giorno() - d->dal == 1 ? "da ieri" : "da %.0f giorni", f_.giorno() - d->dal), grigio, Allinea::destra);
        int ry = y + 23;
        for (const auto& r : a_capo(medio_, d->perche, X1 - X0 - 100)) if (ry < y + 48) testo(t, medio_, X0 + 2, ry, r, ink), ry += 12;
        // tre misure: quanto si è guardato, quante granate restano, quanto si teme
        const std::pair<const char*, double> barre[]{{"lastre fresche", d->visto}, {"granate", d->granate}, {"voci di attacco", d->allarme}};
        for (int k = 0; k < 3; ++k) {
            const int bx = X0 + 2 + 118 * k, w = 104;
            testo(t, piccolo_, bx, y + 53, barre[k].first, grigio), testo(t, piccolo_, bx + w, y + 53, f("%.0f%%", 100 * std::clamp(barre[k].second, 0.0, 1.0)), ink, Allinea::destra);
            for (int j = 0; j < 6; ++j) for (int q = 0; q < w; ++q) t.pixel(bx + q, y + 65 + j, q < w * std::clamp(barre[k].second, 0.0, 1.0) ? tono(k == 0 ? CIELO : k == 1 ? VERDE : ROSSO, 0.50 - 0.04 * j, bx + q, y + j) : tono(TELA, 0.72, q, j));
            t.cornice(bx - 1, y + 64, w + 2, 8, grigio);
        }
        testo(t, piccolo_, X1 - 4, y + 48, f("nemici sulla carta: %.0f batterie, %.0f depositi", d->batterie, d->depositi), ink, Allinea::destra);
        testo(t, piccolo_, X1 - 4, y + 59, f("propri pezzi fuori uso: %.0f", d->fuori), ink, Allinea::destra);
        testo(t, piccolo_, X1 - 4, y + 69, f("equipaggi persi in sette giorni: %.0f", d->persi), ink, Allinea::destra);
    }
}

// La carta di quel comando: quando ha fotografato l'ultima volta ogni tratto, che cosa ha segnato, dove manda i suoi
void Albo::scheda_comando(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const Schieramento& sc = Schieramento::piave();
    const Disegno* d = comando(settore_);
    if (!d) return;
    const auto& s = sc.settori[S(d->settore)];
    const double a = std::min(s.da, s.a), b = std::max(s.da, s.a), lato = di_la_ ? -1 : 1;
    const Linea& li = f_.linea();
    const Teatro& te = Teatro::piave();
    const V3 A = li.punto(a, 0), B = li.punto(b, 0);
    V3 C = (A + B) * 0.5 + (li.punto(0.5 * (a + b), 2500 * lato) - li.punto(0.5 * (a + b), 0));
    C.x = std::clamp(C.x, te.ovest + 9000, te.est - 9000), C.y = std::clamp(C.y, te.sud + 9000, te.nord - 9000);
    const Rettangolo r{MX0, 26, MX1 - MX0, 300};
    stendi_carta(t, r, 4000 + settore_ * 2 + di_la_, C.x, C.y, std::clamp(std::max(std::abs(A.x - B.x) / (r.w - 70.0), std::abs(A.y - B.y) / (r.h - 90.0)), 62.0, 170.0));
    auto a_schermo = [&](V3 p) { return std::pair{static_cast<int>(vista_.x(p.x)), static_cast<int>(vista_.y(p.y))}; };
    auto dentro = [&](V3 p, int m) { const auto [x, y] = a_schermo(p); return vista_.dentro(x, y, m); };
    // le strisce, di là dalla linea: azzurre se le lastre sono fresche, via via più rosse
    const auto& foto = f_.terra().foto[di_la_ ? 1 : 0];
    for (int k = 0; k < comandi::STRISCE && !foto.empty(); ++k) {
        const double m = comandi::metro_della(k), passo = comandi::metro_della(1) - comandi::metro_della(0), eta = std::max(0.0, f_.giorno() + f_.ora() / 24 - foto[S(k)] / 24);
        if (m < a || m > b) continue;
        const Rampa ra = eta < 3 ? CIELO : eta < 7 ? OCRA : ROSSO;
        for (int j = 0; j < 60; ++j) {
            const V3 p = li.punto(m + passo * (j / 60.0 - 0.5) * 0.9, 1500 * lato);
            const auto [x, y] = a_schermo(p);
            for (int q = -1; q <= 1; ++q) for (int w = -1; w <= 1; ++w) if (vista_.dentro(x + q, y + w)) t.pixel(x + q, y + w, ra.in(q + w == 0 ? 4 : 3));
        }
        if (const V3 p = li.punto(m, 2600 * lato); dentro(p, 10)) { const auto [x, y] = a_schermo(p); testo(t, piccolo_, x, y - 4, eta < 1 ? "oggi" : f("%.0f g", eta), ra.in(2), Allinea::centro); }
    }
    // quello che è segnato sulla carta
    for (const auto& p : f_.terra().v) {
        if (p.nostra != di_la_ || p.nota < 0.5 || p.settore != d->settore || !dentro(p.p, 6)) continue;
        const auto [x, y] = a_schermo(p.p);
        const bool voluta = p.chi == d->batteria || p.chi == d->deposito;
        segno(t, x - 3, y - 3, p.deposito ? Notizia::Che::deposito : Notizia::Che::batteria, voluta ? ROSSO.in(2) : ink);
        if (voluta) for (int k = 0; k < 40; ++k) if (const int px = x + static_cast<int>(std::lround(8 * std::cos(k * PI / 20))), py = y + static_cast<int>(std::lround(8 * std::sin(k * PI / 20))); vista_.dentro(px, py)) t.pixel(px, py, ROSSO.in(3)), t.pixel(px, py + 1, ROSSO.in(3));
    }
    int y = r.y + r.h + 8;
    testo(t, piccolo_, MX0, y, "Lungo la linea: da quanti giorni non si fotografa. Cerchiati, i bersagli scelti.", grigio), y += 14;
    // chi lavora oggi per questo comando
    int fa[9]{};
    std::vector<const Uscita*> sue;
    for (const auto& u : f_.oggi()) {
        if (u.annullata || alleata(sc.reparti[S(u.reparto)].parte) == di_la_ || comandi::settore_di(comandi::metro_di(u.meta)) != d->settore) continue;
        ++fa[static_cast<int>(u.che)];
        if (u.che != Impiego::pattuglia && u.che != Impiego::allarme && u.che != Impiego::scorta) sue.push_back(&u);
    }
    testo(t, medio_, MX0, y, "Oggi, in questo settore", ink), y += 14;
    testo(t, piccolo_, MX0, y, f("lastre %.0f, tiro %.0f, ", fa[2], fa[3]) + f("attacchi %.0f, bombardamenti %.0f, ", fa[4], fa[5]) + f("caccia %.0f, scorte %.0f", fa[0] + fa[7], fa[1]), grigio), y += 13;
    t.linea_orizzontale(MX0, MX1, y - 2, TERRA.in(5));
    std::sort(sue.begin(), sue.end(), [](const Uscita* p, const Uscita* q) { return p->parte < q->parte; });
    for (std::size_t i = 0; i < sue.size() && y < 506; ++i, y += 11) {
        const Uscita& u = *sue[i];
        const bool scelto = (d->batteria && norma(u.meta - d->batteria_p) < 5) || (d->deposito && norma(u.meta - d->deposito_p) < 5);
        testo(t, piccolo_, MX0, y, ora_scritta(u.parte + legale(f_.giorno())), CIELO.in(1));
        testo(t, piccolo_, MX0 + 34, y, taglia(piccolo_, sc.reparti[S(u.reparto)].nome + ": " + nome_di(u.che) + ", " + u.luogo, MX1 - MX0 - 34), scelto ? ROSSO.in(2) : ink);
    }
}

void Albo::pagina_bilancio(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    const auto T = f_.totali();
    static const char* const TESTE[]{"voli", "scontri", "aerei perduti", "caduti", "vittorie", "incidenti"};
    int y = 62;
    testo(t, medio_, X0, y, "Dal 10 novembre 1917", ink);
    for (int k = 0; k < 6; ++k) testo(t, piccolo_, 216 + 71 * k, y + 2, TESTE[k], grigio, A::destra);
    y += 16;
    for (int b = 0; b < BANDIERE; ++b, y += 16) {
        const auto B = static_cast<Bandiera>(b);
        const int v[]{T.voli[b], T.scontri[b], T.persi[b], T.morti[b], T.riconosciute[b], T.incidenti[b]};
        bandierina(t, X0, y + 1, B), testo(t, macchina_, X0 + 16, y, std::string(PARTI[b + 1]), ink);
        for (int k = 0; k < 6; ++k) testo(t, macchina_, 216 + 71 * k, y, migliaia(v[k]), k == 2 || k == 3 ? ROSSO.in(2) : ink, A::destra);
        t.linea_orizzontale(X0, X1, y + 13, TERRA.in(7));
    }
    // ogni settimana: chi ha perduto quanto, e quanto si è volato
    struct Settimana { int a = 0, i = 0, voli = 0, palloni = 0; double bombe = 0; };
    const int inizio = giorno_di(1917, 11, 10), n = 52;
    std::vector<Settimana> s(static_cast<std::size_t>(n));
    int piu = 6, tanti = 100;
    for (int g = inizio; g <= f_.giorno(); ++g) {
        const auto& b = f_.bollettino(g);
        Settimana& w = s[S(std::clamp((g - inizio) / 7, 0, n - 1))];
        w.a += b.alleati_giu, w.i += b.imperiali_giu, w.voli += b.voli, w.palloni += b.palloni, w.bombe += b.bombe;
        piu = std::max({piu, w.a, w.i}), tanti = std::max(tanti, w.voli);
    }
    const int passo = (X1 - X0 - 24) / n, gx = X0 + 24, M = 220, H = 60;
    y = 146, testo(t, medio_, X0, y, "Aerei perduti, settimana per settimana", ink);
    testo(t, piccolo_, X1, y + 2, "sopra gli alleati, sotto gli imperiali", grigio, A::destra);
    for (int k = piu > 24 ? 10 : 5; k <= piu; k += piu > 24 ? 10 : 5) for (int q : {-1, 1}) {
        const int ry = M - q * k * H / piu;
        for (int x = gx; x < gx + n * passo; x += 3) t.pixel(x, ry, TERRA.in(6));
        testo(t, piccolo_, gx - 4, ry - 3, std::to_string(k), grigio, A::destra);
    }
    auto colonne = [&](int x, int base, int alta, Rampa ra, double l) { for (int j = 0; j < std::abs(alta); ++j) for (int i = 0; i < passo - 2; ++i) { const int py = alta > 0 ? base - 1 - j : base + 1 + j; t.pixel(x + i, py, tono(ra, l + 0.12 * (1 - static_cast<double>(i) / passo), x + i, py)); } };
    for (int k = 0; k < n; ++k) {
        const Settimana& w = s[S(k)];
        colonne(gx + k * passo + 1, M, w.a * H / piu, VERDE, 0.42), colonne(gx + k * passo + 1, M, -(w.i * H / piu), NERO, 0.36);
    }
    t.linea_orizzontale(gx - 2, gx + n * passo, M, ink);
    const int B2 = 372, H2 = 62;
    y = 292, testo(t, medio_, X0, y, "Voli, settimana per settimana", ink), testo(t, piccolo_, X1, y + 2, f("al massimo %.0f in una settimana", tanti), grigio, A::destra);
    for (int k = 0; k < n; ++k) {
        colonne(gx + k * passo + 1, B2, s[S(k)].voli * H2 / tanti, OCRA, 0.62);
        for (int j = 0; j < std::min(5, s[S(k)].palloni); ++j) t.rettangolo_pieno(gx + k * passo + 3, B2 - 5 - s[S(k)].voli * H2 / tanti - 4 * j, 3, 3, ROSSO.in(3));      // un pallone in fiamme, un punto
    }
    t.linea_orizzontale(gx - 2, gx + n * passo, B2, ink);
    for (int m = 0; m < 13; ++m) {     // i mesi
        const int g = giorno_di(m < 2 ? 1917 : 1918, m < 2 ? 11 + m : m - 1, 1), x = gx + std::max(0, g - inizio) * passo / 7;
        if (x < gx + n * passo) testo(t, piccolo_, x + 2, B2 + 5, MESI[m], grigio), t.linea_verticale(x, B2, B2 + 5, grigio), t.linea_verticale(x, M - 2, M + 2, ink);
    }
    y = 402, testo(t, piccolo_, X0, y, "I punti rossi sono i palloni in fiamme.", grigio), y += 18;
    const std::string che = f_.storico ? "Destino storico: chi le fonti nominano è ferito, preso o cade nel giorno in cui gli successe davvero. Gli scontri di prima restano aperti."
                                       : "Destino aperto: la guerra ricomincia il 10 novembre 1917 con le persone che c'erano davvero, e da lì in poi quello che succede a ciascuno dipende da questa guerra, non dai libri.";
    for (const auto& r : a_capo(medio_, che, X1 - X0)) testo(t, medio_, X0, y, r, ink), y += 14;
    int x = X0;
    if (y += 8; si_sceglie) bottone(t, x, y, f_.storico ? "F5: riapri il destino" : "F5: segui la storia", false, 8, 0);
}

void Albo::stendi_carta(Tela& t, Rettangolo r, int chiave, double cx, double cy, double mpp) {
    if (carta_di_ != chiave || linea_del_ != f_.giorno()) {
        linea_del_ = f_.giorno(), vista_ = {r, cx, cy, mpp}, carta_di_ = chiave;
        disegna_carta(carta_, vista_, Teatro::piave(), {&grande_, &medio_, &piccolo_}, &f_.linea());
    }
    for (int y = r.y; y < r.y + r.h; ++y) std::memcpy(t.riga(y) + r.x, carta_.riga(y) + r.x, S(r.w));
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, NERO.in(1));
}

// Il foglio di una persona
void Albo::matricola(Tela& t, const Persona& p) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const int g = f_.giorno();
    const bool voi = p.id == VOI_ALLEATI || p.id == VOI_IMPERIALI;
    // --- la fotografia
    ombra(t, FOTO, 3, 3);
    for (int y = 0; y < FOTO.h; ++y) for (int x = 0; x < FOTO.w; ++x) t.pixel(FOTO.x + x, FOTO.y + y, tono(TELA, 0.97 - (std::min({x, y, FOTO.w - 1 - x, FOTO.h - 1 - y}) == 0 ? 0.25 : 0.0), x, y));
    if (const auto fo = foto_.find(p.id); fo != foto_.end()) for (int y = 0; y < fo->second.altezza(); ++y) std::memcpy(t.riga(FOTO.y + 6 + y) + FOTO.x + 6, fo->second.riga(y), S(fo->second.larghezza()));
    else for (int y = 6; y < FOTO.h - 6; ++y) for (int x = 6; x < FOTO.w - 6; ++x) t.pixel(FOTO.x + x, FOTO.y + y, tono(TERRA, 0.55 + 0.1 * trama(x / 20.0, y / 20.0, 33), x, y));      // la carta non è ancora uscita dal bagno
    // --- chi è
    const int x0 = FOTO.x + FOTO.w + 12, w0 = MX1 - x0;
    int y = 26;
    for (const auto& r : a_capo(grande_, p.nome, w0)) testo(t, grande_, x0, y, r, voi ? ROSSO.in(2) : ink), y += 17;
    y += 2, testo(t, medio_, x0, y, taglia(medio_, p.titolo() + (p.pilota ? "" : ", osservatore"), w0), ink), y += 14;
    if (p.reparto >= 0) {
        const Reparto& q = sc.reparti[S(p.reparto)];
        bandierina(t, x0, y + 1, p.parte), testo(t, medio_, x0 + 14, y, q.nome, CIELO.in(1)), zone_.push_back({{x0, y - 2, w0, 13}, 6, p.reparto}), y += 13;
        if (q.c_e(g) && q.campo(g) >= 0) testo(t, piccolo_, x0 + 14, y, "campo di " + sc.luoghi[S(q.campo(g))].nome, grigio), y += 12;
    }
    std::string st = nome_di(p.stato);
    if ((p.stato == Stato::ferito || p.stato == Stato::licenza) && p.fino > g && p.fino < g + 400) st += f(", torna fra %.0f giorni", p.fino - g);
    testo(t, medio_, x0, y, st, tinta(p.stato)), y += 15;
    if (const int a = p.preferito(); a >= 0) {
        int suo = 0, ore = 0;
        for (const auto& q : p.aerei) ore += q.minuti, suo = q.tipo == a ? q.minuti : suo;
        for (const auto& r : a_capo(piccolo_, "vola soprattutto: " + sc.tipi[S(a)].nome + (ore < 120 ? f(" (%.0f minuti)", suo) : p.aerei.size() > 1 ? f(" (%.0f ore su %.0f)", suo / 60, ore / 60) : f(" (%.0f ore)", ore / 60)), w0)) testo(t, piccolo_, x0, y, r, ink), y += 10;
        y += 2;
    }
    if (!p.insegna.empty()) for (const auto& r : a_capo(piccolo_, "insegna: " + p.insegna, w0)) testo(t, piccolo_, x0, y, r, ink), y += 10;
    std::string modo;                  // solo di chi le fonti lo raccontano
    if (p.maniera.alto > 0.5) modo = "aspetta in quota e scende";
    if (p.maniera.vicino > 0.5) modo += std::string(modo.empty() ? "" : ", ") + "spara solo da vicino";
    if (p.maniera.sole > 0.5) modo += std::string(modo.empty() ? "" : ", ") + "viene dal sole";
    if (p.maniera.accanito >= 0 && p.maniera.accanito < 0.25) modo += std::string(modo.empty() ? "" : ", ") + "lascia andare chi è vinto";
    if (p.maniera.accanito > 0.75) modo += std::string(modo.empty() ? "" : ", ") + "spara finché l'altro non è a terra";
    if (!modo.empty()) for (const auto& r : a_capo(piccolo_, "combatte così: " + modo, w0)) testo(t, piccolo_, x0, y, r, ROSSO.in(2)), y += 10;
    if (!p.medaglie.empty()) for (const auto& r : a_capo(piccolo_, p.medaglie, w0)) if (y < FOTO.y + FOTO.h - 6) testo(t, piccolo_, x0, y, r, OCRA.in(2)), y += 10;
    // --- da dove viene
    y = FOTO.y + FOTO.h + 7;
    std::string chi;
    if (p.sconosciuta) chi = "Le fonti ne danno solo il cognome: il resto non si sa.";
    else if (voi) chi = "Il vostro foglio. Conta solo quello che fate.";
    else if (p.nata < -200000) chi = "Quando e dove sia nato non l'abbiamo trovato." + (p.prima.empty() ? std::string() : " Prima: " + p.prima + ".");
    else {
        const Data d = data_di(p.nata), o = data_di(g);
        const int anni = o.anno - d.anno - ((o.mese < d.mese || (o.mese == d.mese && o.giorno < d.giorno)) ? 1 : 0);
        chi = std::string(p.nata_circa ? "Classe " + std::to_string(d.anno) : "Nato il " + data_scritta(p.nata)) + (p.dove.empty() ? "" : ", " + p.dove) + f("; %.0f anni.", anni);
        if (!p.prima.empty()) chi += " Prima: " + p.prima + ".";
        if (p.parte == Bandiera::austriaca && !p.lingua.empty()) chi += " Lingua: " + p.lingua + ".";
    }
    for (const auto& r : a_capo(piccolo_, chi + (p.vera && !voi ? " Il volto della fotografia è di fantasia." : ""), MX1 - MX0)) testo(t, piccolo_, MX0, y, r, ink), y += 10;
    // --- i conti
    y = std::max(y + 3, 208), t.linea_orizzontale(MX0, MX1, y - 3, TERRA.in(5));
    struct Voce_ { const char* s; std::string v; };
    const Conto& c = p.conto;
    const Voce_ V[]{{"vittorie", std::to_string(p.vittorie())}, {"chieste", std::to_string(c.chieste)}, {"scontri", std::to_string(c.scontri)}, {"voli", std::to_string(c.voli)}, {"ore", std::to_string(c.minuti / 60)}, {"palloni", std::to_string(c.palloni)},
        {"abbattuto", std::to_string(c.abbattuto)}, {"ferite", std::to_string(c.ferite)}, {"incidenti", std::to_string(c.incidenti)}, {"lastre", std::to_string(c.lastre)}, {"tiri diretti", std::to_string(c.tiri)}, {"bombe, kg", migliaia(c.bombe)}};
    for (int i = 0; i < 12; ++i) {
        const int cx = MX0 + 27 + 54 * (i % 6), cy = y + 2 + 25 * (i / 6);
        testo(t, macchina_, cx, cy, V[i].v, V[i].v == "0" ? TERRA.in(5) : i == 0 ? ROSSO.in(2) : ink, Allinea::centro), testo(t, piccolo_, cx, cy + 13, V[i].s, grigio, Allinea::centro);
    }
    y += 55;
    if (p.gia > 0) testo(t, piccolo_, MX0, y - 2, f("%.0f delle vittorie sono di prima del 10 novembre 1917", p.gia), grigio), y += 10;
    // --- il carattere
    t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 6;
    bool letto = false;
    if (voi) for (int k = 0; const auto& r : a_capo(medio_, "Il carattere lo mettete voi. Qui si scrive solo quello che si è visto fare.", MX1 - MX0)) testo(t, medio_, MX0, y + 8 + 14 * k++, r, grigio);
    else for (int i = 0; i < Indole::QUANTI; ++i) {
        const int cx = MX0 + (i / 4) * 166, cy = y + (i % 4) * 12, bx = cx + 54, lungo = 86;
        const double v = std::clamp(p.indole.di(i), 0.0, 1.0);
        const bool fonte = p.detti >> i & 1u;
        letto |= fonte, testo(t, piccolo_, cx, cy, Indole::nome(i), fonte ? ink : grigio);
        for (int q = 0; q < lungo; ++q) for (int j = 0; j < 6; ++j) t.pixel(bx + q, cy + j, q < v * lungo ? tono(fonte ? ROSSO : OCRA, 0.62 - 0.05 * j, bx + q, cy + j) : tono(TELA, 0.66, bx + q, cy + j));
        t.cornice(bx - 1, cy - 1, lungo + 2, 8, grigio), t.linea_verticale(bx + lungo / 2, cy + 5, cy + 8, ink);
    }
    if (!voi) testo(t, piccolo_, MX0 + 166, y + 36, letto ? "in rosso, quello che dicono le fonti" : "nessuna fonte lo dice: è generato", grigio);
    y += 51;
    // --- mese per mese
    t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 4;
    int alto = 12;
    for (const auto& m : p.mesi) alto = std::max(alto, static_cast<int>(m.voli));
    const int base = y + 44;
    testo(t, piccolo_, MX0, y, "voli", grigio), testo(t, piccolo_, MX0, y + 10, "vittorie", ROSSO.in(3));
    for (int m = 0; m < 13; ++m) {
        const int cx = MX0 + 44 + 21 * m, h = p.mesi[S(m)].voli * 32 / alto;
        for (int j = 0; j < h; ++j) for (int q = 0; q < 16; ++q) t.pixel(cx + q, base - 1 - j, tono(OCRA, 0.72 - 0.012 * q, cx + q, base - 1 - j));
        if (p.mesi[S(m)].voli) testo(t, piccolo_, cx + 8, base - h - 9, std::to_string(p.mesi[S(m)].voli), grigio, Allinea::centro);
        for (int q = 0; q < p.mesi[S(m)].vinte; ++q) t.rettangolo_pieno(cx + 1 + 5 * (q % 3), base - 5 - 5 * (q / 3), 4, 4, ROSSO.in(3)), t.pixel(cx + 1 + 5 * (q % 3), base - 5 - 5 * (q / 3), ROSSO.in(5));
        testo(t, piccolo_, cx + 8, base + 3, MESI[m], grigio, Allinea::centro);
    }
    t.linea_orizzontale(MX0 + 42, MX0 + 44 + 21 * 13, base, ink), y = base + 14;
    // --- la sua vita, dal fondo; e che cosa gli successe davvero
    t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 5;
    struct R { std::string a, b; std::uint8_t c; };
    std::vector<R> v;
    for (const auto& q : p.vita) {
        bool primo = true;
        std::string s = q.testo;
        if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32);
        for (const auto& r : a_capo(piccolo_, s, MX1 - MX0 - 46)) v.push_back({primo ? data_breve(q.giorno) : "", r, ink}), primo = false;
    }
    std::vector<std::string> vero;
    if (p.vera && !p.sconosciuta) {
        std::string s = p.vere > 0 ? f(p.parte == Bandiera::tedesca ? (p.vere == 1 ? "Nella storia: una vittoria, di quelle nominate su questo fronte." : "Nella storia: %.0f vittorie, contando solo quelle nominate su questo fronte.") : "Nella storia: %.0f vittorie in tutta la guerra.", p.vere) : std::string("Nella storia:");
        for (const auto& q : p.storia) s += " " + data_breve(q.giorno) + ": " + q.testo;
        if (!p.nota.empty()) s += " " + p.nota;
        if (s != "Nella storia:") vero = a_capo(piccolo_, s, MX1 - MX0);
    }
    const int fondo = 518, posto = std::max(1, (fondo - y - (vero.empty() ? 0 : 5 + 10 * static_cast<int>(vero.size()))) / 10), n = static_cast<int>(v.size());
    vita_ = std::clamp(vita_, 0, std::max(0, n - posto));
    for (int i = std::max(0, n - posto - vita_); i < n - vita_; ++i) testo(t, piccolo_, MX0 + 38, y, v[S(i)].a, CIELO.in(1), Allinea::destra), testo(t, piccolo_, MX0 + 46, y, v[S(i)].b, v[S(i)].c), y += 10;
    if (n == 0) testo(t, piccolo_, MX0 + 46, y, "Il foglio è ancora bianco.", grigio);
    if (n > posto) testo(t, piccolo_, MX1, fondo + 1, vita_ ? "rotella: avanti e indietro" : "rotella: prima", grigio, Allinea::destra);
    if (!vero.empty()) {
        y = fondo - 10 * static_cast<int>(vero.size()), t.linea_orizzontale(MX0, MX1, y - 4, TERRA.in(5));
        for (const auto& r : vero) testo(t, piccolo_, MX0, y, r, ROSSO.in(2)), y += 10;
    }
}

void Albo::scheda_reparto(Tela& t) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const Reparto& q = sc.reparti[S(quale_)];
    const int g = f_.giorno(), campo = q.campo(g);
    int y = 26;
    testo(t, grande_, MX0, y, q.nome, ink), bandierina(t, MX1 - 9, y + 3, q.parte), y += 20;
    testo(t, medio_, MX0, y, std::string(nome_di(q.lavoro)) + (q.settore.empty() ? "" : ", " + (q.settore == "mare" ? "sul mare" : q.settore == "piave" ? "sul Piave" : q.settore == "montello" ? "sul Montello" : q.settore == "grappa" ? "sul Grappa" : q.settore == "altopiano" ? "sull'Altopiano" : q.settore)), grigio), y += 16;
    if (campo >= 0) {
        const auto& l = sc.luoghi[S(campo)];
        const Rettangolo r{MX0, y, MX1 - MX0, 132};
        stendi_carta(t, r, 1000 + quale_, l.p.x, l.p.y, 150);
        const int px = static_cast<int>(vista_.x(l.p.x)), py = static_cast<int>(vista_.y(l.p.y));
        for (int k = 0; k < 40; ++k) t.pixel(px + static_cast<int>(std::lround(9 * std::cos(k * PI / 20))), py + static_cast<int>(std::lround(9 * std::sin(k * PI / 20))), ROSSO.in(3));
        testo(t, medio_, px + 13, py - 5, l.nome, ROSSO.in(2)), y += 140;
    }
    std::string aerei;
    for (const auto& d : q.tipi) if (d.quale >= 0) aerei += (aerei.empty() ? "" : "; ") + (d.giorno > giorno_di(1917, 11, 10) ? "dal " + data_breve(d.giorno) + " " : std::string()) + sc.tipi[S(d.quale)].nome;
    if (const auto* m = q.misto(g)) aerei += ". Adesso, accanto, " + sc.tipi[S(m->quale)].nome + (m->parte < 0.25 ? ": pochi" : ": circa un volo su tre");
    for (const auto& r : a_capo(piccolo_, "Aerei: " + aerei + ".", MX1 - MX0)) testo(t, piccolo_, MX0, y, r, ink), y += 10;
    if (const Persona* c = f_.capo(quale_)) testo(t, piccolo_, MX0, y, "Comanda: " + c->firma() + ".", ink), zone_.push_back({{MX0, y - 1, MX1 - MX0, 10}, 5, c->id}), y += 10;
    std::vector<const Persona*> chi;
    for (const auto& p : f_.gente()) if (p.reparto == quale_ && p.stato != Stato::atteso) chi.push_back(&p);
    std::stable_sort(chi.begin(), chi.end(), [](const Persona* a, const Persona* b) { return in_forza(a->stato) != in_forza(b->stato) ? in_forza(a->stato) : a->pilota != b->pilota ? a->pilota : a->grado != b->grado ? a->grado > b->grado : a->vittorie() > b->vittorie(); });
    y += 4, testo(t, piccolo_, MX0, y, "chi ne fa parte, e chi ne ha fatto parte", grigio), testo(t, piccolo_, 842, y, "vinte", grigio, Allinea::destra), testo(t, piccolo_, 868, y, "voli", grigio, Allinea::destra), y += 11;
    t.linea_orizzontale(MX0, MX1, y - 2, TERRA.in(5));
    for (std::size_t i = 0; i < chi.size() && y < 508; ++i, y += 11) {
        const Persona& p = *chi[i];
        if (y + 11 >= 508 && i + 1 < chi.size()) { testo(t, piccolo_, MX0, y + 2, f("e altri %.0f: Invio li elenca", static_cast<double>(chi.size() - i)), grigio); break; }
        const std::uint8_t c = in_forza(p.stato) ? ink : grigio;
        testo(t, piccolo_, MX0, y + 1, taglia(piccolo_, p.firma() + (p.pilota ? "" : " (oss.)"), 196), c), testo(t, piccolo_, 842, y + 1, p.vittorie() ? std::to_string(p.vittorie()) : "-", p.vittorie() >= 5 ? ROSSO.in(2) : c, Allinea::destra);
        testo(t, piccolo_, 868, y + 1, std::to_string(p.conto.voli), c, Allinea::destra), testo(t, piccolo_, 876, y + 1, nome_di(p.stato), tinta(p.stato)), zone_.push_back({{MX0, y, MX1 - MX0, 11}, 5, p.id});
    }
}

void Albo::scheda_notizia(Tela& t) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const Teatro& te = Teatro::piave();
    double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
    for (const auto& n : te.fronte.n) x0 = std::min(x0, n.x), x1 = std::max(x1, n.x), y0 = std::min(y0, n.y), y1 = std::max(y1, n.y);
    const Rettangolo r{MX0, 26, MX1 - MX0, 246};
    stendi_carta(t, r, 1, (x0 + x1) / 2, (y0 + y1) / 2, std::max((x1 - x0) / r.w, (y1 - y0) / r.h) * 1.06);
    int y = r.y + r.h + 12;
    if (del_giorno_.empty()) return testo(t, medio_, MX0, y, "Un giorno senza storia.", grigio);
    for (int giro = 0; giro < 2; ++giro)
        for (std::size_t i = 0; i < del_giorno_.size(); ++i) {
            const Notizia& n = *del_giorno_[i];
            if ((static_cast<int>(i) == notizia_) != (giro == 1) || norma(n.p) < 1) continue;
            const int px = static_cast<int>(vista_.x(n.p.x)), py = static_cast<int>(vista_.y(n.p.y));
            if (!vista_.dentro(px, py, 6)) continue;
            segno(t, px - 3, py - 3, n.che, giro ? ROSSO.in(3) : n.nostro ? ROSSO.in(4) : NERO.in(1));
            if (giro) for (int k = 0; k < 40; ++k) for (int q = 8; q < 10; ++q) if (const int ax = px + static_cast<int>(std::lround(q * std::cos(k * PI / 20))), ay = py + static_cast<int>(std::lround(q * std::sin(k * PI / 20))); vista_.dentro(ax, ay)) t.pixel(ax, ay, ROSSO.in(3));
        }
    const Notizia& n = *del_giorno_[S(notizia_)];
    testo(t, macchina_, MX0, y, "ore " + ora_scritta(n.ora + legale(n.giorno)), CIELO.in(1)), y += 16;
    for (const auto& q : a_capo(medio_, n.testo, MX1 - MX0)) testo(t, medio_, MX0, y, q, n.nostro ? ROSSO.in(2) : ink), y += 14;
    y += 6;
    for (int id : {n.chi, n.altro}) {
        const Persona* p = id >= 0 ? f_.persona(id) : nullptr;
        if (!p) continue;
        const int su = y;
        t.linea_orizzontale(MX0, MX1, y - 3, TERRA.in(5)), bandierina(t, MX0, y + 2, p->parte), testo(t, medio_, MX0 + 16, y, taglia(medio_, p->firma(), MX1 - MX0 - 16), ink), y += 13;
        testo(t, piccolo_, MX0 + 16, y, (p->reparto >= 0 ? sc.reparti[S(p->reparto)].nome + ", " : std::string()) + f("vittorie %.0f, scontri %.0f, voli %.0f", p->vittorie(), p->conto.scontri, p->conto.voli), grigio);
        testo(t, piccolo_, MX1, y, nome_di(p->stato), tinta(p->stato), Allinea::destra), y += 18;
        zone_.push_back({{MX0, su - 3, MX1 - MX0, y - su}, 5, p->id});
    }
}

void Albo::classifica(Tela& t) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    int y = 26;
    testo(t, grande_, MX0, y, "I primi", ink), y += 22;
    for (int b = 0; b < BANDIERE; ++b) {
        std::vector<const Persona*> v;
        for (const auto& p : f_.gente()) if (static_cast<int>(p.parte) == b && p.stato != Stato::atteso && p.vittorie() > 0) v.push_back(&p);
        std::stable_sort(v.begin(), v.end(), [](const Persona* a, const Persona* c) { return a->vittorie() != c->vittorie() ? a->vittorie() > c->vittorie() : a->conto.riconosciute > c->conto.riconosciute; });
        bandierina(t, MX0, y + 1, static_cast<Bandiera>(b)), testo(t, medio_, MX0 + 16, y, PARTI[b + 1], ROSSO.in(2)), y += 15;
        for (std::size_t i = 0; i < (b == 2 ? 6u : 4u) && i < v.size(); ++i, y += 12) {
            const Persona& p = *v[i];
            testo(t, piccolo_, MX0 + 10, y + 1, std::to_string(i + 1), grigio, Allinea::destra), testo(t, piccolo_, MX0 + 16, y + 1, taglia(piccolo_, p.nome, 130), in_forza(p.stato) ? ink : grigio);
            if (p.reparto >= 0) testo(t, piccolo_, MX0 + 152, y + 1, sc.reparti[S(p.reparto)].nome, grigio);
            testo(t, piccolo_, MX0 + 240, y + 1, nome_di(p.stato), tinta(p.stato)), testo(t, macchina_, MX1, y - 1, std::to_string(p.vittorie()), ROSSO.in(2), Allinea::destra), zone_.push_back({{MX0, y - 1, MX1 - MX0, 12}, 5, p.id});
        }
        y += 8;
    }
    testo(t, medio_, MX0, y, "I reparti con più vittorie", ROSSO.in(2)), y += 15;
    std::vector<int> r = elenco_;
    std::stable_sort(r.begin(), r.end(), [&](int a, int b) { return somme_[S(a)].vinte > somme_[S(b)].vinte; });
    for (std::size_t i = 0; i < 6 && i < r.size(); ++i, y += 12) {
        bandierina(t, MX0, y + 1, sc.reparti[S(r[i])].parte), testo(t, piccolo_, MX0 + 16, y + 1, sc.reparti[S(r[i])].nome, ink), testo(t, piccolo_, MX0 + 152, y + 1, f("voli %.0f, perduti %.0f", somme_[S(r[i])].voli, somme_[S(r[i])].persi), grigio);
        testo(t, macchina_, MX1, y - 1, std::to_string(somme_[S(r[i])].vinte), ROSSO.in(2), Allinea::destra), zone_.push_back({{MX0, y - 1, MX1 - MX0, 12}, 6, r[i]});
    }
    y += 10, t.linea_orizzontale(MX0, MX1, y - 4, TERRA.in(5));
    bool qualcuno = false;
    for (int id : {VOI_ALLEATI, VOI_IMPERIALI}) {
        const Persona* p = f_.persona(id);
        if (!p || p->stato == Stato::atteso) continue;
        int meglio = 0, tutti = 0;
        for (const auto& q : f_.gente()) if (q.parte == p->parte && q.pilota && q.stato != Stato::atteso) ++tutti, meglio += q.vittorie() > p->vittorie() || (q.vittorie() == p->vittorie() && q.conto.minuti > p->conto.minuti);
        qualcuno = true, bandierina(t, MX0, y + 2, p->parte), testo(t, medio_, MX0 + 16, y, f("Voi: posto %.0f su %.0f; vittorie %.0f, voli %.0f", meglio + 1, tutti, p->vittorie(), p->conto.voli), ROSSO.in(2)), zone_.push_back({{MX0, y - 1, MX1 - MX0, 14}, 5, id}), y += 16;
    }
    if (!qualcuno) testo(t, medio_, MX0, y, "Voi non avete ancora concluso una sortita.", grigio);
}

// ---------------------------------------------------------------- la classifica unica

void Albo::pagina_primi(Tela& t) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    int x = X0;
    for (int i = 0; i < static_cast<int>(Gara::QUANTE); ++i) bottone(t, x, 60, nome_di(static_cast<Gara>(i)), static_cast<int>(gara_) == i, 10, i);
    x = X0;
    for (int i = 0; i <= BANDIERE; ++i) bottone(t, x, 79, PARTI[i], parte_ == i, 3, i);
    x += 12, bottone(t, x, 79, "solo chi è in forza", solo_, 11, 0);
    testo(t, piccolo_, X1, 79, f("%.0f in classifica", static_cast<double>(piazze_.size())), grigio, A::destra);
    constexpr int Y = 98;
    testo(t, piccolo_, 47, Y, "posto", grigio, A::destra), testo(t, piccolo_, 52, Y, "7 g.", grigio), testo(t, piccolo_, 96, Y, "nome", grigio), testo(t, piccolo_, 290, Y, "reparto", grigio);
    testo(t, piccolo_, 446, Y, nome_di(gara_), ROSSO.in(2), A::destra), testo(t, piccolo_, 474, Y, "7 g.", grigio, A::destra);
    testo(t, piccolo_, 482, Y, "l'anno", grigio), testo(t, piccolo_, 522, Y, "adesso", grigio);
    if (piazze_.empty()) testo(t, macchina_, 96, PRIMA + 6, "nessuno, per ora", grigio);
    const bool vinte = gara_ == Gara::vittorie || gara_ == Gara::palloni || gara_ == Gara::scontri;
    for (int i = 0; i < RIGHE && cima_[primi] + i < static_cast<int>(piazze_.size()); ++i) {
        const int k = cima_[primi] + i, y = PRIMA + i * PASSO_RIGA;
        const Piazza& z = piazze_[S(k)];
        const Persona& p = *z.chi;
        const bool voi = p.id == VOI_ALLEATI || p.id == VOI_IMPERIALI;
        if (p.id == chi_) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA - 1, OCRA.in(8));
        const std::uint8_t c = voi ? ROSSO.in(2) : in_forza(p.stato) ? ink : grigio;
        if (k == 0 || piazze_[S(k - 1)].posto != z.posto || i == 0) testo(t, macchina_, 47, y, std::to_string(z.posto), z.posto <= 3 ? ROSSO.in(2) : c, A::destra);
        if (!z.prima) testo(t, piccolo_, 53, y + 2, "nuovo", VERDE.in(1));      // sette giorni fa non aveva niente da contare
        else if (const int d = z.sale(); d) {
            const std::uint8_t q = d > 0 ? VERDE.in(1) : ROSSO.in(3);
            for (int j = 0; j < 4; ++j) t.linea_orizzontale(56 - j, 56 + j, d > 0 ? y + 3 + j : y + 9 - j, q);
            testo(t, piccolo_, 62, y + 2, std::to_string(std::abs(d)), q);
        } else t.linea_orizzontale(54, 58, y + 6, TERRA.in(5));
        bandierina(t, 82, y + 1, p.parte);
        if (macchina_.misura(p.nome) <= 190) testo(t, macchina_, 96, y, p.nome, c);
        else testo(t, medio_, 96, y, taglia(medio_, p.nome, 190), c);        // i nomi lunghi, a mano
        if (p.reparto >= 0) testo(t, piccolo_, 290, y + 2, taglia(piccolo_, sc.reparti[S(p.reparto)].nome, 96), c);
        testo(t, macchina_, 446, y, migliaia(z.quanto), gara_ == Gara::vittorie && z.quanto >= 5 ? ROSSO.in(2) : c, A::destra);
        if (z.settimana) testo(t, piccolo_, 474, y + 2, "+" + migliaia(z.settimana), VERDE.in(1), A::destra);
        int alto = 3;                      // un'asticella al mese: vittorie, o voli
        for (const auto& m : p.mesi) alto = std::max<int>(alto, vinte ? m.vinte : m.voli);
        for (int m = 0; m < 13; ++m) {
            const int q = vinte ? p.mesi[S(m)].vinte : p.mesi[S(m)].voli, h = (q * 9 + alto - 1) / alto;
            if (h) t.rettangolo_pieno(482 + 2 * m + (m > 6), y + 10 - h, 2, h, vinte ? ROSSO.in(m % 2 ? 3 : 4) : OCRA.in(m % 2 ? 4 : 5));
            else t.pixel(482 + 2 * m + (m > 6), y + 9, TERRA.in(6));
        }
        if (z.vola) {                      // è in aria in questo momento
            if (std::fmod(t_ + 0.13 * k, 1.2) < 0.8) t.rettangolo_pieno(X1 - 2, y + 4, 4, 4, VERDE.in(3));
            testo(t, piccolo_, 522, y + 2, "in volo", VERDE.in(2));
        } else testo(t, piccolo_, 522, y + 2, taglia(piccolo_, nome_di(p.stato), 54), tinta(p.stato));
        zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, PASSO_RIGA}, 0, k});
    }
}

void Albo::scheda_corsa(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    const int oggi = f_.giorno(), inizio = giorno_di(1917, 11, 10);
    int y = 26;
    testo(t, grande_, MX0, y, gara_ == Gara::vittorie ? "La corsa" : "I primi dieci", ink), y += 20;
    if (piazze_.empty()) return testo(t, medio_, MX0, y, "Nessuno ha ancora cominciato.", grigio);
    const Piazza* z = kots::classifica::di_chi(piazze_, chi_);
    if (gara_ == Gara::vittorie) {     // le vittorie di ognuno, giorno per giorno: i primi, chi si è scelto e chi gioca
        std::vector<const Persona*> v;
        auto metti_ = [&](const Persona* p) { if (p && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p); };
        for (std::size_t i = 0; i < 5 && i < piazze_.size(); ++i) metti_(piazze_[i].chi);
        if (z) metti_(z->chi);
        for (int id : {VOI_ALLEATI, VOI_IMPERIALI}) if (const auto* q = kots::classifica::di_chi(piazze_, id)) metti_(q->chi);
        if (v.size() > 7) v.resize(7);
        const Rettangolo r{MX0 + 18, y + 2, MX1 - MX0 - 20, 148};
        const int giorni = std::max(14, oggi - inizio);
        int sotto = 999, sopra = 5;
        for (const auto* p : v) sotto = std::min(sotto, kots::classifica::vittorie_al(*p, inizio - 1)), sopra = std::max(sopra, p->vittorie());
        const int passo = sopra - sotto > 24 ? 10 : 5;
        sopra = (sopra / passo + 1) * passo, sotto = sotto / passo * passo;
        auto gx = [&](int g) { return r.x + (g - inizio) * (r.w - 1) / giorni; };
        auto gy = [&](int n) { return r.y + r.h - 1 - (n - sotto) * (r.h - 1) / (sopra - sotto); };
        for (int n = sotto; n <= sopra; n += passo) {
            for (int q = r.x; q < r.x + r.w; q += 3) t.pixel(q, gy(n), TERRA.in(6));
            testo(t, piccolo_, r.x - 4, gy(n) - 3, std::to_string(n), grigio, A::destra);
        }
        for (int m = 1; m < 13; ++m) if (const int g = giorno_di(m < 2 ? 1917 : 1918, m < 2 ? 11 + m : m - 1, 1); g < oggi) {
            t.linea_verticale(gx(g), r.y + r.h, r.y + r.h + 3, grigio);
            if (giorni < 250 || m % 2) testo(t, piccolo_, gx(g) + 2, r.y + r.h + 3, MESI[m], grigio);
        }
        t.linea_orizzontale(r.x, r.x + r.w - 1, r.y + r.h, ink);
        const std::uint8_t TINTE[]{ROSSO.in(3), CIELO.in(2), VERDE.in(2), OCRA.in(3), NERO.in(2), ACQUA.in(3), CUOIO.in(3)};
        for (int giro = 0; giro < 2; ++giro) for (std::size_t i = v.size(); i-- > 0;) {
            const Persona& p = *v[i];
            const bool suo = p.id == chi_;
            if (suo != (giro == 1)) continue;
            const int fine = perduto(p.stato) || p.stato == Stato::congedo ? std::clamp(p.vita.empty() ? oggi : p.vita.back().giorno, inizio, oggi) : oggi;
            int x = gx(std::max(inizio, p.arrivo)), n = kots::classifica::vittorie_al(p, std::max(inizio, p.arrivo) - 1);
            for (int g = std::max(inizio, p.arrivo); g <= fine; ++g) {
                const int k = kots::classifica::vittorie_al(p, g), nx = gx(g);
                t.linea_orizzontale(x, nx, gy(n), TINTE[i]);
                if (suo) t.linea_orizzontale(x, nx, gy(n) + 1, TINTE[i]);
                if (k != n) t.linea_verticale(nx, gy(k), gy(n) + suo, TINTE[i]);
                x = nx, n = k;
            }
            if (perduto(p.stato)) t.linea(x - 3, gy(n) - 3, x + 3, gy(n) + 3, TINTE[i]), t.linea(x - 3, gy(n) + 3, x + 3, gy(n) - 3, TINTE[i]);
            else t.rettangolo_pieno(x - 1, gy(n) - 1, 3, 3, TINTE[i]);
        }
        y = r.y + r.h + 17;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const int lx = MX0 + static_cast<int>(i % 2) * 164, ly = y + 11 * static_cast<int>(i / 2);
            t.rettangolo_pieno(lx, ly + 2, 8, 4, TINTE[i]), testo(t, piccolo_, lx + 12, ly, taglia(piccolo_, v[i]->nome, 118), v[i]->id == chi_ ? ROSSO.in(2) : ink);
            testo(t, piccolo_, lx + 154, ly, std::to_string(v[i]->vittorie()), grigio, A::destra), zone_.push_back({{lx, ly - 1, 158, 11}, 5, v[i]->id});
        }
        y += 11 * static_cast<int>((v.size() + 1) / 2) + 5;
    } else {
        const int piu = std::max(1, piazze_[0].quanto);
        for (std::size_t i = 0; i < 10 && i < piazze_.size(); ++i, y += 19) {
            const Piazza& q = piazze_[i];
            const int w = std::max(2, q.quanto * (MX1 - MX0) / piu), nuovo = q.quanto ? w * q.settimana / q.quanto : 0;
            testo(t, piccolo_, MX0, y, taglia(piccolo_, q.chi->nome, 230), q.chi->id == chi_ ? ROSSO.in(2) : ink), testo(t, piccolo_, MX1, y, migliaia(q.quanto), grigio, A::destra);
            for (int j = 0; j < 6; ++j) for (int k = 0; k < w; ++k) t.pixel(MX0 + k, y + 10 + j, tono(k >= w - nuovo ? VERDE : OCRA, 0.62 - 0.05 * j, MX0 + k, y + 10 + j));
            zone_.push_back({{MX0, y - 1, MX1 - MX0, 18}, 5, q.chi->id});
        }
        testo(t, piccolo_, MX0, y, "in verde, quello degli ultimi sette giorni", grigio), y += 14;
    }
    // --- chi insegue chi
    t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 5;
    if (z) {
        const Persona& p = *z->chi;
        const bool voi = p.id == VOI_ALLEATI || p.id == VOI_IMPERIALI;
        testo(t, medio_, MX0, y, taglia(medio_, (voi ? "Voi" : p.nome) + f(": posto %.0f su %.0f", z->posto, static_cast<double>(piazze_.size())), MX1 - MX0), voi ? ROSSO.in(2) : ink), y += 14;
        const Piazza *su = nullptr, *giu = nullptr;
        for (const auto& q : piazze_) if (q.quanto > z->quanto) su = &q; else if (q.quanto < z->quanto) { giu = &q; break; }
        auto riga_ = [&](const std::string& s, std::uint8_t c) { for (const auto& r : a_capo(piccolo_, s, MX1 - MX0)) testo(t, piccolo_, MX0, y, r, c), y += 10; };
        if (su) riga_("Davanti: " + su->chi->nome + ", " + migliaia(su->quanto) + (in_forza(su->chi->stato) ? "." : std::string(" (") + nome_di(su->chi->stato) + ")."), ink);
        if (giu) riga_("Dietro: " + giu->chi->nome + ", " + migliaia(giu->quanto) + (in_forza(giu->chi->stato) ? "." : std::string(" (") + nome_di(giu->chi->stato) + ")."), ink);
        if (gara_ == Gara::vittorie) {
            const int mese = kots::classifica::vittorie_al(p, oggi) - kots::classifica::vittorie_al(p, oggi - 28), fra = su ? kots::classifica::giorni_per(p, *su->chi, oggi) : -1;
            std::string s = in_forza(p.stato) ? (mese == 0 ? "Nessuna vittoria" : mese == 1 ? "Una vittoria" : "Ne ha vinte " + std::to_string(mese)) + std::string(" nelle ultime quattro settimane.") : perduto(p.stato) ? "Il suo conto è chiuso: chi vola ancora lo può passare." : "Non vola più su questo fronte.";
            if (fra > 0 && fra < 150) s += " Di questo passo raggiunge " + su->chi->cognome() + (fra == 1 ? std::string(" domani.") : " fra " + std::to_string(fra) + " giorni.");
            riga_(s, grigio);
        }
        y += 4;
    }
    t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 5, testo(t, medio_, MX0, y, "Chi ha passato chi, per vittorie", ROSSO.in(2)), y += 15;
    bool uno = false;
    for (auto n = f_.cronaca().rbegin(); n != f_.cronaca().rend(); ++n) {
        if (n->che != Notizia::Che::classifica) continue;
        const auto rr = a_capo(piccolo_, n->testo, MX1 - MX0 - 46);
        if (y + 10 * static_cast<int>(rr.size()) > 520) break;
        const int alto = y;
        testo(t, piccolo_, MX0 + 38, y, data_breve(n->giorno), CIELO.in(1), A::destra);
        for (const auto& r : rr) testo(t, piccolo_, MX0 + 46, y, r, n->nostro ? ROSSO.in(2) : ink), y += 10;
        uno = true, y += 2, zone_.push_back({{MX0, alto - 1, MX1 - MX0, y - alto}, 5, n->chi});
    }
    if (!uno) testo(t, piccolo_, MX0, y, "Dal 10 novembre le prime posizioni non sono cambiate.", grigio);
}

// ---------------------------------------------------------------- i bollettini

void Albo::pagina_bollettini(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    int x = X0;
    bottone(t, x, 64, "<", false, 7, -1), testo(t, grande_, x + 6, 60, data_scritta(giorno_), ink), x += grande_.misura(data_scritta(giorno_)) + 14, bottone(t, x, 64, ">", false, 7, 1);
    testo(t, piccolo_, X1, 62, "la stessa giornata, raccontata dai due comandi", grigio, Allinea::destra);
    const auto& b = f_.bollettino(giorno_);
    const bool uscito = giorno_ < f_.giorno() && !b.testo[0].empty();
    for (int s : {0, 1}) {
        const Rettangolo r{AFFISSO.x + 6 * s, AFFISSO.y + 212 * s, AFFISSO.w, AFFISSO.h};
        ombra(t, r, 3, 3);
        for (int j = 0; j < r.h; ++j) std::memcpy(t.riga(r.y + j) + r.x, affissi_.riga(r.y + j) + r.x, S(r.w));
        for (int k = 0; k < 2; ++k) {                  // la puntina
            const int px = r.x + (k ? r.w - 12 : 11), py = r.y + 9;
            for (int j = -3; j <= 3; ++j) for (int i = -3; i <= 3; ++i) if (i * i + j * j <= 10) t.pixel(px + i, py + j, i + j < -2 ? OCRA.in(8) : i + j > 2 ? OCRA.in(2) : OCRA.in(5));
        }
        bandierina(t, r.x + 24, r.y + 13, s ? Bandiera::austriaca : Bandiera::italiana);
        testo(t, stampo_, r.x + 40, r.y + 8, s ? "BOLLETTINO DI VIENNA" : "BOLLETTINO DI GUERRA", ink);
        testo(t, piccolo_, r.x + r.w - 26, r.y + 13, s ? "tradotto dal tedesco" : "affisso nei comuni", grigio, Allinea::destra);
        t.linea_orizzontale(r.x + 24, r.x + r.w - 26, r.y + 28, s ? NERO.in(3) : ROSSO.in(3)), t.linea_orizzontale(r.x + 24, r.x + r.w - 26, r.y + 30, s ? NERO.in(3) : VERDE.in(2));
        int y = r.y + 38;
        if (!uscito) { testo(t, macchina_, r.x + 24, y, giorno_ >= f_.giorno() ? "Esce domani." : "Non è rimasto agli atti.", grigio); continue; }
        testo(t, macchina_, r.x + 24, y, bollettino::testata(giorno_ + 1, s == 0), CIELO.in(1)), y += 18;
        const auto rr = a_capo(macchina_, b.testo[s], r.w - 50);
        const int passo = rr.size() > 8 ? 13 : 15;
        for (const auto& q : rr) testo(t, macchina_, r.x + 24, y, q, ink), y += passo;
        testo(t, grande_, r.x + r.w - 30, r.y + r.h - 20, bollettino::firma(s == 0), CIELO.in(1), Allinea::destra);
    }
}

void Albo::scheda_vero(Tela& t) {      // accanto alle parole, i conti del registro
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    int y = 26;
    testo(t, grande_, MX0, y, "Detto e fatto", ink), y += 20;
    if (giorno_ >= f_.giorno()) return testo(t, medio_, MX0, y, "La giornata non è ancora finita.", grigio);
    const auto& b = f_.bollettino(giorno_);
    const auto i = f_.terra().conti.find(giorno_);
    static const GiornoTerra VUOTO{};
    const GiornoTerra& g = i == f_.terra().conti.end() ? VUOTO : i->second;
    testo(t, piccolo_, 862, y, "alleati", grigio, A::destra), testo(t, piccolo_, MX1, y, "austro-ung.", grigio, A::destra), y += 13;
    auto riga_ = [&](const char* s, double a, double c, bool rosso = false) {
        testo(t, piccolo_, MX0, y + 2, s, ink), testo(t, macchina_, 862, y, migliaia(static_cast<int>(a + 0.5)), rosso && a > 0 ? ROSSO.in(2) : ink, A::destra), testo(t, macchina_, MX1, y, migliaia(static_cast<int>(c + 0.5)), rosso && c > 0 ? ROSSO.in(2) : ink, A::destra);
        t.linea_orizzontale(MX0, MX1, y + 13, TERRA.in(7)), y += 16;
    };
    auto detti = [](const Fronte::Bollettino& q, int s) { return q.chieste[s] - q.palloni_di[s] + q.da_terra[s]; };
    riga_("dicono di averne abbattuti", detti(b, 0), detti(b, 1)), riga_("ne hanno perduti davvero", b.alleati_giu, b.imperiali_giu, true);
    riga_("palloni nemici incendiati", b.palloni_di[0], b.palloni_di[1]), riga_("chili di bombe", b.bombe_di[0], b.bombe_di[1]);
    riga_("colpi d'artiglieria", g.colpi[0], g.colpi[1]), riga_("pezzi propri fuori uso", g.pezzi[0], g.pezzi[1], true);
    riga_("depositi propri saltati", g.depositi[0], g.depositi[1], true);
    if (g.km[0] + g.km[1] > 0.5) riga_("km² oltre il Piave", g.km[0], g.km[1]);
    y += 8;
    // --- trenta giorni: sopra quello che si dice, sotto quello che è
    testo(t, medio_, MX0, y, "Quanti ne dicono, quanti sono", ROSSO.in(2)), y += 14;
    for (int s : {0, 1}) {
        const int base = y + 42, da = giorno_ - 29;
        int piu = 6;
        for (int k = 0; k < 30; ++k) piu = std::max(piu, detti(f_.bollettino(da + k), s));
        testo(t, piccolo_, MX0, y, s ? "gli austro-ungarici" : "gli alleati", grigio);
        for (int k = 0; k < 30; ++k) {
            const auto& q = f_.bollettino(da + k);
            const int px = MX0 + 4 + 10 * k, h = detti(q, s) * 30 / piu, v = (s ? q.alleati_giu : q.imperiali_giu) * 30 / piu;
            for (int j = 0; j < h; ++j) for (int w = 0; w < 7; ++w) t.pixel(px + w, base - 1 - j, tono(OCRA, 0.70 - 0.02 * w, px + w, base - j));
            for (int j = 0; j < v; ++j) for (int w = 2; w < 7; ++w) t.pixel(px + w, base - 1 - j, tono(ROSSO, 0.50 - 0.03 * w, px + w, base - j));
            if (k == 29) t.cornice(px - 2, base - 33, 11, 35, CIELO.in(2));
        }
        t.linea_orizzontale(MX0, MX1 - 14, base, ink), y = base + 8;
    }
    for (const auto& r : a_capo(piccolo_, "In ocra quelli dichiarati, in rosso quelli che al nemico mancavano per davvero.", MX1 - MX0)) testo(t, piccolo_, MX0, y, r, grigio), y += 10;
    int d[2]{}, v[2]{};
    for (int k = giorno_di(1917, 11, 10); k <= giorno_; ++k) { const auto& q = f_.bollettino(k); for (int s : {0, 1}) d[s] += detti(q, s); v[0] += q.imperiali_giu, v[1] += q.alleati_giu; }
    y += 4;
    for (const auto& r : a_capo(piccolo_, f("Dal 10 novembre gli alleati ne hanno dichiarati %.0f, e ne mancavano %.0f. ", d[0], v[0]) + f("Gli austro-ungarici %.0f, e ne mancavano %.0f.", d[1], v[1]), MX1 - MX0)) testo(t, piccolo_, MX0, y, r, ink), y += 10;
    y += 6;
    if (!b.nominati.empty()) testo(t, medio_, MX0, y, "Chiamati per nome", ROSSO.in(2)), y += 14;
    for (int id : b.nominati) if (const Persona* p = f_.persona(id); p && y < 512) {
        const bool voi = id == VOI_ALLEATI || id == VOI_IMPERIALI;
        bandierina(t, MX0, y + 1, p->parte), testo(t, piccolo_, MX0 + 16, y + 1, taglia(piccolo_, p->firma(), 220), voi ? ROSSO.in(2) : ink), testo(t, piccolo_, MX1, y + 1, nome_di(p->stato), tinta(p->stato), A::destra), zone_.push_back({{MX0, y - 1, MX1 - MX0, 12}, 5, id}), y += 12;
    }
}

void Albo::disegna(Tela& t) {
    zone_.clear();
    for (int y = 0; y < ALTEZZA_TELA; ++y) std::memcpy(t.riga(y), tavolo_.riga(y), S(LARGHEZZA_TELA));
    linguette(t);
    if (foglio_ != bilancio && foglio_ != decisioni && foglio_ != bollettini) for (int y = PRIMA; y <= PRIMA + PASSO_RIGA * RIGHE; y += PASSO_RIGA) for (int x = X0 - 6; x <= X1 + 4; ++x) if (x % 3) t.pixel(x, y - 3, tono(ACQUA, 0.80, x, y));      // le righe del registro
    const std::uint8_t grigio = CUOIO.in(2);
    if (foglio_ == piloti) {
        pagina_piloti(t);
        if (const Persona* p = f_.persona(chi_)) matricola(t, *p);
    } else if (foglio_ == primi) pagina_primi(t), scheda_corsa(t);
    else if (foglio_ == bollettini) pagina_bollettini(t), scheda_vero(t);
    else if (foglio_ == reparti) pagina_reparti(t), scheda_reparto(t);
    else if (foglio_ == cronaca) pagina_cronaca(t), scheda_notizia(t);
    else if (foglio_ == decisioni) pagina_comandi(t), scheda_comando(t);
    else pagina_bilancio(t), classifica(t);
    if (const int n = righe(); n > RIGHE) {        // dove si è, nel registro
        const int y0 = PRIMA - 2, h = PASSO_RIGA * RIGHE, a = std::max(12, h * RIGHE / n), b = y0 + (h - a) * cima_[foglio_] / (n - RIGHE);
        t.linea_verticale(X1 + 8, y0, y0 + h, TERRA.in(6)), t.rettangolo_pieno(X1 + 7, b, 3, a, CUOIO.in(2));
    }
    static const char* const AIUTO[]{"frecce: si sceglie e si ordina    lettere: si cerca    , .: parte, stato    Invio: reparto    F3: sfida    Tab: foglio    F4: chiude",
        "su e giù: si sceglie    di lato: che cosa si conta    , parte    . solo in forza    Invio: il suo foglio    Tab: foglio    F4: chiude", "frecce: si sceglie    Invio: i suoi uomini    Tab: foglio    F4: si chiude",
        "su e giù: notizia    di lato: giorno    Invio: chi è stato    Tab: foglio    F4: si chiude", "di lato: giorno    Tab: foglio    F4: si chiude", "su e giù: settore    di lato: l'altra parte    Tab: foglio    F4: si chiude", "F5: destino    Tab: foglio    F4: si chiude"};
    testo(t, piccolo_, X0 - 4, 509, foglio_ == bilancio && !si_sceglie ? "il destino si cambia dalla scrivania    Tab: foglio    F4: si chiude" : AIUTO[foglio_], grigio);
}

}  // namespace kots
