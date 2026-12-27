#include "lastre.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "grafica/rumore.hpp"
#include "tavolo.hpp"

namespace kots {
using namespace rampa;
namespace {
constexpr int GW = 432, GH = 312, MW = 252, MH = 182, VETRO = 132;      // la stampa grande, quella che si incolla nel mosaico, la lente
std::size_t S(int i) { return static_cast<std::size_t>(i); }
void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
int alta(int w, const Lastra& l) { return static_cast<int>(std::lround(w * l.corto / l.lungo)); }
}  // namespace

// ---------------------------------------------------------------- la camera oscura

Occhio occhio_di(const Lastra& l, int w) {
    Occhio o;
    o.pos = l.p, o.q = l.asse * Quat::asse({0, 1, 0}, PI / 2);              // si guarda in giù, col lato alto della lastra verso l'alto
    o.f = w / l.lungo * l.focale, o.cx = w / 2.0, o.cy = alta(w, l) / 2.0;
    return o;
}
Occhio occhio_di(const Lastra& l, int w, double x, double y, int lato, double volte) {
    Occhio o = occhio_di(l, w);
    o.cx = lato / 2.0 + (o.cx - x) * volte, o.cy = lato / 2.0 + (o.cy - y) * volte, o.f *= volte;
    return o;
}

void stampa(Tela& q, const Tavolozza& pal, const Lastra& l, double px_mm, std::uint32_t seme, Toni& toni) {
    const Viraggio v(pal);
    const int w = q.larghezza(), h = q.altezza();
    std::vector<float> a(S(w * h)), b;
    std::vector<char> nube(S(w * h), 0);           // le nubi sono sempre bruciate: la posa si sceglie sul terreno
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const std::uint8_t c = q.at(x, y);
            a[S(y * w + x)] = static_cast<float>(v.luce[c]), nube[S(y * w + x)] = c >= NUBE.base && c < NUBE.base + NUBE.gradini;
        }
    // il mosso: ogni punto è una striscetta lunga quanto si è spostata l'immagine mentre l'otturatore era aperto
    if (const double lungo = std::max(l.mosso, 0.035) * px_mm; lungo > 0.8) {
        const double ang = PI / 2 + 0.9 * (grana(static_cast<int>(seme), 3, 601) - 0.5), ux = std::cos(ang), uy = std::sin(ang);
        const int n = std::clamp(static_cast<int>(std::ceil(lungo)), 2, 24);
        b = a;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                float s = 0;
                for (int k = 0; k < n; ++k) {
                    const double g = ((k + 0.5) / n - 0.5) * lungo;
                    s += b[S(std::clamp(static_cast<int>(std::lround(y + uy * g)), 0, h - 1) * w + std::clamp(static_cast<int>(std::lround(x + ux * g)), 0, w - 1))];
                }
                a[S(y * w + x)] = s / static_cast<float>(n);
            }
    }
    if (!toni.misurati) {                          // il contrasto si tira su quello che c'è
        std::array<int, 256> conta{};
        int tutti = 0;
        for (std::size_t k = 0; k < a.size(); ++k) if (!nube[k]) ++conta[S(static_cast<int>(std::min(255.0F, a[k] * 256)))], ++tutti;
        auto quota = [&](double parte) { int n = 0; for (int k = 0; k < 256; ++k) if ((n += conta[S(k)]) > tutti * parte) return (k + 0.5) / 256; return 1.0; };
        if (tutti > 50) toni.basso = quota(0.012), toni.alto = std::max(quota(0.988), toni.basso + 0.14);
        const double mezzo = std::clamp((quota(0.5) - toni.basso) / (toni.alto - toni.basso), 0.08, 0.92);
        toni.gamma = std::clamp(std::log(0.46) / std::log(mezzo), 0.45, 1.5), toni.misurati = true;
    }
    const double piatta = 1 - 0.75 * std::clamp(l.velo, 0.0, 1.0) - 0.10 * std::min(3.0, std::abs(l.posa)), chiara = 0.50 + 0.12 * std::clamp(l.velo, 0.0, 1.0) + 0.115 * std::clamp(l.posa, -3.0, 3.0);
    const double grana_ = 0.05 + 0.05 * std::max(0.0, -l.posa) + 0.04 * l.velo, passo = std::max(1.0, 0.045 * px_mm);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const double g = std::pow(std::clamp((static_cast<double>(a[S(y * w + x)]) - toni.basso) / (toni.alto - toni.basso), 0.0, 1.0), toni.gamma);
            const double u = chiara + (g - 0.5) * std::max(0.12, piatta) * 0.86 + grana_ * (trama(x / (1.3 * passo), y / (1.3 * passo), seme) - 0.5) * 1.4 + 0.05 * (trama(x / 60.0, y / 60.0, seme + 1) - 0.5);
            q.pixel(x, y, v.tono(u, x, y));
        }
}

