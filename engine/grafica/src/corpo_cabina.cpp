#include "nucleo/anatomia.hpp"
#include "nucleo/uomo.hpp"
#include "grafica/figura.hpp"
#include "grafica/corpo_cabina.hpp"

#include <algorithm>

#include "fili.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/uomo.hpp"

namespace kots {

namespace {
using namespace rampa;
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA, CX = W / 2, CY = 208;
constexpr double FOCALE = 520, VICINO = 0.10;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
using Piega = CorpoInCabina::Piega;

double campana(double x) { return std::exp(-x * x); }

// Le grinze stanno dove il panno le fa davvero: a ventaglio nel cavo del gomito, di sbieco dove la manica si torce, ad anelli sopra il polso
const std::vector<Piega>& grinze_manica(int l) {
    auto fai = [](double s, std::uint32_t seme) {
        std::vector<Piega> p;
        for (int k = -3; k <= 3; ++k) p.push_back({0.285 + 0.017 * k, 0.02 * s, 1.57 + 0.16 * k * s, 0.055, 0.0065, 0.0052 - 0.0006 * std::abs(k), 1.8 * k});   // il cavo del gomito
        p.push_back({0.335, 0.10 * s, 0.75 * s, 0.050, 0.0085, 0.0042, 3 * s}), p.push_back({0.365, -0.06 * s, 0.95 * s, 0.045, 0.0075, 0.0036, -4 * s});
        p.push_back({0.395, 0.17 * s, 0.60 * s, 0.050, 0.0080, 0.0038, 4 * s}), p.push_back({0.415, -0.14 * s, 1.10 * s, 0.040, 0.0070, 0.0034, 2 * s});
        p.push_back({0.345, 0.30 * s, 0.40 * s, 0.060, 0.0090, 0.0040, -2 * s}), p.push_back({0.380, -0.28 * s, 0.55 * s, 0.055, 0.0085, 0.0036, 3 * s});
        for (int k = 0; k < 5; ++k) p.push_back({0.392 + 0.012 * k, 0.18 * (grana(k, 1, seme) - 0.5), 1.57 + 0.5 * (grana(k, 2, seme) - 0.5), 0.050, 0.0052, 0.0030, 5 * (grana(k, 3, seme) - 0.5)});   // si ammucchia sul polso
        p.push_back({0.08, 0.05 * s, 0.9 * s, 0.06, 0.012, 0.0060, 3 * s}), p.push_back({0.15, -0.08 * s, 0.7 * s, 0.07, 0.011, 0.0050, -3 * s}), p.push_back({0.21, 0.10 * s, 1.1 * s, 0.06, 0.010, 0.0050, 2 * s});
        return p;
    };
    static const std::vector<Piega> q[2]{fai(1, 5), fai(-1, 9)};
    return q[l];
}
// Calzoni: il panno tira sul ginocchio e lascia raggi che partono dalla rotula
const std::vector<Piega>& grinze_calzone(int l) {
    auto fai = [](double s) {
        std::vector<Piega> p;
        for (int k = -3; k <= 3; ++k) p.push_back({0.330 - 0.010 * std::abs(k), 0.055 * k, 0.20 * k, 0.060, 0.0080, 0.0050 - 0.0005 * std::abs(k), 0.8 * k});
        p.push_back({0.455, 0.12 * s, 1.35, 0.050, 0.0075, 0.0042, 5}), p.push_back({0.475, -0.08 * s, 1.75, 0.055, 0.0075, 0.0046, 4}), p.push_back({0.495, 0.03 * s, 1.50, 0.060, 0.0070, 0.0044, 5});
        p.push_back({0.25, 0.10 * s, 0.9 * s, 0.07, 0.012, 0.0060, 2 * s}), p.push_back({0.19, -0.05 * s, 1.1 * s, 0.07, 0.012, 0.0060, -2 * s});
        return p;
    };
    static const std::vector<Piega> q[2]{fai(1), fai(-1)};
    return q[l];
}
const std::vector<Piega>& grinze_guanto() {   // al polso, dove la pelle si piega
    static const std::vector<Piega> q{{0.082, 0.02, 1.57, 0.030, 0.0036, 0.0020, 6}, {0.092, 0.05, 1.45, 0.028, 0.0036, 0.0022, 7}, {0.102, -0.03, 1.70, 0.030, 0.0038, 0.0022, 5}, {0.114, 0.0, 1.50, 0.034, 0.0045, 0.0020, 4}, {0.135, 0.12, 0.30, 0.030, 0.0060, 0.0020, 0}, {0.140, -0.15, -0.25, 0.030, 0.0060, 0.0018, 0}};
    return q;
}
// Le grinze non cambiano forma, solo rilievo: si calcolano una volta su una griglia fitta, poi si leggono
class Tavola {
public:
    static constexpr int NU = 224, NG = 64;
    static constexpr double PU = 0.0026;
    Tavola(const std::vector<Piega>& p, double giro, bool pelle, double fine, int seme) : d_(S(NU * NG)) {
        for (int i = 0; i < NU; ++i)
            for (int k = 0; k < NG; ++k) {
                const double u = i * PU, g = static_cast<double>(k) / NG;
                double h = 0;
                for (const Piega& q : p) {
                    const double pu = u - q.u, pg = std::remainder(g - q.g, 1.0) * giro, ca = std::cos(q.ang), sa = std::sin(q.ang), lung = pu * ca + pg * sa, trav = -pu * sa + pg * ca + q.curva * lung * lung;
                    h += q.alto * campana(lung / q.lungo) * (campana(trav / q.largo) - 0.62 * campana((trav - 1.45 * q.largo) / (0.75 * q.largo)));
                }
                const double teso = pelle ? 1 - liscio(0.405, 0.440, u) : 1.0;   // dentro la manopola la manica sta tirata
                d_[S(i * NG + k)] = {static_cast<float>(h * teso), static_cast<float>(fine * teso * (trama(u * 7 + seme * 3.1, 2.0 * std::cos(2 * PI * g) + 9, 301) + trama(u * 7 + 31, 2.0 * std::sin(2 * PI * g) + 5, 303) - 1.0))};
            }
    }
    double leggi(double u, double g, double rilievo) const {
        const double x = std::clamp(u / PU, 0.0, NU - 1.001), y = g * NG;
        const int i = static_cast<int>(x), k = static_cast<int>(y), k1 = (k + 1) % NG;
        const double a = x - i, b = y - k;
        const auto &p = d_[S(i * NG + k % NG)], &q = d_[S(i * NG + k1)], &t = d_[S((i + 1) * NG + k % NG)], &z = d_[S((i + 1) * NG + k1)];
        auto m = [&](auto f) { return misto(misto(static_cast<double>(f(p)), static_cast<double>(f(q)), b), misto(static_cast<double>(f(t)), static_cast<double>(f(z)), b), a); };
        return m([](const Due& e) { return e.grinza; }) * rilievo + m([](const Due& e) { return e.fine; });
    }

private:
    struct Due { float grinza, fine; };
    std::vector<Due> d_;
};
const Tavola& tavola_di(const std::vector<Piega>* p) {
    static const Tavola m0(grinze_manica(0), 0.34, true, 0.0042, 0), m1(grinze_manica(1), 0.34, true, 0.0042, 1), c0(grinze_calzone(0), 0.44, false, 0.0042, 4), c1(grinze_calzone(1), 0.44, false, 0.0042, 5), g(grinze_guanto(), 0.20, false, 0.0009, 2);
    return p == &grinze_manica(0) ? m0 : p == &grinze_manica(1) ? m1 : p == &grinze_calzone(0) ? c0 : p == &grinze_calzone(1) ? c1 : g;
}
}  // namespace

CorpoInCabina::Pezzo& CorpoInCabina::pezzo(Roba r, int arto, int anelli, int lati) {
    pezzi_.emplace_back();
    Pezzo& q = pezzi_.back();
    q.roba = r, q.arto = arto, q.anelli = anelli, q.lati = lati;
    return q;
}

void CorpoInCabina::tubo(Roba r, V3 a, V3 b, double ra, double rb, int lati) {
    Pezzo& q = pezzo(r, 8, 6, lati);
    const V3 d = unita(b - a), su = std::abs(d.z) > 0.8 ? V3{-1, 0, 0} : V3{0, 0, 1};
    q.st = {{a, ra, ra, su}, {b, rb, rb, su}}, q.cappa0 = q.cappa1 = true, q.giro = 2 * PI * ra;
}

// Una mano guantata attorno a un'impugnatura. Assi della presa: a verso il pollice, t dove vanno le dita, n dal manico al palmo
void CorpoInCabina::mano(int l, const Presa& q, double preme) {
    const double s = l == 0 ? 1 : -1;
    // la spalla sta ferma finché il braccio arriva; poi si sporge
    V3 spalla{-0.02, s * 0.185, -0.215};
    const V3 collo{-0.17, 0, spalla.z};
    if (volto_ != 0) spalla = collo + Quat::asse({0, 0, 1}, 0.62 * std::clamp(volto_, -1.5, 1.5)).ruota(spalla - collo) - V3{0, 0, 0.075 * liscio(0.4, 1.4, std::abs(volto_))};       // chi si gira porta indietro la spalla, e allunga il collo sopra il bordo
    V3 a = unita(q.asse);
    const V3 presunto = spalla + V3{0.14, s * 0.07, -0.20};                                  // dove sta il gomito, più o meno: l'avambraccio viene da lì
    V3 t = unita(q.p - presunto) * 0.55 + unita(q.avanti) * 0.45;
    t = unita(t - a * punto(t, a));
    V3 n = l == 1 ? vett(t, a) : vett(a, t);
    if (q.polso < 3) {                 // la mano è libera: il polso si piega quanto si piega un polso, e il resto lo fa il braccio
        for (int giro = 0; giro < 4; ++giro) {
            V3 po = q.p - t * 0.090 + n * (q.r + 0.012) - a * 0.004, sp = spalla;
            if (const double via = norma(po - sp) - 0.505; via > 0) sp += unita(po - sp) * std::min(via, 0.16);
            const V3 f = unita(po - piega(sp, po, 0.285, 0.245, {-0.25, s * 0.42, -0.85}));
            const double ang = std::acos(std::clamp(punto(t, f), -1.0, 1.0));
            if (ang <= q.polso) break;
            const Quat via = Quat::asse(unita(vett(t, f)), ang - q.polso);
            t = unita(via.ruota(t)), a = via.ruota(a), a = unita(a - t * punto(a, t)), n = l == 1 ? vett(t, a) : vett(a, t);
        }
    }
    const double r = q.r;
    auto in = [&](double x, double y, double z) { return q.p + t * x + n * y + a * z; };
    const V3 polso = in(-0.090, r + 0.012, -0.004);
    if (const double via = norma(polso - spalla) - 0.505; via > 0) spalla += unita(polso - spalla) * std::min(via, 0.16);
    V3 fine = polso;
    const V3 gomito = piega(spalla, fine, 0.285, 0.245, {-0.25, s * 0.42, -0.85});
    const V3 e = unita(gomito - polso);
    angoli_[S(l)] = {std::acos(std::clamp(punto(t, -e), -1.0, 1.0)), std::acos(std::clamp(punto(unita(spalla - gomito), unita(polso - gomito)), -1.0, 1.0)), std::asin(std::clamp(punto(t + e * punto(t, -e), n), -1.0, 1.0))};
    const V3 su_b = unita(V3{0.15, 0, 1} - e * punto(V3{0.15, 0, 1}, e));                    // il di sopra della manica
    {   // la manica, dalla spalla al polso, in un pezzo solo: così il gomito si piega davvero
        Pezzo& m = pezzo(Roba::pelle, l, 104, 52);
        auto lungo = [&](double k) { return k < 0.285 ? spalla + (gomito - spalla) * (k / 0.285) : gomito + (polso - gomito) * ((k - 0.285) / 0.245); };
        m.st = {{lungo(0.0), volto_ != 0 ? 0.072 : 0.078, volto_ != 0 ? 0.068 : 0.074, su_b}, {lungo(0.09), 0.068, 0.066, su_b}, {lungo(0.19), 0.062, 0.060, su_b}, {lungo(0.255), 0.060, 0.059, su_b}, {lungo(0.315), 0.060, 0.057, su_b}, {lungo(0.375), 0.057, 0.053, su_b}, {lungo(0.425), 0.0500, 0.0465, su_b}, {lungo(0.450), 0.0455, 0.0425, su_b}, {lungo(0.470), 0.0380, 0.0350, su_b}};
        m.pieghe = &grinze_manica(l), m.giro = 0.34, m.piegato = std::clamp(0.95 + 1.6 * (0.53 - norma(polso - spalla)) / 0.53, 0.9, 1.6);
    }
    if (volto_ != 0) {                 // la spalla, che di fronte non si vede: chiude la manica e la porta al busto
        Pezzo& m = pezzo(Roba::pelle, 8, 40, 40);
        const V3 fuori = spalla - V3{collo.x, 0, spalla.z};
        m.st = {{V3{collo.x, 0, spalla.z - 0.050} + fuori * 0.35, 0.074, 0.078, su_b}, {V3{collo.x, 0, spalla.z - 0.014} + fuori * 0.72, 0.082, 0.078, su_b}, {spalla, 0.082, 0.078, su_b}, {spalla + (gomito - spalla) * 0.22, 0.074, 0.070, su_b}};
        m.giro = 0.5, m.pieghe = nullptr, m.cappa0 = m.cappa1 = true;
    }
    {   // dorso, polso e manopola del guanto
        Pezzo& g = pezzo(Roba::guanto, 2 + l, 64, 44);
        g.esp = 2.5, g.giro = 0.20, g.pieghe = &grinze_guanto(), g.cappa0 = true;
        const double M = austriaca_ ? 0.72 : 1.0;                                            // l'italiano ha la manopola lunga e svasata, l'altro il guanto corto [S]
        g.st = {{in(0.010, r + 0.013, 0.000), 0.0400, 0.0120, n}, {in(-0.010, r + 0.0165, 0.000), 0.0425, 0.0155, n}, {in(-0.036, r + 0.0180, 0.001), 0.0410, 0.0180, n}, {in(-0.062, r + 0.0160, 0.001), 0.0360, 0.0200, n}, {polso, 0.0300, 0.0225, unita(n + su_b * 0.4)}};
        g.st.push_back({polso + e * 0.026, 0.0330, 0.0290, unita(n * 0.5 + su_b)}), g.st.push_back({polso + e * 0.055 * M, 0.0430, 0.0400, su_b});
        g.st.push_back({polso + e * 0.090 * M, 0.0520 - (austriaca_ ? 0.004 : 0.0), 0.0490 - (austriaca_ ? 0.004 : 0.0), su_b}), g.st.push_back({polso + e * 0.112 * M, 0.0575 - (austriaca_ ? 0.007 : 0.0), 0.0545 - (austriaca_ ? 0.007 : 0.0), su_b});
    }
    static constexpr double LARGO[4]{0.0310, 0.0104, -0.0106, -0.0312}, LUNGO[4]{0.96, 1.06, 1.00, 0.82}, GROSSO[4]{0.0106, 0.0110, 0.0105, 0.0094}, INDIETRO[4]{0.002, 0.005, 0.002, -0.005};
    for (int k = 0; k < 4; ++k) {      // quattro dita, tre falangi: ognuna chiude un poco a modo suo
        const double c = k == 0 && q.indice >= 0 ? q.indice : q.chiusa, vario = 0.05 * std::sin(k * 2.3 + l), f1 = (60 * c + 6 * (1 - c)) * GRADI * (1 + vario), f2 = (84 * c + 16) * GRADI * 0.88, f3 = (58 * c + 10) * GRADI * 0.88, R = GROSSO[k];
        const double z = LARGO[k], z1 = z * (1 - 0.10 * c), l1 = 0.045 * LUNGO[k], l2 = 0.028 * LUNGO[k], l3 = 0.023 * LUNGO[k];
        double x = 0.004 + INDIETRO[k], y = r + 0.0135;
        Pezzo& d = pezzo(Roba::guanto, 2 + l, 30, 16);
        d.giro = 2 * PI * R, d.cappa1 = true, d.esp = 2.2;
        auto su = [&](double ang) { return unita(n * std::cos(ang) + t * std::sin(ang)); };   // il dorso del dito
        d.st.push_back({in(-0.016 + INDIETRO[k], r + 0.0165, z), R * 1.05, R * 0.95, n}), d.st.push_back({in(x, y, z), R * 1.12, R * 1.10, su(f1 * 0.5)});
        double ang = f1;
        auto falange = [&](double L, double zz, double grosso, double poi) {
            const double x0 = x, y0 = y;
            x += L * std::cos(ang), y -= L * std::sin(ang);
            d.st.push_back({in(misto(x0, x, 0.5), misto(y0, y, 0.5), zz), R * grosso, R * grosso, su(ang)}), d.st.push_back({in(x, y, zz), R * grosso * 1.05, R * grosso * 1.04, su(ang + poi * 0.5)});
        };
        falange(l1, z1, 1.00, f2), ang += f2;
        falange(l2, z1, 0.96, f3), ang += f3;
        falange(l3 * 0.75, z1, 0.90, 0);
    }
    {   // il pollice, che si oppone o cerca il grilletto
        Pezzo& d = pezzo(Roba::guanto, 2 + l, 32, 18);
        const double c = std::min(1.0, q.chiusa), o = 1 - c, g = q.pollice == 1 ? 1.0 : 0.0;
        d.giro = 0.08, d.cappa1 = true, d.esp = 2.2;
        const V3 v1 = unita(a * 0.8 - t * 0.6), v2 = unita(a * 0.7 - t * 0.7);
        d.st = {{in(-0.070, r + 0.010, 0.006), 0.0170, 0.0150, v1}, {in(-0.050, r + 0.006, 0.026), 0.0165, 0.0160, v1}, {in(-0.031 - 0.008 * o, r + 0.001 + 0.010 * o, 0.040 + 0.006 * o), 0.0138, 0.0136, v1}};
        const V3 i0 = in(-0.0305, -0.008, 0.0465), i1 = in(-0.022, -0.014, 0.0455), p0 = in(-0.017, -0.026, 0.0465), p1 = in(-0.008, -0.034 - 0.004 * preme, 0.0440 - 0.006 * preme), i2 = in(-0.034, 0.004, 0.060), p2 = in(-0.022, -0.004, 0.082);
        const V3 I = (i0 + (i1 - i0) * g) * c + i2 * o, P = (p0 + (p1 - p0) * g) * c + p2 * o;
        const V3 M_ = d.st.back().c;
        d.st.push_back({(M_ + I) * 0.5, 0.0128, 0.0126, v2}), d.st.push_back({I, 0.0132, 0.0128, v2}), d.st.push_back({(I + P) * 0.5, 0.0124, 0.0112, v2}), d.st.push_back({P, 0.0112, 0.0098, v2});
    }
}

void CorpoInCabina::gamba(int l, double pedale, double regge) {
    const double s = l == 0 ? 1 : -1, avanza = 0.045 * pedale * s;                           // pedaliera: piede sinistro avanti quando il destro torna
    const V3 anca{-0.03, s * 0.092, -0.655};
    V3 caviglia{0.665 - avanza * -1.0 * regge, s * 0.128, -0.700};
    if (regge < 0.4) caviglia = {0.60, s * 0.135, -0.712};                                    // la gamba ferita scivola via dalla barra
    const V3 ginocchio = piega(anca, caviglia, 0.42, 0.405, {0.25, s * (regge < 0.4 ? 0.9 : 0.16), 1});
    const V3 giu = unita(caviglia - ginocchio), dietro = unita(anca - ginocchio);
    const V3 su_c = unita(V3{0, s * 0.10, 1}), su_g = unita(V3{-0.55, 0, 1});
    {   // coscia e ginocchio, coi calzoni infilati nei gambali
        Pezzo& c = pezzo(Roba::panno, 4 + l, 92, 50);
        c.st = {{ginocchio + dietro * 0.36, 0.094, 0.088, su_c}, {ginocchio + dietro * 0.24, 0.088, 0.082, su_c}, {ginocchio + dietro * 0.12, 0.078, 0.073, su_c}, {ginocchio + dietro * 0.04, 0.068, 0.066, su_c}, {ginocchio + giu * 0.03, 0.063, 0.062, su_g}, {ginocchio + giu * 0.075, 0.060, 0.058, su_g}, {ginocchio + giu * 0.115, 0.056, 0.055, su_g}};
        c.giro = 0.44, c.pieghe = &grinze_calzone(l), c.piegato = 1.35;
    }
    {
        Pezzo& g = pezzo(austriaca_ ? Roba::fascia : Roba::gambale, 6 + l, 56, 44);
        const double L = norma(caviglia - ginocchio);
        g.st = {{ginocchio + giu * 0.085, 0.061, 0.060, su_g}, {ginocchio + giu * 0.10, 0.0625, 0.0615, su_g}, {ginocchio + giu * 0.16, 0.061, 0.060, su_g}, {ginocchio + giu * 0.24, 0.053, 0.052, su_g}, {ginocchio + giu * (L - 0.06), 0.044, 0.045, su_g}, {ginocchio + giu * (L - 0.01), 0.043, 0.046, su_g}, {caviglia + giu * 0.012, 0.045, 0.050, su_g}};
        g.giro = 0.34;
    }
    {   // lo scarpone: tallone a terra, pianta sulla barra
        const V3 d = unita(V3{0.62, s * 0.10, 0.78}), collo = unita(V3{-0.78, 0, 0.62}), tallone = caviglia + V3{0.045, 0, -0.058};
        Pezzo& p = pezzo(Roba::stivale, 6 + l, 46, 40);
        p.st = {{tallone, 0.030, 0.034, collo}, {tallone + d * 0.030, 0.034, 0.042, collo}, {tallone + d * 0.075, 0.035, 0.041, collo}, {tallone + d * 0.120, 0.038, 0.034, collo}, {tallone + d * 0.165, 0.043, 0.027, collo}, {tallone + d * 0.205, 0.040, 0.023, collo}, {tallone + d * 0.232, 0.030, 0.019, collo}};
        p.giro = 0.23, p.esp = 2.3, p.cappa0 = p.cappa1 = true;
    }
}

// Il volantino del Caproni, fasciato, su una colonna inclinata; la catena che muove gli alettoni ci corre sopra, scoperta [foto dell'esemplare di Dayton]
void CorpoInCabina::volantino(const Mani& m, std::array<Presa, 2>& prese) {
    const V3 piede{0.86, 0, -0.74}, cima{0.545 - 0.075 * m.beccheggio, 0, -0.440}, n = unita(V3{-0.80, 0, 0.60}), destra{0, -1, 0}, su = vett(destra, n) * -1.0, asse = unita(cima - piede);
    const double R = 0.170, g0 = 1.7 * m.rollio;
    auto cerchio = [&](double g, double r) { return cima + destra * (r * std::cos(g)) + su * (r * std::sin(g)); };
    Pezzo& q = pezzo(Roba::impugnatura, 8, 120, 16);
    for (int k = 0; k <= 30; ++k) { const double g = 2 * PI * k / 30; q.st.push_back({cerchio(g, R), 0.0125, 0.0125, unita(cerchio(g, 1) - cima)}); }
    q.giro = 0.078;
    for (int k = 0; k < 4; ++k) { const double g = PI / 4 + k * PI / 2 - g0; tubo(Roba::ferro, cima, cerchio(g, R - 0.006), 0.0080, 0.0062, 10); }
    tubo(Roba::ottone, cima - n * 0.014, cima + n * 0.018, 0.0270, 0.0230, 18), tubo(Roba::ferro, piede, cima - n * 0.012, 0.0210, 0.0180, 18);
    const V3 lato = unita(vett(asse, n)), sopra = cima - n * 0.030;                              // la corona dentata dietro il mozzo, e le due file di maglie fino al pavimento
    tubo(Roba::ottone, sopra - n * 0.004, sopra + n * 0.004, 0.034, 0.034, 20);
    const double lungo = norma(cima - piede) - 0.02, scorre = std::fmod(g0 * 0.034 / 0.022 + 40, 1.0);
    for (double s : {-1.0, 1.0})
        for (int k = 0; k < 15; ++k) {
            const double d = (k + (s > 0 ? scorre : 1 - scorre)) * 0.022;
            if (d + 0.013 > lungo) continue;
            const V3 a = sopra + lato * (s * 0.033) - asse * d + n * 0.012;
            tubo(k % 2 ? Roba::ottone : Roba::ferro, a, a - asse * 0.014, 0.0052, 0.0052, 6);
        }
    for (int l = 0; l < 2; ++l) {      // le mani seguono la ruota fin dove possono; più in là la corona scorre nei guanti
        const double g = (l == 0 ? PI - 0.22 : 0.22) - 1.0 * m.rollio;
        const V3 p = cerchio(g, R);
        prese[S(l)] = {p, unita(cerchio(g + (l == 0 ? -0.05 : 0.05), R) - p), {1, 0, 0}, 0.0125, 1, 0, 1};
    }
}

void CorpoInCabina::stendi(int dx, int dy) {
    int nv = 0;
    for (auto& q : pezzi_) {
        double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
        for (std::size_t i = 0; i < q.st.size(); ++i) {
            const double x = std::max(q.st[i].c.x, VICINO), g = FOCALE * (std::max(q.st[i].a, q.st[i].b) + 0.012) / x, X = CX + dx - FOCALE * q.st[i].c.y / x, Y = CY + dy - FOCALE * q.st[i].c.z / x;
            x0 = std::min(x0, X - g), x1 = std::max(x1, X + g), y0 = std::min(y0, Y - g), y1 = std::max(y1, Y + g);
        }
        if (x1 < 0 || x0 > W || y1 < 0 || y0 > H) q.anelli = 0;
        else q.anelli += (q.cappa0 ? 5 : 0) + (q.cappa1 ? 5 : 0);
        q.v0 = nv, nv += q.anelli * q.lati;
    }
    punti_.resize(S(nv));
    Squadra::comune().fai(static_cast<int>(pezzi_.size()), [&](int iq) {
        const Pezzo& q = pezzi_[S(iq)];
        const int n0 = q.cappa0 ? 5 : 0, n1 = q.cappa1 ? 5 : 0, corpo = q.anelli - n0 - n1, m = static_cast<int>(q.st.size());
        if (q.anelli == 0) return;
        const Tavola* grinze = q.pieghe ? &tavola_di(q.pieghe) : nullptr;
        std::vector<V3> c(S(q.anelli)), w(S(q.anelli)), pos(S(q.anelli * q.lati));
        std::vector<double> a(S(q.anelli)), b(S(q.anelli)), u(S(q.anelli)), alt(S(q.anelli * q.lati));
        auto cat = [](auto p0, auto p1, auto p2, auto p3, double t) { return p1 + (p2 - p0) * (0.5 * t) + (p0 * 1.0 - p1 * 2.5 + p2 * 2.0 - p3 * 0.5) * (t * t) + (p1 * 1.5 - p0 * 0.5 - p2 * 1.5 + p3 * 0.5) * (t * t * t); };
        for (int i = 0; i < corpo; ++i) {
            const double t = static_cast<double>(i) * (m - 1) / (corpo - 1);
            const int k = std::min(m - 2, static_cast<int>(t));
            const double f = t - k;
            const Anello &p1 = q.st[S(k)], &p2 = q.st[S(k + 1)], &p0 = q.st[S(std::max(0, k - 1))], &p3 = q.st[S(std::min(m - 1, k + 2))];
            const int j = i + n0;
            c[S(j)] = cat(p0.c, p1.c, p2.c, p3.c, f), a[S(j)] = cat(p0.a, p1.a, p2.a, p3.a, f), b[S(j)] = cat(p0.b, p1.b, p2.b, p3.b, f), w[S(j)] = p1.su + (p2.su - p1.su) * f;
        }
        auto cappa = [&](int verso, int orlo, int dentro_, int quante) {   // una calotta: chiude polpastrelli, punte, manici
            const V3 d = unita(c[S(orlo)] - c[S(dentro_)]);
            const double r = 0.5 * (a[S(orlo)] + b[S(orlo)]);
            for (int i = 1; i <= quante; ++i) {
                const double g = 0.5 * PI * i / quante;
                const int j = orlo + verso * i;
                c[S(j)] = c[S(orlo)] + d * (r * 0.9 * std::sin(g)), a[S(j)] = a[S(orlo)] * std::max(0.02, std::cos(g)), b[S(j)] = b[S(orlo)] * std::max(0.02, std::cos(g)), w[S(j)] = w[S(orlo)];
            }
        };
        if (n0) cappa(-1, n0, n0 + 1, n0);
        if (n1) cappa(1, n0 + corpo - 1, n0 + corpo - 2, n1);
        u[0] = 0;
        for (int i = 1; i < q.anelli; ++i) u[S(i)] = u[S(i - 1)] + norma(c[S(i)] - c[S(i - 1)]);
        for (int i = 0; i < q.anelli; ++i) {
            const V3 t = unita(c[S(std::min(q.anelli - 1, i + 1))] - c[S(std::max(0, i - 1))]);
            const V3 su = unita(w[S(i)] - t * punto(w[S(i)], t)), lato = vett(su, t);
            for (int k = 0; k < q.lati; ++k) {
                const double g = static_cast<double>(k) / q.lati, co = std::cos(2 * PI * g), si = std::sin(2 * PI * g);
                const double r = q.esp == 2 ? 1 / std::sqrt(co * co / (b[S(i)] * b[S(i)]) + si * si / (a[S(i)] * a[S(i)])) : std::pow(std::pow(std::abs(co) / b[S(i)], q.esp) + std::pow(std::abs(si) / a[S(i)], q.esp), -1 / q.esp);
                double h = 0;
                if (grinze) h = grinze->leggi(u[S(i)], g, q.piegato);
                if (q.roba == Roba::fascia) {       // le fasce: ogni giro monta sul precedente
                    const double giro = (u[S(i)] + 0.036 * g) / 0.036;
                    h += 0.0022 * (1 - (giro - std::floor(giro)));
                }
                if (q.roba == Roba::soffietto) h += 0.0020 * std::sin(u[S(i)] * 2 * PI / 0.011);
                if (q.roba == Roba::guanto && !q.pieghe) {   // sulle nocche la pelle fa il soffietto
                    for (double j : {0.062, 0.090}) h -= 0.0011 * std::max(0.0, co) * campana((u[S(i)] - j) / 0.0065) * (0.5 + 0.5 * std::cos((u[S(i)] - j) * 2 * PI / 0.0042));
                }
                if (q.roba == Roba::guanto && q.pieghe && u[S(i)] < 0.05 && co > 0) h += 0.0026 * co * campana((u[S(i)] - 0.020) / 0.014) * std::cos(si * a[S(i)] * 2 * PI / 0.021);   // le quattro nocche sul dorso
                alt[S(i * q.lati + k)] = h, pos[S(i * q.lati + k)] = c[S(i)] + (su * co + lato * si) * (r + h);
            }
        }
        std::vector<double> cg(S(q.lati)), sg(S(q.lati));
        for (int k = 0; k < q.lati; ++k) cg[S(k)] = std::cos(2 * PI * k / q.lati), sg[S(k)] = std::sin(2 * PI * k / q.lati);
        for (int i = 0; i < q.anelli; ++i)
            for (int k = 0; k < q.lati; ++k) {
                const V3 p = pos[S(i * q.lati + k)];
                const V3 du = pos[S(std::min(q.anelli - 1, i + 1) * q.lati + k)] - pos[S(std::max(0, i - 1) * q.lati + k)], dg = pos[S(i * q.lati + (k + 1) % q.lati)] - pos[S(i * q.lati + (k + q.lati - 1) % q.lati)];
                V3 n = vett(dg, du);
                n = norma(n) > 1e-12 ? unita(n) : unita(p - c[S(i)]);
                if (punto(n, p - c[S(i)]) < 0) n = -n;
                Punto& o = punti_[S(q.v0 + i * q.lati + k)];
                const double x = std::max(p.x, 1e-3);
                o = {CX + dx - FOCALE * p.y / x, CY + dy - FOCALE * p.z / x, p.x > VICINO ? 1 / p.x : 0.0, n.x, n.y, n.z, u[S(i)], static_cast<double>(k) / q.lati, alt[S(i * q.lati + k)], trama(u[S(i)] * 9 + q.arto * 5.3, 3.0 * cg[S(k)] + 7, 311) + trama(u[S(i)] * 9 + 17, 3.0 * sg[S(k)] + 3, 313) - 1.0};
            }
    });
    tri_.clear();
    constexpr int FASCIA = 30, FASCE = (H + FASCIA - 1) / FASCIA;
    fasce_.resize(S(FASCE));
    for (auto& f : fasce_) f.clear();
    for (int iq = 0; iq < static_cast<int>(pezzi_.size()); ++iq) {
        const Pezzo& q = pezzi_[S(iq)];
        for (int i = 0; i + 1 < q.anelli; ++i)
            for (int k = 0; k < q.lati; ++k) {
                const int k1 = (k + 1) % q.lati, v[4]{q.v0 + i * q.lati + k, q.v0 + i * q.lati + k1, q.v0 + (i + 1) * q.lati + k, q.v0 + (i + 1) * q.lati + k1};
                for (int z = 0; z < 2; ++z) {
                    const Tri t{v[z ? 1 : 0], v[z ? 3 : 1], v[2], static_cast<std::int16_t>(iq), 0, 0};
                    const Punto &A = punti_[S(t.a)], &B = punti_[S(t.b)], &C = punti_[S(t.c)];
                    if (A.iz <= 0 || B.iz <= 0 || C.iz <= 0) continue;
                    if (std::max({A.X, B.X, C.X}) < 0 || std::min({A.X, B.X, C.X}) >= W) continue;
                    const double y0 = std::ceil(std::min({A.Y, B.Y, C.Y})), y1 = std::floor(std::max({A.Y, B.Y, C.Y}));
                    if (y1 < 0 || y0 >= H || y1 < y0) continue;
                    tri_.push_back(t), tri_.back().y0 = static_cast<std::int16_t>(std::max(0.0, y0)), tri_.back().y1 = static_cast<std::int16_t>(std::min(H - 1.0, y1));
                    for (int f = tri_.back().y0 / FASCIA; f <= tri_.back().y1 / FASCIA; ++f) fasce_[S(f)].push_back(static_cast<std::int32_t>(tri_.size()) - 1);
                }
            }
    }
    if (iz_.empty()) iz_.resize(S(W * H)), bb_.resize(S(W * H)), cc_.resize(S(W * H)), chi_.resize(S(W * H));
    Squadra::comune().fai(FASCE, [&](int f) {
        const int da = f * FASCIA, a = std::min(H, da + FASCIA);
        std::fill(iz_.begin() + da * W, iz_.begin() + a * W, 0.0f);
        for (const std::int32_t it : fasce_[S(f)]) {
            const Tri& t = tri_[S(it)];
            const Punto &A = punti_[S(t.a)], &B = punti_[S(t.b)], &C = punti_[S(t.c)];
            const double ar = (B.X - A.X) * (C.Y - A.Y) - (C.X - A.X) * (B.Y - A.Y);
            if (std::abs(ar) < 1e-7) continue;
            const double bx = (C.Y - A.Y) / ar, by = -(C.X - A.X) / ar, cx = -(B.Y - A.Y) / ar, cy = (B.X - A.X) / ar;
            const int x0 = std::max(0, static_cast<int>(std::ceil(std::min({A.X, B.X, C.X})))), x1 = std::min(W - 1, static_cast<int>(std::floor(std::max({A.X, B.X, C.X}))));
            for (int y = std::max<int>(da, t.y0); y <= std::min<int>(a - 1, t.y1); ++y)
                for (int x = x0; x <= x1; ++x) {
                    const double px = x - A.X, py = y - A.Y, b = px * bx + py * by, c = px * cx + py * cy;
                    if (b < -1e-6 || c < -1e-6 || b + c > 1 + 1e-6) continue;
                    const float iz = static_cast<float>(A.iz + (B.iz - A.iz) * b + (C.iz - A.iz) * c);
                    const std::size_t i = S(y * W + x);
                    if (iz > iz_[i]) iz_[i] = iz, bb_[i] = static_cast<float>(b), cc_[i] = static_cast<float>(c), chi_[i] = it;
                }
        }
    });
}

void CorpoInCabina::disegna(Pittore& p, const Velivolo& v, const Mani& m, int dx, int dy, double chiaro, const std::vector<std::uint8_t>& pieno, int margine, int largo, int alto) {
    pezzi_.clear(), tacche_.clear();
    pezzi_.reserve(accanto_ > 0 ? 260 : 64);                // `pezzo` rende un riferimento: niente traslochi a metà
    const auto& u = v.pilota;
    const bool sveglio = u.presente && u.vivo && u.coscienza > 0.25, giu = H - dy > 560 || volto_ != 0;
    const double dt = visto_ < 0 || v.tempo < visto_ || v.tempo > visto_ + 0.5 ? 1.0 : v.tempo - visto_;
    visto_ = v.tempo;
    // --- la barra, che si muove con la mano
    const bool volante = austriaca_ && biposto_, ad_anello = austriaca_ && !biposto_, scarichi = !austriaca_ && !biposto_ && v.scheda().motore.rotativo && !inglese_ && v.scheda().fusoliera.stile != "nieuport", due = accanto_ > 0;
    const V3 perno{0.56, 0, -0.73}, cima = aeg_ ? V3{0.555 - 0.070 * m.beccheggio, 0, -0.405} : volante ? V3{0.525 - 0.060 * m.beccheggio, 0, -0.412} : austriaca_ ? V3{0.505 - 0.055 * m.beccheggio, -0.060 * m.rollio, -0.292} : V3{0.500 - 0.060 * m.beccheggio, -0.060 * m.rollio, -0.322};
    const V3 asse = unita(cima - perno), destra = unita(V3{0, -1, 0} - asse * punto(V3{0, -1, 0}, asse)), davanti = vett(asse, destra) * -1.0;
    const bool preme = v.comandi.fuoco && sveglio;
    std::array<V3, 2> anello{cima, cima}, corona_{asse, asse};
    std::array<Presa, 2> corona_mia{};
    if (due) volantino(m, corona_mia);
    else if (volante) {                     // una ruota di legno su un piantone d'acciaio: ruota per gli alettoni, avanti e indietro per il timone di quota [F54, S]
        const double raggio = aeg_ ? 0.176 : 0.128, g0 = (aeg_ ? 1.5 : 1.05) * m.rollio;
        const V3 n = unita(V3{-0.86, 0, 0.51}), dx_{0, -1, 0}, su_ = vett(dx_, n) * -1.0;       // il piano della ruota, inclinato verso chi guida
        auto cerchio = [&](double g, double r) { return cima + dx_ * (r * std::cos(g)) + su_ * (r * std::sin(g)); };
        Pezzo& q = pezzo(Roba::pomello, 8, 104, 16);
        for (int k = 0; k <= 26; ++k) {
            const double g = 2 * PI * k / 26;
            q.st.push_back({cerchio(g, raggio), 0.0118, 0.0118, unita(cerchio(g, 1) - cima)});
        }
        q.giro = 0.075;
        for (int k = 0; k < razze_; ++k) {
            const double g = (razze_ == 3 ? PI / 6 : PI / 4) + k * 2 * PI / razze_ - g0;
            tubo(aeg_ ? Roba::impugnatura : Roba::ferro, cima, cerchio(g, raggio - 0.006), aeg_ ? 0.0100 : 0.0070, aeg_ ? 0.0085 : 0.0052, 10); if (!aeg_) tubo(Roba::ottone, cerchio(g, raggio - 0.014), cerchio(g, raggio - 0.004), 0.0075, 0.0085, 10);
        }
        tubo(Roba::ottone, cima - n * 0.012, cima + n * 0.016, 0.0235, 0.0200, 18), tubo(Roba::ferro, perno, cima - n * 0.010, 0.0190, 0.0165, 18);
        if (!aeg_) tubo(Roba::ferro, cima - n * 0.004 + su_ * 0.030, cima + n * (preme ? 0.018 : 0.028) + su_ * 0.045, 0.0045, 0.0060, 10);   // la leva dello sparo, sul mozzo
        for (int l = 0; l < 2; ++l) {
            const double g = (l == 0 ? PI - 0.10 : 0.10) - (aeg_ ? 0.95 * m.rollio : g0);
            anello[S(l)] = cerchio(g, raggio), corona_[S(l)] = unita(cerchio(g + (l == 0 ? -0.05 : 0.05), raggio) - anello[S(l)]);
        }
    } else if (manopole_) {                  // due manopole di legno una di fronte all'altra, su una forcella [fotografia del Phönix D.III svedese 947, dossier 31]
        const V3 basso = cima - asse * 0.056;
        tubo(Roba::ferro, perno, basso, 0.0175, 0.0145, 16), tubo(Roba::ottone, basso - asse * 0.014, basso + asse * 0.004, 0.0190, 0.0190, 16);
        for (int l = 0; l < 2; ++l) {
            const V3 fuori = destra * (l == 0 ? -1.0 : 1.0), g = cima + fuori * 0.080;
            anello[S(l)] = g;
            tubo(Roba::ferro, basso, g - asse * 0.056 - fuori * 0.004, 0.0082, 0.0078, 12), tubo(Roba::ferro, g - asse * 0.060, g + asse * 0.056, 0.0050, 0.0050, 8);
            Pezzo& q = pezzo(Roba::impugnatura, 8, 30, 18);
            q.st = {{g - asse * 0.047, 0.0125, 0.0125, davanti}, {g - asse * 0.030, 0.0158, 0.0158, davanti}, {g, 0.0168, 0.0168, davanti}, {g + asse * 0.030, 0.0158, 0.0158, davanti}, {g + asse * 0.047, 0.0125, 0.0125, davanti}}, q.cappa0 = q.cappa1 = true, q.giro = 0.10;
            for (double h : {-0.054, 0.050}) tubo(Roba::ottone, g + asse * h - asse * 0.004, g + asse * h + asse * 0.004, 0.0135, 0.0135, 16);
            const V3 dentro = g - fuori * 0.038;                                      // la staffa a D, dal lato di mezzo
            tubo(Roba::ottone, g + asse * 0.052, dentro + asse * 0.034, 0.0048, 0.0048, 10), tubo(Roba::ottone, dentro + asse * 0.034, dentro - asse * 0.034, 0.0048, 0.0048, 10), tubo(Roba::ottone, dentro - asse * 0.034, g - asse * 0.054, 0.0048, 0.0048, 10);
            tubo(Roba::ferro, dentro + fuori * 0.004 - davanti * 0.010, dentro + fuori * 0.020 + asse * 0.012 - davanti * (preme ? 0.004 : 0.014), 0.0040, 0.0048, 10);      // il grilletto
        }
        tubo(Roba::pomello, basso + davanti * 0.022, perno + asse * 0.05 + davanti * 0.022, 0.0030, 0.0030, 8), tubo(Roba::pomello, basso - davanti * 0.020, perno + asse * 0.05 - davanti * 0.020, 0.0026, 0.0026, 8);      // i cavi degli scatti
    } else if (ad_anello) {                  // la doppia presa ad anello, fasciata di spago, coi due grilletti in mezzo [F19]
        Pezzo& q = pezzo(Roba::impugnatura, 8, 72, 14);
        for (int k = 0; k <= 16; ++k) {
            const double g = 2 * PI * k / 16;
            const V3 fuori = destra * std::cos(g) + asse * std::sin(g);
            q.st.push_back({cima + destra * (0.080 * std::cos(g)) + asse * (0.047 * std::sin(g)), 0.0118, 0.0118, fuori});
        }
        q.giro = 0.075;
        for (int l = 0; l < 2; ++l) anello[S(l)] = cima + destra * (l == 0 ? -0.080 : 0.080);
        tubo(Roba::ferro, cima - asse * 0.047, cima + asse * 0.047, 0.0070, 0.0062), tubo(Roba::ferro, perno, cima - asse * 0.050, 0.0165, 0.0135, 16);
        for (double s : {-1.0, 1.0}) {
            const V3 g0 = cima + destra * (s * 0.013) - asse * 0.002 - davanti * 0.008;
            tubo(Roba::ferro, g0, g0 + asse * 0.030 - davanti * (preme ? 0.004 : 0.012) + destra * (s * 0.012), 0.0042, 0.0050, 10);
        }
        tubo(Roba::ottone, cima - asse * 0.056, cima - asse * 0.044, 0.0185, 0.0185, 16);
    } else if (inglese_) {               // la presa a vanga: un cerchio fasciato di spago, i due grilletti dentro, e il bottone che toglie corrente [F, esemplari restaurati]
        Pezzo& q = pezzo(Roba::impugnatura, 8, 72, 14);
        for (int k = 0; k <= 16; ++k) {
            const double g = 2 * PI * k / 16;
            q.st.push_back({cima + destra * (0.058 * std::cos(g)) + asse * (0.004 + 0.056 * std::sin(g)), 0.0112, 0.0112, destra * std::cos(g) + asse * std::sin(g)});
        }
        q.giro = 0.070;
        tubo(Roba::ferro, perno, cima - asse * 0.060, 0.0150, 0.0130, 16), tubo(Roba::ottone, cima - asse * 0.068, cima - asse * 0.054, 0.0180, 0.0180, 16);
        tubo(Roba::ferro, cima - asse * 0.052, cima - asse * 0.012, 0.0070, 0.0060, 12);
        for (double s : {-1.0, 1.0}) tubo(Roba::ferro, cima + destra * (s * 0.006) - asse * 0.012, cima + destra * (s * 0.020) + asse * 0.016 - davanti * (preme ? 0.002 : 0.012), 0.0042, 0.0055, 10);
        tubo(Roba::ottone, cima - destra * 0.030 + asse * 0.054 - davanti * 0.004, cima - destra * 0.030 + asse * 0.054 - davanti * 0.020, 0.0070, 0.0062, 14);
        tubo(Roba::pomello, cima - asse * 0.060 + davanti * 0.020, perno + asse * 0.05 + davanti * 0.020, 0.0030, 0.0030, 8);
        anello = {cima - destra * 0.056, cima + destra * 0.056};
    } else {
        Pezzo& q = pezzo(Roba::impugnatura, 8, 26, 18);
        q.st = {{cima - asse * 0.062, 0.0135, 0.0135, davanti}, {cima - asse * 0.045, 0.0155, 0.0155, davanti}, {cima, 0.0160, 0.0165, davanti}, {cima + asse * 0.045, 0.0150, 0.0155, davanti}, {cima + asse * 0.060, 0.0165, 0.0165, davanti}, {cima + asse * 0.070, 0.0140, 0.0140, davanti}}, q.cappa0 = q.cappa1 = true, q.giro = 0.10;
        tubo(Roba::ferro, perno, cima - asse * 0.060, 0.0145, 0.0125, 16), tubo(Roba::ottone, cima - asse * 0.072, cima - asse * 0.058, 0.0170, 0.0170, 16);
        tubo(Roba::ferro, cima + asse * 0.050 + davanti * 0.012, cima + asse * (preme ? 0.054 : 0.066) + davanti * 0.030, 0.0040, 0.0050, 10);   // il grilletto, e il suo cavo Bowden lungo la barra
        tubo(Roba::pomello, cima - asse * 0.060 + davanti * 0.020, perno + asse * 0.05 + davanti * 0.020, 0.0030, 0.0030, 8);
    }
    // --- la leva del gas
    const double corsa = v.comandi.pompa ? 0.0125 * (0.5 + 0.5 * std::sin(v.tempo * 9)) : 0.0, gg = misto(-0.75, 0.55, v.comandi.manetta);
    const V3 perno_gas = due ? V3{0.500, -0.5 * accanto_, -0.470} : aeg_ ? V3{0.500, 0.268, -0.395} : austriaca_ ? V3{0.4875, -0.338, -0.405} : V3{0.480, 0.332, -0.292};
    const double braccio_gas = austriaca_ ? 0.0975 : 0.060;
    V3 pomo = perno_gas + V3{std::sin(gg), 0, std::cos(gg)} * braccio_gas;
    if (due) {                         // tre manette in fila, sinistro, centrale, destro; la mano prende quella di mezzo, o la sola che si muove
        static constexpr int FILA[3]{1, 0, 2};
        int muove = 0;
        for (int k = 0; k < 3; ++k) {
            const double g = misto(-0.75, 0.60, std::clamp(v.comandi.manetta * v.comandi.gas[S(k)], 0.0, 1.0));
            const V3 b = perno_gas + V3{0, 0.034 * (1 - FILA[k]), 0}, c = b + V3{std::sin(g), 0, std::cos(g)} * 0.105;
            tubo(Roba::ferro, b, c, 0.0052, 0.0042, 10), tubo(Roba::pomello, c - V3{0, 0.004, 0}, c + V3{0, 0.004, 0}, 0.0118, 0.0118, 16);
            if (std::abs(g - manette_[k]) > 1e-4 && k) ++muove;
            if (k == 0 || std::abs(g - manette_[k]) > 1e-4) pomo = k == 0 || muove == 1 ? c : pomo;
            manette_[k] = g;
        }
        for (double s : {-1.0, 1.0}) tubo(Roba::ferro, perno_gas + V3{-0.05, s * 0.055, 0.0}, perno_gas + V3{0.05, s * 0.055, 0.0}, 0.016, 0.016, 12);
    } else if (aeg_) {                 // due leve lunghe, una per motore: la mano le prende insieme, o quella sola che si muove
        for (int k = 0; k < 2; ++k) {
            const double g = misto(-0.60, 0.55, std::clamp(v.comandi.manetta * v.comandi.gas[S(k)], 0.0, 1.0));
            const V3 b = perno_gas + V3{0, k ? -0.020 : 0.020, 0}, c = b + V3{std::sin(g), 0, std::cos(g)} * 0.125;
            tubo(Roba::ferro, b, c, 0.0062, 0.0056, 10), tubo(Roba::impugnatura, c - V3{std::sin(g), 0, std::cos(g)} * 0.050, c, 0.0105, 0.0095, 14);
            if (k == 0 || std::abs(g - manette_[k]) > 1e-4) pomo = c - V3{std::sin(g), 0, std::cos(g)} * 0.022;
            manette_[k] = g;
        }
        tubo(Roba::ferro, perno_gas + V3{0, 0.045, 0}, perno_gas - V3{0, 0.045, 0}, 0.014, 0.014, 14);
    } else
    tubo(Roba::ferro, perno_gas, pomo, 0.0046, 0.0036, 10), tubo(Roba::pomello, pomo - V3{0, 0.007, 0}, pomo + V3{0, 0.007, 0}, 0.0105, 0.0105, 16);
    if (!austriaca_ && !due) {                 // l'aria, più corta, le sta accanto; e lo scarico che passa sopra gli stinchi [F21]
        const double g2 = misto(-0.75, 0.55, inglese_ ? v.manettino : 0.35 + 0.5 * v.comandi.manetta);      // sul Camel è il manettino della benzina
        const V3 b0 = perno_gas + V3{0, -0.026, 0}, b1 = b0 + V3{std::sin(g2), 0, std::cos(g2)} * 0.050;
        tubo(Roba::ferro, b0, b1, 0.0042, 0.0034, 10), tubo(Roba::ottone, b1 - V3{0, 0.006, 0}, b1 + V3{0, 0.006, 0}, 0.0088, 0.0088, 14);
    }
    if (giu) {
        const double pe = 0.045 * m.imbardata;
        const V3 b0{0.848 - pe, 0.225, -0.655}, b1{0.848 + pe, -0.225, -0.655};
        tubo(austriaca_ ? Roba::ferro : Roba::impugnatura, b0, b1, 0.013, 0.013, 14), tubo(Roba::ferro, {0.848, 0, -0.76}, {0.848, 0, -0.628}, 0.018, 0.018, 14);
        // il piede della barra: la forcella, l'albero di torsione che corre sul pavimento, e il soffietto di cuoio
        if (!due) tubo(Roba::ferro, perno + V3{-0.075, 0, -0.014}, perno + V3{0.34, 0, -0.014}, 0.0150, 0.0150, 16), tubo(Roba::ottone, perno - V3{0, 0.026, 0}, perno + V3{0, 0.026, 0}, 0.0125, 0.0125, 14);
        for (double s : {-1.0, 1.0}) if (!due) tubo(Roba::ferro, perno + V3{0, s * 0.024, -0.026}, perno + V3{0, s * 0.024, 0.012}, 0.0090, 0.0080, 10);
        if (scarichi)
            for (double s : {-1.0, 1.0}) {
                tubo(Roba::scarico, {0.60, s * 0.045, -0.500}, {0.60, s * 0.075, -0.503}, 0.030, 0.026, 22);
                Pezzo& q = pezzo(Roba::soffietto, 8, 60, 22);
                q.st = {{{0.600, s * 0.070, -0.503}, 0.0245, 0.0245, {0, 0, 1}}, {{0.592, s * 0.105, -0.507}, 0.0245, 0.0245, {0, 0, 1}}, {{0.582, s * 0.140, -0.514}, 0.0245, 0.0245, {0, 0, 1}}}, q.giro = 0.15;
                Pezzo& t = pezzo(Roba::scarico, 8, 40, 26);   // esce dal fianco attraverso una flangia imbullonata
                const V3 da{0.584, s * 0.135, -0.513}, a{0.530, s * 0.356, -0.547};
                t.giro = 0.14, t.cappa0 = true;
                for (const auto& [k, r] : {std::pair{0.0, 0.0225}, {0.3, 0.0225}, {0.6, 0.0225}, {0.88, 0.0225}, {0.91, 0.0235}, {0.925, 0.0370}, {0.95, 0.0385}, {1.0, 0.0385}}) t.st.push_back({da + (a - da) * k, r, r, {0, 0, 1}});
            }
        if (u.presente)
            for (int l = 0; l < 2; ++l) gamba(l, m.imbardata, sveglio ? u.gamba[S(l)] * u.piede[S(l)] : 0.6);
    }
    // --- dove vanno le mani
    if (u.presente) {
        for (int l = 0; l < 2; ++l) {
            const double s = l == 0 ? 1 : -1;
            const bool regge = sveglio && u.braccio[S(l)] * u.mano[S(l)] > 0.3, altra = sveglio && u.braccio[S(1 - l)] * u.mano[S(1 - l)] > 0.3;
            Presa q;
            q.p = {0.335, s * 0.105, -0.440}, q.asse = {0.25, -s * 1.0, 0.10}, q.avanti = {1, -s * 0.2, -0.15}, q.r = 0.020, q.chiusa = 0.30, q.dove = 0;   // in grembo: chi è ferito o svenuto
            const Presa barra = due ? corona_mia[S(l)] : Presa{austriaca_ || inglese_ ? anello[S(l)] : cima, volante ? corona_[S(l)] : austriaca_ ? unita(asse + destra * (l == 0 ? 0.10 : -0.10)) : asse, {1, 0, 0}, austriaca_ ? 0.012 : 0.016, 1, ad_anello ? 1 : 0, 1};
            const Presa gas{pomo, {0, -s, 0.10}, {1, 0, -0.25}, 0.012, 0.86, 0, 2, 0.75};
            const Presa pompa{inglese_ ? V3{0.50, -0.288, -0.399 + corsa} : austriaca_ ? V3{0.50, -0.223, -0.390 + corsa} : V3{0.50, 0.288, -0.399 + corsa}, {0, -s, 0}, {1, 0, -0.2}, 0.008, 1, 0, 3, 0.85};
            // la manovella della Vickers, quando una cartuccia resta di traverso: due strattoni al secondo
            const bool sopra = !v.armi.empty() && v.armi[0].cambio > 0, inceppa = !austriaca_ && !biposto_ && !due && !v.armi.empty() && ((sopra && v.armi[0].si_cambia() && v.armi[0].mani > 0) || (v.armi[0].si_libera() && v.armi[0].mani > 0) || (inglese_ && v.armi.size() > 1 && v.armi[1].si_libera() && v.armi[1].mani > 0));
            const int storta = inceppa && !sopra && !(v.armi[0].si_libera() && v.armi[0].mani > 0) ? 1 : 0;      // quale delle due
            int bloccata = -1;         // l'arma accanto al motore che questa mano sta liberando
            if (ai_lati_) for (std::size_t j = 0; j < v.armi.size(); ++j) if (v.armi[j].si_libera() && v.armi[j].mani > 0 && v.parti[S(v.armi[j].parte)].cg.y * s > 0) bloccata = static_cast<int>(j);
            const V3 pomo_arma = pomello[S(storta)] * (sopra ? 1.0 : 0.52 / std::max(0.30, pomello[S(storta)].x));       // sullo sguardo, a portata di braccio
            const Presa manovella{pomo_arma, {0, -s, 0.2}, {1, -0.2, 0.1}, 0.010, 1, 0, 5, 0.85};
            // il dorso del guanto sulle lenti: palmo in fuori, dita verso l'altro occhio, pollice in basso; segue la testa, non la carlinga
            const double lx = CorpoInCabina::strofina(v.sporco.pulisce), ly = 262 + 16 * std::sin(v.sporco.pulisce * 15), vicino = 0.195;
            Presa viso{{vicino, std::clamp((CX + dx - lx) * vicino / FOCALE, -0.22, 0.30), std::clamp((CY + dy - ly) * vicino / FOCALE, -0.30, 0.14)}, {0, -s * 0.64, -0.76}, {0, -s, 0.2}, 0.010, 0.12, 0, 4};
            if (volto_ != 0) { const Quat z = Quat::asse({0, 0, 1}, volto_); viso.p = z.ruota(viso.p), viso.asse = z.ruota(viso.asse), viso.avanti = z.ruota(viso.avanti); }
            if (regge) {
                if (due) q = l == 1 ? (std::abs(m.gas) > 0.05 && altra ? gas : barra) : !altra ? barra : v.sporco.pulisce > 0 ? viso : v.comandi.pompa ? pompa : v.chi_guida() == 0 ? barra : q;
                else if (bloccata >= 0 && altra) q = {{0.640 - 0.060 * std::abs(std::sin(v.tempo * 6)), s * 0.255, -0.150 + 0.020 * std::sin(v.tempo * 12)}, {0, -s, 0.2}, {1, 0, 0.1}, 0.010, 1, 0, 5};
                else if (aeg_) q = l == 1 ? (v.comandi.pompa && altra ? pompa : barra) : !altra ? barra : v.sporco.pulisce > 0 ? viso : std::abs(m.gas) > 0.05 ? gas : barra;
                else if (austriaca_) q = l == 1 && v.comandi.pompa && altra ? pompa : l == 1 && std::abs(m.gas) > 0.05 && altra ? gas : l == 0 && v.sporco.pulisce > 0 && altra ? viso : barra;
                else if (inceppa && storta && altra && v.sporco.pulisce <= 0) q = l == 1 ? manovella : barra;      // l'arma di destra si libera con la destra
                else if (inglese_ && !inceppa && v.comandi.pompa && altra && v.sporco.pulisce <= 0) q = l == 1 ? pompa : barra;      // la pompa sta a destra: la barra passa di mano
                else q = l == 1 ? barra : !altra ? barra : v.sporco.pulisce > 0 ? viso : inceppa ? manovella : v.comandi.pompa ? pompa : gas;
                if (l == 0 && altra && !due && v.sporco.pulisce <= 0 && v.cenno.che != Gesto::ali && v.cenno.in_corso(v.tempo) && v.tempo < v.cenno.da + v.cenno.dura - 0.4) {      // il segno a chi vola accanto: la sinistra si alza oltre il bordo
                    const double t = v.tempo - v.cenno.da;
                    const V3 w = v.q.inversa(unita(v.cenno.dove));
                    const V3 verso_ = unita(V3{std::max(w.x, 0.35), std::clamp(w.y, -0.35, 0.55), std::clamp(w.z, 0.05, 0.6)});
                    q = {{0.40, 0.230, 0.050}, {1, 0, 0}, {0, 0.1, 1}, 0.012, 0.10, 0, 6, 0.45};                        // la mano aperta, alta
                    if (v.cenno.che == Gesto::indica) q.p = V3{0.08, 0.10, -0.15} + verso_ * 0.50, q.avanti = verso_, q.asse = unita(vett(verso_, V3{0, 0, 1})), q.chiusa = 1.18, q.indice = 0.03, q.polso = 0.35;
                    else if (v.cenno.che == Gesto::pugno) q.p = {0.44 + 0.05 * std::sin(t * 9), 0.17, 0.015 - 0.05 * std::sin(t * 9)}, q.avanti = {0.6, 0, 0.8}, q.chiusa = 1.2;
                    else if (v.cenno.che == Gesto::saluto) q.p.y += 0.055 * std::sin(t * 8), q.avanti = unita(V3{0, 0.35 * std::sin(t * 8), 1});
                    else if (v.cenno.che == Gesto::motore) q.p = {0.50, 0.17, -0.06}, q.avanti = {1, -0.15, -0.1}, q.asse = {0, -0.3, -1}, q.chiusa = 1.2;
                    else if (v.cenno.che == Gesto::alto) q.p.z += 0.03 * std::sin(t * 5), q.chiusa = 1.18, q.indice = 0.03;
                }
            }
            Presa& o = ora_[S(l)];
            double& k = passa_[S(l)];
            if (q.dove != o.dove && dt < 0.5) da_[S(l)] = o, k = 0;                            // cambia presa: la mano si apre, si stacca, arriva, si chiude
            k = std::min(1.0, k + dt / (sveglio ? 0.42 : 0.9));
            const double e = k * k * (3 - 2 * k), arco = std::sin(PI * k);
            o = q;
            if (k < 1) {
                const Presa& d = da_[S(l)];
                o.p = d.p + (q.p - d.p) * e + V3{-0.050 * arco, 0, 0.018 * arco}, o.asse = unita(d.asse + (q.asse - d.asse) * e + V3{0.001, 0, 0}), o.avanti = unita(d.avanti + (q.avanti - d.avanti) * e);
                o.r = misto(d.r, q.r, e), o.chiusa = misto(d.chiusa, q.chiusa, e) * (1 - 0.72 * arco), o.pollice = q.pollice, o.polso = misto(std::min(d.polso, 1.1), std::min(q.polso, 1.1), e), o.indice = q.dove == 6 && q.indice >= 0 ? misto(o.chiusa, q.indice, e) : d.indice >= 0 ? misto(d.indice, o.chiusa, e) : -1;
            }
            mano(l, o, preme && q.dove == 1 ? 1.0 : 0.0);
            ora_[S(l)] = o;
        }
        ferite_di(v, u, 0);
    }
    if (due) {                         // chi gli siede accanto: stesso volantino, stessa pedaliera, tutto un po' più a destra
        const std::size_t suoi = pezzi_.size();
        const auto& w = v.uomo(3);
        const bool desto = w.presente && w.vivo && w.coscienza > 0.25, guida = v.chi_guida() == 3;
        std::array<Presa, 2> prese{};
        volantino(m, prese);
        if (giu) {
            const double pe = 0.045 * m.imbardata;
            tubo(Roba::impugnatura, {0.848 - pe, 0.225, -0.655}, {0.848 + pe, -0.225, -0.655}, 0.013, 0.013, 14), tubo(Roba::ferro, {0.848, 0, -0.76}, {0.848, 0, -0.628}, 0.018, 0.018, 14);
        }
        if (w.presente) {
            const std::size_t uomo_ = pezzi_.size();
            for (int l = 0; l < 2; ++l) gamba(l, m.imbardata, desto ? w.gamba[S(l)] * w.piede[S(l)] : 0.6);
            for (int l = 0; l < 2; ++l) {
                const double s = l == 0 ? 1 : -1;
                Presa q;
                q.p = {0.335, s * 0.105, -0.440 + (desto ? 0.0 : -0.05)}, q.asse = {0.25, -s * 1.0, 0.10}, q.avanti = {1, -s * 0.2, -0.15}, q.r = 0.020, q.chiusa = 0.30;      // in grembo
                mano(l, desto && w.braccio[S(l)] * w.mano[S(l)] > 0.3 && (l == 0 || guida) ? prese[S(l)] : q, 0);
            }
            Pezzo& b = pezzo(Roba::pelle, 8, 60, 60);                                             // il busto, che si vede solo voltando la testa
            b.st = {{{-0.05, 0, -0.70}, 0.185, 0.130, {1, 0, 0}}, {{-0.055, 0, -0.52}, 0.180, 0.125, {1, 0, 0}}, {{-0.06, 0, -0.34}, 0.198, 0.128, {1, 0, 0}}, {{-0.055, 0, -0.21}, 0.186, 0.110, {1, 0, 0}}, {{-0.05, 0, -0.14}, 0.10, 0.075, {1, 0, 0}}};
            b.giro = 0.95, b.pieghe = nullptr, b.cappa1 = true;
            for (std::size_t k = uomo_; k < pezzi_.size(); ++k) if (pezzi_[k].arto < 8) pezzi_[k].arto += 20;
            const std::size_t mie = tacche_.size();
            ferite_di(v, w, 3);
            for (std::size_t k = mie; k < tacche_.size(); ++k) tacche_[k].arto += 20;
        }
        for (std::size_t k = suoi; k < pezzi_.size(); ++k)
            for (auto& a : pezzi_[k].st) a.c.y -= accanto_;
    }
    if (u.persi && ferite_viste >= 2)              // una mano che non c'è più non si disegna: resta la manica
        for (int l = 0; l < 2; ++l)
            if (perduto(u, Membro::mano, l ? -1 : 1)) std::erase_if(pezzi_, [&](const Pezzo& q) { return q.arto == 2 + l; });
    V3 sole = v.q.inversa(p.sole());
    if (volto_ != 0) {                 // chi si volta vede anche il proprio petto; poi tutto gira attorno agli occhi
        if (u.presente) {
            Pezzo& b = pezzo(Roba::pelle, 8, 60, 60);
            b.st = {{{-0.17, 0, -0.70}, 0.185, 0.130, {1, 0, 0}}, {{-0.175, 0, -0.52}, 0.180, 0.125, {1, 0, 0}}, {{-0.18, 0, -0.38}, 0.190, 0.125, {1, 0, 0}}, {{-0.18, 0, -0.29}, 0.176, 0.105, {1, 0, 0}}, {{-0.18, 0, -0.23}, 0.11, 0.080, {1, 0, 0}}};
            b.giro = 0.95, b.pieghe = nullptr, b.cappa1 = true;
        }
        const Quat z = Quat::asse({0, 0, 1}, -volto_);
        for (auto& q : pezzi_) for (auto& a : q.st) a.c = z.ruota(a.c), a.su = z.ruota(a.su);
        sole = z.ruota(sole);
    }
    stendi(dx, dy);
    dipingi(p, v, u, sole, dx, dy, chiaro, &pieno, margine, largo, alto);
}

// Le mani di chi sta in piedi all'arma: le braccia nascono dalle sue spalle, le prese le dà chi disegna l'arma. Qui il corpo sta dentro la scena, e la profondità decide
void CorpoInCabina::disegna(Pittore& p, const Velivolo& v, const Pilota& u, int posto, const std::array<Presa, 2>& dove, double preme) {
    pezzi_.clear(), tacche_.clear();
    pezzi_.reserve(64);
    if (!u.presente) return;
    for (int l = 0; l < 2; ++l) mano(l, dove[S(l)], dove[S(l)].pollice ? preme : 0.0);
    ferite_di(v, u, posto);
    const int dx = static_cast<int>(std::lround(p.occhio().cx)) - CX, dy = static_cast<int>(std::lround(p.occhio().cy)) - CY;      // chi si china guarda con lo sguardo spostato
    stendi(dx, dy);
    dipingi(p, v, u, p.occhio().q.inversa(p.sole()), dx, dy, p.diretta, nullptr, 0, 0, 0);
}

void CorpoInCabina::ferite_di(const Velivolo&, const Pilota& u, int) {
    if (ferite_viste == 0) return;
    int n = 0;
    double grembo = 0;
    for (const auto& m : macchie_di(u)) {        // dove il corpo è stato colpito il panno è bucato, e attorno si allarga la macchia
        // il punto lungo l'arto è quello vero; attorno si tiene dalla parte che chi guarda può vedere
        const double g = 0.05 + 0.13 * trama(m.giro * 3 + n, m.t * 7, 353), r = std::clamp(m.r, 0.008, 0.075);
        const int l = m.lato < 0 ? 1 : 0;
        const bool foro = ++n < 9;
        switch (m.membro) {
            case Membro::braccio: tacche_.push_back({l, 0.02 + 0.26 * m.t, g, r, foro}); break;
            case Membro::avambraccio: tacche_.push_back({l, 0.30 + 0.20 * m.t, g, r, foro}); break;
            case Membro::mano: tacche_.push_back({2 + l, 0.030 + 0.03 * m.t, g, std::min(0.05, r), foro}); break;
            case Membro::coscia: tacche_.push_back({4 + l, 0.10 + 0.30 * m.t, g, r, foro}); break;
            case Membro::gamba: tacche_.push_back({6 + l, 0.05 + 0.18 * m.t, g, std::min(r, 0.045), foro}); break;
            case Membro::testa: case Membro::collo: case Membro::torace: case Membro::addome: grembo += r; break;
            default: break;
        }
    }
    if (grembo > 0.06)                           // dal viso e dal petto cola in grembo
        for (int l = 0; l < 2; ++l) tacche_.push_back({4 + l, 0.10 + 0.04 * l, l ? 0.20 : 0.05, std::min(0.10, 0.5 * grembo), false});
}

void CorpoInCabina::dipingi(Pittore& p, const Velivolo& v, const Pilota& u, V3 sole, int dx, int dy, double chiaro, const std::vector<std::uint8_t>* pieno, int margine, int largo, int alto) {
    // --- la luce: il cielo dall'alto, il sole se arriva dentro, e il buio in fondo alla carlinga
    const V3 base{-0.60, 0.42, 0.68}, L = unita(base * 0.75 + (sole.z > 0 ? sole : V3{}) * (0.9 * chiaro)), mezzo = unita(L + V3{-0.86, 0, 0.5});
    const double unto = std::clamp(v.sporco.viso, 0.0, 1.0), guanto = std::clamp(v.sporco.guanto + 0.6 * v.sporco.viso, 0.0, 1.0), arso = std::clamp(u.ustioni * 1.6, 0.0, 0.9), chiave = 0.44 + 0.22 * chiaro;
    Tela& t = p.tela();
    chiuso_.resize(S(W * H / 4));
    static constexpr double GIRO[8][2]{{1, 0}, {0.71, 0.71}, {0, 1}, {-0.71, 0.71}, {-1, 0}, {-0.71, -0.71}, {0, -1}, {0.71, -0.71}};
    a_fette(H / 2, 14, [&](int da, int a_) {
        for (int y = da; y < a_; ++y)
            for (int x = 0; x < W / 2; ++x) {
                const float iz = std::max({iz_[S(2 * y * W + 2 * x)], iz_[S(2 * y * W + 2 * x + 1)], iz_[S((2 * y + 1) * W + 2 * x)], iz_[S((2 * y + 1) * W + 2 * x + 1)]});
                float& c = chiuso_[S(y * W / 2 + x)];
                c = 0;
                if (iz <= 0) continue;
                const double z = 1 / static_cast<double>(iz), passo = std::clamp(0.013 * FOCALE / z, 3.0, 22.0);
                for (const auto& k : GIRO) {
                    const int X = 2 * x + static_cast<int>(std::lround(k[0] * passo)), Y = 2 * y + static_cast<int>(std::lround(k[1] * passo));
                    if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                    const float o = iz_[S(Y * W + X)];
                    if (o <= iz) continue;
                    const double d = z - 1 / static_cast<double>(o);
                    c += static_cast<float>(std::clamp((d - 0.003) / 0.016, 0.0, 1.0) * (1 - std::clamp((d - 0.07) / 0.12, 0.0, 1.0)));
                }
            }
    });
    a_fette(H, 20, [&](int da, int a_) {
        for (int y = da; y < a_; ++y)
            for (int x = 0; x < W; ++x) {
                const std::size_t i = S(y * W + x);
                const float iz = iz_[i];
                if (iz <= 0) {         // l'ombra che il corpo getta su ciò che gli sta sotto
                    if (!pieno) continue;
                    const int X = volto_ != 0 ? x : x - dx + margine, Y = volto_ != 0 ? y : y - dy;
                    if (X < 0 || X >= largo || Y < 0 || Y >= alto || !(*pieno)[S(Y * largo + X)]) continue;
                    double o = 0;
                    for (int k = 1; k <= 3; ++k)
                        if (x - 5 * k >= 0 && y - 7 * k >= 0 && iz_[S((y - 7 * k) * W + x - 5 * k)] > 0) o += 0.42;
                    if (o > 0) t.riga(y)[x] = p.scuro(t.riga(y)[x], (o > retino(x, y) ? 1 : 0) + (o > 0.5 + retino(x, y) ? 1 : 0));
                    continue;
                }
                if (!pieno && static_cast<double>(p.prof(x, y)) * static_cast<double>(iz) < 1) continue;   // qualcosa gli sta davanti
                const Tri& tr = tri_[S(chi_[i])];
                const Pezzo& q = pezzi_[S(tr.pezzo)];
                const Punto &A = punti_[S(tr.a)], &B = punti_[S(tr.b)], &C = punti_[S(tr.c)];
                const double b = static_cast<double>(bb_[i]), c = static_cast<double>(cc_[i]), z = 1 / static_cast<double>(iz);
                V3 n = unita({A.nx + (B.nx - A.nx) * b + (C.nx - A.nx) * c, A.ny + (B.ny - A.ny) * b + (C.ny - A.ny) * c, A.nz + (B.nz - A.nz) * b + (C.nz - A.nz) * c});
                const double uu = A.u + (B.u - A.u) * b + (C.u - A.u) * c, h = A.h + (B.h - A.h) * b + (C.h - A.h) * c;
                double g = A.g + std::remainder(B.g - A.g, 1.0) * b + std::remainder(C.g - A.g, 1.0) * c;
                g -= std::floor(g);
                const V3 P{z, (CX + dx - x) * z / FOCALE, (CY + dy - y) * z / FOCALE}, occhio = unita(-P);
                const bool interno = punto(n, occhio) < -0.05;
                if (interno) n = -n;
                const double mm = z / FOCALE, gg_ = std::remainder(g, 1.0) * q.giro;   // quanto misura un pixel; distanza dalla linea di mezzo, in metri
                Rampa r = CUOIO;
                double alb = 0, lucido = 0.25, stretto = 0.0, tondo = 1.0, scuro_ = 1.0;
                std::uint8_t filo = 0;
                auto cucitura = [&](double d, double lungo_, double passo) {   // un solco, e il filo a tratti
                    if (std::abs(d) < std::max(0.0008, 0.55 * mm)) {
                        const double f = lungo_ / passo;
                        if (f - std::floor(f) < 0.58) filo = 1;
                        alb -= 0.16;
                    } else if (std::abs(d) < 0.0030) alb -= 0.07;
                };
                const double grano = grana(static_cast<int>(uu * 760), static_cast<int>(g * q.giro * 760), 7u + static_cast<std::uint32_t>(q.arto)) - 0.5;
                const double nube = A.nube + (B.nube - A.nube) * b + (C.nube - A.nube) * c;
                switch (q.roba) {
                    case Roba::pelle: {
                        r = austriaca_ ? NERO : CUOIO, alb = (austriaca_ ? 0.06 : -0.10) + 0.13 * nube + 0.05 * grano + 34 * std::max(0.0, h) + 62 * std::min(0.0, h), lucido = 0.24, stretto = austriaca_ ? 0.26 : 0.16;
                        if (std::abs(std::abs(g - 0.5) - 0.27) * q.giro < 0.012) cucitura((std::abs(g - 0.5) - 0.27) * q.giro - 0.003, uu, 0.0052);
                        if (austriaca_ && std::abs(uu - 0.434) < 0.011) {            // il cinturino al polso, col bottone
                            alb += 0.10 - 5 * std::abs(uu - 0.434);
                            if (std::abs(std::abs(uu - 0.434) - 0.0095) < 0.6 * mm) alb -= 0.30;
                            if (const double d = std::hypot(uu - 0.434, gg_ - 0.022); d < 0.0062) r = NERO, alb = 0.30 - 40 * d, stretto = 0.5;
                        }
                        break;
                    }
                    case Roba::guanto: {
                        r = austriaca_ ? CUOIO : NERO, alb = (austriaca_ ? 0.10 : 0.12) + 0.10 * nube + 0.05 * grano + 40 * std::min(0.0, h) + 22 * std::max(0.0, h), lucido = 0.24, stretto = 0.20;
                        if (q.pieghe) {
                            if (uu > 0.018 && uu < 0.076)
                                for (double k : {-0.0135, 0.0, 0.0135})                       // le tre nervature cucite sul dorso
                                    if (const double d = gg_ - k * (1 - 5 * (uu - 0.018)); std::abs(d) < 0.0016) alb += d < 0 ? 0.13 : -0.17;
                            const double orlo = q.st.size() > 8 ? (austriaca_ ? 0.176 : 0.208) : 1;
                            if (uu > orlo - 0.022) cucitura(uu - (orlo - 0.007), g * q.giro * 1.6, 0.0050);
                            if (std::abs(uu - 0.108) < 0.0012) alb -= 0.20;                   // dove la manopola è attaccata al guanto
                            if (uu > 0.108 && std::abs(std::abs(g - 0.5) - 0.24) * q.giro < 0.004) cucitura((std::abs(g - 0.5) - 0.24) * q.giro, uu, 0.0050);
                        } else if (std::abs(std::abs(g - 0.5) - 0.24) * q.giro < 0.0011) alb -= 0.17;   // la striscia di pelle fra dito e dito
                        break;
                    }
                    case Roba::panno: {
                        r = austriaca_ ? GRIGIOAZZURRO : inglese_ ? OCRA : GRIGIOVERDE;
                        const int tu = static_cast<int>(uu * 520), tg = static_cast<int>(g * q.giro * 520);
                        alb = (inglese_ ? -0.26 : -0.14) + 0.08 * nube + ((tu + tg) & 1 ? 0.025 : -0.025) + 0.05 * grano + 24 * std::max(0.0, h) + 46 * std::min(0.0, h), lucido = 0.03;
                        if (std::abs(std::abs(g - 0.5) - 0.25) * q.giro < 0.0035) cucitura((std::abs(g - 0.5) - 0.25) * q.giro, uu, 0.0075);
                        const double toppa = std::max(std::abs(uu - 0.375) / 0.105, std::abs(gg_) / 0.085);   // il rinforzo al ginocchio, cucito a doppio
                        if (toppa < 1) alb -= 0.05;
                        if (std::abs(toppa - 1) < 0.016 || std::abs(toppa - 0.95) < 0.014) {
                            const double f = (uu + g * q.giro) / 0.0065;
                            if (f - std::floor(f) < 0.55) alb += 0.13; else alb -= 0.10;
                        }
                        alb -= 0.13 * std::max(0.0, trama(uu * 16, g * 12, 317) - 0.55) * 2;   // unto e terra vecchi
                        break;
                    }
                    case Roba::gambale: {
                        r = CUOIO, alb = -0.26 + 0.12 * nube + 0.05 * grano, lucido = 0.26, stretto = 0.38;
                        if (std::abs(uu - 0.006) < 0.004) alb += 0.10;
                        for (double k : {0.035, 0.215})                                       // i due cinturini, e la loro fibbia
                            if (std::abs(uu - k) < 0.0085) {
                                alb += 0.13 - 12 * std::abs(uu - k);
                                if (std::abs(gg_ - 0.030) < 0.009 && (std::abs(std::abs(gg_ - 0.030) - 0.0075) < 0.0018 || std::abs(std::abs(uu - k) - 0.0070) < 0.0018)) r = METALLO, alb = 0.05, stretto = 0.7;
                            } else if (std::abs(uu - k) < 0.0108) alb -= 0.22;
                        if (std::abs(gg_ + 0.055) < 0.0013) alb -= 0.22;                      // dove si chiude, lungo la gamba
                        break;
                    }
                    case Roba::fascia: {
                        r = GRIGIOAZZURRO;
                        const double giro = (uu + 0.036 * g) / 0.036, f = giro - std::floor(giro);
                        alb = -0.22 + 0.06 * nube + 0.05 * grano + (static_cast<int>(g * q.giro * 620) & 1 ? 0.03 : -0.03) + (f < 0.06 ? 0.16 : f > 0.88 ? -0.24 : 0.0), lucido = 0.02;
                        break;
                    }
                    case Roba::stivale: {
                        r = austriaca_ ? CUOIO : NERO, alb = (austriaca_ ? -0.24 : 0.06) + 0.10 * nube + 0.05 * grano, lucido = 0.22, stretto = 0.32;
                        const double sotto = std::abs(g - 0.5);
                        if (sotto < 0.145) r = LEGNO, alb = -0.34 + 0.06 * grano, lucido = 0.05, stretto = 0;                     // la suola
                        else if (sotto < 0.165) alb -= 0.24;
                        if (uu > 0.060 && uu < 0.158 && std::abs(gg_) < 0.016) {               // allacciatura: linguetta, occhielli, stringhe incrociate
                            alb -= 0.08;
                            const double f = (uu - 0.060) / 0.0165, k = f - std::floor(f), d = std::abs(gg_) / 0.012;
                            if (std::abs(k - 0.5 * d - 0.15) < 0.14 && d < 1) alb = 0.34, stretto = 0;
                            else if (std::hypot((k - 0.65) * 0.0165, std::abs(gg_) - 0.0125) < 0.0018) r = OCRA, alb = 0.20;
                        } else if (uu > 0.052 && uu < 0.165 && std::abs(std::abs(gg_) - 0.018) < 0.0012) alb -= 0.18;
                        if (std::abs(uu - 0.212) < 0.0012 || std::abs(uu - 0.217) < 0.0008) alb -= 0.16;                          // la mascherina in punta
                        if (std::abs(uu - 0.184) < 0.0085 && sotto > 0.165) r = CUOIO, alb = (austriaca_ ? 0.16 : 0.10) - 14 * std::abs(uu - 0.184), stretto = 0.15;   // il cinghietto che tiene il piede alla barra
                        break;
                    }
                    case Roba::impugnatura: {
                        if ((austriaca_ || accanto_ > 0) && q.st.size() > 8) {                                   // spago impeciato
                            const double f = (uu + 0.0045 * g) / 0.0045;
                            r = OCRA, alb = -0.10 + (f - std::floor(f) < 0.35 ? -0.20 : 0.07) + 0.06 * grano - 0.14 * std::max(0.0, nube), lucido = 0.10;
                        } else r = LEGNO, alb = -0.02 + 0.20 * (trama(uu * 12, g * 9, 321) - 0.5) + 0.04 * grano, lucido = 0.22, stretto = 0.35;
                        break;
                    }
                    case Roba::ferro: r = METALLO, alb = -0.12 + 0.12 * nube, lucido = 0.35, stretto = 0.6; break;
                    case Roba::ottone: r = OCRA, alb = -0.02 + 0.10 * nube, lucido = 0.35, stretto = 0.7; break;
                    case Roba::pomello: r = NERO, alb = 0.10, lucido = 0.25, stretto = 0.7; break;
                    case Roba::scarico: r = METALLO, alb = -0.16 + 0.22 * nube, lucido = 0.22, stretto = 0.25; if (nube > 0.10) r = TERRA, alb = -0.10 + 0.4 * (nube - 0.10); break;
                    case Roba::soffietto: r = OCRA, alb = -0.12 + 60 * h + 0.12 * nube, lucido = 0.30, stretto = 0.4; break;
                }
                // --- che cosa gli è capitato addosso
                const bool membro = q.arto % 20 < 8;
                if (arso > 0.02 && q.arto < 8 && trama(uu * 13 + q.arto, g * 6 + 3, 331) < arso) r = NERO, alb = -0.06 + 0.10 * grano, lucido = 0.03, stretto = 0, filo = 0;
                if (membro) {
                    const double quanto = q.roba == Roba::guanto ? guanto : unto * std::clamp(1.2 - 0.9 * std::abs(gg_) / 0.12, 0.2, 1.0);
                    if (quanto > 0.02) {
                        const double s_ = trama(uu * 24 + q.arto * 9, g * q.giro * 24, 333) * 0.65 + trama(uu * 70, g * q.giro * 70, 337) * 0.35, k = liscio(0.0, 0.10, quanto * 0.85 - s_ + 0.06);
                        alb -= 0.15 * k, lucido += 0.12 * k, stretto += 0.75 * k;
                    }
                    for (const Tacca& w : tacche_) {
                        if (w.arto != q.arto || (q.arto % 20 >= 2 && q.arto % 20 < 4 && !q.pieghe)) continue;
                        // la macchia cola lungo l'arto, sfrangiata; il panno intriso è quasi nero, il rosso si indovina
                        const double du = uu - w.u, dg = std::remainder(g - w.g, 1.0) * q.giro, d = std::hypot(du * (du > 0 ? 0.50 : 1.15), dg), bordo = w.r * (0.25 + 1.45 * trama(uu * 26 + w.u * 90, g * q.giro * 34, 341));
                        if (w.foro && d < 0.0036) r = NERO, alb = -0.40, lucido = stretto = 0, tondo = 0.3;
                        else if (w.foro && d < 0.0068 && trama(uu * 190, g * q.giro * 190, 343) > 0.50) r = q.roba == Roba::panno ? TELA : CUOIO, alb = -0.02;   // qualche brandello di fodera
                        else if (d < bordo) {
                            scuro_ = 0.5, filo = 0, lucido = 0, stretto = 0.12, alb = -0.06 + 0.05 * grano;
                            if (retino(x, y) < 0.42 + 0.25 * trama(uu * 60, g * q.giro * 60, 347)) r = ROSSO;
                        }
                        else if (d < bordo * 1.3) alb -= 0.16;
                    }
                }
                // --- quanta luce arriva: chi sta attorno e più vicino la toglie
                const double chiuso = static_cast<double>(chiuso_[S((y / 2) * W / 2 + x / 2)]);
                double orlo = 0;
                for (int k = 0; k < 4; ++k) {
                    const int X = x + (k == 0) - (k == 1), Y = y + (k == 2) - (k == 3);
                    if (X < 0 || Y < 0 || X >= W || Y >= H) continue;
                    const float o = iz_[S(Y * W + X)];
                    if (o <= 0) orlo = std::max(orlo, 0.24);
                    else if (o < iz && 1 / static_cast<double>(o) - z > 0.007) orlo = std::max(orlo, 0.17);
                }
                const double fondo = misto(1.0, 0.60, liscio(-0.30, -0.78, P.z)), nl = punto(n, L);
                double l = (0.13 + 0.16 * (0.5 + 0.5 * n.z) + chiave * std::max(0.0, nl)) * tondo * (1 - 0.085 * chiuso) * fondo;
                const double sp = std::max(0.0, punto(n, mezzo)), sp4 = sp * sp * sp * sp, sp16 = sp4 * sp4 * sp4 * sp4;
                l += alb * (0.35 + 0.95 * l) + (lucido * 0.45 * sp4 * sp4 + stretto * sp16 * sp16) * fondo * (1 - 0.10 * chiuso) - orlo;
                if (scuro_ < 1) l = (r.base == ROSSO.base ? 0.02 : 0.05) + 0.30 * std::min(l, 0.55);
                if (interno) l = l * 0.35 - 0.05;
                std::uint8_t col = r.in(static_cast<int>(std::floor(std::clamp(l, 0.0, 0.999) * (r.gradini - 1) + retino(x, y))));
                if (filo && !interno && orlo == 0) {
                    const Rampa f = austriaca_ && q.roba == Roba::pelle ? METALLO : TELA;
                    col = f.in(static_cast<int>(std::clamp(l + 0.34, 0.0, 0.9) * (f.gradini - 1)));
                }
                t.riga(y)[x] = col;
                if (!pieno) p.davanti(x, y, 1 / iz);
            }
    });
    davanti_.clear();
    if (v.sporco.pulisce > 0 || (passa_[0] < 1 && (da_[0].dove == 4 || ora_[0].dove == 4)))
        for (std::int32_t i = 0; i < W * H; ++i)
            if (iz_[S(i)] > 0)
                if (const int arto = pezzi_[S(tri_[S(chi_[S(i)])].pezzo)].arto; arto == 0 || arto == 2) davanti_.emplace_back(i, t.riga(i / W)[i % W]);
}

CorpoInCabina::Macchia CorpoInCabina::macchia(int arto) const {
    Macchia m;
    for (int i = 0; i < W * H && !iz_.empty(); ++i)
        if (iz_[S(i)] > 0 && pezzi_[S(tri_[S(chi_[S(i)])].pezzo)].arto == arto) ++m.pixel, m.x += i % W, m.y += i / W;
    if (m.pixel) m.x /= m.pixel, m.y /= m.pixel;
    return m;
}

double CorpoInCabina::stacco(int lato) const {   // dal polso della manica al dorso del guanto; dal guanto alla radice di ogni dito
    const Pezzo *manica = nullptr, *dorso = nullptr;
    double peggio = 0;
    for (const auto& q : pezzi_) {
        if (q.arto == lato) manica = &q;
        if (q.arto != 2 + lato) continue;
        if (q.pieghe) dorso = &q;
        else if (dorso) {
            double d = 1e9;
            for (const auto& a : dorso->st) d = std::min(d, norma(a.c - q.st.front().c) - a.a - q.st.front().a);
            peggio = std::max(peggio, d);
        }
    }
    if (!manica || !dorso) return 1e9;
    double d = 1e9;
    for (const auto& a : dorso->st) d = std::min(d, norma(a.c - manica->st.back().c));
    return std::max(peggio, d);
}

void CorpoInCabina::rimetti(Tela& t) const {
    for (const auto& [i, c] : davanti_) t.riga(i / W)[i % W] = c;
}

}  // namespace kots
