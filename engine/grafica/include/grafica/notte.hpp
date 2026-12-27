#pragma once
// La notte che si vede: le stelle vere di quella sera, la luna con la sua fase, e le luci degli uomini. Una luce non è un adesivo: rischiara davvero quello che ha attorno,
// punto per punto, dal cruscotto al prato. Vale per la lampada di bordo, i fuochi del campo, le vampe, gli incendi, i proiettori.

#include <vector>

#include "grafica/pittore.hpp"
#include "nucleo/linea.hpp"
#include "nucleo/campo.hpp"
#include "nucleo/fari.hpp"
#include "nucleo/meteo.hpp"

namespace kots {

class Fumi;
struct Scena;

void firmamento(Pittore& p, const Meteo& m, double tempo);      // subito dopo paesaggio(): stelle, Via Lattea, pianeti, luna. Di giorno non fa niente

struct Lampada {
    V3 p;
    double forza = 1;              // m²: a una distanza d rischiara forza/d²; 1 è la luce che ci vuole per vedere bene
    V3 verso{0, 0, 0};             // un fascio; nullo: tutt'attorno
    double cono = 0;               // rad, metà apertura
    bool bianca = false;           // la luce dell'arco elettrico, e del magnesio dei razzi; le altre sono fiamme
};
struct Accesi {                    // quello che fa luce da sé, dovunque stia scritto
    const std::vector<Base>& basi;
    const std::vector<Lume>& lumi;
    const std::vector<Faro>& fari;
    double t = 0;
};
void illumina(Pittore& p, const std::vector<Lampada>& l);       // dopo le figure, prima di nubi e fumi. Solo di notte
void luci_della_scena(std::vector<Lampada>& l, const Accesi& z, const Fumi& f);
void luci_della_scena(std::vector<Lampada>& l, const Scena& z, const Fumi& f);   // tutto quello che arde o lampeggia adesso, coi fuochi dei campi, le lanterne e i proiettori
void luci_del_fronte(std::vector<Lampada>& l, std::vector<Lampada>& punti, const Occhio& o, const Linea& dove, const Meteo& m, double tempo, double quanto);   // razzi illuminanti sulle trincee e lampi di cannone dietro; punti: le fiamme da disegnare. quanto: 1 una notte qualunque
void accese(Pittore& p, const Accesi& z);
void accese(Pittore& p, const Scena& z);        // le fiammelle dei bidoni, le lanterne, gli archi dei proiettori
void fascio(Pittore& p, V3 da, V3 verso, double lungo, double cono, const Meteo& m);     // la colonna di un proiettore nell'aria
std::uint8_t a_lume(std::uint8_t c, double luce, int x, int y, bool bianca = false);     // lo stesso punto, rischiarato: luce 1 è piena
void lucciola(Pittore& p, V3 q, double forza);                  // il punto acceso: una fiamma lontana, un razzo, una finestra

struct Bocca { V3 p, d; double r = 0.05; int motore = 0; };       // dove esce lo scarico, e da che parte: assi del disegno
std::vector<Bocca> scarichi_di(const Velivolo& v);
void luci_di_bordo(std::vector<Lampada>& l, const Velivolo& v, double t);      // le fiamme agli scarichi e i fari d'atterraggio, come luci
void accese(Pittore& p, const Velivolo& v, double t);           // e come si vedono: scarichi.cpp

double orlo_dei_monti(double azimut);          // rad: fin dove i monti coprono il cielo (paesaggio.cpp)

}  // namespace kots
