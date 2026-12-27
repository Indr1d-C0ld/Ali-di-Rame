#pragma once
// L'enciclopedia: un libro aperto sul tavolo del comando. A sinistra la tavola viva, che si gira, si ingrandisce e si smonta; a destra il testo, coi numeri presi dagli stessi
// fogli che fanno volare gli aerei e la loro provenienza: F una fonte, C un calcolo, S una stima dichiarata. Le voci sono file TOML: una cartella in più ne aggiunge o ne sostituisce. Senza SDL.

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/carta.hpp"
#include "grafica/tavolozza.hpp"
#include "suono/quadro.hpp"
#include "veduta.hpp"

namespace kots {

struct Dato { std::string nome, valore; char segno = ' '; };       // F, C, S
struct Capo { std::string titolo; std::vector<std::string> testo; };
struct Voce {
    std::string id, titolo, occhiello, capitolo, scheda;
    int ordine = 100;
    std::vector<Dato> dati;
    std::vector<Figurina> viste;
    std::vector<Capo> sezioni;
    std::vector<std::string> fonti, vedi;
    std::string dove;                  // la cartella da cui viene
    static Voce da_testo(const std::string& toml, const std::string& id, const std::string& dati = KOTS_DATI);   // lancia std::runtime_error, con che cosa non va
};
std::vector<Dato> righe_di_scheda(const std::string& scheda, const std::string& dati = KOTS_DATI);     // «aerei/hanriot_hd1», «mezzi/fiat_18bl»: numeri e provenienza letti dal foglio

struct Biblioteca {
    std::vector<Voce> voci;            // in ordine di capitolo, poi d'ordine, poi alfabetico
    std::vector<std::string> errori;
    static Biblioteca carica(const std::vector<std::string>& cartelle);       // l'ultima vince
    int trova(const std::string& id) const;                                  // −1: non c'è
};
const std::vector<std::string>& capitoli();

class Enciclopedia {
public:
    enum class Tasto { su, giu, prima, dopo, capitolo, capitolo_prima, vista, grande, pezzo_prima, pezzo_dopo, indice, cancella, esci };
    explicit Enciclopedia(const std::vector<std::string>& cartelle, const std::string& voce = "");
    bool premi(Tasto k);               // falso: si è chiuso
    void scrivi(const std::string& s); // nell'indice: si cerca
    void clicca(int x, int y);
    void trascina(int x, int y, double dx, double dy);
    void rotella(int x, int y, double d);
    void avanza(double dt);
    void disegna(Tela& t);
    bool apri(const std::string& id, int vista = 0);
    Tavolozza tavolozza() const { return v_ ? v_->tavolozza(pal_) : pal_; }
    const QuadroSonoro& suono() const { return suono_; }
    const Biblioteca& biblioteca() const { return b_; }
    const Voce& voce() const { return b_.voci[static_cast<std::size_t>(quale_)]; }
    int pagine() const { return static_cast<int>(pagine_.size()); }
    bool indice() const { return indice_; }
    bool ingrandita() const { return grande_; }
    const std::string& guasto() const { return guasto_; }                    // perché una figura non si apre

private:
    struct Riga { int tipo = 0; std::string a, b; char segno = ' '; };        // 0 testo, 1 titolo, 2 spazio, 3 fonte, 4 rimando, 5 dato
    struct Zona { Rettangolo r; int che = 0; std::string id; };              // 0 rimando o voce, 1 capitolo, 2 vista, 3 pagina
    Biblioteca b_;
    std::vector<std::string> cartelle_;
    int quale_ = 0, vista_ = 0, pagina_ = 0, dita_ = 0;
    bool indice_ = false, grande_ = false;
    double t_ = 0;
    std::string cerca_, guasto_;
    std::vector<std::vector<Riga>> pagine_;
    std::vector<Zona> zone_;
    std::unique_ptr<Veduta> v_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere titolo_, medio_, testo_, piccolo_;
    Tela libro_, quadro_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;
    void impagina();
    void figura(int k);
    void volta();                      // il fruscio della carta
    void scrivi_titolo(Tela& t, int x, int y, const std::string& s, std::uint8_t col) const;
    void linguette(Tela& t);
    void tavola(Tela& t);
    void pagina(Tela& t);
    void pagina_indice(Tela& t);
    int dati_a_sinistra() const;
};

}  // namespace kots
