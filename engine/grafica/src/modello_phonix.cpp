// Il Phönix D.I, dove non somiglia a nessun altro: il gran triangolo dei piani di coda che comincia a metà fusoliera, la deriva ad arco basso, il timone tondo
// che scende fin sotto la coda, il poggiatesta a punta, i tubi di volata che escono dai fianchi del muso [misure sul disegno in tre viste e fotografie: dossier 20]

#include "fabbrica.hpp"

namespace kots {

// Il D.II: piani piccoli e stretti, e in punta l'equilibratore passa davanti alla cerniera e si compensa da solo [M, disegno in tre viste e fotografia del 422.10]
void Fabbrica::piani_phonix_due() {
    const auto& c = s.coda;
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore, xp = s.x_punta, fisso = b - 0.065, corno = b - s.corno - 0.065;
    auto spezzata = [](std::initializer_list<std::array<double, 2>> v, double y) {
        const auto* p = v.begin();
        while (p + 2 < v.end() && y > p[1][0]) ++p;
        return misto(p[0][1], p[1][1], std::clamp((y - p[0][0]) / (p[1][0] - p[0][0]), 0.0, 1.0));
    };
    auto davanti = [&](double y) { return xp - spezzata({{0.0, 0.0}, {0.55, 0.115}, {0.95, 0.225}, {1.08, 0.300}, {1.17, 0.400}, {1.25, 0.570}, {1.29, 0.760}, {1.31, 1.000}}, y * 1.31 / fisso); };
    auto cerniera = [&](double y) { return y < corno ? xc + 0.07 * y / corno : xc + 0.07 + 0.25 * std::clamp((y - corno) / (fisso - corno), 0.0, 1.0); };
    for (int l : {1, -1}) {
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 9, 22, [&](double u, double k) {
                const double y = fisso * k, le = davanti(y), te = std::min(le, cerniera(y));
                return V3{misto(le, te, u), l * y, zs + e * 0.027 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.55 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.25 + 1.1 * (le - te))};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 6, 30, [&](double u, double k) {       // lo sbieco verso il timone, il filo che rientra fra le centine, l'angolo smussato
                const double y = 0.040 + (b - 0.040) * k, sbieco = std::clamp((y - 0.040) / 0.20, 0.0, 1.0), g = std::clamp((y - fisso + 0.03) / 0.095, 0.0, 1.0), h = std::clamp((y - fisso) / 0.065, 0.0, 1.0);
                const double qui = cerniera(y) - 0.012 - 0.11 * h * h, dietro = xc - c.corda_equilibratore * (0.05 + 0.95 * sbieco) + 0.085 * g * g + 0.014 * std::abs(std::sin(PI * (y - 0.24) / 0.19));
                return V3{misto(qui, dietro, u), l * y, zs + e * 0.021 * (1 - u) * (1 - 0.7 * h)};
            }, su == (l > 0));
        }
        m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.34, zs - 0.10}, {xc - 0.030, l * 0.34, zs + 0.10}, 0.008, 0.008, 5);
        const double xs = xc + 0.10;
        m.tubo(st, Mat::metallo, {xs - 0.02, l * 0.02, taglio(xs).su - 0.02}, {xs, l * 0.80, zs + 0.02}, 0.011, 0.011, 7);
        m.tubo(st, Mat::metallo, {xs + 0.60, l * 0.10, sotto(xs + 0.60, 0.10) + 0.02}, {xs + 0.16, l * 0.74, zs - 0.02}, 0.012, 0.012, 7);
    }
}

