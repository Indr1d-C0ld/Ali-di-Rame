#pragma once
// Chi costruisce il modello: i pezzi comuni a tutti gli aerei. I trimotori hanno il loro file, modello_trimotore.cpp

#include "grafica/modello.hpp"

namespace kots {

struct Pianta { double avanti = 0, dietro = 0, festone = 0, chiude = 1, scavo = 0; };   // quanto la corda si accorcia davanti e dietro, in frazioni; scavo: quanto di «dietro» è l'incavo davanti al pilota
Pianta pianta(const SchedaAla& a, double y);

struct Fabbrica {
    const Velivolo& a;
    const Scheda& s;
    Modello m;

    void ala(const SchedaAla& w, bool alta) {
        const auto y = w.tratti();
        const double cerniera = 1 - w.corda_alettone;
        auto taglio = [&](double yy) { if (w.sporge > 0 && w.alettoni && yy > w.semiapertura - w.sporge + 0.01) return 0.02; const Pianta t = pianta(w, yy); return std::clamp((cerniera - t.avanti) / (1 - t.avanti - t.dietro - t.festone), 0.02, 0.985); };   // la cerniera corre dritta, anche dove l'estremità si arrotonda
        auto pelle = [&](int parte, double y0, double y1, int l, double c0_, double c1_, bool scheletro) {
            auto da = [&](double yy) { return c0_ > cerniera ? std::min(0.988, taglio(yy) + 0.012) : c0_; };
            auto fin = [&](double yy) { return c1_ == cerniera ? taglio(yy) : c1_; };
            const double c0 = c0_, c1 = c1_;
            const double pc = w.centina();
            const int nv = std::max(2, static_cast<int>(std::ceil((y1 - y0) / (pc / 3 + 0.0003)))), nu = c1 - c0 > 0.5 ? 9 : 4;
            for (bool su : {true, false})
                m.griglia(parte, su ? Mat::ala_sopra : Mat::ala_sotto, nu, nv, [&](double u, double k) {
                    const double yy = misto(y0, y1, k), a0 = da(yy), r = a0 + (fin(yy) - a0) * (c0 == 0 ? u * u * 0.45 + u * 0.55 : u);
                    return punto_ala(w, yy, l, r, su);
                }, su == (l > 0));
            if (!scheletro) return;
            for (double q = std::ceil(y0 / pc - 0.01) * pc; q <= y1 + 1e-6; q += pc)   // centine
                m.griglia(parte, Mat::scheletro, 8, 1, [&](double u, double k) {
                    const double yy = std::min(q, y1 - 0.01), c = std::clamp(da(yy) + (fin(yy) - da(yy)) * u, 0.01, 0.98);
                    const V3 p = punto_ala(w, yy, l, c, true), r = punto_ala(w, yy, l, c, false);
                    return r + (p - r) * (0.04 + 0.92 * k);
                }, false, true);
            for (double f : w.longheroni)   // longheroni: due facce
                for (double o : {-0.016, 0.016})
                    if (f > c0 && f < c1)
                        m.griglia(parte, Mat::legno, 1, 3, [&](double u, double k) {
                            const double yy = misto(y0, y1, k);
                            const V3 p = punto_ala(w, yy, l, f + o, true), r = punto_ala(w, yy, l, f + o, false);
                            return r + (p - r) * (0.06 + 0.88 * u);
                        }, o > 0, true);
        };
        for (std::size_t k = 0; k < 2; ++k) {
            const int l = k == 0 ? 1 : -1;
            const auto& id = (alta ? a.id.sup : a.id.inf)[k];
            for (int j = 0; j < w.pannelli(); ++j) {
                // la centina di radice sta al filo del fianco: la pelle prosegue finché non è dentro la fusoliera, lungo tutta la corda
                const double y0 = j == 0 && !alta && !s.larga() ? radice(w) : y[static_cast<std::size_t>(j)] - (alta || j > 0 ? 0.005 : 0.0), y1 = y[static_cast<std::size_t>(j) + 1], ia = w.inizio_alettone;
                const int p = id[static_cast<std::size_t>(j)];
                if (!w.alettoni || y1 <= ia + 1e-6) pelle(p, y0, y1, l, 0, 1, true);
                else if (y0 >= ia - 1e-6) pelle(p, y0, y1, l, 0, cerniera, true);
                else pelle(p, y0, ia, l, 0, 1, true), pelle(p, ia, y1, l, 0, cerniera, true);
            }
            if (w.alettoni) pelle(a.trova(std::string(!alta && s.superiore.alettoni ? "alettone inferiore" : "alettone") + (l > 0 ? " sinistro" : " destro")), w.inizio_alettone, w.semiapertura, l, cerniera + 0.012, 1, true);
        }
        if (alta) {
            for (int l : {1, -1}) pelle(a.id.centro, 0, w.semicentro, l, 0, s.masse.acqua_l > 0 ? 0.98 : nieuport() ? 1.0 : 0.84, true);
        } else if (s.larga())     // l'ala bassa è continua sotto la navicella e sotto le travi
            for (int l : {1, -1}) pelle(a.trova("piano centrale inferiore"), 0, w.semicentro, l, 0, 1, true);
    }

    // dove una cosa è attaccata: `dentro` dice se un punto sta nella fusoliera, `sotto` a che quota è il ventre
    bool dentro(V3 p) const {
        if (p.x > sez.front().x || p.x < sez.back().x) return false;
        if ((pomilio() || re8() || sva() || sia()) && std::abs(p.y) > spalla(p.x, p.z)) return false;
        const Sezione z = taglio(p.x);
        const double h = (z.su - z.giu) / 2;
        return std::pow(std::abs(p.y) / z.w, z.n) + std::pow(std::abs(p.z - (z.su + z.giu) / 2) / h, z.n) < 1;
    }
    double sotto(double x, double y) const {
        const Sezione z = taglio(x);
        const double k = std::min(0.999, std::abs(y) / z.w);
        if (const double q = sva() ? cuneo(x) : 0.0; q > 0.02 && k > 1 - q) return z.giu + (k - 1 + q) / q * (corrente(x) - z.giu);      // il fianco del triangolo
        return (z.su + z.giu) / 2 - (z.su - z.giu) / 2 * std::pow(1 - std::pow(k, z.n), 1 / z.n);
    }
    V3 entra(V3 capo, V3 verso) const {   // allunga un'asta finché il suo capo non è dentro
        for (int k = 0; k < 70 && !dentro(capo); ++k) capo += verso * 0.005;
        return capo + verso * 0.010;
    }
    double radice(const SchedaAla& w) const {
        double y = w.semicentro;
        for (; y > 0.06; y -= 0.01) {
            bool tutta = true;
            for (double c = 0.0; c <= 1.0 && tutta; c += 0.05) tutta = dentro(punto_ala(w, y, 1, c, true)) || dentro(punto_ala(w, y, 1, c, false));
            if (tutta) break;
        }
        return std::max(0.05, y - 0.03);
    }

    std::vector<Sezione> sez;
    void sagoma() {
        const auto& f = s.fusoliera;
        const double w = f.semilarghezza, h = f.semialtezza;
        if (!f.sezioni.empty()) sez = f.sezioni;
        else if (f.stile == "compensato")   // l'Oeffag: ovale piena, coda alta e stretta che finisce a lama; il dorso scende quasi diritto [F25]
            sez = {{2.32, 0.10, 0.12, -0.10, 2}, {2.22, 0.24, 0.26, -0.22, 2}, {f.x_muso, 0.35, 0.36, -0.33, 2}, {1.35, 0.42, 0.44, -0.46, 2.2}, {0.5, w, 0.52, -0.54, 2.4}, {-0.2, w, 0.58, -0.55, 2.5},
                   {f.x_posteriore, w * 0.93, 0.59, -0.53, 2.4}, {-2.2, w * 0.72, 0.48, -0.45, 2.3}, {f.x_coda, w * 0.50, 0.39, -0.35, 2.2}, {-4.0, w * 0.26, 0.30, -0.23, 2.1}, {f.x_fine, 0.022, 0.24, -0.10, 2}};
        else
            sez = {{f.x_muso + 0.12, 0.52, 0.54, -0.50, 2}, {0.62, 0.47, 0.56, -h - 0.04, 2.7}, {0.0, w + 0.01, 0.58, -h - 0.02, 3.6}, {f.x_abitacolo, w, 0.60, -h - 0.01, 4}, {f.x_posteriore, w * 0.90, 0.60, -h + 0.02, 4},
                   {-2.0, w * 0.70, 0.42, -0.30, 4}, {f.x_coda, w * 0.50, 0.32, -0.20, 4}, {f.x_fine, 0.03, 0.20, 0.02, 3}};
    }
    Sezione taglio(double x) const {
        if (x >= sez.front().x) return sez.front();
        for (std::size_t i = 1; i < sez.size(); ++i)
            if (x >= sez[i].x) {
                const auto &p = sez[i - 1], &q = sez[i];
                const double t = (p.x - x) / (p.x - q.x), k = t * t * (3 - 2 * t) * 0.35 + t * 0.65;
                return {x, misto(p.w, q.w, k), misto(p.su, q.su, k), misto(p.giu, q.giu, k), misto(p.n, q.n, k)};
            }
        return sez.back();
    }
    V3 guscio(double x, double u) const {
        const Sezione z = taglio(x);
        const double g = 2 * PI * u, c = std::cos(g), d = std::sin(g), e = 2 / z.n, h = (z.su - z.giu) / 2;
        V3 p{x, -z.w * std::copysign(std::pow(std::abs(c), e), c), (z.su + z.giu) / 2 + h * std::copysign(std::pow(std::abs(d), e), d)};
        if (pomilio() || re8() || sva() || sia()) p.y = std::copysign(std::min(std::abs(p.y), spalla(x, p.z)), p.y);
        return p;
    }
    void tronco(int parte, Mat mt, double x0, double x1) {
        const int nv = std::max(2, static_cast<int>(std::ceil((x0 - x1) / 0.16)));
        m.griglia(parte, mt, 28, nv, [&](double u, double k) { return guscio(misto(x0, x1, k), u); });
    }

