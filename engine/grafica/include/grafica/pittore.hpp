#pragma once
// Il pittore: dal mondo alla tela a 256 colori. Profondità, ombre proprie, materiali calcolati per pixel, contorni scelti.

#include <map>
#include <vector>

#include "grafica/modello.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/crateri.hpp"
#include "nucleo/contraerea.hpp"
#include "nucleo/mezzo.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

struct Pallone;
struct Cosa;
struct ArmaInMano;
class Campagna;

struct Occhio {
    V3 pos;
    Quat q;                        // assi: x avanti, y sinistra, z alto
    double f = 614.4;
    double cx = LARGHEZZA_TELA / 2.0, cy = ALTEZZA_TELA / 2.0;
    static Occhio guarda(V3 da, V3 a, double focale = 614.4, double rollio = 0);
    bool proietta(V3 m, double& x, double& y, double& z) const {
        const V3 c = q.inversa(m - pos);
        z = c.x;
        if (c.x < 0.15) return false;
        x = cx - f * c.y / c.x, y = cy - f * c.z / c.x;
        return true;
    }
};

// Quanto si vede di fianco e in verticale, in tangenti dall'asse: il centro ottico può stare fuori dal quadro (la lente su una stampa)
inline double largo_di(const Occhio& o, const Tela& t) { return std::max(std::abs(o.cx), std::abs(t.larghezza() - o.cx)) / o.f; }
inline double alto_di(const Occhio& o, const Tela& t) { return std::max(std::abs(o.cy), std::abs(t.altezza() - o.cy)) / o.f; }

struct Telaio {                    // dagli assi del disegno al mondo
    Quat q;
    V3 pos, cg;
    V3 mondo(V3 p) const { return pos + q.ruota(p - cg); }
    V3 dentro(V3 m) const { return q.inversa(m - pos) + cg; }
};
struct Tinta {                     // il colore di un punto, prima della luce
    Rampa r = rampa::METALLO;
    double alb = 0.0;              // chiaro o scuro in più
    double lucido = 0.0;
    double passa = 0.0;            // luce che attraversa la tela
    bool buco = false;
    bool chiede = false;           // in ingresso: si vuole sapere solo se qui c'è un buco, il colore non serve ancora
    double scala = 1.0;            // quanta luce arriva: meno di 1 all'interno
    double brace = 0.0;            // se brucia, quanto
    double punta = 22;             // riflesso: più alto, più stretto
};
struct Lavoro {                    // una figura da stendere: posizioni di progetto (per i materiali) e posate (per la scena)
    Telaio k;
    double raggio = 5;
    const std::vector<Vertice>* can = nullptr;
    const std::vector<Vertice>* pos = nullptr;
    const std::vector<Triangolo>* t = nullptr;
    const std::vector<bool>* usati = nullptr;
    bool ombre = true, rifai = true;   // rifai: calcola la carta delle ombre; falso: usa quella di prima
    bool fine = false;             // contorni anche dove il salto di profondità è piccolo
    int lato = 384;                // della carta delle ombre
    double sbieco = 0.05, tempo = 0;
    bool terra = false;            // getta l'ombra anche sul terreno, a quota `quota`
    double quota = 0;
};

// Una figura composta: mezzo, uomini, attrezzi, tutti negli stessi assi, così si fanno ombra a vicenda. Le posizioni sono scarti da `origine`, assi del mondo
struct Figura;

struct Chiazza {                   // il terreno cambiato dalla scena: strade, terra battuta, crateri
    enum class Tipo : std::uint8_t { strada, battuta, cratere, telo, bruciata, macerie, sangue, sagoma, schiuma, nafta } tipo = Tipo::battuta;
    V3 a, b;                       // un segmento con attorno il raggio
    double r = 1;
    double fresca = 1;             // col tempo l'erba torna; sull'acqua: quanto la chiazza è forte
    Cratere forma{};               // cratere: la conca vera, la stessa in cui cade una ruota
};

