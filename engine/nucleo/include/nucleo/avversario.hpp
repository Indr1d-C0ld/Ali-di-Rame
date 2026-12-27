#pragma once
// Chi vola contro di noi. Non bara: ha lo stesso aereo, gli stessi comandi, le stesse braccia. Vede con ritardo e solo dove può guardare,
// si acceca se l'olio gli copre gli occhiali, ha paura del legno che scricchiola, e quando non può più combattere torna a casa.

#include <deque>

#include "nucleo/scena.hpp"

namespace kots {

struct Avversario {
    enum class Fa : std::uint8_t { cerca, avvicina, insegue, spara, schiva, richiama, rientra, spegne, atterra, inerte, vite, allunga };
    double bravura = 0.6;              // 0 novellino, 1 asso: reazione, mira, disciplina di tiro, uso dell'energia
    double prudenza = 0.5;             // quando molla
    // chi ha un nome non è bravo o scarso in tutto: c'è chi spara benissimo e vola così così. −1: come la bravura
    struct Tempra { double mira = -1, guida = -1, occhi = -1, coraggio = -1; } tempra;
    struct { double alto = 0, vicino = 0, sole = 0; } maniera;      // come gli piace combattere (nucleo/albo.hpp)
    double pazienza = 1e9;             // s di mischia: poi, se non è in vantaggio, si sgancia. Lontano da casa la benzina e il fiato finiscono
    double mischia = 0;                // s passati a girarsi attorno
    double casa = 0.0;                 // prua per tornare di qua dalle linee
    double sotto = 150;                // m: non scende a combattere più in basso
    Fa fa = Fa::cerca;
    double da = 0;                     // secondi in questo stato
    bool vede = false;
    int raffiche = 0, viti = 0;

    Comandi comanda(const Velivolo& io, const Velivolo& lui, Scena& s);
    static const char* nome(Fa f);

    double occhio() const { return tempra.mira < 0 ? bravura : tempra.mira; }       // nel tiro
    double guida() const { return tempra.guida < 0 ? bravura : tempra.guida; }      // sulla barra
    double occhi() const { return tempra.occhi < 0 ? bravura : tempra.occhi; }      // nel cercare
    double cuore() const { return tempra.coraggio < 0 ? bravura : tempra.coraggio; }
    bool vede_da(const Velivolo& io, V3 p, const Scena& s) const { return scorge(io, p, s); }

private:
    struct Visto { double t; V3 p, v; double rollio; };
    std::deque<Visto> memoria_;
    V3 stima_p_, stima_v_, errore_, linea_;   // linea_: quanto gira la congiungente, rad/s
    double scansa_ = 0;                       // si sta evitando qualcuno: per quanto ancora
    bool tira_ = true;                        // tirando la barra, o mollandola
    double allo_scoperto_ = 0, forza_ = 0;   // contro un biposto: da quanto è nel tiro dell'osservatore, e quanto ancora attacca comunque
    double visto_l_ = -1e9, raffica_ = 0, pausa_ = 0, lato_ = 1, cambia_ = 0, prima_ = -1, passo_ = PASSO, integ_ = 0, alto_ = 1000, avvita_ = 0, giostra_ = 0, braccato_ = 0, fuga_ = 0, vinto_ = 0;
    Fa prima_di_ = Fa::cerca;
    enum class Passata : std::uint8_t { attacca, risale, prende_quota } passata_ = Passata::attacca;   // chi pesa di più non gira: scende, spara, risale
    double passata_da_ = 0;
    Automatico plana_;
    Comandi c_;
    bool scorge(const Velivolo& io, V3 p, const Scena& s) const;
    void picchia(const Velivolo& io, V3 davanti, double l, double dt, Comandi& c);
    void punta(const Velivolo& io, V3 dove, double tiro, Comandi& c, bool mira);
};

}  // namespace kots
