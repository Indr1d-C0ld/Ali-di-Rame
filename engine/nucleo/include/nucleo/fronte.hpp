#pragma once
// Il fronte va avanti da solo. Ogni giorno ogni reparto ha i suoi ordini: pattuglie, scorte, lastre, tiro d'artiglieria, bombe; decolla se il tempo lo lascia volare,
// passa la linea, incontra qualcuno o torna a casa senza aver visto niente. Chi cade non vola più, chi è ferito torna dopo mesi, chi arriva al suo posto è un novellino.
// Lontano da chi gioca i voli si calcolano a passi di un minuto, e gli scontri a giri di venti secondi: è una simulazione a maglie larghe, tarata su quella vera e sui numeri dei reparti.
// Vicino a chi gioca gli stessi voli, con le stesse persone, si fanno con la fisica intera (nucleo/src/attorno.cpp): e allora vale quello che è successo lì.
// Tutto discende da un seme e dalle sortite volate: a parità di questi il mondo è sempre lo stesso.

#include <map>
#include <string>
#include <vector>

#include "nucleo/albo.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/meteo.hpp"
#include "nucleo/segni.hpp"

namespace kots {

enum class Impiego : std::uint8_t { pattuglia, scorta, ricognizione, tiro, assalto, bombardamento, pallone, allarme, lontana };
const char* nome_di(Impiego i);

struct Uscita {                    // un volo di altri, com'è scritto sull'ordine
    int id = 0, reparto = 0, tipo = 0;
    Impiego che = Impiego::pattuglia;
    double parte = 8, torna = 9.5;         // ore solari
    std::vector<int> piloti, dietro;       // le persone; dietro: chi siede dietro a ciascuno, −1 nessuno
    std::vector<V3> via;                   // da casa a casa
    std::vector<double> quando;            // a che ora su ogni punto
    double quota = 2500;
    int protegge = -1;                     // l'uscita che scorta
    V3 meta;                               // dove lavora
    std::string luogo;
    double oltre = 0;                      // minuti passati di là dalla linea
    int scontri = 0;
    int posto = -1;                        // il pallone che va a cercare
    bool annullata = false, vista = false, interrotta = false, fatta = false;   // vista: l'ha volata la fisica vera, attorno a chi gioca
    V3 dove(double ora) const;
    double prua(double ora) const;
    bool in_volo(double ora) const { return !annullata && ora >= parte && ora < torna; }
};

struct Notizia {
    enum class Che : std::uint8_t { scontro, abbattuto, costretto, contraerea, incidente, pallone, bombe, morto, ferito, preso, comando, medaglia, promosso, arrivo, volo,
                                          batteria, deposito, ponte, linea,         // della guerra a terra
                                          classifica };                             // chi passa avanti a chi
    int giorno = 0;
    double ora = 12;
    Che che = Che::scontro;
    int chi = -1, altro = -1;              // persone
    V3 p;
    double kg = 0;                         // bombe
    bool fuoco = false, nostro = false;    // nostro: l'ha fatto chi gioca
    int peso = 1;
    std::string testo;
};

// Quello che è successo in una sortita, detto in modo che il mondo lo possa rifare
struct Cenno {
    enum class Che : char { uscita = 'U', volo = 'V', scontro = 'C', abbatte = 'K', cade = 'D', ferito = 'F', preso = 'P', aereo = 'A', lastre = 'L', bombe = 'B', pallone = 'G', tiro = 'T', informatore = 'I', rifornito = 'R', notizie = 'W', manifesti = 'M',
                                 presentato = 'Q', promosso = 'N', medaglia = 'H', reparto = 'O', licenza = 'Z', incarico = 'E', torna = 'J',        // le ultime sono fatti di carriera
                                 colpita = 'X', scoperta = 's', spezzata = 'Y', carri = 'c',
                                 consegna = 'o' };       // come il comandante vuole che il reparto lavori: altro il reparto, quanto la Consegna       // la guerra a terra: un gruppo delle retrovie (quanto: per cento), una batteria letta sulle lastre, una passerella, un convoglio
    Che che = Che::volo;
    int chi = 0, altro = -1;               // persona, o l'uscita per U; chi ha abbattuto
    double quanto = 0;                     // minuti di volo, giorni di ospedale, chili, lastre; per K: 1 riconosciuta, 0 no
    V3 p;
    double dopo = 0;                       // minuti dall'inizio della sortita
};
// Che cosa chiede al reparto chi lo comanda. Vale dal giorno dopo, finché non cambia
enum class Consegna : std::uint8_t { ordinaria, spingere, risparmiare, fermi, addestrare };
inline constexpr int CONSEGNE = 5;
struct Intervento {
    int giorno = 0;
    double ora = 12;                       // solare: quando la sortita è cominciata
    std::vector<Cenno> voci;
};

inline constexpr int VOI_ALLEATI = 800000, VOI_IMPERIALI = 800001;     // chi gioca, da una parte e dall'altra

class Fronte {
public:
    explicit Fronte(std::uint64_t seme = 1918) : seme_(seme) {}
    // Chi abbiamo lasciato di là: quanti sono ancora liberi quel giorno. Ognuno dura quanto dura; i piccioni e i viveri lo tengono in vita più a lungo
    struct Rete { int uomini = 0, presi = 0, notizie = 0; };
    Rete rete(int giorno) const;
    // Il diario delle sortite volate: come i segni sul terreno, si aggiunge in coda e non si riscrive
    static Fronte leggi(const std::string& percorso);
    bool registra(const std::string& percorso, const Intervento& i);     // percorso vuoto: solo in memoria

