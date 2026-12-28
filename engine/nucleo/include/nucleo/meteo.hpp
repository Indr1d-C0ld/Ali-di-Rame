#pragma once
// Il tempo che fa. Aria, vento, raffiche, pioggia, freddo: cambia la portanza, il fuoco, l'olio, la tela, e quello che si vede.
// Le nubi stanno in un posto: le stesse per chi ci si nasconde, per chi cerca e per chi disegna.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/casuale.hpp"
#include "nucleo/mate.hpp"
#include "nucleo/suolo.hpp"

namespace kots {

struct Cella {                     // un temporale: nasce, matura, si scioglie, e intanto cammina
    V3 pos;                        // adesso
    double raggio = 4000, forza = 0;   // m; 0–1 secondo l'età
};
struct Cumulo {                    // una nube, una per una: di che specie è, quanto è vecchia, e i mucchi d'aria di cui è fatta
    enum class Specie : std::uint8_t { straccio, piatto, tondo, torreggiante, banco, temporale } specie = Specie::tondo;
    struct Lobo { V3 c; double r; double piatto = 1; };   // piatto: quante volte è più largo che alto
    V3 pos;                        // il centro della base
    double r = 400, h = 500;       // m
    std::uint32_t seme = 0;
    int quanti = 0;
    static constexpr int LOBI = 24;
    std::array<Lobo, LOBI> lobi;   // coordinate del mondo
    double gobbe = 0, lega = 0;    // m: quanto sporgono i cavolfiori, quanto i mucchi si fondono
    double sfatta = 0;             // 0–1: quanto si sta sciogliendo. Prima i bordi, poi la base
    double tira = 1;               // quanta aria le sale sotto
    bool dentro(V3 p, double margine = 0) const;
    double corda(V3 a, V3 u, double l) const;      // m di nube lungo un raggio (u un versore, l metri)
};

struct Meteo {
    std::string nome = "sereno";
    double t0 = 15.0;              // °C a terra
    double umido = 0.5;            // umidità relativa
    double pioggia = 0.0;          // mm/h
    double nubi = 0.25;            // quanto cielo è coperto
    double base = 1800.0;          // m, quota delle nubi
    double visibile = 40000.0;     // m
    V3 vento;                      // al suolo; in quota rinforza e gira a destra
    double raffica = 0.0;          // m/s, scarto quadratico vicino a terra
    // --- quello che cambia con l'ora e col giorno (nucleo/clima.hpp). Coi valori di partenza non fa niente
    double p0 = 1013.25;           // hPa al livello del mare
    double inversione = 0, inv_cima = 300;     // K: di quanto l'aria a terra è più fredda di quella che ha sopra, e fin dove
    double nebbia_cima = 0, nebbia_vis = 300;  // m: lo strato basso, e quanto ci si vede dentro
    double foschia = 1500;         // m: la foschia sta sotto, dove l'aria si rimescola; sopra si vede lontano
    double termica = 0, zi = 1000; // m/s: la forza delle bolle d'aria calda, e fin dove salgono
    double neve = 0;               // cm a terra
    double neve_da = 1e9;          // m: da questa quota in su i monti sono bianchi, quel giorno
    double fango = 0;              // 0–1: quanto è inzuppato il prato
    double umido_legno = -1;       // l'umidità media del giorno, quella che il legno sente; −1: la stessa dell'aria
    bool nevica = false;
    double slancio = 0.40, stesura = 0.20, stracci = 0.15;     // 0–1, il carattere del giorno: nubi che crescono in alto, che si stendono a banchi, che il vento straccia
    double alte = 0, alte_a = 0;   // 0–1: quanto cielo coprono le nubi alte; 0 fili di cirro … 1 pecorelle
    bool cumuli = false;           // le nubi sparse stanno davvero in cielo, una per una
    std::uint32_t seme = 1;
    double ora = 12;               // solare dell'Europa centrale
    int anno = 134;                // il giorno dell'anno, da zero: erba, foglie, papaveri
    double fronde() const { return liscio(84, 125, anno) * liscio(334, 300, anno); }       // quante foglie hanno gli alberi [S]
    double autunno() const { return liscio(264, 305, anno); }
    double spenta() const { return std::max(liscio(112, 70, anno), liscio(305, 345, anno)); }   // quanto è spenta l'erba
    double diretta() const { return liscio(0.86, 0.60, nubi) * std::max(liscio(-0.02, 0.06, sole.z), buio() * liscio(0.03, 0.12, luna.z) * liscio(0.10, 0.45, piena)); }     // la luce che fa ombra: il sole, e di notte la luna
    // --- di notte
    double buio() const { return liscio(-0.03, -0.20, sole.z); }       // 0 giorno … 1 notte fatta: il sole dodici gradi sotto l'orizzonte
    double lunare() const {        // 0–1: quanta luce dà la luna, rispetto a quella piena e alta [C: cala col quadrato della fase, e con l'aria che attraversa]
        return luna.z < 0.01 ? 0.0 : std::pow(piena, 2.2) * std::pow(std::min(1.0, luna.z * 1.15), 0.42) * (1 - 0.88 * liscio(0.55, 0.95, nubi));
    }
    double ci_si_vede() const { return misto(1.0, 0.045 + 0.20 * lunare(), buio()); }           // quanto lontano si distingue una sagoma, rispetto al giorno [S]: a luna piena un quarto, a stelle uno su venti
    V3 deriva;                     // di quanto il vento ha spostato le nubi
    V3 sole{0.35, -0.70, 0.62};    // verso il sole
    V3 luna{0, 0, -1};             // verso la luna; piena: la parte illuminata
    double piena = 0;
    int giorno = -1;               // nucleo/clima.hpp; −1: un giorno qualunque. Serve alle stelle
    std::array<Cella, 6> celle{};
    int quante_celle = 0;