class Pittore {
public:
    std::vector<Chiazza> chiazze;  // si danno prima di paesaggio()
    double visibile = 40000;       // m
    const Meteo* cielo = nullptr;  // il tempo che fa: sole, soffitto di nubi, ombre dei cumuli. Senza, il cielo è quello dipinto di un giorno qualunque
    double diretta = 1;            // quanta luce viene dal sole e quanta da tutto il cielo: sotto le nubi niente ombre nette
    double in_nube = 0, su_nube = 0;   // m di nube fra l'occhio e l'aria libera (0: siamo fuori); quanto si è in alto dentro di lei, 0–1
    V3 uscita{0, 0, 1};             // da che parte se ne esce
    Pittore(Tela& t, const Tavolozza& p);
    void cambia(const Tavolozza& p);             // la foschia si mescola coi colori della tavolozza: se cambia, si rifanno i conti
    void comincia(const Occhio& o, V3 verso_il_sole);
    void aereo(const Velivolo& v, const Modello& m, const std::vector<int>& senza = {});        // senza: le parti che disegnerà qualcun altro (l'arma, per chi le sta dietro)
    void ombra_a_terra(const Velivolo& v, const Modello& m, double quota);   // prima degli aerei
    void figura(const Figura& f, double quota, double tempo = 0);   // quota: del terreno su cui cade l'ombra
    void aviatore(const Velivolo& v, V3 guarda, bool testa = true, int vuoto = -1);   // subito dopo aereo(): usa la stessa carta delle ombre. Tutto l'equipaggio, meno chi sta al posto `vuoto`: è di chi guarda
void ferro_vicino(const Telaio& k, double raggio, const std::vector<Vertice>& can, const std::vector<Vertice>& pos, const std::vector<Triangolo>& t, const ArmaInMano& a);   // l'arma a un palmo dagli occhi: arma_vicina.cpp
    void campagna(const Campagna* viva, bool ombre = true);   // case, alberi e siepi in rilievo: subito dopo paesaggio(). viva: quella della scena, coi suoi danni; nullo: intatta
    void contorni();               // dopo gli aerei, prima dei fumi
    void filo(V3 a, V3 b, bool chiaro = false, std::uint8_t tinta = 0);   // una linea sottile col confronto di profondità

    Tela& tela() { return t_; }
    const Occhio& occhio() const { return o_; }
    V3 sole() const { return sole_; }
    bool notte() const { return notte_; }        // la rampa dei monti è la luce dei lumi
    static constexpr float COPERTO = 1e-3f;      // profondità di ciò che qualcosa di vicinissimo nasconderà: nessuno ci dipinge
    float& prof(int x, int y) { return z_[static_cast<std::size_t>(y) * static_cast<std::size_t>(t_.larghezza()) + static_cast<std::size_t>(x)]; }
    void davanti(int x, int y, float z) { prof(x, y) = z, chi_[static_cast<std::size_t>(y) * static_cast<std::size_t>(t_.larghezza()) + static_cast<std::size_t>(x)] = 0; }   // qualcosa dipinto a parte, senza contorno
    std::uint8_t scuro(std::uint8_t c, int k) const { return scuro_[static_cast<std::size_t>(k)][c]; }
    std::uint8_t foschia(std::uint8_t c, int livello) const { return nebbia_[static_cast<std::size_t>(livello)][c]; }
    std::uint8_t velato(std::uint8_t c, int livello) const { return bianca_[static_cast<std::size_t>(livello)][c]; }      // verso il bianco della nube
    std::uint8_t piovasco(std::uint8_t c, int livello) const { return scura_[static_cast<std::size_t>(livello)][c]; }     // verso il grigio della pioggia

private:
    Tela& t_;
    Occhio o_;
    V3 sole_{-0.4, 0.5, 0.75};
    bool notte_ = false;
    std::vector<float> z_;
    std::vector<std::uint16_t> chi_;
    std::vector<float> ombra_;
    std::vector<std::uint8_t> scurito_;   // dove il terreno è già in ombra
    std::array<std::array<std::uint8_t, 256>, 4> scuro_{};
    std::array<std::array<std::uint8_t, 256>, 16> nebbia_{}, bianca_{}, scura_{};
    std::uint16_t prossimo_ = 1;
    static constexpr std::uint16_t VERDE_ = 0x7fff;   // in chi_: case e alberi, che non vogliono contorno
    // spazi di lavoro del rasterizzatore, tenuti da un quadro all'altro
    struct Pronto { std::array<double, 3> b, c, q; std::array<float, 3> inv; double ia, ib, ic; int t; int taglio; short x0, x1, y0, y1; bool forato; };   // un triangolo già sullo schermo
    struct Ombrato { std::array<float, 3> b, c, z, inv; short x0, x1, y0, y1; };                         // … e visto dal sole
    struct Taglio { double m[3][3]; };    // un triangolo che attraversa il piano vicino: che cosa sono i suoi nuovi vertici, in termini dei vecchi
    struct Lotto { std::vector<Pronto> pronti; std::vector<Taglio> tagli; std::vector<Ombrato> ombre; int alto = 0, basso = 0; short lx0 = 0, lx1 = 0, ly0 = 0, ly1 = 0; };
    std::vector<Lotto> lotti_;
    std::vector<V3> luce_, occhi_;
    std::vector<std::uint32_t> chi_t_;    // quale triangolo ha vinto il pixel
    std::uint32_t segno_ = 0;
    template <class Vede, class Ombra, class Colora, class Forato>
    void stendi(const Lavoro& l, const Vede& vede, const Ombra& fa_ombra, const Colora& colora, const Forato& forato);   // raster.hpp
    void dischi_eliche(const Velivolo& v);
    void disco_elica(const Velivolo& v, int quale = 0);
};

// Cielo, monti, pianura del Piave
void paesaggio(Pittore& p, double tempo);

