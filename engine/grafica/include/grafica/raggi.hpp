#pragma once
// La sezione a raggi X: l'aereo, il mezzo o l'uomo che abbiamo colpito, in trasparenza, con la strada di ogni colpo e quello che ha incontrato.
// Si dipinge su una lastrina coi suoi colori, poi si riporta su quelli del momento: di notte e sotto la pioggia si legge uguale.

#include <array>
#include <memory>

#include "grafica/caratteri.hpp"
#include "grafica/modello.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/raggi.hpp"

namespace kots {

// Com'è fatto un bersaglio: la pelle, e le scatole di quello che c'è sotto
struct Sagoma {
    Modello m;
    struct Dentro { V3 c, ax{1, 0, 0}, ay{0, 1, 0}, az{0, 0, 1}, semi; bool si = false, carne = false; };       // per indice di pezzo. si: da disegnare, perché il modello non lo mostra
    std::vector<Dentro> pezzi;
    static Sagoma di(const Velivolo& v);
    static Sagoma di(const Mezzo& k);
};

class SezioneX {
public:
    enum class Quanto { niente, macchine, tutto };         // tutto: anche il corpo

    SezioneX();
    // La lastra sta nel riquadro: il titolo, la figura, e sotto le righe scritte. s: il bersaglio intero; nullo per un uomo. corpo: quale, o −1 per la macchina
    void disegna(Tela& t, Rettangolo r, const Radiografia& x, const Sagoma* s, const Tavolozza& pagina, Quanto q, double eta = 1e9, int corpo = -1);
    static std::vector<std::string> righe(const Radiografia& x, int corpo);     // che cosa si è rotto, a parole

private:
    struct Strato;
    void macchina(Strato& a, const Radiografia& x, const Sagoma& s);
    void corpo(Strato& a, const Radiografia::Corpo& c, const Radiografia& x);
    void bestia(Strato& a, const Radiografia::Corpo& c);
    struct Segno2 { float x0, y0, x1, y1; float da, a; std::uint8_t come; };     // un pezzo di strada: quando comincia e finisce, 0–1. come: 0 la palla, 1 fuori dal bersaglio, 2 scheggia, 3 fermo, 4 rimbalzo, 5 entrata
    std::vector<Segno2> segni_;
    void traccia(V3 a, V3 b, double da, double fine, int come);
    Tavolozza mia_;
    std::unique_ptr<Riporto> riporto_;
    std::array<std::uint8_t, 768> per_{};      // per quale pagina è fatto il riporto
    Tela pronta_{8, 8};            // l'ultima figura dipinta: si rifà solo se è entrato un altro colpo
    double t_ = -1e9;
    std::ptrdiff_t morti_ = 0;
    int colpi_ = -1, quale_ = -9, chi_ = 0;
    struct Vista { V3 c, r{1, 0, 0}, u{0, 0, 1}, f{0, -1, 0}; double s = 40, x = 0, y = 0; } v_;     // centro; destra, su, verso chi guarda; pixel per metro; il centro sulla lastra
    void guarda(V3 lungo, double sbieco);
    Carattere piccolo_, medio_;
};

}  // namespace kots
