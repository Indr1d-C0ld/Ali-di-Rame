#pragma once
// Il velivolo come albero di pezzi (docs/00_VISIONE.md §3). Lo stesso pezzo pesa, porta, resiste, si colpisce, si rompe e si disegna.
// Quando un giunto cede, il pezzo e ciò che regge diventano un altro Velivolo: stessa classe, altri pezzi attivi, stessa fisica.

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/casuale.hpp"
#include "nucleo/materia.hpp"
#include "nucleo/mate.hpp"
#include "nucleo/meteo.hpp"
#include "nucleo/razzi.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/suolo.hpp"

namespace kots {

enum class Tipo : std::uint8_t {
    fusoliera, motore, cofano, mozzo, pala, radiatore, serbatoio, serbatoio_olio, arma, munizioni,
    ala, alettone, montante, cabana, stabilizzatore, equilibratore, deriva, timone, pattino, gamba, asse, ruota, sedile, corpo, galleggiante
};
enum class Membro : std::uint8_t { nessuno, testa, collo, torace, addome, braccio, avambraccio, mano, coscia, gamba, piede };

// Il segno di un colpo nel pezzo, in coordinate locali −1…1: lo leggono la portanza e il disegno
enum class Segno : std::uint8_t { foro, strappo, scheggia, ammacco, striscio, bruciatura };   // strappo: largo, a brani; scheggia: legno sfibrato; ammacco: metallo che non è passato
struct Foro {
    float u = 0, v = 0, r = 0;   // r in metri
    float w = 0;                 // lungo l'asse z del pezzo
    bool sopra = true;
    Segno segno = Segno::foro;
    float lungo = 1;             // quante volte più lungo che largo: chi passa di traverso lascia un'asola
    float giro = 0;              // verso dell'asola nel piano u, v
};
// Un colpo appena arrivato, per chi disegna: che cosa schizza via, e da dove
struct Botta {
    enum class Che : std::uint8_t { tela, legno, metallo, olio, benzina, acqua, stoffa, sangue } che = Che::tela;
    double t = 0;
    int parte = -1;
    V3 p, dir;                   // assi di progetto; verso della corsa
    float forza = 1;
    std::uint32_t seme = 0;
    int di = -1;                 // il velivolo che ha sparato, se si sa
};

struct Giunto {
    V3 pos;                        // assi di progetto
    // Resistenze. Giunto qualsiasi: f forza (N), m momento (N·m).
    // Ala a due longheroni: m l'anteriore, t il posteriore (N·m). Ala monolongherone: m flessione, t torsione.
    double f = 1e9, m = 1e9, t = 1e9;
    double ra = 0.0, rb = 0.0;     // richieste di questo passo, nelle stesse unità
    std::array<double, 2> vivo{1.0, 0.0};   // longherone anteriore e posteriore (o l'attacco, il primo)
    bool due = false;              // due longheroni
    double uso = 0.0, picco = 0.0; // sollecitazione su resistenza: adesso e il massimo
    double vicino_ = 0.0;          // secondi passati oltre l'85 %
    std::array<double, 2> crepa{0.0, 0.0};   // ferita nel longherone: sotto carico si allarga
    double corsa_ = 0.0;           // quanto si è già allargata da quando l'abbiamo detto
};

struct Parte {
    std::string nome;
    Tipo tipo = Tipo::fusoliera;
    Membro membro = Membro::nessuno;
    int genitore = -1;
    int posto = 0;                 // di chi è questo corpo: 0 pilota, 1 osservatore, 2 mitragliere di poppa, 3 secondo pilota
    int gruppo = 0;                // di quale motore fa parte: 0 il primo (o nessuno), poi gli altri
    int lato = 0;                  // +1 sinistra, −1 destra
    int piano = 0;                 // ali: +1 superiore, −1 inferiore
    int capo = -1;                 // montanti: il pezzo d'ala a cui arriva la testa
    int tratto = 0;                // ali: 0 interno, poi verso fuori fino all'estremità; −1 piano centrale
    double porta = 1.0;            // ruote: che parte di mezzo aereo regge; una coppia su due, mezzo
    bool attiva = true;
    bool interna = false;          // dentro la fusoliera: niente aria, niente contatto
    bool rada = false;             // un traliccio: la scatola è quasi tutta vuota
    double massa = 0.0;
    V3 cg, semi;                   // scatola orientata
    V3 ax{1, 0, 0}, ay{0, 1, 0}, az{0, 0, 1};
    V3 cda;                        // area di resistenza per asse, m²
    Giunto giunto;
    double sano = 1.0;             // struttura del pezzo
    double tela = 1.0;             // rivestimento
    double velo = 0.0;             // m² di superficie che porta: la somma delle sue strisce
    double fuoco = 0.0, bruciato = 0.0;
    double unto = 0.0;             // olio addosso, 0–1: macchia, e brucia meglio
    double schiaccia = 2.0e4;      // N: oltre, il pezzo si schiaccia
    double corsa_schiacciata = 0.0;
    double pressione = 0.0, cede = 0.0;      // ali: N/m² che le centine stanno portando; quanto manca alla prossima che va (1: adesso)
    double svergola = 0.0;         // ali: rad d'incidenza guadagnati o persi per sempre in una richiamata troppo dura
    double solco = 0.0;            // m di terra che ha ceduto per sempre sotto questo pezzo: non lo rimanda su
    std::vector<Foro> fori;
    // lavoro di un passo
    V3 f, m;                       // forza e momento attorno all'origine di progetto
};

struct Striscia {
    int parte = -1;
    int piano = 0;                 // indice della superficie portante (per la deflessione indotta)
    V3 pos, c, n, s;               // quarto di corda, corda (avanti), normale, apertura
    double corda = 1.0, area = 1.0;
    double comando[3]{0, 0, 0};    // alettoni, equilibratore, timone: quanto l'incidenza segue la superficie mobile
    int mobile = -1;               // pezzo mobile: se manca, niente comando e meno area
    double quota_mobile = 0.0;     // parte dell'area che appartiene al pezzo mobile
    bool coda = false;
    double eps = 0.0;              // deflessione indotta, rad
    double cl = 0.0, alfa = 0.0, q = 0.0;
};

enum class Fune : std::uint8_t { volo, atterraggio, alettone, equilibratore, timone, benzina, olio, acqua };   // le ultime tre sono tubi
struct Cavo {
    std::string nome;
    Fune tipo = Fune::volo;
    int lato = 0, verso = 0;       // lato d'ala; verso del comando
    int trave = 0;                 // 0 anteriore, 1 posteriore
    int campata = 0;               // 0 interna, poi verso fuori
    int gruppo = 0;                // i tubi: di quale motore
    std::vector<V3> punti;
    std::vector<int> passa;        // pezzi da cui dipende
    bool integro = true, asta = false;      // asta: un tubo rigido, che un foro ammacca e di rado spezza
    double diametro = 0.004;
    double limite = 1e9, tiro = 0.0;
    double lento = 0.0;            // snervato: 0 teso come l'ha lasciato il montatore, 1 pende
};

struct Arma {
    int parte = -1, nastro = -1;
    std::string nome;
    int colpi = 0, pieni = 0;      // pieni: quanti ce ne stanno di regola, e allora la cassetta pesa pesa_piena
    double pesa_piena = 0;
    double cadenza = 500, v0 = 740, massa = 0.0113, attesa = 0.0, ritmo = 500, calore = 0.0;
    V3 bocca;
    bool sepolta = false, inceppata = false, rotta = false;   // rotta: il nastro è spezzato, non c'è maniglia che tenga
    bool si_libera() const { return inceppata && !sepolta && !rotta && storta <= 0.85 && colpi > 0; }   // la culatta è a portata di mano
    double cambio = 0;             // s per cambiare il tamburo, se chi pilota ci arriva ribaltando l'arma; zero: non è di quelle
    double ribaltata() const { const double fatto = cambio > 0 && !inceppata && mani > 0 ? 1 - mani / cambio : 0.0; return 0.62 * liscio(0.0, 0.16, fatto) * (1 - liscio(0.86, 1.0, fatto)); }      // rad, mentre lo si cambia
    bool si_cambia() const { return cambio > 0 && dentro <= 0 && colpi > 0 && !inceppata && !rotta; }
    bool serve() const { return colpi > 0 && (!inceppata || mobile || si_libera()); }
    double storta = 0.0;           // canna ammaccata: allarga la rosa
    std::vector<Munizione> cartucce;   // l'ordine delle cartucce, che si ripete
    double alzo = 0.0, giro = 0.0;     // rad: dove guarda la canna. Giro da prua, positivo a sinistra
    bool fuori_disco = false;          // non passa dall'elica: niente sincronizzatore
    double calibro = 0.0077, k = 0.0009, sbanda = 1;   // la pallottola: diametro, freno dell'aria, quanto si rovescia
    double giri_colpo = 0, giri_min = 0, giri_max = 1e9;   // il sincronizzatore: un colpo ogni tanti giri d'elica, e la fascia di giri in cui non sbaglia
    double gelo_da = -15, gelo_a = -40;                // °C: da dove il grasso si rapprende, fin dove l'arma si ferma
    double incrocio = 0;               // m: a che distanza due armi affiancate battono lo stesso punto; 0: parallele
    double in_fase(double giri_min_) const { return fuori_disco ? 1.0 : liscio(0.86 * giri_min, giri_min, giri_min_) * (1 - liscio(giri_max, 1.10 * giri_max, giri_min_)); }   // giri al minuto
    // --- quella dell'osservatore, sul cerchio
    bool mobile = false;
    int posto = 1;                     // di chi la porta: 1 osservatore, 2 mitragliere di poppa
    V3 perno;                          // il centro del cerchio
    std::vector<V3> perni;             // i sostegni di chi sta a prua: uno solo, e all'indietro non spara; due, e la sposta di peso dall'uno all'altro. Vuoto: gira tutto intorno
    int sostegno = 0;                  // su quale sta
    double porta = 0;                  // s che mancano a posarla sull'altro
    bool arriva(double g) const { return perni.empty() || (sostegno ? std::abs(std::remainder(g - 3.14159265358979, 6.28318530717959)) < 1.75 : std::abs(g) < 2.05); }      // rad da prua: fin dove si gira stando in piedi lì [S]
    double raggio = 0.44;              // m, del cerchio: poggia sull'orlo della fusoliera, larga 0,93, e chi tiene l'arma ci sta dentro [S]
    int caricatore = 0, dentro = 0;    // colpi per caricatore, e in quello innestato
    bool coperta = false;              // il grilletto è premuto, ma davanti alla bocca c'è un pezzo del proprio aereo
    double mani = 0.0;                 // s che mancano a finire di cambiare il caricatore o di liberare l'arma (anche quella del pilota)
    V3 asse() const { return {std::cos(alzo) * std::cos(giro), std::cos(alzo) * std::sin(giro), std::sin(alzo)}; }
    V3 culla() const { return perno + V3{std::cos(giro), std::sin(giro), 0} * raggio; }   // dove il cerchio la regge
};

// A bordo, accanto all'osservatore, per quando la mitragliatrice tace. Un colpo, l'otturatore, un altro colpo
struct Moschetto {
    static constexpr double CICLO = 1.8, RICARICA = 4.2;      // s [S]
    int posto = 1;
    bool nostro = true;                // Carcano 91 da sei, 6,5 mm; se no Mannlicher 95 da cinque, 8 mm [F]
    int colpi = 24, caricatore = 6, dentro = 6;
    double v0 = 600, massa = 0.0105, calibro = 0.0065, k = 0.0009, sbanda = 1;
    bool voluto = false;               // chi gioca lo preferisce, anche se la mitragliatrice potrebbe tornare a sparare
    bool coperta = false;
    double presa = 0;                  // 0 al suo posto, 1 alla spalla
    double attesa = 0, mani = 0;       // s che mancano a richiudere l'otturatore, e a infilare un altro caricatore
    double giro = PI, alzo = 0.2;
    int scansa = 1;                    // da che parte ha spinto la mitragliatrice
    V3 perno;                          // il centro del cerchio: lui sta lì dentro
    // 0 mira, 1 col viso staccato dal calcio, per far posto alla mano che lavora
    double stacca() const { const double c = attesa > 0 ? 1 - attesa / CICLO : 1.0, r = mani > 0 ? 1 - mani / RICARICA : 1.0; return mani > 0 ? liscio(0.0, 0.10, r) * (1 - liscio(0.90, 1.0, r)) : liscio(0.10, 0.30, c) * (1 - liscio(0.74, 0.97, c)); }
    bool pronto() const { return presa >= 1 && attesa <= 0 && mani <= 0 && dentro > 0; }
    V3 asse() const { return {std::cos(alzo) * std::cos(giro), std::cos(alzo) * std::sin(giro), std::sin(alzo)}; }
    V3 occhio() const { return perno + V3{-0.10 * std::cos(giro), -0.10 * std::sin(giro), 0.40}; }     // chi lo imbraccia sta ritto nel cerchio
    V3 bocca() const { return occhio() + asse() * 0.80 + V3{std::sin(alzo) * std::cos(giro), std::sin(alzo) * std::sin(giro), -std::cos(alzo)} * 0.034; }
};

struct Motore {
    bool rotativo = false;
    std::vector<bool> cilindri;
    std::vector<double> salute;    // compressione di ogni cilindro, 0–1: una canna ammaccata perde colpi, poi tace
    double giri = 0.0;             // rad/s, positivo: destrorso visto dal pilota
    double inerzia = 6.0, coppia0 = 0.0, giri0 = 130.0;
    double raggio_elica = 1.25;
    double stallo = 0.0;           // spinta che manca a pale stallate, da fermo
    double ct0 = 0.18, cp0 = 0.12, j0 = 1.2;   // elica: spinta e potenza da fermo, avanzamento a spinta nulla
    double velocita_indotta = 0.0, spinta = 0.0, coppia_elica = 0.0, coppia_motore = 0.0;
    double riduzione = 1, verso = 1;          // giri d'elica per giro d'albero; −1: l'elica gira al contrario, vista dal pilota
    double riduttore = 1;          // gli ingranaggi: 1 sani, sotto si stanno mangiando
    bool scollegato = false;       // andati: l'albero e l'elica girano ognuno per sé
    double giri_elica() const { return giri * riduzione; }      // rad/s, senza segno
    double calore = 0.35;          // 1 = grippaggio
    double olio_kg = 0.0, acqua_kg = 0.0, acqua0 = 0.0;
    double perdita_olio = 0.0, perdita_acqua = 0.0;   // kg/s
    bool carburatore = true, grippato = false, contatto = true;
    std::array<bool, 2> magneti{true, true};
    double sbilancio = 0.0;        // N, forza rotante
    double fumo = 0.0;
    int vivi() const;
    double resa() const;           // quanto spingono, tutti insieme, 0–1
    // lubrificazione. In linea: olio in giro, con la pressione. Rotativo: olio di ricino a perdere, spinto da una pompa che si vede battere nel pulsatore
    double olio0 = 0.0, olio_p0 = 1.5, olio_p = 1.5;   // kg, atm
    double usura = 0.0;            // bronzine e biella: 0 nuove, 1 sfondano
    bool biella = false;           // è già uscita dal carter
    double batte = 0.0;            // colpi in testa e giochi: si sente nella cellula, 0–1
    double mancanza = 0.0;         // il carburatore resta a secco: 0–1
    double acqua_t = 60.0;         // °C
    double vapore = 0.0;           // kg/s d'acqua che bolle via
    double pompa_fase = 0.0;       // il battito del pulsatore
    double accende = 0.0;          // s: i primi scoppi, sotto i giri a cui gira da sé
    int lanci = 0;                 // quante volte l'hanno lanciato
};

// Dove sta un motore e che cosa gli appartiene
struct Alloggio {
    std::string nome;              // «sinistro»; vuoto se è l'unico
    V3 dove, elica;                // il centro del motore, e quello dell'elica
    bool spinge = false;           // elica dietro
    int numero = 0;                // 0 il primo, poi gli altri: è l'indice delle leve in Comandi
    int olio = -1, radiatore = -1; // i suoi pezzi
};
// Un motore oltre al primo, con la sua elica e il suo olio. Le leggi sono scritte per il motore che sta in Velivolo::motore: a turno ci passano tutti
struct Gruppo {
    Motore motore;
    Alloggio sede;
    int parte = -1, mozzo = -1;
    std::array<int, 2> pala{-1, -1};
    double fase = 0.0;
    std::vector<std::pair<double, double>> buchi_olio;
    double olio_addosso = 0.0, olio_perso = 0.0;
    bool contrario = false;        // la sua elica gira all'incontrario
};

struct Serbatoio {
    int parte = -1;
    double kg = 0.0, capienza = 0.0;
    std::vector<std::pair<double, double>> buchi;   // altezza relativa 0–1, area m²
    double perdita = 0.0;          // kg/s adesso
    double sfiato = 0.0;           // m² di fori sopra il livello: di lì scappa la pressione
    bool pressione = false;        // manda la benzina con l'aria compressa; falso: a caduta
    double aria = 0.20;            // atm sopra quella di fuori
    // --- il vuoto sopra la benzina, e il metallo nel fuoco (serbatoi.cpp)
    double gradi = -300;           // °C della benzina; −300: ancora da misurare
    double vapore = 0;             // parte di volume che è vapore di benzina: brucia solo fra 0,013 e 0,071
    double cotto = 0, regge = 0;   // quanto le saldature hanno patito; a quanto cedono (0: ancora da tirare)
    bool aperto = false;           // le saldature hanno ceduto
    double superficie = 0.9;       // m²
    bool manda() const { return kg > 0.05 && (!pressione || aria > 0.055); }
};
// Ciò che si mette fra gli occhi del pilota e il mondo
struct Sporco {
    double vetro_olio = 0, vetro_acqua = 0;       // sul parabrezza, 0–1
    double lenti_olio = 0, lenti_acqua = 0;       // sugli occhiali
    double viso = 0;                              // olio in faccia e sul casco
    double pulisce = 0;                           // secondi che mancano al gesto col guanto
    int gesti = 0;
    double guanto = 0;                            // il guanto stesso si unge: ogni volta pulisce meno
};

// Una ferita, com'è: da dove entra a dove si ferma, e che cosa ha trovato. La leggono il disegno, i raggi X e il rapporto
struct Lesione {
    Membro membro = Membro::nessuno;
    int lato = 0;
    V3 da, a;                      // m, assi del membro (anatomia.hpp); il lato destro è specchiato
    float r = 0.004f, ceduta = 0;  // mezzo foro, m; J
    std::uint64_t presi = 0;       // organi, per indice
    Munizione tipo = Munizione::ordinaria;
    bool passa = false, striscio = false;
    double quando = 0;
    float flusso = 0, versati = 0;     // l/s a ferita aperta; litri usciti di qui (sangue.hpp)
    bool legata = false, moncone = false;
};

// La strada di un colpo dentro un bersaglio, pezzo per pezzo: la legge la sezione a raggi X
struct Attraversato {
    int parte = -1;                // pezzo dell'aereo o del mezzo; −1: aria
    V3 da, a;                      // assi di progetto; per un uomo, dal suo centro nel mondo
    float J = 0;                   // ceduti lì
    Sorte sorte = Sorte::passa;
    bool scheggia = false;         // non il colpo: un pezzo di metallo che ha staccato
};

struct Pilota {
    bool presente = true;
    double sangue = 5.0, pieno = 5.0;   // litri; quanti ne ha da sano
    double emorragia = 0.0;        // litri/s
    double coscienza = 1.0;        // 0: svenuto
    double dolore = 0.0;
    double ustioni = 0.0;          // 0–1
    double ossigeno = 1.0;
    bool vivo = true;
    std::string causa;
    double urto = 0.0, urto_max = 0.0;   // g sentiti
    double tempra = 0.0;           // quanto regge un urto rispetto alla media; 0: ancora da tirare
    double fatica = 0.0;           // secondi di accelerazione alta accumulati
    // --- dentro (anatomia.cpp)
    double pompa = 1.0;            // il cuore
    std::array<double, 2> polmone{1, 1};
    double trachea = 1.0, timpani = 1.0;
    std::array<double, 2> occhio{1, 1};
    double svenuto = 0.0;          // secondi in cui non può riaversi
    bool paralisi = false, ventre = false;     // le gambe non rispondono; bucato l'intestino: non uccide oggi
    std::uint32_t persi = 0;       // arti che non ci sono più: perduto()
    std::vector<Lesione> lesioni;
    double orologio = 0;           // da quanto vive: data le ferite
    double colato = 0, nel_vento = 1, colato_t = 0;      // litri usciti dall'abitacolo sulla fiancata; quanto li tirava il vento, 0–1; Velivolo::tempo dell'ultima goccia
    double premuta = 0;            // da quanti secondi qualcuno preme o fascia
    void annota(Lesione l) { if (lesioni.size() < 24) l.quando = orologio, lesioni.push_back(l); }
    double respiro() const { return trachea * (0.15 + 0.425 * (polmone[0] + polmone[1])); }     // quanta aria passa, 0–1
    double polso() const;          // battiti al minuto: sale col sangue che manca, poi crolla
    double forza_braccia() const;
    double forza_gamba(int lato) const;
    std::array<double, 2> braccio{1, 1}, mano{1, 1}, gamba{1, 1}, piede{1, 1};   // 0 sinistra, 1 destra
};

// Una ferita: J joule ceduti in un membro. Rende la causa se uccide, altrimenti nullptr. Le regole sono le stesse per chi vola e per chi sta a terra
const char* ferisci(Pilota& u, Membro m, int lato, double J, Casuale& c);
const char* gravita(double J);
const char* gravita(double J, const Pilota& u);      // conta anche quanto sangue perde l'ultima ferita: una scheggia lenta nell'aorta non è «leggera»
// Sangue e coscienza in un passo. `aiuto`: quanto si coagula in fretta (1 da solo, di più se qualcuno fascia). Vero se in questo passo perde i sensi
enum class Esito_f : std::uint8_t { niente, sviene, muore };
Esito_f dissangua(Pilota& u, double dt, double meta, double aiuto = 1.0);

struct Comandi {
    double rollio = 0.0;       // −1…1, positivo: ala destra giù
    double beccheggio = 0.0;   // positivo: tirare
    double imbardata = 0.0;    // positivo: muso a destra
    double manetta = 0.0;
    bool contatto = true, benzina = true, fuoco = false;
    int rubinetto = 0;         // quale serbatoio manda
    bool pompa = false;        // la pompa a mano: ridà pressione, e tiene occupata una mano
    double persiana = 1.0;     // radiatore: 1 aperto
    bool pulisci = false;      // passa il guanto sugli occhiali
    bool da_se = true;         // il pilota bada da sé a pompa, rubinetto e occhiali
    // --- l'osservatore
    bool fuoco_dietro = false;
    V3 mira{-1, 0, 0.15};      // dove vuole la canna, assi del corpo
    // --- il mitragliere di poppa, dove c'è
    bool fuoco_poppa = false;
    V3 mira_poppa{-1, 0, 0.15};
    // --- i motori, uno per uno: quanto della manetta comune, e chi ha il contatto tolto
    std::array<double, 3> gas{1, 1, 1};
    std::array<bool, 3> escluso{false, false, false};
    bool bombe = false;        // tira la leva: ne cade una
};

// I segni fra aerei, senza radio: le ali, il braccio, la mano (docs/ricerca/48 §6). Chi li fa li fa davvero: con gli alettoni, o staccando la sinistra dal gas
enum class Gesto : std::uint8_t { nessuno, ali, braccio, indica, pugno, saluto, motore, alto, resa };
const char* nome_di(Gesto g);
struct Segno_ {
    Gesto che = Gesto::nessuno;
    double da = -1e9, dura = 0;        // nel tempo dell'aereo
    V3 dove{1, 0, 0};                  // nel mondo: dove si indica
    bool in_corso(double adesso) const { return che != Gesto::nessuno && adesso >= da && adesso < da + dura; }
};

struct Evento {
    double t = 0.0;
    int soggetto = 0;              // numero del velivolo o del rottame
    std::string testo;
    enum class Peso : std::uint8_t { nota, danno, grave, fine } peso = Peso::nota;
};
struct Cronaca {
    double t = 0.0;
    std::vector<Evento> eventi;
    void scrivi(int chi, std::string s, Evento::Peso p = Evento::Peso::danno) { eventi.push_back({t, chi, std::move(s), p}); }
    bool contiene(const std::string& s) const;
    int conta(const std::string& s) const;
};

struct Spinta {                    // una forza da fuori: un urto, un aviere che tiene la coda. Assi del corpo, punto di progetto
    int parte = 0;
    V3 f, p;
    double dura = 0;               // s: zero, un passo solo
};
struct Colpo {
    V3 p, v;                       // mondo
    double massa = 0.0113, calibro = 0.0077;
    Munizione tipo = Munizione::ordinaria;
    double eta = 0;                // s di volo: la composizione si consuma
    double k = 0.0009;             // 1/m al livello del mare: quanta velocità lascia nell'aria ogni metro (dv/dx = −k·v)
    double sbanda = 1;             // quanto facilmente si rovescia nel molle: la Mk VII ha la punta leggera, le tonde da 6,5 e 8 mm quasi no [R9, R41]
    static constexpr int MOSCHETTO = -2;
    int arma = -1;                 // quale dell'aereo che lo ha sparato
};
// Quanto l'aria è più rada che al suolo (atmosfera tipo, entro un centesimo fino a seimila metri)
inline double aria_rada(double h) { return 1 - h * (9.61e-5 - 3.4e-9 * h); }
// Una scheggia è informe e si ferma presto: un grammo in trentaquattro metri perde due terzi della velocità, dieci grammi in settantatré [C]
inline double frena_scheggia(double massa) { return 1 / (340 * std::cbrt(massa)); }

struct Ambiente {
    const Suolo* suolo = nullptr;
    V3 vento;
    Casuale* caso = nullptr;
    Cronaca* cronaca = nullptr;
    const Meteo* meteo = nullptr;  // assente: aria tipo, asciutto, sereno
    int tira = -1;                 // di chi è il colpo che si sta seguendo
};

class Velivolo {
public:
    static Velivolo costruisci(const Scheda& s, std::uint64_t seme = 1);

