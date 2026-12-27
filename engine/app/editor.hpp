#pragma once
// Il tavolo delle missioni: l'elenco di quelle che ci sono, e la carta su cui se ne disegnano di nuove. Quello che si vede è già il file che si salva. Senza SDL.
// Tutto si fa col topo, e tutto si fa anche coi soli tasti: per posare una cosa sulla carta c'è una crocetta che si muove con le frecce.

#include <functional>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/carta.hpp"
#include "grafica/tavolozza.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/scenario.hpp"
#include "nucleo/sortita.hpp"
#include "suono/quadro.hpp"

namespace kots {

class TavoloMissioni {
public:
    enum class Tasto { su, giu, prima, dopo, meno, piu, foglio, foglio_prima, apri, esci, cancella, toglie, nuova, modifica, annulla, rifai, salva, vola, esporta, importa, copia, incolla, cartella, avvicina, allontana, carta_su, carta_giu, carta_sinistra, carta_destra };
    enum class Fa { niente, chiudi, vola, esporta, importa, cartella, copia, incolla };
    enum Foglio { missione, voi, voli, terra, scopi, eventi, FOGLI };

    TavoloMissioni(std::string cartella, std::string libro);

    Fa premi(Tasto k);
    Fa premuto(int x, int y, bool destro);
    void mosso(int x, int y);
    void lasciato();
    Fa rotella(int x, int y, double giri);
    bool scrive() const { return scrive_; }             // la tastiera sta dando lettere
    void scrivi(const std::string& s);
    void avanza(double dt);
    void disegna(Tela& t);

    bool ricevi(const std::string& testo);              // una missione arrivata da fuori: entra fra le proprie. Falso: non si capisce, e si legge perché
    bool ricevi_file(const std::string& percorso);
    std::string da_copiare() const;                     // quella che si ha davanti, com'è nel file
    std::string nome_proposto() const;
    bool esporta(const std::string& percorso);
    void avvisa(std::string s) { avviso_ = std::move(s), avviso_t_ = 6; }
    Ordine ordine() const;
    void segna(const Partita& p);                       // tornati: e se la storia va avanti, la prossima è già sotto il dito
    const std::string& percorso_scelto() const { return elenco_[static_cast<std::size_t>(quale_)].percorso; }

    bool in_carta() const { return in_carta_; }
    int foglio() const { return foglio_; }
    int quante() const { return static_cast<int>(elenco_.size()); }
    const Scenario& scenario() const { return in_carta_ || elenco_.empty() ? m_ : elenco_[static_cast<std::size_t>(quale_)].s; }
    const std::string& avviso() const { return avviso_; }
    const std::string& cartella() const { return dove_; }
    bool da_salvare() const { return in_carta_ && m_.a_testo() != salvata_; }
    const Tavolozza& tavolozza() const { return pal_; }
    const QuadroSonoro& suono() const { return suono_; }

private:
    enum class Da : std::uint8_t { vostra, gioco, mod };
    struct Voce { Scenario s; std::string percorso, guasto, mod; Da da = Da::vostra; };
    struct Riga {
        std::string nome, valore, spiega;
        std::function<void(int)> cambia;                // di uno, o di dieci
        std::function<void()> apri;
        std::string* testo = nullptr;
        std::size_t lettere = 0;
    };
    enum class Cosa : std::uint8_t { niente, voi, tappa, volo, tappa_volo, roba, riva, scopo, evento };
    struct Preso { Cosa c = Cosa::niente; int i = 0, k = 0; bool operator==(const Preso&) const = default; };
    enum class Posa : std::uint8_t { no, tappa, volo, tappa_volo, roba };
    struct Zona { Rettangolo r; int che = 0, id = 0; };
    enum { Z_VOCE, Z_TASTO, Z_LINGUA, Z_RIGA, Z_MENO, Z_PIU, Z_GUASTO };

    std::string dove_;
    LibroDuelli conti_;
    std::vector<Voce> elenco_;
    int quale_ = 0, cima_ = 0;
    // --- la missione sulla carta
    bool in_carta_ = false;
    Scenario m_;
    std::string percorso_, salvata_;                    // percorso_: vuoto, non ha ancora un file
    std::vector<Scenario> prima_, poi_;                 // per tornare indietro
    int ultima_chiave_ = -1;
    double ultima_t_ = -9;
    std::vector<Scenario::Guasto> guasti_;
    int foglio_ = missione, riga_ = 0, cima_r_ = 0, quale_di_[FOGLI]{}, tappa_ = 0;
    Scenario::Roba::Che ultima_roba_ = Scenario::Roba::Che::deposito;
    Posa posa_ = Posa::no;
    double cx_ = 0, cy_ = 0;                            // la crocetta, sulla tela
    Preso preso_;                                       // trascinato
    bool trascina_carta_ = false, mosso_ = false;
    int px_ = 0, py_ = 0;
    bool scrive_ = false;
    std::string penna_;
    double sicuro_t_ = 0;
    int sicuro_ = 0;                                    // 1 lasciare senza salvare, 2 buttare via

    double t_ = 0, avviso_t_ = 0;
    std::string avviso_;
    std::vector<Zona> zone_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere titolo_, stampo_, grande_, medio_, piccolo_, macchina_;
    Tela legno_, carta_, piccola_;
    Inquadratura vista_, vista_piccola_;
    double carta_cx_ = 1e18, carta_cy_ = 0, carta_mpp_ = 0;
    int piccola_di_ = -1;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;

    int seguito(int di, const std::string& nome) const; // il posto in elenco; −1
    void rumore(Specie s, double p, double fr = 300);
    void rileggi(const std::string& mostra = "");
    void apri_carta(Scenario s, std::string percorso);
    void inquadra(Inquadratura& v, const Scenario& s) const;
    void tocca(int chiave = -1);                        // prima di cambiare qualcosa
    void cambiata();                                    // dopo
    void indietro(std::vector<Scenario>& da, std::vector<Scenario>& a);
    bool salva();
    bool chiede(int che, const std::string& frase);
    int quanti_in(int foglio) const;
    int& scelto(int foglio) { return quale_di_[static_cast<std::size_t>(foglio)]; }
    std::vector<Riga> righe();
    void muovi_riga(int d), regola(int d), apre_riga(), vai_a(const Preso& p);
    void aggiunge(), toglie();
    void posa(V3 p);
    std::vector<std::pair<Preso, V3>> punti() const;
    Preso sotto(int x, int y) const;
    void sposta(const Preso& q, V3 p);
    void sistema(Scenario::Roba& r, bool nuova);
    void zoom(double quanto, double x, double y);
    void carta_dentro();
    Fa tasto(int id);
    int bottone(Tela& t, int x, int y, const char* s, int id, bool acceso = true);
    void disegna_missione(Tela& t, const Inquadratura& v, const Scenario& s, bool viva);
    void pagina_elenco(Tela& t), pagina_carta(Tela& t), pannello(Tela& t);
};

}  // namespace kots
