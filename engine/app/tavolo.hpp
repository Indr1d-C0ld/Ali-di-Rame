#pragma once
// Quello che sta sul tavolo del comando: legno, fogli, inchiostro, matita, fotografie stampate. Lo usano l'ordine di volo e il rapporto.

#include <array>
#include <string>
#include <utility>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/carta.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/registro.hpp"

namespace kots {

std::uint8_t tono(Rampa r, double l, int x, int y);                        // 0 buio … 1 luce, col retino
Tavolozza colori_di(const Meteo& m);                                       // la tavolozza di quel cielo e di quell'ora
void ombra(Tela& t, Rettangolo r, int dx, int dy);                         // sotto un foglio, sfumata all'orlo
void foglio_bianco(Tela& t, Rettangolo r, double luce, std::uint32_t seme);
void legno(Tela& t);                                                       // le assi, con la lampada sopra la carta
std::string taglia(const Carattere& c, std::string s, int largo);          // coi puntini, se non ci sta
std::string maiuscole(const std::string& s);                               // lo stampino ha solo quelle
std::vector<std::string> a_capo(const Carattere& c, const std::string& s, int largo);
void timbro(Tela& t, const Carattere& c, int x_destra, int y, const std::string& s, std::uint8_t col, std::uint32_t seme);   // un po' consumato
struct Viraggio {                  // dal colore alla stampa: quanto impressiona la lastra ogni tinta, e i tredici toni della carta
    std::array<double, 256> luce{};
    std::array<std::pair<double, std::uint8_t>, 13> scala;
    explicit Viraggio(const Tavolozza& pal);
    std::uint8_t tono(double l, int x, int y) const;
};
void in_seppia(Tela& q, const Tavolozza& pal, std::uint32_t seme);         // una fotografia: solo luce e ombra, grana e orli più chiari
void disegna_tappe(Tela& t, const Inquadratura& v, const std::vector<Missione::Punto>& tappe, V3 casa, const Carattere& c, int fatte = -1);   // la rotta a matita; l'ultima col cerchio rosso
Occhio dall_alto(V3 p, double prua, int w, int h, double metri);           // la macchina fotografica planimetrica: `metri` è la larghezza del quadro a terra

}  // namespace kots
