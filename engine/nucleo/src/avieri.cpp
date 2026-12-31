#include "nucleo/avieri.hpp"

#include "gesti.hpp"
#include "nucleo/scena.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
}  // namespace

void posa_a_terra(Velivolo& v, V3 dove, double prua, double quota) {
    const auto& s = v.scheda();
    double zp = 0, xp = -4, xr = s.carrello.x, zr = 0;
    for (const auto& p : v.parti) {
        if (p.tipo == Tipo::pattino) xp = p.cg.x - p.semi.x * 0.5, zp = p.cg.z - p.semi.z;
        if (p.tipo == Tipo::ruota && p.cg.x < s.carrello.x + 1.0) xr = p.cg.x, zr = p.cg.z - p.semi.x;      // quelle che portano, non il ruotino davanti
    }
    if (s.voisin()) xp = s.carrello.x_prua, zp = s.carrello.z_prua - s.carrello.raggio_prua;      // quattro ruote: sta in piano, posato anche su quelle di prua
    const double b = s.voisin() ? std::atan2(zr - zp, xp - xr) : std::atan2(zp - zr, xr - xp);
    v.q = Quat::assetto(prua, b, 0), v.vel = {}, v.w = {};
    v.pos = {dove.x, dove.y, 0};
    const V3 a = v.in_mondo({xr, 0, zr}), c = v.in_mondo({xp, 0, zp});
    v.pos.z = dove.z + quota - std::min(a.z, c.z) - 0.004;                             // appena appoggiato
    v.pos += V3{dove.x - a.x, dove.y - a.y, 0};                              // le ruote dove si è detto
    v.sveglia();
}

void Avieri::schiera(Scena& s, int k, int b, std::uint64_t seme) {
    aereo = k, base = b;
    auto& v = s.corpi[S(k)];
    const bool it = e_italiana(v.scheda().nazione);
    v.tacchi = true, quale_ = 0;
    const bool gr = v.scheda().larga(), due = v.scheda().bimotore();      // due: i motori sono sulle ali, con l'elica davanti, e la coda è una
    if (gr) v.comandi.escluso = {true, true, true};      // i motori si danno uno alla volta
    const double pr = assetto_di(v.q).prua;
    for (int l = 0; l < 2; ++l) {
        const auto& w = v.parti[S(v.id.ruota[S(l)])];
        V3 p = v.in_mondo(w.cg + V3{w.semi.x * 0.80, 0, 0});
        cunei[S(l)] = {Arredo::cavalletto, s.giu(p), pr, {0.13, 0.16, 0.085}, static_cast<std::uint32_t>(seme + S(l))};
    }
    const double lar = v.scheda().carrello.semicarreggiata + 1.9 + v.scheda().y_carrello(), xw = v.scheda().carrello.x + (gr && !due ? 1.05 : 0.0);
    const V3 dove[4]{due && v.scheda().spinta() ? V3{-3.4, v.scheda().gruppi[0].y + 0.4, 0} : due ? V3{v.scheda().fusoliera.x_muso + 1.6, v.scheda().gruppi[0].y, 0} : gr ? V3{-3.4, v.scheda().travi.y + 2.4, 0} : V3{v.scheda().fusoliera.x_muso + 1.7, 0.9, 0}, {xw + 0.7, lar, 0}, {xw + 0.7, -lar, 0}, {v.scheda().fusoliera.x_fine + (gr && !due ? 1.35 : 0.9), 0.75 + v.scheda().travi.y, 0}};
    for (int i = 0; i < 4; ++i) {
        Uomo u(it ? Divisa::autiere_it : Divisa::artigliere_au, seme * 37 + S(i) * 5 + 1);
        u.elmetto = false;
        const V3 m = v.in_mondo(dove[i]);
        chi[S(i)] = s.metti_uomo(std::move(u), m, pr + (i == 0 ? PI : i == 1 ? -PI / 2 : i == 2 ? PI / 2 : 0.0));
    }
    if (gr && !due) strada_ = {{-3.4, v.scheda().travi.y + 1.2, 0}, {-3.4, 0.2, 0}};       // sotto la trave, per arrivare dietro al motore di mezzo
    vai(Fase::pronti);
}

