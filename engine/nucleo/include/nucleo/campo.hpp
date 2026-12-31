#pragma once
// Il campo di volo, dal vero: hangar di tela, tende per aereo, baracche, manica a vento, fusti. Quello che si vede è quello contro cui si sbatte.
// La pianta di un campo è una sola, ripetibile: la leggono la fisica, le figure e il terreno visto dall'alto.

#include <bit>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/bestia.hpp"
#include "nucleo/meteo.hpp"
#include "nucleo/teatro.hpp"
#include "nucleo/urti.hpp"

namespace kots {

enum class Arredo : std::uint8_t { hangar, tenda, baracca, manica, telo, fusto, cassa, cavalletto, catasta, casa, rudere, campanile,
                                   conica, tendina, piazzola, fossa, rete, ricovero, mucchio, carro, vagone, locomotiva,
                                   corsia, villa, barchessa, autolettiga, pennone,
                                   traino, autocarro,
                                   filare, cucina, soma,
                                   plotone, ciclo,
                                   invaso };   // retrovie.hpp; i numeri finiscono nei file: si aggiunge in fondo
// Che pezzo c'è in piazzola
enum class Pezzo : std::uint8_t { c75_06, c75_11, c149_35, m5, h10_m14, h15_m14 };
struct PezzoDiLinea { const char* nome; double alzo, giunto, lunga; bool scudo, pesante; };   // alzo: rad, quello solito; giunto: m, gli orecchioni dal suolo; lunga: m, dagli orecchioni alla volata
const PezzoDiLinea& bocca_di(Pezzo p);
Pezzo pezzo_di(bool nostra, int quanti, std::uint32_t seme);      // lo stesso per tutta la batteria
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
    double paura = 0, scarto = 0;  // delle bestie: per quanti secondi ancora; quanto si sono buttate di lato, da 0 a 1
    double rinculo = 0;            // di un pezzo: 1 appena sparato, 0 tornato in batteria
    Pezzo pezzo = Pezzo::c75_06;
    bool lamiera = false;          // un hangar di lamiera ondulata e non di tela
    std::uint8_t croce = 0;        // porta la croce rossa: 1 italiana, 2 austro-ungarica
    V3 asse() const { return {std::cos(prua), std::sin(prua), 0}; }
    V3 fianco() const { return {-std::sin(prua), std::cos(prua), 0}; }
    V3 mondo(V3 l) const { return pos + asse() * l.x + fianco() * l.y + V3{0, 0, l.z}; }
    // --- un plotone: sedici uomini, in quattro file o sparsi. Le stesse posizioni per chi li disegna e per chi ci spara
    bool sparsi = false;
    std::uint16_t caduti = 0, via = 0, di_colpo = 0;      // di_colpo: presi in piedi, restano dov'erano nella fila
    static constexpr int FANTI = 16;                      // al più
    Sella sella = Sella::piedi;
    int quanti() const { return sella == Sella::moto ? 1 : sella == Sella::mitraglia ? 3 : FANTI; }
    bool in_sella(int i) const { return sella != Sella::piedi && !(caduti >> i & 1) && scarto < 0.15 && !(sella == Sella::mitraglia && i); }
    double pedali(int i) const { return 2 * PI * (fase / 4.6 + 0.37 * i); }      // rapporto fisso: un giro ogni quattro metri e mezzo [S]
    V3 in_strada(int i) const;     // il suo posto in marcia, anche se adesso è nel fosso: lì resta la bicicletta
    V3 fante(int i) const;         // l'i-esimo, negli assi della cosa
    bool steso(int i) const { return (caduti >> i & 1) || (scarto > 0.5 && !(sella == Sella::mitraglia && i)); }      // chi sta alla mitragliatrice non la lascia
    bool tira_dritto() const { return sella == Sella::moto && (seme >> 5 & 1); }      // un portaordini su due non si ferma: apre il gas [S]
    void cade(int i) { caduti = static_cast<std::uint16_t>(caduti | 1u << i); if (scarto < 0.5) di_colpo = static_cast<std::uint16_t>(di_colpo | 1u << i); rotta = 1 - a_piedi() / static_cast<double>(quanti()); }
    bool inchiodato() const { return (caduti & ~via) != 0 || std::popcount(caduti) > quanti() / 4; }      // ha i suoi per terra, o ne ha persi troppi: non riparte
    int a_piedi() const { return quanti() - std::popcount(caduti); }
    double raggio() const { return norma(semi) + 0.2; }
    V3 dove_spara() const { const PezzoDiLinea& b = bocca_di(pezzo); return asse() * std::cos(b.alzo) + V3{0, 0, std::sin(b.alzo)}; }
    V3 volata() const { const PezzoDiLinea& b = bocca_di(pezzo); return pos + V3{0, 0, b.giunto} + dove_spara() * b.lunga; }
    // --- dal mucchio ai singoli: chi è colpito da vicino diventa un uomo intero della scena (`via`: non si disegna più qui); le bestie ferite hanno un corpo loro
    std::vector<Bestia> ferite{};  // tante quante postazioni(), alla prima ferita
    std::vector<Posto_b> postazioni() const;
    void prepara_bestie();
    bool bestie() const { return tipo == Arredo::traino || tipo == Arredo::filare || tipo == Arredo::soma; }
};
std::vector<Scatola> pareti(const Cosa& c);      // contro che cosa si urta: un hangar è cavo e aperto davanti
bool vuoto(const Cosa& c);          // un fusto senza più benzina, ma pieno di vapori (incendi.cpp)
double facile_al_fuoco(Arredo a);
double tenuta(Arredo a);           // N: oltre, cede

