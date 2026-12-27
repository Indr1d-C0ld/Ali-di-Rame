#pragma once
// Gli scontri che ci sono stati, rimessi in aria com'erano: chi, con che aereo, dove, a che ora. E la sfida libera: uno qualunque dei piloti veri, quando c'era e con quello che volava.
// Dati: data/duelli/duelli.toml. Fonti: docs/ricerca/09 §3 e 21. Quello che le fonti non dicono è una stima, e lo si legge prima di partire.

#include <memory>
#include <string>
#include <vector>

#include "nucleo/albo.hpp"
#include "nucleo/mate.hpp"

namespace kots {

struct Ordine;

struct Combattente {
    enum class Ruolo : std::uint8_t { caccia, gregario, ricognitore };
    int asso = -1;                 // in Schieramento::assi; −1: le fonti non ne fanno un personaggio
    std::string nome, dietro;      // com'è scritto: grado e nome. Di chi non si sa, «Il secondo della pattuglia»
    int aereo = 0;                 // come in Ordine
    std::string reparto, campo, nota, pittura;
    V3 posto;                      // m dal punto dello scontro: est, nord, su
    double prua = 0;               // rad, da est in senso antiorario
    double velocita = 0;           // m/s; 0: quella di crociera
    Ruolo ruolo = Ruolo::caccia;
    int di = -1;                   // di chi è gregario
    std::vector<V3> rotta;         // del ricognitore, dal punto dello scontro
    bool meta = false;             // è lui che gli altri vogliono
    bool protetto = false;         // è lui che i suoi devono riportare a casa
    bool si_vola = true;           // chi gioca può prenderne il posto
    double bravura = 0.55;         // di chi non è un asso
};

struct Frenato {                   // un pallone da osservazione, dentro uno scontro. Il primo è quello che si va a prendere
    std::string luogo;
    V3 dove;                       // il verricello, sulla carta
    double quota = 800;            // m di cavo
    int pezzi = 3;                 // cannoni per ognuna delle due batterie che lo guardano
};

struct Duello {
    std::string id, titolo, luogo;
    int giorno = 0;
    double ora = 10;               // solare
    V3 punto;                      // sulla carta; la quota è sul mare
    std::string racconto, fine, stima;
    std::vector<Combattente> chi;
    std::vector<Frenato> palloni;  // sempre di quelli che stanno di là: ci si va coi razzi
    bool libero = false;           // una sfida, non un fatto

    bool nostro(int i) const;                  // vola con gli italiani
    bool ha_mete(bool nostri) const;           // da quella parte c'è qualcuno che gli altri vogliono
    std::string compito(int lato) const;       // che cosa vuol dire vincere, per chi vola quel posto
    Ordine ordine(int lato, std::uint64_t seme = 1) const;
};
struct Mancante { std::string titolo, serve; int giorno = 0; };       // uno scontro celebre che non si può ancora fare

class Duelli {
public:
    static const Duelli& tutti();
    static void prova();               // li rilegge, per vedere se una mod regge; lancia std::runtime_error
    std::vector<Duello> v;
    std::vector<Mancante> manca;
    const Duello* trova(const std::string& id) const;
};

// Quando un pilota vero si può incontrare: dov'era, e con quale dei nostri aerei
struct Occasione { int da = 0, a = 0, aereo = 0, reparto = -1; };
std::vector<Occasione> occasioni_di(const Persona& p);
std::string grado_al(const Persona& p, int giorno);       // «Sottotenente», «Tenente»: quello che aveva quel giorno
std::string segno_del_reparto(int aereo, const std::string& sigla);      // la livrea di chi non ha un segno suo
std::string pittura_di(const Persona& p, int aereo);      // il disegno personale, se le fonti lo mettono su quell'aereo

struct Sfida {
    int asso = 0, aereo = 0, giorno = 0;
    enum Come { pari, io_sopra, lui_sopra, io_dietro, lui_dietro, COME } come = pari;
    double quota = 2500;
    int suoi = 0;                  // gregari di lui e di chi gioca: 0–2 per parte
    static const char* nome(Come c);
    Duello duello() const;         // chi gioca è il primo
};

// Com'è finita ogni volta. Il fronte vivo non ne sa niente: chi muore in un duello, all'albo è ancora al suo posto
struct Partita { std::string id; int lato = 0, esito = 0, secondi = 0, vittorie = 0; bool lento = false; };      // lento: volato sotto la velocità vera, o con gli aiuti di un grado più facile: il suo tempo non è un primato
                                                                                                                   // esito: 0 interrotto, 1 vinto, 2 perso, 3 niente di fatto
struct LibroDuelli {
    std::string dove;
    std::vector<Partita> fatte;
    static LibroDuelli leggi(const std::string& percorso);
    bool aggiungi(const Partita& p);
    struct Somma { int volte = 0, vinti = 0, persi = 0, svelto = 0, svelto_lento = 0; };
    Somma somma(const std::string& id, int lato = -1) const;
};

}  // namespace kots
