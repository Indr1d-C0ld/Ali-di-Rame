#pragma once
// Il rilievo: colli e monti veri, dalle altezze SRTM della NASA (tools/rilievo.py), su una griglia di cento metri. La pianura è a quota zero.
// Fra un nodo e l'altro la superficie è fatta di triangoli: gli stessi che si vedono, così le ruote toccano dove tocca l'occhio.

#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mate.hpp"

namespace kots {

struct Teatro;

class Rilievo {
public:
    static const Rilievo& piave();                       // letto una volta sola, coi campi spianati e i fiumi nel loro letto
    static Rilievo carica(const std::string& percorso);  // senza ritocchi
    void adatta(const Teatro& t);

    double quota(double x, double y) const {             // la superficie vera, a triangoli
        double u, v;
        const std::int16_t* p = casella(x, y, u, v);
        if (!p) return 0;
        const double a = p[0], b = p[1], c = p[nx_], d = p[nx_ + 1];
        return (u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v) * iscala_;
    }
    V3 normale(double x, double y) const;                // quella del triangolo: la usa la fisica
    V3 liscia(double x, double y) const;                 // sfumata fra i nodi: la usa la luce
    double ripido(double x, double y) const { const V3 n = liscia(x, y); return std::sqrt(n.x * n.x + n.y * n.y) / n.z; }      // tangente della pendenza
    double attorno(double x, double y, double raggio) const;                                                                    // la quota più alta in quel raggio, per eccesso
    bool nasconde(V3 da, V3 a) const;                    // c'è un monte in mezzo
    double libera(V3 da, V3 a) const;                    // di quanto la linea fra due punti passa sopra la terra; negativo: c'è un monte in mezzo
    bool piatto(double x, double y) const { double u, v; const std::int16_t* p = casella(x, y, u, v); return !p || !(p[0] | p[1] | p[nx_] | p[nx_ + 1]); }

    // la griglia, per chi la disegna
    int nx() const { return nx_; }
    int ny() const { return ny_; }
    double x0() const { return x0_; }
    double y0() const { return y0_; }
    double passo() const { return passo_; }
    double nodo(int i, int j) const { return z_[static_cast<std::size_t>(j) * static_cast<std::size_t>(nx_) + static_cast<std::size_t>(i)] * iscala_; }
    static constexpr int QUADRO = 32;                    // caselle per lato di un riquadro
    double cima(int qi, int qj) const { return cime_[static_cast<std::size_t>(qj * qx_ + qi)] * iscala_; }     // la più alta del riquadro
    int quadri_x() const { return qx_; }
    int quadri_y() const { return qy_; }

private:
    int nx_ = 0, ny_ = 0, qx_ = 0, qy_ = 0, giu_ = 0;
    double x0_ = 0, y0_ = 0, yr_ = 0, passo_ = 100, ipasso_ = 0.01, iscala_ = 0.125;
    std::vector<std::int16_t> z_, cime_;
    std::vector<std::int8_t> pende_;                     // due per nodo: −dz/dx e −dz/dy, compressi
    const std::int16_t* casella(double x, double y, double& u, double& v) const {
        u = (x - x0_) * ipasso_, v = (y - yr_) * ipasso_;      // dall'origine di sempre: così le quote di prima tornano uguali fino all'ultima cifra
        if (!(u >= 0 && v >= -giu_ && u < nx_ - 1 && v < ny_ - 1 - giu_)) return nullptr;
        const int i = static_cast<int>(u), j = static_cast<int>(v) - (v < static_cast<int>(v));
        u -= i, v -= j;
        return &z_[static_cast<std::size_t>(j + giu_) * static_cast<std::size_t>(nx_) + static_cast<std::size_t>(i)];
    }
    void conta();
};

// La quota della terra vera, per chi posa qualcosa sulla carta
inline double quota_vera(double x, double y) { return Rilievo::piave().quota(x, y); }
inline V3 a_terra(V3 p) { return {p.x, p.y, quota_vera(p.x, p.y)}; }

}  // namespace kots
