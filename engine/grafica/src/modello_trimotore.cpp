#include "fabbrica.hpp"

// Il Caproni da 450 cavalli: navicella, due travi, tre motori, otto ruote più due. Misure dal trittico [A1], particolari dalla fotografia
// dell'esemplare di Dayton: serbatoi che sporgono dietro ai piloti, radiatori alti, tubo dell'acqua che scavalca il motore, montanti fasciati

namespace kots {

namespace {
const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
std::size_t S(int i) { return static_cast<std::size_t>(i); }

double interpola(const std::vector<Sezione>& z, double x, Sezione& r) {
    if (x >= z.front().x) return r = z.front(), 0;
    for (std::size_t i = 1; i < z.size(); ++i)
        if (x >= z[i].x) {
            const auto &p = z[i - 1], &q = z[i];
            const double t = (p.x - x) / (p.x - q.x);
            return r = {x, misto(p.w, q.w, t), misto(p.su, q.su, t), misto(p.giu, q.giu, t), misto(p.n, q.n, t)}, t;
        }
    return r = z.back(), 1;
}

struct Trimotore {
    Fabbrica& f;
    const Velivolo& a;
    const Scheda& s;
    Modello& m;
    std::vector<Sezione> trave;

    explicit Trimotore(Fabbrica& q) : f(q), a(q.a), s(q.s), m(q.m) {
        const auto& t = s.travi;
        const double w = t.semilarghezza, su = t.z + t.semialtezza, giu = t.z - t.semialtezza, wc = t.semilarghezza_coda, suc = t.z_coda + t.semialtezza_coda, giuc = t.z_coda - t.semialtezza_coda, xf = s.fusoliera.x_fine;
        auto lungo = [&](double x) { return (x + 0.80) / (xf + 0.80); };
        // davanti la trave è bassa, e porta il motore; dietro il montante posteriore sale all'altezza piena
        trave = {{t.x_muso + 0.08, 0.13, 0.08, -0.13, 2.2}, {t.x_muso + 0.02, 0.20, 0.10, -0.26, 2.6}, {t.x_muso - 0.14, w * 0.96, 0.10, -0.38, 4}, {0.50, w, 0.10, giu, 8}, {-0.36, w, 0.11, giu, 8}, {-0.62, w, su - 0.04, giu, 8}, {-0.80, w, su, giu, 8},
                 {t.x_giunto, misto(w, wc, lungo(t.x_giunto)), misto(su, suc, lungo(t.x_giunto)), misto(giu, giuc, lungo(t.x_giunto)), 8}, {xf + 0.10, wc, suc, giuc, 8}, {xf, wc * 0.80, suc - 0.02, giuc + 0.02, 5}};
    }

    // un cerchio di tubo con l'asse dove si vuole
    void cerchio(int parte, Mat mt, V3 c, V3 asse, double R, double r, int n = 26, double da = 0, double quanto = 1) {
        const V3 u = unita(std::abs(asse.x) > 0.8 ? vett(asse, Z) : vett(asse, X)), w = vett(asse, u);
        m.griglia(parte, mt, n, 6, [&](double p, double q) {
            const double g = 2 * PI * (da + quanto * p), h = 2 * PI * q, k = R + r * std::cos(h);
            return c + u * (k * std::cos(g)) + w * (k * std::sin(g)) + asse * (r * std::sin(h));
        }, true);
    }
    void curva(int parte, Mat mt, const std::vector<V3>& p, double r, int n = 7) {
        for (std::size_t i = 0; i + 1 < p.size(); ++i) m.tubo(parte, mt, p[i], p[i + 1], r, r, n, i == 0 || i + 2 == p.size());
        for (std::size_t i = 1; i + 1 < p.size(); ++i) m.ellissoide(parte, mt, p[i], {r, r, r}, 7, 5);
    }
    // un'asta profilata: larga lx nel verso del moto
    void asta(int parte, Mat mt, V3 giu, V3 su, double lx, double ly) {
        const V3 z = unita(su - giu), y = unita(vett(z, X)), x = vett(y, z);
        const int tratti = std::max(2, static_cast<int>(norma(su - giu) / 0.25));
        m.griglia(parte, mt, 9, tratti, [&](double u, double q) {
            const double k = 0.62 + 0.38 * std::sin(PI * std::clamp(q, 0.02, 0.98));       // più grossa in mezzo, dove il carico la piega
            return giu + (su - giu) * q + x * (lx * k * std::cos(2 * PI * u)) + y * (ly * k * std::sin(2 * PI * u));
        });
        for (V3 p : {giu, su}) m.ellissoide(parte, Mat::metallo, p, {0.045, 0.030, 0.022}, 8, 5);
    }

    V3 guscio_trave(double x, double u, int l) const {
        Sezione z;
        interpola(trave, x, z);
        const double g = 2 * PI * u, c = std::cos(g), d = std::sin(g), e = 2 / z.n, h = (z.su - z.giu) / 2;
        return {x, l * s.travi.y - z.w * std::copysign(std::pow(std::abs(c), e), c), (z.su + z.giu) / 2 + h * std::copysign(std::pow(std::abs(d), e), d)};
    }
    double fondo_trave(double x) const { Sezione z; interpola(trave, x, z); return z.giu; }
    double cima_trave(double x) const { Sezione z; interpola(trave, x, z); return z.su; }

