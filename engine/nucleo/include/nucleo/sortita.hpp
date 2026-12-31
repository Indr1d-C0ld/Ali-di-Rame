#pragma once
// La sortita: un ordine di volo, i luoghi veri dove si svolge, chi si incontra, e che cosa vuol dire averla compiuta. Senza finestra: si prova da sola.
// Nessun punteggio: ci sono lastre buone, una campata spezzata, un pallone che brucia, un biposto riportato a casa.

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/allestimento.hpp"
#include "nucleo/fotografia.hpp"
#include "nucleo/avieri.hpp"
#include "nucleo/avversario.hpp"
#include "nucleo/equipaggio.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/scenario.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/grado.hpp"
#include "nucleo/registro.hpp"
#include "nucleo/lanci.hpp"
#include "nucleo/pattuglia.hpp"
#include "nucleo/scena.hpp"

namespace kots {

enum class Compito : std::uint8_t { caccia, scorta, pallone, colonna, campo, fotografie, artiglieria, ponte, agente, paracadute, segnali, piccioni, volantini, bombardamento, sommergibile };
inline constexpr int COMPITI = 15, AEREI_IN_VOLO = 30;
inline bool per_le_spie(Compito c) { return c >= Compito::agente && c <= Compito::piccioni; }        // il servizio informazioni
inline bool al_bersaglio(Compito c) { return c == Compito::ponte || c == Compito::colonna || c == Compito::campo || c == Compito::bombardamento || c == Compito::sommergibile; }      // qualcosa da colpire a terra, o sotto il pelo dell'acqua
inline bool di_notte(Compito c) { return c == Compito::agente || c == Compito::paracadute || c == Compito::piccioni; }
const char* nome_di(Compito c);
const char* file_di(int aereo);                // 0 Hanriot, 1 Albatros, 2 SAML, 3 Brandenburg, 4 Caproni, 5 Brandenburg da bombardamento notturno, 6 Aviatik, 7 UFAG, 8 SPAD, 9 Phönix D.I, 10 Camel, 11 Phönix C.I, 12 SPAD XIII, 13 Phönix D.II, 14 Nieuport 11, 15 Pomilio PE, 16 R.E.8, 17 SVA 5, 18 Albatros D.V, 19 DFW C.V, 20 SIA 7B, 21 SP.3, 22 Nieuport 27, 23 Bristol F.2b, 24 AEG G.IV, 25 Gotha G.IV, 26 Voisin, 27 Macchi M.5, 28 Brandenburg W.18, 29 Lohner L
const char* reparto_di(int aereo);             // chi lo vola, se non si dice altro
const char* casa_di(int aereo);                // il campo del suo reparto
int arrivo_di(int aereo);                      // da che giorno quel reparto ce l'ha
int partenza_di(int aereo);                    // l'ultimo giorno che vola qui: i tedeschi tornano in Francia a marzo del 1918
inline bool in_servizio(int aereo, int giorno) { return giorno >= arrivo_di(aereo) && giorno <= partenza_di(aereo); }
inline bool aereo_nostro(int a) { return a == 0 || a == 2 || a == 4 || a == 8 || a == 10 || a == 12 || a == 14 || a == 15 || a == 16 || a == 17 || a == 20 || a == 21 || a == 22 || a == 23 || a == 26 || a == 27; }
inline bool aereo_biposto(int a) { return (a >= 2 && a <= 5) || a == 7 || a == 11 || a == 15 || a == 16 || a == 19 || a == 20 || a == 21 || a == 23 || a == 24 || a == 25 || a == 26 || a == 29; }      // ha qualcuno oltre al pilota
inline bool aereo_grande(int a) { return a == 4 || a == 24 || a == 25; }       // più motori, e più di due uomini: il Caproni, l'AEG e il Gotha
inline bool aereo_notturno(int a) { return a == 5 || a == 24 || a == 25; }     // il comando lo manda solo di notte
inline bool aereo_idro(int a) { return a >= 27 && a <= 29; }             // parte dall'acqua e ci torna: ha una base sua, e i prati non fanno per lui
inline bool aereo_delle_spie(int a) { return a == 26; }      // il Voisin, nel 1918: porta gli informatori e quello che gli serve, e nient'altro [F, dossier 62]
const std::vector<SchedaCarico>& carichi_di(int aereo);  // che bombe può portare; vuoto per i caccia
inline constexpr int SENZA_BOMBE = -1, CARICO_DEL_COMANDO = -2;
inline constexpr double PRATO_MOLLE = 0.05;      // attrito in più sotto le ruote: da qui in su un biposto lascia a terra le bombe che non gli servono [S]
inline bool aereo_britannico(int a) { return a == 10 || a == 16 || a == 23; }
inline bool aereo_da_caccia(int a) { return !aereo_biposto(a) || a == 23; }      // il Bristol ha due posti, ma lo si vola con l'arma di prua [F, dossier 58]
inline bool aereo_tedesco(int a) { return a == 18 || a == 19 || a == 24; }
inline bool aereo_solitario(int a) { return a == 17; }   // un ricognitore lontano a un posto solo: fa le fotografie da sé, e se lo attaccano scappa
inline bool servono_le_bombe(Compito c) { return c == Compito::sommergibile || c == Compito::bombardamento || c == Compito::ponte || c == Compito::colonna || c == Compito::campo; }
inline bool sceglie_le_bombe(Compito c, int a) { return a == 10 ? c == Compito::colonna || c == Compito::campo : (aereo_biposto(a) || aereo_solitario(a)) && !(c >= Compito::agente && c <= Compito::volantini); }      // per il servizio informazioni e coi manifestini il carico è un altro
bool adatto(Compito c, int aereo);
struct Ordine;
const char* blindata_di(int giorno);           // la Lancia di quel giorno: due torrette fino a febbraio 1918, poi una
int blindate_di(const Ordine& o);              // quante autoblindo sulla strada: con la colonna italiana, o alle calcagna di quella austriaca
inline int biposto_di(bool nostro) { return nostro ? 2 : 3; }     // il ricognitore da scortare, o da cacciare
inline int gregario_di(int a) { return a == 29 ? 28 : !aereo_da_caccia(a) ? (aereo_britannico(a) ? 10 : aereo_nostro(a) ? 0 : aereo_tedesco(a) ? 18 : 1) : a; }       // la scorta di un biposto, o un compagno del proprio reparto
inline constexpr int DEL_GIORNO = 5;           // il tempo che faceva davvero quel giorno (nucleo/clima.hpp)
Meteo tempo_numero(int k);                     // 0 sereno, 1 gelo, 2 tramontana, 3 pioggia, 4 afa: sempre quello, per chi vuole scegliere
int primo_giorno();                            // da quando il fronte è sul Piave, e fino a quando ci resta
int ultimo_giorno();
int armistizio();               // il 4 novembre 1918: fin lì arriva una missione scritta
int ultimo_volo();

struct Tappa {
    V3 p;
    std::string nome;
};
enum class Zona : std::uint8_t { piave, grappa, altopiano };             // davanti a che pezzo di fronte si lavora: gli ordini del Grappa e dell'Altopiano hanno i loro luoghi
inline constexpr int ZONE = 3;
const char* nome_di(Zona z);
Zona zona_del(int reparto);                    // dal suo settore; l'indice è quello in Schieramento
double sotto_le_nubi(Zona z);                  // m sulla pianura: quanto stanno in alto i monti su cui si lavora. Le nubi basse lì sono già a terra
struct Provenienza { std::string campo, reparto; int numero = -1; Zona zona = Zona::piave; };      // da dove si parte e con chi, quando non è il reparto di sempre; numero: indice in Schieramento
struct Ordine {
    Compito compito = Compito::caccia;
    int aereo = 0, tempo = 0, avversari = 2;   // avversari: 0 nessuno, 1 novellini, 2 buoni, 3 assi
    bool da_terra = true;
    std::uint64_t seme = 1;
    // --- ricavati dalla carta
    double ora = 7;                            // del giorno, in ore: l'orologio di chi vola, con l'ora legale di casa sua
    int giorno = 0;                            // nucleo/clima.hpp
    double solare() const;                     // la stessa ora, detta dal sole
    bool al_buio() const;                      // si parte prima dell'alba o dopo il tramonto
    Meteo cielo(double ora_solare) const;
    int numero = 1;
    std::string casa, reparto, luogo, data;
    std::vector<std::string> testo;
    std::vector<Tappa> tappe;                  // la rotta, fino a prima del ritorno
    int carico = SENZA_BOMBE;                  // quale di carichi_di()
    Allestimento allestimento;                 // benzina, nastri, peso di chi vola: solo sull'aereo di chi gioca
    int lavoro = 0;                            // la tappa da cui comincia il compito
    V3 meta, meta_b;                           // il bersaglio; per lastre, colonne e ponti va da qui a lì; per chi atterra di là, il prato e quello di riserva
    double corsa = 0, corsa_b = 0;             // rad: il verso lungo dei due prati
    std::shared_ptr<const Duello> duello;      // se c'è, è uno scontro già scritto (nucleo/duello.hpp), e chi gioca è il numero `lato`
    int lato = 0;
    std::shared_ptr<const Scenario> scenario;  // se c'è, è una missione scritta nell'editor (nucleo/scenario.hpp): come i duelli, sta fuori dalla guerra
    int reparto_n = -1;                        // indice in Schieramento; −1: si ricava dal nome
    Pattuglia pattuglia;                       // con chi si vola
    Zona zona = Zona::piave;
    bool voluto = false;                       // il bersaglio l'ha segnato il comando, non il caso
    std::string perche;                        // e allora dice perché
    Linea linea;                               // dove si combatte quel giorno
    double usura = 0;                          // il motore: 0 appena revisionato, 1 quando la revisione è scaduta, 2 molto dopo
    std::string pittura;                       // il segno sul nostro aereo; vuoto: la livrea del tipo
    bool sul_serio = false;                    // carriera: quello che succede al corpo di chi gioca resta scritto
    Regole regole;                             // il grado di difficoltà: chi c'è di là è più o meno bravo
    double teli_da = 0, teli_a = 0;            // ora solare: da quando a quando i segnali restano stesi
    static Ordine scrivi(Compito c, int aereo, int tempo, int avversari, bool da_terra, std::uint64_t seme, int giorno = -1, double ora = -1, int carico = CARICO_DEL_COMANDO, const Provenienza* sede = nullptr, const std::vector<Retrovia>* retro = nullptr, const Disegno* vuole = nullptr, const Linea* linea = nullptr);  // giorno e ora: −1, li sceglie il comando
};

inline bool caccia_notturna(const Ordine& o) { return !o.scenario && o.compito == Compito::caccia && o.al_buio(); }      // al bombardiere, non al ricognitore
inline const char* titolo_di(const Ordine& o) { return o.scenario ? o.scenario->titolo.c_str() : o.duello ? o.duello->titolo.c_str() : caccia_notturna(o) ? "Caccia notturna" : nome_di(o.compito); }

struct Fatto {                     // qualcosa da mettere nel registro di volo
    Azione azione = Azione::partenza;
    int peso = 2;
    std::string titolo, testo;
};
struct Esito {
    bool compiuto = false, rientrato = false, perso = false, croce = false;      // croce: ha colpito la Croce Rossa
    std::string titolo;
    std::vector<std::string> righe;
};

class Sortita {
public:
    explicit Sortita(Ordine o) : ordine(std::move(o)) {}
    Ordine ordine;
    std::unique_ptr<Scena> apri(const Orme* orme = nullptr);   // la scena pronta: corpi[0] è chi gioca. Le orme: quel che le sortite prima hanno lasciato
    void comanda(Scena& z);                    // dentro avanza(): tutti tranne chi gioca, e il suo osservatore
    void passo(Scena& z, double dt);           // una volta a quadro
    Comandi da_solo(Scena& z);                 // l'automatico fa tutta la missione, dal contatto all'atterraggio
    Comandi guida(Scena& z);                   // da_solo, senza badare a chi vola vicino
    bool duella_ = false;                      // sta duellando: lì a scansarsi ci pensa chi duella

