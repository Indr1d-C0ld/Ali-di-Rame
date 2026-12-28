#include "nucleo/razzi.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/scena.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double campana(Casuale& c) { return (c.uniforme() + c.uniforme() + c.uniforme() + c.uniforme() - 2) * 1.732; }      // scarto tipo 1
}  // namespace

// ---------------------------------------------------------------- il razzo in volo

Razzo Razzo::parte(V3 p, V3 v, V3 asse, int chi, Casuale& c) {
    Razzo r;
    const V3 x = unita(asse), y = unita(vett(std::abs(x.z) < 0.9 ? V3{0, 0, 1} : V3{1, 0, 0}, x)), z = vett(x, y);
    r.d = unita(x + y * (0.035 * campana(c)) + z * (0.035 * campana(c)));                   // il gioco della bacchetta nel tubo [S]
    r.storta = y * (0.26 * campana(c)) + z * (0.26 * campana(c));                          // cartone e legno fatti a mano: nessuno spinge dritto [S]
    r.p = p, r.v = v, r.chi = chi, r.seme = c.prossimo();
    return r;
}
void Razzo::passo(double dt, V3 vento, double rho) {
    const V3 w = v - vento;
    const double q = norma(w);
    if (q > 1) d = unita(d + (w * (1 / q) - d) * std::min(1.0, 0.060 * q * dt));             // la bacchetta è una coda: nell'aria si rimette in fila, più in fretta quanto più va forte
    if (spinge()) d = unita(d + storta * dt), v += d * (IMPULSO / SPINGE / massa() * dt);
    const double taglio = 1 - std::clamp(punto(d, w) / std::max(1.0, q), 0.0, 1.0);
    v += (w * (-0.5 * rho * (0.0023 + 0.05 * taglio) * q / massa()) + V3{0, 0, -G0}) * dt;
    p += v * dt, eta += dt;
}

// ---------------------------------------------------------------- sul velivolo

int Velivolo::razzi_su() const {
    int n = 0;
    for (int k = 0; k < razzi; ++k) n += miccia[S(k)] != VIA && c_e_il_tubo(k);
    return n;
}
int Velivolo::montante_del(int k) const { return id.montante[S(k % 2)][S(scheda_->superiore.campate() - 1)][0]; }     // una a sinistra, una a destra, sul montante davanti
bool Velivolo::c_e_il_tubo(int k) const { const int m = montante_del(k); return k < razzi && m >= 0 && parti[S(m)].attiva; }
V3 Velivolo::asse_razzo() const { return {std::cos(RAZZI_ALZO), 0, std::sin(RAZZI_ALZO)}; }
V3 Velivolo::tubo(int k) const {
    const Parte& p = parti[S(std::max(0, montante_del(k)))];
    const V3 lungo = p.semi.x > p.semi.y && p.semi.x > p.semi.z ? p.ax * p.semi.x : p.semi.y > p.semi.z ? p.ay * p.semi.y : p.az * p.semi.z;
    const V3 su = lungo.z < 0 ? lungo * -1.0 : lungo;
    const int per_lato = (razzi + 1) / 2, posto = k / 2;
    const double u = per_lato < 2 ? 0.0 : (2.0 * posto / (per_lato - 1) - 1) * -0.62;            // il primo in alto
    return p.cg + su * u + V3{0.05, (k % 2 ? -1 : 1) * 0.055, 0};
}
void Velivolo::arma_razzi(int quanti) {
    disarma_razzi();
    razzi = std::clamp(std::min(quanti, scheda_->razzi.quanti), 0, RAZZI_MASSIMI);
    miccia.fill(SPENTA);
    pesa_razzi(1), ricalcola_masse(false);
}
void Velivolo::disarma_razzi() {
    if (razzi) pesa_razzi(-1), razzi = 0, ricalcola_masse(false);
}
void Velivolo::pesa_razzi(double segno) {      // tubi, fili e ganci restano; i razzi se ne vanno. Tutto grava sul montante che li porta
    for (int k = 0; k < razzi; ++k) {
        Parte& p = parti[S(montante_del(k))];
        const bool dentro = miccia[S(k)] != VIA;
        p.massa += segno * (scheda_->razzi.tubo_kg + (dentro ? Razzo::INERTE + Razzo::POLVERE : 0.0));
        p.cda.x += segno * scheda_->razzi.resistenza * (dentro ? 1.0 : 0.55);
    }
}

