#pragma once
// La notte degli altri: i proiettori che cercano a orecchio e i lumi posati a terra per chi deve atterrare.
// Un proiettore austro-ungarico col suo apparecchio d'ascolto sta in una fotografia del 1° maggio 1918, forse presso San Stino [F64]; tempi, errori e portata sono [S].

#include <cstdint>
#include <deque>
#include <vector>

#include "nucleo/casuale.hpp"
#include "nucleo/meteo.hpp"

namespace kots {

struct Velivolo;

struct Rombo {                     // un motore che si sente passare, anche se quell'aereo non è in scena
    V3 p, v;
    bool nostro = true;
};
double si_sente(const Velivolo& v);        // m: fin dove si sente il suo motore; al minimo o spento molto meno

struct Faro {
    V3 pos;
    bool nostro = true;            // italiano
    std::uint64_t seme = 1;
    double portata = 3300;         // m, in aria chiara: oltre, la luce che torna non basta a distinguere un aereo
    double cono = 0.021;           // rad, metà apertura
    // --- adesso
    V3 verso{0, 0, 1};
    double luce = 0;               // 0–1: l'arco si accende e si spegne in mezzo secondo
    int preso = -1;                // il corpo tenuto nel fascio
    double da = 0;                 // s da quando lo tiene
    int riconosciuto = -1;         // uno dei suoi: visto chi è, si lascia andare
    bool guasto = false;           // colpito
    void passo(double dt, double t, std::deque<Velivolo>& cielo, const std::vector<Rombo>& rombi, const Meteo& m);

private:
    V3 stima_;                     // dove dice l'orecchio
    V3 segue_, corre_;             // dove chi lo muove crede che sia l'aereo, e quanto crede che corra
    double ascolta_ = 0, cerca_ = 0, accende_ = 0, riposa_ = 0;
    int voglio_ = -1;
};

struct Lume {                      // una fiamma o una lanterna a terra
    V3 p;
    double forza = 3;              // m², come per chi disegna: 3 un bidone di benzina, 0,05 una lanterna
    double da = 0, fino = 1e18;    // s della scena
    int segno = 0;                 // 0 fissa; 1 lampeggia, tre colpi e una pausa
    bool acceso(double t) const;
};

}  // namespace kots
