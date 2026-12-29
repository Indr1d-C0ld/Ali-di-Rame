#pragma once
// Il registratore di volo: dieci campioni al secondo del nostro aereo e dell'avversario, e i momenti da ricordare.
// Non inventa niente: legge lo stato della fisica e la cronaca. Si salva, si rilegge, si riguarda (app/rapporto).

#include <string>
#include <vector>

#include "nucleo/fotografia.hpp"
#include "nucleo/scena.hpp"

namespace kots {

enum class Azione : std::uint8_t { partenza, incontro, raffica, colpiti, contraerea, pezzo, incendio, motore, olio, ferita, picchiata, virata, radente, nemico_colpito, nemico_abbattuto, atterraggio, caduta, fine, lastra, bomba, pallone, bersaglio, tiro, servizio };
const char* nome_di(Azione a);

struct Campione {
    float t = 0;
    float x = 0, y = 0, z = 0, qw = 1, qx = 0, qy = 0, qz = 0;
    float v = 0, g = 1, vz = 0, giri = 0, manetta = 0;   // km/h, g, m/s, giri al minuto, 0–1
    float benzina = 0, olio = 0, acqua = 0, calore = 0;  // kg, 0–1, 0–1, 0–1
    float sangue = 5, coscienza = 1;
    float al = 0, eq = 0, ti = 0;                        // superfici mobili, −1…1
    float nx = 0, ny = 0, nz = 0, distanza = 1e9f;       // l'avversario
    std::uint16_t sparati = 0, a_segno = 0;
    std::uint8_t stato = 0;                               // bit: 1 fuoco nostro, 2 in fiamme, 4 a terra, 8 motore fermo, 16 l'avversario c'è ancora
    std::uint8_t chi = 0;                                 // quale avversario: indice in Registro::nemici, più uno; 0 nessuno in vista
    float giri2 = 0, giri3 = 0;                           // gli altri due motori, dove ci sono
    V3 pos() const { return {x, y, z}; }
    V3 lui() const { return {nx, ny, nz}; }
    Quat q() const { return {qw, qx, qy, qz}; }
};

struct Momento {
    double t = 0;
    Azione azione = Azione::partenza;
    int peso = 1;                  // 1 nota, 2 da ricordare, 3 decisivo
    std::string titolo, testo, dove;
    V3 pos;
    V3 mira;                       // il bersaglio, se il fatto riguarda qualcosa che non siamo noi; zero: nessuno
    bool chiuso = false;           // finché è aperto può ancora crescere (una raffica, una picchiata)
};

struct Sommario {
    double durata = 0, percorsi = 0, quota_max = 0, v_max = 0, g_max = 1, g_min = 1, minima = 1e9;   // s, m, m, km/h, g, g, m dall'avversario
    int sparati = 0, a_segno = 0, subiti = 0, pezzi_persi = 0;
    int abbattuti = 0;                 // da noi
    std::string esito, esito_suo;
};

struct Missione {                  // l'ordine e com'è andata, se il volo era una sortita
    std::string titolo, reparto, data, esito;
    std::vector<std::string> ordine, righe;
    struct Punto { std::string nome; V3 p; };
    std::vector<Punto> tappe;
    V3 casa;
    std::vector<Lastra> lastre;
    V3 meta, meta_b;               // la striscia da fotografare, o il bersaglio
    bool nostra = true;            // chi l'ha volata: di qua o di là
    std::vector<V3> occupati;      // dove c'era già altro: serve a ritrovare le stesse retrovie
    Linea linea;                   // dove si combatteva
    bool compiuta = false;
    bool c_e() const { return !titolo.empty(); }
};

class Registro {
public:
    std::string aereo, avversario;     // avversario: il primo incontrato
    std::vector<std::string> nemici;   // il tipo di ciascuno, nell'ordine in cui sono entrati in scena
    Missione missione;
    std::vector<Campione> campioni;
    std::vector<Momento> momenti;
    Sommario somma;
    double inizio_ora = 0;         // ora del giorno alla partenza, in ore
    int giorno = -1, tempo = 0;    // che giorno era e che tempo si era scelto (nucleo/sortita.hpp): basta per rifare il cielo
    double solare = 12;
    bool cielo(double t, Meteo& m) const;        // il tempo a t secondi dall'inizio; falso: non si sa che giorno fosse

    void apri(const Scena& z, double ora = 6.5);
    void segui(const Scena& z);    // dopo ogni avanza(): campiona e riconosce i momenti
    void chiudi(const Scena& z);
    void annota(const Scena& z, Azione a, int peso, std::string titolo, std::string testo, V3 mira = {});   // ciò che solo la missione sa
    int seguito() const { return seguito_; }                       // il corpo dell'avversario più vicino, −1 nessuno
    bool chiuso() const { return chiuso_; }
    double durata() const { return campioni.empty() ? 0.0 : static_cast<double>(campioni.back().t - campioni.front().t); }
    double da() const { return campioni.empty() ? 0.0 : static_cast<double>(campioni.front().t); }
    Campione a(double t) const;    // fra due campioni si passa dolcemente
    std::string ora(double t) const;   // «06:42»
    bool salva(const std::string& percorso) const;
    static Registro leggi(const std::string& percorso);   // lancia std::runtime_error

private:
    Momento& segna(const Scena& z, Azione a, int peso, std::string titolo, std::string testo, double unisci = 0);
    void conta(const Scena& z);
    std::vector<Momento> sospesi_;  // a un passo da terra: forse è già la caduta
    std::size_t centri_ = 0, eventi_ = 0;
    double prossimo_ = 0, rasente_ = 0, ultimo_centro_ = -1e9, ultimo_subito_ = -1e9, vmax_ = 180;
    int raffica_n_ = 0, subiti_n_ = 0, interi_ = 0;
    int zitti_ = 0;                // un bit per motore: di chi si è già scritto che tace
    bool fuoco_ = false, scoppiato_ = false, perso_ = false, olio_ = false, incontro_ = false, a_terra_ = false, in_aria_ = false, chiuso_ = false, svenuto_ = false, ferito_ = false, perde_ = false, tutto_a_terra_ = false;
    struct Lui { int corpo = 0, numero = 0; bool fuoco = false, giu = false; int nostri = 0; std::string pezzo; bool scoppiato = false; };
    std::vector<Lui> loro_;        // gli avversari, nell'ordine di `nemici`
    int seguito_ = -1;
    void scopri(const Scena& z);   // chi è entrato in scena, e chi è il più vicino
    double rotti_da_ = -1, picco_v_ = 0, picco_g_ = 0, stretta_ = 4.3;
};

}  // namespace kots