void Avieri::passo(Scena& s, double dt) {
    if (fase == Fase::nessuno) return;
    da += dt;
    auto& v = s.corpi[S(aereo)];
    const auto& f = v.scheda().fusoliera;
    const V3 av = unita([&] { V3 a = v.q.ruota({1, 0, 0}); a.z = 0; return a; }()), si{-av.y, av.x, 0};
    const double pr = std::atan2(av.y, av.x), lar = v.scheda().carrello.semicarreggiata + 1.9 + v.scheda().y_carrello(), xw = v.scheda().carrello.x + (v.scheda().doppia() ? 1.05 : 0.0);
    const bool gr = v.scheda().larga(), due = v.scheda().bimotore();      // due: i motori sono sulle ali, con l'elica davanti, e la coda è una
    auto terra = [&](V3 l) { V3 m = v.in_mondo(l); m.z = s.terra(m); return m; };
    auto uomo = [&](int i) -> Uomo& { return s.uomini[S(chi[S(i)])]; };
    auto in_gamba = [&](int i) { return chi[S(i)] >= 0 && uomo(i).abile() && uomo(i).allarme <= 0; };
    auto posa = [&](int i, const Intento& t) {
        auto& u = uomo(i);
        if (u.fare != Fare::ruolo) u.da_fuori = t, u.imposta(Fare::ruolo, 0.55);
        u.da_fuori = t, u.vel_mezzo = {}, u.ha_meta = false;
    };
    auto cammina = [&](int i, V3 dove, double passo, double guarda) {   // va lì, poi si gira
        auto& u = uomo(i);
        if (u.fare == Fare::ruolo) u.imposta(Fare::fermo, 0.5);
        if (std::hypot(u.pos.x - dove.x, u.pos.y - dove.y) > 0.25) u.meta = dove, u.ha_meta = true, u.passo_voluto = passo;
        else u.ha_meta = false, u.prua += std::clamp(std::remainder(guarda - u.prua, 2 * PI), -3 * dt, 3 * dt);
    };
    const auto& mz = v.parti[S(v.mozzo_n(quale_))];
    const double R = v.motore.raggio_elica, av_ = v.sede_n(quale_).spinge ? -1 : 1, di_fronte = av_ > 0 ? pr + PI : pr, y0 = mz.cg.y;      // un'elica spingente si lancia da dietro
    const Motore& mo = v.motore_n(quale_);
    if (gr && !due && chi[0] >= 0) {       // sotto le travi e sotto le ali ci si passa chinati
        const V3 l = v.in_progetto(uomo(0).pos + V3{0, 0, 1});
        const double ty = v.scheda().travi.y, a = v.scheda().inferiore.x_attacco, basso = l.x < a + 0.5 && l.x > a - v.scheda().inferiore.corda - 0.5 ? 1.0 : l.x < a && l.x > v.scheda().fusoliera.x_fine && std::abs(std::abs(l.y) - ty) < 0.9 ? 1.0 : 0.0;
        uomo(0).chino += std::clamp(basso - uomo(0).chino, -2.2 * dt, 2.2 * dt);
    }
    auto per_strada = [&] {        // un passo alla volta lungo la strada; vero quando è finita
        if (strada_.empty()) return true;
        const V3 q = terra(strada_.front()), qui = uomo(0).pos;
        if (std::hypot(q.x - qui.x, q.y - qui.y) < 0.45) return strada_.erase(strada_.begin()), strada_.empty();
        return cammina(0, q, 2.2, std::atan2(q.y - qui.y, q.x - qui.x)), false;
    };
    const bool volo_ = !v.a_terra && s.alto(v.pos) > 4;
    // --- il motorista e la pala: visto da davanti l'elica scende dalla sua destra… la prende alta e la tira giù
    auto alla_pala = [&](double g, double avanza, double piega) {   // g: angolo della pala da z verso −y
        const V3 pala = mz.cg + V3{0, -std::sin(g), std::cos(g)} * (R * 0.62) + V3{0.06 * av_, 0, 0};
        const V3 m = v.in_mondo(pala), piedi = terra({mz.cg.x + av_ * (0.52 + avanza), y0 - 0.30, 0});
        Corpo c = in_piedi(piedi, di_fronte, 0.05 + 0.20 * piega, 0.10 + 0.35 * piega, uomo(0).mis, uomo(0).tempo);
        c.i.mano[0] = m + si * (0.10 * av_), c.i.mano[1] = m - si * (0.10 * av_);
        c.i.gomito[0] = {-0.3, 0.8, -0.5}, c.i.gomito[1] = {-0.3, -0.8, -0.5};
        c.i.sguardo = unita(m - (piedi + V3{0, 0, 1.6}));
        return c.i;
    };
    auto tiene_la_coda = [&](double forza) {
        const auto& st = v.scheda().fusoliera;
        const double xc = due ? st.x_fine + 1.10 : gr ? v.scheda().fusoliera.x_fine + 1.35 : st.x_coda + 0.15, yc = v.scheda().travi.y;
        const V3 piedi = terra({xc, yc + 0.62, 0}), dorso = v.in_mondo({xc, yc + 0.10, 0.22});
        Corpo c = in_piedi(piedi, pr - PI / 2, 0.16, 0.42, uomo(3).mis, uomo(3).tempo);
        c.i.mano[0] = dorso + av * 0.22, c.i.mano[1] = dorso - av * 0.18, c.i.sguardo = unita(av + V3{0, 0, 0.1});
        posa(3, c.i);
        if (forza > 0) v.spinte.push_back({due ? v.id.castello : gr ? v.id.codetta[0] : v.id.fus, v.q.inversa({0, 0, -forza}), {xc, yc, 0.2}, dt - 1e-6});
    };
    auto accucciato = [&](int i, double l) {   // la corda in mano, l'occhio al pilota
        const V3 piedi = terra({xw + 0.55, l * (lar - 0.15), 0});
        Corpo c = in_piedi(piedi, pr - l * PI / 2, 0.42, 0.34, uomo(i).mis, uomo(i).tempo + i);
        const V3 mano = c.loc({0.42, 0, 0.42});
        c.i.mano[0] = mano + av * 0.06 * l, c.i.mano[1] = mano - av * 0.06 * l + V3{0, 0, 0.05}, c.i.sguardo = unita(v.in_mondo({f.x_abitacolo - 0.5, 0, 0.7}) - (piedi + V3{0, 0, 1.1}));
        posa(i, c.i);
    };
    if (volo_ && fase != Fase::liberi && fase != Fase::nessuno) vai(Fase::liberi), v.tacchi = false;
    switch (fase) {
        case Fase::pronti:
            for (int i = 1; i < 3; ++i)
                if (in_gamba(i) && da > 0.4) accucciato(i, i == 1 ? 1.0 : -1.0);
            if (in_gamba(3) && da > 0.6) tiene_la_coda(0);
            break;
        case Fase::all_elica:
            if (!in_gamba(0)) break;   // senza chi la lancia non si parte: si aspetta che torni
            if (std::abs(mo.giri) > 3 && !lanciato_) { da = std::min(da, 0.05); break; }      // finché l'elica gira nessuno le si avvicina
            if (da < 0.1) angolo_ = gr ? 1.25 : 0.50, lanciato_ = false;      // un'elica a due metri da terra si prende quasi in piano
            if (gr && !per_strada()) { da = std::min(da, 0.2); break; }       // si va da un motore all'altro girando al largo delle eliche che girano
            if (da < 1.6) cammina(0, terra({mz.cg.x + av_ * 0.62, y0 - 0.30, 0}), 1.6, di_fronte);
            else posa(0, alla_pala(angolo_, 0.05, 0));
            v.sveglia(), v.piega_elica(angolo_, dt, quale_);
            if (da > 1.7 && da - dt <= 1.7) dice = "«Contatto?»  «Contatto!»";
            if (da > 2.8) v.comandi.contatto = true, v.comandi.escluso[S(quale_)] = false, vai(Fase::lancio);
            break;
        case Fase::lancio: {
            if (!in_gamba(0)) { vai(Fase::pronti); break; }
            const double g = angolo_ - 0.22 * std::sin(PI * std::min(1.0, da / 0.5)) + 1.7 * liscio(0.5, 0.85, da);   // carica all'indietro, poi giù
            if (da < 0.62) v.piega_elica(g, dt, quale_), posa(0, alla_pala(g, 0.05, 0.6 * liscio(0.3, 0.62, da)));
            else if (da < 0.95) posa(0, alla_pala(g, 0.05 + 0.5 * liscio(0.62, 0.95, da), 0.9));
            else cammina(0, terra({mz.cg.x + av_ * 2.1, y0 + (gr ? 0.0 : 1.7), 0}), 2.6, di_fronte);
            if (da > 0.62 && !lanciato_) lanciato_ = true, v.lancia_elica(s.amb, quale_);
            if (da > 3.0 && (da > 7.0 || mo.giri > 0.20 * mo.giri0 || mo.giri < 0.09 * mo.giri0)) {      // finché tossisce si aspetta: o prende, o si ferma
                lanciato_ = false;
                if (mo.giri > 0.20 * mo.giri0) {
                    if (quale_ + 1 < v.quanti_motori()) {
                        dice = "gira il " + v.sede_n(quale_).nome + ": avanti con il " + v.sede_n(quale_ + 1).nome, ++quale_, vai(Fase::all_elica);
                    if (due && v.sede_n(quale_).spinge) { const double y = v.scheda().coda.semiapertura + 1.3, xc = f.x_fine - 1.2; strada_ = {{-4.6, y, 0}, {xc, y - 0.6, 0}, {xc, 0.6 - y, 0}, {-4.6, -y, 0}, {-3.3, -v.scheda().gruppi[0].y - 0.3, 0}}; }      // le eliche spingono: si passa dietro la coda
                    else if (due) { const double xd = f.x_muso + 1.5, y = v.scheda().gruppi[0].y; strada_ = {{xd, y, 0}, {xd, -y, 0}}; }      // dal sinistro al destro, passando davanti al muso
                    else if (gr && quale_ == 1) { const double w = v.scheda().travi.y + 3.6; strada_ = {{-3.4, 0.2, 0}, {-3.4, w - 1.6, 0}, {-2.4, w, 0}, {2.6, w, 0}, {3.4, v.scheda().travi.y + 0.4, 0}}; }
                    if (gr && !due && quale_ == 2) strada_ = {{4.8, v.scheda().travi.y, 0}, {4.8, -v.scheda().travi.y, 0}, {3.4, -v.scheda().travi.y - 0.3, 0}};
                    } else dice = due ? "girano tutti e due" : v.quanti_motori() > 1 ? "girano tutti e tre" : "il motore gira", vai(Fase::gira);
                } else {
                    dice = mo.lanci > 2 ? "ancora niente: si riprova" : "non prende: si riprova", vai(Fase::all_elica);
                    if (gr) v.comandi.escluso[S(quale_)] = true;
                    else v.comandi.contatto = false;
                }
            }
            break;
        }
        case Fase::gira:
            if (in_gamba(0)) cammina(0, terra({xw + 1.4, (gr ? -1 : 1) * (lar + 1.6), 0}), 1.5, pr + PI);
            if (in_gamba(3)) tiene_la_coda(da > 0.5 ? 520 : 0);
            for (int i = 1; i < 3; ++i)
                if (in_gamba(i)) accucciato(i, i == 1 ? 1.0 : -1.0);
            if (!v.gira_qualcosa(3) && da > 2) { vai(Fase::pronti), quale_ = 0; if (gr) v.comandi.escluso = {true, true, true}; }
            break;
        case Fase::via_tacchi:
            for (int l = 0; l < 2; ++l) {
                const double seg = l == 0 ? 1 : -1;
                if (da > 0.35 + 0.12 * l && !in_mano[S(l)]) in_mano[S(l)] = true;
                auto& c = cunei[S(l)];
                if (in_mano[S(l)] && chi[S(l + 1)] >= 0) {   // il cuneo scivola dietro a chi lo tira
                    const V3 m = uomo(l + 1).pos, d = m - c.pos;
                    if (const double n = std::hypot(d.x, d.y); n > 1.0) c.pos += V3{d.x, d.y, 0} * (std::min(1.0, dt * 6) * (n - 0.9) / n);
                }
                if (in_gamba(l + 1)) {
                    if (da < 0.5) accucciato(l + 1, seg);
                    else cammina(l + 1, terra({xw + 0.3, seg * (v.scheda().superiore.semiapertura + 2.4), 0}), 2.2, pr - seg * PI / 2);
                }
            }
            if (in_gamba(0)) cammina(0, terra({xw + 0.8, (gr ? -1 : 1) * (v.scheda().superiore.semiapertura + 3.6), 0}), 1.8, pr - (gr ? -1 : 1) * PI / 2);
            if (in_gamba(3) && da < 1.0) tiene_la_coda(520 * (1 - da));
            else if (in_gamba(3)) cammina(3, terra({gr && !due ? f.x_fine - 1.0 : f.x_coda, 3.6 + (gr ? 2.0 : 0.0), 0}), 1.8, pr);
            if (da > 0.5) v.tacchi = false;
            if (da > 4) vai(Fase::liberi);
            break;
        case Fase::liberi: {   // tornano alle tende, e guardano in su
            if (base < 0) break;
            const auto& b = s.basi[S(base)];
            const bool dentro = std::hypot(v.pos.x - b.campo->x, v.pos.y - b.campo->y) < 420;
            for (int i = 0; i < 4; ++i) {
                if (!in_gamba(i)) continue;
                cammina(i, b.aspetto(i), 1.5, std::atan2(v.pos.y - uomo(i).pos.y, v.pos.x - uomo(i).pos.x));
                uomo(i).guarda = v.pos, uomo(i).interesse = dentro || norma(v.pos - uomo(i).pos) < 1500 ? 1 : 0;
            }
            for (int l = 0; l < 2; ++l) {
                const V3 d = uomo(l + 1).pos - cunei[S(l)].pos;
                if (const double n = std::hypot(d.x, d.y); in_mano[S(l)] && n > 1.0) cunei[S(l)].pos += V3{d.x, d.y, 0} * (std::min(1.0, dt * 6) * (n - 0.9) / n);
            }
            if (da > 25 && dentro && v.a_terra && norma(v.vel) < 2) vai(Fase::corre);
            break;
        }
        case Fase::corre: case Fase::soccorre: {
            const bool brucia = v.fuoco_massimo() > 0.2;
            for (int i = 0; i < 4; ++i)
                if (in_gamba(i)) {
                    const double g = pr + PI / 2 + 0.7 * (i - 1.5), r = brucia ? 11 : v.gira_qualcosa(5) ? 7.5 + v.scheda().y_carrello() : 3.4;   // dal fuoco si sta lontani
                    const V3 q = v.pos + V3{std::cos(g), std::sin(g), 0} * (r + (gr ? 5.0 : 0.0));
                    cammina(i, {q.x, q.y, 0}, 3.4, g + PI), uomo(i).guarda = v.pos, uomo(i).interesse = 1;
                }
            break;
        }
        case Fase::nessuno: break;
    }
}

}  // namespace kots
