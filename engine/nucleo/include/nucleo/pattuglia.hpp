#pragma once
// La pattuglia: chi sta davanti, chi gli sta accanto e a quanti metri, e gli ordini che si danno senza radio, a gesti e dondolando le ali.
// Di distanze e scalini le fonti italiane non dicono niente (docs/ricerca/09, §6.1): i numeri qui sono una stima dichiarata [S].

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {

enum class Schiera : std::uint8_t { cuneo, fila, fronte, scala_destra, scala_sinistra, rombo };
inline constexpr int SCHIERE = 6;
const char* nome_di(Schiera s);
V3 posto_in(Schiera s, int n);     // lo scarto dal capo di chi ha il posto n (da 1): avanti, a sinistra, in alto. Metri

enum class Segnale : std::uint8_t { nessuno, seguitemi, attaccate, quello, copritemi, a_casa, nemici };
const char* nome_di(Segnale s);

struct Pattuglia {
    enum class Posto : std::uint8_t { nessuno, gregario, capo } posto = Posto::nessuno;       // quello di chi gioca. nessuno: il compagno di sempre, che si aggiunge da sé
    int altri = 0;                 // gli aerei oltre al nostro
    std::vector<int> chi;          // le persone, dal primo posto; per chi è gregario la prima è il capo. Vuoto: chi capita, del reparto
    Schiera schiera = Schiera::cuneo;
};

// Come ci si è comportati in formazione: lo guarda chi firma i rapporti
struct Condotta {
    double al_posto = 0, in_rotta = 0;     // s: accanto al capo, e quanto si è volato insieme fuori dagli scontri
    int falsi = 0, avvisi = 0;             // segnali di nemici che non c'erano; e che c'erano
    int dati = 0, visti = 0;               // ordini dati e aerei che li hanno visti
    int persi = 0;                         // compagni non tornati
    bool capo_caduto = false;              // il comando è passato a noi
    double stretto() const { return in_rotta > 1 ? al_posto / in_rotta : 1; }
};

}  // namespace kots
