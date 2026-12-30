#pragma once
// Una missione scritta da chi gioca: chi vola, chi c'è in aria, che cosa c'è a terra, che cosa vuol dire riuscire. Un file TOML solo, che si legge a occhio e si passa a un amico.
// Un file che arriva da fuori non è fidato: quello che non si capisce o non sta nei limiti ferma la lettura con una frase, non il gioco. La guida è in data/missioni/GUIDA.md.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {

struct Ordine;
struct Teatro;

struct Scenario {
    static constexpr int VOLI = 12, IN_ARIA = 24, ROBE = 40, SCOPI = 8, EVENTI = 24, TAPPE = 12;      // i limiti: oltre, un computer modesto non ce la fa
    static constexpr std::size_t TITOLO = 60, NOME = 40, TESTO = 160, RACCONTO = 900, PESO = 256 * 1024;       // lettere, e byte del file

    struct Tappa { V3 p; std::string nome; };      // la quota è sul mare

    struct Volo {                                  // uno o più aerei che stanno insieme
        enum class Fa : std::uint8_t { caccia, rotta, scorta, assalto, FA };       // va a cercare gli altri; passa dalle tappe; resta con un altro volo; mitraglia una cosa a terra
        std::string nome;
        int aereo = 1, quanti = 1;                 // aereo: come in Ordine
        double bravura = 0.5;                      // 0 novellino, 1 asso
        V3 p;
        double prua = 0;                           // rad, da est in senso antiorario
        Fa fa = Fa::caccia;
        int di = -1;                               // scorta: quale volo, −1 chi gioca. assalto: quale cosa a terra
        std::vector<V3> rotta;
        double entra = 0;                          // minuti dall'inizio; −1: solo quando lo chiama un evento
    };

    struct Roba {                                  // una cosa a terra
        enum class Che : std::uint8_t { batteria, contraerea, pallone, nido, deposito, accampamento, parco, treno, ospedale, ponte, colonna, fanteria, blindate, ciclisti, CHE };
        Che che = Che::deposito;
        std::string nome;
        bool nostra = false;                       // italiana e alleata
        V3 p, b;                                   // b: l'altra testa del ponte, o dove va chi è in marcia
        double prua = 0, quota = 800;              // quota: metri di cavo del pallone
        int quanti = 4;                            // pezzi, tende, cataste, carri, vagoni
    };

    struct Scopo {
        enum class Che : std::uint8_t { abbatti, distruggi, proteggi, raggiungi, resisti, torna, rifornisci, CHE };
        Che che = Che::abbatti;
        int chi = -1;                              // abbatti: il volo, −1 uno qualunque dei nemici. distruggi: la cosa. proteggi: il volo, o la cosa
        bool cosa = false;                         // proteggi: chi è una cosa a terra, e deve restare intera fino alla fine
        int quanti = 1;                            // quanti aerei abbattere o riportare; di una cosa a terra, quanti pezzi
        double minuti = 5;                         // resisti
        V3 p;                                      // raggiungi, rifornisci
        double raggio = 600;
        bool facoltativo = false;
        std::string testo;                         // vuoto: lo scrive il gioco
    };

    struct Evento {                                // quando succede questo, si dice una cosa o entra un volo
        enum class Quando : std::uint8_t { tempo, vicino, scopo, perduto, QUANDO };
        Quando quando = Quando::tempo;
        double minuti = 1;                         // tempo
        V3 p;                                      // vicino
        double raggio = 1500;
        int chi = 0;                               // scopo: quale scopo. perduto: quale volo
        int entra = -1;                            // il volo che arriva
        std::string testo;
    };

    std::string id;                                // il nome del file, senza estensione
    std::string titolo = "Missione senza titolo", autore, racconto, bene, male;       // bene, male: come lo racconta il rapporto
    std::string poi_bene, poi_male;                // il file, senza estensione, della missione che segue: vuoto, la storia finisce qui
    int giorno = 0;                                // come in clima.hpp
    double ora = 10;                               // solare
    int tempo = 5;                                 // 0–4 un tempo scelto; 5 quello di quel giorno
    double limite = 0;                             // minuti; 0 nessuno
    bool retrovie = true;                          // batterie, campi e depositi del luogo, oltre alle cose messe a mano

    int aereo = 0;                                 // chi gioca
    bool da_terra = false;
    std::string campo;                             // da dove parte, e dove torna
    V3 p;
    double prua = 0;
    int carico = -1, compagni = 0;                 // carico: come in Ordine, −1 niente bombe; compagni: 0–3
    bool razzi = false;                            // i Le Prieur sui montanti, contro i palloni
    std::vector<Tappa> rotta;

    std::vector<Volo> voli;
    std::vector<Roba> robe;
    std::vector<Scopo> scopi;
    std::vector<Evento> eventi;

    static bool in_marcia(Roba::Che c) { return c == Roba::Che::colonna || c == Roba::Che::fanteria || c == Roba::Che::blindate || c == Roba::Che::ciclisti; }
    static int massimo(Roba::Che c);               // quanti pezzi, tende, vagoni al più
    struct Guasto { bool grave = false; std::string testo; int volo = -1, roba = -1, scopo = -1, evento = -1; };       // grave: così non si vola
    std::vector<Guasto> guasti() const;

    static Scenario nuovo();                       // una che si vola già: un ricognitore da fermare
    static Scenario da_testo(const std::string& toml);          // std::runtime_error, con una frase da mostrare
    static Scenario leggi(const std::string& percorso);         // idem
    std::string a_testo() const;
    bool salva(const std::string& percorso) const;              // prima accanto, poi al suo posto: un salvataggio a metà non rovina quello di prima
    Ordine ordine(std::uint64_t seme = 1) const;

    // chi si toglie si porta via anche chi lo nominava: gli indici degli altri tornano a posto
    void togli_volo(int i);
    void togli_roba(int i);
    void togli_scopo(int i);
    std::string detto(const Scopo& s) const;       // «Abbattere 2 aerei della pattuglia di scorta»
};

const char* nome_di(Scenario::Volo::Fa f);
const char* nome_di(Scenario::Roba::Che c);
const char* nome_di(Scenario::Scopo::Che c);
const char* nome_di(Scenario::Evento::Quando q);
bool sui_binari(const Teatro& te, V3& p, double& prua, double entro);      // porta il punto sulla ferrovia più vicina; falso se è più lontana di così
int ceste_di(int aereo);                           // viveri per chi è tagliato fuori: quante ceste porta
std::string nome_seguito(const std::string& s);    // solo lettere, cifre, trattini: un seguito sta nella stessa cartella
std::string nome_file(const std::string& titolo);  // «La passerella di Zenson» → «la_passerella_di_zenson»

}  // namespace kots