struct Base {
    const Teatro::Campo* campo = nullptr;
    std::vector<Cosa> cose;
    double quota = 0;              // del prato, che è in piano
    int verso = 1;                 // +1: si decolla e si atterra lungo la prua del campo; −1: al contrario
    bool traverso = false;         // vento forte di fianco: il prato è largo, e si corre dritti contro il vento
    double sposta = 0;             // m di fianco: dopo un bombardamento la T si porta dove il prato è ancora sano
    double contro = 0;             // rad nel mondo, la corsa quando è di traverso
    static std::vector<Cosa> pianta(const Teatro::Campo& c);
    static Base apri(const Teatro::Campo& c);
    V3 mondo(double u, double v) const { return {campo->x + u * std::cos(campo->prua) - v * std::sin(campo->prua), campo->y + u * std::sin(campo->prua) + v * std::cos(campo->prua), quota}; }
    double u(V3 p) const { return (p.x - campo->x) * std::cos(campo->prua) + (p.y - campo->y) * std::sin(campo->prua); }
    double v(V3 p) const { return -(p.x - campo->x) * std::sin(campo->prua) + (p.y - campo->y) * std::cos(campo->prua); }
    double sporge(int v) const;   // m, di quanto la terra esce dal sentiero di chi arriva con quel verso
    double prua() const { return traverso ? contro : campo->prua + (verso > 0 ? 0.0 : PI); }          // della corsa
    void volta(const Meteo& m);                                     // contro vento
    V3 partenza() const;                                            // dove si mette in moto
    V3 aspetto(int i) const;                                        // dove gli avieri si fanno da parte
    V3 linea(int i) const;                                          // il posto dell'i-esimo aereo parcheggiato, davanti alle tende
    void cerca_il_sano(const class Crateri& buche);                 // sceglie la striscia con meno buche per chi atterra
    V3 t() const;                                                   // la T di teli bianchi
    std::vector<V3> fuochi() const;                                 // di notte: i bidoni accesi, una fila lungo la corsa e tre di traverso in fondo
    bool accesi = false;           // qualcuno dei loro è in volo, o sta per partire
};

}  // namespace kots