    // --- stato ---
    int numero = 0;
    int origine = 0;               // un rottame: il numero del velivolo da cui viene
    bool rottame = false;
    double in_luce = 0;            // s: quanto resta visibile a tutti dopo che un proiettore l'ha toccato
    bool lontano = false;          // se n'è andato: non è più nella scena, ma il suo posto resta
    V3 pos, vel;                   // baricentro, mondo
    Quat q;
    V3 w;                          // velocità angolare, assi corpo
    Comandi comandi;               // richiesti
    double alettoni = 0, equilibratore = 0, timone = 0;   // ottenuti, −1…1
    std::vector<Parte> parti;
    double persiana = 1;           // davanti al radiatore, dove ci sono: 0 chiuse, 1 aperte
    bool persiana_a_mano = false;  // le tiene chi gioca; se no ci bada il pilota
    bool silenziato = false;       // il Voisin: lo scarico passa dal silenziatore. Lo inserisce una maniglia, a mano di chi gioca o del pilota
    bool silenziatore_a_mano = false, silenziatore_sfondato = false;
    double silenziatore_caldo = 0; // 0 freddo, 1 si sfonda; da un terzo in su, di notte, si vede rosso
    double manettino = 1;             // la leva fine della benzina, dove c'è: 1 tutta aperta, come si parte
    bool manettino_a_mano = false;      // idem: la tiene chi gioca
    bool nastri = false;               // sventolano ai montanti di chi comanda la pattuglia
    Segno_ cenno;                      // il segno che si sta facendo
    double manettino_giusto() const { return 0.10 + 0.52 * densita_; }      // quanta ne vuole il motore dov'è: meno aria, meno benzina [S]
    double miscela() const;        // quanto rende con quella che ha: 1 è giusta
    bool via_il_serbatoio = false; // ha tirato la maniglia che lo sgancia
    std::vector<Striscia> strisce;
    std::vector<Cavo> cavi;
    std::vector<Arma> armi;
    std::vector<Moschetto> moschetti;  // uno per ogni posto con l'arma mobile
    int tirati_col_moschetto = 0;
    Moschetto* moschetto(int posto);
    const Moschetto* imbracciato(int posto) const;     // nullptr: non ce l'ha in mano
    void porta_moschetti();
    void maneggia(Moschetto& q, double dt, Ambiente& a, std::vector<Colpo>& via);
    std::vector<Serbatoio> serbatoi;
    Motore motore;                 // sui plurimotori, il primo
    Alloggio sede;
    std::vector<Gruppo> altri;     // gli altri motori
    Pilota pilota, osservatore;    // l'osservatore c'è solo sui biposto
    std::array<Pilota, 2> seguito = senza_nessuno();     // il mitragliere di poppa e il secondo pilota, sui grandi
    static std::array<Pilota, 2> senza_nessuno() { std::array<Pilota, 2> r; r[0].presente = r[1].presente = false; return r; }
    static constexpr int POSTI = 4;
    Pilota& uomo(int posto) { return posto == 0 ? pilota : posto == 1 ? osservatore : seguito[static_cast<std::size_t>(posto - 2)]; }
    const Pilota& uomo(int posto) const { return const_cast<Velivolo*>(this)->uomo(posto); }
    static const char* nome_uomo(int posto) { static constexpr const char* N[]{"il pilota", "l'osservatore", "il mitragliere", "il secondo pilota"}; return N[posto]; }
    bool in_se(int posto) const { const Pilota& u = uomo(posto); return !rottame && u.presente && u.vivo && u.coscienza > (posto == 1 || posto == 2 ? 0.30 : 0.25); }
    int chi_guida() const { return in_se(0) || !in_se(3) ? 0 : 3; }      // se il primo non ce la fa, prende il volante il secondo
    double braccia() const { const double a = in_se(0) || !in_se(3) ? pilota.forza_braccia() : 0.0; return in_se(3) ? std::min(1.6, std::max(a, seguito[1].forza_braccia()) + 0.6 * std::min(a, seguito[1].forza_braccia())) : a; }
    double piede(int lato) const { const double a = in_se(0) || !in_se(3) ? pilota.forza_gamba(lato) : 0.0; return in_se(3) ? std::max(a, seguito[1].forza_gamba(lato)) : a; }
    bool mai_inceppa = false, nastri_senza_fine = false;      // gli sconti di chi impara (nucleo/grado.hpp): solo sull'aereo di chi gioca
    double carico = 1.0;           // g sull'asse z del corpo
    double alfa = 0, beta = 0, velocita = 0;   // rad, rad, m/s rispetto all'aria
    double tempo = 0.0;
    double cda_scala = 1.0;
    bool a_terra = false, fermo = false;
    double fumo_benzina = 0.0;     // kg/s di benzina persa, per la scia
    Sporco sporco;
    std::string pittura;           // il segno di chi lo vola (grafica/src/insegne.cpp); vuoto: la livrea com'è. La fisica non lo sa
    double bagnato = 0.0;          // pioggia nella tela, 0–1
    Raffica raffica;
    bool in_nube() const { return nube_; }
    double salita_aria() const { return sale_.z; }   // m/s: la bolla in cui si sta
    double trema = 0.0;            // sbattimento dell'ala bassa a un longherone, 0–1
    double trema_fase = 0.0;
    std::vector<Botta> botte;      // in ordine di tempo
    std::vector<std::pair<double, double>> buchi_olio;   // come per la benzina: altezza, area
    int sparati = 0;
    int bombe = 0;                 // ancora appese
    bool faretti = false;          // le due luci sotto l'ala, per atterrare di notte
    std::array<int, 2> ala_faretto{-1, -1};      // il pannello che le porta: se ne va lui, se ne va la luce. Sinistra, destra
    bool acceso_faretto(int k) const { const int p = ala_faretto[static_cast<std::size_t>(k)]; return faretti && !rottame && p >= 0 && parti[static_cast<std::size_t>(p)].attiva && parti[static_cast<std::size_t>(p)].sano > 0.25; }
    double bagliore() const;       // 0–1: quanto si vede di notte la fiamma degli scarichi
    bool leva_ = false;
    // --- i razzi contro i palloni, nei tubi legati ai montanti (razzi.cpp)
    static constexpr int RAZZI_MASSIMI = 8;
    static constexpr float SPENTA = -1, VIA = -2;                        // miccia: s che mancano; spenta; partito
    static constexpr double RAZZI_ALZO = 0.035;                          // rad: i tubi guardano un filo in su, per la caduta [S]
    int razzi = 0;                 // quanti se ne sono montati
    int razzi_tirati = 0;
    std::array<float, 8> miccia{-1, -1, -1, -1, -1, -1, -1, -1};
    double vampate = 0;            // s passati nella fiammata di un pallone: addosso restano i brandelli
    int razzi_su() const;          // quelli ancora nei tubi
    bool c_e_il_tubo(int k) const;
    V3 tubo(int k) const;          // la bocca del tubo, assi di progetto
    V3 asse_razzo() const;
    int montante_del(int k) const;
    void arma_razzi(int quanti);   // dopo costruisci()
    void disarma_razzi();
    void lancia_razzi(double dt, Ambiente& a, std::vector<Razzo>& via);
    bool infilza(V3 da, V3 a_, double massa, double velocita_, double arde, Ambiente& am);
    void nella_vampa(double quanto, double dt, Ambiente& a);
    double vampata = 0.0;                                     // kg di benzina bruciati tutti insieme: in un urto, o quando un serbatoio cede nel fuoco
    V3 dove_vampa{};
    int scoppi = 0;                // serbatoi scoppiati, in volo o a terra
    double covata = -1;            // s che mancano perché la benzina versata nell'urto trovi il caldo; negativo: non succede
    double lavoro_terra = 0.0, scavo = 0.0;                   // J spesi finora nella terra: tutti, e quelli di un colpo secco
    V3 dove_terra;
    Terreno toccato = Terreno::prato;
    // --- sull'acqua (acqua.cpp)
    struct Acqua {
        bool scafo = false, spezzato = false, affonda = false;      // scafo: la carena è in acqua, adesso; spezzato: si è aperta in un colpo e non galleggia più come una barca
        double plana = 0;              // 0–1: quanto del peso lo regge la velocità, e non il galleggiamento
        double pesca = 0;              // m di chiglia sotto il pelo, al redan
        double dentro = 0;             // kg d'acqua nello scafo
        double falla = 0;              // m² di commessure aperte
        double colpo = 0;              // g del colpo più forte preso dalla carena, da quando ha toccato
        std::array<double, 2> ala{};   // m sotto il pelo dei due galleggianti, sinistro e destro
        double velo = 0;               // 0–1: quanta acqua alza
        double pelo = -1e9;            // m sul mare: dove sta l'acqua, l'ultima volta che ci si è stati sopra bassi; sotto non si vede niente
    } mare;
    bool sull_acqua() const { return mare.scafo && !mare.spezzato && !mare.affonda; }      // galleggia come deve
    double onda(double x, double y) const;      // m sopra il pelo medio, adesso
    double vento_sul_mare = 0;     // m/s: fa le onde
    std::array<bool, 13> quadro_rotto{};                     // strumenti spaccati: 0 benzina, 1 giri, 2 quota, 3 ora, 4 pressione, 5 olio, 6 acqua; sul trimotore anche 7-8 giri, 9-10 olio, 11-12 acqua del sinistro e del destro
    std::vector<std::pair<double, double>> fori_quadro;      // y, z dei fori nella tavola
    double olio_addosso = 0.0;     // kg finiti sulla cellula: dove, lo dice bagna_d_olio()
    double bagna_d_olio(V3 P) const;   // 0–1 in un punto, assi di progetto: continuo da un pezzo all'altro
    double olio_perso = 0.0;       // kg/s che escono adesso, dappertutto

