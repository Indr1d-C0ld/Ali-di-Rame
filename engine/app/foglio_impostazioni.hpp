#pragma once
// Il foglio delle impostazioni (F10, da dovunque) e quello della pausa. A destra si vede che cosa cambia, mentre lo si cambia. Senza SDL.

#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "impostazioni.hpp"
#include "nucleo/dati.hpp"
#include "suono/quadro.hpp"

namespace kots {

// Quello che c'era sotto quando si è aperto un foglio, coi colori della carta
Tela sotto_i_fogli(const Tela& t, const Tavolozza& sua, const Tavolozza& pagina);

class FoglioImpostazioni {
public:
    enum class Tasto { su, giu, prima, dopo, foglio, foglio_prima, apri, toglie, serie, tutte_di_serie, pagina_su, pagina_giu, esci };
    enum class Fa { niente, chiudi, leve, cartella_mod, riavvia };
    enum Foglio { schermo, suoni, comandi, tasti, gioco, interfaccia, mod, FOGLI };
    FoglioImpostazioni(Impostazioni& i, std::string cartella_mod, const Tela& sotto);

    Fa premi(Tasto k);
    Fa clicca(int x, int y);
    void rotella(int x, double giri);
    void mostra_guasti();                                      // il foglio delle mod, sulla prima che non regge
    bool aspetta_tasto() const { return aspetta_ > 0; }        // il prossimo tasto va a premuto()
    void premuto(int codice);                                  // −1: ci si è ripensato
    void avanza(double dt);
    void disegna(Tela& t);
    void forma(double f) { forma_ = f; }                       // larghezza su altezza della finestra
    void volo_in_corso(bool si) { volo_ = si; }
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }
    int foglio() const { return foglio_; }
    int riga() const { return riga_; }
    int righe() const { return static_cast<int>(voci_.size()); }
    const std::string& avviso() const { return avviso_; }
    const std::vector<Mod>& mod_viste() const { return mod_; }
    bool cambiate_le_mod() const;                              // diverse da quelle con cui il gioco è partito

private:
    struct Voce {
        enum class Che { regola, comando, mod, azione, titolo } che = Che::regola;
        int n = 0;
        std::string nome;
    };
    enum Azione { alle_leve, tasti_di_serie, mod_esempio, mod_cartella, mod_rileggi, mod_dati, mod_riavvia };
    Impostazioni& i_;
    std::string dove_mod_;
    std::vector<Mod> mod_;
    dati::Elenco elenco_;
    std::vector<std::string> partite_;                         // le cartelle accese all'avvio
    std::vector<std::string> schede_;                          // i file di serie che si possono guardare e copiare
    int scheda_ = 0, scorri_scheda_ = 0;
    std::vector<std::string> testo_scheda_;
    std::vector<Voce> voci_;
    int foglio_ = schermo, riga_ = 0, prima_ = 0;
    double t_ = 0, aspetta_ = 0, avviso_t_ = 0, sicuro_t_ = 0, forma_ = 16.0 / 9, lancetta_ = 0;
    int sicuro_ = -1;                                          // si è chiesto «sicuri?» di questo
    bool volo_ = false;
    std::string avviso_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere grande_, medio_, piccolo_, macchina_, titolo_;
    Tela tavolo_, foto_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;
    int prova_ = -1;                                           // la famiglia che si sta facendo sentire
    double prova_t_ = 0;

    void elenca();
    void leggi_mod();
    void leggi_scheda();
    void di(std::string s) { avviso_ = std::move(s), avviso_t_ = 5; }
    void rumore(Specie s, double p, double f = 300, double tra = 0);
    void salva();
    void vai(int r);
    void muovi(int d);
    Fa regola(int d);
    Fa apri();
    void accendi(int m, bool si);
    void sposta(int m, int d);
    bool chiede_conferma(int che, const std::string& frase);
    const Voce* voce() const { return riga_ >= 0 && riga_ < righe() ? &voci_[static_cast<std::size_t>(riga_)] : nullptr; }
    void controllo(Tela& t, int y, const Voce& v, bool qui);
    void figura(Tela& t, Rettangolo r);
    void figura_schermo(Tela& t, Rettangolo r);
    void figura_suoni(Tela& t, Rettangolo r);
    void figura_topo(Tela& t, Rettangolo r);
    void figura_tastiera(Tela& t, Rettangolo r);
    void figura_orologio(Tela& t, Rettangolo r);
    void figura_scritte(Tela& t, Rettangolo r);
    void pagina_mod(Tela& t, Rettangolo r);
};

class FoglioPausa {
public:
    enum class Fa { niente, riprendi, impostazioni, leve, enciclopedia, albo, rapporto, da_capo, ordini, esci };
    FoglioPausa(const Tela& sotto, const std::string& che_volo, bool si_ricomincia);
    void muovi(int d);
    Fa apri() const { return VOCI[static_cast<std::size_t>(quale_)].fa; }
    Fa clicca(int x, int y);
    void avanza(double dt);
    void disegna(Tela& t);
    const Tavolozza& tavolozza() const { return pal_; }
    const QuadroSonoro& suono() const { return suono_; }

private:
    struct Riga { const char *nome, *spiega; Fa fa; };
    static const std::array<Riga, 9> VOCI;
    Tela sotto_;
    std::string volo_;
    bool ricomincia_;
    int quale_ = 0;
    double t_ = 0;
    bool passo_ = false;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere medio_, piccolo_, titolo_;
    QuadroSonoro suono_;
};

}  // namespace kots
