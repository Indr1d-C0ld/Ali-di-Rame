#pragma once
// I razzi Le Prieur contro i palloni: un tubo di cartone con la polvere nera, una punta di legno con la lama, una bacchetta lunga che li tiene dritti.
// Si accendono tutti col contatto, e partono sgranati, ognuno coi suoi ritardi. Fonti e stime: docs/ricerca/30, §3.

#include "nucleo/casuale.hpp"
#include "nucleo/mate.hpp"

namespace kots {

struct Razzo {
    static constexpr double POLVERE = 0.20, SPINGE = 0.95, IMPULSO = 137;      // kg [F-e]; s e N·s: polvere nera, settanta secondi d'impulso specifico [S]
    static constexpr double INERTE = 0.75, BRACE = 1.9;                        // kg senza polvere; s: fin quando la bocca butta ancora fuoco [S]
    static constexpr double LUNGO = 0.36, RAGGIO = 0.031, BACCHETTA = 2.9;     // m; la bacchetta è di circa tre metri [F-e]
    V3 p, v, d;                    // d: dove guarda la punta
    V3 storta;                     // rad/s: la spinta che non passa dal centro, fissa nel verso che capita
    double eta = 0;
    int chi = 0, passato = 0;      // chi l'ha tirato; il velivolo o il pallone già trapassato
    std::uint64_t seme = 0;
    double massa() const { return INERTE + POLVERE * (eta < SPINGE ? 1 - eta / SPINGE : 0.0); }
    bool spinge() const { return eta < SPINGE; }
    double arde() const { return eta < SPINGE ? 1.0 : 1 - liscio(SPINGE, BRACE, eta); }      // quanto fuoco c'è alla bocca
    void passo(double dt, V3 vento, double rho);
    static Razzo parte(V3 p, V3 v, V3 asse, int chi, Casuale& c);
};

}  // namespace kots