    void navicella() {
        const auto& q = s.fusoliera;
        const double w = q.semilarghezza, x0 = f.sez.front().x, x1 = s.travi.x_navicella;
        const int prua = a.id.prua, abit = a.id.abitacolo, fus = a.id.fus, cast = a.id.castello;
        m.griglia(prua, Mat::fusoliera, 28, 3, [&](double u, double k) { const V3 p = f.guscio(x0, u), c{x0 + 0.035, 0, (f.sez.front().su + f.sez.front().giu) / 2}; return c + (p - c) * (0.02 + 0.98 * k); });
        f.tronco(prua, Mat::fusoliera, x0, q.x_abitacolo), f.tronco(abit, Mat::fusoliera, q.x_abitacolo, q.x_posteriore), f.tronco(fus, Mat::fusoliera, q.x_posteriore, x1 + 1.15), f.tronco(cast, Mat::fusoliera, x1 + 1.15, x1);
        m.griglia(cast, Mat::fusoliera, 28, 2, [&](double u, double k) { const V3 p = f.guscio(x1, u), c{x1 - 0.02, 0, -0.04}; return p + (c - p) * (0.98 * k); });
        const struct { int parte; double da, a; } tratti[]{{prua, x0 - 0.10, q.x_abitacolo}, {abit, q.x_abitacolo, q.x_posteriore}, {fus, q.x_posteriore, x1 + 1.15}, {cast, x1 + 1.15, x1 + 0.10}};
        for (const auto& t : tratti) {
            for (double x = t.da - 0.05; x > t.a; x -= 0.42)
                m.griglia(t.parte, Mat::scheletro, 20, 1, [&](double u, double r) { const V3 p = f.guscio(x, u), c{x, 0, 0}; return c + (p - c) * (0.965 - 0.07 * r); }, false, true);
            for (double u : {0.125, 0.375, 0.625, 0.875})       // i quattro longheroni di frassino, agli angoli
                m.griglia(t.parte, Mat::legno, 1, 5, [&](double r, double k) { const double x = misto(t.da, t.a, k); const V3 p = f.guscio(x, u + 0.010 * (r - 0.5)), c{x, 0, 0}; return c + (p - c) * 0.955; }, false, true);
        }
        // il pavimento, la pedaliera e la paratia davanti ai piloti, coi pochi strumenti
        m.griglia(prua, Mat::legno, 2, 4, [&](double u, double k) { const double x = misto(q.x_abitacolo, 3.02, k); return V3{x, (2 * u - 1) * f.taglio(x).w * 0.90, -0.36}; });
        m.griglia(abit, Mat::legno, 2, 4, [&](double u, double k) { const double x = misto(1.05, q.x_abitacolo, k); return V3{x, (2 * u - 1) * w * 0.94, -0.36}; });
        const double xq = q.x_abitacolo + 0.02;
        auto tavola = [&](double u, double k) {      // gli angoli in alto seguono la curva del dorso
            const double y = (u - 0.5) * 1.84 * w, alto = f.taglio(xq).su * std::pow(std::max(0.0, 1 - std::pow(std::abs(y) / w, 8)), 1 / 8.0) - 0.012;
            return V3{xq, y, 0.24 + (alto - 0.24) * k};
        };
        m.griglia(abit, Mat::cofano, 14, 3, tavola, true);
        m.griglia(prua, Mat::legno, 14, 3, [&](double u, double k) { return tavola(u, k) + V3{0.02, 0, 0}; });
        for (const auto& [px, py, r] : {std::array<double, 3>{520, 448, 34}, {590, 448, 34}, {660, 448, 34}, {428, 456, 38}, {352, 444, 23}, {722, 434, 22}, {940, 446, 24}, {786, 434, 19}, {829, 434, 19}, {872, 434, 19}, {786, 480, 19}, {829, 480, 19}, {872, 480, 19}}) {      // dove li disegna la cabina
            const double y = q.y_pilota - (px - 480) / 940, z = 0.34 + (474 - py) / 640;
            m.tubo(abit, r > 30 && r < 36 ? Mat::arma : Mat::metallo, {xq, y, z}, {xq - 0.022, y, z}, r / 940, r / 940, 14);
        }
        for (int l : {1, -1}) {        // due sedili di lamiera lavorata, due volantini sulle loro colonne
            const int sed = a.trova(l > 0 ? "seggiolino" : "seggiolino del secondo pilota");
            const double y = l * q.y_pilota, xs = q.x_abitacolo - 0.52;
            m.scatola(sed, Mat::cuoio, {xs - 0.02, y, -0.055}, X, Y, Z, {0.19, 0.19, 0.035}), m.scatola(sed, Mat::cofano, {xs - 0.22, y, 0.18}, unita(V3{1, 0, 0.12}), Y, unita(V3{-0.12, 0, 1}), {0.012, 0.21, 0.26});
            m.scatola(sed, Mat::legno, {xs - 0.02, y, -0.23}, X, Y, Z, {0.17, 0.17, 0.13});
            const V3 piede{xs + 0.62, y, -0.35}, testa{xs + 0.40, y, 0.26}, asse = unita(V3{-0.80, 0, 0.60});
            m.tubo(abit, Mat::metallo, piede, testa, 0.018, 0.016, 8);
            cerchio(abit, Mat::legno, testa + asse * 0.035, asse, 0.165, 0.014, 24);
            for (int k = 0; k < 4; ++k) { const double g = k * PI / 2 + PI / 4; const V3 e = Y * std::cos(g) + vett(asse, Y) * std::sin(g); m.tubo(abit, Mat::metallo, testa + asse * 0.02, testa + asse * 0.035 + e * 0.16, 0.007, 0.007, 5); }
        }
        // il traguardo di puntamento: un tubo verticale fuori dal fianco destro, con la ruota graduata [foto 184-1]
        const V3 t0{q.x_abitacolo - 0.28, -(w + 0.10), 0.02};
        m.tubo(abit, Mat::metallo, t0, t0 + Z * 0.62, 0.022, 0.022, 9), m.tubo(abit, Mat::arma, t0 + V3{0.01, 0, 0.60}, t0 + V3{-0.09, 0, 0.66}, 0.022, 0.026, 8), m.tubo(abit, Mat::arma, t0 + V3{0, 0, 0.03}, t0 + V3{0, 0, -0.10}, 0.034, 0.028, 9);
        cerchio(abit, Mat::metallo, t0 + V3{0.02, -0.03, 0.36}, Y, 0.095, 0.007, 20), m.tubo(abit, Mat::metallo, t0 + V3{0.02, -0.05, 0.36}, t0 + V3{0.02, 0.0, 0.36}, 0.020, 0.020, 8);
        for (double z : {0.10, 0.40}) m.tubo(abit, Mat::metallo, t0 + Z * z, {t0.x, -w + 0.01, t0.z + z}, 0.010, 0.010, 6);
        // i due puntoni d'acciaio che dal muso salgono alla testa dei montanti davanti
        const double xm = s.superiore.x_attacco - s.superiore.longheroni.front() * s.superiore.corda;
        for (int l : {1, -1}) m.tubo(fus, Mat::cofano, {xm, l * 1.04 * w, s.superiore.z - 0.04}, {3.00, l * (f.taglio(3.0).w + 0.01), 0.10}, 0.020, 0.020, 7), m.tubo(prua, Mat::metallo, {3.00, l * (f.taglio(3.0).w - 0.02), 0.10}, {3.00, l * (f.taglio(3.0).w + 0.035), 0.10}, 0.034, 0.030, 8);
        // un passamano lungo l'orlo dei posti
        for (int l : {1, -1}) m.tubo(abit, Mat::cuoio, {1.08, l * (w - 0.015), f.taglio(1.08).su - 0.004}, {q.x_abitacolo, l * (w - 0.015), f.taglio(q.x_abitacolo).su - 0.004}, 0.020, 0.020, 7);
    }

