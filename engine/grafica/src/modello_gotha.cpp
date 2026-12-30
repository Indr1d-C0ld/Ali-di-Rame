#include "pezzi.hpp"

// Il Gotha G.IV costruito dalla LVG: una fusoliera di legno e compensato, due gondole posate sull'ala bassa con le eliche dietro, e nella poppa la galleria per sparare in giù.
// Misure dal trittico di Grosz, Haddow e Schiemer (81,5 punti per metro, errore 2 %); ciò che il disegno non dice viene dalle fotografie degli 08 ad Aviano, o è una stima. Dossier 61

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
using pezzi::X, pezzi::Y, pezzi::Z;

struct Gotha : Pezzi {
    Fabbrica& f;
    const Velivolo& a;
    const Scheda& s;
    explicit Gotha(Fabbrica& q) : Pezzi{q.m}, f(q), a(q.a), s(q.s) {}

    double dorso(double x) const { return f.taglio(x).su; }
    double pelle(double x, double y) const {       // dove sta il dorso alla larghezza y
        const Sezione z = f.taglio(x);
        const double h = 0.5 * (z.su - z.giu);
        return 0.5 * (z.su + z.giu) + h * std::pow(std::max(0.0, 1 - std::pow(std::min(0.985, std::abs(y) / z.w), z.n)), 1 / z.n);
    }

