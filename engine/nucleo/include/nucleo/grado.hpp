#pragma once
// I gradi di difficoltà. Cambiano chi sta di fronte e quanto si è aiutati; l'aria, il legno e le pallottole sono gli stessi per tutti.

#include <string>

#include "nucleo/velivolo.hpp"

namespace kots {

struct Regole {
    double nemici = 1, cannoni = 1;            // bravura di chi sta di là, e della contraerea: 1 com'è scritto nelle schede
    enum class Mano { nessuna, piede, istruttore } mano = Mano::nessuna;      // piede: tiene la pallina al centro. istruttore: anche le ali e il muso
    enum class Segni { nessuno, nomi, anticipo } segni = Segni::nessuno;      // chi è, quanto è lontano; e dove sparare
    bool inceppa = true, nastri_senza_fine = false;
    bool operator==(const Regole&) const = default;
    bool agevolate() const { return nemici < 0.995 || cannoni < 0.995 || mano != Mano::nessuna || segni != Segni::nessuno || !inceppa || nastri_senza_fine; }

    static constexpr int GRADI = 4;            // allievo, pilota, guerra vera, senza sconti
    static Regole grado(int n);
    int quale() const;                         // GRADI: a modo proprio
    static const char* nome(int n);
};

// La mano di chi insegna, sopra quella di chi gioca. Lavora solo dove chi gioca non sta facendo niente, e davanti allo stallo o al legno che cede
class Mano {
public:
    void aiuta(Comandi& c, const Velivolo& v, Regole::Mano quanto, double dt);
    double avviso = 0;                         // s: da quanto si è vicini allo stallo

private:
    double tiene_ = 0, integ_ = 0;             // rad: il beccheggio che si stava tenendo
    bool libera_ = false;
};

}  // namespace kots
