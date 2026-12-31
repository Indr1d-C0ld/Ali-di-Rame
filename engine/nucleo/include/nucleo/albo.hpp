#pragma once
// Chi c'era: i reparti e le persone. Gli assi delle fonti con quello che le fonti dicono di loro, e tutti gli altri con un nome, un mestiere di prima, un carattere.
// L'albo non inventa numeri: conta i voli, gli scontri e le cadute che la simulazione ha fatto succedere (nucleo/fronte.hpp).
// Dati: data/reparti/*.toml. Fonti: docs/ricerca/09, 10, 11.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/casuale.hpp"
#include "nucleo/mate.hpp"

namespace kots {

enum class Bandiera : std::uint8_t { italiana, britannica, austriaca, tedesca };      // i tedeschi restano fino a marzo del 1918: fra loro non si fa carriera
inline constexpr int BANDIERE = 4;
inline bool alleata(Bandiera p) { return p == Bandiera::italiana || p == Bandiera::britannica; }
const char* nome_di(Bandiera p);

enum class Stato : std::uint8_t { atteso, attivo, licenza, ferito, prigioniero, disperso, caduto, congedo };
const char* nome_di(Stato s, Bandiera p = Bandiera::italiana);

struct Indole {                    // da 0 a 1; un pilota medio sta a 0,5
    double mira = 0.5, guida = 0.5, coraggio = 0.5, prudenza = 0.5, disciplina = 0.5, occhi = 0.5, comando = 0.4;
    static constexpr int QUANTI = 7;
    double& di(int i) { return i == 0 ? mira : i == 1 ? guida : i == 2 ? coraggio : i == 3 ? prudenza : i == 4 ? disciplina : i == 5 ? occhi : comando; }
    double di(int i) const { return const_cast<Indole*>(this)->di(i); }
    static const char* nome(int i);
};

// Come combatte, da 0 a 1; −1: non lo dice nessuna fonte, e allora viene un poco dal carattere
struct Maniera { double alto = -1, vicino = -1, sole = -1, accanito = -1; };     // aspetta in quota e scende; spara da pochi metri; attacca col sole alle spalle

// I gradi, dal più basso: ogni parte la sua scala
const std::vector<std::string>& gradi_di(Bandiera p, bool marina = false);      // la Marina ha gli stessi scalini dell'esercito, con altri nomi
int primo_ufficiale(Bandiera p);

struct Conto {                     // quello che è successo, contato
    int voli = 0, minuti = 0, scontri = 0, chieste = 0, riconosciute = 0, palloni = 0, abbattuto = 0, incidenti = 0, ferite = 0, lastre = 0, tiri = 0, bombe = 0;   // bombe: kg
};

struct Persona {
    int id = 0;
    std::string nome;              // «Francesco Baracca»; di chi la fonte dà solo il cognome, solo quello
    Bandiera parte = Bandiera::italiana;
    bool pilota = true;            // falso: osservatore o mitragliere
    bool vera = false;             // la nomina una fonte
    bool sconosciuta = false;      // solo un cognome: del resto non si sa niente
    bool marina = false;           // sta in un reparto della Marina: i suoi gradi si chiamano in un altro modo
    std::string dove, prima, lingua, insegna, nota;   // dove è nata, che cosa faceva prima
    int nata = -7000;              // giorno, come nel calendario (0 = 1° gennaio 1917)
    bool nata_circa = false;
    int gia = 0, vere = 0;         // vittorie prima del 10 novembre 1917; quante ne ebbe davvero in tutta la guerra
    Indole indole;
    Maniera maniera;
    std::string pittura;           // la chiave del disegno sull'aereo (grafica/src/insegne.cpp); vuota: nessuno che si sappia
    unsigned detti = 0;            // bit per bit: i tratti che una fonte dice
    struct Tappa_ { int giorno; std::string sigla; };
    std::vector<Tappa_> percorso;  // i reparti di chi è documentato, con le date
    struct Fatto_ { int giorno; Stato come; std::string testo, aperto; };   // aperto: quel che se ne dice col destino aperto, dove il perché vero può non essere successo
    std::vector<Fatto_> storia;    // che cosa le successe davvero
    // --- come sta adesso
    Stato stato = Stato::attivo;
    int reparto = -1, grado = 0, arrivo = 0;
    int incarico = -1;             // solo chi gioca: 0 gregario … 3 comanda il reparto
    int fino = 0;                  // licenza, ferita: il giorno in cui torna
    double fatica = 0, esperienza = 0.1;
    Conto conto;
    std::array<Conto, 8> sette{};  // i conti all'alba degli ultimi otto giorni: chi sale e chi scende (nucleo/classifica.hpp)
    std::uint8_t c_era = 0;        // un bit per ognuna di quelle albe: era già sul fronte
    std::vector<std::int16_t> vinti;       // il giorno di ogni vittoria riconosciuta, in ordine
    struct Riga { int giorno; std::string testo; };
    std::vector<Riga> vita;        // le righe del suo foglio matricolare
    std::string medaglie;
    struct Aereo_ { int tipo, minuti, voli; };
    std::vector<Aereo_> aerei;     // su che cosa ha volato
    struct Mese_ { std::int16_t voli = 0, vinte = 0; };
    std::array<Mese_, 13> mesi{};  // dal novembre 1917 al novembre 1918
    void vola(int tipo, int giorno, int minuti);
    void vince(int giorno);        // una vittoria riconosciuta
    int preferito() const;         // il tipo con cui ha più ore; −1: nessuno

