// Ali di Rame: il gioco con la finestra. Si comincia dalla pagina del titolo.
// ali-di-rame --prova <uscita.bmp> <secondi> [tasti…] gira senza schermo e fotografa. Una missione: «S» e cinque cifre, compito aereo tempo avversari da_terra, poi il seme; con «U» si fotografa il suo ordine.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <exception>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "grafica/figura.hpp"
#include "albo.hpp"
#include "carico.hpp"
#include "carriera.hpp"
#include "duelli.hpp"
#include "scuola.hpp"
#include "titolo.hpp"
#include "editor.hpp"
#include "icone.hpp"
#include "banco_leve.hpp"
#include "enciclopedia.hpp"
#include "leve_sdl.hpp"
#include "foglio_impostazioni.hpp"
#include "impostazioni.hpp"
#include "nucleo/dati.hpp"
#include "ordini.hpp"
#include "salvataggi.hpp"
#include "nucleo/clima.hpp"
#include "piattaforma/altoparlante.hpp"
#include "piattaforma/finestra.hpp"
#include "volo.hpp"

using namespace kots;

static void premi(Volo& v, char c) {
    if (c == 'c' && v.dietro()) return v.china();
    if (v.missione() && c == 'g') return v.gesti();
    if (v.missione() && c >= '1' && c <= '9') return v.gesto(c - '0');
    if (v.missione() && std::strchr("123456789cgm\tbf", c)) return;   // in missione niente trucchi
    if (c >= '1' && c <= '9') v.danno(static_cast<Danno>(c - '1'));
    if (c == 'v') v.vista();
    if (c == 'p') v.automatico();
    if (c == 'c') v.contraerea();
    if (c == 'h') v.aiuto();
    if (c == 'g') v.campo();
    if (c == 'n') v.numeri();
    if (c == 'm') v.tempo();
    if (c == 'r') v.da_capo();
    if (c == 'j') v.ginocchio();
    if (c == ',') v.corri(-1);
    if (c == '.') v.corri(1);
    if (c == '\t') v.ricomincia((v.aereo() + 1) % Volo::QUANTI, v.con_campo());
    if (c == 't') v.cambia_posto();
    if (c == 'u') v.lampada();
    if (c == '\\') v.luci();
    if (c == 'y') v.quale_motore();
    if (c == 'b') v.sfida();
    if (c == 'f') v.dal_campo();
    if (c == 'i') v.motore();
    if (c == 'l') v.rientro();
    if (c == '\b') v.si_lancia();
    if (c == '(' || c == ')') v.persiane(c == ')' ? 1 : -1);
    if (c == '&') v.butta_serbatoio();
    if (c == '^') v.raggi();
}
// La stessa funzione, dal pulsante di una leva
static char lettera(Funzione f) {
    switch (f) {
        case Funzione::vista: return 'v';
        case Funzione::ginocchio: return 'j';
        case Funzione::automatico: return 'p';
        case Funzione::motore: return 'i';
        case Funzione::rientro: return 'l';
        case Funzione::svelto: return '.';
        case Funzione::lento: return ',';
        case Funzione::numeri: return 'n';
        case Funzione::aiuto: return 'h';
        case Funzione::gesti: return 'g';
        case Funzione::posto: return 't';
        case Funzione::lampada: return 'u';
        case Funzione::fari: return '\\';
        case Funzione::un_motore: return 'y';
        case Funzione::paracadute: return '\b';
        case Funzione::persiane_chiudi: return '(';
        case Funzione::persiane_apri: return ')';
        case Funzione::serbatoio_via: return '&';
        default: return 0;
    }
}
static std::string cartella(const char* dentro = "") {   // quella di chi gioca
    static const std::string base = [] {
        char* dove = SDL_GetPrefPath("melchior", CARTELLA);
        const std::string s = dove ? dove : "";
        SDL_free(dove);
        if (s.empty()) return s;
        const auto nuova = std::filesystem::path(s).parent_path();      // SDL ci lascia una sbarra in fondo
        if (const int n = eredita(nuova.parent_path() / CARTELLA_DI_PRIMA, nuova)) std::fprintf(stderr, "ali-di-rame: portate %d cose dalla cartella di prima\n", n);
        return s;
    }();
    return base.empty() ? "" : base + dentro;
}
static void premi(Rapporto& r, char c) {   // le stesse sigle della riga di comando
    using T = Rapporto::Tasto;
    if (c == 'n') r.premi(T::avanti);
    if (c == 'b') r.premi(T::indietro);
    if (c == '+') r.premi(T::vicino);
    if (c == '-') r.premi(T::lontano);
    if (c == 't') r.premi(T::foglio);
    if (c == ' ') r.premi(T::pausa);
    if (c == 'z') r.premi(T::fine);
    if (c == 'a') r.premi(T::capo);
    if (c == '>') r.premi(T::veloce);
    if (c == '<') r.premi(T::lento);
    if (c == '.') r.avanza(1.0);
    if (c == 'l') r.premi(T::lastre);
    if (c == 'x') r.premi(T::raggi);
    if (c == 'c') r.clicca(200, 170);       // dove cade il dito sul tavolo
}
static void premi(Enciclopedia& e, char c) {   // le stesse sigle della riga di comando
    using T = Enciclopedia::Tasto;
    if (c == 'n') e.premi(T::dopo);
    if (c == 'b') e.premi(T::prima);
    if (c == 'v') e.premi(T::vista);
    if (c == 'e') e.premi(T::grande);
    if (c == 'i') e.premi(T::indice);
    if (c == 't') e.premi(T::capitolo);
    if (c == '.') e.premi(T::pezzo_dopo);
    if (c == '+') e.rotella(200, 200, 1);
    if (c == '-') e.rotella(200, 200, -1);
    if (c == '<') e.trascina(200, 200, -40, 0);
    if (c == '>') e.trascina(200, 200, 40, 0);
}
static void premi(Albo& b, char c) {   // le maiuscole si scrivono nella ricerca, il resto sono tasti
    using T = Albo::Tasto;
    static const std::map<char, T> K{{'u', T::su}, {'d', T::giu}, {'<', T::prima}, {'>', T::dopo}, {'t', T::foglio}, {'b', T::pagina_giu}, {'h', T::capo}, {'z', T::fine}, {',', T::parte}, {'.', T::stato}, {'=', T::apri}, {'*', T::destino}};
    if (const auto k = K.find(c); k != K.end()) b.premi(k->second);
    else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) b.scrivi(std::string(1, static_cast<char>(c >= 'A' ? c + 32 : c)));
}
static Scrivania::Fa premi(Scrivania& b, char c) {   // le maiuscole si scrivono nel nome, il resto sono tasti
    using T = Scrivania::Tasto;
    static const std::map<char, T> K{{'u', T::su}, {'d', T::giu}, {'<', T::prima}, {'>', T::dopo}, {'t', T::foglio}, {'b', T::pagina_giu}, {'h', T::pagina_su}, {'=', T::apri}, {'s', T::si}, {'n', T::no}, {'g', T::giorno}, {'w', T::settimana}, {'l', T::licenza}, {'r', T::reparto}, {'c', T::cancella}, {'e', T::esci}};
    if (const auto k = K.find(c); k != K.end()) return b.premi(k->second);
    if (c == '.') b.avanza(1.0);
    if (c >= 'A' && c <= 'Z') b.scrivi(std::string(1, static_cast<char>(c + 32)));
    return Scrivania::Fa::niente;
}
// Il registro e la cartolina in vista, nella cartella dell'utente
static std::string salva(Rapporto& r, const Tavolozza& pal) {
    const std::string dove = cartella();
    if (dove.empty()) return "";
    const std::time_t ora = std::time(nullptr);
    char nome[64];
    std::strftime(nome, sizeof nome, "volo_%Y-%m-%d_%H%M%S", std::localtime(&ora));
    const std::string base = dove + nome;
    if (!r.registro().salva(base + ".volo")) return "";
    if (r.scelto() >= 0) r.cartolina(r.scelto()).salva_bmp(base + "_cartolina.bmp", pal);
    return base + ".volo";
}

// Le mod accese, una sopra l'altra. Una che non regge resta fuori, e il gioco parte lo stesso
static std::vector<std::string> accendi_le_mod() {
    std::vector<std::string> guai;
    const std::string casa = cartella("mod");
    if (cartella().empty()) return guai;
    std::error_code e;
    std::filesystem::create_directories(casa, e);
    const auto elenco = dati::Elenco::leggi(casa + "/accese.txt");
    if (elenco.ordine.empty()) return guai;
    auto tutte = dati::cerca(casa);
    std::vector<std::string> accese;
    for (const auto& id : elenco.ordine) {
        const auto k = std::find_if(tutte.begin(), tutte.end(), [&](const Mod& m) { return m.id == id; });
        if (k == tutte.end()) { guai.push_back("mod «" + id + "»: non c'è più"); continue; }
        if (k->guasti.empty()) dati::prova(*k, accese);
        if (k->guasti.empty()) accese.push_back(k->dove);
        else guai.push_back("mod «" + k->nome + "» lasciata fuori: " + k->guasti[0]);
    }
    dati::accendi(accese);
    return guai;
}
// Una cartella come la vuole SDL_OpenURL: con le sbarre dritte e, su Windows, la terza davanti alla lettera del disco
static std::string indirizzo(std::string p) {
    std::replace(p.begin(), p.end(), '\\', '/');
    return (p.empty() || p[0] != '/' ? "file:///" : "file://") + p;
}

// I pacchetti che si estraggono e basta hanno i dati accanto al programma: ci si sposta lì, e i file dati a mano restano quelli di chi li ha scritti
static std::vector<std::string> accanto(int n, char** a) {
    std::vector<std::string> v(a, a + n);
    namespace fs = std::filesystem;
    if (const char* b = SDL_GetBasePath(); b && fs::path(KOTS_DATI).is_relative()) {
        std::error_code e;
        for (std::size_t i = 1; i < v.size(); ++i) if (v[i][0] != '-' && fs::is_regular_file(v[i], e)) v[i] = fs::absolute(v[i], e).string();
        fs::current_path(b, e);
        if (e || !fs::is_directory(KOTS_DATI, e)) throw std::runtime_error("la cartella «data» deve stare accanto al programma: estraete tutto il pacchetto");
    }
    return v;
}
static int aiuto() {
    std::printf("%s %s\n\n"
                "  ali-di-rame                       si parte dalla pagina del titolo\n"
                "  ali-di-rame --rapporto FILE.volo  si riapre un volo salvato\n"
                "  ali-di-rame --senza-mod           si parte coi dati di serie\n"
                "  ali-di-rame --versione            che versione è\n"
                "  ali-di-rame --aiuto               questa pagina\n", TITOLO, KOTS_VERSIONE);
    return 0;
}
static void allarme(const char* che) {
    std::fprintf(stderr, "ali-di-rame: %s\n", che);
#ifdef _WIN32
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITOLO, che, nullptr);      // lì non c'è un terminale che lo dica
#endif
}

