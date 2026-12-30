#pragma once
// La guerra a terra. Ogni batteria ha le sue granate, un deposito che gliele manda di notte, un nemico che la conosce o no. Spara su quello che i suoi hanno visto:
// chi fotografa, chi osserva da un pallone, chi dirige il tiro dà ai cannoni un bersaglio; chi brucia un deposito o spezza una passerella li lascia a corto.
// Tutto discende dal seme e dai giorni passati, come il resto del fronte (nucleo/fronte.hpp): a parità di questi, le stesse granate cadono sugli stessi campi.
// Le fonti e le stime, numero per numero: docs/ricerca/34_guerra_a_terra.md.

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "nucleo/casuale.hpp"
#include "nucleo/comandi.hpp"
#include "nucleo/linea.hpp"
#include "nucleo/retrovie.hpp"

namespace kots {

enum class Fuoco : std::uint8_t { disturbo, trincee, controbatteria, sbarramento, preparazione, ponti };
const char* nome_di(Fuoco f);

struct Tiro {                          // un ordine di fuoco
    std::int64_t chi = 0, contro = 0;  // la batteria; quella nemica, se è a lei che si tira
    bool nostra = true;                // chi spara
    Fuoco che = Fuoco::disturbo;
    double ora = 12, minuti = 5;       // solare: la prima salva, e quanto dura
    int colpi = 8, pezzi = 4;
    V3 da, su;
    double largo = 60;                 // m: quanto si sparpagliano
    double kg = 0.75;                  // esplosivo
    double volo() const;               // s: dalla vampa allo scoppio
    V3 arrivo() const;                 // da che parte e con che pendenza arriva: più è lontana, più cade dritta [C]
    double fine() const { return ora + minuti / 60; }
};

V3 sparsa(V3 centro, V3 verso, double largo, Casuale& k);        // dove cade un colpo: la rosa di un pezzo è lunga nel verso del tiro e stretta di lato

struct Postazione {                    // una batteria o un deposito, coi suoi conti
    std::int64_t chi = 0;
    bool deposito = false, nostra = true, finta = false, coperta = false, media = false;     // media: 149 e 150; le altre sono da campagna
    V3 p;
    double prua = 0;
    int quanti = 4, dal = 0, al = 0;
    std::uint32_t seme = 1;
    double linea = 0;                  // m: quanto è lontana la linea
    double scorta = 0;                 // batteria: colpi per pezzo; deposito: colpi in tutto
    double nota = 0;                   // 0–1: quanto il nemico sa che è lì
    double saputa = -1;                // ore dall'inizio dei giorni: quando l'ha saputo
    double fuori = 0;                  // pezzi fuori uso
    int mosse = 0, digiuno = 0, attesa = 0;        // quante volte ha cambiato posto; da quanti giorni è a secco
    V3 prima;                          // le piazzole lasciate l'ultima volta
    std::int64_t da = 0;               // il deposito che la rifornisce
    int settore = -1;                  // davanti a quale pezzo di linea sta
    int trovata = -1;                  // chi l'ha segnata sulla carta, se lo si sa: la persona
    double piena() const;
    double in_piedi() const { return std::max(0.0, quanti - fuori); }
};

// Le passerelle delle due battaglie: undici punti in giugno, tredici in ottobre
struct Passerella {
    const char* dove;
    double lat, lon;
    bool nostro;
    int dal, al;
    V3 p;
    double metro = 0;
    std::vector<std::array<double, 2>> retta{};      // da quando a quando è rimasta in piedi, ore dalla mezzanotte del 24 ottobre 1918; vuoto: sempre, da dal ad al (docs/ricerca/43_vittorio_veneto.md)
    V3 a{}, b{};                       // le due rive: a è quella di chi l'ha gettata
    bool gettata(int g, double ora) const;           // qualcuno ci ha già messo delle barche
    bool in_piedi(int g, double ora) const;          // prima dei danni di questa guerra
};
const std::vector<Passerella>& passaggi();
// Di traverso al fiume, attorno a un punto: il ramo d'acqua più largo sotto i cento metri. a sta dalla parte da cui viene «verso»
bool rive(V3 p, V3 verso, V3& a, V3& b);

struct GiornoTerra {                   // [0] alleati, [1] austro-ungarici
    double colpi[2]{};
    double pezzi[2]{};                 // messi fuori uso, dalla parte di chi li perde
    int depositi[2]{}, spostate[2]{}, digiune[2]{}, ponti[2]{}, viste[2]{};
    std::array<double, 5> settori{};   // colpi, davanti a ogni pezzo di linea
    double km[2]{};                    // km² tenuti di là dal fiume
    std::vector<std::string> paesi[2]; // presi quel giorno, dalla parte di chi li prende
    int presi[2]{}, presi_depositi[2]{};       // travolti dalla linea, dalla parte di chi li perde
};

struct Linee {
    int giorno = -1;
    std::vector<Postazione> v;         // in ordine di chi
    std::vector<double> rotto;         // per ogni passaggio: fino a quando (ore dall'inizio dei giorni)
    std::array<std::vector<double>, 2> foto;       // per parte e per striscia: quando si è fotografato (ore dall'inizio dei giorni)
    Linea linea;                       // dove si combatte oggi
    std::vector<Disegno> comandi;      // che cosa vuole oggi ogni comando
    int fame = 0;                      // da quanti giorni gli mancano
    double testa = 1.5;                // giorni di viveri e colpi di chi ha passato il fiume
    std::map<int, GiornoTerra> conti;
    const Postazione* trova(std::int64_t chi) const;
    Postazione* trova(std::int64_t chi);
};

struct Convoglio {                     // una fila di carri, di autocarri, o un treno
    std::int64_t da = 0, a_chi = 0;
    bool nostra = true, motori = false, treno = false, vuoto = false;
    bool fanti = false, sparsi = false;      // uomini a piedi: in colonna, o in ordine sparso davanti alla linea
    Sella sella = Sella::piedi;              // fanti che non vanno a piedi: `carri` sono plotoni di ciclisti, o motociclette
    double posto() const;                    // m di strada per ciascuno
    std::vector<V3> via;
    double parte = 21, vel = 1.25;     // ore solari, m/s
    int carri = 6, colpi = 0;          // le granate che porta
    double lungo() const;
    double arriva() const;
    V3 a(double metri, double* prua = nullptr) const;
};

struct Caso {                         // quello che merita una riga di cronaca
    enum class Che : std::uint8_t { batteria, deposito, ponte, piena, fame, linea } che = Che::batteria;
    double ora = 12;
    V3 p;
    bool nostra = true;                // di chi è la perdita
    double quanto = 0;
    std::string testo;
    int trovata = -1;                  // di chi erano le lastre
};

namespace guerra {
void alba(Linee& t, int g, std::uint64_t seme, const std::vector<V3>& palloni_nostri, const std::vector<V3>& palloni_loro, std::vector<Caso>& f);
std::vector<Tiro> tiri(const Linee& t, int g, std::uint64_t seme);
// Qualcuno degli alleati (o degli imperiali) ha guardato lì: quanto, da 0 a 1; restituisce quante batterie nuove conosce
int vista(Linee& t, V3 p, double r, double quanto, bool alleati, double ora_assoluta, int chi = -1);
// Bombe di chi passa: quello che trovano. danno: 0–1 di quel gruppo, se lo si sa già (l'ha misurato la fisica vera), altrimenti lo dicono i dadi
void bombe(Linee& t, V3 p, double kg, bool alleati, int g, double ora, Casuale& k, std::vector<Caso>& f);
void colpita(Linee& t, V3 p, double danno, bool alleati, int g, double ora, std::vector<Caso>& f);
void spezza(Linee& t, V3 p, int g, double ora, double ore, std::vector<Caso>& f);
bool aperta(const Linee& t, int passaggio, int g);              // quel giorno si passa di lì: nei giorni della battaglia, e finché di qua resta qualcuno da sfamare
bool su(const Linee& t, int passaggio, int g, double ora);      // la passerella c'è, a quell'ora?
// Il bersaglio nemico più vicino a un punto, fra quelli conosciuti almeno così tanto
const Postazione* vicino(const Linee& t, V3 p, double entro, bool degli_alleati, bool deposito, double nota = 0);
std::vector<V3> strada(V3 da, V3 a);                         // per le strade della carta; dove non ce n'è, dritto
std::vector<Convoglio> convogli(const Linee& t, int g, std::uint64_t seme);
double razione(int g, bool nostra);                             // colpi per pezzo al giorno che i comandi vorrebbero
}  // namespace guerra

}  // namespace kots
