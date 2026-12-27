#pragma once
// Ciò che una sortita va a cercare o deve temere a terra: il pallone frenato col suo osservatore, la passerella sul fiume, la mitragliatrice nella piazzola.
// Anche qui niente punti vita: l'idrogeno esce dai fori, prende fuoco solo dove si è mescolato all'aria, una campata cede allo scoppio che la tocca.

#include <array>
#include <vector>

#include "nucleo/uomo.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

struct Pallone {
    enum class Tipo : std::uint8_t { drachen, avorio };        // il «salsicciotto» austro-tedesco, l'Avorio-Prassone italiano [F52, F53]
    enum class Uomo_ : std::uint8_t { cesta, cade, vela, a_terra };
    int numero = 0;                // 3001…
    Tipo tipo = Tipo::drachen;
    bool nostro = false;           // italiano
    std::uint64_t seme = 1;
    V3 ancora;                     // il verricello
    V3 pos, vel;                   // centro dell'involucro
    double prua = 0, alza = 0.3;   // sta col muso al vento, e un poco alzato
    double cavo = 0, voluto = 700; // m fuori, e quanti ne vogliono
    double gas = 1;                // parte dell'idrogeno che resta
    int fori = 0;
    double fuoco = 0, bruciato = 0;    // 0–1
    bool giu = false, colpito = false; // a terra o finito; preso da qualcuno
    int da_chi = 0;                // chi gli ha dato fuoco
    bool da_razzo = false, sfondato = false;      // con un razzo; qualcuno ci è finito dentro
    double allarme = 0;            // s di pericolo che restano
    Pilota uomo;                   // l'osservatore
    Uomo_ dove = Uomo_::cesta;
    V3 up, uv;                     // l'osservatore quando non è più nella cesta
    double ut = 0;                 // da quanto si è buttato
    double tempo = 0;

    V3 semi() const { return tipo == Tipo::drachen ? V3{12.0, 3.8, 3.8} : V3{10.2, 4.9, 4.7}; }   // [S] fra 720 e 1.000 m³
    Quat q() const { return Quat::asse({0, 0, 1}, prua) * Quat::asse({0, 1, 0}, -alza); }
    V3 mondo(V3 l) const { return pos + q().ruota(l); }
    V3 dentro(V3 m) const { return q().inversa(m - pos); }
    V3 cesta() const;              // appesa sotto, sempre a piombo
    V3 attacco() const { return mondo({0.15 * semi().x, 0, -1.25 * semi().z}); }                   // dove il cavo prende le briglie
    bool vivo() const { return fuoco <= 0 && !giu; }
    bool vela() const { return dove == Uomo_::vela && ut > 2.4; }
    bool colpisci(const Colpo& c, double corsa, int tiratore, Ambiente& a);   // un proiettile che entra in questo passo
    bool infilza(V3 da, V3 a_, double arde, int tiratore, Ambiente& a);           // un razzo (razzi.cpp)
    void schegge(V3 p, double kg, Ambiente& a);
    void passo(double dt, Ambiente& a, double minaccia);           // minaccia: metri del nemico più vicino
    static Pallone alza_a(Tipo t, bool nostro, V3 ancora, double quota, std::uint64_t seme);

private:
    double paura_ = 0;
    void salta(Ambiente& a);
};

struct Ponte {                     // una passerella su barche: campate di tavole, ognuna sul suo galleggiante
    struct Campata { double sano = 1, via = -1; V3 scarto; };      // via: da quando è andata, s della scena
    int numero = 0;                // 4001…
    bool nostro = false;
    V3 a, b;
    double passo = 6.0, mezza = 1.35, piano = 0.75;
    std::vector<Campata> c;
    static Ponte getta(V3 a, V3 b, bool nostro);
    V3 asse() const { return unita(b - a); }
    V3 centro(int i) const { return a + asse() * ((i + 0.5) * passo); }
    int rotte() const;
    bool sopra(V3 p) const;        // sulle tavole di una campata intera
    void onda(V3 p, double kg, double t, Ambiente& am);
};

struct Nido {                      // una mitragliatrice in una piazzola di sacchi, con due uomini
    V3 pos;
    bool nostro = false;
    double prua = 0, alzo = 0.4;   // dove guarda la canna
    std::array<int, 2> chi{-1, -1};
    int colpi = 250, sparati = 0;
    double attesa = 1, raffica = 0, tregua = 0, ricarica = 0, sbaglia = 0;
    V3 err;
    double imprecisa = 1;          // quanto sbaglia più del solito (nucleo/grado.hpp)
    V3 bocca() const { return pos + V3{std::cos(prua) * std::cos(alzo), std::sin(prua) * std::cos(alzo), std::sin(alzo)} * 0.72 + V3{0, 0, 0.78}; }
    V3 canna() const { return {std::cos(prua) * std::cos(alzo), std::sin(prua) * std::cos(alzo), std::sin(alzo)}; }
};

}  // namespace kots