    void fusoliera() {
        const auto& q = s.fusoliera;
        const int prua = a.trova("fusoliera anteriore"), abit = a.trova("abitacolo"), post = a.trova("fusoliera posteriore"), coda_ = a.trova("trave di coda");
        const double x0 = f.sez.front().x, w = q.semilarghezza;
        const struct { int parte; double da, a; } tratti[]{{prua, x0, q.x_abitacolo}, {abit, q.x_abitacolo, q.x_posteriore}, {post, q.x_posteriore, q.x_coda}, {coda_, q.x_coda, q.x_fine}};
        m.griglia(prua, Mat::fusoliera, 28, 3, [&](double u, double k) { const V3 p = f.guscio(x0, u), c{x0 + 0.006, 0, 0}; return c + (p - c) * (0.02 + 0.98 * k); });
        for (const auto& t : tratti) {
            const int nv = std::max(4, static_cast<int>(std::ceil((t.da - t.a) / 0.09)));
            m.griglia(t.parte, Mat::fusoliera, 36, nv, [&](double u, double k) { return f.guscio(misto(t.da, t.a, k), u); });
        }
        m.griglia(coda_, Mat::fusoliera, 28, 2, [&](double u, double k) { const V3 p = f.guscio(q.x_fine, u), c{q.x_fine - 0.008, 0, 0.01}; return p + (c - p) * (0.98 * k); });
        // l'ossatura: quattro correnti di frassino, ordinate di legno, e i fili soltanto dove non c'è compensato [F]
        for (const auto& t : tratti) {
            auto angolo = [&](double x, int l, int su) { const Sezione z = f.taglio(x); return V3{x, l * z.w * 0.90, su ? z.su - 0.08 * (z.su - z.giu) : z.giu + 0.08 * (z.su - z.giu)}; };
            const double da = std::min(t.da, 2.85), fin = std::max(t.a, q.x_fine + 0.30);
            const int campate = std::max(1, static_cast<int>(std::round((da - fin) / 0.60)));
            for (int n = 0; n < campate; ++n) {
                const double xa = misto(da, fin, double(n) / campate), xb = misto(da, fin, double(n + 1) / campate);
                const std::size_t t0 = m.t.size();
                for (int l : {1, -1}) {
                    for (int h : {0, 1}) m.tubo(t.parte, Mat::legno, angolo(xa, l, h), angolo(xb, l, h), 0.018, 0.018, 5, false);
                    m.tubo(t.parte, Mat::legno, angolo(xb, l, 0), angolo(xb, l, 1), 0.014, 0.014, 5, false);
                    if (xb < 0.5) for (int h : {0, 1}) m.tubo(t.parte, Mat::metallo, angolo(xa, l, h), angolo(xb, l, 1 - h), 0.003, 0.003, 4, false);
                }
                if (xb > -2.0 || xb < -5.6) m.tubo(t.parte, Mat::legno, angolo(xb, 1, 0), angolo(xb, -1, 0), 0.014, 0.014, 5, false);
                for (std::size_t j = t0; j < m.t.size(); ++j) m.t[j].scheletro = true;
            }
        }
        // il pavimento di tavole, da prua fin dove comincia la galleria
        for (const auto& t : tratti) {
            const double da = std::min(t.da, 2.95), fin = std::max(t.a, galleria_da);
            if (da > fin) m.griglia(t.parte, Mat::legno, 3, 6, [&](double u, double k) { const double x = misto(da, fin, k), z = f.taglio(x).giu + 0.07; double y = 0.95 * f.taglio(x).w; while (y > 0.10 && f.sotto(x, y) > z - 0.02) y -= 0.01; return V3{x, (2 * u - 1) * y, z}; });
        }
        galleria(post, coda_);
        for (const auto& t : a.serbatoi) if (!a.parti[S(t.parte)].nome.starts_with("serbatoio di caduta")) {      // i due principali, da fianco a fianco: da chi pilota a chi sta a poppa non si passa [F Putnam]
            const auto& p = a.parti[S(t.parte)];
            m.scatola(t.parte, Mat::cofano, p.cg, X, Y, Z, p.semi);
            for (double y : {-0.7, 0.0, 0.7}) m.scatola(t.parte, Mat::metallo, p.cg + Y * (y * p.semi.y), X, Y, Z, {p.semi.x + 0.004, 0.020, p.semi.z + 0.004});
        }
        // la tavola degli strumenti: solo a sinistra. A destra il passaggio corre aperto fino al tondo di prua [M]
        const double xq = q.x_abitacolo - 0.07;
        auto tavola = [&](double u, double k) { const double y = misto(-0.11, 0.455, u), alto = pelle(xq, y) - 0.015; return V3{xq, y, misto(0.10, alto, k)}; };
        m.griglia(abit, Mat::legno, 14, 3, tavola, true), m.griglia(prua, Mat::legno, 14, 3, [&](double u, double k) { return tavola(u, k) + X * 0.02; });
        m.griglia(prua, Mat::legno, 10, 3, [&](double u, double k) { const double x = misto(xq, 2.0, u); return V3{x, -0.115, misto(0.10, pelle(x, 0.11) - 0.01, k)}; }, true);      // la sponda fra il cruscotto e il passaggio
        {   // il sedile di chi pilota, il volante; e a destra quello ripiegabile [F Putnam]
            const int sed = a.trova("seggiolino");
            const double y = q.y_pilota, xs = q.x_abitacolo - 0.52, zs = q.z_pilota;
            m.scatola(sed, Mat::cuoio, {xs - 0.02, y, zs - 0.055}, X, Y, Z, {0.19, 0.20, 0.035}), m.scatola(sed, Mat::legno, {xs - 0.22, y, zs + 0.17}, unita(V3{1, 0, 0.12}), Y, unita(V3{-0.12, 0, 1}), {0.014, 0.21, 0.25});
            const V3 piede{xs + 0.62, y, -0.34}, testa{xs + 0.40, y, zs + 0.27}, asse = unita(V3{-0.88, 0, 0.47});
            m.tubo(abit, Mat::metallo, piede, testa, 0.020, 0.018, 8), cerchio(abit, Mat::legno, testa + asse * 0.030, asse, 0.200, 0.014, 28);
            for (int k = 0; k < 3; ++k) { const double g = k * 2 * PI / 3 + PI / 2; const V3 e = Y * std::cos(g) + vett(asse, Y) * std::sin(g); m.tubo(abit, Mat::metallo, testa + asse * 0.02, testa + asse * 0.030 + e * 0.195, 0.010, 0.009, 6); }
            m.scatola(abit, Mat::cuoio, {xs - 0.05, -0.28, zs - 0.10}, X, Y, Z, {0.14, 0.13, 0.020}), m.tubo(abit, Mat::metallo, {xs + 0.06, -0.28, zs - 0.12}, {xs - 0.08, -0.40, -0.40}, 0.011, 0.011, 6);
        }
        // gli orli imbottiti: la L dei piloti, il D di poppa
        auto giro = [&](int parte, std::vector<std::pair<double, double>> v, double r) {
            std::vector<V3> p;
            for (std::size_t i = 0; i < v.size(); ++i) {
                const auto [xa, ya] = v[i];
                const auto [xb, yb] = v[(i + 1) % v.size()];
                const int n = std::max(1, static_cast<int>(std::hypot(xb - xa, yb - ya) / 0.12));
                for (int k = 0; k < n; ++k) { const double x = misto(xa, xb, double(k) / n), y = misto(ya, yb, double(k) / n); p.push_back({x, y, pelle(x, y) + 0.005}); }
            }
            p.push_back(p.front());
            curva(parte, Mat::cuoio, p, r, 7);
        };
        giro(abit, {{1.33, 0.42}, {1.36, 0.38}, {1.36, -0.07}, {1.40, -0.12}, {1.96, -0.12}, {2.00, -0.16}, {2.00, -0.40}, {1.96, -0.445}, {0.56, -0.445}, {0.52, -0.40}, {0.52, 0.40}, {0.56, 0.44}, {1.28, 0.44}}, 0.017);
        {
            std::vector<std::pair<double, double>> v{{-0.73, 0.40}, {-0.73, -0.40}};
            for (int k = 0; k <= 12; ++k) { const double g = -PI / 2 - PI * k / 12; v.push_back({-1.05 + 0.41 * std::cos(g), 0.40 * std::sin(g)}); }
            giro(post, v, 0.018);
        }
        m.griglia(abit, Mat::vetro, 8, 2, [&](double u, double v) { const double g = (u - 0.5) * 1.5, y = q.y_pilota + 0.24 * std::sin(g), x = q.x_abitacolo + 0.02 + 0.10 * std::cos(g) - 0.10 * v; return V3{x, y, pelle(x, y) - 0.01 + 0.17 * v}; });
        // le finestre: un ovale per lato a prua, una rettangolare davanti a chi pilota, e una nella coperta sopra il cruscotto [M, foto]
        m.scatola(prua, Mat::vetro, {1.675, 0.19, pelle(1.675, 0.19) + 0.004}, unita(V3{1, 0, 0}), Y, Z, {0.125, 0.175, 0.005});
        for (int l : {1, -1}) {
            m.scatola(prua, Mat::vetro, {1.75, l * (f.taglio(1.75).w + 0.001), 0.19}, X, Y, Z, {0.19, 0.005, 0.18});
            m.griglia(prua, Mat::vetro, 18, 1, [&](double u, double k) { const double g = 2 * PI * u, x = 2.52 + 0.075 * k * std::cos(g), z = 0.19 + 0.19 * k * std::sin(g); return V3{x, l * (f.taglio(x).w * std::pow(std::max(0.0, 1 - std::pow(std::abs((z - 0.105) / 0.445), 10)), 0.1) + 0.006), z}; }, l > 0);
            m.ellissoide(prua, Mat::vetro, {3.10, l * 0.12, -0.16}, {0.065, 0.055, 0.055}, 10, 6);      // le luci d'atterraggio dell'08.11 [F]
        }
        // a sinistra: la staffa, la dinamo con la sua elichetta, e l'asta dell'anemometro coi tre bracci [M]
        for (double x : {0.95, -0.95}) { for (double dx : {-0.07, 0.07}) m.tubo(x > 0 ? abit : post, Mat::metallo, {x + dx, w * 0.96, -0.40}, {x + dx, w + 0.05, -0.62}, 0.010, 0.010, 6); m.tubo(x > 0 ? abit : post, Mat::metallo, {x + 0.08, w + 0.05, -0.62}, {x - 0.08, w + 0.05, -0.62}, 0.012, 0.012, 6); }
        m.tubo(prua, Mat::metallo, {1.42, w + 0.09, -0.20}, {1.62, w + 0.09, -0.20}, 0.060, 0.050, 12), m.tubo(prua, Mat::metallo, {1.50, w * 0.98, -0.20}, {1.50, w + 0.05, -0.20}, 0.018, 0.018, 6);
        for (int g : {0, 1, 2, 3}) { const double k = g * PI / 2 + 0.5; m.scatola(prua, Mat::legno, V3{1.645, w + 0.09, -0.20} + (Y * std::cos(k) + Z * std::sin(k)) * 0.10, unita(X * 0.8 + (Z * std::cos(k) - Y * std::sin(k)) * 0.6), Y * std::cos(k) + Z * std::sin(k), unita(vett(X * 0.8 + (Z * std::cos(k) - Y * std::sin(k)) * 0.6, Y * std::cos(k) + Z * std::sin(k))), {0.020, 0.075, 0.003}); }
        const V3 pt{1.47, 0.84, 0.62};
        for (V3 p : {V3{2.0, w * 0.97, 0.45}, V3{1.47, w * 0.99, 0.30}, V3{1.0, w * 0.99, 0.45}}) m.tubo(prua, Mat::metallo, p, pt, 0.009, 0.009, 5);
        m.tubo(prua, Mat::metallo, pt - Z * 0.05, pt + Z * 0.34, 0.012, 0.010, 6), m.tubo(prua, Mat::metallo, pt + V3{0.07, 0, 0.34}, pt + V3{-0.07, 0, 0.34}, 0.030, 0.030, 10), m.ellissoide(prua, Mat::metallo, pt + Z * 0.22, {0.035, 0.035, 0.05}, 10, 6);
    }

