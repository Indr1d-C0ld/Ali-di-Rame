#include "banco_leve.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "grafica/carta.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/scenario.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo VIVO{12, 12, 566, 286}, SCHIZZO{12, 310, 372, 218}, CURVE{396, 310, 182, 218}, FOGLIO{592, 12, 356, 516};
constexpr int RIGHE = 23, PASSO_RIGA = 14, PRIMA = FOGLIO.y + 92, TOPO = FUNZIONI + 2, VOCI = TOPO + 3;       // apparecchio, profilo, le funzioni, e in fondo il topo
const char* const TASTIERA[]{"{lati}", "{su_giu}", "{piede_sinistro}  {piede_destro}", "{piu_gas}  {meno_gas}", "{guarda_sinistra}  {guarda_destra}", "{sopra}  {strumenti}", "{fuoco}", "{bomba}", "{taglia}", "{piu_gas}", "{meno_gas}", "{dietro}", "{guarda_sinistra}", "{guarda_destra}", "{sopra}", "{strumenti}", "{motore}", "{vista}", "{ginocchio}", "{automatico}", "{rientro}", "{svelto}", "{lento}", "{numeri}", "{aiuto}", "Invio", "Esc", "{posto}", "{lampada}", "{un_motore}", "{fari}", "{paracadute}", "{persiane_chiudi}", "{persiane_apri}", "{serbatoio}", "{gesti}"};
static_assert(std::size(TASTIERA) == static_cast<std::size_t>(FUNZIONI));
const char* const CAMPI[]{"zona morta", "curva", "corsa"};

// un disco di metallo o bachelite, con la luce da sinistra in alto
void bottone(Tela& t, double cx, double cy, double r, Rampa ra, double base, bool acceso, bool orlo = true) {
    for (int y = static_cast<int>(cy - r - 2); y <= cy + r + 2; ++y)
        for (int x = static_cast<int>(cx - r - 2); x <= cx + r + 2; ++x) {
            const double a = (x + 0.5 - cx) / r, b = (y + 0.5 - cy) / r, d = std::hypot(a, b);
            if (d > 1.0 + 1.3 / r) continue;
            if (d > 1.0) { if (orlo) t.pixel(x, y, NERO.in(0)); continue; }
            if (acceso) t.pixel(x, y, d > 0.78 ? FUOCO.in(6) : tono(FUOCO, 0.94 - 0.30 * d, x, y));
            else t.pixel(x, y, tono(ra, base + 0.22 * (-a * 0.6 - b * 0.8) + (d > 0.78 ? -0.12 : 0.05), x, y));
        }
}
// una lastra stampata con gli spigoli tondi
void lastra(Tela& t, double x0, double y0, double x1, double y1, double r, Rampa ra, double base) {
    for (int y = static_cast<int>(y0) - 1; y <= y1 + 1; ++y)
        for (int x = static_cast<int>(x0) - 1; x <= x1 + 1; ++x) {
            const double qx = std::max({x0 + r - x, x - (x1 - r), 0.0}), qy = std::max({y0 + r - y, y - (y1 - r), 0.0}), d = std::hypot(qx, qy) - r;
            const double o = std::max({d, x0 - x, x - x1, y0 - y, y - y1});
            if (o > 1) continue;
            if (o > 0) { t.pixel(x, y, NERO.in(0)); continue; }
            const double u = (x - x0) / (x1 - x0), w = (y - y0) / (y1 - y0);
            t.pixel(x, y, tono(ra, base + 0.10 * (0.5 - w) + 0.05 * (0.5 - u) + (o > -2.2 ? (w < 0.5 ? 0.12 : -0.14) : 0.0), x, y));
        }
}
void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string f(const char* s, double a = 0, double b = 0) {
    char r[120];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
}  // namespace

int BancoLeve::voci() { return VOCI; }
int BancoLeve::del_topo() const { return voce_ - TOPO; }
void BancoLeve::vai(int voce) { if (stato_ == Stato::fermo) voce_ = std::clamp(voce, 0, VOCI - 1), segui(); }
void BancoLeve::rotella(double giri) {
    if (stato_ == Stato::archivio && giri != 0) return void(premi_archivio(giri > 0 ? Tasto::su : Tasto::giu));
    if (stato_ == Stato::fermo && giri != 0) prima_riga_ = std::clamp(prima_riga_ - (giri > 0 ? 3 : -3), 0, VOCI - RIGHE); }

BancoLeve::BancoLeve(Leve& l, int a, Topo* topo, std::string dove_topo)
    : leve_(l), topo_(topo), dove_topo_(std::move(dove_topo)), grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")),
      macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), vivo_(VIVO.w - 16, VIVO.h - 16) {
    legno(tavolo_);
    foglio_bianco(tavolo_, VIVO, 0.92, 610), foglio_bianco(tavolo_, SCHIZZO, 0.84, 620), foglio_bianco(tavolo_, CURVE, 0.88, 630), foglio_bianco(tavolo_, FOGLIO, 0.90, 640);
    p_ = std::make_unique<Pittore>(vivo_, pal_);
    aereo(a);
}

void BancoLeve::aereo(int a) {
    aereo_ = a;
    const auto& te = Teatro::piave();
    const std::string casa = Ordine::scrivi(Compito::campo, a, 0, 0, true, 1).casa;
    basi_.clear();
    for (const auto& c : te.campi) if (c.nome == casa) basi_.push_back(Base::apri(c));
    v_ = std::make_unique<Velivolo>(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(a) + ".toml"), 5));
    posa_a_terra(*v_, basi_[0].partenza(), basi_[0].prua()), v_->spegni_e_raffredda();
    m_ = std::make_unique<Modello>(Modello::costruisci(Velivolo::costruisci(v_->scheda())));
}

void BancoLeve::rumore(Specie s, double p, double fr) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

Leve::Attaccata* BancoLeve::mia() {
    auto& a = leve_.attaccate();
    if (a.empty()) return nullptr;
    quale_ = std::clamp(quale_, 0, static_cast<int>(a.size()) - 1);
    return &a[S(quale_)];
}
const Profilo& BancoLeve::profilo() const {
    const auto& a = leve_.attaccate();
    if (!a.empty()) return a[S(std::clamp(quale_, 0, static_cast<int>(a.size()) - 1))].profilo;
    return leve_.libreria()[S(std::clamp(preset_, 0, static_cast<int>(leve_.libreria().size()) - 1))];
}

