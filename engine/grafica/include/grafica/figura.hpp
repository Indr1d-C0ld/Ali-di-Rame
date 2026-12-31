#pragma once
// Figure a terra: mezzi, pezzi e uomini. Gli uomini nascono dallo scheletro, membro per membro, ogni volta che si disegnano: la posa è quella della fisica.

#include <memory>
#include <vector>

#include "grafica/modello.hpp"
#include "nucleo/sommergibile.hpp"
#include "nucleo/avieri.hpp"
#include "nucleo/mezzo.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/uomo.hpp"

namespace kots {

inline int ferite_viste = 2;          // quanto si vede delle ferite: 0 niente sangue, 1 il sangue sul panno, 2 anche gli arti perduti. Le conseguenze sono le stesse

enum class Stoffa : std::uint8_t {
    niente, sangue, barella,
    // uomini
    giubba, manica, calzoni, fasce, gambali, scarpa, mano, viso, collo, capelli, elmetto, cresta, berretto, visiera, casco_volo, occhiali, sciarpa, cuoio, zaino, coperta, borraccia, tascapane, fucile_legno, fucile_ferro, binocolo, spallina, cinghia,
    // mezzi
    vernice, ferro, ghisa, tela_cerata, assito, razza, gomma_piena, ottone, bronzo, acciaio, vetro_faro, cuffia, nucleo_radiatore, catena, cassa, sacco, pelle_sedile, legno_verniciato, targa, granata, spoletta, bossolo, centina, volantino, riservetta, foglia, piattaforma,
    // campi di volo
    telo_hangar, telo_manica, legno_grezzo, carta_catramata, latta,
    // bersagli
    seta, seta_pinna, vela, vimini, barca,
    // retrovie
    telo_tenda, rete_mimetica, terra_smossa, bruno_ferrovia,
    // sanità
    telo_corsia, muro_villa, muro_barchessa, tegole, pietra_bianca, bandiera, furgone,
    // chi rifornisce
    mantello, criniera, finimento, panno, volto,
    // l'autoblindo
    blindo, blindo_dentro, pneumatico, lamella, buio,
    // chi va su due ruote
    smalto, serbatoio, piume,
    // la stazione degli idrovolanti
    lamiera,
    // il sommergibile
    scafo, coperta_ferro
};

struct Soggetto {
    const Mezzo* mezzo = nullptr;
    const Uomo* uomo = nullptr;
    const Cosa* cosa = nullptr;
    const Pallone* pallone = nullptr;
    const Ponte* ponte = nullptr;
    const Nido* nido = nullptr;
    const Sommergibile* sub = nullptr;
};
struct Figura {
    V3 origine;                    // mondo
    double raggio = 2;
    std::vector<Vertice> can, pos; // disegno; posa: scarti da `origine`, assi del mondo
    std::vector<Triangolo> t;
    std::vector<Soggetto> chi;
    double pelo = -1e9;            // m sul mare: chi sta nell'acqua si vede da lì in su
    explicit Figura(V3 o) : origine(o) {}
};

struct ModelloMezzo {              // si costruisce una volta per tipo di mezzo
    Modello m;
    static ModelloMezzo costruisci(const Mezzo& k);
};

// Dettaglio: 0 da vicino, 1 a media distanza, 2 da lontano
int dettaglio(double pixel_alti);
void metti_uomo(Figura& f, const Uomo& u, int dett, bool testa = true);   // senza testa: per chi guarda coi suoi occhi
void metti_uomo(Figura& f, const Uomo&& u, int dett, bool testa = true) = delete;      // la figura ne tiene l'indirizzo: uno fatto al volo sparirebbe prima del disegno
void metti_mezzo(Figura& f, const Mezzo& k, const ModelloMezzo& m);
void metti_mezzo(Figura& f, const Mezzo&& k, const ModelloMezzo& m) = delete;
void metti_granata(Figura& f, const Mezzo& k, V3 p, V3 asse, bool bossolo);

// L'aviatore al suo posto, negli assi dell'aereo: mani alla barra e alla manetta, piedi alla pedaliera, testa dove guarda
Uomo aviatore(const Velivolo& v, V3 guarda_mondo, double tempo, int posto = 0);      // 3: il secondo pilota, che le mani le tiene pronte
Uomo osservatore(const Velivolo& v, double tempo, int posto = 1);     // chi sta all'arma sul cerchio: 1 l'osservatore (o l'uomo di prua), 2 il mitragliere di poppa

// Tutta la scena a terra: ombre, mezzi, uomini
class Pittore;
struct Parco {                     // i modelli già costruiti
    std::vector<ModelloMezzo> mezzi;
};
void prepara_terra(Pittore& p, const Scena& z);   // strade, crateri, terra battuta: prima di paesaggio()
void disegna_terra(Pittore& p, const Scena& z, Parco& q);
void disegna_terra(Pittore& p, const std::deque<Mezzo>& mezzi, const std::vector<Uomo>& uomini, const Suolo& suolo, double tempo, Parco& q);

// I campi di volo: hangar e tende stanno fermi, quindi si costruiscono una volta sola
struct Arredi {
    struct Pronta { std::unique_ptr<Figura> f; int fine = 0, bestie = 0; double rotta = 0, prua = 0, fase = 0, scarto = 0; bool paura = false; };
    std::vector<std::vector<Pronta>> pronte;
    std::vector<std::unique_ptr<Uomo>> soldati;           // i plotoni visti da vicino, un quadro alla volta
    std::vector<std::unique_ptr<Figura>> loro;
};
void metti_cosa(Figura& f, const Cosa& c, int fine, V3 vento, double tempo);
void metti_cosa(Figura& f, const Cosa&& c, int fine, V3 vento, double tempo) = delete;      // come per gli uomini: la figura ne tiene l'indirizzo
struct Chiazza;
std::vector<Chiazza> segni_in_vista(const std::vector<Cicatrice>& c, V3 occhio, double lontano, double fino = 1e18, const Crateri* linea = nullptr);   // buche, bruciature, macerie: le più grandi da qui
void prepara_campi(Pittore& p, const Scena& z);   // le T di teli: prima di paesaggio()
void prepara_campi(Pittore& p, const std::vector<Base>& basi);
void disegna_campi(Pittore& p, const Scena& z, Arredi& a);
void disegna_campi(Pittore& p, const std::vector<Base>& basi, V3 vento, double tempo, Arredi& a);
void prepara_retrovie(Pittore& p, const std::vector<Retrovia>& r);       // i sentieri e l'erba bruciata davanti alle bocche: prima di paesaggio()
void disegna_retrovie(Pittore& p, const std::vector<Retrovia>& r, double tempo, Arredi& a, const std::vector<Cosa>* lasciate = nullptr);
void disegna_avieri(Pittore& p, const Avieri& a, const Scena& z);   // i tacchi con le corde; gli uomini stanno nella scena

// I bersagli di una sortita (figura_guerra.cpp)
void prepara_bersagli(Pittore& p, const Scena& z);     // dopo prepara_terra(), prima di paesaggio()
void disegna_bersagli(Pittore& p, const Scena& z);     // palloni, passerelle, mitragliatrici, bombe che cadono
void disegna_bersagli(Pittore& p, const std::deque<Pallone>& palloni, const std::vector<Ponte>& ponti, const std::vector<Nido>& nidi, const Suolo& suolo, double tempo);
void disegna_pallone(Pittore& p, const Pallone& b, double suolo);
void disegna_stelle(Pittore& p, const Scena& z);      // i razzi da segnalazione
void disegna_razzi(Pittore& p, const std::vector<Razzo>& razzi, double tempo);
void disegna_lanci(Pittore& p, const std::vector<Lancio>& lanci, const std::vector<Manifestini>& fogli, const Suolo& suolo, double tempo);      // paracadute, ceste, manifestini
void prepara_teli(Pittore& p, const std::vector<Scena::Telo>& teli);         // i segnali di un informatore: prima di paesaggio()
void disegna_ponte(Pittore& p, const Ponte& b, double tempo);
void disegna_nido(Pittore& p, const Nido& n, double tempo);
void prepara_sommergibili(Pittore& p, const std::vector<Sommergibile>& s, double tempo);      // l'ombra nell'acqua, la schiuma, la nafta: prima di paesaggio()
void disegna_sommergibile(Pittore& p, const Sommergibile& s, double tempo);

}  // namespace kots
