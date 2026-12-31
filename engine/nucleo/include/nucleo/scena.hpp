#pragma once
// Una scena: più velivoli, i loro rottami, il suolo, la cronaca. E un pilota automatico semplice, che usa solo la barra come un pilota vero.

#include <deque>
#include <functional>
#include <memory>
#include <vector>

#include "nucleo/percorso.hpp"
#include "nucleo/linea.hpp"
#include "nucleo/bersagli.hpp"
#include "nucleo/campagna.hpp"
#include "nucleo/segni.hpp"
#include "nucleo/campo.hpp"
#include "nucleo/contraerea.hpp"
#include "nucleo/fari.hpp"
#include "nucleo/lanci.hpp"
#include "nucleo/mezzo.hpp"
#include "nucleo/raggi.hpp"
#include "nucleo/sommergibile.hpp"
#include "nucleo/sangue.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/retrovie.hpp"
#include "nucleo/teatro.hpp"
#include "nucleo/uomo.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {

inline constexpr double PASSO = 1.0 / 480.0;

constexpr int DA_BLINDATA = -5;           // Traccia::tiratore di chi spara da un'autoblindo

struct Traccia {               // un proiettile in volo, per chi disegna
    Colpo c;
    double vita = 0;
    int tiratore = 0;
    int uomo = -1;             // l'ultimo attraversato: a cavallo di due passi non si conta due volte
    int passato = 0;           // il velivolo già attraversato
    int di = -1;               // una scheggia: l'aereo che ha sganciato la bomba
    int rimbalzi = 0;          // sull'acqua, sul greto, sulla terra dura
};

struct Sparo {                 // un colpo che parte da un aereo: la vampa, il fumo, il bossolo e il lampo nascono da qui
    double t = 0;
    V3 p, v;                   // la bocca e la palla, nel mondo
    int chi = 0, arma = 0;     // numero del velivolo, posto nella lista delle sue armi
    Munizione tipo = Munizione::ordinaria;
    int resto = 0;             // cartucce che restano: fa da seme
};
struct Impatto {               // un colpo in terra: lo sbuffo di polvere, e chi è vicino lo sente
    double t = 0;
    V3 p;
    std::uint64_t seme = 0;
    enum class Su : std::uint8_t { terra, acqua, pietra, legno, ferro, tela } su = Su::terra;
    V3 v;                      // con che velocità arrivava
    bool scheggia = false;
    Bagnato sotto{};
};
struct Strada {                // una strada bianca della scena: da un capo all'altro, larga il doppio di mezza
    V3 a, b;
    double mezza = 2.6;
};
struct Drappello {             // uomini in marcia su due file, ai lati della strada
    std::vector<int> uomini;
    V3 da, a;
    double avanti = 0, passo = 1.35, distanza = 1.9, larghezza = 3.4;
    Percorso via;                  // la strada da seguire; vuota: dritti da `da` ad `a`
    double lungo() const { return via.vuoto() ? norma(a - da) : via.lungo(); }
    double metri(V3 p) const { return via.vuoto() ? punto(p - da, unita(a - da)) : via.metri(p); }
    V3 posto(double s, V3& dir) const { if (!via.vuoto()) return via.a(s, &dir); dir = unita(a - da); return da + dir * s; }
};

class Scena {
public:
    Linea linea;                                   // dove si combatte: il fiume, o più in là (nucleo/linea.hpp)
    explicit Scena(std::uint64_t seme = 1, Terreno terra = Terreno::prato) : suolo(terra), caso(seme) {
        scavato.sotto = &suolo, scavato.buche = &crateri, amb.suolo = &scavato, amb.caso = &caso, amb.cronaca = &cronaca;
    }
    Scena(const Scena&) = delete;
    Scena& operator=(const Scena&) = delete;

