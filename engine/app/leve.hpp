#pragma once
// Le leve del giocatore: che cosa fa ogni asse e ogni pulsante. I profili sono file TOML in data/leve, più quelli di chi gioca. Senza SDL: la periferica arriva già letta.

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "volo.hpp"

namespace kots {

enum class Funzione {
    rollio, beccheggio, imbardata, manetta, guarda_x, guarda_y,                       // assi
    fuoco, bomba, taglia, piu_gas, meno_gas, dietro, sinistra, destra, sopra, strumenti,         // pulsanti che si tengono
    motore, vista, ginocchio, automatico, rientro, svelto, lento, numeri, aiuto, rapporto, ordini, posto, lampada, un_motore, fari, paracadute, persiane_chiudi, persiane_apri, serbatoio_via, gesti,
    QUANTE
};
inline constexpr int FUNZIONI = static_cast<int>(Funzione::QUANTE), ASSI_DI_VOLO = 6;
const char* chiave(Funzione f);        // com'è scritta nei file
const char* dicitura(Funzione f);      // com'è scritta sullo schermo
const char* spiega(Funzione f);        // che cosa muoveva davvero, in due parole

struct Periferica {                    // com'è adesso
    enum class Tipo { leva, pad };
    int id = 0;
    std::string nome;
    std::uint16_t casa = 0, prodotto = 0;      // numeri USB
    Tipo tipo = Tipo::leva;
    std::string marca;                         // «xbox», «playstation», «nintendo»: come si chiamano i tasti
    std::vector<double> assi;                  // −1…1, come arrivano
    std::vector<bool> tasti;
    std::vector<std::uint8_t> cappelli;        // 1 su, 2 destra, 4 giù, 8 sinistra
};

// Un comando fisico: un asse, un pulsante, o un verso del cappello
struct Presa {
    enum class Che { niente, asse, tasto, cappello } che = Che::niente;
    int n = 0;
    int verso = 0;                             // asse: +1 o −1; cappello: 1 su, 2 destra, 4 giù, 8 sinistra
    bool operator==(const Presa&) const = default;
};
struct Asse {                          // come si legge un asse
    Presa da, contro;                          // contro: un secondo asse che spinge dall'altra parte (i grilletti di un pad, le due punte di una pedaliera)
    double minimo = -1, centro = 0, massimo = 1;   // calibrazione
    double zona = 0.04, curva = 0.25, corsa = 1;   // zona morta; 0 lineare … 1 dolce al centro; quanta corsa basta per arrivare in fondo
    double leggi(double grezzo) const;         // −1…1
    double leva(double grezzo) const;          // 0…1: la manetta non ha un centro
};

struct Profilo {
    std::string nome, nota, file;
    bool pad = false, di_serie = true;         // di serie: viene col gioco
    bool provato = false;                      // sull'apparecchio vero
    std::string sagoma = "leva";               // che figura si disegna
    std::vector<std::pair<std::uint16_t, std::uint16_t>> usb;
    std::vector<std::string> parole;           // pezzi del nome, minuscoli
    std::array<Asse, ASSI_DI_VOLO> assi;
    std::array<std::vector<Presa>, static_cast<std::size_t>(FUNZIONI)> tasti;      // dalla settima funzione in poi
    std::map<int, std::string> nomi;           // come si chiama ogni pulsante su quell'apparecchio
    double vibra = 0.7;

    static Profilo leggi_file(const std::string& percorso);        // std::runtime_error
    static Profilo da_testo(const std::string& toml, const std::string& dove);
    std::string testo() const;                 // TOML
    bool salva(const std::string& percorso) const;
    int adatto(const Periferica& p) const;     // 0 no; più alto, più è lui
    void assegna(Funzione f, Presa p);         // toglie quella presa a chi l'aveva
    void togli(Funzione f);
    std::string presa_di(Funzione f, const std::string& marca = "") const;   // «grilletto», «asse 3», «cappello su»
    std::string nome_presa(const Presa& p, const std::string& marca = "") const;
};

// Tutto quello che è attaccato, ciascuno col suo profilo
class Leve {
public:
    explicit Leve(const std::string& di_serie, const std::string& mie = "");   // cartelle
    void aggiorna(const std::vector<Periferica>& ora);     // una volta a quadro
    bool c_e() const { return !attaccate_.empty(); }
    void in(Tasti& t);                               // si somma alla tastiera: chi si muove di più comanda
    const std::vector<Funzione>& premute() const { return premute_; }    // appena premute in questo quadro
    bool tenuta(Funzione f) const;
    struct Attaccata { Periferica p; Profilo profilo; std::vector<double> riposo; bool visto = false; };
    std::vector<Attaccata>& attaccate() { return attaccate_; }
    const std::vector<Attaccata>& attaccate() const { return attaccate_; }
    const std::vector<Profilo>& libreria() const { return libreria_; }
    void profilo(int quale, int di_libreria);              // cambia preset all'apparecchio
    std::string salva(int quale);                          // nella cartella di chi gioca; rende il percorso, vuoto se non riesce
    // --- l'archivio: i profili di chi gioca hanno un nome, si copiano, si prestano, si buttano. Quelli del gioco restano com'erano
    int crea(int da, const std::string& nome, int quale = -1);         // da −1: vuoto. quale: per quell'apparecchio, che lo prende. Rende il posto in libreria, −1 se non riesce
    bool rinomina(int di_libreria, const std::string& nome);
    bool butta(int di_libreria);                                       // nel cestino della cartella
    int importa(const std::string& percorso, std::string& perche);     // −1, e perché
    bool esporta(int di_libreria, const std::string& percorso) const;
    void scegli(int quale, int di_libreria);                           // lo prende, e la prossima volta è ancora il suo
    int in_uso(int quale) const;                                       // il posto in libreria; −1
    const std::string& cartella() const { return mie_; }
    Presa mossa(int quale) const;                          // quale comando si sta muovendo adesso rispetto al riposo
    void a_riposo(int quale);                              // «adesso non tocco niente»
    std::vector<std::string> errori;                       // file che non si leggono: si dice, non si tace

private:
    std::string mie_;
    std::vector<Profilo> libreria_;
    std::map<std::string, std::string> scelte_;            // apparecchio → il file del suo profilo
    static std::string chi_e(const Periferica& p);
    void ricorda(const Periferica& p, const std::string& file);
    std::string libero(const std::string& nome) const;     // un file nuovo, che non c'è ancora
    std::string nome_nuovo(std::string nome) const;        // idem un nome
    std::vector<Attaccata> attaccate_;
    std::array<bool, static_cast<std::size_t>(FUNZIONI)> tenute_{}, prima_{};
    std::vector<Funzione> premute_;
    double manetta_vista_ = -1;                            // la manetta comanda solo dopo che si è mossa
    bool manetta_viva_ = false;
};

}  // namespace kots
