#pragma once
// La classifica unica: tutti quelli che volano sul fronte, di tutte e due le parti, in un elenco solo. Non aggiunge numeri: mette in fila quelli dell'albo (nucleo/albo.hpp),
// li confronta con quelli di sette giorni prima, e dice chi è in volo in questo momento, chi è a terra e chi non volerà più. Chi cade resta al suo posto, e gli altri lo passano.

#include <string>
#include <vector>

#include "nucleo/fronte.hpp"

namespace kots {

enum class Gara : std::uint8_t { vittorie, palloni, ore, voli, scontri, lastre, tiri, bombe, QUANTE };
const char* nome_di(Gara g);           // «vittorie», «ore di volo»…

struct Piazza {
    const Persona* chi = nullptr;
    int posto = 0;                     // a pari numero, pari posto
    int prima = 0;                     // il posto di sette giorni fa; 0: non c'era ancora
    int quanto = 0, settimana = 0;     // quanto ha fatto in tutto, e negli ultimi sette giorni
    bool vola = false;                 // è in aria adesso
    int sale() const { return prima ? prima - posto : 0; }
};

namespace classifica {
int valore(const Persona& p, Gara g);
int valore_prima(const Persona& p, Gara g, int giorno);        // sette giorni prima di «giorno», all'alba
int vittorie_al(const Persona& p, int giorno);                 // quante ne aveva la sera di quel giorno
// parte: −1 tutte, altrimenti una Bandiera. solo_in_forza: senza i caduti, i presi e chi è andato via
std::vector<Piazza> di(const Fronte& f, Gara g = Gara::vittorie, int parte = -1, bool solo_in_forza = false);
const Piazza* di_chi(const std::vector<Piazza>& v, int persona);
// Il passo delle ultime quattro settimane, in vittorie al giorno; e fra quanti giorni, a quel passo, uno raggiunge l'altro (−1: mai)
double passo(const Persona& p, int giorno);
int giorni_per(const Persona& chi, const Persona& davanti, int giorno);
}  // namespace classifica
}  // namespace kots
