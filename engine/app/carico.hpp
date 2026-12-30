#pragma once
// Il foglio di carico: benzina, nastri, pallottole, bombe, chi vola. A destra l'aereo coi pesi al loro posto, e quello che la fisica dice che ne verrà. Senza SDL.

#include <future>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/modello.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/sortita.hpp"
#include "suono/quadro.hpp"

namespace kots {

class FoglioDiCarico {
public:
    enum class Tasto { su, giu, prima, dopo, regola };
    enum Voce { benzina, nastri, miscela, dietro, bombe, razzi, pilota, sostegno, VOCI };
    explicit FoglioDiCarico(const Ordine& o, bool comanda = true);     // le bombe le decide chi comanda: un gregario porta quelle che gli danno
    void premi(Tasto k);
    bool clicca(int x, int y);         // vero: firmato, si torna indietro
    void avanza(double dt);
    void disegna(Tela& t);
    void aspetta();                    // che i conti siano finiti: per le prove
    const Ordine& ordine() const { return o_; }
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }

private:
    Ordine o_;
    bool comanda_ = true;
    Scheda s_;                         // di quel giorno, senza bombe scelte
    int voce_ = 0;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere grande_, medio_, piccolo_, macchina_, stampo_, titolo_;
    Tela tavolo_;
    std::unique_ptr<Velivolo> ora_;    // com'è adesso, per i pesi e per il disegno
    Tela figura_;
    struct Segno { int x, y; };
    Segno cg_{}, cg_regola_{};
    std::vector<std::pair<Segno, double>> taniche_;     // dove stanno, e quanto sono piene
    std::vector<Segno> cassette_, tubi_;
    Prestazioni regola_, scelta_;
    bool regola_pronta_ = false, scelta_pronta_ = false, da_rifare_ = false;
    std::future<Prestazioni> conto_regola_, conto_;
    double t_ = 0, km_ = 0;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;
    void rumore(Specie s, double p, double f);
    bool c_e(int v) const;             // su quell'aereo, in quel compito, si può scegliere?
    std::string valore(int v) const;
    int righe() const { return c_e(sostegno) ? VOCI : VOCI - 1; }      // il sostegno in più lo hanno in pochi: agli altri non se ne parla
    void rifai();
    void ritrai();
    void salita(Tela& t, int x, int y, int w, int h) const;     // quota e minuti: di regola, e così
    Velivolo fatto(bool di_regola) const;
};

}  // namespace kots
