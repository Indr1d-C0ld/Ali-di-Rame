#pragma once
// L'aria che si vede: i cumuli, uno per uno dove stanno davvero, la nebbia, lo strato di nubi da sopra e da sotto, i temporali, la neve.
// Tutto viene da nucleo/meteo.hpp: dietro la nube che si vede ci si nasconde per davvero.

#include "grafica/pittore.hpp"
#include "nucleo/meteo.hpp"

namespace kots {

void metti_tempo(Pittore& p, const Meteo& m);    // subito dopo comincia(): visibilità, cielo, ombre
V3 luce_di(const Meteo& m);                      // da dove viene la luce: il sole, mai più basso di sei gradi, che le ombre non finiscano all'infinito

// L'ombra dei cumuli sul terreno: una carta attorno all'occhio, rifatta quando le nubi si sono mosse
class OmbreDiNubi {
public:
    static const OmbreDiNubi& per(const Meteo& m, V3 occhio);
    double in(double x, double y) const {        // 0 al sole, 1 all'ombra
        const int i = static_cast<int>((x - x0_) * (1 / PASSO_M)), j = static_cast<int>((y - y0_) * (1 / PASSO_M));
        return i < 0 || j < 0 || i >= N || j >= N ? 0.0 : c_[static_cast<std::size_t>(j) * N + static_cast<std::size_t>(i)] * (1 / 255.0);
    }
    bool vuota() const { return vuota_; }

private:
    static constexpr int N = 256;
    static constexpr double PASSO_M = 90;
    double x0_ = 0, y0_ = 0, ora_ = -1;
    std::uint32_t seme_ = 0;
    bool vuota_ = true;
    std::vector<std::uint8_t> c_;
};

void cumuli(Pittore& p, const Meteo& m, double tempo);     // dopo gli aerei e i contorni, prima dei fumi: scrive la profondità
void aria(Pittore& p, const Meteo& m, double tempo);       // dopo i fumi, prima dell'abitacolo: nebbia, strato, colonne di pioggia, gocce, fiocchi

}  // namespace kots