void BancoLeve::regola(int d) {        // ciò che le frecce di lato cambiano, secondo la riga
    auto* a = mia();
    const int n = static_cast<int>(leve_.libreria().size());
    if (voce_ == 0) {
        if (const int k = static_cast<int>(leve_.attaccate().size()); k > 1) quale_ = (quale_ + d + k) % k, preset_ = -1;
        return;
    }
    if (voce_ == 1) {
        if (preset_ < 0) {             // si comincia da quello che c'è
            preset_ = 0;
            if (a) for (int i = 0; i < n; ++i) if (leve_.libreria()[S(i)].file == a->profilo.file) preset_ = i;
        }
        preset_ = (preset_ + d + n) % n;
        if (a) leve_.profilo(quale_, preset_), di("profilo cambiato: S lo tiene per questo apparecchio");
        return;
    }
    if (del_topo() >= 0) {
        if (!topo_) return;
        topo_->regola(del_topo(), d), rumore(Specie::tasto, 0.3);
        if (!dove_topo_.empty() && !topo_->salva(dove_topo_)) di("la scelta vale adesso, ma non si è salvata");
        return;
    }
    if (!a || voce_ - 2 >= ASSI_DI_VOLO) return;
    Asse& x = a->profilo.assi[S(voce_ - 2)];
    if (x.da.che == Presa::Che::niente) return;
    if (campo_ == 0) x.zona = std::clamp(x.zona + 0.01 * d, 0.0, 0.40);
    if (campo_ == 1) x.curva = std::clamp(x.curva + 0.05 * d, 0.0, 1.0);
    if (campo_ == 2) x.corsa = std::clamp(x.corsa + 0.05 * d, 0.30, 1.0);
}

void BancoLeve::assegna(Presa p) {
    auto* a = mia();
    stato_ = Stato::fermo;
    if (!a || p.che == Presa::Che::niente) return;
    const Funzione f_ = static_cast<Funzione>(voce_ - 2);
    if (voce_ - 2 < ASSI_DI_VOLO && p.che != Presa::Che::asse) { if (guida_ >= 0) stato_ = Stato::aspetta, leve_.a_riposo(quale_), scade_ = t_ + 6; return di("qui ci vuole una leva, non un pulsante"); }
    if (voce_ - 2 < ASSI_DI_VOLO) {
        // si chiede di spingere a destra, indietro, piede destro, avanti tutto: da lì si capisce il verso
        a->profilo.assegna(f_, p);
        Asse& x = a->profilo.assi[S(voce_ - 2)];
        x.curva = f_ == Funzione::manetta ? 0.0 : 0.25;
    } else a->profilo.assegna(f_, p);
    a->profilo.provato = true;
    rumore(Specie::tasto, 0.4), di(std::string(dicitura(f_)) + ": " + a->profilo.presa_di(f_, a->p.marca));
    if (guida_ >= 0) stato_ = Stato::aspetta, lascia_ = true;       // prima si lascia andare, poi si chiede il prossimo
}

// ---------------------------------------------------------------- l'archivio dei profili, e la guida

namespace {
constexpr Funzione GUIDA[]{Funzione::rollio, Funzione::beccheggio, Funzione::imbardata, Funzione::manetta, Funzione::fuoco, Funzione::bomba, Funzione::taglia, Funzione::sinistra, Funzione::destra, Funzione::sopra, Funzione::strumenti, Funzione::dietro,
                           Funzione::vista, Funzione::ginocchio, Funzione::motore, Funzione::posto, Funzione::gesti, Funzione::lento, Funzione::svelto, Funzione::automatico, Funzione::rientro, Funzione::rapporto};
constexpr int IN_VISTA = 27, RIGA_ARCHIVIO = 14, SCAFFALE = FOGLIO.y + 72;
}

std::vector<int> BancoLeve::scaffale() const {
    std::vector<int> v;
    for (int giro = 0; giro < 2; ++giro) for (int i = 0; i < static_cast<int>(leve_.libreria().size()); ++i) if (leve_.libreria()[S(i)].di_serie == (giro == 1)) v.push_back(i);
    return v;
}
std::string BancoLeve::nome_proposto() const { return nome_file(leve_.libreria()[S(scaffale()[S(riga_)])].nome) + ".toml"; }
void BancoLeve::esporta(const std::string& p) { di(leve_.esporta(scaffale()[S(riga_)], p) ? "scritto in " + p : "non si è potuto scrivere lì"); }
void BancoLeve::ricevi(const std::string& p) {
    std::string perche;
    const int k = leve_.importa(p, perche);
    if (k < 0) return di("non si può prendere: " + perche);
    stato_ = Stato::archivio, guida_ = -1;
    const auto v = scaffale();
    for (int i = 0; i < static_cast<int>(v.size()); ++i) if (v[S(i)] == k) riga_ = i;
    rumore(Specie::timbro, 0.5), di("arrivato: " + leve_.libreria()[S(k)].nome + ". Invio lo mette sull'apparecchio");
}
void BancoLeve::scrivi(const std::string& s) {
    if (stato_ != Stato::nome) return;
    std::size_t n = 0;
    for (const char c : penna_) n += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    for (std::size_t i = 0; i < s.size() && n < 40;) {
        std::size_t k = i + 1;
        while (k < s.size() && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) ++k;
        if (static_cast<unsigned char>(s[i]) >= 32 && s[i] != 127) penna_ += s.substr(i, k - i), ++n, rumore(Specie::tasto, 0.2, 480);
        i = k;
    }
}
void BancoLeve::prossimo_della_guida() {
    if (guida_ < 0) return;
    if (++guida_ >= static_cast<int>(std::size(GUIDA))) return guida_ = -1, stato_ = Stato::fermo, di("finito: S salva il profilo");
    voce_ = 2 + static_cast<int>(GUIDA[guida_]), segui(), stato_ = Stato::aspetta, scade_ = t_ + 6, leve_.a_riposo(quale_);
}