// ---------------------------------------------------------------- il tavolo

TavoloLastre::TavoloLastre(std::vector<Lastra> l, std::vector<Retrovia> r, bool nostre, V3 da, V3 a, std::string data, const Tavolozza& pal, Dipinge d)
    : l_(std::move(l)), r_(std::move(r)), lette_(leggi_lastre(l_, r_, nostre)), da_(da), a_(a), data_(std::move(data)), pal_(pal), dipinge_(std::move(d)) {
    medie_.reserve(l_.size());
    for (std::size_t i = 0; i < l_.size(); ++i) medie_.emplace_back(0, 0);
}
Tela TavoloLastre::stampata(std::size_t i, int w, Toni* t) {
    const Lastra& l = l_[i];
    Tela q(w, alta(w, l));
    dipinge_(q, l, occhio_di(l, w));
    Toni mie;
    stampa(q, pal_, l, w / (l.lungo * 1000), 490 + static_cast<std::uint32_t>(i) * 7, mie);
    if (t) *t = mie;
    return q;
}
const std::vector<Tela>& TavoloLastre::provini(int w) {
    if (larga_ != w) {
        piccole_.clear(), larga_ = w;
        for (std::size_t i = 0; i < l_.size(); ++i) piccole_.push_back(stampata(i, w));
    }
    return piccole_;
}
const Tela& TavoloLastre::provino(std::size_t i) {
    if (medie_[i].larghezza() == 0) medie_[i] = stampata(i, MW);
    return medie_[i];
}
void TavoloLastre::apri(int i) {
    if (l_.empty()) return;
    const bool altra = !aperto_ || i != quale_ || grande_.larghezza() == 0;
    quale_ = std::clamp(i, 0, quante() - 1), aperto_ = true, mosaico_ = false;
    if (altra) grande_ = stampata(S(quale_), GW, &toni_), volte_ = 0;
}
void TavoloLastre::gira(int di) {
    if (!l_.empty()) apri((quale_ + di + quante()) % quante());
}
void TavoloLastre::lente(double volte) {
    if (mosaico_ || !aperto_) return;
    if (volte_ <= 0 && volte > 0) lx_ = GW / 2.0, ly_ = grande_.altezza() / 2.0;
    volte_ = volte;
}
void TavoloLastre::mosaico(bool si) {
    if (l_.empty()) return;
    aperto_ = true, mosaico_ = si, volte_ = 0;
    if (!si && grande_.larghezza() == 0) grande_ = stampata(S(quale_), GW, &toni_);
}
void TavoloLastre::passo(double dt) {
    tempo_ += dt;
    if (aperto_ && mosaico_ && incollate_ < quante() && tempo_ > 0.16) ++incollate_, tempo_ = 0, collage_ = Tela(0, 0);
}

bool TavoloLastre::clicca(int x, int y, Rettangolo d) {
    const int px = x - d.x - 12, py = y - d.y - 26;
    if (y < d.y + 22 && x > d.x + d.w - 150) {
        if (x > d.x + d.w - 58) { chiudi(); return false; }
        mosaico(!mosaico_);
        return true;
    }
    if (mosaico_) {                                // dal mosaico si torna alla lastra che c'è sotto il dito
        const int w = d.w - 24, h = d.h - 74;
        if (px < 0 || py < 0 || px >= w || py >= h) return true;
        const Vista v = del_mosaico(w, h);
        const V3 av{std::cos(v.prua), std::sin(v.prua), 0}, si{-av.y, av.x, 0}, g = v.c + av * ((px - w / 2.0) * v.mpp) + si * ((h / 2.0 - py) * v.mpp);
        int meglio = -1;
        double vicino = 1e18;
        for (int i = 0; i < quante(); ++i)
            if (const V3 q{g.x, g.y, l_[S(i)].suolo}; l_[S(i)].prende(q) && norma(q - l_[S(i)].p) < vicino) vicino = norma(q - l_[S(i)].p), meglio = i;
        if (meglio >= 0) apri(meglio);
        return true;
    }
    if (px >= 0 && py >= 0 && px < GW && py < grande_.altezza()) {
        const bool sopra = volte_ > 0 && std::hypot(px - lx_, py - ly_) < 14;           // un colpo al centro della lente la fa più forte, poi la posa
        if (sopra) volte_ = volte_ < 5 ? 8 : 0;
        else lx_ = px, ly_ = py, volte_ = volte_ > 0 ? volte_ : 4;
    }
    return true;
}