    int vittorie() const { return gia + conto.riconosciute; }
    bool ufficiale() const { return grado >= primo_ufficiale(parte); }
    const std::string& titolo() const { return gradi_di(parte, marina)[static_cast<std::size_t>(std::clamp(grado, 0, static_cast<int>(gradi_di(parte, marina).size()) - 1))]; }
    std::string cognome() const;
    std::string firma() const { return titolo() + " " + nome; }
    double mano() const;           // 0–1: quanto vale adesso in un combattimento, con la pratica che ha e la stanchezza che si porta
};

struct TipoAereo {
    std::string sigla, nome, modello;      // modello: la scheda da costruire; vuoto: non c'è ancora
    double vel = 180, forza = 0, dietro = 0;
    int posti = 1;
    int kg = 0;                            // bombe per aereo e per viaggio
    int dopo = 0;                          // i tipi stanno in ordine alfabetico; quelli aggiunti dalla 2.14.0 in poi vanno in coda, perché le carriere salvate ricordano il posto
    bool notte = false;                    // vola solo al buio, e se può con la luna
};
enum class Mestiere : std::uint8_t { caccia, ricognizione, assalto, bombardamento, lontana };
const char* nome_di(Mestiere l);

struct Reparto {
    std::string sigla, nome, settore;
    Bandiera parte = Bandiera::italiana;
    Mestiere lavoro = Mestiere::caccia;
    int piloti = 8, fine = 1 << 20;
    double voli = 3;
    bool marina = false;                   // idrovolanti: base in laguna, gradi di Marina
    struct Data { int giorno; int quale; };
    std::vector<Data> campi, tipi;         // indici in Schieramento
    struct Misto { int giorno, quale; double parte; };      // un secondo tipo, accanto al primo: parte, fra 0 e 1, sul totale delle uscite
    std::vector<Misto> misti;
    struct Capo { int giorno; std::string chi; };
    std::vector<Capo> comando;
    struct Fermo { int dal, al; std::string perche; };      // giorni in cui il tipo non vola per ordine; al: il primo in cui si riprende
    std::vector<Fermo> fermi;
    const Fermo* fermo(int g) const { for (const auto& x : fermi) if (g >= x.dal && g < x.al) return &x; return nullptr; }
    std::string il() const;                // «la 78ª Squadriglia», «l'82ª», «il 66 Squadron», «la Flik 51/J»
    std::string del() const;               // «della», «dell'», «del»
    int nasce() const { return campi.empty() ? 1 << 20 : campi.front().giorno; }
    bool c_e(int giorno) const { return giorno >= nasce() && giorno < fine; }
    int campo(int giorno) const { return quando(campi, giorno); }
    int tipo(int giorno) const { return quando(tipi, giorno); }
    const Misto* misto(int giorno) const { const Misto* m = nullptr; for (const auto& x : misti) if (x.giorno <= giorno) m = &x; return m && m->quale != tipo(giorno) && m->parte > 0 ? m : nullptr; }
    int tipo(int giorno, double dado) const { const Misto* m = misto(giorno); return m && dado < m->parte ? m->quale : tipo(giorno); }
private:
    static int quando(const std::vector<Data>& v, int g) {
        int q = v.empty() ? -1 : v.front().quale;
        for (const auto& d : v) if (d.giorno <= g) q = d.quale;
        return q;
    }
};

class Schieramento {
public:
    static const Schieramento& piave();
    static Schieramento carica(const std::string& cartella);
    struct Luogo { std::string nome; V3 p; bool sulla_carta = false; };
    struct Settore { std::string nome; double da = 0, a = 0; };     // metri lungo la linea, dalla foce
    std::vector<TipoAereo> tipi;
    std::vector<Luogo> luoghi;
    std::vector<Settore> settori;
    std::vector<Reparto> reparti;
    std::vector<Persona> assi;     // chi è documentato, com'era quando compare
    int tipo(const std::string& sigla) const;
    int luogo(const std::string& nome) const;
    int reparto(const std::string& sigla) const;
    const Settore& settore(const std::string& nome) const;
    // Una persona che le fonti non nominano: sempre la stessa, dato il reparto e il numero d'ordine
    Persona inventa(std::uint64_t seme, int reparto, int numero, bool pilota, bool novellino) const;

private:
    struct Gente { Bandiera parte; std::string lingua; double quota; std::vector<std::string> nomi, cognomi, luoghi; };
    std::vector<Gente> gente_;
};

}  // namespace kots
