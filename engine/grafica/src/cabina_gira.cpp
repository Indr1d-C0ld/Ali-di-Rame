// Chi gira la testa vede la tavola di sbieco. Il fondo e gli strumenti sono dipinti su un foglio ritto davanti agli occhi: di fronte basta farlo scivolare,
// e i pixel restano interi; di lato lo si proietta davvero, così l'interno resta attaccato al resto dell'aereo che gli gira attorno.
// Fra i due casi si passa piano: una parte del giro la fa la testa, il resto lo fa il foglio che scivola. Braccia, gambe e leve seguono la stessa prospettiva.
#include "cabina_comune.hpp"
#include "grafica/notte.hpp"

namespace kots {
using namespace rampa;
using namespace dentro_cabina;

namespace {
constexpr std::uint8_t VUOTO = 7;          // SISTEMA: negli abitacoli non lo usa nessuno
constexpr double FOGLIO = 520, OY = 208;   // la distanza del foglio e l'altezza degli occhi, come nel resto dell'abitacolo
}

bool Cabina::volta(double giro, double alzo, double trema_x, double trema_y) const {
    const double w = grande_ ? 0.0 : liscio(0.10, 0.55, std::abs(giro));
    if (w <= 0) return false;
    vg_ = giro * w, vdx_ = FOGLIO * std::tan(giro - vg_) + trema_x, vdy_ = FOGLIO * std::tan(alzo) + trema_y;
    const double c = std::cos(vg_), s = std::sin(vg_), dx = vdx_, dy = vdy_;
    dove_.resize(S(W * H)), vx0_ = vy0_ = 1 << 20, vx1_ = vy1_ = -(1 << 20);
    std::array<std::array<int, 4>, H> lembi;
    a_fette(H, 14, [&](int da, int a) {
        for (int y = da; y < a; ++y) {
            auto& q = lembi[S(y)];
            q = {1 << 20, -(1 << 20), 1 << 20, -(1 << 20)};
            for (int x = 0; x < W; ++x) {
                std::int32_t& d = dove_[S(y * W + x)];
                d = -1;
                const double u = (CX - x + dx) / FOGLIO, avanti = c - u * s, v = y - dy - OY;       // quanto quel raggio va verso il foglio
                if (avanti < 0.12) continue;
                const int X = static_cast<int>(std::floor(CX - FOGLIO * (s + u * c) / avanti + 0.5)), Y = static_cast<int>(std::floor(OY + v / avanti + 0.5));
                if (X < -mx_ || X >= W + md_ || Y < 330 || Y >= CH) continue;
                const int orlo = std::min(X + mx_, W + md_ - 1 - X);                             // il foglio finisce sfumando nel fianco vero
                if (orlo < 48 && orlo < 48 * ret(x, y)) continue;
                d = Y * cw_ + X + mx_;
                q = {std::min(q[0], X), std::max(q[1], X), std::min(q[2], Y), std::max(q[3], Y)};
            }
        }
    });
    for (const auto& q : lembi) vx0_ = std::min(vx0_, q[0]), vx1_ = std::max(vx1_, q[1]), vy0_ = std::min(vy0_, q[2]), vy1_ = std::max(vy1_, q[3]);
    return true;
}

void Cabina::copri_voltata(Pittore& p) const {
    a_fette(H, 24, [&](int da, int a) {
        for (int y = da; y < a; ++y)
            for (int x = 0; x < W; ++x)
                if (const auto d = dove_[S(y * W + x)], su = dove_[S(std::max(0, y - 64) * W + x)]; d >= 0 && su >= 0 && pieno_[S(d)] && pieno_[S(su)]) p.prof(x, y) = Pittore::COPERTO;
    });
}

void Cabina::tavola_voltata(Pittore& p, const Velivolo& v, const Mani& mani, double acceso) const {
    if (vx1_ < vx0_) return;
    static thread_local std::vector<std::uint8_t> mondo, foglio;
    Tela& t = p.tela();
    mondo.assign(t.riga(0), t.riga(0) + W * H), foglio.assign(S(cw_ * CH), VUOTO);
    for (int y0 = vy0_; y0 <= vy1_; y0 += H)       // il foglio è più grande dello schermo: lo si dipinge a riquadri
        for (int x0 = vx0_; x0 <= vx1_; x0 += W) {
            std::fill_n(t.riga(0), W * H, VUOTO);
            senza_corpo_ = true, tavola(p, v, mani, -x0, -y0), senza_corpo_ = false;
            for (int y = 0; y < H && y + y0 < CH; ++y) {
                const int da = std::max(0, -mx_ - x0), a = std::min(W, W + md_ - x0);
                if (a > da) std::copy_n(t.riga(y) + da, a - da, foglio.data() + S((y + y0) * cw_ + x0 + da + mx_));
            }
        }
    std::copy(mondo.begin(), mondo.end(), t.riga(0));
    const std::uint8_t* const sfondo = mondo.data();
    const std::uint8_t* const qui = foglio.data();       // gli altri fili ne hanno uno loro, vuoto
    sotto_.assign(S(W * H), 0);
    a_fette(H, 24, [&](int da, int a) {
        for (int y = da; y < a; ++y) {
            std::uint8_t* const r = t.riga(y);
            for (int x = 0; x < W; ++x)
                if (const auto d = dove_[S(y * W + x)]; d >= 0 && qui[d] != VUOTO) r[x] = qui[d], sotto_[S(y * W + x)] = 1;
        }
    });
    const V3 sole = v.q.inversa(p.sole());
    corpo_.voltato(vg_), corpo_.disegna(p, v, mani, static_cast<int>(std::lround(vdx_)), static_cast<int>(std::lround(vdy_)), std::clamp(0.35 + 0.75 * -sole.x + 0.35 * std::abs(sole.y), 0.0, 1.0), sotto_, 0, W, H), corpo_.voltato(0);
    if (!p.notte() || acceso <= 0) return;
    const double trema = tremolio(v, acceso);      // la lampadina per ultima, così prende anche le mani e le maniche
    a_fette(H, 24, [&](int da, int a) {
        for (int y = da; y < a; ++y) {
            std::uint8_t* const r = t.riga(y);
            for (int x = 0; x < W; ++x)
                if (const auto d = dove_[S(y * W + x)]; d >= 0 && (sotto_[S(y * W + x)] || r[x] != sfondo[S(y * W + x)])) r[x] = a_lume(r[x], luce_li(d % cw_ - mx_, d / cw_, trema), x, y);
        }
    });
}

}  // namespace kots
