#pragma once
// Il posto dell'osservatore visto coi suoi occhi: l'arma sul cerchio a un palmo dal viso, le mani che la tengono, cambiano il caricatore, liberano la cartuccia.
// Fiat-Revelli da aereo: manicotto traforato, canna alettata, rompifiamma a cono, la scatola che entra da sinistra e avanza di uno scomparto ogni cinque colpi [F60, F61].
// Schwarzlose da aereo: camicia con le feritoie, senza rompifiamma, coperchio da alzare per infilare il nastro, tamburo a destra, mirino speciale [F62].
// Forma delle impugnature, maniglie, viti e mirini: stima [S].

#include <array>
#include <vector>

#include "grafica/corpo_cabina.hpp"
#include "grafica/pittore.hpp"

namespace kots {

struct ArmaInMano {                // che cosa sta facendo l'arma in questo istante
    bool revelli = true;
    int pieni = 50;                // cartucce che si vedono nella scatola
    double calda = 0;
    bool vickers = false;
};

class PostoDietro {
public:
    explicit PostoDietro(const Scheda& s);
    // l'occhio sta dietro l'arma e guarda lungo il mirino; `guida` è quanto lo sguardo precede la canna (giro, alzo), `testa` dove si volta chi guarda altrove
    Occhio occhio(const Velivolo& v, const Arma& m, double guida_giro, double guida_alzo, double testa_x, double testa_y) const;
    void disegna(Pittore& p, const Velivolo& v, const Arma& m);
    static const Arma* sua(const Velivolo& v, int posto = 1);      // 1 osservatore, o mitragliere di prua; 2 mitragliere di poppa
    static constexpr double OCCHIO_X = -0.80, OCCHIO_Z = 0.215;     // m, dal punto in cui il cerchio regge l'arma
    double mirino_raggio() const;  // m
    // per le prove
    const CorpoInCabina& corpo() const { return corpo_; }
    int triangoli() const { return static_cast<int>(m_.t.size()); }
    V3 mano(int l) const { return ora_[static_cast<std::size_t>(l)].p; }

private:
    bool revelli_, parabellum_;
    double v0_ = 640;
    Modello m_;                    // ogni triangolo sa in `chi` che pezzo mobile è
    CorpoInCabina corpo_;
    std::array<CorpoInCabina::Presa, 2> ora_{};
    double visto_ = -1;
    void costruisci();
    // --- il moschetto, negli assi dell'occhio che ci mira sopra
    Modello fucile_;
    void costruisci_moschetto();
    void disegna_moschetto(Pittore& p, const Velivolo& v, const Moschetto& f, double dt);
};

}  // namespace kots
