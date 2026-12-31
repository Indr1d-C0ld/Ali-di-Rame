// Il Lohner tipo T, sigla L: scafo di mogano dalla prua alta, due posti affiancati, sedici metri d'ala a freccia, il Daimler fra le ali col radiatore ritto davanti, la coda in alto su un traliccio.
// Misure dal disegno dell'L.65 di R. Keimel, particolari dalle fotografie dell'L.127 a Vigna di Valle: dossier 65

#include "con_scafo.hpp"

namespace kots {

namespace {
struct Lohner : ScafoComune {
    using ScafoComune::ScafoComune;
    static constexpr double PAV = -0.30;

    // la cuffia che sale dal ponte fino al parabrezza [M]
    V3 cuffia(double x, double u) const {
        const double k = std::clamp((2.23 - x) / 1.12, 0.0, 1.0), giu = f.taglio(x).su - 0.012, g = PI * u, w = misto(0.46, 0.50, k);
        return {x, w * std::copysign(std::pow(std::abs(std::cos(g)), 0.55), std::cos(g)), giu + 0.012 + 0.32 * k * k * std::pow(std::sin(g), 0.42)};
    }
    void scafo() {
        guscio_e_ossa(2.95, -4.4);
        m.griglia(a.id.fus, Mat::fusoliera, 16, 10, [&](double u, double k) { return cuffia(misto(2.23, 1.11, k), u); });
        for (int i = 0; i < 16; ++i) m.tubo(a.id.fus, Mat::cuoio, cuffia(1.11, i / 16.0), cuffia(1.11, (i + 1) / 16.0), 0.013, 0.013, 6, false);
        cerchio(a.id.fus, Mat::metallo, {s.fusoliera.x_muso + 0.015, 0, 0.45}, Y, 0.036, 0.009, 14);
        for (double x : {2.72, -2.05, -3.10, -3.95}) {                                 // i portelli tondi sul ponte [M]
            const double z = f.taglio(x).su;
            m.tubo(di(x), Mat::legno, {x, 0, z - 0.004}, {x, 0, z + 0.012}, 0.105, 0.105, 18), m.tubo(di(x), Mat::metallo, {x, -0.05, z + 0.020}, {x, 0.05, z + 0.020}, 0.006, 0.006, 6);
        }
        for (int l : {1, -1}) {                      // le due cinghie dello scafo e le bitte
            const double x = 2.95, z = f.taglio(x).su;
            m.tubo(a.id.fus, Mat::metallo, {x, l * 0.16, z - 0.01}, {x, l * 0.16, z + 0.065}, 0.014, 0.014, 8), m.tubo(a.id.fus, Mat::metallo, {x - 0.05, l * 0.16, z + 0.060}, {x + 0.05, l * 0.16, z + 0.060}, 0.011, 0.011, 7);
        }
    }
    void posto() {
        const int abit = a.id.abitacolo, fu = a.id.fus;
        dentro_il_posto(s.fusoliera.x_abitacolo + 0.02, 0.36, PAV), seggiolino(a.trova("seggiolino"), PAV), seggiolino(a.trova("seggiolino dell'osservatore"), PAV), orlo(0.76, 0.36, 0.475, 5);
        for (int l : {1, -1}) {                      // due lastre ritte nel loro telaio, una per uomo [M]
            const V3 b{1.10, l * 0.235, 0.85};
            m.griglia(fu, Mat::vetro, 1, 1, [&](double u, double k) { return b + V3{-0.03 * k, (2 * u - 1) * 0.215, 0.27 * k}; }, false, true);
            for (int e : {1, -1}) m.tubo(fu, Mat::metallo, b + V3{0, e * 0.215, 0}, b + V3{-0.03, e * 0.215, 0.27}, 0.007, 0.007, 6);
            m.tubo(fu, Mat::metallo, b + V3{-0.03, -0.215, 0.27}, b + V3{-0.03, 0.215, 0.27}, 0.007, 0.007, 6);
        }
        const double yp = s.fusoliera.y_pilota, xs = s.fusoliera.x_abitacolo - 0.17;     // un volante per chi pilota, e la pedaliera [S]
        m.tubo(abit, Mat::metallo, {xs + 0.10, yp, PAV}, {xs, yp, 0.24}, 0.018, 0.016, 8), cerchio(abit, Mat::legno, {xs - 0.02, yp, 0.27}, unita(V3{1, 0, -0.35}), 0.150, 0.013, 24);
        for (int k = 0; k < 4; ++k) { const double g = k * PI / 2; m.tubo(abit, Mat::metallo, {xs - 0.02, yp, 0.27}, {xs - 0.02 + 0.05 * std::sin(g), yp + 0.15 * std::cos(g), 0.27 + 0.141 * std::sin(g)}, 0.006, 0.006, 5, false); }
        m.tubo(fu, Mat::legno, {1.56, yp - 0.20, PAV + 0.08}, {1.56, yp + 0.20, PAV + 0.08}, 0.018, 0.018, 7);
        m.scatola(abit, Mat::legno, {0.44, -0.02, -0.06}, X, Y, Z, {0.05, 0.05, 0.22});      // la gabbia dei piccioni sta in mezzo, dietro i sedili [F: c'era; dove è S]
        for (const auto& w : a.armi) {
            f.mitraglia(w.parte, w.perno + X * w.raggio, X, Z, false, true);
            const V3 piede{w.perno.x + 0.02, w.perno.y, f.taglio(w.perno.x).su};
            m.tubo(fu, Mat::metallo, piede, w.perno - Z * 0.06, 0.020, 0.016, 9), m.tubo(fu, Mat::metallo, piede + X * 0.20, w.perno - Z * 0.12, 0.011, 0.011, 7);
        }
        for (std::size_t i = 0; i < a.parti.size(); ++i) if (const auto& p = a.parti[i]; p.tipo == Tipo::munizioni && !p.nome.starts_with("rastrelliera")) m.scatola(static_cast<int>(i), Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
    }

    // il Daimler su due travi, retto da una croce di tubi: dal bordo dello scafo sale stretta al motore e si riapre fino all'ala [M]
    void motore() {
        const int cof = a.trova("cofano"), ra = a.trova("radiatore");
        const V3 o = a.sede_n(0).dove;
        auto P = [&](double u, double v, double w) { return o + V3{u, v, w}; };
        sei_cilindri(0.178, 0.45, 0.074, 0.45);
        const double su = s.superiore.z - 0.05;
        for (int l : {1, -1}) {
            m.scatola(cof, Mat::legno, P(0.10, l * 0.185, -0.045), X, Y, Z, {0.80, 0.030, 0.045});
            for (double x : {0.50, -0.46}) {
                const double giu = f.taglio(x).su - 0.01;
                m.tubo(a.id.abitacolo, Mat::metallo, {x, l * 0.86, s.inferiore.z + 0.05}, P(x - o.x, l * 0.19, -0.09), 0.020, 0.020, 8);      // il puntone largo, dall'ala bassa
                m.tubo(a.id.abitacolo, Mat::metallo, {x, l * 0.36, giu}, P(x - o.x, l * 0.19, -0.09), 0.020, 0.020, 8);
                m.tubo(cof, Mat::metallo, P(x - o.x, l * 0.19, -0.02), {x + 0.06, l * 0.80, su}, 0.018, 0.018, 8);
            }
            m.tubo(cof, Mat::metallo, P(-0.36, l * 0.19, -0.02), {0.50, l * 0.78, su}, 0.011, 0.011, 6), m.tubo(a.id.abitacolo, Mat::metallo, {-0.46, l * 0.38, f.taglio(-0.46).su}, P(0.60, l * 0.19, -0.09), 0.013, 0.013, 7);
        }
        cassa_radiante(ra);                          // la scatola ritta davanti, col tetto a due falde e il tappo in cima [M, F]
        if (ra >= 0) {
            const auto& r = a.parti[S(ra)];
            m.griglia(ra, Mat::cofano, 4, 1, [&](double u, double k) { return r.cg + V3{(2 * k - 1) * (r.semi.x + 0.014), (2 * u - 1) * (r.semi.y + 0.024), r.semi.z + 0.10 * std::min(1.0, 2 * (1 - std::abs(2 * u - 1)))}; });
            for (int e : {1, -1}) m.griglia(ra, Mat::cofano, 4, 1, [&](double u, double k) { return r.cg + V3{e * (r.semi.x + 0.014), (2 * u - 1) * (r.semi.y + 0.024), r.semi.z + 0.10 * k * std::min(1.0, 2 * (1 - std::abs(2 * u - 1)))}; }, false, true);
            m.scatola(ra, Mat::cofano, r.cg - Z * (r.semi.z + 0.02), X, Y, Z, {r.semi.x + 0.014, r.semi.y + 0.024, 0.024}), m.tubo(ra, Mat::metallo, r.cg + Z * (r.semi.z + 0.10), r.cg + Z * (r.semi.z + 0.15), 0.028, 0.028, 10);
            for (int l : {1, -1}) m.tubo(ra, Mat::metallo, r.cg + V3{-0.03, l * r.semi.y, -r.semi.z}, P(0.72, l * 0.185, -0.04), 0.012, 0.012, 7);
            curva(ra, Mat::radiatore, {r.cg + V3{-0.05, 0.08, 0.33}, r.cg + V3{-0.16, 0.06, 0.36}, P(0.52, 0.02, 0.53)}, 0.021, 8), curva(ra, Mat::radiatore, {r.cg + V3{-0.05, -0.08, -0.34}, r.cg + V3{-0.14, -0.09, -0.36}, P(0.50, -0.10, 0.06)}, 0.021, 8);
        }
        elica(0.215);
    }
    void serbatoi() {
        const int alto = a.trova("serbatoio a caduta"), dentro = a.trova("serbatoio principale");
        if (dentro >= 0) { const auto& p = a.parti[S(dentro)]; m.scatola(dentro, Mat::cofano, p.cg, X, Y, Z, p.semi, true); }
        if (alto >= 0) {                             // il cilindro sopra l'ala, su quattro piedini [M]
            const auto& p = a.parti[S(alto)];
            const V3 c = p.cg;
            m.tubo(alto, Mat::cofano, c - X * p.semi.x, c + X * p.semi.x, p.semi.z, p.semi.z, 16);
            for (int e : {1, -1}) m.ellissoide(alto, Mat::cofano, c + X * (e * p.semi.x), {0.035, p.semi.z, p.semi.z}, 14, 7);
            for (double x : {-0.6, 0.6}) { m.tubo(alto, Mat::metallo, c + V3{x * p.semi.x - 0.010, 0, 0}, c + V3{x * p.semi.x + 0.010, 0, 0}, p.semi.z + 0.004, p.semi.z + 0.004, 16); for (int l : {1, -1}) m.tubo(alto, Mat::metallo, c + V3{x * p.semi.x, l * 0.06, -0.06}, {c.x + x * p.semi.x, l * 0.10, s.superiore.z + 0.02}, 0.010, 0.010, 6); }
            m.tubo(alto, Mat::metallo, c + Z * p.semi.z, c + Z * (p.semi.z + 0.04), 0.024, 0.024, 9), m.tubo(alto, Mat::metallo, {c.x - 0.15, 0.03, c.z - 0.08}, {c.x - 0.35, 0.10, 2.00}, 0.007, 0.007, 6);
        }
    }

    // la coda sta un metro e mezzo sopra la chiglia, su un traliccio di tubi: pianta rettangolare con gli angoli tondi, una deriva alta e trapezia [M]
    void coda() {
        const auto& c = s.coda;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = x0 - c.corda_stabilizzatore, b = c.semiapertura, z = c.z_stabilizzatore;
        auto spunta = [&](double y) { const double k = (std::abs(y) - (b - 0.22)) / 0.22; return k <= 0 ? 0.0 : 0.22 * (1 - std::sqrt(std::max(0.0, 1 - k * k))); };      // gli angoli
        const int de = a.trova("deriva"), t = a.trova("timone"), tr = trave;
        for (int l : {1, -1}) {
            const int st = a.trova("stabilizzatore" + lato_di(l)), eq = a.trova("equilibratore" + lato_di(l));
            for (bool su : {true, false}) {
                m.griglia(st, Mat::coda, 7, 16, [&](double u, double k) { const double y = b * k * 0.998; return V3{misto(x0 - spunta(y), xc, u), l * y, z + (su ? 1 : -1) * 0.028 * std::pow(std::max(0.0, std::sin(PI * (0.05 + 0.52 * u))), 0.8)}; }, su == (l > 0));
                m.griglia(eq, Mat::coda, 6, 16, [&](double u, double k) { const double y = misto(0.16 * u + 0.02, b * 0.998, k); return V3{misto(xc - 0.012, xc - c.corda_equilibratore + spunta(y), u), l * y, z + (su ? 1 : -1) * 0.026 * (1 - u * 0.93)}; }, su == (l > 0));
            }
            for (double y = 0.27; y < b; y += 0.40) m.griglia(st, Mat::scheletro, 4, 1, [&](double u, double k) { return V3{misto(x0 - 0.02, xc, u), l * y, z + misto(-0.020, 0.020, k)}; }, false, true), m.griglia(eq, Mat::scheletro, 4, 1, [&](double u, double k) { return V3{misto(xc, xc - c.corda_equilibratore + 0.03, u), l * y, z + misto(-0.016, 0.016, k) * (1 - 0.8 * u)}; }, false, true);
            // il traliccio: due gambe davanti, due dritte, due che vanno a reggere la cerniera
            const double zd = f.taglio(-4.35).su - 0.01;
            m.tubo(tr, Mat::metallo, {-4.35, l * 0.12, zd}, {x0 - 0.06, l * 0.56, z - 0.02}, 0.018, 0.018, 8), m.tubo(tr, Mat::metallo, {-5.38, l * 0.05, f.taglio(-5.38).su}, {x0 - 0.10, l * 0.56, z - 0.02}, 0.014, 0.014, 8);
            m.tubo(tr, Mat::metallo, {-5.44, l * 0.03, f.taglio(-5.44).su}, {xc + 0.03, l * 0.50, z - 0.02}, 0.018, 0.018, 8);
            m.tubo(de, Mat::metallo, {x0 - 0.05, l * 0.30, z + 0.02}, {xc + 0.02, 0, z + 0.92}, 0.014, 0.014, 7);
            m.tubo(tr, Mat::metallo, {-2.10, l * 0.36, f.taglio(-2.10).su}, {xc + 0.02, l * 0.02, z + 0.55}, 0.0024, 0.0024, 4, false), m.tubo(tr, Mat::metallo, {-2.10, l * 0.36, f.taglio(-2.10).su}, {xc + 0.10, l * 1.05, z}, 0.0024, 0.0024, 4, false);
            for (int e : {1, -1}) m.tubo(eq, Mat::metallo, {xc - 0.05, l * 0.48, z}, {xc - 0.05, l * 0.48, z + e * 0.24}, 0.011, 0.005, 5), m.tubo(eq, Mat::metallo, {xc - 0.05, l * 0.48, z + e * 0.235}, {xc - 0.48, l * 0.48, z}, 0.0024, 0.0024, 4, false);
            m.tubo(t, Mat::metallo, {xc - 0.05, 0, z + 0.36}, {xc - 0.05, l * 0.22, z + 0.36}, 0.011, 0.005, 5), m.tubo(t, Mat::metallo, {xc - 0.05, l * 0.215, z + 0.36}, {xc - 0.55, 0, z + 0.42}, 0.0024, 0.0024, 4, false);
        }
        m.tubo(tr, Mat::metallo, {-3.82, 0, f.taglio(-3.82).su}, {-3.82, 0, 0.66}, 0.014, 0.012, 7), m.tubo(tr, Mat::metallo, {-3.82, 0, 0.64}, {-4.30, 0, f.taglio(-4.30).su}, 0.012, 0.012, 7);      // l'alberello dei rinvii
        lastra(de, Mat::coda, {{xc, z + 0.03}, {xc + 0.40, z + 0.03}, {xc + 0.79, z + 0.03}, {xc + 0.80, z + 0.40}, {xc + 0.79, z + 0.68}, {xc + 0.73, z + 0.77}, {xc + 0.40, z + 0.86}, {xc, z + 0.98}, {xc, z + 0.5}}, {xc + 0.38, 0, z + 0.45}, 0.026);
        lastra(t, Mat::timone, {{xc - 0.012, z + 0.07}, {xc - 0.40, z + 0.13}, {xc - 0.70, z + 0.21}, {xc - 0.80, z + 0.30}, {xc - 0.81, z + 0.70}, {xc - 0.81, z + 1.10}, {xc - 0.76, z + 1.19}, {xc - 0.68, z + 1.19}, {xc - 0.35, z + 1.09}, {xc - 0.012, z + 0.99}, {xc - 0.012, z + 0.55}}, {xc - 0.42, 0, z + 0.62}, 0.022);
        m.tubo(t, Mat::metallo, {xc, 0, z - 0.02}, {xc, 0, z + 1.0}, 0.014, 0.012, 7);
    }
    // sotto l'ala bassa, dietro: barchette lunghe di legno verniciato, col fondo che sale davanti e dietro si assottiglia [M]
    void barchette() {
        const auto& g = s.scafo;
        for (int l : {1, -1}) {
            const int k = a.trova("galleggiante" + lato_di(l));
            if (k < 0) continue;
            const V3 c = a.parti[S(k)].cg;
            m.griglia(k, Mat::disco, 20, 14, [&](double u, double q) {
                const double x = 1 - 2 * q, p = 2 * PI * u, e = 0.36, su = 0.5 * g.alto * (1 - 0.06 * x * x), giu = x > 0 ? misto(-0.5, 0.12, std::pow(x, 3.0)) * g.alto : misto(-0.5, 0.44, std::pow(-x, 1.35)) * g.alto;
                const double w = g.largo / 2 * (x > 0 ? std::pow(std::max(0.0, 1 - std::pow(x, 6.0)), 0.5) : misto(1.0, 0.45, std::pow(-x, 1.6))) + 0.004, chiude = std::abs(x) > 0.999 ? 0.02 : 1.0;
                const double cy = std::copysign(std::pow(std::abs(std::cos(p)), e), std::cos(p)), cz = std::copysign(std::pow(std::abs(std::sin(p)), e), std::sin(p));
                return c + V3{x * g.lungo / 2, -w * cy * chiude, 0.5 * (su + giu) + 0.5 * (su - giu) * cz * chiude};
            });
            for (double x : {0.62, -0.45}) for (int e : {1, -1}) {
                const V3 alto_ = punto_ala(s.inferiore, g.y + e * 0.10, l, x > 0 ? 0.14 : 0.66, false);
                m.tubo(k, Mat::metallo, c + V3{x * g.lungo / 2, e * 0.10, g.alto / 2 - 0.02}, alto_, 0.013, 0.013, 7);
            }
        }
    }
};
}  // namespace

void Fabbrica::scafo_lohner() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    Lohner t(*this);
    t.coda_dello_scafo = a.trova("fusoliera posteriore"), t.trave = a.trova("trave di coda");
    t.scafo(), t.posto(), t.motore(), t.serbatoi(), t.coda(), t.barchette(), t.olio_e_montanti(Mat::metallo, 0.024, 0.032, 0.018), t.squadrette(6.60), t.uomini();
}

}  // namespace kots
