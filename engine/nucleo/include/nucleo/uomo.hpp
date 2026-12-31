#pragma once
// Un uomo intero: scheletro a snodi, posa per cinematica inversa, ferite membro per membro, caduta calcolata.
// Lo stesso scheletro si colpisce e si disegna. Chi vola, chi guida, chi serve al pezzo e chi marcia sono la stessa classe di corpo.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/velivolo.hpp"

namespace kots {

// Snodi. Lato 0 sinistro, 1 destro: gli indici a coppie vanno in quest'ordine
enum Snodo : int { BACINO, PETTO, TESTA, SPALLA, SPALLA_D, GOMITO, GOMITO_D, POLSO, POLSO_D, ANCA, ANCA_D, GINOCCHIO, GINOCCHIO_D, CAVIGLIA, CAVIGLIA_D, PUNTA, PUNTA_D, SNODI };

struct Misure {                    // metri, per una statura di 1,68
    double k = 1.0;                // statura / 1,68
    double schiena = 0.47, collo = 0.215, spalle = 0.185, braccio = 0.285, avambraccio = 0.245, anche = 0.092, coscia = 0.42, gamba = 0.405, caviglia = 0.085, piede = 0.165;
};

struct Posa {
    std::array<V3, SNODI> s{};
    Quat bacino, petto, testa;
    bool fucile = false;           // l'arma lunga: calcio, verso della canna, alto
    V3 arma_p, arma_dir{1, 0, 0}, arma_su{0, 0, 1};
};

// Che cosa vuole fare il corpo: dove stanno bacino, mani, piedi, dove guarda. Il resto lo trovano le ossa
struct Intento {
    V3 bacino;
    double prua = 0, reclina = 0, inclina = 0, lato = 0, torsione = 0;   // reclina: tutto il corpo (π/2 bocconi); inclina: il busto
    V3 sguardo{1, 0, 0};           // mondo
    std::array<V3, 2> mano{}, piede{};
    std::array<double, 2> punta{0, 0}, apertura{0.12, -0.12};            // piede: punta in giù; girato in fuori
    std::array<V3, 2> gomito{V3{-0.4, 0.5, -0.8}, V3{-0.4, -0.5, -0.8}}, ginocchio{V3{1, 0.1, 0.2}, V3{1, -0.1, 0.2}};   // da che parte piegano, assi di prua
    bool fucile = false;
    V3 arma_p, arma_dir{1, 0, 0}, arma_su{0, 0, 1};
};
Intento mescola(const Intento& a, const Intento& b, double t);
Posa componi(const Intento& i, const Misure& m);
// Come rulla un piede: si posa di tallone, sta in piano, si stacca di punta. f: il ciclo di quel piede, prima in aria poi a terra.
// dx, z: dove va la caviglia rispetto al punto calpestato e al suolo, per una statura di 1,68; punta: quanto la suola guarda in giù
struct Rullata { double dx = 0, z = 0.085, punta = 0; bool vola = false; };
Rullata rulla(double f, double aria, bool corsa);
double regge(const Misure& m, double alto, V3 anca, const std::array<V3, 2>& cav);     // la quota delle anche: la gamba più tesa non si allunga, è il corpo che scende
V3 piega(V3 a, V3& c, double l1, double l2, V3 verso);   // il gomito fra spalla e polso; c si accorcia se è troppo lontano

enum class Divisa : std::uint8_t { fante_it, artigliere_it, autiere_it, marinaio_it, pilota_it, fante_au, artigliere_au, pilota_au, borghese, marinaio_au };
inline bool italiana(Divisa d) { return d <= Divisa::pilota_it; }
inline bool marinaio(Divisa d) { return d == Divisa::marinaio_it || d == Divisa::marinaio_au; }

struct Macchia {                   // sangue o terra sul panno: segmento, posto lungo e attorno, quanto si è allargata
    Membro membro = Membro::nessuno;
    int lato = 0;
    V3 dove;                       // scarto dall'asse del segmento, assi del mondo al momento del colpo
    double t = 0.5, giro = 0, r = 0.02, meta = 0.06;
    double eta = 0;                // s: il sangue scurisce
};
std::vector<Macchia> macchie_di(const Pilota& u);      // dalle ferite al panno: dove entra, e più larga dove esce

enum class Fare : std::uint8_t { fermo, cammina, corre, a_terra, striscia, spara, ruolo, siede, soccorre, ferito, salta, cade, supino, portato };
enum class Compito_t : std::uint8_t { niente, barella, medicazione, fila };      // regge una barella; va da solo a farsi medicare; torna al suo posto nella colonna
//      // supino: sulla schiena, ginocchia su, le mani sulla ferita

struct AssiMembro;
class Uomo {
public:
    Uomo() = default;
    Uomo(Divisa d, std::uint64_t seme);

    int numero = 0;
    Divisa divisa = Divisa::fante_it;
    std::uint64_t seme = 1;
    Misure mis;
    Pilota corpo;                  // stessa fisiologia del pilota
    std::vector<Macchia> macchie;
    bool elmetto = true, zaino = false, ha_fucile = false, baffi = false;
    bool corto = false;            // il moschetto, non il fucile di fanteria
    bool occhiali_su = false;      // gli occhialoni sulla fronte: a terra, in fotografia
    double carnagione = 0, polvere = 0.2;

