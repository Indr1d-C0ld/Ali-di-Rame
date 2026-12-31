#pragma once
// Gli obiettivi: quello che si è fatto, volo dopo volo, in carriera e fuori. Si contano da soli e si annunciano mentre si vola.
// Il libro è un file solo, a cui si aggiunge in coda. Un volo lasciato a metà non conta; un obiettivo preso in quel volo resta.

#include <map>
#include <string>
#include <vector>

#include "nucleo/carriera.hpp"

namespace kots {

struct Pagelle;

enum class Icona : std::uint8_t {
    aereo, croce, pallone, macchina, bomba, treno, ponte, campo, foglio, piccione, paracadute, spia, segnali, cannone, luna, neve, pioggia, sole, quota, peso, tempo, strada, elica_ferma, ruota, toppe, cerotto, seta, proiettile,
    mirino, cuneo, capo, occhio, medaglia, spalline, comando, licenza, valigia, pace, elenco, asso, coppia, terno, tenda, secchio, pennello, spade, rosa, bandiera, fusto, catasta, vapore, razzo, vampa, moschetto, carta, lavagna, aquila, sommergibile
};
struct Obiettivo {
    const char* chiave;
    const char* nome;
    const char* testo;
    int gruppo;                    // indice in gruppi()
    const char* conta;             // che cosa si conta
    double quanto;
    Icona icona;
    int metallo;                   // 0 bronzo, 1 argento, 2 oro
    int dato = 0;                  // l'aereo, per le icone che ne mostrano uno; il numero scritto, se c'è
};

class Obiettivi {
public:
    static const std::vector<Obiettivo>& tutti();
    static const std::vector<const char*>& gruppi();
    static Obiettivi leggi(const std::string& percorso);       // vuoto: solo in memoria

    double conto(const std::string& chiave) const;             // quello del libro più quello del volo in corso
    double avanti(const Obiettivo& o) const { return std::min(1.0, conto(o.conta) / o.quanto); }
    bool preso(int i) const { return presi_.contains(tutti()[static_cast<std::size_t>(i)].chiave); }
    std::string quando(int i) const;                           // la data vera in cui lo si è preso
    int quanti() const { return static_cast<int>(presi_.size()); }

    void comincia();                                           // un volo nuovo
    void segui(const Sortita& s, const Scena& z);              // ogni tanto, mentre si vola
    void chiudi(const Volata& v, int assi = 0);                // il volo è finito e vale; assi: quanti degli abbattuti ne avevano cinque o più
    void lascia() { volo_.clear(); }                           // il volo non vale
    void carriera(const Carriera& c);                          // il grado, l'incarico, le medaglie
    void duello(int esito, const std::string& id = {});                                    // 1 vinto
    void missione(int esito, const std::string& id);           // 1 riuscita; id "missione:" e il nome: con la barra non l'ha scritta chi gioca
    void scuola(const Pagelle& p);                             // lezioni passate, brevetto, trenta
    std::vector<int> nuovi;                                    // appena presi: da annunciare, e poi da togliere

private:
    std::string percorso_;
    std::map<std::string, double> libro_, volo_;
    std::map<std::string, std::string> presi_;
    double guarda_ = 0, planato_ = 0, alto_ = 0, fuoco_era_ = 0, a_terra_da_ = -1;
    bool staccato_ = false, sceso_ = false, provato_ = false;
    int vinte_era_ = 0, sparati_era_ = 0;
    std::size_t botti_ = 0, eventi_ = 0;                       // scoppi e notizie già guardati
    static bool massimo(const std::string& k);                 // si tiene il più alto invece di sommare
    void metti(std::map<std::string, double>& m, const std::string& k, double v) const;
    void scrivi(const std::string& k, double v);
    void guarda();
};

}  // namespace kots
