#pragma once
// Le armi fisse viste da chi vola: la culatta a due palmi dal viso, il nastro che entra, la manovella che batte a ogni colpo, il manicotto che si allontana verso l'elica.
// Vickers da aereo: castello rettangolare chiodato, cassetta della molla a sinistra, manovella a destra, due coperchi incernierati in cima col blocco del nastro sotto, maglie d'acciaio
// che si staccano, manicotto dell'acqua rimasto vuoto e finestrato [F67, F68]. Schwarzlose: la stessa dell'osservatore, senza impugnature. Misure dei particolari: stima [S].
// La culatta dell'Hanriot e quelle del Camel sono disegnate un poco più avanti che nella pianta: l'occhio del pilota di progetto sta troppo vicino [S].

#include <map>
#include <vector>

#include "grafica/modello.hpp"
#include "grafica/pittore.hpp"

namespace kots {

class ArmiDelPilota {
public:
    explicit ArmiDelPilota(const Scheda& s);
    static bool si_vede(const Scheda& s, const Arma& a);                 // dal posto di pilotaggio, dentro la scena
    void disegna(Pittore& p, const Velivolo& v) const;                   // quelle che stanno sull'aereo, al loro posto; prima dei contorni
    void nel_cruscotto(Pittore& p, const Velivolo& v, int dx, int dy) const;      // Albatros: i castelli sul traverso, dopo la tavola. dx, dy: di quanto scivola
    V3 bocca(const Velivolo& v, int arma) const;                         // assi del disegno: dove esce la vampa per chi sta al posto di pilotaggio
    V3 manovella(const Velivolo& v, int arma, double tira) const;        // il pomello, dall'occhio di progetto: x avanti, y a sinistra, z in alto
    bool con_anello() const { return anello_; }                          // il mirino ad anello è un pezzo vero, qui sopra
    int triangoli(int arma) const { return arma < static_cast<int>(m_.size()) ? static_cast<int>(m_[static_cast<std::size_t>(arma)].t.size()) : 0; }
    static V3 occhio(const Velivolo& v);

private:
    enum class Tipo : std::uint8_t { vickers, schwarzlose, revelli, spandau };
    struct Posto { Tipo tipo = Tipo::vickers; V3 da; int nastro = -1; bool lunga = false; };      // da: dal baricentro del pezzo all'origine del disegno; nastro: da che lato entra; lunga: la maniglia Hyland
    std::vector<Modello> m_;
    std::vector<Posto> q_;
    bool anello_ = false, dentro_ = false;
    void posa(Pittore& p, const Velivolo& v, std::size_t k, const Telaio& te, bool cruscotto) const;
};

}  // namespace kots
