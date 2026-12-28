#pragma once
// Il corpo a strati: ossa, organi, vasi e muscoli stanno dove stanno, e un proiettile fa quello che trova sulla sua strada. Vale per tutti: chi vola, chi marcia,
// chi serve al pezzo; colpiti da noi o fra loro. Le misure sono di un uomo di 1,68 [S su tavole anatomiche], i flussi di sangue [S] tarati sulle classi di emorragia.

#include <cstdint>
#include <vector>

#include "nucleo/materia.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

enum class Tessuto : std::uint8_t { osso, guscio, cervello, midollo, cuore, polmone, pieno, cavo, arteria, vena, aria, nervo, occhio };   // guscio: osso attorno a qualcosa; pieno: fegato, milza, reni

struct Viscere {
    const char* nome;
    Membro membro;
    int lato;                      // nel tronco e nella testa: +1 sinistro, −1 destro, 0 in mezzo. Negli arti sempre 0: valgono per tutti e due, specchiati
    Tessuto tessuto;
    V3 c, r;                       // centro e semiassi, m: x avanti, y a sinistra, z verso la testa (negli arti verso il tronco)
    bool lungo;                    // una canna, non un uovo
    double flusso;                 // l/s quando è aperto, a pressione piena
};
const std::vector<Viscere>& organi();
bool taglia(const Viscere& g, V3 c, V3 o, V3 d, double r, double& a, double& b);      // una retta contro l'organo allargato di r: entrata e uscita
V3 sagoma(Membro m);               // semiassi del membro intero

// Dove sta un membro adesso: gli assi del corpo umano nello spazio di chi chiama. `semi`: quanto è grande lì, nella stessa convenzione
struct AssiMembro { V3 c, ax{1, 0, 0}, ay{0, 1, 0}, az{0, 0, 1}, semi; };
AssiMembro assi_membro(const Parte& p);     // un pezzo di chi è seduto nell'aereo

struct Trafitto {
    bool preso = false, striscio = false;
    double ceduta = 0;             // J
    const char* fine = nullptr;    // se uccide sul colpo, di che cosa
    std::uint64_t presi = 0;       // quali organi, per indice
    int peggio = -1;               // il più grave da raccontare
};
// La pallottola o la scheggia attraversa il membro: perde velocità, si ribalta, lascia una ferita. `b.p` e `b.dir` nello spazio del telaio
Trafitto trafiggi(Pilota& u, Membro m, int lato, const AssiMembro& t, Palla& b, Casuale& c);

// Lo scoppio: timpani, polmoni, arti. kg di esplosivo: una carica piccola spinge per meno tempo, e a parità di pressione fa meno male
double sovrapressione(double distanza, double kg);              // kPa, Sadovskij (mezzo.cpp)
const char* scoppio_addosso(Pilota& u, double kpa, double kg, Casuale& c);
// La botta di chi è legato al sedile: g già corretti per quanto si è schiacciata la cellula. Le gambe sotto il cruscotto, il viso contro le mitragliatrici, la schiena
void sbatte(Pilota& u, double g, Casuale& c);
void stacca(Pilota& u, Membro m, int lato, Casuale& c);       // l'arto è perduto da lì in giù
bool perduto(const Pilota& u, Membro m, int lato);            // questo pezzo non c'è più, o non c'è quello da cui pende
std::string racconta(const Trafitto& t, Membro m, int lato);  // «il polmone sinistro», «il femore»: che cosa ha preso

}  // namespace kots
