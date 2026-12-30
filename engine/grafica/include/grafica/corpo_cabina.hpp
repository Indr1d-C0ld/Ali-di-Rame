#pragma once
// Il corpo di chi vola visto dai suoi occhi: spalle, braccia, mani che impugnano, cosce, ginocchia, stivali sulla pedaliera.
// Ossa vere (le stesse misure di nucleo/uomo.hpp) piegate per cinematica inversa; sopra, panni e cuoi tagliati a tubo con le loro grinze.
// Tutto sta in metri negli assi dell'aereo, con l'occhio nell'origine: x avanti, y sinistra, z alto.
// Giaccone di pelle a doppio petto per l'italiano [F23], giacca di pelle per l'austro-ungarico [F24]; guanti, calzoni, gambali e fasce sono una stima [S].

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

#include "grafica/pittore.hpp"

namespace kots {

struct Mani { double rollio = 0, beccheggio = 0, imbardata = 0, gas = 0; };

class CorpoInCabina {
public:
    std::array<V3, 2> pomello{V3{0.5, -0.05, -0.15}, V3{0.5, -0.05, -0.15}};      // la manovella delle armi fisse, dall'occhio: la mano la cerca lì
    explicit CorpoInCabina(bool austriaca, bool biposto = false, double y_pilota = 0, bool accanto_al_motore = false, bool inglese = false, bool manopole = false, bool aeg = false) : austriaca_(austriaca), biposto_(biposto), ai_lati_(accanto_al_motore), inglese_(inglese), manopole_(manopole), aeg_(aeg), accanto_(2 * y_pilota) {}   // y_pilota: i due siedono affiancati, ognuno col suo volantino. Altrimenti il biposto austro-ungarico ha il volante, l'italiano la barra
    // dentro(x, y): quel pixel dello schermo è cabina, e può prendere l'ombra del corpo
    void disegna(Pittore& p, const Velivolo& v, const Mani& m, int dx, int dy, double chiaro, const std::vector<std::uint8_t>& pieno, int margine, int largo, int alto);
    struct Presa { V3 p, asse{0, 0, 1}, avanti{1, 0, 0}; double r = 0.016, chiusa = 1; int pollice = 0; int dove = 0; double polso = 3.2, indice = -1; };   // il pollice: 0 avvolge, 1 cerca il grilletto
    // chi sta all'arma sul cerchio: due prese negli assi dell'occhio (x avanti, y sinistra, z alto), dentro la scena
    void disegna(Pittore& p, const Velivolo& v, const Pilota& u, int posto, const std::array<Presa, 2>& dove, double preme);
    // la mano che si pulisce gli occhiali sta davanti al parabrezza: chi dipinge il vetro dopo, poi la rimette
    void rimetti(Tela& t) const;
    void razze(int n) { razze_ = n; }
    void voltato(double giro) { volto_ = giro; }      // rad: di quanto la testa è girata davvero (cabina_gira.cpp); 0: il corpo si vede di fronte
    // dove sta il guanto sullo schermo mentre strofina: a sinistra della lente destra finché non è passato
    static double strofina(double pulisce) {
        const double k = std::clamp((0.72 - pulisce / 1.3) / 0.66, 0.0, 1.0);
        return 170 + 720 * k * k * (3 - 2 * k);
    }
    // per le prove: quanti pixel copre un arto (0-1 maniche, 2-3 guanti, 4-5 cosce, 6-7 gambe; pari a sinistra), il loro centro, e la distanza più grande tra manica e guanto
    struct Macchia { int pixel = 0; double x = 0, y = 0; };
    Macchia macchia(int arto) const;
    double stacco(int lato) const;
    struct Angoli { double polso = 0, gomito = 0, palmo = 0; };       // rad: quanto è piegato il polso in tutto; l'angolo dentro il gomito; il polso verso il dorso (+) o verso il palmo (−)
    const Angoli& angoli(int lato) const { return angoli_[static_cast<std::size_t>(lato)]; }
    int triangoli() const { return static_cast<int>(tri_.size()); }

    enum class Roba : std::uint8_t { pelle, guanto, panno, gambale, fascia, stivale, impugnatura, ferro, ottone, pomello, scarico, soffietto };
    struct Anello { V3 c; double a = 0.03, b = 0.03; V3 su{0, 0, 1}; };   // centro, mezza larghezza, mezza altezza, verso dell'alto
    struct Piega { double u, g, ang, lungo, largo, alto, curva = 0; };      // una grinza: dove, che verso ha sul panno (0 lungo l'arto), quanto è lunga, larga, alta

private:
    struct Pezzo {
        std::vector<Anello> st;
        Roba roba = Roba::pelle;
        int arto = 0, anelli = 20, lati = 16, v0 = 0;
        double esp = 2, giro = 0.3;    // esponente della sezione; circonferenza media, m
        bool cappa0 = false, cappa1 = false;
        const std::vector<Piega>* pieghe = nullptr;
        double piegato = 1;
    };
    struct Punto { double X, Y, iz, nx, ny, nz, u, g, h, nube; };
    struct Tri { std::int32_t a, b, c; std::int16_t pezzo; std::int16_t y0, y1; };
    struct Tacca { int arto; double u, g, r; bool foro; };                 // sangue e strappi

    bool austriaca_, biposto_, ai_lati_, inglese_, manopole_;     // ai_lati_: le armi stanno ai due lati del motore, e dal luglio 1918 la mano ci arriva
    int razze_ = 4;                // del volante
    bool aeg_ = false;             // il volante grande, e due manette a sinistra
    double accanto_ = 0;           // m: quanto sta a destra il secondo pilota; zero: non c'è
    double manette_[3]{0.5, 0.5, 0.5};
    std::vector<Pezzo> pezzi_;
    std::vector<Punto> punti_;
    std::vector<Tri> tri_;
    std::vector<float> iz_, bb_, cc_, chiuso_;
    std::vector<std::vector<std::int32_t>> fasce_;   // quali triangoli toccano ogni fascia di righe
    std::vector<std::int32_t> chi_;
    std::vector<Tacca> tacche_;
    std::array<Presa, 2> ora_{}, da_{};
    std::array<double, 2> passa_{1, 1};
    std::array<Angoli, 2> angoli_{};
    double volto_ = 0;
    double visto_ = -1;
    std::vector<std::pair<std::int32_t, std::uint8_t>> davanti_;   // pixel e colore del braccio che sale al viso

    Pezzo& pezzo(Roba r, int arto, int anelli, int lati);
    void tubo(Roba r, V3 a, V3 b, double ra, double rb, int lati = 12);
    void mano(int l, const Presa& q, double preme);
    void gamba(int l, double pedale, double regge);
    void volantino(const Mani& m, std::array<Presa, 2>& prese);
    void stendi(int dx, int dy);
    void ferite_di(const Velivolo& v, const Pilota& u, int posto);
    void dipingi(Pittore& p, const Velivolo& v, const Pilota& u, V3 sole, int dx, int dy, double chiaro, const std::vector<std::uint8_t>* pieno, int margine, int largo, int alto);
};

}  // namespace kots