    Aria aria(double h) const {
        Aria a = isa(h);
        a.t += t0 - 15.0, a.p *= p0 / 1013.25;
        if (inversione > 0) a.t += inversione * std::clamp(h / std::max(50.0, inv_cima), 0.0, 1.0);
        a.rho = a.p / (287.053 * a.t);
        return a;
    }
    double gradi(double h) const { return aria(h).t - 273.15; }
    V3 vento_a(double h) const {   // legge di potenza, e la deviazione dello strato di attrito [S]
        const double k = std::pow(std::clamp(h, 1.5, 1500.0) / 10.0, 0.16), g = -0.45 * liscio(20, 900, h), c = std::cos(g), s = std::sin(g);
        return V3{vento.x * c - vento.y * s, vento.x * s + vento.y * c, 0} * k;
    }
    double legno() const { return umido_legno < 0 ? umido : umido_legno; }
    double scossa(double h, bool nube) const {   // m/s: lo scarto delle raffiche. Il vento le fa vicino a terra, il sole a un terzo dello strato rimescolato
        const double z = std::clamp(h / std::max(200.0, zi), 0.0, 1.1), bolle = termica * std::sqrt(1.8 * std::pow(z, 2.0 / 3) * std::pow(std::max(0.0, 1 - 0.8 * z), 2));
        return raffica * (0.45 + 0.55 * std::exp(-h / 500)) + 0.45 * bolle + (nube ? 1.8 : 0.0);
    }
    double agitazione(double h) const {   // quanto l'aria strappa ciò che ci galleggia: m²/s³, dallo scarto delle raffiche su vortici di trecento metri [C]; anche l'aria ferma si muove un poco
        const double s = scossa(h, dentro_nube(h));
        return 2e-4 + 1.2 * s * s * s / 300;
    }
    // --- le nubi
    bool coperto() const { return nubi > 0.8; }
    double cima() const { return base + 700; }
    bool dentro_nube(double h) const { return coperto() && h > base && h < cima(); }
    bool dentro_nube(V3 p) const;                       // lo strato, o un cumulo
    // La nube più comoda in cui sparire: abbastanza grande, non più lontana di `fino`, e a una quota che un aereo raggiunge strada facendo. Falso: non ce n'è
    bool rifugio(V3 p, V3 verso, double fino, V3& dove) const;
    void presso(V3 p, double r, std::vector<Cumulo>& q) const;   // i cumuli entro r (in pianta)
    const Cumulo& torre(int k) const;                   // il cumulonembo sopra la cella k: tronco, fianchi, incudine
    double rovescio(V3 p) const;                        // 0–1: quanto si è sotto un temporale
    double pioggia_a(V3 p) const;                       // mm/h, qui; sopra le nubi non piove
    V3 bolla(V3 p) const;                               // l'aria che sale sotto i cumuli e scende attorno; sotto i temporali cade
    double visibile_fra(double a, double b) const {     // lungo un raggio fra due quote: la parte che attraversa la foschia, e quella che sta sopra
        if (a > b) std::swap(a, b);
        const double q = b <= foschia ? 1.0 : a >= foschia ? 0.0 : (foschia - a) / (b - a);
        return 1 / (q / visibile + (1 - q) / std::max(visibile, 60000.0));
    }
    double visibile_a(double h) const { return h < nebbia_cima ? nebbia_vis : dentro_nube(h) ? 60.0 : visibile_fra(h, h + 1); }
    double abbaglio(V3 verso) const {                   // 0–1: guardando di là si ha il sole negli occhi [S]: entro otto gradi non si distingue niente, oltre sedici non disturba più
        const double l = norma(verso);
        return l > 0 && sole.z > 0 ? diretta() * liscio(std::cos(16 * GRADI), std::cos(8 * GRADI), punto(verso, sole) / l / norma(sole)) : 0.0;
    }
    double molle(Terreno t) const {                    // l'attrito in più sotto le ruote [S]: il fango, se non è gelato; la neve, un centesimo per centimetro
        if (t == Terreno::acqua || t == Terreno::ghiaia) return 0;
        return 0.09 * fango * liscio(-1.5, 1.0, t0) + 0.01 * std::min(neve, 20.0);
    }
    double velo(V3 a, V3 b) const;                      // quanta aria sporca c'è in mezzo: 1 è il limite, oltre non si vede
    double nube_fra(V3 a, V3 b, double basta = 60) const;     // m di cumulo o di torre fra due punti; ci si ferma appena bastano

