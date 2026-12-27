#pragma once
// Il campo di volo, dal vero: hangar di tela, tende per aereo, baracche, manica a vento, fusti. Quello che si vede è quello contro cui si sbatte.
// La pianta di un campo è una sola, ripetibile: la leggono la fisica, le figure e il terreno visto dall'alto.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/meteo.hpp"
#include "nucleo/teatro.hpp"
#include "nucleo/urti.hpp"

namespace kots {

enum class Arredo : std::uint8_t { hangar, tenda, baracca, manica, telo, fusto, cassa, cavalletto, catasta, casa, rudere, campanile,
                                   conica, tendina, piazzola, fossa, rete, ricovero, mucchio, carro, vagone, locomotiva,
                                   corsia, villa, barchessa, autolettiga, pennone,
                                   traino, autocarro };   // retrovie.hpp; i numeri finiscono nei file: si aggiunge in fondo
inline constexpr double FALDA = 0.42;   // la pendenza dei tetti di coppi
struct Cosa {
    Arredo tipo = Arredo::cassa;
    V3 pos;                        // centro, a terra, mondo
    double prua = 0;               // dove guarda l'ingresso
    V3 semi{1, 1, 1};              // mezza profondità, mezza larghezza, mezza altezza
    std::uint32_t seme = 1;
    double rotta = 0;              // 0 intera, 1 a terra
    enum class Foggia : std::uint8_t { casa, stalla, rustico, chiesa } foggia = Foggia::casa;   // dei fabbricati
    double fuoco = 0, bruciato = 0;
    double fase = 0;               // di chi cammina: a che punto è il passo
    std::uint8_t croce = 0;        // porta la croce rossa: 1 italiana, 2 austro-ungarica
    V3 asse() const { return {std::cos(prua), std::sin(prua), 0}; }
    V3 fianco() const { return {-std::sin(prua), std::cos(prua), 0}; }
    V3 mondo(V3 l) const { return pos + asse() * l.x + fianco() * l.y + V3{0, 0, l.z}; }
    double raggio() const { return norma(semi) + 0.2; }
};
std::vector<Scatola> pareti(const Cosa& c);      // contro che cosa si urta: un hangar è cavo e aperto davanti
bool vuoto(const Cosa& c);          // un fusto senza più benzina, ma pieno di vapori (incendi.cpp)
double facile_al_fuoco(Arredo a);
double tenuta(Arredo a);           // N: oltre, cede

struct Base {
    const Teatro::Campo* campo = nullptr;
    std::vector<Cosa> cose;
    int verso = 1;                 // +1: si decolla e si atterra lungo la prua del campo; −1: al contrario
    bool traverso = false;         // vento forte di fianco: il prato è largo, e si corre dritti contro il vento
    double contro = 0;             // rad nel mondo, la corsa quando è di traverso
    static std::vector<Cosa> pianta(const Teatro::Campo& c);
    static Base apri(const Teatro::Campo& c);
    V3 mondo(double u, double v) const { return {campo->x + u * std::cos(campo->prua) - v * std::sin(campo->prua), campo->y + u * std::sin(campo->prua) + v * std::cos(campo->prua), 0}; }
    double u(V3 p) const { return (p.x - campo->x) * std::cos(campo->prua) + (p.y - campo->y) * std::sin(campo->prua); }
    double v(V3 p) const { return -(p.x - campo->x) * std::sin(campo->prua) + (p.y - campo->y) * std::cos(campo->prua); }
    double prua() const { return traverso ? contro : campo->prua + (verso > 0 ? 0.0 : PI); }          // della corsa
    void volta(const Meteo& m);                                     // contro vento
    V3 partenza() const;                                            // dove si mette in moto
    V3 aspetto(int i) const;                                        // dove gli avieri si fanno da parte
    V3 linea(int i) const;                                          // il posto dell'i-esimo aereo parcheggiato, davanti alle tende
    V3 t() const;                                                   // la T di teli bianchi
    std::vector<V3> fuochi() const;                                 // di notte: i bidoni accesi, una fila lungo la corsa e tre di traverso in fondo
    bool accesi = false;           // qualcuno dei loro è in volo, o sta per partire
};

}  // namespace kots
