#pragma once
// Le impostazioni: che cosa si può regolare, fra quali valori, che cosa vuol dire. Un file che si legge e si scrive anche a mano. Senza SDL.

#include <string>
#include <vector>

#include "suono/quadro.hpp"
#include "nucleo/grado.hpp"
#include "tastiera.hpp"
#include "topo.hpp"

namespace kots {

enum class Capitolo_ { video, audio, comandi, gioco, interfaccia };
struct Regola {
    const char* chiave;                        // com'è scritta nel file
    Capitolo_ gruppo;
    const char *nome, *spiega;
    double serie, minimo, massimo, passo;
    const char* unita;                         // " %", "×"; con le scelte non serve
    std::vector<const char*> scelte;           // se ci sono, il valore è l'indice; due scelte «no, sì» sono un interruttore
    bool interruttore() const { return scelte.size() == 2 && std::string(scelte[0]) == "no"; }
};

class Impostazioni {
public:
    static const std::vector<Regola>& tutte();
    static int trova(const std::string& chiave);              // −1 se non c'è
    static Impostazioni leggi(const std::string& dove, const std::string& del_topo = "");      // quello che manca o non si capisce resta di serie
    bool salva() const;                                        // col topo, che ha un file suo

    double valore(int i) const;
    double operator[](const char* chiave) const { return valore(trova(chiave)); }
    bool si(const char* chiave) const { return (*this)[chiave] > 0.5; }
    void metti(int i, double v);
    void metti(const char* chiave, double v) { metti(trova(chiave), v); }
    void cambia(int i, int passi);                             // le scelte girano, i numeri si fermano in fondo
    void ripristina(int i) { metti(i, tutte()[static_cast<std::size_t>(i)].serie); }
    void ripristina(Capitolo_ g);
    bool di_serie(int i) const;
    std::string scritto(int i) const;                          // «80 %», «in proporzione»

    Regole regole() const;                                     // il grado di difficoltà, voce per voce
    std::array<float, FAMIGLIE> volumi() const;                // per la sintesi
    Topo topo;
    Tastiera tastiera;
    std::vector<std::string> errori;

private:
    std::string dove_, dove_topo_;
    std::vector<double> v_;
    Impostazioni();
};

}  // namespace kots