    void passo(double dt, Ambiente& a, std::vector<Velivolo>& nuovi);
    std::vector<Spinta> spinte;    // valgono per il passo che viene, o finché durano
    bool tacchi = false;           // i cunei davanti alle ruote; un idrovolante è alla gavitella
    bool lancia_elica(Ambiente& a, int quale = 0);              // a mano, da terra. Vero: ha preso
    void piega_elica(double angolo, double dt, int quale = 0); // a motore fermo, la porta a mano verso un angolo
    void spegni_e_raffredda() { per_ogni_motore([&] { motore.giri = 0, motore.calore = 0.05; }), comandi.contatto = false, comandi.manetta = 0; }   // com'è un aereo appena uscito dall'hangar
    // --- i motori, uno alla volta: dentro f il motore in questione è `motore`, coi suoi indici, la sua fase e il suo olio
    template <class F>
    void per_ogni_motore(F f) {
        f();
        for (auto& g : altri) scambia(g), f(), scambia(g);
    }
    void scambia(Gruppo& g) {
        std::swap(motore, g.motore), std::swap(sede, g.sede), std::swap(id.motore, g.parte), std::swap(id.mozzo, g.mozzo), std::swap(id.pala, g.pala), std::swap(fase_, g.fase);
        std::swap(buchi_olio, g.buchi_olio), std::swap(olio_addosso, g.olio_addosso), std::swap(olio_perso, g.olio_perso);
    }
    int quanti_motori() const { return 1 + static_cast<int>(altri.size()); }
    const Motore& motore_n(int n) const { return n <= 0 ? motore : altri[static_cast<std::size_t>(n - 1)].motore; }
    Motore& motore_n(int n) { return n <= 0 ? motore : altri[static_cast<std::size_t>(n - 1)].motore; }
    const Alloggio& sede_n(int n) const { return n <= 0 ? sede : altri[static_cast<std::size_t>(n - 1)].sede; }
    int parte_motore(int n) const { return n <= 0 ? id.motore : altri[static_cast<std::size_t>(n - 1)].parte; }
    int mozzo_n(int n) const { return n <= 0 ? id.mozzo : altri[static_cast<std::size_t>(n - 1)].mozzo; }
    const std::array<int, 2>& pale_n(int n) const { return n <= 0 ? id.pala : altri[static_cast<std::size_t>(n - 1)].pala; }
    double fase_n(int n) const { return n <= 0 ? fase_ : altri[static_cast<std::size_t>(n - 1)].fase; }
    bool motore_andato(int n, double almeno = 0.25) const;     // non tira e non tirerà più: grippato, staccato, sfondato, senza benzina
    int motori_buoni() const { int k = 0; for (int n = 0; n < quanti_motori(); ++n) k += !motore_andato(n); return k; }
    bool gira_qualcosa(double oltre) const { for (int n = 0; n < quanti_motori(); ++n) if (motore_n(n).giri >= oltre) return true; return false; }
    bool senza_motore() const { return motori_buoni() == 0; }
    bool spento(bool conta_giri) const {      // nessun motore tira più: è ora di cercare un campo
        for (int n = 0; n < quanti_motori(); ++n) if (!(motore_andato(n) || (conta_giri && motore_n(n).giri < 0.15 * motore_n(n).giri0))) return false;
        return true;
    }
    void senza_equipaggio() { for (int k = 0; k < POSTI; ++k) uomo(k).presente = false; }
    double sulle_ruote() const { return scheda_->idro() ? cg_.z - scheda_->scafo.z_linea : scheda_->larga() ? 0.09 - scheda_->carrello.z_asse + scheda_->carrello.raggio_ruota : 1.7; }      // quanto sta alto il baricentro quando le ruote toccano
    double malanno(double usa, double cala, double acqua) const;   // quanto stanno male i motori, in media: usura, compressione persa, acqua che se ne va
    bool perde_acqua(double oltre) const { for (int n = 0; n < quanti_motori(); ++n) if (motore_n(n).perdita_acqua > oltre) return true; return false; }
    bool perde_olio(double oltre) const { for (int n = 0; n < quanti_motori(); ++n) if (motore_n(n).perdita_olio > oltre) return true; return false; }
    bool in_piedi = false;         // il mitragliere di prua: gli si chiede di stare all'arma. Se no siede sul fondo, e chi guida vede davanti
    double ritto = 1;              // 0 seduto, 1 in piedi; sugli altri aerei non cambia
    void alza_prua(double quanto);
    bool preme(const Arma& m) const { return m.posto == 2 ? comandi.fuoco_poppa : comandi.fuoco_dietro; }      // chi sta a quell'arma tiene il dito sul grilletto
    double batte() const { double k = motore.batte; for (const auto& g : altri) k = std::max(k, g.motore.batte); return k; }      // i colpi che si sentono nella cellula
    double olio_che_esce() const { double k = olio_perso; for (const auto& g : altri) k += g.olio_perso; return k; }
    void sveglia() { fermo = false, asciutto_ = 0; }
    void cede(int parte, double corsa, double spesso, Ambiente& a);   // il pezzo si accartoccia di `corsa` metri

