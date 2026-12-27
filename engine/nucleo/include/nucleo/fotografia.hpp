#pragma once
// La fotografia dall'alto, com'era: lastre di vetro 13×18, un otturatore, una leva da tirare fra una e l'altra, e la luce che c'è.
// Una lastra vale per quello che ha davvero davanti: quota e focale dicono quanto terreno copre, assetto, scosse, foschia e diaframma dicono quanto si legge.
// Lamperti: 24 lastre, cambio per gravità con una leva, otturatore centrale a 1/150 [F A45]. Austro-ungarica: 50 cm su culla, magazzini a mano da sei [F A45, A46].

#include <array>
#include <bitset>
#include <string>

#include "nucleo/mate.hpp"
#include "nucleo/meteo.hpp"

namespace kots {

struct Velivolo;

struct Lastra {                    // una fotografia dall'alto, e com'era l'aereo quando si è aperto l'otturatore
    double t = 0;
    V3 p;
    double prua = 0;
    int posto = 0;                 // quale tratto della striscia copre
    Quat asse;                     // della macchina: x verso il lato alto della lastra, z verso il cielo
    double focale = 0.25, corto = 0.13, lungo = 0.18;       // m
    double suolo = 0;              // quota del terreno lì sotto
    double mosso = 0;              // mm sulla lastra: rollio, beccheggio, avanzamento, vibrazione, per la durata della posa
    double velo = 0;               // quanta aria sporca c'è in mezzo: 1 non si vede più niente
    double posa = 0;               // diaframmi di troppo (più) o di meno
    std::bitset<96> nubi;          // la lastra in 12×8 riquadri: un segno dove una nube copre il terreno
    double annuvolata() const;     // quanta parte: 0–1
    double alta() const { return p.z - suolo; }
    double scala() const { return alta() / focale; }          // uno a tanto
    double pende() const;          // rad, dalla verticale
    double leggibile() const;      // 0–1
    bool buona() const { return leggibile() >= 0.5; }
    std::string difetto() const;   // «mossa», «velata»…; vuoto: è buona
    bool prende(V3 terra) const;   // quel punto del terreno è caduto sulla lastra
    bool vede(V3 terra) const;     // … e non c'era una nube davanti
    int riquadro(V3 terra) const;  // quale dei novantasei; −1 fuori
    std::array<V3, 4> impronta() const;                        // i quattro angoli, sul terreno
};

struct MacchinaAerea {
    static constexpr std::array<double, 6> DIAFRAMMI{4.5, 6.3, 9, 12.5, 18, 25};     // uno stop l'uno
    static MacchinaAerea di(bool nostra);
    std::string nome;
    bool per_gravita = true;       // la lastra scende da sola, se l'aereo è in piano
    double focale = 0.25, tempo = 1.0 / 150;
    int magazzino = 24, magazzini = 1;                         // quante lastre in uno, quanti a bordo
    double cambio = 1.8, scambio = 7;                          // s: la leva; il magazzino nuovo
    // --- adesso
    int dentro = 24, usati = 1, scatti = 0, diaframma = 2;
    double manca = 0;              // s al prossimo scatto possibile
    double da_scatto = 1e9;        // il cronometro
    double deriva = 0;             // rad: la macchina girata nella culla
    bool incastrata = false;       // la leva è tirata ma la lastra non scende: ala in piano!
    bool nuovo_magazzino = false;  // si sta cambiando il magazzino, non la lastra
    bool pronta() const { return manca <= 0 && dentro > 0; }
    bool finita() const { return dentro <= 0 && usati >= magazzini; }
    int restano() const { return dentro + (magazzini - usati) * magazzino; }
    void passo(double dt, const Velivolo& v, double mani);     // mani: 0–1, quanto può fare chi la tiene
    bool scatta(Lastra& l, const Velivolo& v, const Meteo& m, double t, double suolo);     // falso: non è pronta
    static double luce(const Meteo& m, double quota);          // il diaframma giusto per questa luce, in posti di DIAFRAMMI
    double intervallo(double alta, double v_suolo, double sovrapposta) const { return (1 - sovrapposta) * 0.13 * alta / focale / std::max(10.0, v_suolo); }   // s
};

}  // namespace kots