void Fabbrica::coda_phonix() {
    const auto& c = s.coda;
    if (s.phonix_due()) piani_phonix_due();
    const double xc = c.x_stabilizzatore - c.corda_stabilizzatore / 2, b = c.semiapertura, zs = c.z_stabilizzatore, xp = s.x_punta, spalla = xc + 0.17;
    // il bordo d'entrata: diritto dalla punta alla spalla, poi gira in un raggio corto e scende parallelo all'asse
    auto davanti = [&](double y) {
        const double k = y / b, g = std::max(0.0, (k - 0.86) / 0.14);
        return xp - (xp - spalla) * k * 0.94 - (xp - spalla) * 0.06 * k * k - 0.13 * (1 - std::sqrt(std::max(0.0, 1 - g * g)));
    };
    for (int l : {1, -1}) {
        if (s.phonix_due()) break;
        const int st = a.trova(std::string("stabilizzatore") + (l > 0 ? " sinistro" : " destro")), eq = a.trova(std::string("equilibratore") + (l > 0 ? " sinistro" : " destro"));
        for (bool su : {true, false}) {
            const double e = su ? 1 : -1;
            m.griglia(st, Mat::coda, 9, 16, [&](double u, double k) {
                const double le = davanti(b * k), lungo = le - xc;
                return V3{misto(le, xc, u), l * b * k, zs + e * 0.026 * std::sqrt(std::max(0.0, std::sin(PI * std::clamp(u * 0.5 + 0.02, 0.0, 1.0)))) * std::min(1.0, 0.35 + 0.5 * lungo)};
            }, su == (l > 0));
            m.griglia(eq, Mat::coda, 5, 16, [&](double u, double k) {       // verso il timone è tagliato di sbieco, perché giri; in punta è diritto, con gli angoli smussati
                const double y = 0.040 + (b * 0.995 - 0.040) * k, sbieco = std::clamp((y - 0.040) / 0.27, 0.0, 1.0), g = std::max(0.0, (k - 0.93) / 0.07);
                return V3{xc - 0.012 - c.corda_equilibratore * (0.06 + 0.94 * sbieco) * (1 - 0.12 * g * g) * u, l * y, zs + e * 0.020 * (1 - u)};
            }, su == (l > 0));
        }
        m.tubo(eq, Mat::metallo, {xc - 0.030, l * 0.34, zs - 0.11}, {xc - 0.030, l * 0.34, zs + 0.11}, 0.008, 0.008, 5);
        // due puntoni per parte: dal dorso, accanto alla cerniera del timone, e da sotto
        const double xs = xc + 0.10;
        const V3 piano{xs, l * 0.66, zs + 0.02}, sopra{xs - 0.02, l * 0.02, taglio(xs).su - 0.02}, sotto_{xs + 0.72, l * 0.10, sotto(xs + 0.72, 0.10) + 0.02}, piano2{xs + 0.40, l * 0.60, zs - 0.02};
        m.tubo(st, Mat::metallo, sopra, piano, 0.011, 0.011, 7), m.tubo(st, Mat::metallo, sotto_, piano2, 0.012, 0.012, 7);
    }
    const int d = a.trova("deriva"), t = a.trova("timone"), pt = a.trova("pattino di coda");
    const double xt = c.x_deriva - c.corda_deriva / 2, alto = s.z_deriva + c.altezza, piede_t = -0.14;
    for (int l : {1, -1}) {
        m.griglia(d, Mat::coda, 12, 7, [&](double u, double k) {            // un arco d'ellisse, posato sul dorso
            const double x = misto(xt + c.corda_deriva, xt, u), piede = taglio(x).su - 0.02, cima = piede + 0.02 + (alto - piede - 0.02) * std::sqrt(std::max(0.0, 1 - std::pow(1 - u, 2.1)));
            return V3{x, l * (0.006 + 0.020 * std::sin(PI * std::clamp(0.1 + 0.5 * u, 0.0, 1.0))) * (1 - 0.6 * k), misto(piede, cima, k)};
        }, l > 0);
        m.griglia(t, Mat::timone, 7, 24, [&](double u, double k) {          // tondo dietro; fra una centina e l'altra il filo del bordo rientra
            const double z = misto(piede_t, alto, k), q = (z - 0.40) / (z > 0.40 ? alto - 0.40 : 0.40 - piede_t);
            const double dietro = c.corda_timone * std::pow(std::max(0.0, 1 - std::pow(std::abs(q), 2.3)), 0.5) * (1 - 0.075 * std::abs(std::sin(PI * (z - 0.05) / 0.19)));
            return V3{xt - 0.012 - dietro * u, l * 0.020 * (1 - u), z};
        }, l > 0);
        m.tubo(t, Mat::metallo, {xt - 0.040, 0, 0.30}, {xt - 0.040, l * 0.13, 0.30}, 0.011, 0.005, 5);
    }
    const V3 terra{s.x_pattino, 0, s.carrello.z_pattino}, perno{s.x_pattino + 0.52, 0, sotto(s.x_pattino + 0.52, 0) + 0.05}, meta = perno + (terra - perno) * 0.55;
    m.tubo(pt, Mat::legno, perno, meta, 0.026, 0.024, 8), m.tubo(pt, Mat::legno, meta, terra, 0.024, 0.016, 8), m.tubo(pt, Mat::metallo, terra + V3{0.07, 0, 0.040}, terra + V3{-0.05, 0, 0.004}, 0.021, 0.014, 8);
    const double xk = s.x_pattino + 0.34;
    for (int l : {1, -1}) m.tubo(pt, Mat::metallo, meta, entra(V3{xk - 0.02, l * 0.06, sotto(xk, 0.05) - 0.02}, {0, 0, 1}), 0.010, 0.010, 6);
}

