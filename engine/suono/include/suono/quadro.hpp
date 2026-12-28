#pragma once
// Che cosa si sente in un istante: motori, fili, soffi, e i colpi appena arrivati. Lo scrive Ascolto leggendo la fisica, lo suona Sintesi.
// Le pressioni sono pascal veri all'orecchio. Così un pezzo copre l'altro come nella realtà, e nessuno ha un «volume» scelto a mano.

#include <array>
#include <cstdint>
#include <vector>

namespace kots {

struct Via {                       // dalla sorgente alle due orecchie: 0 sinistra, 1 destra
    std::array<float, 2> passa{1, 1};
    std::array<float, 2> taglio{20000, 20000};   // Hz
    float scarto = 0;              // s; positivo: arriva prima a sinistra
};

struct VoceMotore {
    int chi = 0;
    enum class Specie : std::uint8_t { rotativo, linea, camion } specie = Specie::rotativo;
    int cilindri = 9;
    int pale = 2;
    float giri = 0, nominali = 126;          // rad/s; giri già spostati dall'effetto Doppler
    float forza = 0;                         // quanto spinge la combustione, 0–1
    float scarico = 0;                       // Pa efficaci dello scarico, a piena forza e giri nominali
    std::array<float, 12> canna{};           // compressione di ogni cilindro, 0–1
    float mancanza = 0, batte = 0, detona = 0, stride = 0;   // a secco; bronzine; troppo caldo; metallo che grippa
    bool biella = false;
    std::array<float, 16> elica{};           // Pa efficaci delle armoniche dell'albero, dalla prima
    float riduzione = 1, denti = 0;          // giri d'elica per giro d'albero; quanto cantano gli ingranaggi
    float scia = 0;                          // Pa efficaci: l'aria dell'elica che sbatte addosso a chi ascolta
    Via via;
};
struct VoceFilo {
    int chi = 0;
    float f = 0, banda = 30;                 // Hz
    std::array<float, 2> p{};                // Pa efficaci
};
enum class Timbro : std::uint8_t { vento, fuoco, fischio, vapore, sbatte, tremito, rotola, striscia, pioggia, fronte, matita };
struct VoceSoffio {
    int chi = 0;
    Timbro timbro = Timbro::vento;
    float p = 0, f = 200, ritmo = 10;        // Pa efficaci; Hz del timbro; battiti al secondo
    Via via;
};

enum class Specie : std::uint8_t {
    bocca, congegno, cannone, scoppio, shrapnel, fronte_sonoro, tela, legno, metallo, liquido, corpo, vetro, schianto, strappo, fune, tonfo, zolla, spruzzo, passo, scricchiolio, vampa, scoppiettio, leva, cuore, respiro,
    carta, timbro, tasto,
    segno                          // un nostro colpo che entra in un altro aeroplano
};
enum class Pasta : std::uint8_t { tela, legno, metallo };
struct Impulso {
    double t = 0;                  // quando arriva all'orecchio, tempo del gioco
    Specie specie = Specie::tela;
    float p = 1;                   // Pa di picco all'orecchio
    float durata = 0.001f;         // s della fase positiva, per gli scoppi
    float f = 200;                 // Hz del modo più basso di ciò che è stato colpito
    float grande = 0.5f;           // 0–1: quanto è grosso l'evento, quante schegge
    std::uint64_t seme = 1;
    Via via;
    std::uint8_t arma = 0;         // la voce in Banca; 0: non si sa
    float eco = 0;                 // 0–1: quanto terreno c'è attorno a chi spara
    bool addosso = false;          // è successo nel nostro aeroplano
    Pasta materia = Pasta::tela;      // per `segno`: che cosa abbiamo preso
};

// Le famiglie di suoni che chi gioca può alzare e abbassare. L'orecchio si abitua al rumore vero, com'era: il volume si applica dopo
enum class Famiglia : std::uint8_t { motori, vento, armi, scoppi, danni, corpo, carte, segno };
inline constexpr std::size_t FAMIGLIE = 8;
Famiglia famiglia(Timbro t);
Famiglia famiglia(Specie s);

struct QuadroSonoro {
    double t = 0;
    std::vector<VoceMotore> motori;
    std::vector<VoceFilo> fili;
    std::vector<VoceSoffio> soffi;
    std::vector<Impulso> impulsi;
    float sordo = 0;               // 0–1: uno scoppio vicino, o i sensi che se ne vanno
    float fischia = 0;             // 0–1: le orecchie fischiano
};

}  // namespace kots
