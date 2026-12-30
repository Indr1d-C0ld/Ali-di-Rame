#pragma once
// L'ufficio del campo, la sera prima: si sceglie l'aereo e il compito, e il foglio dell'ordine di volo si batte a macchina da sé. Senza SDL.

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/carta.hpp"
#include "grafica/tavolozza.hpp"
#include "nucleo/sortita.hpp"
#include "suono/quadro.hpp"

namespace kots {

class Ordini {
public:
    enum class Tasto { su, giu, prima, dopo, mese_prima, mese_dopo };
    enum Voce { aereo, compito, giorno, ora, tempo, avversari, partenza, carico, settore, luogo, VOCI };
    explicit Ordini(int seme = 1);
    void premi(Tasto k);
    bool clicca(int x, int y);     // vero: si è firmato, si parte
    void avanza(double dt);
    void disegna(Tela& t);
    const Ordine& ordine() const { return o_; }
    int spazio() const { return corpo().resta; }      // pixel fra l'ultima riga e la firma del comandante: mai sotto zero
    void scegli(Voce v, int d);    // cambia una voce di d posti
    void imposta(int a, Compito c, int cielo, int chi, bool da_terra, std::uint64_t seme, int giorno = -1, double ora = -1, int carico = CARICO_DEL_COMANDO, Zona zona = Zona::piave);
    void guarda(std::vector<Retrovia> r, int giorno, std::vector<Disegno> comandi = {}, const Linea& linea = {});              // com'è il fronte quel giorno: i bersagli sono quelli che ci sono
    std::string ieri;              // che cosa è successo il giorno prima, in due parole: lo scrive chi conosce il fronte
    void passa_il_tempo(double durata);   // dopo una sortita di tante ore: la prossima è più tardi, o domani
    void prendi_carico(const Ordine& o) { o_.allestimento = o.allestimento, o_.carico = o.carico; }      // dal foglio di carico
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }

private:
    Ordine o_;
    std::vector<Retrovia> com_e_;
    int com_e_del_ = -1;
    std::vector<Disegno> comandi_;
    Linea linea_;
    const Disegno* vuole(int aereo) const;        // il comando davanti al campo di quell'aereo
    Zona zona_ = Zona::piave;                     // davanti a che pezzo di fronte
    int voce_ = 1;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere grande_, medio_, piccolo_, macchina_, stampo_, titolo_;
    Tela tavolo_, carta_;
    Inquadratura vista_;
    bool rifare_ = true;
    double vero_ = 0, battuto_ = 0, sentito_ = 0;         // da quando il foglio è nel rullo: i caratteri escono uno alla volta
    std::map<int, Tela> foto_;     // gli aerei, davanti alle loro tende
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;
    void rumore(Specie s, double p, double f = 300, double tra = 0);
    void riscrivi(Compito c, int a, int t, int n, bool terra, std::uint64_t seme, int giorno, double ora, int carico = CARICO_DEL_COMANDO);
    const Tela& foto(int a);
    void inquadra();
    struct Corpo { std::vector<std::string> cielo, comando, righe; const Carattere* con = nullptr; int y = 0, passo = 13, resta = 0; };      // come si impagina l'ordine: resta è lo spazio libero sopra la firma
    Corpo corpo() const;
    std::vector<std::string> foglio(const Carattere& con) const;
};

}  // namespace kots