// Fumi, fiamme, vapori, scoppi: ogni sbuffo nasce da un seme
enum class Fumo : std::uint8_t { spuma, torbida, melma, nero, grigio, bianco, benzina, fiamma, rogo, scoppio_nero, scoppio_bianco, lampo, terra, tela, polvere, vampa, scheggia, scintilla, olio, goccia, bossolo, cordite, bossolo_ottone, maglia, sangue };
struct Sbuffo {
    V3 p, v;
    double eta = 0, vita = 1, r0 = 0.2, r1 = 1.0, denso = 1.0;
    Fumo tipo = Fumo::nero;
    std::uint32_t seme = 0;
    double sale = 0;           // m/s: aria calda che si porta su il fumo e si raffredda in tre quarti di minuto
    V3 tira{};                 // m/s: il vento che stira la lingua di fuoco. La punta sta sottovento. Zero: si allunga dalla parte in cui va
};
// Uno scoppio in cielo: un corpo solo, fatto di lobi. Quanto è largo e quanto dura lo dice la fisica (nucleo/contraerea.hpp, Nube), la forma il seme
struct Nuvola {
    struct Lobo {
        V3 d;                      // posto, in raggi di nube; nei bracci metri
        double r, peso, nasce;     // raggio, parte del fumo, ritardo
        V3 deriva, gira, via;      // dove lo porta l'aria mossa, come rotola, quanto l'hanno spostato le scie
        bool braccio;
        V3 spinta{}, da{};         // da: l'altro capo di un braccio
        double mescola = 0;
    };
    V3 p, u;
    double t = 0, corsa = 0, resa = 1;
    Nube nube;
    Carica carica = Carica::nera;
    bool rosso = false;
    std::uint32_t seme = 0;
    std::vector<Lobo> lobi;
    static Nuvola nasce(const Scoppio& s, const Meteo& m);
    void passo(double dt, V3 vento);
    void rompi(const Velivolo& v, double dt);
    V3 centro() const;
    V3 dove(const Lobo& l) const;
    double largo(const Lobo& l) const, trascorso() const, esteso() const;
    bool svanita() const;
    void disegna(Pittore& p) const;
};
struct Specchio {                  // quello che resta sull'acqua: i cerchi che si allargano, la schiuma che si disfa
    V3 p;
    double eta = 0, vita = 4, passo = 0.25, corre = 0.6, forza = 1, schiuma = 0, largo = 1e9;      // passo: m fra un cerchio e l'altro; schiuma: raggio
    std::uint32_t seme = 0;
    bool torbida = false;
};
class Fumi {
public:
    std::vector<Specchio> specchi;
    explicit Fumi(std::uint64_t seme = 1) : caso_(seme) {}
    std::vector<Sbuffo> s;
    std::vector<Nuvola> nuvole;
    void scoppio(const Scoppio& s, const Meteo& m);
    void emetti(const Velivolo& v, double dt);
    void emetti(const Mezzo& m, double dt);
    void emetti(const Razzo& r, double dt);
    void emetti(const Pallone& b, double dt);   // figura_guerra.cpp
    void emetti(const Cosa& c, double dt);      // un hangar, una tenda, un fusto che brucia
    void incendio(const Scena::Incendio& i, double t, V3 vento, double dt);      // termite, benzina, erba
    void impatto(const Impatto& i, const Meteo& m);      // una palla o una scheggia: terra, acqua, sassi, legno, ferro
    void incendiaria(V3 p, double r, double forza, double dt);       // la composizione di una bomba, dove è caduta
    void botta(const Velivolo& v, const Botta& b);   // che cosa schizza da un colpo
    void botto(const Botto& b, Terreno su = Terreno::prato, double neve = 0);        // scoppio a terra o vampa di bocca
    void schizzo(const Schizzo& q);                    // sangue
    void zolla(V3 p, std::uint64_t seme);   // una pallottola nel terreno
    void avanza(double dt, V3 vento, const Meteo* m = nullptr);   // vento: quello che soffia qui; col meteo ogni nube prende quello della sua quota
    void disegna(Pittore& p) const;
    void sull_acqua(Pittore& p) const;                 // i cerchi e la schiuma: prima degli sbuffi
    static void pioggia(Pittore& p, double mm_ora, V3 vento_relativo, double tempo, bool neve = false);   // vento: velocità della goccia vista da chi guarda
    static void nube(Pittore& p, double tempo);   // dentro una nuvola

private:
    void colonna(const Botto& b, Casuale& c);         // uno scoppio nell'acqua
    void pantano(const Botto& b, Casuale& c);         // uno scoppio nel fango
    void cerchio(Specchio q) { if (specchi.size() > 360) specchi.erase(specchi.begin()); specchi.push_back(q); }
    Casuale caso_;
    struct Terra { double lavoro = 0, vampata = 0; };
    std::map<int, Terra> terra_;       // di ogni aereo: quanta terra ha già smosso, e se bruciava
};

}  // namespace kots
