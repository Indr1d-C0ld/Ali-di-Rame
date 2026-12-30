#pragma once
// Mezzi e pezzi di terra: la stessa idea degli aerei, un albero di componenti. Ogni componente pesa, si colpisce, si rompe, brucia, si stacca e si disegna.

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/contraerea.hpp"
#include "nucleo/uomo.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

struct SchedaMezzo {
    std::string nome, sigla, nazione, stile, archivio;
    bool fisso = false;
    struct { double lunghezza = 0, larghezza = 0, passo = 0, x_muso = 0, altezza_pianale = 0, altezza_sponda = 0, carreggiata_a = 0, carreggiata_p = 0, raggio_a = 0, raggio_p = 0, largo_a = 0, largo_p = 0, raggio_piazzola = 0, altezza_parapetto = 0; int razze = 10; } misure;
    struct { double telaio = 0, motore = 0, cambio = 0, radiatore = 0, cofano = 0, cabina = 0, serbatoio = 0, assale_a = 0, assale_p = 0, ruota_a = 0, ruota_p = 0, cassone = 0, telone = 0, carico = 0; } masse;
    struct { std::string nome; int cilindri = 0; double cavalli = 0, giri = 1300, kmh = 0, benzina_l = 0, acqua_l = 0, consumo_kg_h = 0; std::vector<double> marce; } motore;
    struct { bool c_e = false, bronzo = false; std::string nome; double calibro = 0, canna = 0, granata_kg = 0, v0 = 0, cadenza = 0, tangenza = 0, el_min = 0, el_max = 0, massa_canna = 0, massa_affusto = 0, rinculo = 0, orecchioni = 0, x = 0; int colpi = 0; } cannone;
    // --- l'autoblindo (nucleo/src/blindata.cpp): lo spessore delle lastre in millimetri, lo scafo, le torrette e le armi
    struct { double fianchi = 0, torretta = 0, fondo = 0, serbatoio = 0, tetto = 0; } corazza;
    struct { double fondo = 0, tetto = 0, torretta_d = 0, torretta_h = 0, torretta_x = 0, torrettina_d = 0, torrettina_h = 0, lamiere_kg = 0, torretta_kg = 0, tagliafili_kg = 0, scorte_kg = 0; } scafo;
    struct { std::string nome; int torretta = 0, torrettina = 0, coda = 0, colpi = 0, nastro = 250; double calibro = 0, palla_kg = 0, v0 = 0, cadenza = 0, massa = 0, el_min = 0, el_max = 0, settore = 0, inceppa = 0; } mitragliatrici;
    int equipaggio = 0, cassone = 0;
    bool blindata() const { return corazza.fianchi > 0; }
    bool sanita() const { return stile == "fiat_15ter_sanita"; }      // porta la croce rossa
    static SchedaMezzo carica(const std::string& percorso);
};

enum class Organo : std::uint8_t {
    telaio, longherone, motore, cofano, radiatore, serbatoio, marmitta, cruscotto, volante, sedile, cambio, albero, catena, balestra, assale, ruota, parafango, pedana,
    pianale, sponda, centina, telone, faro, martinetto, carico, riservetta, sacchi,
    suola, piedistallo, affusto, culla, ricuperatore, canna, otturatore, volantino, mirino,
    piastra, mitragliatrice, tagliafili
};
// Con che cosa si muove un componente: è ciò che lo porta dal disegno al mondo
enum class Moto : std::uint8_t { telaio, ruota, volante, torretta, culla, canna, terra, torre, arma };

struct Componente {
    std::string nome;
    Organo tipo = Organo::telaio;
    Moto moto = Moto::telaio;
    int genitore = -1, lato = 0, indice = 0;
    double massa = 0;
    V3 cg, semi;                   // scatola negli assi del disegno: x avanti, y sinistra, z dal suolo
    double sano = 1, pelle = 1;    // struttura; superficie (tela, lamiera, assi)
    double fuoco = 0, bruciato = 0, regge = 1;   // regge: quanto resiste a colpi e scoppi (1 = lamiera)
    int resto = -1;                // −1 al suo posto; altrimenti quale rottame lo porta
    int gira = -1;                 // quale torre o quale mitragliatrice lo muove
    int lamiera = -1;              // se è una lastra piana, quale: si colpisce lei, non la scatola che la contiene
    std::vector<Foro> fori;
};

