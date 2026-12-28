#pragma once
// La linea che si muove. Il fronte della carta è il Piave, e resta il righello di tutto: a ogni chilometro si scrive di quanto, quel giorno, si combatte più in là.
// Positivo: gli alleati hanno passato il fiume. Negativo: l'hanno passato gli austro-ungarici. Fuori dalle due battaglie sono tutti zeri, e la linea è il fiume.
// Le quote dei giorni veri vengono dai paesi presi e lasciati; fonti e stime: docs/ricerca/36_linea_mobile.md.

#include <array>
#include <cstdint>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {
struct Linee;
struct Caso;

struct Linea {
    static constexpr int NODI = 160;                   // uno ogni chilometro, dalla foce alla Zugna; quelli oltre il capo della linea restano senza uso
    static constexpr double PASSO = 1000;
    std::array<float, NODI> avanti{};                  // m
    bool mossa() const;
    double avanti_a(double metro) const;
    double dal(double x, double y) const;              // m, con segno: positivo dalla parte degli alleati, com'è Teatro::dal_fronte
    bool nostra(double x, double y) const { return dal(x, y) > 0; }
    V3 punto(double metro, double oltre = 0) const;    // come sulla_linea(), ma dalla linea di oggi
    // Il tracciato dove si è spostata, a pezzetti, in un riquadro della carta. a sinistra di chi va da .first a .second ci sono gli alleati
    std::vector<std::pair<V3, V3>> tracciato(double x0, double y0, double x1, double y1, double passo) const;
    bool ferma_a(double metro) const;                  // lì la linea è ancora il fiume
};

namespace linea {
double vera(int giorno, double metro);                 // m: dov'era davvero la linea quel giorno, per quanto se ne sa
Linea del(int giorno);                                  // tutta, quel giorno: per chi vola fuori dalla guerra
// Una mattina di più. Quanto si avanza dipende da passerelle, granate e cannoni delle due parti; storico: non ci si allontana da com'è andata
void alba(Linee& t, int g, std::uint64_t seme, bool storico, std::vector<Caso>& f);
double chilometri(const Linea& l, bool alleati);       // km² tenuti di là dal fiume
}  // namespace linea
}  // namespace kots
