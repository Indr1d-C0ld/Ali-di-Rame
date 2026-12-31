#pragma once
// La carriera: chi gioca è una persona dell'albo, con un grado, un reparto, un corpo che si rompe e una guerra che va avanti anche quando sta in ospedale.
// Tutto sta in un solo file, che è anche il diario del suo fronte (nucleo/fronte.hpp): si aggiunge in coda e non si riscrive. Quello che è deciso è deciso.
// Fonti: docs/ricerca/09, §4 e §5. Le soglie non le dice nessuna fonte: sono stime dichiarate, raccolte in docs/ricerca/23.

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "nucleo/officina.hpp"
#include "nucleo/registro.hpp"
#include "nucleo/sortita.hpp"

namespace kots {

enum class Incarico : std::uint8_t { gregario, capocoppia, capopattuglia, comandante };
std::string nome_di(Incarico i, Bandiera p, Mestiere m, bool marina = false);

struct Medaglia {
    Bandiera parte;
    const char* nome;
    int chi;                       // 0 a tutti, 1 agli ufficiali, 2 alla truppa e ai sottufficiali
    int vittorie;                  // riconosciute; oppure
    double punti;                  // di merito, per chi non abbatte ma lavora
    double corone;                 // l'assegno mensile, dove c'era
    int dal;                       // da che giorno si dava; −1 da sempre
};
const std::vector<Medaglia>& medagliere();

struct Volata {                    // una riga del libretto di volo
    int giorno = 0;
    double ora = 8;                // solare
    int minuti = 0, compito = 0, aereo = 0, reparto = -1, incarico = 0, posto = 0, altri = 0;
    bool compiuto = false, rientrato = false, perso = false, croce = false;
    int chieste = 0, riconosciute = 0, palloni = 0, compagni_persi = 0;
    int sparati = 0, a_segno = 0, subiti = 0, pezzi = 0;
    double km = 0, quota = 0, veloce = 0, carico = 1;      // carico: g
    double stretto = 1;            // quanto si è stati al proprio posto, da 0 a 1
    int falsi = 0, dati = 0, visti = 0, lastre = 0, bombe = 0;
    int pezzi_terra = 0, carri = 0, treni = 0, lette = 0;
    bool voluto = false;               // il bersaglio era quello del comando: idem
         // cannoni nemici fuori uso, carri e autocarri fermati, treni colpiti, batterie e depositi riportati sulle lastre: per gli obiettivi, non vanno sul libretto
    int ferita = 0;                // giorni d'ospedale; −1 caduto, −2 preso
    std::string luogo, titolo, con;
    double punti() const;
};

struct Lettera {
    enum class Che : std::uint8_t { servizio, promozione, medaglia, incarico, trasferimento, invito, licenza, ospedale, voce, casa, fine };
    int giorno = 0;
    Che che = Che::servizio;
    std::string da, oggetto, testo;
};
struct Proposta {                  // aspetta un sì o un no
    enum class Che : std::uint8_t { reparto, comando, licenza } che = Che::reparto;
    int numero = 0, giorno = 0, scade = 0, dato = 0;       // dato: il reparto, o i giorni
    int risposta = -1;             // −1 nessuna, 0 no, 1 sì
};

Provenienza sede_in(Zona z, int aereo, int giorno);       // chi lavorava davvero lì con quell'aereo, quel giorno; se nessuno, un distaccamento del reparto di sempre

class Carriera {
public:
    struct Anagrafe {
        std::string nome = "Senza nome", dove, prima;
        Bandiera parte = Bandiera::italiana;
        bool ufficiale = false;
        int reparto = -1, giorno = 0;
        bool clemente = true;      // chi cadrebbe si sveglia in ospedale, chi sarebbe preso riesce a tornare. Falso: come andava davvero
        bool storico = false;      // gli altri seguono il loro destino vero
        std::uint64_t seme = 1918;
    };
    enum class Fine : std::uint8_t { no, caduto, prigioniero, pace };

