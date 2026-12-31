#pragma once
// La squadra attorno a un aereo in partenza: chi lancia l'elica, due ai tacchi, uno alla coda. Fanno le cose in ordine, coi loro tempi;
// se l'elica non prende si ricomincia. Quando l'aereo torna, o cade sul campo, corrono.

#include <array>

#include "nucleo/campo.hpp"
#include "nucleo/uomo.hpp"

namespace kots {

class Scena;

class Avieri {
public:
    enum class Fase : std::uint8_t { nessuno, pronti, all_elica, lancio, gira, via_tacchi, liberi, corre, soccorre };
    int aereo = 0;                 // indice nella scena
    int base = -1;
    std::array<int, 4> chi{-1, -1, -1, -1};      // motorista, sinistro, destro, alla coda: indici degli uomini
    Fase fase = Fase::nessuno;
    double da = 0;                 // secondi in questa fase
    std::array<Cosa, 2> cunei;     // sinistro, destro
    std::array<bool, 2> in_mano{false, false};   // tirati via dalla corda

    void schiera(Scena& s, int aereo, int base, std::uint64_t seme);     // l'aereo è fermo, coi tacchi
    void contatto() { if (fase == Fase::pronti) vai(Fase::all_elica); }  // chi pilota lo chiede
    void via_i_tacchi() { if (fase == Fase::gira) vai(Fase::via_tacchi); }
    void passo(Scena& s, double dt);
    bool in_acqua = false;         // un idrovolante: niente cunei, si sta nella laguna fino alla vita e si tengono le ali con le mani
    bool attendono() const { return fase == Fase::pronti; }
    std::string dice;              // una battuta da mostrare, una volta sola
    int quale() const { return quale_; }       // il motore che si sta lanciando: sui grandi si avviano a mano, uno alla volta

private:
    void vai(Fase f) { fase = f, da = 0; }
    void in_laguna(Scena& s, double dt);
    double rotta_ = 0;             // dove guardava l'aereo quando la squadra l'ha preso in mano
    double angolo_ = 0;            // la pala che il motorista ha in mano
    std::array<V3, 2> tirante_{};
    bool lanciato_ = false;
    int quale_ = 0;
    std::vector<V3> strada_;       // per dove si passa per arrivare al motore: assi del disegno. Vuota: si va dritti
};

// Aereo fermo a terra sulle ruote e sul pattino, muso verso `prua`: quota del baricentro e beccheggio
// Un idrovolante si posa sull'acqua, o sull'invaso se sotto c'è terra: lo dice la carta, o `acqua` (0, 1) quando la carta non c'entra
void posa_a_terra(class Velivolo& v, V3 dove, double prua, double quota = 0, int acqua = -1);

}  // namespace kots