TavoloLastre::Vista TavoloLastre::del_mosaico(int w, int h) const {
    Vista v;
    const V3 d = l_.size() > 1 ? l_.back().p - l_.front().p : a_ - da_;
    v.prua = std::atan2(d.y, d.x);
    if (std::cos(v.prua) < -0.05) v.prua += PI;    // si legge da ponente a levante, comunque si sia volato
    const V3 av{std::cos(v.prua), std::sin(v.prua), 0}, si{-av.y, av.x, 0};
    double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
    for (const auto& l : l_) {
        if (l.pende() > 35 * GRADI) continue;      // quella scattata in virata non decide la scala
        for (const V3 p : l.impronta()) x0 = std::min(x0, punto(p, av)), x1 = std::max(x1, punto(p, av)), y0 = std::min(y0, punto(p, si)), y1 = std::max(y1, punto(p, si));
    }
    if (x0 > x1) x0 = punto(l_[0].p, av) - 800, x1 = x0 + 1600, y0 = punto(l_[0].p, si) - 800, y1 = y0 + 1600;
    v.c = av * ((x0 + x1) / 2) + si * ((y0 + y1) / 2), v.mpp = std::max((x1 - x0) / (w - 8), (y1 - y0) / (h - 8));
    return v;
}

void TavoloLastre::incolla(int fino, int w, int h) {
    collage_ = Tela(w, h), collage_.riempi(0);
    const Vista v = del_mosaico(w, h);
    const V3 av{std::cos(v.prua), std::sin(v.prua), 0}, si{-av.y, av.x, 0};
    std::vector<short> chi(S(w * h), -1);
    std::vector<float> quanto(S(w * h), 1e9F);
    for (int i = 0; i < fino; ++i) {
        const Lastra& l = l_[S(i)];
        const Tela& q = provino(S(i));
        const double f = l.focale, W = q.larghezza(), H = q.altezza();
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                V3 g = v.c + av * ((x + 0.5 - w / 2.0) * v.mpp) + si * ((h / 2.0 - y - 0.5) * v.mpp);
                g.z = l.suolo;
                const V3 c = l.asse.inversa(g - l.p);
                if (c.z > -1) continue;
                const double u = -c.x / c.z * f / l.corto, s = -c.y / c.z * f / l.lungo;      // −½ … ½ sulla lastra; il margine di gelatina si taglia via
                if (std::abs(u) > 0.485 || std::abs(s) > 0.488) continue;
                const int r6 = l.riquadro(g);
                const double strappo = 0.10 * (trama(x / 17.0, y / 17.0, 640 + static_cast<std::uint32_t>(i)) - 0.5);       // si taglia a mano, seguendo i fossi e le strade
                const float peso = static_cast<float>(std::hypot(u, s) + strappo + 0.35 * (1 - l.leggibile()) + (r6 >= 0 && l.nubi[S(r6)] ? 0.30 : 0.0));
                const std::size_t k = S(y * w + x);
                if (peso >= quanto[k]) continue;
                quanto[k] = peso, chi[k] = static_cast<short>(i);
                collage_.pixel(x, y, q.at(std::clamp(static_cast<int>((0.5 - s) * W), 0, static_cast<int>(W) - 1), std::clamp(static_cast<int>((0.5 - u) * H), 0, static_cast<int>(H) - 1)));
            }
    }
    // l'orlo di ogni ritaglio: la stampa di sopra fa un filo d'ombra, e un filo di carta bianca
    for (int y = 1; y + 1 < h; ++y)
        for (int x = 1; x + 1 < w; ++x) {
            const short io = chi[S(y * w + x)], sotto = chi[S((y + 1) * w + x)], accanto = chi[S(y * w + x + 1)];
            if (io < 0) continue;
            if ((sotto != io || accanto != io) && grana(x, y, 611) < 0.80) collage_.pixel(x, y, TELA.in(10));
            else if (chi[S((y - 1) * w + x)] != io || chi[S(y * w + x - 1)] != io) collage_.pixel(x, y, CUOIO.in(1));
        }
}