    static std::vector<int> reparti_aperti(Bandiera p, int giorno);      // dove ci si può presentare: un aereo che si vola, un campo che c'è
    static int aereo_del(int reparto, int giorno);                       // quale aereo volabile ha quel giorno; −1 nessuno
    std::string campo_oggi() const;                                      // da dove si vola oggi; vuoto: da nessuna parte
    static std::string campo_del(int reparto, int giorno, bool* prestito = nullptr);        // il suo, o se sulla carta non c'è il più vicino dalla stessa parte
    static std::unique_ptr<Carriera> crea(const std::string& percorso, const Anagrafe& a);      // percorso vuoto: solo in memoria. nullptr: lì c'è già qualcosa, e non ci si scrive sopra
    static std::unique_ptr<Carriera> leggi(const std::string& percorso);                        // nullptr: non c'è, o non è una carriera

    struct Riassunto { bool c_e = false, guasto = false; std::string perche, nome; Bandiera parte = Bandiera::italiana; int reparto = -1, grado = 0, giorno = 0, voli = 0, vittorie = 0; Fine fine = Fine::no; };
    static Riassunto riassunto(const std::string& percorso);             // per l'elenco, senza rifare la guerra. guasto: qualcosa c'è, ma non si legge, e perche dice come mai
    bool al_sicuro() const { return al_sicuro_; }                        // falso: qualcosa non si è potuto scrivere

    const Anagrafe& anagrafe() const { return a_; }
    Fronte& fronte() { return *fronte_; }
    const Persona& voi() const { return *fronte_->persona(id()); }
    int id() const { return a_.parte == Bandiera::austriaca ? VOI_IMPERIALI : VOI_ALLEATI; }
    const Reparto& reparto() const { return Schieramento::piave().reparti[static_cast<std::size_t>(voi().reparto)]; }
    int aereo() const;                         // quello del reparto; dove ce ne sono di due tipi, il più nuovo va a chi se lo merita
    int giorno() const { return giorno_; }
    double ora() const { return ora_; }                                  // solare
    Incarico incarico() const { return static_cast<Incarico>(std::max(0, voi().incarico)); }
    std::string incarico_scritto() const { return kots::nome_di(incarico(), a_.parte, reparto().lavoro, reparto().marina); }
    Fine fine() const { return fine_; }
    bool in_servizio() const { return fine_ == Fine::no && voi().stato == Stato::attivo; }

    // --- la giornata
    struct Foglio { Ordine o; std::string perche; };                     // perche: perché oggi si vola questo
    const std::vector<Foglio>& ordini();                                 // quelli fra cui si può scegliere adesso; vuoto: non si vola
    Foglio foglio(Compito c, double ora_solare, int avversari, std::uint64_t seme, int dado_ = 0) const;       // chi comanda il reparto l'ordine se lo scrive
    std::string niente() const { return niente_; }                       // e perché
    int massimo_pattuglia() const;                                       // quanti se ne possono portare; 0: decide un altro
    std::vector<const Persona*> disponibili(double ora) const;           // i piloti a terra a quell'ora, per scegliersi i compagni
    void prepara(Ordine& o) const;                                       // casa, reparto, segno, destino: quello che non si sceglie
    static int assi_in(const Intervento& i, int chi, const Fronte& f);   // quanti degli abbattuti avevano già cinque vittorie
    std::vector<Lettera> chiudi(const Sortita& s, const Scena& z, const Registro& r);     // la sortita è finita: libretto, albo, posta
    static Volata volata_di(const Sortita& s, const Scena& z, const Registro& r, const Intervento& i, int chi);      // il volo in una riga
    std::vector<Lettera> segna(Volata v, Intervento i, double ore);        // la stessa cosa, da un volo già raccontato
    std::vector<Lettera> riposa(int giorni);                             // passano i giorni; si ferma prima se arriva una proposta, o se si torna in servizio
    std::vector<Lettera> domani() { return riposa(1); }

