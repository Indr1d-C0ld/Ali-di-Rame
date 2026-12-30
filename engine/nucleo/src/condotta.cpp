// Che cosa fa chi è a terra, dopo e durante: il plotone che spara in aria, il compagno che si alza sotto il fuoco, chi cammina da solo
// verso il posto di medicazione, i due che tornano con una barella. Dossier 51
#include <bit>

#include "nucleo/anatomia.hpp"
#include "nucleo/sangue.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
}

// Da che parte stanno i nostri: verso le retrovie di chi è ferito
V3 Scena::alle_retrovie(V3 p, bool ital) const {
    if (!carta) return {-1, 0, 0};
    const auto& te = Teatro::piave();
    constexpr double D = 250;
    const V3 g{te.dal_fronte(p.x + D, p.y) - te.dal_fronte(p.x - D, p.y), te.dal_fronte(p.x, p.y + D) - te.dal_fronte(p.x, p.y - D), 0};
    return norma(g) < 1 ? V3{ital ? -1.0 : 1.0, 0, 0} : unita(g) * (ital ? 1.0 : -1.0);
}

// Un plotone steso che spara a chi gli passa sopra: poca speranza di prendere, ma tiene su chi spara; e ogni tanto un colpo arriva
void Scena::fucileria(const Cosa& c, bool ital, double dt) {
    if (corpi.empty() || norma(c.pos - corpi[0].pos) > 2500) return;
    const Velivolo* v = nullptr;
    double d = 480;
    for (const auto& x : corpi)
        if (!x.rottame && !x.fermo && !x.a_terra && !x.lontano && e_italiana(x.scheda().nazione) != ital)
            if (const double q = norma(x.pos - c.pos); q < d && x.pos.z - c.pos.z > 0.10 * q) d = q, v = &x;
    if (!v) return;
    const int n = c.quanti() - std::popcount(static_cast<std::uint16_t>(c.caduti | c.via));
    const bool arma = c.sella == Sella::mitraglia && !((c.caduti | c.via) >> 1 & 1), raffica = arma && punto(v->pos - c.pos, c.asse()) < 0.35 * d;      // la Fiat guarda all'indietro: davanti ha chi guida
    if (raffica ? std::fmod(t + c.seme % 7, 4.0) > 1.3 || altrove_.uniforme() > dt * 7.0 : n < 1 || altrove_.uniforme() > dt * 0.40 * n / 3.0) return;               // quattro su dieci sparano, un colpo ogni tre secondi; la Fiat a raffiche corte, sette colpi al secondo [S]
    int i = raffica ? 1 : static_cast<int>(altrove_.uniforme() * c.quanti()) % c.quanti();
    while ((c.caduti | c.via) >> i & 1) i = (i + 1) % c.quanti();
    const double v0 = ital ? 730 : 620;
    const V3 b = c.mondo(c.fante(i)) + V3{0, 0, 0.55}, m = v->pos + v->vel * (d / v0 * altrove_.uniforme(0.2, 1.5));
    V3 dir = unita(m - b);
    dir = unita(dir + V3{altrove_.uniforme(-1, 1), altrove_.uniforme(-1, 1), altrove_.uniforme(-1, 1)} * (raffica ? 0.022 : 0.070));
    Traccia s;
    s.c.p = b + dir, s.c.v = dir * v0, s.c.massa = ital ? 0.0105 : 0.0158, s.c.calibro = ital ? 0.0065 : 0.008, s.c.k = ital ? 0.0014 : 0.0013, s.c.sbanda = 0.3, s.vita = 1.5, s.tiratore = -2;
    colpi.push_back(s), botti.push_back({t, s.c.p, 0.003, altrove_.prossimo(), true, dir});
}

Cosa* Scena::plotone_di(const Uomo& u) {
    if (!u.staccato) return nullptr;
    for (auto& r : retrovie)
        if (r.montata && r.marcia.fanti)
            for (auto& c : r.cose)
                if (c.tipo == Arredo::plotone && c.seme == static_cast<std::uint32_t>(u.seme / 16)) return &c;
    return nullptr;
}

// Un compagno intero esce dalla fila, il più vicino a chi è a terra
int Scena::chiama_un_compagno(const Uomo& f) {
    Cosa* c = plotone_di(f);
    if (!c) return -1;
    if (c->sella != Sella::piedi && (c->scarto < 0.5 || !c->inchiodato())) return -1;      // chi pedala non torna indietro: scende solo se la colonna è ferma
    int chi = -1;
    double d = 40;
    for (int i = 0; i < c->quanti(); ++i)
        if (!((c->caduti | c->via) >> i & 1))
            if (const double q = norma(c->mondo(c->fante(i)) - f.pos); q < d) d = q, chi = i;
    return chi < 0 ? -1 : dal_plotone(*c, chi);
}