    Suolo suolo;                                   // quello di prova, piatto: sulla carta conta amb.suolo
    Crateri crateri;                               // le buche: conca e orlo, per le ruote e per i piedi
    SuoloScavato scavato;                          // quello che tutti toccano: il suolo, con le sue buche
    double terra(double x, double y) const { return carta ? quota_vera(x, y) + crateri.quota(x, y) : amb.suolo->in(x, y).quota; }
    double terra(V3 p) const { return terra(p.x, p.y); }
    double per_terra(V3 p) const;      // il piano sotto i piedi: terra, pianale, o il fondo della laguna davanti a una stazione di idrovolanti
    double alto(V3 p) const { return p.z - terra(p.x, p.y); }       // sopra quello che c'è sotto
    V3 giu(V3 p) const { return {p.x, p.y, terra(p.x, p.y)}; }
    std::unique_ptr<SuoloTeatro> carta;
    std::vector<Base> basi;            // i campi di volo della carta, coi loro hangar
    std::vector<Cosa> lasciate;        // le biciclette e le motociclette di chi è caduto: restano sulla strada anche quando gli altri ripartono
    std::vector<Retrovia> retrovie;    // batterie, accampamenti, depositi, treni: si costruiscono avvicinandosi
    void popola(std::vector<Retrovia> r, const std::vector<V3>& libero = {});       // com'è il fronte quel giorno, non solo la carta
    // Gli ordini di fuoco della giornata e chi è in marcia: chi vola ne vede quello che gli sta attorno
    void guerra(const std::vector<Tiro>& ordini, const std::vector<Convoglio>& convogli);
    std::vector<Tiro> ordini;          // di oggi, in ordine di ora; vuoto: le batterie sparano a caso
    struct Arrivo { double t; V3 p; double kg; V3 v{}; bool ritardo = false; };
    std::vector<Arrivo> in_arrivo;     // granate in aria
    std::vector<V3> colpiti_da_te;     // dove i colpi e le bombe di chi gioca hanno preso qualcosa, un punto ogni quaranta metri
    void da_te(V3 p) { if (!corpi.empty() && tira_ == corpi[0].numero && std::none_of(colpiti_da_te.begin(), colpiti_da_te.end(), [&](V3 q) { return std::hypot(q.x - p.x, q.y - p.y) < 40; })) colpiti_da_te.push_back(p); }
    int cadute_vicine = 0;             // scoppi veri visti da qui: per il registro
    void popola(int giorno, const std::vector<V3>& libero = {});      // libero: attorno a questi punti niente, ci sta già qualcosa della missione
    // ogni gruppo di cose posate a terra vicino a un punto: f(cose, arde)
    template <class F> void gruppi(V3 p, double entro, F&& f) {
        bool campo = true;
        for (auto& b : basi) if (std::hypot(p.x - b.campo->x, p.y - b.campo->y) < entro) f(b.cose, campo);
        for (auto& r : retrovie) if (r.montata && std::hypot(p.x - r.p.x, p.y - r.p.y) < entro - 380 + r.raggio) f(r.cose, r.arde);
    }
    Campagna campagna;                 // case e piante attorno a chi vola basso: solo sulla carta, un quadro alla volta
    struct Radura { V3 a, b; double r = 0; };
    std::vector<Radura> radure;    // dove si è sgombrato: chi rifà la campagna da capo deve saperlo
    void sgombra(V3 a, V3 b, double r) { campagna.sgombra(a, b, r), radure.push_back({a, b, r}), crateri.spiana(a, b, r); }
    void ambienta(const Teatro& te) {
        carta = std::make_unique<SuoloTeatro>(te), scavato.sotto = carta.get(), basi.clear(), campagna.vuota(), crateri.vuota(), crateri.linea = true;
        for (const auto& c : te.campi) basi.push_back(Base::apri(c)), basi.back().volta(meteo);
    }   // sotto le ruote c'è quello che si vede: ghiaia, acqua, vigne, trincee
    Casuale caso;
    Cronaca cronaca;
    Ambiente amb;
    Meteo meteo;
    struct Orologio { int giorno = -1; double ora = 12; bool fisso = false; } orologio;   // quando si è cominciato, in ora solare. Senza un giorno il tempo resta fermo
    void dal_calendario(int giorno, double ora);           // il tempo di quel giorno, e da qui in poi cambia con l'ora
    void dal_calendario(int giorno, double ora, const Meteo& scelto);   // un tempo scelto a piacere, col sole di quel giorno
    double ora() const { return orologio.ora + t / 3600; }
    void tempo_che_fa(const Meteo& m) {
        meteo = m, amb.meteo = &meteo;
        for (auto& b : basi) b.volta(meteo);
    }   // finché non si chiama: aria tipo
    std::deque<Velivolo> corpi;        // deque: i riferimenti restano buoni quando nascono rottami
    std::vector<Batteria> batterie;
    std::vector<Faro> fari;            // di notte
    std::vector<Rombo> rombi;          // chi passa senza essere in scena: si sente soltanto
    std::vector<Lume> lumi;
    std::vector<Lancio> lanci;         // paracadute e pacchi, in aria e a terra
    std::vector<Manifestini> fogli;
    struct Telo { V3 a, b; double mezzo = 0.6; };
    std::vector<Telo> teli;            // lenzuola stese da chi sta di là, perché si leggano dall'alto
    // Quanto lontano si distingue, rispetto a un giorno chiaro: la foschia, il buio. Chi è nel fascio di un proiettore o in fiamme si vede come di giorno
    double chiaro(const Velivolo& lui, double quota) const {
        const double a = std::min(1.0, meteo.visibile_a(std::max(quota, lui.pos.z)) / 9000), b = meteo.buio();
        return b <= 0 || lui.in_luce > 0 || (lui.fuoco_massimo() > 0.1 && !lui.rottame) ? a : a * std::max(meteo.ci_si_vede(), misto(1.0, 0.11 * lui.bagliore(), b));      // al buio la fiamma dello scarico si scorge più lontano della sagoma [S]
    }
    bool notte() const { return meteo.buio() > 0.6; }
    std::vector<Traccia> colpi;
    // --- a terra ---
    std::deque<Mezzo> mezzi;
    std::vector<Uomo> uomini;
    std::vector<Drappello> drappelli;
    std::vector<Strada> strade;
    std::deque<Pallone> palloni;
    std::vector<Ponte> ponti;
    std::vector<Sommergibile> sommergibili;
    std::vector<Nido> nidi;
    std::vector<Sparo> spari;          // i colpi degli aerei, in ordine di tempo
    std::vector<Botto> botti;          // scoppi e vampe di bocca, in ordine di tempo: chi disegna li legge
    std::vector<Impatto> impatti;
    struct Barella { int chi = -1, capo = -1, coda = -1, tappa = 0; double tempo = 0, quota = 0.10, prua = 0, fatti = 0; V3 p; };      // tappa: 0 arrivano, 1 lo alzano, 2 camminano, 3 lo posano
    std::vector<Barella> barelle;
    Sangue sangue;                     // per terra e per aria
    void sanguina(double dt);          // terra.cpp
    struct Buca { V3 p; double lavoro; int chi; double nata = 0; double r() const { return 0.35 * std::cbrt(lavoro / 2e4); } };
    std::vector<Buca> buche;           // dove un aereo è entrato nella terra
    struct Rogo { V3 p; double r; int chi; double nato = 0; };
    std::vector<Rogo> roghi;           // la terra bruciata sotto chi arde
    std::vector<Orma> segni, vecchi;  // nati in questa scena; trovati già fatti
    std::vector<Cicatrice> cicatrici;  // gli uni e gli altri, per chi disegna il terreno
    std::vector<int> antichi, vecchi_mezzi;   // corpi e mezzi che erano già lì, distrutti
    std::vector<Cicatrice> terreno() const;   // tutto quello che si vede per terra, roghi e buche compresi
    void segna(Orma s);               // segni.cpp
    void cicatrizza(const Orma& s, double fresca);
    void macerie(const Cosa& c);
    struct Croce { int chi; int pallottole = 0, bombe = 0; V3 p; bool mezzo = false; };     // mezzo: un'ambulanza in marcia
    std::vector<Croce> croci;          // chi ha colpito un ospedale o un'ambulanza, e con che cosa
    struct Caduta { V3 p, v; double kg; int chi; Ordigno che = Ordigno::schegge; double esplosivo = 0.18; };
    std::vector<Caduta> cadute;        // bombe in aria
    std::vector<Razzo> razzi;          // in volo
    struct Stella {                    // il colpo di una pistola Very: sale, arde pochi secondi, e lascia un filo di fumo
        static constexpr double DURA = 5.5;
        V3 p, v;
        double eta = 0;
        int colore = 0, chi = 0;       // 0 rossa, 1 bianca, 2 verde
        std::array<V3, 14> coda{};
        int punti = 0;
        double arde() const { return eta < DURA ? std::min(1.0, 4 * (DURA - eta) / DURA) : 0.0; }
    };
    std::vector<Stella> stelle;
    void spara_stella(const Velivolo& v, int colore);
    void volano_le_stelle();           // tattica.cpp
    struct Incendio {                  // la termite e il liquido di un'incendiaria, dove è caduta. L'acqua non la spegne, e intanto dà fuoco a quello che ha accanto
        V3 p;
        double r = 1.8, da = 0, dura = 170;
        int numero = 0;
        std::uint64_t seme = 1;
        enum class Che : std::uint8_t { termite, benzina, erba } che = Che::termite;
        double massimo = 1.8, cresce = 0;      // m, m/s
        double forza(double ora) const { return liscio(0, 1.5, ora - da) * liscio(dura, 0.6 * dura, ora - da); }
    };
    std::vector<Incendio> incendi;
    std::vector<V3> case_accese;       // dove stanno i fabbricati che bruciano
    void ogni_casa_accesa(const std::function<void(const Cosa&)>& f) const;      // incendi.cpp
    bool accendi_casa(V3 p, double quanto);
    void spandi(V3 p, double kg);      // benzina accesa per terra
    void accendi_erba(V3 p, double k);
    double secca(V3 p) const;          // 0–1: quanto è pronta a bruciare l'erba
    V3 vento_basso() const;
    int bersaglio = 0;                 // corpo su cui tira la contraerea
    double t = 0;
    struct Centro { double t; int tiratore, colpito, parti; double energia; V3 p; bool moschetto = false; };   // chi ha preso chi
    std::vector<Centro> centri;
    Raggi raggi;                       // le radiografie di chi si osserva
    bool a_caccia = true;              // chi sta a terra teme gli aerei nemici; falso: li ignora

