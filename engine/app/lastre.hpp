#pragma once
// La camera oscura e il tavolo dell'interprete: le lastre di una ricognizione stampate com'erano davvero (assetto, mosso, foschia, posa),
// ingrandite con la lente, coi cerchi rossi dell'ufficio fotografico, e il mosaico incollato una stampa sull'altra. Senza SDL.

#include <functional>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/fotografia.hpp"
#include "nucleo/retrovie.hpp"

namespace kots {

Occhio occhio_di(const Lastra& l, int w);                                                   // la lastra intera stampata larga w pixel
Occhio occhio_di(const Lastra& l, int w, double x, double y, int lato, double volte);       // un quadrato di quella stampa, ingrandito attorno a (x, y)
struct Toni { double basso = 0, alto = 1, gamma = 0.92; bool misurati = false; };                         // come si è regolata la stampa: la lente usa gli stessi
void stampa(Tela& q, const Tavolozza& pal, const Lastra& l, double px_mm, std::uint32_t seme, Toni& toni);    // px_mm: pixel per millimetro di lastra

class TavoloLastre {
public:
    using Dipinge = std::function<void(Tela&, const Lastra&, const Occhio&)>;               // la scena vista da lì, a colori
    TavoloLastre(std::vector<Lastra> l, std::vector<Retrovia> r, bool nostre, V3 da, V3 a, std::string data, const Tavolozza& pal, Dipinge d);
    const std::vector<Tela>& provini(int w);       // i contatti, piccoli
    const Tela& provino(std::size_t i);            // 252 di larghezza
    bool aperto() const { return aperto_; }
    bool mosaico() const { return mosaico_; }
    int quale() const { return quale_; }
    int quante() const { return static_cast<int>(l_.size()); }
    void apri(int i);
    void chiudi() { aperto_ = false; }
    void gira(int di);                             // la prossima, la precedente
    double ingrandisce() const { return volte_; }
    void lente(double volte);                      // 0: si posa
    void mosaico(bool si);
    bool clicca(int x, int y, Rettangolo dove);    // falso: il tavolo si è chiuso
    void passo(double dt);                         // si incolla il mosaico, si muove la lente
    void disegna(Tela& t, Rettangolo dove, const Carattere& medio, const Carattere& piccolo, const Carattere& macchina);
    const std::vector<Lettura>& letture() const { return lette_; }

private:
    std::vector<Lastra> l_;
    std::vector<Retrovia> r_;
    std::vector<Lettura> lette_;
    V3 da_, a_;
    std::string data_;
    const Tavolozza& pal_;
    Dipinge dipinge_;
    std::vector<Tela> piccole_, medie_;
    Tela grande_{0, 0}, vetro_{0, 0}, collage_{0, 0};
    Toni toni_;
    int quale_ = 0, incollate_ = 0, larga_ = 0;
    int vetro_x_ = -1, vetro_y_ = -1;
    double vetro_volte_ = 0;
    double lx_ = 0, ly_ = 0, volte_ = 0, tempo_ = 0;       // dov'è la lente sulla stampa; 0: sul tavolo
    bool aperto_ = false, mosaico_ = false;
    Tela stampata(std::size_t i, int w, Toni* t = nullptr);
    void incolla(int fino, int w, int h);
    struct Vista { V3 c; double prua = 0, mpp = 1; };
    Vista del_mosaico(int w, int h) const;
    void cerchio(Tela& t, double x, double y, double r, int numero, bool finta, const Carattere& c, Rettangolo dentro) const;
};

}  // namespace kots
