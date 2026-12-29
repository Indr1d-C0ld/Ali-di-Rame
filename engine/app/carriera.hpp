#pragma once
// La scrivania di chi fa carriera: gli ordini del giorno, la posta, il libretto di volo, il reparto, i conti, gli obiettivi e il proprio aereo.
// Le regole stanno in nucleo/carriera.hpp: qui si guarda, si sceglie e si firma.

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/obiettivi.hpp"
#include "ritratti.hpp"
#include "suono/quadro.hpp"

namespace kots {

class Scrivania {
public:
    enum class Tasto { su, giu, prima, dopo, foglio, foglio_prima, pagina_su, pagina_giu, apri, si, no, giorno, settimana, licenza, reparto, cancella, un_altro, esci, carico, revisione, precedenza };
    enum class Fa { niente, vola, chiudi, carico };        // che cosa deve fare chi ci ha chiamato
    enum Foglio { oggi, posta, libretto, il_reparto, officina, conti, obiettivi, aereo, FOGLI };
    Scrivania(Obiettivi& o, std::string cartella);

    Fa premi(Tasto k);
    void scrivi(const std::string& s);
    Fa clicca(int x, int y);
    void rotella(int x, int y, double d);
    void avanza(double dt);
    void disegna(Tela& t);
    bool scrive() const { return !c_ && nuova_ && voce_ == 0; }       // i tasti sono lettere
    Carriera* carriera() { return c_.get(); }
    std::string segni() const { return file(posto_) + ".segni"; }     // le buche sono di questa carriera
    const Ordine& ordine() const { return ordine_; }
    bool sugli_ordini() const { return c_ && foglio_ == oggi && !nuova_ && ordine_.tappe.size() > 0; }
    bool comanda() const { return c_ && c_->incarico() >= Incarico::capopattuglia; }
    void prendi_carico(const Ordine& o) { ordine_.allestimento = o.allestimento, ordine_.carico = o.carico; }
    void tornati(const std::vector<Lettera>& l);                      // finito un volo: la posta che ne viene
    void vai(Foglio f);
    void apri(int posto);                                             // la carriera di quel posto
    bool comincia(const Carriera::Anagrafe& a, int posto);
    const QuadroSonoro& suono() const { return suono_; }
    const Tavolozza& tavolozza() const { return pal_; }
    static constexpr int POSTI = 6;

private:
    struct Zona { Rettangolo r; int che = 0, id = 0; };               // 0 linguetta, 1 riga, 2 freccia prima, 3 freccia dopo, 4 tasto
    Obiettivi& ob_;
    std::string cartella_;
    std::unique_ptr<Carriera> c_;
    int posto_ = 0;
    bool nuova_ = false;                                              // si sta riempiendo il modulo
    int cancella_ = 0;
    Carriera::Anagrafe a_;
    int voce_ = 0, quando_ = 0, quale_ = 0, altro_nome_ = 0;
    std::vector<Carriera::Riassunto> elenco_;
    Foglio foglio_ = oggi;
    int riga_[FOGLI]{}, cima_[FOGLI]{};
    int scelto_ = 0;                                                  // quale ordine
    Ordine ordine_;
    std::string perche_, detto_;                                      // detto_: la risposta all'ultima domanda
    double detto_t_ = 0, t_ = 0, fermo_ = 0, ridillo_ = 0;            // ridillo_: quando ripetere che la carriera non si salva
    std::vector<int> segno_{0, 2, 0, 0, 0};                           // emblema, colore, tondo, fascia, muso
    std::vector<int> altri_;                                          // i reparti a cui si può chiedere
    std::vector<Zona> zone_;
    Tavolozza pal_ = Tavolozza::piave();
    Carattere titolo_, stampo_, grande_, medio_, piccolo_, macchina_;
    Tela tavolo_;
    Hangar hangar_;
    std::map<std::string, Tela> foto_;
    QuadroSonoro suono_;
    std::vector<Impulso> rumori_;

    std::string file(int posto) const { return cartella_ + "carriera/" + std::to_string(posto + 1); }
    void rumore(Specie s, double p, double fr = 300);
    void di(const std::string& s) { if (!s.empty()) detto_ = s, detto_t_ = 6; }
    void rileggi();
    std::vector<int> reparti_possibili() const;
    void suggerisci();
    void cambia(int d);                                               // la voce sotto il dito
    void prendi(int quale);                                           // quell'ordine
    std::vector<std::pair<std::string, std::string>> voci() const;    // di oggi, sotto gli ordini: che cosa si può scegliere
    int righe() const;
    void lettere(const std::vector<Lettera>& l);
    const Macchina* macchina_scelta() const;                          // nell'officina, sotto il dito
    std::string segno_scritto() const;
    void leggi_segno();
    Fa firma();
    const Tela* foto(const std::string& chiave);

    void linguette(Tela& t), pagina_posti(Tela& t), modulo(Tela& t), pagina_oggi(Tela& t), pagina_posta(Tela& t), pagina_libretto(Tela& t), pagina_reparto(Tela& t), pagina_officina(Tela& t), pagina_conti(Tela& t), pagina_obiettivi(Tela& t), pagina_aereo(Tela& t);
    void matricola(Tela& t);
    int tasto(Tela& t, int x, int y, const std::string& s, Tasto k, bool acceso = true);     // torna la x dopo
    void scelta(Tela& t, int x, int y, int w, const std::string& nome, const std::string& valore, bool qui, int id);
    void incolla(Tela& t, const Tela& f, int x, int y);
};

}  // namespace kots