void TavoloLastre::cerchio(Tela& t, double x, double y, double r, int numero, bool finta, const Carattere& c, Rettangolo d) const {
    const std::uint8_t rosso = ROSSO.in(5);
    const auto semi = static_cast<unsigned>(numero) * 17U;
    double px = 0, py = 0;
    for (int k = 0; k <= 46; ++k) {                // a mano: il giro non si chiude mai dove è cominciato
        const double a = k / 44.0 * 2 * PI + 0.4, q = r * (1 + 0.05 * std::sin(3 * a + semi) + 0.025 * std::sin(5 * a + 2 * semi) + 0.0016 * k);
        const double nx = x + 1.12 * q * std::cos(a), ny = y + 0.94 * q * std::sin(a);
        if (k && !(finta && k % 4 == 0)) {
            const int n = static_cast<int>(std::max(std::abs(nx - px), std::abs(ny - py))) + 1;
            for (int i = 0; i <= n; ++i) {
                const int X = static_cast<int>(std::lround(misto(px, nx, static_cast<double>(i) / n))), Y = static_cast<int>(std::lround(misto(py, ny, static_cast<double>(i) / n)));
                if (X >= d.x && Y >= d.y && X + 1 < d.x + d.w && Y < d.y + d.h) t.pixel(X, Y, rosso), t.pixel(X + 1, Y, rosso);
            }
        }
        px = nx, py = ny;
    }
    const std::string s = std::to_string(numero);
    int tx = static_cast<int>(x + 1.12 * r) + 4, ty = static_cast<int>(y - 0.94 * r) - 7;
    if (tx + c.misura(s) + 3 > d.x + d.w) tx = static_cast<int>(x - 1.12 * r) - 6 - c.misura(s);
    ty = std::clamp(ty, d.y + 1, d.y + d.h - 12);
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i) testo(t, c, tx + i, ty + j, s, TELA.in(11));
    testo(t, c, tx, ty, s, rosso);
}

