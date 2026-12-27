#pragma once
// L'albo: tutti i piloti e gli osservatori del fronte, alleati e nemici, coi conti di quello che hanno fatto; i reparti; la cronaca di ogni giorno; il bilancio.
// Non c'è niente di scritto qui: si legge il mondo com'è a quell'ora (nucleo/fronte.hpp). Il ritratto lo fa la macchina fotografica del gioco, davanti all'aereo del reparto.

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/carta.hpp"
#include "grafica/figura.hpp"
#include "grafica/tavolozza.hpp"
#include "nucleo/classifica.hpp"
#include "nucleo/fronte.hpp"
#include "suono/quadro.hpp"

namespace kots {

class Albo {
public:
    enum class Tasto { su, giu, prima, dopo, foglio, foglio_prima, pagina_su, pagina_giu, capo, fine, parte, stato, apri, cancella, destino, esci };
    enum Foglio { piloti, primi, reparti, cronaca, bollettini, decisioni, bilancio, FOGLI };
    Albo(Fronte& f, std::string diario);
    bool si_sceglie = true;            // il destino si cambia solo dalla scrivania: a metà di una sortita chi è in volo deve restare chi è
    void apri();                       // il mondo è cambiato: si rifanno gli elenchi, e il dito resta dov'era
    bool premi(Tasto k);               // falso: si chiude
    void scrivi(const std::string& s); // si cerca un nome
    void clicca(int x, int y);
    void rotella(int x, int y, double d);
    void avanza(double dt);
    void disegna(Tela& t);
    void mostra(int persona);          // il suo foglio
    void vai(Foglio f);
    int persona() const { return chi_; }
    int righe() const;
    Foglio foglio() const { return foglio_; }
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }

private:
    enum class Colonna { nome, reparto, aereo, vittorie, scontri, voli, stato };
    struct Zona { Rettangolo r; int che = 0, id = 0; };        // 0 riga, 1 foglio, 2 colonna, 3 parte, 4 stato, 5 persona, 6 reparto, 7 giorno, 8 destino, 9 di chi sono i comandi, 10 gara, 11 solo chi è in forza
    Fronte& f_;
    std::string diario_, cerca_;
    Foglio foglio_ = piloti;
    Colonna per_ = Colonna::vittorie;
    int parte_ = 0, stato_ = 0;        // 0 tutte, poi una; 0 tutti, in forza, perduti, assi
    int chi_ = -1, quale_ = 0, giorno_ = 0, notizia_ = 0;
    Gara gara_ = Gara::vittorie;
    bool solo_ = false;                // nella classifica, solo chi può ancora volare
    std::vector<Piazza> piazze_;
    bool di_la_ = false;               // i comandi degli austro-ungarici
    int settore_ = 0;                  // quale comando, dalla foce ai monti
    const Disegno* comando(int posto) const;
    int cima_[FOGLI]{}, vita_ = 0;     // la prima riga che si vede; quante righe si è tornati indietro nella vita
    double t_ = 0, fermo_ = 0;
    std::vector<const Persona*> lista_;
    std::vector<int> elenco_;          // reparti che ci sono
    std::vector<const Notizia*> del_giorno_;
    struct Somma { int vinte = 0, voli = 0, persi = 0, forza = 0; };
    std::vector<Somma> somme_;         // per reparto
    std::vector<Zona> zone_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere titolo_, stampo_, grande_, medio_, piccolo_, macchina_;
    Tela tavolo_, carta_, affissi_;
    int carta_di_ = -1;                // che carta c'è già disegnata
    int linea_del_ = -1;               // di che giorno è la linea su quella carta
    Inquadratura vista_;
    std::map<int, Tela> foto_;
    std::map<std::string, Modello> modelli_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;

    void rumore(Specie s, double p, double fr = 300);
    void in_fila(), ordina(), giornata();
    int riga() const;
    void metti(int riga);
    void ritratto(const Persona& p);
    void linguette(Tela& t), pagina_piloti(Tela& t), pagina_reparti(Tela& t), pagina_cronaca(Tela& t), pagina_comandi(Tela& t), pagina_bilancio(Tela& t), pagina_primi(Tela& t), pagina_bollettini(Tela& t);
    void matricola(Tela& t, const Persona& p), scheda_reparto(Tela& t), scheda_notizia(Tela& t), scheda_comando(Tela& t), classifica(Tela& t), scheda_corsa(Tela& t), scheda_vero(Tela& t);
    void stendi_carta(Tela& t, Rettangolo r, int chiave, double cx, double cy, double mpp);
    void colonna(Tela& t, int x, int y, const std::string& s, Colonna c, Allinea a);
    void bottone(Tela& t, int& x, int y, const std::string& s, bool acceso, int che, int id);
};

}  // namespace kots