void Velivolo::lancia_razzi(double dt, Ambiente& a, std::vector<Razzo>& via) {
    if (razzi <= 0 || rottame) return;
    const bool leva = comandi.bombe && !contatto_razzi_;
    contatto_razzi_ = comandi.bombe;
    Casuale& c = *a.caso;
    if (leva && comandabile() && razzi_su() > 0 && std::none_of(miccia.begin(), miccia.end(), [](float m) { return m >= 0; })) {
        // il contatto è uno solo; le micce no. Il primo va quasi subito, gli altri quando vogliono, e intanto la mira va tenuta
        bool primo = true;
        for (int k = 0; k < razzi; ++k) {
            if (miccia[S(k)] == VIA || !c_e_il_tubo(k)) continue;
            miccia[S(k)] = static_cast<float>(primo ? c.uniforme(0.10, 0.30) : c.uniforme(0.15, 1.45)), primo = false;
        }
        if (a.cronaca) a.cronaca->scrivi(numero, "contatto ai razzi", Evento::Peso::nota);
    }
    for (int k = 0; k < razzi; ++k) {
        float& m = miccia[S(k)];
        if (m < 0 || (m -= static_cast<float>(dt)) > 0) continue;
        m = SPENTA;
        if (!c_e_il_tubo(k)) continue;
        if (c.uniforme() < 0.045 + 0.20 * std::min(1.0, bagnato)) {                             // la polvere umida non prende. Si può riprovare [S]
            if (a.cronaca) a.cronaca->scrivi(numero, "un razzo fa cilecca", Evento::Peso::nota);
            continue;
        }
        pesa_razzi(-1), m = VIA, pesa_razzi(1);
        const V3 da = tubo(k);
        via.push_back(Razzo::parte(in_mondo(da + V3{0.35, 0, 0}), velocita_punto(da), q.ruota(asse_razzo()), numero, c));
        ++razzi_tirati;
        // la fiammata lecca l'ala bassa, dietro il montante: resta una bruciatura
        for (auto& p : parti)
            if (p.attiva && p.tipo == Tipo::ala && p.piano < 0 && p.fori.size() < 90 && std::abs(p.cg.y - da.y) < p.semi.y && k / 2 == (razzi + 1) / 2 - 1) {
                Foro f;
                f.u = static_cast<float>(c.uniforme(-0.5, 0.2)), f.v = static_cast<float>(std::clamp((da.y - p.cg.y) / p.semi.y, -0.9, 0.9)), f.w = 1, f.r = static_cast<float>(c.uniforme(0.05, 0.10)), f.segno = Segno::bruciatura, f.lungo = 2.4f;
                p.fori.push_back(f), p.bruciato = std::max(p.bruciato, 0.02);
            }
        ricalcola_masse();
    }
}

// Un razzo che trova un aereo: la lama strappa la tela, la bacchetta resta di traverso, il fuoco fa il resto
bool Velivolo::infilza(V3 da, V3 a_, double massa, double velocita_, double arde, Ambiente& am) {
    const V3 o = in_progetto(da), f = in_progetto(a_), d = f - o;
    int chi = -1;
    double prima = 2;
    V3 dove;
    for (std::size_t i = 0; i < parti.size(); ++i) {
        const Parte& p = parti[i];
        if (!p.attiva || (p.interna && p.tipo != Tipo::corpo)) continue;
        const V3 r = o - p.cg;
        const double oo[3]{punto(r, p.ax), punto(r, p.ay), punto(r, p.az)}, dd[3]{punto(d, p.ax), punto(d, p.ay), punto(d, p.az)}, ss[3]{p.semi.x + 0.03, p.semi.y + 0.03, p.semi.z + 0.03};
        double t0 = 0, t1 = 1;
        bool fuori = false;
        for (int k = 0; k < 3 && !fuori; ++k) {
            if (std::abs(dd[k]) < 1e-9) { fuori = std::abs(oo[k]) > ss[k]; continue; }
            const double x = (-ss[k] - oo[k]) / dd[k], y = (ss[k] - oo[k]) / dd[k];
            t0 = std::max(t0, std::min(x, y)), t1 = std::min(t1, std::max(x, y));
        }
        if (!fuori && t0 <= t1 && t0 < prima) prima = t0, chi = static_cast<int>(i), dove = {(oo[0] + dd[0] * t0) / p.semi.x, (oo[1] + dd[1] * t0) / p.semi.y, (oo[2] + dd[2] * t0) / p.semi.z};
    }
    if (chi < 0) return false;
    Parte& p = parti[S(chi)];
    Casuale& c = *am.caso;
    const double J = 0.5 * massa * velocita_ * velocita_;
    if (am.cronaca) am.cronaca->scrivi(numero, "un razzo si pianta: " + p.nome, Evento::Peso::grave);
    if (p.tipo == Tipo::corpo) { ferita(chi, 0.3 * J, am); return true; }
    p.tela = std::max(0.0, p.tela - 0.10), p.sano = std::max(0.0, p.sano - std::min(0.5, J / 20000));
    if (p.fori.size() < 96) {
        Foro s;
        s.u = static_cast<float>(std::clamp(dove.x, -0.95, 0.95)), s.v = static_cast<float>(std::clamp(dove.y, -0.95, 0.95)), s.w = static_cast<float>(std::clamp(dove.z, -1.0, 1.0)), s.sopra = dove.z > 0, s.r = 0.09f, s.segno = Segno::strappo, s.lungo = 2;
        p.fori.push_back(s);
    }
    if (c.uniforme() < 0.75 * arde && p.tipo != Tipo::mozzo && p.tipo != Tipo::pala && p.tipo != Tipo::ruota) p.fuoco = std::max(p.fuoco, 0.22);
    return true;
}

