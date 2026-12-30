#pragma once
// I segni di chi vola: quelli che una fonte descrive a parole. La forma del disegno è nostra; dove stava e di che colore, quando la fonte tace, è una stima (docs/ricerca/21).

#include <string>

#include "grafica/pittore.hpp"

namespace kots {

enum class Insegna : std::uint8_t { niente, senza, cavallino, grifone, teschio, quattro_assi, civetta, falco, lettera_l, lettera_g, brumowski, anello, tre_anelli, numero_7, numero_6, astolfi, corvo_bianco, corvo_nero, strisce, diavolo, lupa, sq28, sq45, sq66, barker, barker_139, b5648, b7283, b6424, d8101 };
Insegna insegna_di(const std::string& chiave);     // «senza»: la livrea del tipo senza i segni di quel reparto e di quella matricola
bool scritta(const char* testo, double u, double v);

enum class Pelle_ : std::uint8_t { fianco, ala, coda, cofano };                    // dove si sta dipingendo
// tipo: come in Ordine, 0 Hanriot, 1 Albatros, 6 Aviatik, 8 SPAD, 9 Phönix. P, N negli assi del disegno; mpp: metri per pixel
void dipingi(Insegna i, int tipo, Pelle_ dove, V3 P, V3 N, double mpp, Tinta& t);

// Il segno di chi gioca: forme comuni, che nessun pilota vero può dire sue. Chiave: «mio:emblema:colore:tondo:fascia:muso:reparto»; «-» niente
struct Personale {
    bool c_e = false;
    int emblema = -1, colore = 1, tondo = -1, fascia = -1, muso = -1;       // colori: indici in COLORI_; −1 niente
    char lettera = 'A';
    Insegna sotto = Insegna::senza;                    // le insegne del reparto, che restano
};
Personale personale_di(const std::string& chiave);
void dipingi_mio(const Personale& m, int tipo, Pelle_ dove, V3 P, V3 N, Tinta& t);

inline constexpr Rampa BLU{rampa::CIELO.base, 6};      // il fondo della rampa del cielo: il blu delle coccarde inglesi
bool coccarda_raf(double r, bool filo, Tinta& t);
void segni_camel(Insegna i, Pelle_ dove, V3 P, V3 N, double mpp, Tinta& t);      // qui «niente» è il 28 Squadron, «senza» una macchina qualunque

}  // namespace kots