struct Sede {                      // dal disegno al mondo
    Quat q;
    V3 o;
    V3 mondo(V3 p) const { return o + q.ruota(p); }
    V3 dentro(V3 m) const { return q.inversa(m - o); }
};

struct Resto {                     // componenti volati via: un corpo rigido solo
    V3 pos, vel, w, cg;            // cg nel disegno
    Quat q;
    double raggio = 0.3, massa = 10;
    V3 semi{0.2, 0.2, 0.2};
    bool fermo = false;
    double tempo = 0;
};

struct RuotaM {
    int pezzo = -1, balestra = -1;
    V3 attacco;                    // mozzo a molla scarica, disegno
    double raggio = 0.45, corsa = 0, giro = 0, vel = 0, sterzo = 0, carico = 0;
    bool motrice = false, sterza = false;
};

// Il pezzo d'artiglieria: puntamento, rinculo, caricamento. Il tempo del ciclo dipende da chi è rimasto in piedi
struct PezzoArt {
    bool c_e = false;
    DatiPezzo dati{"", 0, 0, 0, 0, 0, 0};
    V3 perno;                      // asse del brandeggio, all'altezza degli orecchioni, disegno
    double canna = 2, corsa_max = 0.95;
    double az = 0, el = 0.25, az_v = 0, el_v = 0.6;   // adesso e voluti, rad, assi del mezzo
    double w_az = 0, w_el = 0;     // rad/s, muovono i volantini
    double az_p = 0, el_p = 0, corre_az = 0, corre_el = 0;   // a che velocità si sposta il bersaglio, come la sente chi punta
    double giro_az = 0, giro_el = 0;
    double rinculo = 0, v_rinculo = 0;
    double ciclo = 1;              // 0 parte il colpo, 1 pronto
    double durata = 5;
    double otturatore = 0;         // 0 chiuso, 1 aperto
    double freno = 1;              // 0: il ricuperatore ha perso il liquido
    int colpi = 0, sparati = 0;
    double calore = 0;
    bool ordine = false, segue = false;   // segue: c'è un bersaglio
    double abili = 1;              // quanto rende il servizio al pezzo, 0…1
    double fumo = 0;
};

// --- l'autoblindo
struct Lamiera {                   // quattro angoli su un piano, assi del disegno
    std::array<V3, 4> a{};
    V3 n{1, 0, 0}, centro;         // la normale, verso fuori; il centro del tondo
    double spessore = 0.006;       // m
    double dentro = 1e9, fuori = 0;    // solo fra questi raggi attorno al centro: il cielo di una torretta, il buco nel tetto sotto di lei
    double aperta = 0;             // quanta parte è feritoia o vuoto fra le lamelle
    bool taglia(V3 o, V3 d, double& t) const;
};
struct Scafo {                    // lo scafo a fette, da prua a poppa
    struct Fascia { double x, y, z0, z1, feritoia; bool scivolo; std::string nome, tetto; };      // y: mezza larghezza; il nome è della lastra che va da qui alla fetta dopo
    std::vector<Fascia> fasce;
    double parabrezza = 0, coda = 0, rotaia = 0, mezza = 0.75;
};
Scafo scafo_blindata(const SchedaMezzo& s);
struct Torre { V3 perno; double raggio = 0.7, az = 0, voluto = 0, v = 0; };     // gira a braccia
struct Mitragliera {
    int pezzo = -1, posto = -1, torre = -1;     // il componente, chi la serve, la torre che la porta (−1: la coda)
    V3 perno;                      // dove la canna passa la lamiera, disegno
    double prua0 = 0, az = 0, el = 0;           // il mezzo della sua finestra; quanto se ne scosta; alzo
    int colpi = 300, sparati = 0;
    double attesa = 0.6, raffica = 0, ricarica = 0, inceppata = 0, sbaglia = 0;
    V3 err;
    int uomo = -1;                 // il fante che ha preso di mira
};

