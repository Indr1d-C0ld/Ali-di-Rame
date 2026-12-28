#pragma once
// Chi vola contro di noi. Non bara: ha lo stesso aereo, gli stessi comandi, le stesse braccia. Vede con ritardo e solo dove può guardare,
// si acceca se l'olio gli copre gli occhiali, ha paura del legno che scricchiola, e quando non può più combattere torna a casa.

#include <array>
#include <deque>

#include "nucleo/manovra.hpp"
#include "nucleo/resa.hpp"
#include "nucleo/scena.hpp"

namespace kots {

struct Avversario {
    enum class Fa : std::uint8_t { cerca, avvicina, insegue, spara, schiva, richiama, rientra, spegne, atterra, inerte, vite, allunga, figura };
    // le mosse fra cui sceglie (nucleo/src/mosse.cpp)
    enum class Mossa : std::uint8_t { virata, forbice, picchiata, nube, amici, scivolata, vite, immelmann, rovesciata, looping, tonneau };
    static constexpr int MOSSE = 11;
    double bravura = 0.6;              // 0 novellino, 1 asso: reazione, mira, disciplina di tiro, uso dell'energia
    double prudenza = 0.5;             // quando molla
    // chi ha un nome non è bravo o scarso in tutto: c'è chi spara benissimo e vola così così. −1: come la bravura
    struct Tempra { double mira = -1, guida = -1, occhi = -1, coraggio = -1; } tempra;
    struct { double alto = 0, vicino = 0, sole = 0, nubi = 0; } maniera;      // come gli piace combattere (nucleo/albo.hpp)
    double pazienza = 1e9;             // s di mischia: poi, se non è in vantaggio, si sgancia. Lontano da casa la benzina e il fiato finiscono
    double mischia = 0;                // s passati a girarsi attorno
    double casa = 0.0;                 // prua per tornare di qua dalle linee
    double sotto = 150;                // m: non scende a combattere più in basso
    Fa fa = Fa::cerca;
    double da = 0;                     // secondi in questo stato
    bool vede = false;
    int raffiche = 0, viti = 0;
    // --- l'acrobazia, e la scelta
    bool acrobazia = true;             // falso: solo virate e picchiate, com'era prima
    double disciplina = 0.5;           // quanto dà retta all'istruzione
    bool ha_amici = false;             // c'è qualcuno dei suoi da cui farsi aiutare, e dove
    V3 amici;
    // --- quello che si fa di chi è già battuto, e di sé quando non si può più combattere (resa.cpp)
    double accanimento = 0.35;         // 0 lascia andare chi è vinto, 1 non smette finché non lo vede a pezzi
    // --- arrivare senza farsi vedere: dal sole, o da dietro una nube
    enum class Agguato : std::uint8_t { no, sole, nube } agguato = Agguato::no;
    std::array<std::uint16_t, 3> agguati{};
    V3 posta;                          // il punto da cui si scenderà
    bool apposta(const Velivolo& io, const Velivolo& lui, Scena& s);       // vero: non si va dritti su di lui, si va alla posta
    double rancore = 0;                // sale quando cade uno dei suoi; passa piano
    Sentenza sentenza = Sentenza::nessuna;
    std::array<std::uint16_t, 4> sentenze{};
    Ripiego ripiego;
    bool guarda_la_fine() const { return vinto_ > 0 && vinto_ < fine_; }      // sta ancora badando a lui
    Manovra figura;
    Mossa mossa = Mossa::virata;
    std::array<std::uint16_t, MOSSE> fatte{}, sbagliate{};
    bool impegnato() const { return fa == Fa::figura || fa == Fa::vite; }       // a mezza figura non si risponde a nessuno
    static const char* nome(Mossa m);
    static Acrobazia figura_di(Mossa m);
    bool puo(Mossa m, const Velivolo& io, double alto) const;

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
    double posta_da_ = -1e9, posta_poi_ = 0;  // da quando ci si apposta, e quando ci si ripensa
    double scansa_ = 0;                       // si sta evitando qualcuno: per quanto ancora
    bool tira_ = true;                        // tirando la barra, o mollandola
    double allo_scoperto_ = 0, forza_ = 0;   // contro un biposto: da quanto è nel tiro dell'osservatore, e quanto ancora attacca comunque
    double visto_l_ = -1e9, raffica_ = 0, pausa_ = 0, lato_ = 1, cambia_ = 0, prima_ = -1, passo_ = PASSO, integ_ = 0, alto_ = 1000, avvita_ = 0, giostra_ = 0, braccato_ = 0, fuga_ = 0, vinto_ = 0, fine_ = 4, freddo_ = 0;
    int chi_ = -1;
    void giudica(const Velivolo& io, const Velivolo& lui, Scena& s, double l);
    Fa prima_di_ = Fa::cerca;
    enum class Passata : std::uint8_t { attacca, risale, prende_quota } passata_ = Passata::attacca;   // chi pesa di più non gira: scende, spara, risale
    double passata_da_ = 0;
    Automatico plana_;
    Comandi c_;
    std::array<double, MOSSE> delusa_{};      // quello che poco fa non è servito a niente
    double prossima_ = 0, visto_dietro_ = 0;  // quando si rimette a pensare; da quanto lui ci sta alle spalle
    bool forbice_ = false;
    V3 rifugio_, via_;                        // via_: dove si scappa, quando non è semplicemente via da lui
    Mossa scegli(const Velivolo& io, const Velivolo& lui, Scena& s, double alto, double male, bool addosso);
    bool intraprende(Mossa m, const Velivolo& io, Scena& s);
    bool scorge(const Velivolo& io, V3 p, const Scena& s) const;
    void picchia(const Velivolo& io, V3 davanti, double l, double dt, Comandi& c);
    void punta(const Velivolo& io, V3 dove, double tiro, Comandi& c, bool mira);
};

}  // namespace kots