    Avieri avieri;
    int base = -1;                             // il nostro campo
    std::string dice;
    bool segni_scritti = true;     // impostazione: i segni degli altri anche per iscritto                          // da mostrare una volta
    std::vector<Fatto> fatti;                  // da scrivere nel registro
    int tappa = 0;                             // la prossima
    bool a_casa = false;                       // la rotta è finita: si torna
    std::vector<Lastra> lastre;
    std::vector<V3> occupati_;     // dove la missione ha già messo le sue cose: lì niente retrovie
    int vittorie = 0;
    double fatto() const { return fatto_; }    // 0–1
    bool compiuto() const { return compiuto_; }
    V3 prossima(const Scena& z) const;         // dove si deve andare adesso
    std::string prossima_nome() const;
    V3 mira(const Scena& z) const;             // che cosa inquadrare: il bersaglio dov'è davvero, o la prossima tappa vista da questa quota
    int altro(const Scena& z) const;           // chi interessa guardare: il nemico più vicino, poi l'amico; −1 nessuno
    bool pericolo(const Scena& z) const;       // il tempo torna a scorrere come deve
    std::string si_lancia(Scena& z);           // chi gioca lascia l'aereo: la prima volta avverte, la seconda va. Torna quello che si legge
    const Lancio* il_nostro_salto(const Scena& z) const;       // dov'è chi gioca, se si è lanciato
    static bool saltato(const Scena& z, int numero, int posto, V3* dove = nullptr);
    Esito esito(const Scena& z) const;
    bool finita(const Scena& z) const;         // a casa e fermi, o perduti: si va al rapporto
    void annota(Registro& r, const Scena& z);  // i fatti di questo quadro, nel registro di volo
    Missione scheda(const Scena& z) const;     // l'ordine e com'è andata, da mettere in cima al rapporto
    static V3 caduta(const Velivolo& v, const Suolo& s);   // dove cadrebbe una bomba lasciata adesso
    static constexpr int LASTRE = 12, BASTANO = 9;
    static constexpr double COPERTA = 0.75;    // quanta striscia deve stare su lastre leggibili, se le fa chi gioca
    // --- la macchina fotografica e il traguardo di mira, quando all'osservatore ci pensa chi gioca
    MacchinaAerea macchina;
    bool a_mano = false;                       // lo scatto e lo sgancio non li fa nessun altro
    bool fotografico() const { return ordine.compito == Compito::fotografie || ordine.compito == Compito::segnali; }
    bool scatta(Scena& z);                     // falso: la macchina non era pronta
    double coperta(int volte = 1) const;       // 0–1: quanta striscia sta su almeno tante lastre leggibili
    double lungo_la_striscia(V3 p, double* storto = nullptr) const;   // 0 all'inizio, 1 alla fine
    static double angolo_di_caduta(double alta, double vel);           // rad dalla verticale: quello che dà la tabella a chi conosce quota e velocità. Il vento non lo sa

