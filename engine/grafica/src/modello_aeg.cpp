#include "pezzi.hpp"

// L'AEG G.IV: una fusoliera sola, squadrata, e due gondole posate su cavalletti di tubo sopra l'ala bassa. Misure dal disegno quotato francese (79,4 punti per metro),
// particolari dal rapporto britannico del 1918 e dalle sue fotografie: la rotaia di prua col sedile che gira, le sbarre che salvano le eliche, i due mezzi radiatori con la fessura in mezzo,
// lo scarico a destra col cono nella bocca, le molle a spirale del carrello, le fasce delle bombe sotto l'ala. Dossier 59

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
using pezzi::X, pezzi::Y, pezzi::Z;

struct Bimotore : Pezzi {
    Fabbrica& f;
    const Velivolo& a;
    const Scheda& s;
    explicit Bimotore(Fabbrica& q) : Pezzi{q.m}, f(q), a(q.a), s(q.s) {}

    double dorso(double x) const { return f.taglio(x).su; }
    // dove un punto della pelle sta alla larghezza y: l'orlo di una torretta segue la curva del muso
    double pelle(double x, double y) const {
        const Sezione z = f.taglio(x);
        const double h = 0.5 * (z.su - z.giu);
        return 0.5 * (z.su + z.giu) + h * std::pow(std::max(0.0, 1 - std::pow(std::min(0.985, std::abs(y) / z.w), z.n)), 1 / z.n);
    }

