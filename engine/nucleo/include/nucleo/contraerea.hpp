#pragma once
// Contraerea: una batteria che stima, spara, osserva e corregge. Ogni palletta e ogni scheggia che passa vicino è un Colpo vero.

#include <array>
#include <deque>
#include <vector>

#include "nucleo/meteo.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

enum class Proietto : std::uint8_t { shrapnel, granata };
enum class Carica : std::uint8_t { nera, ammonal, ekrasit, tritolo };   // che cosa c'è dentro decide il fumo che si vede

// Che cosa tira un pezzo: lo shrapnel e le sue granate, con la parte che tocca a ognuna
struct Granata { Carica carica = Carica::tritolo; double kg = 0.45, parte = 1; bool rosso = false; };
struct Giberna { double nera = 0.080, velo = 1.0; std::array<Granata, 2> granate; };   // kg di polvere nera nel fondello; quanto fumo aggiunge ciò che tiene ferme le pallette
inline constexpr Giberna AUSTRIACA{0.080, 1.0, {{{Carica::ammonal, 0.45, 0.65, false}, {Carica::ekrasit, 0.45, 0.35, false}}}};   // granata d'ammonal M.5 e granata lunga M.14 [F55]; le parti sono [S]
inline constexpr Giberna RUSSA{0.080, 1.35, {{{Carica::tritolo, 0.45, 1.0, false}, {}}}};      // munizioni russe catturate: antimonio e magnesio fra le pallette, per veder meglio lo scoppio [F56]
inline constexpr Giberna ITALIANA{0.080, 1.0, {{{Carica::tritolo, 0.45, 1.0, true}, {}}}};     // fumo rosso: un solo testimone, di seconda mano [F57]

struct DatiPezzo {
    const char* nome;
    double calibro, peso, v0, tangenza, cadenza;   // m, kg, m/s, m, colpi/min
    double k_aria;                                  // resistenza: a = k·ρ/ρ0·v²
    const Giberna* giberna = &AUSTRIACA;
};
inline constexpr DatiPezzo LFA_M5_8{"8 cm Lfa-Kn. M 5/8", 0.0765, 6.68, 500, 3900, 9, 1.35e-4, &AUSTRIACA};      // docs/ricerca/01, F9
inline constexpr DatiPezzo M14_R{"8 cm L/30 M.14 R.", 0.0762, 6.60, 580, 5600, 15, 1.35e-4, &RUSSA};         // F10
inline constexpr DatiPezzo CK_75_27{"75/27 C.K.", 0.075, 6.50, 510, 4600, 15, 1.35e-4, &ITALIANA};       // docs/ricerca/02, F2

struct Scoppio {
    double t = 0;
    V3 p, v;
    Proietto tipo = Proietto::shrapnel;
    std::uint64_t seme = 0;        // da qui nasce la forma del fumo: mai due uguali
    Carica carica = Carica::nera;
    double kg = 0.080, resa = 1;   // esplosivo; e quanto ne è detonato davvero
    double velo = 1;               // fumo in più, di chi ce lo mette apposta
    bool rosso = false;
};

// La nube di uno scoppio, come la vuole la fisica: gas caldi che salgono e si mescolano, poi l'aria mossa che la strappa. Il disegno ci mette solo la forma
struct Nube {
    double r0 = 1.5, spinta = 27, eps = 2e-4, velo = 400, massa = 0.5, rho = 1.2;   // m; m⁴/s²: galleggiamento; m²/s³: turbolenza; m²: superficie che il fumo sa coprire; kg
    static Nube di(const Scoppio& s, const Meteo& m);
    double bolla(double t) const { return 1.5 * std::sqrt(std::sqrt(spinta) * std::max(0.0, t)); }     // una bolla calda sale con la radice del tempo
    double sale(double t) const { return bolla(t + 1.5) - bolla(1.5); }                                // ma parte da ferma
    double raggio(double t) const { return (r0 + 0.25 * bolla(t)) * (1 - 0.75 * std::exp(-t / 0.035)); }   // e si allarga di un quarto di quanto sale
    double strappo(double t) const { return std::sqrt(0.5 * eps * t * t * t); }                         // Richardson-Batchelor
    double largo(double t) const { return std::hypot(raggio(t), strappo(t)); }
    double corre(double t, double v) const { const double r = raggio(t); return v * massa / (massa + rho * 4.19 * r * r * r); }   // la quantità di moto del proietto se la divide l'aria presa dentro
    double coperta(double t) const { const double r = largo(t); return velo / (PI * r * r); }           // spessore ottico medio: sotto 0,05 non si vede più
};

class Batteria {
public:
    Batteria(DatiPezzo d, V3 dove, int pezzi, std::uint64_t seme) : dati(d), pos(dove), pezzi_(pezzi), seme_(seme), caso_(seme) {}

