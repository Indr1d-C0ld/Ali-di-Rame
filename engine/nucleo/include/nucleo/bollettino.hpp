#pragma once
// Il bollettino di guerra, com'era: ogni comando racconta la giornata a modo suo. Tutto quello che dice è successo; quello che tace, anche.
// Gli italiani contano i velivoli e non nominano nessuno; gli austro-ungarici nominano il pilota e il numero della vittoria; nessuno dei due scrive i propri perduti.
// Forma e abitudini: docs/ricerca/37_classifica_e_bollettino.md.

#include <string>
#include <vector>

#include "nucleo/guerra.hpp"

namespace kots {
struct Meteo;

namespace bollettino {
struct Nominato { std::string chi; int da = 0, a = 0; };       // «il primo tenente Fiala»: dalla vittoria numero… alla numero…
struct Giornata {                      // [0] alleati, [1] austro-ungarici
    int giorno = 0;
    const GiornoTerra* terra = nullptr;
    const GiornoTerra* prima = nullptr;    // il giorno avanti
    int voli = 0, scontri = 0;
    int chiesti[2]{};                  // abbattuti secondo chi scrive, dai suoi aerei
    int da_terra[2]{};                 // e dalle sue batterie
    int palloni[2]{}, perduti[2]{};    // palloni nemici incendiati; aerei propri che mancano davvero
    double bombe[2]{};                 // kg
    std::vector<Nominato> nomi;        // solo austro-ungarici
};
inline constexpr int NOMINA = 10;      // da quale vittoria il bollettino di Vienna fa il nome [S]
std::string scrivi(const Giornata& d, bool alleati);
std::string testata(int giorno, bool alleati);         // il giorno in cui esce: quello dopo
std::string firma(bool alleati);
std::string in_lettere(int n);
}  // namespace bollettino
}  // namespace kots
