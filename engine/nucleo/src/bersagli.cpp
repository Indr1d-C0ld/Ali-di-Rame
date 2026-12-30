// Pallone, passerella, mitragliatrice a terra. Misure e ritmi [S] dove il dossier 05 non dà una fonte.

#include "nucleo/bersagli.hpp"

#include <algorithm>

#include "nucleo/scena.hpp"

namespace kots {

namespace { std::size_t S(int i) { return static_cast<std::size_t>(i); } }

// ---------------------------------------------------------------- il pallone

Pallone Pallone::alza_a(Tipo t, bool nostro, V3 ancora, double quota, std::uint64_t seme) {
    Pallone p;
    p.tipo = t, p.nostro = nostro, p.ancora = ancora, p.cavo = p.voluto = quota, p.seme = seme, p.alza = t == Tipo::drachen ? 0.52 : 0.16;
    p.pos = ancora + V3{0, 0, quota};
    return p;
}
V3 Pallone::cesta() const {
    const double dondola = 0.05 * std::sin(tempo * 0.9 + static_cast<double>(seme % 7));
    return mondo({0.05 * semi().x, 0, -0.9 * semi().z}) + V3{dondola * 6, dondola * 3, -8.0};
}

// La pallottola fa due fori da niente: non basta a sgonfiarlo. Ma attorno ai fori l'idrogeno si mescola all'aria, e lì una composizione che brucia può accenderlo:
// per questo servivano le incendiarie, e molte [F52]
bool Pallone::colpisci(const Colpo& c, double corsa, int tiratore, Ambiente& a) {
    if (giu || bruciato > 0.6) return false;
    const V3 s = semi() * misto(0.75, 1.0, gas), da = dentro(c.p), fin = dentro(c.p + unita(c.v) * corsa);
    auto fuori = [&](V3 p) { return (p.x * p.x) / (s.x * s.x) + (p.y * p.y) / (s.y * s.y) + (p.z * p.z) / (s.z * s.z) > 1; };
    if (dove == Uomo_::cesta && uomo.vivo) {                       // la cesta: un metro di vimini, e un uomo dentro
        const V3 u = cesta() + V3{0, 0, 0.45}, d = unita(c.v);
        const double lungo = std::clamp(punto(u - c.p, d), 0.0, corsa);
        if (norma(c.p + d * lungo - u) < 0.24) {
            const double v = norma(c.v), J = std::min(900.0, 0.35 * 0.5 * c.massa * v * v);
            if (const char* fine = ferisci(uomo, a.caso->uniforme() < 0.5 ? Membro::torace : Membro::gamba, 1, J, *a.caso)) uomo.vivo = false, uomo.causa = fine;
        }
    }
    if (!fuori(da) || fuori(fin)) return false;
    fori += c.calibro > 0.012 ? 6 : 2, colpito = true, allarme = std::max(allarme, 20.0);
    const double arde = arde_ancora(c.tipo, c.eta), misto_ = 1 - std::exp(-fori / 40.0);
    const double p = arde * (c.tipo == Munizione::incendiaria ? 0.11 : c.tipo == Munizione::esplosiva ? 0.5 : 0.022) * (0.04 + 0.96 * misto_) * (a.meteo ? 1 - 0.4 * liscio(0.7, 1.0, a.meteo->umido) : 1.0);
    if (fuoco <= 0 && a.caso->uniforme() < p) {
        fuoco = 0.05, da_chi = tiratore;
        if (a.cronaca) a.cronaca->scrivi(numero, "l'idrogeno prende fuoco", Evento::Peso::fine);
    }
    return true;
}
void Pallone::schegge(V3 p, double kg, Ambiente& a) {
    const double d = norma(p - pos);
    if (giu || d > 60) return;
    const int n = static_cast<int>(240 * std::cbrt(kg) * semi().x * semi().z / std::max(25.0, d * d));
    if (n > 0) fori += n, colpito = true;
    if (fuoco <= 0 && a.caso->uniforme() < 0.004 * n) fuoco = 0.05;
}
void Pallone::salta(Ambiente& a) {
    if (dove != Uomo_::cesta || !uomo.vivo) return;
    dove = Uomo_::cade, up = cesta(), uv = vel, ut = 0;
    if (a.cronaca) a.cronaca->scrivi(numero, "l'osservatore del pallone si butta col paracadute", Evento::Peso::grave);
}

void Pallone::passo(double dt, Ambiente& a, double minaccia) {
    tempo += dt;
    const V3 vento = (a.meteo ? a.meteo->vento_a(std::max(2.0, pos.z - (a.suolo ? a.suolo->in(pos.x, pos.y).quota : 0.0))) : V3{}) + a.vento;
    if (minaccia < 1900) allarme = 12;
    allarme = std::max(0.0, allarme - dt);
    // --- l'uomo: guarda, telefona, e quando il nemico viene addosso si butta. Il paracadute è già appeso fuori dalla cesta
    if (dove == Uomo_::cesta && uomo.vivo) {
        paura_ = std::max(0.0, paura_ + dt * (minaccia < 700 ? 0.40 : minaccia < 1100 ? 0.10 : -0.1)) + (fuoco > 0 ? dt * 1.6 : 0.0);
        dissangua(uomo, dt, 60);
        if (paura_ > 1 + 0.12 * static_cast<double>(seme % 10) && cesta().z > 90) salta(a);
    } else if (dove == Uomo_::cade || dove == Uomo_::vela) {
        ut += dt;
        const bool aperto = ut > 2.4;
        dove = ut > 1.2 ? Uomo_::vela : Uomo_::cade;
        const V3 w = uv - vento;
        const double k = aperto ? G0 / (5.6 * 5.6) * liscio(2.4, 3.6, ut) + 0.004 : 0.0036;
        uv += (w * (-k * norma(w)) + V3{0, 0, -G0}) * dt, up += uv * dt;
        const double q = a.suolo->in(up.x, up.y).quota;
        if (up.z < q + 0.9) {
            const double botta = -uv.z;
            up.z = q, uv = {}, dove = Uomo_::a_terra;
            if (botta > 11 && uomo.vivo) uomo.vivo = false, uomo.causa = "la caduta";
            if (a.cronaca) a.cronaca->scrivi(numero, uomo.vivo ? "l'osservatore tocca terra" : "l'osservatore è morto: " + uomo.causa, Evento::Peso::nota);
        }
    }
    if (giu) return;
    // --- l'involucro
    if (fuoco > 0) {
        fuoco = std::min(1.0, fuoco + dt * (0.12 + 0.9 * fuoco)), bruciato = std::min(1.0, bruciato + dt * 0.13 * fuoco), gas = std::max(0.0, gas - dt * 0.16 * fuoco);
        const V3 w = vel - vento;
        const double k = misto(0.030, 0.012, bruciato);            // una torcia che cade, frenata da quel che resta della tela
        const double porta = std::max(0.0, 1.0 - 2.2 * (1 - gas));
        vel += (w * (-k * norma(w)) + V3{0, 0, -G0 * (1 - porta)}) * dt, pos += vel * dt;
        alza += dt * 0.35 * fuoco * (tipo == Tipo::drachen ? 1.0 : 0.6);
        alza = std::min(alza, 1.35);
    } else {
        gas = std::max(0.0, gas - dt * 2.6e-6 * fori);             // 0,002 m³/s per foro: ci vogliono venti minuti
        if (allarme > 0) voluto = 0;                               // lo tirano giù: il verricello a motore fa quattro metri al secondo
        cavo += std::clamp(voluto - cavo, -4.0 * dt, 2.0 * dt);
        const double v = norma(vento), regge = std::clamp((gas - 0.55) / 0.45, 0.0, 1.0), piega = std::atan(v * v * 0.0045 / std::max(0.08, regge));
        const V3 via = v > 0.1 ? vento * (1 / v) : V3{};
        const double c = std::max(3.0 + semi().z, cavo * (regge > 0 ? 1.0 : 0.6)), onda = 1.6 * std::sin(tempo * 0.21 + static_cast<double>(seme % 11));
        const V3 meta = ancora + via * (c * std::sin(piega)) + V3{-via.y, via.x, 0} * onda + V3{0, 0, c * std::cos(piega)};
        vel += ((meta - pos) * 0.5 - vel * 1.3) * dt, pos += vel * dt;
        if (v > 0.5) prua += std::remainder(std::atan2(-vento.y, -vento.x) + 0.10 * std::sin(tempo * 0.17) - prua, 2 * PI) * std::min(1.0, dt * 0.4);
        const double sta = tipo == Tipo::drachen ? 0.52 : 0.16;
        alza += (sta * regge + 0.03 * std::sin(tempo * 0.4) - alza) * std::min(1.0, dt * 0.3);
    }
    const double q = a.suolo->in(pos.x, pos.y).quota;
    if (pos.z < q + semi().z * (fuoco > 0 ? 0.5 : 1.0)) {
        if (fuoco > 0 || gas < 0.55) {
            pos.z = q + semi().z * 0.3, vel = {}, giu = true;
            if (dove == Uomo_::cesta && uomo.vivo && fuoco > 0.3) uomo.vivo = false, uomo.causa = "caduto col pallone";
            if (a.cronaca) a.cronaca->scrivi(numero, fuoco > 0 ? "il pallone si schianta in fiamme" : "il pallone sgonfio tocca terra", Evento::Peso::fine);
        } else pos.z = q + semi().z, vel.z = std::max(0.0, vel.z);
    }
}

// ---------------------------------------------------------------- la passerella

Ponte Ponte::getta(V3 a, V3 b, bool nostro) {
    Ponte p;
    const int n = std::max(2, static_cast<int>(std::lround(norma(b - a) / 6.0)));
    p.a = a, p.b = b, p.nostro = nostro, p.passo = norma(b - a) / n, p.c.resize(S(n));
    return p;
}
int Ponte::rotte() const { return static_cast<int>(std::count_if(c.begin(), c.end(), [](const Campata& k) { return k.sano <= 0; })); }
bool Ponte::sopra(V3 p) const {
    const V3 d = asse(), r = p - a;
    const double l = r.x * d.x + r.y * d.y, s = -r.x * d.y + r.y * d.x;
    const int i = static_cast<int>(std::floor(l / passo));
    return std::abs(s) < mezza + 0.2 && i >= 0 && i < static_cast<int>(c.size()) && c[S(i)].sano > 0;
}
// Le barche sono di legno sottile: conta la distanza, col quadrato. Una bomba da dieci chili spezza una campata se cade entro due metri e mezzo [S]
void Ponte::onda(V3 p, double kg, double t, Ambiente& am) {
    bool prima = rotte() > 0, nuova = false;
    for (std::size_t i = 0; i < c.size(); ++i) {
        const V3 m = centro(static_cast<int>(i)), d = asse();
        const double l = std::clamp((p.x - m.x) * d.x + (p.y - m.y) * d.y, -passo / 2, passo / 2), dist = std::max(0.6, std::hypot(p.x - m.x - d.x * l, p.y - m.y - d.y * l));
        const double danno = 2.4 * std::pow(kg, 2.0 / 3) / (dist * dist);
        if (danno < 0.05 || c[i].sano <= 0) continue;
        c[i].sano -= danno;
        if (c[i].sano <= 0) c[i].sano = 0, c[i].via = t, c[i].scarto = unita(V3{m.x - p.x, m.y - p.y, 0} + V3{0.01, 0, 0}) * 1.5, nuova = true;
    }
    if (nuova && am.cronaca) am.cronaca->scrivi(numero, prima ? "salta un'altra campata del ponte" : "il ponte è interrotto", Evento::Peso::fine);
}

// ---------------------------------------------------------------- nella scena

int Scena::metti_pallone(Pallone p) {
    const double posto = terra(p.ancora) - p.ancora.z;
    p.ancora.z += posto, p.pos.z += posto;
    sgombra(p.ancora, p.ancora, 32);           // il pallone si gonfia in un prato libero
    p.numero = 3001 + static_cast<int>(palloni.size()), palloni.push_back(std::move(p));
    for (int i = 0; i < 400; ++i) palloni.back().passo(0.1, amb, 1e9);      // trova il suo posto nel vento
    return static_cast<int>(palloni.size()) - 1;
}
int Scena::metti_ponte(Ponte p) { return p.a.z = p.b.z = std::min(terra(p.a), terra(p.b)), sgombra(p.a, p.b, 7), p.numero = 4001 + static_cast<int>(ponti.size()), ponti.push_back(std::move(p)), static_cast<int>(ponti.size()) - 1; }
int Scena::metti_nido(V3 p, bool nostro, double prua, std::uint64_t seme) {
    sgombra(p, p, 9);
    Nido n;
    n.pos = {p.x, p.y, terra(p.x, p.y)}, n.nostro = nostro, n.prua = prua, n.attesa = 0.5 + 0.1 * static_cast<double>(seme % 9);
    for (int k = 0; k < 2; ++k) {
        Uomo u(nostro ? Divisa::fante_it : Divisa::fante_au, seme * 31 + static_cast<std::uint64_t>(k));
        u.zaino = false, u.ha_fucile = false, u.al_nido = true;
        n.chi[S(k)] = metti_uomo(std::move(u), n.pos + V3{-0.8 * std::cos(prua), -0.8 * std::sin(prua), 0}, prua);
    }
    nidi.push_back(n);
    return static_cast<int>(nidi.size()) - 1;
}

// Chi serve la mitragliatrice: uno seduto dietro le impugnature, l'altro in ginocchio che accompagna il nastro. Sparano a chi è a tiro, male, e si abbassano quando piove piombo
void Scena::serve_nidi(double dt) {
    for (auto& n : nidi) {
        const Velivolo* v = nullptr;
        double d = 1150;
        if (a_caccia)
            for (const auto& c : corpi)
                if (!c.rottame && !c.fermo && !c.a_terra && e_italiana(c.scheda().nazione) != n.nostro)
                    if (const double q = norma(c.pos - n.pos); q < d && q < 200 + 1000 * chiaro(c, 0) && c.pos.z - n.pos.z > 0.12 * q && (!amb.meteo || meteo.velo(n.pos, c.pos) < 0.8)) d = q, v = &c;
        Uomo &tira = uomini[S(n.chi[0])], &nastro = uomini[S(n.chi[1])];
        if (!tira.abile() && nastro.abile()) std::swap(n.chi[0], n.chi[1]);          // l'altro prende il posto
        Uomo &u = uomini[S(n.chi[0])], &w = uomini[S(n.chi[1])];
        for (std::size_t k = impatti.size() > 40 ? impatti.size() - 40 : 0; k < impatti.size(); ++k)
            if (t - impatti[k].t < dt * 1.5 && norma(impatti[k].p - n.pos) < 5) n.tregua = std::max(n.tregua, 1.6 + 0.2 * static_cast<double>(u.seme % 9));
        n.tregua = std::max(0.0, n.tregua - dt), n.ricarica = std::max(0.0, n.ricarica - dt);
        const bool giu = n.tregua > 0;
        double pr = n.prua, el = 0.35;
        V3 mira = n.pos + V3{std::cos(n.prua), std::sin(n.prua), 0.3} * 50;
        if (v) {
            const V3 r = v->pos - n.pos;
            mira = v->pos + v->vel * (d / 640) + V3{0, 0, 0.5 * G0 * (d / 640) * (d / 640)};
            n.err = n.err * 0.985 + V3{caso.uniforme(-1, 1), caso.uniforme(-1, 1), caso.uniforme(-1, 1)} * (d * 0.0230 * n.imprecisa);   // l'anticipo a occhio su chi passa a cinquanta metri al secondo: otto metri di errore ogni cento [S]
            const V3 m = mira + n.err - n.bocca();
            pr = std::atan2(m.y, m.x), el = std::clamp(std::atan2(m.z, std::hypot(m.x, m.y)), -0.1, 1.25), mira = v->pos, (void)r;
        }
        if (u.abile() && !giu) n.prua += std::clamp(std::remainder(pr - n.prua, 2 * PI), -1.1 * dt, 1.1 * dt), n.alzo += std::clamp(el - n.alzo, -0.8 * dt, 0.8 * dt);
        const V3 av{std::cos(n.prua), std::sin(n.prua), 0}, si{-av.y, av.x, 0}, m = n.pos + V3{0, 0, 0.78};
        auto posa = [&](Uomo& x, bool spara) {
            if (x.caduto || !x.corpo.vivo) return;
            Intento i;
            i.prua = spara ? n.prua : n.prua - 1.25, i.sguardo = unita(mira - x.pos - V3{0, 0, 1});
            const V3 base = spara ? n.pos - av * 0.62 : n.pos + si * 0.62 + av * 0.10;
            i.bacino = base + V3{0, 0, giu ? 0.20 : spara ? 0.30 : 0.42}, i.inclina = giu ? 0.95 : spara ? 0.22 : 0.30;
            if (spara) {
                const V3 dietro = m - n.canna() * 0.34;
                i.mano = {dietro + si * 0.09, dietro - si * 0.09}, i.piede = {n.pos + av * 0.16 + si * 0.34, n.pos + av * 0.16 - si * 0.34};
            } else i.mano = {m + si * 0.16 + V3{0, 0, 0.02}, m + si * 0.36 + V3{0, 0, -0.20}}, i.piede = {base - av * 0.30 + si * 0.20, base + av * 0.24 + si * 0.10};
            x.guarda = mira, x.vel_mezzo = {}, x.imposta(Fare::ruolo, 0.4), x.da_fuori = i;
        };
        posa(u, true), posa(w, false);
        if (!u.abile() || giu || n.ricarica > 0 || !v || d > 950) { n.raffica = 0; continue; }
        const V3 verso = unita(mira + v->vel * (d / 640) - n.bocca());
        if (n.raffica <= 0) {
            if ((n.attesa -= dt) <= 0 && punto(verso, n.canna()) > 0.985) n.raffica = caso.uniforme(0.7, 1.8), n.attesa = caso.uniforme(0.9, 2.4);
            continue;
        }
        n.raffica -= dt, n.sbaglia += dt * (w.abile() ? 8.0 : 5.0);                   // cinquecento colpi al minuto; da solo si fa peggio
        while (n.sbaglia >= 1) {
            n.sbaglia -= 1;
            Traccia s;
            const V3 dir = unita(n.canna() + V3{caso.uniforme(-1, 1), caso.uniforme(-1, 1), caso.uniforme(-1, 1)} * 0.007);
            s.c.p = n.bocca(), s.c.v = dir * (n.nostro ? 640 : 610), s.c.massa = n.nostro ? 0.0105 : 0.0158, s.c.calibro = n.nostro ? 0.0065 : 0.008;
            s.c.k = n.nostro ? 0.0014 : 0.0013, s.c.sbanda = 0.3;
            s.c.tipo = n.colpi % 6 == 0 ? Munizione::tracciante : Munizione::ordinaria, s.vita = 1.9, s.tiratore = -4;
            colpi.push_back(s), ++n.sparati;
            if (n.sparati % 2) botti.push_back({t, s.c.p, 0.003, caso.prossimo(), true, dir});
            if (--n.colpi <= 0) n.colpi = 250, n.ricarica = w.abile() ? 6 : 14, n.raffica = 0;
            if (n.raffica <= 0) break;
        }
    }
}

// Bombe, granate e fiamme sulle cose del campo: un fusto preso da una tracciante fa quel che farebbe
// Una catasta di granate: finché brucia la cassa si può scappare, poi salta tutta insieme
void Scena::salta(Cosa& c) {
    c.rotta = 1, c.bruciato = 1, c.fuoco = 0.35;
    botti.push_back({t, c.pos + V3{0, 0, 1.2}, 60 + 0.6 * (c.seme % 100), c.seme, false, {}});
    cronaca.scrivi(5001, "salta una catasta di munizioni", Evento::Peso::grave);
}

// Le retrovie. I dadi sono loro: che ci siano o no, la missione resta la stessa
void Scena::popola(int giorno, const std::vector<V3>& libero) {
    retrovie = retrovie_del(Teatro::piave(), std::max(0, giorno));
    std::erase_if(retrovie, [&](const Retrovia& r) { return std::any_of(libero.begin(), libero.end(), [&](V3 q) { return std::hypot(q.x - r.p.x, q.y - r.p.y) < r.raggio + 170; }); });
}
void Scena::popola(std::vector<Retrovia> r, const std::vector<V3>& libero) {
    retrovie = std::move(r);
    std::erase_if(retrovie, [&](const Retrovia& x) { return std::any_of(libero.begin(), libero.end(), [&](V3 q) { return std::hypot(q.x - x.p.x, q.y - x.p.y) < x.raggio + 170; }); });
}
void Scena::guerra(const std::vector<Tiro>& o, const std::vector<Convoglio>& convogli) {
    ordini = o, letto_ = 0, aperti_.clear();
    const double adesso = ora();
    for (const auto& c : convogli) {
        const double passo_ = c.posto(), coda = c.sparsi ? 55.0 * (c.carri / 4) : passo_ * c.carri;
        if (c.via.size() < 2 || c.arriva() + coda / c.vel / 3600 < adesso - 0.4 || c.parte > adesso + 4) continue;
        Retrovia r;
        r.tipo = Retro::convoglio, r.nostra = c.nostra, r.quanti = c.carri, r.raggio = coda / 2 + 8, r.seme = static_cast<std::uint32_t>(static_cast<std::uint64_t>(c.da) * 2654435761u >> 7) + static_cast<std::uint32_t>(c.parte * 1000);
        r.marcia = {c.via, (c.parte - adesso) * 3600 + t, c.vel, c.treno, c.motori, c.vuoto, -1, c.fanti, c.sparsi, c.fanti && !c.sparsi, c.sella};
        if (c.sparsi) r.raggio = std::max(r.raggio, 150.0);
        r.p = c.via.front(), r.prua = 0;
        retrovie.push_back(std::move(r));
    }
}

// Chi è in marcia va avanti finché può. Un carro a pezzi in mezzo alla strada ferma chi gli sta dietro; un treno colpito si ferma tutto
void Scena::marcia(double dt) {
    for (auto& r : retrovie) {
        if (r.montata)
            for (std::size_t i = 0; i < r.cose.size(); ++i) {
                auto& c = r.cose[i];
                if (c.tipo == Arredo::piazzola) c.rinculo = std::max(0.0, c.rinculo - dt / (c.pezzo == Pezzo::c149_35 ? 3.2 : 0.9)), c.paura = std::max(0.0, c.paura - dt);
                if (c.tipo == Arredo::plotone) {
                    c.paura = std::max(0.0, c.paura - dt);
                    if (c.via & ~c.caduti)                   // chi si è staccato dalla fila e poi è stato preso davvero
                        for (const auto& u : uomini)
                            if (u.staccato && u.seme / 16 == c.seme && (!u.corpo.vivo || !u.corpo.lesioni.empty()) && !(c.caduti >> (u.seme % 16) & 1)) c.cade(static_cast<int>(u.seme % 16));
                    if (!c.a_piedi()) continue;
                    if (c.paura > 0) fucileria(c, r.nostra, dt);
                    for (const auto& v : corpi) {            // solo chi viene loro addosso basso, e non è dei loro
                        if (v.lontano || v.a_terra || alto(v.pos) > 140 || e_italiana(v.scheda().nazione) == r.nostra) continue;
                        const V3 l = c.pos - v.pos;
                        const double d = std::hypot(l.x, l.y);
                        if (d < 420 && punto(l, v.vel) > 0.75 * d * norma(v.vel) && altrove_.uniforme() < dt * 1.1) c.paura = std::max(c.paura, altrove_.uniforme(10, 24));
                    }
                    if (!c.sparsi) c.scarto += std::clamp((((c.paura > 0 && !c.tira_dritto()) || c.inchiodato()) && alto(c.pos) < 0.3 ? 1.0 : 0.0) - c.scarto, -0.30 * dt, 1.3 * dt);      // sul ponte non c'è dove buttarsi
                    continue;
                }
                if (!c.bestie()) continue;
                c.paura = std::max(0.0, c.paura - dt);
                if (!c.ferite.empty()) curano(c, dt);
                if (c.rotta > 0.6) continue;
                for (const auto& v : corpi) {                // un motore che arriva basso
                    if (v.lontano || v.a_terra || alto(v.pos) > 70) continue;
                    const double d = std::hypot(v.pos.x - c.pos.x, v.pos.y - c.pos.y);
                    if (d < 90 && altrove_.uniforme() < dt * 1.2 * (1 - d / 110) && r.spaventa(i, altrove_.uniforme(6, 16), altrove_)) cronaca.scrivi(5001, "i cavalli hanno preso paura: un carro si rovescia nel fosso", Evento::Peso::grave);
                }
                c.scarto += std::clamp((c.paura > 0 ? 1.0 : 0.0) - c.scarto, -0.35 * dt, 1.6 * dt);
                if (c.paura > 0) c.fase += dt * (0.55 + 0.35 * std::sin(t * 2.1 + static_cast<double>(i)));      // pestano sul posto
            }
        if (r.tipo != Retro::convoglio) continue;
        const V3 qui = corpi.empty() ? r.p : corpi[0].pos;      // senza nessuno in volo (le figure del libro) si marcia lo stesso
        auto& m = r.marcia;
        double tutta = 0;
        for (std::size_t i = 0; i + 1 < m.via.size(); ++i) tutta += norma(m.via[i + 1] - m.via[i]);
        if (m.avanti < 0 || !r.montata) m.avanti = (t - m.parte) * m.vel;
        if (m.avanti < 0) continue;
        auto dove = [&](double s, double& prua) {
            const V3 u0 = unita(m.via[1] - m.via[0]);
            if (s <= 0) { prua = std::atan2(u0.y, u0.x); return m.via[0] + u0 * s; }
            for (std::size_t i = 0; i + 1 < m.via.size(); ++i) {
                const V3 l = m.via[i + 1] - m.via[i];
                const double n = norma(l);
                if (s > n && i + 2 < m.via.size()) { s -= n; continue; }
                prua = std::atan2(l.y, l.x);
                return m.via[i] + unita(l) * std::min(s, n);
            }
            return m.via.back();
        };
        double g = 0;
        r.p = dove(std::min(m.avanti, tutta) - r.raggio + 8, g), r.prua = g;
        const double d = std::hypot(r.p.x - qui.x, r.p.y - qui.y);
        const bool arrivata = m.avanti >= tutta;
        if (!r.montata) {
            if (d > (m.fanti ? 5000 : 7000) || (arrivata && m.avanti > tutta + 900 * m.vel)) continue;
            r.monta(Teatro::piave(), campagna);
            for (const auto& c : r.cose) crateri.spiana(c.pos, c.pos, std::hypot(c.semi.x, c.semi.y));
        } else if (d > (m.fanti ? 6500 : 9500) && !r.arde && r.fuori() == r.gia && !r.uomini_a_terra()) {      // lontana e intera: si smonta, e la si ritrova dove sarà
            r.montata = false, r.cose.clear(), r.dietro.clear(), r.di_lato.clear();
            continue;
        }
        const bool guasto = r.fuori() > 0;
        double corsa = m.vel;
        if (m.treno && crateri.quanti()) {                // un binario saltato: il macchinista frena, e aspetta il genio
            double g0 = 0;
            const V3 a = dove(std::min(m.avanti, tutta), g0), u{std::cos(g0), std::sin(g0), 0};
            if (const Cratere* c = crateri.davanti(a, u, 110, 0.9, 0.6)) corsa *= std::clamp(((c->p.x - a.x) * u.x + (c->p.y - a.y) * u.y - c->r - 12) / 80, 0.0, 1.0);
        }
        if (!arrivata && !(m.treno && guasto)) m.avanti += corsa * dt;
        if (m.treno && guasto) continue;
        if (!m.treno && r.di_lato.size() != r.cose.size()) r.di_lato.assign(r.cose.size(), 0.0);
        if (m.sparsi) {                                   // a balzi: di corsa per ventisei metri, poi giù, mentre si alza chi sta accanto [S]
            for (std::size_t i = 0; i < r.cose.size(); ++i) {
                auto& c = r.cose[i];
                if (c.inchiodato() && c.scarto >= 1) continue;
                const double giro = 26, corre = 9, mio = m.avanti + 7.3 * static_cast<double>(i % 4) + 13.0 * static_cast<double>(i / 4), dentro = std::fmod(mio, giro);
                if ((c.paura > 0 || c.inchiodato()) && !arrivata) r.dietro[i] += m.vel * dt;
                double prua = 0;
                const double s = std::min(tutta, mio - dentro + std::min(dentro / corre, 1.0) * giro - (mio - m.avanti)) - r.dietro[i];
                const V3 prima = c.pos;
                const V3 q = dove(s, prua);
                c.prua = prua, c.pos = giu(q + c.fianco() * r.di_lato[i]);
                const double fatti = std::hypot(c.pos.x - prima.x, c.pos.y - prima.y);
                const bool su = c.paura <= 0 && !c.inchiodato() && !arrivata && dentro < corre;
                c.fase += std::min(1.0, fatti), c.scarto += std::clamp((su ? 0.0 : 1.0) - c.scarto, -2.0 * dt, 2.0 * dt);
            }
            continue;
        }
        double avanti = 1e18, spazio = 0;                 // di chi precede, se è fermo per sempre
        for (std::size_t i = 0; i < r.cose.size(); ++i) {
            auto& c = r.cose[i];
            const bool fanti = c.tipo == Arredo::plotone, rotta = fanti ? c.inchiodato() : c.rotta > 0.6 || c.bruciato > 0.4 || c.fuoco > 0.35;      // chi ha dei caduti si ferma lì
            const Ponte* sul = nullptr;                   // un ponte sotto i piedi, o la campata che manca due passi più in là
            bool manca = false;
            if (m.ponte)
                for (const auto& k : ponti) {
                    const V3 q = c.pos - k.a, d_ = k.asse();
                    const double l = punto(q, d_), lato = std::abs(q.x * d_.y - q.y * d_.x), lungo = norma(k.b - k.a);
                    if (lato > 4 || l < -9 || l > lungo + 3) continue;
                    if (l > -2.6 && l < lungo + 2.6) sul = &k;
                    const V3 poi = k.a + d_ * (l + 5.0);
                    manca = l + 5.0 > 0 && l + 5.0 < lungo && !k.sopra(poi);
                }
            const bool ferma = !rotta && ((c.paura > 0 && (c.bestie() || (fanti && !c.tira_dritto() && alto(c.pos) < 0.3))) || (fanti && c.scarto > 0.3) || manca);
            if ((rotta || ferma) && !arrivata) r.dietro[i] += m.vel * dt;
            double s = std::min(m.avanti, tutta) - r.dietro[i];
            if (s > avanti - spazio) r.dietro[i] += s - (avanti - spazio), s = avanti - spazio;
            if (rotta || ferma || avanti < 1e17) avanti = s, spazio = m.treno ? 9.8 : m.motori ? 10.0 : c.tipo == Arredo::soma ? 3.8 : c.sella == Sella::bici ? 22.0 : fanti ? 6.4 : 8.5;
            if (rotta) continue;
            double p0 = 0, p1 = 0;
            const V3 a = dove(s - 2.5, p0), b = dove(s + 2.5, p1), v = b - a, prima = c.pos;
            c.pos = dove(s, p0), c.prua = norma(v) > 0.5 ? std::atan2(v.y, v.x) : p0;
            if (fanti) {
                if (!sul) c.pos += V3{std::sin(c.prua), -std::cos(c.prua), 0} * (c.sella == Sella::moto ? 0.1 : 1.3);      // il portaordini va in mezzo alla strada, fra chi sale e chi scende
                c.pos.z = sul ? sul->a.z + sul->piano : terra(c.pos) - (m.ponte && Teatro::piave().terreno(c.pos.x, c.pos.y) == Terreno::acqua ? 0.55 : 0.0);      // sulle tavole; negli altri rami, a guado
            } else if (!m.treno) c.pos += V3{std::sin(c.prua), -std::cos(c.prua), 0} * (1.3 + 1.5 * c.scarto);      // tengono la destra; chi ha paura scarta verso il fosso
            if (!m.treno && !sul && crateri.quanti()) {          // la strada è bucata: ci si gira attorno passando sul campo, piano, uno per volta
                const V3 u{std::cos(p0), std::sin(p0), 0}, qui_ = c.pos;
                double scansa = 0;
                if (const Cratere* q = crateri.davanti(qui_ - u * 5.5, u, 13, 1.3, 0.55)) {
                    const double centro = (q->p.y - qui_.y) * u.x - (q->p.x - qui_.x) * u.y, largo = 1.2 * q->r * q->lungo + (fanti ? 1.4 : 1.2), da_qua = centro - largo, di_la = centro + largo;
                    scansa = std::abs(da_qua) < std::abs(di_la) + 0.8 ? da_qua : di_la;      // tengono la destra
                }
                double& ora_ = r.di_lato[i];
                ora_ += std::clamp(scansa - ora_, -0.55 * m.vel * dt, 0.55 * m.vel * dt);
                if (std::abs(scansa - ora_) > 0.1 && !arrivata) r.dietro[i] += (m.motori ? 0.6 + 0.3 * std::clamp(meteo.fango, 0.0, 1.0) : 0.6) * m.vel * dt;      // un autocarro fuori dalla massicciata, col fango, arranca
                c.pos += V3{-u.y, u.x, 0} * ora_;
                if (std::abs(scansa - ora_) > 0.1) c.prua += std::clamp(scansa - ora_, -0.35, 0.35);
                if (fanti) c.pos.z = terra(c.pos);
            }
            if (!fanti) c.pos.z = sul ? std::max(terra(c.pos), sul->a.z + sul->piano) : terra(c.pos);
            c.prua -= 0.32 * c.scarto;
            c.fase += std::min(1.0, std::hypot(c.pos.x - prima.x, c.pos.y - prima.y));
            if (!m.vuoto && !m.treno && c.fuoco > 0.6) salta(c);
        }
        if (!r.cose.empty()) {                            // il centro sta dove la colonna è davvero: chi si è fermato resta indietro sull'orario
            const V3 capo = r.cose.front().pos, fondo = r.cose.back().pos;
            r.p = (capo + fondo) * 0.5, r.raggio = std::max(r.raggio, 0.5 * std::hypot(capo.x - fondo.x, capo.y - fondo.y) + 8);
        }
    }
}

// Gli ordini di oggi, quando viene la loro ora: la vampa alla batteria, i secondi di volo, lo scoppio dov'era diretta
void Scena::spara_gli_ordini() {
    const V3 qui = corpi[0].pos;
    const double adesso = ora();
    auto lontano = [&](V3 p) { return std::hypot(p.x - qui.x, p.y - qui.y); };
    for (; letto_ < ordini.size() && ordini[letto_].ora <= adesso; ++letto_) {
        const Tiro& o = ordini[letto_];
        if (o.fine() < adesso) continue;
        Fuoco_ f;
        f.quale = letto_, f.fatti = static_cast<int>(o.colpi * std::clamp((adesso - o.ora) / std::max(0.01, o.minuti / 60), 0.0, 1.0)), f.prossimo = t + altrove_.uniforme(0, 3);
        if ((adesso - o.ora) * 3600 > 15) f.fatti -= f.fatti % o.pezzi, f.prossimo = t + altrove_.uniforme(0, o.minuti * 60 * o.pezzi / std::max(1, o.colpi));      // si arriva a tiro cominciato: ognuna è a metà della sua cadenza, non tutte alla prima salva
        for (std::size_t i = 0; i < retrovie.size(); ++i) if (retrovie[i].chi == o.chi) f.retro = static_cast<int>(i);
        aperti_.push_back(f);
    }
    for (auto& f : aperti_) {
        const Tiro& o = ordini[f.quale];
        if (t < f.prossimo) continue;
        const double salva = o.minuti * 60 * o.pezzi / std::max(1, o.colpi);
        if (lontano(o.da) > 13000 && lontano(o.su) > 13000) {      // troppo lontano per vederlo: spara lo stesso, e quando ci si arriva è al punto giusto
            f.fatti = static_cast<int>(o.colpi * std::clamp((adesso - o.ora) / std::max(0.01, o.minuti / 60), 0.0, 1.0)), f.fatti -= f.fatti % o.pezzi, f.prossimo = t + altrove_.uniforme(0.5, 1.0) * std::clamp(salva, 2.0, 60.0);
            continue;
        }
        const int n = f.fatti++ % o.pezzi;
        f.prossimo = t + (n == o.pezzi - 1 ? std::max(1.0, salva - 1.1 * (o.pezzi - 1)) * altrove_.uniforme(0.8, 1.2) : altrove_.uniforme(0.5, 1.7));
        bool parte = true;
        if (f.retro >= 0 && lontano(o.da) < 8500) {
            auto& r = retrovie[static_cast<std::size_t>(f.retro)];
            ++r.tiri;
            int k = 0, buoni = 0;
            const auto serve = [](const Cosa& c) { return c.tipo == Arredo::piazzola && c.rotta < 0.6 && c.paura <= 0; };      // coi serventi ai ricoveri il pezzo tace
            for (const auto& c : r.cose) buoni += serve(c);
            if (r.montata) parte = buoni > 0;
            for (auto& c : r.cose)
                if (serve(c) && k++ == n % std::max(1, buoni)) {
                    const V3 dir = c.dove_spara();
                    c.rinculo = 1;
                    botti.push_back({t, c.volata(), o.kg > 2 ? 2.2 : 0.6, static_cast<std::uint64_t>(r.seme) + static_cast<std::uint64_t>(r.tiri), true, dir});
                    break;
                }
        }
        if (parte && lontano(o.su) < 9000) {
            in_arrivo.push_back({t + o.volo(), sparsa(o.su, o.arrivo(), o.largo, altrove_), o.kg, o.arrivo(), o.kg > 2 && altrove_.uniforme() < 0.45});
        }
    }
    std::erase_if(aperti_, [&](const Fuoco_& f) { return f.fatti >= ordini[f.quale].colpi || ordini[f.quale].fine() + 0.02 < adesso; });
    for (std::size_t i = 0; i < in_arrivo.size();) {
        if (in_arrivo[i].t > t) { ++i; continue; }
        const Arrivo a = in_arrivo[i];
        in_arrivo[i] = in_arrivo.back(), in_arrivo.pop_back();
        if (std::hypot(a.p.x - qui.x, a.p.y - qui.y) < 9500) granata({a.p.x, a.p.y, amb.suolo->in(a.p.x, a.p.y).quota}, a.kg, -1, a.v, a.ritardo), ++cadute_vicine;
    }
}

void Scena::retro(double dt) {
    marcia(dt);
    if (corpi.empty()) return;
    if (!ordini.empty()) spara_gli_ordini();
    const V3 qui = corpi[0].pos;
    bool una = false;
    for (auto& r : retrovie) {
        const double d = std::hypot(r.p.x - qui.x, r.p.y - qui.y);
        if (d > 8500) continue;
        if (r.tipo == Retro::convoglio) continue;
        if (!r.montata) {
            if (una) continue;
            una = true, r.monta(Teatro::piave(), campagna);
            for (const auto& c : r.cose) crateri.spiana(c.pos, c.pos, std::hypot(c.semi.x, c.semi.y));
        }
        if (r.tipo != Retro::batteria || r.finta || !ordini.empty()) continue;
        if (r.spara_a < 0) r.spara_a = t + altrove_.uniforme(4, 420);
        if (t < r.spara_a) continue;
        const int n = r.tiri++ % r.quanti;             // la salva: un pezzo dopo l'altro
        r.spara_a = t + (n == r.quanti - 1 ? altrove_.uniforme(70, 380) : altrove_.uniforme(0.5, 1.7));
        int k = 0;
        for (auto& c : r.cose)
            if (c.tipo == Arredo::piazzola && k++ == n && c.rotta < 0.6 && c.paura <= 0) {
                const V3 dir = c.dove_spara();
                c.rinculo = 1;
                botti.push_back({t, c.volata(), bocca_di(c.pezzo).pesante ? 2.2 : 0.6, static_cast<std::uint64_t>(r.seme) + static_cast<std::uint64_t>(r.tiri), true, dir});
                break;
            }
    }
}

void Scena::cose(double dt) {
    bool ancora = true;
    for (auto& b : basi) arde(b.cose, ancora, dt);
    for (auto& r : retrovie) if (r.arde) arde(r.cose, r.arde, dt);
}
void Scena::arde(std::vector<Cosa>& gruppo, bool& ancora, double dt) {
        bool brucia = false;
        for (const auto& c : gruppo) brucia |= c.fuoco > 0;
        ancora = brucia;
        if (!brucia) return;
        for (auto& c : gruppo) {
            if (c.fuoco <= 0) continue;
            const bool grande = c.tipo == Arredo::hangar || c.tipo == Arredo::tenda || c.tipo == Arredo::conica || c.tipo == Arredo::tendina || c.tipo == Arredo::rete || c.tipo == Arredo::corsia;
            if (c.tipo == Arredo::mucchio && c.bruciato < 0.9 && (c.fuoco > 0.55 || c.rotta > 0.7)) { salta(c); continue; }
            if (c.tipo == Arredo::fusto && c.fuoco > 0.75 && altrove_.uniforme() < dt * (vuoto(c) ? 0.16 : 0.055)) { scoppia_fusto(c); continue; }      // in venti secondi, o mai: dipende da dove lambisce
            const double umido = meteo.pioggia_a(c.pos) > 0.1 ? 0.5 : 1.0;
            c.fuoco = c.bruciato < 0.85 ? std::min(1.0, c.fuoco + dt * (c.tipo == Arredo::fusto ? 0.5 : 0.09) * umido) : std::max(0.0, c.fuoco - dt * 0.03);
            c.bruciato = std::min(1.0, c.bruciato + dt * c.fuoco * (c.tipo == Arredo::hangar ? 0.012 : c.tipo == Arredo::tenda || c.tipo == Arredo::corsia ? 0.028 : c.tipo == Arredo::villa || c.tipo == Arredo::barchessa ? 0.006 : grande ? 0.055 : c.tipo == Arredo::fusto ? 0.02 : 0.016));
            if (grande || c.tipo == Arredo::baracca) c.rotta = std::max(c.rotta, liscio(0.45, 0.95, c.bruciato));
        }
}
// Quello che un'incendiaria ha attorno prende: la benzina subito, la tela presto, il legno se insiste, la terra e i sacchi mai
void Scena::incendiarie(double dt) {
    for (auto& i : incendi) {
        if (i.che != Incendio::Che::termite) continue;                                   // benzina ed erba: contagio()
        const double k = i.forza(t) * (meteo.pioggia_a(i.p) > 0.1 ? 0.6 : 1.0);
        if (k < 0.05) continue;
        if (altrove_.uniforme() < dt * 0.10 * k) accendi_casa(i.p, 0.10);
        gruppi(i.p, 480, [&](std::vector<Cosa>& gruppo, bool& ancora) {
            for (auto& c : gruppo) {
                if (c.fuoco > 0 || c.bruciato > 0.3 || c.rotta >= 1) continue;
                double facile = 0;
                switch (c.tipo) {
                    case Arredo::fusto: facile = 0.40; break;
                    case Arredo::tenda: case Arredo::corsia: case Arredo::conica: case Arredo::tendina: case Arredo::rete: facile = 0.30; break;
                    case Arredo::hangar: facile = 0.22; break;
                    case Arredo::baracca: case Arredo::autolettiga: case Arredo::traino: case Arredo::autocarro: case Arredo::carro: case Arredo::cassa: case Arredo::catasta: facile = 0.12; break;
                    case Arredo::mucchio: case Arredo::vagone: facile = 0.09; break;
                    default: continue;
                }
                const V3 r{i.p.x - c.pos.x, i.p.y - c.pos.y, 0};
                const double d = std::hypot(std::max(0.0, std::abs(punto(r, c.asse())) - c.semi.x), std::max(0.0, std::abs(punto(r, c.fianco())) - c.semi.y));
                if (d > i.r + 1.6 || caso.uniforme() > dt * facile * k * (1 - 0.6 * d / (i.r + 1.6))) continue;
                c.fuoco = 0.08, ancora = true;
                cronaca.scrivi(5001, c.tipo == Arredo::hangar ? "l'incendiaria ha preso un hangar" : c.tipo == Arredo::mucchio ? "l'incendiaria ha preso una catasta di munizioni" : c.tipo == Arredo::vagone ? "l'incendiaria ha preso un vagone" : c.tipo == Arredo::carro ? "l'incendiaria ha preso un carro" : c.tipo == Arredo::fusto ? "l'incendiaria ha preso la benzina" : "l'incendiaria ha preso", Evento::Peso::fine);
            }
        });
        for (auto& v : corpi)
            if (!v.lontano && !v.rottame && v.a_terra && v.fuoco_massimo() <= 0 && norma(V3{v.pos.x - i.p.x, v.pos.y - i.p.y, 0}) < i.r + 0.6 * v.raggio() && caso.uniforme() < dt * 0.12 * k) v.sveglia(), v.incendia(v.id.fus, 0.35);
    }
}
void Scena::sulla_croce(V3 p, bool mezzo, bool bomba) {
    if (tira_ < 0) return;
    auto k = std::find_if(croci.begin(), croci.end(), [&](const Croce& q) { return q.chi == tira_ && q.mezzo == mezzo; });
    if (k == croci.end()) croci.push_back({tira_, 0, 0, p, mezzo}), k = croci.end() - 1;
    ++(bomba ? k->bombe : k->pallottole);
}
void Scena::scoppio_sulle_cose(V3 p, double kg) {
    da_te(p);
    bool croce_ = false;
    for (auto& k : ponti) k.onda(p, kg, t, amb);
    for (auto& k : palloni) k.schegge(p, kg, amb);
    gruppi(p, 480, [&](std::vector<Cosa>& gruppo, bool& ancora) {
        for (auto& c : gruppo) {
            if (c.tipo == Arredo::telo || c.rotta >= 1) continue;
            if (c.tipo == Arredo::plotone) {
                const double lontana = std::hypot(p.x - c.pos.x, p.y - c.pos.y);
                if (lontana < 45 + 45 * std::cbrt(kg)) c.paura = std::max(c.paura, altrove_.uniforme(12, 35));
                if (lontana > c.raggio() + 12 * std::cbrt(kg)) continue;
                for (int i = 0; i < c.quanti(); ++i) {
                    const double r_ = std::max(0.5, norma(c.mondo(c.fante(i)) - V3{p.x, p.y, 0})) / std::cbrt(kg);      // schegge: chi è steso ne prende un terzo [S]
                    const V3 q = c.mondo(c.fante(i));
                    const bool conca = r_ > 1.5 && crateri.dentro(q.x, q.y);                              // chi è in una buca vecchia ha la terra fra sé e lo scoppio
                    if (!((c.caduti | c.via) >> i & 1) && altrove_.uniforme() < std::min(1.0, 5.5 / (r_ * r_)) * (c.steso(i) ? 0.35 : 1.0) * (conca ? 0.3 : 1.0)) {
                        const bool dentro = !c.steso(i);
                        if (const int chi = dal_plotone(c, i); chi >= 0) scoppio_su_uno(S(chi), p, kg, dentro);
                        c.cade(i);
                    }
                }
                continue;
            }
            if (c.bestie() && c.rotta <= 0.6 && std::hypot(p.x - c.pos.x, p.y - c.pos.y) < 25 + 35 * std::cbrt(kg)) {
                const bool nuova = c.paura <= 0;
                c.paura = std::max(c.paura, altrove_.uniforme(12, 40));
                if (nuova && c.tipo == Arredo::traino && altrove_.uniforme() < 1 / 12.0) c.rotta = 0.7, cronaca.scrivi(5001, "i cavalli hanno preso paura: un carro si rovescia nel fosso", Evento::Peso::grave);
            }
            if (c.tipo == Arredo::piazzola && kg > 0.25 && std::hypot(p.x - c.pos.x, p.y - c.pos.y) < 22 + 26 * std::cbrt(kg)) c.paura = std::max(c.paura, altrove_.uniforme(25, 60));      // giù nei ricoveri
            const double d = std::max(0.8, norma(V3{p.x - c.pos.x, p.y - c.pos.y, 0}) - 0.7 * std::max(c.semi.x, c.semi.y));
            const double danno = 5.5 * std::pow(kg, 2.0 / 3) / (d * d) * (c.tipo == Arredo::hangar ? 0.35 : c.tipo == Arredo::baracca ? 0.6 : c.tipo == Arredo::piazzola || c.tipo == Arredo::fossa || c.tipo == Arredo::ricovero ? 0.30 : c.tipo == Arredo::vagone ? 0.45 : c.tipo == Arredo::locomotiva ? 0.15 : c.tipo == Arredo::villa || c.tipo == Arredo::barchessa ? 0.05 : c.tipo == Arredo::autolettiga ? 0.7 : c.tipo == Arredo::mucchio ? 0.34 : 1.0), prima = c.rotta;
            if (c.bestie()) scoppio_sulle_bestie(c, p, kg);
            if (danno < 0.04) continue;
            if (c.croce && !croce_) croce_ = true, sulla_croce(c.pos, false, true);          // una bomba conta una volta, quante tende prenda
            if (!c.bestie() || d < 2.5 * std::cbrt(kg)) c.rotta = std::min(1.0, c.rotta + danno);
            if (c.tipo == Arredo::piazzola || c.tipo == Arredo::fossa || c.tipo == Arredo::ricovero) continue;        // terra e sacchi non bruciano
            if (c.fuoco <= 0 && caso.uniforme() < std::min(0.9, danno) * (c.tipo == Arredo::fusto ? 0.9 : 0.35)) c.fuoco = 0.2, ancora = true;
            if (c.tipo == Arredo::fusto && c.rotta >= 1) { c.rotta = 0.95, scoppia_fusto(c), ancora = true; continue; }      // squarciato: la benzina è già per aria
            if (c.tipo == Arredo::mucchio && c.rotta > 0.7) c.fuoco = std::max(c.fuoco, 0.3), ancora = true;
            if (prima < 0.5 && c.rotta >= 0.5 && (c.tipo == Arredo::hangar || c.tipo == Arredo::tenda || c.tipo == Arredo::corsia)) cronaca.scrivi(5001, c.tipo == Arredo::hangar ? "un hangar cede sotto le bombe" : c.tipo == Arredo::corsia ? "una corsia dell'ospedale è sfasciata" : "una tenda è sfasciata", Evento::Peso::fine);
        }
    });
    if (!carta || kg < 0.3) return;
    std::vector<V3> da_accendere;
    std::vector<Pianta> abbattute;
    const double lontano = 3.2 * std::cbrt(kg);     // oltre, i vetri rotti non si contano
    for (int j = Campagna::quadro(p.y - lontano - 12); j <= Campagna::quadro(p.y + lontano + 12); ++j)
        for (int i = Campagna::quadro(p.x - lontano - 12); i <= Campagna::quadro(p.x + lontano + 12); ++i) {
            Quadro& q = campagna.in(i, j);
            for (Cosa& c : q.case_) {              // mattoni: ci vuole una bomba vera
                const double intera = c.rotta;
                const V3 r{p.x - c.pos.x, p.y - c.pos.y, 0};
                const double d = std::max(0.9, std::hypot(std::max(0.0, std::abs(punto(r, c.asse())) - c.semi.x), std::max(0.0, std::abs(punto(r, c.fianco())) - c.semi.y)) + 0.9), prima = c.rotta;
                c.rotta = std::min(c.tipo == Arredo::casa ? 1.0 : 0.9, c.rotta + 0.16 * std::pow(kg, 2.0 / 3) / (d * d));   // dei muri qualcosa resta sempre
                if (prima < 0.45 && c.rotta >= 0.45 && c.tipo == Arredo::casa) {
                    c.tipo = Arredo::rudere, c.rotta = std::min(c.rotta, 0.9), macerie(c), cronaca.scrivi(5001, "una casa crolla sotto le bombe", Evento::Peso::grave);
                    Orma s;
                    s.che = Orma::Che::casa, s.p = c.pos, s.r = c.rotta, segna(s);
                } else if (c.tipo == Arredo::casa && static_cast<int>(c.rotta * 11) > static_cast<int>(prima * 11)) {      // bucata ma in piedi: anche una breccia si ritrova
                    Orma s;
                    s.che = Orma::Che::casa, s.p = c.pos, s.r = c.rotta, segna(s);
                }
                if (c.rotta - intera > 0.10 && c.fuoco <= 0 && altrove_.uniforme() < (c.foggia == Cosa::Foggia::stalla || c.foggia == Cosa::Foggia::rustico ? 0.32 : 0.14)) da_accendere.push_back(c.pos);      // la stufa rovesciata, il fieno, le travi
            }
            for (Pianta& a : q.piante) {
                const double d = std::hypot(p.x - a.p.x, p.y - a.p.y);
                if (d < 1.1 * std::cbrt(kg) + 0.4 * a.r && a.tipo != Verde::tronco && a.tipo != Verde::abbattuta) {
                    const double alto_ = a.h, chioma = a.r;
                    const Verde era = a.tipo;
                    a.tipo = Verde::tronco, a.h = std::min(a.h * 0.35, 0.8 + 3.0 * caso.uniforme()), a.r = std::min(0.24, a.r);
                    if (era != Verde::siepe && era != Verde::vite && alto_ > 3.5 && abbattute.size() < 200) {      // la chioma cade dalla parte opposta allo scoppio; domani sarà già legna
                        Pianta b = a;
                        const double g = std::atan2(a.p.y - p.y, a.p.x - p.x) + altrove_.uniforme(-0.5, 0.5), l = 0.5 * (alto_ - a.h);
                        b.tipo = Verde::abbattuta, b.verso = g, b.r = l, b.h = std::min(1.7 * chioma, 0.45 * alto_), b.p.x += std::cos(g) * (l + 0.3), b.p.y += std::sin(g) * (l + 0.3), b.p.z = terra(b.p.x, b.p.y);
                        abbattute.push_back(b);
                    }
                    Orma s;
                    s.che = Orma::Che::albero, s.p = a.p, s.r = a.h, segna(s);
                }
            }
        }
    for (const Pianta& b : abbattute) campagna.in(Campagna::quadro(b.p.x), Campagna::quadro(b.p.y)).piante.push_back(b);
    for (V3 q : da_accendere) accendi_casa(q, 0.08);
}
bool Scena::colpo_in_campagna(V3 p) const {         // un muro ferma la pallottola; un tronco anche, le foglie no
    const Quadro* q = campagna.pronto(Campagna::quadro(p.x), Campagna::quadro(p.y));
    if (!q) return false;
    for (const Cosa& c : q->case_) {
        const V3 r = p - c.pos;
        if (r.z < 2 * c.semi.z * (c.tipo == Arredo::rudere ? 0.6 : 1.0) && std::abs(punto(r, c.asse())) < c.semi.x && std::abs(punto(r, c.fianco())) < c.semi.y) return true;
    }
    for (const Pianta& a : q->piante)
        if (a.tipo != Verde::siepe && a.tipo != Verde::vite && a.tipo != Verde::abbattuta && p.z - a.p.z < a.h * 0.6 && (p.x - a.p.x) * (p.x - a.p.x) + (p.y - a.p.y) * (p.y - a.p.y) < 0.05) return true;
    return false;
}
bool Scena::colpo_sulle_cose(Colpo& c, double corsa) {   // una pallottola che attraversa tende e fusti
    bool ferma = false, preso = false;
    gruppi(c.p, 420, [&](std::vector<Cosa>& gruppo, bool& ancora) {
        for (auto& o : gruppo) {
            if (preso) return;
            if (o.tipo == Arredo::plotone) {
                const V3 q = c.p + unita(c.v) * (corsa * 0.5) - o.pos;
                if (std::hypot(q.x, q.y) > o.raggio() + 4) continue;
                const double x = punto(q, o.asse()), y = punto(q, o.fianco());
                for (int i = 0; i < o.quanti(); ++i) {
                    if ((o.caduti | o.via) >> i & 1) continue;
                    const V3 u = o.fante(i);
                    const bool giu = o.steso(i);
                    if (q.z > (giu ? 0.35 : 1.75) || std::abs(y - u.y) > 0.28 || std::abs(x - u.x) > std::max(giu ? 0.85 : 0.28, corsa * 0.5)) continue;
                    if (!o.caduti) cronaca.scrivi(5001, o.sella == Sella::bici ? "i ciclisti saltano giù dalle macchine e si buttano nei fossi" : o.sella == Sella::moto ? "colpito un portaordini in motocicletta" : o.sella == Sella::mitraglia ? "sotto tiro una motomitragliatrice" : "la fanteria si butta a terra sotto le raffiche", Evento::Peso::grave);
                    if (const int chi = dal_plotone(o, i); chi >= 0) {            // da vicino la pallottola incontra un corpo vero: può anche passargli accanto
                        const V3 dir = unita(c.v);
                        o.paura = std::max(o.paura, caso.uniforme(25, 50)), da_te(o.pos), preso = true, su_ = Impatto::Su::terra;
                        if (!ferisce_uno(S(chi), c, corsa + 0.6)) return;
                        o.cade(i), ferma = norma(c.v) < 90, c.v = ferma ? dir : c.v;
                        return;
                    }
                    o.cade(i);
                    o.paura = std::max(o.paura, caso.uniforme(25, 50)), preso = ferma = true, su_ = Impatto::Su::terra, da_te(o.pos);
                    return;
                }
                if (q.z < 0.6) o.paura = std::max(o.paura, 20.0);      // le pallottole che battono la strada
                continue;
            }
            if (o.tipo == Arredo::telo || o.rotta > 0.95) continue;
            const V3 r = c.p + unita(c.v) * (corsa * 0.5) - o.pos;
            const double x = punto(r, o.asse()), y = punto(r, o.fianco());
            if (std::abs(x) > o.semi.x || std::abs(y) > o.semi.y || r.z > 2 * o.semi.z || r.z < 0) continue;
            preso = true, da_te(o.pos);
            if (o.croce) sulla_croce(o.pos, false, false);
            if (o.tipo == Arredo::villa || o.tipo == Arredo::barchessa) { su_ = Impatto::Su::pietra, ferma = true; return; }
            su_ = o.tipo == Arredo::fusto || o.tipo == Arredo::locomotiva ? Impatto::Su::ferro : o.tipo == Arredo::piazzola || o.tipo == Arredo::fossa || o.tipo == Arredo::ricovero ? Impatto::Su::terra : facile_al_fuoco(o.tipo) > 1 ? Impatto::Su::tela : Impatto::Su::legno;
            if (o.tipo == Arredo::locomotiva && c.tipo == Munizione::perforante && norma(c.v) > 480 && r.z > 1.6) {      // la caldaia: una perforante la passa, e il vapore non torna dentro
                if (o.rotta < 0.02) cronaca.scrivi(5001, "bucata la caldaia di una locomotiva: fischia vapore", Evento::Peso::grave);
                o.rotta = std::min(0.45, o.rotta + 0.03), o.bruciato = std::min(1.0, o.bruciato + 0.08);
            }
            const double arde = arde_ancora(c.tipo, c.eta) * (c.tipo == Munizione::incendiaria ? 1.0 : 0.3);
            if (o.tipo == Arredo::fusto) {
                if (o.fuoco <= 0 && caso.uniforme() < 0.02 + 0.35 * arde * (vuoto(o) ? 1.5 : 1.0)) o.fuoco = 0.3, cronaca.scrivi(5001, "un fusto di benzina prende fuoco", Evento::Peso::grave);
                ancora = ferma = true;
                return;
            }
            if (o.bestie()) {                                    // quale, e dove: lo dice la traiettoria. Chi non prende la bestia prende il carro
                o.paura = std::max(o.paura, 30.0);
                if (ferisce_bestia(o, c, corsa)) { su_ = Impatto::Su::terra, ferma = norma(c.v) < 90; return; }
                if (o.tipo != Arredo::traino || x > 0.8) { preso = false; return; }
            }
            if (o.tipo == Arredo::traino || o.tipo == Arredo::autocarro) {        // una pariglia ferita non tira più; di un autocarro si buca il radiatore
                const bool intero = o.rotta <= 0.6;
                o.rotta = std::min(o.tipo == Arredo::traino ? std::max(o.rotta, 0.65) : 0.9, o.rotta + (o.tipo == Arredo::traino ? 0.03 : (x > o.semi.x * 0.4 ? 0.16 : 0.05)));
                if (intero && o.rotta > 0.6) cronaca.scrivi(5001, o.tipo == Arredo::traino ? "un carro resta fermo sulla strada" : "un autocarro si ferma", Evento::Peso::grave);
            }
            if (o.tipo == Arredo::piazzola) o.paura = std::max(o.paura, 20.0);
            if (o.tipo == Arredo::piazzola || o.tipo == Arredo::fossa || o.tipo == Arredo::ricovero || o.tipo == Arredo::locomotiva) { ferma = o.tipo == Arredo::locomotiva || r.z < 0.9; return; }
            if (o.fuoco <= 0 && caso.uniforme() < 0.0035 * arde * (meteo.pioggia > 0 ? 0.3 : 1.0) * (o.tipo == Arredo::vagone ? 0.5 : 1.0))
                o.fuoco = 0.06, ancora = true, cronaca.scrivi(5001, o.tipo == Arredo::hangar ? "un hangar prende fuoco" : o.tipo == Arredo::mucchio ? "una catasta di munizioni prende fuoco" : o.tipo == Arredo::carro ? "un carro prende fuoco" : o.tipo == Arredo::vagone ? "un vagone prende fuoco" : o.tipo == Arredo::baracca ? "una baracca prende fuoco" : "una tenda prende fuoco", Evento::Peso::grave);
            ferma = o.tipo == Arredo::cassa || o.tipo == Arredo::catasta || o.tipo == Arredo::mucchio;
        }
    });
    return ferma;
}

// ---------------------------------------------------------------- corpi veri

// Un soldato della fila diventa un uomo intero: da lì in poi cade, sanguina, si trascina e chiama come tutti. Solo se qualcuno può vederlo, e finché non sono troppi
int Scena::dal_plotone(Cosa& c, int i) {
    if (corpi.empty() || staccati_ >= 56 || norma(c.pos - corpi[0].pos) > 1800) return -1;
    const bool loro = c.seme >> 20 & 1, giu = c.steso(i);
    Uomo u(loro ? Divisa::fante_au : Divisa::fante_it, static_cast<std::uint64_t>(c.seme) * 16 + static_cast<std::uint64_t>(i));
    u.zaino = !c.sparsi, u.ha_fucile = true, u.polvere = 0.35 + 0.02 * i;
    const double sorte = static_cast<double>(((c.seme >> 3) + static_cast<unsigned>(i) * 37u) & 63u) / 63.0, prua = c.prua + (giu ? 2.4 * (sorte - 0.5) * (c.sparsi ? 0.25 : 1.0) : 0.0);
    if (!giu && c.paura <= 0 && !c.caduti) u.vel = c.asse() * (c.sella == Sella::bici ? 3.9 : c.sella != Sella::piedi ? 7.0 : c.sparsi ? 3.4 : 1.2);
    if (c.sella != Sella::piedi) {
        u.zaino = false, u.corto = c.sella != Sella::bici, u.bersagliere = true;
        if (c.sella != Sella::mitraglia || i == 0) {      // la macchina resta sulla strada, dov'era
            Cosa m;
            m.tipo = Arredo::ciclo, m.sella = c.sella, m.pos = c.mondo(c.in_strada(i)), m.prua = c.prua + 0.5 * (sorte - 0.5), m.seme = (c.seme & (1u << 20)) + static_cast<std::uint32_t>(i) * 7 + c.seme % 9973, m.semi = {c.sella == Sella::bici ? 0.85 : 1.1, 0.5, 0.2};
            m.scarto = 1, lasciate.push_back(m);
        }
    }
    u.fare = giu ? Fare::a_terra : Fare::fermo, u.al_nido = false;
    const int k = metti_uomo(std::move(u), c.mondo(c.fante(i)), prua);
    uomini[S(k)].allarme = 8, uomini[S(k)].paura = 0.8, uomini[S(k)].staccato = true;
    c.via = static_cast<std::uint16_t>(c.via | 1u << i), ++staccati_;
    return k;
}

bool Scena::ferisce_uno(std::size_t chi, Colpo& c, double corsa) {
    auto& u = uomini[chi];
    const Colpo arriva = c;
    const std::size_t ferite = u.corpo.lesioni.size();
    const bool vivo = u.corpo.vivo;
    if (u.colpisci(c, corsa, amb) <= 0) return false;
    if (nostro()) raggi.colpo(t, u, arriva, ferite, vivo);
    spruzza(u, ferite, unita(arriva.v));
    return true;
}
void Scena::spruzza(const Uomo& u, std::size_t da, V3 dir) {
    for (std::size_t q = da; q < u.corpo.lesioni.size(); ++q)
        if (const auto& l = u.corpo.lesioni[q]; !l.striscio) sangue.schizza({t, u.ferita_dove(static_cast<int>(q)), dir * (l.passa ? 5.0 : -1.6), std::clamp(l.ceduta / 500, 0.2f, 2.0f), true, static_cast<std::uint32_t>(altrove_.prossimo() >> 33)});
}

namespace {
Colpo scheggia_da(V3 p, V3 a, double kg, Casuale& k) {      // una scheggia presa a caso fra quelle che arrivano fin lì: le piccole l'aria le ha già fermate
    const double r = std::max(0.4, norma(a - p)), media = 0.0035 * std::cbrt(std::max(0.5, 6.5 * kg) / 8);
    Colpo c;
    for (int n = 0; n < 12; ++n) {
        c.massa = 0.0008 - media * std::log(std::max(1e-4, k.uniforme())), c.k = frena_scheggia(c.massa);
        const double v = k.uniforme(300, 900) * std::exp(-c.k * r);
        c.v = unita(a - p) * v;
        if (0.5 * c.massa * v * v > 60) break;
    }
    c.calibro = std::cbrt(c.massa / 7800 * 1.9), c.tipo = Munizione::scheggia;
    return c;
}
}  // namespace

void Scena::scoppio_su_uno(std::size_t chi, V3 p, double kg, bool in_piedi) {
    const double d = std::max(0.5, norma(uomini[chi].centro() - p)), pezzi = 2200 * std::pow(kg, 2.0 / 3) * 0.5 / (4 * PI * d * d) * (in_piedi ? 0.55 : 0.2);
    uomini[chi].onda(p, sovrapressione(d, kg), kg, amb);
    for (int i = 0, n = std::clamp(static_cast<int>(pezzi + altrove_.uniforme()), 1, 7), prove = 0; i < n && prove < 24; ++prove) {
        const auto& s = uomini[chi].posa.s;
        const V3 a = s[S(static_cast<int>(altrove_.uniforme(0, static_cast<int>(SNODI) - 0.01)))] + V3{altrove_.uniforme(-0.06, 0.06), altrove_.uniforme(-0.06, 0.06), altrove_.uniforme(-0.06, 0.06)};
        Colpo c = scheggia_da(p, a, kg, altrove_);
        const V3 dir = unita(c.v);
        c.p = a - dir * std::min(1.5, 0.9 * norma(a - p));
        i += ferisce_uno(chi, c, 2.6);
    }
}

bool Scena::ferisce_bestia(Cosa& o, Colpo& c, double corsa) {
    const auto posti = o.postazioni();
    const V3 l{punto(c.p - o.pos, o.asse()), punto(c.p - o.pos, o.fianco()), c.p.z - o.pos.z}, v = unita(c.v), d{punto(v, o.asse()), punto(v, o.fianco()), v.z};
    int chi = -1;
    double prima = 1e9;
    Palla presa;
    auto entra = [&](std::size_t i, const Bestia& b, Palla& q) {
        const double s = std::sin(-posti[i].giro), k = std::cos(-posti[i].giro), g = posti[i].mulo ? 1 / 0.93 : 1.0;
        auto gira = [&](V3 x) { return V3{x.x * k - x.y * s, x.x * s + x.y * k, x.z}; };
        const V3 p0 = rialzata(gira(l - d * 1.5 - posti[i].p) * g, b), p1 = rialzata(gira(l + d * 3.0 - posti[i].p) * g, b);
        q.p = p0, q.dir = unita(p1 - p0);
        double via = 1e9, x, y;
        for (const auto& f : corpo_bestia()) if (taglia(f, f.c, q.p, q.dir, c.calibro / 2, x, y) && y > 0) via = std::min(via, x);
        return via;
    };
    const Bestia sana;
    for (std::size_t i = 0; i < posti.size(); ++i) {
        Palla q;
        if (const double via = entra(i, o.ferite.empty() ? sana : o.ferite[i], q); via >= 1.5 && via < std::min(prima, 1.5 + corsa)) prima = via, chi = static_cast<int>(i), presa = q;
    }
    if (chi < 0) return false;
    o.prepara_bestie();
    Bestia& b = o.ferite[S(chi)];
    presa.massa = c.massa, presa.calibro = c.calibro, presa.tipo = c.tipo, presa.sbanda = c.sbanda, presa.v = norma(c.v);
    std::string che;
    const bool era = b.vivo;
    if (!trafiggi(b, presa, altrove_, che)) return false;
    if (era) cronaca.scrivi(5001, std::string(b.mulo ? "un mulo" : "un cavallo") + " ferito: " + che, Evento::Peso::danno);
    if (nostro()) raggi.colpo(t, o, chi, c, b.lesioni.empty() ? Lesione{} : b.lesioni.back(), era);
    sangue.schizza({t, c.p, v * (presa.v > 5 ? 5.0 : -1.6), 1.2f, true, static_cast<std::uint32_t>(altrove_.prossimo() >> 33)});
    c.v = v * presa.v;
    return true;
}

void Scena::scoppio_sulle_bestie(Cosa& c, V3 p, double kg) {
    const auto posti = c.postazioni();
    for (const auto& q : posti) {
        const V3 centro = c.mondo(q.p + V3{0, 0, 1.0});
        const double d = std::max(0.6, norma(centro - p)), pezzi = 2200 * std::pow(kg, 2.0 / 3) * 1.4 / (4 * PI * d * d) * 0.5;
        if (d > 14 * std::cbrt(kg)) continue;
        for (int i = 0, n = std::min(9, static_cast<int>(pezzi + altrove_.uniforme())); i < n; ++i) {
            const V3 a = centro + V3{altrove_.uniforme(-0.7, 0.7), altrove_.uniforme(-0.5, 0.5), altrove_.uniforme(-0.8, 0.4)};
            Colpo k = scheggia_da(p, a, kg, altrove_);
            k.p = a - unita(k.v) * 1.5;
            ferisce_bestia(c, k, 3.0);
        }
        if (c.ferite.empty()) continue;
        Bestia& b = c.ferite[static_cast<std::size_t>(&q - posti.data())];
        if (const double pr = sovrapressione(d, kg); pr > 220 && b.vivo) b.vivo = pr < 500, b.polmone[0] *= 0.4, b.polmone[1] *= 0.4, b.emorragia += 0.02, b.causa = b.vivo ? "" : "lo scoppio", ++b.stato;
    }
}

// Le bestie ferite: sanguinano, cadono, si dibattono. Un carro con una bestia a terra non va da nessuna parte
void Scena::curano(Cosa& c, double dt) {
    const auto posti = c.postazioni();
    int giu = 0, vive_ = 0;
    for (std::size_t i = 0; i < c.ferite.size(); ++i) {
        Bestia& b = c.ferite[i];
        const Passo_b e = vive(b, dt);
        if (e == Passo_b::cade && b.vivo) cronaca.scrivi(5001, std::string(b.mulo ? "un mulo" : "un cavallo") + " cade", Evento::Peso::danno);
        if (e == Passo_b::muore) cronaca.scrivi(5001, std::string(b.mulo ? "un mulo" : "un cavallo") + " morto: " + b.causa, Evento::Peso::danno);
        if (b.vivo && b.giu && b.caduta >= 1 && b.rotta() && b.eta > 75 + 9.0 * static_cast<double>((c.seme >> 5) % 11)) {      // una gamba rotta non si cura: il conducente lo finisce [C]
            b.vivo = false, b.coscienza = 0, b.causa = "abbattuto dal conducente", ++b.stato;
            const V3 q = c.mondo(posti[i].p + V3{1.0, 0, 0.7});
            botti.push_back({t, q, 0.003, altrove_.prossimo(), true, V3{0, 0, -1}});
            cronaca.scrivi(5001, b.mulo ? "il conducente abbatte un mulo con la gamba spezzata" : "il conducente abbatte un cavallo con la gamba spezzata", Evento::Peso::nota);
        }
        giu += b.giu, vive_ += b.vivo && !b.giu;
        double fuori = 0;
        int k = -1;
        float q_ = 0;
        for (std::size_t j = 0; j < b.lesioni.size(); ++j) { fuori += static_cast<double>(b.lesioni[j].versati); if (b.lesioni[j].flusso > q_) q_ = b.lesioni[j].flusso, k = static_cast<int>(j); }
        const double cola = fuori * liscio(0.05, 1.0, fuori) - b.versato;            // il pelo tiene poco
        if (k < 0 || cola < 0.02) continue;
        V3 l = sdraiata(b.lesioni[S(k)].da, b);
        const double s = std::sin(posti[i].giro), g = std::cos(posti[i].giro);
        l = V3{l.x * g - l.y * s, l.x * s + l.y * g, l.z} * (b.mulo ? 0.93 : 1.0) + posti[i].p;
        const V3 w = c.mondo(l);
        sangue.versa({w.x, w.y, terra(w.x, w.y)}, cola, t, static_cast<std::uint32_t>(altrove_.prossimo() >> 33)), b.versato += cola;
    }
    if (c.tipo == Arredo::filare) c.rotta = std::max(c.rotta, giu / 6.0 * 0.95);
    else if (giu && c.rotta <= 0.6) {
        c.rotta = 0.65;
        if (c.tipo == Arredo::traino) cronaca.scrivi(5001, "un carro resta fermo sulla strada", Evento::Peso::grave);
    }
    (void)vive_;
}

}  // namespace kots