    // --- l'officina: le macchine del reparto
    const Officina& officina() const { return officina_; }
    bool rotativo() const;
    int macchina() const;                                                // il numero di quella con cui si volerebbe adesso; 0: nessuna
    std::string prendi_macchina(int numero);                             // rispondono il capo dei motoristi, o il comandante
    std::string revisiona(int numero);
    std::string dai_precedenza(int numero);
    // --- la consegna: chi comanda dice come lavora il reparto, da domani
    Consegna consegna() const { return voluta_ >= 0 ? static_cast<Consegna>(voluta_) : fronte_->consegna(voi().reparto); }
    void consegna(Consegna c);
    static const char* nome_di(Consegna c);
    static const char* spiega(Consegna c);

    // --- le carte
    const std::vector<Volata>& libretto() const { return libretto_; }
    const std::vector<Lettera>& posta() const { return posta_; }
    std::vector<const Proposta*> aperte() const;
    std::vector<Lettera> rispondi(int numero, bool si);
    std::string chiedi_licenza();                                        // quel che risponde il comandante
    std::string chiedi_reparto(int reparto);
    double punti() const;
    double punti_dal(int giorno) const;
    double stima() const;                                                // 0–1
    std::string stima_scritta() const;
    std::string prossimo_grado() const;                                  // che cosa manca, detto a parole
    double assegno() const;                                              // corone al mese
    const std::string& segno() const { return segno_; }                  // il disegno sul proprio aereo; vuoto: quello del reparto
    bool puo_dipingere() const { return voi().vittorie() >= 5 || incarico() >= Incarico::capopattuglia; }
    void dipingi(const std::string& s);
    struct Epilogo { int riconosciute = 0, confermate = 0; std::vector<std::string> righe; };
    Epilogo epilogo() const;                                             // la commissione, l'elenco del 1919, dopo la guerra
    struct Conti {                                                       // il libretto, sommato
        int voli = 0, compiuti = 0, minuti = 0, scontri = 0, riconosciute = 0, chieste = 0, palloni = 0, persi = 0, ferite = 0, sparati = 0, a_segno = 0, subiti = 0, compagni_persi = 0, da_capo = 0, lastre = 0, bombe = 0, di_notte = 0, serie = 0, serie_ora = 0;
        double km = 0, quota = 0, veloce = 0, carico = 1;
        int lungo = 0;             // minuti
        std::array<int, COMPITI> per_compito{}, buoni_per_compito{};
        std::array<int, AEREI_IN_VOLO> per_aereo{}, minuti_per_aereo{};
        std::array<int, 24> per_ora{};
        std::array<int, 13> per_mese{}, vinte_per_mese{};
    };
    Conti conti() const;
    static int mese_di(int giorno);                                      // 0 novembre 1917 … 12 novembre 1918

private:
    Anagrafe a_;
    std::string percorso_;
    mutable bool al_sicuro_ = true;
    std::unique_ptr<Fronte> fronte_;
    int giorno_ = 0;
    double ora_ = 6;
    Fine fine_ = Fine::no;
    std::string segno_, niente_;
    std::vector<Volata> libretto_;
    std::vector<Lettera> posta_;
    std::vector<Proposta> proposte_;
    std::vector<Foglio> fogli_;
    int fogli_g_ = -1, fogli_n_ = -1;
    double fogli_o_ = -1;
    Officina officina_;
    int voluta_ = -1;                                                    // la consegna detta oggi, che parte stasera
    void segna_officina() { for (const auto& r : officina_.cambiate()) scrivi(r); }
    void parte_la_consegna();

    static void conta_voci(Volata& v, const Intervento& i, int chi);
    void scrivi(const std::string& riga) const;
    void porta() { fronte_->porta(giorno_, ora_); }
    void succede(std::vector<Cenno> v);                                  // un fatto di carriera, nel diario del fronte
    void consegna(std::vector<Lettera>& r, Lettera l);
    void proponi(Proposta::Che c, int dato, int giorni);
    void giudica(std::vector<Lettera>& r, bool settimana);               // promozioni, medaglie, incarichi
    void giornata(std::vector<Lettera>& r);
    void finisci(Fine f, std::vector<Lettera>& r);
    int ultima(Cenno::Che c) const;                                      // il giorno dell'ultimo; quello d'arrivo se non c'è
    bool data(int medaglia) const;
    void segna_ora() const;
    double dado(int che) const;                                          // 0–1: sempre lo stesso, dato il giorno
};

}  // namespace kots