enum class Ruolo : std::uint8_t { autista, passeggero, truppa, comandante, puntatore, brandeggio, otturatorista, caricatore, graduatore, mitragliere, servente };
struct Posto {
    Ruolo ruolo = Ruolo::passeggero;
    V3 dove;                       // sedile o piedi, disegno
    double prua = 0;
    int uomo = -1;                 // chi c'è
    int indice = 0;
};

struct Bossolo {                   // ottone che cade e rotola
    V3 p, v, asse{1, 0, 0};
    double giro = 0, eta = 0;
    bool fermo = false;
};
struct Botto {                     // uno scoppio: lo leggono i fumi e la paura
    double t = 0;
    V3 p;
    double kg = 0.5;
    std::uint64_t seme = 0;
    bool vampa = false;            // solo il lampo di bocca
    V3 dir;
    double ferro = -1;             // kg di metallo che va in schegge; negativo: sei volte e mezzo l'esplosivo, come una granata
    double benzina = 0;            // kg di benzina accesa che si sparge: una palla di fuoco, poi una pozza
    int chi = -1;                  // l'aereo che l'ha sganciata, se si sa
    V3 arrivo{};                   // la velocità con cui è arrivato; zero: non si sa
    bool ritardo = false;          // la spoletta l'ha lasciato entrare prima di scoppiare
    Bagnato su{};                  // dove è caduto, com'era prima che scoppiasse
};

class Mezzo {
public:
    static Mezzo costruisci(const SchedaMezzo& s, std::uint64_t seme = 1, bool munizioni = false, bool carburante = false);

    int numero = 0;
    std::uint64_t seme = 1;
    V3 pos, vel, w;                // baricentro, mondo; w in assi del corpo
    Quat q;
    std::vector<Componente> pezzi;
    std::vector<RuotaM> ruote;
    std::vector<Resto> resti;
    std::vector<Posto> posti;
    PezzoArt art;
    std::vector<Lamiera> lamiere;
    std::vector<Torre> torri;
    std::vector<Mitragliera> armi;
    int cartucce = 0, volante_vuoto = 0;        // quelle ancora nelle cassette; da quanti secondi nessuno guida
    double cambio_posto = 1, imprecisa = 1;     // ogni secondo si guarda chi manca; quanto sbagliano più del solito (nucleo/grado.hpp)
    bool carburante = false;       // o fusti di benzina, sei
    bool munizioni = false;        // il cassone porta casse di granate
    // --- marcia ---
    double tregua = 0;             // di un pezzo: per quanti secondi i serventi stanno giù
    double velocita_voluta = 0, sterzo_voluto = 0, sterzo = 0;
    int marcia = 1;
    bool acceso = true, martinetti = false;
    double giri = 0, gas = 0, calore = 0.3;
    double benzina = 0, acqua = 0, acqua0 = 1, perdita_benzina = 0, perdita_acqua = 0, perdita_carico = 0;
    std::vector<bool> cilindri;
    double fase_motore = 0, tremito = 0, marcia_t = 0;
    bool grippato = false, fermo = false;
    double tempo = 0;
    double esplode_fra = -1;       // le munizioni scaldate
    std::vector<Bossolo> bossoli;
    struct Granata { V3 p, asse; double spoletta = 0; };
    std::vector<Granata> granate;  // quelle in mano ai serventi, per chi disegna
    bool italiano_ = true;
    V3 meta;                       // dove va chi guida
    bool ha_meta = false;
    std::vector<V3> dopo;          // i punti che vengono dopo, se la strada gira