    // La galleria: il ventre è aperto da due metri dietro l'ala fin quasi in coda, e un soffitto di compensato scende dal dorso alla pancia. Il mitragliere ci si china, e spara sotto la coda [F]
    static constexpr double galleria_da = -2.02, galleria_a = -5.57;
    void galleria(int post, int coda_) {
        const double giunto = s.fusoliera.x_coda;
        auto tetto = [&](double x) { return x > -2.70 ? dorso(x) - 0.035 : misto(dorso(-2.70) - 0.035, f.sotto(galleria_a, 0) + 0.01, std::clamp((-2.70 - x) / (-2.70 - galleria_a), 0.0, 1.0)); };
        auto mezza = [&](double x) { return 0.80 * f.taglio(x).w; };
        for (const auto& [parte, da, fin] : {std::tuple{post, -1.60, giunto}, std::tuple{coda_, giunto, galleria_a}}) {
            m.griglia(parte, Mat::legno, 6, 14, [&](double u, double k) { const double x = misto(da, fin, k); return V3{x, (2 * u - 1) * mezza(x), tetto(x)}; }, true);
            for (int l : {1, -1}) m.griglia(parte, Mat::legno, 4, 14, [&](double u, double k) { const double x = misto(da, fin, k), y = l * mezza(x), g = f.sotto(x, y) + 0.01; return V3{x, y, misto(g, std::max(g, tetto(x)), u)}; }, l > 0);
        }
        // sul dorso, dietro il posto, la feritoia col risalto che gonfia la schiena [M]
        m.griglia(post, Mat::fusoliera, 8, 8, [&](double u, double k) { const double x = misto(-2.70, -3.55, k), y = 0.17 * (2 * u - 1) * (1 - 0.35 * k); return V3{x, y, pelle(x, y) + 0.045 * std::sin(PI * std::min(1.0, 0.5 * u + 0.25)) * std::pow(1 - k, 0.7) * (1 - std::pow(std::abs(2 * u - 1), 4)) + 0.004}; });
    }

