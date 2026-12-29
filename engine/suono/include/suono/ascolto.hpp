#pragma once
// La regia: guarda la scena con le orecchie. Legge la fisica (mai la cambia) e dice che cosa arriva, quanto forte, da che parte e quando.
// Il suono viaggia: lo scoppio lontano si vede prima e si sente dopo, l'aereo che viene addosso suona più acuto, la palla schiocca prima dello sparo.

#include <deque>
#include <map>
#include <vector>

#include "nucleo/scena.hpp"
#include "suono/quadro.hpp"

namespace kots {

struct Orecchio {
    V3 pos, vel;
    Quat q;                        // la testa: x avanti, y sinistra
    int a_bordo = 0;               // numero del velivolo in cui siede; 0: sta fuori
};

class Ascolto {
public:
    void azzera();                 // si ricomincia: niente eco del volo di prima
    const QuadroSonoro& segui(const Scena& z, const Orecchio& o, double dt);
    const QuadroSonoro& quadro() const { return q_; }
    void mano(Specie s, double p, double f, double tra = 0) { mani_.push_back({s, p, f, tra}); }     // un rumore fatto da chi ascolta: una leva, un otturatore
    std::size_t in_viaggio() const { return fronti_.size(); }

private:
    struct Rumorino { Specie s; double p, f, tra; };
    std::vector<Rumorino> mani_;
    // Un'onda partita e non ancora arrivata: si allarga alla velocità del suono finché tocca l'orecchio
    struct Fronte {
        double t = 0;
        V3 p;
        Specie specie = Specie::tela;
        double uno = 1;            // Pa di picco a un metro; per gli scoppi conta `kg`
        double kg = 0;
        double durata = 0.001, f = 200, grande = 0.5;
        std::uint64_t seme = 1;
        double manca = 1e18;       // m che mancavano al quadro prima
        int di = 0;                // velivolo da cui parte
        double chiuso = 20000;     // Hz: ciò che la fusoliera attorno lascia passare
        double passa_a = 0;        // onda di testa: quanto passa vicino la palla, e a che Mach
        double mach = 0, calibro = 0.0077;
        std::uint8_t arma = 0;
        double eco = 0;
        Pasta materia = Pasta::tela;
    };
    struct Passato { double t; V3 pos, vel, asse; float giri, forza, mancanza, spinta, potenza; };
    struct Memoria {               // com'era ogni velivolo al quadro prima
        std::array<std::deque<Passato>, 3> storie;     // una per motore
        std::vector<int> colpi;
        std::vector<double> leva;                      // a che punto è il gesto sull'otturatore del moschetto
        std::vector<bool> cavi, parti;
        std::array<bool, 13> quadro{};
        double botte = -1e9, lavoro = 0, scavo = 0, vampata = 0, scoppi = 0, urto = 0, potenza_terra = 0;
        bool a_terra = false;
        std::array<bool, 3> bielle{};
        int rubinetto = 0;
        double pompa = 0;
    };
    struct Passi { std::array<bool, 2> alto{}; };

    QuadroSonoro q_;
    std::vector<Fronte> fronti_;
    std::map<int, Memoria> mem_;
    std::vector<Passi> passi_;
    std::vector<std::size_t> scoppi_;
    std::vector<int> partiti_;
    std::size_t botti_ = 0, impatti_ = 0;
    Casuale caso_{0x50e0u};
    double c_ = 340, prima_ = -1, sordo_ = 0, fischia_ = 0, cuore_ = 0, fiato_ = 0, tuono_ = 2;
    double gradi_ = 15, umido_ = 0.5, atm_ = 1;
    std::array<double, 24> assorbe_{};       // dB/m, tabella di questo quadro
    const Scena* z_ = nullptr;
    Orecchio o_;

    Via via(V3 da, double r, double chiuso = 20000) const;
    double taglio(double r) const;
    void lancia(Fronte f) { fronti_.push_back(f); }
    void velivolo(const Velivolo& v, double dt);
    void motore(const Velivolo& v, Memoria& m, int n);
    void fili(const Velivolo& v);
    void soffi(const Velivolo& v, Memoria& m, double dt);
    void fatti(const Velivolo& v, Memoria& m, double dt);
    void palle(double dt);
    void terra(double dt);
    void corpo(double dt);
    void arrivi();
};

}  // namespace kots