bool BancoLeve::premi_archivio(Tasto k) {
    const auto v = scaffale();
    const int n = static_cast<int>(v.size());
    riga_ = std::clamp(riga_, 0, n - 1);
    const int qui = v[S(riga_)];
    const bool mio = !leve_.libreria()[S(qui)].di_serie;
    auto* a = mia();
    if (stato_ == Stato::nome) {
        if (k == Tasto::cancella || k == Tasto::toglie) {
            while (!penna_.empty() && (static_cast<unsigned char>(penna_.back()) & 0xC0) == 0x80) penna_.pop_back();
            if (!penna_.empty()) penna_.pop_back();
        } else if (k == Tasto::esci) stato_ = Stato::archivio;
        else if (k == Tasto::scegli) {
            while (!penna_.empty() && penna_.back() == ' ') penna_.pop_back();
            if (penna_.empty()) return di("ci vuole un nome"), true;
            stato_ = Stato::archivio;
            int fatto = qui;
            if (da_ == -2) { if (!leve_.rinomina(qui, penna_)) return di("il nome non si è potuto cambiare"), true; }
            else if (fatto = leve_.crea(da_, penna_, a ? quale_ : -1); fatto < 0) return di("il profilo non si è potuto scrivere"), true;
            const auto w = scaffale();
            for (int i = 0; i < static_cast<int>(w.size()); ++i) if (w[S(i)] == fatto) riga_ = i;
            preset_ = fatto;
            rumore(Specie::timbro, 0.5), di(da_ == -2 ? "ha cambiato nome" : a ? "fatto, ed è già sull'apparecchio: Esc, poi G vi guida comando per comando" : "fatto: attaccate l'apparecchio per assegnare i comandi");
        }
        return true;
    }
    if (k != Tasto::toglie) butta_ = -1;
    switch (k) {
        case Tasto::su: riga_ = (riga_ + n - 1) % n, rumore(Specie::tasto, 0.3); break;
        case Tasto::giu: riga_ = (riga_ + 1) % n, rumore(Specie::tasto, 0.3); break;
        case Tasto::prima: riga_ = std::max(0, riga_ - 10); break;
        case Tasto::dopo: riga_ = std::min(n - 1, riga_ + 10); break;
        case Tasto::esci: case Tasto::archivio: stato_ = Stato::fermo; break;
        case Tasto::scegli:
            preset_ = qui;
            if (!a) { di("si guarda soltanto: non c'è un apparecchio attaccato"); break; }
            if (leve_.libreria()[S(qui)].pad != (a->p.tipo == Periferica::Tipo::pad)) { di(a->p.tipo == Periferica::Tipo::pad ? "questo è per un joystick, e il vostro è un gamepad" : "questo è per un gamepad, e il vostro è un joystick"); break; }
            leve_.scegli(quale_, qui), stato_ = Stato::fermo, rumore(Specie::timbro, 0.4), di("messo: resta il suo anche la prossima volta");
            break;
        case Tasto::nuovo: da_ = qui, penna_ = leve_.libreria()[S(qui)].nome.substr(0, 30) + " mio", stato_ = Stato::nome; break;
        case Tasto::vuoto: da_ = -1, penna_ = "Il mio joystick", stato_ = Stato::nome; break;
        case Tasto::rinomina:
            if (!mio) di("quelli del gioco restano com'erano: N ne fa una copia vostra");
            else da_ = -2, penna_ = leve_.libreria()[S(qui)].nome, stato_ = Stato::nome;
            break;
        case Tasto::toglie:
            if (!mio) { di("quelli del gioco non si buttano"); break; }
            if (butta_ != qui) { butta_ = qui, di("ancora una volta, e va nel cestino della cartella"); break; }
            butta_ = -1, di(leve_.butta(qui) ? "è nel cestino, dentro la cartella" : "non si è potuto spostare"), preset_ = -1, riga_ = std::max(0, std::min(riga_, n - 2)), rumore(Specie::carta, 0.4);
            break;
        case Tasto::importa: chiede_ = Chiede::importa; break;
        case Tasto::esporta: chiede_ = Chiede::esporta; break;
        case Tasto::cartella: chiede_ = Chiede::cartella; break;
        default: break;
    }
    return true;
}

void BancoLeve::disegna_archivio(Tela& t) {
    const auto v = scaffale();
    const int n = static_cast<int>(v.size()), x0 = FOGLIO.x + 16, x1 = FOGLIO.x + FOGLIO.w - 14, cx = FOGLIO.x + FOGLIO.w / 2;
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    riga_ = std::clamp(riga_, 0, n - 1), cima_ = std::clamp(cima_, std::max(0, riga_ - IN_VISTA + 1), std::min(riga_, std::max(0, n - IN_VISTA)));
    testo(t, titolo_, cx, FOGLIO.y + 12, "PROFILI", VERDE.in(2), Allinea::centro);
    testo(t, piccolo_, cx, FOGLIO.y + 42, taglia(piccolo_, avviso_t_ > 0 ? avviso_ : "spuntato quello in uso, in rosso quelli per il vostro", x1 - x0), avviso_t_ > 0 ? ROSSO.in(3) : grigio, Allinea::centro);
    t.linea_orizzontale(x0, x1, FOGLIO.y + 60, grigio);
    const auto* a = mia();
    const int uso = leve_.in_uso(quale_);
    for (int i = cima_; i < std::min(n, cima_ + IN_VISTA); ++i) {
        const Profilo& p = leve_.libreria()[S(v[S(i)])];
        const int y = SCAFFALE + (i - cima_) * RIGA_ARCHIVIO;
        if (i == riga_) t.rettangolo_pieno(x0 - 6, y - 3, x1 - x0 + 10, RIGA_ARCHIVIO - 1, TELA.in(8));
        const bool suo = a && p.adatto(a->p) > 2;
        if (v[S(i)] == uso) linea_spessa(t, x0, y + 4, x0 + 2, y + 7, VERDE.in(3), 2), linea_spessa(t, x0 + 2, y + 7, x0 + 7, y - 1, VERDE.in(3), 2);
        if (i == riga_ && stato_ == Stato::nome) {
            const std::string s = da_ == -2 ? "" : da_ < 0 ? "nuovo: " : "copia: ";
            t.rettangolo_pieno(x0 + 10, y - 2, x1 - x0 - 8, RIGA_ARCHIVIO - 3, TELA.in(11));
            const int fine = medio_.disegna(t, x0 + 12, y - 1, s + penna_, ink);
            if (std::fmod(t_, 0.9) < 0.5) t.linea_verticale(fine + 1, y - 1, y + 8, ROSSO.in(3));
            continue;
        }
        testo(t, medio_, x0 + 12, y - 1, taglia(medio_, p.nome, 236), suo ? ROSSO.in(2) : ink), testo(t, piccolo_, x1, y, p.di_serie ? "del gioco" : "vostro", p.di_serie ? grigio : VERDE.in(2), Allinea::destra);
    }
    int y = SCAFFALE + IN_VISTA * RIGA_ARCHIVIO + 1;
    t.linea_orizzontale(x0, x1, y, grigio), y += 6;
    for (int q = 0; const auto& s : a_capo(piccolo_, leve_.libreria()[S(v[S(riga_)])].nota, x1 - x0)) if (q < 2) testo(t, piccolo_, x0, y + 10 * q++, s, CUOIO.in(1));
    const char* const A[]{"Invio: usa questo    N: copia con un nome    V: nuovo, vuoto", "M: cambia nome    Canc: butta    I: importa    E: esporta    O: cartella"};
    for (int q = 0; q < 2; ++q) testo(t, piccolo_, cx, FOGLIO.y + FOGLIO.h - 26 + 11 * q, stato_ == Stato::nome ? (q ? "" : "scrivete il nome, poi Invio") : A[q], grigio, Allinea::centro);
}