    // Lo Hiero da 230, voltato: sei cilindri separati con le camicie saldate. Sugli altri aerei scarica a sinistra e aspira a destra; qui guarda indietro, e le parti si scambiano [M, vista di fronte]
    void motore(int n) {
        const auto& sd = a.sede_n(n);
        const int mo = a.parte_motore(n), ra = sd.radiatore, cof = a.trova("cofano del motore " + sd.nome), regge = a.trova("piano centrale inferiore");
        const V3 o = sd.dove;
        auto P = [&](double u, double v, double w) { return o + V3{-u, -v, w}; };      // u verso l'elica, v alla sinistra del motore
        const auto& mz = a.parti[S(a.mozzo_n(n))];
        m.scatola(mo, Mat::metallo, P(-0.04, 0, 0.02), X, Y, Z, {0.68, 0.130, 0.115}), m.ellissoide(mo, Mat::metallo, P(-0.05, 0, -0.11), {0.66, 0.120, 0.130}, 16, 7);
        const double primo = 0.46, passo = 0.200, testa = 0.665;
        for (int i = 0; i < 6; ++i) {
            const double u = primo - passo * i;
            m.tubo(mo, Mat::cilindro, P(u, 0, 0.12), P(u, 0, testa), 0.084, 0.084, 14), m.ellissoide(mo, Mat::cilindro, P(u, 0, testa), {0.084, 0.084, 0.030}, 14, 5), m.tubo(mo, Mat::metallo, P(u, 0, 0.125), P(u, 0, 0.150), 0.096, 0.096, 14);
            for (double e : {-0.036, 0.036}) m.tubo(mo, Mat::metallo, P(u + e, 0, testa + 0.01), P(u + e, 0, testa + 0.085), 0.013, 0.013, 6), m.tubo(mo, Mat::metallo, P(u + e, -0.030, testa + 0.095), P(u + e, 0.030, testa + 0.085), 0.008, 0.008, 5);
            m.tubo(mo, Mat::metallo, P(u, -0.074, testa - 0.09), P(u, -0.140, testa - 0.10), 0.026, 0.026, 7);
            m.tubo(mo, Mat::metallo, P(u, -0.055, 0.48), P(u + 0.02, -0.135, 0.30), 0.0045, 0.0045, 4, false);
            m.tubo(mo, Mat::radiatore, P(u, 0.070, 0.600), P(u + 0.02, 0.400, 0.640), 0.030, 0.034, 9, false);       // sei tronchetti, e un barile di lamiera che li raccoglie [M]
        }
        m.tubo(mo, Mat::metallo, P(primo + 0.10, 0, testa + 0.10), P(primo - 5 * passo - 0.10, 0, testa + 0.10), 0.024, 0.024, 8);
        m.tubo(mo, Mat::metallo, P(primo - 5 * passo - 0.10, 0, testa + 0.10), P(primo - 5 * passo - 0.10, 0, 0.12), 0.020, 0.020, 7);
        m.tubo(mo, Mat::metallo, P(primo + 0.05, -0.140, testa - 0.10), P(primo - 5 * passo - 0.02, -0.140, testa - 0.10), 0.032, 0.032, 8);
        const double um = primo - 2.5 * passo;
        m.tubo(mo, Mat::metallo, P(um, -0.140, testa - 0.10), P(um, -0.160, 0.20), 0.030, 0.038, 8), m.scatola(mo, Mat::metallo, P(um, -0.170, 0.17), X, Y, Z, {0.070, 0.045, 0.060});      // il carburatore, quello che non lasciava mettere d'accordo i due motori [F]
        for (int g : {1, -1}) m.scatola(mo, Mat::arma, P(-0.62, g * 0.100, 0.17), X, Y, Z, {0.040, 0.032, 0.050});
        m.tubo(mo, Mat::metallo, P(0.62, 0, 0), mz.cg, 0.060, 0.045, 12);
        const V3 e0 = P(-0.60, 0.450, 0.640), e1 = P(0.56, 0.450, 0.640);
        m.tubo(mo, Mat::radiatore, e0, e1, 0.082, 0.082, 16), m.ellissoide(mo, Mat::radiatore, e0, {0.040, 0.082, 0.082}, 14, 7), m.ellissoide(mo, Mat::radiatore, e1, {0.030, 0.082, 0.082}, 14, 7);
        m.tubo(mo, Mat::radiatore, P(0.44, 0.50, 0.640), P(0.50, 0.640, 0.650), 0.042, 0.050, 12, false);                                // la bocca, in fuori
        for (double u : {-0.38, 0.30}) m.tubo(mo, Mat::metallo, P(u + 0.012, 0.450, 0.640), P(u - 0.012, 0.450, 0.640), 0.086, 0.086, 14), m.tubo(cof, Mat::metallo, P(u, 0.450, 0.56), P(u, 0.375, 0.08), 0.009, 0.009, 5);

        // il radiatore sta ritto davanti, più alto delle teste; un tappo e lo sfiato in cima, sette stecche davanti
        const auto& r = a.parti[S(ra)];
        const V3 c = r.cg, e = r.semi;
        for (int g : {1, -1}) m.griglia(ra, Mat::radiatore, 6, 9, [&](double u, double k) { return c + V3{g * e.x * 0.94, (2 * u - 1) * (e.y - 0.012), (2 * k - 1) * (e.z - 0.02)}; }, g < 0);
        for (int g : {1, -1}) m.scatola(ra, Mat::cofano, c + Y * (g * (e.y - 0.004)), X, Y, Z, {e.x + 0.004, 0.010, e.z});
        for (int h = -3; h <= 3; ++h) m.scatola(ra, Mat::persiana, {c.x + e.x + 0.026, c.y + h * persiana_gotha, c.z}, X, Y, Z, {0.003, 0.47 * persiana_gotha, e.z - 0.04});
        for (double z : {-0.9, 0.9}) m.tubo(ra, Mat::metallo, {c.x + e.x + 0.026, c.y - e.y, c.z + z * e.z}, {c.x + e.x + 0.026, c.y + e.y, c.z + z * e.z}, 0.006, 0.006, 5);
        m.griglia(ra, Mat::cofano, 10, 6, [&](double u, double k) { const double g = PI * u; return c + V3{misto(e.x + 0.012, -e.x - 0.012, k), (e.y + 0.008) * std::cos(g), e.z - 0.01 + 0.075 * std::sin(g)}; });
        for (int g : {1, -1}) m.griglia(ra, Mat::cofano, 10, 2, [&](double u, double k) { const double q = PI * u; return c + V3{g * (e.x + 0.012), (e.y + 0.008) * std::cos(q), e.z - 0.01 + 0.075 * std::sin(q) * k}; }, g > 0);
        m.scatola(ra, Mat::cofano, c - Z * (e.z - 0.008), X, Y, Z, {e.x + 0.008, e.y + 0.008, 0.026});
        m.tubo(ra, Mat::metallo, c + Z * (e.z + 0.055), c + Z * (e.z + 0.125), 0.030, 0.026, 10), m.tubo(ra, Mat::metallo, c + Z * (e.z + 0.12), c + Z * (e.z + 0.20), 0.010, 0.010, 6);
        curva(ra, Mat::radiatore, {P(primo - 5 * passo, 0, testa + 0.04), P(primo - 5 * passo - 0.22, 0.03, testa + 0.05), c + V3{-e.x, 0, e.z - 0.04}}, 0.024, 8);
        curva(ra, Mat::radiatore, {P(-0.45, 0.06, -0.06), P(-0.90, 0.05, 0.0), c + V3{-e.x, 0, -e.z + 0.05}}, 0.024, 8);
        for (int l : {1, -1}) m.tubo(cof, Mat::metallo, c + V3{-e.x, l * e.y * 0.9, e.z - 0.05}, {o.x + 0.55, o.y + l * 0.30, CIMA}, 0.010, 0.010, 6);

        gondola(o, cof);
        m.scatola(sd.olio, Mat::metallo, a.parti[S(sd.olio)].cg, X, Y, Z, a.parti[S(sd.olio)].semi, true);

        // il castello: due longherine di legno sulla gondola; di lato, quattro puntoni di tubo che vanno alla fusoliera [M, vista di fronte]
        for (int l : {1, -1}) m.scatola(regge, Mat::legno, P(-0.05, l * 0.175, -0.07), X, Y, Z, {0.86, 0.030, 0.045});
        const double v = o.y > 0 ? 1 : -1, wf = s.fusoliera.semilarghezza;
        for (double x : {0.52, -0.52}) {
            asta(regge, Mat::metallo, {x, v * wf, 0.44}, {x * 0.95, o.y - v * 0.385, 0.20}, 0.032, 0.018), asta(regge, Mat::metallo, {x, v * wf, 0.02}, {x * 0.95, o.y - v * 0.385, 0.17}, 0.032, 0.018);
            m.tubo(regge, Mat::metallo, {x, v * wf, 0.46}, {x * 0.95, o.y - v * 0.40, -0.45}, 0.0035, 0.0035, 4, false);
        }
        m.tubo(regge, Mat::metallo, {0.22, v * wf, 0.10}, {0.22, o.y - v * 0.39, 0.02}, 0.011, 0.011, 6);

        // l'elica: spinge, quindi il taglio delle pale guarda dall'altra parte
        m.tubo(a.mozzo_n(n), Mat::metallo, mz.cg - X * 0.060, mz.cg + X * 0.060, 0.100, 0.100, 16), m.ellissoide(a.mozzo_n(n), Mat::metallo, mz.cg - X * 0.07, {0.05, 0.055, 0.055}, 12, 6);
        for (int g : {1, -1}) for (int k = 0; k < 8; ++k) { const double q = k * PI / 4; m.tubo(a.mozzo_n(n), Mat::arma, mz.cg + V3{g * 0.058, 0.072 * std::cos(q), 0.072 * std::sin(q)}, mz.cg + V3{g * 0.076, 0.072 * std::cos(q), 0.072 * std::sin(q)}, 0.010, 0.010, 5); }
        const double verso = s.gruppi[S(n)].contrario ? 1 : -1;
        for (int k = 0; k < 2; ++k) {
            const double R = s.motore.diametro_elica / 2, g = k ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.pale_n(n)[S(k)], Mat::pala, 6, 16, [&](double u, double q) {
                    const double t = R * (0.05 + 0.95 * q), corda = 0.270 * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.70) / 0.30, 2.6))) * misto(0.50, 1.0, liscio(0, 0.45, q));
                    const double p = std::atan2(1.60 / (2 * PI), t), h = (u - 0.5) * corda + 0.03 * std::sin(PI * q), sp = (su ? 1 : -1) * 0.042 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    return mz.cg + V3{h * std::sin(p) + sp * std::cos(p), verso * g * (-h * std::cos(p) + sp * std::sin(p)), g * t};
                }, (su == (k == 0)) == (verso > 0));
        }
    }

    // La gondola: fianchi ritti, ventre tondo, il muso a cupola davanti al radiatore e la coda che si stringe sull'albero. In cima è aperta: i cilindri stanno al vento [M, foto]
    static constexpr double CIMA = 0.30, DAVANTI = 1.17, DIETRO = -0.93;
    void gondola(V3 o, int cof) {
        auto mezza = [&](double x) { return x > 0.45 ? 0.40 * std::pow(std::max(0.0, 1 - std::pow((x - 0.45) / (DAVANTI - 0.45 + 0.004), 2.8)), 0.42) : x > -0.25 ? 0.40 : misto(0.40, 0.125, std::pow((-0.25 - x) / (-0.25 - DIETRO), 1.35)); };
        auto fondo = [&](double x) { return x > 0.45 ? misto(-0.66, -0.06, std::pow((x - 0.45) / (DAVANTI - 0.45), 2.6)) : x > -0.10 ? -0.66 : misto(-0.66, 0.06, std::pow((-0.10 - x) / (-0.10 - DIETRO), 1.15)); };
        auto conca = [&](double x, double u, double k = 1.0) {      // dal labbro sinistro, giù per il ventre, al destro
            const double g = PI * u, c = std::cos(g), d = std::sin(g);
            return V3{x, o.y + mezza(x) * k * std::copysign(std::pow(std::abs(c), 0.42), c), CIMA - (CIMA - fondo(x)) * k * std::pow(std::max(0.0, d), 0.82)};
        };
        m.griglia(cof, Mat::cofano, 34, 26, [&](double u, double k) { return conca(misto(DAVANTI, DIETRO, std::pow(k, 1.25)), 1 - u); });
        m.griglia(cof, Mat::cofano, 24, 3, [&](double u, double k) { const V3 p = conca(DAVANTI, u), c{DAVANTI + 0.012, o.y, 0.5 * (CIMA + fondo(DAVANTI))}; return p + (c - p) * (0.98 * k); });
        m.griglia(cof, Mat::gomma, 34, 8, [&](double u, double k) { return conca(misto(0.95, DIETRO + 0.01, k), u, 0.985); });      // dentro, nero d'olio
        m.griglia(cof, Mat::cofano, 24, 2, [&](double u, double k) { const V3 p = conca(DIETRO, 1 - u); return p + (V3{DIETRO - 0.03, o.y, o.z} - p) * (0.9 * k); });
        for (int l : {1, -1}) m.griglia(cof, Mat::cofano, 3, 16, [&](double u, double k) { const double x = misto(1.10, DIETRO, k), W = mezza(x); return V3{x, o.y + l * misto(W, std::min(W, 0.21), u), CIMA + 0.018 * u}; }, l < 0);      // le due sponde, a filo dei cilindri
        m.griglia(cof, Mat::cofano, 8, 5, [&](double u, double k) { const double x = misto(DAVANTI, 0.62, k), W = mezza(x); return V3{x, o.y + (2 * u - 1) * W, CIMA + 0.016 * (1 - std::pow(std::abs(2 * u - 1), 3))}; });      // la coperta davanti
        m.griglia(cof, Mat::cofano, 8, 5, [&](double u, double k) { const double x = misto(-0.76, DIETRO - 0.01, k), W = mezza(std::max(x, DIETRO)); return V3{x, o.y + (2 * u - 1) * W, CIMA + 0.03 * (1 - (2 * u - 1) * (2 * u - 1))}; });
        for (int l : {1, -1}) {
            for (int j = 0; j < 9; ++j) for (int h = 0; h < 2; ++h) if (h == 0 || j < 7) { const double x = 0.36 - 0.095 * j - 0.05 * h; m.scatola(cof, Mat::gomma, {x, o.y + l * (mezza(x) + 0.006), h ? -0.28 : 0.06}, X, unita(V3{0.35, 1.0 * l, 0}), Z, {0.022, 0.006, 0.075}); }      // le feritoie sui fianchi [M]
            for (int j = 0; j < 7; ++j) { const double x = misto(0.80, -0.62, j / 6.0); for (double z : {0.22, -0.46}) m.scatola(cof, Mat::metallo, {x, o.y + l * (mezza(x) * (z < 0 ? 0.955 : 0.995) + 0.004), z}, X, Y, Z, {0.013, 0.004, 0.006}); }
        }
    }

    void coda() {
        const auto& c = s.coda;
        const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, z = c.z_stabilizzatore;
        // il piano è un triangolo tagliato: dritto davanti fino a mezzo metro dalla mezzeria, poi di sbieco fino alla punta [M]
        auto davanti = [&](double y) { return y < 0.45 ? s.x_punta : misto(s.x_punta, xc + 0.22, std::pow((y - 0.45) / (b - 0.05 - 0.45), 0.97)) - (y > b - 0.05 ? 0.22 * std::pow((y - b + 0.05) / 0.05, 2) : 0.0); };
        for (int l : {1, -1}) {
            const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
            for (bool su : {true, false}) {
                const double e = su ? 1 : -1;
                m.griglia(st, Mat::coda, 9, 26, [&](double u, double q) {
                    const double y = b * q, le = davanti(y), sp = 0.050 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.62 + 0.03, 0.0, 1.0)))) * std::min(1.0, 0.35 + 0.6 * (le - xc));
                    return V3{misto(le, xc, u), l * y, z + e * sp * (1 - 0.8 * std::pow(q, 20))};
                }, su == (l > 0));
                m.griglia(eq, Mat::coda, 7, 34, [&](double u, double k) {
                    const double y = misto(0.13, b, k), g = std::clamp((y - b + 0.16) / 0.16, 0.0, 1.0), fine = misto(c.corda_equilibratore, 0.88 * c.corda_equilibratore, k) * misto(1.0, 0.70, 1 - std::sqrt(std::max(0.0, 1 - g * g))) * (y < 0.42 ? misto(0.72, 1.0, liscio(0.13, 0.42, y)) : 1.0) - 0.014 * std::abs(std::sin(PI * y / 0.38)) * (1 - g);
                    return V3{xc - 0.014 - fine * u, l * y, z + e * 0.027 * (1 - u) * (1 - 0.6 * std::pow(k, 9))};
                }, su == (l > 0));
            }
            for (double y = 0.38; y < b; y += 0.38) m.griglia(st, Mat::scheletro, 5, 1, [&](double u, double k) { return V3{misto(davanti(y) - 0.03, xc, u), l * y, z + (2 * k - 1) * 0.028}; }, false, true);
            m.tubo(st, Mat::metallo, {xc + 0.03, 0, z}, {xc + 0.03, l * (b - 0.03), z}, 0.018, 0.012, 7);
            for (double y : {0.60, 1.62}) for (int e : {1, -1}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * y, z}, {xc - 0.030, l * y, z + e * 0.18}, 0.013, 0.005, 5);
            asta(st, Mat::metallo, {xc - 0.55, l * 0.07, f.sotto(xc - 0.55, 0) + 0.04}, {xc + 0.03, l * 1.15, z - 0.03}, 0.026, 0.014);              // da sotto, dal fondo della poppa
            asta(st, Mat::metallo, {-8.12, l * 0.025, 1.06}, {xc + 0.03, l * 0.34, z + 0.03}, 0.024, 0.013);                                           // e da sopra, dalla cima della deriva [M]
            for (double y : {0.95, 1.55}) m.tubo(st, Mat::metallo, {-8.14, l * 0.02, 1.02}, {xc + 0.05, l * y, z + 0.03}, 0.0028, 0.0028, 4, false);
        }
        const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
        const double xt = -8.17, zp = 1.13, xa = -6.05;
        for (int l : {1, -1}) {
            m.griglia(d, Mat::coda, 18, 8, [&](double u, double k) {
                const double x = misto(xa, xt, u), piede = dorso(std::max(x, s.fusoliera.x_fine)) - 0.015, alto = std::max(piede + 0.01, misto(0.27, zp, u));
                return V3{x, l * (0.006 + 0.024 * std::sin(PI * std::clamp(0.05 + 0.60 * u, 0.0, 1.0))) * (1 - 0.7 * std::pow(k, 4)), piede + (alto - piede) * k};
            }, l < 0);
            m.tubo(d, Mat::metallo, {xt + 0.02, 0, 0.12}, {xt + 0.02, 0, zp}, 0.022, 0.018, 8);
        }
        static constexpr double SAGOMA[][2]{{-8.20, 0.17}, {-8.20, 0.60}, {-8.20, 1.145}, {-7.74, 1.155}, {-7.63, 1.23}, {-7.60, 1.38}, {-7.63, 1.58}, {-7.74, 1.72}, {-7.92, 1.77}, {-8.30, 1.795}, {-8.66, 1.82}, {-8.85, 1.76}, {-8.94, 1.62}, {-8.95, 1.42}, {-8.90, 0.95}, {-8.83, 0.50}, {-8.76, 0.12}, {-8.62, -0.06}, {-8.46, -0.13}, {-8.35, -0.07}, {-8.325, 0.08}};
        constexpr int NS = 21;
        const V3 centro{-8.42, 0, 0.98};
        auto orlo = [&](double u) { const double q = u * NS; const int i = static_cast<int>(q) % NS, k = (i + 1) % NS; const double w = q - std::floor(q); return V3{misto(SAGOMA[i][0], SAGOMA[k][0], w), 0, misto(SAGOMA[i][1], SAGOMA[k][1], w)}; };
        for (int l : {1, -1}) m.griglia(t, Mat::timone, NS * 3, 6, [&](double u, double k) { const V3 p = orlo(u); return centro + (p - centro) * (0.01 + 0.99 * k) + Y * (l * 0.026 * std::sqrt(std::max(0.0, 1 - k * k * 0.98))); }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.025, 0, 0.12}, {xt - 0.025, 0, 1.70}, 0.018, 0.012, 7);
        for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xt - 0.04, 0, 0.42}, {xt - 0.04, l * 0.24, 0.42}, 0.013, 0.006, 5), m.tubo(t, Mat::metallo, {xt - 0.04, l * 0.23, 0.42}, {xt - 0.24, 0, 0.42}, 0.0035, 0.0035, 4, false);
        // il pattino: un'asse di frassino imperniata davanti, tenuta giù da due gambe con gli elastici [M]
        const double zt = s.carrello.z_pattino, xp = s.x_pattino;
        const V3 perno{-6.34, 0, f.sotto(-6.34, 0) - 0.03}, terra{xp, 0, zt + 0.02};
        asta(pt, Mat::legno, terra, perno, 0.050, 0.034), m.scatola(pt, Mat::metallo, terra + V3{0.02, 0, -0.012}, unita(V3{1, 0, 0.14}), Y, unita(V3{-0.14, 0, 1}), {0.17, 0.050, 0.010});
        for (int l : {1, -1}) m.tubo(pt, Mat::metallo, {-6.98, l * 0.03, zt + 0.06}, {-6.98, l * 0.08, f.sotto(-6.98, 0.05) + 0.02}, 0.014, 0.014, 6), m.tubo(pt, Mat::metallo, {-6.98, l * 0.03, zt + 0.06}, {-7.40, l * 0.05, f.sotto(-7.40, 0.04) + 0.02}, 0.012, 0.012, 6);
        for (double k : {0.0, 0.025, 0.05}) m.tubo(pt, Mat::gomma, perno + V3{0.02 - k, -0.045, 0.03}, perno + V3{0.02 - k, 0.045, 0.03}, 0.018, 0.018, 7);
    }

    void carrello() {
        const auto& c = s.carrello;
        const auto& in = s.inferiore;
        const double xf = in.x_attacco - in.longheroni.front() * in.corda, xr = in.x_attacco - in.longheroni.back() * in.corda;
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, g = a.id.gamba[k];
            const double y = l * c.y, L = c.semicarreggiata;
            const V3 o{c.x, y, c.z_asse};
            for (int e : {1, -1}) {        // due gambe quasi ritte dal longherone davanti, un puntone lungo da quello dietro [M]
                const V3 giu = o + V3{0, e * 0.27, 0.05};
                asta(g, Mat::metallo, giu + X * 0.05, {xf, y + e * 0.30, in.z - 0.06}, 0.040, 0.019), asta(g, Mat::metallo, giu - X * 0.05, {xr - 0.02, y + e * 0.30, in.z - 0.09}, 0.036, 0.017);
                m.tubo(g, Mat::metallo, {xf, y + e * 0.30, in.z - 0.06}, o + V3{0.02, -e * 0.25, 0.05}, 0.0032, 0.0032, 4, false);
            }
            m.scatola(g, Mat::metallo, o + Z * 0.040, X, Y, Z, {0.060, 0.33, 0.022}), m.scatola(g, Mat::metallo, o + V3{-0.36, 0, 0.22}, unita(V3{1, 0, -0.55}), Y, unita(V3{0.55, 0, 1}), {0.10, 0.20, 0.010});      // la traversa, e dietro la vanga che frena sull'erba [M]
            const int as = a.trova(std::string("asse") + (l > 0 ? " sinistro" : " destro"));
            m.tubo(as, Mat::metallo, o - Y * (L + 0.11), o + Y * (L + 0.11), 0.028, 0.028, 10);
            for (int e : {1, -1}) for (int d : {1, -1}) {      // le molle d'acciaio [F Flight]
                const V3 q = o + V3{d * 0.12, e * 0.25, 0.03};
                m.scatola(g, Mat::metallo, q + X * (d * 0.075), X, Y, Z, {0.010, 0.075, 0.040});
                for (int j = 0; j < 4; ++j) m.tubo(as, Mat::arma, q + V3{-d * 0.08, (j - 1.5) * 0.038, 0}, q + V3{d * 0.07, (j - 1.5) * 0.038, 0.005}, 0.016, 0.016, 7);
            }
            for (int e : {1, -1}) {
                const int r = a.trova(std::string("ruota") + (l > 0 ? " sinistra" : " destra") + (e > 0 ? " esterna" : " interna"));
                const V3 q = a.parti[S(r)].cg;
                const double R = c.raggio_ruota, gr = 0.062;
                m.griglia(r, Mat::gomma, 28, 8, [&](double u, double v) { const double p = 2 * PI * u, h = 2 * PI * v, rr = R - gr + gr * std::cos(h); return q + V3{rr * std::cos(p), gr * std::sin(h), rr * std::sin(p)}; }, true);
                for (int lato : {1, -1}) m.griglia(r, Mat::disco, 28, 3, [&](double u, double v) { const double p = 2 * PI * u, rr = (R - 1.5 * gr) * (1 - v) + 0.001; return q + V3{rr * std::cos(p), lato * (0.036 + 0.055 * v), rr * std::sin(p)}; }, lato > 0);
                m.tubo(r, Mat::metallo, q - Y * 0.115, q + Y * 0.115, 0.036, 0.036, 10);
            }
        }
    }

    void montanti() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::montante && p.tipo != Tipo::cabana) continue;
            const int k = static_cast<int>(i);
            const V3 su = p.cg + p.az * (p.semi.z - 0.03), giu = p.cg - p.az * p.semi.z;
            if (p.nome.starts_with("montante del motore")) {      // una V rovesciata a cavallo della gondola: i due piedi sull'ala, la testa sul longherone [M, vista di fronte]
                for (int e : {1, -1}) asta(k, Mat::metallo, giu + V3{0, e * 0.42, 0.02}, su + V3{0, e * 0.02, 0}, 0.044, 0.019);
                continue;
            }
            asta(k, Mat::metallo, p.tipo == Tipo::cabana ? f.entra(giu, {0, 0, -1}) : giu, su, p.tipo == Tipo::cabana ? 0.034 : 0.050, p.tipo == Tipo::cabana ? 0.017 : 0.022);
        }
        // i due serbatoi a caduta: casse larghe e basse sull'ala, ognuna con tre reggette e il tappo [F Herris, M]
        for (const char* n : {"serbatoio di caduta sinistro", "serbatoio di caduta destro"}) if (const int k = a.trova(n); k >= 0) {
            const auto& p = a.parti[S(k)];
            const auto& w = s.superiore;
            auto sotto = [&](double x, double y) { return punto_ala(w, std::abs(y), y > 0 ? 1 : -1, std::clamp((w.x_attacco - x) / w.corda, 0.02, 0.75), true).z - 0.01; };
            auto cassa = [&](double x, double y, double r) { const double q = std::max(std::pow(std::abs(x), 9.0), std::pow(std::abs(y), 7.0)), X_ = p.cg.x + x * p.semi.x * r, Y_ = p.cg.y + y * p.semi.y * r; return V3{X_, Y_, sotto(X_, Y_) + 0.155 * r * std::sqrt(std::max(0.0, 1 - q))}; };
            m.griglia(k, Mat::cofano, 14, 14, [&](double u, double q) { return cassa(1 - 2 * q, 2 * u - 1, 1.0); });
            for (double y : {-0.72, 0.0, 0.72}) m.griglia(k, Mat::metallo, 1, 14, [&](double u, double q) { return cassa(1 - 2 * q, y + 0.09 * (u - 0.5), 1.012); });
            m.tubo(k, Mat::metallo, cassa(0.52, 0.15 * p.lato, 1.0), cassa(0.52, 0.15 * p.lato, 1.0) + Z * 0.05, 0.034, 0.030, 10);
        }
    }

    void armi() {
        const int prua = a.trova("fusoliera anteriore"), post = a.trova("fusoliera posteriore");
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            const int k = static_cast<int>(i);
            if (p.tipo == Tipo::munizioni && p.nome != "rastrelliera delle bombe") m.scatola(k, Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
            if (p.tipo != Tipo::arma) continue;
            const Arma* w = nullptr;
            for (const auto& q : a.armi) if (q.parte == k) w = &q;
            if (!w) continue;
            f.mitraglia(k, w->perno + X * w->raggio, X, Z, false, true);
            const double R = w->raggio, zr = w->perno.z - 0.100, x0 = w->perno.x;
            if (w->posto == 1) {       // il cerchio di prua gira sul bordo del tondo, e fa da orlo al muso [M]
                m.anello(prua, Mat::legno, {x0, 0, zr}, R, 0.022), m.anello(prua, Mat::metallo, {x0, 0, zr - 0.055}, R - 0.010, 0.014);
                for (int g = 0; g < 12; ++g) { const double q = g * PI / 6, y = (R - 0.01) * std::sin(q), x = x0 + (R - 0.01) * std::cos(q); m.tubo(prua, Mat::metallo, {x, y, zr - 0.02}, {x * 0.985 + x0 * 0.015, y * 0.94, std::min(zr - 0.05, pelle(std::min(x, 2.95), y) - 0.02)}, 0.013, 0.013, 6); }
                const int sed = a.trova("seggiolino dell'osservatore");
                const V3 sella{s.fusoliera.x_osservatore - 0.06, 0, s.fusoliera.z_osservatore - 0.62};
                m.ellissoide(sed, Mat::cuoio, sella, {0.18, 0.17, 0.045}, 16, 7), m.tubo(sed, Mat::metallo, sella - Z * 0.03, {x0, 0, f.sotto(x0, 0) + 0.07}, 0.020, 0.022, 8);
            } else {                   // a poppa un arco dietro il posto, su tre staffe: l'arma ci corre da un fianco all'altro [M]
                cerchio(post, Mat::metallo, {x0 + 0.02, 0, zr}, Z, R + 0.04, 0.018, 30, 0.25, 0.5), cerchio(post, Mat::metallo, {x0 + 0.02, 0, zr - 0.075}, Z, R + 0.04, 0.012, 30, 0.25, 0.5);
                for (int g = 0; g < 5; ++g) { const double q = PI / 2 + PI * (g + 0.25) / 4.5, x = x0 + 0.02 + (R + 0.04) * std::cos(q), y = (R + 0.04) * std::sin(q); m.tubo(post, Mat::metallo, {x, y, zr}, {x, y * 0.94, pelle(x, y * 0.94) - 0.02}, 0.012, 0.012, 6); }
                const int sed = a.trova("seggiolino del mitragliere");
                const auto& pp = a.parti[S(sed)];
                m.scatola(sed, Mat::legno, pp.cg - Z * 0.02, X, Y, Z, {0.15, 0.19, 0.014}), m.scatola(sed, Mat::cuoio, pp.cg, X, Y, Z, {0.14, 0.18, 0.020});
                for (int l : {1, -1}) m.tubo(sed, Mat::metallo, pp.cg + V3{0, l * 0.17, -0.03}, {pp.cg.x, l * 0.24, -0.47}, 0.013, 0.013, 6);
            }
        }
        // i ripari: due gabbie di rete ai fianchi del posto di poppa, perché chi spara, e quello che gli vola via di mano, non finisca nelle eliche [F, 08.11]
        for (int l : {1, -1}) {
            const V3 A{-0.83, l * 0.49, 0.52}, B{-1.36, l * 0.45, 0.50}, C{-0.95, l * 0.66, 0.96}, D{-1.28, l * 0.64, 0.96};
            const V3 q[4]{A, C, D, B};
            for (int k = 0; k < 4; ++k) m.tubo(post, Mat::metallo, q[k], q[(k + 1) % 4], 0.010, 0.010, 6);
            for (int k = 1; k < 9; ++k) { const double u = k / 9.0; m.tubo(post, Mat::metallo, misto3(A, B, u), misto3(C, D, u), 0.0030, 0.0030, 3, false), m.tubo(post, Mat::metallo, misto3(A, C, u), misto3(B, D, u), 0.0030, 0.0030, 3, false); }
        }
    }
    static V3 misto3(V3 a, V3 b, double k) { return a + (b - a) * k; }

    // Le bombe stanno tutte fuori, sotto la fusoliera, e ne va una coppia anche sotto il muso: ce lo misero pesante apposta, che lo sgancio non lo appoppasse troppo [F]
    void bombe() {
        const auto& b = s.bombe;
        const int k = a.trova("rastrelliera delle bombe");
        int fuori = 0;
        for (int n = 0; n < b.quante; ++n) if (s.bomba(n).kg >= 20) ++fuori;
        auto posto = [&](int i, bool piccola) { return piccola ? V3{1.55 - 0.62 * (i / 3), 0.27 * (i % 3 - 1), 0} : fuori < 4 ? V3{0.95, 0.30 * (i - 1), 0} : V3{2.15 - 1.25 * (i / 2), i % 2 ? -0.20 : 0.20, 0}; };
        for (double x : {2.15, 0.90, -0.35}) for (int l : {1, -1}) {      // le tre rastrelliere: due guide e quattro ganci
            m.scatola(k, Mat::metallo, {x, l * 0.20, f.sotto(x, 0.20) - 0.020}, X, Y, Z, {0.36, 0.022, 0.018});
            for (double dx : {-0.24, 0.24}) m.scatola(k, Mat::metallo, {x + dx, l * 0.20, f.sotto(x, 0.20) - 0.055}, X, Y, Z, {0.018, 0.060, 0.030});
        }
        int i = 0;
        for (int n = 0; n < b.quante; ++n) {
            const auto& lotto = s.bomba(n);
            if (lotto.kg < 20) continue;             // le piccole le tira a mano l'uomo di prua: stanno in piedi accanto a lui [F]
            const std::size_t t0 = m.t.size();
            const bool piccola = lotto.kg < 40;
            const double r = piccola ? 0.070 : lotto.kg > 60 ? 0.120 : 0.100, L = piccola ? 0.29 : lotto.kg > 60 ? 0.62 : 0.52;
            V3 c = posto(i++, piccola);
            c.z = f.sotto(c.x, std::abs(c.y)) - 0.075 - r;
            // il corpo di ghisa a goccia, la spoletta in punta, quattro alette in un cerchio
            m.griglia(k, Mat::arma, 14, 14, [&](double u, double q) {
                const double t = 1 - 2 * q, R = t > 0.35 ? std::sqrt(std::max(0.0, 1 - std::pow((t - 0.35) / 0.65, 2))) : std::pow(std::max(0.0, 1 - std::pow((0.35 - t) / 1.42, 2.0)), 0.95), g = 2 * PI * u;
                return c + V3{t * L, r * std::max(0.05, R) * std::cos(g), r * std::max(0.05, R) * std::sin(g)};
            });
            m.tubo(k, Mat::metallo, c + X * (0.97 * L), c + X * (1.06 * L), 0.18 * r, 0.12 * r, 8);
            for (int g = 0; g < 4; ++g) { const double w = PI / 4 + g * PI / 2; const V3 d{0, std::cos(w), std::sin(w)}; m.scatola(k, Mat::metallo, c + V3{-0.84 * L, 0, 0} + d * (0.62 * r), X, d, vett(X, d), {0.16 * L, 0.38 * r, 0.003}); }
            m.tubo(k, Mat::metallo, c - X * (1.00 * L), c - X * (0.84 * L), r * 1.0, r * 1.0, 14, false);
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
    }
};
}  // namespace

void Fabbrica::gotha() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    Gotha t(*this);
    t.fusoliera();
    for (int n = 0; n < a.quanti_motori(); ++n) t.motore(n);
    t.coda(), t.carrello(), t.montanti(), t.armi(), t.bombe(), t.uomini();
}

}  // namespace kots
