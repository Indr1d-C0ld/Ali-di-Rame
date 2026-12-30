#include "nucleo/materia.hpp"

#include <array>

namespace kots {

namespace {
constexpr std::size_t N = static_cast<std::size_t>(Materia::QUANTE);
constexpr std::array<Sostanza, N> SOSTANZE{{
    {"tela verniciata", 700, 9.0e6, 0.6, false, false},     // [S]: spesse mezzo millimetro, quasi non si sentono
    {"abete", 450, 34.2e6, 0.20, false, true},              // [C] da F13: 58 pollici lungo vena
    {"frassino", 700, 51.9e6, 0.20, false, true},           // [C] da F13, come la quercia: 38 pollici
    {"compensato di betulla", 680, 58.0e6, 0.25, false, true},   // [S]
    {"alluminio", 2700, 0.95e9, 0.9, true, false},          // [S]: getto e lamiera, durezza circa 0,4 del ferro dolce
    {"acciaio", 7850, 2.28e9, 1.0, true, false},            // [C] da F13, ferro dolce
    {"corazza", 7850, 4.54e9, 1.0, true, false},            // [C] da F13
    {"ghisa", 7200, 2.10e9, 1.0, true, false},              // [S]
    {"ottone", 8400, 1.35e9, 1.0, true, false},             // [S]
    {"gomma", 1100, 12.0e6, 0.4, false, false},
    {"cuoio", 900, 18.0e6, 0.4, false, false},
    {"celluloide", 1350, 40.0e6, 0.5, false, false},
    {"carne", 1050, 1.2e6, 0.20, false, false},
    {"osso", 1850, 95.0e6, 0.5, false, false},
    {"benzina", 720, 0.0, 0.20, false, false},
    {"olio", 950, 0.4e6, 0.30, false, false},
    {"acqua", 1000, 0.0, 0.20, false, false},
    {"terra", 1500, 22.9e6, 0.20, false, false},            // [C] da F13
    {"acciaio al cromo-nichel", 7850, 9.5e9, 1.0, true, false},     // [C] sei millimetri tengono la palla di fucile a cento metri, non quella col nucleo d'acciaio: dossier 55, §2
}};

struct Freno { double a, k; };     // v² + a, e quanto cala per metro
Freno freno(const Palla& q, Materia m) {
    const Sostanza& s = sostanza(m);
    double sigma = s.sigma, cd = s.cd;
    if (s.metallo && q.tipo == Munizione::perforante) sigma *= 0.50, cd *= 0.65;   // nucleo d'acciaio: 10 mm di corazza a 100 iarde [F15]
    if (s.metallo && q.tipo == Munizione::palletta) sigma *= 1.35;                 // piombo nudo
    if (!q.lunga()) cd = std::max(cd, 0.55);                                       // tonda, o informe
    else cd = misto(cd, std::max(cd, 1.0), q.ribalta);
    const double r = 0.5 * s.rho * cd;
    return {sigma / r, 2 * r * q.fronte() / q.massa};
}
}  // namespace

const Sostanza& sostanza(Materia m) { return SOSTANZE[static_cast<std::size_t>(m)]; }

double Palla::fronte() const {
    const double d = calibro * schiaccia, a = PI / 4 * d * d;
    return lunga() ? a * (1 + 3.1 * ribalta) : a;   // di traverso: quattro calibri di lunghezza
}

double arde_ancora(Munizione m, double eta) {
    if (m == Munizione::incendiaria) return 1 - liscio(0.32, 0.78, eta);
    if (m == Munizione::tracciante) return 1 - liscio(0.9, 1.6, eta);
    return m == Munizione::esplosiva ? 1.0 : 0.0;
}

double penetra(const Palla& q, Materia m) {
    const Freno f = freno(q, m);
    if (f.a <= 0) return 1e3;
    return std::log(1 + q.v * q.v / f.a) / f.k;
}

Passaggio attraversa(Palla& q, Materia m, double s, V3 n, Casuale& c) {
    Passaggio r;
    const Sostanza& w = sostanza(m);
    const double E0 = q.energia();
    double cs = std::abs(punto(q.dir, n));
    if (E0 <= 0 || s <= 0) return r;
    cs = std::max(cs, 0.10);
    const double via = s / cs;
    // di striscio su un metallo: conta la velocità normale. Se quella non passa e l'angolo è radente, rimbalza
    if (w.metallo && cs < 0.62) {
        Palla d = q;
        d.v = q.v * cs;
        const double regge = penetra(d, m), radente = liscio(0.62, 0.20, cs);
        if (c.uniforme() < radente * liscio(0.25, 1.0, s / std::max(1e-6, regge))) {
            const V3 nn = punto(q.dir, n) < 0 ? n : -n;
            const double tiene = c.uniforme(0.55, 0.85) * (1 - 0.45 * cs);
            q.dir = unita(q.dir - nn * (punto(q.dir, nn) * c.uniforme(1.15, 1.7)) + V3{c.uniforme(-0.12, 0.12), c.uniforme(-0.12, 0.12), c.uniforme(-0.12, 0.12)});
            q.v *= tiene, q.ribalta = std::max(q.ribalta, q.lunga() ? c.uniforme(0.5, 1.0) : 0.0);
            q.schiaccia = std::min(1.8, q.schiaccia + (q.tipo == Munizione::perforante ? 0.02 : 0.25));
            r.sorte = Sorte::rimbalza, r.ceduta = E0 - q.energia(), r.grado = std::min(0.9, 0.35 * regge / s);
            return r;
        }
    }
    const Freno f = freno(q, m);
    const double v2 = (q.v * q.v + f.a) * std::exp(-f.k * via) - f.a;
    if (v2 <= 25) {
        r.sorte = Sorte::conficca, r.profonda = penetra(q, m), r.grado = std::min(1.0, r.profonda / via), r.ceduta = E0;
        q.p += q.dir * r.profonda, q.v = 0;
        return r;
    }
    q.v = std::sqrt(v2), r.profonda = via, r.ceduta = E0 - q.energia();
    const double perso = r.ceduta / E0;
    // la pallottola lunga vola di punta solo perché gira su sé stessa: ogni urto la sbanda, e nella carne si ribalta da sola (la Mk VII ha la punta leggera apposta [F16])
    if (q.lunga()) {
        const double molle = m == Materia::carne || m == Materia::acqua || m == Materia::benzina || m == Materia::olio ? q.sbanda * via / 0.24 : 0.0;
        q.ribalta = std::min(1.0, q.ribalta + c.uniforme(0.2, 1.0) * (molle + 1.5 * perso + (w.metallo ? 0.10 : 0.012)) * (q.tipo == Munizione::perforante ? 0.8 : 1.0));
    }
    if (w.metallo && q.tipo != Munizione::perforante) q.schiaccia = std::min(1.9, q.schiaccia + 0.7 * perso + 0.02);
    if (perso > 0.004) {
        const double g = 0.30 * std::min(1.0, 2 * perso) * (0.3 + q.ribalta);
        q.dir = unita(q.dir + V3{c.uniforme(-g, g), c.uniforme(-g, g), c.uniforme(-g, g)});
    }
    return r;
}

double innesca(const Palla& q, bool metallo, double vapore, double umido, double t) {
    double b = 0;
    switch (q.tipo) {              // [S]: le fonti dicono che cosa accende, non quante volte su cento
        case Munizione::ordinaria: b = metallo ? 0.008 : 0.003; break;
        case Munizione::perforante: b = metallo ? 0.018 : 0.004; break;       // scintille sul ferro
        case Munizione::tracciante: b = 0.008 + 0.092 * q.arde; break;
        case Munizione::incendiaria: b = 0.012 + 0.42 * q.arde; break;
        case Munizione::esplosiva: b = 0.26; break;
        case Munizione::palletta: b = 0.004; break;             // piombo: non fa scintille
        case Munizione::scheggia: b = 0.030; break;                           // rovente solo da vicino
    }
    return b * std::clamp(vapore, 0.0, 1.0) * (1 - 0.55 * umido) * std::clamp(0.62 + 0.025 * t, 0.35, 1.3);   // col freddo la benzina svapora meno
}

}  // namespace kots
