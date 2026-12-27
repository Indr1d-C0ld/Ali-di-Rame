#pragma once
// Un file di dati già con le mod sopra. Dentro il nucleo e basta: gli altri non sanno che è TOML.
#include <string>
#include <toml.hpp>

namespace kots::dati {
toml::table tabella(const std::string& percorso);        // toml::parse_error se uno strato è scritto male
void sovrapponi(toml::table& sotto, const toml::table& sopra);
}
