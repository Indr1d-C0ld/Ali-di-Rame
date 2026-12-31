#include "nucleo/rilievo.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "nucleo/teatro.hpp"

namespace kots {

namespace {
constexpr double PIENA = 42;         // i centoventisette passi della pendenza compressa: tangente = (p/42)·|p/42|, fino a 9
std::int8_t stringi(double t) { return static_cast<std::int8_t>(std::clamp(static_cast<int>(std::lround(std::copysign(std::sqrt(std::abs(t)), t) * PIENA)), -127, 127)); }
double allarga(double p) { return p * std::abs(p) / (PIENA * PIENA); }
}  // namespace

Rilievo Rilievo::carica(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    std::string riga, marca;
    if (!f || !std::getline(f, riga)) throw std::runtime_error(percorso + ": rilievo illeggibile");
    std::istringstream s(riga);
    int versione = 0;
    double scala = 0;
    Rilievo r;
    if (!(s >> marca >> versione >> r.x0_ >> r.y0_ >> r.passo_ >> r.nx_ >> r.ny_ >> scala) || marca != "ALIRIL" || versione < 1 || versione > 2 || (versione == 2 && !(s >> r.giu_)) || r.giu_ < 0 || r.giu_ >= r.ny_ || r.nx_ < 2 || r.ny_ < 2 || r.nx_ > 8192 || r.ny_ > 8192 || r.passo_ <= 0 || scala <= 0)
        throw std::runtime_error(percorso + ": rilievo di un formato che non conosco");
    r.ipasso_ = 1 / r.passo_, r.iscala_ = 1 / scala, r.yr_ = r.y0_, r.y0_ -= r.giu_ * r.passo_;      // le righe aggiunte sotto l'origine: i nodi di prima restano dov'erano
    r.z_.resize(static_cast<std::size_t>(r.nx_) * static_cast<std::size_t>(r.ny_));
    if (!f.read(reinterpret_cast<char*>(r.z_.data()), static_cast<std::streamsize>(r.z_.size() * 2))) throw std::runtime_error(percorso + ": rilievo troncato");
    if constexpr (std::endian::native == std::endian::big)
        for (auto& v : r.z_) v = static_cast<std::int16_t>((static_cast<std::uint16_t>(v) << 8) | (static_cast<std::uint16_t>(v) >> 8));
    r.conta();
    return r;
}

void Rilievo::conta() {
    qx_ = (nx_ - 1 + QUADRO - 1) / QUADRO, qy_ = (ny_ - 1 + QUADRO - 1) / QUADRO;
    cime_.assign(static_cast<std::size_t>(qx_ * qy_), 0), pende_.assign(z_.size() * 2, 0);
    for (int j = 0; j < ny_; ++j)
        for (int i = 0; i < nx_; ++i) {
            const auto k = static_cast<std::size_t>(j) * static_cast<std::size_t>(nx_) + static_cast<std::size_t>(i);
            for (int b = std::max(0, (j - 1) / QUADRO); b <= std::min(qy_ - 1, j / QUADRO); ++b)      // i nodi di confine contano per tutti e due i riquadri
                for (int a = std::max(0, (i - 1) / QUADRO); a <= std::min(qx_ - 1, i / QUADRO); ++a) { auto& c = cime_[static_cast<std::size_t>(b * qx_ + a)]; c = std::max(c, z_[k]); }
            const int i0 = std::max(0, i - 1), i1 = std::min(nx_ - 1, i + 1), j0 = std::max(0, j - 1), j1 = std::min(ny_ - 1, j + 1);
            pende_[2 * k] = stringi((nodo(i0, j) - nodo(i1, j)) / ((i1 - i0) * passo_)), pende_[2 * k + 1] = stringi((nodo(i, j0) - nodo(i, j1)) / ((j1 - j0) * passo_));
        }
}

V3 Rilievo::normale(double x, double y) const {
    double u, v;
    const std::int16_t* p = casella(x, y, u, v);
    if (!p) return {0, 0, 1};
    const double k = iscala_ * ipasso_, a = p[0], b = p[1], c = p[nx_], d = p[nx_ + 1];
    return unita(u > v ? V3{(a - b) * k, (b - d) * k, 1} : V3{(c - d) * k, (a - c) * k, 1});
}

V3 Rilievo::liscia(double x, double y) const {
    double u, v;
    const std::int16_t* p = casella(x, y, u, v);
    if (!p) return {0, 0, 1};
    const std::int8_t *a = &pende_[static_cast<std::size_t>(p - z_.data()) * 2], *c = a + 2 * nx_;
    const double a_ = (1 - u) * (1 - v), b_ = u * (1 - v), c_ = (1 - u) * v, d_ = u * v;
    return unita(V3{allarga(a[0]) * a_ + allarga(a[2]) * b_ + allarga(c[0]) * c_ + allarga(c[2]) * d_, allarga(a[1]) * a_ + allarga(a[3]) * b_ + allarga(c[1]) * c_ + allarga(c[3]) * d_, 1});
}

double Rilievo::attorno(double x, double y, double raggio) const {
    const double lato = passo_ * QUADRO;
    const int i0 = std::max(0, static_cast<int>(std::floor((x - raggio - x0_) / lato))), i1 = std::min(qx_ - 1, static_cast<int>(std::floor((x + raggio - x0_) / lato)));
    const int j0 = std::max(0, static_cast<int>(std::floor((y - raggio - y0_) / lato))), j1 = std::min(qy_ - 1, static_cast<int>(std::floor((y + raggio - y0_) / lato)));
    double m = 0;
    for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
        if (cima(i, j) <= m) continue;
        const int a0 = std::max(i * QUADRO, static_cast<int>(std::floor((x - raggio - x0_) * ipasso_))), a1 = std::min({(i + 1) * QUADRO, nx_ - 1, static_cast<int>(std::ceil((x + raggio - x0_) * ipasso_))});
        const int b0 = std::max(j * QUADRO, static_cast<int>(std::floor((y - raggio - y0_) * ipasso_))), b1 = std::min({(j + 1) * QUADRO, ny_ - 1, static_cast<int>(std::ceil((y + raggio - y0_) * ipasso_))});
        for (int b = b0; b <= b1; ++b) for (int a = a0; a <= a1; ++a) m = std::max(m, nodo(a, b));
    }
    return m;
}