    // --- colpi ---
    struct Esito {
        int parti = 0;
        double energia_ceduta = 0;
        bool legno = false;
        bool esce = false;         // il proiettile prosegue
        V3 p, v;                   // da dove e come, mondo
        int rimbalzi = 0;
    };
    Esito colpisci(const Colpo& c, double corsa, Ambiente& a);
    void pressione(V3 centro_mondo, double kg_esplosivo, Ambiente& a);   // l'onda di uno scoppio vicino
    std::vector<Colpo> spara(double dt, Ambiente& a);
    struct Bomba { V3 p, v; double kg = 0; Ordigno che = Ordigno::schegge; double esplosivo = 0.18; };
    bool sgancia(Bomba& b, Ambiente& a);                       // vero: una è partita
    bool copre(V3 da, V3 verso, double gioco = 0.10, int posto = 1) const;    // un pezzo nostro sta sulla linea di tiro (assi di progetto) di chi sta a quel posto
    void brandeggia(Arma& m, double dt, Ambiente& a);          // chi la porta la mette dove vuole, con le braccia che ha

    // --- interrogazioni ---
    double massa() const { return massa_; }
    V3 baricentro() const { return cg_; }
    const Inerzia& inerzia() const { return in_; }
    V3 in_mondo(V3 progetto) const { return pos + q.ruota(progetto - cg_); }
    V3 in_progetto(V3 mondo) const { return q.inversa(mondo - pos) + cg_; }
    V3 velocita_punto(V3 progetto) const { return vel + q.ruota(vett(w, progetto - cg_)); }
    int trova(const std::string& nome) const;   // −1 se non c'è; lancia mai
    bool c_e(const std::string& nome) const;
    int radice() const;
    int pezzi_attivi() const;
    double avviso_ = -10;          // quando si sono sentite le centine l'ultima volta
    double svergolata() const {    // rad: quanto le due ali non sono più uguali
        double a = 0, n = 0, b = 0, m = 0;
        for (const auto& p : parti) if (p.tipo == Tipo::ala && p.lato != 0) (p.lato > 0 ? a : b) += p.svergola * p.velo, (p.lato > 0 ? n : m) += p.velo;
        return a / std::max(0.1, n) - b / std::max(0.1, m);
    }
    double giri_minuto() const { return motore.giri * 60 / (2 * PI); }
    bool in_fase() const;          // c'è almeno un'arma del pilota che può sparare senza forare l'elica
    double raggio() const { return raggio_; }
    double vista() const;          // 0–1: quanto vede chi pilota, fra olio, acqua e sangue perso
    double regge() const;          // 1 ali sane … 0,3 tenute su dalla fortuna: tiranti di volo e longheroni, come li giudica chi sta a bordo guardando i fili
    bool comandabile() const { return in_se(0) || in_se(3); }
    bool c_e_osservatore() const { return in_se(1); }
    double benzina() const;
    double fuoco_massimo() const;
    const Scheda& scheda() const { return *scheda_; }

