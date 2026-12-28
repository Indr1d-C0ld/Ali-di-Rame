#pragma once
// Quello che la guerra lascia sul terreno: buche, terra bruciata, aerei e carri distrutti, case crollate, alberi mozzati, tende e hangar sfasciati, ponti interrotti.
// Ogni segno ha la sua data. Una sortita trova quelli già fatti e non ancora cancellati: la terra si ara, le strade si riparano, il Piave in piena spiana il greto.

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "nucleo/crateri.hpp"
#include "nucleo/mate.hpp"

namespace kots {

class Scena;
class Campagna;
struct Cosa;

struct Orma {
    enum class Che : std::uint8_t { buca, rogo, relitto, carcassa, casa, albero, arredo, campata };
    Che che = Che::buca;
    int giorno = 0;                // 0 = 1° gennaio 1917
    double ora = 0;                // solare
    V3 p;
    double r = 1;                  // buca, rogo: raggio in metri. casa, arredo: quanto è rotta. albero: quanto resta in piedi, metri
    double q = 0;                  // casa, arredo: quanto è bruciata. campata: scarto del galleggiante. buca: verso del colpo, rad
    int n = 0;                     // campata: quale; arredo: di che tipo; buca: lo scoppio (unità) e quanto era radente (decine, 0–9)
    Quat assetto;                  // relitto, carcassa
    std::string nome, pezzi;       // relitto, carcassa: la scheda, e tre cifre per pezzo
};
struct Cicatrice {                 // ciò che si vede per terra
    enum class Che : std::uint8_t { cratere, bruciata, macerie } che = Che::cratere;
    V3 a, b;
    double r = 1, fresca = 1;
    double nata = 0;               // s della scena; 0: c'era già
    Cratere forma{};               // cratere
};

double resta(const Orma& s, int giorno, double ora);      // 1 appena fatto, 0 non c'è più, o non c'è ancora [S]
Orma buca(V3 p, double r, Spoletta come = Spoletta::pronto, V3 arrivo = {});     // arrivo: la velocità del colpo, o la sua direzione
double raggio_buca(double kg, bool percussione = true);    // m; la spoletta sensibile scoppia prima di entrare

class Orme {
public:
    std::vector<Orma> tutti;
    static Orme leggi(const std::string& percorso);       // le righe che non si capiscono si saltano
    static bool aggiungi(const std::string& percorso, const std::vector<Orma>& nuovi);   // in coda al file: quello che è scritto resta
    void stendi(Scena& z) const;                           // a scena pronta, prima di volare
};
void ritocca(Campagna& c, const Orma& s, const std::function<void(const Cosa&)>& crolla = {});    // la casa in rovina, l'albero mozzo
std::vector<Orma> raccogli(const Scena& z);               // quel che questa scena ha aggiunto, a cose finite

}  // namespace kots
