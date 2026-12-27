#pragma once
// L'osservatore si china: il foro nel pavimento, la macchina fotografica nella sua culla, i fili tesi che dicono che cosa prende la lastra, e il traguardo per le bombe.
// La Lamperti è di legno con la leva a cavo, l'austro-ungarica un cono di lamiera coi magazzini da sei [F A45, A46]. Disposizione a bordo, culla, fili e tabelle: stima [S].

#include <array>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/corpo_cabina.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/fotografia.hpp"

namespace kots {

class PostoMacchina {
public:
    explicit PostoMacchina(const Scheda& s);
    // `traguardo`: rad dalla verticale; 0 per la macchina fotografica, che guarda dritto sotto
    Occhio occhio(const Velivolo& v, double traguardo, double testa_x, double testa_y) const;
    void disegna(Pittore& p, const Velivolo& v, const MacchinaAerea* m, double traguardo, bool sgancia);
    // l'orologio e il cartoncino coi numeri
    static void cronometro(Tela& t, const Carattere& c, int cx, int cy, int r, double secondi);
    struct Riga { std::string testo; bool qui = false; };
    static void cartoncino(Tela& t, const Carattere& c, Rettangolo r, const std::string& titolo, const std::vector<Riga>& righe);
    int triangoli() const { return static_cast<int>(foto_.t.size()); }

private:
    bool nostra_;
    double x_, z_;                 // dove sta il foro
    Modello foto_, bombe_;
    CorpoInCabina corpo_;
    std::array<CorpoInCabina::Presa, 2> ora_{};
    double visto_ = -1;
    void costruisci();
};

}  // namespace kots
