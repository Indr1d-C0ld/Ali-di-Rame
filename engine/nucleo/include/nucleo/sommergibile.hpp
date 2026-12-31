#pragma once
// Un sommergibile in agguato, visto dall'aria: sta a galla, vede l'aereo, si immerge in un minuto e mezzo; nell'acqua chiara la sua ombra si legge ancora per qualche metro.
// Niente punti vita: una bomba vale per quanto scoppia vicino allo scafo. Se fa acqua torna su, se ne fa troppa non torna più. Dossier 65, §6.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {

struct Meteo;

struct Sommergibile {
    static constexpr double LUNGO = 45.6, LARGO = 4.22, TORRE = 4.4, PERISCOPIO = 7.2;      // m: classe F [F]; torretta e periscopio sopra il galleggiamento [S]
    enum class Fa : std::uint8_t { emerso, scende, sotto, guarda, risale, vinto, affonda, perduto };
    struct Olio { V3 p; double t = 0, r = 1; };

    V3 pos;                        // il centro, sul pelo dell'acqua
    double prua = 0, rotta = 0;    // rad
    double velocita = 4.1;         // m/s: otto nodi
    double giu = 0;                // m: quanto il suo galleggiamento sta sotto il pelo
    double becca = 0;              // rad, prua in giù
    double fondale = 30;           // m [S]
    double falla = 0;              // 0–1 e oltre: da 0,3 non può più stare sotto
    double imbarca = 0;            // 0–1: l'acqua che ha dentro
    double perde = 0;              // 0–1: nafta che lascia a galla
    Fa fa = Fa::emerso;
    double da = 0;                 // s in questa fase
    double tempo = 0, spazzato = -1e9;      // spazzato: quando si è chiuso il gorgo dell'immersione
    V3 gorgo;                      // dove è sparito
    bool nostro = true;            // italiano
    int chi = -1;                  // chi l'ha colpito
    int scoppi = 0;                // bombe che si sono fatte sentire a bordo
    double vicina = 1e9;           // m dallo scafo: la più vicina
    std::string nome = "F 14";
    std::uint64_t seme = 1;
    std::vector<Olio> scia;        // la nafta, una chiazza ogni venti metri

    static Sommergibile in_agguato(V3 dove, double prua, bool nostro, const std::string& nome, std::uint64_t seme);
    void passo(double dt, double lontano, double alto, double chiaro, double abbaglia = 0);      // l'aereo nemico più vicino: m in pianta, m di quota; chiaro: quanto si vede, 0–1; abbaglia: quanto ha il sole alle spalle, 0–1
    void scoppio(V3 p, double kg, double fondo, int di_chi);               // kg di esplosivo, m sotto il pelo
    bool in_vista() const { return giu < TORRE; }                          // c'è ancora qualcosa fuori dall'acqua
    bool finito() const { return fa >= Fa::vinto; }
    double ombra() const;          // 0–1: quanto la sagoma si legge attraverso l'acqua, a guardarla dall'alto
    double si_vede(V3 occhio, double chiaro) const;      // 0–1: da qui si distingue lui, il periscopio, o l'ombra
    V3 fra(double s) const;        // dove sarà fra s secondi, se non cambia idea
};

}  // namespace kots