void Scena::condotta(double dt) {
    // --- le barelle: chi sta davanti, chi sta dietro, chi ci sta sopra
    for (std::size_t k = 0; k < barelle.size();) {
        Barella& b = barelle[k];
        Uomo &f = uomini[S(b.chi)], &a = uomini[S(b.capo)], &z = uomini[S(b.coda)];
        const V3 u{std::cos(b.prua), std::sin(b.prua), 0}, si{-u.y, u.x, 0};
        b.tempo += dt;
        const bool via = !f.corpo.vivo || !a.abile() || !z.abile() || !a.cammina_bene() || !z.cammina_bene();
        if (b.tappa < 3 && (via || a.paura > 0.8 || z.paura > 0.8)) {      // arriva qualcuno, o non c'è più niente da portare
            if (b.tappa == 0) b.tappa = 4;
            else b.tappa = 3, b.tempo = 0;
        }
        auto verso = [&](Uomo& x, V3 q, double passo) { x.meta = {q.x, q.y, 0}, x.ha_meta = std::hypot(q.x - x.pos.x, q.y - x.pos.y) > 0.10, x.passo_voluto = passo; if (x.fare == Fare::a_terra || x.fare == Fare::spara || x.fare == Fare::soccorre) x.imposta(Fare::fermo, 0.6); };
        const V3 pa = b.p + u * 1.28, pz = b.p - u * 1.28;
        switch (b.tappa) {
            case 0: {
                verso(a, pa, 2.2), verso(z, pz, 2.2);
                const bool pronti = std::hypot(pa.x - a.pos.x, pa.y - a.pos.y) < 0.22 && std::hypot(pz.x - z.pos.x, pz.y - z.pos.y) < 0.22;
                if (pronti) b.tappa = 1, b.tempo = 0, f.caricato(), f.assistito = true;
                else if (b.tempo > 40) b.tappa = 4;
                break;
            }
            case 1: b.quota = misto(0.10, 0.64, liscio(1.8, 3.6, b.tempo)); if (b.tempo > 3.8) b.tappa = 2, b.tempo = 0; break;
            case 2: {
                const V3 d = alle_retrovie(b.p, italiana(f.divisa));
                b.prua += std::clamp(std::remainder(std::atan2(d.y, d.x) - b.prua, 2 * PI), -0.22 * dt, 0.22 * dt);
                const double v = 0.85 * liscio(0, 1.2, b.tempo);
                b.p += u * (v * dt), b.fatti += v * dt;
                if (b.fatti > 350) b.tappa = 3, b.tempo = 0, f.sgombrato = true;
                break;
            }
            case 3: b.quota = std::min(b.quota, misto(0.64, 0.10, liscio(0, 0.9, b.tempo))); if (b.tempo > 1.0) b.tappa = 4; break;
            default: break;
        }
        if (b.tappa >= 1 && b.tappa <= 3) {
            b.p.z = terra(b.p.x, b.p.y);
            if (!f.caduto) f.pos = b.p + V3{0, 0, b.quota}, f.prua = b.prua;
            for (int l = 0; l < 2; ++l) {
                const V3 lato = si * (l ? -0.27 : 0.27) + V3{0, 0, b.quota + 0.02};
                a.stanghe[S(l)] = b.p + u * 1.12 + lato, z.stanghe[S(l)] = b.p - u * 1.12 + lato;
            }
            a.porta = z.porta = true;
            a.chino = z.chino = liscio(0.62, 0.10, b.quota) * 0.95;
            const V3 av = b.tappa == 2 ? u * 0.55 : V3{};                  // la meta sta sempre un passo più in là: il passo lo dà la barella
            for (Uomo* x : {&a, &z}) {
                const V3 q = x == &a ? pa : pz;
                const double manca = punto(q - x->pos, u);
                verso(*x, q + av, b.tappa == 2 ? std::clamp(0.85 + 1.6 * manca, 0.2, 1.8) : 0.5);
                if (b.tappa != 2) x->ha_meta = false;
                if (!x->ha_meta || b.tappa != 2) x->prua += std::clamp(std::remainder(b.prua - x->prua, 2 * PI), -3 * dt, 3 * dt);
            }
        }
        if (b.tappa == 4) {
            for (Uomo* x : {&a, &z}) x->porta = false, x->chino = 0, x->compito = Compito_t::niente, x->ha_meta = false;
            f.assistito = false, f.pos.z = terra(f.pos.x, f.pos.y);
            if (f.fare == Fare::portato) f.imposta(Fare::supino, 0.5);
            if (!f.corpo.vivo) f.sgombrato = true;
            barelle.erase(barelle.begin() + static_cast<std::ptrdiff_t>(k));
            continue;
        }
        ++k;
    }
    if ((condotta_ += dt) < 0.5) return;
    condotta_ = 0;
    // --- ognuno per sé: chi rientra nella fila, chi va a farsi medicare
    for (std::size_t i = 0; i < uomini.size(); ++i) {
        Uomo& u = uomini[i];
        if (!u.corpo.vivo || u.mezzo >= 0 || u.al_nido || u.compito == Compito_t::barella || u.fare == Fare::portato) continue;
        const bool ferito = !u.corpo.lesioni.empty();
        if (u.abile() && u.cammina_bene() && !u.a_terra() && u.allarme <= 0 && u.soccorso < 0) {
            if (ferito && (u.corpo.emorragia < 6e-4 || u.cura > 25) && stadio(u.corpo) < 3) {      // quattro feriti su dieci ce la fanno da soli
                if (u.compito != Compito_t::medicazione) u.compito = Compito_t::medicazione, u.drappello = -1, u.partenza = u.pos;
                const bool arrivato = std::hypot(u.pos.x - u.partenza.x, u.pos.y - u.partenza.y) > 600;
                u.ha_meta = !arrivato, u.meta = u.pos + alle_retrovie(u.pos, italiana(u.divisa)) * 12.0, u.passo_voluto = 0.95 - 0.35 * u.corpo.dolore;
                continue;
            }
            if (!ferito && u.staccato)
                if (const Cosa* c = plotone_di(u)) {
                    const V3 q = c->mondo(c->fante(static_cast<int>(u.seme % 16)));
                    const double d = std::hypot(q.x - u.pos.x, q.y - u.pos.y);
                    if (u.compito = Compito_t::fila; c->sella == Sella::piedi && d < 400) u.ha_meta = d > 0.4, u.meta = q + (d < 5 ? c->asse() * 1.0 : V3{}), u.passo_voluto = d > 12 ? 2.6 : std::clamp(1.2 + 0.25 * d, 1.0, 2.0);
                }
            continue;
        }
        if (!ferito || !u.a_terra() || u.sgombrato) continue;
        // --- a terra e vivo: chi va da lui?
        int suo = -1;
        for (std::size_t j = 0; j < uomini.size() && suo < 0; ++j) if (uomini[j].soccorso == static_cast<int>(i)) suo = static_cast<int>(j);
        const Cosa* c = plotone_di(u);
        const bool quieto = u.allarme <= 0 && (!c || c->paura <= 0);
        if (suo < 0 && u.corpo.emorragia > 8e-4 && (quieto || altrove_.uniforme() < 0.05)) {       // sotto il fuoco se ne alza uno ogni tanto; passato il pericolo, sempre
            if (const int k = chiama_un_compagno(u); k >= 0) uomini[S(k)].soccorso = static_cast<int>(i), uomini[S(k)].compito = Compito_t::niente;
            continue;
        }
        if (!quieto || barelle.size() >= 4 || u.corpo.emorragia > 1.5e-3 || u.corpo.orologio - static_cast<double>(u.corpo.lesioni.front().quando) < 75) continue;
        if (std::any_of(barelle.begin(), barelle.end(), [&](const Barella& b) { return b.chi == static_cast<int>(i); })) continue;
        int due[2]{-1, -1}, n = 0;                        // due interi, liberi, vicini; se mancano escono dalla fila
        for (std::size_t j = 0; j < uomini.size() && n < 2; ++j) {
            const Uomo& x = uomini[j];
            if (j != i && x.abile() && x.cammina_bene() && x.mani() > 0.8 && x.corpo.lesioni.empty() && x.mezzo < 0 && !x.al_nido && x.allarme <= 0 && x.compito != Compito_t::barella && italiana(x.divisa) == italiana(u.divisa) && (x.soccorso < 0 || x.soccorso == static_cast<int>(i)) && norma(x.pos - u.pos) < 60)
                due[n++] = static_cast<int>(j);
        }
        while (n < 2) {
            const int k = chiama_un_compagno(uomini[i]);
            if (k < 0) break;
            uomini[S(k)].allarme = uomini[S(k)].paura = 0, due[n++] = k;
        }
        if (n < 2) continue;
        for (int q : due) uomini[S(q)].compito = Compito_t::barella, uomini[S(q)].soccorso = -1, uomini[S(q)].ha_fucile = false;
        Barella b;
        const Uomo& f = uomini[i];
        const V3 giu = f.posa.s[BACINO] - f.posa.s[PETTO];
        b.chi = static_cast<int>(i), b.capo = due[0], b.coda = due[1], b.prua = f.caduto ? std::atan2(giu.y, giu.x) : f.prua, b.p = {f.centro().x, f.centro().y, 0};
        barelle.push_back(b);
        cronaca.scrivi(5001, "due portaferiti caricano un ferito sulla barella", Evento::Peso::nota);
    }
}

}  // namespace kots
