#pragma once
// Il banco di volo: si pilota, si spara, ci si fa sparare, si rompe un pezzo alla volta. Senza SDL, così gira anche nelle prove.

#include <map>
#include <memory>
#include <string>

#include "grafica/spari.hpp"
#include "grafica/raggi.hpp"
#include "grafica/arma_vicina.hpp"
#include "grafica/cabina.hpp"
#include "grafica/macchina_vicina.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/avversario.hpp"
#include "nucleo/equipaggio.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/registro.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/scuola.hpp"
#include "nucleo/sortita.hpp"
#include "rapporto.hpp"
#include "suono/ascolto.hpp"
#include "tastiera.hpp"

namespace kots {

inline constexpr const char* TITOLO = "Ali di Rame";

struct Tasti {                     // ciò che il giocatore tiene premuto
    double rollio = 0, beccheggio = 0, imbardata = 0, manetta = 0;   // −1…1; manetta: quanto cambia
    bool fuoco = false, taglia = false, bomba = false;  // taglia: il pulsante sulla cloche che toglie il contatto
    double guarda_x = 0, guarda_y = 0;   // dove gira la testa: −1 destra … 1 sinistra, 2 indietro; su e giù
    bool diretta = false;          // la barra è una leva vera: la mano che la muove è già quella del giocatore
    double manetta_a = -1;         // 0…1: la manetta sta lì; −1: non c'è una leva che lo dica
    double sguardo_x = 0, sguardo_y = 0;   // rad: di quanto il topo ha girato la testa dall'ultimo passo; a sinistra e in alto positivi
    bool raddrizza = false;        // la testa torna davanti
    bool tiene_sguardo = false;    // dietro l'arma: finché si tiene si guarda altrove, poi gli occhi tornano al mirino
    double mira_x = 0, mira_y = 0; // rad: di quanto il topo ha spostato l'arma dell'osservatore dall'ultimo passo; a sinistra e in alto positivi
};
struct Preferenze {                // quello che chi gioca ha scelto nelle impostazioni
    bool torna_vero = true, aiuto = true, numeri = false, cronaca = true, segni = true;
    int raggi = 2;             // la sezione dei nostri colpi: 0 mai, 1 le macchine, 2 anche i corpi
    int corsa_max = 8, avversario = 1;
    Regole regole;             // il grado di difficoltà (nucleo/grado.hpp)
    double cartelli = 1, barra = 1, ritmo = 1;     // quanto durano le frasi; quanto è svelta la barra coi tasti; la velocità di gioco
};
enum class Danno { tiranti, fuoco, ala, ruota, carrello, elica, acqua, pilota, coda };

class Volo {
public:
    static constexpr int QUANTI = AEREI_IN_VOLO;
    explicit Volo(int aereo = 0);
    void ricomincia(int aereo, bool campo = false);
    void sortita(const Ordine& o);     // una missione, dal campo o già in volo
    void lezione(Lezione::Tema t, int aereo);     // a scuola
    const Lezione* lezione() const { return lez_.get(); }
    void da_capo();                    // la stessa cosa, dall'inizio
    void ricorda(const std::string& percorso) { libro_orme_ = percorso, orme_ = Orme::leggi(percorso); }
    void ricorda(Fronte* f, const std::string& percorso, bool racconta = true) { fronte_ = f, libro_fronte_ = percorso, racconta_ = racconta; }     // il fronte attorno, e il suo diario; in carriera il diario lo tiene lei
    void preferisce(const Preferenze& p);
    const Preferenze& preferenze() const { return pref_; }
    bool al_rallentatore() const { return lento_; }          // almeno un pezzo di questo volo è andato sotto la velocità vera
    void segna_su(Obiettivi* o) { obiettivi_ = o; }
    void chiudi_i_conti();             // la sortita è finita davvero: quel che ha lasciato per terra si scrive
    const Sortita* missione() const { return sor_.get(); }   // nullptr: si vola e basta
    void si_lancia();
    bool finita() const { return lez_ ? lez_->finita() : sor_ && sor_->finita(*z_); }
    Partita partita() const { Partita p = sor_->partita(*z_); p.lento = lento_ || aiutato_; return p; }   // solo se è una missione
    void ginocchio() { mappa_ = !mappa_; }                   // la carta sul ginocchio
    void corri(int d);                 // il tempo del viaggio: ×1 ×2 ×4 ×8; davanti a un pericolo torna da sé a ×1
    int corsa() const { return corsa_; }
    void dal_campo() { dal_campo_ = !dal_campo_, ricomincia(aereo_, false); }   // si comincia a terra, davanti alle tende, a motore spento
    double manetta() const { return manetta_; }
    void motore();                 // chiama gli avieri: contatto; poi via i tacchi
    void rientro();                // l'automatico riporta a casa e atterra
    bool parte_da_terra() const { return dal_campo_; }
    const Avieri& avieri() const { return sor_ ? sor_->avieri : avieri_; }
    void campo() { dal_campo_ = false, ricomincia(aereo_, !campo_); }   // con le truppe a terra, o solo cielo
    bool a_terra() const { return vista_ >= 4; }    // si guarda da terra: i tasti dei danni valgono per ciò che si vede
    void avanza(double dt, const Tasti& t);
    void disegna(Pittore& p);
    void danno(Danno d);
    void contraerea();             // accende e spegne
    void vista() { vista_ = (vista_ + 1) % (campo_ ? 7 : 4); }
    void automatico() { if (posto_) return cartello("ai comandi c'è il pilota: {posto} per tornare davanti"); auto_ = !auto_; }
    void cambia_posto();           // sui biposto: dalla barra all'arma dell'osservatore, e ritorno. Chi si lascia continua da sé
    bool dietro() const { return posto_ > 0; }
    void china();                  // l'osservatore lascia l'arma e guarda dal foro nel pavimento: la macchina fotografica, o il traguardo per le bombe
    bool chinato() const { return posto_ == 1 && vista_ == 2 && giu_; }
    double traguardo() const;      // rad dalla verticale, avanti; 0 se si fotografa
    void gesti();                  // la lavagna dei segnali: si apre e si chiude
    bool alla_lavagna() const { return lavagna_; }
    void gesto(int n);             // 1…6, com'è scritto sulla lavagna; 0: quello sotto il dito
    void dito(int d) { dito_ = std::clamp(dito_ + d, 1, comanda_lui() ? 6 : 1), lavagna_t_ = 9; }
    bool in_cabina() const { return vista_ == 2; }                  // il topo gira la testa
    double testa_giro() const { return testa_x_ * 1.45; }          // rad, a sinistra positivo
    double testa_alzo() const { return testa_y_; }
    bool all_arma() const { return posto_ > 0 && vista_ == 2; }     // il topo muove la mitragliatrice
    const PostoDietro* posto_dietro() const { return dietro_visto_.empty() ? nullptr : &dietro_visto_.begin()->second; }
    void aiuto() { aiuto_ = !aiuto_; }
    void raggi();                  // la sezione a raggi X dei nostri colpi: si accende e si spegne
    static std::map<std::string, Sagoma> sagome(const Scena& z);        // com'è fatto ognuno di quelli che si sono colpiti
    double mira_giro() const { return mira_giro_; }                // rad: dov'è puntata l'arma dell'osservatore
    double mira_alzo() const { return mira_alzo_; }
    int posto() const { return posto_; }
    void quale_motore();           // sui plurimotori: manetta e contatto agiscono su uno solo, poi sul prossimo, poi su tutti
    int motore_scelto() const { return scelto_; }
    void lampada() { lume_ = !lume_; }
    void persiane(int verso);      // davanti al radiatore, dove ci sono: 1 apre, -1 chiude; in fondo alla corsa le riprende il pilota
    void butta_serbatoio();        // due volte di fila
    void luci();                   // quelle sotto l'ala, per atterrare: non tutti gli aerei le hanno
    void tempo() { cielo_ = (cielo_ + 1) % 5, applica_tempo(); }
    const Tavolozza& tavolozza() const { return pal_; }
    void numeri() { numeri_ = !numeri_; }        // la riga coi numeri anche in cabina
    Velivolo& mio_() { return z_->corpi[0]; }    // per le prove
    int aereo() const { return aereo_; }
    bool con_campo() const { return campo_; }
    void guarda(int vista) { vista_ = vista; }
    void avversario(int quale);    // 0 pacifico, 1 novellino, 2 buono, 3 asso: ricomincia
    void sfida() { avversario((duello_ + 1) % 4); }
    int duello() const { return duello_; }
    std::unique_ptr<Rapporto> rapporto() const;   // com'è andata fin qui; il volo si può riprendere
    const Registro& registro() const { return reg_; }
    const Scena& scena() const { return *z_; }
    const Velivolo& mio() const { return z_->corpi[0]; }
    const QuadroSonoro& suono() const { return ascolto_.quadro(); }   // ciò che si sente dopo l'ultimo passo, da dove si guarda
    Orecchio orecchio() const;
    struct Sguardo { V3 da, a; double lente = 1; };
    double largo() const;
    Sguardo sguardo(bool con_lente) const;   // fuori dalla cabina: da dove si guarda, e che cosa
    void cartello(std::string s) { cartello_ = Tastiera::scrivi(std::move(s)), cartello_t_ = 1.6 * pref_.cartelli; }   // due parole a chi gioca, per un attimo

private:
    Preferenze pref_;
    bool lento_ = false, aiutato_ = false;      // almeno un pezzo di questo volo: al rallentatore; con gli aiuti di un grado più facile
    Mano istruttore_;
    double stallo_t_ = 0;
    void regola_il_mio();
    void segni(Pittore& p);            // chi c'è attorno, e dove sparargli: solo nei gradi che lo concedono
    std::unique_ptr<Scena> z_;
    std::unique_ptr<Fumi> fumi_;
    std::map<std::string, Modello> modelli_;   // uno per tipo d'aereo
    std::vector<std::size_t> visti_;
    Automatico pilota_, altro_;
    Parco parco_;
    std::size_t botti_ = 0, impatti_ = 0, spari_letti_ = 0, schizzi_ = 0;
    Spari spari_;                      // vampe, scie, lampi negli occhi
    bool raggi_su_ = true;
    SezioneX sezione_, sezione_corpo_;
    std::map<std::string, Sagoma> sagome_;
    void sezioni(Tela& t, int y);
    Cabina& cabina(const Velivolo& v);
    std::map<int, double> botte_;  // fino a quando si sono viste le botte di ciascuno
    struct Sito { int pezzo = -1, camion = -1, drappello = -1; V3 dove; } siti_[2];   // 0 nostro, 1 loro
    bool campo_ = false;
    int raffica_ = 0;
    Carattere grande_, piccolo_;
    int aereo_ = 0, vista_ = 0;
    bool auto_ = false, aiuto_ = true, lume_ = true;      // lume_: la lampada sugli strumenti, di notte
    double bx_ = 0, by_ = 0, bz_ = 0, manetta_ = 1;
    V3 camera_{-12, 0, 3};
    std::map<int, Cabina> cabine_;
    std::map<int, PostoDietro> dietro_visto_;    // l'arma vista da chi le sta dietro
    int posto_ = 0;                // 0 ai comandi, 1 all'arma dell'osservatore, o a prua sui grandi; 2 a quella di poppa
    int scelto_ = -1;              // il motore a cui parlano manetta e contatto; −1 tutti
    double leva_era_ = -1;         // dov'era la manetta vera quando lo si è scelto
    bool taglio_prima_ = false;
    void siedi(int posto);
    double mira_giro_ = PI, mira_alzo_ = 0.18, svelta_ = 0, tiene_ = 0;   // dove si vuole la canna, negli assi dell'aereo; quanto a lungo si è premuto; quanto si tiene il bersaglio mentre l'aereo gira
    double guida_giro_ = 0, guida_alzo_ = 0;     // lo sguardo arriva prima della canna
    Quat prima_q_;
    int razzi_su_ = 0, bossolo_moschetto_ = -1;
    int colpi_dietro_ = -1;
    Automatico agli_ordini_;       // il pilota, quando lo si è toccato sulla spalla
    double tocco_fino_ = -1, tocco_prua_ = 0, tocco_quota_ = 0;
    int tocco_x_ = 0, tocco_z_ = 0;
    void muovi_mira(double dt, const Tasti& t);
    void tocca(const Tasti& t);
    Comandi guida(Scena& z);       // chi sta alla barra quando non è chi gioca
    bool alla_mitragliatrice() const;            // si guarda da lì, e l'arma c'è ancora
    void bossoli();
    std::map<int, PostoMacchina> giu_visto_;
    bool giu_ = false, scatto_ = false, su_giu_ = false;     // chinato; il pulsante e la ghiera erano già premuti
    double corregge_ = 0, sgancio_ = 0;          // rad: quanto si è spostato il filo dalla tabella, per il vento; s
    void dal_foro(double dt, const Tasti& t);
    void carte_dal_foro(Tela& t) const;
    bool alle_bombe() const;
    bool al_carico() const;       // ceste o manifestini: la leva è la stessa, il punto di caduta lo decide il vento
    V3 cade_qui_;                 // dove finirebbe quello che si lascia adesso, rifatto a ogni fotogramma
    double testa_x_ = 0, testa_y_ = 0;   // il collo non scatta
    double posa_giro_ = 0, posa_alzo_ = 0, collo_ = 7, quieto_ = 0;     // dove il topo ha lasciato la testa, rad; quanto è svelto il collo; s da quando il topo è fermo
    void gira_la_testa(double dt, const Tasti& t);
    double gas_ = 0;               // la mano va alla manetta, e ci resta un attimo
    bool numeri_ = false;
    int cielo_ = 0;
    Tavolozza pal_ = Tavolozza::piave();
    std::array<double, 7> tinta_{};              // il tempo con cui è stata mescolata
    int tinte_ = 0, stese_ = -1;
    int partita_ = 0;
    int duello_ = 0;               // 0: l'altro vola e basta
    Avversario lui_, io_;          // io_: quando il nostro automatico deve combattere
    Mitragliere dietro_, poppa_;   // chi siede alle spalle del giocatore, e chi sta in fondo sui grandi
    Ricognitore spia_;             // il nostro automatico, su un biposto
    Registro reg_;
    std::vector<Fermo> fermi_;     // uno per momento, nello stesso ordine
    std::size_t buone_ = 0;        // fin dove la fotografia è quella definitiva
    Ascolto ascolto_;
    std::string cartello_;
    double cartello_t_ = 0, maniglia_t_ = -99;     // quando si è toccata la maniglia del serbatoio
    bool dal_campo_ = false, rientra_ = false, tagliato_ = false;
    int base_ = -1;                // il nostro campo, indice nella scena
    Avieri avieri_;
    Arredi arredi_;
    Arredi retrovie_;
    std::unique_ptr<Sortita> sor_;
    std::unique_ptr<Lezione> lez_;    // si vola con l'istruttore
    bool aiuto_era_ = true;
    bool meta(V3& dove, std::string& nome) const;     // dove si va adesso
    Regole::Mano mano() const;
    int quaderno(Tela& t);             // la prova in corso; torna la prima riga libera sotto
    void bandierine(Pittore& p) const;
    Orme orme_;                       // quel che le sortite di prima hanno lasciato sul terreno
    Fronte* fronte_ = nullptr;
    std::string libro_fronte_;
    bool racconta_ = true;
    Obiettivi* obiettivi_ = nullptr;
    std::string libro_orme_;          // dove si scrive; vuoto: non si ricorda niente
    bool scritte_ = false;
    std::string annuncio_;         // la voce della missione: più grande e più a lungo di un cartello
    double annuncio_t_ = 0;
    int corsa_ = 1;
    bool mappa_ = false;
    Tela ginocchio_{300, 208};
    Inquadratura gin_;             // che cosa mostra adesso la carta sul ginocchio
    Carattere medio_;
    bool lavagna_ = false;         // i segnali alla pattuglia
    int dito_ = 1;
    double lavagna_t_ = 0;
    Schiera prossima_schiera() const;
    bool comanda_lui() const;      // vero: gli altri guardano noi
    void disegna_lavagna(Tela& t, const Pittore& p);
    void comincia();               // ciò che è uguale per ogni volo
    int altro_in_vista() const;    // l'aereo che conta: −1 nessuno
    void carta_sul_ginocchio(Tela& t);
    Comandi da_solo(Velivolo& v);  // l'automatico dal rullaggio all'atterraggio
    void fotografa();
    void applica_tempo();
    void colora_il_tempo();
    void strumenti(Tela& t);
    Sito schiera_campo(bool italiano, V3 o, int bersaglio, std::uint64_t seme);
    void danno_terra(int k);
    int mezzo_in_vista() const;    // quale mezzo riceve i danni da tastiera
    V3 centro_in_vista() const;
};

}  // namespace kots
