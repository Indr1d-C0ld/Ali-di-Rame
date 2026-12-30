#pragma once
// Che cosa si mette a bordo prima di partire: benzina, nastri, che pallottole, quanto pesa chi vola. Tutto è peso vero, al suo posto: cambia la salita, la virata, la corsa, il baricentro.
// Le regole e le fonti: docs/ricerca/26.

#include <string>
#include <vector>

#include "nucleo/velivolo.hpp"

namespace kots {

struct Allestimento {
    enum class Nastro : std::uint8_t { regola, ordinarie, perforanti, traccianti, incendiarie };
    int benzina = -1;              // % di quello che entra nei serbatoi; −1: quella di regola per quell'aereo
    int nastri = 100;              // % dei colpi delle armi fisse
    int dietro = 100;              // % dei colpi di chi sta all'arma mobile
    Nastro miscela = Nastro::regola;
    int pilota = 80;               // kg, vestito
    int razzi = 0;                 // contro i palloni, sui montanti: tutti quelli che ci stanno, o nessuno
    bool aggiunta = false;         // il secondo sostegno per l'arma di chi sta a prua, o l'arma facoltativa: lo monta costruisci(), dalla scheda
    bool di_regola() const { return *this == Allestimento{}; }
    bool operator==(const Allestimento&) const = default;
};
inline constexpr int BENZINA_MINIMA = 30, NASTRI_MINIMI = 25, PILOTA_MINIMO = 60, PILOTA_MASSIMO = 100;

int benzina_di_regola(const Scheda& s);        // %, arrotondata a cinque
double capienza(const Scheda& s);              // kg di benzina a serbatoi pieni
std::vector<Munizione> nastro(Allestimento::Nastro n, bool dell_impero);      // vuoto: quello di regola
const char* nome_di(Allestimento::Nastro n);
bool ammesso(Allestimento::Nastro n, int giorno, bool dell_impero);
Allestimento corretto(Allestimento a, const Scheda& s, int giorno);           // dentro i limiti di quell'aereo e di quel giorno
void allestisci(Velivolo& v, const Allestimento& a);                          // dopo costruisci(): la cellula è già tarata col carico di regola

// Che cosa ne viene fuori, calcolato con la stessa fisica del volo, in aria tipo
struct Prestazioni {
    double peso = 0, a_vuoto = 0, benzina = 0, munizioni = 0, bombe = 0, razzi = 0, equipaggio = 0;      // kg
    double alare = 0, potenza = 0;                       // kg/m², kg/cavallo
    double baricentro = 0;                               // m, sull'asse x: avanti è positivo
    double corsa = 0, stacco = 0;                        // m, m/s
    double salita = 0, minuti_2000 = 0, tangenza = 0;    // m/s a terra; minuti; m (dove salgono ancora 0,5 m/s)
    std::vector<double> curva;                           // minuti per arrivare a 500, 1000, 1500… metri
    double vmax = 0, vmax_2000 = 0;                      // m/s
    double autonomia = 0;                                // minuti, a quattro quinti del consumo pieno
    double g = 0;                                        // il carico che spezza l'ala, con questo peso
};
Prestazioni prestazioni(Velivolo v);                     // lento: qualche centesimo di secondo
double benzina_per(const Scheda& s, double km);          // kg, andata, lavoro e ritorno con mezz'ora di riserva

}  // namespace kots
