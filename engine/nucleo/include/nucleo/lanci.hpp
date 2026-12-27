#pragma once
// Quello che si butta giù e non scoppia: un uomo col paracadute a strappo vincolato, una cesta di piccioni, pacchi di manifestini. Il vento li porta, ognuno a modo suo.

#include <cstdint>

#include "nucleo/meteo.hpp"
#include "nucleo/suolo.hpp"

namespace kots {

struct Lancio {
    enum class Che : std::uint8_t { uomo, cesta, pacco };
    Che che = Che::uomo;
    V3 p, v, aria;                     // aria: la velocità rispetto al vento, che è quella che la seta sente
    std::uint64_t seme = 1;
    double eta = 0;                    // s da quando ha lasciato l'aereo
    double giu_da = -1;                // s da quando è a terra; negativo: è in aria
    double botta = 0;                  // m/s, contro il terreno
    double prua = 0;
    int corpo = 0, posto = -1;         // da quale aereo, e da quale sedile: chi ci volava; −1: un passeggero, o un pacco
    double seta = 1;                   // zero: bruciata, o impigliata
    bool contato = false;              // chi tiene i conti della sortita l'ha già visto toccare terra
    double aperta() const;             // 0–1: quanto è gonfia la seta
    bool a_terra() const { return giu_da >= 0; }
    bool intero() const { return botta < (che == Che::uomo ? 9.5 : 12.0); }
    bool sparso() const { return che == Che::pacco && eta > 1.0; }       // lo spago si scioglie: da qui in poi sono fogli
    void passo(double dt, const Meteo& m, const Suolo& s);
};

struct Manifestini {                   // una nuvola di carta
    V3 p;                              // il mezzo
    double largo = 6;                  // m, scarto tipico attorno al mezzo
    double lungo = 0;                  // m, nel verso del vento: i fogli non cadono tutti alla stessa velocità
    double giro = 0;                   // rad, il verso
    double eta = 0, giu_da = -1;
    int quanti = 2500;
    std::uint64_t seme = 1;
    void passo(double dt, const Meteo& m, const Suolo& s);
};

inline constexpr double CADE_UN_FOGLIO = 1.05;       // m/s: mezzo foglio di carta da 80 g/m² che scende di piatto [C]
V3 dove_cade(Lancio l, const Meteo& m, const Suolo& s);              // lasciato adesso, col vento di adesso
V3 dove_cade(Manifestini l, const Meteo& m, const Suolo& s);

}  // namespace kots
