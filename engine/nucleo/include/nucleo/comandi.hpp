#pragma once
// I comandi decidono. Ogni mattina, settore per settore e dalle due parti, qualcuno guarda quello che sa (lastre, batterie segnate sulla carta, granate rimaste, equipaggi persi)
// e sceglie che cosa conta di più. Da lì vengono il lavoro dei reparti, il bersaglio dei cannoni e l'ordine di volo di chi gioca.
// Un comando non sa tutto: dei nemici vede solo quello che i suoi hanno visto. Fonti e stime: docs/ricerca/35_comandi.md.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {
struct Linee;

enum class Mira : std::uint8_t { vedere, battere, affamare, cielo, battaglia, prepararsi, risparmiare };
inline constexpr int MIRE = 7;
const char* nome_di(Mira m);           // «guardare», «ridurre al silenzio le batterie»…

struct Disegno {                       // quello che vuole un comando, quel giorno
    bool alleati = true;
    int settore = 0;                   // indice in Schieramento::settori
    Mira che = Mira::vedere;
    int dal = 0;                       // da quando vuole questo
    // --- quello che sa
    double visto = 0;                  // 0–1: quanto del terreno nemico ha su lastre fresche
    int vecchie = 0;                   // giorni della striscia più vecchia
    int batterie = 0, depositi = 0;    // nemici, segnati sulla carta
    int fuori = 0;                     // i suoi pezzi fuori uso
    double granate = 1;                // 0–1: la scorta delle sue batterie
    int persi = 0;                     // equipaggi, negli ultimi sette giorni
    double allarme = 0;                // 0–1: quanto crede che il nemico stia per attaccare
    // --- quello che ne viene
    double buio = 0;                   // il metro di linea davanti al quale si è guardato meno
    std::int64_t batteria = 0, deposito = 0;      // i bersagli scelti; 0: nessuno
    V3 batteria_p, deposito_p;
    std::string perche;                // una frase, per chi firma gli ordini
};

struct Organici { std::array<std::vector<double>, 2> persi, forza; };        // per parte e per settore: perdite della settimana, piloti in forza sul totale

namespace comandi {
inline constexpr int STRISCE = 24;     // la linea a pezzi di qualche chilometro: di ognuno, quando si è fotografato l'ultima volta che cosa ha davanti
double metro_di(V3 p);                 // a che metro della linea sta un punto
int settore_di(double metro);
int striscia_di(double metro);
double metro_della(int striscia);
void fotografata(Linee& t, V3 p, bool alleati, double ora_assoluta);
void alba(Linee& t, int g, std::uint64_t seme, const Organici& a);
const Disegno* di(const std::vector<Disegno>& v, bool alleati, int settore);
double allarme(int g, bool alleati);   // le voci di un'offensiva nemica: prigionieri, disertori, intercettazioni
std::string sul(const std::string& settore);   // «sul Piave», «davanti al Montello»
}  // namespace comandi
}  // namespace kots
