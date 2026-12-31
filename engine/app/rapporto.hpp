#pragma once
// Il rapporto di volo: sul tavolo del comando la carta con tutta la rotta, che si ripercorre; i momenti da ricordare in un riquadro,
// ognuno con la sua cartolina; a destra che cosa facevano l'aereo e il motore in quell'istante; sotto, la linea del tempo. Senza SDL.

#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/carta.hpp"
#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "grafica/raggi.hpp"
#include "lastre.hpp"
#include "nucleo/registro.hpp"
#include "suono/quadro.hpp"

namespace kots {

struct Fermo {                     // la scena com'era in un momento: aerei, rottami, fumo. Da qui si dipinge la cartolina
    double t = 0;
    std::vector<Velivolo> corpi;   // il primo è il nostro
    int lui = 0, chi = 0;          // dov'è l'avversario fra i corpi, e chi è nel registro; 0: non c'è
    Fumi fumi;
    std::vector<Chiazza> buche;
    std::vector<Base> basi;        // il campo di volo, se è lì sotto, e chi c'era
    std::vector<Uomo> uomini;
    std::deque<Mezzo> mezzi;
    std::deque<Pallone> palloni;
    std::vector<Ponte> ponti;
    std::vector<Nido> nidi;
    std::vector<Sommergibile> sommergibili;
    std::vector<Lancio> lanci;
    std::vector<Manifestini> fogli;
    std::vector<Razzo> razzi;
    std::vector<Scena::Telo> teli;
    std::vector<Lume> lumi;
    std::vector<Faro> fari;
    const Suolo* suolo = nullptr;
    V3 vento;
    Meteo meteo;
    static Fermo di(const Scena& z, const Fumi& f, const Registro& r, V3 mira = {});
    static double attesa(Azione a);   // un attimo dopo il fatto la fotografia dice di più
};

struct Terra {                     // il terreno di quella giornata: quello che c'era già, e quello che è successo, ognuno al suo secondo
    std::vector<Cicatrice> cicatrici;
    std::vector<std::pair<double, Orma>> cose;   // case e alberi
    std::vector<Scena::Radura> radure;           // dove gli alberi non c'erano: il prato scelto, i pezzi, le strade
    std::vector<Retrovia> retrovie;              // com'erano ridotte alla fine; vuoto: si rifanno dal giorno
};

class Rapporto {
public:
    enum class Tasto { pausa, avanti, indietro, veloce, lento, foglio, vicino, lontano, capo, fine, lastre, raggi };
    Rapporto(Registro r, std::vector<Fermo> f, const Tavolozza& pal);
    void terreno(Terra t);         // senza, la campagna del replay è intatta
    void raggi(std::vector<Radiografia> x, std::map<std::string, Sagoma> s, SezioneX::Quanto q);      // le sezioni dei nostri colpi a segno: una pagina in più
    void premi(Tasto k);
    void clicca(int x, int y);
    void avanza(double dt);
    void disegna(Tela& t);
    void vai(double t);
    double t() const { return t_; }
    int scelto() const { return scelto_; }
    bool in_moto() const { return moto_; }
    double passo() const;
    int foglio() const { return foglio_; }
    int fogli() const { return (r_.missione.c_e() ? 4 : 3) + (raggi_.empty() ? 0 : 1); }
    int pagina() const { return foglio_ - (r_.missione.c_e() ? 1 : 0); }           // −1 la missione, 0 il rapporto, 1 la telemetria, 2 i momenti, 3 i raggi X
    const Registro& registro() const { return r_; }
    const QuadroSonoro& suono() const { return suono_; }   // il tavolo: carta, timbro, matita, e il fronte lontano
    const Tela& cartolina(int k);  // dipinta la prima volta che serve
    static void figurina(Tela& t, int x, int y, Azione a, int ingrandisci, std::uint8_t inchiostro, std::uint8_t colore);
    struct Riquadro { int x = 0, y = 0, px = 0, py = 0, k = 0; };   // sulla carta: dove sta e che punto indica
    const std::vector<Riquadro>& riquadri() const { return riquadri_; }

private:
    Registro r_;
    std::vector<Fermo> fermi_;     // uno per momento
    Tavolozza pal_;
    Carattere grande_, medio_, piccolo_, macchina_, stampo_;
    double t_ = 0;
    bool moto_ = true;
    int passo_ = 2, foglio_ = 0, vicino_ = 0, scelto_ = -1;
    double cartolina_da_ = -1e9;   // da quando è in vista, tempo vero
    double vero_ = 0;
    Inquadratura vista_;
    Tela carta_;                   // la carta senza la rotta, rifatta solo quando cambia l'inquadratura
    bool carta_ok_ = false;
    std::vector<Riquadro> riquadri_;
    std::map<int, Tela> cartoline_;
    std::vector<Radiografia> raggi_;
    std::map<std::string, Sagoma> sagome_;
    SezioneX::Quanto quanto_ = SezioneX::Quanto::tutto;
    SezioneX sezione_, sezione_corpo_;
    int lastra_ = 0, ferito_ = 0;                  // quale si guarda, e quale dei suoi
    double lastra_da_ = 0;
    void scegli_lastra(int k);
    void disegna_raggi(Tela& t);
    std::unique_ptr<TavoloLastre> foto_;           // le lastre sul tavolo dell'interprete: nullo finché non servono
    std::vector<Retrovia> foto_retro_;
    Campagna foto_viva_;
    Arredi foto_arredi_, foto_campi_;
    TavoloLastre* lastre();
    int provino_largo() const;
    Rettangolo casella(int i) const;
    void dipingi_lastra(Tela& q, const Lastra& l, const Occhio& o);
    bool sul_tavolo() const { return foto_ && foto_->aperto() && pagina() == -1; }
    std::map<std::string, Modello> modelli_;
    Tela tavolo_, vivo_;
    std::unique_ptr<Pittore> pv_;
    std::unique_ptr<Riporto> riporto_;             // di notte il quadro vivo si dipinge coi suoi colori, poi si riporta su quelli del tavolo
    double tinta_ = -1;
    std::vector<Base> basi_;
    Arredi arredi_;
    Terra terra_;
    Crateri linea_;                // le buche della linea, meno quelle colmate
    Campagna viva_;                // coi danni delle prime «messe_» cose
    std::size_t messe_ = 0;
    const Campagna* campagna_a(double t);
    bool sgombro(V3 da, V3 a);
    bool rasa_ = false;                          // le radure sono già aperte in viva_
    Fumi scia_;
    double scia_t_ = -1;
    double x0_ = 0, y0_ = 0, x1_ = 0, y1_ = 0;   // quanto spazio copre la rotta

    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;  // da consegnare al prossimo quadro
    int posata_ = -1;              // l'ultima cartolina che ha fatto rumore
    void rumore(Specie s, double p, double tra = 0);
    void senti();
    void inquadra();
    void disponi();
    void segui();
    void posa_tavolo();
    void disegna_rotta(Tela& t);
    void disegna_riquadri(Tela& t);
    void disegna_cartolina(Tela& t);
    void disegna_vivo(Tela& t);
    void disegna_foglio(Tela& t);
    void disegna_tempo(Tela& t);
    Fermo ricostruito(double t);   // da un registro riletto dal disco: aerei interi, nelle posizioni vere
    const Modello& modello(const Velivolo& v);
    Velivolo com_era(double t, bool lui);
};

}  // namespace kots