bool Rilievo::nasconde(V3 da, V3 a) const {
    const V3 d = a - da;
    const double l = std::hypot(d.x, d.y);
    const int n = static_cast<int>(l / 80);
    for (int k = 2; k < n - 1; ++k) {                    // i capi non contano: chi sta per terra non si nasconde nella propria zolla
        const V3 p = da + d * (static_cast<double>(k) / n);
        if (p.z < 2700 && p.z < quota(p.x, p.y) - 3) return true;
    }
    return false;
}

double Rilievo::libera(V3 da, V3 a) const {
    const V3 d = a - da;
    const double l = std::hypot(d.x, d.y);
    const int n = std::max(1, static_cast<int>(l / passo_));
    double m = 1e9;
    for (int k = 0; k <= n; ++k) { const V3 p = da + d * (static_cast<double>(k) / n); m = std::min(m, p.z - quota(p.x, p.y)); }
    return m;
}

// I campi d'aviazione si spianano, com'erano stati spianati davvero; i fiumi, disegnati a mano sulla carta, si scavano il letto se la mano ha sbagliato di qualche centinaio di metri
void Rilievo::adatta(const Teatro& t) {
    auto intorno = [&](double x, double y, double r, auto&& fa) {
        const int i0 = std::max(0, static_cast<int>((x - r - x0_) * ipasso_)), i1 = std::min(nx_ - 1, static_cast<int>((x + r - x0_) * ipasso_) + 1);
        const int j0 = std::max(0, static_cast<int>((y - r - y0_) * ipasso_)), j1 = std::min(ny_ - 1, static_cast<int>((y + r - y0_) * ipasso_) + 1);
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const double d = std::hypot(x0_ + i * passo_ - x, y0_ + j * passo_ - y);
                if (d <= r) fa(z_[static_cast<std::size_t>(j) * static_cast<std::size_t>(nx_) + static_cast<std::size_t>(i)], d);
            }
    };
    const std::vector<std::int16_t> prima = z_;
    for (const auto& f : t.fiumi) {
        std::vector<double> letto(f.n.size(), 0);
        for (std::size_t i = 0; i < f.n.size(); ++i) {
            double m = 1e9;
            intorno(f.n[i].x, f.n[i].y, 450, [&](std::int16_t& z, double) { m = std::min(m, z * iscala_); });
            letto[i] = m > 1e8 ? 0 : m;
        }
        for (std::size_t i = 1; i < letto.size(); ++i) letto[i] = std::min(letto[i], letto[i - 1]);      // l'acqua non sale
        std::vector<float> peso(z_.size() > 0 && *std::max_element(letto.begin(), letto.end()) > 0 ? z_.size() : 0, 0.0f), a = peso;
        if (peso.empty()) continue;
        for (std::size_t i = 0; i < f.n.size(); ++i) {
            const double largo = f.n[i].largo / 2 + 120;
            if (letto[i] <= 0 && attorno(f.n[i].x, f.n[i].y, largo + 500) <= 0) continue;
            intorno(f.n[i].x, f.n[i].y, largo + 420, [&](std::int16_t& z, double d) {
                const auto k = static_cast<std::size_t>(&z - z_.data());
                const float w = static_cast<float>(1 - liscio(largo, largo + 420, d));
                if (w > peso[k]) peso[k] = w, a[k] = static_cast<float>(letto[i] / iscala_);
            });
        }
        for (std::size_t k = 0; k < z_.size(); ++k) if (peso[k] > 0 && a[k] < z_[k]) z_[k] = static_cast<std::int16_t>(std::lround(misto(static_cast<double>(z_[k]), static_cast<double>(a[k]), static_cast<double>(peso[k]))));
    }
    for (const auto& c : t.campi) {
        double s = 0, w = 0;
        intorno(c.x, c.y, 500, [&](std::int16_t& z, double) { s += z, ++w; });
        if (w <= 0 || s <= 0) continue;
        const double q = c.acqua || s / w < 3 / iscala_ ? 0 : s / w;      // le stazioni degli idrovolanti stanno a pelo d'acqua, anche sotto un colle
        intorno(c.x, c.y, 1500, [&](std::int16_t& z, double d) { z = static_cast<std::int16_t>(std::lround(misto(q, static_cast<double>(z), liscio(650, 1500, d)))); });
    }
    conta();
}

const Rilievo& Rilievo::piave() {
    static const Rilievo r = [] {
        Rilievo q = carica(std::string(KOTS_DATI) + "/teatro/rilievo.bin");
        q.adatta(Teatro::piave());
        return q;
    }();
    return r;
}

}  // namespace kots