void TavoloLastre::disegna(Tela& t, Rettangolo d, const Carattere& medio, const Carattere& piccolo, const Carattere& macchina) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    foglio_bianco(t, d, 0.70, 620);                // il cartone grigio dell'ufficio fotografico
    t.cornice(d.x, d.y, d.w, d.h, CUOIO.in(1));
    auto voce = [&](int x, const char* s, bool viva) { testo(t, piccolo, x, d.y + 8, s, viva ? ROSSO.in(3) : ink, Allinea::destra); };
    voce(d.x + d.w - 12, "chiudi", false), voce(d.x + d.w - 66, "mosaico", mosaico_);
    char r[160];
    if (mosaico_) {
        const int w = d.w - 24, h = d.h - 74;
        if (collage_.larghezza() == 0) incolla(incollate_, w, h);
        testo(t, medio, d.x + 12, d.y + 6, "Il mosaico della striscia", ink);
        const Rettangolo q{d.x + 12, d.y + 26, w, h};
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if (const std::uint8_t c = collage_.at(x, y)) t.pixel(q.x + x, q.y + y, c);
        const Vista v = del_mosaico(w, h);
        const V3 av{std::cos(v.prua), std::sin(v.prua), 0}, si{-av.y, av.x, 0};
        auto dove = [&](V3 p) { const V3 g = p - v.c; return std::pair{q.x + w / 2.0 + punto(g, av) / v.mpp, q.y + h / 2.0 - punto(g, si) / v.mpp}; };
        if (incollate_ >= quante())
            for (std::size_t i = 0; i < lette_.size(); ++i) {
                const auto [x, y] = dove(lette_[i].p);
                cerchio(t, x, y, std::max(6.0, 1.15 * lette_[i].raggio / v.mpp), static_cast<int>(i) + 1, lette_[i].finta, piccolo, q);
            }
        // la scala e il nord, col pennino
        const double passi[]{100, 200, 500, 1000, 2000, 5000};
        double m = 5000;
        for (double k : passi) if (k / v.mpp > 60) { m = k; break; }
        const int y0 = d.y + d.h - 14, lungo = static_cast<int>(m / v.mpp);
        t.linea_orizzontale(d.x + 14, d.x + 14 + lungo, y0, ink), t.linea_verticale(d.x + 14, y0 - 4, y0, ink), t.linea_verticale(d.x + 14 + lungo, y0 - 4, y0, ink);
        std::snprintf(r, sizeof r, "%.0f m", m), testo(t, piccolo, d.x + 18 + lungo, y0 - 6, r, ink);
        const double nx = std::sin(v.prua), ny = std::cos(v.prua), cx = d.x + 34.0 + lungo + piccolo.misura(r), cy = y0 - 8.0;      // dove sta il nord sul foglio
        for (int k = -9; k <= 9; ++k) t.pixel(static_cast<int>(std::lround(cx + 6 + nx * k)), static_cast<int>(std::lround(cy - ny * k)), k > 2 ? ROSSO.in(3) : ink);
        testo(t, piccolo, static_cast<int>(cx) + 20, y0 - 12, "N", ink);
        std::string tutto;
        for (std::size_t i = 0; i < lette_.size(); ++i) tutto += (i ? "   " : "") + std::to_string(i + 1) + " " + lette_[i].testo;
        int y = d.y + d.h - 43;
        int riga = 0;
        for (const auto& s : a_capo(piccolo, incollate_ < quante() ? "Si incolla..." : lette_.empty() ? "Nulla da segnalare: terreno sgombro, o lastre che non bastano a dirlo." : tutto, d.w - 256)) {
            if (riga++ > 2) break;
            testo(t, piccolo, d.x + 236, y, s, incollate_ < quante() ? grigio : ink), y += 12;
        }
        return;
    }
    const Lastra& l = l_[S(quale_)];
    const Rettangolo q{d.x + 12, d.y + 26, GW, grande_.altezza()};
    ombra(t, {q.x - 5, q.y - 5, q.w + 10, q.h + 10}, 3, 3), t.rettangolo_pieno(q.x - 5, q.y - 5, q.w + 10, q.h + 10, TELA.in(11));
    std::snprintf(r, sizeof r, "Lastra %d di %d", quale_ + 1, quante()), testo(t, medio, d.x + 12, d.y + 5, r, ink);
    for (int y = 0; y < q.h; ++y) std::memcpy(t.riga(q.y + y) + q.x, grande_.riga(y), S(q.w));
    const std::pair<double, double> tacche[]{{0.5, 0.0}, {0.5, 1.0}, {0.0, 0.5}, {1.0, 0.5}};
    for (const auto& [ax, ay] : tacche) {       // le tacche di fede sul telaio
        const int x = q.x + static_cast<int>(ax * (q.w - 1)), y = q.y + static_cast<int>(ay * (q.h - 1));
        for (int k = 0; k < 7; ++k)
            for (int j = -(6 - k) / 3; j <= (6 - k) / 3; ++j) t.pixel(ax == 0.5 ? x + j : ax < 0.5 ? x + k : x - k, ax == 0.5 ? (ay < 0.5 ? y + k : y - k) : y + j, NERO.in(0));
    }
    // le note a mano, incise sulla gelatina: bianche sulla stampa
    const std::string marg = std::to_string(quale_ + 1) + "   " + data_, quota = [&] { char u[64]; std::snprintf(u, sizeof u, "q. %.0f   F. %.0f", std::round(l.alta() / 10) * 10, l.focale * 100); return std::string(u); }();
    auto inciso = [&](int x, int y, const std::string& s, Allinea al) { testo(t, macchina, x + 1, y + 1, s, CUOIO.in(0), al), testo(t, macchina, x, y, s, TELA.in(11), al); };
    inciso(q.x + 8, q.y + q.h - 14, marg, Allinea::sinistra), inciso(q.x + q.w - 8, q.y + q.h - 14, quota, Allinea::destra);
    // le letture che cadono su questa lastra
    const Occhio o = occhio_di(l, GW);
    const int x0 = q.x + q.w + 14, largo = d.x + d.w - 10 - x0;
    int y = q.y;
    testo(t, piccolo, x0, y, "Ufficio fotografico", grigio), y += 14;
    int trovate = 0;
    struct Giro { double x, y, r; int n; bool finta; };
    std::vector<Giro> segni;
    for (std::size_t i = 0; i < lette_.size(); ++i) {
        const auto& a = lette_[i];
        double X, Y, Z;
        if (!l.vede({a.p.x, a.p.y, l.suolo}) || !l.buona() || !o.proietta(a.p, X, Y, Z)) continue;
        segni.push_back({X, Y, std::max(9.0, 1.1 * a.raggio * o.f / Z), static_cast<int>(i) + 1, a.finta}), ++trovate;
        for (const auto& s : a_capo(piccolo, std::to_string(i + 1) + "  " + a.testo + (a.rilievo ? ", vista in rilievo" : ""), largo)) if (y < q.y + q.h - 60) testo(t, piccolo, x0, y, s, ink), y += 12;
        y += 4;
    }
    if (!trovate)
        for (const auto& s : a_capo(piccolo, l.buona() ? "Nulla da segnalare." : "Lastra " + l.difetto() + ": non si legge.", largo)) testo(t, piccolo, x0, y, s, l.buona() ? grigio : ROSSO.in(3)), y += 12;
    y = q.y + q.h - 50;
    auto dato = [&](const char* k, const std::string& v) { testo(t, piccolo, x0, y, k, grigio), testo(t, piccolo, d.x + d.w - 12, y, v, ink, Allinea::destra), y += 12; };
    std::snprintf(r, sizeof r, "1:%.0f", std::round(l.scala() / 100) * 100), dato("scala", r);
    std::snprintf(r, sizeof r, "%.0f°", l.pende() / GRADI), dato("inclinata", r);
    std::snprintf(r, sizeof r, "%.2f mm", l.mosso), dato("mossa", r);
    dato("leggibile", std::to_string(static_cast<int>(std::lround(100 * l.leggibile()))) + " %");
    if (volte_ <= 0) {
        for (const auto& s : segni) cerchio(t, q.x + s.x, q.y + s.y, s.r, s.n, s.finta, piccolo, q);
    } else {                                       // la lente: vetro, anello d'ottone, e sotto la stessa lastra più da vicino
        const int R = VETRO / 2;
        if (vetro_.larghezza() == 0 || vetro_x_ != static_cast<int>(lx_) || vetro_y_ != static_cast<int>(ly_) || std::abs(vetro_volte_ - volte_) > 0.01) {
            vetro_ = Tela(VETRO, VETRO), vetro_x_ = static_cast<int>(lx_), vetro_y_ = static_cast<int>(ly_), vetro_volte_ = volte_;
            dipinge_(vetro_, l, occhio_di(l, GW, lx_, ly_, VETRO, volte_));
            stampa(vetro_, pal_, l, GW / (l.lungo * 1000) * volte_, 490 + static_cast<std::uint32_t>(quale_) * 7, toni_);
        }
        const int cx = q.x + static_cast<int>(lx_), cy = q.y + static_cast<int>(ly_);
        for (int j = -R - 8; j <= R + 8; ++j)
            for (int i = -R - 8; i <= R + 8; ++i) {
                const double k = std::hypot(i + 0.5, j + 0.5), so = std::hypot(i - 3.0, j - 4.0);
                const int X = cx + i, Y = cy + j;
                if (X < d.x + 1 || Y < d.y + 1 || X >= d.x + d.w - 1 || Y >= d.y + d.h - 1) continue;
                if (k < R - 5) {
                    const double curva = 1 - 0.10 * (k / R) * (k / R);         // il vetro tira un poco verso l'orlo
                    std::uint8_t c = vetro_.at(std::clamp(R + static_cast<int>(i * curva), 0, VETRO - 1), std::clamp(R + static_cast<int>(j * curva), 0, VETRO - 1));
                    if (const double b = std::hypot(i + R * 0.42, j + R * 0.50); b < R * 0.20 && retino(X, Y) < 0.30 * (1 - b / (R * 0.20))) c = TELA.in(11);
                    t.pixel(X, Y, c);
                } else if (k < R + 1) {
                    const double a = std::atan2(j, i), lu = 0.45 + 0.42 * std::cos(a + 2.2) + 0.20 * std::sin((k - R + 5) / 6 * PI);
                    t.pixel(X, Y, tono(OCRA, lu, X, Y));
                } else if (so < R + 3 && retino(X, Y) < 0.55 * (R + 4 - so) / 4 + 0.2) t.pixel(X, Y, CUOIO.in(0));
            }
        std::snprintf(r, sizeof r, "lente %.0f×", volte_), testo(t, piccolo, x0, q.y + q.h - 66, r, ROSSO.in(3));
    }
    const std::string aiuto = volte_ > 0 ? "si clicca altrove per spostare la lente, al centro per renderla più forte o posarla" : "si clicca sulla stampa per posarci la lente;  freccia destra e sinistra: le altre lastre";
    testo(t, piccolo, d.x + 12, d.y + d.h - 17, taglia(piccolo, aiuto, d.w - 24), grigio);
    if (!l.buona()) timbro(t, medio, q.x + q.w - 10, q.y + 12, "SCARTATA", ROSSO.in(3), 630);
}

}  // namespace kots
