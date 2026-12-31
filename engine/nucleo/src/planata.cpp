// Senza motore: si abbassa il muso, si cerca un campo grande e pulito dalla parte giusta del fronte, e ci si arriva con la quota che c'è.
#include <algorithm>
#include <cmath>

#include "nucleo/campagna.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

// Quanto vale un campo, preso per quel verso: niente viti, niente alberi in mezzo né davanti, il vento in faccia, e a casa propria
static double vale(Scena& s, V3 p, V3 av, double mezzo, bool noi, V3 w, bool idro) {
    const auto& te = Teatro::piave();
    const V3 si{-av.y, av.x, 0};
    double n = (s.linea.nostra(p.x, p.y) == noi ? 7.0 : 0.0) - 0.45 * punto(w, av) - 0.25 * std::abs(punto(w, si));
    for (double u : {-0.95, -0.5, 0.0, 0.5, 0.95}) {
        const V3 q = p + av * (u * mezzo);
        const Terreno t = te.terreno(q.x, q.y);
        n -= t == Terreno::acqua ? (idro ? -3.0 : 30.0) : idro ? 7.0 : t == Terreno::vigneto ? 3.0 : t == Terreno::trincee ? 4.0 : t == Terreno::arato ? 0.25 : 0.0;
    }
    if (s.carta) {                  // i pendii: di traverso ci si ribalta, in discesa non ci si ferma, e la discesa d'arrivo non deve passare dentro un colle
        const double q0 = s.terra(p), su = s.terra(p + av * mezzo) - s.terra(p - av * mezzo), lato = s.terra(p + si * 14.0) - s.terra(p - si * 14.0);
        double storto = 0;
        for (double u : {-0.75, -0.25, 0.25, 0.75}) storto = std::max(storto, std::abs(s.terra(p + av * (u * mezzo)) - q0 - su * u / 2));
        n -= 0.9 * std::max(0.0, su - 14) + 1.6 * std::max(0.0, -su - 2) + 5 * std::max(0.0, std::abs(lato) - 1.2) + 2 * std::max(0.0, storto - 1.5);
        for (double u : {120.0, 260.0, 450.0, 700.0}) n -= 0.5 * std::clamp(s.terra(p - av * (mezzo + u)) - s.terra(p - av * mezzo) - 0.08 * u + 4, 0.0, 30.0);
    }
    double dentro = 0, davanti = 0;
    const V3 da = p - av * (mezzo + 160), a = p + av * (mezzo + 25);
    for (int j = Campagna::quadro(std::min(da.y, a.y) - 12); j <= Campagna::quadro(std::max(da.y, a.y) + 12); ++j)
        for (int i = Campagna::quadro(std::min(da.x, a.x) - 12); i <= Campagna::quadro(std::max(da.x, a.x) + 12); ++i) {
            const Quadro& c = s.campagna.in(i, j);
            auto pesa = [&](V3 q, double r, double alto) {
                const double u = punto(q - p, av), v = std::abs(punto(q - p, si));
                if (v > r + 6.5 || u < -mezzo - 160 || u > mezzo + 25) return;
                if (u > mezzo) n -= alto > 3 ? 1.6 : 1.0;                             // in fondo: ci si arriva piano
                else if (u > -mezzo) dentro += alto > 0.7 ? 3.5 : 0.4;                // dentro il campo
                else if (alto > 2.6 + 0.075 * (-mezzo - u)) davanti += 2.5;           // davanti, più alto della discesa
            };
            for (const auto& q : c.piante) pesa(q.p, q.tipo == Verde::siepe ? 0.8 : 0.7 * q.r, q.h);
            for (const auto& q : c.case_) pesa(q.pos, std::hypot(q.semi.x, q.semi.y), 2 * q.semi.z + 2);
        }
    for (double u = -mezzo; u < mezzo; u += 5)          // le buche: una ruota dentro, e si cappotta
        for (const double l : {-0.9, 0.9}) if (const V3 q = p + av * u + si * l; s.crateri.dentro(q.x, q.y)) dentro += u < 0.3 * mezzo ? 2.2 : 1.2;
    return n - std::min(dentro, 14.0) - std::min(davanti, 12.0);
}

