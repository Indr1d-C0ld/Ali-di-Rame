#pragma once
// Il sangue è un liquido: esce da ogni ferita secondo il vaso e la pressione, inzuppa il panno, gocciola, fa pozza, si rapprende e scurisce. Un modello solo per uomini
// e bestie, in volo e a terra. Volumi e tempi [S], tarati sulle classi di emorragia (dossier 51)

#include <cstdint>
#include <vector>

#include "nucleo/velivolo.hpp"

namespace kots {

struct Pozza {                     // per terra
    V3 p;
    double litri = 0, nata = 0;
    std::uint32_t seme = 0;
    double raggio() const;         // un velo sull'erba, uno strato sottile sul duro
};
struct Schizzo {                   // un fiotto, o la nebbia che esce dietro a un colpo
    double t = 0;
    V3 p, v;                       // mondo
    float litri = 0;
    bool colpo = false;            // la nebbia di un colpo; altrimenti il battito di un'arteria
    std::uint32_t seme = 0;
};

class Sangue {
public:
    std::vector<Pozza> pozze;
    std::vector<Schizzo> schizzi;  // gli ultimi
    std::size_t usciti = 0;        // quanti in tutto: chi disegna sa da dove riprendere
    void versa(V3 terra, double litri, double t, std::uint32_t seme);
    void schizza(const Schizzo& s);
};

double pressione(const Pilota& u);                       // 0–1: cala col sangue, e col cuore ferito
bool arteriosa(const Lesione& l);                        // ha aperto un'arteria
double perde(const Pilota& u, const Lesione& l);         // l/s, adesso
int peggiore(const Pilota& u);                           // la ferita che perde di più; −1 nessuna
int stadio(const Pilota& u);                             // shock: 0 niente, poi le classi I–IV
const char* come_sta(const Pilota& u);                   // «cosciente, pallido», «confuso»…
bool lega(Pilota& u, int lesione);                       // il laccio: vale per un arto, e ferma tutto quello che sta più in basso
double inzuppa(const Lesione& l);                        // m: quanto si è allargata la macchia sul panno

}  // namespace kots
