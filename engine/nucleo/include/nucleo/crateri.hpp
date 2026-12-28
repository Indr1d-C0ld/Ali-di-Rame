#pragma once
// La forma di una buca: conca, orlo, corona di zolle, acqua sul fondo. Una formula sola, la stessa per chi ci mette dentro una ruota o un piede e per chi la disegna.
// Il seme viene dal posto: la stessa buca è uguale dalla cabina, nel replay e domani. Misure e fonti in docs/ricerca/49_crateri.md.

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "nucleo/mate.hpp"
#include "nucleo/suolo.hpp"

namespace kots {

enum class Letto : std::uint8_t { terra, prato, ghiaia, roccia, bosco, strada };      // in che cosa è scavata
enum class Spoletta : std::uint8_t { pronto, ritardo, schianto };       // la spoletta scatta al tocco; un attimo dopo, già sotto; un aereo entrato di muso

struct Cratere {
    V3 p;                          // il centro; z non conta: le altezze sono scarti dal suolo com'era
    double r = 1;                  // m, dal centro all'orlo, in media
    double fondo = 0.9, orlo = 0.2;// m, sotto e sopra il suolo
    double lungo = 1;              // quanto è allungata lungo il tiro
    double verso = 0;              // rad: da dove a dove andava il colpo
    double radente = 0;            // 0: caduto dritto; 1: di striscio
    double acqua = -99;            // m: il pelo dell'acqua, rispetto al suolo
    std::uint32_t seme = 0;
    Letto letto = Letto::terra;
    double cv = 1, sv = 0, piega = 0.7, fin = 2.6;      // conti già fatti: il verso, la curva della conca, il quadrato di fin dove arriva
    void conti();
    static constexpr double FIN_DOVE = 2.1;          // oltre tanti raggi il suolo è quello di prima
    double portata() const { return FIN_DOVE * r * lungo * 1.22; }
    double distanza(double X, double Y) const;       // 0 al centro, 1 sull'orlo, coi suoi sbreghi
    double altezza(double s, double X, double Y) const;     // m sul suolo di prima; s è la distanza
};

// Nasce: il seme e le irregolarità dal posto, le proporzioni dal letto e dalla spoletta. radente: 0–1
Cratere cratere(V3 p, double r, Letto letto, Spoletta come = Spoletta::pronto, double verso = 0, double radente = 0);
void invecchia(Cratere& c, double fresca);           // l'orlo cala, il fondo si riempie
Letto letto_di(double x, double y);                  // sulla carta
double falda(double x, double y);                    // m sotto il suolo a cui si trova l'acqua: in riva al Piave è vicina [S]

// Le buche di mesi di guerra, lungo la linea: non sono scritte da nessuna parte, nascono dal posto e valgono per l'occhio, per le ruote e per chi pianta gli alberi.
// Quelle che possono toccare questo punto, al più nove; valgono fino alla chiamata dopo
constexpr double PASSO_LINEA = 11;
int buche_di_linea(double x, double y, const Cratere* fuori[9]);
bool in_buca_di_linea(double x, double y, double entro = 1.15);

// Tutte le buche di una scena, in una griglia: chi arriva dopo scava in quelle di prima
class Crateri {
public:
    void metti(const Cratere& c);
    void vuota() { tutti_.clear(), caselle_.clear(), spianate_.clear(); }
    bool linea = false;                              // sulla carta contano anche quelle della linea
    void spiana(V3 a, V3 b, double r);               // qui ci si è accampati: le buche vecchie della linea sono state colmate
    void vicine(V3 o, double lontano, std::vector<Cratere>& fuori) const;      // quelle della linea, attorno a chi guarda
    std::size_t quanti() const { return tutti_.size(); }
    const std::vector<Cratere>& tutti() const { return tutti_; }
    double quota(double x, double y, bool* bagnato = nullptr, const Cratere** quale = nullptr) const;     // m da aggiungere al suolo
    V3 pendenza(double x, double y) const;           // la normale
    bool dentro(double x, double y) const;           // in una conca, o sull'orlo
    const Cratere* davanti(V3 a, V3 u, double lungo, double largo, double minimo) const;     // il primo che ingombra una striscia di strada

private:
    int di_linea(double x, double y, const Cratere* fuori[9]) const;
    std::unordered_set<std::int64_t> spianate_;
    static constexpr double CASA = 8;
    static std::int64_t casa(int i, int j) { return (static_cast<std::int64_t>(i) << 32) ^ static_cast<std::uint32_t>(j); }
    std::vector<Cratere> tutti_;
    std::unordered_map<std::int64_t, std::vector<int>> caselle_;
};
double sovrapponi(double prima, const Cratere& c, double s, double X, double Y);    // il suolo dopo questa buca, sapendo com'era

// Il suolo, più le buche
class SuoloScavato : public Suolo {
public:
    const Suolo* sotto = nullptr;
    const Crateri* buche = nullptr;
    PuntoSuolo in(double x, double y) const override;
};

}  // namespace kots