    DatiPezzo dati;
    V3 pos;
    // Errori [S], scelti perché i colpi per abbattimento stiano nell'ordine di quelli documentati (docs/ricerca/01, F11)
    // Tarati insieme perché un aereo che passa dritto costi fra i cinque e gli ottomila colpi, l'ordine di grandezza dei bilanci del 1917–18 [C, S]
    double err_spoletta = 0.062;   // parte del tempo di volo: spolette a miccia
    double err_mira = 0.020;       // rad, per colpo
    double err_quota = 0.14, err_velocita = 0.21, err_rotta = 0.21;   // prima stima
    double ritardo = 5.0;          // s fra vedere e aver corretto
    double morto = 5.0;            // s fra la spoletta graduata a mano e lo sparo: nel frattempo la distanza cambia, e chi vira la sbaglia tutta [S]
    // Sotto i mille metri circa i pezzi pesanti non bastavano più, e ci si affidava alle mitragliatrici [F58]: telemetri e tabelle di tiro erano fatti per chi vola alto. Di quanto, è [S]
    static double confusione(double quota) { return 1 + 3.4 * std::clamp((1100 - quota) / 750, 0.0, 1.0); }
    double insegue = 0.30;         // s di cui il puntatore resta indietro: più l'aereo sfila svelto, peggio lo si tiene nel cannocchiale [S]
    double parte_granate = 0.35;
    // Di notte chi non è nel fascio di un proiettore si tira a orecchio: un fuoco di sbarramento, rado e largo [S]
    static constexpr double ORECCHIO = 4.5, UDITO = 4200;
    bool a_orecchio = false;
    int sparati = 0;
    std::vector<Scoppio> scoppi;   // chi disegna li legge; chi simula li lascia crescere
    std::vector<Scoppio> cadute;   // quelli con la spoletta morta tornano giù: li raccoglie la scena
    double cilecca = 0.03;         // parte di spolette che non parte [S]
    int in_pieno = 0;
    // Filari, argini, case: sotto questo alzo (rad) il pezzo non vede niente. La pianura del Piave è fitta, e ogni piazzola ha i suoi alberi [S]
    double orizzonte(V3 verso) const;
    bool vede(V3 p) const { const V3 r = p - pos; return r.z > orizzonte(r) * std::hypot(r.x, r.y); }
    std::deque<Velivolo>* cielo = nullptr;    // tutti quelli che volano: pallette e schegge non guardano le coccarde

    // Pezzi veri: la batteria punta e gradua, il colpo parte quando il pezzo e i suoi uomini sono pronti
    int bersaglio = -1;            // corpo su cui tira; −1: quello della scena
    std::vector<int> mezzi;        // indici nella scena; vuoto: batteria lontana, solo calcolo
    struct Ordine { bool valido = false; V3 dir{0, 0, 1}, atteso; double tempo = 0; } ordine;
    void partito(V3 bocca, V3 dir, double imprecisione);

    // un passo: vede il bersaglio, spara, fa volare e scoppiare i proietti. Rende i colpi andati a segno
    int passo(double dt, double t, Velivolo* bersaglio, Ambiente& a);
    std::size_t in_volo() const { return volo_.size(); }

private:
    struct Colpo_ {
        V3 p, v;
        double resta;
        Proietto tipo;
        V3 atteso;                 // dove la batteria credeva fosse il bersaglio
        Granata g;                 // che cosa porta
        bool muta = false;         // non scoppierà a tempo
        int passato = -1;          // aereo già attraversato
    };
    int pezzi_;
    std::uint64_t seme_;
    Casuale caso_;
    std::vector<Colpo_> volo_;
    double male_(double quota) const { return confusione(quota) * (a_orecchio ? ORECCHIO : 1.0); }
    bool aggancio_ = false, limpido_ = false;      // limpido: fra il pezzo e il bersaglio non ci sono nubi né nebbia
    double guarda_ = 0;
    V3 stima_p_, stima_v_, corr_;
    double fq_ = 0, fv_ = 0, fr_ = 0, attesa_ = 0, rimira_ = 0;
    std::deque<std::pair<double, double>> graduate_;   // quando si è letta la distanza, e i secondi scritti sulla spoletta
    bool punta(V3 dove, V3 vb, double rho0, V3& dir, double& tempo) const;
    int scoppia(const Colpo_& c, double t, Velivolo* b, Ambiente& a);
    int investe(const Colpo_& c, double resa, Velivolo& b, Ambiente& a);
    int in_pieno_(Colpo_& c, double dt, double t, Velivolo* b, Ambiente& a, bool& via);
    Colpo_ carica_(V3 bocca, V3 v, double tempo, double sbaglio, V3 atteso);
};

}  // namespace kots