    // --- i voli per il servizio informazioni (spie.cpp)
    enum class Agente : std::uint8_t { nessuno, a_bordo, scende, alla_coda, saluta, corre, appeso, al_sicuro, preso, morto };
    Agente agente = Agente::nessuno;
    double allarme = 0;                        // 0–1 e oltre: quanto rumore si è fatto di là. Oltre la soglia arriva la pattuglia
    const Automatico& pilota_automatico() const { return pilota_; }
    int quale_prato() const { return scelto_; }                       // 0 quello dell'ordine, 1 quello di riserva
    int carichi() const { return carichi_; }   // ceste o pacchi ancora a bordo
    V3 cadrebbe(const Scena& z) const;         // dove finirebbe quello che si lascia adesso, col vento che c'è
    bool leva_diversa(const Scena& z) const;   // la leva delle bombe comanda la botola, la cesta o i pacchi
    bool tira_la_leva(Scena& z);
    bool sul_prato() const { return sul_prato_; }
    const Base& prato(int i) const { return prati_[static_cast<std::size_t>(i)]; }

    // --- il fronte attorno (attorno.cpp). Con un fronte, chi si incontra è gente dell'albo, e i voli del giorno passano davvero dove dicono gli ordini
    const Fronte* fronte = nullptr;            // già portato a quel giorno e a quell'ora; si mette prima di apri()
    struct Chi { int persona = -1, dietro = -1; };
    Chi chi_e(int corpo) const;                // chi c'è su un aereo; −1: non si sa
    std::string firma(int corpo) const;        // «Feldwebel Anton Huber, Flik 51/J»
    int gregario() const;                      // il corpo del nostro gregario, −1 se non c'è
    int in_giro() const;                       // quanti aerei d'altri volano qui attorno adesso
    Partita partita(const Scena& z) const;     // un duello, com'è andato: per il libro dei duelli
    int sorte_di(const Scena& z, int posto) const;     // 0 vola, 1 a terra o perduto, 2 se n'è andato
    struct StatoScopo { std::string testo; int stato = 0; double quanto = 0; bool facoltativo = false; };      // stato: 0 da fare, 1 fatto, 2 mancato
    std::vector<StatoScopo> scopi() const;     // di una missione scritta, uno per uno (missione.cpp)
    int corpo_di(int posto) const { for (const auto& [i, c] : duello_chi_) if (i == posto) return c; return -1; }
    Intervento racconta(const Scena& z) const; // che cosa è successo, detto all'albo
    std::vector<std::string> nomi(const Intervento& i) const;      // le stesse cose, per il rapporto: chi c'era, chi non è tornato, chi ce l'aveva con noi

