#pragma once
// La tavolozza unica: 256 voci in rampe. Ogni materiale è una rampa dal buio alla luce; il retino mescola solo gradini vicini.

#include <array>
#include <cstdint>
#include <string>

namespace kots {

struct Rampa {
    std::uint8_t base = 0, gradini = 1;
    std::uint8_t in(int k) const { return static_cast<std::uint8_t>(base + (k < 0 ? 0 : k >= gradini ? gradini - 1 : k)); }
};

namespace rampa {
inline constexpr Rampa SISTEMA{0, 8};       // nero, bianco, grigi e segnali dell'interfaccia
inline constexpr Rampa TELA{8, 12};         // lino verniciato chiaro
inline constexpr Rampa OLIVA{20, 10};
inline constexpr Rampa TERRA{30, 10};
inline constexpr Rampa OCRA{40, 10};
inline constexpr Rampa COMPENSATO{50, 12};  // betulla sotto coppale
inline constexpr Rampa METALLO{62, 12};
inline constexpr Rampa ROSSO{74, 8};
inline constexpr Rampa BIANCO{82, 8};
inline constexpr Rampa VERDE{90, 8};
inline constexpr Rampa NERO{98, 8};
inline constexpr Rampa CUOIO{106, 8};
inline constexpr Rampa PELLE{114, 6};
inline constexpr Rampa LEGNO{120, 10};      // longheroni, centine, eliche
inline constexpr Rampa FUOCO{130, 12};
inline constexpr Rampa FUMO{142, 16};
inline constexpr Rampa CIELO{158, 20};
inline constexpr Rampa PRATO{178, 12};
inline constexpr Rampa CAMPO{190, 12};      // stoppie, arato, ghiaia del Piave
inline constexpr Rampa MONTE{202, 12};      // montagne nella foschia
inline constexpr Rampa LUME = MONTE;        // di notte i monti sono una sagoma e basta: la loro rampa diventa la luce di lampade e fuochi su quello che toccano
inline constexpr Rampa ACQUA{214, 8};
inline constexpr Rampa GRIGIOVERDE{222, 10}; // panno e vernice del Regio Esercito
inline constexpr Rampa GRIGIOAZZURRO{232, 8}; // hechtgrau: il panno austro-ungarico di prima del 1915
inline constexpr Rampa NUBE{240, 12};
inline constexpr Rampa VAMPA{252, 4};
}  // namespace rampa

class Tavolozza {
public:
    static Tavolozza piave();                // la giornata limpida d'autunno
    static Tavolozza col_tempo(double nubi, double pioggia, double gradi, double umido, double sole = 1, double neve = 0, double inverno = 0, double buio = 0, double luna = 0);   // sole: il seno della sua altezza; neve: cm; inverno: quanto è spenta l'erba   // la stessa, sotto un altro cielo: cambia la tavolozza, non i disegni
    std::array<std::uint8_t, 3> rgb(int i) const { const auto k = static_cast<std::size_t>(3 * i); return {d_[k], d_[k + 1], d_[k + 2]}; }
    std::uint32_t argb(int i) const { const auto c = rgb(i); return 0xff000000u | (std::uint32_t{c[0]} << 16) | (std::uint32_t{c[1]} << 8) | c[2]; }
    void imposta(int i, std::uint32_t c) { const auto k = static_cast<std::size_t>(3 * i); d_[k] = static_cast<std::uint8_t>(c >> 16), d_[k + 1] = static_cast<std::uint8_t>(c >> 8), d_[k + 2] = static_cast<std::uint8_t>(c); }

    bool notte = false;                      // la rampa dei monti è diventata LUME

private:
    std::array<std::uint8_t, 768> d_{};
};

class Tela;
// Una scena dipinta coi colori di un'altra luce, riportata su una pagina che ha i suoi: ogni colore diventa un retino di quattro, che mescolati lo rifanno
class Riporto {
public:
    Riporto(const Tavolozza& scena, const Tavolozza& pagina);
    void applica(Tela& t) const;

private:
    std::array<std::array<std::uint8_t, 4>, 256> c_{};
};

}  // namespace kots