    // Indici rapidi: [lato 0 sinistra, 1 destra][tratto o trave]
    struct Indici {
        std::array<std::array<int, 4>, 2> sup{}, inf{};                // il quarto pannello c'è solo con tre campate: altrimenti −1
        std::array<std::array<int, 2>, 2> cabana{};
        std::array<std::array<std::array<int, 2>, 3>, 2> montante{};   // [lato][campata][trave]
        std::array<std::array<int, 2>, 2> puntone{{{-1, -1}, {-1, -1}}};       // le gambe esterne dei montanti a V [lato][trave]; -1: non ne ha
        int centro = -1, fus = -1, abitacolo = -1, motore = -1, mozzo = -1, asse = -1, torace = -1, torace2 = -1;
        std::array<int, 2> pala{-1, -1}, gamba{-1, -1}, ruota{-1, -1}, galleggiante{-1, -1};
        std::array<int, 4> toraci{-1, -1, -1, -1};                     // per posto; i primi due sono torace e torace2
        std::array<int, 2> trave{-1, -1}, codetta{-1, -1};             // dei bimotori a doppia trave: la parte davanti e quella che regge la coda
        int cerchio = -1;                                              // quello dell'osservatore, dove è un punto debole
        int prua = -1, castello = -1;                                  // della navicella: il posto di prua e il castello del motore spingente
    } id;

