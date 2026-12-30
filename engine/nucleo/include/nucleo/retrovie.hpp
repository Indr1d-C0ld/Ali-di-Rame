#pragma once
// Che cosa c'è dietro le due linee: batterie nelle loro piazzole, accampamenti, depositi di munizioni, parchi di carri, treni fermi. È ciò che un ricognitore va a cercare
// e un bombardiere va a colpire. Il posto dipende solo dalla carta e dal periodo: chi torna due giorni dopo ritrova le stesse cose, dopo qualche settimana si sono spostate.
// Quantità, distanze dalla linea e disposizione: stime [S] sull'ordine di grandezza della battaglia del Solstizio; ogni gruppo è generato, nessuno pretende di essere un reparto vero.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/campo.hpp"
#include "nucleo/fotografia.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

class Campagna;
struct Linea;

enum class Retro : std::uint8_t { batteria, accampamento, deposito, parco, treno, ospedale, convoglio };
inline constexpr std::size_t RETRO = static_cast<std::size_t>(Retro::convoglio) + 1;      // quanti tipi: chi li conta usi questo
struct Sentiero { V3 a, b; double r = 1; };            // terra battuta da ruote e scarponi: dall'alto tradisce più delle cose stesse

struct Retrovia {
    Retro tipo = Retro::batteria;
    std::int64_t chi = 0;              // chi è, finché resta: la cella e il periodo. 0: non la si segue (treni, ospedali)
    int dal = 0, al = 1 << 20;         // i giorni in cui sta qui, l'ultimo escluso
    V3 p;
    double prua = 0;                   // verso il nemico; per un treno, lungo il binario
    bool nostra = true;                // italiana
    bool coperta = false;              // sotto le reti: si legge solo in rilievo
    int numero = 0;                    // dell'ospedale, dove una fonte lo dà
    std::string dove;                  // «di Montebelluna»
    bool finta = false;                // piazzole vuote, per attirare le bombe: niente sentieri, niente erba bruciata davanti alle bocche
    int quanti = 4;
    std::uint32_t seme = 1;
    double raggio = 60;                // m
    double resto = 1;                  // di un deposito: quante cataste ci sono ancora
    int guasti = 0;                    // di una batteria: pezzi fuori uso
    // --- si costruisce quando qualcuno ci passa vicino
    bool montata = false, arde = false;
    int gia = 0;                       // quante delle sue cose erano già rotte quando ci si è arrivati
    // --- chi è in marcia
    struct Marcia { std::vector<V3> via; double parte = 0, vel = 1.25; bool treno = false, motori = false, vuoto = false; double avanti = -1; bool fanti = false, sparsi = false, ponte = false; Sella sella = Sella::piedi; } marcia;     // parte: secondi, sull'orologio della scena
    std::vector<double> dietro;        // m: ciascuno, dalla testa
    std::vector<double> di_lato;       // m, a sinistra della via: solo chi va in ordine sparso
    int uomini_a_terra() const;        // dei plotoni
    void in_fila();
    bool spaventa(std::size_t i, double quanto, Casuale& k);      // vero se il carro si rovescia nel fosso
    int fuori() const;                 // pezzi, cataste, carri fuori uso
    double spara_a = -1;               // s: il prossimo colpo
    int tiri = 0;
    std::vector<Cosa> cose;
    std::vector<Sentiero> sentieri;
    void monta(const Teatro& te, Campagna& c);
    void sgombra(Campagna& c) const;       // su una campagna rifatta da capo: di nuovo via gli alberi
    std::string nome() const;          // «una batteria di quattro pezzi»
    double minuto() const;             // m: il particolare che bisogna vedere per capire che cos'è
};
std::vector<Retrovia> retrovie_del(const Teatro& te, int giorno);
// Le batterie e i depositi che si danno il cambio fra due giorni: per chi deve seguirle una per una senza rifare la carta ogni mattina
std::vector<Retrovia> retrovie_fra(const Teatro& te, int da, int a);
// Una batteria scoperta cambia piazzole: qualche centinaio di metri più in là, di notte. Falso se lì attorno non c'è un campo adatto
bool altre_piazzole(const Teatro& te, Retrovia& r, int volta, const Linea* l = nullptr);      // l: la linea di oggi, se non è il fiume
bool campo_libero(const Teatro& te, V3 p, double raggio);    // ci sta un gruppo: niente fiume, strade, binari, case

// Quello che l'ufficio fotografico legge sulle lastre buone: con una lastra si vede, con due da punti diversi si vede in rilievo
struct Lettura {
    int quale = -1;                    // indice fra le retrovie
    Retro tipo = Retro::batteria;
    V3 p;
    double raggio = 0;
    int lastra = 0;                    // la migliore
    bool rilievo = false, finta = false;         // finta: riconosciuta per quello che è
    std::string testo;
};
std::vector<Lettura> leggi_lastre(const std::vector<Lastra>& l, const std::vector<Retrovia>& r, bool nostre);   // nostre: chi legge è italiano
std::string elenco(const std::vector<Lettura>& l);     // «due batterie, un accampamento»

}  // namespace kots
