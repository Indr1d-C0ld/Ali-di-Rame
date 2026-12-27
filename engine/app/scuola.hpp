#pragma once
// La scuola di volo: il registro delle lezioni, la lavagna col disegno della manovra, l'aereo, e la pagella quando si torna a terra. Senza SDL.

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/scuola.hpp"
#include "suono/quadro.hpp"

namespace kots {

class LibroDiScuola {
public:
    enum class Tasto { su, giu, prima, dopo, apri, esci };
    enum class Fa { niente, vola, chiudi };
    explicit LibroDiScuola(std::string percorso);
    Fa premi(Tasto k);
    Fa clicca(int x, int y);
    void avanza(double dt);
    void disegna(Tela& t);
    Lezione::Tema tema() const { return static_cast<Lezione::Tema>(quale_); }
    int aereo() const { return aereo_; }
    void tornati(const Lezione& l);                        // finita la lezione: si scrive il voto e si apre la pagella
    bool in_pagella() const { return pagella_; }
    const Pagelle& pagelle() const { return voti_; }
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }

private:
    struct Zona { Rettangolo r; int che = 0, id = 0; };    // 0 lezione, 1 aereo prima, 2 aereo dopo, 3 si vola, 4 un tasto della pagella
    std::string percorso_;
    Pagelle voti_;
    int quale_ = 0, aereo_ = 0, tasto_ = 0;
    bool pagella_ = false;
    struct Esito { int voto = 0, prima = 0; bool finita = false, mostrata = false; std::string perche; std::vector<Lezione::Nota> note; } esito_;
    double t_ = 0;
    std::string avviso_;
    double avviso_t_ = 0;
    std::vector<Zona> zone_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere titolo_, stampo_, grande_, medio_, piccolo_, macchina_;
    Tela tavolo_;
    std::map<int, Tela> foto_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;

    void rumore(Specie s, double p, double fr = 300);
    void scegli(int q);
    void altro_aereo(int d);
    Fa parte();
    Fa tasto_pagella();
    void elenco(Tela& t), lezione(Tela& t), pagella(Tela& t);
    void lavagna(Tela& t, Rettangolo r) const;
    const Tela& foto();
};

}  // namespace kots
