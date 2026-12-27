#pragma once
// Le icone degli obiettivi: 40 × 40, dipinte punto per punto. Lo smalto dice il gruppo, il cerchio il metallo; dentro c'è una figura sola, che si capisce anche piccola.

#include "grafica/tela.hpp"
#include "grafica/figura.hpp"
#include "nucleo/obiettivi.hpp"

namespace kots {

inline constexpr int LATO_ICONA = 40;
// quanto: 1 presa, altrimenti in ombra. sagoma: per le icone con l'aereo, la sua figura vista dall'alto
void icona(Tela& t, int x, int y, const Obiettivo& o, bool presa);

// L'avviso: un cartoncino che scende dall'alto, uno alla volta, sopra qualunque schermata
class Avvisi {
public:
    explicit Avvisi(Obiettivi& o) : o_(o) {}
    void avanza(double dt);
    void disegna(Tela& t) const;
private:
    Obiettivi& o_;
    int quale_ = -1;
    double t_ = 0;
};

}  // namespace kots
