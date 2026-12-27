#pragma once
// La prova dei comandi, come prima di ogni volo: si muovono barra e pedaliera e si guarda che le superfici rispondano dalla parte giusta. Intanto si assegna ogni funzione. Senza SDL.

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "grafica/tavolozza.hpp"
#include "leve.hpp"
#include "nucleo/campo.hpp"
#include "topo.hpp"
#include "suono/quadro.hpp"

namespace kots {

class BancoLeve {
public:
    enum class Tasto { su, giu, prima, dopo, scegli, toglie, campo, calibra, salva, esci, inverti, archivio, guida, nuovo, vuoto, rinomina, importa, esporta, cartella, cancella };
    enum class Chiede { niente, importa, esporta, cartella };       // cose che sa fare solo chi ha le finestre del sistema
    BancoLeve(Leve& l, int aereo = 0, Topo* topo = nullptr, std::string dove_topo = {});
    bool premi(Tasto k);           // falso: si è chiuso
    void clicca(int x, int y);
    Chiede chiede() { return std::exchange(chiede_, Chiede::niente); }
    bool scrive() const { return stato_ == Stato::nome; }
    bool in_archivio() const { return stato_ == Stato::archivio; }
    bool guida() const { return guida_ >= 0; }
    void scrivi(const std::string& s);
    void ricevi(const std::string& percorso);          // un profilo da fuori
    void esporta(const std::string& percorso);
    std::string nome_proposto() const;
    const std::string& cartella() const { return leve_.cartella(); }
    void avvisa(std::string s) { di(std::move(s)); }
    void rotella(double giri);
    void vai(int voce);            // porta la scelta su una riga; le ultime tre sono del topo
    static int voci();
    void avanza(double dt);
    void disegna(Tela& t);
    void aereo(int a);
    const Tavolozza& tavolozza() const { return pal_; }
    const QuadroSonoro& suono() const { return suono_; }
    int quale() const { return quale_; }
    bool aspetta() const { return stato_ == Stato::aspetta; }
    const std::string& avviso() const { return avviso_; }

private:
    enum class Stato { fermo, aspetta, estremi, centro, archivio, nome };
    Chiede chiede_ = Chiede::niente;
    int guida_ = -1;               // a che punto è chi si fa guidare
    int riga_ = 0, cima_ = 0, butta_ = -1, da_ = -1;   // l'archivio; da_: da quale si copia, −1 da niente, −2 si cambia nome
    std::string penna_;
    bool lascia_ = false;          // la guida aspetta che si lasci andare
    std::vector<int> scaffale() const;                 // i propri prima, poi quelli del gioco
    bool premi_archivio(Tasto k);
    void prossimo_della_guida();
    void disegna_archivio(Tela& t);
    Leve& leve_;
    Topo* topo_;                   // le sue righe si cambiano e si salvano subito, anche senza apparecchi
    std::string dove_topo_;
    int del_topo() const;          // 0, 1, 2 sulle righe del topo; negativo altrove
    void segui();
    int aereo_ = 0, quale_ = 0, voce_ = 1, prima_riga_ = 0, campo_ = 0, preset_ = -1;
    Stato stato_ = Stato::fermo;
    double t_ = 0, scade_ = 0, avviso_t_ = 0;
    std::string avviso_;
    std::vector<double> basso_, alto_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere grande_, medio_, piccolo_, macchina_, titolo_;
    Tela tavolo_, vivo_;
    std::unique_ptr<Pittore> p_;
    std::unique_ptr<Velivolo> v_;
    std::unique_ptr<Modello> m_;
    std::vector<Base> basi_;
    Arredi arredi_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;
    Tasti ora_;
    double gas_ = 0;
    void rumore(Specie s, double p, double f = 300);
    void di(std::string s) { avviso_ = std::move(s), avviso_t_ = 4; }
    Leve::Attaccata* mia();
    const Profilo& profilo() const;    // quello dell'apparecchio, o quello che si sfoglia se non c'è niente attaccato
    void assegna(Presa p);
    void regola(int d);
    void apparecchio(Tela& t, Rettangolo r);
    void risposta(Tela& t, Rettangolo r);
};

}  // namespace kots
