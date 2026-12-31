#include "fabbrica.hpp"

namespace kots {

void Modello::griglia(int parte, Mat m, int nu, int nv, const std::function<V3(double, double)>& f, bool rovescia, bool sch) {
    const int base = static_cast<int>(v.size());
    for (int j = 0; j <= nv; ++j)
        for (int i = 0; i <= nu; ++i) {
            const double a = static_cast<double>(i) / nu, b = static_cast<double>(j) / nv, h = 1e-3;
            const V3 du = f(std::min(1.0, a + h), b) - f(std::max(0.0, a - h), b), dv = f(a, std::min(1.0, b + h)) - f(a, std::max(0.0, b - h));
            V3 n = vett(du, dv);
            if (norma(n) < 1e-12) {
                const double a2 = std::clamp(a, 0.02, 0.98), b2 = std::clamp(b, 0.02, 0.98);
                n = vett(f(a2 + h, b2) - f(a2 - h, b2), f(a2, b2 + h) - f(a2, b2 - h));
            }
            v.push_back({f(a, b), unita(n) * (rovescia ? -1.0 : 1.0)});
        }
    for (int j = 0; j < nv; ++j)
        for (int i = 0; i < nu; ++i) {
            const int a = base + j * (nu + 1) + i, b = a + 1, c = a + nu + 1, d = c + 1;
            t.push_back({{a, b, d}, static_cast<std::int16_t>(parte), m, sch}), t.push_back({{a, d, c}, static_cast<std::int16_t>(parte), m, sch});
        }
}
void Modello::tubo(int parte, Mat m, V3 a, V3 b, double ra, double rb, int n, bool tappi) {
    const V3 z = unita(b - a), x = unita(std::abs(z.x) > 0.9 ? vett(z, {0, 0, 1}) : vett(z, {1, 0, 0})), y = vett(z, x);
    auto giro = [&](double u) { return x * std::cos(2 * PI * u) + y * std::sin(2 * PI * u); };
    griglia(parte, m, n, 1, [&](double u, double w) { return a + (b - a) * w + giro(u) * misto(ra, rb, w); });
    if (tappi) {
        griglia(parte, m, n, 1, [&](double u, double w) { return b + giro(u) * (rb * (1 - w) + 1e-4); });
        griglia(parte, m, n, 1, [&](double u, double w) { return a + giro(u) * (ra * w + 1e-4); });
    }
}
void Modello::scatola(int parte, Mat m, V3 c, V3 ax, V3 ay, V3 az, V3 s, bool sch) {
    const V3 e[3]{ax * s.x, ay * s.y, az * s.z};
    for (int k = 0; k < 3; ++k)
        for (int g : {1, -1}) {
            const V3 n = e[k] * g, u = e[(k + 1) % 3], w = e[(k + 2) % 3] * g;
            griglia(parte, m, 1, 1, [&](double a, double b) { return c + n + u * (2 * a - 1) + w * (2 * b - 1); }, false, sch);
        }
}
void Modello::ellissoide(int parte, Mat m, V3 c, V3 s, int nu, int nv) {
    griglia(parte, m, nu, nv, [&](double u, double w) {
        const double a = 2 * PI * u, b = PI * (w - 0.5);
        return c + V3{s.x * std::cos(b) * std::cos(a), s.y * std::cos(b) * std::sin(a), s.z * std::sin(b)};
    });
}

void Modello::anello(int parte, Mat m, V3 c, double raggio, double grosso, int n) {
    griglia(parte, m, n, 7, [&](double u, double w) {
        const double a = 2 * PI * u, b = 2 * PI * w, r = raggio + grosso * std::cos(b);
        return c + V3{r * std::cos(a), r * std::sin(a), grosso * std::sin(b)};
    }, true);
}

double apertura(const Scheda& s, double x, double y) {
    const auto& f = s.fusoliera;
    if (s.gotha()) {                   // il tondo di prua; una L, col posto di chi pilota a sinistra e il passaggio a destra; a poppa un D, tondo dietro [M]
        auto cassa = [&](double xa, double xb, double ya, double yb, double n) { return std::pow(std::pow(std::abs(x - 0.5 * (xa + xb)) / (0.5 * (xa - xb)), n) + std::pow(std::abs(y - 0.5 * (ya + yb)) / (0.5 * (ya - yb)), n), 1 / n); };
        return std::min({std::hypot(x - 2.48, y) / 0.425, cassa(1.35, 0.52, 0.44, -0.445, 12), cassa(2.00, 0.60, -0.12, -0.445, 12), x > -1.05 ? cassa(-0.73, -1.37, 0.40, -0.40, 10) : std::hypot((x + 1.05) / 0.41, y / 0.40)});
    }
    if (s.bimotore()) {                // il tondo di prua, la vasca dei due sedili, e dietro un posto lungo e squadrato [M]
        auto vasca = [&](double xa, double xb, double w, double n) { return std::pow(std::pow(std::abs(x - 0.5 * (xa + xb)) / (0.5 * (xa - xb)), n) + std::pow(std::abs(y) / w, n), 1 / n); };
        return std::min({std::hypot(x - 1.61, y) / 0.385, vasca(0.50, -0.38, 0.585, 3.6), vasca(-0.93, -2.06, 0.475, 3.6)});
    }
    if (s.grande()) {                  // i due piloti fianco a fianco in una vasca sola, e il posto tondo di prua
        const double piloti = std::pow(std::pow(std::abs(x - f.x_abitacolo + 0.50) / 0.50, 5) + std::pow(std::abs(y) / 0.455, 5), 0.2), prua = std::hypot((x - f.x_osservatore - 0.03) / 0.37, y / 0.37);
        const double motore = std::pow(std::pow(std::abs(x + 1.52) / 0.545, 6) + std::pow(std::abs(y) / (0.80 * misto(0.24, 0.47, std::clamp((x + 2.10) / 1.15, 0.0, 1.0))), 6), 1 / 6.0);      // il vano del motore di mezzo è senza coperchio
        return std::min({piloti, prua, motore});
    }
    const double xp = f.x_abitacolo - 0.52;
    if (f.stile == "scafo_w18") return std::pow(std::pow(std::abs(x - 0.90) / 0.26, 4) + std::pow(std::abs(y) / 0.285, 4), 0.25);         // corta, fra il parabrezza e l'ala bassa [M]
    if (s.affiancati()) return std::pow(std::pow(std::abs(x - 0.76) / 0.36, 5) + std::pow(std::abs(y) / 0.475, 5), 0.2);                    // una vasca sola per due, larga quanto lo scafo [M, F]
    if (s.idro()) return std::pow(std::pow(std::abs(x - 0.60) / 0.41, 2.86) + std::pow(std::abs(y) / 0.285, 2.86), 1 / 2.86);      // un ovale lungo fra il parabrezza e la prima ordinata sotto il motore [M]
    if (s.voisin()) return std::pow(std::pow(std::abs(x - 1.17) / 0.67, 4.44) + std::pow(std::abs(y) / 0.355, 4.44), 1 / 4.44);      // una vasca sola per due uomini, larga quanto la navicella [M]
    if (f.stile == "sp3") {            // davanti un ovale largo quanto la navicella; dietro la celluloide il posto del pilota, e sul motore non c'è coperchio [M]
        const double prua = std::hypot((x - 2.10) / 0.42, y / 0.355), chi_pilota = std::pow(std::pow(std::abs(x - 0.84) / 0.30, 3.0) + std::pow(std::abs(y) / 0.33, 3.0), 1 / 3.0);
        return std::min({prua, chi_pilota, std::pow(std::pow(std::abs(x + 0.73) / 0.66, 8) + std::pow(std::abs(y) / 0.20, 8), 1 / 8.0)});
    }
    if (f.stile == "spad") return std::sqrt(std::pow((x - xp + 0.02) / 0.44, 2) + std::pow(y / 0.265, 2));
    if (f.stile == "phonix") { const double q = (x - xp) / 0.35; return std::pow(std::pow(std::abs(q), 2.6) + std::pow(std::abs(y) / (0.285 - 0.03 * q), 2.6), 1 / 2.6); }      // quasi un trapezio, più largo dietro [M]
    if (f.stile == "phonix_c") {       // il pilota in un'apertura corta e squadrata; dietro, il tondo del cerchio [M]
        const double q = (x - xp) / 0.265, a = std::pow(std::pow(std::abs(q), 3.0) + std::pow(std::abs(y) / 0.325, 3.0), 1 / 3.0);
        return std::min(a, std::hypot((x - f.x_osservatore) / 0.405, y / 0.350));
    }
    if (f.stile == "re8") {            // il pilota sotto l'ala, in un'ellisse; dietro, il tondo dell'anello [M]
        const double q = (x - xp - 0.02) / 0.29;
        return std::min(std::pow(std::pow(std::abs(q), 2.4) + std::pow(std::abs(y) / 0.255, 2.4), 1 / 2.4), std::hypot((x - f.x_osservatore) / 0.36, y / 0.325));
    }
    if (f.stile == "bristol") {        // due aperture quasi attaccate: il pilota in un'ellisse sotto l'intaglio dell'ala, dietro il tondo dell'anello [M]
        const double q = (x - xp) / 0.27;
        return std::min(std::pow(std::pow(std::abs(q), 2.4) + std::pow(std::abs(y) / 0.27, 2.4), 1 / 2.4), std::hypot((x - f.x_osservatore) / 0.36, y / 0.345));
    }
    if (f.stile == "pomilio") {        // il pilota in una D, diritta davanti contro il parabrezza; dietro il tondo del cerchio [M]
        const double q = (x - xp + 0.03) / 0.25, d = q > 0 ? 5.0 : 2.2, a = std::pow(std::pow(std::abs(q), d) + std::pow(std::abs(y) / 0.31, d), 1 / d);
        return std::min(a, std::hypot((x - f.x_osservatore) / 0.37, y / 0.345));
    }
    if (f.stile == "sia") {            // il pilota in un tondo sotto l'ala; dietro una goccia lunga, larga davanti e stretta verso il supporto dell'arma [M]
        const double a = std::pow(std::pow(std::abs(x + 0.34) / 0.29, 2.4) + std::pow(std::abs(y) / 0.265, 2.4), 1 / 2.4), q = (x + 1.42) / 0.63;
        return std::min(a, std::pow(std::pow(std::abs(q), 2.6) + std::pow(std::abs(y) / misto(0.17, 0.285, liscio(-1.0, 0.1, q)), 2.6), 1 / 2.6));
    }
    if (f.stile == "dfw") {            // un ovale per il pilota sotto l'ala, e dietro il tondo del cerchio [S]
        const double a = std::hypot((x - xp) / 0.42, y / 0.29), b = std::hypot(x - f.x_osservatore, y) / 0.40;
        return std::min(a, b);
    }
    if (f.stile == "sva") {            // stretta davanti, contro il parabrezza, e larga alle spalle: una pera [fotografia]
        const double q = (x - xp - 0.03) / 0.30, w = misto(0.265, 0.175, liscio(-0.35, 1.0, q));
        return std::pow(std::pow(std::abs(q), 2.6) + std::pow(std::abs(y) / w, 2.6), 1 / 2.6);
    }
    if (f.stile == "camel") { const double q = (x - xp) / 0.275; return std::pow(std::pow(std::abs(q), 2.5) + std::pow(std::abs(y) / 0.235, 2.5), 1 / 2.5); }      // piccolo, incastrato fra le culatte e il serbatoio [M]
    if (s.nieuport27()) { const double q = (x - xp + 0.02) / 0.275; return std::pow(std::pow(std::abs(q), 2.3) + std::pow(std::abs(y) / 0.255, 2.3), 1 / 2.3); }      // più corta e più tonda [M]
    if (f.stile == "nieuport") { const double q = (x - xp) / 0.33; return std::pow(std::pow(std::abs(q), 2.4) + std::pow(std::abs(y) / 0.255, 2.4), 1 / 2.4); }      // tondeggiante, sotto l'intaglio dell'ala [M]
    if (!s.biposto()) return std::sqrt(std::pow((x - xp) / 0.45, 2) + std::pow(y / 0.27, 2));
    const double davanti = xp + 0.44, dietro = f.x_osservatore - 0.46;
    if (f.stile == "brandenburg") {    // un'apertura sola per i due uomini [F45]
        const double q = x > davanti - 0.30 ? (x - davanti + 0.30) / 0.30 : x < dietro + 0.34 ? (dietro + 0.34 - x) / 0.34 : 0.0;
        return std::hypot(q, y / (0.38 - 0.06 * liscio(f.x_osservatore + 0.35, f.x_osservatore + 0.95, x)));      // dietro è larga quasi quanto la fusoliera: chi sta all'arma ci gira dentro
    }
    const double a = std::hypot((x - xp) / 0.44, y / 0.29), b = std::hypot((x - f.x_osservatore) / 0.45, y / (f.stile == "ufag" ? 0.335 : 0.38));
    return std::min(a, b);
}
bool vicino_apertura(const Scheda& s, double x0, double x1) {
    const auto& f = s.fusoliera;
    if (s.gotha()) return (x0 < 2.95 && x1 > 0.47) || (x0 < -0.68 && x1 > -1.50);
    if (s.bimotore()) return (x0 < 2.02 && x1 > 1.20) || (x0 < 0.55 && x1 > -0.43) || (x0 < -0.88 && x1 > -2.11);
    if (s.grande()) return (x0 < f.x_osservatore + 0.42 && x1 > f.x_abitacolo - 1.02) || (x0 < -0.96 && x1 > -2.09);
    const double xp = f.x_abitacolo - 0.52;
    if (f.stile == "scafo_w18") return x0 < 1.18 && x1 > 0.62;
    if (s.affiancati()) return x0 < 1.14 && x1 > 0.38;
    if (s.idro()) return x0 < 1.03 && x1 > 0.17;
    if (s.voisin()) return x0 < 1.86 && x1 > 0.48;
    if (f.stile == "sp3") return (x0 < 2.53 && x1 > 1.67) || (x0 < 1.15 && x1 > 0.53) || (x0 < -0.06 && x1 > -1.40);
    if (!s.biposto()) return x0 < xp + 0.45 && x1 > xp - 0.45;
    return x0 < xp + 0.46 && x1 > f.x_osservatore - 0.48;
}

Pianta pianta(const SchedaAla& a, double y) {
    Pianta p;
    if (a.trapezia) {                  // tagliata di sbieco: il bordo d'entrata finisce un pezzo prima, e l'angolo dietro è appena smussato [dal trittico]
        const double taglio = 0.327 * a.corda, s = std::clamp((y - a.semiapertura + taglio) / taglio, 0.0, 1.0), u = std::clamp((y - a.semiapertura + 0.20) / 0.20, 0.0, 1.0);
        p.avanti = 0.68 * s * (0.86 + 0.14 * s), p.dietro = 0.13 * (1 - std::sqrt(std::max(0.0, 1 - u * u))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(s, 9)));
        if (a.alettoni && a.allarga_alettone > 0) p.dietro -= a.allarga_alettone / a.corda * std::clamp((y - a.inizio_alettone) / (a.semiapertura - taglio - a.inizio_alettone), 0.0, 1.0);
    } else if (a.aeg) {                // l'AEG: davanti l'angolo gira largo e dietro è quasi vivo; sopra, oltre la punta, sporge il corno dell'alettone, sulla metà di dietro della corda [M]
        const double b = a.semiapertura - (a.alettoni ? 0.48 : 0.0), u = std::clamp((y - b + 0.95) / 0.95, 0.0, 1.0), h = std::clamp((y - b + 0.30) / 0.30, 0.0, 1.0);
        if (a.alettoni && y > b) {
            const double k = std::clamp((y - b) / 0.48, 0.0, 1.0), g = std::sqrt(std::max(0.0, 1 - std::pow(k, 2.6)));
            p.avanti = 0.80 - 0.19 * g, p.dietro = 0.16 * (1 - g), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(k, 8))) * 0.75;
        } else p.avanti = 0.60 * (1 - std::sqrt(std::max(0.0, 1 - std::pow(u, 2.4)))), p.dietro = a.alettoni ? 0.0 : 0.16 * (1 - std::sqrt(std::max(0.0, 1 - h * h))), p.chiude = std::sqrt(std::max(0.0, 1 - 0.75 * std::pow(u, 8)));
        const double rastrema = 0.075 * std::clamp((y - 2.4) / (b - 2.4), 0.0, 1.0) - 0.040;      // 2,37 in mezzo, 2,06 in fuori
        p.dietro += std::max(-0.040, rastrema);
    } else if (a.gotha) {              // il Gotha: l'angolo davanti ha mezzo metro scarso di raggio, l'estremità è dritta; di sopra il compenso dell'alettone sporge come una tavola coi canti tondi. In mezzo il bordo d'uscita è tagliato, che ci girino le eliche [M]
        const double b = a.semiapertura - a.sporge;
        if (a.sporge > 0 && y > b) {
            const double k = std::clamp((y - b) / a.sporge, 0.0, 1.0), g = 1 - std::sqrt(std::max(0.0, 1 - std::pow(k, 5)));
            p.avanti = 0.455 + 0.12 * g, p.dietro = -0.045 + 0.14 * g, p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(k, 9))) * 0.75;
        } else {
            const double u = std::clamp((y - b + 0.42) / 0.42, 0.0, 1.0), h = a.sporge > 0 ? 0.0 : std::clamp((y - b + 0.22) / 0.22, 0.0, 1.0);
            p.avanti = 0.19 * (1 - std::sqrt(std::max(0.0, 1 - u * u))), p.dietro = 0.10 * (1 - std::sqrt(std::max(0.0, 1 - h * h))) - 0.045 * liscio(a.inizio_alettone, b, y), p.chiude = std::sqrt(std::max(0.0, 1 - 0.75 * std::pow(u, 8)));
        }
        if (y < a.svaso) p.scavo = a.fondo_svaso, p.dietro += p.scavo;
    } else if (a.raccordata) {         // lo SPAD XIII dei primi: davanti il giro comincia a mezzo metro dalla punta, dietro un po' prima; l'alettone si allarga verso l'estremità [dal trittico, A19]
        const double u = std::clamp((y - a.semiapertura + 0.50) / 0.50, 0.0, 1.0), s = std::clamp((y - a.semiapertura + 0.66) / 0.66, 0.0, 1.0);
        p.avanti = 0.46 * (1 - std::sqrt(std::max(0.0, 1 - std::pow(u, 2.2)))), p.dietro = 0.42 * (1 - std::sqrt(std::max(0.0, 1 - std::pow(s, 2.4)))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(u, 8)));
        if (a.alettoni) p.dietro -= 0.050 * std::clamp((y - a.inizio_alettone) / (a.semiapertura - 0.5 - a.inizio_alettone), 0.0, 1.0);
        if (y < a.svaso) p.scavo = a.fondo_svaso * std::pow(1 - std::pow(y / a.svaso, 2.6), 0.75), p.dietro += p.scavo;
    } else if (a.squadrata) {          // lo SPAD: pianta rettangolare, gli angoli smussati, di più quello dietro [fotografie]; al centro lo scavo per il pilota
        const double u = std::clamp((y - a.semiapertura + 0.17) / 0.17, 0.0, 1.0), s = std::clamp((y - a.semiapertura + a.giro_dietro) / a.giro_dietro, 0.0, 1.0);
        p.avanti = 0.12 * (1 - std::sqrt(std::max(0.0, 1 - u * u))), p.dietro = (a.giro_dietro > 0.5 ? 0.33 : 0.27) * (1 - std::sqrt(std::max(0.0, 1 - std::pow(s, 2.3)))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(u, 6)));
        if (y < a.svaso) p.scavo = a.fondo_svaso * (1 - std::pow(y / a.svaso, 2.4)), p.dietro += p.scavo;
    } else if (a.diritta) {            // l'UFAG: bordo d'entrata diritto fin quasi in cima, estremità che piega indietro, e il bordo d'uscita scavato al centro [dal trittico]
        const double u = std::clamp((y - a.semiapertura + 0.28) / 0.28, 0.0, 1.0), s = std::clamp((y - a.semiapertura + 0.62) / 0.62, 0.0, 1.0);
        p.avanti = 0.15 * (1 - std::sqrt(std::max(0.0, 1 - u * u))), p.dietro = 0.40 * (1 - std::sqrt(std::max(0.0, 1 - std::pow(s, 2.2)))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(s, 10)));
        if (y < a.svaso) p.scavo = 0.36 * (1 - std::pow(y / a.svaso, 2.0)), p.dietro += p.scavo;      // frazioni di corda: 58 cm sulla mezzeria
    } else if (a.ellittica) {          // il Phönix: un quarto d'ellisse che comincia a un metro dalla punta, e la punta sta a due terzi della corda; dietro, davanti al pilota, un taglio diritto coi canti tondi [dal trittico]
        const double inizio = a.semiapertura - 0.64 * a.corda, s = std::clamp((y - inizio) / (a.semiapertura - inizio), 0.0, 1.0), k = 1 - std::sqrt(std::max(0.0, 1 - s * s)), h = std::max(0.0, (s - 0.30) / 0.70);
        p.avanti = 0.64 * k, p.dietro = 0.32 * (1 - std::sqrt(std::max(0.0, 1 - h * h))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(s, 9)));
        if (y < a.svaso) p.scavo = a.fondo_svaso * std::sqrt(std::max(0.0, 1 - std::pow(y / a.svaso, 7))), p.dietro += p.scavo;
    } else if (a.rastremata) {         // l'R.E.8: l'angolo davanti è tondo, poi il bordo scappa in fuori quasi diritto fino a un angolo tondo dietro; gli incavi hanno i fianchi di sbieco [M]
        const double u = std::clamp((y - a.semiapertura + 0.36) / 0.12, 0.0, 1.0), h = std::clamp((y - a.semiapertura + 0.24) / 0.24, 0.0, 1.0), g = std::max(0.0, (h - 0.45) / 0.55);
        p.avanti = 0.10 * (1 - std::sqrt(std::max(0.0, 1 - u * u))) + 0.76 * h, p.dietro = 0.10 * (1 - std::sqrt(std::max(0.0, 1 - g * g))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.5 * u, h), 6)));
        if (y < a.svaso) p.scavo = a.fondo_svaso * std::min(1.0, (a.svaso - y) / (0.35 * a.svaso)), p.dietro += p.scavo;
    } else if (a.festonata) {          // il Pomilio: bordo d'entrata diritto, un angolo tondo, poi l'estremità scappa indietro e in fuori; dietro il bordo si allarga dai tre metri in poi [M]
        const double u = std::clamp((y - a.semiapertura + 0.48) / 0.24, 0.0, 1.0), h = std::clamp((y - a.semiapertura + 0.24) / 0.24, 0.0, 1.0);
        p.avanti = 0.14 * (1 - std::sqrt(std::max(0.0, 1 - u * u))) + 0.80 * h, p.dietro = -0.150 * liscio(2.9, 5.1, y) + 0.07 * liscio(5.3, a.semiapertura, y), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.5 * u, h), 6)));
        if (y < a.svaso) p.scavo = a.fondo_svaso * std::sqrt(std::max(0.0, 1 - std::pow(y / a.svaso, 2.4))), p.dietro += p.scavo;
    } else if (a.sva) {                // lo SVA: l'angolo davanti è tondo, poi l'estremità scappa in fuori e indietro; sull'ala alta il bordo d'uscita si allarga con gli alettoni [M]
        const double u = std::clamp((y - a.semiapertura + 0.62) / 0.22, 0.0, 1.0), h = std::clamp((y - a.semiapertura + 0.40) / 0.40, 0.0, 1.0), g = std::max(0.0, (h - 0.55) / 0.45);
        p.avanti = 0.10 * (1 - std::sqrt(std::max(0.0, 1 - u * u))) + 0.80 * std::pow(h, 1.05), p.dietro = 0.09 * (1 - std::sqrt(std::max(0.0, 1 - g * g))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(std::max(0.5 * u, h), 6)));
        if (a.alettoni) p.dietro -= 0.170 * liscio(a.inizio_alettone - 0.05, a.semiapertura - 0.15, y);
        if (y < a.svaso) p.scavo = a.fondo_svaso * std::sqrt(std::max(0.0, 1 - std::pow(y / a.svaso, 2.4))), p.dietro += p.scavo;
    } else if (a.angoli_tondi > 0) {   // diritta fino in cima, gli angoli tondi; l'alettone si allarga verso l'estremità, e al centro uno scavo tondo per guardare in su
        const double r = a.angoli_tondi, u = std::clamp((y - a.semiapertura + r) / r, 0.0, 1.0), k = 1 - std::sqrt(std::max(0.0, 1 - u * u));
        p.avanti = 0.92 * r / a.corda * k, p.dietro = 1.25 * r / a.corda * k, p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(u, 6)));
        if (a.alettoni) p.dietro -= a.allarga_alettone / a.corda * std::clamp((y - a.inizio_alettone) / (a.semiapertura - r - a.inizio_alettone), 0.0, 1.0);
        if (y < a.svaso) p.scavo = a.fondo_svaso * std::sqrt(std::max(0.0, 1 - std::pow(y / a.svaso, 2.4))), p.dietro += p.scavo;
    } else if (a.sbieca) {             // il Camel: l'angolo davanti è tondo, poi l'estremità va indietro e in fuori quasi diritta; la punta sta vicino al bordo d'uscita [fotografie]
        const double s = std::clamp((y - a.semiapertura + 0.46) / 0.46, 0.0, 1.0), h = std::max(0.0, (s - 0.45) / 0.55);
        p.avanti = 0.66 * std::pow(s, 2.1), p.dietro = 0.20 * (1 - std::sqrt(std::max(0.0, 1 - h * h))), p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(s, 9)));
        if (y < a.svaso) p.scavo = a.fondo_svaso * std::sqrt(std::max(0.0, 1 - std::pow(y / a.svaso, 6))), p.dietro += p.scavo;
    } else if (const double inizio = a.semiapertura - 0.62 * a.corda; y > inizio) {   // estremità arrotondata: anche lo spessore va a zero, sul bordo di legno curvato
        const double s = std::min(1.0, (y - inizio) / (a.semiapertura - inizio)), k = 1 - std::sqrt(std::max(0.0, 1 - s * s));
        p.avanti = 0.42 * k, p.dietro = 0.34 * k, p.chiude = std::sqrt(std::max(0.0, 1 - std::pow(s, 8)));
    }
    p.festone = (a.angoli_tondi > 0 ? 0.030 : a.festonata ? 0.024 + 0.030 * liscio(2.9, 5.1, y) : a.sva ? 0.022 : 0.016) / a.corda * std::abs(std::sin(PI * y / a.centina()));   // il filo del bordo d'uscita tira fra una centina e l'altra
    return p;
}