bool BancoLeve::premi(Tasto k) {
    auto* a = mia();
    if (stato_ == Stato::archivio || stato_ == Stato::nome) return premi_archivio(k);
    if (stato_ == Stato::aspetta && guida_ >= 0 && k != Tasto::esci) {        // Invio: questo non ce l'ho, avanti
        if (k == Tasto::scegli || k == Tasto::giu) prossimo_della_guida();
        return true;
    }
    if (stato_ != Stato::fermo) {
        if (k == Tasto::esci) return guida_ = -1, stato_ = Stato::fermo, di("lasciato com'era"), true;
        if (k == Tasto::scegli && a && stato_ == Stato::estremi) return stato_ = Stato::centro, di("adesso lasciate andare tutto, poi Invio"), true;
        if (k == Tasto::scegli && a && stato_ == Stato::centro) {
            int presi = 0;
            for (auto& x : a->profilo.assi) {
                if (x.da.che != Presa::Che::asse || x.contro.che != Presa::Che::niente || S(x.da.n) >= basso_.size()) continue;
                const double b = basso_[S(x.da.n)], c = alto_[S(x.da.n)], m = a->p.assi[S(x.da.n)];
                if (c - b < 0.3) continue;                             // non l'hanno mossa: resta come prima
                const bool gas = &x == &a->profilo.assi[S(static_cast<int>(Funzione::manetta))];
                x.minimo = b, x.massimo = c, x.centro = gas || m <= b + 0.05 || m >= c - 0.05 ? (b + c) / 2 : m, ++presi;
            }
            stato_ = Stato::fermo, leve_.a_riposo(quale_), di(presi ? f("tarate %.0f leve: S per tenerle", presi) : std::string("nessuna leva si è mossa"));
            return true;
        }
        return true;
    }
    switch (k) {
        case Tasto::esci: return false;
        case Tasto::su: voce_ = (voce_ + VOCI - 1) % VOCI, rumore(Specie::tasto, 0.3); break;
        case Tasto::giu: voce_ = (voce_ + 1) % VOCI, rumore(Specie::tasto, 0.3); break;
        case Tasto::prima: regola(-1); break;
        case Tasto::dopo: regola(1); break;
        case Tasto::archivio: {
            stato_ = Stato::archivio, butta_ = -1, rumore(Specie::carta, 0.4);
            const auto v = scaffale();
            for (int i = 0, uso = a ? leve_.in_uso(quale_) : preset_; i < static_cast<int>(v.size()); ++i) if (v[S(i)] == uso) riga_ = i;
            return true;
        }
        case Tasto::guida:
            if (!a) di("prima attaccate un apparecchio");
            else guida_ = 0, voce_ = 2 + static_cast<int>(GUIDA[0]), segui(), stato_ = Stato::aspetta, scade_ = t_ + 6, leve_.a_riposo(quale_);
            break;
        case Tasto::nuovo: case Tasto::vuoto: case Tasto::rinomina: case Tasto::importa: case Tasto::esporta: case Tasto::cartella: case Tasto::cancella: break;
        case Tasto::campo: campo_ = (campo_ + 1) % 3; break;
        case Tasto::scegli:
            if (del_topo() >= 0) regola(1);
            else if (!a && voce_ == 1) return premi(Tasto::archivio);
            else if (!a) di("prima attaccate un apparecchio");
            else if (voce_ == 1) return premi(Tasto::archivio);
            else if (voce_ < 2) regola(1);
            else stato_ = Stato::aspetta, scade_ = t_ + 6, leve_.a_riposo(quale_);
            break;
        case Tasto::toglie:
            if (a && voce_ >= 2 && voce_ < TOPO) a->profilo.togli(static_cast<Funzione>(voce_ - 2)), di("tolto");
            break;
        case Tasto::inverti:
            if (a && voce_ >= 2 && voce_ - 2 < ASSI_DI_VOLO) if (auto& x = a->profilo.assi[S(voce_ - 2)]; x.da.che == Presa::Che::asse) {
                if (x.contro.che != Presa::Che::niente) std::swap(x.da, x.contro);
                else x.da.verso = -x.da.verso;
                di("verso rovesciato");
            }
            break;
        case Tasto::calibra:
            if (!a) di("prima attaccate un apparecchio");
            else if (a->p.tipo == Periferica::Tipo::pad) di("i gamepad sono già tarati");
            else stato_ = Stato::estremi, basso_ = alto_ = a->p.assi, di("portate ogni leva da un fondo corsa all'altro, poi Invio");
            break;
        case Tasto::salva:
            if (const std::string dove = leve_.salva(quale_); a) di(dove.empty() ? "il profilo non si è salvato" : "salvato: la prossima volta si trova già così"), rumore(Specie::carta, 0.3);
            break;
    }
    segui();
    return true;
}

void BancoLeve::segui() {
    if (voce_ < 2) prima_riga_ = 0;
    else prima_riga_ = std::clamp(prima_riga_, std::max(0, voce_ - RIGHE + 1), std::max(0, std::min(voce_ - 1, VOCI - RIGHE)));
}

void BancoLeve::clicca(int x, int y) {
    if (x < FOGLIO.x || x >= FOGLIO.x + FOGLIO.w) return;
    if (stato_ == Stato::archivio) {
        const int r = (y - SCAFFALE + 3) / RIGA_ARCHIVIO;
        if (y < SCAFFALE - 3 || r >= IN_VISTA || cima_ + r >= static_cast<int>(leve_.libreria().size())) return;
        if (cima_ + r == riga_) premi(Tasto::scegli);
        else riga_ = cima_ + r, butta_ = -1, rumore(Specie::tasto, 0.3);
        return;
    }
    if (stato_ != Stato::fermo) return;
    const int r = (y - PRIMA + 3) / PASSO_RIGA + prima_riga_;
    if (y < PRIMA - 3 || r >= std::min(VOCI, prima_riga_ + RIGHE)) return;
    if (r >= TOPO) voce_ = r, regola(x < FOGLIO.x + FOGLIO.w - 62 ? -1 : 1);
    else if (r == voce_ && r >= 2) premi(Tasto::scegli);
    else if (voce_ = r; r < 2) regola(x < FOGLIO.x + 90 ? -1 : 1);
}