// Quello che spunta dal guscio: il poggiatesta, le due prese ovali sul cofano, i tubi di volata
void Fabbrica::minuzie_phonix() {
    const int po = a.trova("abitacolo"), cof = a.trova("cofano");
    const double x0 = s.fusoliera.x_abitacolo - 0.52 - 0.37, lungo = 0.40;
    if (!s.phonix_due()) {             // il D.II non ce l'ha
    m.griglia(po, Mat::fusoliera, 14, 8, [&](double u, double k) {
        const double x = x0 - lungo * k, w = 0.125 * (1 - 0.93 * std::pow(k, 1.2)), h = 0.125 * (1 - std::pow(k, 1.15)), g = PI * u;
        return V3{x, w * std::cos(g), taglio(x).su - 0.03 + (h + 0.03) * std::pow(std::max(0.0, std::sin(g)), 0.6)};
    });
    m.griglia(po, Mat::cuoio, 14, 3, [&](double u, double k) {                // davanti, il cuscino
        const double g = PI * u, q = 0.125 * k;
        return V3{x0 + 0.022 * std::sqrt(std::max(0.0, 1 - k * k)), q * std::cos(g), taglio(x0).su - 0.03 + (k * 0.155) * std::pow(std::max(0.0, std::sin(g)), 0.6)};
    }, true);
    } else {                           // il cannocchiale di mira, scostato a sinistra del parabrezza [fotografia del 122.12, dossier 31]
        const double y = 0.235, z = s.z_vetro() + 0.115, x0_ = s.fusoliera.x_abitacolo + 0.20, x1_ = x0_ + 0.58;
        m.tubo(cof, Mat::arma, {x0_, y, z}, {x1_, y, z}, 0.0165, 0.0165, 20, false);
        for (const auto& [da, a_, r] : {std::array{x0_ - 0.012, x0_ + 0.050, 0.0205}, std::array{x1_ - 0.070, x1_ + 0.010, 0.0215}}) m.tubo(cof, Mat::arma, {da, y, z}, {a_, y, z}, r, r, 20, false);
        m.tubo(cof, Mat::vetro, {x0_ + 0.004, y, z}, {x0_ + 0.006, y, z}, 0.0180, 0.0010, 20, false), m.tubo(cof, Mat::vetro, {x1_ - 0.004, y, z}, {x1_ - 0.002, y, z}, 0.0195, 0.0010, 20, false);
        for (double x : {x0_ + 0.12, x1_ - 0.16}) {                  // due fascette, su un'asta che scende al dorso
            m.tubo(cof, Mat::metallo, {x - 0.011, y, z}, {x + 0.011, y, z}, 0.0195, 0.0195, 20), m.tubo(cof, Mat::metallo, {x, y - 0.004, z - 0.016}, entra(V3{x, y - 0.035, taglio(x).su + 0.02}, {0, 0, -1}), 0.0065, 0.0065, 8);
        }
    }
    for (const auto& w : a.armi) {
        const auto& p = a.parti[static_cast<std::size_t>(w.parte)];
        const double y = p.cg.y, l = y > 0 ? 1 : -1, z = p.cg.z + 0.01;
        m.tubo(cof, Mat::cofano, {1.40, l * (taglio(1.40).w - 0.035), z}, {1.66, l * (taglio(1.52).w - 0.010), z}, 0.046, 0.040, 12, false);      // la canaletta che accompagna la vampa fuori dal cofano
        m.tubo(cof, Mat::arma, {1.42, l * (taglio(1.40).w - 0.035), z}, {1.72, l * (taglio(1.52).w - 0.008), z}, 0.030, 0.034, 10, false);
    }
}

}  // namespace kots