    // --- a piedi ---
    V3 pos, vel;                   // piedi, mondo
    double prua = 0;
    Fare fare = Fare::fermo;
    V3 meta;                       // dove va
    bool ha_meta = false;
    double passo_voluto = 1.3;     // m/s
    double chino = 0;              // 0–1: cammina piegato, per passare sotto un'ala o una trave
    // --- a bordo o al pezzo ---
    int mezzo = -1, posto = -1;    // indice nella scena e posto occupato
    Intento da_fuori;              // l'intento che il mezzo gli assegna (ruolo, sedile), mondo
    V3 vel_mezzo;
    int gesto = 0;                 // la sinistra: 0 chiusa a mezzo su quello che tiene, 1 aperta, 2 l'indice teso, 3 a pugno
    int in_mano = 0;               // 0 niente, 1 granata, 2 granata con la spoletta in mano a chi la gradua
    // --- che cosa vede ---
    V3 guarda;                     // punto da tenere d'occhio
    double interesse = 0, paura = 0;
    int soccorso = -1;             // chi sta soccorrendo
    double attesa_colpo = 3, ciclo_colpo = 1;   // tiro col fucile
    double scesa = -1;             // quanto manca al salto dal mezzo; negativo: non ci pensa
    double fascia = 1;             // quanto la ferita è fasciata
    bool assistito = false;        // qualcuno è chino su di lui
    double cura = 0;               // secondi di mani sulla ferita, sue o di chi soccorre
    double versato = 0, battito = 0, morto_da = 0;       // sangue già finito per terra, litri; fase del polso; s
    bool staccato = false;         // viene da un plotone
    bool bersagliere = false;      // il piumetto sull'elmetto
    bool dalla_blindata = false;   // il primo colpo l'ha preso da un'autoblindo, non da un aereo
    // --- condotta.cpp
    Compito_t compito = Compito_t::niente;
    bool porta = false, sgombrato = false;      // ha in mano le stanghe; è già stato portato indietro, o non serve più
    std::array<V3, 2> stanghe{};     // dove stanno le stanghe, mondo
    V3 partenza;
    double nervi() const { return static_cast<double>((seme * 2654435761ull >> 9) % 1000) / 999; }      // 0 si perde, 1 non batte ciglio
    void caricato();               // da terra alla barella
    bool al_nido = false;          // serve una mitragliatrice: non scappa e non marcia

    // --- reparto ---
    int drappello = -1, fila = 0;
    double allarme = 0;            // secondi di pericolo che restano
    bool riparato = false;
    V3 riparo;

    Posa posa;
    double tempo = 0;
    bool caduto = false, fermo_a_terra = false;

    void passo(double dt, Ambiente& a, double pavimento);
    void imposta(Fare f, double durata = 0.45);
    void sfuma(double durata);     // cambia posto senza scatti
    void salta(V3 da, V3 a, double durata);
    void cadi(V3 spinta);          // le ossa cedono: da qui decide il peso
    int colpisci(Colpo& c, double corsa, Ambiente& a);   // membri toccati; il colpo esce rallentato, oltre il corpo
    bool sfiora(const Colpo& c, double corsa, double& t) const;   // passa per il corpo? dove
    void onda(V3 centro, double kpa, double kg, Ambiente& a);
    AssiMembro telaio(Membro m, int lato) const;
    bool abile() const { return corpo.vivo && corpo.coscienza > 0.3 && !caduto; }
    bool cammina_bene() const { return std::min(corpo.gamba[0] * corpo.piede[0], corpo.gamba[1] * corpo.piede[1]) > 0.45; }
    double mani() const { return std::max(corpo.braccio[0] * corpo.mano[0], corpo.braccio[1] * corpo.mano[1]) * 0.6 + std::min(corpo.braccio[0] * corpo.mano[0], corpo.braccio[1] * corpo.mano[1]) * 0.4; }
    std::string chi() const;
    V3 ferita_dove(int lesione) const;        // nel mondo, all'entrata
    bool a_terra() const { return caduto || fare == Fare::ferito || fare == Fare::supino || fare == Fare::striscia; }
    V3 centro() const { return posa.s[BACINO] * 0.5 + posa.s[PETTO] * 0.5; }

private:
    V3 salto_da_, salto_a_;
    double salto_t_ = 0, salto_T_ = 1;
    double fase_ = 0, cambio_ = 1, durata_ = 0.45, scossa_ = 0;
    V3 scossa_dir_;
    Intento prima_, adesso_;
    bool avviato_ = false;
    std::array<V3, 2> pianta_{}, alzato_{};
    std::array<bool, 2> in_aria_{false, false};
    std::array<V3, SNODI> vecchio_{};
    double tono_ = 0, quieto_ = 0;
    Intento desidera(double dt, double pavimento);
    void si_cura(double dt, Ambiente& a);
    void rinviene();
    void tiene_la_ferita(Intento& i, double quanto);
    void andatura(Intento& i, double dt, double pavimento, bool corsa);
    void ossa(double dt, double pavimento);
};

// Segmenti colpibili fra gli snodi, dal più grosso al più sottile
struct Segmento { Membro membro; int lato; int a, b; double r; };
const std::vector<Segmento>& segmenti();

}  // namespace kots
