#pragma once
// Cavalli e muli: lo stesso modello degli uomini, con un'altra anatomia. Assi della bestia in piedi: x avanti, y a sinistra, z in alto da terra; metri.
// Un cavallo da artiglieria di mezza tonnellata ha una quarantina di litri di sangue; un mulo un quarto di meno [C]

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/anatomia.hpp"

namespace kots {

// Su che cosa viaggia chi marcia: a piedi, i bersaglieri ciclisti, il portaordini in motocicletta, la motomitragliatrice (docs/ricerca/60_moto_e_ciclisti.md)
enum class Sella : std::uint8_t { piedi, bici, moto, mitraglia };

struct Posto_b { V3 p; double giro = 0; bool mulo = false; };       // dove sta una bestia negli assi della sua cosa

struct Bestia {
    double sangue = 40, pieno = 40, emorragia = 0, coscienza = 1, dolore = 0, pompa = 1;
    std::array<double, 2> polmone{1, 1};
    std::array<double, 4> gamba{1, 1, 1, 1};      // sinistra dietro, sinistra davanti, destra dietro, destra davanti
    bool vivo = true, giu = false, paralisi = false, mulo = false;
    double caduta = 0;             // 0 in piedi, 1 sul fianco
    double eta = 0, versato = 0, morto_da = 0;
    int fianco = 1;                // da che parte cade
    std::vector<Lesione> lesioni;  // presi: indici in organi_bestia(); da, a negli assi della bestia
    std::string causa;
    int stato = 0;                 // cambia quando chi disegna deve rifarla
    bool rotta() const { return gamba[0] < 0.25 || gamba[1] < 0.25 || gamba[2] < 0.25 || gamba[3] < 0.25; }
};
const std::vector<Viscere>& organi_bestia();
const std::vector<Viscere>& corpo_bestia();      // le forme piene: tronco, collo, testa, quattro gambe
V3 sdraiata(V3 p, const Bestia& b);              // da in piedi a com'è adesso
V3 rialzata(V3 p, const Bestia& b);              // il contrario
// `b.p`, `b.dir` negli assi della bestia in piedi. Vero se la prende
bool trafiggi(Bestia& u, Palla& b, Casuale& c, std::string& che);
enum class Passo_b : std::uint8_t { niente, cade, muore };
Passo_b vive(Bestia& u, double dt);

}  // namespace kots
