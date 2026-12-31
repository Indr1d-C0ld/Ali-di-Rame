#pragma once
// Il teatro della guerra: fiumi, paesi, strade, ferrovie, campi, boschi, mare e la linea, da data/teatro/*.toml.
// Una sola carta per tutti: la legge la fisica (che terreno c'è sotto), il paesaggio (cosa si vede dall'alto) e la mappa del rapporto.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/rilievo.hpp"
#include "nucleo/suolo.hpp"

namespace kots {

struct Teatro {
    struct Nodo { double x = 0, y = 0, largo = 0, intreccio = 0, s = 0; };   // s: metri dalla sorgente
    struct Linea {
        std::string nome;
        std::vector<Nodo> n;
    };
    struct Area {
        std::string nome;
        std::vector<Nodo> n;
        bool lago = false, laguna = false, monte = false;
        double colle = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        bool dentro(double x, double y) const;
    };
    struct Paese { std::string nome; double x = 0, y = 0, raggio = 0; bool rovina = false, laguna = false; };
    struct Campo {
        std::string nome, reparti;
        double x = 0, y = 0, prua = 0;
        bool nostro = true;
        bool acqua = false;            // una stazione di idrovolanti: gli hangar su un'isola, e davanti la laguna
        double u(double X, double Y) const { return (X - x) * std::cos(prua) + (Y - y) * std::sin(prua); }
        double v(double X, double Y) const { return -(X - x) * std::sin(prua) + (Y - y) * std::cos(prua); }
        static constexpr double RIVA = 95;                                                   // m: dove comincia l'isola, dal centro dello specchio d'acqua
        static bool isola(double u, double v) { return v > RIVA && v < 224 && std::abs(u) < 318 - 0.0016 * (v - 160) * (v - 160); }
        static double fondale(double u, double v) { return isola(u, v) ? 0.0 : v > RIVA - 40 && v <= RIVA && std::abs(u) < 330 ? 0.62 * liscio(RIVA, RIVA - 9, v) : 0.62; }      // i marinai ci lavorano dentro fino alla vita [S]
    };
    struct Cima { std::string nome; double x = 0, y = 0; };

    // Che cosa c'è in un punto. Le distanze valgono solo entro la portata della griglia; oltre, 1e9
    struct Qui {
        double fiume = 1e9;            // distanza dalla riva: negativa in alveo
        double asse = 0, corso = 0, largo = 0, intreccio = 0;   // di traverso e lungo il fiume
        double fronte = 1e9;           // con segno: positivo dalla parte nostra
        double strada = 1e9, ferro = 1e9, lungo_strada = 0;   // metri dal capo della strada: i pioppi stanno a passo regolare
        double paese_d = 1e9;          // distanza dal centro divisa per il raggio
        int paese = -1, campo = -1, area = -1;   // area: indice in aree
    };

    std::string nome;
    double lat0 = 0, lon0 = 0;
    double sud = 0, ovest = 0, nord = 0, est = 0;   // bordi, in metri
    double sud_guerra = 0, est_guerra = 0;          // fin dove si mettono retrovie e batterie: più in là, a oriente, la carta serve solo a chi vola sul mare
    std::vector<Linea> fiumi, strade, ferrovie;
    Linea fronte;
    std::vector<Area> acque, boschi;
    std::vector<Paese> paesi;
    std::vector<Campo> campi;
    std::vector<Cima> cime;

    static Teatro carica(const std::string& percorso);
    static const Teatro& piave();                    // letto una volta sola
    V3 da_geo(double lat, double lon) const;
    void in_geo(V3 p, double& lat, double& lon) const;
    Qui qui(double x, double y) const;
    Terreno terreno(double x, double y) const;       // per le ruote e per chi cade
    Terreno terreno(double x, double y, const Qui& q) const;      // quando si sa già che cosa c'è lì
    // Il letto del fiume, uno solo per la vista, la carta e le ruote. riva: distanza dalla riva vera, mossa; canale: quanto si è lontani dal filo della corrente (sotto 1 è acqua)
    static double riva(const Qui& q, double x, double y);
    static double canale(const Qui& q);
    bool nostra(double x, double y) const;           // di qua dalla linea?
    double dal_fronte(double x, double y) const;     // metri, con segno, a qualunque distanza
    std::string dove(double x, double y) const;      // «sopra il Montello», «3 km a nord di Istrana»

private:
    static constexpr double CELLA = 1000;
    struct Segno { std::uint8_t tipo; std::int16_t linea; std::int32_t nodo; };   // 0 fiume, 1 fronte, 2 strada, 3 ferrovia, 4 paese, 5 campo, 6 area d'acqua, 7 bosco
    std::vector<std::vector<Segno>> griglia_;
    int nx_ = 0, ny_ = 0;
    const std::vector<Segno>* cella(double x, double y) const;
    void prepara();
};

// Il suolo del teatro: la quota del rilievo e il terreno giusto sotto ogni ruota
class SuoloTeatro : public Suolo {
public:
    explicit SuoloTeatro(const Teatro& t) : t_(t), r_(Rilievo::piave()) {}
    PuntoSuolo in(double x, double y) const override {
        const auto q = t_.qui(x, y);
        const Terreno t = t_.terreno(x, y, q);
        return {r_.quota(x, y), r_.normale(x, y), t, q.strada < 3.4 && t != Terreno::acqua};
    }
private:
    const Teatro& t_;
    const Rilievo& r_;
};

}  // namespace kots
