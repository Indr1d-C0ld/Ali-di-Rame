#pragma once
// Il tempo del Piave, giorno per giorno, dall'ottobre del 1917 al novembre del 1918. Dove un diario o un bollettino dice com'era, è quello; dove tacciono lo riempie
// una catena che parte dall'ultimo giorno conosciuto. Dato il giorno e l'ora il tempo è sempre lo stesso: niente è tirato a sorte mentre si vola.
// I dati stanno in data/clima/piave.toml, le fonti in docs/ricerca/08_meteo.md.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/meteo.hpp"

namespace kots {

// Un giorno è un numero: 0 è il 1° gennaio 1917
int giorno_di(int anno, int mese, int giorno);
struct Data { int anno = 1918, mese = 1, giorno = 1; };
Data data_di(int n);
std::string data_scritta(int n);                 // «15 giugno 1918»

enum class Tempo : std::uint8_t { nebbia, sereno, bora, cumuli, afa, temporale, pioggia, bora_scura, fohn };
const char* nome_di(Tempo t);

struct Giornata {
    int n = 0;
    Tempo tipo = Tempo::sereno, dopo = Tempo::sereno;
    double cambia = 99;                          // ora (solare) in cui il tempo gira
    bool documentata = false;
    std::string nota, fonte;
    double tn = 5, tx = 15, td = 4, p0 = 1015;   // °C; hPa
    double alba = 7, tramonto = 17;              // ore solari
    double mm = 0;                               // pioggia caduta
    double neve = 0, fango = 0;                  // all'alba: cm; 0–1
    double piave = 0.8;                          // m all'idrometro di Zenson
    bool piave_misurato = false;
    double dir = 0, forza = 2;                   // rad, da dove va il vento (verso); m/s
    double cima = 200, scioglie = 9;             // nebbia: m, ora
    struct Nata { double ora, dura, x, y, raggio, vx, vy; };
    std::vector<Nata> temporali;
};

class Clima {
public:
    static const Clima& piave();
    static Clima carica(const std::string& percorso);
    static constexpr int DA = 296, A = 672;       // 24 ottobre 1917 – 4 novembre 1918
    const Giornata& giornata(int n) const;       // fuori dai limiti: il più vicino
    Meteo alle(int n, double ora) const;         // ora solare
    double livello(int n, double ora) const;     // il Piave a Zenson, m
    std::string bollettino(int n) const;         // due righe per l'ufficio del campo

private:
    std::vector<Giornata> g_;
};

double legale(int n);                            // ore di anticipo dell'orologio italiano su quello solare
double legale_austriaca(int n);
V3 sole_alle(int n, double ora);                 // il versore verso il sole; ora solare dell'Europa centrale. Sotto l'orizzonte ha z negativa
void metti_gli_astri(Meteo& m, int n, double ora);      // sole e luna al loro posto, e la data per le stelle
double alba_di(int n);
double tramonto_di(int n);

}  // namespace kots