    int metti(Velivolo v, V3 pos, double prua, double velocita, double beccheggio = 0);
    const Pilota& osservatore_di(int numero) const;
    const Pilota& uomo_di(int numero, int posto) const;      // chi sedeva a quel posto, anche se il pezzo di aereo in cui stava si è staccato
    const Pilota& pilota_di(int numero) const;   // il pilota resta lui, anche se ora sta su un rottame
    int metti_mezzo(Mezzo m, V3 suolo, double prua);
    int metti_uomo(Uomo u, V3 suolo, double prua);
    void equipaggia(int mezzo, bool truppa = true);        // un uomo per ogni posto
    int schiera(Divisa d, int quanti, V3 da, V3 a, std::uint64_t seme);   // un drappello in marcia
    int schiera(Divisa d, int quanti, Percorso via, std::uint64_t seme);  // idem, lungo una strada
    void manda(int mezzo, const Percorso& via, double velocita);          // chi guida segue la strada fino in fondo
    int metti_pallone(Pallone p);
    int metti_ponte(Ponte p);
    int metti_nido(V3 dove, bool nostro, double prua, std::uint64_t seme);
    Bagnato bagnato(double x, double y) const;                   // asciutto, fango, pozza o acqua, adesso
    void granata(V3 p, double kg, double ferro = -1, V3 arrivo = {}, bool ritardo = false);  // uno scoppio a terra: onda e schegge vere
    void passo();
    void avanza(double secondi, const std::function<void(Scena&)>& comanda = {});

private:
    void urti(std::vector<Velivolo>& nuovi);   // urti.cpp
    double scontro_ = -1e9, ramo_ = -1e9;
    void serve_nidi(double dt);        // bersagli.cpp
    void serve_blindate(double dt);    // blindata.cpp
    void volano_i_razzi();             // razzi.cpp
    void addosso_ai_palloni(double dt);
    void cose(double dt);
    void arde(std::vector<Cosa>& gruppo, bool& ancora, double dt);
    void salta(Cosa& c);
    void scoppia_fusto(Cosa& c);       // incendi.cpp
    void contagio(double dt);
    void cammina_il_fuoco(double dt);
    void ardono_le_case(double dt);
    void bruciano_le_piante(V3 p, double r);
    void incendiarie(double dt);
    void marcia(double dt);            // le colonne e i treni sulle loro strade
    void spara_gli_ordini();
    struct Fuoco_ { std::size_t quale; int fatti = 0; double prossimo = 0; int retro = -1; };
    std::vector<Fuoco_> aperti_;
    std::size_t letto_ = 0;            // ordini già guardati
    void retro(double dt);             // le retrovie: chi si avvicina le trova, e le batterie sparano
    Casuale altrove_{4711};            // i dadi di chi non c'entra con la missione
    void brucia_la_terra(double dt);   // segni.cpp
    void scoppio_sulle_cose(V3 p, double kg);
    bool colpo_sulle_cose(Colpo& c, double corsa);
    int dal_plotone(Cosa& c, int i);                                 // l'uomo che ne nasce, o −1
    bool ferisce_uno(std::size_t chi, Colpo& c, double corsa);
    void spruzza(const Uomo& u, std::size_t da, V3 dir);
    void scoppio_su_uno(std::size_t chi, V3 p, double kg, bool in_piedi);
    bool ferisce_bestia(Cosa& o, Colpo& c, double corsa);
    void scoppio_sulle_bestie(Cosa& c, V3 p, double kg);
    void curano(Cosa& c, double dt);
    // condotta.cpp
    V3 alle_retrovie(V3 p, bool ital) const;
    void fucileria(const Cosa& c, bool ital, double dt);
    Cosa* plotone_di(const Uomo& u);
    int chiama_un_compagno(const Uomo& f);
    void condotta(double dt);
    double condotta_ = 0;
    bool nostro() const { return raggi.osserva >= 0 && (tira_ == raggi.osserva || di_ == raggi.osserva); }
    int di_ = -1, staccati_ = 0;
    bool colpo_in_campagna(V3 p) const;
    void sulla_croce(V3 p, bool mezzo, bool bomba);
    int tira_ = -1;                            // chi ha sparato o sganciato quello che si sta contando
    Impatto::Su su_ = Impatto::Su::terra;      // di che cos'era fatto quello che l'ultima palla ha preso
    void urti_in_campagna(std::vector<Ostacolo>& r, const Velivolo& x, std::vector<std::pair<Cosa*, Verde>>& chi);
    long passi_ = 0;
    void terra();
    void pensa();
    bool attraversa(Traccia& c, double corsa);
    std::size_t letti_ = 0;            // botti già fatti scoppiare
    long giro_ = 0;
};