    void passo(double dt, Ambiente& a, std::vector<Botto>& botti);
    // Colpi: i tagli di un tratto o + d·t con i componenti; poi l'effetto di uno di essi. Rende l'energia spesa
    struct Taglio { double t0, t1; int i; };
    void tagli(V3 o, V3 d, std::vector<Taglio>& via) const;
    double trapassa(const Taglio& t, V3 o, V3 d, const Colpo& c, double E, Ambiente& a);
    void pressione(V3 centro, double kg, Ambiente& a, std::vector<Botto>& botti);
    void stacca(int i, V3 spinta, Ambiente& a);
    void incendia(int i, double quanto) { pezzi[static_cast<std::size_t>(i)].fuoco = std::max(pezzi[static_cast<std::size_t>(i)].fuoco, quanto); }
    bool spara(Ambiente& a, std::vector<Botto>& botti, V3& bocca, V3& dir);   // parte il colpo, se il pezzo è pronto

    bool pronto() const;           // carico, servito, sul bersaglio
    void punta(V3 dir_mondo);      // la direzione voluta della canna
    V3 verso_canna() const;
    V3 verso_arma(int i) const;    // la canna di una mitragliatrice, mondo
    V3 bocca_arma(int i) const;
    V3 bocca() const;
    V3 culatta() const;
    Sede sede(int pezzo) const { return sede_[static_cast<std::size_t>(posa_[static_cast<std::size_t>(pezzo)])]; }
    Sede sede_moto(Moto m) const;
    Sede sede_moto_torre(int i) const;
    void aggiorna();               // ricalcola le sedi
    int trova(const std::string& nome) const;
    int trova(Organo t, int lato = 0, int indice = 0) const;
    bool intero(int i) const { return i >= 0 && pezzi[static_cast<std::size_t>(i)].resto < 0; }
    double raggio() const { return raggio_; }
    double massa() const { return massa_; }
    double fuoco_massimo() const;
    bool puo_andare() const;
    bool zoppo() const;            // una ruota in meno: chi guida si ferma
    bool italiano() const { return e_italiana(scheda_->nazione); }
    const SchedaMezzo& scheda() const { return *scheda_; }
    V3 baricentro() const { return cg_; }
    V3 in_mondo(V3 p) const { return pos + q.ruota(p - cg_); }
    V3 velocita_punto(V3 mondo) const { return vel + q.ruota(vett(w, q.inversa(mondo - pos))); }
    double prua() const { return assetto_di(q).prua; }
    void metti(V3 suolo, double prua, V3 su = {0, 0, 1});

    // Chi serve al pezzo o siede a bordo: gli dice dove mettere mani, piedi e occhi
    void servizio(std::vector<Uomo>& uomini, double dt, V3 bersaglio, bool minaccia);
    double piano_sotto(V3 disegno) const;   // il pavimento sotto un punto, o −1e9
    bool blindata() const { return scheda_->blindata(); }

private:
    friend struct CantiereM;
    std::shared_ptr<const SchedaMezzo> scheda_;
    double massa_ = 1, raggio_ = 3;
    V3 cg_;
    Inerzia in_;
    std::vector<Sede> sede_;       // telaio, torretta, culla, canna, volante, terra, ruote…, torri…, mitragliatrici…, resti…
    std::vector<int> posa_;        // componente → sede
    double quieto_ = 0;
    void ricalcola();
    void marcia_(double dt);
    bool motore_caldo_(double dt, Ambiente& a, double perdita) const;
    void fiamme(double dt, Ambiente& a, std::vector<Botto>& botti);
    void artiglieria(double dt, Ambiente& a);
    void rottami(double dt, const Suolo& s);
    void blinda();                 // blindata.cpp: monta l'autoblindo
    void a_bordo(std::vector<Uomo>& uomini);     // blindata.cpp: chi ci sta dentro, e come
};

double sovrapressione(double distanza, double kg);   // kPa, Sadovskij
bool taglia_scatola(V3 o, V3 d, V3 cg, V3 semi, double& t0, double& t1);   // senza tagliare a 0…1

}  // namespace kots