    void fusoliera() {
        const auto& q = s.fusoliera;
        const int prua = a.trova("fusoliera anteriore"), abit = a.trova("abitacolo"), post = a.trova("fusoliera posteriore"), coda_ = a.trova("trave di coda");
        const double x0 = f.sez.front().x, w = q.semilarghezza;
        m.griglia(prua, Mat::fusoliera, 28, 4, [&](double u, double k) { const V3 p = f.guscio(x0, u), c{x0 + 0.012, 0, 0.5 * (f.sez.front().su + f.sez.front().giu)}; return c + (p - c) * (0.02 + 0.98 * k); });
        const struct { int parte; double da, a; } tratti[]{{prua, x0, q.x_abitacolo}, {abit, q.x_abitacolo, q.x_posteriore}, {post, q.x_posteriore, q.x_coda}, {coda_, q.x_coda, q.x_fine}};
        for (const auto& t : tratti) {
            const int nv = std::max(4, static_cast<int>(std::ceil((t.da - t.a) / 0.10)));
            m.griglia(t.parte, Mat::fusoliera, 36, nv, [&](double u, double k) { return f.guscio(misto(t.da, t.a, k), u); });
        }
        m.griglia(coda_, Mat::fusoliera, 28, 2, [&](double u, double k) { const V3 p = f.guscio(q.x_fine, u), c{q.x_fine - 0.01, 0, 0.30}; return p + (c - p) * (0.98 * k); });
        // il traliccio: tubo d'acciaio da trenta millimetri, saldato; quattro correnti, i ritti, i traversi e le diagonali di filo [F]
        for (const auto& t : tratti) {
            auto angolo = [&](double x, int l, int su) { const Sezione z = f.taglio(x); return V3{x, l * z.w * 0.915, su ? z.su - 0.10 * (z.su - z.giu) : z.giu + 0.07 * (z.su - z.giu)}; };
            const double da = std::min(t.da, 2.10), fin = std::max(t.a, q.x_fine + 0.25);
            const int campate = std::max(1, static_cast<int>(std::round((da - fin) / 0.62)));
            for (int n = 0; n < campate; ++n) {
                const double xa = misto(da, fin, double(n) / campate), xb = misto(da, fin, double(n + 1) / campate);
                const std::size_t t0 = m.t.size();
                for (int l : {1, -1}) {
                    for (int h : {0, 1}) m.tubo(t.parte, Mat::metallo, angolo(xa, l, h), angolo(xb, l, h), 0.015, 0.015, 6, false);
                    m.tubo(t.parte, Mat::metallo, angolo(xb, l, 0), angolo(xb, l, 1), 0.012, 0.012, 6, false);
                    m.tubo(t.parte, Mat::metallo, angolo(xa, l, n % 2), angolo(xb, l, 1 - n % 2), 0.004, 0.004, 4, false);
                }
                m.tubo(t.parte, Mat::metallo, angolo(xb, 1, 0), angolo(xb, -1, 0), 0.012, 0.012, 6, false);
                for (std::size_t j = t0; j < m.t.size(); ++j) m.t[j].scheletro = true;
            }
        }
        // il pavimento, da prua fin dietro al mitragliere: a destra, sopra la rastrelliera delle bombe, è anche il corridoio
        for (const auto& t : tratti) {
            const double da = std::min(t.da, 2.05), fin = std::max(t.a, -2.55);
            if (da > fin) m.griglia(t.parte, Mat::legno, 3, 6, [&](double u, double k) { const double x = misto(da, fin, k), z = std::max(f.taglio(x).giu + (x > 0.5 ? 0.12 : 0.06), -0.50); double w_ = 0.94 * f.taglio(x).w; while (w_ > 0.10 && f.sotto(x, w_) > z - 0.02) w_ -= 0.01; return V3{x, (2 * u - 1) * w_, z}; });
        }
        for (const auto& t : a.serbatoi) if (!a.parti[S(t.parte)].nome.starts_with("serbatoio di caduta")) {      // i due da 270 litri, sotto i sedili
            const auto& p = a.parti[S(t.parte)];
            m.scatola(t.parte, Mat::cofano, p.cg, X, Y, Z, p.semi);
            for (double x : {-0.6, 0.0, 0.6}) m.scatola(t.parte, Mat::metallo, p.cg + X * (x * p.semi.x), X, Y, Z, {0.018, p.semi.y + 0.004, p.semi.z + 0.004});
        }
        // la paratia davanti ai piloti con la tavola degli strumenti: a destra si passa sotto, carponi, verso prua
        const double xq = q.x_abitacolo + 0.03;
        auto tavola = [&](double u, double k) { const double y = (u - 0.5) * 1.84 * w, alto = pelle(xq, y) - 0.02, basso = y < -0.10 ? 0.30 : 0.12; return V3{xq, y, basso + (alto - basso) * k}; };
        m.griglia(abit, Mat::legno, 20, 3, tavola, true), m.griglia(prua, Mat::legno, 20, 3, [&](double u, double k) { return tavola(u, k) + X * 0.02; });
        for (int l : {1, -1}) {        // il sedile di chi pilota, con lo schienale; a destra quello pieghevole dell'aiuto [F]
            const int sed = l > 0 ? a.trova("seggiolino") : abit;
            const double y = l * q.y_pilota, xs = q.x_abitacolo - 0.52, zs = q.z_pilota;
            if (l < 0) { m.scatola(sed, Mat::cuoio, {xs - 0.10, y, zs - 0.03}, X, Y, Z, {0.15, 0.16, 0.022}), m.tubo(sed, Mat::metallo, {xs + 0.02, y, zs - 0.04}, {xs - 0.20, y - 0.10, -0.18}, 0.011, 0.011, 6); continue; }
            m.scatola(sed, Mat::cuoio, {xs - 0.02, y, zs - 0.055}, X, Y, Z, {0.19, 0.20, 0.035}), m.scatola(sed, Mat::legno, {xs - 0.22, y, zs + 0.17}, unita(V3{1, 0, 0.12}), Y, unita(V3{-0.12, 0, 1}), {0.014, 0.21, 0.25});
            const V3 piede{xs + 0.64, y, -0.18}, testa{xs + 0.45, y, zs + 0.27}, asse = unita(V3{-0.86, 0, 0.51});
            m.tubo(abit, Mat::metallo, piede, testa, 0.020, 0.018, 8), cerchio(abit, Mat::legno, testa + asse * 0.030, asse, 0.180, 0.013, 26);
            for (int k = 0; k < 4; ++k) { const double g = k * PI / 2 + PI / 4; const V3 e = Y * std::cos(g) + vett(asse, Y) * std::sin(g); m.tubo(abit, Mat::legno, testa + asse * 0.02, testa + asse * 0.030 + e * 0.175, 0.009, 0.008, 5); }
        }
        // l'orlo imbottito dei posti, e il parabrezza basso davanti a chi pilota
        auto orlo = [&](int parte, double xa, double xb, double mezza, double r) {
            std::vector<V3> v;
            for (int k = 0; k <= 32; ++k) { const double g = 2 * PI * k / 32, c = std::cos(g), d = std::sin(g), e = 0.55; const double x = 0.5 * (xa + xb) + 0.5 * (xa - xb) * std::copysign(std::pow(std::abs(c), e), c), y = mezza * std::copysign(std::pow(std::abs(d), e), d); v.push_back({x, y, pelle(x, y) + 0.004}); }
            curva(parte, Mat::cuoio, v, r, 7);
        };
        orlo(abit, 0.50, -0.38, 0.585, 0.020), orlo(post, -0.93, -2.06, 0.475, 0.020);
        for (int k = 0; k < 2; ++k) {
            const double yc = k ? -q.y_pilota : q.y_pilota;
            m.griglia(abit, Mat::vetro, 8, 2, [&](double u, double v) { const double g = (u - 0.5) * 1.5, y = yc + 0.24 * std::sin(g); const double x = q.x_abitacolo + 0.02 + 0.10 * std::cos(g) - 0.10 * v; return V3{x, y, pelle(x, y) - 0.01 + 0.17 * v}; });
        }
        // la botola nel fondo, dietro al mitragliere, coi suoi finestrini di celluloide [F]
        const double xb = -2.62;
        m.griglia(post, Mat::fusoliera, 4, 4, [&](double u, double k) { const double x = xb + 0.36 - 0.72 * k, y = 0.62 * (u - 0.5); return V3{x, y, f.sotto(x, y) - 0.008}; }, true);
        for (int l : {1, -1}) m.griglia(post, Mat::vetro, 2, 2, [&](double u, double k) { const double x = xb + 0.18 - 0.30 * k, y = l * 0.14 + 0.18 * (u - 0.5); return V3{x, y, f.sotto(x, y) - 0.014}; }, true);
        // i due fari d'atterraggio nel ventre del muso, a filo
        for (int l : {1, -1}) m.ellissoide(prua, Mat::vetro, {1.98, l * 0.20, f.sotto(1.98, 0.20) + 0.012}, {0.075, 0.075, 0.030}, 12, 6);
        // la staffa per salire, a sinistra, e le maniglie
        for (double x : {-1.10, 0.20}) for (double dx : {-0.07, 0.07}) m.tubo(x > 0 ? abit : post, Mat::metallo, {x + dx, w * 0.96, -0.42}, {x + dx, w + 0.045, -0.60}, 0.010, 0.010, 6);
        for (double x : {-1.10, 0.20}) m.tubo(x > 0 ? abit : post, Mat::metallo, {x + 0.08, w + 0.045, -0.60}, {x - 0.08, w + 0.045, -0.60}, 0.012, 0.012, 6);
        // l'antenna del telegrafo: il cilindro di guida sotto la pancia
        m.tubo(post, Mat::metallo, {-0.86, -0.22, f.sotto(-0.86, 0.22) + 0.02}, {-0.86, -0.22, f.sotto(-0.86, 0.22) - 0.22}, 0.022, 0.022, 9);
    }

