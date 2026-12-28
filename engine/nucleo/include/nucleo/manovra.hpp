#pragma once
// Le figure: sequenze di comandi veri sulla fisica vera, com'erano insegnate nel 1918 (docs/ricerca/50_piloti.md). Nessuna rotaia: chi entra lento,
// o tira troppo, o non ha quota, la sbaglia come l'avrebbe sbagliata allora.

#include <cstdint>

#include "nucleo/velivolo.hpp"

namespace kots {

enum class Acrobazia : std::uint8_t { nessuna, scivolata, candela, vite, immelmann, rovesciata, looping, tonneau };
inline constexpr int FIGURE = 8;
const char* nome_di(Acrobazia f);

struct Manovra {
    enum class Fine : std::uint8_t { in_corso, riuscita, mancata };
    Acrobazia f = Acrobazia::nessuna;
    Fine fine = Fine::riuscita;
    int fase = 0, lato = 1;            // lato: 1 a sinistra, −1 a destra
    double da = 0, in_fase = 0;        // s dall'inizio, s in questa fase
    double quota0 = 0, vel0 = 0;
    double girato = 0, rollato = 0, voltato = 0;      // rad: quanto è passato attorno alle ali, attorno alla fusoliera, sull'orizzonte

    bool in_corso() const { return f != Acrobazia::nessuna && fine == Fine::in_corso; }
    void comincia(Acrobazia quale, const Velivolo& io, int lato_, double mano, double caso = 0.5);       // mano: 0 inesperto, 1 asso; caso: 0…1, quanto gli va storta oggi
    Comandi passo(const Velivolo& io, double alto, double dt);
    void lascia() { f = Acrobazia::nessuna, fine = Fine::riuscita; }

    static double abilita(Acrobazia f);                      // sotto questa mano, o non la si conosce o la si sbaglia quasi sempre
    static double quota_che_serve(Acrobazia f, const Velivolo& io);         // m sul terreno, prima di cominciare
    static double velocita_che_serve(Acrobazia f, const Velivolo& io);      // m/s all'ingresso
    static double stallo(const Velivolo& io);             // m/s, col peso d'adesso e l'aria di qui

private:
    double mano_ = 0.5, integ_ = 0, prua_ = 0, giri_ = 1.5, goffo_ = 0, avvita_ = 0;
    Comandi c_;
    double tira(const Velivolo& io, double g, double dt);
    void dopo(int n) { fase = n, in_fase = 0; }
};

}  // namespace kots
