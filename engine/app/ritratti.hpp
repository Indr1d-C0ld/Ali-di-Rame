#pragma once
// La macchina fotografica del campo: il ritratto di un pilota davanti al suo aereo, e l'aereo da solo, di tre quarti sull'erba.

#include <map>
#include <string>

#include "grafica/figura.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/albo.hpp"

namespace kots {

using Hangar = std::map<std::string, Modello>;       // i modelli costano: si tengono
Tela ritratto(const Persona& p, int giorno, int w, int h, const Tavolozza& pal, Hangar& h_, const std::string& pittura = "");      // in seppia
Tela foto_aereo(int aereo, const std::string& pittura, int giorno, int w, int h, const Tavolozza& pal, Hangar& h_, double az = 0.9);           // a colori; az: da che parte si guarda, 0 dal muso

std::string nome_aereo(int tipo);      // come lo si chiama al campo

}  // namespace kots