    void travi() {
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, t = a.id.trave[k], c = a.id.codetta[k];
            const double x0 = trave.front().x, xg = s.travi.x_giunto, xf = s.fusoliera.x_fine, y = l * s.travi.y;
            auto pelle = [&](int parte, double da, double a_) {
                const int nv = std::max(2, static_cast<int>(std::ceil((da - a_) / 0.20)));
                m.griglia(parte, Mat::fusoliera, 28, nv, [&](double u, double q) { return guscio_trave(misto(da, a_, q), u, l); });
            };
            m.griglia(t, Mat::fusoliera, 28, 3, [&](double u, double q) { const V3 p = guscio_trave(x0, u, l), o{x0 + 0.02, y, -0.02}; return o + (p - o) * (0.02 + 0.98 * q); });
            pelle(t, x0, 0.50), pelle(t, 0.50, -0.36), pelle(t, -0.36, -0.80), pelle(t, -0.80, xg), pelle(c, xg, xf + 0.10), pelle(c, xf + 0.10, xf);
            m.griglia(c, Mat::fusoliera, 28, 1, [&](double u, double q) { const V3 p = guscio_trave(xf, u, l), o{xf - 0.01, y, s.travi.z_coda}; return p + (o - p) * (0.98 * q); });
            const struct { int parte; double da, a; } tratti[]{{t, x0 - 0.30, xg}, {c, xg, xf + 0.15}};
            for (const auto& q : tratti) {
                for (double x = q.da - 0.05; x > q.a; x -= 0.46) m.griglia(q.parte, Mat::scheletro, 20, 1, [&](double u, double r) { const V3 p = guscio_trave(x, u, l), o{x, y, (fondo_trave(x) + cima_trave(x)) / 2}; return o + (p - o) * (0.96 - 0.12 * r); }, false, true);
                for (double u : {0.125, 0.375, 0.625, 0.875}) m.griglia(q.parte, Mat::legno, 1, 8, [&](double r, double k_) { const double x = misto(q.da, q.a, k_); const V3 p = guscio_trave(x, u + 0.012 * (r - 0.5), l), o{x, y, (fondo_trave(x) + cima_trave(x)) / 2}; return o + (p - o) * 0.95; }, false, true);
            }
            for (int g : {1, -1}) m.scatola(t, Mat::legno, {0.28, y + g * 0.175, 0.115}, X, Y, Z, {0.62, 0.030, 0.040});       // le due travette che reggono il motore
        }
    }