static auto volumi_di(const Impostazioni& imp, bool piano) {
    auto v = imp.volumi();
    if (piano) v[static_cast<std::size_t>(Famiglia::motori)] *= 0.3f;
    return v;
}
static int gioca(int n, char** a, bool& riavvia) try {
    if (n > 1 && std::string(a[1]) == "--versione") return std::printf("%s %s\n", TITOLO, KOTS_VERSIONE), 0;
    if (n > 1 && (std::string(a[1]) == "--aiuto" || std::string(a[1]) == "--help")) return aiuto();
    std::vector<std::string> guai_mod;
    if (n < 2 || std::string(a[1]) == "--rapporto") guai_mod = accendi_le_mod();      // le riprese di prova usano i dati di serie, e così «--senza-mod»
    for (const auto& g : guai_mod) std::fprintf(stderr, "ali-di-rame: %s\n", g.c_str());
    Tela tela;
    const Tavolozza pal = Tavolozza::piave();
    Pittore p(tela, pal);
    Volo v;
    std::unique_ptr<Rapporto> rap;
    if (n > 3 && std::string(a[1]) == "--prova") {   // tasti: «p» «1»… subito; «*» tiene il fuoco; «<» «>» rollio; «^» tira
        if (const char* f = std::getenv("KOTS_SEGNI")) v.ricorda(f);
        std::unique_ptr<Fronte> fr;                     // KOTS_FRONTE: il diario di prova; «-»: il fronte c'è, ma non si scrive
        if (const char* f = std::getenv("KOTS_FRONTE")) fr = std::make_unique<Fronte>(Fronte::leggi(f)), v.ricorda(fr.get(), std::string(f) == "-" ? "" : f);
        Tasti t;
        std::string sul_tavolo;       // dopo «=» i tasti sono quelli del rapporto
        std::string in_fondo;
        int primo = 4;
        if (n > 4 && (a[4][0] == 'S' || a[4][0] == 'U') && std::strlen(a[4]) >= 7) {
            const char* s = a[4];
            int giorno = -1;          // «S0051110:19180616:8.5»: quel giorno, a quell'ora
            double ora = -1;
            int carico = CARICO_DEL_COMANDO;       // «/2» in fondo: il terzo carico di bombe
            if (const char* d = std::strchr(s, '/')) carico = std::atoi(d + 1);
            if (const char* d = std::strchr(s, ':')) {
                const int x = std::atoi(d + 1);
                giorno = giorno_di(x / 10000, std::clamp(x / 100 % 100, 1, 12), std::clamp(x % 100, 1, 31));
                if ((d = std::strchr(d + 1, ':'))) ora = std::atof(d + 1);
            }
            Ordine o = Ordine::scrivi(static_cast<Compito>(std::clamp(s[1] >= 'a' ? s[1] - 'a' + 10 : s[1] - '0', 0, COMPITI - 1)), s[2] >= 'a' ? s[2] - 'a' + 10 : s[2] - '0', s[3] - '0', s[4] - '0', s[5] == '1', static_cast<std::uint64_t>(std::atoi(s + 6)), giorno, ora, carico);
            if (s[0] == 'U') {
                Ordini uff;
                uff.imposta(o.aereo, o.compito, o.tempo, o.avversari, o.da_terra, o.seme, giorno, ora, carico);
                Fronte ieri = Fronte::leggi(std::getenv("KOTS_FRONTE") ? std::getenv("KOTS_FRONTE") : "");
                ieri.porta(uff.ordine().giorno, uff.ordine().solare()), uff.ieri = ieri.ieri(true), uff.guarda(ieri.retrovie(uff.ordine().giorno), uff.ordine().giorno, ieri.terra().comandi, ieri.linea());
                for (int i = 0; i < std::atof(a[3]) * 60; ++i) uff.avanza(1 / 60.0);
                if (n > 5 && a[5][0] == '&') {      // «&ddgd»: il foglio di carico, e i tasti che si premono lì
                    using T = FoglioDiCarico::Tasto;
                    FoglioDiCarico fc(uff.ordine());
                    for (const char* c = a[5] + 1; *c; ++c) fc.premi(*c == 'd' ? T::dopo : *c == 'a' ? T::prima : *c == 'g' ? T::giu : *c == 's' ? T::su : T::regola);
                    fc.aspetta(), fc.disegna(tela), tela.salva_bmp(a[2], fc.tavolozza());
                    return 0;
                }
                uff.disegna(tela), tela.salva_bmp(a[2], uff.tavolozza());
                return 0;
            }
            o.allestimento.aggiunta = std::strchr(s, '+') != nullptr;      // «+» in fondo: con quello che si può aggiungere
            v.sortita(o), primo = 5;
        }
        if (n > 4 && a[4][0] == 'D' && a[4][1]) {          // «Dmareno:1»: uno scontro vero, dal secondo posto; «D@5»: la sfida al sesto della lista
            const std::string d = a[4] + 1;
            const std::size_t dp = d.find(':');
            if (d[0] == '@') {
                LibroDeiDuelli l("");
                l.premi(LibroDeiDuelli::Tasto::foglio);
                for (int k = std::atoi(d.c_str() + 1); k > 0; --k) l.premi(LibroDeiDuelli::Tasto::giu);
                v.sortita(l.ordine());
            } else if (const Duello* q = Duelli::tutti().trova(d.substr(0, dp))) v.sortita(q->ordine(dp == std::string::npos ? 0 : std::atoi(d.c_str() + dp + 1)));
            primo = 5;
        }
        Obiettivi ob = Obiettivi::leggi("");
        Avvisi avvisi(ob);
        std::unique_ptr<Scrivania> car;
        if (n > 4 && a[4][0] == 'C' && a[4][1]) {          // «Ccartella/:0»: il primo ordine della carriera che sta lì
            const std::string d = a[4] + 1;
            const std::size_t dp = d.rfind(':');
            car = std::make_unique<Scrivania>(ob, d.substr(0, dp)), car->apri(0);
            if (!car->carriera()) throw std::runtime_error("in quella cartella non c'è una carriera");
            for (int k = dp == std::string::npos ? 0 : std::atoi(d.c_str() + dp + 1); k > 0; --k) car->premi(Scrivania::Tasto::giu);
            if (car->premi(Scrivania::Tasto::apri) != Scrivania::Fa::vola) throw std::runtime_error(car->carriera()->niente());
            v.ricorda(&car->carriera()->fronte(), "", false), v.segna_su(&ob), v.sortita(car->ordine()), primo = 5;
        }
        for (int i = primo; i < n; ++i)
            for (const char* c = a[i]; *c; ++c) {
                if (*c == '@') {              // da qui in poi si premono tre secondi prima della fine
                    in_fondo = c + 1;
                    break;
                }
                if (*c == '=') {
                    sul_tavolo = c;
                    break;
                }
                premi(v, *c == 'T' ? '\t' : *c);
                if (*c == '*') t.fuoco = true;
                if (*c == 'o') t.bomba = true;
                if (*c == '<') t.rollio = -0.4;
                if (*c == '>') t.rollio = 0.4;
                if (*c == '^') t.beccheggio = 1;
                if (*c == '[') t.guarda_x = 1;    // la testa: sinistra, destra, dietro, in alto
                if (*c == ']') t.guarda_x = -1;
                if (*c == '_') t.guarda_x = 2.1;
                if (*c == '+') t.guarda_y = 0.6;
                if (*c == '!') t.guarda_y = -0.62;   // giù, dentro la cabina
                if (*c == '{') t.guarda_x = 0.34;
                if (*c == '}') t.guarda_x = -0.34;
                if (*c == '#') t.manetta = -0.3;
            }
        double collo[2]{};             // KOTS_SGUARDO=giro,alzo in gradi: dove il topo porta la testa
        if (const char* q = std::getenv("KOTS_SGUARDO")) std::sscanf(q, "%lf,%lf", &collo[0], &collo[1]);
        const int quadri = static_cast<int>(std::atof(a[3]) * 60);
        const int in_fila = std::getenv("KOTS_FILA") ? std::atoi(std::getenv("KOTS_FILA")) : 1;      // gli ultimi quadri, uno per uno
        double fisica = 0, disegno = 0, peggio = 0;
        int ritratti = 0;
        using O = std::chrono::steady_clock;
        double ferma = 0;             // finita la missione, qualche secondo e si va al rapporto
        for (int i = 0; i < quadri && ferma < 3; ++i) {
            if (i == quadri - 180) for (const char c : in_fondo) premi(v, c == 'T' ? '\t' : c);
            const auto t0 = O::now();
            t.sguardo_x = i ? 0 : collo[0] * PI / 180, t.sguardo_y = i ? 0 : collo[1] * PI / 180, t.tiene_sguardo = collo[0] != 0 || collo[1] != 0;
            v.avanza(1 / 60.0, t), avvisi.avanza(1 / 60.0);
            if (!sul_tavolo.empty() && v.missione() && v.finita()) ferma += 1 / 60.0;
            const auto t1 = O::now();
            const bool ritrai = (i % 30 == 0 && i > quadri - 360 && sul_tavolo.empty()) || i >= quadri - std::max(1, in_fila);   // la fisica gira tutta, il disegno solo alla fine, a campione
            if (ritrai) v.disegna(p), avvisi.disegna(tela), ++ritratti;
            if (in_fila > 1 && i >= quadri - in_fila) tela.salva_bmp(std::string(a[2]) + "." + std::to_string(i - quadri + in_fila) + ".bmp", v.tavolozza());
            const double f = std::chrono::duration<double, std::milli>(t1 - t0).count(), d = std::chrono::duration<double, std::milli>(O::now() - t1).count();
            fisica += f, disegno += d, peggio = std::max(peggio, f + d);
        }
        if (!sul_tavolo.empty()) {
            rap = v.rapporto();
            for (const char c : sul_tavolo) premi(*rap, c);
            rap->disegna(tela), rap->avanza(1.0 / 60);
            const auto t0 = O::now();
            for (int i = 0; i < 20; ++i) rap->disegna(tela), rap->avanza(1.0 / 60);
            std::printf("rapporto: %.1f ms a quadro, %zu momenti, %zu campioni\n", std::chrono::duration<double, std::milli>(O::now() - t0).count() / 20, rap->registro().momenti.size(), rap->registro().campioni.size());
        }
        if (std::getenv("KOTS_SEGNI") || std::getenv("KOTS_FRONTE")) v.chiudi_i_conti();         // le prove, di regola, non lasciano traccia
        tela.salva_bmp(a[2], rap ? pal : v.tavolozza());
        std::printf("%d quadri: fisica %.2f ms, disegno %.2f ms, peggiore %.2f ms; corpi %zu; %.0f km/h, %.0f m\n", quadri, fisica / quadri, disegno / ritratti, peggio, v.scena().corpi.size(), v.mio().velocita * 3.6, v.mio().pos.z);
        return 0;
    }
    if (n > 2 && std::string(a[1]) == "--prova-leve") {   // la schermata dei comandi, con una leva finta: --prova-leve uscita.bmp [profilo] [assi separati da virgole] [tasto]
        Leve l(KOTS_DATI "/leve");
        Periferica f;
        f.id = 1;
        for (const auto& q : l.libreria()) if (n > 3 && q.file.find(a[3]) != std::string::npos) {
            f.nome = q.nome, f.tipo = q.pad ? Periferica::Tipo::pad : Periferica::Tipo::leva, f.marca = q.pad ? q.sagoma : "";
            if (!q.usb.empty()) f.casa = q.usb[0].first, f.prodotto = q.usb[0].second;
        }
        f.assi.assign(6, 0.0), f.tasti.assign(f.tipo == Periferica::Tipo::pad ? 26 : 17, false), f.cappelli.assign(1, 0);
        if (n > 4) for (std::size_t k = 0, i = 0; const char* c = std::strtok(k ? nullptr : a[4], ","); k = 1, ++i) if (i < 6) f.assi[i] = std::atof(c);
        if (n > 5) f.tasti[static_cast<std::size_t>(std::clamp(std::atoi(a[5]) - 1, 0, 16))] = true;
        if (n > 3) l.aggiorna({f});
        BancoLeve b(l, n > 6 ? std::atoi(a[6]) : 0);
        for (int i = 0; i < 40; ++i) { if (n > 3) l.aggiorna({f}); b.avanza(1 / 60.0); }
        for (int i = 0; n > 7 && i < std::atoi(a[7]); ++i) b.premi(BancoLeve::Tasto::giu);
        if (n > 8) b.premi(*a[8] == 'P' ? BancoLeve::Tasto::archivio : BancoLeve::Tasto::guida);
        b.disegna(tela), tela.salva_bmp(a[2], b.tavolozza());
        return 0;
    }
    if (n > 2 && std::string(a[1]) == "--prova-enciclopedia") {   // una pagina del libro: --prova-enciclopedia uscita.bmp [voce] [secondi] [tasti]; senza voce, l'indice
        Enciclopedia e({KOTS_DATI "/enciclopedia"}, n > 3 ? a[3] : "");
        for (const auto& s : e.biblioteca().errori) std::fprintf(stderr, "ali-di-rame: %s\n", s.c_str());
        for (const char* c = n > 5 ? a[5] : ""; *c; ++c) premi(e, *c);
        for (int i = 0; i < (n > 4 ? std::atof(a[4]) : 0.5) * 60; ++i) e.avanza(1 / 60.0);
        e.disegna(tela), tela.salva_bmp(a[2], e.tavolozza());
        if (!e.guasto().empty()) std::fprintf(stderr, "ali-di-rame: %s\n", e.guasto().c_str());
        std::printf("%zu voci, %d pagine\n", e.biblioteca().voci.size(), e.pagine());
        return 0;
    }
    if (n > 2 && std::string(a[1]) == "--prova-albo") {   // l'albo a una certa data: --prova-albo uscita.bmp [aaaammgg[:ora]] [tasti] [diario]
        const char* q = n > 3 ? a[3] : "19180616:12";
        const int x = std::atoi(q);
        const char* o = std::strchr(q, ':');
        const std::string libro = n > 5 ? a[5] : "";
        Fronte fr = Fronte::leggi(libro);
        const auto c0 = std::chrono::steady_clock::now();
        fr.porta(giorno_di(x / 10000, std::clamp(x / 100 % 100, 1, 12), std::clamp(x % 100, 1, 31)), o ? std::atof(o + 1) : 24);
        const auto c1 = std::chrono::steady_clock::now();
        Albo albo(fr, "");
        for (const char* c = n > 4 ? a[4] : ""; *c; ++c) premi(albo, *c);
        for (int i = 0; i < 30; ++i) albo.avanza(1 / 60.0);
        const auto c2 = std::chrono::steady_clock::now();
        for (int i = 0; i < 10; ++i) albo.disegna(tela);
        tela.salva_bmp(a[2], albo.tavolozza());
        auto ms = [](auto da, auto fino) { return std::chrono::duration<double, std::milli>(fino - da).count(); };
        std::printf("%d righe; il mondo %.0f ms, il ritratto %.0f ms, un quadro %.1f ms\n", albo.righe(), ms(c0, c1), ms(c1, c2), ms(c2, std::chrono::steady_clock::now()) / 10);
        return 0;
    }
    if (n > 2 && std::string(a[1]) == "--prova-carriera") {   // la scrivania: --prova-carriera uscita.bmp cartella/ tasti; «.» lascia passare un secondo
        Obiettivi ob = Obiettivi::leggi(std::string(n > 3 ? a[3] : "") + "obiettivi.txt");
        Scrivania s(ob, n > 3 ? a[3] : "");
        for (const char* c = n > 4 ? a[4] : ""; *c; ++c) premi(s, *c);
        for (int i = 0; i < 40; ++i) s.avanza(1 / 60.0);
        const auto c0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 10; ++i) s.disegna(tela);
        tela.salva_bmp(a[2], s.tavolozza());
        std::printf("un quadro %.1f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - c0).count() / 10);
        return 0;
    }
    if (n > 3 && std::string(a[1]) == "--prova-impostazioni") {   // --prova-impostazioni uscita.bmp cartella/ [tasti: s g < > t e x r R . cifra] [foto.bmp di sotto non serve]
        std::filesystem::create_directories(std::string(a[3]) + "mod");
        Impostazioni imp = Impostazioni::leggi(std::string(a[3]) + "impostazioni.toml", std::string(a[3]) + "topo.toml");
        Tastiera::in_uso() = imp.tastiera;
        v.sortita(Ordine::scrivi(static_cast<Compito>(1), 0, 0, 2, false, 3)), v.guarda(2);
        for (int i = 0; i < 120; ++i) v.avanza(1 / 60.0, {});
        v.disegna(p);
        const Tela sotto = sotto_i_fogli(tela, v.tavolozza(), pal);
        if (n > 4 && a[4][0] == 'P') {                      // la pausa
            FoglioPausa f(sotto, "pattuglia", true);
            for (const char* c = a[4] + 1; *c; ++c) f.muovi(*c == 's' ? -1 : 1);
            f.disegna(tela), tela.salva_bmp(a[2], f.tavolozza());
            return 0;
        }
        FoglioImpostazioni f(imp, std::string(a[3]) + "mod", sotto);
        using T = FoglioImpostazioni::Tasto;
        for (const char* c = n > 4 ? a[4] : ""; *c; ++c) {
            if (*c == '.') for (int i = 0; i < 30; ++i) f.avanza(1 / 60.0);
            else if (f.aspetta_tasto()) f.premuto(*c - 'a' + 4);
            else f.premi(*c == 's' ? T::su : *c == 'g' ? T::giu : *c == '<' ? T::prima : *c == '>' ? T::dopo : *c == 't' ? T::foglio : *c == 'e' ? T::apri : *c == 'x' ? T::toglie : *c == 'r' ? T::serie : *c == 'R' ? T::tutte_di_serie : *c == 'd' ? T::pagina_giu : T::pagina_su);
        }
        const auto c0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 10; ++i) f.disegna(tela);
        tela.salva_bmp(a[2], f.tavolozza());
        std::printf("%d righe, un quadro %.1f ms\n", f.righe(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - c0).count() / 10);
        return 0;
    }
    if (n > 3 && std::string(a[1]) == "--prova-editor") {   // le missioni: --prova-editor uscita.bmp cartella/ [tasti: s g < > - + t e(Invio) x(Esc) n m d(Canc) z y S v, C(clic)xxx,yyy; "testo"]
        TavoloMissioni l(a[3], "");
        using T = TavoloMissioni::Tasto;
        for (const char* c = n > 4 ? a[4] : ""; *c; ++c) {
            l.avanza(1 / 60.0);
            if (*c == 'C') { int x = 0, y = 0, k = 0; if (std::sscanf(c + 1, "%d,%d;%n", &x, &y, &k) == 2 && k) l.disegna(tela), l.premuto(x, y, false), l.lasciato(), c += k; continue; }
            if (*c == '"') { std::string s; while (*++c && *c != '"') s += *c; l.scrivi(s); if (!*c) break; continue; }
            const auto r = l.premi(*c == 's' ? T::su : *c == 'g' ? T::giu : *c == '<' ? T::prima : *c == '>' ? T::dopo : *c == '-' ? T::meno : *c == '+' ? T::piu : *c == 't' ? T::foglio : *c == 'e' ? T::apri : *c == 'x' ? T::esci : *c == 'n' ? T::nuova : *c == 'm' ? T::modifica : *c == 'd' ? T::toglie : *c == 'z' ? T::annulla : *c == 'y' ? T::rifai : *c == 'S' ? T::salva : T::vola);
            if (r == TavoloMissioni::Fa::vola) std::printf("si vola: %s\n", l.scenario().titolo.c_str());
        }
        const auto c0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 10; ++i) l.disegna(tela);
        tela.salva_bmp(a[2], l.tavolozza());
        std::printf("%d missioni, un quadro %.1f ms, %s\n", l.quante(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - c0).count() / 10, l.avviso().c_str());
        return 0;
    }
    if (n > 2 && std::string(a[1]) == "--prova-duelli") {   // il libro dei duelli: --prova-duelli uscita.bmp [tasti: s g < > T u d] [registro]
        LibroDeiDuelli l(n > 4 ? a[4] : "");
        using T = LibroDeiDuelli::Tasto;
        for (const char* c = n > 3 ? a[3] : ""; *c; ++c) l.premi(*c == 's' ? T::su : *c == 'g' ? T::giu : *c == '<' ? T::prima : *c == '>' ? T::dopo : *c == 'u' ? T::voce_prima : *c == 'd' ? T::voce_dopo : T::foglio);
        for (int i = 0; i < 20; ++i) l.avanza(1 / 60.0);
        const auto c0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 10; ++i) l.disegna(tela);
        tela.salva_bmp(a[2], l.tavolozza());
        std::printf("%d righe, un quadro %.1f ms\n", l.righe(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - c0).count() / 10);
        return 0;
    }
    if (n > 2 && std::string(a[1]) == "--rapporto") rap = std::make_unique<Rapporto>(Registro::leggi(a[2]), std::vector<Fermo>{}, pal);   // un volo salvato
    v.ricorda(cartella("segni.txt"));
    Fronte fronte = Fronte::leggi(cartella("fronte.txt"));       // la guerra degli altri, e quello che ci abbiamo messo noi
    v.ricorda(&fronte, cartella("fronte.txt"));
    Obiettivi obiettivi = Obiettivi::leggi(cartella("obiettivi.txt"));
    Avvisi avvisi(obiettivi);
    v.segna_su(&obiettivi);
    std::unique_ptr<FoglioDiCarico> foglio_carico;       // F6: che cosa si mette a bordo
    Ordini ufficio(static_cast<int>(std::time(nullptr) / 86400 % 1000) + 1);   // ogni giorno un ordine diverso
    bool al_tavolo = !rap;
    Finestra f(TITOLO);
    {
        std::vector<std::string> dove{KOTS_DATI "/suoni"}, guai;      // le riprese degli spari: quelle di serie, poi quelle delle mod accese
        for (const auto& m : dati::accese()) dove.push_back(m + "/suoni");
        banca(Banca::leggi(dove, &guai));
        for (const auto& g : guai) SDL_Log("suoni: %s", g.c_str());
    }
    Altoparlante cassa;            // si sente ciò che la fisica ha appena fatto
    LeveSdl usb;
    Leve leve(KOTS_DATI "/leve", cartella("leve"));
    Impostazioni imp = Impostazioni::leggi(cartella().empty() ? "" : cartella("impostazioni.toml"), cartella().empty() ? "" : cartella("topo.toml"));
    for (const auto& s : imp.errori) std::fprintf(stderr, "ali-di-rame: %s\n", s.c_str());
    Tastiera::come_si_chiama = [](int c) {                 // il nome che quel tasto ha sulla tastiera di chi gioca
        const SDL_Keycode k = SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(c), SDL_KMOD_NONE, false);
        const std::string s = k ? SDL_GetKeyName(k) : "";
        const auto u = decodifica_utf8(s);
        return u.size() == 1 && u[0] > 32 && u[0] < 0x250 ? s : std::string();
    };
    Topo& topo = imp.topo;
    std::unique_ptr<FoglioImpostazioni> fogli;         // F10
    std::unique_ptr<FoglioPausa> pausa;                // il volo aspetta
    const Carattere contaquadri = Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt");
    bool piano = false;                                // sul titolo i motori girano lontano: è una pagina, non un volo
    auto applica = [&] {                               // le impostazioni valgono subito
        Aspetto s;
        s.modo = static_cast<Aspetto::Modo>(static_cast<int>(imp["schermo.modo"])), s.netti = imp.si("schermo.punti"), s.sincrono = imp.si("schermo.sincrono"), s.intero = imp.si("schermo.intero");
        s.luce = imp["schermo.luce"] / 100, s.contrasto = imp["schermo.contrasto"] / 100, s.colore = imp["schermo.colore"] / 100;
        f.aspetto(s), cassa.volume(imp["suono.tutto"] / 100), cassa.famiglie(volumi_di(imp, piano));
        Preferenze q;
        q.torna_vero = imp.si("gioco.torna_vero"), q.corsa_max = 1 << static_cast<int>(imp["gioco.corsa"]), q.avversario = static_cast<int>(imp["gioco.avversario"]), q.ritmo = imp["gioco.velocita"] / 100;
        q.aiuto = imp.si("vista.aiuto"), q.numeri = imp.si("vista.numeri"), q.cronaca = imp.si("vista.cronaca"), q.segni = imp.si("vista.segni"), q.raggi = static_cast<int>(imp["vista.raggi"]), q.cartelli = imp["vista.cartelli"] / 100, q.barra = imp["barra.sveltezza"] / 100;
        ferite_viste = static_cast<int>(imp["vista.ferite"]);
        q.regole = imp.regole();
        v.preferisce(q), Tastiera::in_uso() = imp.tastiera;
    };
    applica();
    auto intera = [&] { imp.metti("schermo.intero", !imp.si("schermo.intero")), imp.salva(), applica(); };      // F11, da ogni pagina
    for (const auto& s : leve.errori) std::fprintf(stderr, "ali-di-rame: %s\n", s.c_str());
    std::unique_ptr<BancoLeve> banco;                  // aperto: si provano i comandi
    std::unique_ptr<Enciclopedia> libro;               // resta in mano dove lo si è lasciato
    std::unique_ptr<Albo> albo;                        // i piloti del fronte, com'è adesso
    std::unique_ptr<LibroDeiDuelli> duelli;            // gli scontri veri, e le sfide
    std::unique_ptr<TavoloMissioni> missioni;          // quelle scritte, e la carta su cui si scrivono
    std::unique_ptr<Scrivania> scrivania;              // la carriera: un'altra guerra, con un altro diario
    std::vector<Lettera> arrivata;                     // la posta del volo appena finito, da leggere al ritorno
    bool legge = false, sfoglia = false, duella = false, era_duello = false, in_carriera = false, carriera_vola = false, contato = false, scrive_missioni = false, era_missione = false, a_scuola = false, era_lezione = false;
    std::unique_ptr<LibroDiScuola> scuola;             // il registro delle lezioni
    std::unique_ptr<PaginaTitolo> titolo;
    bool al_titolo = al_tavolo && !std::getenv("KOTS_TAVOLO");       // si comincia da qui; le prove guidate possono saltarlo
    auto guerra_di_tutti = [&] { v.ricorda(cartella("segni.txt")), v.ricorda(&fronte, cartella("fronte.txt")); };
    auto apri_carriera = [&] {
        if (!scrivania) std::filesystem::create_directories(cartella("carriera")), scrivania = std::make_unique<Scrivania>(obiettivi, cartella());
        in_carriera = true, sfoglia = duella = scrive_missioni = a_scuola = false;
    };
    auto fa = [&](Scrivania::Fa x) {                   // quello che ha deciso chi sta alla scrivania; vero: è cambiata la schermata
        if (x == Scrivania::Fa::chiudi) return in_carriera = false, true;
        if (x == Scrivania::Fa::carico) return foglio_carico = std::make_unique<FoglioDiCarico>(scrivania->ordine(), scrivania->comanda()), true;
        if (x != Scrivania::Fa::vola) return false;
        v.ricorda(scrivania->segni()), v.ricorda(&scrivania->carriera()->fronte(), "", false);
        contato = false, arrivata.clear(), v.sortita(scrivania->ordine()), al_tavolo = in_carriera = false, carriera_vola = true;
        return true;
    };
    auto conta = [&] {                                 // appena la sortita è finita vale: chiudere la finestra non la cancella
        if (contato || al_tavolo || !v.missione() || !v.finita()) return;
        contato = true;
        if (v.lezione()) return;                       // la scuola ha i suoi voti
        const Sortita& s = *v.missione();
        if (s.ordine.scenario) return obiettivi.missione(v.partita().esito, v.partita().id);
        if (s.ordine.duello) return obiettivi.duello(v.partita().esito, v.partita().id);
        const Intervento i = s.racconta(v.scena());
        Fronte& suo = carriera_vola ? scrivania->carriera()->fronte() : fronte;
        const int chi = aereo_nostro(s.ordine.aereo) ? VOI_ALLEATI : VOI_IMPERIALI, assi = Carriera::assi_in(i, chi, suo);
        obiettivi.chiudi(Carriera::volata_di(s, v.scena(), v.registro(), i, chi), assi);
        if (carriera_vola) arrivata = scrivania->carriera()->chiudi(s, v.scena(), v.registro()), v.chiudi_i_conti(), obiettivi.carriera(*scrivania->carriera());
    };
    auto ricomincia = [&] {                            // da capo: in carriera un volo finito è finito, e col destino vero non si torna indietro
        if (carriera_vola && (contato || !scrivania->carriera()->anagrafe().clemente)) return v.cartello(contato ? "è già sul libretto" : "col destino com'era non si ricomincia");
        contato = false, v.da_capo();
    };
    auto al_duello = [&](Volo& chi, bool& tavolo) { contato = false, chi.sortita(duelli->ordine()), tavolo = duella = false, era_duello = true; };
    // I dialoghi per scegliere un file rispondono quando vogliono, e da un altro filo: la risposta aspetta qui che il giro la prenda
    struct Risposta { std::mutex m; std::string file; bool c_e = false, scrive = false, leve = false; };
    static Risposta risposta;                          // resta anche se il dialogo si chiude dopo il gioco
    auto risponde = [](void* scrive, const char* const* file, int) {
        const std::lock_guard g(risposta.m);
        risposta.c_e = true, risposta.leve = false, risposta.scrive = scrive != nullptr, risposta.file = file && *file ? *file : "";
    };
    static const SDL_DialogFileFilter FILTRO[]{{"Missioni di Ali di Rame", "toml"}};
    auto risponde_leve = [](void* scrive, const char* const* file, int) {
        const std::lock_guard g(risposta.m);
        risposta.c_e = risposta.leve = true, risposta.scrive = scrive != nullptr, risposta.file = file && *file ? *file : "";
    };
    static const SDL_DialogFileFilter FILTRO_LEVE[]{{"Profili di joystick e gamepad", "toml"}};
    auto apri_missioni = [&] {
        if (!missioni) {
            std::error_code e;
            const std::string d = cartella().empty() ? "" : cartella("missioni");
            if (!d.empty()) std::filesystem::create_directories(d, e);
            missioni = std::make_unique<TavoloMissioni>(d, cartella().empty() ? "" : cartella("missioni.txt"));
        }
        scrive_missioni = true, sfoglia = duella = a_scuola = false;
    };
    auto apri_duelli = [&] {
        if (!duelli) duelli = std::make_unique<LibroDeiDuelli>(cartella("duelli.txt"));
        if (sfoglia && albo) if (const Persona* chi = fronte.persona(albo->persona())) duelli->mostra(chi->nome);
        duella = true, sfoglia = false;
    };
    auto apri_scuola = [&] {
        if (!scuola) scuola = std::make_unique<LibroDiScuola>(cartella().empty() ? "" : cartella("scuola.txt"));
        a_scuola = true, sfoglia = duella = scrive_missioni = false;
    };
    auto fa_scuola = [&](LibroDiScuola::Fa x) {        // vero: è cambiata la schermata
        using F = LibroDiScuola::Fa;
        if (x == F::chiudi) return a_scuola = false, true;
        if (x == F::vola) return contato = false, v.lezione(scuola->tema(), scuola->aereo()), al_tavolo = a_scuola = false, era_lezione = true;
        return false;
    };
    auto fa_missioni = [&](TavoloMissioni::Fa x) {     // vero: è cambiata la schermata
        using F = TavoloMissioni::Fa;
        if (x == F::chiudi) return scrive_missioni = false, true;
        if (x == F::vola) return contato = false, v.sortita(missioni->ordine()), al_tavolo = scrive_missioni = false, era_missione = true;
        if (x == F::cartella && (missioni->cartella().empty() || !SDL_OpenURL((indirizzo(missioni->cartella())).c_str()))) missioni->avvisa("la cartella è " + missioni->cartella());
        if (x == F::copia) missioni->avvisa(SDL_SetClipboardText(missioni->da_copiare().c_str()) ? "il testo è negli appunti: si incolla dove si vuole" : "gli appunti non rispondono");
        if (x == F::incolla) {
            char* s = SDL_GetClipboardText();
            missioni->ricevi(s ? s : ""), SDL_free(s);
        }
        if (x == F::importa) SDL_ShowOpenFileDialog(risponde, nullptr, f.finestra(), FILTRO, 1, nullptr, false);
        if (x == F::esporta) SDL_ShowSaveFileDialog(risponde, &risposta, f.finestra(), FILTRO, 1, missioni->nome_proposto().c_str());
        return false;
    };
    auto dice_il_grado = [&] {
        const int g = static_cast<int>(imp["gioco.grado"]);
        if (titolo) titolo->grado(g, Regole::nome(g));
    };
    const Fronte* albo_di = nullptr;
    auto apri_albo = [&] {
        Carriera* mia = in_carriera || carriera_vola ? scrivania->carriera() : nullptr;               // in carriera l'albo è quello di quella guerra
        if (in_carriera && !mia) return;
        if (al_tavolo && !rap && !mia) fronte.porta(ufficio.ordine().giorno, ufficio.ordine().solare());     // in volo e nel rapporto il mondo è quello della sortita
        Fronte* f_ = mia ? &mia->fronte() : &fronte;
        if (albo && albo_di == f_) albo->apri();
        else albo = std::make_unique<Albo>(*f_, mia ? "" : cartella("fronte.txt")), albo_di = f_;
        albo->si_sceglie = al_tavolo && !rap && !mia;
        sfoglia = true;
    };
    std::size_t leve_viste = 0;
    auto volume = [&](double di_piu) {
        if (di_piu == 0) cassa.muto();
        else imp.metti("suono.tutto", imp["suono.tutto"] + 100 * di_piu), imp.salva(), applica();
        v.cartello(!cassa.acceso() ? "questo computer non ha uscita audio" : cassa.e_muto() ? "muto" : "volume " + std::to_string(static_cast<int>(std::lround(cassa.volume() * 100))) + " %");
    };
    bool vivo = true;
    int notizie_del = -1;
    double attesa = 0;
    auto notizie = [&](double dt) {                    // il giorno è cambiato: quando il dito si ferma, il fronte ci si porta
        if (const Ordine& o = ufficio.ordine(); o.giorno == notizie_del) attesa = 0;
        else if ((attesa += dt) > 0.3) fronte.porta(o.giorno, o.solare()), ufficio.ieri = fronte.ieri(true), notizie_del = o.giorno, ufficio.guarda(fronte.retrovie(o.giorno), o.giorno, fronte.terra().comandi, fronte.linea());
    };
    auto finisci = [&] {           // quel che si è lasciato per terra si scrive, e l'orologio va avanti
        conta();
        notizie_del = -1;          // il volo ha cambiato il fronte: gli ordini lo riguardano
        if (v.missione() && !v.finita()) obiettivi.lascia();
        al_tavolo = true, notizie_del = -1;
        if (carriera_vola) {       // si torna alla propria scrivania; un volo lasciato a metà non è mai partito
            carriera_vola = false, in_carriera = true, guerra_di_tutti();
            if (contato) scrivania->tornati(arrivata);
            return;
        }
        if (era_duello) {          // la guerra non se n'è accorta: si torna al libro dei duelli
            if (const Partita q = v.partita(); q.esito) duelli->segna(q);        // chi pianta lì a metà non ha vinto né perso
            era_duello = false, duella = true;
            return;
        }
        if (era_missione) {        // idem: si torna alla carta, com'era
            if (const Partita q = v.partita(); q.esito) missioni->segna(q);
            era_missione = false, scrive_missioni = true;
            return;
        }
        if (era_lezione) {
            scuola->tornati(*v.lezione());
            obiettivi.scuola(scuola->pagelle());
            era_lezione = false, a_scuola = true;
            return;
        }
        if (v.missione() && v.finita()) v.chiudi_i_conti(), ufficio.passa_il_tempo(v.scena().t / 3600);
    };
    auto chiudi = [&] {            // letto il rapporto: se la missione è finita se ne sceglie un'altra, se no il volo aspettava
        rap.reset();
        if (v.finita()) if (const bool guerra = !era_duello && !era_missione && !era_lezione && !carriera_vola; finisci(), guerra) ufficio.scegli(Ordini::luogo, 1);
    };
    auto in_volo = [&] { return !rap && !al_tavolo && !in_carriera && !duella && !scrive_missioni && !a_scuola && !foglio_carico; };
    auto colori = [&]() -> Tavolozza { return legge ? libro->tavolozza() : sfoglia || banco || rap || pausa || !in_volo() ? pal : v.tavolozza(); };
    auto ferma = [&] {             // la pausa: si vede ancora dov'eravamo
        if (pausa || !in_volo()) return;
        const bool si = !carriera_vola || (!contato && scrivania->carriera()->anagrafe().clemente);
        const Sortita* s = v.missione();
        pausa = std::make_unique<FoglioPausa>(sotto_i_fogli(tela, v.tavolozza(), pal), s ? s->ordine.testo.empty() ? s->ordine.luogo : s->ordine.data + ", " + s->ordine.luogo : "volo libero", si);
    };
    auto apri_impostazioni = [&] {
        if (fogli) return;
        fogli = std::make_unique<FoglioImpostazioni>(imp, cartella("mod"), pausa || !in_volo() ? tela : sotto_i_fogli(tela, colori(), pal));
        fogli->volo_in_corso(!rap && !al_tavolo && !in_carriera && !duella && !scrive_missioni && !a_scuola);
    };
    auto ha_deciso = [&](FoglioImpostazioni::Fa x) {
        using F = FoglioImpostazioni::Fa;
        applica(), dice_il_grado();
        if (x == F::niente) return;
        if (x == F::cartella_mod) {
            if (!SDL_OpenURL((indirizzo(cartella("mod"))).c_str())) std::fprintf(stderr, "ali-di-rame: %s\n", SDL_GetError());
            return;
        }
        fogli.reset();
        if (x == F::leve && !banco) banco = std::make_unique<BancoLeve>(leve, rap || !al_tavolo ? v.aereo() : ufficio.ordine().aereo, &topo, cartella("topo.toml"));
        if (x == F::riavvia) vivo = false, riavvia = true;
    };
    auto apri_libro = [&] {
        if (!libro) {
            std::vector<std::string> dove{KOTS_DATI "/enciclopedia"};
            for (const auto& m : dati::accese()) dove.push_back(m + "/enciclopedia");
            dove.push_back(cartella("enciclopedia"));
            libro = std::make_unique<Enciclopedia>(dove);
            for (const auto& s : libro->biblioteca().errori) std::fprintf(stderr, "ali-di-rame: %s\n", s.c_str());
            if (!rap && !al_tavolo) libro->apri(file_di(v.aereo()));
        }
        legge = true;
    };
    auto decide_la_pausa = [&](FoglioPausa::Fa che) {
        using F = FoglioPausa::Fa;
        if (che == F::impostazioni) return apri_impostazioni();
        if (che == F::leve) return void(banco = std::make_unique<BancoLeve>(leve, v.aereo(), &topo, cartella("topo.toml")));
        if (che == F::enciclopedia) return apri_libro();
        if (che == F::albo) return apri_albo();
        pausa.reset();
        if (che == F::rapporto) rap = v.rapporto();
        if (che == F::da_capo) v.missione() ? ricomincia() : v.da_capo();
        if (che == F::ordini) finisci();
        if (che == F::esci) vivo = false;
    };
    auto sul_titolo = [&] { return al_titolo && al_tavolo && !rap && !banco && !legge && !sfoglia && !in_carriera && !duella && !scrive_missioni && !a_scuola && !foglio_carico; };
    auto dal_titolo = [&](PaginaTitolo::Fa x) {
        using F = PaginaTitolo::Fa;
        switch (x) {
            case F::niente: break;
            case F::continua: apri_carriera(), scrivania->apri(titolo->posto()); break;
            case F::ordini: al_titolo = false; break;
            case F::volo: v.avversario(v.preferenze().avversario), al_tavolo = false; break;
            case F::carriera: apri_carriera(); break;
            case F::scuola: apri_scuola(); break;
            case F::duelli: apri_duelli(); break;
            case F::missioni: apri_missioni(); break;
            case F::albo: apri_albo(); break;
            case F::enciclopedia: apri_libro(); break;
            case F::impostazioni: apri_impostazioni(); break;
            case F::grado_meno: case F::grado_piu: {
                const int g = static_cast<int>(imp["gioco.grado"]), quanti = Regole::GRADI;
                imp.metti("gioco.grado", g >= quanti ? 2 : (g + (x == F::grado_piu ? 1 : quanti - 1)) % quanti), imp.salva(), applica(), dice_il_grado();
                break;
            }
            case F::esci: vivo = false; break;
        }
    };
    if (al_titolo) titolo = std::make_unique<PaginaTitolo>(cartella(), static_cast<int>(std::time(nullptr) / 86400 % 1000)), dice_il_grado();
    bool era_sul_titolo = false;
    double prima = Finestra::secondi(), resto = 0, quadri_t = 0;
    int quadri_n = 0, quadri = 0;
    std::size_t spari_visti = 0, botte_viste = 0;
    const char* scaletta = std::getenv("KOTS_TASTI");
    int scaletta_n = 0;
    if (!guai_mod.empty()) apri_impostazioni(), fogli->mostra_guasti();     // una mod è rimasta fuori: si apre l'elenco, e si legge perché
    bool raddrizza = false;
    int dipinti = 0;
    while (vivo) {
        SDL_Event e;
        if (scaletta && *scaletta && ++scaletta_n % 12 == 0) {      // KOTS_TASTI=«F10,Tab,@foto.bmp»: il gioco vero, guidato da una lista di tasti. Con «!» si aspetta, con «~» la finestra perde l'attenzione
            const std::string k(scaletta, std::strcspn(scaletta, ","));
            scaletta += k.size() + (scaletta[k.size()] == ',');
            SDL_Event w{};
            if (k[0] == '@') tela.salva_bmp(k.substr(1), fogli ? pal : colori());
            else if (k == "~") w.type = SDL_EVENT_WINDOW_FOCUS_LOST, SDL_PushEvent(&w);
            else if (k != "!") w.type = SDL_EVENT_KEY_DOWN, w.key.scancode = SDL_GetScancodeFromName(k.c_str()), w.key.key = SDL_GetKeyFromScancode(w.key.scancode, SDL_KMOD_NONE, true), SDL_PushEvent(&w);
            if (!*scaletta) w.type = SDL_EVENT_QUIT, SDL_PushEvent(&w);
        }
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) vivo = false;
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && imp.si("gioco.pausa_fuori") && !fogli && !legge && !sfoglia && !banco) ferma();
            if (fogli) {
                using T = FoglioImpostazioni::Tasto;
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) { ha_deciso(fogli->clicca(static_cast<int>(x), static_cast<int>(y))); continue; }
                if (e.type == SDL_EVENT_MOUSE_WHEEL && f.sulla_tela(e.wheel.mouse_x, e.wheel.mouse_y, x, y)) fogli->rotella(static_cast<int>(x), e.wheel.y);
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                const SDL_Keycode k = e.key.key;
                if (fogli->aspetta_tasto()) {
                    if (!e.key.repeat) fogli->premuto(k == SDLK_ESCAPE ? -1 : static_cast<int>(e.key.scancode)), applica();
                    continue;
                }
                if (k == SDLK_UP) fogli->premi(T::su);
                else if (k == SDLK_DOWN) fogli->premi(T::giu);
                else if (k == SDLK_LEFT) ha_deciso(fogli->premi(T::prima));
                else if (k == SDLK_RIGHT) ha_deciso(fogli->premi(T::dopo));
                else if (k == SDLK_PAGEUP) fogli->premi(T::pagina_su);
                else if (k == SDLK_PAGEDOWN) fogli->premi(T::pagina_giu);
                else if (e.key.repeat) continue;
                else if (k == SDLK_TAB) fogli->premi(e.key.mod & SDL_KMOD_SHIFT ? T::foglio_prima : T::foglio);
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) ha_deciso(fogli->premi(T::apri));
                else if (k == SDLK_DELETE || k == SDLK_BACKSPACE) ha_deciso(fogli->premi(T::toglie));
                else if (k == SDLK_R) ha_deciso(fogli->premi(e.key.mod & SDL_KMOD_SHIFT ? T::tutte_di_serie : T::serie));
                else if (k == SDLK_F11) intera();
                else if (k == SDLK_F2) ha_deciso(FoglioImpostazioni::Fa::leve);
                else if (k == SDLK_F10 || k == SDLK_ESCAPE) ha_deciso(fogli->premi(T::esci));
                continue;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F10) {      // da dovunque: quello che si stava facendo aspetta
                apri_impostazioni();
                continue;
            }
            if (pausa && !legge && !sfoglia && !banco) {
                using F = FoglioPausa::Fa;
                float x = 0, y = 0;
                F che = F::niente;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) che = pausa->clicca(static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_KEY_DOWN) {
                    const SDL_Keycode k = e.key.key;
                    if (k == SDLK_UP) pausa->muovi(-1);
                    else if (k == SDLK_DOWN) pausa->muovi(1);
                    else if (e.key.repeat) continue;
                    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) che = pausa->apri();
                    else if (k == SDLK_ESCAPE || static_cast<int>(e.key.scancode) == imp.tastiera.tasto(Comando::pausa)) che = F::riprendi;
                    else if (k == SDLK_F1) che = F::enciclopedia;
                    else if (k == SDLK_F2) che = F::leve;
                    else if (k == SDLK_F4) che = F::albo;
                    else if (k == SDLK_F11) intera();
                }
                if (che != F::niente) decide_la_pausa(che);
                continue;
            }
            if (legge) {
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) libro->clicca(static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_MOTION && (e.motion.state & SDL_BUTTON_LMASK) && f.sulla_tela(e.motion.x, e.motion.y, x, y)) libro->trascina(static_cast<int>(x), static_cast<int>(y), e.motion.xrel, e.motion.yrel);
                if (e.type == SDL_EVENT_MOUSE_WHEEL && f.sulla_tela(e.wheel.mouse_x, e.wheel.mouse_y, x, y)) libro->rotella(static_cast<int>(x), static_cast<int>(y), e.wheel.y);
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = Enciclopedia::Tasto;
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_UP) libro->premi(T::su);
                else if (k == SDLK_DOWN) libro->premi(T::giu);
                else if (k == SDLK_LEFT) libro->premi(T::prima);
                else if (k == SDLK_RIGHT) libro->premi(T::dopo);
                else if (k == SDLK_COMMA) libro->premi(T::pezzo_prima);
                else if (k == SDLK_PERIOD) libro->premi(T::pezzo_dopo);
                else if (k == SDLK_BACKSPACE) libro->premi(T::cancella);
                else if (libro->indice() && ((k >= SDLK_A && k <= SDLK_Z) || (k >= SDLK_0 && k <= SDLK_9) || k == SDLK_SPACE)) libro->scrivi(std::string(1, static_cast<char>(k)));
                else if (e.key.repeat) continue;
                else if (k == SDLK_TAB) libro->premi(e.key.mod & SDL_KMOD_SHIFT ? T::capitolo_prima : T::capitolo);
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) libro->premi(T::grande);
                else if (k == SDLK_V) libro->premi(T::vista);
                else if (k == SDLK_I) libro->premi(T::indice);
                else if (k == SDLK_F11) intera();
                else if (k == SDLK_0) volume(0);
                else if (k == SDLK_F1 || (k == SDLK_ESCAPE && !libro->premi(T::esci))) legge = false;
                continue;
            }
            if (sfoglia && !(e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F3)) {
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) albo->clicca(static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_WHEEL && f.sulla_tela(e.wheel.mouse_x, e.wheel.mouse_y, x, y)) albo->rotella(static_cast<int>(x), static_cast<int>(y), e.wheel.y);
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = Albo::Tasto;
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_UP) albo->premi(T::su);
                else if (k == SDLK_DOWN) albo->premi(T::giu);
                else if (k == SDLK_LEFT) albo->premi(T::prima);
                else if (k == SDLK_RIGHT) albo->premi(T::dopo);
                else if (k == SDLK_PAGEUP) albo->premi(T::pagina_su);
                else if (k == SDLK_PAGEDOWN) albo->premi(T::pagina_giu);
                else if (k == SDLK_HOME) albo->premi(T::capo);
                else if (k == SDLK_END) albo->premi(T::fine);
                else if (k == SDLK_BACKSPACE) albo->premi(T::cancella);
                else if ((k >= SDLK_A && k <= SDLK_Z) || (k >= SDLK_0 && k <= SDLK_9) || k == SDLK_SPACE || k == SDLK_SLASH) albo->scrivi(std::string(1, static_cast<char>(k)));
                else if (e.key.repeat) continue;
                else if (k == SDLK_COMMA) albo->premi(T::parte);
                else if (k == SDLK_PERIOD) albo->premi(T::stato);
                else if (k == SDLK_TAB) albo->premi(e.key.mod & SDL_KMOD_SHIFT ? T::foglio_prima : T::foglio);
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) albo->premi(T::apri);
                else if (k == SDLK_F5) albo->premi(T::destino);
                else if (k == SDLK_F11) intera();
                else if (k == SDLK_F4 || (k == SDLK_ESCAPE && !albo->premi(T::esci))) sfoglia = false;
                continue;
            }
            if (foglio_carico) {
                using T = FoglioDiCarico::Tasto;
                bool fatto = false;
                if (float x = 0, y = 0; e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) fatto = foglio_carico->clicca(static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_KEY_DOWN) {
                    const SDL_Keycode k = e.key.key;
                    if (k == SDLK_UP) foglio_carico->premi(T::su);
                    else if (k == SDLK_DOWN) foglio_carico->premi(T::giu);
                    else if (k == SDLK_LEFT) foglio_carico->premi(T::prima);
                    else if (k == SDLK_RIGHT) foglio_carico->premi(T::dopo);
                    else if (e.key.repeat) continue;
                    else if (k == SDLK_R) foglio_carico->premi(T::regola);
                    else if (k == SDLK_F11) intera();
                    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_ESCAPE || k == SDLK_F6) fatto = true;
                }
                if (fatto) {
                    if (in_carriera) scrivania->prendi_carico(foglio_carico->ordine());
                    else ufficio.prendi_carico(foglio_carico->ordine());
                    foglio_carico.reset();
                }
                continue;
            }
            if (sul_titolo() && e.type != SDL_EVENT_DROP_FILE && !(e.type == SDL_EVENT_KEY_DOWN && (e.key.key == SDLK_F1 || e.key.key == SDLK_F2 || e.key.key == SDLK_F3 || e.key.key == SDLK_F4 || e.key.key == SDLK_F5 || e.key.key == SDLK_F7))) {
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_MOTION && f.sulla_tela(e.motion.x, e.motion.y, x, y)) titolo->passa(static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) dal_titolo(titolo->clicca(static_cast<int>(x), static_cast<int>(y)));
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = PaginaTitolo::Tasto;
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_UP) titolo->premi(T::su);
                else if (k == SDLK_DOWN || k == SDLK_TAB) titolo->premi(T::giu);
                else if (e.key.repeat) continue;
                else if (k == SDLK_LEFT) dal_titolo(titolo->premi(T::prima));
                else if (k == SDLK_RIGHT) dal_titolo(titolo->premi(T::dopo));
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) dal_titolo(titolo->premi(T::apri));
                else if (k == SDLK_ESCAPE) { if (!titolo->alla_porta()) vivo = false; }
                else if (k == SDLK_F11) intera();
                else if (k == SDLK_0 || k == SDLK_KP_0) volume(0);
                else if (k == SDLK_PLUS || k == SDLK_KP_PLUS || k == SDLK_EQUALS) volume(0.1);
                else if (k == SDLK_MINUS || k == SDLK_KP_MINUS) volume(-0.1);
                continue;
            }
            if (a_scuola && !banco && !(e.type == SDL_EVENT_KEY_DOWN && (e.key.key == SDLK_F1 || e.key.key == SDLK_F2 || e.key.key == SDLK_F4))) {
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) fa_scuola(scuola->clicca(static_cast<int>(x), static_cast<int>(y)));
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = LibroDiScuola::Tasto;
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_UP) scuola->premi(T::su);
                else if (k == SDLK_DOWN) scuola->premi(T::giu);
                else if (k == SDLK_LEFT) scuola->premi(T::prima);
                else if (k == SDLK_RIGHT || k == SDLK_TAB) scuola->premi(T::dopo);
                else if (e.key.repeat) continue;
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) fa_scuola(scuola->premi(T::apri));
                else if (k == SDLK_ESCAPE || k == SDLK_F8) fa_scuola(scuola->premi(T::esci));
                else if (k == SDLK_F11) intera();
                else if (k == SDLK_0) volume(0);
                continue;
            }
            if (al_tavolo && !rap && !banco && !in_carriera && !duella && !scrive_missioni && !legge && !sfoglia && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F8) {
                apri_scuola();
                continue;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F6 && !rap && !banco && !duella && !scrive_missioni && !legge && !sfoglia && (in_carriera ? scrivania->sugli_ordini() : al_tavolo)) {
                foglio_carico = std::make_unique<FoglioDiCarico>(in_carriera ? scrivania->ordine() : ufficio.ordine(), !in_carriera || scrivania->comanda());
                continue;
            }
            if (in_carriera && !(e.type == SDL_EVENT_KEY_DOWN && (e.key.key == SDLK_F1 || e.key.key == SDLK_F2 || e.key.key == SDLK_F4)) && !banco) {
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) fa(scrivania->clicca(static_cast<int>(x), static_cast<int>(y)));
                if (e.type == SDL_EVENT_MOUSE_WHEEL && f.sulla_tela(e.wheel.mouse_x, e.wheel.mouse_y, x, y)) scrivania->rotella(static_cast<int>(x), static_cast<int>(y), e.wheel.y);
                if (e.type == SDL_EVENT_TEXT_INPUT) scrivania->scrivi(e.text.text);
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = Scrivania::Tasto;
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_UP) scrivania->premi(T::su);
                else if (k == SDLK_DOWN) scrivania->premi(T::giu);
                else if (k == SDLK_LEFT) scrivania->premi(T::prima);
                else if (k == SDLK_RIGHT) scrivania->premi(T::dopo);
                else if (k == SDLK_PAGEUP) scrivania->premi(T::pagina_su);
                else if (k == SDLK_PAGEDOWN) scrivania->premi(T::pagina_giu);
                else if (k == SDLK_BACKSPACE && scrivania->scrive()) scrivania->premi(T::cancella);
                else if (e.key.repeat) continue;
                else if (k == SDLK_DELETE) scrivania->premi(T::cancella);
                else if (k == SDLK_TAB) scrivania->premi(e.key.mod & SDL_KMOD_SHIFT ? T::foglio_prima : T::foglio);
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) fa(scrivania->premi(T::apri));
                else if (k == SDLK_ESCAPE) fa(scrivania->premi(T::esci));
                else if (k == SDLK_F5) in_carriera = false;
                else if (k == SDLK_F11) intera();
                else if (scrivania->scrive()) continue;             // le lettere sono del nome
                else if (k == SDLK_S) scrivania->premi(T::si);
                else if (k == SDLK_N) scrivania->premi(T::no);
                else if (k == SDLK_D) scrivania->premi(T::giorno);
                else if (k == SDLK_W) scrivania->premi(T::settimana);
                else if (k == SDLK_L) scrivania->premi(T::licenza);
                else if (k == SDLK_T) scrivania->premi(T::reparto);
                else if (k == SDLK_R) scrivania->premi(T::revisione);
                else if (k == SDLK_P) scrivania->premi(T::precedenza);
                else if (k == SDLK_0) volume(0);
                continue;
            }
            if (e.type == SDL_EVENT_DROP_FILE && e.drop.data && al_tavolo && !rap && !banco && !legge && !fogli) {      // una missione trascinata sulla finestra
                if (!scrive_missioni) apri_missioni();
                missioni->ricevi_file(e.drop.data);
                continue;
            }
            if (scrive_missioni && !(e.type == SDL_EVENT_KEY_DOWN && !missioni->scrive() && (e.key.key == SDLK_F1 || e.key.key == SDLK_F4)) && !banco) {
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) fa_missioni(missioni->premuto(static_cast<int>(x), static_cast<int>(y), e.button.button == SDL_BUTTON_RIGHT));
                if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) missioni->lasciato();
                if (e.type == SDL_EVENT_MOUSE_MOTION) f.sulla_tela(e.motion.x, e.motion.y, x, y), missioni->mosso(static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_WHEEL && f.sulla_tela(e.wheel.mouse_x, e.wheel.mouse_y, x, y)) missioni->rotella(static_cast<int>(x), static_cast<int>(y), e.wheel.y);
                if (e.type == SDL_EVENT_TEXT_INPUT) missioni->scrivi(e.text.text);
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = TavoloMissioni::Tasto;
                const SDL_Keycode k = e.key.key;
                const bool ctrl = (e.key.mod & SDL_KMOD_CTRL) != 0, maiusc = (e.key.mod & SDL_KMOD_SHIFT) != 0;
                if (k == SDLK_UP) missioni->premi(maiusc ? T::carta_su : T::su);
                else if (k == SDLK_DOWN) missioni->premi(maiusc ? T::carta_giu : T::giu);
                else if (k == SDLK_LEFT) missioni->premi(maiusc ? T::carta_sinistra : T::prima);
                else if (k == SDLK_RIGHT) missioni->premi(maiusc ? T::carta_destra : T::dopo);
                else if (k == SDLK_PAGEUP) missioni->premi(missioni->in_carta() ? T::piu : T::meno);
                else if (k == SDLK_PAGEDOWN) missioni->premi(missioni->in_carta() ? T::meno : T::piu);
                else if (k == SDLK_BACKSPACE) missioni->premi(T::cancella);
                else if (e.key.repeat) continue;
                else if (ctrl && k == SDLK_V && missioni->scrive()) {
                    char* s = SDL_GetClipboardText();
                    if (s) missioni->scrivi(s);
                    SDL_free(s);
                }
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) fa_missioni(missioni->premi(T::apri));
                else if (k == SDLK_ESCAPE) fa_missioni(missioni->premi(T::esci));
                else if (k == SDLK_F11) intera();
                else if (missioni->scrive()) continue;             // le lettere sono di quello che si scrive
                else if (k == SDLK_TAB) missioni->premi(maiusc ? T::foglio_prima : T::foglio);
                else if (k == SDLK_DELETE) missioni->premi(T::toglie);
                else if (ctrl && k == SDLK_Z) missioni->premi(maiusc ? T::rifai : T::annulla);
                else if (ctrl && k == SDLK_Y) missioni->premi(T::rifai);
                else if (ctrl && k == SDLK_S) missioni->premi(T::salva);
                else if (ctrl && k == SDLK_C) fa_missioni(missioni->premi(T::copia));
                else if (ctrl && k == SDLK_V) fa_missioni(missioni->premi(T::incolla));
                else if (k == SDLK_E && (ctrl || !missioni->in_carta())) fa_missioni(missioni->premi(T::esporta));
                else if (k == SDLK_F5) fa_missioni(missioni->premi(T::vola));
                else if (k == SDLK_F7) fa_missioni(missioni->premi(T::esci));
                else if (k == SDLK_N) missioni->premi(T::nuova);
                else if (k == SDLK_M) missioni->premi(T::modifica);
                else if (k == SDLK_I && !missioni->in_carta()) fa_missioni(missioni->premi(T::importa));
                else if (k == SDLK_O && !missioni->in_carta()) fa_missioni(missioni->premi(T::cartella));
                else if (k == SDLK_PLUS || k == SDLK_EQUALS || k == SDLK_KP_PLUS) missioni->premi(T::avvicina);
                else if (k == SDLK_MINUS || k == SDLK_KP_MINUS) missioni->premi(T::allontana);
                else if (k == SDLK_0) volume(0);
                continue;
            }
            if (al_tavolo && !rap && !banco && !in_carriera && !duella && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F7) {
                apri_missioni();
                continue;
            }
            if (al_tavolo && !rap && !banco && !duella && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F5) {
                apri_carriera();
                continue;
            }
            if (duella && !(e.type == SDL_EVENT_KEY_DOWN && (e.key.key == SDLK_F1 || e.key.key == SDLK_F4)) && !banco) {
                float x = 0, y = 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y) && duelli->clicca(static_cast<int>(x), static_cast<int>(y))) al_duello(v, al_tavolo);
                if (e.type == SDL_EVENT_MOUSE_WHEEL) duelli->rotella(e.wheel.y);
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = LibroDeiDuelli::Tasto;
                const SDL_Keycode k = e.key.key;
                if (k == SDLK_UP) duelli->premi(T::su);
                else if (k == SDLK_DOWN) duelli->premi(T::giu);
                else if (k == SDLK_LEFT) duelli->premi(T::prima);
                else if (k == SDLK_RIGHT) duelli->premi(T::dopo);
                else if (k == SDLK_PAGEUP) duelli->premi(T::voce_prima);
                else if (k == SDLK_PAGEDOWN) duelli->premi(T::voce_dopo);
                else if (e.key.repeat) continue;
                else if (k == SDLK_TAB) duelli->premi(T::foglio);
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) al_duello(v, al_tavolo);
                else if (k == SDLK_F11) intera();
                else if (k == SDLK_F3 || k == SDLK_ESCAPE) duella = false;
                continue;
            }
            if (al_tavolo && !rap && !banco && !in_carriera && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F3) {      // dall'albo: a quello che si sta guardando
                apri_duelli();
                continue;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F4 && !banco) {   // da dovunque: il volo aspetta
                apri_albo();
                continue;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F1 && !banco) {   // da dovunque: il volo aspetta. In volo si apre alla pagina del proprio aereo
                apri_libro();
                continue;
            }
            if (banco) {
                if (float x = 0, y = 0; e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && f.sulla_tela(e.button.x, e.button.y, x, y)) banco->clicca(static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_WHEEL) banco->rotella(e.wheel.y);
                if (e.type == SDL_EVENT_DROP_FILE && e.drop.data) banco->ricevi(e.drop.data);
                if (e.type == SDL_EVENT_TEXT_INPUT) banco->scrivi(e.text.text);
                if (e.type != SDL_EVENT_KEY_DOWN) continue;
                using T = BancoLeve::Tasto;
                const SDL_Keycode k = e.key.key;
                bool resta_qui = true;
                if (k == SDLK_UP) banco->premi(T::su);
                else if (k == SDLK_DOWN) banco->premi(T::giu);
                else if (k == SDLK_LEFT) banco->premi(T::prima);
                else if (k == SDLK_RIGHT) banco->premi(T::dopo);
                else if (k == SDLK_BACKSPACE && banco->scrive()) banco->premi(T::cancella);
                else if (e.key.repeat) continue;
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) banco->premi(T::scegli);
                else if (banco->scrive()) { if (k == SDLK_ESCAPE) banco->premi(T::esci); continue; }      // le lettere sono del nome
                else if (k == SDLK_DELETE || k == SDLK_BACKSPACE) banco->premi(T::toglie);
                else if (k == SDLK_P) banco->premi(T::archivio);
                else if (k == SDLK_G) banco->premi(T::guida);
                else if (k == SDLK_N) banco->premi(T::nuovo);
                else if (k == SDLK_V) banco->premi(T::vuoto);
                else if (k == SDLK_M) banco->premi(T::rinomina);
                else if (k == SDLK_I) banco->premi(T::importa);
                else if (k == SDLK_E) banco->premi(T::esporta);
                else if (k == SDLK_O) banco->premi(T::cartella);
                else if (k == SDLK_TAB) banco->premi(T::campo);
                else if (k == SDLK_C) banco->premi(T::calibra);
                else if (k == SDLK_R) banco->premi(T::inverti);
                else if (k == SDLK_S) banco->premi(T::salva);
                else if (k == SDLK_ESCAPE || k == SDLK_F2) resta_qui = banco->premi(T::esci);
                else if (k == SDLK_F11) intera();
                using Q = BancoLeve::Chiede;
                switch (banco->chiede()) {
                    case Q::importa: SDL_ShowOpenFileDialog(risponde_leve, nullptr, f.finestra(), FILTRO_LEVE, 1, nullptr, false); break;
                    case Q::esporta: SDL_ShowSaveFileDialog(risponde_leve, &risposta, f.finestra(), FILTRO_LEVE, 1, banco->nome_proposto().c_str()); break;
                    case Q::cartella: {
                        std::error_code ec;
                        std::filesystem::create_directories(banco->cartella(), ec);
                        if (banco->cartella().empty() || !SDL_OpenURL((indirizzo(banco->cartella())).c_str())) banco->avvisa("la cartella è " + banco->cartella());
                        break;
                    }
                    case Q::niente: break;
                }
                if (!resta_qui) banco.reset();
                continue;
            }
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_F2) {   // da dovunque: il volo aspetta
                banco = std::make_unique<BancoLeve>(leve, rap || !al_tavolo ? v.aereo() : ufficio.ordine().aereo, &topo, cartella("topo.toml"));
                continue;
            }
            if ((rap || al_tavolo) && e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                float x = 0, y = 0;
                if (f.sulla_tela(e.button.x, e.button.y, x, y)) {
                    if (rap) rap->clicca(static_cast<int>(x), static_cast<int>(y));
                    else if (ufficio.clicca(static_cast<int>(x), static_cast<int>(y))) contato = false, v.sortita(ufficio.ordine()), al_tavolo = false;
                }
            }
            if (!rap && !al_tavolo && v.in_cabina()) {
                if (e.type == SDL_EVENT_MOUSE_MOTION) topo.mosso(e.motion.xrel, e.motion.yrel, v.all_arma(), (e.motion.state & SDL_BUTTON_RMASK) != 0);
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && (e.button.button == SDL_BUTTON_MIDDLE || (e.button.button == SDL_BUTTON_RIGHT && !v.all_arma()))) raddrizza = true;
            }
            if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) continue;
            const SDL_Keycode k = e.key.key;
            if (al_tavolo && k != SDLK_F11 && k != SDLK_0 && k != SDLK_KP_0) {   // l'ordine di volo
                using T = Ordini::Tasto;
                if (k == SDLK_ESCAPE) al_titolo = true;
                else if (k == SDLK_UP) ufficio.premi(T::su);
                else if (k == SDLK_DOWN || k == SDLK_TAB) ufficio.premi(T::giu);
                else if (k == SDLK_LEFT) ufficio.premi(T::prima);
                else if (k == SDLK_PAGEUP) ufficio.premi(T::mese_prima);
                else if (k == SDLK_PAGEDOWN) ufficio.premi(T::mese_dopo);
                else if (k == SDLK_RIGHT || k == SDLK_SPACE) ufficio.premi(T::dopo);
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) contato = false, v.sortita(ufficio.ordine()), al_tavolo = false;
                else if (k == SDLK_G) v.avversario(v.preferenze().avversario), al_tavolo = false;     // volo libero, con un novellino: B alza la posta
                else if (k == SDLK_PLUS || k == SDLK_KP_PLUS || k == SDLK_EQUALS) volume(0.1);
                else if (k == SDLK_MINUS || k == SDLK_KP_MINUS) volume(-0.1);
                continue;
            }
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {   // il volo aspetta: si torna dov'era
                if (rap) chiudi();
                else if (era_lezione && v.finita()) finisci();       // la pagella dice già tutto
                else rap = v.rapporto();
                continue;
            }
            if (k == SDLK_0 || k == SDLK_KP_0) {
                volume(0);
                continue;
            }
            if (rap && k != SDLK_F11) {
                using T = Rapporto::Tasto;
                if (k == SDLK_ESCAPE) chiudi();
                else if (k == SDLK_RIGHT) rap->premi(T::avanti);
                else if (k == SDLK_LEFT) rap->premi(T::indietro);
                else if (k == SDLK_UP) rap->premi(T::veloce);
                else if (k == SDLK_DOWN) rap->premi(T::lento);
                else if (k == SDLK_SPACE) rap->premi(T::pausa);
                else if (k == SDLK_TAB) rap->premi(T::foglio);
                else if (k == SDLK_HOME) rap->premi(T::capo);
                else if (k == SDLK_END) rap->premi(T::fine);
                else if (k == SDLK_L) rap->premi(T::lastre);
                else if (k == SDLK_X || k == SDLK_F9) rap->premi(T::raggi);
                else if (k == SDLK_PLUS || k == SDLK_KP_PLUS || k == SDLK_EQUALS) rap->premi(T::vicino);
                else if (k == SDLK_MINUS || k == SDLK_KP_MINUS) rap->premi(T::lontano);
                else if (k == SDLK_S) {
                    const std::string dove = salva(*rap, pal);
                    std::printf("%s\n", dove.empty() ? "il registro non si è salvato" : dove.c_str());
                }
                continue;
            }
            const int cod = static_cast<int>(e.key.scancode), com = imp.tastiera.di(cod);
            if (k == SDLK_ESCAPE) v.finita() ? finisci() : ferma();      // finita la missione si torna agli ordini, se no è una pausa
            else if (k == SDLK_F11) intera();
            else if (cod >= SDL_SCANCODE_1 && cod <= SDL_SCANCODE_9) premi(v, static_cast<char>('1' + cod - SDL_SCANCODE_1));
            else if (com >= 0) {
                const auto c = static_cast<Comando>(com);
                if (c == Comando::pausa) ferma();
                else if (c == Comando::raddrizza) raddrizza = true;
                else if (c == Comando::da_capo && v.missione()) ricomincia();
                else if (const char g = Tastiera::riga(c).sigla) premi(v, g);
            } else if (k == SDLK_PLUS || k == SDLK_KP_PLUS || k == SDLK_EQUALS) volume(0.1);
            else if (k == SDLK_MINUS || k == SDLK_KP_MINUS) volume(-0.1);
        }
        if (const bool li = al_titolo && sul_titolo(); li != era_sul_titolo) {
            piano = li, applica();
            if ((era_sul_titolo = li)) {
                if (titolo) titolo->rileggi();
                else titolo = std::make_unique<PaginaTitolo>(cartella(), static_cast<int>(std::time(nullptr) / 86400 % 1000));
                dice_il_grado();
            }
        }
        const bool* q = SDL_GetKeyboardState(nullptr);
        using C = Comando;
        auto giu = [&](C c) { const int k = imp.tastiera.tasto(c); return k > 0 && q[k]; };
        auto due = [&](C su, C giu_) { return (giu(su) ? 1.0 : 0.0) - (giu(giu_) ? 1.0 : 0.0); };
        Tasti t;
        t.rollio = due(C::destra, C::sinistra), t.beccheggio = due(C::tira, C::spingi), t.imbardata = due(C::piede_destro, C::piede_sinistro);
        t.manetta = due(C::piu_gas, C::meno_gas), t.fuoco = giu(C::fuoco), t.taglia = giu(C::taglia), t.bomba = giu(C::bomba);
        t.guarda_x = giu(C::dietro) ? 2.1 : due(C::guarda_sinistra, C::guarda_destra), t.guarda_y = giu(C::sopra) ? 0.6 : giu(C::strumenti) ? -0.62 : 0.0;
        leve.aggiorna(usb.leggi());
        if (const std::size_t quante = leve.attaccate().size(); quante != leve_viste) {
            if (quante > leve_viste && !al_tavolo) v.cartello(leve.attaccate().back().profilo.nome + ": F2 per provarla");
            leve_viste = quante;
        }
        if (fogli) {
            using T = FoglioImpostazioni::Tasto;
            for (const Funzione fz : leve.premute()) {
                if (fz == Funzione::sopra || fz == Funzione::piu_gas) fogli->premi(T::su);
                else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) fogli->premi(T::giu);
                else if (fz == Funzione::sinistra || fz == Funzione::lento) ha_deciso(fogli->premi(T::prima));
                else if (fz == Funzione::destra || fz == Funzione::svelto) ha_deciso(fogli->premi(T::dopo));
                else if (fz == Funzione::vista) fogli->premi(T::foglio);
                else if (fz == Funzione::fuoco) ha_deciso(fogli->premi(T::apri));
                else if (fz == Funzione::ordini) ha_deciso(fogli->premi(T::esci));
                if (!fogli) break;
            }
        } else if (pausa && !banco && !legge && !sfoglia) {
            for (const Funzione fz : leve.premute()) {
                if (fz == Funzione::sopra || fz == Funzione::piu_gas) pausa->muovi(-1);
                else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) pausa->muovi(1);
                else if (fz == Funzione::fuoco) decide_la_pausa(pausa->apri());
                else if (fz == Funzione::ordini) pausa.reset();
                if (!pausa || fogli || banco || legge || sfoglia) break;
            }
        } else if (!banco && !legge && !sfoglia) {
            for (const Funzione fz : leve.premute()) {
                if (rap) {                              // dal rapporto si esce col pulsante che lo apre
                    using T = Rapporto::Tasto;
                    if (fz == Funzione::rapporto || fz == Funzione::ordini) chiudi();
                    else if (fz == Funzione::fuoco) { if (rap) rap->premi(T::pausa); }
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) { if (rap) rap->premi(T::indietro); }
                    else if (fz == Funzione::destra || fz == Funzione::svelto) { if (rap) rap->premi(T::avanti); }
                    else if (fz == Funzione::vista) { if (rap) rap->premi(T::foglio); }
                    if (!rap) break;
                } else if (foglio_carico) {
                    using T = FoglioDiCarico::Tasto;
                    if (fz == Funzione::sopra || fz == Funzione::piu_gas) foglio_carico->premi(T::su);
                    else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) foglio_carico->premi(T::giu);
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) foglio_carico->premi(T::prima);
                    else if (fz == Funzione::destra || fz == Funzione::svelto) foglio_carico->premi(T::dopo);
                    else if (fz == Funzione::vista) foglio_carico->premi(T::regola);
                    else if (fz == Funzione::fuoco || fz == Funzione::ordini) {
                        if (in_carriera) scrivania->prendi_carico(foglio_carico->ordine());
                        else ufficio.prendi_carico(foglio_carico->ordine());
                        foglio_carico.reset();
                        break;
                    }
                } else if (sul_titolo()) {
                    using T = PaginaTitolo::Tasto;
                    if (fz == Funzione::sopra || fz == Funzione::piu_gas) titolo->premi(T::su);
                    else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) titolo->premi(T::giu);
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) dal_titolo(titolo->premi(T::prima));
                    else if (fz == Funzione::destra || fz == Funzione::svelto) dal_titolo(titolo->premi(T::dopo));
                    else if (fz == Funzione::fuoco) { dal_titolo(titolo->premi(T::apri)); break; }
                } else if (a_scuola) {
                    using T = LibroDiScuola::Tasto;
                    if (fz == Funzione::sopra || fz == Funzione::piu_gas) scuola->premi(T::su);
                    else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) scuola->premi(T::giu);
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) scuola->premi(T::prima);
                    else if (fz == Funzione::destra || fz == Funzione::svelto) scuola->premi(T::dopo);
                    else if (fz == Funzione::fuoco) { fa_scuola(scuola->premi(T::apri)); break; }
                    else if (fz == Funzione::ordini) { fa_scuola(scuola->premi(T::esci)); break; }
                } else if (in_carriera) {
                    using T = Scrivania::Tasto;
                    if (fz == Funzione::sopra || fz == Funzione::piu_gas) scrivania->premi(T::su);
                    else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) scrivania->premi(T::giu);
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) scrivania->premi(T::prima);
                    else if (fz == Funzione::destra || fz == Funzione::svelto) scrivania->premi(T::dopo);
                    else if (fz == Funzione::vista) scrivania->premi(T::foglio);
                    else if (fz == Funzione::ordini) { fa(scrivania->premi(T::esci)); break; }
                    else if (fz == Funzione::fuoco && fa(scrivania->premi(T::apri))) break;
                } else if (scrive_missioni) {
                    using T = TavoloMissioni::Tasto;
                    if (fz == Funzione::sopra || fz == Funzione::piu_gas) missioni->premi(T::su);
                    else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) missioni->premi(T::giu);
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) missioni->premi(T::prima);
                    else if (fz == Funzione::destra || fz == Funzione::svelto) missioni->premi(T::dopo);
                    else if (fz == Funzione::vista) missioni->premi(T::foglio);
                    else if (fz == Funzione::rapporto) missioni->premi(missioni->in_carta() ? T::nuova : T::modifica);
                    else if (fz == Funzione::ordini) { fa_missioni(missioni->premi(T::esci)); break; }
                    else if (fz == Funzione::fuoco && fa_missioni(missioni->premi(T::apri))) break;
                } else if (duella) {
                    using T = LibroDeiDuelli::Tasto;
                    if (fz == Funzione::sopra || fz == Funzione::piu_gas) duelli->premi(T::su);
                    else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) duelli->premi(T::giu);
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) duelli->premi(T::prima);
                    else if (fz == Funzione::destra || fz == Funzione::svelto) duelli->premi(T::dopo);
                    else if (fz == Funzione::vista) duelli->premi(T::foglio);
                    else if (fz == Funzione::fuoco) { al_duello(v, al_tavolo); break; }
                    else if (fz == Funzione::ordini) { duella = false; break; }
                } else if (al_tavolo) {                 // col cappello si sceglie, col grilletto si firma
                    using T = Ordini::Tasto;
                    if (fz == Funzione::sopra || fz == Funzione::piu_gas) ufficio.premi(T::su);
                    else if (fz == Funzione::strumenti || fz == Funzione::meno_gas) ufficio.premi(T::giu);
                    else if (fz == Funzione::sinistra || fz == Funzione::lento) ufficio.premi(T::prima);
                    else if (fz == Funzione::destra || fz == Funzione::svelto) ufficio.premi(T::dopo);
                    else if (fz == Funzione::fuoco) { contato = false, v.sortita(ufficio.ordine()), al_tavolo = false; break; }
                    else if (fz == Funzione::ordini) { al_titolo = true; break; }
                } else if (fz == Funzione::rapporto) { if (era_lezione && v.finita()) finisci(); else rap = v.rapporto(); break; }
                else if (fz == Funzione::ordini) { v.finita() ? finisci() : ferma(); break; }
                else if (v.alla_lavagna() && (fz == Funzione::sopra || fz == Funzione::strumenti)) v.dito(fz == Funzione::sopra ? -1 : 1);
                else if (v.alla_lavagna() && fz == Funzione::destra) v.gesto(0);
                else if (v.alla_lavagna() && fz == Funzione::sinistra) v.gesti();
                else if (fz == Funzione::strumenti && v.dietro()) premi(v, 'c');         // chi sta dietro e guarda in basso guarda dal foro
                else if (const char c = lettera(fz)) premi(v, c);
            }
            const double gx = t.guarda_x, gy = t.guarda_y;
            if (!rap && !al_tavolo) leve.in(t);
            if (v.alla_lavagna()) t.guarda_x = gx, t.guarda_y = gy;       // il cappello serve a scegliere, non a girare la testa
        }
        const bool mira = !fogli && !pausa && !banco && !legge && !sfoglia && !rap && !al_tavolo && v.in_cabina() && (v.all_arma() || topo.guarda);       // in cabina il topo gira la testa; all'arma dell'osservatore, la canna
        f.topo_preso(mira);
        if (mira) {
            const auto topo_giu = SDL_GetMouseState(nullptr, nullptr);
            t.fuoco |= (topo_giu & SDL_BUTTON_LMASK) != 0, t.tiene_sguardo = v.all_arma() && (topo_giu & SDL_BUTTON_RMASK);
        } else topo.dimentica();
        const double ora = Finestra::secondi();
        const double ritmo = fogli || pausa || legge || sfoglia || banco || !in_volo() ? 1.0 : v.preferenze().ritmo;      // solo il volo cambia passo, non i fogli
        cassa.ritmo(ritmo), cassa.zitto(!f.davanti() && !imp.si("suono.fuori"));
        resto = std::min(resto + (ora - prima) * ritmo, 0.1), prima = ora;   // se il computer resta indietro il tempo rallenta, la fisica no
        for (; resto >= 1 / 60.0; resto -= 1 / 60.0) {
            if (fogli) fogli->forma(f.forma()), fogli->avanza(1 / 60.0), cassa.ricevi(fogli->suono());
            else if (legge) libro->avanza(1 / 60.0), cassa.ricevi(libro->suono());
            else if (sfoglia) albo->avanza(1 / 60.0), cassa.ricevi(albo->suono());
            else if (banco) banco->avanza(1 / 60.0), cassa.ricevi(banco->suono());
            else if (pausa) pausa->avanza(1 / 60.0), cassa.ricevi(pausa->suono());
            else if (rap) rap->avanza(1 / 60.0), cassa.ricevi(rap->suono());
            else if (foglio_carico) foglio_carico->avanza(1 / 60.0), cassa.ricevi(foglio_carico->suono());
            else if (in_carriera) scrivania->avanza(1 / 60.0), cassa.ricevi(scrivania->suono());
            else if (duella) duelli->avanza(1 / 60.0), cassa.ricevi(duelli->suono());
            else if (scrive_missioni) missioni->avanza(1 / 60.0), cassa.ricevi(missioni->suono());
            else if (a_scuola) scuola->avanza(1 / 60.0), cassa.ricevi(scuola->suono());
            else if (al_titolo && al_tavolo) titolo->avanza(1 / 60.0), cassa.ricevi(titolo->suono());
            else if (al_tavolo) notizie(1 / 60.0), ufficio.avanza(1 / 60.0), cassa.ricevi(ufficio.suono());
            else {                 // il tempo del viaggio può correre, finché il computer sta al passo
                const double t0 = Finestra::secondi();
                for (int k = 0; k < v.corsa() && (k == 0 || Finestra::secondi() - t0 < 0.012); ++k) topo.consuma(t), t.raddrizza = std::exchange(raddrizza, false), v.avanza(1 / 60.0, t);
                cassa.ricevi(v.suono()), conta();
                if (const double quanto = imp["leva.vibra"] / 100; quanto > 0) {      // la barra trema nella mano: colpi presi, armi, prato
                    const auto& io = v.mio();
                    const auto& sp = v.scena().spari;
                    bool spara = false;
                    if (spari_visti > sp.size()) spari_visti = 0;
                    for (; spari_visti < sp.size(); ++spari_visti) spara |= sp[spari_visti].chi == io.numero;
                    const std::size_t prese = io.botte.size();
                    if (prese > botte_viste) usb.vibra(0.9 * quanto, 0.7 * quanto, 160);
                    else if (spara) usb.vibra(0.25 * quanto, 0.55 * quanto, 70);
                    else if (io.a_terra && norma(io.vel) > 3) usb.vibra(std::min(0.4, norma(io.vel) / 60) * quanto, 0, 50);
                    botte_viste = prese;
                }
            }
            avvisi.avanza(1 / 60.0);
        }
        if (const std::lock_guard g(risposta.m); risposta.c_e) {
            risposta.c_e = false;
            if (risposta.leve) { if (banco && !risposta.file.empty()) risposta.scrive ? banco->esporta(risposta.file) : banco->ricevi(risposta.file); }
            else if (missioni && !risposta.file.empty()) risposta.scrive ? void(missioni->esporta(risposta.file)) : void(missioni->ricevi_file(risposta.file));
        }
        f.scrive((((in_carriera && scrivania->scrive()) || (scrive_missioni && missioni->scrive())) && !fogli && !banco && !legge && !sfoglia) || (banco && banco->scrive()));
        if (fogli) fogli->disegna(tela);
        else if (legge) libro->disegna(tela);
        else if (sfoglia) albo->disegna(tela);
        else if (banco) banco->disegna(tela);
        else if (pausa) pausa->disegna(tela);
        else if (rap) rap->disegna(tela);
        else if (foglio_carico) foglio_carico->disegna(tela);
        else if (in_carriera) scrivania->disegna(tela);
        else if (duella) duelli->disegna(tela);
        else if (scrive_missioni) missioni->disegna(tela);
        else if (a_scuola) scuola->disegna(tela);
        else if (al_titolo && al_tavolo) titolo->disegna(tela);
        else if (al_tavolo) ufficio.disegna(tela);
        else if (static const int salta = std::getenv("KOTS_SALTA") ? std::max(1, std::atoi(std::getenv("KOTS_SALTA"))) : 1; ++dipinti % salta == 0) v.disegna(p);      // nelle prove lunghe se ne disegna uno ogni tanti
        if (imp.si("vista.obiettivi")) avvisi.disegna(tela);
        ++quadri_n;
        if (ora - quadri_t >= 0.5) quadri = static_cast<int>(std::lround(quadri_n / (ora - quadri_t))), quadri_n = 0, quadri_t = ora;
        if (imp.si("schermo.quadri")) contaquadri.disegna(tela, 4, 3, std::to_string(quadri), 1, Allinea::sinistra, 0);
        f.presenta(tela, fogli ? pal : colori());
    }
    return 0;
} catch (const std::exception& e) {
    return allarme(e.what()), 1;
}

int main(int n, char** a) try {
    SDL_SetAppMetadata(TITOLO, KOTS_VERSIONE, "it.melchior.alidirame");          // il nome della finestra per il sistema: è anche quello della sua icona
    std::vector<std::string> v = accanto(n, a);
    std::vector<char*> q;
    for (auto& s : v) q.push_back(s.data());
    q.push_back(nullptr);
    bool riavvia = false;
    const int esito = gioca(n, q.data(), riavvia);
    if (riavvia) {                 // con altre mod si riparte da zero: i dati letti una volta sola si rileggono
#ifdef _WIN32
        _putenv_s("KOTS_TASTI", "");
        const std::string io = "\"" + std::string(SDL_GetBasePath()) + "ali-di-rame.exe\"";
        const char* solo[]{io.c_str(), nullptr};
        if (_spawnv(_P_NOWAIT, (std::string(SDL_GetBasePath()) + "ali-di-rame.exe").c_str(), solo) != -1) return esito;
#else
        unsetenv("KOTS_TASTI");
        execv("/proc/self/exe", q.data());
#endif
        std::perror("ali-di-rame: non si riavvia da solo");
    }
    return esito;
} catch (const std::exception& e) {
    return allarme(e.what()), 1;
}
