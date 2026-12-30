#pragma once
// Un proiettile dentro la materia. Legge di Poncelet: la resistenza è una parte fissa (quanto il materiale è duro) più una che cresce col quadrato
// della velocità (quanto è denso). Le durezze sono tarate sulla tabella «Penetration of Rifle Bullet» del Field Service Pocket Book [F13]:
// abete 58 pollici, quercia 38, ferro dolce 3/4, corazza 7/16. Quello che la tabella non dà è scalato dalla durezza, [S].

#include <cstdint>

#include "nucleo/casuale.hpp"
#include "nucleo/mate.hpp"

namespace kots {

enum class Munizione : std::uint8_t { ordinaria, perforante, tracciante, incendiaria, palletta, scheggia, esplosiva };

enum class Materia : std::uint8_t {
    tela, abete, frassino, compensato, alluminio, acciaio, corazza, ghisa, ottone, gomma, cuoio, celluloide, carne, osso, benzina, olio, acqua, terra, blindatura, QUANTE
};
struct Sostanza {
    const char* nome;
    double rho;                    // kg/m³
    double sigma;                  // Pa: la parte che non dipende dalla velocità
    double cd;                     // forma, di punta
    bool metallo, legno;
};
const Sostanza& sostanza(Materia m);

struct Palla {                     // ciò che resta di un proiettile mentre attraversa
    V3 p, dir;
    double v = 0, massa = 0.0113, calibro = 0.0077;
    Munizione tipo = Munizione::ordinaria;
    double ribalta = 0;            // 0 di punta, 1 di traverso: chi gira nella materia apre fori lunghi e cede molto di più
    double schiaccia = 1;          // quanto si è allargato il nucleo di piombo
    double arde = 0;               // composizione che brucia ancora, 0–1
    double sbanda = 1;             // quanto si rovescia da sola nel molle
    double energia() const { return 0.5 * massa * v * v; }
    bool lunga() const { return tipo != Munizione::palletta && tipo != Munizione::scheggia; }
    double fronte() const;         // m²
    double foro() const { return calibro * schiaccia * 0.92; }              // largo
    double foro_lungo() const { return foro() * (lunga() ? 1 + 2.9 * ribalta : 1.0); }
};
// Quanto brucia ancora la composizione dopo `eta` secondi di volo: l'incendiaria inglese valeva fino a 250–500 iarde secondo la serie [F14]
double arde_ancora(Munizione m, double eta);

enum class Sorte : std::uint8_t { passa, conficca, rimbalza };
struct Passaggio {
    Sorte sorte = Sorte::passa;
    double ceduta = 0;             // J
    double profonda = 0;           // m lungo la corsa
    double grado = 1;              // penetrazione: 1 passato da parte a parte, meno di 1 quanta parte dello spessore
};
// Uno strato: spesso `s` lungo la normale `n`. Rallenta, schiaccia, ribalta e devia il proiettile, o lo ferma, o lo fa rimbalzare
Passaggio attraversa(Palla& q, Materia m, double s, V3 n, Casuale& c);
// Fino a dove arriverebbe, dritto, in quel materiale (m): serve alle prove e al rapporto di volo
double penetra(const Palla& q, Materia m);

// Probabilità che questo passaggio accenda vapori di benzina. vapore 0–1: quanto è infiammabile la miscela; umido 0–1; t in °C
double innesca(const Palla& q, bool metallo, double vapore, double umido, double t);
double tensione_vapore(double gradi);         // kPa, benzina
double infiammabile(double vapore);                // 0–1: quanto bene brucia l'aria con quella parte di vapore dentro. Troppo magra o troppo ricca, zero

}  // namespace kots
