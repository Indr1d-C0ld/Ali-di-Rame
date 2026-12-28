#pragma once
// La campagna del 1918, a quadri di 128 metri: pioppi lungo le strade maestre, siepi e gelsi fra i campi, viti maritate, boschi, cascinali, paesi col loro campanile.
// Una pianta sola, ripetibile: il paesaggio la dipinge vista dall'alto, da vicino si alza in rilievo, e la fisica ci fa sbattere gli aerei.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "nucleo/campo.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

struct Appezzamento {              // un campo lungo e stretto, girato col suo blocco di 900 m
    double cx = 1, sx = 0;         // il verso dei solchi
    double u = 0, v = 0, fu = 0, fv = 0, lu = 260, lv = 90;
    double k = 0;                  // che cosa ci cresce: sotto 0,30 viti, poi prato, poi arato
    double bordo() const { return std::min({fu, lu - fu, fv, lv - fv}); }
    static Appezzamento in(double X, double Y);
};
double strada_bianca(double X, double Y);          // distanza dalla più vicina; 1e9 dove non ce n'è
bool bosco_fitto(double X, double Y);              // nei boschi della pianura: qui alberi, altrove radure
enum class Versante : std::uint8_t { coltivo, prato, bosco, ghiaione, roccia };       // coltivo: la pianura e i fondovalle
Versante versante(double X, double Y, double quota, double ripido);                   // che cosa c'è su un colle, dalla quota e dalla pendenza (tangente)
Versante versante(double X, double Y);
double abeti(double X, double Y, double quota);      // quanta parte del bosco è di abeti: in basso castagni e faggi, più su quasi solo loro [S]

struct Cascina {                   // casa, stalla col fienile e rustico attorno all'aia
    bool c_e = false;
    double cx = 1, sx = 0;
    V3 aia;
    Cosa case_[3];
    static Cascina in(int i, int j);
    static Cascina presso(double X, double Y);     // quella il cui podere contiene il punto; c_e falso anche quando il punto è lontano dall'aia
    double distanza(double X, double Y) const;     // dal bordo dell'aia: negativa dentro
};

struct Borgo {                     // un paese: isolati di 52×38 m con dieci lotti attorno agli orti, vie un po' storte, una chiesa in piazza
    static constexpr double LU = 52, LV = 38;
    enum class Che : std::uint8_t { via, piazza, orto, vuoto, casa, rudere };
    struct Dove { Che che = Che::via; int iu = 0, iv = 0, lotto = -1; double lungo = 0, di_lato = 0, semi_lato = 1, caso = 0; };   // di_lato: dall'asse del colmo
    const Teatro::Paese* p = nullptr;
    double cx = 1, sx = 0;
    std::uint32_t seme = 0;
    int iu = 0, iv = 0;            // l'isolato della chiesa: il più vicino al centro che non stia in mezzo a una strada maestra
    explicit Borgo(const Teatro::Paese& q);
    Borgo(const Teatro::Paese& q, int i, int j);           // con la chiesa in un isolato dato
    Dove dove(double X, double Y) const;
    bool casa(int iu, int iv, int lotto, Cosa& c) const;   // lotto 0…9; 10 la chiesa, 11 il campanile. Falso se il lotto è vuoto o fuori dall'abitato
    void in_isolato(double X, double Y, double& su, double& sv) const;
};

enum class Verde : std::uint8_t { pioppo, tronco, gelso, siepe, vite, bosco, salice, abete, abbattuta };      // abbattuta: una chioma a terra, r è la mezza lunghezza e verso dove è caduta
struct Pianta {
    V3 p;                          // il piede
    double r = 1, h = 2, verso = 0;   // raggio della chioma, altezza, direzione della siepe o del filare
    Verde tipo = Verde::siepe;
    std::uint32_t seme = 0;
};
struct Quadro {
    std::vector<Pianta> piante;
    std::vector<Cosa> case_;
};

class Campagna {
public:
    static constexpr double LATO = 128;
    Quadro& in(int i, int j);                      // la prima volta si genera
    const Quadro* pronto(int i, int j) const;      // nullo se non c'è ancora
    void metti(int i, int j, Quadro q) { q_[chiave(i, j)] = std::move(q); }
    void ritocca(V3 p, const std::function<void(Quadro&)>& f);   // i quadri in cui può stare ciò che ha il piede in p
    void sgombra(V3 a, V3 b, double r);            // via piante e case entro r dal segmento: ci sta qualcosa della scena
    static Quadro genera(int i, int j, bool minuti = true);   // senza minuti: solo ciò che si vede da lontano (case, pioppi)
    static bool in_paese(const Teatro::Qui& q, double X, double Y);
    static int quadro(double x) { return static_cast<int>(std::floor(x / LATO)); }
    std::size_t quanti() const { return q_.size(); }
    void vuota() { q_.clear(); }

private:
    static std::uint64_t chiave(int i, int j) { return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)) << 32) | static_cast<std::uint32_t>(j); }
    std::unordered_map<std::uint64_t, Quadro> q_;
};
struct Ostacolo { Scatola s; double tenuta = 0, duro = 1; };   // quanto regge (N); duro: quanto schiaccia chi ci finisce contro
void ostacoli(const Pianta& p, std::vector<Ostacolo>& r);

}  // namespace kots
