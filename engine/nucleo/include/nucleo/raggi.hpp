#pragma once
// Che cosa ha attraversato ogni nostro colpo, dall'entrata a dove si è fermato: la sezione a raggi X lo ridisegna in volo e nel rapporto. Un'istantanea che basta a se stessa.

#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#include "nucleo/anatomia.hpp"

namespace kots {

class Mezzo;
class Uomo;
struct Cosa;

struct Radiografia {
    enum class Che : std::uint8_t { aereo, mezzo, uomo, bestia } che = Che::aereo;
    double t = 0, ultimo = 0;      // il primo e l'ultimo colpo che ci sono dentro
    int numero = 0;                // di chi è stato colpito
    std::string nome;              // la scheda dell'aereo o del mezzo; di un uomo, chi è
    int carico = 0;                // bombe appese: cambiano il modello
    bool aggiunta = false;         // la seconda arma, dove si può scegliere: sono pezzi in più
    std::string sagoma() const { return aggiunta ? nome + '+' : nome; }
    struct Via {
        std::vector<Attraversato> tratti;            // assi di progetto
        Munizione tipo = Munizione::ordinaria;
        double massa = 0, v = 0, E = 0;        // kg, m/s, J all'arrivo
        double quando = 0;
    };
    std::vector<Via> vie;
    int colpi = 0;                 // anche quelli che non ci stanno più
    struct Pezzo { int parte = -1; std::string nome; double J = 0; int volte = 0; Sorte sorte = Sorte::passa; bool carne = false; };
    std::vector<Pezzo> pezzi;      // che cosa hanno preso, dal più battuto
    struct Osso { Membro membro = Membro::nessuno; int lato = 0; AssiMembro dove; bool perso = false; };
    struct Corpo {
        std::string chi;
        int posto = 0;             // −1: sta a terra; −2: una bestia, e le ferite sono nei suoi assi
        std::vector<Osso> membri;
        std::vector<Lesione> ferite;           // solo le nostre
        bool morto = false;
        double dopo = 0;           // s: quanto è vissuto dopo la prima ferita
        std::string causa;
        double sangue = 5, emorragia = 0, coscienza = 1;       // com'era subito dopo
    };
    std::vector<Corpo> corpi;

    static constexpr double INSIEME = 1.2;     // s: una raffica è una radiografia sola
    static constexpr std::size_t VIE = 14;
};

// Tiene d'occhio un tiratore. Prima di ogni colpo si guarda chi c'è, dopo si scrive la differenza
class Raggi {
public:
    int osserva = -1;              // numero dell'aereo; −1: nessuno
    std::vector<Radiografia> lastre;           // dalla più vecchia; le ultime sessanta
    int fatte = 0;                 // quante in tutto: per chi vuole sapere se ce n'è una nuova

    struct Prima { std::array<std::size_t, 8> ferite{}; std::array<bool, 8> vivo{}; };
    static Prima guarda(const Velivolo& v);
    void colpo(double t, const Velivolo& v, const Colpo& c, const Prima& p);
    void colpo(double t, const Mezzo& m, const Colpo& c, const std::vector<Attraversato>& tratti);
    void colpo(double t, const Uomo& u, const Colpo& c, std::size_t ferite, bool vivo);
    void colpo(double t, const Cosa& o, int quale, const Colpo& c, const Lesione& l, bool era_viva);
    void segui(double t, const std::deque<Velivolo>& corpi, const std::vector<Uomo>& uomini);       // chi muore più tardi, di quelle ferite

private:
    Radiografia& lastra(double t, Radiografia::Che che, int numero);
    static void aggiungi(Radiografia& r, double t, const Colpo& c, double v, std::vector<Attraversato> tratti);
};

}  // namespace kots