Comandi Automatico::plana(const Velivolo& v, Scena& s, const Base* base, bool spinge) {
    auto& f = planata_;
    const double terra = s.amb.suolo->in(v.pos.x, v.pos.y).quota, sotto = v.pos.z - terra - v.sulle_ruote(), vs = stacco(v);
    const double h = f.voto > -90 && s.carta ? v.pos.z - s.terra(f.p - f.av * f.mezzo) - v.sulle_ruote() : sotto;      // la quota che conta è sopra il campo dove si va
    sopra = f.finale || h < 40 ? 0 : h < 80 ? 15 : 35;
    const V3 w = s.amb.meteo ? s.meteo.vento_a(10) : V3{}, piatta{v.vel.x, v.vel.y, 0};
    const Assetto a = assetto_di(v.q);
    const bool noi = e_italiana(v.scheda().nazione);
    // quanti metri avanti per ogni metro giù: si impara planando dritti alla velocità giusta, non in virata e non mentre si scivola
    const double vt = (1.27 + 0.35 * liscio(0.16, 0.42, std::abs(storto_) * v.scheda().presa_alettoni())) * vs;
    f.scende += (v.vel.z - f.scende) * 0.006, f.corre += (v.velocita - f.corre) * 0.006;
    if (std::abs(a.rollio) < 0.15 && std::abs(f.corre - vt) < 0.07 * vt && !f.scivola && !spinge) f.rende += (std::clamp(f.corre / std::max(1.0, -f.scende), 4.0, 11.0) - f.rende) * 0.004;
    if (!f.finale && h > 45 && h < 650 && f.provati < 90 && !(h < 140 && f.voto > -4)) {        // si guarda in giro, un campo per volta
        const int n = f.provati++;
        const double g = 2.39996 * n, l = std::sqrt((n % 30 + 0.5) / 30.0) * 0.62 * f.rende * std::min(h, 520.0);
        const V3 q = v.pos + V3{std::cos(g) * l, std::sin(g) * l, 0};
        const Appezzamento z = Appezzamento::in(q.x, q.y);
        const double uc = z.u - z.fu + z.lu / 2, vc = z.v - z.fv + z.lv / 2, mezzo = std::min(115.0, z.lu / 2 - 8);
        const V3 p{uc * z.cx - vc * z.sx, uc * z.sx + vc * z.cx, 0};
        V3 av{z.cx, z.sx, 0};
        if (punto(w, av) > 0 || (norma(w) < 1 && punto(av, piatta) < 0)) av = -av;
        auto prova = [&](V3 dove, V3 dir, double m, double in_piu) {
            const V3 via = dove - dir * (m + 200) - V3{v.pos.x, v.pos.y, 0};
            const double serve = (std::hypot(via.x, via.y) + 260) / (f.rende * std::max(30.0, s.carta ? v.pos.z - s.terra(dove) - v.sulle_ruote() : h));
            const double voto = vale(s, dove, dir, m, noi, w, v.scheda().idro()) + in_piu - 60 * std::max(0.0, serve - 0.74);
            if (voto > f.voto + (f.voto > -1e8 ? 1.5 : 0.0)) f.voto = voto, f.p = dove, f.av = dir, f.mezzo = m;
        };
        if (n % 30 == 0 && base) { const V3 d{std::cos(base->prua()), std::sin(base->prua()), 0}; prova(base->t() + d * 125, d, 150, 12); }      // il campo, se ci si arriva
        prova(p, av, mezzo, 0);
    }
    const V3 si{-f.av.y, f.av.x, 0}, t = f.p - f.av * (f.mezzo + 24 - std::clamp((9.5 - f.rende) * 18, 0.0, 30.0)), r = v.pos - t;
    const double lungo = punto(r, f.av), storto = punto(r, si), arriva = h * f.rende * std::clamp(1 + punto(w, f.av) / vt, 0.4, 1.4), pr = std::atan2(f.av.y, f.av.x);
    const double deriva = norma(piatta) < 12 ? 0.0 : std::clamp(std::remainder(std::atan2(v.vel.y, v.vel.x) - a.prua, 2 * PI), -0.6, 0.6), dp = std::remainder(a.prua + deriva - pr, 2 * PI);
    double troppa = 0;
    if (f.voto < -1e8 || h > 650) {
        if (base) prua = std::atan2(base->campo->y - v.pos.y, base->campo->x - v.pos.x) - deriva;
    } else if (!f.finale) {
        // si gira in tondo di fianco al campo, su un cerchio che tocca l'asse d'arrivo: a ogni passaggio, se la quota è quella giusta, si esce dritti
        const double R = vt * vt / (G0 * 0.52), plana_bene = std::clamp(f.rende / 7.0, 1.0, 1.5);      // chi plana bene ha bisogno di un finale più lungo: un giro intero gli costa troppo, uno corto non gli basta
        if (std::hypot(lungo, storto) > 700 || f.lato == 0) {
            f.lato = storto > 0 ? 1 : -1;
            const V3 giro = t - f.av * f.lontano;      // in una valle si gira dalla parte dove la terra è più bassa
            if (s.carta) if (const double di_qua = s.terra(giro + si * (f.lato * 1.6 * R)), di_la = s.terra(giro - si * (f.lato * 1.6 * R)); di_qua > di_la + 25) f.lato = -f.lato;
        }
        // quanto manca, girando, al punto in cui il cerchio tocca l'asse, e con che quota ci si passerà: di lì si misura l'ultimo tratto
        const V3 prima = t - f.av * f.lontano + si * (f.lato * R), rp = v.pos - prima;
        const double manca = std::fmod(std::remainder((-f.lato * PI / 2 + pr - std::atan2(rp.y, rp.x)) * f.lato, 2 * PI) + 2 * PI, 2 * PI);
        const double la = (h - manca * R / (0.66 * f.rende)) * arriva / std::max(1.0, h);
        f.lontano += (std::clamp(0.87 * la, 190.0, 1250.0 * plana_bene) - f.lontano) * 0.02;
        const V3 c = t - f.av * f.lontano + si * (f.lato * R), rc{v.pos.x - c.x, v.pos.y - c.y, 0};
        const double d = std::max(1.0, norma(rc)), largo = (d - R) / R;
        prua = std::atan2(rc.y, rc.x) + f.lato * (PI / 2 + std::clamp(std::atan(1.8 * largo), -0.7, 1.45) + 0.36 * liscio(0.8, 0.1, std::abs(largo))) - deriva;
        if (std::abs(storto) < 40 + 0.10 * -lungo && std::abs(dp) < 0.6 && lungo < -120 && lungo > -1600 * plana_bene && arriva < -lungo * (1.45 + 0.50 * liscio(400, 900, -lungo))) f.finale = true;
        else if (h < 70 && lungo < -90 && std::abs(dp) < 1.2 && std::abs(storto) < 0.6 * -lungo) f.finale = true;
        if (std::min(h, sotto) < 35 && (h < 35 || sotto < 18)) f.finale = true, f.voto = -99, f.av = unita(piatta), f.p = V3{v.pos.x, v.pos.y, 0} + f.av * (arriva + f.mezzo - 10);      // non c'è più aria per girare: dritti
    } else {
        prua = pr - std::clamp(storto * 0.009, -0.7, 0.7) * liscio(6, 30, h) - deriva;
        const double avanza = arriva / std::max(30.0, -lungo + 10);
        const double caro = std::clamp(7.0 / f.rende, 1.0, 1.4);      // chi plana male paga ogni virata: smette prima, e parte solo se di quota ne ha davvero
        if (h > 60 * caro * caro && lungo < -430 && avanza > 1.08 + 0.5 * (caro - 1) && arriva + lungo > 0.7 * vt * vt / (G0 * 0.52)) {         // alti: si allunga la strada, un po' di qua e un po' di là
            if (f.lato * (storto + punto(v.vel, si) * std::min(3.0, 25 * (caro - 1))) > 30 + 0.07 * -lungo) f.lato = -f.lato;      // e inverte in anticipo
            prua = pr + f.lato * std::clamp(3.5 * (avanza - 1.0), 0.35, 1.20) - deriva;
        }
        if (!f.scivola && h > 34 && h < 60 && avanza > 1.12 && std::abs(storto) < 40 && std::abs(dp) < 0.25) f.scivola = storto > 0 ? 1 : -1;
        if (f.scivola && (h < 26 || avanza < 1.02 || v.velocita > 1.22 * vt)) f.scivola = 0;
        if (f.scivola) troppa = std::clamp(0.45 + 2.0 * (avanza - 1.0), 0.45, 1.0) * liscio(1.20 * vt, 1.08 * vt, v.velocita);
    }
    if (sotto < 8 || v.a_terra) return prua = f.finale ? pr : a.prua, atterra(v, terra, 1.8);
    velocita = vt, tieni_rollio = false;
    Comandi c = comanda(v);
    c.fuoco = false, c.bombe = false, c.contatto = spinge && !f.finale, c.manetta = spinge && !f.finale ? 1.0 : 0.0;
    f.muso = std::clamp(f.muso + (v.velocita - vt) * 0.00020, -0.30, 0.12);             // il muso si aggiusta sulla velocità, piano: chi la rincorre fa le montagne russe
    c.beccheggio = std::clamp((std::clamp(f.muso + (v.velocita - vt) * 0.020, -0.32, 0.14) - a.beccheggio) * 2.4 + v.w.y * 1.2 + 0.30 * (1 / std::max(0.5, std::cos(a.rollio)) - 1), -1.0, 1.0) - std::max(0.0, v.alfa - 0.20) * 6;
    if (f.finale && sotto < 32) {  // vicino a terra le ali tornano pari: un biposto largo, che rolla piano, non fa in tempo a raddrizzarsi
        const double tetto = 0.10 + 0.013 * sotto;
        const double via = std::clamp((std::copysign(tetto, a.rollio) - a.rollio) * 3.0 - v.w.x * 0.7, -1.0, 1.0);
        if (a.rollio > tetto) c.rollio = std::min(c.rollio, via);
        else if (a.rollio < -tetto) c.rollio = std::max(c.rollio, via);
    }
    if (troppa > 0) {              // alti: si scivola d'ala, barra da una parte e piede dall'altra
        const double muso = std::remainder(a.prua - pr, 2 * PI);
        c.rollio = std::clamp((std::clamp(f.scivola * 0.20 * troppa + storto * 0.010 + punto(v.vel, si) * 0.06, -0.45, 0.45) - a.rollio) * 1.8 - v.w.x * 0.5, -1.0, 1.0), c.imbardata = std::clamp((muso - f.scivola * 0.26 * troppa) * 3.0 + v.w.z * 1.2, -1.0, 1.0);
    }
    return c;
}

}  // namespace kots
