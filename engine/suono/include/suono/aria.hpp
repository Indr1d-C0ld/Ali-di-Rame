#pragma once
// Acustica dell'aria: quanto corre il suono, quanto ne resta lontano, quanto forte nasce. Unità SI, pressioni in pascal.
// Fonti e controlli: docs/ricerca/04_suono.md

namespace kots {

double velocita_suono(double gradi);                                                // m/s
double assorbe(double f, double gradi, double umido, double atm = 1.0);             // dB/m a f hertz: ISO 9613-1
double taglio_aria(double r, double gradi, double umido, double atm = 1.0);         // Hz oltre cui, dopo r metri, mancano più di 3 dB
double decibel(double pa);                                                          // re 20 µPa
double pascal(double db);

// Rumore di rotazione dell'elica, formula di Gutin (NACA RM L51C27): Pa efficaci dell'armonica d'ordine `ordine` = m·B.
// `coseno`: dell'angolo dall'asse, 1 davanti all'aereo. Spinta N, potenza W, giri rad/s
double gutin(int ordine, double spinta, double potenza, double raggio, double giri, double c, double distanza, double coseno);

// Filo tondo nel vento: il tono eolico (Goldstein, nei numeri di Selfridge 2018)
struct Eolico {
    double f = 0;       // Hz
    double p = 0;       // Pa efficaci a distanza r, di fianco
    double banda = 0;   // Hz a −3 dB
};
Eolico eolico(double u, double diametro, double lungo, double r, double rho, double c);   // u: vento di traverso al filo

struct Onda {
    double picco = 0;    // Pa
    double durata = 0;   // s della fase positiva
};
Onda scoppio_in_aria(double r, double kg);                                          // Sadovskij, come nucleo: kg di tritolo
Onda onda_di_testa(double mach, double passa_a, double calibro, double lungo, double c, double p0 = 101325);   // la palla supersonica: onda a N di Whitham

}  // namespace kots
