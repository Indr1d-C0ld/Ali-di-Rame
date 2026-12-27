#pragma once
// La scuola di volo. Una lezione è una fila di prove: ognuna dice che cosa fare, guarda la fisica vera per capire se è riuscita, e corregge.
// L'istruttore può mettersi ai comandi e farla vedere: usa gli stessi comandi, sullo stesso aereo.

#include <map>
#include <string>
#include <vector>

#include "nucleo/avieri.hpp"
#include "nucleo/scenario.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

namespace kots {

struct Prova {
    enum class Che : std::uint8_t { contatto, tacchi, bandiera, ferma, stacca, sale, dritto, cerchio, stalla, rimette, avvita, esce, picchia, giro, rovescia, capo, tiro, spegne, posa };
    Che che = Che::dritto;
    double a = 0, b = 0, c = 0;    // quello che la prova misura: metri, secondi, giri, gradi (scuola.cpp)
    std::string testo;             // che cosa fare
};

class Lezione {
public:
    enum class Tema : std::uint8_t { rullaggio, decollo, virate, atterraggio, spento, stallo, acrobazia, formazione, tiro, brevetto, TEMA };
    static constexpr int QUANTE = static_cast<int>(Tema::TEMA), SUFFICIENTE = 18;
    struct Pagina { const char *id, *nome, *serve, *come; };       // serve: perché si impara. come: che cosa si fa
    static const Pagina& pagina(Tema t);
    static bool si_fa(Tema t, int aereo);                          // un trimotore non fa il giro della morte
    static Ordine ordine(Tema t, int aereo);

    Lezione(Tema t, const Ordine& o);
    void passo(Scena& z, const Avieri& av, double dt);             // una volta a quadro, dopo avanza()
    Comandi mostra(Scena& z, Avieri& av);                          // l'istruttore ai comandi
    void tocca_all_istruttore(bool si) { if (si && !finita_) mostrata_ = true; }

    Tema tema;
    std::string dice;                                              // una battuta da mostrare una volta sola
    const Prova& prova() const { return prove_[std::min(n_, prove_.size() - 1)]; }
    std::size_t quale() const { return n_; }
    std::size_t prove() const { return prove_.size(); }
    double quanto() const { return quanto_; }                      // 0–1, della prova in corso
    std::string misura() const { return misura_; }                 // «inclinati di 32°, quota +12 m»
    bool meta(V3& dove, std::string& nome) const;                  // dove andare, se c'è un posto
    std::vector<V3> bandiere() const;                              // quelle ancora da passare
    bool ha_sagoma() const { return tema == Tema::tiro; }
    V3 sagoma() const { return sagoma_; }                          // il bersaglio di tela, steso sul prato
    int centri() const { return centri_; }

    bool finita() const { return finita_; }
    bool riuscita() const { return finita_ && perche_.empty() && !mostrata_ && voto() >= SUFFICIENTE; }
    bool mostrata() const { return mostrata_; }                    // un pezzo l'ha volato l'istruttore: si impara, ma non fa voto
    int voto() const;                                              // in trentesimi; 0 se è andata male
    const std::string& perche() const { return perche_; }          // vuoto se la si è finita
    struct Nota { std::string testo; double punti = 0; };
    std::vector<Nota> note() const;                                // che cosa ha tolto punti, dal peggio

private:
    std::vector<Prova> prove_;
    std::size_t n_ = 0;
    Ordine o_;
    bool finita_ = false, mostrata_ = false;
    std::string perche_, misura_;
    std::map<std::string, double> tolti_;
    double t_ = 0, quanto_ = 0, detto_ = -99;
    // la prova in corso
    double da_ = 0, quota0_ = 0, prua0_ = 0, somma_ = 0, tiene_ = 0, storto_ = 0, scivola_ = 0, peggio_ = 0, prima_ = 0, fuori_ = 0;
    bool cominciata_ = false;
    int fase_ = 0, base_ = -1, corpo_ = -1, centri_ = 0, sparati_ = 0, interi_ = 0;
    std::size_t impatti_ = 0;
    std::vector<V3> pali_;
    V3 sagoma_;
    Automatico pilota_;

    void avanti(const std::string& bravo = "");
    void fallisce(std::string s);
    void toglie(double punti, const std::string& perche, double al_piu = 10);
    void corregge(const std::string& s);                           // non più di una voce ogni quattro secondi
    void comincia_prova(const Scena& z);
    Comandi guida(Scena& z, Avieri& av);
};

// Il registro della scuola: per ogni lezione e aereo il voto migliore. Un file di testo, una riga l'una
struct Pagelle {
    struct Riga { int voto = 0, volte = 0; };
    std::map<std::string, Riga> righe;                             // «virate hanriot_hd1»
    static Pagelle leggi(const std::string& percorso);
    bool salva(const std::string& percorso) const;
    void segna(Lezione::Tema t, int aereo, int voto);
    Riga di(Lezione::Tema t, int aereo) const;
    int migliore(Lezione::Tema t) const;                           // con qualunque aereo
    bool aperta(Lezione::Tema t) const;                            // il brevetto si tenta quando le lezioni da allievo sono sufficienti
};

}  // namespace kots