    struct Identita { bool c_e = false; std::string nome, dove, prima; Bandiera parte = Bandiera::italiana; int grado = 0; };
    void voi_siete(const Identita& i) { io_ = i, primo_ = 0; }       // chi gioca ha un nome: lo dice la carriera
    void porta(int giorno, double ora = 24);          // il mondo com'è a quell'ora
    int giorno() const { return visto_.giorno; }
    double ora() const { return ora_; }

    const std::vector<Persona>& gente() const { return visto_.gente; }
    const Persona* persona(int id) const;
    const std::vector<Notizia>& cronaca() const { return visto_.cronaca; }
    const std::vector<Uscita>& oggi() const { return oggi_; }
    const Persona* capo(int reparto) const;           // chi comanda oggi
    std::vector<const Persona*> organico(int reparto) const;
    bool libero(int id, double da, double a) const;   // in servizio, e a terra in quelle ore
    // Chi può esserci in volo vicino a un punto: un reparto di quella parte che ha quel modello, e qualcuno dei suoi. bravura < 0: chi capita
    std::vector<int> chiama(bool alleati, const std::string& modello, int quanti, V3 dove, double ora, double bravura, Casuale& k, std::vector<int>* dietro = nullptr) const;
    std::vector<int> liberi_di(int reparto, double ora, Casuale& k) const;      // i piloti di un reparto che a quell'ora sono a terra, in ordine sparso
    // La guerra a terra (nucleo/guerra.hpp), com'è a quell'ora
    const Linee& terra() const { return visto_.terra; }
    const std::vector<Tiro>& tiri() const { return tiri_; }                     // gli ordini di fuoco di oggi
    std::vector<Retrovia> retrovie(int giorno) const; // le stesse della carta, coi traslochi, i vuoti e le cataste che mancano davvero. Un altro giorno: come la carta le mette
    const Linea& linea() const { return visto_.terra.linea; }                    // dove si combatte
    int campo(int reparto) const;                                               // dove sta oggi un reparto: se la linea gli è passata sopra, il più vicino dei suoi rimasto; -1: nessuno
    const Disegno* vuole(bool alleati, V3 campo) const;                          // il comando che sta davanti a quel campo
    Consegna consegna(int reparto) const { const auto i = visto_.consegne.find(reparto); return i == visto_.consegne.end() ? Consegna::ordinaria : i->second; }
    const Disegno* vuole(int reparto) const;                                     // quello da cui dipende un reparto
    std::string ieri_a_terra(bool breve = false) const;
    std::vector<Orma> segni(double ora, V3 dove = {}) const;      // e, dove la linea si è mossa, il terreno sconvolto attorno a «dove»
    //       // buche e bruciature lasciate dagli altri negli ultimi giorni

    struct Bollettino { int voli = 0, scontri = 0, alleati_giu = 0, imperiali_giu = 0, palloni = 0; double bombe = 0;
        int chieste[2]{}, da_terra[2]{}, palloni_di[2]{};       // [0] alleati, [1] austro-ungarici: quello che ognuna delle due parti dice di aver fatto
        double bombe_di[2]{};
        std::string testo[2];                               // come lo raccontano i due comandi il giorno dopo (nucleo/bollettino.hpp)
        std::vector<int> nominati;                          // chi il bollettino di Vienna chiama per nome
    };
    const Bollettino& bollettino(int giorno) const;
    std::string ieri(bool breve = false) const;                         // il giorno prima, in due righe, per chi firma gli ordini
    struct Totali { int voli[BANDIERE]{}, scontri[BANDIERE]{}, persi[BANDIERE]{}, morti[BANDIERE]{}, riconosciute[BANDIERE]{}, incidenti[BANDIERE]{}; };
    Totali totali() const;
    std::uint64_t seme() const { return seme_; }
    bool conta(const Reparto& r, int g) const { return conosce(r.marina, r.parte) && r.c_e(g); }      // c'è, quel giorno, in questa campagna
    bool storico = false;                             // vero: chi è documentato segue il suo destino vero
    bool destino(const std::string& percorso, bool vero);               // cambia idea: il mondo si rifà da capo, e la scelta resta scritta nel diario

