#pragma once
// Il modello di un aereo, costruito dagli stessi pezzi della fisica: ogni triangolo sa a quale Parte appartiene.
// Un rottame si disegna con lo stesso modello: cambia solo quali pezzi sono attivi.

#include <functional>
#include <vector>

#include "nucleo/velivolo.hpp"

namespace kots {

enum class Mat : std::uint8_t { ala_sopra, ala_sotto, fusoliera, cofano, metallo, cilindro, legno, scheletro, gomma, disco, coda, timone, cuoio, pelle, testa, sciarpa, abito, pala, ogiva, radiatore, arma, vetro, persiana };

inline constexpr double persiana_aeg = 0.049;      // passo delle quattro stecche di ogni mezzo radiatore dell'AEG
inline constexpr double persiana_gotha = 0.047;    // e delle sette del Gotha
struct Vertice {
    V3 p, n;                       // assi di progetto
};
inline constexpr std::int16_t RAZZO_NEL_TUBO = -20, TUBO_DEL_RAZZO = -40;      // chi: meno il numero d'ordine. Si vedono se si sono montati, e il razzo finché non parte
inline constexpr std::int16_t PUNTONE = -100;      // chi: meno il numero del cavo rigido. Finché regge si vede
inline bool appeso(std::int16_t chi, const Velivolo& v) {                       // bombe e razzi: c'è ancora?
    if (chi <= PUNTONE) { const auto k = static_cast<std::size_t>(PUNTONE - chi); return k < v.cavi.size() && v.cavi[k].integro && (v.cavi[k].passa.empty() || v.parti[static_cast<std::size_t>(v.cavi[k].passa.back())].attiva); }
    if (chi > RAZZO_NEL_TUBO) return chi <= v.bombe;
    const int k = (chi > TUBO_DEL_RAZZO ? RAZZO_NEL_TUBO : TUBO_DEL_RAZZO) - chi;
    return k < v.razzi && (chi <= TUBO_DEL_RAZZO || v.miccia[static_cast<std::size_t>(k)] != Velivolo::VIA);
}
inline constexpr std::int16_t TUBO_DI_MIRA = 999;      // chi: il cannocchiale, che dall'abitacolo si guarda da dentro e allora lo disegna la cabina
struct Triangolo {
    int v[3];
    std::int16_t parte = -1;
    Mat mat = Mat::metallo;
    bool scheletro = false;        // si disegna solo se la pelle è rotta
    std::uint8_t stoffa = 0;       // figura.hpp: materiale di mezzi e uomini
    std::int16_t chi = 0;          // figura.hpp: a quale soggetto appartiene
    std::int16_t contorno = -1;    // figure con lo stesso numero non si separano con una linea; −1: usa il pezzo
};

struct Modello {
    std::vector<Vertice> v;
    std::vector<Triangolo> t;
    static Modello costruisci(const Velivolo& a);

    void griglia(int parte, Mat m, int nu, int nv, const std::function<V3(double, double)>& f, bool rovescia = false, bool scheletro = false);
    void tubo(int parte, Mat m, V3 a, V3 b, double ra, double rb, int n = 8, bool tappi = true);
    void scatola(int parte, Mat m, V3 c, V3 ax, V3 ay, V3 az, V3 semi, bool scheletro = false);
    void anello(int parte, Mat m, V3 c, double raggio, double grosso, int n = 30);   // orizzontale: il cerchio dell'osservatore
    void ellissoide(int parte, Mat m, V3 c, V3 semi, int nu = 10, int nv = 7);
};

// Le aperture degli abitacoli: meno di 1 è vuoto, fino a 1,17 l'orlo imbottito
// Il foro nel piano centrale del Camel, per guardare in su: mezza larghezza, e da che parte a che parte della corda, fra i due longheroni [Flight; le misure sono S]
inline constexpr double FORO_CAMEL_Y = 0.21, FORO_CAMEL_0 = 0.19, FORO_CAMEL_1 = 0.575;
double apertura(const Scheda& s, double x, double y);
bool vicino_apertura(const Scheda& s, double x0, double x1);

// Un punto della superficie dell'ala: y dalla mezzeria, c da 0 (bordo d'entrata) a 1 (bordo d'uscita)
V3 punto_ala(const SchedaAla& a, double y, int lato, double c, bool sopra);

}  // namespace kots