// Dentro la fiammata di un pallone: mezzo secondo basta a strinare la tela, e a volte a darle fuoco [Ancillotto, Rustignè, 5/12/1917: dossier 30]
void Velivolo::nella_vampa(double quanto, double dt, Ambiente& a) {
    Casuale& c = *a.caso;
    if (vampate <= 0 && a.cronaca) a.cronaca->scrivi(numero, "attraversa la fiammata del pallone", Evento::Peso::grave);
    vampate += dt;
    for (auto& p : parti) {
        if (!p.attiva || p.interna || p.velo <= 0) continue;
        p.tela = std::max(0.0, p.tela - 0.07 * quanto * dt);
        if (p.fori.size() < 60 && c.uniforme() < 5 * quanto * dt) {
            Foro f;
            f.u = static_cast<float>(c.uniforme(-0.9, 0.9)), f.v = static_cast<float>(c.uniforme(-0.9, 0.9)), f.sopra = c.uniforme() < 0.5, f.w = f.sopra ? 1.f : -1.f, f.r = static_cast<float>(c.uniforme(0.03, 0.12)), f.segno = Segno::bruciatura, f.lungo = static_cast<float>(c.uniforme(1, 3));
            p.fori.push_back(f);
        }
        if (p.fuoco <= 0 && c.uniforme() < 0.028 * quanto * (1 + 3 * p.unto) * (1 - 0.8 * std::min(1.0, bagnato)) * dt) p.fuoco = 0.12;
    }
    for (Pilota* u : {&pilota, &osservatore, &seguito[0], &seguito[1]}) if (u->presente && u->vivo) u->ustioni = std::min(1.0, u->ustioni + 0.10 * quanto * dt), u->dolore = std::max(u->dolore, 0.4);
}

// ---------------------------------------------------------------- nel pallone, e nella scena

bool Pallone::infilza(V3 da, V3 a_, double arde, int tiratore, Ambiente& a) {
    if (giu || bruciato > 0.6) return false;
    const V3 s = semi() * misto(0.75, 1.0, gas), x = dentro(da), d = dentro(a_) - x;
    // il segmento e l'ellissoide, ridotto a sfera
    const V3 u{x.x / s.x, x.y / s.y, x.z / s.z}, w{d.x / s.x, d.y / s.y, d.z / s.z};
    const double A = punto(w, w), B = punto(u, w), C = punto(u, u) - 1, D = B * B - A * C;
    if (C <= 0 || D < 0 || A < 1e-12) return false;
    if (const double t = (-B - std::sqrt(D)) / A; t < 0 || t > 1) return false;
    fori += 70, colpito = true, allarme = std::max(allarme, 20.0);                    // la lama apre uno strappo, non un foro: ci sta un pugno
    if (a.cronaca) a.cronaca->scrivi(numero, "un razzo si infila nell'involucro", Evento::Peso::grave);
    const double p = 0.80 * arde * (a.meteo ? 1 - 0.35 * liscio(0.7, 1.0, a.meteo->umido) : 1.0);      // il gas che esce passa sulla bocca accesa [S]
    if (fuoco <= 0 && a.caso->uniforme() < p) {
        fuoco = 0.10, da_chi = tiratore, da_razzo = true;
        if (a.cronaca) a.cronaca->scrivi(numero, "l'idrogeno prende fuoco", Evento::Peso::fine);
    }
    return true;
}