V3 punto_ala(const SchedaAla& a, double y, int lato, double c, bool sopra) {
    const auto [avanti, dietro, festone, chiude, scavo] = pianta(a, y);
    // dove il bordo d'uscita è scavato la centina è la stessa, tagliata prima e affilata in fondo: la curva dell'ala non si abbassa
    const double lungo = 1 - avanti - dietro - festone, x = avanti + c * lungo, l = 1 - avanti - dietro + scavo, q = c * lungo / (lungo + scavo);
    const double cam = 0.058 * (q < 0.35 ? 1 - std::pow(1 - q / 0.35, 2) : 1 - std::pow((q - 0.35) / 0.65, 2)) * l;
    const double filo = misto(1.0, std::sqrt(std::clamp((1 - c) / 0.16, 0.0, 1.0)), std::min(1.0, scavo / 0.03));
    const double sp = 5 * 0.058 * (0.2969 * std::sqrt(q) - 0.126 * q - 0.3516 * q * q + 0.2843 * q * q * q - 0.1015 * q * q * q * q) * l * chiude * filo;
    const double z = (cam + (sopra ? sp : -sp)) * a.corda, i = a.incidenza * GRADI, X = (0.35 - x) * a.corda;
    return {a.x_attacco - a.indietro(y) - 0.35 * a.corda + X * std::cos(i) - z * std::sin(i), lato * y, a.z + (y - a.semicentro) * std::tan(a.diedro * GRADI) + X * std::sin(i) + z * std::cos(i) - 0.03 * a.corda};
}

Modello Modello::costruisci(const Velivolo& a) {
    Fabbrica f{a, a.scheda(), {}, {}};
    f.tutto();
    return std::move(f.m);
}

}  // namespace kots
