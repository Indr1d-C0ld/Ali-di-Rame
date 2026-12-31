#pragma once
// La cabina vista da chi vola: interno intero, strumenti, leve, mani, gambe, mirino. Ogni lancetta legge la fisica, nessuna è finta.
// Hanriot HD.1: elenco e ordine da sinistra a destra [F17], altimetro originale italiano del 1917 [F20], legni, scarico e paratia [F21], manette e pompa [F22].
// Albatros D.III (Oeffag): pianta numerata e pannello BENZIN/DRUCK dalla ricostruzione 253.24 [F18]; traverso, rubinetti incisi e doppia presa
// dalla fotografia d'epoca di un D.III tedesco [F19]. Aviatik D.I: volantino e finestrelle tonde che danno luce alla tavola [A15]; quali strumenti, e dove, è una stima [S]. Le distanze esatte fra uno strumento e l'altro restano una stima [S].

#include <array>
#include <memory>
#include <vector>

#include "grafica/arma_pilota.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/corpo_cabina.hpp"
#include "grafica/pittore.hpp"

namespace kots {

struct Capsula;
struct Mostra {                    // come è fatto un quadrante
    bool nero = false;
    double a0 = -130, a1 = 130;    // gradi dall'alto, orari; a1 < a0: la scala gira a rovescio
    int tacche = 5, mezze = 2;
    const char* const* cifre = nullptr;
    const char* scritta = nullptr;
    Rampa ghiera = rampa::OCRA;
    bool cuoio = false;            // nella sua custodia
};

class Cabina {
public:
    explicit Cabina(const Scheda& s);
    // prima di dipingere il mondo: ciò che la tavola nasconderà si segna come già coperto, così nessuno ci spreca colore
    void copri(Pittore& p, const Velivolo& v, int dx, int dy) const;
    // lo sporco fra gli occhi e il mondo, dopo i fumi e prima della tavola
    void parabrezza(Pittore& p, const Velivolo& v) const;
    void tavola(Pittore& p, const Velivolo& v, const Mani& m, int dx, int dy) const;
    void lume(Pittore& p, const Velivolo& v, int dx, int dy, double acceso) const;     // di notte, dopo la tavola: la lampadina schermata sopra gli strumenti
    // di lato (cabina_gira.cpp): prima si vede dove cade ogni pixel, e se è falso basta farla scivolare; poi le stesse tre cose di sopra
    bool volta(double giro, double alzo, double trema_x, double trema_y) const;
    void copri_voltata(Pittore& p) const;
    void tavola_voltata(Pittore& p, const Velivolo& v, const Mani& m, double acceso) const;
    void mirino(Pittore& p, const Velivolo& v) const;
    const ArmiDelPilota& armi() const { return armi_; }
    void occhiali(Pittore& p, const Velivolo& v, bool dietro = false) const;   // per ultimo: copre tutto
    bool austriaca() const { return austriaca_; }

private:
    bool austriaca_ = false, avi_ = false, ufag_ = false, spad_ = false, spad13_ = false, phx_ = false, phd_ = false, phc_ = false, camel_ = false, nieuport_, ni27_ = false, pomilio_ = false, re8_ = false, bristol_ = false, sva_ = false, dfw_ = false, sia_ = false, sp3_ = false, voi_ = false, idro_ = false, fianco_a_fianco_ = false, aeg_ = false, gotha_ = false, biposto_ = false, grande_ = false;      // biposto_: con la tavola da fianco a fianco e il volantino, come anche l'Aviatik monoposto (avi_)
    int mx_ = 620, md_ = 620, cw_ = 0;      // quanto interno c'è oltre lo schermo, a sinistra e a destra, e quanto è largo in tutto
    double yp_ = 0;                // chi guida siede fuori dalla mezzeria
    double fianco_ = 0.8;          // pixel in giù per ogni pixel di lato, dove l'orlo è quello del fianco
    double cima_ = 384, curva_ = 0.00042;   // l'orlo dell'apertura: quanto sta in basso, quanto si alza ai lati
    ArmiDelPilota armi_;
public:
    const CorpoInCabina& corpo() const { return corpo_; }

private:
    mutable CorpoInCabina corpo_;  // ricorda dove stavano le mani: per cambiare presa ci mettono il loro tempo
    double v0_ = 740;
    mutable std::vector<std::int32_t> dove_;     // per ogni pixel dello schermo, quale del foglio; −1 nessuno
    mutable std::vector<std::uint8_t> sotto_;    // dove sullo schermo c'è il foglio: lì il corpo fa ombra
    mutable double vg_ = 0, vdx_ = 0, vdy_ = 0;  // quanto del giro è vero, e quanto scivola
    mutable bool senza_corpo_ = false;
    double luce_li(double X, double Y, double trema) const;
    double tremolio(const Velivolo& v, double acceso) const;
    mutable int vx0_ = 0, vx1_ = 0, vy0_ = 0, vy1_ = 0;
    std::vector<std::uint8_t> fondo_, pieno_;   // più largo e più alto dello schermo: ci si guarda attorno
    Carattere targhetta_;
    struct Faccia { int lato = 0; std::vector<std::uint8_t> c; };
    mutable std::array<Faccia, 13> facce_;       // i quadranti senza lancetta
    void dipingi_fondo();
    void dipingi_trimotore();
    void dipingi_aeg();            // cabina_aeg.cpp
    void quadro_aeg(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_gotha();          // cabina_gotha.cpp
    void quadro_gotha(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_spad();           // cabina_spad.cpp
    void dipingi_camel();
    void dipingi_sva();            // cabina_sva.cpp
    void quadro_sva(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_nieuport();
    void dipingi_re8();            // cabina_re8.cpp
    void quadro_re8(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_bristol();        // cabina_bristol.cpp
    void quadro_bristol(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, int dx, int dy) const;
    void dipingi_pomilio();        // cabina_pomilio.cpp
    void dipingi_sia();            // cabina_sia.cpp
    void quadro_sia(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_sp3();            // cabina_sp3.cpp
    void quadro_sp3(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, int dx, int dy) const;
    void dipingi_voisin();         // cabina_voisin.cpp
    void quadro_voisin(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_m5();             // cabina_m5.cpp
    void dipingi_w18();            // cabina_ku.cpp
    void quadro_w18(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_lohner();
    void quadro_lohner(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void acqua_a_bordo(Pittore& p, const Velivolo& v, double luce, int dx, int dy, double sinistra, double destra) const;
    void quadro_m5(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_dfw();            // cabina_dfw.cpp
    void quadro_dfw(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void quadro_pomilio(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void quadro_nieuport(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;          // cabina_camel.cpp
    void quadro_camel(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void aldis(Pittore& p, int cx, int cy, double r) const;
    void dipingi_phonix();         // cabina_phonix.cpp
    void quadro_phonix(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_phonix_due();     // cabina_phonix_due.cpp
    void quadro_phonix_due(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void dipingi_phonix_c();       // cabina_phonix_c.cpp
    void quadro_phonix_c(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void quadro_spad(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    void quadro_trimotore(Pittore& p, const Velivolo& v, std::vector<Capsula>& f, double luce, int dx, int dy) const;
    double bordo(double x) const;
    void quadrante(Tela& t, const Velivolo& v, int k, int cx, int cy, int r, const Mostra& m, double valore, double trema = 0) const;
    void rubinetto(Pittore& p, int x, int y, int r, const char* nome, const std::array<const char*, 5>& voci, double ore) const;
    void levette(std::vector<Capsula>& f, const Velivolo& v, double x, double y, double passo) const;   // una per bomba: su, è ancora appesa
    void bussola(Tela& t, const Velivolo& v, int x, int y, int R) const;
};

// Forme piene viste di fronte: capsule che sporgono, illuminate dall'alto a sinistra. Ci si fanno guanti, leve, pomelli, bordi
struct Capsula { double x0, y0, r0, x1, y1, r1, z; Rampa r; double alb = 0, lucido = 0, pieghe = 0; };   // pieghe: panno; negative: tubo a spire
void plastica(Pittore& p, const std::vector<Capsula>& c, double luce = 1.0);
void piccole(Tela& t, int x, int y, const char* s, std::uint8_t c, int allinea = 0);   // cifre 3×5; 0 centro, −1 sinistra, 1 destra

}  // namespace kots