    bool spad() const { return s.fusoliera.stile == "spad"; }
    bool phonix() const { return s.fusoliera.stile == "phonix"; }
    bool phonix_c() const { return s.fusoliera.stile == "phonix_c"; }
    bool camel() const { return s.fusoliera.stile == "camel"; }
    bool nieuport() const { return s.fusoliera.stile == "nieuport"; }
    bool pomilio() const { return s.fusoliera.stile == "pomilio"; }
    bool re8() const { return s.fusoliera.stile == "re8"; }
    bool bristol() const { return s.fusoliera.stile == "bristol"; }
    bool sva() const { return s.fusoliera.stile == "sva"; }
    bool dfw() const { return s.fusoliera.stile == "dfw"; }
    bool sia() const { return s.fusoliera.stile == "sia"; }
    double cuneo(double x) const { return std::clamp((-1.55 - x) / 1.35, 0.0, 1.0); }                   // SVA: quanto la sezione è già un triangolo con la punta in giù [M]
    double corrente(double x) const { return misto(0.31, 0.045, std::clamp((-1.55 - x) / 3.4, 0.0, 1.0)); }      // a che quota corre il corrente alto
    double spalla(double x, double z) const {        // sopra il corrente alto il cofano del Pomilio si stringe: due spalle spioventi, e in cima una gobba tonda [M]
        const Sezione t = taglio(x);
        if (sva()) {                   // fianchi diritti fino al corrente alto, e sopra un dorso tondo; dietro i fianchi scendono a cuneo
            const double cor = std::min(corrente(x), t.su - 0.015), q = std::clamp((z - cor) / std::max(0.02, t.su + 0.006 - cor), 0.0, 1.0);
            if (z > cor) return t.w * std::sqrt(std::max(0.0, 1 - std::pow(q, x > 0.0 ? 2.6 : 2.2)));
            return std::max(0.014, t.w * misto(1.0, std::clamp((z - t.giu) / (cor - t.giu), 0.0, 1.0), cuneo(x)));
        }
        if (sia()) {                   // fianchi e ventre piatti; sopra, al motore una volta ogivale, dietro un dorso tondo e basso [F: le tre sezioni del trittico]
            const double alto = misto(0.15, 0.46, liscio(-0.10, 0.36, x)), cor = t.su - alto, q = std::clamp((z - cor) / (alto + 0.004), 0.0, 1.0);
            return z <= cor ? t.w : t.w * std::pow(std::max(0.0, 1 - std::pow(q, misto(2.2, 1.75, liscio(-0.10, 0.36, x)))), misto(0.50, 0.62, liscio(-0.10, 0.36, x)));
        }
        if (re8()) {                   // una cassa dai fianchi diritti, e sopra il corrente alto un dorso tondo più stretto [M]
            const double cor = x > -1.1 ? 0.16 : misto(0.16, 0.38, std::clamp((-1.1 - x) / 3.2, 0.0, 1.0)), q = std::clamp((z - cor) / std::max(0.05, t.su + 0.012 - cor), 0.0, 1.0);
            return z <= cor ? t.w : t.w * misto(0.94, 0.90, q) * std::sqrt(std::max(0.0, 1 - std::pow(q, 2.4)));
        }
        const double k = std::clamp((z - 0.37) / 0.36, 0.0, 1.0);
        return t.w * (1 - 0.62 * k);
    }
    void motore_re8();             // modello_re8.cpp
    void coda_re8();
    void minuzie_re8();
    void scarff(int k, V3 o);
    void motore_bristol();         // modello_bristol.cpp
    void coda_bristol();
    void minuzie_bristol();
    void vickers_di_fianco(int k, V3 c);
    void coda_dfw();               // modello_dfw.cpp
    void minuzie_dfw();
    void parabellum(int k, V3 o, V3 x, V3 z);
    void coda_sia();               // modello_sia.cpp
    void minuzie_sia();
    void coda_sva();               // modello_sva.cpp
    void minuzie_sva();
    void coda_pomilio();           // modello_pomilio.cpp
    void minuzie_pomilio();
    void motore_nieuport();        // modello_nieuport.cpp
    void coda_nieuport();
    void minuzie_nieuport();
    void lewis(int k, V3 c);
    void motore_nieuport27();      // modello_nieuport27.cpp
    void motore_9j();
    void coda_nieuport27();
    void minuzie_nieuport27();
    void motore_camel();           // modello_camel.cpp
    void coda_camel();
    void minuzie_camel();
    bool hiero() const { return ufag() || phonix() || phonix_c(); }      // lo stesso sei cilindri: aspira a destra, scarica a sinistra per sei tronchetti
    void coda_phonix();            // modello_phonix.cpp
    void piani_phonix_due();
    void minuzie_phonix();
    void coda_phonix_c();          // modello_phonix_c.cpp
    void minuzie_phonix_c();
    void corpo_spad();             // modello_spad.cpp
    void motore_spad();
    void coda_spad();
    void squadre_spad();
    void vickers(int k, V3 c, bool tubo_di_mira = true);
    void corpo() {
        if (spad()) return corpo_spad();
        const auto& f = s.fusoliera;
        const double w = f.semilarghezza;
        const bool guscio_ = f.stile == "compensato", scoperto = s.biposto() || phonix(), avi = aviatik() || pomilio() || sva() || sia();   // scoperto: i cilindri stanno all'aria, sopra una vasca di lamiera
        const int cof = a.trova("cofano");
        if (guscio_) {
            {                          // la punta dell'ogiva, tonda e chiusa
                V3 c{};
                for (int i = 0; i < 24; ++i) c = c + guscio(2.32, i / 24.0) * (1 / 24.0);
                m.griglia(cof, Mat::ogiva, 24, 6, [&](double u, double k) { const double g = 0.5 * PI * k; return c + (guscio(2.32, u) - c) * std::max(0.001, std::sin(g)) + V3{0.045 * std::cos(g), 0, 0}; });
            }
            tronco(cof, Mat::ogiva, 2.32, f.x_muso + 0.02), tronco(cof, Mat::cofano, f.x_muso, 1.15), tronco(a.id.fus, Mat::fusoliera, 1.15, f.x_abitacolo);
        } else if (avi) {              // il cofano basso lascia fuori i cilindri; davanti lo chiude il radiatore
            { const double xc = sva() ? 0.00 : pomilio() ? 0.24 : sia() ? 0.35 : 1.02; tronco(cof, Mat::cofano, sez.front().x, xc), tronco(a.id.fus, Mat::fusoliera, xc, f.x_abitacolo); }
        } else if (scoperto) {
            const double x0 = sez.front().x, xc = phonix() ? 0.48 : phonix_c() ? 0.84 : re8() ? 1.10 : bristol() ? 0.48 : 0.62;
            tronco(cof, Mat::cofano, x0, xc), tronco(a.id.fus, Mat::fusoliera, xc, f.x_abitacolo);
            if (!bristol()) m.griglia(cof, Mat::cofano, 28, 2, [&](double u, double k) { const V3 p = guscio(x0, u), c{x0 + 0.02, 0, (sez.front().su + sez.front().giu) / 2}; return c + (p - c) * (0.02 + 0.98 * k); });
        } else tronco(a.id.fus, Mat::fusoliera, f.x_muso + (camel() || nieuport() ? 0.0 : 0.12), f.x_abitacolo);
        tronco(a.id.fus + 1, Mat::fusoliera, f.x_abitacolo, f.x_posteriore), tronco(a.id.fus + 2, Mat::fusoliera, f.x_posteriore, f.x_coda), tronco(a.id.fus + 3, Mat::fusoliera, f.x_coda, f.x_fine);
        // ordinate e correnti: si vedono dove la pelle manca
        for (int k = 0; k < 4; ++k) {
            const double x0[]{f.x_muso, f.x_abitacolo, f.x_posteriore, f.x_coda}, x1[]{f.x_abitacolo, f.x_posteriore, f.x_coda, f.x_fine + 0.2};
            for (double x = x0[k] - 0.05; x > x1[k]; x -= 0.45)
                m.griglia(a.id.fus + k, Mat::scheletro, 20, 1, [&](double u, double r) {
                    const V3 p = guscio(x, u), c{x, 0, 0.04};
                    return c + (p - c) * (0.96 - 0.09 * r);
                }, false, true);
            for (double u : {0.11, 0.39, 0.61, 0.89})
                m.griglia(a.id.fus + k, Mat::legno, 1, 6, [&](double r, double q) {
                    const double x = misto(x0[k], x1[k], q);
                    const V3 p = guscio(x, u + 0.012 * (r - 0.5)), c{x, 0, 0.04};
                    return c + (p - c) * 0.95;
                }, false, true);
        }
        // cruscotto, seggiolino, parabrezza
        const double xa = f.x_abitacolo - 0.08, zp = f.z_pilota;
        m.griglia(a.id.fus + 1, Mat::legno, 16, 3, [&](double u, double k) {      // la tavola segue il dorso: gli angoli non escono dal fianco
            const double y = (u - 0.5) * 1.6 * w, basso = 0.08 + zp;
            double alto = basso + (scoperto || avi ? 0.50 : 0.40);
            while (alto > basso + 0.02 && !dentro({xa, std::abs(y) + 0.012, alto + 0.012})) alto -= 0.005;
            return V3{xa, y, misto(basso, alto, k)};
        }, true);
        m.scatola(a.trova("seggiolino"), Mat::cuoio, {xa - 0.72, 0, 0.02 + zp}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.03, 0.18, 0.24});
        m.scatola(a.trova("seggiolino"), Mat::legno, {xa - 0.54, 0, -0.12 + zp}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.20, 0.18, 0.012});
        for (double x : {xa - 0.68, xa - 0.40}) m.tubo(a.id.fus + 1, Mat::legno, {x, -w * 0.94, -0.145 + zp}, {x, w * 0.94, -0.145 + zp}, 0.014, 0.014, 6, false);   // i traversi che portano il sedile
        const double zv = s.z_vetro();
        if (!nieuport() && !pomilio() && !re8() && !bristol() && !sva() && !dfw() && !sia()) m.griglia(a.id.fus, Mat::vetro, 4, 2, [&](double u, double k) { return V3{f.x_abitacolo + 0.02 - 0.10 * k, (u - 0.5) * 0.34, zv + 0.20 * k}; });
        if (s.biposto()) {
            const double xo = f.x_osservatore, zo = f.z_osservatore;
            const int sed = a.trova("seggiolino dell'osservatore");
            m.scatola(sed, Mat::legno, {xo - 0.10, 0, -0.10 + zo}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.16, 0.17, 0.014}), m.scatola(sed, Mat::cuoio, {xo - 0.10, 0, -0.07 + zo}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.15, 0.16, 0.022});
            if (!phonix_c()) for (int l : {1, -1}) m.tubo(sed, Mat::metallo, {xo - 0.10, l * 0.13, -0.10 + zo}, {xo - 0.10, l * 0.20, -0.48}, 0.013, 0.013, 6, false);
            else            // fusoliera alta: il fondo è lontano, il sedile sta su due traversi fra un fianco e l'altro
                for (double x : {xo - 0.22, xo + 0.02}) {
                    V3 q{x, 0, 0};
                    double vicino = 9;
                    for (int k = 0; k < 200; ++k) if (const V3 p = guscio(x, k / 200.0); p.y > 0 && std::abs(p.z - (zo - 0.125)) < vicino) vicino = std::abs(p.z - (zo - 0.125)), q = p;
                    m.tubo(sed, Mat::legno, {x, -q.y * 0.985, zo - 0.125}, {x, q.y * 0.985, zo - 0.125}, 0.014, 0.014, 6, false);
                }
            if (f.stile == "saml") m.griglia(a.id.fus + 1, Mat::vetro, 4, 2, [&](double u, double k) { return V3{xo + 0.56 - 0.08 * k, (u - 0.5) * 0.34, zv - 0.01 + 0.17 * k}; });
        }
        // paratia tagliafuoco: dall'abitacolo non si vede il motore
        const double xp_ = guscio_ ? 1.20 : phonix() ? 0.44 : phonix_c() ? 0.82 : pomilio() ? 0.22 : sia() ? 0.36 : sva() ? -0.02 : re8() ? 1.075 : bristol() ? 0.46 : scoperto ? 0.62 : avi ? 0.52 : camel() ? 0.50 : nieuport() ? 0.60 : 0.66;
        m.griglia(a.id.fus, Mat::metallo, 24, 3, [&](double u, double r) {
            const V3 p = guscio(xp_, u), c{xp_, 0, 0.04};
            return c + (p - c) * (0.985 * r + 0.001);
        }, true);
    }

    bool ufag() const { return s.fusoliera.stile == "ufag"; }
    bool aviatik() const { return s.fusoliera.stile == "aviatik"; }
    bool d_tagliafiamma() const { return s.tagliafiamma; }
    // Le due luci per atterrare: un proiettorino da automobile su una staffa, sotto l'ala bassa
    void faretti() {
        const auto& f = s.faretto;
        if (f.forza <= 0) return;
        for (int n = 0; n < 2; ++n) {
            const int l = n ? -1 : 1, k = a.ala_faretto[static_cast<std::size_t>(n)];
            if (k < 0) continue;
            const V3 c{f.x, l * f.y, f.z}, d{std::cos(f.in_giu), 0, -std::sin(f.in_giu)};
            const double c0 = (s.inferiore.x_attacco - f.x) / s.inferiore.corda, su = punto_ala(s.inferiore, f.y, l, std::clamp(c0, 0.05, 0.9), false).z;
            m.ellissoide(k, Mat::cofano, c - d * 0.01, {0.085, 0.082, 0.082}, 10, 7), m.tubo(k, Mat::cofano, c, c + d * 0.085, 0.082, 0.088, 14, false), m.tubo(k, Mat::metallo, c + d * 0.078, c + d * 0.096, 0.092, 0.092, 14, false);
            m.tubo(k, Mat::vetro, c + d * 0.080, c + d * 0.090, 0.085, 0.060, 12);
            for (double y : {-0.07, 0.07}) m.tubo(k, Mat::metallo, c + V3{0, y, 0.02}, {c.x - 0.02, c.y + 0.6 * y, su + 0.01}, 0.007, 0.007, 5);
            m.tubo(k, Mat::cuoio, c - d * 0.08, {c.x - 0.16, c.y, su + 0.005}, 0.006, 0.006, 4, false);           // il filo dell'accumulatore
        }
    }
    // Sei cilindri in linea all'aria, camicie d'acqua d'acciaio, l'asse a camme in testa, lo scarico, il radiatore in una cassetta
    void in_vista() {
        const auto& d = s.motore;
        const bool it = s.fusoliera.stile == "saml";
        const int mo = a.id.motore, ra = a.trova("radiatore");
        const double x0 = sva() ? 0.50 : d.x - d.lungo + 0.16, x1 = sva() ? 1.35 : d.x + d.lungo - 0.20, testa = it ? 0.70 : sva() ? 0.485 : pomilio() || sia() ? 0.555 : 0.68, r = it || pomilio() || sia() ? 0.084 : 0.080;
        m.scatola(mo, Mat::metallo, {d.x - 0.02, 0, 0.08}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {d.lungo - 0.06, 0.14, 0.15});
        m.ellissoide(mo, Mat::metallo, {d.x - 0.05, 0, -0.10}, {d.lungo - 0.14, 0.12, 0.15}, 12, 6);
        for (int l : {1, -1}) m.scatola(a.id.fus, Mat::legno, {d.x - (phonix_c() ? 0.14 : 0.05), l * 0.20, 0.04}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {d.lungo - (phonix_c() ? 0.13 : 0.04), 0.032, 0.036});
        const int nc = d.cilindri;
        const double sa = hiero() ? -1 : 1, passo = (x1 - x0) / (nc - 1);
        for (int i = 0; i < nc; ++i) {
            const double x = x1 - passo * i;
            m.tubo(mo, Mat::cilindro, {x, 0, 0.20}, {x, 0, testa}, r, r, 12);
            m.tubo(mo, Mat::metallo, {x, 0, 0.215}, {x, 0, 0.245}, r + 0.012, r + 0.012, 12);                 // la flangia di base
            m.ellissoide(mo, Mat::cilindro, {x, 0, testa}, {r, r, 0.030}, 12, 5);
            for (double q : {-0.036, 0.036}) {                                                               // valvole, molle e bilancieri
                m.tubo(mo, Mat::metallo, {x + q, 0, testa + 0.01}, {x + q, 0, testa + 0.085}, 0.013, 0.013, 6);
                m.tubo(mo, Mat::metallo, {x + q, -0.030, testa + 0.095}, {x + q, 0.030, testa + 0.085}, 0.008, 0.008, 5);
            }
            m.tubo(mo, Mat::metallo, {x, sa * (r - 0.01), testa - 0.09}, {x, sa * (r + 0.055), testa - 0.10}, 0.026, 0.026, 7);   // aspirazione, a sinistra; sullo Hiero a destra
            m.tubo(mo, Mat::metallo, {x, sa * 0.055, 0.50}, {x + 0.02, sa * 0.135, 0.34}, 0.005, 0.005, 4, false);           // il cavo della candela, dal magnete
        }
        m.tubo(mo, Mat::metallo, {x1 + 0.10, 0, testa + 0.10}, {x0 - 0.10, 0, testa + 0.10}, 0.024, 0.024, 8);       // l'asse a camme nel suo tubo
        m.tubo(mo, Mat::metallo, {x0 - 0.09, 0, testa + 0.10}, {x0 - 0.09, 0, 0.20}, 0.020, 0.020, 7);               // l'alberello che lo muove
        m.tubo(mo, Mat::metallo, {x1 + 0.07, sa * (r + 0.055), testa - 0.10}, {x0 - 0.04, sa * (r + 0.055), testa - 0.10}, 0.034, 0.034, 8);
        m.tubo(mo, Mat::metallo, {(x0 + x1) / 2, sa * (r + 0.055), testa - 0.10}, {(x0 + x1) / 2, sa * (r + 0.075), 0.20}, 0.032, 0.040, 8);   // giù al carburatore
        // lo scarico, a destra
        const double ys = -(r + 0.085), zs = testa - 0.11;
        for (int i = 0; i < nc && !hiero() && !pomilio() && !sva() && !sia(); ++i) m.tubo(mo, Mat::radiatore, {x1 - passo * i, -r + 0.01, zs + 0.01}, {x1 - passo * i - 0.02, ys, zs}, 0.027, 0.030, 7);
        if (ufag()) {                  // sei tronchetti per conto loro, a sinistra: in fuori, indietro e un poco in giù [M]
            for (int i = 0; i < nc; ++i) {
                const double x = x1 - passo * i;
                m.tubo(mo, Mat::radiatore, {x, r - 0.01, zs + 0.02}, {x - 0.05, 0.24, zs - 0.02}, 0.030, 0.033, 9), m.tubo(mo, Mat::radiatore, {x - 0.05, 0.24, zs - 0.02}, {x - 0.23, 0.50, zs - 0.19}, 0.033, 0.036, 9, false);
                m.ellissoide(mo, Mat::radiatore, {x - 0.05, 0.24, zs - 0.02}, {0.034, 0.034, 0.034}, 8, 5);
            }
        } else if (phonix()) {         // sei anche qui, più corti e più ritti: finiscono a filo del cofano, voltati in giù e indietro [M]
            for (int i = 0; i < nc; ++i) {
                const double x = x1 - passo * i;
                m.tubo(mo, Mat::radiatore, {x, r - 0.01, zs + 0.02}, {x - 0.02, 0.17, zs + 0.015}, 0.030, 0.033, 9), m.tubo(mo, Mat::radiatore, {x - 0.02, 0.17, zs + 0.015}, {x - 0.05, 0.225, zs - 0.03}, 0.033, 0.034, 9), m.tubo(mo, Mat::radiatore, {x - 0.05, 0.225, zs - 0.03}, {x - 0.09, 0.27, zs - 0.19}, 0.034, 0.036, 9, false);
            }
        } else if (phonix_c()) {       // sei tromboncini conici, i silenziatori di serie: in fuori, appena indietro, larghi in bocca [M]
            for (int i = 0; i < nc; ++i) {
                const double x = x1 - passo * i;
                m.tubo(mo, Mat::radiatore, {x, r - 0.01, zs + 0.02}, {x - 0.03, 0.22, zs + 0.03}, 0.030, 0.034, 9), m.tubo(mo, Mat::radiatore, {x - 0.03, 0.22, zs + 0.03}, {x - 0.14, 0.50, zs - 0.02}, 0.035, 0.054, 11, false);
                m.tubo(mo, Mat::radiatore, {x - 0.125, 0.465, zs - 0.014}, {x - 0.145, 0.515, zs - 0.023}, 0.055, 0.055, 11, false);
                m.ellissoide(mo, Mat::radiatore, {x - 0.03, 0.22, zs + 0.03}, {0.036, 0.036, 0.036}, 8, 5);
            }
        } else if (pomilio() || sia()) {        // dodici tronchetti piatti, due per cilindro, che bucano la spalla destra del cofano [M]
            for (int i = 0; i < nc; ++i)
                for (double q : {-0.036, 0.036}) {
                    const double x = x1 - passo * i + q, y = spalla(x, 0.575);
                    m.tubo(mo, Mat::radiatore, {x, -r + 0.01, zs + 0.03}, {x, -0.19, 0.575}, 0.022, 0.024, 8), m.tubo(mo, Mat::radiatore, {x, -0.19, 0.575}, {x - 0.02, -y - 0.075, 0.575}, 0.024, 0.026, 8, false);
                }
        } else if (sva()) {            // sei tubi corti e tondi, a filo del cofano, a destra [M]
            for (int i = 0; i < nc; ++i) {
                const double x = x1 - passo * i, y = spalla(x, 0.50);
                m.tubo(mo, Mat::radiatore, {x, -r + 0.01, zs + 0.02}, {x, -0.22, 0.47}, 0.028, 0.032, 9), m.tubo(mo, Mat::radiatore, {x, -0.22, 0.47}, {x - 0.02, -y - 0.055, 0.50}, 0.032, 0.036, 10, false);
            }
        } else if (aviatik()) {        // un collettore corto che finisce in un corno, voltato in fuori sotto l'ala alta: è il lato dove le centine soffrivano di più [A15; la forma è S]
            m.tubo(mo, Mat::radiatore, {x1 + 0.07, ys, zs}, {x0 + 0.06, ys - 0.008, zs}, 0.040, 0.050, 10);
            m.tubo(mo, Mat::radiatore, {x0 + 0.06, ys - 0.008, zs}, {x0 - 0.01, ys - 0.050, zs + 0.05}, 0.050, 0.053, 10), m.tubo(mo, Mat::radiatore, {x0 - 0.01, ys - 0.050, zs + 0.05}, {x0 - 0.11, ys - 0.150, zs + 0.13}, 0.053, 0.058, 10, false);
        } else if (it) {               // un collettore lungo, che scarica di fianco davanti al pilota
            m.tubo(mo, Mat::radiatore, {x1 + 0.08, ys, zs}, {x0 - 0.02, ys - 0.012, zs - 0.01}, 0.044, 0.056, 10);
            m.tubo(mo, Mat::radiatore, {x0 - 0.02, ys - 0.012, zs - 0.01}, {x0 - 0.24, ys - 0.17, zs - 0.03}, 0.056, 0.058, 10), m.tubo(mo, Mat::radiatore, {x0 - 0.24, ys - 0.17, zs - 0.03}, {x0 - 0.50, ys - 0.27, zs - 0.03}, 0.058, 0.060, 10, false);
        } else {                       // il camino, che porta il fumo sopra l'ala
            m.tubo(mo, Mat::radiatore, {x1 + 0.08, ys, zs}, {x0 - 0.02, ys, zs}, 0.046, 0.046, 10);
            const double xc = x0 + (dfw() ? 3.2 : 1.5) * passo;      // sul DFW passa davanti al radiatore
            m.tubo(mo, Mat::radiatore, {xc, ys, zs}, {xc - 0.03, ys - 0.03, 1.02}, 0.050, 0.054, 10), m.tubo(mo, Mat::radiatore, {xc - 0.03, ys - 0.03, 1.02}, {xc - 0.12, ys - 0.05, 1.50}, 0.054, 0.058, 10, false);
            if (d_tagliafiamma()) {    // una scatola di lamiera forata in cima, col suo coperchio
                m.tubo(mo, Mat::radiatore, {xc - 0.10, ys - 0.046, 1.36}, {xc - 0.10, ys - 0.046, 1.39}, 0.060, 0.104, 14), m.tubo(mo, Mat::radiatore, {xc - 0.10, ys - 0.046, 1.39}, {xc - 0.15, ys - 0.056, 1.66}, 0.104, 0.104, 14);
                m.tubo(mo, Mat::radiatore, {xc - 0.15, ys - 0.056, 1.66}, {xc - 0.156, ys - 0.057, 1.70}, 0.104, 0.030, 14);
                for (double z : {1.41, 1.64}) m.tubo(mo, Mat::metallo, {xc - 0.10 - 0.185 * (z - 1.39), ys - 0.046, z - 0.010}, {xc - 0.10 - 0.185 * (z - 1.39), ys - 0.046, z + 0.010}, 0.110, 0.110, 14);
            }
        }
        // il radiatore: nido d'ape davanti e dietro, vaschette di lamiera sopra e sotto
        const auto& c = s.radiatore;
        const V3 o{c.x, c.y, c.z}, X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
        const double v = 0.030;
        if (sia()) return void(m.tubo(ra, Mat::metallo, {x1 + 0.02, 0.0, testa + 0.02}, {o.x - 0.06, 0.03, testa - 0.06}, 0.026, 0.026, 8));      // il muso lo fa minuzie_sia
        if (aviatik() || pomilio() || sva()) {  // da automobile: riempie il muso, col contorno della fusoliera, la vaschetta in alto e un foro per l'albero dell'elica [A15]
            const double xf_ = o.x + c.sx;
            auto giro = [&](double u, double k, double x) { const V3 p = guscio(sez.front().x, u), q{x, 0, 0.02}; const double fo = 0.115 / std::max(0.12, std::hypot(p.y, p.z - 0.02)); return V3{x, q.y + (p.y - q.y) * misto(fo, 1.0, k), q.z + (p.z - q.z) * misto(fo, 1.0, k)}; };
            m.griglia(ra, Mat::radiatore, 40, 6, [&](double u, double k) { return giro(u, 0.90 * k, xf_); });
            m.griglia(ra, Mat::cofano, 40, 2, [&](double u, double k) { return giro(u, 0.90 + 0.125 * k, xf_ + 0.012 * std::sin(PI * std::min(1.0, 0.25 + 0.75 * (1 - k)))); });       // la cornice d'ottone
            m.griglia(ra, Mat::cofano, 40, 2, [&](double u, double k) { return giro(u, 1.025, misto(xf_, sez.front().x - 0.025, k)); });
            m.griglia(ra, Mat::metallo, 18, 1, [&](double u, double k) { const double g = 2 * PI * u; return V3{misto(xf_ + 0.010, xf_ - 0.09, k), 0.108 * std::cos(g), 0.02 + 0.108 * std::sin(g)}; });
            for (int l : {1, -1}) m.tubo(ra, Mat::metallo, {xf_ + 0.008, l * 0.115, 0.02}, {xf_ + 0.008, l * 0.30, 0.02}, 0.008, 0.008, 5);        // le barre che irrigidiscono il nido d'ape
            const double cima = taglio(sez.front().x).su;
            m.tubo(ra, Mat::metallo, {o.x, 0, cima - 0.01}, {o.x, 0, cima + 0.055}, 0.036, 0.034, 12), m.tubo(ra, Mat::metallo, {o.x, 0, cima + 0.055}, {o.x, 0, cima + 0.070}, 0.044, 0.030, 12);      // il tappo
            m.tubo(ra, Mat::metallo, {x1 + 0.02, 0.0, testa + 0.02}, {x1 + 0.10, 0.03, testa - 0.02}, 0.026, 0.026, 8), m.tubo(ra, Mat::metallo, {x1 + 0.10, 0.03, testa - 0.02}, {o.x - 0.03, 0.05, cima - 0.03}, 0.026, 0.026, 8);
            return;
        }
        for (int g : {1, -1}) m.griglia(ra, Mat::radiatore, 6, 4, [&](double u, double k) { return o + V3{g * c.sx, (2 * u - 1) * (c.sy - 0.012), (2 * k - 1) * (c.sz - v)}; }, g < 0);
        for (int l : {1, -1}) m.scatola(ra, Mat::cofano, o + Y * (l * (c.sy - 0.008)), X, Y, Z, {c.sx + 0.006, 0.012, c.sz}), m.scatola(ra, Mat::cofano, o + Z * (l * (c.sz - v / 2)), X, Y, Z, {c.sx + 0.008, c.sy, v / 2 + 0.004});
        if (!hiero()) m.tubo(ra, Mat::metallo, o + Z * (c.sz + 0.003), o + Z * (c.sz + 0.045), 0.030, 0.026, 8);              // il tappo
        const double pie = o.z - c.sz;
        if (hiero()) {                 // la cassetta sta sul bordo d'attacco: i tubi le salgono davanti; due tappi, o uno solo col suo sfiato
            const double xd = o.x + c.sx - 0.025;
            if (ufag()) for (double y : {-0.26, 0.26}) m.tubo(ra, Mat::metallo, o + V3{0, y, c.sz + 0.003}, o + V3{0, y, c.sz + 0.050}, 0.034, 0.028, 9);
            else if (phonix_c()) {     // sopra la cassetta un bocchettone alto e inclinato, col suo sfiato [M]
                m.scatola(ra, Mat::cofano, o + V3{0.02, 0, c.sz + 0.050}, unita(V3{1, 0, 0.18}), Y, unita(V3{-0.18, 0, 1}), {0.052, 0.066, 0.056});
                m.scatola(ra, Mat::cofano, o + V3{-0.02, 0, c.sz + 0.113}, X, Y, Z, {0.062, 0.056, 0.006});
                m.tubo(ra, Mat::metallo, o + V3{-0.02, 0, c.sz + 0.11}, o + V3{-0.02, 0, c.sz + 0.15}, 0.034, 0.028, 10), m.tubo(ra, Mat::metallo, o + V3{0.03, 0.03, c.sz + 0.11}, o + V3{0.07, 0.03, c.sz + 0.20}, 0.007, 0.007, 5);
            } else {                   // il tappo: di lato sul D.I, in mezzo sul D.II [M]
                const double yt = s.phonix_due() ? 0.0 : 0.20;
                m.tubo(ra, Mat::metallo, o + V3{0, yt, c.sz}, o + V3{0, yt, c.sz + 0.055}, 0.036, 0.030, 10), m.tubo(ra, Mat::metallo, o + V3{0, yt, c.sz + 0.05}, o + V3{0.03, yt, c.sz + 0.13}, 0.007, 0.007, 5);
            }
            m.tubo(ra, Mat::metallo, {x1 - 0.02, 0, testa + 0.02}, {x1 - 0.06, 0.02, testa + 0.15}, 0.026, 0.026, 9), m.tubo(ra, Mat::metallo, {x1 - 0.06, 0.02, testa + 0.15}, {xd, 0.06, pie + 0.02}, 0.026, 0.026, 9);
            m.tubo(ra, Mat::metallo, {xd, -0.18, pie + 0.01}, {xd - 0.04, -0.24, 0.40}, 0.020, 0.020, 8);
            for (int l : {1, -1}) for (double y : {0.16, 0.44}) m.scatola(ra, Mat::metallo, {o.x - c.sx + 0.015, l * y, pie + 0.012}, X, Y, Z, {0.055, 0.012, 0.010});
            return;
        }
        m.tubo(ra, Mat::metallo, {x1 - 0.5 * passo, 0.02, testa + 0.02}, {o.x + 0.02, 0.10, pie}, 0.024, 0.024, 8), m.tubo(ra, Mat::metallo, {o.x - 0.02, -0.12, pie}, {x0 - 0.10, -0.06, 0.16}, 0.020, 0.020, 8);
        for (int l : {1, -1}) {        // le staffe
            const V3 alto = o + V3{-0.02, l * (c.sy - 0.03), -c.sz + 0.01}, basso{o.x + (it ? 0.12 : -0.05), l * (it ? 0.24 : 0.30), it ? 0.30 : s.superiore.z};
            if (it) m.tubo(ra, Mat::metallo, alto, entra(basso, {0, 0, -1}), 0.012, 0.012, 6);
            else m.tubo(ra, Mat::metallo, alto, {basso.x, basso.y, basso.z - 0.02}, 0.012, 0.012, 6);
        }
    }

    // Una mitragliatrice vera: o è dove il cerchio la regge, x lungo la canna, z in alto
    void mitraglia(int k, V3 o, V3 x, V3 z, bool revelli, bool a_mano, bool tamburo = true) {
        const V3 y = vett(z, x);
        auto P = [&](double qx, double qy, double qz) { return o + x * qx + y * qy + z * qz; };
        if (revelli) {                 // Fiat-Revelli da aereo: castello squadrato, manicotto d'aria forato, la scatola a sinistra
            m.scatola(k, Mat::arma, P(-0.13, 0, 0.055), x, y, z, {0.19, 0.034, 0.052}), m.scatola(k, Mat::arma, P(-0.05, 0, 0.115), x, y, z, {0.09, 0.022, 0.012});
            m.tubo(k, Mat::arma, P(0.06, 0, 0.065), P(0.56, 0, 0.065), 0.034, 0.034, 10), m.tubo(k, Mat::arma, P(0.56, 0, 0.065), P(0.72, 0, 0.065), 0.013, 0.015, 7);
            m.scatola(k, Mat::cofano, P(-0.02, 0.085, 0.045), x, y, z, {0.050, 0.052, 0.080});               // il caricatore a scomparti
        } else {                       // Schwarzlose: castello alto, canna corta, manicotto alleggerito, il nastro da destra
            m.scatola(k, Mat::arma, P(-0.16, 0, 0.050), x, y, z, {0.20, 0.050, 0.070}), m.scatola(k, Mat::arma, P(-0.15, 0, 0.128), x, y, z, {0.15, 0.040, 0.010});
            m.tubo(k, Mat::arma, P(0.04, 0, 0.070), P(0.48, 0, 0.070), 0.043, 0.043, 10), m.tubo(k, Mat::arma, P(0.48, 0, 0.070), P(0.58, 0, 0.070), 0.016, 0.034, 8);
            if (tamburo) m.tubo(k, Mat::legno, P(-0.06, -0.085, -0.005), P(-0.06, -0.150, -0.005), 0.095, 0.095, 14);       // il tamburo del nastro
        }
        for (double g : {-0.10, 0.44}) m.scatola(k, Mat::arma, P(g, 0, revelli ? 0.128 : 0.140), x, y, z, {0.006, 0.004, 0.018});   // tacca e mirino
        if (!a_mano) return;
        for (int l : {1, -1}) m.tubo(k, Mat::legno, P(-0.37, l * 0.050, 0.005), P(-0.37, l * 0.050, 0.105), 0.016, 0.016, 7), m.tubo(k, Mat::arma, P(-0.31, l * 0.030, 0.055), P(-0.37, l * 0.050, 0.055), 0.010, 0.010, 5);
        m.tubo(k, Mat::metallo, P(-0.02, 0, 0.005), P(-0.02, 0, -0.085), 0.016, 0.020, 8);                      // il perno a forcella
    }

    // La LMG 08/15 vista da fuori, coi due scivoli del nastro che scendono nel dorso. Stessi assi del disegno da vicino (arma_pilota.cpp)
    void spandau_fuori(int k, V3 c) {
        const V3 o = c + V3{0.10, 0, 0}, X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
        m.scatola(k, Mat::arma, o + V3{-0.285, 0, -0.020}, X, Y, Z, {0.210, 0.032, 0.078}), m.scatola(k, Mat::arma, o + V3{-0.330, 0.042, -0.010}, X, Y, Z, {0.112, 0.010, 0.022});
        m.tubo(k, Mat::arma, o - X * 0.250, o - X * 0.098, 0.036, 0.036, 8);
        m.tubo(k, Mat::arma, o - X * 0.075, o + X * 0.515, 0.046, 0.046, 14), m.tubo(k, Mat::arma, o + X * 0.515, o + X * 0.545, 0.046, 0.018, 14), m.tubo(k, Mat::arma, o + X * 0.538, o + X * 0.600, 0.013, 0.015, 8);
        for (double x : {0.04, 0.16, 0.28, 0.40}) m.tubo(k, Mat::metallo, o + X * x, o + X * (x + 0.010), 0.0475, 0.0475, 14);      // i ponti fra una feritoia e l'altra
        for (int l : {1, -1}) m.scatola(k, Mat::metallo, o + V3{-0.178, l * 0.088, -0.040}, X, unita(V3{0, l * 0.75, -0.66}), unita(V3{0, l * 0.66, 0.75}), {0.042, 0.055, 0.007});
        m.tubo(k, Mat::metallo, o + V3{-0.305, -0.032, 0.012}, o + V3{-0.305, -0.050, 0.012}, 0.013, 0.013, 8), m.tubo(k, Mat::metallo, o + V3{-0.305, -0.046, 0.012}, o + V3{-0.380, -0.046, 0.022}, 0.007, 0.007, 6);
        for (double x : {-0.03, -0.42}) for (int l : {1, -1}) m.tubo(k, Mat::metallo, o + V3{x, l * 0.03, -0.05}, entra(o + V3{x, l * 0.05, -0.12}, {0, 0, -1}), 0.009, 0.009, 6);
    }

    void motore() {
        const auto& d = s.motore;
        const int cof = a.trova("cofano");
        if (camel()) motore_camel();
        else if (s.nieuport27()) motore_nieuport27();
        else if (nieuport()) motore_nieuport();
        else if (d.rotativo) {
            const double r = d.raggio + 0.045, x = d.x;
            m.griglia(cof, Mat::cofano, 30, 7, [&](double u, double k) {   // anello con labbro tondo
                const double g = 2 * PI * u;
                const double q[8][2]{{-0.25, 1.0}, {-0.05, 1.005}, {0.10, 1.0}, {0.18, 0.975}, {0.225, 0.92}, {0.235, 0.85}, {0.225, 0.80}, {0.19, 0.78}};
                const double z = k * 7;
                const int i = std::min(6, static_cast<int>(z));
                const double e = misto(q[i][1], q[i + 1][1], z - i) * r;
                return V3{x + misto(q[i][0], q[i + 1][0], z - i), -e * std::cos(g), 0.02 + e * std::sin(g)};
            }, true);
            motore_9j();
        } else if (spad()) motore_spad();
        else if (re8()) motore_re8();
        else if (bristol()) motore_bristol();
        else if (s.biposto() || aviatik() || phonix() || sva()) in_vista();
        else {
            m.scatola(a.id.motore, Mat::metallo, {1.29, 0, 0.12}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.52, 0.13, 0.17});       // il basamento, sui due longheroni di frassino
            m.ellissoide(a.id.motore, Mat::metallo, {1.25, 0, -0.06}, {0.46, 0.11, 0.15}, 12, 6);
            for (int l : {1, -1}) m.scatola(a.id.fus, Mat::legno, {1.35, l * 0.19, 0.06}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.42, 0.030, 0.030});
            for (int i = 0; i < d.cilindri; ++i) {
                const double x = 1.72 - 0.17 * i;
                m.tubo(a.id.motore, Mat::cilindro, {x, 0, 0.28}, {x, 0, 0.62}, 0.066, 0.066, 9);
                m.tubo(a.id.motore, Mat::metallo, {x, 0.02, 0.63}, {x, -0.07, 0.65}, 0.014, 0.014, 4);
            }
            m.tubo(a.id.motore, Mat::metallo, {1.76, 0, 0.665}, {0.84, 0, 0.665}, 0.018, 0.018, 6);
            m.tubo(a.id.motore, Mat::radiatore, {1.76, -0.13, 0.50}, {0.70, -0.20, 0.46}, 0.045, 0.055, 8);   // collettore di scarico
            m.tubo(a.id.motore, Mat::radiatore, {0.70, -0.20, 0.46}, {0.35, -0.40, 0.40}, 0.055, 0.060, 8);
            const auto& r = a.parti[static_cast<std::size_t>(a.trova("radiatore"))];
            // annegato nel piano centrale, un poco a destra: sopra una lamiera, sotto il nido d'ape a filo dell'ala [F25]
            const int ra = a.trova("radiatore");
            const auto& w = s.superiore;
            const double y0 = -r.cg.y - r.semi.y, y1 = -r.cg.y + r.semi.y, c0 = 0.20, c1 = 0.62;
            auto pelo = [&](double y, double c, bool su) { return punto_ala(w, y, -1, c, su) + V3{0, 0, su ? 0.009 : -0.014}; };
            for (bool su : {true, false}) m.griglia(ra, su ? Mat::cofano : Mat::radiatore, 10, 6, [&](double u, double k) { return pelo(misto(y0, y1, k), misto(c0, c1, u), su); }, !su);
            for (double c : {c0, c1}) m.griglia(ra, Mat::metallo, 6, 1, [&](double u, double k) { const V3 g = pelo(misto(y0, y1, u), c, false), h = pelo(misto(y0, y1, u), c, true); return g + (h - g) * k; }, c == c1);
            for (double y : {y0, y1}) m.griglia(ra, Mat::metallo, 6, 1, [&](double u, double k) { const V3 g = pelo(y, misto(c0, c1, u), false), h = pelo(y, misto(c0, c1, u), true); return g + (h - g) * k; }, y == y0);
            const V3 giunto = pelo(-r.cg.y, c0 + 0.03, false);
            m.tubo(ra, Mat::metallo, {1.62, -0.05, 0.66}, {1.40, -0.09, 0.80}, 0.021, 0.021, 7), m.tubo(ra, Mat::metallo, {1.40, -0.09, 0.80}, giunto + V3{0, 0, 0.02}, 0.021, 0.021, 7);   // il tubo che sale dalle teste
            m.tubo(ra, Mat::metallo, pelo(-r.cg.y, c1 - 0.03, false) + V3{0, 0, 0.02}, {0.62, -0.16, 0.44}, 0.017, 0.017, 7);                                                             // e quello che torna alla pompa
        }
        const auto& mz = a.parti[static_cast<std::size_t>(a.id.mozzo)];
        if (!spad() && !re8() && !bristol()) m.tubo(a.id.motore, Mat::metallo, {d.rotativo ? d.x : std::min(1.70, mz.cg.x - 0.10), 0, 0.02}, mz.cg, 0.040, 0.034, 8);      // l'albero, fino al mozzo; lo SPAD ha il suo, in motore_spad
        if (d.rotativo && !camel() && !nieuport()) {
            m.tubo(a.id.motore, Mat::metallo, {d.x - 0.14, 0, 0.02}, {0.64, 0, 0.02}, 0.055, 0.075, 10);                                 // l'albero fisso, imbullonato alla paratia
            for (int k = 0; k < 6; ++k) {                                                                                                // le staffe che reggono la capottatura
                const double g = PI * (k + 0.5) / 3, rc = d.raggio + 0.045;
                m.tubo(cof, Mat::metallo, V3{d.x - 0.24, rc * std::sin(g), 0.02 + rc * std::cos(g)}, entra({s.fusoliera.x_muso + 0.10, 0.50 * std::sin(g), 0.02 + 0.50 * std::cos(g)}, unita({-1, -0.3 * std::sin(g), -0.3 * std::cos(g)})), 0.010, 0.010, 5);
            }
        }
        // il mozzo: il legno dell'elica stretto fra due flange d'acciaio, otto bulloni passanti e il dado dell'albero in mezzo
        {
            const V3 c = mz.cg, x{1, 0, 0};
            const int z = a.id.mozzo;
            m.tubo(z, Mat::pala, c - x * 0.062, c + x * 0.062, 0.108, 0.108, 20);
            m.tubo(z, Mat::metallo, c - x * 0.074, c - x * 0.060, 0.092, 0.092, 18);
            if (!camel()) {                // il Camel ha il suo disco, in motore_camel
                m.tubo(z, Mat::metallo, c + x * 0.060, c + x * 0.072, 0.090, 0.090, 18);
                for (int i = 0; i < 8; ++i) { const V3 e{0, std::sin(i * PI / 4), std::cos(i * PI / 4)}; m.tubo(z, Mat::arma, c + x * 0.070 + e * 0.069, c + x * 0.085 + e * 0.069, 0.0105, 0.0095, 6); }
                m.tubo(z, Mat::metallo, c + x * 0.070, c + x * 0.094, 0.036, 0.034, 6), m.tubo(z, Mat::arma, c + x * 0.092, c + x * 0.102, 0.018, 0.016, 10);
            }
        }
        for (int n = 0; n < d.pale; ++n) {         // di quattro pale, due per pezzo: si spezzano a coppie
            const int k = n % 2;
            const double R = d.diametro_elica / 2, g = k ? -1 : 1, mano = d.sinistrorsa ? -1 : 1;
            for (bool su : {true, false})
                m.griglia(a.id.pala[static_cast<std::size_t>(k)], Mat::pala, 4, 12, [&](double u, double q) {
                    const double r = R * (0.05 + 0.95 * q), corda = 0.20 * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, q - 0.55) / 0.45, 3.0))) * misto(0.55, 1.0, liscio(0, 0.45, q));
                    const double p = std::atan2(0.62 * R, r), c = (u - 0.5) * corda, sp = (su ? 1 : -1) * 0.028 * (1 - 0.75 * q) * std::sqrt(std::max(0.0, 1 - 4 * (u - 0.5) * (u - 0.5)));
                    const V3 e{c * std::sin(p) + sp * std::cos(p), g * mano * (-c * std::cos(p) + sp * std::sin(p)), g * r};
                    return mz.cg + (n < 2 ? e : V3{e.x, -e.z, e.y});
                }, (su == (k == 0)) == (mano > 0));
        }
    }

    void coda() {
        if (ufag()) return coda_ufag();
        if (spad()) return coda_spad();
        if (phonix()) return coda_phonix();
        if (phonix_c()) return coda_phonix_c();
        if (camel()) return coda_camel();
        if (nieuport()) return s.nieuport27() ? coda_nieuport27() : coda_nieuport();
        if (pomilio()) return coda_pomilio();
        if (re8()) return coda_re8();
        if (bristol()) return coda_bristol();
        if (sva()) return coda_sva();
        if (dfw()) return coda_dfw();
        if (sia()) return coda_sia();
        const auto& c = s.coda;
        const bool largo = c.corda_stabilizzatore > 0.8;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura;
        for (int l : {1, -1}) {
            const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
            for (bool su : {true, false}) {
                const double z = c.z_stabilizzatore, e = su ? 1 : -1;
                m.griglia(st, Mat::coda, 5, 12, [&](double u, double k) {
                    const double t = largo ? std::pow(k, 1.6) : std::pow(k, 3.0), le = x0 - (x0 - xc) * t * 0.96;
                    return V3{misto(le, xc, u), l * b * k, z + e * 0.022 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * (1 - 0.6 * k)};
                }, su == (l > 0));
                m.griglia(eq, Mat::coda, 4, 12, [&](double u, double k) {
                    const double y = 0.10 + (b * 0.985 - 0.10) * k, t = std::pow(k, 3.2), fondo = c.corda_equilibratore * (1 - 0.70 * t) * (1 - 0.25 * std::pow(1 - k, 6));
                    return V3{xc - 0.012 - fondo * u, l * y, z + e * 0.018 * (1 - u)};
                }, su == (l > 0));
            }
        }
        const int d = a.trova("deriva"), t = a.trova("timone");
        const double xd = c.x_deriva + c.corda_deriva / 2, xt = c.x_deriva - c.corda_deriva / 2, H = c.altezza;
        for (int l : {1, -1}) {
            m.griglia(d, Mat::coda, 4, 7, [&](double u, double k) {
                const double z = 0.10 + H * 0.88 * k, le = xd + (largo ? 0.25 : 0.0) * (1 - k) - (xd - xt) * std::pow(k, 1.7) * 0.96;
                return V3{misto(le, xt, u), l * 0.022 * std::sin(PI * std::clamp(0.1 + u * 0.5, 0.0, 1.0)), z};
            }, l < 0);
            m.griglia(t, Mat::timone, 6, 12, [&](double u, double k) {
                const bool d5 = s.fusoliera.tondo;      // sul D.V il timone è mezzo cerchio, a filo della deriva
                const double g = k * 2 - 1, z = d5 ? 0.08 + H * 0.47 * (1 + g) : 0.12 + H * 0.53 + H * 0.60 * g, fuori = std::sqrt(std::max(0.0, 1 - g * g * 0.96));
                const double av = !d5 && z > 0.10 + H * 0.90 ? 0.10 * fuori : 0.0;
                return V3{xt - 0.012 + av - (c.corda_timone * fuori + av) * u, l * 0.018 * (1 - u), z};
            }, l > 0);
        }
        const auto& p = a.parti[static_cast<std::size_t>(a.trova("pattino di coda"))];
        const int pt = a.trova("pattino di coda"), eqs = a.trova("equilibratore sinistro"), eqd = a.trova("equilibratore destro");
        const double xf = s.fusoliera.x_fine, zp = s.carrello.z_pattino;
        const V3 terra{xf + 0.13, 0, zp};
        if (s.fusoliera.stile == "compensato") {   // pinna ventrale di compensato, e il pattino di frassino imperniato al suo piede [F25]
            const double xa_ = xf + 1.20, xb_ = xf + 0.16, fondo = -0.50;
            const bool sbieco = s.fusoliera.tondo;      // sul D.V il bordo di dietro risale a quarantacinque gradi [F, dossier 46]
            for (int l : {1, -1})
                m.griglia(a.id.fus + 3, Mat::fusoliera, 10, 5, [&](double u, double k) {
                    const double x = misto(xa_, xb_, u), piede = std::max(misto(sotto(xa_, 0), fondo, std::pow(std::min(1.0, u * 1.5), 0.8)), sbieco ? fondo + std::max(0.0, xf + 0.52 - x) : -9.0), z = misto(sotto(x, 0) + 0.05, std::min(piede, sotto(x, 0)), k);
                    return V3{x, l * 0.040 * std::pow(std::max(0.0, std::sin(PI * (0.04 + 0.90 * u))), 0.6) * (1 - 0.65 * k), z};
                }, l < 0);
            const V3 perno{xf + 0.72, 0, fondo + 0.045};
            m.tubo(pt, Mat::legno, perno + unita(perno - terra) * 0.06, terra, 0.024, 0.017, 8), m.tubo(pt, Mat::metallo, terra + V3{0.06, 0, 0.018}, terra + V3{-0.05, 0, 0.004}, 0.021, 0.014, 8);
            m.tubo(pt, Mat::gomma, perno + V3{0, -0.045, 0}, perno + V3{0, 0.045, 0}, 0.030, 0.030, 8);
        } else {                       // frassino curvo dentro la coda aperta, retto da un cavalletto di tubo
            const double xp = xf + 0.86;
            const V3 perno{xp, 0, sotto(xp, 0) + 0.06}, meta = perno + (terra - perno) * 0.62;
            m.tubo(pt, Mat::legno, perno, meta, 0.022, 0.021, 8), m.tubo(pt, Mat::legno, meta, terra, 0.021, 0.015, 8), m.tubo(pt, Mat::metallo, terra + V3{0.05, 0, 0.020}, terra + V3{-0.05, 0, 0.004}, 0.020, 0.013, 8);
            for (int l : {1, -1}) m.tubo(pt, Mat::metallo, meta, entra(V3{xf + 0.55, l * 0.055, sotto(xf + 0.55, 0.055) - 0.02}, {0, 0, 1}), 0.009, 0.009, 6);
        }
        for (int l : {1, -1})          // le squadrette, dove i cavi tirano davvero
            for (int e : {1, -1}) m.tubo(l > 0 ? eqs : eqd, Mat::metallo, {xc - 0.030, l * 0.15, c.z_stabilizzatore}, {xc - 0.030, l * 0.15, c.z_stabilizzatore + e * 0.12}, 0.012, 0.005, 5);
        for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xt - 0.040, 0, 0.30}, {xt - 0.040, l * 0.10, 0.30}, 0.012, 0.005, 5);
        (void)p;
    }

    void bomba(int k, const SchedaLotto& q, V3 c, int n) {      // chi parte sparisce dalla fila (Triangolo::chi)
        const std::size_t t0 = m.t.size();
        const double r = raggio_di_bomba(q.kg);
        if (q.che == Ordigno::incendiaria) {       // un cilindro di lamiera col cappello
            m.tubo(k, Mat::cofano, c + V3{2.6 * r, 0, 0}, c - V3{2.8 * r, 0, 0}, 0.92 * r, 0.92 * r, 10), m.ellissoide(k, Mat::arma, c + V3{2.6 * r, 0, 0}, {1.3 * r, 0.92 * r, 0.92 * r}, 9, 6), m.tubo(k, Mat::arma, c - V3{2.8 * r, 0, 0}, c - V3{4.6 * r, 0, 0}, 0.92 * r, 0.30 * r, 9);
            for (double x : {1.6, -1.6}) m.tubo(k, Mat::metallo, c + V3{(x + 0.12) * r, 0, 0}, c + V3{(x - 0.12) * r, 0, 0}, 0.97 * r, 0.97 * r, 10);
        } else {                                    // a goccia, di ghisa
            m.ellissoide(k, Mat::arma, c + V3{1.4 * r, 0, 0}, {2.9 * r, r, r}, 11, 8), m.tubo(k, Mat::arma, c + V3{0.6 * r, 0, 0}, c - V3{4.6 * r, 0, 0}, 0.97 * r, 0.26 * r, 10);
            m.tubo(k, Mat::metallo, c + V3{4.2 * r, 0, 0}, c + V3{4.85 * r, 0, 0}, 0.24 * r, 0.13 * r, 7);      // la spoletta
        }
        m.tubo(k, Mat::metallo, c - V3{4.1 * r, 0, 0}, c - V3{5.1 * r, 0, 0}, 0.92 * r, 0.92 * r, 10, false);      // l'impennaggio ad anello, su quattro alette
        for (int g = 0; g < 4; ++g) { const double w = PI / 4 + g * PI / 2; m.scatola(k, Mat::metallo, c + V3{-4.4 * r, 0.56 * r * std::cos(w), 0.56 * r * std::sin(w)}, {1, 0, 0}, {0, std::cos(w), std::sin(w)}, {0, -std::sin(w), std::cos(w)}, {0.7 * r, 0.38 * r, 0.003}); }
        m.tubo(k, Mat::metallo, c + V3{0.8 * r, 0, 0.95 * r}, c + V3{0.8 * r, 0, r + 0.022}, 0.007, 0.007, 4);
        for (std::size_t w = t0; w < m.t.size(); ++w) m.t[w].chi = static_cast<std::int16_t>(n + 1);
    }
    // Piano a freccia col bordo diritto, puntoni sotto; deriva a pinna e timone alto col piede tagliato di sbieco. Prima della 161.91: niente deriva, e un timone a virgola che sporge davanti al suo asse [misure dal trittico; quella vecchia dalle foto]
    void coda_ufag() {
        const auto& c = s.coda;
        const double x0 = c.x_stabilizzatore + c.corda_stabilizzatore / 2, xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore;
        for (int l : {1, -1}) {
            const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
            for (bool su : {true, false}) {
                const double e = su ? 1 : -1;
                m.griglia(st, Mat::coda, 5, 14, [&](double u, double k) {
                    const double giro = std::max(0.0, (k - 0.80) / 0.20), le = x0 - 0.62 * k - (x0 - xc - 0.62) * (1 - std::sqrt(std::max(0.0, 1 - giro * giro))) * 0.96;
                    return V3{misto(le, xc, u), l * b * k, zs + e * 0.024 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * (1 - 0.5 * k)};
                }, su == (l > 0));
                m.griglia(eq, Mat::coda, 4, 14, [&](double u, double k) {
                    const double y = 0.045 + (b * 0.985 - 0.045) * k, giro = std::max(0.0, (k - 0.62) / 0.38), dentro_ = std::pow(1 - k, 7);      // vicino al timone è scavato, perché giri
                    return V3{xc - 0.012 - c.corda_equilibratore * (1 - 0.78 * (1 - std::sqrt(std::max(0.0, 1 - giro * giro)))) * (1 - 0.72 * dentro_) * u, l * y, zs + e * 0.018 * (1 - u)};
                }, su == (l > 0));
            }
            for (double x : {c.x_stabilizzatore + 0.12, xc + 0.06}) {      // i puntoni, dallo spigolo basso della fusoliera
                const V3 su{x, l * 0.62 * b, zs - 0.02}, giu{x + 0.02, l * taglio(x).w * 0.8, sotto(x, taglio(x).w * 0.8) + 0.03}, z = unita(su - giu), y = unita(vett(z, {1, 0, 0})), xx = vett(y, z);
                m.griglia(st, Mat::metallo, 8, 2, [&](double u, double q) { return giu + (su - giu) * q + xx * (0.020 * std::cos(2 * PI * u)) + y * (0.009 * std::sin(2 * PI * u)); });
            }
            m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.20, zs - 0.11}, {xc - 0.030, l * 0.20, zs + 0.11}, 0.008, 0.008, 5);
        }
        const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
        const double xt = c.x_deriva - c.corda_deriva / 2, alto = s.z_deriva + c.altezza;
        const bool vecchia = s.senza_deriva;
        if (!vecchia) for (int l : {1, -1})
            m.griglia(d, Mat::coda, 8, 6, [&](double u, double k) {
                const double x = misto(xt + c.corda_deriva, xt, u), piede = taglio(x).su - 0.02, cima = piede + 0.02 + (alto - 0.05 - piede) * std::pow(u, 1.35);
                return V3{x, l * (0.006 + 0.020 * std::sin(PI * std::clamp(0.1 + 0.5 * u, 0.0, 1.0))) * (1 - 0.6 * k), misto(piede, cima, k)};
            }, l > 0);
        else m.tubo(d, Mat::metallo, {xt + 0.03, 0, taglio(xt + 0.03).su - 0.04}, {xt + 0.03, 0, taglio(xt + 0.03).su + 0.035}, 0.020, 0.016, 8);
        for (int l : {1, -1})
            m.griglia(t, Mat::timone, 7, 16, [&](double u, double k) {
                const double z = misto(vecchia ? 0.22 : 0.20, alto, k);
                double dietro = 0, avanti = 0;
                if (vecchia) {         // la virgola: gonfia in alto, e davanti all'asse un becco che la compensa
                    dietro = c.corda_timone * std::sqrt(std::max(0.0, 1 - std::pow(std::abs((z - 0.80) / (z > 0.80 ? alto - 0.80 : 0.60)), 2.2)));
                    const double w = (z - 0.98) / 0.23;
                    avanti = z > taglio(xt).su + 0.03 ? 0.26 * std::sqrt(std::max(0.0, 1 - w * w)) : 0;
                } else dietro = c.corda_timone * std::min(1.0, 0.10 + 0.90 * std::pow(std::clamp((z - 0.20) / 0.44, 0.0, 1.0), 0.9)) * std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.0, (z - 0.92) / (alto - 0.92)), 2.6)));
                return V3{xt - 0.012 + avanti - (dietro + avanti) * u, l * 0.019 * (vecchia ? std::sqrt(std::max(0.0, std::sin(PI * std::clamp(0.12 + 0.88 * u, 0.0, 1.0)))) : 1 - u), z};
            }, l > 0);
        for (int l : {1, -1}) m.tubo(t, Mat::metallo, {xt - 0.040, 0, 0.44}, {xt - 0.040, l * 0.11, 0.44}, 0.011, 0.005, 5);
        const double xf = s.fusoliera.x_fine;                // il pattino: frassino con la suola di ferro, su un cavalletto
        const V3 terra{xf + 0.39, 0, s.carrello.z_pattino}, perno{xf + 0.92, 0, sotto(xf + 0.92, 0) + 0.05}, meta = perno + (terra - perno) * 0.60;
        m.tubo(pt, Mat::legno, perno, meta, 0.024, 0.022, 8), m.tubo(pt, Mat::legno, meta, terra, 0.022, 0.015, 8), m.tubo(pt, Mat::metallo, terra + V3{0.06, 0, 0.022}, terra + V3{-0.05, 0, 0.004}, 0.020, 0.013, 8);
        for (int l : {1, -1}) m.tubo(pt, Mat::metallo, meta, entra(V3{xf + 0.52, l * 0.05, sotto(xf + 0.52, 0.04) - 0.02}, {0, 0, 1}), 0.009, 0.009, 6);
    }

    // quello che sta sotto la pelle: si vede dagli strappi e quando un fianco se ne va
    void interni() {
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            const int k = static_cast<int>(i);
            if (p.tipo == Tipo::serbatoio && !p.interna) {   // appeso all'ala, si vede: un cilindro di latta con le cinghie, o una cassetta piatta sopra il piano centrale
                if (s.fusoliera.stile == "saml") {
                    m.tubo(k, Mat::cofano, p.cg - V3{0, p.semi.y, 0}, p.cg + V3{0, p.semi.y, 0}, p.semi.z, p.semi.z, 18);
                    for (double y : {-0.55, 0.55}) m.tubo(k, Mat::metallo, p.cg + V3{0, y * p.semi.y - 0.014, 0}, p.cg + V3{0, y * p.semi.y + 0.014, 0}, p.semi.z + 0.004, p.semi.z + 0.004, 18), m.tubo(k, Mat::metallo, p.cg + V3{0, y * p.semi.y, p.semi.z - 0.01}, p.cg + V3{0, y * p.semi.y, s.superiore.z - p.cg.z}, 0.010, 0.010, 6);
                    m.tubo(k, Mat::metallo, p.cg + V3{0, p.semi.y * 0.8, -p.semi.z}, {s.motore.x - 0.45, -0.16, 0.36}, 0.007, 0.007, 5);
                } else if (pomilio() || sia()) {      // le due cassette, in minuzie_pomilio
                } else {
                    m.scatola(k, Mat::cofano, p.cg, p.ax, p.ay, p.az, p.semi);
                    m.tubo(k, Mat::metallo, p.cg + V3{0.08, 0, p.semi.z}, p.cg + V3{0.08, 0, p.semi.z + 0.025}, 0.028, 0.026, 8), m.tubo(k, Mat::metallo, p.cg + V3{p.semi.x, -0.10, -0.02}, {s.motore.x - 0.50, 0.15, 0.34}, 0.007, 0.007, 5);
                }
            } else if (p.nome == "rastrelliera delle bombe" && s.bombe_sotto_ali) {      // sei ganci per parte sotto l'ala bassa; quelle di fuori vanno via per prime
                const auto& w = s.inferiore;
                const double cc = (w.x_attacco - s.bombe.x) / w.corda;
                for (int n = 0; n < (phonix_c() ? s.bombe.quante : 12); ++n) {       // sul Phönix si montavano quando servivano
                    const int l = n % 2 ? 1 : -1;
                    const double y = 1.05 + 0.24 * (n / 2), su = punto_ala(w, y, l, std::clamp(cc, 0.05, 0.9), false).z;
                    for (double x : {-0.09, 0.09}) m.scatola(k, Mat::metallo, {s.bombe.x + x, l * y, su - 0.018}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.010, 0.030, 0.022});
                    m.scatola(k, Mat::metallo, {s.bombe.x, l * y, su - 0.036}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.13, 0.009, 0.006});
                    if (n < s.bombe.quante) bomba(k, s.bomba(n), {s.bombe.x, l * y, su - 0.055 - raggio_di_bomba(s.bomba(n).kg)}, n);
                }
            } else if (p.nome == "rastrelliera delle bombe" && s.bombe_ai_fianchi) {      // ai fianchi dell'abitacolo, una sull'altra [M]
                for (int n = 0; n < s.bombe.quante; ++n) {
                    const int l = n % 2 ? -1 : 1;
                    const double z = -0.10 - 0.25 * (n / 2), r = raggio_di_bomba(s.bomba(n).kg), y = l * (spalla(s.bombe.x, z) + 0.035 + r);
                    for (double x : {-0.10, 0.12}) m.scatola(k, Mat::metallo, {s.bombe.x + x, l * (std::abs(y) - r - 0.012), z}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.012, 0.030, 0.045}), m.tubo(k, Mat::metallo, {s.bombe.x + x - 0.006, y, z}, {s.bombe.x + x + 0.006, y, z}, r + 0.004, r + 0.004, 10, false);
                    bomba(k, s.bomba(n), {s.bombe.x, y, z}, n);
                }
            } else if (p.nome == "rastrelliera delle bombe" && camel() && s.bombe.quante == 0) {      // smontata
            } else if (p.nome == "rastrelliera delle bombe") {   // le bombe in fila sotto la pancia: chi parte sparisce dalla fila (Triangolo::chi)
                const auto& b = s.bombe;
                const int quante = b.quante, file = quante > 10 ? 3 : quante > 4 ? 2 : 1, per_fila = std::max(1, (quante + file - 1) / file);
                double grossa = 0.045;
                for (int n = 0; n < quante; ++n) grossa = std::max(grossa, raggio_di_bomba(s.bomba(n).kg));
                const double passo = quante ? 10 * grossa + 0.05 : 0.40, largo = std::max(0.13, 2.35 * grossa), capo = std::max(0.32, 0.5 * passo * file);
                for (double l : {-0.09, 0.09}) m.tubo(k, Mat::metallo, {b.x - capo, l, sotto(b.x, l) - 0.025}, {b.x + capo, l, sotto(b.x, l) - 0.025}, 0.009, 0.009, 5);
                if (quante) for (int f = 0; f < file; ++f) {      // le traverse che portano i ganci
                    const double x = b.x + (0.5 * (file - 1) - f) * passo + 0.8 * grossa, h = 0.5 * (per_fila - 1) * largo + 0.03;
                    m.tubo(k, Mat::metallo, {x, -h, sotto(b.x, 0.10) - 0.030}, {x, h, sotto(b.x, 0.10) - 0.030}, 0.010, 0.010, 5);
                }
                for (int n = 0; n < quante; ++n) {
                    const auto& q = s.bomba(n);
                    const double r = raggio_di_bomba(q.kg);
                    const int posto = n / file;        // dal mezzo in fuori, alternando
                    const V3 c{b.x + (0.5 * (file - 1) - n % file) * passo, (per_fila % 2 ? (posto + 1) / 2 * (posto % 2 ? 1 : -1) : (posto / 2 + 0.5) * (posto % 2 ? 1 : -1)) * largo, sotto(b.x, 0.10) - 0.045 - r};
                    bomba(k, q, c, n);
                }
            } else if (p.tipo == Tipo::munizioni && !p.interna && nieuport()) {      // il tamburo lo disegna lewis()
            } else if (p.tipo == Tipo::munizioni && !p.interna) {   // la scatola dei colpi accanto all'arma sull'ala
                m.scatola(k, Mat::legno, p.cg, p.ax, p.ay, p.az, {0.08, 0.035, 0.05});
            } else if (p.tipo == Tipo::serbatoio || p.tipo == Tipo::munizioni) {
                m.scatola(k, p.tipo == Tipo::munizioni ? Mat::legno : Mat::metallo, p.cg, p.ax, p.ay, p.az, p.semi, true);
                if (p.tipo == Tipo::serbatoio)
                    for (double x : {-0.5, 0.5}) m.scatola(k, Mat::cuoio, p.cg + p.ax * (x * p.semi.x), p.ax, p.ay, p.az, {0.018, p.semi.y + 0.004, p.semi.z + 0.004}, true);   // le cinghie
            }
            if (p.tipo == Tipo::serbatoio_olio) m.scatola(k, Mat::metallo, p.cg, p.ax, p.ay, p.az, p.semi, true);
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

    // I Le Prieur: un tubetto di lamiera fra il montante davanti e quello dietro, il cartone col cappuccio di legno e la lama che sporgono, la bacchetta che esce indietro
    void razzi() {
        if (!s.razzi.quanti) return;
        Velivolo b = a;
        b.arma_razzi(s.razzi.quanti);
        const V3 x = b.asse_razzo(), y{0, 1, 0}, z = vett(x, y);
        for (int n = 0; n < b.razzi; ++n) {
            const int k = b.montante_del(n), dietro = a.id.montante[static_cast<std::size_t>(n % 2)][static_cast<std::size_t>(s.superiore.campate() - 1)][1];
            const V3 o = b.tubo(n);
            const Parte& pd = a.parti[static_cast<std::size_t>(dietro)];
            const double lungo = nieuport() ? 0.92 : std::max(0.4, o.x - pd.cg.x + 0.06), r = Razzo::RAGGIO;      // sulla V i tubi sono lunghi uguale, e si legano a tutt'e due le gambe
            std::size_t t0 = m.t.size();
            m.tubo(k, Mat::metallo, o + x * 0.03, o - x * lungo, 0.017, 0.017, 8, false);
            for (double q : {0.05, lungo - 0.06}) {                      // le fascette che lo legano ai due montanti
                m.tubo(k, Mat::metallo, o - x * (q - 0.02), o - x * (q + 0.02), 0.022, 0.022, 8);
                m.scatola(k, Mat::metallo, o - x * q - y * ((n % 2 ? -1 : 1) * 0.030), x, y, z, {0.012, 0.030, 0.006});
            }
            m.tubo(k, Mat::gomma, o + V3{-0.05, 0, -0.02}, o + V3{-0.09, 0, -0.17}, 0.004, 0.004, 4, false);      // il filo dell'accensione, che scende lungo il montante
            for (; t0 < m.t.size(); ++t0) m.t[t0].chi = static_cast<std::int16_t>(TUBO_DEL_RAZZO - n);
            const V3 c = o + x * 0.06;
            m.tubo(k, Mat::cuoio, c, c + x * 0.25, r, r, 10);                       // cartone
            for (double q : {0.02, 0.23}) m.tubo(k, Mat::legno, c + x * (q - 0.012), c + x * (q + 0.012), r * 1.10, r * 1.10, 10);
            m.tubo(k, Mat::legno, c + x * 0.25, c + x * 0.345, r * 1.05, r * 0.28, 10);          // il cappuccio
            m.scatola(k, Mat::metallo, c + x * 0.365, x, y, z, {0.030, 0.002, 0.013});           // la lama
            m.scatola(k, Mat::legno, o + x * (0.20 - 0.5 * Razzo::BACCHETTA) - z * 0.0, x, y, z, {0.5 * Razzo::BACCHETTA, 0.0075, 0.0075});
            for (; t0 < m.t.size(); ++t0) m.t[t0].chi = static_cast<std::int16_t>(RAZZO_NEL_TUBO - n);
        }
    }

    void resto() {
        razzi();
        auto prendi = [&](const std::string& n) -> const Parte& { return a.parti[static_cast<std::size_t>(a.trova(n))]; };
        for (std::size_t i = 0; i < a.parti.size(); ++i) {
            const auto& p = a.parti[i];
            const int k = static_cast<int>(i);
            if (p.tipo == Tipo::montante || p.tipo == Tipo::cabana) {
                const bool tubo = (p.tipo == Tipo::cabana && !camel() && !re8() && !bristol()) || hiero() || sva(), tondo = s.motore.rotativo;   // Hanriot: tubi tondi in mezzo, frassino ai lati; Oeffag: tubo profilato dappertutto
                const double lx = spad() ? (p.nome.find("ausiliario") != std::string::npos ? 0.026 : 0.044) : tubo ? (tondo ? 0.017 : 0.028) : tondo ? 0.045 : 0.034, ly = spad() ? (p.nome.find("ausiliario") != std::string::npos ? 0.010 : 0.015) : tubo ? (tondo ? 0.016 : 0.012) : tondo ? 0.016 : 0.013;
                auto asta = [&](V3 giu, V3 su) {
                    const V3 z = unita(su - giu), y = unita(vett(z, {1, 0, 0})), x = vett(y, z);
                    m.griglia(k, (p.tipo == Tipo::montante && !hiero() && !sva()) || spad() || camel() || re8() || bristol() ? Mat::legno : Mat::metallo, 8, 2, [&](double u, double q) { return giu + (su - giu) * q + x * (lx * std::cos(2 * PI * u)) + y * (ly * std::sin(2 * PI * u)); });
                };
                const V3 su = p.cg + p.az * p.semi.z, giu = p.tipo == Tipo::cabana && !(re8() && p.nome.find("anteriore") != std::string::npos) ? entra(p.cg - p.az * p.semi.z, -p.az) : p.cg - p.az * p.semi.z;
                if (nieuport() && p.tipo == Tipo::cabana && p.nome.find("posteriore") != std::string::npos) {      // la V rovesciata davanti agli occhi: tubo profilato, di taglio verso chi pilota [S], e in cima una piastra sola sotto il longherone
                    double c0 = 0.01, c1 = 0.985;
                    for (int j = 0; j < 20; ++j) { const double c = (c0 + c1) / 2; (punto_ala(s.superiore, 0.03, 1, c, false).x > su.x ? c0 : c1) = c; }
                    const V3 cima{su.x, p.lato * 0.007, punto_ala(s.superiore, 0.03, 1, c0, false).z - 0.012}, z = unita(cima - giu), y = unita(vett(z, {1, 0, 0})), x = vett(y, z);
                    m.griglia(k, Mat::metallo, 14, 2, [&](double u, double q) { return giu + (cima - giu) * q + x * (0.019 * std::cos(2 * PI * u)) + y * (0.0095 * std::sin(2 * PI * u)); });
                    m.scatola(k, Mat::metallo, cima + V3{0, p.lato * 0.004, 0.006}, V3{1, 0, 0}, V3{0, 1, 0}, V3{0, 0, 1}, {0.022, 0.012, 0.007});
                    m.tubo(k, Mat::metallo, cima + V3{-0.025, p.lato * 0.008, 0.001}, cima + V3{0.025, p.lato * 0.008, 0.001}, 0.0035, 0.0035, 6);
                    continue;
                }
                asta(giu, su);
                if (p.tipo == Tipo::cabana && s.spad13() && p.nome.find("anteriore") != std::string::npos)        // l'asta in più del XIII: dal longherone davanti scende in avanti sul cofano
                    asta(entra({su.x + 0.36, p.lato * taglio(su.x + 0.36).w * 0.62, taglio(su.x + 0.36).su + 0.02}, {0, 0, -1}), su);
                if (p.tipo == Tipo::cabana && !tondo && !spad() && !sva() && (!s.biposto() || ufag()) && p.nome.find("posteriore") != std::string::npos) {   // la terza asta della N, dal piede di dietro alla testa davanti [F25]
                    const Parte& av = prendi(std::string("montante di cabana anteriore") + (p.lato > 0 ? " sinistro" : " destro"));
                    asta(giu + V3{0.03, 0, 0}, av.cg + av.az * av.semi.z - V3{0.03, 0, 0});
                }
            }
            if (p.tipo == Tipo::gamba) {   // la gamba è una V: i capi alti sul ventre, il vertice sull'asse
                const V3 giu{s.carrello.x, p.lato * s.carrello.semicarreggiata * 0.82, s.carrello.z_asse};
                V3 davanti;
                for (double x : {s.gambe.davanti, s.gambe.dietro}) {
                    const double xs = s.carrello.x + x, yy = p.lato * (s.motore.rotativo ? 0.80 : pomilio() || re8() || bristol() || sva() || dfw() || sia() ? 0.93 : 0.58) * taglio(xs).w;
                    const V3 su = V3{xs, yy, sotto(xs, yy) + 0.020};
                    if (x > 0) davanti = su;
                    const V3 z = unita(su - giu), y = unita(vett(z, {1, 0, 0})), xx = vett(y, z);
                    m.griglia(k, spad() ? Mat::legno : Mat::metallo, 8, 2, [&](double u, double q) { return giu + (su - giu) * q + xx * ((spad() ? 0.056 : 0.030) * std::cos(2 * PI * u)) + y * ((spad() ? 0.017 : 0.014) * std::sin(2 * PI * u)); });
                }
                m.tubo(k, Mat::metallo, davanti, {giu.x + 0.02, -giu.y, giu.z + 0.03}, 0.0032, 0.0032, 4, false);   // la crociera di filo
            }
            if (p.tipo == Tipo::asse) {
                const double L = s.carrello.semicarreggiata;
                m.tubo(k, Mat::metallo, p.cg - V3{0, L + 0.06, 0}, p.cg + V3{0, L + 0.06, 0}, 0.022, 0.022, 8);
                if (s.motore.rotativo) for (double x : {-0.075, 0.075}) m.tubo(k, Mat::metallo, p.cg + V3{x, -L * 0.82, 0.01}, p.cg + V3{x, L * 0.82, 0.01}, 0.013, 0.013, 6);
                else m.griglia(k, Mat::legno, 12, 1, [&](double u, double q) { return p.cg + V3{-0.02 + 0.085 * std::cos(2 * PI * u), L * 0.82 * (2 * q - 1), 0.027 * std::sin(2 * PI * u)}; }, true);   // l'assale carenato di legno
                for (int l : {1, -1})  // gli elastici, avvolti dove la V tiene l'asse
                    m.tubo(k, Mat::gomma, p.cg + V3{0, l * L * 0.79, 0}, p.cg + V3{0, l * L * 0.85, 0}, 0.040, 0.040, 10);
            }
            if (p.tipo == Tipo::ruota) {
                const double r = p.semi.x;
                m.griglia(k, Mat::gomma, 22, 6, [&](double u, double q) {
                    const double g = 2 * PI * u, h = 2 * PI * q, rr = r - 0.045 + 0.045 * std::cos(h);
                    return p.cg + V3{rr * std::cos(g), 0.045 * std::sin(h), rr * std::sin(g)};
                }, true);
                for (int l : {1, -1})
                    m.griglia(k, Mat::disco, 22, 2, [&](double u, double q) {
                        const double g = 2 * PI * u, rr = (r - 0.07) * (1 - q) + 0.001;
                        return p.cg + V3{rr * std::cos(g), l * (0.028 + 0.05 * q), rr * std::sin(g)};
                    }, l > 0);
            }
            if (p.tipo == Tipo::arma && s.biposto()) {
                const Arma* w = nullptr;
                for (const auto& q : a.armi) if (q.parte == k) w = &q;
                const bool revelli = s.fusoliera.stile == "saml" || pomilio() || sia();
                if (w && w->mobile) {  // disegnata a giro e alzo zero: Pittore::aereo la porta dove la tiene l'osservatore. Il cerchio resta
                    const double zr = w->perno.z - 0.100, R = w->raggio, gr = revelli ? 0.013 : 0.022;
                    if (re8() || bristol()) scarff(k, w->perno + V3{R, 0, 0}); else if (dfw()) parabellum(k, w->perno + V3{R, 0, 0}, {1, 0, 0}, {0, 0, 1}); else mitraglia(k, w->perno + V3{R, 0, 0}, {1, 0, 0}, {0, 0, 1}, revelli, true);
                    const int reg = a.id.cerchio >= 0 ? a.id.cerchio : a.id.fus + 1;
                    m.anello(reg, revelli || phonix_c() || re8() || bristol() ? Mat::metallo : Mat::legno, {w->perno.x, 0, zr}, R, ufag() ? 0.030 : gr);
                    for (int g = 0; g < 8; ++g) {
                        const double q = PI * (g + 0.5) / 4, yy = R * std::sin(q), xx = w->perno.x + R * std::cos(q);
                        if (revelli && !pomilio()) m.tubo(a.id.fus + 1, Mat::metallo, {xx, yy, zr}, entra({xx, yy * 0.98, std::min(zr, taglio(xx).su + 0.01)}, {0, -0.25 * (yy > 0 ? 1 : -1), -1}), 0.009, 0.009, 5);
                        else if (!phonix_c()) m.tubo(reg, Mat::metallo, {xx, yy, zr - 0.020}, {xx, yy, zr - 0.050}, 0.020, 0.020, 8);   // i rulli
                    }
                    if (ufag()) for (int g = 0; g < 6; ++g) {       // le staffe che lo tengono al bordo: poche, e fu quello il guaio
                        const double q = PI * (g + 0.5) / 3, yy = R * std::sin(q), xx = w->perno.x + R * std::cos(q);
                        m.tubo(reg, Mat::metallo, {xx, yy, zr}, {xx, 0.80 * yy, std::min(zr - 0.03, taglio(xx).su - 0.02)}, 0.010, 0.010, 6);
                    } else if ((!revelli || pomilio()) && !phonix_c()) m.anello(a.id.fus + 1, Mat::legno, {w->perno.x, 0, zr - 0.060}, R, 0.016);
                } else {
                    const double al = w ? w->alzo : 0;
                    const V3 x{std::cos(al), 0, std::sin(al)}, z{-std::sin(al), 0, std::cos(al)};
                    if (re8()) { vickers_di_fianco(k, p.cg); continue; }
                    if (bristol()) { vickers(k, p.cg, false); continue; }
                    if (dfw()) { spandau_fuori(k, p.cg); continue; }
                    mitraglia(k, p.cg + V3{0.02, 0, -0.06}, x, z, revelli, false, !hiero());
                    if (ufag()) {      // sta sotto il cofano: fuori si vedono il tubo che porta via la vampa e lo sportello dei bossoli
                        const double yg = p.cg.y;
                        m.tubo(k, Mat::arma, p.cg + V3{0.60, 0, 0}, {1.66, yg + 0.02, p.cg.z}, 0.030, 0.034, 10, false), m.tubo(a.trova("cofano"), Mat::arma, {1.62, yg + 0.02, p.cg.z}, {1.90, 0.375, p.cg.z}, 0.040, 0.046, 12, false);
                    }
                    if (w && w->fuori_disco)
                        for (double q : {0.30, -0.24}) for (int l : {1, -1}) m.tubo(k, Mat::metallo, p.cg + x * q + V3{0, 0, -0.05}, V3{p.cg.x + q, l * 0.10, s.superiore.z + 0.03}, 0.010, 0.010, 6);   // il cavalletto sul piano centrale
                }
            } else if (p.tipo == Tipo::arma && aviatik()) {       // accanto ai cilindri, scoperte; il nastro sale da sotto il cofano
                mitraglia(k, p.cg + V3{0.02, 0, -0.06}, {1, 0, 0}, {0, 0, 1}, false, false, false);
                const double l = p.cg.y > 0 ? 1 : -1;
                if (const V3 c = p.cg + V3{-0.345, 0, -0.010}; p.cg.x < 0.9) {      // quella arretrata si guarda da un palmo: piastra posteriore avvitata, sicura d'ottone e la manovella a destra
                    m.scatola(k, Mat::metallo, c, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.006, 0.044, 0.060});
                    m.tubo(k, Mat::metallo, c + V3{-0.012, -0.020, 0.012}, c + V3{-0.012, 0.020, 0.012}, 0.007, 0.007, 6);
                    for (int a_ : {1, -1}) for (int b_ : {1, -1}) m.tubo(k, Mat::metallo, c + V3{0, a_ * 0.034, b_ * 0.048}, c + V3{-0.014, a_ * 0.034, b_ * 0.048}, 0.0055, 0.0055, 6);
                    m.tubo(k, Mat::metallo, c + V3{0.10, -0.045, 0.0}, c + V3{0.10, -0.072, 0.0}, 0.012, 0.012, 8), m.tubo(k, Mat::metallo, c + V3{0.10, -0.068, 0.0}, c + V3{0.035, -0.068, 0.045}, 0.007, 0.006, 6);
                    m.tubo(k, Mat::legno, c + V3{0.035, -0.055, 0.045}, c + V3{0.035, -0.100, 0.045}, 0.011, 0.011, 8);
                }
                for (int j = 0; j < 5; ++j) m.scatola(k, Mat::cuoio, p.cg + V3{-0.10, l * (0.060 + 0.012 * j), -0.030 - 0.030 * j}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.036, 0.010, 0.013});
                for (double x : {-0.26, 0.10}) m.tubo(k, Mat::metallo, p.cg + V3{x, 0, -0.05}, p.cg + V3{x, 0, -0.20}, 0.014, 0.014, 6);
            } else if (p.tipo == Tipo::arma && phonix()) mitraglia(k, p.cg + V3{0.02, 0, -0.06}, {1, 0, 0}, {0, 0, 1}, false, false, false);      // tutta sotto il cofano
            else if (p.tipo == Tipo::arma && spad()) vickers(k, p.cg, !s.spad13());
            else if (p.tipo == Tipo::arma && (camel() || sva())) vickers(k, p.cg, false);
            else if (p.tipo == Tipo::arma && nieuport()) p.cg.z > s.superiore.z ? lewis(k, p.cg) : vickers(k, p.cg, false);
            else if (p.tipo == Tipo::arma && e_tedesca(s.nazione)) spandau_fuori(k, p.cg);
            else if (p.tipo == Tipo::arma) {
                const V3 c = p.cg;
                m.scatola(k, Mat::arma, c - V3{0.28, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.20, 0.045, 0.065});
                m.tubo(k, Mat::arma, c - V3{0.08, 0, 0}, c + V3{0.52, 0, 0}, 0.040, 0.040, 8), m.tubo(k, Mat::arma, c + V3{0.52, 0, 0}, c + V3{0.62, 0, 0}, 0.018, 0.022, 6);
            }
            if (p.tipo == Tipo::corpo) {
                Mat mt = Mat::abito;
                V3 r = p.semi;
                if (p.membro == Membro::testa) mt = Mat::testa;
                if (p.membro == Membro::collo) mt = Mat::sciarpa, r = {0.085, 0.10, 0.06};
                if (p.membro == Membro::mano || p.membro == Membro::piede) mt = Mat::cuoio;
                m.ellissoide(k, mt, p.cg, r * 1.12, p.membro == Membro::testa ? 16 : 10, p.membro == Membro::testa ? 11 : 7);
            }
        }
    }
    void trimotore();              // modello_trimotore.cpp
    void bimotore();               // modello_aeg.cpp
    void gotha();                  // modello_gotha.cpp
    void spinta();                 // modello_sp3.cpp
    void voisin();                 // modello_voisin.cpp
    void scafo();                  // modello_m5.cpp
    void scafo_w18();              // modello_w18.cpp
    void scafo_lohner();           // modello_lohner.cpp
    void tutto() {
        if (s.idro()) return scafo();
        if (s.doppia()) return s.grande() ? trimotore() : s.voisin() ? voisin() : spinta();
        if (s.bimotore()) return s.gotha() ? gotha() : bimotore();
        sagoma(), ala(s.superiore, true), ala(s.inferiore, false), corpo(), motore(), coda(), interni(), resto(), faretti();
        if (spad()) squadre_spad();
        if (phonix()) minuzie_phonix();
        if (phonix_c()) minuzie_phonix_c();
        if (camel()) minuzie_camel();
        if (nieuport()) s.nieuport27() ? minuzie_nieuport27() : minuzie_nieuport();
        if (pomilio()) minuzie_pomilio();
        if (re8()) minuzie_re8();
        if (bristol()) minuzie_bristol();
        if (sva()) minuzie_sva();
        if (dfw()) minuzie_dfw();
        if (sia()) minuzie_sia();
    }
};

}  // namespace kots