    // I tempi del gioco: numeri [S], plausibili per il Veneto fra gennaio e giugno
    static Meteo sereno() { return {}; }
    static Meteo fisso(const char* n, double t, double ur, double mm, double copre, double b, double vede, V3 v, double r) {
        Meteo m;
        m.nome = n, m.t0 = t, m.umido = ur, m.pioggia = mm, m.nubi = copre, m.base = b, m.visibile = vede, m.vento = v, m.raffica = r;
        return m;
    }
    static Meteo inverno() { return fisso("gelo sereno", -3.0, 0.70, 0.0, 0.10, 3000, 30000, {2.0, -2.5, 0}, 0.6); }
    static Meteo tramontana() { return fisso("tramontana", 6.0, 0.35, 0.0, 0.15, 3000, 60000, {3.0, -9.0, 0}, 2.2); }
    static Meteo pioggia_di_giugno() { return fisso("pioggia", 13.0, 0.97, 6.0, 0.95, 900, 6500, {-3.5, 3.0, 0}, 1.5); }
    static Meteo afa() { return fisso("afa", 29.0, 0.48, 0.0, 0.45, 1500, 11000, {1.0, 0.5, 0}, 1.2); }   // umidità: quella che mette la base dei cumuli a 1.500 metri [C]
};

// Aria agitata: tre rumori che si smorzano da soli. Nella nube e vicino al suolo più forti
struct Raffica {
    V3 u;
    void passo(double dt, double forza, double v, Casuale& c) {
        const double tau = std::clamp(90.0 / std::max(10.0, v), 0.6, 6.0), k = dt / tau, s = forza * std::sqrt(6.0 * k);
        u = u * (1 - k) + V3{c.uniforme(-1, 1), c.uniforme(-1, 1), 0.8 * c.uniforme(-1, 1)} * s;
    }
    void cala(double dt, double v) { u = u * (1 - dt / std::clamp(90.0 / std::max(10.0, v), 0.6, 6.0)); }     // usciti dalla nube in aria ferma, l'ultima raffica si spegne: non resta addosso
    V3 a(double h) const { const double k = std::max(0.0, h) / (std::max(0.0, h) + 4.5); return {u.x, u.y, u.z * k}; }   // contro il suolo i vortici sono grandi quanto l'altezza: su un'apertura di nove metri quelli verticali si annullano [C]
};

}  // namespace kots
