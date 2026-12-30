#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
// Il suolo visto dalla fisica: quota, normale e natura del terreno. Piano semplice per le prove; il terreno del Piave verrà dopo, stessa interfaccia.

#include <functional>

#include "nucleo/mate.hpp"

namespace kots {

enum class Terreno : unsigned char { prato, arato, vigneto, ghiaia, trincee, acqua };

struct PuntoSuolo {
    double quota = 0.0;
    V3 normale{0, 0, 1};
    Terreno tipo = Terreno::prato;
    bool strada = false;           // massicciata di ghiaia battuta: sotto le ruote non c'è il campo che le sta attorno
};

class Suolo {
public:
    virtual ~Suolo() = default;
    virtual PuntoSuolo in(double, double) const { return {quota_, {0, 0, 1}, tipo_}; }
    explicit Suolo(Terreno t = Terreno::prato, double quota = 0.0) : tipo_(t), quota_(quota) {}

private:
    Terreno tipo_;
    double quota_;
};

// Attrito di una ruota che gira, di traverso, e di una parte che striscia; quanto affonda (m di cedimento prima di reggere tutto il peso)
// Che cosa c'è dove un colpo cade: da qui dipende che cosa schizza, quanto lontano, e quante schegge ne escono
struct Bagnato {
    enum class Che : std::uint8_t { ignoto, asciutto, fango, pozza, acqua } che = Che::ignoto;
    double fondo = 0;              // m d'acqua
    double fango = 0;              // 0–1: quanto è molle la terra, o il letto sotto l'acqua
    double largo = 1e9;            // m: raggio della pozza
    double pelo = 0;               // quota della superficie
    bool liquido() const { return che == Che::pozza || che == Che::acqua; }
    // Quanta parte delle schegge resta sotto [S]: l'acqua le ferma in poche decine di centimetri, il fango ne inghiotte una parte; se la spoletta ritarda, di più
    double soffoca(double kg, bool ritardo) const {
        const double g = kg > 0.001 ? std::cbrt(kg) : 0.1, sotto = std::min(1.0, fondo / (0.7 * g));
        return liquido() ? std::min(0.92, (ritardo ? 0.92 : 0.60) * sotto + 0.25 * fango * (1 - sotto)) : std::min(0.70, (ritardo ? 0.70 : 0.38) * fango);
    }
};
struct Attrito {
    double rotola, traverso, striscia, affonda;
};
inline Attrito attrito(Terreno t);
inline Attrito attrito(Terreno t, double molle) {      // molle: quanto fango e neve frenano in più una ruota
    Attrito a = attrito(t);
    a.rotola += molle;
    return a;
}
inline Attrito attrito(Terreno t) {
    switch (t) {
        case Terreno::prato: return {0.06, 0.65, 0.50, 0.02};
        case Terreno::arato: return {0.18, 0.80, 0.75, 0.10};
        case Terreno::vigneto: return {0.14, 0.75, 0.85, 0.06};
        case Terreno::ghiaia: return {0.10, 0.60, 0.55, 0.04};
        case Terreno::trincee: return {0.35, 0.90, 0.95, 0.15};
        case Terreno::acqua: return {0.60, 0.60, 0.60, 0.40};
    }
    return {0.06, 0.65, 0.5, 0.02};
}

inline Attrito massicciata() { return {0.04, 0.62, 0.52, 0.02}; }      // ghiaia battuta e asciutta, gomme piene [S]

}  // namespace kots
