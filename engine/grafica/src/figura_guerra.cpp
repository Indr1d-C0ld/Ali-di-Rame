// I bersagli di una sortita: palloni frenati, paracadute, passerelle su barche, mitragliatrici nella piazzola, bombe che cadono.
// Le forme si costruiscono negli assi di ciascuno, così le cuciture restano ferme mentre la seta si affloscia o brucia.

#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"

namespace kots {

namespace {

struct Cucitrice {                 // disegno → mondo: ogni vertice può spostarsi per conto suo
    Figura& f;
    std::int16_t chi = 0;
    std::function<V3(V3)> posa;    // dal disegno allo scarto dall'origine
    void versa(Modello& m, Stoffa st, int pezzo) {
        const int base = static_cast<int>(f.pos.size());
        for (const auto& v : m.v) {
            const V3 a = posa(v.p), b = posa(v.p + v.n * 0.02) - a;
            f.can.push_back(v), f.pos.push_back({a, norma(b) > 1e-9 ? unita(b) : V3{0, 0, 1}});
        }
        for (Triangolo t : m.t) {
            for (int& i : t.v) i += base;
            t.chi = chi, t.stoffa = static_cast<std::uint8_t>(st), t.contorno = static_cast<std::int16_t>(pezzo);
            f.t.push_back(t);
        }
        m = {};
    }
    void rete(Stoffa st, int nu, int nv, const std::function<V3(double, double)>& g, int pezzo) { Modello m; m.griglia(0, Mat::metallo, nu, nv, g), versa(m, st, pezzo); }
    void box(Stoffa st, V3 c, V3 semi, int pezzo, V3 ax = {1, 0, 0}, V3 ay = {0, 1, 0}, V3 az = {0, 0, 1}) { Modello m; m.scatola(0, Mat::metallo, c, ax, ay, az, semi), versa(m, st, pezzo); }
    void tubo(Stoffa st, V3 a, V3 b, double ra, double rb, int n, int pezzo) { Modello m; m.tubo(0, Mat::metallo, a, b, ra, rb, n), versa(m, st, pezzo); }
    void uovo(Stoffa st, V3 c, V3 semi, int nu, int nv, int pezzo) { Modello m; m.ellissoide(0, Mat::metallo, c, semi, nu, nv), versa(m, st, pezzo); }
};

// Il profilo di un pallone, da −1 (coda) a 1 (muso): il Drachen è un cilindro a capi tondi, l'Avorio-Prassone un uovo
double profilo(Pallone::Tipo t, double x) { return std::pow(std::max(0.0, 1 - std::pow(std::abs(x), t == Pallone::Tipo::drachen ? 4.2 : 2.25)), 0.5); }

void involucro(Cucitrice& c, const Pallone& p, bool fine) {
    const V3 s = p.semi();
    const bool dr = p.tipo == Pallone::Tipo::drachen;
    const int nu = fine ? 40 : 14, nv = fine ? 26 : 10;
    auto pelle = [&](double x, double g) { const double r = profilo(p.tipo, x); return V3{x * s.x, r * s.y * std::cos(g), r * s.z * std::sin(g)}; };
    auto passo = [](double w) { return -std::cos(PI * w); };                                   // fitto ai capi
    c.rete(Stoffa::seta, nu, nv, [&](double u, double w) { return pelle(passo(u) * 0.9995, 2 * PI * w); }, 1);
    if (dr) {   // il sacco timone: un lobo pieno d'aria che abbraccia la coda da sotto, e due vele ai fianchi
        c.rete(Stoffa::seta_pinna, fine ? 22 : 8, fine ? 12 : 6, [&](double u, double w) {
            const double a = -PI * 0.12 - PI * 0.76 * u, r = s.z * 0.98 + 0.55, q = 1.25 * std::pow(std::sin(PI * std::clamp(u, 0.0, 1.0)), 0.45) + 0.02, g = 2 * PI * w;
            const V3 o{-s.x * 0.70 - 1.9 * std::sin(PI * u), r * std::cos(a), r * std::sin(a)}, via{0, std::cos(a), std::sin(a)};
            return o + V3{2.9 * std::cos(g) * std::pow(std::sin(PI * std::clamp(u, 0.0, 1.0)), 0.35), 0, 0} + via * (q * std::sin(g));
        }, 2);
        for (double k : {1.0, -1.0}) c.rete(Stoffa::seta_pinna, 4, 2, [&](double u, double w) { return V3{-s.x * 0.18 - 3.6 * u - 0.7 * w, k * (s.y * 0.99 + 2.2 * w * (1 - 0.45 * u)), -0.5 - 0.25 * std::sin(PI * w)}; }, 3);
    } else {
        for (int i = 0; i < 3; ++i) {   // tre impennaggi gonfi, in croce rovesciata [F53]
            const double a = -PI / 2 + i * 2 * PI / 3;
            const V3 fuori{0, std::cos(a), std::sin(a)}, lato{0, -std::sin(a), std::cos(a)};
            c.rete(Stoffa::seta_pinna, fine ? 14 : 6, fine ? 14 : 6, [&](double u, double w) {
                const double g = -2 * PI * w, x = -s.x * (0.50 + 0.62 * u), r0 = profilo(p.tipo, std::max(-0.98, x / s.x)) * s.y * 0.90, lungo = 3.9 * std::pow(std::sin(PI * (0.08 + 0.92 * u) * 0.86), 0.6), sp = 0.95 * std::sin(PI * std::clamp(u, 0.02, 0.98));
                return V3{x, 0, 0} + fuori * (r0 + lungo * (0.5 + 0.5 * std::cos(g))) + lato * (sp * std::sin(g));
            }, 4 + i);
        }
    }
    // la fascia delle briglie, un palmo di tela doppia
    c.rete(Stoffa::seta_pinna, fine ? 28 : 8, 1, [&](double u, double w) { const double x = -0.62 + 1.30 * u, g = -0.42; const V3 q = pelle(x, g - 0.10 * w); return V3{q.x, q.y * 1.006, q.z * 1.006}; }, 8);
    c.rete(Stoffa::seta_pinna, fine ? 28 : 8, 1, [&](double u, double w) { const double x = -0.62 + 1.30 * u, g = PI + 0.42; const V3 q = pelle(x, g + 0.10 * w); return V3{q.x, q.y * 1.006, q.z * 1.006}; }, 9);
}

// La forma cambia: senza gas la pancia rientra e si piega; bruciando si accartoccia da dietro
std::function<V3(V3)> affloscia(const Pallone& p) {
    const Quat q = p.q();
    const V3 s = p.semi();
    const double vuoto = 1 - p.gas, giu = p.giu ? 1.0 : 0.0, t = p.tempo, b = p.bruciato;
    return [=](V3 l) {
        const double sotto = liscio(0.3, -1.0, l.z / s.z), w = std::sin(l.x * 0.55 + t * 0.7) * std::sin(l.y * 0.9);
        l.z += s.z * sotto * (1.15 * vuoto + 0.10) * (0.8 + 0.2 * w) * (1 - giu * 0.8);
        l.y *= 1 - 0.22 * vuoto + 0.10 * giu, l.z *= 1 - 0.10 * vuoto;
        const double a = liscio(0.0, 0.9, b * 1.3 - 0.45 * (l.x / s.x + 1) * 0.5);
        l.x += a * 0.30 * s.x * (l.x < 0 ? 1 : 0.3), l.y *= 1 - 0.45 * a, l.z = l.z * (1 - 0.35 * a) + 0.4 * a * std::sin(l.x * 1.3 + l.y);
        if (giu > 0) l.z = l.z * 0.28;
        l.z += 0.05 * std::sin(l.x * 0.8 - t * 2.1) * sotto;
        return q.ruota(l);
    };
}

Uomo osservatore_del_pallone(const Pallone& p) {
    Uomo u(p.nostro ? Divisa::artigliere_it : Divisa::artigliere_au, p.seme * 11 + 5);
    u.corpo = p.uomo, u.elmetto = false, u.zaino = false;
    const bool sta = p.uomo.vivo;
    Intento i;
    if (p.dove == Pallone::Uomo_::cesta) {
        i.bacino = p.cesta() + V3{0, 0, 0.18}, i.prua = p.prua + 0.6, i.inclina = sta ? 0.12 : 0.9;
        i.sguardo = unita(V3{std::cos(i.prua), std::sin(i.prua), -0.35});
        const V3 av{std::cos(i.prua), std::sin(i.prua), 0}, si{-av.y, av.x, 0};
        i.mano = {i.bacino + av * 0.30 + si * 0.24 + V3{0, 0, 0.32}, i.bacino + av * 0.30 - si * 0.24 + V3{0, 0, 0.32}}, i.piede = {p.cesta() + si * 0.13 + V3{0, 0, -0.62}, p.cesta() - si * 0.13 + V3{0, 0, -0.62}};
    } else if (p.dove == Pallone::Uomo_::a_terra) {
        i.bacino = p.up + V3{0, 0, sta ? 0.45 : 0.14}, i.inclina = sta ? 0.5 : 0, i.reclina = sta ? 0 : PI / 2, i.sguardo = {0.6, 0.3, 0.2};
        i.mano = {p.up + V3{0.3, 0.2, 0.3}, p.up + V3{0.3, -0.2, 0.3}}, i.piede = {p.up + V3{sta ? -0.1 : -0.7, 0.15, 0}, p.up + V3{sta ? 0.2 : -0.7, -0.15, 0}};
    } else {   // appeso all'imbracatura: le braccia alle cinghie, le gambe che ciondolano
        const double d = 0.12 * std::sin(p.ut * 1.7);
        i.bacino = p.up, i.prua = p.prua + 0.2 * std::sin(p.ut * 0.4), i.inclina = 0.05, i.sguardo = {std::cos(i.prua), std::sin(i.prua), -0.5};
        const V3 av{std::cos(i.prua), std::sin(i.prua), 0}, si{-av.y, av.x, 0};
        i.mano = {p.up + si * 0.17 + V3{0, 0, 0.85}, p.up - si * 0.17 + V3{0, 0, 0.85}}, i.piede = {p.up + av * (0.10 + d) + si * 0.10 + V3{0, 0, -0.78}, p.up + av * (0.10 - d) - si * 0.10 + V3{0, 0, -0.74}}, i.punta = {0.6, 0.6};
    }
    u.posa = componi(i, u.mis), u.tempo = p.tempo;
    return u;
}

void verricello(Cucitrice& c) {   // un carro col tamburo e il motore, le ruote bloccate [S]
    c.box(Stoffa::legno_verniciato, {0, 0, 0.92}, {2.3, 0.92, 0.09}, 1);
    for (double k : {1.0, -1.0})
        for (double x : {1.5, -1.5}) {
            c.tubo(Stoffa::legno_verniciato, {x, k * 0.98, 0.55}, {x, k * 1.10, 0.55}, 0.55, 0.55, 14, 2), c.tubo(Stoffa::ferro, {x, k * 0.96, 0.55}, {x, k * 1.14, 0.55}, 0.13, 0.13, 8, 3);
        }
    c.tubo(Stoffa::ferro, {-0.2, 0.70, 1.55}, {-0.2, -0.70, 1.55}, 0.42, 0.42, 16, 4);
    for (double k : {0.74, -0.74}) c.tubo(Stoffa::ferro, {-0.2, k, 1.55}, {-0.2, k + 0.05, 1.55}, 0.62, 0.62, 16, 5);
    for (double k : {0.82, -0.82}) c.box(Stoffa::legno_verniciato, {-0.2, k, 1.28}, {0.10, 0.05, 0.30}, 6);
    c.box(Stoffa::vernice, {1.45, 0, 1.45}, {0.55, 0.42, 0.45}, 7), c.tubo(Stoffa::ferro, {1.5, 0.25, 1.9}, {1.5, 0.25, 2.35}, 0.05, 0.05, 7, 8);
}

void campata(Cucitrice& c, const Ponte& p, bool rotta, std::uint32_t seme) {   // assi: x lungo il ponte, y a sinistra, z in alto dall'acqua
    const double L = p.passo / 2, zp = p.piano;
    // la barca, di traverso al ponte: scafo a sezione tonda, prua e poppa alzate
    auto scafo = [&](double u, double w) {
        const double y = 3.6 * (2 * u - 1), q = std::abs(2 * u - 1), largo = 0.86 * std::pow(std::max(0.0, 1 - std::pow(q, 3.4)), 0.7) + 0.02, a = PI * w, alza = 0.42 * q * q * q;
        return V3{-largo * std::cos(a), y, 0.42 + alza - (0.62 - 0.1 * q) * std::pow(std::sin(a), 0.6)};
    };
    c.rete(Stoffa::barca, 14, 8, scafo, 1);
    for (double y : {-2.2, 0.0, 2.2}) c.box(Stoffa::legno_grezzo, {0, y, 0.38}, {0.80, 0.10, 0.03}, 2);
    if (!rotta) {
        for (double y : {-0.95, 0.0, 0.95}) c.box(Stoffa::legno_grezzo, {0, y, zp - 0.12}, {L, 0.07, 0.08}, 3);
        const int n = 20;
        for (int i = 0; i < n; ++i) {   // le tavole, nessuna dritta
            const double k = grana(i, static_cast<int>(seme), 611), x = -L + (i + 0.5) * 2 * L / n;
            c.box(Stoffa::legno_grezzo, {x, 0.06 * (k - 0.5), zp - 0.02 + 0.012 * k}, {L / n - 0.012, p.mezza + 0.10 * (k - 0.5), 0.022}, 4 + i % 2);
        }
        for (double k : {1.0, -1.0})
            for (double x : {-L + 0.05, 0.0}) c.tubo(Stoffa::legno_grezzo, {x, k * p.mezza, zp - 0.05}, {x + 0.02, k * (p.mezza + 0.03), zp + 0.95}, 0.035, 0.030, 6, 7);
    } else {
        for (int i = 0; i < 6; ++i) {   // tavole spezzate per aria e nell'acqua
            const double k = grana(i, static_cast<int>(seme), 613), a = 6.28 * k;
            c.box(Stoffa::legno_grezzo, {-L * 0.8 + 1.6 * L * k, -2.0 + 0.8 * i, 0.10 + 0.25 * std::abs(std::sin(a))}, {0.13, 1.1, 0.02}, 5, unita(V3{std::cos(a), std::sin(a) * 0.4, 0.25 * std::sin(a * 3)}), unita(V3{-std::sin(a) * 0.4, std::cos(a), 0}), {0, 0, 1});
        }
    }
}

void nido(Cucitrice& c, const Nido& n) {   // assi del mondo, scarto dalla piazzola; la canna gira per conto suo
    for (int giro = 0; giro < 3; ++giro)
        for (int i = 0; i < 13; ++i) {
            const double a = 0.55 + (i + 0.5 * (giro % 2)) * (2 * PI - 1.10) / 12.5, r = 1.42 - 0.04 * giro, z = 0.10 + 0.165 * giro;
            const V3 q{std::cos(a + PI) * r, std::sin(a + PI) * r, z}, t{-std::sin(a), std::cos(a), 0}, f{std::cos(a), std::sin(a), 0};
            Modello m;
            m.ellissoide(0, Mat::metallo, {0, 0, 0}, {0.345, 0.20, 0.118}, 10, 6);
            for (auto& v : m.v) { const double k = std::pow(std::abs(v.p.x) / 0.345, 4); v.p.y *= 1 + 0.35 * k, v.p.z *= 1 + 0.30 * k; }   // i capi squadrati, legati
            for (auto& v : m.v) {
                v.p = q + t * v.p.x + f * v.p.y + V3{0, 0, v.p.z}, v.n = t * v.n.x + f * v.n.y + V3{0, 0, v.n.z};
            }
            c.versa(m, Stoffa::sacco, 1 + (i + giro) % 3);
        }
    const V3 d = n.canna(), lato = unita(vett(V3{0, 0, 1}, d)), su = vett(d, lato), perno{0, 0, 0.62}, o = perno + V3{0, 0, 0.14};
    for (int i = 0; i < 3; ++i) {
        const double a = n.prua + (i == 0 ? PI : i == 1 ? 0.75 : -0.75);
        c.tubo(Stoffa::ferro, perno, V3{std::cos(a), std::sin(a), 0} * (i == 0 ? 0.62 : 0.50) + V3{0, 0, 0.02}, 0.022, 0.026, 7, 6);
    }
    c.tubo(Stoffa::ferro, perno, o, 0.030, 0.030, 7, 6);
    c.box(Stoffa::ferro, o - d * 0.12, {0.21, 0.045, 0.065}, 7, d, lato, su);                                   // la cassa
    c.tubo(Stoffa::vernice, o + d * 0.09, o + d * (n.nostro ? 0.66 : 0.50), 0.058, 0.058, 11, 8);              // il manicotto dell'acqua
    c.tubo(Stoffa::ferro, o + d * 0.48, o + d * 0.74, 0.016, 0.016, 7, 9);
    if (!n.nostro) c.tubo(Stoffa::ferro, o + d * 0.70, o + d * 0.80, 0.020, 0.052, 9, 9);                      // il tromboncino della Schwarzlose
    for (double k : {0.075, -0.075}) c.tubo(Stoffa::legno_grezzo, o - d * 0.34 + lato * k - su * 0.02, o - d * 0.34 + lato * k + su * 0.10, 0.018, 0.018, 7, 10);
    c.box(Stoffa::cassa, o + lato * 0.42 + V3{0, 0, -0.62}, {0.19, 0.10, 0.12}, 11, {std::cos(n.prua), std::sin(n.prua), 0}, {-std::sin(n.prua), std::cos(n.prua), 0}, {0, 0, 1});
    for (int i = 0; i < 6; ++i) { const double w = i / 6.0; c.box(Stoffa::ottone, o + lato * (0.05 + 0.34 * w) + V3{0, 0, -0.02 - 0.44 * w * w}, {0.012, 0.030, 0.008}, 12, d, lato, su); }   // il nastro
}

struct Vista {
    const Tela& t;
    const Occhio& o;
    double visibile;
    double pix(V3 c, double r) const {
        const V3 l = o.q.inversa(c - o.pos);
        if (l.x < -r || norma(l) > visibile * 1.1) return 0;
        const double d = std::max(0.3, l.x);
        if (std::abs(l.y) - r * 1.8 > d * largo_di(o, t) || std::abs(l.z) - r * 1.8 > d * alto_di(o, t)) return 0;
        return r * o.f / std::max(0.3, norma(l));
    }
};
// Un uomo appeso alla sua seta: chi si butta da un pallone, e chi esce da una botola
Quat che_porta_su(V3 d) {             // l'asse z sul verso dato
    const V3 a = vett(V3{0, 0, 1}, d);
    const double s = norma(a);
    return s < 1e-6 ? Quat{} : Quat::asse(a * (1 / s), std::atan2(s, d.z));
}
void appeso(Pittore& p, const Vista& v, const Pallone& b, const Uomo& chi, double suolo, V3 su = {0, 0, 1}) {      // su: dove tira la seta. Finché non si gonfia, all'indietro nel vento della corsa
    const bool terra = b.dove == Pallone::Uomo_::a_terra;
    const double px = v.pix(b.up, 1.2), aperta = terra ? 0.0 : liscio(2.4, 3.6, b.ut), largo = 0.25 + 3.9 * aperta, alto = terra ? 0.4 : 7.4;
    const Quat gira = terra ? Quat{} : che_porta_su(su);
    const V3 mani = b.up + V3{0, 0, 0.85}, cima = terra ? b.up + V3{4.0, 1.5, 0.02} : mani + gira.ruota({0, 0, alto - 0.85});
    if (v.pix(cima, 4.5) > 0.6) {
        Figura f(cima);
        f.raggio = 5.2;
        Soggetto s;
        s.pallone = &b, f.chi.push_back(s);
        Cucitrice c{f, 0, [gira](V3 q) { return gira.ruota(q); }};
        c.rete(Stoffa::vela, 24, 6, [&](double u, double w) {
            const double g = 2 * PI * u, a = w * PI * 0.52, sp = 1 - 0.06 * std::abs(std::sin(12 * g)) * w;
            return terra ? V3{3.2 * std::sin(a) * std::cos(g), 2.2 * std::sin(a) * std::sin(g), (0.03 + 0.26 * std::abs(std::sin(g * 3 + w * 5))) * (1 - w * w * w)} : V3{largo * std::sin(a) * std::cos(g) * sp, largo * std::sin(a) * std::sin(g) * sp, (1 - aperta) * 1.5 * (1 - w) * 2 + 2.6 * aperta * std::cos(a) - 1.0};
        }, 1);
        p.figura(f, suolo, b.tempo);
    }
    if (px > 2 && !terra)
        for (int i = 0; i < 12; ++i) {
            const double g = 2 * PI * i / 12;
            p.filo(mani, cima + gira.ruota({largo * std::cos(g) * 0.97, largo * std::sin(g) * 0.97, aperta > 0 ? -1.15 * aperta : 0.3}), true, rampa::TELA.in(6));
        }
    if (px > 0.8 && chi.corpo.presente) {
        Figura f(b.up);
        f.raggio = 1.5, metti_uomo(f, chi, dettaglio(1.4 * px)), p.figura(f, suolo, b.tempo);
    }
}
}  // namespace

void prepara_bersagli(Pittore& p, const Scena& z) {
    prepara_sommergibili(p, z.sommergibili, z.t);
    for (const auto& n : z.nidi) p.chiazze.push_back({Chiazza::Tipo::battuta, n.pos, n.pos, 2.1});
    for (const auto& b : z.palloni) p.chiazze.push_back({Chiazza::Tipo::battuta, b.ancora, b.ancora, 9.0});
}

void disegna_pallone(Pittore& p, const Pallone& b, double suolo) {
    const Vista v{p.tela(), p.occhio(), p.visibile};
    const std::uint8_t corda = rampa::CUOIO.in(3);
    if (b.dove == Pallone::Uomo_::cade || b.dove == Pallone::Uomo_::vela || b.dove == Pallone::Uomo_::a_terra) appeso(p, v, b, osservatore_del_pallone(b), suolo);
    // --- il carro
    if (v.pix(b.ancora, 3) > 2.5) {
        Figura f(b.ancora);
        f.raggio = 3.6;
        Soggetto s;
        s.pallone = &b, f.chi.push_back(s);
        const Quat g = Quat::asse({0, 0, 1}, 0.4 + static_cast<double>(b.seme % 5));
        Cucitrice c{f, 0, [g](V3 q) { return g.ruota(q); }};
        verricello(c), p.figura(f, suolo, b.tempo);
    }
    const double px = v.pix(b.pos, b.semi().x);
    if (px > 0.5 && b.bruciato < 0.98) {
        Figura f(b.pos);
        f.raggio = b.semi().x + 4.5;
        Soggetto s;
        s.pallone = &b, f.chi.push_back(s);
        Cucitrice c{f, 0, affloscia(b)};
        involucro(c, b, px > 26), p.figura(f, suolo, b.tempo);
    }
    if (b.giu && b.fuoco <= 0) return;
    const V3 cesta = b.cesta(), att = b.attacco();
    if (b.fuoco <= 0 || b.pos.z > suolo + 20) {   // il cavo: teso, con la sua freccia
        const V3 o = b.ancora + V3{0, 0, 1.9};
        const double corda_ = norma(att - o) * 0.03;
        V3 prima = o;
        for (int i = 1; i <= 14; ++i) {
            const double w = i / 14.0;
            const V3 q = o + (att - o) * w - V3{0, 0, 4 * corda_ * w * (1 - w)};
            p.filo(prima, q, true, rampa::METALLO.in(3)), prima = q;
        }
    }
    if (px < 5) return;
    auto pelle = affloscia(b);
    const V3 s = b.semi();
    for (double k : {1.0, -1.0})
        for (int i = 0; i < 9; ++i) {
            const double x = -0.60 + 0.158 * i, r = profilo(b.tipo, x);
            const V3 q = b.pos + pelle({x * s.x, k * r * s.y * std::cos(0.48), -r * s.z * std::sin(0.48)});
            p.filo(q, att, true, corda);
            if (i > 1 && i < 7) p.filo(q, cesta + V3{0, 0, 3.4}, true, corda);
        }
    if (b.tipo == Pallone::Tipo::drachen) {   // la coda di conetti, che lo tiene fermo
        V3 q = b.pos + b.q().ruota({-s.x * 0.98, 0, -0.4});
        const V3 via = unita(V3{-std::cos(b.prua), -std::sin(b.prua), -0.55});
        for (int i = 0; i < 5; ++i) {
            const V3 n = q + via * 4.2 + V3{0, 0, 0.5 * std::sin(b.tempo * 1.3 + i)};
            p.filo(q, n, true, corda);
            if (px > 10) {
                Figura f(n);
                f.raggio = 1.2;
                Soggetto g;
                g.pallone = &b, f.chi.push_back(g);
                Cucitrice c{f, 0, [](V3 l) { return l; }};
                c.rete(Stoffa::vela, 10, 2, [&](double u, double w) { const double a = 2 * PI * u, r = 0.12 + 0.48 * (1 - w); const V3 l{-via.y, via.x, 0}, h = vett(via, unita(l)); return via * (0.9 * w) + (unita(l) * std::cos(a) + h * std::sin(a)) * r; }, 1);
                p.figura(f, suolo, b.tempo);
            }
            q = n;
        }
    }
    {   // la cesta di vimini, e chi ci sta
        Figura f(cesta);
        f.raggio = 1.9;
        const Uomo chi = osservatore_del_pallone(b);           // vive fin dopo il disegno: la figura ne tiene l'indirizzo
        if (b.dove == Pallone::Uomo_::cesta) metti_uomo(f, chi, dettaglio(1.5 * v.pix(cesta, 1.2)));
        Soggetto g;
        g.pallone = &b, f.chi.push_back(g);
        const Quat q = Quat::asse({0, 0, 1}, b.prua + 0.6);
        Cucitrice c{f, static_cast<std::int16_t>(f.chi.size() - 1), [q](V3 l) { return q.ruota(l); }};
        for (double k : {1.0, -1.0}) c.box(Stoffa::vimini, {k * 0.55, 0, -0.18}, {0.035, 0.48, 0.52}, 1), c.box(Stoffa::vimini, {0, k * 0.46, -0.18}, {0.55, 0.035, 0.52}, 2);
        c.box(Stoffa::vimini, {0, 0, -0.68}, {0.55, 0.46, 0.03}, 3);
        for (double k : {1.0, -1.0}) c.box(Stoffa::cuoio, {k * 0.56, 0, 0.35}, {0.05, 0.50, 0.035}, 4), c.box(Stoffa::cuoio, {0, k * 0.47, 0.35}, {0.58, 0.05, 0.035}, 4);
        if (b.dove == Pallone::Uomo_::cesta) c.tubo(Stoffa::vela, {0.62, 0.2, 0.25}, {0.62, 0.2, -0.75}, 0.20, 0.11, 10, 5);         // il paracadute nel suo sacco, appeso fuori
        p.figura(f, suolo, b.tempo);
        for (double x : {0.5, -0.5})
            for (double y : {0.42, -0.42}) p.filo(cesta + q.ruota({x, y, 0.36}), cesta + V3{0, 0, 3.4}, true, corda);
    }
}

void disegna_ponte(Pittore& p, const Ponte& b, double tempo) {
    const Vista v{p.tela(), p.occhio(), p.visibile};
    const Quat g = Quat::asse({0, 0, 1}, std::atan2(b.b.y - b.a.y, b.b.x - b.a.x));
    const V3 si{-std::sin(std::atan2(b.b.y - b.a.y, b.b.x - b.a.x)), std::cos(std::atan2(b.b.y - b.a.y, b.b.x - b.a.x)), 0};
    for (std::size_t i = 0; i < b.c.size(); ++i) {
        const auto& k = b.c[i];
        const bool rotta = k.sano <= 0;
        const double eta = rotta ? std::max(0.0, tempo - k.via) : 0.0;
        const V3 o = b.centro(static_cast<int>(i)) + (rotta ? k.scarto * std::min(1.0, eta * 0.8) + si * (2.2 * (1 - std::exp(-eta * 0.15))) : V3{});
        const double px = v.pix(o, 4.2);
        if (px < 0.7) continue;
        Figura f(o);
        f.raggio = 4.8;
        Soggetto s;
        s.ponte = &b, f.chi.push_back(s);
        const Quat q = g * (rotta ? Quat::asse({0, 1, 0}, 0.35 * liscio(0, 3, eta)) * Quat::asse({1, 0, 0}, (i % 2 ? 0.5 : -0.4) * liscio(0, 4, eta)) : Quat::asse({1, 0, 0}, 0.012 * std::sin(tempo * 1.1 + static_cast<double>(i) * 1.7)));
        const double giu = rotta ? -0.35 * liscio(0, 5, eta) : 0.02 * std::sin(tempo * 0.9 + static_cast<double>(i));
        Cucitrice c{f, 0, [q, giu](V3 l) { return q.ruota(l) + V3{0, 0, giu}; }};
        campata(c, b, rotta, static_cast<std::uint32_t>(i * 7 + 3)), p.figura(f, 0, tempo);
        if (px > 14 && !rotta)
            for (double d : {1.0, -1.0}) p.filo(o + g.ruota({-b.passo / 2, d * b.mezza, b.piano + 0.92}), o + g.ruota({b.passo / 2, d * b.mezza, b.piano + 0.92}), true, rampa::CUOIO.in(6));
    }
}

void disegna_nido(Pittore& p, const Nido& n, double tempo) {
    if (Vista{p.tela(), p.occhio(), p.visibile}.pix(n.pos, 1.9) < 1.2) return;
    Figura f(n.pos);
    f.raggio = 2.1;
    Soggetto s;
    s.nido = &n, f.chi.push_back(s);
    Cucitrice c{f, 0, [](V3 q) { return q; }};
    nido(c, n), p.figura(f, n.pos.z, tempo);
}

// --- il sommergibile, tipo Laurenti: dalle fotografie dell'F.6 e dell'F.14. Ponte basso e tondo, la torretta a un terzo dalla prua, il 76 dietro, due alberetti inclinati per la radio
namespace {
constexpr double TORRE_X = 6.6;
double coperta_a(double x) { return 1.05 + 0.35 * std::pow(std::clamp(x / 22.8, 0.0, 1.0), 2) - 0.25 * std::pow(std::clamp(-x / 22.8, 0.0, 1.0), 2); }      // m sul galleggiamento
void sommergibile(Cucitrice& c, const Sommergibile& s, bool fine) {
    const double M = Sommergibile::LUNGO / 2, B = Sommergibile::LARGO / 2;
    auto largo = [&](double u) { return B * std::pow(std::max(0.0, 1 - std::pow(std::abs(u), u > 0 ? 2.6 : 2.2)), 0.62) + 0.03; };
    c.rete(Stoffa::scafo, fine ? 46 : 18, fine ? 12 : 7, [&](double a, double w) {      // la murata, dal ginocchio a dritta, su per il ponte, al ginocchio a sinistra
        const double u = 2 * a - 1, x = u * M, g = PI * w, su = coperta_a(x), l = largo(u);
        return V3{x, -l * std::cos(g) * (1 + 0.06 * std::sin(g)), -0.9 + (su + 0.9) * std::pow(std::max(0.0, std::sin(g)), 0.42)};
    }, 1);
    c.rete(Stoffa::coperta_ferro, fine ? 30 : 10, 2, [&](double a, double w) { const double x = -M * 0.86 + a * M * 1.74, l = std::min(0.95, 0.72 * largo(x / M)); return V3{x, l * (1 - 2 * w), coperta_a(x) + 0.03}; }, 2);
    // la torretta: un fuso di bronzo col suo parapetto
    auto torre = [&](double z0, double z1, double lx, double ly, int pezzo) {
        c.rete(Stoffa::scafo, fine ? 22 : 10, 1, [&](double a, double w) { const double g = 2 * PI * a; return V3{TORRE_X + lx * std::cos(g), ly * std::copysign(std::pow(std::abs(std::sin(g)), 0.8), std::sin(g)), z0 + (z1 - z0) * w}; }, pezzo);
        c.rete(Stoffa::buio, fine ? 22 : 10, 1, [&](double a, double w) { const double g = 2 * PI * a, r = 1 - w; return V3{TORRE_X + lx * 0.97 * r * std::cos(g), ly * 0.97 * r * std::sin(g), z1 - 0.95 * (pezzo == 4 ? 1.0 : 0.0) - 0.02}; }, pezzo + 10);
    };
    torre(0.9, 2.75, 2.05, 0.92, 3), torre(2.75, Sommergibile::TORRE, 1.62, 0.84, 4);
    // i periscopi, l'albero della bandierina di combattimento
    c.tubo(Stoffa::ferro, {TORRE_X + 0.35, 0, 2.7}, {TORRE_X + 0.35, 0, 5.4}, 0.13, 0.12, 8, 5), c.tubo(Stoffa::acciaio, {TORRE_X + 0.35, 0, 5.4}, {TORRE_X + 0.35, 0, Sommergibile::PERISCOPIO}, 0.075, 0.055, 7, 6);
    c.tubo(Stoffa::ferro, {TORRE_X - 0.65, 0, 2.7}, {TORRE_X - 0.65, 0, 5.1}, 0.15, 0.13, 8, 7);
    // il cannone da 76/30 antiaereo, sul suo piedistallo, a riposo verso poppa
    const double zc = coperta_a(0);
    c.tubo(Stoffa::ferro, {0.2, 0, zc}, {0.2, 0, zc + 1.05}, 0.36, 0.20, 10, 8), c.box(Stoffa::ferro, {0.25, 0, zc + 1.25}, {0.48, 0.20, 0.20}, 9);
    c.tubo(Stoffa::acciaio, {0.7, 0, zc + 1.36}, {-1.75, 0, zc + 1.44}, 0.115, 0.06, 9, 10), c.tubo(Stoffa::ferro, {0.5, 0, zc + 1.12}, {-0.75, 0, zc + 1.18}, 0.075, 0.075, 7, 11);
    // i boccaporti, la bitta, il timone di prua ripiegato
    for (double x : {14.6, 3.1, -4.6, -11.0}) c.tubo(Stoffa::scafo, {x, 0, coperta_a(x)}, {x, 0, coperta_a(x) + 0.34}, 0.40, 0.38, fine ? 12 : 7, 12);
    for (double k : {1.0, -1.0}) c.box(Stoffa::scafo, {18.2, k * 0.95, coperta_a(18.2) - 0.18}, {0.85, 0.42, 0.04}, 13);
    // alberetti inclinati, candelieri, bandiera
    c.tubo(Stoffa::ferro, {18.6, 0, 1.3}, {20.9, 0, 3.7}, 0.07, 0.05, 6, 14), c.tubo(Stoffa::ferro, {-15.6, 0, 0.9}, {-19.2, 0, 4.7}, 0.08, 0.05, 6, 14);
    if (fine) for (double x = -14.5; x < 18; x += 2.05) if (std::abs(x - TORRE_X) > 2.4 && std::abs(x) > 1.6) for (double k : {1.0, -1.0}) { const double l = std::min(0.98, 0.74 * largo(x / M)); c.tubo(Stoffa::ferro, {x, k * l, coperta_a(x)}, {x, k * l, coperta_a(x) + 0.95}, 0.022, 0.018, 4, 15); }
    c.tubo(Stoffa::ferro, {-22.3, 0, 0.7}, {-22.3, 0, 3.65}, 0.04, 0.03, 5, 16);
    if (s.fa != Sommergibile::Fa::scende || s.da < 12)
        c.rete(Stoffa::bandiera, 8, 4, [&](double u, double w) { return V3{-22.35 - 1.5 * u, 0.16 * u * std::sin(5.5 * u - 5 * s.tempo), 3.55 - 1.0 * w - 0.12 * u}; }, 17);
}
struct In_coperta { V3 p; double prua; };
std::vector<In_coperta> gente(const Sommergibile& s) {      // chi sta fuori: le vedette in torretta finché non si immerge; tutti, quando non c'è più niente da fare
    using Fa = Sommergibile::Fa;
    std::vector<In_coperta> r;
    if (s.fa == Fa::emerso || (s.fa == Fa::scende && s.da < 9 && s.giu < 1)) {
        r = {{{TORRE_X + 1.0, 0.25, 3.05}, 0.3}, {{TORRE_X - 0.9, -0.3, 3.05}, 2.7}, {{TORRE_X + 0.1, 0.5, 3.05}, 1.4}};
        if (s.fa == Fa::emerso) r.push_back({{-3.0, 0.4, coperta_a(-3)}, 2.0}), r.push_back({{-3.8, -0.3, coperta_a(-3.8)}, 1.1});
        if (s.fa == Fa::scende) r.resize(s.da < 4 ? 3 : 1);
    } else if (s.fa == Fa::vinto) {
        const int n = std::min(14, 2 + static_cast<int>(s.da / 2.5));
        for (int i = 0; i < n; ++i) { const double x = i < 3 ? TORRE_X + 1.0 - i * 0.9 : 15.0 - (i - 3) * 2.45, k = i % 2 ? 0.45 : -0.40; r.push_back({{x + 0.35 * std::sin(i * 4.1), std::abs(x - TORRE_X) < 2.2 ? 0.3 * k : k, i < 3 ? 3.05 : coperta_a(x)}, i * 1.9}); }
        std::erase_if(r, [](const In_coperta& q) { return q.p.z < 2 && std::abs(q.p.x - TORRE_X) < 2.3; });
    }
    return r;
}
}  // namespace

void prepara_sommergibili(Pittore& p, const std::vector<Sommergibile>& subs, double) {
    using T = Chiazza::Tipo;
    const V3 o = p.occhio().pos;
    for (const auto& s : subs) {
        const double d = std::hypot(o.x - s.pos.x, o.y - s.pos.y);
        if (d > 9000) continue;
        const V3 av{std::cos(s.prua), std::sin(s.prua), 0}, si{-av.y, av.x, 0};
        const V3 poppa = s.pos - av * (Sommergibile::LUNGO / 2), prora = s.pos + av * (Sommergibile::LUNGO / 2);
        // l'acqua fa da specchio a chi guarda di striscio: la sagoma si legge solo dall'alto
        const double giu_ = liscio(0.10, 0.40, o.z / std::max(1.0, std::hypot(d, o.z)));
        if (const double k = s.ombra() * giu_; k > 0.03) p.chiazze.push_back({T::sagoma, poppa, prora, Sommergibile::LARGO / 2 + 0.25 + 0.05 * s.giu, k});
        if (s.giu < Sommergibile::TORRE && s.velocita > 0.6) {      // i baffi, e la scia: tanto più bianca quanto più corre e meno è sotto
            const double v = std::min(1.0, s.velocita / 4.6), alto = 1 - s.giu / Sommergibile::TORRE;
            if (s.giu < 1.3) for (double k : {1.0, -1.0}) p.chiazze.push_back({T::schiuma, prora + si * (k * 0.4), s.pos + av * 2.0 + si * (k * 3.4), 1.1, 0.72 * v});
            else p.chiazze.push_back({T::schiuma, s.pos + av * (TORRE_X + 2), s.pos + av * (TORRE_X - 9), 1.5, 0.8 * v * alto + 0.1});
            p.chiazze.push_back({T::schiuma, poppa + av * 2.0, poppa - av * 26, 1.9, 0.75 * v * alto}), p.chiazze.push_back({T::schiuma, poppa - av * 24, poppa - av * 75, 2.7, 0.45 * v * alto});
        } else if (s.giu < Sommergibile::PERISCOPIO && s.velocita > 0.3) p.chiazze.push_back({T::schiuma, s.pos + av * TORRE_X, s.pos + av * (TORRE_X - 14), 0.55, 0.6});      // la piuma del periscopio
        if (const double via = s.tempo - s.spazzato; via < 70) p.chiazze.push_back({T::schiuma, s.gorgo + av * 9, s.gorgo - av * 13, 4.5 + 0.05 * via, 0.85 * (1 - via / 70)});      // il gorgo dove si è chiuso il mare
        if (s.fa == Sommergibile::Fa::affonda && s.giu > 2) p.chiazze.push_back({T::schiuma, s.pos + av * 8, s.pos - av * 8, 6, 0.8 * liscio(24, 4, s.giu)});            // l'aria che esce
        for (std::size_t i = 0; i < s.scia.size(); ++i) {
            const auto& q = s.scia[i];
            const double via = s.tempo - q.t, r = std::min(34.0, q.r + 0.06 * via);
            const bool lega = i + 1 < s.scia.size() && std::hypot(s.scia[i + 1].p.x - q.p.x, s.scia[i + 1].p.y - q.p.y) < 60;
            p.chiazze.push_back({T::nafta, q.p, lega ? s.scia[i + 1].p : q.p, r, 1 - 0.7 * liscio(200, 1500, via)});
        }
    }
}

void disegna_sommergibile(Pittore& p, const Sommergibile& s, double tempo) {
    if (s.giu > Sommergibile::PERISCOPIO + 0.5 || s.fa == Sommergibile::Fa::perduto) return;
    const Vista v{p.tela(), p.occhio(), p.visibile};
    const double px = v.pix(s.pos, Sommergibile::LUNGO / 2);
    if (px < 1.0) return;
    const Quat g = Quat::asse({0, 0, 1}, s.prua) * Quat::asse({0, 1, 0}, s.becca);
    const V3 origine{s.pos.x, s.pos.y, s.pos.z - s.giu};
    const double pelo = s.pos.z + 0.02;
    {
        Figura f(origine);
        f.raggio = 24, f.pelo = pelo;
        Soggetto q;
        q.sub = &s, f.chi.push_back(q);
        Cucitrice c{f, 0, [g](V3 a) { return g.ruota(a); }};
        sommergibile(c, s, px > 45), p.figura(f, s.pos.z, tempo);
    }
    if (s.giu < 2.5 && px > 30) {      // le draglie e l'antenna
        auto filo = [&](V3 a, V3 b) { a = origine + g.ruota(a), b = origine + g.ruota(b); if (std::min(a.z, b.z) > pelo) p.filo(a, b, true, rampa::NERO.in(2)); };
        filo({20.9, 0, 3.7}, {TORRE_X + 0.4, 0, 5.3}), filo({TORRE_X - 0.65, 0, 5.1}, {-19.2, 0, 4.7});
        for (double k : {1.0, -1.0}) { filo({-14.5, k * 0.9, 1.9}, {-1.8, k * 0.95, 2.0}), filo({9.2, k * 0.95, 2.05}, {17.5, k * 0.7, 2.2}); }
    }
    const double u_ = v.pix(s.pos, 0.9);
    if (u_ < 1.2) return;
    int n = 0;
    for (const auto& q : gente(s)) {
        Uomo u(s.nostro ? Divisa::marinaio_it : Divisa::marinaio_au, s.seme * 131 + static_cast<std::uint64_t>(++n));
        u.elmetto = false, u.zaino = false, u.tempo = tempo;
        const V3 piedi = origine + g.ruota(q.p);
        const double pr = s.prua + q.prua + 0.2 * std::sin(tempo * 0.4 + n);
        const V3 av{std::cos(pr), std::sin(pr), 0}, si{-av.y, av.x, 0};
        Intento i;
        i.bacino = piedi + V3{0, 0, u.mis.coscia + u.mis.gamba + u.mis.caviglia - 0.02}, i.prua = pr, i.inclina = 0.04, i.sguardo = unita(p.occhio().pos - piedi);
        if (punto(i.sguardo, av) < 0.2) i.sguardo = av;
        i.mano = {i.bacino + si * 0.27 + av * 0.10 + V3{0, 0, -0.06}, i.bacino - si * 0.27 + av * 0.08 + V3{0, 0, -0.06}}, i.piede = {piedi + si * 0.11, piedi - si * 0.11 + av * 0.06};
        if (s.fa == Sommergibile::Fa::vinto && n % 3 == 0) i.mano = {i.bacino + si * 0.30 + V3{0, 0, 0.98}, i.bacino - si * 0.30 + V3{0, 0, 0.95}};      // si arrendono
        u.posa = componi(i, u.mis);
        Figura f(piedi);
        f.raggio = 1.4, f.pelo = pelo, metti_uomo(f, u, dettaglio(2 * u_)), p.figura(f, piedi.z, tempo);
    }
}

void disegna_bersagli(Pittore& p, const std::deque<Pallone>& palloni, const std::vector<Ponte>& ponti, const std::vector<Nido>& nidi, const Suolo& suolo, double tempo) {
    for (const auto& b : ponti) disegna_ponte(p, b, tempo);
    for (const auto& n : nidi) disegna_nido(p, n, tempo);
    for (const auto& b : palloni) disegna_pallone(p, b, suolo.in(b.pos.x, b.pos.y).quota);
}

void disegna_bersagli(Pittore& p, const Scena& z) {
    disegna_bersagli(p, z.palloni, z.ponti, z.nidi, *z.amb.suolo, z.t), disegna_lanci(p, z.lanci, z.fogli, *z.amb.suolo, z.t), disegna_razzi(p, z.razzi, z.t), disegna_stelle(p, z);
    for (const auto& s : z.sommergibili) disegna_sommergibile(p, s, z.t);
    const Vista v{p.tela(), p.occhio(), p.visibile};
    for (const auto& b : z.cadute) {   // le bombe in aria: ogiva, corpo, governali
        const double r = raggio_di_bomba(b.kg), px = v.pix(b.p, 4 * r);
        if (px < 0.15) continue;
        if (px < 1.2) { p.filo(b.p, b.p + unita(b.v) * (7 * r), true, rampa::NERO.in(1)); continue; }
        Figura f(b.p);
        f.raggio = 9 * r;
        Soggetto s;
        s.nido = nullptr, f.chi.push_back(s);
        const V3 d = unita(b.v), l = unita(std::abs(d.z) > 0.98 ? V3{1, 0, 0} : vett(V3{0, 0, 1}, d)), u = vett(d, l);
        Cucitrice c{f, -1, [](V3 q) { return q; }};
        c.rete(Stoffa::granata, 10, 8, [&](double a, double w) { const double x = 1 - 2 * w, q = r * std::pow(std::max(0.0, 1 - std::pow(std::abs(x), x > 0 ? 2.4 : 2.0)), 0.6); return d * (x * 4.2 * r) + (l * std::cos(2 * PI * a) + u * std::sin(2 * PI * a)) * q; }, 1);
        for (int i = 0; i < 4; ++i) { const V3 e = l * std::cos(i * PI / 2) + u * std::sin(i * PI / 2); c.box(Stoffa::granata, d * (-4.6 * r) + e * (0.8 * r), {1.1 * r, 0.8 * r, 0.06 * r}, 2, d, e, vett(d, e)); }
        p.figura(f, 0, z.t);
    }
}

// La stella di una Very: un punto che abbaglia, un alone del suo colore, e il fumo che il vento porta via
void disegna_stelle(Pittore& p, const Scena& z) {
    Tela& t = p.tela();
    const Occhio& o = p.occhio();
    for (const auto& s : z.stelle) {
        auto fumo = [&](int i) { return i < s.punti ? s.coda[static_cast<std::size_t>(i)] : s.p; };
        const int fino = s.eta < Scena::Stella::DURA ? s.punti : s.punti - 1;
        for (int i = std::max(0, static_cast<int>((s.eta - 4) / 0.28)); i < fino; ++i) p.filo(fumo(i), fumo(i + 1), true, rampa::NUBE.in(10 - std::min(4, static_cast<int>(s.eta - i * 0.28))));
        const double k = s.arde() * (0.86 + 0.14 * std::sin(s.eta * 41));
        double x, y, zz;
        if (k <= 0 || !o.proietta(s.p, x, y, zz) || zz < 0.5) continue;
        const Rampa& r = s.colore == 0 ? rampa::ROSSO : s.colore == 1 ? rampa::FUOCO : rampa::VERDE;
        const double cuore = std::clamp(0.10 * o.f / zz, 1.2, 7.0) * k, alone = cuore + std::clamp(0.70 * o.f / zz, 2.8, 16.0) * k * (p.notte() ? 1.5 : 1.0);
        const int m = static_cast<int>(alone + 1);
        for (int j = -m; j <= m; ++j)
            for (int g = -m; g <= m; ++g) {
                const int a = static_cast<int>(x) + g, b = static_cast<int>(y) + j;
                const double d = std::hypot(g, j);
                if (d > alone || a < 0 || b < 0 || a >= t.larghezza() || b >= t.altezza() || zz > static_cast<double>(p.prof(a, b))) continue;
                if (d <= cuore) t.riga(b)[a] = rampa::VAMPA.in(3);
                else if (const double e = 1 - (d - cuore) / std::max(0.5, alone - cuore); e > 0.2 + 0.7 * retino(a, b)) t.riga(b)[a] = r.in(static_cast<int>(3 + 4.9 * e));
            }
    }
}

// Il razzo in volo: cartone, cappuccio, lama, e una bacchetta otto volte più lunga di lui
void disegna_razzi(Pittore& p, const std::vector<Razzo>& razzi, double tempo) {
    const Vista v{p.tela(), p.occhio(), p.visibile};
    for (const auto& q : razzi) {
        const V3 x = q.d, coda = q.p - x * (Razzo::BACCHETTA - 0.2);
        const double px = v.pix(q.p, 2 * Razzo::RAGGIO);
        if (px < 0.05) continue;
        if (px < 1.1) { p.filo(coda, q.p, false, rampa::TERRA.in(5)), p.filo(q.p, q.p + x * Razzo::LUNGO, false, rampa::TERRA.in(7)); continue; }
        Figura f(q.p);
        f.raggio = Razzo::BACCHETTA + 0.4;
        Soggetto s;
        s.nido = nullptr, f.chi.push_back(s);
        const V3 y = unita(std::abs(x.z) > 0.98 ? V3{1, 0, 0} : vett(V3{0, 0, 1}, x)), z = vett(x, y);
        Cucitrice c{f, -1, [](V3 e) { return e; }};
        c.tubo(Stoffa::cassa, {}, x * 0.25, Razzo::RAGGIO, Razzo::RAGGIO, 10, 3), c.tubo(Stoffa::legno_grezzo, x * 0.25, x * 0.345, Razzo::RAGGIO * 1.05, Razzo::RAGGIO * 0.3, 10, 2);
        c.box(Stoffa::acciaio, x * 0.365, {0.030, 0.002, 0.013}, 1, x, y, z), c.box(Stoffa::legno_grezzo, x * (0.2 - 0.5 * Razzo::BACCHETTA), {0.5 * Razzo::BACCHETTA, 0.0075, 0.0075}, 3, x, y, z);
        p.figura(f, 0, tempo);
    }
}

// La polvere nera fa una fiamma corta e gialla, e una coda di fumo bianco sporco che resta appesa dove il razzo è passato
void Fumi::emetti(const Razzo& r, double dt) {
    const double k = r.arde();
    if (k < 0.03) return;
    Casuale& c = caso_;
    auto id = [&] { return static_cast<std::uint32_t>(c.prossimo() >> 33); };
    const V3 fuoco = r.p - r.d * 0.02, corsa = r.v * std::min(dt, r.eta);
    const double m = norma(corsa);
    const bool spinge = r.spinge();
    const int bave = std::clamp(static_cast<int>(std::lround(m * (spinge ? 2.6 : 1.7))), 1, 8);       // sgranate lungo la strada: dev'essere una corda, non una fila di palle
    for (int i = 0; i < bave; ++i) {
        const V3 qui = fuoco - corsa * ((i + c.uniforme()) / bave);
        s.push_back({qui - r.d * 0.5, r.v * (spinge ? -0.02 : 0.04) + V3{c.uniforme(-0.6, 0.6), c.uniforme(-0.6, 0.6), c.uniforme(-0.4, 0.8)}, -0.03, c.uniforme(2.4, 5.0) * (0.5 + 0.5 * k), spinge ? 0.20 : 0.15, c.uniforme(0.8, 1.5) * (0.45 + 0.55 * k), 0.95 * std::sqrt(k),
                     c.uniforme() < 0.80 ? Fumo::bianco : Fumo::cordite, id()});
    }
    if (spinge)
        for (int i = 0; i < 4; ++i) s.push_back({fuoco - r.d * (0.10 + 0.17 * i), r.v * 0.93 - r.d * 9.0, 0, c.uniforme(0.03, 0.06), 0.085 - 0.012 * i, 0.12 - 0.02 * i, 1.0, i < 2 ? Fumo::vampa : Fumo::fiamma, id(), 0, r.d * -9.0});
    for (int i = c.uniforme() < 0.9 * k ? (spinge ? 3 : 1) : 0; i-- > 0;)
        s.push_back({fuoco, r.v * 0.55 - r.d * c.uniforme(4, 20) + V3{c.uniforme(-5, 5), c.uniforme(-5, 5), c.uniforme(-4, 5)}, 0, c.uniforme(0.25, 0.75), 0.022, 0.012, 1.0, Fumo::scintilla, id()});
}

// ---------------------------------------------------------------- quello che si butta giù e non scoppia
namespace {
void cesta_dei_piccioni(Pittore& p, const Vista& v, const Lancio& l, double suolo, double tempo) {     // vimini, coperchio legato, una seta da un metro e venti
    const double px = v.pix(l.p, 0.5), a = l.aperta(), lungo = 2.9, largo = 0.16 + 1.08 * a;
    if (px < 0.12) return;
    static const Pallone finto{};
    auto nuova = [&](V3 o, double r) { Figura f(o); f.raggio = r; Soggetto s; s.pallone = &finto, f.chi.push_back(s); return f; };
    const Quat gira = l.a_terra() ? Quat{} : che_porta_su(unita(V3{0.5 * std::sin(l.eta * 1.5), 0.5 * std::cos(l.eta * 1.1 + 1), 1e-3} - l.aria));
    const V3 giu{0.10 * std::sin(l.eta * 2.1) * a, 0.10 * std::cos(l.eta * 1.7) * a, 0}, b = l.p + giu + V3{0, 0, 0.24}, cima = l.a_terra() ? l.p + V3{1.5, 0.6, 0.015} : b + gira.ruota({0, 0, 0.45 + lungo * std::max(0.35, a)}) - giu * 2;
    const Quat q = Quat::asse({0, 0, 1}, l.prua) * Quat::asse({0, 1, 0}, 0.12 * std::sin(l.eta * 2.1) * a);
    Figura c = nuova(b, 0.7);
    Cucitrice k{c, 0, [q](V3 x) { return q.ruota(x); }};
    k.box(Stoffa::vimini, {0, 0, 0}, {0.36, 0.25, 0.20}, 1), k.box(Stoffa::vimini, {0, 0, 0.215}, {0.375, 0.262, 0.022}, 2);
    for (double x : {0.20, -0.20}) k.box(Stoffa::cuoio, {x, 0, 0.0}, {0.018, 0.256, 0.240}, 3);
    p.figura(c, suolo, tempo);
    if (v.pix(cima, 1.3) > 0.4) {
        Figura f = nuova(cima, 1.6);
        Cucitrice t{f, 0, [gira](V3 x) { return gira.ruota(x); }};
        t.rete(Stoffa::vela, 16, 5, [&](double u, double w) {
            const double g = 2 * PI * u, e = w * PI * 0.50;
            return l.a_terra() ? V3{1.0 * std::sin(e) * std::cos(g), 0.7 * std::sin(e) * std::sin(g), (0.02 + 0.13 * std::abs(std::sin(g * 3 + w * 5))) * (1 - w * w * w)} : V3{largo * std::sin(e) * std::cos(g), largo * std::sin(e) * std::sin(g), (0.30 + 0.55 * a) * (std::cos(e) - 1)};
        }, 1);
        p.figura(f, suolo, tempo);
    }
    if (px > 2 && !l.a_terra())
        for (int i = 0; i < 8; ++i) { const double g = 2 * PI * i / 8; p.filo(b + V3{0, 0, 0.26}, cima + gira.ruota({largo * std::cos(g), largo * std::sin(g), -0.30 - 0.55 * a}), true, rampa::TELA.in(6)); }
}

void pacco(Pittore& p, const Vista& v, const Lancio& l, double suolo, double tempo) {    // carta legata con lo spago: gira su se stesso finché non si scioglie
    if (v.pix(l.p, 0.3) < 0.2) return;
    static const Pallone finto{};
    Figura f(l.p);
    f.raggio = 0.4;
    Soggetto s;
    s.pallone = &finto, f.chi.push_back(s);
    const Quat q = Quat::asse({0, 0, 1}, l.eta * 3) * Quat::asse({0, 1, 0}, l.eta * 5);
    Cucitrice c{f, 0, [q](V3 x) { return q.ruota(x); }};
    c.box(Stoffa::vela, {}, {0.17, 0.12, 0.09}, 1), c.box(Stoffa::cuoio, {}, {0.012, 0.124, 0.094}, 2), c.box(Stoffa::cuoio, {}, {0.174, 0.010, 0.094}, 2);
    p.figura(f, suolo, tempo);
}

// Una nuvola di carta: ogni punto è un foglio che dondola. Di taglio non si vede, di piatto prende luce
void volano(Pittore& p, const Manifestini& m, const Suolo& suolo, double tempo) {
    const Occhio& o = p.occhio();
    Tela& t = p.tela();
    const double lontano = norma(m.p - o.pos);
    if (lontano > 6000 || m.giu_da > 900) return;
    const bool giu = m.giu_da >= 0;
    const int n = std::min(m.quanti, static_cast<int>(std::clamp(900.0 * std::sqrt(400 / std::max(60.0, lontano)), 160.0, 1600.0)));
    const double cg = std::cos(m.giro), sg = std::sin(m.giro), basso = giu ? 0 : std::min(1.0, m.eta / 6), foglio = 0.21 * o.f;
    for (int i = 0; i < n; ++i) {
        const auto se = static_cast<int>(m.seme % 65521);
        const double a = 2 * PI * grana(i, se, 641), r = std::sqrt(-2 * std::log(1e-4 + grana(i, se, 643))), s = grana(i, se, 645) - 0.5, ph = 40 * grana(i, se, 647);
        const double giro = tempo * (2.2 + 2 * grana(i, se, 649)) + ph;
        V3 q = m.p + V3{m.largo * r * std::cos(a) + cg * m.lungo * s, m.largo * r * std::sin(a) + sg * m.lungo * s, -s * basso * std::min(60.0, 0.30 * m.eta) + 0.35 * m.largo * (grana(i, se, 651) - 0.5) * basso};
        if (!giu) q += V3{0.35 * std::sin(giro), 0.35 * std::cos(giro * 0.8), 0.12 * std::sin(giro * 2)};
        const double terra = suolo.in(q.x, q.y).quota + 0.04;
        const bool posato = giu || q.z <= terra;
        if (posato) q.z = terra;
        double x, y, z;
        if (!p.occhio().proietta(q, x, y, z) || z < 0.8) continue;
        const double grande = foglio / z, piatto = posato ? 0.75 : std::abs(std::sin(giro));
        if (grande * piatto < 0.10 && grana(i, se, 653) > grande * piatto * 10) continue;
        const int X = static_cast<int>(std::floor(x)), Y = static_cast<int>(std::floor(y)), lx = std::max(1, static_cast<int>(std::lround(grande))), ly = std::max(1, static_cast<int>(std::lround(grande * 0.7 * piatto)));
        const Rampa ra = p.notte() ? rampa::GRIGIOAZZURRO : rampa::BIANCO;
        const std::uint8_t c = ra.in(static_cast<int>(std::lround((p.notte() ? 0.30 : 0.55) * (ra.gradini - 1) + 0.42 * piatto * (ra.gradini - 1))));
        for (int yy = Y; yy < Y + ly; ++yy)
            for (int xx = X; xx < X + lx; ++xx)
                if (xx >= 0 && yy >= 0 && xx < t.larghezza() && yy < t.altezza() && static_cast<double>(p.prof(xx, yy)) > z - 0.3) t.pixel(xx, yy, c), p.davanti(xx, yy, static_cast<float>(z));
    }
}
}  // namespace

void disegna_lanci(Pittore& p, const std::vector<Lancio>& lanci, const std::vector<Manifestini>& fogli, const Suolo& suolo, double tempo) {
    const Vista v{p.tela(), p.occhio(), p.visibile};
    for (const auto& l : lanci) {
        const double s = suolo.in(l.p.x, l.p.y).quota;
        if (l.che == Lancio::Che::cesta) { cesta_dei_piccioni(p, v, l, s, tempo); continue; }
        if (l.che == Lancio::Che::pacco) { if (!l.a_terra()) pacco(p, v, l, s, tempo); continue; }
        Pallone b;
        b.dove = l.a_terra() ? Pallone::Uomo_::a_terra : l.aperta() > 0 ? Pallone::Uomo_::vela : Pallone::Uomo_::cade;
        b.up = l.p + V3{0, 0, l.a_terra() ? 0.0 : 0.78}, b.ut = 2.4 + 1.2 * l.aperta() + std::max(0.0, l.eta - 2.7), b.prua = l.prua, b.seme = l.seme, b.tempo = tempo;
        if (l.aperta() < 1) b.ut = 2.4 + 1.2 * l.aperta();
        Uomo u = osservatore_del_pallone(b);
        u.divisa = l.posto >= 0 ? Divisa::pilota_au : Divisa::borghese, u.elmetto = false;
        if (l.a_terra() && l.intero()) u.corpo.presente = false;           // si è già alzato: da qui è un uomo della scena
        appeso(p, v, b, u, s, l.a_terra() ? V3{0, 0, 1} : unita(V3{0.5 * std::sin(l.eta * 1.5), 0.5 * std::cos(l.eta * 1.1 + 1), 1e-3} - l.aria));
    }
    for (const auto& m : fogli) volano(p, m, suolo, tempo);
}

// Il fuoco dell'idrogeno: una fiammata quasi senza fumo, poi la tela gommata che fa una colonna nera
void Fumi::emetti(const Pallone& b, double dt) {
    if (b.fuoco <= 0 || b.bruciato >= 1) return;
    auto id = [&] { return static_cast<std::uint32_t>(caso_.prossimo() >> 33); };
    auto quante = [&](double al_secondo) { const double n = al_secondo * dt; return static_cast<int>(n) + (caso_.uniforme() < n - std::floor(n) ? 1 : 0); };
    const V3 s_ = b.semi();
    auto dove = [&](double alto) {
        const double x = std::clamp(caso_.uniforme(-1, 1) - 0.8 * (1 - b.fuoco), -0.95, 0.95), g = caso_.uniforme(0.1, PI - 0.1), r = profilo(b.tipo, x) * (0.8 + 0.2 * alto);
        return b.mondo({x * s_.x, r * s_.y * std::cos(g), r * s_.z * std::sin(g) * (1 - 0.5 * b.bruciato)});
    };
    const double vivo = b.fuoco * (1 - 0.6 * b.bruciato);
    for (int k = quante(80 * vivo); k-- > 0;) s.push_back({dove(1), b.vel * 0.7 + V3{caso_.uniforme(-1.5, 1.5), caso_.uniforme(-1.5, 1.5), caso_.uniforme(4, 10)}, 0, caso_.uniforme(0.4, 1.0), 0.8, caso_.uniforme(1.4, 3.0), 1.0, Fumo::fiamma, id()});
    for (int k = quante(18 * b.fuoco); k-- > 0;) s.push_back({dove(1) + V3{0, 0, 2.5}, b.vel * 0.4 + V3{caso_.uniforme(-1, 1), caso_.uniforme(-1, 1), caso_.uniforme(3, 6)}, -caso_.uniforme(0.1, 0.5), caso_.uniforme(8, 17), 1.2, caso_.uniforme(4.0, 8.0), 0.95, Fumo::nero, id()});
    for (int k = quante(26 * vivo); k-- > 0;) s.push_back({dove(1), b.vel * 0.6 + V3{caso_.uniforme(-4, 4), caso_.uniforme(-4, 4), caso_.uniforme(-2, 6)}, 0, caso_.uniforme(0.8, 2.4), 0.06, 0.03, 1.0, Fumo::scintilla, id()});
}
void Fumi::emetti(const Cosa& c, double dt) {
    if (c.tipo == Arredo::locomotiva && c.rotta < 0.5 && caso_.uniforme() < dt * 3.2)       // ferma ma accesa: un filo di fumo dal camino, che il vento porta via
        s.push_back({c.mondo({4.75, 0, 3.9}), V3{caso_.uniforme(-0.2, 0.2), caso_.uniforme(-0.2, 0.2), 1.9}, 0, caso_.uniforme(5, 9), 0.30, 2.6, 0.55, c.seme % 3 ? Fumo::grigio : Fumo::bianco, static_cast<std::uint32_t>(caso_.prossimo() >> 33)});
    if (c.tipo == Arredo::cucina && c.rotta < 0.5 && caso_.uniforme() < dt * 1.6)           // la legna del rancio
        s.push_back({c.mondo({-0.42, 0, 2.3}), V3{caso_.uniforme(-0.15, 0.15), caso_.uniforme(-0.15, 0.15), 1.1}, 0, caso_.uniforme(4, 7), 0.12, 1.3, 0.40, c.seme % 2 ? Fumo::grigio : Fumo::bianco, static_cast<std::uint32_t>(caso_.prossimo() >> 33)});
    if (c.fuoco < 0.03) return;
    auto id = [&] { return static_cast<std::uint32_t>(caso_.prossimo() >> 33); };
    auto quante = [&](double al_secondo) { const double n = al_secondo * dt; return static_cast<int>(n) + (caso_.uniforme() < n - std::floor(n) ? 1 : 0); };
    const double g = std::clamp(std::sqrt(c.semi.x * c.semi.y) / 4, 0.25, 2.6), alto = 2 * c.semi.z * (1 - 0.7 * c.rotta);
    auto dove = [&] { const double q = caso_.uniforme(); return c.mondo({c.semi.x * caso_.uniforme(-0.9, 0.9), c.semi.y * (2 * q - 1) * 0.95, alto * (0.35 + 0.65 * (1 - std::abs(2 * q - 1)))}); };
    for (int k = quante((22 + 30 * g) * c.fuoco); k-- > 0;) s.push_back({dove(), V3{caso_.uniforme(-0.6, 0.6), caso_.uniforme(-0.6, 0.6), caso_.uniforme(2.5, 5.5)}, 0, caso_.uniforme(0.35, 0.9), 0.20 * g, caso_.uniforme(0.4, 0.8) * g, 1.0, Fumo::fiamma, id()});
    for (int k = quante((5 + 3 * g) * c.fuoco); k-- > 0;) s.push_back({dove() + V3{0, 0, 0.6 * g}, V3{caso_.uniforme(-0.5, 0.5), caso_.uniforme(-0.5, 0.5), caso_.uniforme(2.5, 4.5)}, -caso_.uniforme(0.1, 0.4), caso_.uniforme(8, 16), 0.5 * g, caso_.uniforme(2.0, 3.6) * g, 0.95, c.tipo == Arredo::fusto ? Fumo::nero : caso_.uniforme() < 0.4 ? Fumo::nero : Fumo::grigio, id()});
}

// Termite, magnesio, liquido: bianca al centro, uno zampillo di scintille, fumo chiaro e denso
void Fumi::incendiaria(V3 p, double r, double forza, double dt) {
    if (forza < 0.04) return;
    auto id = [&] { return static_cast<std::uint32_t>(caso_.prossimo() >> 33); };
    auto quante = [&](double al_secondo) { const double n = al_secondo * dt; return static_cast<int>(n) + (caso_.uniforme() < n - std::floor(n) ? 1 : 0); };
    auto dove = [&](double k) { const double g = caso_.uniforme(0, 2 * PI), q = k * r * std::sqrt(caso_.uniforme()); return p + V3{q * std::cos(g), q * std::sin(g), 0.1}; };
    for (int k = quante(7 * forza); k-- > 0;) s.push_back({dove(0.25), V3{0, 0, caso_.uniforme(0.4, 1.2)}, 0, caso_.uniforme(0.08, 0.2), 0.22, caso_.uniforme(0.30, 0.5), 0.35, Fumo::vampa, id()});
    for (int k = quante(26 * forza); k-- > 0;) s.push_back({dove(1.0), V3{caso_.uniforme(-0.5, 0.5), caso_.uniforme(-0.5, 0.5), caso_.uniforme(1.8, 4.2)}, 0, caso_.uniforme(0.3, 0.8), 0.18, caso_.uniforme(0.35, 0.7), 1.0, Fumo::fiamma, id()});
    for (int k = quante(20 * forza); k-- > 0;) s.push_back({dove(0.2), V3{caso_.uniforme(-2.2, 2.2), caso_.uniforme(-2.2, 2.2), caso_.uniforme(3, 7)}, 0, caso_.uniforme(0.5, 1.2), 0.05, 0.02, 1.0, Fumo::scintilla, id()});
    for (int k = quante(4.5 * forza); k-- > 0;) s.push_back({dove(0.6) + V3{0, 0, 0.8}, V3{caso_.uniforme(-0.4, 0.4), caso_.uniforme(-0.4, 0.4), caso_.uniforme(1.8, 3.2)}, -0.1, caso_.uniforme(7, 14), 0.5, caso_.uniforme(1.8, 3.6), 0.8, Fumo::bianco, id()});
}

// La benzina fa fiamme alte e fumo nerissimo. L'erba una riga bassa, più viva dalla parte dove va il vento, e fumo chiaro
void Fumi::incendio(const Scena::Incendio& i, double t, V3 vento, double dt) {
    const double k = i.forza(t);
    if (k < 0.04) return;
    if (i.che == Scena::Incendio::Che::termite) return incendiaria(i.p, i.r, k, dt);
    auto id = [&] { return static_cast<std::uint32_t>(caso_.prossimo() >> 33); };
    auto quante = [&](double al_secondo) { const double n = al_secondo * dt; return static_cast<int>(n) + (caso_.uniforme() < n - std::floor(n) ? 1 : 0); };
    if (i.che == Scena::Incendio::Che::benzina) {
        const double r = i.r, alto = std::clamp(0.9 + 0.35 * r, 1.0, 2.6);
        auto dove = [&] { const double g = caso_.uniforme(0, 2 * PI), q = r * std::sqrt(caso_.uniforme()); return i.p + V3{q * std::cos(g), q * std::sin(g), 0.22}; };
        for (int n = quante(std::min(190.0, 44 * r) * k); n-- > 0;) s.push_back({dove(), V3{caso_.uniforme(-0.5, 0.5), caso_.uniforme(-0.5, 0.5), caso_.uniforme(1.8, 4.2) * alto}, 0, caso_.uniforme(0.3, 0.85), 0.16 + 0.03 * r, caso_.uniforme(0.4, 0.7) * alto * 0.7, 1.0, Fumo::fiamma, id()});
        for (int n = quante(std::min(16.0, 4 * r) * k); n-- > 0;) s.push_back({dove() + V3{0, 0, 1.2 * alto}, V3{caso_.uniforme(-0.4, 0.4), caso_.uniforme(-0.4, 0.4), caso_.uniforme(2.5, 4.5)}, -caso_.uniforme(0.1, 0.4), caso_.uniforme(9, 20), 0.5 * alto, caso_.uniforme(2.0, 3.8) * alto * 0.7, 0.95, Fumo::nero, id(), 1.6});
        return;
    }
    const double soffia = norma(vento), verso = std::atan2(vento.y, vento.x);
    auto orlo = [&] {                    // il più della fiamma sta davanti
        double g = caso_.uniforme(-PI, PI);
        if (soffia > 1) g *= caso_.uniforme();
        return i.p + V3{std::cos(verso + g), std::sin(verso + g), 0} * (i.r * caso_.uniforme(0.86, 1.02)) + V3{0, 0, 0.05};
    };
    for (int n = quante(std::min(110.0, 16 * i.r) * k); n-- > 0;) s.push_back({orlo(), vento * 0.15 + V3{0, 0, caso_.uniforme(0.7, 1.7)}, 0, caso_.uniforme(0.2, 0.55), 0.12, caso_.uniforme(0.18, 0.40), 1.0, Fumo::fiamma, id()});
    for (int n = quante(std::min(12.0, 1.6 * i.r) * k); n-- > 0;) s.push_back({orlo() + V3{0, 0, 0.4}, V3{0, 0, caso_.uniforme(1.0, 2.0)}, -0.1, caso_.uniforme(7, 15), 0.45, caso_.uniforme(2.4, 4.6), 0.42, Fumo::grigio, id(), 0.6});
}

}  // namespace kots
