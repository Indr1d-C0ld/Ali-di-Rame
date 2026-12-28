#pragma once
#include "grafica/pittore.hpp"

namespace kots {
bool ferite(const Parte& p, Mat m, V3 P, double mpp, double tempo, bool compensato, Tinta& c);   // falso: qui si vede attraverso
void unto(double k, V3 P, V3 N, double mpp, double bagnato, Tinta& c);
void sangue_fuori(const Velivolo& v, V3 P, V3 N, double mpp, Tinta& c);      // sulla fiancata, dietro a chi è ferito
// Le ali non sono di pietra: si flettono col carico, si piegano dove il longherone è ferito, e la bassa a un longherone sbatte
struct Flessione {
    explicit Flessione(const Velivolo& v);
    V3 operator()(V3 p, bool sopra, double x_perno) const;
    double curva = 0, sbatte = 0, fase = 0;
    double piega[2][2][4]{}, giunti[2][4]{};
private:
    double alza(V3 p, bool sopra) const;
};
}  // namespace kots
