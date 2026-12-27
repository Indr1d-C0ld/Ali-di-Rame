#pragma once
// L'officina del reparto: gli aerei uno per uno, con le loro ore, le toppe e i giorni di lavoro che vogliono. Chi vola ne ha uno suo; quando è a pezzi prende una scorta, se c'è.
// Tempi e soglie sono stime dichiarate [S], raccolte in docs/ricerca/39.

#include <map>
#include <string>
#include <vector>

#include "nucleo/fronte.hpp"

namespace kots {

struct Macchina {
    int numero = 1;                // il numero di reparto: le matricole vere non si inventano
    int minuti = 0, vita = 0;      // di volo: dall'ultima revisione del motore; da quando è arrivata
    int toppe = 0;                 // i buchi richiusi
    int pronta = 0;                // il primo giorno in cui può volare
    int di = -1;                   // chi la vola di solito; −1: di scorta
    std::string guaio;             // che cosa ha, se non è pronta
    bool operator==(const Macchina&) const = default;
};

class Officina {
public:
    int reparto = -1, tipo = -1;   // tipo: come in TipoAereo; se cambia, arrivano macchine nuove
    std::vector<Macchina> macchine;

    void forma(const Fronte& f, int rep, int giorno, int io);            // le macchine di un reparto, come le si trova arrivando
    void assegna(const Fronte& f, int giorno, int io);                   // chi è rimasto a piedi prende una scorta; di chi non c'è più, resta la macchina
    void sera(const Fronte& f, int giorno, int io, bool rotativo);       // i voli degli altri, i colpi presi, le revisioni, i rimpiazzi. Va chiamata a giornata finita
    struct Danno { int minuti = 0, buchi = 0, pezzi = 0; bool persa = false, fuori = false; };      // fuori: scesa altrove
    void rientra(int numero, const Danno& d, int giorno);                // la macchina di chi gioca, dopo un volo
    int prende(int chi, int giorno) const;                               // il numero di quella che può volare: la sua, o una di scorta; 0 nessuna
    int pronte(int giorno) const;
    const Macchina* numero(int n) const;
    const Macchina* sua(int chi) const;
    bool revisiona(int n, int giorno, bool rotativo);
    bool prima(int n, int giorno);                                       // un giorno guadagnato, e un'altra che aspetta il suo
    void scambia(int n, int chi);                                        // da adesso quella è di chi
    static int intervallo(bool rotativo) { return rotativo ? 25 * 60 : 50 * 60; }      // minuti fra due revisioni
    static double usura(const Macchina& m, bool rotativo);               // 0 appena revisionata, 1 alla scadenza, fino a 2

    // il diario: si scrive solo quello che è cambiato, e l'ultima riga vale
    std::vector<std::string> cambiate();
    void riga(const std::string& r);

private:
    int prossimo_ = 1, spinto_ = -1;                                     // il giorno dell'ultima precedenza
    std::uint64_t seme_ = 0;
    std::map<int, std::string> scritte_;
    std::string testa_;
    Macchina* trova(int n);
};

}  // namespace kots
