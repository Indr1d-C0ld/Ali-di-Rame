#pragma once
// Il libro dei duelli: gli scontri veri, da rivolare dal posto di uno qualunque di quelli che c'erano, e la sfida libera a chi si vuole. Senza SDL.
// Si dice sempre che cosa viene dalle fonti e che cosa abbiamo dovuto mettere noi. Com'era andata davvero si legge dopo averlo volato.

#include <map>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/carta.hpp"
#include "grafica/modello.hpp"
#include "grafica/tavolozza.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/sortita.hpp"
#include "suono/quadro.hpp"

namespace kots {

class LibroDeiDuelli {
public:
    enum class Tasto { su, giu, prima, dopo, foglio, voce_prima, voce_dopo };
    enum Voce { aereo, giorno, come, quota, gregari, VOCI };
    explicit LibroDeiDuelli(std::string percorso);
    void premi(Tasto k);
    bool clicca(int x, int y);         // vero: si parte
    void rotella(double d) { premi(d > 0 ? Tasto::su : Tasto::giu); }
    void avanza(double dt);
    void disegna(Tela& t);
    Ordine ordine() const;             // quello che si è scelto
    bool mostra(const std::string& nome);      // la pagina della sfida a quel pilota; falso: non ce n'è nessuna
    void segna(const Partita& p) { conti_.aggiungi(p); }
    bool sfide() const { return sfide_; }
    int righe() const { return static_cast<int>(sfide_ ? assi_.size() : Duelli::tutti().v.size()); }
    const Sfida& sfida() const { return s_; }
    const LibroDuelli& conti() const { return conti_; }
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }

private:
    struct Zona { Rettangolo r; int che = 0, id = 0; };        // 0 riga, 1 foglio, 2 posto, 3 voce indietro, 4 voce avanti, 5 si parte
    struct Asso { int chi; std::vector<Occasione> quando; };
    LibroDuelli conti_;
    std::vector<Asso> assi_;
    bool sfide_ = false;
    std::string avviso_;               // perché quel pilota non si può sfidare
    int quale_ = 0, lato_ = 0, asso_ = 0, voce_ = 0, cima_ = 0, cima_scontri_ = 0;
    Sfida s_;
    double t_ = 0, fermo_ = 0;
    std::vector<Zona> zone_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere titolo_, stampo_, grande_, medio_, piccolo_, macchina_;
    Tela tavolo_, carta_;
    int carta_di_ = -1;
    Inquadratura vista_;
    std::map<std::string, Tela> foto_;
    std::map<int, Modello> modelli_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;

    void rumore(Specie s, double p, double fr = 300);
    void scegli(int riga), cambia(int d), sistema();
    void primo_posto();
    const Occasione* occasione() const;
    std::string chiave() const;        // della fotografia che serve
    void fotografa();
    void linguette(Tela& t), pagina_scontri(Tela& t), pagina_sfide(Tela& t), scheda_scontro(Tela& t), scheda_sfida(Tela& t);
    int confronto(Tela& t, int y, int noi, int loro, int quando);
    int stampa(Tela& t);               // la fotografia; torna la prima riga libera sotto
    int scrive(Tela& t, const Carattere& c, int y, const std::string& s, std::uint8_t col, int al_piu = 99, int passo = 0);
};

}  // namespace kots