void BancoLeve::avanza(double dt) {
    t_ += dt, avviso_t_ = std::max(0.0, avviso_t_ - dt);
    auto* a = mia();
    ora_ = Tasti{};
    leve_.in(ora_);
    if (ora_.manetta_a >= 0) gas_ = ora_.manetta_a;
    else if (a && a->profilo.assi[3].da.che == Presa::Che::asse && S(a->profilo.assi[3].da.n) < a->p.assi.size()) gas_ = a->profilo.assi[3].leva(a->p.assi[S(a->profilo.assi[3].da.n)]);
    else gas_ = std::clamp(gas_ + ora_.manetta * dt * 0.7, 0.0, 1.0);
    const auto va = [&](double& x, double m) { x += std::clamp(m - x, -dt * 9, dt * 9); };
    va(v_->alettoni, ora_.rollio), va(v_->equilibratore, ora_.beccheggio), va(v_->timone, ora_.imbardata);
    if (stato_ == Stato::aspetta && lascia_) {
        if (!a) stato_ = Stato::fermo, guida_ = -1, lascia_ = false;
        else if (leve_.mossa(quale_).che == Presa::Che::niente || (voce_ - 2 == static_cast<int>(Funzione::manetta) && t_ > scade_)) lascia_ = false, prossimo_della_guida();
    } else if (stato_ == Stato::aspetta) {
        if (!a) stato_ = Stato::fermo, guida_ = -1;
        else if (const Presa p = leve_.mossa(quale_); p.che != Presa::Che::niente && scade_ - t_ < 5.7) scade_ = t_ + 1.5, assegna(p);
        else if (guida_ >= 0) { if (t_ > scade_) scade_ = t_ + 6; }      // chi si fa guidare ha tutto il tempo
        else if (t_ > scade_) stato_ = Stato::fermo, di("non si è mosso niente");
    }
    if (stato_ == Stato::estremi && a)
        for (std::size_t i = 0; i < a->p.assi.size() && i < basso_.size(); ++i) basso_[i] = std::min(basso_[i], a->p.assi[i]), alto_[i] = std::max(alto_[i], a->p.assi[i]);
    suono_.t = t_, suono_.impulsi.swap(rumori_), rumori_.clear(), suono_.soffi.clear();
    suono_.soffi.push_back({9001, Timbro::fronte, 0.03f, 48, 1, {}});
}