    // Isotta-Fraschini V.4B: sei cilindri a coppie nelle loro camicie d'acqua, l'asse a camme in testa coi bilancieri scoperti
    void motore(int n) {
        const auto& sd = a.sede_n(n);
        const int mo = a.parte_motore(n), av = sd.spinge ? -1 : 1, ra = sd.radiatore;
        const V3 o = sd.dove;
        auto P = [&](double u, double v, double w) { return o + V3{av * u, av * v, w}; };
        m.scatola(mo, Mat::metallo, P(0, 0, 0.045), X, Y, Z, {0.49, 0.145, 0.105}), m.ellissoide(mo, Mat::metallo, P(-0.02, 0, -0.07), {0.46, 0.125, 0.155}, 14, 7);
        m.scatola(mo, Mat::metallo, P(0, 0, 0.055), X, Y, Z, {0.50, 0.205, 0.016});                                         // le zampe, sulle travette
        for (int b = 0; b < 3; ++b) {
            const double u = 0.315 - 0.315 * b;
            for (double g : {0.073, -0.073}) {
                m.tubo(mo, Mat::cilindro, P(u + g, 0, 0.145), P(u + g, 0, 0.565), 0.076, 0.076, 12), m.ellissoide(mo, Mat::cilindro, P(u + g, 0, 0.565), {0.076, 0.076, 0.030}, 12, 5);
                m.tubo(mo, Mat::metallo, P(u + g, 0, 0.150), P(u + g, 0, 0.175), 0.086, 0.086, 12);
                for (double e : {-0.034, 0.034}) m.tubo(mo, Mat::metallo, P(u + g + e, 0, 0.57), P(u + g + e, 0, 0.645), 0.011, 0.011, 6), m.scatola(mo, Mat::radiatore, P(u + g + e, 0.026 * (e > 0 ? 1 : -1), 0.665), X, Y, Z, {0.009, 0.044, 0.011});
                m.tubo(mo, Mat::radiatore, P(u + g, -0.060, 0.515), P(u + g, -0.145, 0.545), 0.026, 0.027, 8);              // scarichi corti, uno per cilindro, voltati all'indietro
                m.tubo(mo, Mat::radiatore, P(u + g, -0.145, 0.545), o + V3{av * (u + g) - 0.085, -av * 0.205, 0.580}, 0.027, 0.029, 8, false);
                m.tubo(mo, Mat::metallo, P(u + g, 0.060, 0.500), P(u + g, 0.120, 0.480), 0.023, 0.023, 7);                   // aspirazione, dall'altra parte
                m.tubo(mo, Mat::metallo, P(u + g, 0.055, 0.42), P(u + g, 0.115, 0.27), 0.0045, 0.0045, 4, false);
            }
            m.scatola(mo, Mat::cilindro, P(u, 0, 0.36), X, Y, Z, {0.072, 0.070, 0.20});                                      // la camicia unisce i due
        }
        m.tubo(mo, Mat::metallo, P(0.45, 0.120, 0.480), P(-0.45, 0.120, 0.480), 0.028, 0.028, 9), m.tubo(mo, Mat::metallo, P(0, 0.125, 0.470), P(0, 0.165, 0.20), 0.032, 0.040, 9), m.ellissoide(mo, Mat::metallo, P(0, 0.170, 0.18), {0.065, 0.050, 0.055}, 10, 6);
        m.tubo(mo, Mat::radiatore, P(0.46, 0, 0.695), P(-0.50, 0, 0.695), 0.020, 0.020, 9);                                  // l'asse a camme, ottone e acciaio
        m.tubo(mo, Mat::metallo, P(-0.50, 0, 0.70), P(-0.50, 0, 0.14), 0.024, 0.024, 8), m.ellissoide(mo, Mat::metallo, P(-0.50, 0, 0.705), {0.040, 0.036, 0.034}, 9, 6);
        for (int g : {1, -1}) m.scatola(mo, Mat::arma, P(-0.47, g * 0.115, 0.20), X, Y, Z, {0.045, 0.035, 0.050});           // i due magneti
        const auto& mz = a.parti[S(a.mozzo_n(n))];
        m.tubo(mo, Mat::metallo, P(0.48, 0, 0), mz.cg, 0.060, 0.040, 10);
        // il radiatore: nido d'ape davanti e dietro, fianchi e vaschette di lamiera, e lo zoccolo di legno
        const auto& r = a.parti[S(ra)];
        const V3 c = r.cg, e = r.semi;
        for (int g : {1, -1}) m.griglia(ra, Mat::radiatore, 5, 9, [&](double u, double k) { return c + V3{g * e.x * 0.94, (2 * u - 1) * (e.y - 0.014), (2 * k - 1) * (e.z - 0.03)}; }, g < 0);
        for (int l : {1, -1}) m.scatola(ra, Mat::cofano, c + Y * (l * (e.y - 0.006)), X, Y, Z, {e.x + 0.004, 0.010, e.z}), m.scatola(ra, Mat::cofano, c + Z * (l * (e.z - 0.018)), X, Y, Z, {e.x + 0.006, e.y + 0.006, 0.024});
        m.tubo(ra, Mat::metallo, c + V3{0, 0.06, e.z}, c + V3{0, 0.06, e.z + 0.045}, 0.028, 0.024, 8);
        const double base = n == 0 ? s.fusoliera.semialtezza : cima_trave(c.x), piede = c.z - e.z;
        const int regge = r.genitore;
        if (n == 0) for (int l : {1, -1}) for (double x : {-0.05, 0.05}) m.tubo(regge, Mat::metallo, {c.x + x, l * 0.17, base - 0.01}, {c.x + x, l * 0.17, piede}, 0.011, 0.011, 6);
        else m.scatola(regge, Mat::legno, {c.x, c.y, (base + piede) / 2}, X, Y, Z, {e.x + 0.02, e.y * 0.86, (piede - base) / 2 + 0.004});
        // l'acqua calda esce davanti, scavalca il motore in un tubo d'ottone e va in cima al radiatore; torna dal basso alla pompa
        const V3 cima = c + V3{av * (n == 0 ? -1.0 : 1.0) * e.x, 0.05, e.z - 0.06};
        curva(ra, Mat::radiatore, {P(0.43, 0.02, 0.60), P(0.50, 0.03, 0.72), P(0.46, 0.035, 0.83), P(0.30, 0.04, 0.875), {misto(o.x, cima.x, 0.55), misto(o.y, cima.y, 0.55), misto(o.z + 0.90, cima.z, 0.55)}, cima}, 0.024, 8);
        const V3 sotto = c + V3{0, -0.10, -e.z + 0.03};
        curva(ra, Mat::metallo, {sotto, sotto + V3{av * (n == 0 ? -0.12 : 0.12), 0, -0.10}, {misto(sotto.x, P(-0.50, 0, 0).x, 0.6), misto(sotto.y, o.y - av * 0.10, 0.7), o.z + (n == 0 ? 0.50 : 0.36)}, P(-0.50, -0.10, 0.12)}, 0.018, 7);
        // il cofano: solo un muso di lamiera sotto i cilindri, per gli esterni
        const int cof = a.trova("cofano del motore " + sd.nome);
        if (n > 0) m.griglia(cof, Mat::cofano, 14, 5, [&](double u, double k) {
            const double g = PI * (1 + u), x = misto(o.x + 0.52, o.x - 0.10, k), R = misto(0.62, 1.0, std::sqrt(k));
            return V3{x, o.y + 0.272 * R * std::copysign(std::pow(std::abs(std::cos(g)), 0.45), std::cos(g)), 0.085 - 0.525 * R * std::pow(std::abs(std::sin(g)), 0.45)};
        });
        else m.griglia(cof, Mat::cofano, 14, 5, [&](double u, double k) {
            const double g = PI * (1 + u), x = misto(o.x + 0.42, o.x - 0.40, k); const Sezione t = f.taglio(x);
            return V3{x, (t.w + 0.006) * std::copysign(std::pow(std::abs(std::cos(g)), 0.45), std::cos(g)), t.su + 0.02 - (0.24 - 0.08 * k) * std::pow(std::abs(std::sin(g)), 0.45)};
        });
        // l'elica
        m.tubo(a.mozzo_n(n), Mat::metallo, mz.cg - X * 0.075, mz.cg + X * 0.075, 0.085, 0.085, 12);
        for (int g : {1, -1}) { for (int k = 0; k < 8; ++k) { const double q = k * PI / 4; m.tubo(a.mozzo_n(n), Mat::arma, mz.cg + V3{g * 0.07, 0.060 * std::cos(q), 0.060 * std::sin(q)}, mz.cg + V3{g * 0.090, 0.060 * std::cos(q), 0.060 * std::sin(q)}, 0.009, 0.009, 5); } }
        for (int k = 0; k < 2; ++k) {
            const double R = s.motore.diametro_elica / 2, g = k ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.pale_n(n)[S(k)], Mat::pala, 5, 14, [&](double u, double q) {
                    const double t = R * (0.05 + 0.95 * q), corda = 0.225 * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.60) / 0.40, 3.0))) * misto(0.55, 1.0, liscio(0, 0.45, q));
                    const double p = std::atan2(0.52 * R, t), h = (u - 0.5) * corda + 0.03 * std::sin(PI * q), sp = (su ? 1 : -1) * 0.034 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    return mz.cg + V3{h * std::sin(p) + sp * std::cos(p), g * (-h * std::cos(p) + sp * std::sin(p)), g * t};
                }, su == (k == 0));
        }
    }

    void serbatoi() {
        for (const auto& t : a.serbatoi) {
            const auto& p = a.parti[S(t.parte)];
            const V3 c = p.cg, e = p.semi;
            auto giro = [&](double x, double u, double k) { const double g = 2 * PI * u; return V3{x, c.y + k * e.y * std::copysign(std::pow(std::abs(std::cos(g)), 0.62), std::cos(g)), c.z + k * e.z * std::copysign(std::pow(std::abs(std::sin(g)), 0.62), std::sin(g))}; };
            m.griglia(t.parte, Mat::cofano, 26, 4, [&](double u, double k) { return giro(c.x + e.x * (1 - 2 * k), u, 1); });
            for (int g : {1, -1}) m.griglia(t.parte, Mat::cofano, 26, 2, [&](double u, double k) { return giro(c.x + g * (e.x + 0.02 * (1 - k)), u, 0.02 + 0.98 * k); }, g < 0);
            for (double x : {-0.62, 0.0, 0.62}) m.griglia(t.parte, Mat::metallo, 26, 1, [&](double u, double k) { return giro(c.x + e.x * x + 0.018 * (2 * k - 1), u, 1.012); });      // le fasce
            m.tubo(t.parte, Mat::metallo, c + V3{0.10, 0, e.z - 0.01}, c + V3{0.10, 0, e.z + 0.04}, 0.036, 0.032, 10);
            for (double x : {-0.62, 0.62}) m.scatola(a.id.fus, Mat::legno, {c.x + e.x * x, c.y, s.fusoliera.semialtezza * 0.05}, X, Y, Z, {0.030, e.y * 0.98, 0.030});
        }
        for (int n = 0; n < a.quanti_motori(); ++n) {
            const auto& p = a.parti[S(a.sede_n(n).olio)];
            m.scatola(a.sede_n(n).olio, Mat::metallo, p.cg, p.ax, p.ay, p.az, p.semi, true);
        }
    }

    void coda() {
        const auto& c = s.coda;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, z = c.z_stabilizzatore;
        for (int l : {1, -1}) {
            const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
            for (bool su : {true, false}) {
                const double e = su ? 1 : -1;
                m.griglia(st, Mat::coda, 6, 28, [&](double u, double k) {      // il bordo d'entrata finisce prima: l'estremità va di sbieco verso dietro, come le ali
                    const double y = b * k, le = x0 - std::max(0.0, y - (b - 0.42)) / 0.42 * c.corda_stabilizzatore * 0.94, sp = 0.040 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.62 + 0.03, 0.0, 1.0))));
                    return V3{misto(le, xc, u), l * y, z + e * sp};
                }, su == (l > 0));
                m.griglia(eq, Mat::coda, 4, 28, [&](double u, double k) {
                    const double y = 0.02 + (b + 0.02 - 0.02) * k, t = std::clamp((y - b + 0.30) / 0.32, 0.0, 1.0), fondo = c.corda_equilibratore * (1 - 0.55 * (1 - std::sqrt(std::max(0.0, 1 - t * t))));
                    return V3{xc - 0.012 - fondo * u, l * y, z + e * 0.026 * (1 - 0.92 * u)};
                }, su == (l > 0));
            }
            for (double y = 0.27; y < b; y += 0.27)
                m.griglia(st, Mat::scheletro, 5, 1, [&](double u, double k) { return V3{misto(x0 - 0.03, xc, u), l * y, z + (2 * k - 1) * 0.030}; }, false, true);
            for (double x : {x0 - 0.12, xc + 0.04}) m.griglia(st, Mat::legno, 1, 6, [&](double u, double k) { return V3{x, l * (b - 0.45) * k, z + (2 * u - 1) * 0.030}; }, false, true);
            for (int e : {1, -1}) for (double y : {s.travi.y + 0.10}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * y, z}, {xc - 0.030, l * y, z + e * 0.15}, 0.013, 0.005, 5);
            // due puntoni reggono ogni estremità del piano dalla coda della trave
            for (double x : {x0 - 0.12, xc + 0.04}) m.tubo(st, Mat::metallo, {x, l * (s.travi.y + 1.05), z - 0.03}, {x - 0.05, l * (s.travi.y + s.travi.semilarghezza_coda), fondo_trave(x) + 0.05}, 0.013, 0.013, 6);
        }
        // tre timoni a trapezio, tutti mobili: il punto più basso è dove passa il palo
        static constexpr double SAGOMA[][2]{{0.00, 0.27}, {0.03, 0.62}, {0.09, 0.955}, {0.17, 1.0}, {0.72, 1.0}, {0.93, 0.965}, {0.985, 0.62}, {1.0, 0.235}, {0.66, 0.115}, {0.36, 0.0}, {0.18, 0.13}};
        constexpr int NS = 11;
        const char* quale[]{"timone sinistro", "timone centrale", "timone destro"};
        for (int j = 0; j < 3; ++j) {
            const int t = a.trova(quale[j]);
            const double y = (1 - j) * s.travi.y, xa = c.x_deriva + 0.14 * c.corda_timone, zb = z + 0.05;
            auto orlo = [&](double u) { const double q = u * NS; const int i = static_cast<int>(q) % NS, k = (i + 1) % NS; const double w = q - std::floor(q); return V3{xa - c.corda_timone * misto(SAGOMA[i][0], SAGOMA[k][0], w), y, zb + c.altezza * misto(SAGOMA[i][1], SAGOMA[k][1], w)}; };
            const V3 centro{xa - c.corda_timone * 0.48, y, zb + c.altezza * 0.56};
            for (int l : {1, -1})
                m.griglia(t, Mat::timone, NS * 3, 4, [&](double u, double k) { const V3 p = orlo(u); return centro + (p - centro) * (0.01 + 0.99 * k) + Y * (l * 0.022 * std::sqrt(std::max(0.0, 1 - k * k * 0.98))); }, l > 0);
            const double xp = c.x_deriva;
            m.tubo(t, Mat::metallo, {xp, y, zb + c.altezza * 0.12}, {xp, y, zb + c.altezza * 0.97}, 0.016, 0.012, 7);
            const int regge = a.parti[S(t)].genitore;
            m.tubo(regge, Mat::metallo, {xp, y, z - 0.02}, {xp, y, zb + c.altezza * 0.12}, 0.020, 0.020, 8);
            for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xp - 0.02, y, z + 0.30}, {xp - 0.02, y + l * 0.16, z + 0.30}, 0.012, 0.005, 5);
            for (int l : {1, -1}) m.tubo(regge, Mat::metallo, {xp + 0.02, y, zb + c.altezza * 0.10}, {xp + 0.45, y + l * 0.30, z + 0.03}, 0.010, 0.010, 6);
        }
        for (int l : {1, -1}) {        // i pattini: lunghi, curvi, di frassino, sotto le code delle travi
            const int p = a.trova(std::string("pattino di coda") + (l > 0 ? " sinistro" : " destro"));
            const double y = l * s.travi.y, xf = s.fusoliera.x_fine, zt = s.carrello.z_pattino;
            const V3 v[]{{xf + 1.45, y, fondo_trave(xf + 1.45) - 0.05}, {xf + 1.05, y, fondo_trave(xf + 1.05) - 0.16}, {xf + 0.72, y, zt + 0.16}, {xf + 0.48, y, zt + 0.02}, {xf + 0.25, y, zt}, {xf + 0.02, y, zt + 0.06}};
            for (int k = 0; k < 5; ++k) m.tubo(p, Mat::legno, v[k], v[k + 1], 0.028, 0.027, 8), m.ellissoide(p, Mat::legno, v[k + 1], {0.027, 0.027, 0.027}, 7, 5);
            m.tubo(p, Mat::metallo, v[3] + V3{0.03, 0, -0.008}, v[4] + V3{0, 0, -0.008}, 0.030, 0.030, 8);
            for (int g : {1, -1}) m.tubo(p, Mat::metallo, v[2] + V3{0.05, 0, 0}, {xf + 0.55, y + g * 0.10, fondo_trave(xf + 0.55) + 0.02}, 0.012, 0.012, 6);
            m.tubo(p, Mat::gomma, v[0] - Y * 0.05, v[0] + Y * 0.05, 0.034, 0.034, 9), m.tubo(p, Mat::metallo, v[0], {v[0].x, y, fondo_trave(v[0].x) + 0.02}, 0.020, 0.020, 7);
        }
    }

    // una ruota a raggi, scoperta: copertone, cerchio, mozzo e raggi incrociati
    void ruota(int k, V3 c, double r, double largo) {
        m.griglia(k, Mat::gomma, 26, 7, [&](double u, double q) { const double g = 2 * PI * u, h = 2 * PI * q, R = r - largo + largo * std::cos(h); return c + V3{R * std::cos(g), largo * std::sin(h), R * std::sin(g)}; }, true);
        m.griglia(k, Mat::metallo, 26, 1, [&](double u, double q) { const double g = 2 * PI * u, R = r - 2 * largo + 0.006; return c + V3{R * std::cos(g), (2 * q - 1) * largo * 0.62, R * std::sin(g)}; });
        m.tubo(k, Mat::metallo, c - Y * 0.075, c + Y * 0.075, 0.034, 0.034, 9);
        for (int l : {1, -1})
            for (int i = 0; i < 18; ++i) {
                const double g = 2 * PI * (i + (l > 0 ? 0.0 : 0.5)) / 18, h = g + (i % 2 ? 0.55 : -0.55), R = r - 2 * largo;
                m.tubo(k, Mat::disco, c + V3{0.032 * std::cos(h), l * 0.066, 0.032 * std::sin(h)}, c + V3{R * std::cos(g), l * largo * 0.4, R * std::sin(g)}, 0.0026, 0.0026, 3, false);
            }
    }
    void carrello() {
        const auto& c = s.carrello;
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, g = a.id.gamba[k];
            const double y = l * s.travi.y, L = c.semicarreggiata;
            const V3 o{c.x, y, c.z_asse};
            for (double x : {0.52, -0.62}) for (int e : {1, -1}) {       // quattro gambe profilate per carrello, a due a due verso l'asse
                const V3 su{c.x + x, y + e * 0.19, fondo_trave(c.x + x) + 0.03}, giu = o + V3{x > 0 ? 0.045 : -0.045, e * 0.16, 0.05};
                asta(g, Mat::metallo, giu, su, 0.046, 0.020);
            }
            m.tubo(g, Mat::metallo, o + V3{0, 0.18, 0.05}, o + V3{0, -0.18, 0.05}, 0.030, 0.030, 9);
            const int as = a.trova(std::string("asse") + (l > 0 ? " sinistro" : " destro"));
            m.tubo(as, Mat::metallo, o - Y * (L + 0.24), o + Y * (L + 0.24), 0.026, 0.026, 9);
            for (int e : {1, -1}) m.tubo(as, Mat::gomma, o + V3{0, e * 0.11, 0.02}, o + V3{0, e * 0.21, 0.02}, 0.062, 0.062, 11);
            for (int e : {1, -1}) {
                const int r = a.trova(std::string("ruote") + (l > 0 ? " sinistre" : " destre") + (e > 0 ? " esterne" : " interne"));
                const V3 q = a.parti[S(r)].cg;
                for (double d : {-0.095, 0.095}) ruota(r, q + Y * d, c.raggio_ruota, 0.036);
            }
        }
        const int g = a.trova("gamba di prua");      // due montanti fasciati e due saette, fino al ruotino doppio
        const V3 o{c.x_prua, 0, c.z_prua};
        for (int l : {1, -1}) {
            asta(g, Mat::legno, o + V3{0, l * 0.13, 0.04}, {c.x_prua - 0.03, l * 0.27, f.sotto(c.x_prua - 0.03, 0.15) + 0.03}, 0.030, 0.022);
            asta(g, Mat::legno, o + V3{-0.05, l * 0.13, 0.05}, {c.x_prua - 1.05, l * 0.36, f.sotto(c.x_prua - 1.05, 0.30) + 0.03}, 0.028, 0.021);
            const int r = a.trova(std::string("ruota di prua") + (l > 0 ? " sinistra" : " destra"));
            ruota(r, a.parti[S(r)].cg, c.raggio_prua, 0.032);
        }
        m.tubo(g, Mat::metallo, o - Y * 0.32, o + Y * 0.32, 0.020, 0.020, 8);
        for (int l : {1, -1}) {        // il pattino ricurvo davanti alle ruote di prua
            const V3 v[]{{c.x_prua + 0.10, l * 0.20, f.sotto(c.x_prua, 0.1) + 0.02}, {c.x_prua + 0.38, l * 0.20, -0.70}, {c.x_prua + 0.44, l * 0.20, -1.05}, {c.x_prua + 0.36, l * 0.20, -1.38}, {c.x_prua + 0.02, l * 0.19, c.z_prua - 0.03}};
            V3 prima = v[0];
            for (int k = 1; k <= 16; ++k) {        // una curva sola
                const double q = k / 4.0, h = q - std::floor(std::min(q, 3.999));
                const int i = std::min(3, static_cast<int>(q));
                const V3 p0 = v[std::max(0, i - 1)], p1 = v[i], p2 = v[i + 1], p3 = v[std::min(4, i + 2)], p = (p1 * 2 + (p2 - p0) * h + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * (h * h) + (p1 * 3 - p0 - p2 * 3 + p3) * (h * h * h)) * 0.5;
                m.tubo(g, Mat::metallo, prima, p, 0.016, 0.016, 7, false), prima = p;
            }
        }
    }

    void montanti() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            const int k = static_cast<int>(i);
            if (p.tipo != Tipo::montante && p.tipo != Tipo::cabana) continue;
            const V3 su = p.cg + p.az * (p.semi.z - 0.035), giu = p.cg - p.az * p.semi.z;
            if (p.tipo == Tipo::montante) asta(k, Mat::legno, giu, su, 0.058, 0.026);
            else if (p.nome.starts_with("montante della trave")) {       // sulle travi ce ne sono due, che in alto si toccano: il motore ci passa in mezzo [trittico, vista di fronte]
                for (int e : {1, -1}) asta(k, Mat::legno, {giu.x, giu.y + e * (s.travi.semilarghezza - 0.02), giu.z - (cima_trave(giu.x) < giu.z - 0.05 ? giu.z - cima_trave(giu.x) : 0.0)}, su + V3{0, e * 0.055, 0}, 0.046, 0.022);
            } else asta(k, Mat::legno, giu - Z * 0.06, su, 0.046, 0.022);
        }
    }

    void armi_e_gabbia() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            const int k = static_cast<int>(i);
            if (p.tipo != Tipo::arma) continue;
            const Arma* w = nullptr;
            for (const auto& q : a.armi) if (q.parte == k) w = &q;
            if (!w) continue;
            f.mitraglia(k, w->perno + X * w->raggio, X, Z, true, true);
            const double R = w->raggio;
            if (w->posto == 1) {       // il cerchio di prua, di lamiera forata, su sei puntoni
                const double zr = w->perno.z - 0.100;
                m.anello(a.id.prua, Mat::metallo, {w->perno.x, 0, zr}, R, 0.017);
                for (int g = 0; g < 6; ++g) { const double q = PI * (g + 0.5) / 3; m.tubo(a.id.prua, Mat::metallo, {w->perno.x + R * std::cos(q), R * std::sin(q), zr}, {w->perno.x + (R + 0.04) * std::cos(q), (R + 0.06) * std::sin(q), f.taglio(w->perno.x + (R + 0.04) * std::cos(q)).su - 0.02}, 0.011, 0.011, 6); }
            } else {                   // la gabbia: piattaforma, quattro ritti, traversi, rete verso l'elica, il cerchio in cima
                const int c = a.id.castello;
                const double x = w->perno.x, zp = 0.76, zr = w->perno.z - 0.100, xa = x + 0.36, xd = x - 0.33, y0 = 0.30;
                m.scatola(c, Mat::legno, {x, 0, zp}, X, Y, Z, {0.34, 0.27, 0.014});
                for (int l : {1, -1}) for (double xx : {xa, xd}) {
                    const double xt = xx > x ? x + 0.26 : x - 0.26;
                    m.tubo(c, Mat::metallo, {xx, l * y0, 0.16}, {xx, l * y0, zp}, 0.015, 0.015, 7), m.tubo(c, Mat::metallo, {xx, l * y0, zp}, {xt, l * 0.24, zr}, 0.015, 0.013, 7);
                }
                for (int h = 0; h < 3; ++h) {
                    const double t = (h + 1) / 3.6, z = misto(zp, zr, t), xi = misto(xa, x + 0.26, t), xj = misto(xd, x - 0.26, t), yy = misto(y0, 0.24, t);
                    for (int l : {1, -1}) m.tubo(c, Mat::metallo, {xi, l * yy, z}, {xj, l * yy, z}, 0.010, 0.010, 6);
                    m.tubo(c, Mat::metallo, {xj, yy, z}, {xj, -yy, z}, 0.010, 0.010, 6);
                }
                for (int g = 0; g < 9; ++g) {     // la rete, dalla parte dell'elica
                    const double y = -0.24 + 0.06 * g;
                    m.tubo(c, Mat::metallo, {xd, y * 1.2, zp - 0.30}, {misto(xd, x - 0.26, 0.55), y, misto(zp, zr, 0.55)}, 0.0035, 0.0035, 3, false);
                    if (g < 8) m.tubo(c, Mat::metallo, {xd, -y0 * 0.96, zp - 0.28 + 0.10 * g}, {xd, y0 * 0.96, zp - 0.28 + 0.10 * g}, 0.0035, 0.0035, 3, false);
                }
                m.anello(c, Mat::metallo, {x, 0, zr}, R, 0.016);
                for (int l : {1, -1}) m.tubo(c, Mat::metallo, {x + 0.26, l * 0.24, zr}, {s.superiore.x_attacco - s.superiore.longheroni.back() * s.superiore.corda, l * 0.40, s.superiore.z + 0.05}, 0.012, 0.012, 6);
            }
        }
        for (std::size_t i = 0; i < a.parti.size(); ++i)       // le cassette dei caricatori, ai piedi di chi spara
            if (const auto& p = a.parti[i]; p.tipo == Tipo::munizioni && p.nome != "rastrelliera delle bombe") m.scatola(static_cast<int>(i), Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
    }

    void bombe() {
        const auto& b = s.bombe;
        const int k = a.trova("rastrelliera delle bombe");
        const double ventre = s.inferiore.z - 0.055, z = b.z;
        for (int j : {0, 1}) for (double d : {-0.16, 0.16}) {     // due file di cinque, di traverso sotto l'ala bassa
            const double x = b.x + (j ? -0.46 : 0.46) + d;
            const double w = b.quante > 10 ? 0.80 : 0.56;
            m.tubo(k, Mat::metallo, {x, -w, z + 0.095}, {x, w, z + 0.095}, 0.012, 0.012, 6);
            for (int l : {1, -1}) m.tubo(k, Mat::metallo, {x, l * (w - 0.02), z + 0.095}, {x, l * (w - 0.02), ventre + 0.05}, 0.010, 0.010, 6);
        }
        for (int n = 0; n < b.quante; ++n) {
            const std::size_t t0 = m.t.size();
            const int fila = n % 2, posto = n / 2;       // da fuori verso dentro, alternando: il peso resta in mezzo
            const auto& lotto = s.bomba(n);
            if (lotto.kg > 60) {                             // la 260: un tubo da un quarto di metro, una per parte
                const V3 c{b.x, fila ? -0.30 : 0.30, z - 0.045};
                m.tubo(k, Mat::arma, c + X * 0.30, c - X * 0.42, 0.130, 0.130, 14), m.ellissoide(k, Mat::arma, c + X * 0.30, {0.20, 0.130, 0.130}, 14, 8), m.tubo(k, Mat::arma, c - X * 0.42, c - X * 0.70, 0.130, 0.050, 14);
                m.tubo(k, Mat::metallo, c + X * 0.49, c + X * 0.56, 0.030, 0.018, 8);
                for (int g = 0; g < 4; ++g) { const double w = PI / 4 + g * PI / 2; m.scatola(k, Mat::metallo, c + V3{-0.62, 0.095 * std::cos(w), 0.095 * std::sin(w)}, X, {0, std::cos(w), std::sin(w)}, {0, -std::sin(w), std::cos(w)}, {0.12, 0.075, 0.004}); }
                for (double x : {-0.26, 0.22}) m.tubo(k, Mat::metallo, c + V3{x - 0.008, 0, 0}, c + V3{x + 0.008, 0, 0}, 0.136, 0.136, 14), m.tubo(k, Mat::metallo, c + V3{x, 0, 0.12}, c + V3{x, 0, 0.15}, 0.014, 0.014, 6);
                for (std::size_t w = t0; w < m.t.size(); ++w) m.t[w].chi = static_cast<std::int16_t>(n + 1);
                continue;
            }
            static constexpr double DOVE[]{0.46, -0.46, 0.23, -0.23, 0.0};
            const V3 c{b.x + (fila ? -0.46 : 0.46), posto < 5 ? DOVE[posto] : fila ? -0.70 : 0.70, z};
            m.tubo(k, Mat::arma, c + X * 0.16, c - X * 0.20, 0.081, 0.081, 12), m.ellissoide(k, Mat::arma, c + X * 0.16, {0.13, 0.081, 0.081}, 12, 7), m.tubo(k, Mat::arma, c - X * 0.20, c - X * 0.36, 0.081, 0.030, 12);
            m.tubo(k, Mat::metallo, c + X * 0.28, c + X * 0.325, 0.022, 0.012, 8);
            if (lotto.che == Ordigno::incendiaria) for (double x : {0.10, -0.14}) m.tubo(k, Mat::metallo, c + X * (x + 0.012), c + X * (x - 0.012), 0.085, 0.085, 12);      // la lamiera cerchiata
            for (int g = 0; g < 4; ++g) { const double q = PI / 4 + g * PI / 2; m.scatola(k, Mat::metallo, c + V3{-0.32, 0.056 * std::cos(q), 0.056 * std::sin(q)}, X, {0, std::cos(q), std::sin(q)}, {0, -std::sin(q), std::cos(q)}, {0.065, 0.040, 0.002}); }
            for (double x : {-0.16, 0.16}) m.tubo(k, Mat::metallo, c + V3{x, 0, 0.078}, c + V3{x, 0, 0.098}, 0.012, 0.012, 6);
            for (std::size_t q = t0; q < m.t.size(); ++q) m.t[q].chi = static_cast<std::int16_t>(n + 1);
        }
    }

    void uomini() {                    // il modello grezzo: chi si vede davvero è disegnato a parte
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::corpo) continue;
            const Mat mt = p.membro == Membro::testa ? Mat::testa : p.membro == Membro::collo ? Mat::sciarpa : p.membro == Membro::mano || p.membro == Membro::piede ? Mat::cuoio : Mat::abito;
            m.ellissoide(static_cast<int>(i), mt, p.cg, p.semi * 1.12, 10, 7);
        }
        for (const auto& c : a.cavi)
            if (c.tipo == Fune::olio || c.tipo == Fune::benzina)
                for (std::size_t j = 0; j + 1 < c.punti.size(); ++j)
                    if (norma(c.punti[j + 1] - c.punti[j]) > 0.02) {
                        const std::size_t t0 = m.t.size();
                        m.tubo(a.id.fus, Mat::metallo, c.punti[j], c.punti[j + 1], c.diametro * 0.7, c.diametro * 0.7, 6, false);
                        for (std::size_t q = t0; q < m.t.size(); ++q) m.t[q].scheletro = true;
                    }
    }
};
}  // namespace

void Fabbrica::trimotore() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    Trimotore t(*this);
    t.navicella(), t.travi();
    for (int n = 0; n < a.quanti_motori(); ++n) t.motore(n);
    t.serbatoi(), t.coda(), t.carrello(), t.montanti(), t.armi_e_gabbia(), t.bombe(), t.uomini();
}

}  // namespace kots
