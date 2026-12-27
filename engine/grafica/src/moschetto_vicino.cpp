// Il moschetto visto da chi ci mira sopra. Origine nell'occhio, x lungo la canna: la linea di mira è l'asse x.
// Carcano da cavalleria 91, 92 cm, sei colpi, baionetta ripiegata sotto la canna; Mannlicher 95 corto, un metro, cinque colpi, otturatore che si tira diritto [F]. Quote e finiture: stima [S].
#include <algorithm>

#include "grafica/arma_vicina.hpp"
#include "officina.hpp"
#include "raster.hpp"

namespace kots {

using namespace officina;

namespace {
constexpr double CULATTA = -0.034;     // m: l'asse della canna sotto la linea di mira
}

void PostoDietro::costruisci_moschetto() {
    Officina o{fucile_};
    const bool it = revelli_;
    const V3 X{1, 0, 0}, Z{0, 0, 1};
    const double bocca = it ? 0.780 : 0.860, fusto = it ? 0.555 : 0.700, fondo = 0.170;
    // --- il legno: impugnatura, cassa, fusto. Sezione a uovo, spianata sopra dove posa la canna
    struct Taglio { double x, z, alto, largo; };
    const Taglio T[]{{-0.165, -0.142, 0.0600, 0.0205}, {-0.155, -0.141, 0.0615, 0.0215}, {-0.030, -0.119, 0.0470, 0.0208}, {0.085, -0.094, 0.0290, 0.0185}, {0.130, -0.088, 0.0245, 0.0175}, {fondo + 0.01, -0.078, 0.0215, 0.0178}, {0.225, -0.068, 0.0230, 0.0215}, {0.300, -0.064, 0.0240, 0.0235}, {0.420, -0.060, 0.0225, 0.0225}, {fusto - 0.04, -0.056, 0.0190, 0.0190}, {fusto, -0.055, 0.0175, 0.0175}};
    constexpr int N = static_cast<int>(std::size(T)) - 1;
    auto taglio = [&](double s) {
        const double q = s * N;
        const int i = std::min(N - 1, static_cast<int>(q));
        const double f = passo(q - i, 0, 1);
        return Taglio{misto(T[i].x, T[i + 1].x, q - i), misto(T[i].z, T[i + 1].z, f), misto(T[i].alto, T[i + 1].alto, f), misto(T[i].largo, T[i + 1].largo, f)};
    };
    fucile_.griglia(0, Mat::arma, 28, 54, [&](double u, double s) {
        const Taglio t = taglio(s);
        const double g = 2 * PI * u, c = std::cos(g), n = std::sin(g);
        const double piatto = t.x > 0.21 ? 0.80 : 1.0;
        return V3{t.x, t.largo * std::copysign(std::pow(std::abs(c), 0.85), c), t.z + t.alto * (n > 0 ? std::min(n, piatto) : n)};
    }, true), o.fine(Ferro::calcio);
    o.tornito(Ferro::brunito, {fusto - 0.002, 0, -0.053}, X, {{0, 0.0205}, {0.010, 0.0200}, {0.013, 0.0150}}, 20);             // il puntale
    o.tornito(Ferro::brunito, {fusto - (it ? 0.075 : 0.120), 0, -0.053}, X, {{0, 0.0232}, {0.013, 0.0228}}, 24);               // la fascetta
    // --- culatta e canna
    o.tornito(Ferro::brunito, {0.268, 0, CULATTA}, X, {{0, 0.0135}, {0.004, 0.0152}, {0.030, 0.0152}}, 24, false);                  // il ponte di dietro
    for (int l : {1, -1}) o.blocco(Ferro::brunito, {0.335, l * 0.0125, CULATTA - 0.008}, {0.040, 0.0030, 0.0070}, 0.0012);         // la finestra del caricatore resta aperta sopra
    o.tornito(Ferro::brunito, {0.372, 0, CULATTA}, X, {{0, 0.0135}, {0.003, 0.0158}, {0.052, 0.0158}, {0.060, 0.0140}, {0.075, 0.0130}}, 26);
    o.tornito(Ferro::brunito, {0.440, 0, CULATTA}, X, {{0, 0.0132}, {0.080, 0.0112}, {bocca - 0.440 - 0.004, 0.0082}, {bocca - 0.440, 0.0070}}, 22);
    o.tornito(Ferro::nero, {bocca - 0.0005, 0, CULATTA}, X, {{0, 0.0001}, {0.0008, 0.0036}}, 12, false);
    // --- l'alzo: la foglia abbattuta, e la tacca
    o.blocco(Ferro::brunito, {0.485, 0, CULATTA + 0.0165}, {0.034, 0.0075, 0.0045}, 0.0012);
    o.blocco(Ferro::filo, {0.492, 0, CULATTA + 0.0222}, {0.026, 0.0058, 0.0012}, 0.0004);
    for (int l : {1, -1}) o.blocco(Ferro::brunito, {0.4600, l * 0.0046, -0.0062}, {0.0016, 0.0031, 0.0062}, 0.0005);
    o.blocco(Ferro::brunito, {0.4600, 0, -0.0094}, {0.0016, 0.0077, 0.0030}, 0.0005);
    // --- il mirino, un dente stretto sul suo zoccolo
    o.blocco(Ferro::brunito, {bocca - 0.016, 0, -0.0225}, {0.0090, 0.0040, 0.0038}, 0.0010);
    o.blocco(Ferro::filo, {bocca - 0.016, 0, -0.0098}, {0.0045, 0.0011, 0.0098}, 0.0003);
    // --- sotto: il serbatoio che sporge, il ponticello, il grilletto
    o.blocco(Ferro::brunito, {0.335, 0, -0.113}, {0.036, 0.0110, 0.0300}, 0.0025);
    o.toro(Ferro::brunito, {0.255, 0, -0.100}, X, Z, 0.0240, 0.0028, 20, PI, PI);
    if (it) o.blocco(Ferro::acciaio, {0.665, 0, -0.0560}, {0.105, 0.0032, 0.0060}, 0.0014);          // la baionetta ripiegata
    // --- l'otturatore: cilindro, cane, manubrio
    o.chi = otturatore;
    o.tornito(Ferro::acciaio, {0.212, 0, CULATTA}, X, {{0, 0.0088}, {0.150, 0.0088}}, 20);
    o.tornito(Ferro::acciaio, {0.190, 0, CULATTA}, X, {{0, 0.0070}, {0.003, 0.0108}, {0.013, 0.0108}, {0.016, 0.0080}, {0.026, 0.0080}}, 20);
    if (!it) o.blocco(Ferro::acciaio, {0.262, 0, CULATTA + 0.0070}, {0.030, 0.0095, 0.0045}, 0.0012);           // la culatta mobile del Mannlicher
    o.chi = manovella;
    const V3 m0{it ? 0.262 : 0.236, -0.008, CULATTA}, m1 = m0 + (it ? V3{-0.004, -0.0380, -0.0180} : V3{0, -0.0420, 0});
    o.tornito(Ferro::acciaio, m0, m1 - m0, {{0, 0.0055}, {norma(m1 - m0), 0.0044}}, 14);
    o.tornito(Ferro::acciaio, m1 - unita(m1 - m0) * 0.002, m1 - m0, {{0, 0.0045}, {0.003, 0.0085}, {0.009, 0.0102}, {0.015, 0.0085}, {0.019, 0.0040}}, 18);
    o.chi = grilletto;
    o.blocco(Ferro::acciaio, {0.254, 0, -0.103}, {0.0025, 0.0030, 0.0120}, 0.0010);
    // --- il caricatore: la lama di lamiera con le cartucce, si vede solo mentre lo infila
    o.chi = scatola;
    const int n = it ? 6 : 5;
    for (int i = 0; i < n; ++i) {
        const V3 c{0.300, 0, CULATTA - 0.004 - 0.0105 * i};
        o.tornito(Ferro::ottone, c, X, {{0, 0.0058}, {0.002, 0.0058}, {0.003, 0.0052}, {0.042, 0.0050}, {0.049, 0.0036}, {0.053, 0.0035}}, 10);
        o.tornito(Ferro::rame, c + X * 0.053, X, {{0, 0.0034}, {0.014, 0.0032}, {0.022, 0.0012}}, 8, false);
    }
    o.blocco(Ferro::acciaio, {0.3010, 0, CULATTA - 0.004 - 0.0105 * 0.5 * (n - 1)}, {0.0050, 0.0068, 0.0060 + 0.0053 * (n - 1)}, 0.0006);
    o.chi = ferma;
}

void PostoDietro::disegna_moschetto(Pittore& p, const Velivolo& v, const Moschetto& f, double dt) {
    const auto& u = v.uomo(f.posto);
    const bool it = revelli_, sveglio = u.presente && u.vivo && u.coscienza > 0.25;
    const V3 X{1, 0, 0};
    const double k = liscio(0.0, 1.0, f.presa), c = f.attesa > 0 ? 1 - f.attesa / Moschetto::CICLO : 1.0, r = f.mani > 0 ? 1 - f.mani / Moschetto::RICARICA : 1.0, rinc = c < 1 ? std::exp(-20 * c) * (1 - std::exp(-160 * c - 0.3)) : 0.0;
    // --- l'otturatore: su il manubrio, indietro, avanti, giù. Il Mannlicher si tira diritto
    double indietro = 0, alzato = 0;
    int mano_a = 0;                    // 0 all'impugnatura, 1 al manubrio, 2 giù nella giberna, 3 col caricatore sopra l'arma
    if (f.mani > 0) {
        alzato = passo(r, 0.10, 0.14) * (1 - passo(r, 0.88, 0.92)), indietro = passo(r, 0.13, 0.20) * (1 - passo(r, 0.80, 0.88));
        mano_a = r < 0.21 ? 1 : r < 0.42 ? 2 : r < 0.70 ? 3 : r < 0.94 ? 1 : 0;
    } else if (c < 1) {
        alzato = passo(c, 0.28, 0.35) * (1 - passo(c, 0.68, 0.74)), indietro = passo(c, 0.34, 0.48) * (1 - passo(c, 0.54, 0.68));
        mano_a = c > 0.13 && c < 0.78 ? 1 : 0;
    }
    const double tira = 0.085 * indietro, gira = it ? 1.30 * alzato : 0.0;
    const V3 perno{0, 0, CULATTA};
    const Quat qg = Quat::asse(X, -gira);                    // il manubrio sta a destra: per alzarlo gira così
    const V3 pomo = perno + qg.ruota((it ? V3{0.257, -0.056, -0.022} : V3{0.236, -0.062, 0})) - X * tira;
    // --- le mani, negli assi dell'arma
    std::array<Presa, 2> dove;
    dove[0] = {{it ? 0.470 : 0.500, 0.004, -0.066}, {1, 0.10, 0.02}, {0.10, -0.55, 0.85}, 0.0215, 0.92, 0, 0};             // la sinistra sostiene il fusto da sotto
    dove[1] = {{0.196, 0, -0.080}, {1, 0, 0.18}, {0.35, 0.85, 0.10}, 0.0190, 1.0, 1, 0};
    if (mano_a == 1) dove[1] = {pomo + V3{-0.004, -0.004, 0}, {0.15, 1, 0.1}, {0.9, 0.1, 0.35}, 0.0105, 0.85, 0, 2};
    if (mano_a == 2) dove[1] = {{0.16, -0.20, -0.36}, {0.2, 1, 0.2}, {0.9, 0.2, 0.1}, 0.020, 0.5, 0, 3};
    const double preso = passo(r, 0.46, 0.58), spinge = passo(r, 0.60, 0.66);
    const V3 clip = V3{0.02, -0.02, 0.10} * (1 - spinge);
    if (mano_a == 3) dove[1] = {V3{0.330, -0.030, -0.028} + clip + V3{0, -0.05, -0.22} * (1 - preso), {0.35, 0.35, 1}, {0.75, 0.65, -0.35}, 0.009, 1.0, 0, 3};
    if (!sveglio) for (int l = 0; l < 2; ++l) dove[S(l)] = {{0.30, l == 0 ? 0.17 : -0.17, -0.42}, {0.25, l == 0 ? -1.0 : 1.0, 0.10}, {1, 0, -0.15}, 0.020, 0.30, 0, 1};
    for (int l = 0; l < 2; ++l) {
        Presa &a = ora_[S(l)], &g = dove[S(l)];
        const double e = 1 - std::exp(-dt * (g.dove == 2 ? 26 : 16)), lontana = norma(g.p - a.p);
        const V3 p1 = a.p + (g.p - a.p) * e, s1 = unita(unita(a.asse) + (unita(g.asse) - unita(a.asse)) * e + V3{1e-3, 0, 0}), v1 = unita(unita(a.avanti) + (unita(g.avanti) - unita(a.avanti)) * e + V3{0, 1e-3, 0});
        const double r1 = misto(a.r, g.r, e), c1 = g.chiusa * (1 - 0.35 * std::clamp((lontana - 0.015) / 0.10, 0.0, 1.0));
        a = g, a.p = p1, a.asse = s1, a.avanti = v1, a.r = r1, a.chiusa = c1;
    }
    const bool clip_c_e = f.mani > 0 && r > 0.42 && r < 0.90;
    const V3 dove_clip = r < 0.60 ? ora_[1].p - V3{0.330, -0.030, -0.028} : clip;
    // --- posa: finché sale alla spalla sta di sbieco, più in basso
    static thread_local std::vector<Vertice> pos;
    static thread_local std::vector<Triangolo> t;
    static thread_local std::vector<char> fatto;
    pos = fucile_.v, t.clear(), fatto.assign(pos.size(), 0);
    const double preme = !f.coperta && (f.posto == 2 ? v.comandi.fuoco_poppa : v.comandi.fuoco_dietro) && f.pronto() ? 1.0 : c < 0.10 ? 1.0 : 0.0;
    for (const auto& x : fucile_.t) {
        if (x.chi == scatola && !clip_c_e) continue;
        t.push_back(x);
        if (x.chi == ferma) continue;
        for (int i : x.v) {
            if (fatto[S(i)]) continue;
            fatto[S(i)] = 1;
            Vertice& a = pos[S(i)];
            if (x.chi == manovella) a.p = perno + qg.ruota(a.p - perno) - X * tira, a.n = qg.ruota(a.n);
            else if (x.chi == otturatore) a.p.x -= tira;
            else if (x.chi == grilletto) a.p.x -= 0.005 * preme;
            else if (x.chi == scatola) a.p += dove_clip;
        }
    }
    const Quat alza = Quat::asse({0, 0, 1}, f.giro) * Quat::asse({0, 1, 0}, -f.alzo) * Quat::asse({0, 0, 1}, 0.45 * (1 - k)) * Quat::asse({0, 1, 0}, -0.55 * (1 - k)) * Quat::asse({0, 1, 0}, -0.018 * rinc);
    const Occhio& h = p.occhio();
    const V3 base = v.in_mondo(f.occhio());
    // l'arma sta dove la tiene la spalla; mentre si lavora d'otturatore il muso cala un dito
    const double lavora = std::max(indietro, f.mani > 0 ? passo(r, 0.02, 0.10) * (1 - passo(r, 0.92, 1.0)) : 0.0);
    const Telaio te{v.q * alza * Quat::asse({0, 1, 0}, 0.020 * lavora), base + (v.q * alza).ruota(V3{-0.035 * rinc, -0.24 * (1 - k), -0.30 * (1 - k) - 0.012 * lavora}), {}};
    p.ferro_vicino(te, 1.0, fucile_.v, pos, t, {it, 0, 0, true});
    if (!u.presente) return;
    std::array<Presa, 2> viste = ora_;
    for (auto& g : viste) g.p = h.q.inversa(te.mondo(g.p) - h.pos), g.asse = h.q.inversa(te.q.ruota(g.asse)), g.avanti = h.q.inversa(te.q.ruota(g.avanti));
    corpo_.disegna(p, v, u, f.posto, viste, preme);
}

}  // namespace kots