// L'apparecchio, disegnato: si accende ciò che si preme e si inclina ciò che si muove
void BancoLeve::apparecchio(Tela& t, Rettangolo r) {
    const Profilo& pr = profilo();
    const auto* a = mia();
    const auto asse = [&](int f_) {
        const Asse& x = pr.assi[S(f_)];
        if (!a || x.da.che != Presa::Che::asse || S(x.da.n) >= a->p.assi.size()) return 0.0;
        if (x.contro.che == Presa::Che::asse && S(x.contro.n) < a->p.assi.size()) return a->p.assi[S(x.da.n)] - a->p.assi[S(x.contro.n)];
        return std::clamp(a->p.assi[S(x.da.n)], -1.0, 1.0) * (x.da.verso < 0 ? -1 : 1);
    };
    const auto giu = [&](int n) { return a && S(n) < a->p.tasti.size() && a->p.tasti[S(n)]; };
    const int cappello = a && !a->p.cappelli.empty() ? a->p.cappelli[0] : 0, tasti = a ? static_cast<int>(a->p.tasti.size()) : 12;
    const double cx = r.x + r.w / 2.0, by = r.y + r.h - 16.0, rx = asse(0), ry = asse(1), rz = asse(2);
    const std::uint8_t ink = NERO.in(1);
    if (pr.pad) {                      // il pad, visto da sopra
        const double px = cx, py = r.y + 100;
        for (int s = -1; s <= 1; s += 2) {                       // le impugnature
            for (int giro_ = 0; giro_ < 2; ++giro_)              // prima l'orlo, poi il corpo
                for (int k = 0; k < 40; ++k) {
                    const double u = k / 39.0, x = px + s * (70 + 20 * u * u), y = py + 2 + 66 * u, q = 30 - 9 * u;
                    if (giro_) bottone(t, x, y, q, NERO, 0.60 - 0.10 * u, false, false);
                    else bottone(t, x, y, q + 1.2, NERO, -1, false, false);
                }
            lastra(t, px + s * 74 - 24, py - 58, px + s * 74 + 24, py - 44, 6, METALLO, giu(s < 0 ? 9 : 10) ? 0.95 : 0.35);
        }
        lastra(t, px - 98, py - 46, px + 98, py + 30, 26, NERO, 0.62);
        const bool sony = (a ? a->p.marca : pr.sagoma) == "playstation";
        const double lx = sony ? -36 : -66, ly = sony ? 20 : -14, dx = sony ? -66 : -34, dy = sony ? -14 : 14;
        for (int k = 0; k < 4; ++k) {                            // la croce
            static const int CX[]{0, 0, -1, 1}, CY[]{-1, 1, 0, 0};
            lastra(t, px + dx + CX[k] * 10 - 5, py + dy + CY[k] * 10 - 5, px + dx + CX[k] * 10 + 5, py + dy + CY[k] * 10 + 5, 2, giu(11 + k) ? FUOCO : NERO, giu(11 + k) ? 0.8 : 0.35);
        }
        const auto levetta = [&](double x, double y, double mx, double my, bool p) { bottone(t, x, y, 16, NERO, 0.25, false), bottone(t, x + 6 * mx, y + 6 * my, 11, p ? FUOCO : NERO, 0.85, p); };
        const auto g = [&](int n) { return a && S(n) < a->p.assi.size() ? a->p.assi[S(n)] : 0.0; };
        levetta(px + lx, py + ly, g(0), g(1), giu(7)), levetta(px - (sony ? lx : -34), py + (sony ? ly : 14), g(2), g(3), giu(8));
        static const int BX[]{0, 1, -1, 0}, BY[]{1, 0, 0, -1};
        static const Rampa COL[]{VERDE, ROSSO, ACQUA, OCRA};
        for (int k = 0; k < 4; ++k) bottone(t, px + 66 + 13 * BX[k], py - 14 + 13 * BY[k], 6.5, sony ? METALLO : COL[k], 0.55, giu(k));
        bottone(t, px - 14, py - 14, 4, METALLO, 0.5, giu(4)), bottone(t, px + 14, py - 14, 4, METALLO, 0.5, giu(6));
        for (int s = 0; s < 2; ++s) {                            // i grilletti, due colonnine
            const int gx = static_cast<int>(px) + (s ? 118 : -126), h = static_cast<int>(50 * std::clamp(g(4 + s), 0.0, 1.0));
            t.cornice(gx, static_cast<int>(py) - 50, 8, 52, ink), t.rettangolo_pieno(gx + 1, static_cast<int>(py) + 1 - h, 6, h, ROSSO.in(4));
        }
        return;
    }
    if (pr.sagoma == "pedaliera") {
        for (int s = -1; s <= 1; s += 2) {
            const double y = r.y + 96 - s * 26 * rz, x = cx + s * 60;
            t.linea(static_cast<int>(cx), r.y + 96, static_cast<int>(x), static_cast<int>(y), ink), lastra(t, x - 26, y - 34, x + 26, y + 34, 8, METALLO, 0.55);
            for (int k = -2; k <= 2; ++k) t.linea_orizzontale(static_cast<int>(x) - 18, static_cast<int>(x) + 18, static_cast<int>(y) + 11 * k, METALLO.in(2));
        }
        return;
    }
    const auto quadrante = [&](double x, double y, double h) {   // la manetta nella sua feritoia
        lastra(t, x - 9, y - h, x + 9, y, 4, NERO, 0.45);
        t.rettangolo_pieno(static_cast<int>(x) - 2, static_cast<int>(y - h) + 5, 4, static_cast<int>(h) - 10, NERO.in(0));
        lastra(t, x - 13, y - 12 - (h - 24) * gas_ - 5, x + 13, y - 12 - (h - 24) * gas_ + 5, 3, METALLO, 0.75);
    };
    if (pr.sagoma == "manetta") {
        lastra(t, cx - 80, r.y + 24, cx + 80, by, 10, METALLO, 0.40), quadrante(cx - 28, by - 14, 120), quadrante(cx + 28, by - 14, 120);
        return;
    }
    const bool airbus = pr.sagoma == "sidestick", hotas = pr.sagoma == "hotas";
    const double sx = hotas ? cx - 50 : cx, mezza = airbus ? 112 : 96;
    lastra(t, sx - mezza, by - 74, sx + mezza, by, 14, airbus ? CIELO : NERO, airbus ? 0.42 : 0.50);          // la base
    lastra(t, sx - mezza + 6, by - 68, sx + mezza - 6, by - 8, 10, airbus ? CIELO : NERO, airbus ? 0.48 : 0.58);
    // i pulsanti della base: metà di qua, metà di là; quelli dell'impugnatura sono i primi quattro
    const int della_base = std::clamp(tasti - 4, 0, 12);
    for (int k = 0; k < della_base; ++k) {
        const int lato = k < (della_base + 1) / 2 ? -1 : 1, q = lato < 0 ? k : k - (della_base + 1) / 2;
        const double y = by - 52 + 23 * (q / 3), dritto = lato < 0 ? sx - mezza + 19 + 19 * (q % 3) : sx + mezza - 57 + 19 * (q % 3);
        bottone(t, dritto, y, 8, METALLO, 0.55, giu(4 + k));
        testo(t, piccolo_, static_cast<int>(dritto) + 1, static_cast<int>(y) - 4, std::to_string(5 + k), giu(4 + k) ? NERO.in(0) : NERO.in(1), Allinea::centro);
    }
    if (hotas) lastra(t, cx + 74, by - 96, cx + 150, by, 10, NERO, 0.50), quadrante(cx + 112, by - 8, 84);
    else lastra(t, sx - 30, by - 13, sx + 30, by - 5, 3, NERO, 0.35), lastra(t, sx - 27 + 48 * gas_, by - 17, sx - 21 + 48 * gas_, by - 1, 2, METALLO, 0.8);   // la levetta del gas, sul fianco vicino a chi guarda
    // il soffietto, e l'impugnatura che si inclina e si torce
    const double tx = sx + 26 * rx, ty = by - 148 + 12 * ry, ang = 0.28 * rx, giro = 0.5 * rz;
    for (int k = 0; k < 7; ++k) bottone(t, sx + 3.2 * rx * k * 0.5, by - 52 - 5.0 * k + 0.35 * k * ry, 25 - 2.4 * k, NERO, 0.30 + 0.05 * (k % 2), false);
    const auto pt = [&](double u, double w) { return std::pair{tx + u * std::cos(ang) - w * std::sin(ang), ty + u * std::sin(ang) + w * std::cos(ang)}; };   // u di lato, w in giù lungo l'impugnatura
    for (int giro_ = 0; giro_ < 2; ++giro_) for (int k = 0; k <= 56; ++k) {    // la presa: più larga in alto, coi solchi delle dita
        const double w = 74 - k * 1.45, largo = 12 + 3.5 * liscio(30, 0, w) + 1.2 * std::sin(w * 0.42) * (w > 16 && w < 60);
        const auto [x, y] = pt(6 * giro * (1 - w / 74), w);
        if (giro_) bottone(t, x, y, largo, METALLO, 0.26 + 0.05 * giro, false, false);
        else bottone(t, x, y, largo + 1.2, NERO, -1, false, false);
    }
    const auto [gx, gy] = pt(14 + 4 * giro, 14);                 // il grilletto, sul davanti: si vede di taglio
    lastra(t, gx - 3, gy - 9, gx + 4 - (giu(0) ? 3 : 0), gy + 9, 3, giu(0) ? FUOCO : METALLO, giu(0) ? 0.85 : 0.7);
    const auto [rx_, ry_] = pt(6 + 6 * giro, -8);
    bottone(t, rx_, ry_, 5.5, ROSSO, 0.55, giu(1));
    const auto [ax, ay] = pt(-11 + 6 * giro, 12);
    bottone(t, ax, ay, 4, METALLO, 0.55, giu(2));
    const auto [bx, b_y] = pt(5 + 6 * giro, 12);
    bottone(t, bx, b_y, 4, METALLO, 0.55, giu(3));
    const auto [hx, hy] = pt(-6 + 6 * giro, -6);                 // il cappello
    bottone(t, hx, hy, 6.5, NERO, 0.30, false);
    bottone(t, hx + 2.5 * ((cappello & 2 ? 1 : 0) - (cappello & 8 ? 1 : 0)), hy + 2.5 * ((cappello & 4 ? 1 : 0) - (cappello & 1 ? 1 : 0)), 3.6, METALLO, 0.8, cappello != 0);
    // le chiamate, a penna
    const auto chiama = [&](double x, double y, int qx, int qy, const std::string& s, bool a_destra) {
        t.linea(static_cast<int>(x), static_cast<int>(y), qx, qy, ink), t.linea_orizzontale(a_destra ? qx : qx - 8, a_destra ? qx + 8 : qx, qy, ink);
        testo(t, piccolo_, a_destra ? qx + 11 : qx - 11, qy - 4, s, ink, a_destra ? Allinea::sinistra : Allinea::destra);
    };
    const auto nome = [&](Presa p) {                            // che cosa fa quel comando
        for (int k = ASSI_DI_VOLO; k < FUNZIONI; ++k) for (const auto& q : pr.tasti[S(k)]) if (q == p) return std::string(dicitura(static_cast<Funzione>(k)));
        return std::string("libero");
    };
    const int dx = static_cast<int>(sx) + 62, sin = static_cast<int>(sx) - 46, su = r.y + 14;
    chiama(rx_ + 5, ry_, dx, su + 8, "2  " + nome({Presa::Che::tasto, 1, 0}), true);
    chiama(gx + 3, gy, dx, su + 28, "1  " + nome({Presa::Che::tasto, 0, 0}), true);
    chiama(bx + 3, b_y + 2, dx, su + 48, "4  " + nome({Presa::Che::tasto, 3, 0}), true);
    chiama(ax - 3, ay, sin, su + 48, nome({Presa::Che::tasto, 2, 0}) + "  3", false);
    if (pr.presa_di(Funzione::strumenti).find("cappello") != std::string::npos) chiama(hx - 6, hy, sin, su + 18, "sguardo", false);
}

