#pragma once
// La notte vera di quel giorno: dov'è la luna e quanta ne è illuminata, come sono girate le stelle, dove stanno i pianeti. Chi partiva di notte sceglieva la luna, e il calendario non si inventa.
// Formule brevi dell'Astronomical Almanac per la luna (entro mezzo grado), elementi medi per i pianeti (entro qualche primo): per gli occhi bastano [C].

#include <array>
#include <string>

#include "nucleo/mate.hpp"

namespace kots {

double giuliano(int n, double ora);            // n: nucleo/clima.hpp; ora solare dell'Europa centrale
double siderale(int n, double ora);            // rad, sopra il Piave
V3 in_cielo(double retta_h, double decl, double sid);      // est, nord, alto. Ascensione retta in ore, declinazione in gradi
V3 precessa(double retta_h, double decl, double anni);     // {retta, declinazione, 0}: le stelle dei cataloghi del 2000, com'erano allora

struct Luna {
    V3 verso{0, 0, -1};
    double piena = 0;                          // 0 nuova … 1 piena: la parte illuminata
    double eta = 0;                            // rad dal sole, 0–2π: sotto π cresce
};
Luna luna_alle(int n, double ora);
const char* fase_della_luna(double eta);       // «luna piena», «primo quarto»
struct Veglia { double sorge = -1, tramonta = -1; };       // ore solari dal mezzogiorno di quel giorno a quello dopo (12–36); −1: non succede
Veglia veglia_della_luna(int n);
std::string luna_a_parole(int n, double fuso = 0);              // «luna piena, sorge alle 19.40, tramonta alle 4.10»: per il foglio degli ordini, con l'ora solare

struct Pianeta { const char* nome; V3 verso; double mag; };
std::array<Pianeta, 4> pianeti_alle(int n, double ora);    // Venere, Marte, Giove, Saturno
double nova_dell_aquila(int n, double ora);    // la grandezza della Nova Aquilae, che si accese l'8 giugno 1918 mentre si preparava il Solstizio; 99: non c'è

}  // namespace kots