    // --- la pattuglia (pattuglia.cpp)
    struct Compagno {
        enum class Come : std::uint8_t { vicino, lontano, combatte, rientra, via, perduto, insegue };
        int corpo = -1, posto = 0;
        bool guida = false;
        Come come = Come::vicino;
        Segnale ordine = Segnale::nessuno;
        std::string nome;
    };
    std::vector<Compagno> compagni(const Scena& z) const;
    std::string segnala(Scena& z, Segnale che, Schiera nuova = Schiera::cuneo);     // quel che si legge: chi ha visto, e chi no
    Schiera schiera() const { return schiera_; }
    struct Tattica { int attacchi = 0, coperture = 0, esche = 0, soccorsi = 0, raccolte = 0, successioni = 0, rese = 0, ripieghi = 0; };      // quante volte: per il rapporto e per le prove
    const Tattica& tattica() const { return tattica_; }
    std::string saluta(Scena& z);              // la mano a chi vola accanto
    const Condotta& condotta() const { return condotta_; }
    int capo_pattuglia() const;                // il corpo di chi ci guida; −1: nessuno, o noi

    // per le prove: che cosa sta facendo l'automatico, e con chi
    const Avversario& duello() const { return duello_; }
    int preda() const { return preda_; }

private:
    enum class Parte : std::uint8_t { libero, copre, esca, soccorre };         // che cosa gli tocca nello scontro (tattica.cpp)
    enum class Ruolo_ : std::uint8_t { caccia, gregario, ricognitore, pattuglia };   // pattuglia: il capo di un volo del giorno; ha la sua rotta, e combatte se gli conviene
    struct Volante {
        int corpo = 0;
        bool nostro = false;                   // dalla parte di chi gioca
        Ruolo_ ruolo = Ruolo_::caccia;
        Avversario a;
        Ricognitore r;
        Mitragliere m, m2;                     // m2: quello di poppa, sui grandi
        Automatico p;
        int preda = -1;
        double scelta = 0, vuoto = 0;
        bool partito = false, contato = false, in_salvo = false;
        // --- chi è, e che cosa era venuto a fare
        int persona = -1, dietro = -1, uscita = -1, capo = -1;     // capo: il corpo di chi segue; −1, chi gioca
        std::vector<V3> via;                   // la rotta che gli resta
        std::size_t passo = 0;
        Impiego che = Impiego::pattuglia;
        V3 meta, cerca;                        // cerca: dove gli hanno detto di guardare
        bool ha_cerca = false, combattuto = false, lavorato = false;
        bool scontato = false;                 // il grado di difficoltà gli è già stato tolto o aggiunto
        double nato = 0, finito_a = -1, visto = -1e9, occhi = 0.5, disciplina = 0.55, lasciato = -1e9, giri = 0;
        int rifiutata = -1;                    // una preda che non vale il rischio
        int posto = 0;                         // nella nostra pattuglia, da 1; 0: non ne fa parte
        bool guida = false, aspetta = false;   // è il capo, e noi il suo gregario; gira sul campo finché non si è saliti
        bool al_posto = false;     // in formazione, a questo passo
        Segnale segnale = Segnale::nessuno;    // l'ultimo ordine che ha visto
        int indicata = -1;                     // chi gli è stato indicato
        double fino_a = 0;
        Parte parte = Parte::libero;
        bool schierata = false, aspetta_esca = false, finito_capo = false, salutato = false;       // di chi comanda: ha dato l'attacco; aspetta che abbocchino
        double lasciati = 0, riposa = 0;       // riposa: dopo un soccorso, prima di un altro
        bool arreso = false, ripiegato = false, pianto = false;        // ha alzato le mani; ha scelto di scendere; i suoi l'hanno visto cadere
        int risparmiato = -1;                  // chi ha lasciato andare
        int annunciata = -1;                   // il nemico che ha già segnalato
    };
    struct Ondata { double raggio = 5000; V3 dove; int quanti = 1; double bravura = 0.6; bool fatta = false; };
    std::vector<Volante> chi_;
    void fa_gli_sconti(Scena& z);
    std::size_t sconti_fuoco_ = 0, sconti_nidi_ = 0;
    bool radunata_ = false;
    Schiera schiera_ = Schiera::cuneo;
    Condotta condotta_;
    Tattica tattica_;
    double muto_ = -1;                         // un segnale alla volta
    Volante* volante(int corpo);
    double pensa_ = 0, detto_ = -1e9;
    void accenna(Scena& z, int corpo, Gesto g, double dura, V3 dove = {1, 0, 0});
    void dondola(Scena& z) const;
    bool vivo(const Scena& z, const Volante& k) const;
    void pensa_squadre(Scena& z);
    bool fa_la_sua_parte(Scena& z, Volante& k, Velivolo& v);
    bool in_pattuglia(const Volante& k) const;
    int pattuglia_in_volo() const;
    void raduna(Scena& z);
    void guida_il_capo(Scena& z, Volante& k, Velivolo& v);
    bool tiene_il_posto(Scena& z, Volante& k, Velivolo& v);
    void conta_pattuglia(Scena& z);
    std::vector<Ondata> ondate_;
    double fatto_ = 0, t0_ = 0, ultimo_ = -1e9, avviso_ = -1e9, sveglia_ = 0, partito_ = 0, fine_ = -1, conta_ = 0, flak_ = 0;
    bool compiuto_ = false, fallito_ = false, tornati_ = false, decollato_ = false, annunciato_ = false, in_lavoro_ = false, spia_messa_ = false, compagno_ = false;
    int amico_ = -1, capo_ = -1;               // il biposto da scortare, in chi_; di chi è gregario il gregario
    std::string dove_;                         // dove si è atterrati
    std::vector<bool> batterie_;               // di chi è ogni batteria: vero se di chi gioca
    std::array<int, 2> truppe_{0, 0};          // gli uomini della colonna, da … a
    std::vector<int> blindate_;                // le autoblindo, da qualunque parte stiano
    static bool blindata_ferma(const Scena& z, int k);
    std::string colpiti_in_strada() const;
    bool blindate_via_ = false;                // le nostre partono quando arriva chi gioca
    std::vector<int> mezzi_, parcheggiati_, crivelli_;    // crivelli_: i colpi presi da ciascun aereo in fila
    std::size_t centri_ = 0;
    int fuori_ = 0, mezzi_fuori_ = 0, blinde_fuori_ = 0, aerei_fuori_ = 0, tele_fuori_ = 0, campate_ = 0, gia_tele_ = 0, gia_campate_ = 0, caduti_ = 0, persi_ = 0, interi_ = 0;
    std::vector<int> gia_rotti_;       // per ogni ponte: le campate che mancavano già
    std::array<bool, 12> prese_{};
    bool mani_mie_ = false;                    // almeno una lastra l'ha fatta chi gioca
    int passaggio_ = 0;                        // 0 fuori dalla striscia, 1 dentro
    void sviluppa(Lastra& l, Scena& z);
    // il tiro d'artiglieria
    struct Tiro { double cade = 0; V3 dove; bool efficacia = false; };
    std::vector<Tiro> tiri_;
    V3 errore_;
    int salve_ = 0, corretti_ = 0;
    double prossimo_tiro_ = -1;
    bool in_postazione_ = false;
    // l'automatico
    Automatico pilota_;
    Avversario duello_;
    Ricognitore spia_;
    Mitragliere dietro_, poppa_;
    int preda_ = -1, giro_ = 0, ultima_ = -1;
    double lascia_ = -1, sceglie_ = 0, inseguito_ = -1e9;