struct Automatico {
    double quota = 1000, prua = 0, velocita = 40;   // prua in radianti, dall'est, antioraria
    double scesa = 5.0;            // m/s: quanto in fretta si scende a una quota più bassa
    double rollio = 0;
    bool tieni_rollio = false;
    Comandi comanda(const Velivolo& v);
    Comandi decolla(const Velivolo& v, double prua_pista, double suolo) const;   // coda su, corsa dritta, stacco, salita
    bool in_volo(const Velivolo& v, double suolo) const { return !v.a_terra && v.pos.z - suolo > 45; }   // il decollo è finito
    Comandi rientra(const Velivolo& v, const Base& b);     // giro largo, finale contro vento, atterraggio accanto alla T
    Comandi ammarato(const Velivolo& v, double rotta) const;      // un idrovolante, dal contatto con l'acqua a quando si ferma
    int tratto() const { return tratto_; }
    void ricomincia_giro() { tratto_ = 0; }
    Comandi plana(const Velivolo& v, Scena& s, const Base* base, bool spinge = false);      // il motore non ce la fa: si sceglie un campo e ci si arriva. spinge: qualche giro lo dà ancora
    double sopra = 130;            // m: quanto si vuole passare alti sopra i monti
    bool scansa_ = false;          // sta girando al largo di un monte che non riesce a scavalcare
    static double stacco(const Velivolo& v);               // m/s: sotto, le ali non reggono il peso
    Comandi atterra(const Velivolo& v, double suolo, double mano = 1) const;   // motore spento, richiamata, coda bassa, barra al petto dopo il contatto
    Comandi mitraglia(const Velivolo& v, V3 bersaglio, double tiro = 420);   // picchia sul bersaglio, spara, e richiama prima di finirci dentro
private:
    double integ_ = 0;
    int tratto_ = 0;               // del rientro: 0 verso il campo, 1 in asse, 2 finale, 3 a terra
    bool forte_ = false;           // vento forte in finale, di fronte o di fianco: si scende col motore e si posano le ruote
    double mosso_ = 0, peso_ = 0.0, storto_ = 0.0, affanno_ = 0.0, spinta_ = 0;             // rad, la deriva in finale: col vento di traverso si tocca veloci, sulle ruote, a coda alta
    bool sale_ = false;
    struct Monte { int fra = 0; double quota = -1e9, di_lato = 0, rotta = 0; } monte_;       // quello che c'è davanti, guardato una o due volte al secondo; di_lato: quanto si è scelto di girare, col segno
    void guarda_i_monti(const Velivolo& v);
public:
    struct Planata { V3 p, av{1, 0, 0}; double mezzo = 100, voto = -1e9, rende = 7.0, muso = -0.09, scende = -4, corre = 35, lontano = 700; int provati = 0, lato = 0, scivola = 0; bool finale = false; } planata_;
    const Planata& campo_scelto() const { return planata_; }      // rende: metri avanti per ogni metro giù
};

}  // namespace kots
