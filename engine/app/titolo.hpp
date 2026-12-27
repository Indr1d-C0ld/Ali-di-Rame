#pragma once
// La pagina del titolo: una pattuglia che gira sul Piave, e da qui si va dappertutto. La scena è quella del gioco, con la sua fisica. Senza SDL.

#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "suono/quadro.hpp"

namespace kots {

class Veduta;

class PaginaTitolo {
public:
    enum class Tasto { su, giu, prima, dopo, apri };
    enum class Fa { niente, continua, ordini, volo, carriera, scuola, duelli, missioni, albo, enciclopedia, impostazioni, grado_meno, grado_piu, esci };
    PaginaTitolo(std::string cartella, int seme);           // seme: quale aereo si vede oggi
    ~PaginaTitolo();
    void rileggi();                                         // c'è una carriera da riprendere?
    void grado(int g, const std::string& nome) { grado_ = g, nome_grado_ = nome; }
    Fa premi(Tasto k);
    Fa clicca(int x, int y);
    void passa(int x, int y);                               // il topo ci passa sopra
    void avanza(double dt);
    void disegna(Tela& t);
    bool alla_porta();                                      // il dito va su «si chiude»; falso: c'era già
    int posto() const { return posto_; }                    // la carriera da riprendere: −1 nessuna
    Fa scelto() const { return righe_[static_cast<std::size_t>(quale_)].fa; }
    int righe() const { return static_cast<int>(righe_.size()); }
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }

private:
    struct Riga { Fa fa; std::string nome, spiega; };
    std::string cartella_;
    std::vector<Riga> righe_;
    int quale_ = 0, posto_ = -1, grado_ = 2;
    std::string nome_grado_;
    double t_ = 0;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere titolo_, stampo_, grande_, medio_, piccolo_;
    std::unique_ptr<Veduta> scena_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;
    void rumore(Specie s, double p, double f);
    void vai(int q);
    void insegna(Tela& t);                                  // il nome, in rame battuto
    int y_di(int riga) const;
    int riga_a(int x, int y) const;
};

}  // namespace kots