    static double si_vola(const Meteo& m, Impiego i); // 0–1: quanto il tempo lascia fare quel lavoro
    static double battaglia(int giorno, bool alleati);
    bool pallone_su(int posto) const { return posto >= 0 && posto < 16 && regge(visto_.terra.linea, posto) && visto_.pallone_da[static_cast<std::size_t>(posto)] <= visto_.giorno; }
    std::vector<Intervento> fatti;                    // in ordine di arrivo
    int voi(bool alleati) const { return alleati ? VOI_ALLEATI : VOI_IMPERIALI; }

private:
    Identita io_;
    struct Mondo {
        int giorno = -1;
        std::vector<Persona> gente;                   // in ordine di id
        std::vector<int> prossimo;                    // il numero del prossimo che arriva, per reparto; poi gli osservatori
        struct Atteso { int giorno, reparto; bool pilota; };
        std::vector<Atteso> attesi;
        std::vector<int> pallone_da;                  // il giorno in cui ogni posto ha di nuovo il suo pallone
        std::vector<Notizia> cronaca;
        std::map<int, Bollettino> conti;
        Linee terra;
        std::map<int, Consegna> consegne;             // solo i reparti a cui qualcuno ne ha data una
        std::vector<std::string> capi;                // il comandante di ogni reparto, com'era ieri
    };
    std::uint64_t seme_;
    int marina_ = 2;               // le campagne cominciate prima della 2.14.0 non hanno i reparti di Marina, quelle della 2.14 hanno solo gli italiani (1): restano com'erano
    bool conosce(bool di_marina, Bandiera p) const { return !di_marina || marina_ >= (p == Bandiera::italiana ? 1 : 2); }
    Mondo dentro_, visto_;                            // all'alba di un giorno; e poi avanti fino all'ora chiesta
    std::vector<Uscita> oggi_;
    std::vector<Tiro> tiri_;
    double ora_ = 24;
    int primo_ = 1 << 20;                             // il giorno più vecchio cambiato da un intervento non ancora rifatto

    static bool regge(const Linea& l, int posto);     // lì un pallone può ancora stare: né sotto la linea né troppo indietro
    static int campo_di(const Linea& l, const Reparto& r, int g);
    void comincia(Mondo& m) const;
    void alba(Mondo& m, int g) const;
    std::vector<Uscita> piano(const Mondo& m, int g) const;
    void giornata(Mondo& m, std::vector<Uscita>& u, int g, double fino) const;
    std::vector<Mondo> tappe_;                        // il mondo ogni mese: tornare indietro non costa un anno
    static Persona* trova(Mondo& m, int id);
    static const Persona* trova(const Mondo& m, int id);
    void aggiungi(Mondo& m, Persona p) const;
    struct Mischia;
    void scontro(Mondo& m, std::vector<Uscita>& u, int a, int b, int g, double ora, V3 dove, Casuale& k, bool da_a, bool da_b) const;
    void atterra(Mondo& m, Uscita& u, int g, Casuale& k) const;
    void applica(Mondo& m, std::vector<Uscita>& u, const Intervento& i) const;
    static void sorpassi(Mondo& m, const Persona& chi, int g, double ora, V3 p);       // ha appena vinto: chi ha passato
    static void dirama(Mondo& m, int g);                 // i due bollettini su quella giornata
    static void evento(Mondo& m, Notizia e);
    static void racconta(Mondo& m, int g, const std::vector<Caso>& f, int chi = -1);
    void vittoria(Mondo& m, Persona& chi, const Persona* vinto, int g, double ora, V3 p, bool certa, bool vista_da_terra, Casuale& k) const;
    static void perde(Mondo& m, Persona& q, int g, double ora, V3 p, Stato come, int giorni, const std::string& testo);
};

Meteo cielo_di(int giorno, double ora);                // il tempo di quell'ora, tenuto da parte

// I palloni frenati: otto per parte lungo tutta la linea, sempre negli stessi prati. 0–7 alleati, 8–15 austro-ungarici
V3 posto_pallone(int posto);

// La linea della carta, percorsa in metri dalla foce: un punto, spostato verso il nemico degli alleati (positivo) o verso casa loro (negativo)
V3 sulla_linea(double metro, double oltre);

}  // namespace kots
