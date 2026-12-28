#pragma once
// Chi vola sui biposto. L'osservatore guarda dietro, avvisa, e spara coi limiti che ha: braccia, vento sulla canna, coda davanti al mirino.
// Il pilota di un ricognitore non combatte: va dove deve, e se lo prendono di mira offre all'osservatore il tiro e si porta verso casa.

#include <deque>
#include <string>
#include <vector>

#include "nucleo/resa.hpp"
#include "nucleo/scena.hpp"

namespace kots {

struct Mitragliere {
    int posto = 1;                 // 1 chi sta dietro al pilota, o a prua sui grandi; 2 il mitragliere di poppa
    double bravura = 0.45;         // 0–1: prontezza, anticipo, disciplina
    int bersaglio = -1;            // indice nella scena
    double distanza = 0;
    bool spara = false;
    std::string dice;              // l'avviso al pilota, una volta sola
    int raffiche = 0;
    void passo(Velivolo& io, Scena& s);          // scrive io.comandi.mira e fuoco_dietro; si chiama a ogni giro di comandi
    static bool scorge(const Velivolo& io, V3 p, int posto = 1);   // da dietro si vede tutto, tranne sotto la pancia e oltre l'ala
    static V3 anticipo(const Velivolo& io, V3 bocca, double v0, double k, V3 p, V3 v);   // dove puntare, mondo

private:
    struct Visto { double t; V3 p, v; };
    std::deque<Visto> memoria_;
    V3 errore_;
    double guarda_ = 0, prima_ = -1, raffica_ = 0, pausa_ = 0, avviso_ = -1e9, alzato_ = -1e9;
    int seguito_ = -1;
};

struct Ricognitore {
    enum class Fa : std::uint8_t { va, scappa, rientra, spegne, atterra, inerte };
    std::vector<V3> tappe;         // dove passare, in ordine; la quota è quella del punto
    bool ripete = false;           // finita la rotta, da capo
    double casa = 0;               // prua per tornare di qua dalle linee
    const Base* base = nullptr;    // se c'è, ci va ad atterrare
    Ripiego ripiego;
    double nervi = 0.5;            // 0 molla subito, 1 finisce il lavoro
    Fa fa = Fa::va;
    int tappa = 0;
    bool finito() const { return tappa >= static_cast<int>(tappe.size()); }
    double da = 0;
    Comandi comanda(const Velivolo& io, Scena& s, int minaccia = -1);   // minaccia: chi lo attacca, −1 nessuno
    static const char* nome(Fa f);

private:
    Automatico vola_;
    double prima_ = -1, cambia_ = 0, lato_ = 1, cerca_ = 0;
    V3 nube_;
    bool coperto_ = false;         // ha una nube in cui infilarsi

public:
    int nelle_nubi = 0;            // quante volte ci si è rifugiato
};

}  // namespace kots