    // Mercedes D.IVa: sei cilindri separati nelle loro camicie saldate, l'asse a camme in testa, l'aspirazione a sinistra, lo scarico a destra
    void motore(int n) {
        const auto& sd = a.sede_n(n);
        const int mo = a.parte_motore(n), ra = sd.radiatore, cof = a.trova("cofano del motore " + sd.nome), regge = a.trova("piano centrale inferiore");
        const V3 o = sd.dove;
        auto P = [&](double u, double v, double w) { return o + V3{u, v, w}; };
        const auto& mz = a.parti[S(a.mozzo_n(n))];
        m.scatola(mo, Mat::metallo, P(-0.02, 0, 0.02), X, Y, Z, {0.72, 0.130, 0.115}), m.ellissoide(mo, Mat::metallo, P(-0.05, 0, -0.11), {0.70, 0.120, 0.125}, 16, 7);
        const double primo = 0.545, passo = 0.226, testa = 0.665;
        for (int i = 0; i < 6; ++i) {
            const double u = primo - passo * i;
            m.tubo(mo, Mat::cilindro, P(u, 0, 0.12), P(u, 0, testa), 0.093, 0.093, 14), m.ellissoide(mo, Mat::cilindro, P(u, 0, testa), {0.093, 0.093, 0.030}, 14, 5);
            m.tubo(mo, Mat::metallo, P(u, 0, 0.125), P(u, 0, 0.150), 0.104, 0.104, 14), m.tubo(mo, Mat::metallo, P(u, 0, 0.40), P(u, 0, 0.412), 0.096, 0.096, 14);
            for (double e : {-0.040, 0.040}) m.tubo(mo, Mat::metallo, P(u + e, 0, testa + 0.02), P(u + e, 0, testa + 0.085), 0.013, 0.013, 6), m.scatola(mo, Mat::radiatore, P(u + e, 0.030 * (e > 0 ? 1 : -1), testa + 0.095), X, Y, Z, {0.010, 0.048, 0.010});
            m.tubo(mo, Mat::radiatore, P(u, -0.070, 0.600), P(u, -0.215, 0.640), 0.034, 0.036, 9, false);
            m.tubo(mo, Mat::metallo, P(u, 0.070, 0.590), P(u, 0.150, 0.560), 0.028, 0.028, 8);
            m.tubo(mo, Mat::metallo, P(u, 0.085, 0.48), P(u, 0.130, 0.22), 0.0045, 0.0045, 4, false);
        }
        m.tubo(mo, Mat::metallo, P(primo + 0.05, 0, testa + 0.095), P(primo - 5 * passo - 0.10, 0, testa + 0.095), 0.026, 0.026, 10);                                                       // l'asse a camme nella sua scatola
        m.tubo(mo, Mat::metallo, P(primo - 5 * passo - 0.13, 0, testa + 0.10), P(primo - 5 * passo - 0.13, 0, 0.10), 0.030, 0.030, 9), m.ellissoide(mo, Mat::metallo, P(primo - 5 * passo - 0.13, 0, testa + 0.10), {0.048, 0.042, 0.040}, 10, 6);
        m.tubo(mo, Mat::metallo, P(primo + 0.03, 0.150, 0.555), P(primo - 5 * passo, 0.150, 0.555), 0.033, 0.033, 10);                                                                          // il condotto d'aspirazione
        m.tubo(mo, Mat::radiatore, P(primo, 0.02, testa + 0.045), P(primo - 5 * passo, 0.02, testa + 0.045), 0.018, 0.018, 8, false);                                                          // l'acqua, da testa a testa
        for (int g : {1, -1}) m.scatola(mo, Mat::arma, P(-0.66, g * 0.105, 0.18), X, Y, Z, {0.045, 0.035, 0.055});                                                                              // i magneti
        m.tubo(mo, Mat::metallo, P(0.68, 0, 0), mz.cg, 0.062, 0.045, 12);
        // lo scarico: un collettore grosso, diritto all'indietro lungo l'orlo destro del cofano, e in fondo una campana col cono rovesciato [F, foto]
        const V3 e0 = P(primo + 0.08, -0.255, 0.655), e1 = P(-0.93, -0.262, 0.640), e2 = P(-1.12, -0.264, 0.636);
        m.tubo(mo, Mat::radiatore, e0, e1, 0.058, 0.066, 14), m.tubo(mo, Mat::radiatore, e1, e2, 0.066, 0.098, 14, false), m.ellissoide(mo, Mat::radiatore, e0, {0.050, 0.058, 0.058}, 12, 7);
        m.tubo(mo, Mat::radiatore, e2 + X * 0.10, e2 + X * 0.005, 0.012, 0.070, 14);
        for (double x : {0.30, -0.35}) m.tubo(mo, Mat::metallo, P(x + 0.012, -0.258, 0.650), P(x - 0.012, -0.258, 0.650), 0.069, 0.069, 14);

        // il radiatore: due metà verticali con una fessura in mezzo, un serbatoio sopra col tubo di sfogo, le persiane sui fianchi [F]
        const auto& r = a.parti[S(ra)];
        const V3 c = r.cg, e = r.semi;
        const double met = 0.5 * (e.y - 0.022);
        for (int l : {1, -1}) {
            const V3 q = c + Y * (l * (0.022 + met));
            for (int g : {1, -1}) m.griglia(ra, Mat::radiatore, 4, 9, [&](double u, double k) { return q + V3{g * e.x * 0.94, (2 * u - 1) * (met - 0.010), (2 * k - 1) * (e.z - 0.03)}; }, g < 0);
            for (int g : {1, -1}) m.scatola(ra, Mat::cofano, q + Y * (g * (met - 0.004)), X, Y, Z, {e.x + 0.004, 0.008, e.z});
            for (int h = 0; h < 4; ++h) { const double y = q.y + (h - 1.5) * persiana_aeg; m.scatola(ra, Mat::persiana, {c.x + e.x + 0.028, y, c.z}, X, Y, Z, {0.003, 0.47 * persiana_aeg, e.z - 0.05}); }      // chiuse; il pittore le gira sul loro filo
            m.tubo(ra, Mat::metallo, {c.x + e.x + 0.03, q.y - met, c.z}, {c.x + e.x + 0.03, q.y + met, c.z}, 0.006, 0.006, 5);
        }
        m.scatola(ra, Mat::cofano, c + Z * (e.z + 0.030), X, Y, Z, {e.x + 0.012, e.y + 0.008, 0.045}), m.scatola(ra, Mat::cofano, c - Z * (e.z - 0.008), X, Y, Z, {e.x + 0.006, e.y + 0.006, 0.026});
        m.tubo(ra, Mat::metallo, c + Z * (e.z + 0.07), c + Z * (e.z + 0.135), 0.030, 0.026, 10), m.tubo(ra, Mat::metallo, c + Z * (e.z + 0.13), c + Z * (e.z + 0.27), 0.010, 0.010, 6);
        curva(ra, Mat::radiatore, {P(primo, 0.02, testa + 0.045), P(primo + 0.14, 0.05, testa + 0.09), c + V3{-e.x, 0.08, e.z - 0.02}}, 0.024, 8);
        for (int l : {1, -1}) m.tubo(cof, Mat::metallo, c + V3{-e.x, l * e.y * 0.9, e.z - 0.05}, P(0.10, l * 0.262, 0.56), 0.009, 0.009, 6);

        // il cofano: pannelli d'alluminio a girelle su un telaietto di tubo. Il coperchio sulle teste i reparti lo toglievano [F]: restano i fianchi alti, il ventre tondo e la poppa stretta, tagliata a filo
        auto mezza = [&](double x) { const double u = x - o.x; return u > 0.55 ? misto(0.286, 0.235, liscio(0.55, 0.94, u)) : u > -0.30 ? 0.286 : misto(0.286, 0.075, std::pow(std::clamp((-0.30 - u) / 0.76, 0.0, 1.0), 1.5)); };
        auto fondo = [&](double x) { const double u = x - o.x; return u > 0.2 ? misto(-0.350, -0.215, std::pow(std::clamp((u - 0.2) / 0.74, 0.0, 1.0), 2.0)) : misto(-0.350, -0.190, std::pow(std::clamp((0.2 - u) / 1.26, 0.0, 1.0), 2.2)); };
        auto cima = [&](double x) { return misto(0.600, 0.455, std::clamp((0.94 - (x - o.x)) / 2.0, 0.0, 1.0)); };
        const double xa = o.x + 0.90, xb = o.x - 1.06;
        auto conca = [&](double x, double u, double k_ = 1.0) {      // dal labbro sinistro, giù per il ventre, al labbro destro
            const double g = PI * u, W = mezza(x) * k_, su = o.z + cima(x), giu = o.z + fondo(x) * k_, spalla_ = o.z - 0.03;
            if (u < 0.22 || u > 0.78) { const double t = u < 0.5 ? u / 0.22 : (1 - u) / 0.22; return V3{x, o.y + (u < 0.5 ? 1 : -1) * W * (0.955 + 0.045 * std::min(1.0, 3 * t)), misto(su, spalla_, t)}; }
            const double h = PI * (u - 0.22) / 0.56; (void)g;
            return V3{x, o.y + W * std::copysign(std::pow(std::abs(std::cos(h)), 0.62), std::cos(h)), spalla_ - (spalla_ - giu) * std::pow(std::sin(h), 0.70)};
        };
        m.griglia(cof, Mat::cofano, 34, 18, [&](double u, double k) { return conca(misto(xa, xb, k), 1 - u); });
        m.griglia(cof, Mat::gomma, 34, 8, [&](double u, double k) { return conca(misto(xa, xb + 0.01, k), u, 0.985); });      // la faccia interna, annerita
        m.griglia(cof, Mat::cofano, 14, 6, [&](double u, double k) { const V3 p = conca(xa, 0.22 + 0.56 * u); return V3{xa + 0.075 * std::sin(0.5 * PI * k), o.y + (p.y - o.y) * (1 - k * 0.62), misto(p.z, o.z - 0.02, k * 0.62)}; });        // il mento, tondo sotto l'albero
        m.griglia(cof, Mat::cofano, 8, 6, [&](double u, double k) { const double y = (2 * u - 1) * mezza(xa); return V3{xa + 0.075 * std::sin(0.5 * PI * std::min(1.0, 1 - std::abs(2 * k - 1))), o.y + y, misto(o.z - 0.03, c.z - e.z + 0.02, k)}; });
        m.griglia(cof, Mat::cofano, 3, 6, [&](double u, double k) { return V3{xb - 0.002, o.y + (2 * u - 1) * mezza(xb), misto(o.z + fondo(xb) * 0.8, o.z + cima(xb), k)}; }, true);
        m.griglia(cof, Mat::cofano, 10, 5, [&](double u, double k) { const double x = misto(o.x - 0.80, xb, k), y = (2 * u - 1) * mezza(x) * 0.955; return V3{x, o.y + y, o.z + cima(x) + 0.030 * (1 - (2 * u - 1) * (2 * u - 1))}; });       // la coperta di coda
        m.tubo(cof, Mat::metallo, P(0.90, 0, 0), P(0.99, 0, 0), 0.105, 0.085, 16, false);                                                                            // la ghiera intorno all'albero
        for (int l : {1, -1}) for (int j = 0; j < 9; ++j) { const double x = misto(xa - 0.06, xb + 0.10, j / 8.0); for (double z : {-0.02, 0.36}) m.scatola(cof, Mat::metallo, {x, o.y + l * (mezza(x) + 0.004), o.z + z}, X, Y, Z, {0.014, 0.004, 0.006}); }    // le girelle
        // lo spioncino sull'olio, dalla parte della fusoliera [F]
        if (const double l = o.y > 0 ? -1 : 1; true) m.tubo(cof, Mat::vetro, {o.x - 0.50, o.y + l * (mezza(o.x - 0.50) - 0.02), o.z - 0.02}, {o.x - 0.50, o.y + l * (mezza(o.x - 0.50) + 0.012), o.z - 0.02}, 0.055, 0.055, 14), m.anello(cof, Mat::metallo, {o.x - 0.50, o.y + l * mezza(o.x - 0.50), o.z - 0.02}, 0.001, 0.001, 4);
        m.scatola(sd.olio, Mat::metallo, a.parti[S(sd.olio)].cg, X, Y, Z, a.parti[S(sd.olio)].semi, true);

        // il castello: due longherine di tubo quadro; davanti quattro puntoni che si chiudono in un punto sul longherone, dietro due; i traversi vanno alla fusoliera [F, disegno]
        const auto& in = s.inferiore;
        const double zl = o.z - 0.09, xf = in.x_attacco - in.longheroni.front() * in.corda, xr = in.x_attacco - in.longheroni.back() * in.corda, za = in.z + 0.03;
        for (int l : {1, -1}) m.scatola(regge, Mat::metallo, P(-0.02, l * 0.165, -0.09), X, Y, Z, {0.80, 0.015, 0.020});
        for (int l : {1, -1}) {
            for (double x : {0.62, 0.12}) asta(regge, Mat::metallo, {xf, o.y, za}, {o.x + x, o.y + l * 0.165, zl}, 0.030, 0.018);
            asta(regge, Mat::metallo, {xr, o.y, za}, {o.x - 0.62, o.y + l * 0.165, zl}, 0.030, 0.018);
        }
        const double v = o.y > 0 ? 1 : -1, wf = s.fusoliera.semilarghezza;
        const V3 lf{o.x + 0.55, o.y - v * 0.17, zl}, lr{o.x - 0.60, o.y - v * 0.17, zl};
        asta(regge, Mat::metallo, {0.58, v * wf, 0.56}, lf, 0.032, 0.018), asta(regge, Mat::metallo, {-0.58, v * wf, 0.56}, lr, 0.032, 0.018);           // «a», in alto
        asta(regge, Mat::metallo, {xf, v * 1.52, za}, lf, 0.030, 0.018), asta(regge, Mat::metallo, {xr, v * 1.52, za}, lr, 0.030, 0.018);                // «b» e «c», dai longheroni
        asta(regge, Mat::metallo, {xf, v * 1.52, za}, {0.58, v * wf, 0.56}, 0.030, 0.018), asta(regge, Mat::metallo, {xr, v * 1.52, za}, {-0.58, v * wf, 0.56}, 0.030, 0.018);
        m.tubo(regge, Mat::metallo, {0.40, v * wf, 0.40}, P(0.36, -v * 0.17, -0.02), 0.011, 0.011, 6);                                                  // i comandi del gas e i tubi della benzina, in una guaina

        // l'elica: noce e mogano, due pale larghe; a sinistra e a destra girano in versi opposti
        m.tubo(a.mozzo_n(n), Mat::metallo, mz.cg - X * 0.060, mz.cg + X * 0.060, 0.098, 0.098, 16);
        for (int g : {1, -1}) for (int k = 0; k < 8; ++k) { const double q = k * PI / 4; m.tubo(a.mozzo_n(n), Mat::arma, mz.cg + V3{g * 0.058, 0.070 * std::cos(q), 0.070 * std::sin(q)}, mz.cg + V3{g * 0.078, 0.070 * std::cos(q), 0.070 * std::sin(q)}, 0.010, 0.010, 5); }
        const double verso = s.gruppi[S(n)].contrario ? -1 : 1;
        for (int k = 0; k < 2; ++k) {
            const double R = s.motore.diametro_elica / 2, g = k ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.pale_n(n)[S(k)], Mat::pala, 6, 16, [&](double u, double q) {
                    const double t = R * (0.05 + 0.95 * q), corda = 0.250 * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.66) / 0.34, 2.6))) * misto(0.52, 1.0, liscio(0, 0.42, q));
                    const double p = std::atan2(1.506 / (2 * PI), t), h = (u - 0.5) * corda + 0.03 * std::sin(PI * q), sp = (su ? 1 : -1) * 0.040 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    return mz.cg + V3{h * std::sin(p) + sp * std::cos(p), verso * g * (-h * std::cos(p) + sp * std::sin(p)), g * t};
                }, (su == (k == 0)) == (verso > 0));
        }
    }

    void coda() {
        const auto& c = s.coda;
        const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, z = c.z_stabilizzatore, bs = b - 0.40;
        auto davanti = [&](double y) { return xc + 0.05 + (c.corda_stabilizzatore - 0.05) * std::pow(std::max(0.0, 1 - std::pow(y / bs, 2.3)), 0.62); };      // il piano è un mezzo cerchio
        for (int l : {1, -1}) {
            const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
            for (bool su : {true, false}) {
                const double e = su ? 1 : -1;
                m.griglia(st, Mat::coda, 9, 24, [&](double u, double q) {
                    const double y = bs * std::sin(0.5 * PI * q), le = davanti(y), sp = 0.055 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.60 + 0.03, 0.0, 1.0)))) * std::min(1.0, 0.35 + 0.6 * (le - xc));
                    return V3{misto(le, xc, u), l * y, z + e * sp};
                }, su == (l > 0));
                m.griglia(eq, Mat::coda, 8, 48, [&](double u, double k) {      // corda di settanta centimetri, tagliato di sbieco verso il timone; fuori il corno passa davanti alla cerniera di mezzo metro
                    const double y = misto(misto(0.04, 0.30, u), b, k), w = std::clamp((y - bs - 0.02) / (b - bs - 0.02), 0.0, 1.0), corno = y > bs + 0.02 ? s.corno * std::sqrt(std::max(0.0, 1 - std::pow(std::abs(2 * w - 1), 3.0) * 0.96)) : 0.0;
                    const double g = std::clamp((y - b + 0.42) / 0.42, 0.0, 1.0), fondo = c.corda_equilibratore * std::sqrt(std::max(0.0, 1 - 0.90 * std::pow(g, 3.2))) - 0.016 * std::abs(std::sin(PI * y / 0.30)) * (1 - g);
                    return V3{xc - 0.014 + corno - (fondo + corno) * u, l * y, z + e * 0.028 * (1 - u) * (corno > 0 ? std::sqrt(std::min(1.0, 0.10 + 3 * u)) : 1.0) * (1 - 0.6 * std::pow(k, 9))};
                }, su == (l > 0));
            }
            for (double y = 0.28; y < bs; y += 0.28) m.griglia(st, Mat::scheletro, 5, 1, [&](double u, double k) { return V3{misto(davanti(y) - 0.03, xc, u), l * y, z + (2 * k - 1) * 0.030}; }, false, true);
            m.tubo(st, Mat::metallo, {xc + 0.03, 0, z}, {xc + 0.03, l * bs, z}, 0.018, 0.012, 7);
            for (int e : {1, -1}) for (double y : {0.62}) m.tubo(eq, Mat::metallo, {xc - 0.030, l * y, z}, {xc - 0.030, l * y, z + e * 0.20}, 0.013, 0.005, 5);
            // due puntoni da sotto, che vanno al fondo della fusoliera
            for (double x : {xc + 0.62, xc + 0.05}) asta(st, Mat::metallo, f.entra({x - 0.04, l * f.taglio(x).w * 0.8, f.sotto(x, 0) + 0.06}, {0, -1.0 * l, 0}), {x, l * 1.02, z - 0.035}, 0.024, 0.013);
        }
        // la deriva è un triangolo; il timone le passa sopra con un gran corno tondo [M]
        const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
        const double xt = -6.42, zp = 1.50;
        for (int l : {1, -1}) {
            m.griglia(d, Mat::coda, 16, 9, [&](double u, double k) {
                const double x = misto(xt + 1.75, xt, u), piede = dorso(std::max(x, s.fusoliera.x_fine)) - 0.02, alto = piede + 0.03 + (zp - piede - 0.03) * std::pow(u / 0.80 > 1 ? 1.0 : u / 0.80, 1.02);
                return V3{x, l * (0.006 + 0.026 * std::sin(PI * std::clamp(0.05 + 0.55 * u, 0.0, 1.0))) * (1 - 0.7 * std::pow(k, 4)), piede + (alto - piede) * k};
            }, l < 0);
            m.tubo(d, Mat::metallo, {xt + 0.02, 0, 0.20}, {xt + 0.02, 0, zp}, 0.022, 0.018, 8);
        }
        static constexpr double SAGOMA[][2]{{-6.44, 0.16}, {-6.44, 0.85}, {-6.44, 1.56}, {-6.22, 1.585}, {-5.96, 1.66}, {-5.86, 1.80}, {-5.91, 1.98}, {-6.14, 2.24}, {-6.44, 2.45}, {-6.78, 2.56}, {-7.04, 2.54}, {-7.19, 2.40}, {-7.245, 2.10}, {-7.25, 1.50}, {-7.24, 0.85}, {-7.18, 0.44}, {-7.00, 0.25}, {-6.72, 0.17}};
        constexpr int NS = 18;
        const V3 centro{-6.68, 0, 1.40};
        auto orlo = [&](double u) { const double q = u * NS; const int i = static_cast<int>(q) % NS, k = (i + 1) % NS; const double w = q - std::floor(q); return V3{misto(SAGOMA[i][0], SAGOMA[k][0], w), 0, misto(SAGOMA[i][1], SAGOMA[k][1], w)}; };
        for (int l : {1, -1}) m.griglia(t, Mat::timone, NS * 3, 6, [&](double u, double k) { const V3 p = orlo(u); return centro + (p - centro) * (0.01 + 0.99 * k) + Y * (l * 0.026 * std::sqrt(std::max(0.0, 1 - k * k * 0.98))); }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.02, 0, 0.14}, {xt - 0.02, 0, 2.38}, 0.018, 0.012, 7);
        for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xt - 0.04, 0, 0.72}, {xt - 0.04, l * 0.24, 0.72}, 0.013, 0.006, 5), m.tubo(t, Mat::metallo, {xt - 0.04, l * 0.23, 0.72}, {xt - 0.22, 0, 0.72}, 0.0035, 0.0035, 4, false);
        // il pattino: un trave d'acciaio saldato, massiccio, con la suola; le molle stanno nascoste nella coda [F]
        const V3 perno{-5.78, 0, f.sotto(-5.78, 0) + 0.02}, terra{s.x_pattino, 0, s.carrello.z_pattino + 0.02};
        asta(pt, Mat::metallo, terra + V3{0.06, 0, 0.02}, perno, 0.040, 0.028), m.scatola(pt, Mat::metallo, terra, unita(V3{1, 0, 0.10}), Y, unita(V3{-0.10, 0, 1}), {0.15, 0.055, 0.016}), m.tubo(pt, Mat::metallo, terra + X * 0.05, {terra.x + 0.12, 0, f.sotto(terra.x + 0.12, 0) + 0.02}, 0.016, 0.016, 7);
    }

    void carrello() {
        const auto& c = s.carrello;
        const auto& in = s.inferiore;
        const double xf = in.x_attacco - in.longheroni.front() * in.corda, xr = in.x_attacco - in.longheroni.back() * in.corda;
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1, g = a.id.gamba[k];
            const double y = l * c.y, L = c.semicarreggiata;
            const V3 o{c.x, y, c.z_asse};
            for (double e : {0.45, -0.41}) {      // due V: una sotto il cavalletto del motore, l'altra a metà strada verso la fusoliera [F]
                const V3 giu = o + V3{0, l * e * 0.62, 0.04};
                asta(g, Mat::metallo, giu + X * 0.03, {xf, y + l * e, in.z - 0.03}, 0.038, 0.018), asta(g, Mat::metallo, giu - X * 0.03, {xr, y + l * e, in.z - 0.02}, 0.038, 0.018);
            }
            m.tubo(g, Mat::metallo, {xf, y + l * 0.45, in.z - 0.03}, o + V3{0, -l * 0.25, 0.04}, 0.0032, 0.0032, 4, false), m.tubo(g, Mat::metallo, {xf, y - l * 0.41, in.z - 0.03}, o + V3{0, l * 0.28, 0.04}, 0.0032, 0.0032, 4, false);
            m.scatola(g, Mat::metallo, o + Z * 0.035, X, Y, Z, {0.050, 0.36, 0.020});                      // la traversa a U in cui balla l'asse
            const int as = a.trova(std::string("asse") + (l > 0 ? " sinistro" : " destro"));
            m.tubo(as, Mat::metallo, o - Y * (L + 0.11), o + Y * (L + 0.11), 0.028, 0.028, 10);
            for (int e : {1, -1}) for (int d : {1, -1}) {      // le batterie di molle a spirale, avanti e dietro la traversa
                const V3 q = o + V3{d * 0.12, e * 0.27, 0.03};
                m.scatola(g, Mat::metallo, q + X * (d * 0.075), X, Y, Z, {0.010, 0.080, 0.040});
                for (int j = 0; j < 4; ++j) m.tubo(as, Mat::arma, q + V3{-d * 0.08, (j - 1.5) * 0.040, 0}, q + V3{d * 0.07, (j - 1.5) * 0.040, 0.005}, 0.017, 0.017, 7);
            }
            for (int e : {1, -1}) {
                const int r = a.trova(std::string("ruota") + (l > 0 ? " sinistra" : " destra") + (e > 0 ? " esterna" : " interna"));
                const V3 q = a.parti[S(r)].cg;
                const double R = c.raggio_ruota, gr = 0.070;
                m.griglia(r, Mat::gomma, 28, 8, [&](double u, double v) { const double p = 2 * PI * u, h = 2 * PI * v, rr = R - gr + gr * std::cos(h); return q + V3{rr * std::cos(p), gr * std::sin(h), rr * std::sin(p)}; }, true);
                for (int lato : {1, -1}) m.griglia(r, Mat::disco, 28, 3, [&](double u, double v) { const double p = 2 * PI * u, rr = (R - 1.5 * gr) * (1 - v) + 0.001; return q + V3{rr * std::cos(p), lato * (0.040 + 0.055 * v), rr * std::sin(p)}; }, lato > 0);
                m.tubo(r, Mat::metallo, q - Y * 0.115, q + Y * 0.115, 0.036, 0.036, 10);
            }
        }
    }

    void montanti() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            if (p.tipo != Tipo::montante && p.tipo != Tipo::cabana) continue;
            const V3 su = p.cg + p.az * (p.semi.z - 0.03), giu = p.cg - p.az * p.semi.z;
            const bool grosso = p.nome.starts_with("montante interno");       // 95 × 42 i primi, 65 × 32 quelli di fuori e del centro [F]
            asta(static_cast<int>(i), Mat::metallo, giu, su, grosso ? 0.0475 : 0.034, grosso ? 0.021 : 0.017);
        }
        // i due serbatoi a caduta formano una gobba sull'ala, col tappo e il vetrino [M]
        const int c1 = a.trova("serbatoio di caduta sinistro"), c2 = a.trova("serbatoio di caduta destro");
        for (int k : {c1, c2}) if (k >= 0) {
            const auto& p = a.parti[S(k)];
            m.griglia(k, Mat::cofano, 14, 12, [&](double u, double q) { const double y = (2 * u - 1), x = 1 - 2 * q; return p.cg + V3{x * p.semi.x * 1.25, y * p.semi.y * 1.02, 0.015 + 0.105 * std::sqrt(std::max(0.0, 1 - std::pow(std::abs(x), 2.4)))}; });
            m.tubo(k, Mat::metallo, p.cg + V3{0.10, 0, 0.11}, p.cg + V3{0.10, 0, 0.155}, 0.034, 0.030, 10);
        }
    }

    void armi_e_sbarre() {
        const int prua = a.trova("fusoliera anteriore"), post = a.trova("fusoliera posteriore");
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            const int k = static_cast<int>(i);
            if (p.tipo == Tipo::munizioni && p.nome != "rastrelliera delle bombe") m.scatola(k, Mat::legno, p.cg, p.ax, p.ay, p.az, p.semi);
            if (p.tipo != Tipo::arma) continue;
            const Arma* w = nullptr;
            for (const auto& q : a.armi) if (q.parte == k) w = &q;
            if (!w) continue;
            f.parabellum(k, w->perno + X * w->raggio, X, Z);
            const double R = w->raggio, zr = w->perno.z - 0.100;
            if (w->posto == 1) {       // la rotaia: due archi di tubo e la dentiera, aperti dietro; il sedile gira con l'arma sul suo palo inclinato [foto C]
                for (double dz : {0.0, -0.085}) cerchio(prua, Mat::metallo, {w->perno.x, 0, zr + dz}, Z, R + (dz < 0 ? 0.030 : 0.0), dz < 0 ? 0.011 : 0.018, 40, -0.36 + 0.25, 0.72 + 0.0);
                for (int g = 0; g < 9; ++g) { const double q = (g - 4) * 0.52, c = std::cos(q), d = std::sin(q); m.tubo(prua, Mat::metallo, {w->perno.x + R * c, R * d, zr}, {w->perno.x + (R + 0.03) * c, (R + 0.03) * d, zr - 0.085}, 0.009, 0.009, 5), m.tubo(prua, Mat::metallo, {w->perno.x + (R + 0.03) * c, (R + 0.03) * d, zr - 0.085}, {w->perno.x + (R + 0.05) * c, (R + 0.05) * d, pelle(w->perno.x + (R + 0.05) * c, (R + 0.05) * d) - 0.02}, 0.010, 0.010, 6); }
                cerchio(prua, Mat::cuoio, {w->perno.x, 0, pelle(w->perno.x, 0.30) + 0.01}, Z, 0.39, 0.018, 30);
                const int sed = a.trova("seggiolino dell'osservatore");
                const V3 sotto_{w->perno.x, 0, -0.36}, sella{s.fusoliera.x_osservatore - 0.06, 0, s.fusoliera.z_osservatore - 0.62};
                m.ellissoide(sed, Mat::cuoio, sella, {0.18, 0.17, 0.045}, 16, 7), m.tubo(sed, Mat::metallo, sella - Z * 0.03, sotto_, 0.020, 0.022, 8);
            } else {                   // la rotaia a U: di dietro e lungo i due fianchi del posto
                const double xa = w->perno.x + 0.46;
                for (double dz : {0.0, -0.075}) {
                    std::vector<V3> v{{xa, R, zr + dz}};
                    for (int q = 0; q <= 14; ++q) { const double g = PI / 2 + PI * q / 14; v.push_back({w->perno.x + R * std::cos(g), R * std::sin(g), zr + dz}); }
                    v.push_back({xa, -R, zr + dz});
                    curva(post, Mat::metallo, v, dz < 0 ? 0.011 : 0.018, 8);
                }
                for (int g = 0; g < 9; ++g) {
                    const double q = PI / 2 + PI * g / 8;
                    const V3 su{w->perno.x + R * std::cos(q), R * std::sin(q), zr};
                    m.tubo(post, Mat::metallo, su, {su.x, su.y, pelle(su.x, su.y) - 0.02}, 0.011, 0.011, 6);
                }
                for (int l : {1, -1}) m.tubo(post, Mat::metallo, {xa, l * R, zr}, {xa, l * R, pelle(xa, R) - 0.02}, 0.013, 0.013, 6);
                const int sed = a.trova("seggiolino del mitragliere");
                const auto& pp = a.parti[S(sed)];
                m.scatola(sed, Mat::legno, pp.cg - Z * 0.02, X, Y, Z, {0.17, 0.20, 0.014}), m.scatola(sed, Mat::cuoio, pp.cg, X, Y, Z, {0.16, 0.19, 0.020});
                for (int l : {1, -1}) m.tubo(sed, Mat::metallo, pp.cg + V3{0, l * 0.18, -0.03}, {pp.cg.x, l * 0.24, -0.45}, 0.013, 0.013, 6);
            }
        }
        // le sbarre: un quarto di gabbia per lato, fra il posto di prua e i puntoni del centro, perché chi spara non prenda le eliche [F]
        for (int l : {1, -1}) {
            const double y = l * 0.60, xp = 0.90, zb = pelle(0.90, 0.60), alto = 0.66, lungo = 0.44;
            m.tubo(prua, Mat::metallo, {xp, y, zb - 0.03}, {xp, y, zb + alto}, 0.011, 0.011, 6);
            std::vector<V3> v;
            for (int q = 0; q <= 10; ++q) { const double g = 0.5 * PI * q / 10; v.push_back({xp + lungo * std::sin(g), y, zb + alto * std::cos(g) - (q == 10 ? 0.02 : 0.0)}); }
            curva(prua, Mat::metallo, v, 0.011, 6);
            for (int q = 1; q < 7; ++q) { const double z = q / 7.0, x = std::sqrt(1 - z * z); m.tubo(prua, Mat::metallo, {xp, y, zb + alto * z}, {xp + lungo * x, y, zb + alto * z}, 0.006, 0.006, 5, false); }
        }
    }

    void bombe() {
        const auto& b = s.bombe;
        const int k = a.trova("rastrelliera delle bombe");
        // sotto l'ala, due attacchi per parte: la traversa girevole, le due fasce d'acciaio, le staffe prima e dopo [foto B]
        const double za = s.inferiore.z - 0.10;
        const V3 dove[]{{b.x, 1.00, za - 0.13}, {b.x, -1.00, za - 0.13}, {b.x, 1.44, za - 0.13}, {b.x, -1.44, za - 0.13}, {b.x, 0.26, b.z - 0.14}, {b.x, -0.26, b.z - 0.14}};
        const V3 pancia[]{{b.x, 0.0, b.z - 0.17}, {b.x, 0.36, b.z - 0.17}, {b.x, -0.36, b.z - 0.17}};
        for (int j = 0; j < 4; ++j) for (double x : {-0.42, 0.0, 0.42}) m.scatola(k, Mat::metallo, dove[j] + V3{x, 0, 0.115}, X, Y, Z, {0.030, x == 0.0 ? 0.085 : 0.050, 0.022});
        for (double y : {0.13, -0.13}) m.tubo(k, Mat::metallo, {b.x + 0.55, y, b.z - 0.015}, {b.x - 0.55, y, b.z - 0.015}, 0.016, 0.016, 7);
        int fuori = 0;
        for (int n = 0; n < b.quante; ++n) {
            const auto& lotto = s.bomba(n);
            if (lotto.kg < 20) continue;                     // le piccole stanno in piedi nelle rastrelliere, dentro
            const std::size_t t0 = m.t.size();
            const bool grossa = lotto.kg > 60;
            const V3 c = grossa || b.quante - n + fuori <= 3 ? pancia[std::min(fuori, 2)] : dove[std::min(fuori, 5)];
            ++fuori;
            // P.u.W.: un fuso d'acciaio lungo e sottile, col governale a tre alette svergolate che la fa girare [F]
            const double r = grossa ? 0.125 : 0.090, L = grossa ? 0.95 : 0.85;
            static constexpr double FUSO[][2]{{1.0, 0.02}, {0.93, 0.42}, {0.80, 0.76}, {0.58, 0.98}, {0.30, 1.0}, {-0.05, 0.90}, {-0.45, 0.62}, {-0.80, 0.30}, {-1.0, 0.12}};
            m.griglia(k, Mat::arma, 14, 16, [&](double u, double q) {
                const double t = 1 - 2 * q; double R = FUSO[8][1];
                for (int i = 1; i < 9; ++i) if (t >= FUSO[i][0]) { R = misto(FUSO[i][1], FUSO[i - 1][1], (t - FUSO[i][0]) / (FUSO[i - 1][0] - FUSO[i][0])); break; }
                const double g = 2 * PI * u;
                return c + V3{t * L, r * R * std::cos(g), r * R * std::sin(g)};
            });
            for (int g = 0; g < 3; ++g) { const double w = PI / 2 + g * 2 * PI / 3; m.scatola(k, Mat::metallo, c + V3{-0.80 * L, 0.62 * r * std::cos(w), 0.62 * r * std::sin(w)}, unita(V3{1, -0.16 * std::sin(w), 0.16 * std::cos(w)}), {0, std::cos(w), std::sin(w)}, {0, -std::sin(w), std::cos(w)}, {0.19 * L, 0.62 * r, 0.003}); }
            m.tubo(k, Mat::metallo, c - X * (0.985 * L), c - X * (0.965 * L), r * 1.12, r * 1.12, 16, false);
            for (double x : {0.18, -0.14}) m.tubo(k, Mat::metallo, c + X * (x + 0.016), c + X * (x - 0.016), r * 1.02, r * 1.02, 16, false);        // le fasce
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

void Fabbrica::bimotore() {
    sez = s.fusoliera.sezioni;
    ala(s.superiore, true), ala(s.inferiore, false);
    Bimotore t(*this);
    t.fusoliera();
    for (int n = 0; n < a.quanti_motori(); ++n) t.motore(n);
    t.coda(), t.carrello(), t.montanti(), t.armi_e_sbarre(), t.bombe(), t.uomini();
}

}  // namespace kots
