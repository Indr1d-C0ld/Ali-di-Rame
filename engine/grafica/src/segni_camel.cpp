// I segni dei Camel in Italia: coccarde, strisce del timone, matricole, e quello che ogni squadron ci dipingeva sopra [dossier 22, §5]

#include <array>
#include <cmath>

#include "insegne.hpp"

namespace kots {

namespace {
using namespace rampa;
constexpr double XC = -1.98, ZC = 0.080, RC = 0.320;      // la coccarda sul fianco [S, dalle fotografie]

struct Macchina { const char* matricola; const char* lettera; int squadron; };
Macchina macchina_di(Insegna i) {
    switch (i) {
        case Insegna::sq28: return {"", "", 28};
        case Insegna::sq45: return {"", "", 45};
        case Insegna::sq66: return {"", "", 66};
        case Insegna::barker: return {"B6313", "", 66};
        case Insegna::barker_139: return {"B6313", "", 139};
        case Insegna::b5648: return {"B5648", "", 66};
        case Insegna::b7283: return {"B7283", "", 66};
        case Insegna::b6424: return {"B6424", "", 66};
        case Insegna::d8101: return {"D8101", "", 66};
        case Insegna::niente: return {"", "N", 28};          // la «N» del 28, l'esempio che le fonti portano
        default: return {"", "", 0};
    }
}
bool cuore(double x, double y) { y = y * 1.05 + 0.12; const double q = x * x + y * y - 0.42; return q * q * q - x * x * y * y * y * 1.25 < 0; }
}  // namespace

// Coccarda britannica: blu fuori, bianco, rosso in mezzo; sul bruno un filo bianco attorno, perché stacchi. r in raggi
bool coccarda_raf(double r, bool filo, Tinta& t) {
    if (r > (filo ? 1.075 : 1.0)) return false;
    t.r = r > 1.0 ? BIANCO : r > 0.665 ? BLU : r > 0.335 ? BIANCO : ROSSO, t.alb = 0.4 * t.alb - (t.r.base == BIANCO.base ? 0.05 : t.r.base == BLU.base ? 0.10 : 0.03);
    return true;
}

void segni_camel(Insegna i, Pelle_ dove, V3 P, V3 N, double mpp, Tinta& t) {
    if (t.buco || (t.r.base == CUOIO.base && t.lucido <= 0)) return;
    const Macchina k = macchina_di(i);
    const bool di_barker = i == Insegna::barker || i == Insegna::barker_139, sinistro = P.y > 0;
    auto tinge = [&](Rampa r, double alb) { t.r = r, t.alb = alb + 0.35 * std::clamp(t.alb, -0.2, 0.2), t.lucido = std::max(t.lucido, 0.16); };
    if (dove == Pelle_::cofano) {
        if (di_barker && P.x > 0.20) tinge(NERO, 0.06), t.lucido = 0.45;
        return;
    }
    if (dove == Pelle_::ala) {
        if (k.squadron == 28 && P.z > 0.7 && N.z > 0 && std::max(std::abs(P.x + 0.06), std::abs(P.y + 1.55)) < 0.31) tinge(BIANCO, -0.05);      // sull'ala alta, a destra
        return;
    }
    if (dove == Pelle_::coda) {
        if (!di_barker || std::abs(N.y) < 0.5 || P.x < -4.0) return;      // la deriva nera, col cuore trafitto
        tinge(NERO, 0.05);
        const double x = (P.x + 3.79) / 0.115 * (sinistro ? -1 : 1), z = (P.z - 0.42) / 0.115, f = std::abs(z - 0.75 * x - 0.02) / 1.25;
        if (cuore(x, z)) tinge(ROSSO, 0.0);
        if (f < 0.09 && std::abs(x) < 1.25) tinge(BIANCO, -0.02);
        return;
    }
    if (std::abs(N.y) < 0.35) {
        if (di_barker && P.x < -2.42 && P.x > -3.52 && N.z > 0) {}        // le fasce girano anche sul dorso
        else if (!(di_barker && P.x > 0.0)) return;
    }
    if (di_barker) {
        if (P.x > -0.02) { tinge(NERO, 0.05); return; }                    // il muso nero [fotografia, F]
        const int fasce = i == Insegna::barker ? 7 : 13;                   // quattro bianche e tre nere; col 139 le bianche diventarono sette
        const double passo = i == Insegna::barker ? 0.135 : 0.082, da = -2.44, q = (da - P.x) / passo;
        if (q > 0 && q < fasce) { static_cast<int>(q) % 2 ? tinge(NERO, 0.05) : tinge(BIANCO, -0.04); return; }
    }
    if (std::abs(N.y) < 0.35) return;
    const double r = std::hypot(P.x - XC, P.z - ZC) / RC;
    if (coccarda_raf(r, true, t)) return;
    const double u = sinistro ? -P.x : P.x;                                // da sinistra a destra, per chi guarda
    auto testo = [&](const char* s, double centro, double z0, double h, Rampa c, double alb) {
        const double lungo = 6.0 / 7 * h * static_cast<double>(std::char_traits<char>::length(s)), u0 = (sinistro ? -centro : centro) - 0.5 * lungo + 0.07 * h;
        for (double e : {-0.09, 0.09}) if (scritta(s, (u - u0) / h + e * 0.6, (P.z - z0) / h)) { tinge(c, alb); return true; }
        return false;
    };
    if (k.squadron == 66) {        // la barra ritta davanti alla coccarda, quella coricata dietro [F]
        if (std::abs(P.x - (XC + RC + 0.12)) < 0.050 && std::abs(P.z - ZC) < 0.265) { tinge(BIANCO, -0.04); return; }
        if (!di_barker && P.x < XC - RC - 0.08 && P.x > XC - RC - 0.56 && std::abs(P.z - 0.075) < 0.045) { tinge(BIANCO, -0.04); return; }
    }
    if (k.squadron == 28 && std::max(std::abs(P.x - (XC + RC + 0.24)), std::abs(P.z - ZC)) < 0.165) { tinge(BIANCO, -0.04); return; }      // il quadrato [F; il posto è S]
    if (k.lettera[0] && testo(k.lettera, XC - RC - 0.22, ZC - 0.15, 0.30, BIANCO, -0.03)) return;
    if (k.matricola[0]) {          // nera, su una toppa bianca, davanti ai piani di coda
        const double cx = di_barker ? -3.62 : -3.16, h = 0.088, z0 = 0.075;
        if (testo(k.matricola, cx, z0, h, NERO, 0.0)) return;
        if (std::abs(P.x - cx) < 0.245 && P.z > z0 - 0.022 && P.z < z0 + h + 0.022) tinge(BIANCO, -0.06);
    }
    (void)mpp;
}

}  // namespace kots
