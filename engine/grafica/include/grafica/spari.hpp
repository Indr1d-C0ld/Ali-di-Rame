#pragma once
// Quello che si vede quando un aereo spara. La palla ordinaria e la perforante non si vedono: chi mira le segue dalla tracciante, che nel nastro è una su tante.
// La tracciante è un granello di magnesio che brucia nella coda della palla [R24]: di giorno un puntino chiaro e un filo di fumo, di notte una striscia di fuoco che rischiara poco e si vede da lontano.
// L'incendiaria al fosforo di giorno si vede dal fumo bianco, più che dalla fiamma: gli inglesi la chiamavano tracciante di fumo [F69]. Spenta la composizione, non si vede più niente.
// La vampa dura un millesimo di secondo: un quadro solo. È grande dove la canna è corta e manca il rompifiamma (Schwarzlose), piccola dove la canna è lunga o c'è il cono (Vickers, Fiat-Revelli) [F62, S].
// Di giorno è un lampo pallido; di notte rischiara l'arma, l'elica e il viso, e per un attimo non si vede altro [S].

#include <deque>
#include <vector>

#include "grafica/notte.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/scena.hpp"

namespace kots {

enum class Canna : std::uint8_t { vickers, schwarzlose, revelli, spandau };
Canna canna_di(const Velivolo& v, const Arma& a);

class Spari {
public:
    // un colpo è partito. bocca: assi del disegno, dove lo vede chi guarda (nullo: dov'è davvero); vicina: chi guarda sta dietro quell'arma
    void parte(const Sparo& s, const Velivolo& v, Fumi& f, const V3* bocca, bool vicina, bool notte);
    void avanza(const std::vector<Traccia>& colpi, V3 occhio, double t, double dt);        // le scie delle traccianti
    void scie(Pittore& p, V3 vento, double t) const;                     // il fumo che resta: prima degli altri fumi
    void traccianti(Pittore& p, const std::vector<Traccia>& colpi, V3 mio_moto) const;
    void vampe(Pittore& p, const std::deque<Velivolo>& corpi, double t) const;            // dopo i fumi
    void luci(std::vector<Lampada>& l, const std::vector<Traccia>& colpi, const std::deque<Velivolo>& corpi, V3 occhio, double t) const;     // di notte
    void abbaglia(Pittore& p) const;                                     // di notte, chi spara resta un attimo senza occhi
    double abbaglio() const { return abbaglio_; }
    std::size_t quante_scie() const { return scie_.size(); }
    bool lampeggia(int chi, double t) const;                             // c'è una vampa adesso, su quell'aereo?

private:
    struct Lampo { int chi = 0, arma = 0; Canna canna = Canna::vickers; V3 p; V3 d; double t = 0; std::uint32_t seme = 0; bool vicina = false; };
    struct Scia { V3 a, b; double t = 0; float forza = 1; bool fosforo = false; };
    std::vector<Lampo> lampi_;
    std::vector<Scia> scie_;
    double abbaglio_ = 0;
    static constexpr double DURA = 0.0165;                               // s: un quadro
};

}  // namespace kots