    // --- prova al banco (usate anche dalla taratura) ---
    struct Equilibrio {
        bool trovato = false;
        double alfa = 0, equilibratore = 0, spinta = 0, resistenza = 0, giri = 0, cl = 0, indotta = 0;
        double salita = 0;         // m/s, a regime
    };
    Equilibrio equilibrio(double v, double quota, double manetta, double n = 1.0);
    V3 momento_a(double v, double quota, double alfa, double beta, double equil, double alett = 0, double tim = 0);
    void ricalcola_masse(bool sposta = true);
    void pesa_bombe(bool sposta = true);             // peso e resistenza di quelle che restano
    void pesa_nastri();                              // le cassette si vuotano sparando
    void pesa(int parte, double kg) { parti[static_cast<std::size_t>(parte)].massa = kg, ricalcola_masse(); }      // un carico messo o tolto
    void scende(int posto) {                   // il posto resta vuoto, e l'aereo più leggero
        uomo(posto).presente = false;
        for (auto& p : parti) if (p.tipo == Tipo::corpo && p.posto == posto) p.massa = 0;
        ricalcola_masse(), sveglia();
    }
    void scende_l_osservatore() { scende(1); }
    bool puo_lanciarsi(int posto) const {      // col paracadute addosso, e la forza di scavalcare il bordo
        const Pilota& u = uomo(posto);
        return posto < scheda_->paracadute && u.presente && u.vivo && u.coscienza > 0.40 && std::max(u.forza_braccia(), 0.5 * (u.forza_gamba(1) + u.forza_gamba(-1))) > 0.25;
    }
    void spezza(int parte, Ambiente& a, std::vector<Velivolo>& nuovi, const std::string& perche);
    void incendia(int parte, double quanto) { parti[static_cast<std::size_t>(parte)].fuoco = std::max(parti[static_cast<std::size_t>(parte)].fuoco, quanto); }

private:
    friend struct Costruttore;
    void pesa_razzi(double segno);
    bool contatto_razzi_ = false;
    std::shared_ptr<const Scheda> scheda_;
    double massa_ = 0.0, raggio_ = 5.0;
    V3 cg_;
    Inerzia in_;
    V3 acc_{0, 0, 0}, wp_{0, 0, 0};      // forza specifica (senza peso) e accelerazione angolare, corpo
    int sfondati_ = 0;
    double arrivo_ = 0;                  // m/s con cui ha toccato l'ultima volta
    bool ardeva_ = false;                // ed era già in fiamme: anche i pezzi che si staccano cadono nel fuoco
    double prossime_masse_ = 0.0, prossimo_fuoco_ = 0.0, asciutto_ = 0.0;
    std::array<double, 4> urto_filtrato_{};
    int guida_ = 0;                      // chi aveva i comandi un momento fa
    int attivi_ = 0;                     // pezzi ancora qui
    std::array<V3, 8> ancora_{};         // dove i tacchi tengono ogni ruota
    std::array<bool, 8> ancorata_{};
    int tocchi_ = 1;                     // quanti toccavano terra nel passo prima
    double fase_ = 0.0;                  // angolo dell'elica
    double q_limite_ = 1e9;              // pressione dinamica alla velocità di rottura
public:
    std::vector<Attraversato> strada;    // dell'ultimo colpo: la legge chi fa le radiografie
    double fase_elica() const { return fase_; }

private:

    void aerodinamica(V3 vb, V3 wb, double rho, V3 vento_b, double dt);   // dt < 0: a regime
    void gruppo_motore(double dt, double rho, double va, Ambiente* a);
    void motori(double dt, double rho, double va, Ambiente* a) { per_ogni_motore([&] { gruppo_motore(dt, rho, va, a); }); }
    double alimenta(double dt, Ambiente& a);                  // la benzina a un motore; rende quella che si versa, kg/s
    std::string il_motore() const { return sede.nome.empty() ? "il motore" : "il motore " + sede.nome; }
    std::string suo() const { return sede.nome.empty() ? "" : ", motore " + sede.nome; }
    void coppia_e_spinta(double va, double rho, double omega, double& spinta, double& coppia) const;
    void contatto(double dt, Ambiente& a);
    bool galleggia(double dt, Ambiente& a, double pelo);      // lo scafo e i galleggianti sull'acqua (acqua.cpp); falso: non la toccano
    V3 ormeggio_{};
    bool ormeggiato_ = false;
    double prossime_falle_ = 0, entra_ = 0;
    void sfonda_serbatoio(std::size_t k, Ambiente& a);
    void carichi(double dt, Ambiente* a, std::vector<Velivolo>* nuovi);
    void trentesimo(double dt, Ambiente& a);       // le tre qui sotto, trenta volte al secondo
    void impianti(double dt, Ambiente& a);
    void lubrifica(double dt, Ambiente& a, double fuori);
    void sporca(double dt, Ambiente& a);
    void ragna(double dt, Ambiente& a);                       // gli strappi che corrono nella tela
    void percorri(Palla& q_, double corsa, Ambiente& a, Esito& es, int grado, int salta);
    bool incontra(int i, Palla& q_, V3 e0, V3 e1, V3 n, Ambiente& a, Esito& es, int grado);   // falso: il proiettile è finito o ha cambiato strada
    void nel_motore(int i, Palla& q_, V3 e0, V3 e1, V3 n, Ambiente& a);
    void segna(int i, V3 locale, const Palla& q_, Segno s, double largo = 0);
    void batti(Botta::Che c, int i, V3 p, V3 dir, double forza, Ambiente& a);
    void respira(Serbatoio& t, double dt);                    // la benzina che si scalda e il vapore che si fa o si disperde
    void cuoce(std::size_t k, double dt, Ambiente& a);        // un serbatoio nel fuoco
    void divampa(std::size_t k, double kg, Ambiente& a);      // kg di benzina che bruciano in un colpo
    void scoppia_serbatoio(std::size_t k, double kg, double tritolo, Ambiente& a);
    void prende_a_terra(Ambiente& a);
    void fiamme(double dt, Ambiente& a);
    void fisiologia(double dt, Ambiente& a);
    void vive(Pilota& u, int torace, const char* chi, double dt, Ambiente& a);
    void scotta(Pilota& u, const char* chi, double davanti, double qui, double dt, Ambiente& a);
    void governo(double dt);
    void somma(V3& f, V3& m) const;
    void tara();
    void richieste();                    // riempie ra, rb e uso di ogni giunto, tiro di ogni cavo
    Equilibrio risolvi(double v, double quota, double manetta, double n);
    void azzera_forze();
    void applica(int parte, V3 forza, V3 punto) {
        auto& p = parti[static_cast<std::size_t>(parte)];
        p.f += forza, p.m += vett(punto, forza);
    }
    double densita_ = 1.0;             // dell'aria di adesso, rispetto al mare
    double gradi_ = 15.0, umido_ = 0.0;  // l'aria di adesso
    bool nube_ = false;                  // l'aria attorno, guardata venti volte al secondo
    double piove_ = 0, prossima_aria_ = 0;
    V3 sale_, sale_verso_;
    double legno_ = 1.0;                 // resistenza del legno con l'umidità della stagione: 1 al dodici per cento
    bool sciolto(const Parte& p) const { return p.genitore < 0 || !parti[static_cast<std::size_t>(p.genitore)].attiva; }
    void ferita(int parte, double energia, Ambiente& a);
    double trafitto(int parte, Palla& b, V3 entra, Ambiente& a);      // J ceduti; negativo: è passato accanto
    std::string soggetto() const;
};

}  // namespace kots
