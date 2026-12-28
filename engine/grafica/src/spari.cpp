#include "grafica/spari.hpp"

#include <algorithm>
#include <cmath>

#include "grafica/rumore.hpp"
#include "fili.hpp"
#include "nucleo/materia.hpp"

namespace kots {

namespace {
using namespace rampa;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
V3 a_caso(Casuale& c) {
    const double z = c.uniforme(-1, 1), f = c.uniforme(0, 2 * PI), r = std::sqrt(1 - z * z);
    return {r * std::cos(f), r * std::sin(f), z};
}
const Velivolo* di(const std::deque<Velivolo>& c, int chi) {
    for (const auto& v : c) if (v.numero == chi && !v.rottame) return &v;
    return nullptr;
}
// m: quanto è grossa la vampa, e quanto è lunga rispetto a quanto è larga
struct Fatta { double r, lunga; int punte; };
Fatta fatta(Canna c) { return c == Canna::schwarzlose ? Fatta{0.085, 1.7, 5} : c == Canna::vickers || c == Canna::spandau ? Fatta{0.052, 1.5, 4} : Fatta{0.040, 2.1, 3}; }
}  // namespace

Canna canna_di(const Velivolo& v, const Arma& a) {
    if (e_tedesca(v.scheda().nazione)) return Canna::spandau;       // la LMG 08/15 è una Maxim, come la Vickers; la Parabellum anche
    if (!e_italiana(v.scheda().nazione)) return Canna::schwarzlose;
    return a.calibro > 0.0072 ? Canna::vickers : Canna::revelli;
}

void Spari::parte(const Sparo& s, const Velivolo& v, Fumi& f, const V3* bocca, bool vicina, bool notte) {
    if (s.arma < 0 || s.arma >= static_cast<int>(v.armi.size())) return;
    const Arma& a = v.armi[S(s.arma)];
    const Canna tipo = canna_di(v, a);
    Casuale c(static_cast<std::uint64_t>(s.resto) * 7919u + static_cast<std::uint64_t>(s.chi) * 104729u + static_cast<std::uint64_t>(s.arma) * 31u + 5);
    const auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    const V3 p = bocca ? *bocca : a.bocca, d = a.asse();
    lampi_.push_back({s.chi, s.arma, tipo, p, d, s.t, id(), vicina});
    if (lampi_.size() > 256) lampi_.erase(lampi_.begin(), lampi_.begin() + 64);
    if (vicina && notte) abbaglio_ = std::min(1.0, abbaglio_ + (tipo == Canna::schwarzlose ? 0.26 : tipo == Canna::vickers || tipo == Canna::spandau ? 0.16 : 0.09));
    // --- il fumo della polvere: grigio azzurro, sottile, e l'aria della corsa lo porta subito indietro. La Schwarzlose unge le cartucce, e l'olio fuma [F22]
    const V3 fuori = v.in_mondo(p + d * 0.10), via = v.q.ruota(d);
    const double olio = tipo == Canna::schwarzlose ? 1.35 : 1.0;
    for (int i = 0; i < (vicina ? 3 : 2); ++i)
        f.s.push_back({fuori + via * (0.10 * i) + a_caso(c) * 0.02, v.vel * c.uniforme(0.42, 0.72) + via * c.uniforme(1.0, 5.0) + a_caso(c) * 0.5, -0.01, c.uniforme(0.28, 0.75), 0.018, c.uniforme(0.14, 0.30) * olio, (vicina ? 0.12 : 0.34) * olio, Fumo::cordite, id()});
    // dai fori del manicotto, quando la canna è calda
    if (a.calore > 0.22 && c.uniforme() < std::min(0.8, a.calore))
        f.s.push_back({v.in_mondo(p - d * c.uniforme(0.15, 0.50) + V3{0, 0, 0.045}), v.vel * c.uniforme(0.80, 0.93) + V3{0, 0, 0.4}, -0.02, c.uniforme(0.25, 0.6), 0.012, 0.09, vicina ? 0.16 : 0.26, Fumo::cordite, id()});
    if (a.mobile) return;              // il bossolo della sua lo butta chi le sta dietro (volo.cpp), quelli degli altri sono sotto
    // --- bossoli e maglie: le armi fisse li mandano fuori da uno sportello nel fianco, e il vento della corsa se li porta
    const V3 cg = v.parti[S(a.parte)].cg;
    const double l = std::abs(cg.y) > 0.03 ? (cg.y > 0 ? 1.0 : -1.0) : -1.0;
    const V3 sportello = a.fuori_disco ? cg + V3{-0.10, -0.06, 0.02} : V3{cg.x - 0.17, l * (std::abs(cg.y) + 0.36), std::min(cg.z - 0.25, 0.32)};
    auto getta = [&](Fumo che, double r, double lato) {
        f.s.push_back({v.in_mondo(sportello + V3{0, lato * 0.02, 0}), v.vel * 0.985 + v.q.ruota(V3{c.uniforme(-2.2, -0.8), l * c.uniforme(1.4, 2.6), c.uniforme(-2.4, -1.2)}), 0, c.uniforme(1.6, 2.4), r, r, 1.0, che, id()});
    };
    getta(Fumo::bossolo_ottone, 0.014, 0);
    if (tipo == Canna::vickers) getta(Fumo::maglia, 0.009, 1);
}

void Spari::avanza(const std::vector<Traccia>& colpi, V3 o, double t, double dt) {
    abbaglio_ = std::max(0.0, abbaglio_ - dt * (0.25 + 0.9 * abbaglio_));
    std::erase_if(lampi_, [&](const Lampo& l) { return t - l.t > DURA || t < l.t; });
    std::erase_if(scie_, [&](const Scia& s) { return t - s.t > (s.fosforo ? 2.6 : 0.95) || t < s.t; });
    if (dt <= 0) return;
    for (const auto& x : colpi) {
        const auto k = x.c.tipo;
        if (k != Munizione::tracciante && k != Munizione::incendiaria) continue;
        const double arde = arde_ancora(k, x.c.eta);
        if (arde < 0.05 || scie_.size() > 3600) continue;
        const V3 r = x.c.p - o;
        if (punto(r, r) > 1500.0 * 1500.0) continue;
        const double indietro = std::min(dt, x.c.eta);
        if (indietro <= 0) continue;
        scie_.push_back({x.c.p - x.c.v * indietro, x.c.p, t, static_cast<float>(arde), k == Munizione::incendiaria});
    }
}

void Spari::scie(Pittore& p, V3 vento, double t) const {
    if (p.notte()) return;             // al buio il fumo non si vede: si vede il fuoco
    Tela& tl = p.tela();
    const Occhio& o = p.occhio();
    const int W = tl.larghezza(), H = tl.altezza();
    for (const auto& s : scie_) {
        const double eta = t - s.t, dura = s.fosforo ? 2.6 : 0.95, k = eta / dura;
        if (k < 0 || k >= 1) continue;
        double x0, y0, z0, x1, y1, z1;
        const V3 giu = vento * eta;
        V3 a = s.a + giu, b = s.b + giu;
        const V3 av = o.q.ruota({1, 0, 0});      // il tratto che passa accanto all'occhio si taglia
        const double za = punto(a - o.pos, av), zb = punto(b - o.pos, av);
        if (za < 0.4 && zb < 0.4) continue;
        if (za < 0.4) a = a + (b - a) * ((0.4 - za) / (zb - za));
        else if (zb < 0.4) b = b + (a - b) * ((0.4 - zb) / (za - zb));
        if (!o.proietta(a, x0, y0, z0) || !o.proietta(b, x1, y1, z1)) continue;
        const double lungo = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        if (lungo > 6000 || std::max(x0, x1) < 0 || std::min(x0, x1) >= W || std::max(y0, y1) < 0 || std::min(y0, y1) >= H) continue;
        const int n = static_cast<int>(lungo) + 1;
        const double largo = (s.fosforo ? 0.030 + 0.20 * std::sqrt(eta) : 0.012 + 0.075 * std::sqrt(eta)), pieno = static_cast<double>(s.forza) * (s.fosforo ? 1.15 : 0.62) * (1 - k) * (1 - k);
        for (int i = 0; i < n; ++i) {
            const double q = (i + 0.5) / n, z = 1 / misto(1 / z0, 1 / z1, q), r = largo * o.f / z;
            // un filo più stretto di un punto copre il punto solo in parte: è la trama a dirlo
            const double copre = pieno * std::min(1.0, 2 * r) * (1 - liscio(500, 1500, z));
            if (copre < 0.04) continue;
            const double xc = misto(x0, x1, q), yc = misto(y0, y1, q);
            const int m = std::min(14, static_cast<int>(r));
            // il filo ondeggia: la palla gira, e l'aria dietro di lei anche
            const double onda = s.fosforo ? r * 0.8 * std::sin(z * 0.9 + s.t * 40) : 0.0;
            const bool in_piedi = std::abs(y1 - y0) > std::abs(x1 - x0);
            for (int j = -m; j <= m; ++j) {
                const int x = static_cast<int>(std::floor(xc + (in_piedi ? j + onda : 0))), y = static_cast<int>(std::floor(yc + (in_piedi ? 0 : j + onda)));
                if (x < 0 || y < 0 || x >= W || y >= H || z > static_cast<double>(p.prof(x, y))) continue;
                const double bordo = m > 0 ? 1 - std::abs(j) / (m + 1.0) : 1.0;
                if (copre * bordo < retino(x, y)) continue;
                tl.riga(y)[x] = NUBE.in(static_cast<int>((s.fosforo ? 8.5 : 7.0) + 2.0 * bordo - 1.5 * k));
            }
        }
    }
}

void Spari::traccianti(Pittore& p, const std::vector<Traccia>& colpi, V3 mio) const {
    Tela& tl = p.tela();
    const Occhio& o = p.occhio();
    const int W = tl.larghezza(), H = tl.altezza();
    const bool notte = p.notte();
    const V3 av = o.q.ruota({1, 0, 0});
    for (const auto& t : colpi) {
        const auto tipo = t.c.tipo;
        if (tipo != Munizione::tracciante && tipo != Munizione::incendiaria) continue;
        const double arde = arde_ancora(tipo, t.c.eta) * (tipo == Munizione::incendiaria ? (notte ? 0.45 : 0.25) : 1.0);
        if (arde < 0.06) continue;
        // l'occhio tiene la luce per qualche centesimo di secondo: di giorno meno, al buio di più
        const double posa = std::min(notte ? 0.034 : 0.0085, t.c.eta);
        V3 b = t.c.p, a = b - (t.c.v - mio) * posa;
        const double za = punto(a - o.pos, av), zb = punto(b - o.pos, av);
        if (zb < 0.5) continue;
        if (za < 0.5) a = a + (b - a) * ((0.5 - za) / (zb - za));
        double x0, y0, z0, x1, y1, z1;
        if (!o.proietta(a, x0, y0, z0) || !o.proietta(b, x1, y1, z1)) continue;
        const double fiamma = (notte ? 0.030 : 0.014) * arde, lungo = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        if (lungo > 4000) continue;
        const int n = static_cast<int>(lungo) + 1;
        // di giorno la composizione deve vincere il cielo: oltre qualche centinaio di metri non ce la fa
        const double forza = arde * (notte ? 1.0 : 0.35 + 0.65 * (1 - liscio(250, 900, z1)));
        for (int i = 0; i <= n; ++i) {
            const double q = static_cast<double>(i) / n, z = 1 / misto(1 / z0, 1 / z1, q), r = std::min(5.0, fiamma * o.f / z * (0.45 + 0.55 * q)), xc = misto(x0, x1, q), yc = misto(y0, y1, q);
            const int m = static_cast<int>(r + 0.5);
            for (int j = -m; j <= m; ++j)
                for (int g = -m; g <= m; ++g) {
                    const double dd = std::hypot(g, j);
                    if (m > 0 && dd > r + 0.3) continue;
                    const int x = static_cast<int>(xc) + g, y = static_cast<int>(yc) + j;
                    if (x < 0 || y < 0 || x >= W || y >= H || z > static_cast<double>(p.prof(x, y))) continue;
                    const double e = forza * (0.25 + 0.75 * q * q) * (m > 0 ? 1 - 0.35 * dd / (r + 0.5) : 1.0);
                    if (e < (notte ? 0.10 : 0.75 * retino(x, y))) continue;
                    tl.riga(y)[x] = q > 0.80 && dd < 0.6 * r + 0.6 ? VAMPA.in(notte ? 3 : 2) : FUOCO.in(static_cast<int>(3.5 + 8.0 * e));
                }
        }
        if (notte) lucciola(p, t.c.p, 1.6 * arde);
    }
}

bool Spari::lampeggia(int chi, double t) const {
    return std::any_of(lampi_.begin(), lampi_.end(), [&](const Lampo& l) { return l.chi == chi && t >= l.t && t - l.t <= DURA; });
}

void Spari::vampe(Pittore& p, const std::deque<Velivolo>& corpi, double t) const {
    Tela& tl = p.tela();
    const Occhio& o = p.occhio();
    const int W = tl.larghezza(), H = tl.altezza();
    const bool notte = p.notte();
    for (const auto& l : lampi_) {
        if (t < l.t || t - l.t > DURA) continue;
        const Velivolo* v = di(corpi, l.chi);
        if (!v) continue;
        const Fatta q = fatta(l.canna);
        const double g1 = (l.seme % 1000) / 1000.0, g2 = (l.seme / 1000 % 1000) / 1000.0, grossa = q.r * (0.65 + 0.75 * g1) * (notte ? 1.45 : 0.90);
        double x, y, z, x2, y2, z2;
        const V3 b = v->in_mondo(l.p), punta = v->in_mondo(l.p + l.d * (grossa * q.lunga));
        if (!o.proietta(b, x, y, z) || !o.proietta(punta, x2, y2, z2)) continue;
        const double r = grossa * o.f / z;
        if (r < 0.7) {                 // lontano: un punto, e di notte si vede a chilometri
            if (notte) lucciola(p, b, l.canna == Canna::schwarzlose ? 26 : 13);
            else if (const int X = static_cast<int>(x), Y = static_cast<int>(y); r > 0.10 && X >= 0 && Y >= 0 && X < W && Y < H && z < static_cast<double>(p.prof(X, Y)) + 0.6) tl.riga(Y)[X] = VAMPA.in(1);
            continue;
        }
        const double lx = x2 - x, ly = y2 - y, ll = std::hypot(lx, ly), ux = ll > 0.5 ? lx / ll : 1, uy = ll > 0.5 ? ly / ll : 0, stira = 1 + ll / std::max(1.0, r), giro = 2 * PI * g2;
        const double cx = x + 0.45 * lx, cy = y + 0.45 * ly, R = r * std::max(1.0, 0.62 * stira) * (notte ? 1.9 : 1.35);
        for (int Y = std::max(0, static_cast<int>(cy - R)); Y <= std::min(H - 1, static_cast<int>(cy + R)); ++Y)
            for (int X = std::max(0, static_cast<int>(cx - R)); X <= std::min(W - 1, static_cast<int>(cx + R)); ++X) {
                if (z > static_cast<double>(p.prof(X, Y)) + 0.02) continue;
                const double dx = X + 0.5 - cx, dy = Y + 0.5 - cy, u = (dx * ux + dy * uy) / (0.62 * stira), w = -dx * uy + dy * ux, d = std::hypot(u, w) / r, g = std::atan2(w, u) + giro;
                const double punte = 0.50 + 0.50 * std::pow(std::abs(std::cos(0.5 * q.punte * g)), 3.0) + 0.45 * (trama(std::cos(g) * 1.8 + 9 * g1, std::sin(g) * 1.8 + 7 * g2, 711, 2) - 0.5), e = d / std::max(0.15, punte);
                if (e < 1) {
                    if (e > 0.72 && (1 - e) / 0.28 < retino(X, Y)) continue;
                    if (!notte && e > 0.40 && retino(X + 1, Y + 2) > 0.80) continue;        // di giorno la luce del cielo le passa attraverso
                    tl.riga(Y)[X] = e < (notte ? 0.42 : 0.30) ? VAMPA.in(static_cast<int>(3.9 * (1 - 0.9 * e))) : FUOCO.in(static_cast<int>(11.5 - 7.5 * (e - 0.30)));
                } else if (notte && d < 1.9) {                                        // l'alone nell'aria e nel fumo
                    const double a = 0.55 * std::pow(1 - d / 1.9, 1.6);
                    if (a > retino(X, Y)) tl.riga(Y)[X] = FUOCO.in(static_cast<int>(2 + 5 * a));
                }
            }
    }
}

void Spari::luci(std::vector<Lampada>& l, const std::vector<Traccia>& colpi, const std::deque<Velivolo>& corpi, V3 o, double t) const {
    for (const auto& q : lampi_) {
        if (t < q.t || t - q.t > DURA) continue;
        const Velivolo* v = di(corpi, q.chi);
        if (!v || norma(v->pos - o) > 900) continue;
        l.push_back({v->in_mondo(q.p + q.d * 0.06), q.canna == Canna::schwarzlose ? 0.85 : q.canna == Canna::vickers || q.canna == Canna::spandau ? 0.48 : 0.26});
    }
    int quante = 0;
    for (const auto& x : colpi)        // una palla che brucia passando accanto a una tela la rischiara
        if (x.c.tipo == Munizione::tracciante && norma(x.c.p - o) < 160 && arde_ancora(x.c.tipo, x.c.eta) > 0.2 && ++quante < 10) l.push_back({x.c.p, 0.05});
}

void Spari::abbaglia(Pittore& p) const {
    if (abbaglio_ < 0.03 || !p.notte()) return;
    Tela& t = p.tela();
    const double k = std::min(0.92, 1.15 * abbaglio_);
    a_fette(t.altezza(), 24, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            std::uint8_t* const r = t.riga(y);
            for (int x = 0; x < t.larghezza(); ++x) if (retino(x, y) < k && p.prof(x, y) > 1.6f) r[x] = p.scuro(r[x], retino(x + 2, y + 1) < k - 0.45 ? 2 : 1);      // quel che è lontano sparisce nel nero; le mani no
        }
    });
}

}  // namespace kots
