#pragma once
// La carta topografica del teatro, come quelle del 1918: tinte piatte, tratteggio dei rilievi, strade rosse, ferrovie nere, la linea coi suoi denti.

#include "grafica/caratteri.hpp"
#include "grafica/tela.hpp"
#include "nucleo/linea.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

struct Inquadratura {              // da metri a pixel dentro un riquadro della tela
    Rettangolo r;
    double cx = 0, cy = 0, mpp = 60;   // centro in metri, metri per pixel
    double x(double X) const { return r.x + r.w / 2.0 + (X - cx) / mpp; }
    double y(double Y) const { return r.y + r.h / 2.0 - (Y - cy) / mpp; }
    double X(double px) const { return cx + (px - r.x - r.w / 2.0) * mpp; }
    double Y(double py) const { return cy - (py - r.y - r.h / 2.0) * mpp; }
    bool dentro(double px, double py, int margine = 0) const { return px >= r.x + margine && py >= r.y + margine && px < r.x + r.w - margine && py < r.y + r.h - margine; }
};

struct CaratteriCarta { const Carattere *grande, *medio, *piccolo; };

void disegna_carta(Tela& t, const Inquadratura& i, const Teatro& te, const CaratteriCarta& c, const Linea* linea = nullptr);      // linea: dove si combatte quel giorno; senza, il fiume
void linea_spessa(Tela& t, double x0, double y0, double x1, double y1, std::uint8_t c, int grosso = 2, const Rettangolo* dentro = nullptr);
void coccarda(Tela& t, int x, int y, bool nostra, int r = 5);

}  // namespace kots
