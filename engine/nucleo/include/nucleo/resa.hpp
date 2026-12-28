#pragma once
// Quando basta: chi è ferito, o ha l'aereo che non regge più, decide se tentare di tornare, cercare un campo finché può sceglierlo, o battersi ancora.
// E chi ha battuto l'altro decide che farne: lasciarlo, seguirlo giù senza sparare, o continuare a colpirlo (docs/ricerca/50_piloti.md).

#include "nucleo/scena.hpp"

namespace kots {

struct Ripiego {
    double casa_m = -1e9;              // m che mancano alle proprie linee; sotto zero: si è già in casa. −1e9: non si sa, e non ci si pone il problema
    bool scelto = false;               // ha deciso di scendere
    bool alza = false;                 // e fa segno che non combatte più
    double utile = 1e9, serve = 0;     // s: quanto può ancora volare, a suo giudizio; quanto gli servirebbe per arrivare
    // male: 0 niente, 1 abbastanza per lasciare lo scontro. Vero: si scende adesso
    bool pensa(const Velivolo& io, Scena& s, double male, double cuore, double prudenza);
    // un atterraggio di fortuna non viene bene a tutti: chi sa poco, o ha perso sangue, tira tardi o troppo e tiene male le ali
    void mano(const Velivolo& io, double alto, double guida, Comandi& c) const;

private:
    double prossimo_ = 0, umore_ = -1;
};

enum class Sentenza : std::uint8_t { nessuna, lascia, segue, finisce };
const char* nome_di(Sentenza s);
bool battuto(const Velivolo& lui, double quanto_lontano);      // quello che si capisce da fuori: brucia, cade a pezzi, ha l'elica ferma, alza il braccio
bool avvitato(const Velivolo& lui);                            // una vite può essere vera o finta

}  // namespace kots
