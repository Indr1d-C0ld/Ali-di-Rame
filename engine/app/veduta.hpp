#pragma once
// Le figure dell'enciclopedia: piccole scene vive, fatte con la fisica e il pittore del gioco. Un aereo che gira su sé stesso, un pezzo col suo servizio,
// un pallone che prende fuoco, l'abitacolo in volo; e i disegni in sezione e i grafici, tracciati dagli stessi numeri che muovono la simulazione. Senza SDL.

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/pittore.hpp"
#include "grafica/tavolozza.hpp"
#include "set.hpp"
#include "suono/ascolto.hpp"

namespace kots {

class Volo;

struct Etichetta { double x = 0, y = 0; std::string testo; };      // un segno sulla figura, in parti della sua larghezza e altezza
struct Figurina {                  // com'è scritta nella voce
    std::string tipo, che, come, testo;
    std::vector<Etichetta> segni;
};
struct Tratto { std::string nome; std::string riga; };             // il pezzo scelto: come si chiama, e due parole

class Veduta {
public:
    Veduta(const Figurina& f, const std::vector<std::string>& cartelle);      // lancia std::runtime_error se la figura non esiste
    ~Veduta();
    void avanza(double dt);
    void disegna(Tela& t, const Tavolozza& pal);                  // riempie la tela, piccola o grande che sia
    void gira(double az, double alza);                            // rad: chi guarda le gira attorno
    void zoom(double k);
    bool girevole() const { return girevole_; }
    bool piatta() const { return static_cast<bool>(piatta_); }     // un disegno, non una scena
    bool ha_pezzi() const { return pezzi_; }
    void pezzo(int d);                                             // il pezzo che segue, o quello prima
    bool tocca(double x, double y);                                // sceglie il pezzo sotto quel punto (parti della tela)
    Tratto scelto() const;
    bool sola_grande() const { return static_cast<bool>(volo_); }  // la cabina è larga quanto lo schermo: nella pagina se ne vede un ritaglio
    void sposta(double dx, double dy);                             // … che si può spostare
    const Figurina& figurina() const { return f_; }
    const QuadroSonoro* suono() const { return suona_ ? &ascolto_.quadro() : nullptr; }
    Tavolozza tavolozza(const Tavolozza& base) const;
    static const std::vector<std::string>& tipi();

private:
    Figurina f_;
    std::vector<std::string> cartelle_;
    std::unique_ptr<Set> s_;
    std::function<void(Set&)> prepara_;                            // mette in scena; si rifà da capo quando la scena è finita
    std::function<void(Scena&)> ogni_;
    std::function<void(Set&, V3& da, V3& a)> camera_;              // assente: si gira attorno a centro_
    std::function<void(Tela&)> piatta_;
    V3 centro_, mira_, sole_ = {0.35, -0.70, 0.62};
    double raggio_ = 8, az_ = -0.8, alza_ = 0.28, focale_ = 0.95, ruota_ = 0.14, t_ = 0, dura_ = 0, fermo_ = 0, lente_ = 1, giro_ = 0;   // giro_: dove guarda ciò che si mostra; az_ si conta da lì
    bool girevole_ = false, pezzi_ = false, suona_ = false;
    int scelto_ = -1;
    double px_ = 0.5, py_ = 0.5, corsa_x_ = 1, corsa_y_ = 1;       // corsa_: di quanto si può spostare una fotografia ingrandita
    V3 stampata_;                                                  // com'era messa l'ultima volta che la si è stampata
    Occhio ultimo_;
    std::unique_ptr<Volo> volo_;
    std::unique_ptr<Tela> grande_;
    std::unique_ptr<Tela> foto_;
    std::map<std::pair<int, int>, std::unique_ptr<Pittore>> pittori_;   // uno per misura di tela
    const Tela* di_chi_ = nullptr;
    std::unique_ptr<Tavolozza> notturna_;                          // la scena si dipinge coi colori della notte, poi si riportano su quelli della pagina
    std::unique_ptr<Tela> buia_;
    std::unique_ptr<Riporto> riporto_;
    std::unique_ptr<Pittore> p_;
    Ascolto ascolto_;
    Carattere grande_c_, medio_c_, piccolo_c_;
    void da_capo();
    void titolo(), aereo(), mezzo(), uomo(), pallone(), ponte(), nido(), mare(), campo(), luogo(), scoppio(), danno(), retro(), lastra(), lancio(), faro();
    void col_cielo(const Meteo& m);                               // la luce di quell'ora; di notte cambia anche la tavolozza
    void colora_pezzo(Tela& t) const;
    std::vector<int> elenco() const;                               // i pezzi che si possono scegliere, in ordine
};

// Disegni in sezione e grafici (disegni.cpp)
void disegna_cartuccia(Tela& t, const std::string& quale, const std::string& come, const Carattere& c);
void disegna_proietto(Tela& t, const std::string& quale, const Carattere& c);
void disegna_grafico(Tela& t, const std::string& quale, const Carattere& medio, const Carattere& c);
void disegna_tempo(Tela& t, const std::string& righe, const Carattere& medio, const Carattere& c);   // «data: fatto | data: fatto»

}  // namespace kots