void BancoLeve::risposta(Tela& t, Rettangolo r) {               // la curva dell'asse scelto, col punto dove si è adesso
    const Profilo& pr = profilo();
    const auto* a = mia();
    const int k = voce_ >= 2 && voce_ - 2 < ASSI_DI_VOLO ? voce_ - 2 : 0;
    const Asse& x = pr.assi[S(k)];
    const std::uint8_t ink = NERO.in(1), griglia = CIELO.in(8);
    const int L = 120, x0 = r.x + (r.w - L) / 2, y0 = r.y + 30;
    testo(t, piccolo_, r.x + r.w / 2, r.y + 12, dicitura(static_cast<Funzione>(k)), ink, Allinea::centro);
    for (int i = 0; i <= 8; ++i) t.linea_verticale(x0 + i * L / 8, y0, y0 + L, griglia), t.linea_orizzontale(x0, x0 + L, y0 + i * L / 8, griglia);
    t.cornice(x0, y0, L + 1, L + 1, ink), t.linea_verticale(x0 + L / 2, y0, y0 + L, CIELO.in(4)), t.linea_orizzontale(x0, x0 + L, y0 + L / 2, CIELO.in(4));
    if (x.da.che != Presa::Che::niente) {
        const bool gas = k == static_cast<int>(Funzione::manetta), due = x.contro.che != Presa::Che::niente;
        const auto y_di = [&](double g) { return gas ? 2 * x.leva(g) - 1 : due ? (Asse{{Presa::Che::asse, 0, 1}, {}, -1, 0, 1, x.zona, x.curva, x.corsa}).leggi(g) : x.leggi(g); };
        double py = 0;
        for (int i = 0; i <= L; ++i) {
            const double yy = y0 + L / 2.0 - y_di(2.0 * i / L - 1) * (L / 2.0 - 1);
            if (i) linea_spessa(t, x0 + i - 1, py, x0 + i, yy, ROSSO.in(3), 2);
            py = yy;
        }
        if (a && S(x.da.n) < a->p.assi.size()) {
            const double g = std::clamp(due && S(x.contro.n) < a->p.assi.size() ? a->p.assi[S(x.da.n)] - a->p.assi[S(x.contro.n)] : a->p.assi[S(x.da.n)], -1.0, 1.0);
            const int qx = x0 + static_cast<int>((g + 1) * L / 2), qy = static_cast<int>(y0 + L / 2.0 - y_di(g) * (L / 2.0 - 1));
            t.linea_verticale(qx, y0 + 1, y0 + L - 1, VERDE.in(3)), bottone(t, qx, qy, 3.5, VERDE, 0.5, false);
        }
    }
    const double val[]{x.zona, x.curva, x.corsa};
    for (int i = 0; i < 3; ++i) {
        const int y = y0 + L + 10 + 14 * i;
        const bool qui = i == campo_ && voce_ >= 2 && voce_ - 2 < ASSI_DI_VOLO;
        if (qui) t.rettangolo_pieno(x0 - 6, y - 3, L + 12, 13, TELA.in(8));
        testo(t, piccolo_, x0, y, CAMPI[i], qui ? ROSSO.in(3) : CUOIO.in(2)), testo(t, piccolo_, x0 + L, y, x.da.che == Presa::Che::niente ? "" : f("%.0f %%", val[i] * 100), ink, Allinea::destra);
    }
}