    // attorno.cpp
    std::vector<int> presi_;                   // le uscite del giorno già messe in scena
    std::vector<std::pair<int, int>> frenati_; // pallone in scena, posto
    double guarda_ = 0, prossima_granata_ = 0, saluto_ = -1e9;
    int spia_corpo_ = -1, osservatore_ = -1, secondo_ = -1;   // le persone a bordo con chi gioca: l'osservatore e, sul trimotore, il secondo pilota
    double comincia_ = 12;                     // l'ora solare in cui la scena si è aperta
    void prepara_attorno(Scena& z);
    // spie.cpp
    double rombi_ = 0;
    void prepara_notte(Scena& z);              // i proiettori delle due parti, lungo la linea e attorno ai campi
    void notte(Scena& z);
    void prepara_spie(Scena& z);
    void spie(Scena& z, double dt);
    void posa_informatore(Scena& z, double dt);
    void insegue(Scena& z);                    // la pattuglia
    void salti(Scena& z);                      // chi abbandona un aereo perduto
    void righe_salto(std::vector<std::string>& r, const Scena& z) const;
    std::vector<std::pair<int, double>> perduti_;              // aereo, da quando non si guida più
    double salto_da_ = -1, avviso_salto_ = -1e9;
    bool saltato_ = false;
    void danni_a_terra(const Scena& z, const std::function<void(Cenno::Che, double, V3, int)>& metti) const;     // quello che il volo lascia alla guerra di chi sta sotto
    void scende_dal_cielo(Scena& z);           // paracadute e ceste che toccano terra
    void legge_i_teli(Scena& z);
    std::vector<std::string> novita(const Scena& z) const;      // che cosa dicono i teli: cose vere, che di là ci sono davvero
    void righe_spie(std::vector<std::string>& r, const Scena& z) const;
    Comandi spia_da_solo(Scena& z, const std::function<Comandi(V3, double, double)>& vai);
    void informatore(std::string s) { dice = "l'informatore: «" + std::move(s) + "»"; }
    double agente_da_ = 0, soglia_ = 0.7, parla_ = 0, pattuglia_t_ = 0, leva_t_ = -1e9, via_ = 0, sosta_ = 0, spari_ = 0;
    int agente_uomo_ = -1, pattuglia_ = -1, quanti_ = 0, scelto_ = 0, carichi_ = 0, lanciati_ = 0, tocca_ = 0, bombe_prima_ = 0, buoni_ = 0, letti_teli_ = 0, spinte_ = 0;
    bool occupato_ = false, visto_occupato_ = false, inceppa_ = false, rete_ = false, sul_prato_ = false, bloccati_ = false, leva_giu_ = false, risposto_ = false, stesi_ = false, girato_ = false;
    double scelta_leva_ = 0, spento_ = -1;
    V3 scarto_;
    double lontano_ = -1;                      // m: dove è finito l'uomo o la cesta, rispetto al punto fissato
    std::array<Teatro::Campo, 2> campi_;       // i due prati, visti come campi di volo
    std::array<Base, 2> prati_;
    void attorno(Scena& z);
    void entra(Scena& z, const Uscita& u);
    void veste(Volante& k, int persona, int dietro, Scena& z);
    static void vesti(Volante& k, const Persona& p, const Persona* dietro);       // solo il carattere e la mano
    void prepara_duello(Scena& z);             // duello.cpp
    void conta_duello(const Scena& z);
    Esito esito_duello(const Scena& z) const;
    std::vector<std::pair<int, int>> duello_chi_;      // posto nel duello, corpo in scena
    // missione.cpp
    void prepara_a_terra(Scena& z);
    void prepara_missione(Scena& z);
    void entra_volo(Scena& z, int i);
    void conta_missione(Scena& z);
    void righe_missione(std::vector<std::string>& r) const;
    int guasta(const Scena& z, int roba) const;
    V3 pezzo_vicino(const Scena& z, int roba) const;
    int scopo_aperto() const;
    int corpo_cercato(const Scena& z, const Scenario::Scopo& q) const;
    V3 dove_adesso(const Scena& z, bool* a_terra = nullptr, std::string* nome = nullptr) const;
    Comandi lavora_missione(Scena& z, Velivolo& v, const std::function<Comandi(V3, double, double)>& vai);
    struct Conto_ { int stato = 0; double quanto = 0, tempo = 0; };
    std::vector<Conto_> scopi_;
    std::vector<std::vector<int>> voli_;       // i corpi di ogni volo; vuoto: non è ancora entrato
    std::vector<int> roba_;                    // dove è finita ogni cosa a terra, nel suo elenco della scena
    std::vector<bool> successi_;               // gli eventi già successi
    std::vector<std::string> voci_;            // da dire, una alla volta
    double voce_ = 0, parte_ = 0;
    double fine_duello_ = -1, a_verricello_ = -1;      // da quando il pallone è tutto giù
    bool avvista(const Velivolo& io, const Velivolo& lui, double occhi, const Scena& z) const;
    bool amico_davanti(const Scena& z, const Velivolo& io) const;
    bool conviene(Scena& z, const Volante& k, int preda) const;
    void in_rotta(Scena& z, Volante& k, Velivolo& v);
    void metti_nemici(Scena& z, Ondata& o);
    Volante& metti_volante(Scena& z, int aereo, V3 pos, double prua, Ruolo_ r, double bravura);
    Comandi segue(const Scena& z, Volante& k, const Velivolo& io, const Velivolo& capo, V3 scarto) const;
    int cerca_preda(Scena& z, Volante& k) const;
    bool a_portata(const Scena& z, V3 p, double d) const { return std::hypot(z.corpi[0].pos.x - p.x, z.corpi[0].pos.y - p.y) < d; }
    int croce_pallottole_ = 0, croce_bombe_ = 0;
    bool croce_ = false, croce_mezzo_ = false, croce_casa_ = false;
    void guarda_croci(const Scena& z);
    void dillo(std::string s) { dice = std::move(s); }
    void traduci(std::string s) { if (segni_scritti) dillo(std::move(s)); }     // un gesto messo in parole: chi vuole se lo legge da sé, guardando fuori
    void osservatore(std::string s) { dice = (aereo_solitario(ordine.aereo) ? "fra voi: «" : "l'osservatore: «") + std::move(s) + "»"; }
    bool ci_vede(const Scena& z) const;        // l'osservatore è in sé e non si è dentro una nube
    void fotografa(Scena& z);
    void tira(Scena& z);
    void conta(Scena& z);                      // quanto si è fatto
    void compi(std::string titolo, std::string testo, Azione a);
    Comandi attacca(Scena& z, Velivolo& v);
    Comandi bombarda(const Velivolo& v, const Scena& z, V3 b, V3 asse);
    V3 bersaglio_a_terra(const Scena& z) const;
    std::string danno_retro(const Retrovia& r) const;
    bool avvistato_ = false, contro_ = false, gorgo_detto_ = false, perduto_detto_ = false;      // il sommergibile
    int sentiti_ = 0;
    double sparito_ = 0;           // s: l'ultima volta che se ne sapeva qualcosa
    static double chiaro_sul_mare(const Scena& z);
    double stenta_ = 0;            // s a manetta aperta senza restare in quota
    bool planiamo_ = false;
    bool alleggeriti_ = false;     // le bombe buttate per restare in aria
    int passate_ = 0;              // quante volte l'automatico è già passato sul bersaglio
    bool segnata_ = false;
    double tara_ = 0;              // di quanto l'ultima passata era fuori, di lato: la prossima si corregge
    int retro_ = -1, gia_retro_ = -1, retro_fuori_ = 0;      // il bersaglio di un bombardamento, fra le retrovie della scena
    std::vector<char> retro_rotte_;
    V3 retro_segno_;               // l'ultima cosa andata in pezzi
};

void salta(Scena& z, Velivolo& v, int posto);  // giù dal bordo, col Tubus

}  // namespace kots