void Scena::volano_i_razzi() {
    const double DT = PASSO;
    for (std::size_t k = 0; k < razzi.size();) {
        Razzo& r = razzi[k];
        const V3 da = r.p;
        r.passo(DT, meteo.vento_a(std::max(2.0, alto(r.p))), 1.225 * std::exp(-r.p.z / 9600));
        const V3 punta = r.p + r.d * Razzo::LUNGO, prima = da + r.d * Razzo::LUNGO;
        const double v = norma(r.v);
        bool via = r.eta > 25;
        for (auto& c : corpi) {
            if (via || (c.numero == r.chi && r.eta < 1.2) || c.numero == r.passato || norma(c.pos - r.p) > c.raggio() + 2) continue;
            const V3 suo = c.vel * DT;                    // la corsa vista da lui
            if (!c.infilza(prima + suo, punta, r.massa(), norma(r.v - c.vel), r.arde(), amb)) continue;
            centri.push_back({t, r.chi, c.numero, 1, 0.5 * r.massa() * v * v, r.p}), c.sveglia(), via = true;
        }
        for (auto& p : palloni) if (!via && p.numero != r.passato && norma(p.pos - r.p) < 26 && p.infilza(prima, punta, r.arde(), r.chi, amb)) r.passato = p.numero, via = true;
        if (!via) if (const auto q = amb.suolo->in(r.p.x, r.p.y); punta.z < q.quota) {
            via = true;
            const V3 dove{punta.x, punta.y, q.quota};
            impatti.push_back({t, dove, r.seme, q.tipo == Terreno::acqua ? Impatto::Su::acqua : Impatto::Su::terra, r.v, false, bagnato(dove.x, dove.y)});
            if (q.tipo != Terreno::acqua && r.arde() > 0.3) accendi_erba(dove, 0.8 * r.arde()), accendi_casa(dove, 0.06);
        }
        if (!via && punta.z < 9 && !basi.empty()) {
            Colpo c;
            c.p = prima, c.v = r.v, c.massa = r.massa(), c.tipo = r.arde() > 0.4 ? Munizione::incendiaria : Munizione::scheggia;
            for (int n = 0; n < 60 && !via; ++n) via = colpo_sulle_cose(c, v * DT);      // un solo razzo brucia quanto molte pallottole [S]
        }
        if (via) razzi[k] = razzi.back(), razzi.pop_back(); else ++k;
    }
}

// Chi vola dentro un pallone: se brucia si strina, se è ancora gonfio ci sbatte e lo squarcia
void Scena::addosso_ai_palloni(double dt) {
    for (auto& p : palloni) {
        if (p.giu || p.bruciato >= 0.9) continue;
        for (auto& c : corpi) {
            if (c.fermo || c.lontano || norma(c.pos - p.pos) > 22) continue;
            const V3 s = p.semi() * misto(0.75, 1.0, p.gas), x = p.dentro(c.pos);
            const double d = std::sqrt(x.x * x.x / (s.x * s.x) + x.y * x.y / (s.y * s.y) + x.z * x.z / (s.z * s.z));
            if (p.fuoco > 0.12) {
                if (d < 1.35) c.nella_vampa(p.fuoco * (1 - 0.6 * p.bruciato) * (1 - liscio(1.0, 1.35, d)), dt, amb);
            } else if (d < 0.97) {
                if (!p.sfondato) p.sfondato = true, cronaca.scrivi(c.numero, "finisce dentro il pallone", Evento::Peso::grave);
                p.fori += static_cast<int>(9000 * dt), p.gas = std::max(0.0, p.gas - 0.5 * dt), p.colpito = true;
                c.vel = p.vel + (c.vel - p.vel) * std::exp(-2.4 * dt);
                for (auto& q : c.parti) if (q.tipo == Tipo::pala && q.attiva) q.sano = std::max(0.0, q.sano - 0.8 * dt);
                c.sveglia();
            }
        }
    }
}

}  // namespace kots