void BancoLeve::disegna(Tela& t) {
    for (int y = 0; y < ALTEZZA_TELA; ++y) std::memcpy(t.riga(y), tavolo_.riga(y), S(LARGHEZZA_TELA));
    const auto* a = mia();
    const Profilo& pr = profilo();
    // --- l'aereo davanti alle tende, visto da dietro: le superfici mobili si muovono con le leve
    auto& v = *v_;
    const V3 av = v.q.ruota({1, 0, 0}), d = unita(V3{av.x, av.y, 0}), l{-d.y, d.x, 0};
    const double g = aereo_grande(aereo_) ? 2.15 : aereo_biposto(aereo_) ? 1.32 : 1.0;
    Occhio o = Occhio::guarda(v.pos - d * (9.6 * g) + l * (4.6 * g) + V3{0, 0, 3.3 * g}, v.pos - d * (2.0 * g) - l * (0.3 * g) + V3{0, 0, 0.0}, 430);
    o.cx = vivo_.larghezza() / 2.0, o.cy = vivo_.altezza() * 0.50;
    p_->comincia(o, unita(d * -0.35 + l * 0.65 + V3{0, 0, 0.65}));
    prepara_campi(*p_, basi_), paesaggio(*p_, t_), p_->campagna(nullptr), disegna_campi(*p_, basi_, {2, 1, 0}, t_, arredi_);
    p_->ombra_a_terra(v, *m_, basi_[0].quota), p_->aereo(v, *m_), p_->aviatore(v, {1, 0, 0}), p_->contorni();
    for (int y = 0; y < vivo_.altezza(); ++y) std::memcpy(t.riga(VIVO.y + 8 + y) + VIVO.x + 8, vivo_.riga(y), S(vivo_.larghezza()));
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    // sotto la fotografia, che cosa si sta comandando
    struct { const char *meno, *piu; double v; } righe[]{{"rolla a sinistra", "rolla a destra", v.alettoni}, {"il muso scende", "il muso sale", v.equilibratore}, {"muso a sinistra", "muso a destra", v.timone}};
    std::string cosa;
    for (const auto& q : righe) if (std::abs(q.v) > 0.08) cosa += (cosa.empty() ? "" : ",  ") + std::string(q.v > 0 ? q.piu : q.meno);
    if (!cosa.empty()) {
        const int w = medio_.misura(cosa) + 16;
        t.rettangolo_pieno(VIVO.x + 14, VIVO.y + VIVO.h - 30, w, 17, TELA.in(9)), t.cornice(VIVO.x + 14, VIVO.y + VIVO.h - 30, w, 17, ink), testo(t, medio_, VIVO.x + 22, VIVO.y + VIVO.h - 27, cosa, ink);
    }
    apparecchio(t, SCHIZZO), risposta(t, CURVE);
    if (stato_ == Stato::archivio || stato_ == Stato::nome) return disegna_archivio(t);
    // --- il foglio
    const int cx = FOGLIO.x + FOGLIO.w / 2, x0 = FOGLIO.x + 16, x1 = FOGLIO.x + FOGLIO.w - 14;
    testo(t, titolo_, cx, FOGLIO.y + 12, "JOYSTICK E GAMEPAD", VERDE.in(2), Allinea::centro);
    const std::string sotto = stato_ == Stato::aspetta ? std::string(voce_ - 2 == 3 ? "gas tutto avanti" : voce_ - 2 == 0 ? "barra tutta a destra" : voce_ - 2 == 1 ? "barra tutta indietro" : voce_ - 2 == 2 ? "piede destro a fondo" : voce_ - 2 == 4 ? "testa a destra" : voce_ - 2 == 5 ? "testa in alto" : "premete il pulsante") + f("…  %.0f", std::ceil(scade_ - t_))
                              : stato_ == Stato::estremi ? "ogni leva da un fondo corsa all'altro, poi Invio" : stato_ == Stato::centro ? "lasciate andare tutto, poi Invio"
                              : avviso_t_ > 0 ? avviso_ : del_topo() >= 0 ? "il topo non ha bisogno di profili: vale per ogni aereo" : a ? "Invio su una riga, poi si muove il comando" : "nessun apparecchio attaccato: si riconosce da sé appena lo si collega";
    for (int q = 0; const auto& s : a_capo(piccolo_, sotto, FOGLIO.w - 40)) testo(t, piccolo_, cx, FOGLIO.y + 40 + 10 * q++, s, stato_ == Stato::fermo ? grigio : ROSSO.in(3), Allinea::centro);
    t.linea_orizzontale(x0, x1, FOGLIO.y + 66, grigio);
    testo(t, piccolo_, x0 + 178, FOGLIO.y + 74, "tastiera", grigio), testo(t, piccolo_, x1, FOGLIO.y + 74, "apparecchio", grigio, Allinea::destra);
    for (int k = prima_riga_; k < std::min(VOCI, prima_riga_ + RIGHE); ++k) {
        const int y = PRIMA + (k - prima_riga_) * PASSO_RIGA;
        const bool qui = k == voce_;
        if (qui) t.rettangolo_pieno(x0 - 6, y - 3, x1 - x0 + 10, PASSO_RIGA - 1, stato_ == Stato::aspetta && std::fmod(t_, 0.5) < 0.25 ? OCRA.in(9) : TELA.in(8));
        const std::uint8_t c = qui ? ROSSO.in(3) : grigio;
        if (k == 0 || k == 1) {
            testo(t, piccolo_, x0, y, k ? "PROFILO" : "APPARECCHIO", c);
            const std::string s = k ? pr.nome : a ? a->p.nome : "tastiera";
            testo(t, medio_, x1 - (qui ? 10 : 0), y - 1, taglia(medio_, s, x1 - x0 - 96), ink, Allinea::destra);
            if (qui) for (int j = 0; j < 4; ++j) t.linea_verticale(x0 + 78 + j, y + 4 - j, y + 4 + j, ROSSO.in(3)), t.linea_verticale(x1 - j, y + 4 - j, y + 4 + j, ROSSO.in(3));
            continue;
        }
        if (k >= TOPO) {
            static const char* const NOMI[]{"topo: lo sguardo del pilota", "topo: sensibilità", "topo: in alto e in basso"};
            const Topo di_fabbrica;
            const Topo& m = topo_ ? *topo_ : di_fabbrica;
            const std::string s = k == TOPO ? (m.guarda ? "acceso" : "spento") : k == TOPO + 1 ? f("%.0f %%", m.svelto * 100) : m.rovescio ? "rovesciato" : "diritto";
            for (int i = x0 + 150; i < x1 - 78; i += 3) t.pixel(i, y + 8, TERRA.in(7));
            testo(t, piccolo_, x0, y, NOMI[k - TOPO], qui ? ROSSO.in(3) : ink), testo(t, piccolo_, x1 - 36, y, s, qui ? ROSSO.in(3) : CIELO.in(1), Allinea::centro);
            for (int j = 0; j < 4; ++j) t.linea_verticale(x1 - 74 + j, y + 4 - j, y + 4 + j, c), t.linea_verticale(x1 - j, y + 4 - j, y + 4 + j, c);
            continue;
        }
        const Funzione q = static_cast<Funzione>(k - 2);
        const bool viva = k - 2 >= ASSI_DI_VOLO && leve_.tenuta(q);
        for (int i = x0 + 150; i < x1; i += 3) t.pixel(i, y + 8, TERRA.in(7));
        testo(t, piccolo_, x0, y, dicitura(q), viva ? FUOCO.in(5) : qui ? ROSSO.in(3) : ink), testo(t, piccolo_, x0 + 178, y, Tastiera::scrivi(TASTIERA[k - 2]), grigio);
        testo(t, piccolo_, x1, y, taglia(piccolo_, pr.presa_di(q, a ? a->p.marca : ""), 124), viva ? FUOCO.in(5) : CIELO.in(1), Allinea::destra);
    }
    int y = PRIMA + RIGHE * PASSO_RIGA + 4;
    t.linea_orizzontale(x0, x1, y, grigio), y += 6;
    static const char* const DEL_TOPO[]{"Acceso: in volo il topo gira la testa del pilota, che resta dove la si lascia; tasto destro, tasto di mezzo o Inizio la riportano davanti. Dietro l'arma il topo mira, e col tasto destro tenuto giù si guarda altrove senza muoverla.",
                                        "Quanto gira la testa, e quanto si sposta l'arma dell'osservatore, per la stessa corsa del topo.",
                                        "Diritto: il topo in avanti guarda in alto. Rovesciato: in avanti guarda in basso, come la barra."};
    const std::string nota = del_topo() >= 0 ? DEL_TOPO[del_topo()] : voce_ >= 2 ? spiega(static_cast<Funzione>(voce_ - 2)) : pr.nota;
    for (int q = 0; const auto& s : a_capo(piccolo_, nota, x1 - x0)) if (q < 5) testo(t, piccolo_, x0, y + 10 * q++, s, CUOIO.in(1));
    const char* const AIUTO[]{del_topo() >= 0 ? "frecce di lato: cambia, e si salva da sé" : guida_ >= 0 ? "muovete il comando che volete    Invio: questo no, avanti" : "Invio: assegna  Canc: toglie  R: rovescia  Tab, frecce: ritocca", del_topo() >= 0 ? "F2: prova finita" : guida_ >= 0 ? "Esc: basta così" : "P: profili    G: guida    C: calibra    S: salva    F2: fine"};
    for (int q = 0; q < 2; ++q) testo(t, piccolo_, cx, FOGLIO.y + FOGLIO.h - 26 + 11 * q, AIUTO[q], grigio, Allinea::centro);
}

}  // namespace kots
