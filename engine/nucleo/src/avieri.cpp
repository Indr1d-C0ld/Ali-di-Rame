#include "nucleo/avieri.hpp"

#include "gesti.hpp"
#include "nucleo/scena.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
// Dove si mettono i marinai: ogni scafo ha il dorso, il motore e la coda a un'altra altezza. La manovella dell'M.5 è [F63], il resto [S]
struct Posti { V3 perno, coperta, giu, montante, orlo, coda; };      // la manovella; il posto in piedi sullo scafo, quello in acqua accanto; dove va la sinistra; dove ci si tiene dall'acqua; il dorso davanti alla coda
Posti posti_di(const Scheda& s) {
    const auto& r = s.gruppi[0].radiatore;
    if (s.fusoliera.stile == "scafo_w18") return {{0.36, 0, 1.62}, {0.82, 0.30, 0.415}, {0.95, 1.00, 0}, {0.34, 0.32, 1.50}, {0.90, 0.44, 0.42}, {-3.90, 0.16, 0.41}};      // il radiatore sta nell'ala: davanti al motore c'è posto
    if (s.fusoliera.stile == "scafo_lohner") return {{0.80, 0, 1.76}, {0.70, 0.36, 0.53}, {0.95, 1.08, 0}, {0.46, 0.32, 1.60}, {0.80, 0.50, 0.55}, {-4.20, 0.16, 0.39}};
    return {{r[0] + 0.10, 0, r[2] - 0.14}, {0.62, 0.40, 0.555}, {0.75, 1.05, 0}, {0.42, 0.30, 1.72}, {0.55, 0.50, 0.75}, {-4.35, 0.14, 0.55}};
}
}  // namespace

void posa_a_terra(Velivolo& v, V3 dove, double prua, double quota, int acqua) {
    const auto& s = v.scheda();
    if (s.idro()) {
        const bool galla = acqua < 0 ? Teatro::piave().terreno(dove.x, dove.y) == Terreno::acqua : acqua > 0;
        v.q = Quat::assetto(prua, galla ? 0.045 : 0.0, 0), v.vel = {}, v.w = {};      // da fermo pesca trenta centimetri, un po' seduto
        v.pos = {dove.x, dove.y, dove.z + quota + v.sulle_ruote()};
        if (!galla) {                      // la chiglia sull'invaso, a mezzo metro da terra
            double giu = 0;
            for (const auto& x : s.fusoliera.sezioni) giu = std::min(giu, x.giu);
            v.pos.z = dove.z + quota + v.sulle_ruote() + s.scafo.z_linea - giu + 0.50;
        }
        if (galla) v.mare.pelo = dove.z + quota;
        const V3 a = v.in_mondo({0, 0, 0});
        v.pos += V3{dove.x - a.x, dove.y - a.y, 0}, v.sveglia(), v.fermo = !galla, v.a_terra = true;
        return;
    }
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
    v.tacchi = true, quale_ = 0, rotta_ = assetto_di(v.q).prua, in_acqua = v.sull_acqua() || (v.scheda().idro() && !v.fermo), lanciato_ = false;
    const bool gr = v.scheda().larga(), due = v.scheda().bimotore();      // due: i motori sono sulle ali, con l'elica davanti, e la coda è una
    if (gr) v.comandi.escluso = {true, true, true};      // i motori si danno uno alla volta
    const double pr = assetto_di(v.q).prua;
    if (in_acqua) {
        const double tip = v.scheda().inferiore.semiapertura;
        const V3 dove[4]{{2.6, 1.4, 0}, {-0.5, tip + 0.45, 0}, {-0.5, -tip - 0.45, 0}, {posti_di(v.scheda()).coda.x, 0.65, 0}};
        for (int i = 0; i < 4; ++i) {
            Uomo u(it ? Divisa::marinaio_it : Divisa::marinaio_au, seme * 37 + S(i) * 5 + 1);
            u.elmetto = false;
            chi[S(i)] = s.metti_uomo(std::move(u), v.in_mondo(dove[i]), pr + (i == 0 ? PI : i == 1 ? -PI / 2 : i == 2 ? PI / 2 : -PI / 2));
        }
        for (auto& c : cunei) c = {Arredo::cavalletto, v.pos, pr, {0.13, 0.16, 0.085}, 0};
        return vai(Fase::pronti);
    }
    for (int l = 0; l < 2; ++l) {
        const int r = v.id.ruota[S(l)];
        V3 p = v.in_mondo(r >= 0 ? v.parti[S(r)].cg + V3{v.parti[S(r)].semi.x * 0.80, 0, 0} : V3{0.4, l ? -0.55 : 0.55, 0});      // uno scafo sull'invaso ruote non ne ha: i cunei stanno contro il legno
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

// Un idrovolante all'ormeggio. Il motore si avvia con la manovella, che sta davanti alla gondola: il motorista ci arriva in piedi sullo scafo, dietro la testa del pilota [F63, fotografie];
// chi tiene le ali e la coda sta in acqua. Dove si metta ognuno, e quanto ci metta, è [S]
void Avieri::in_laguna(Scena& s, double dt) {
    auto& v = s.corpi[S(aereo)];
    const V3 av = unita([&] { V3 a = v.q.ruota({1, 0, 0}); a.z = 0; return a; }());
    const double pr = std::atan2(av.y, av.x), tip = v.scheda().inferiore.semiapertura, xw = v.scheda().inferiore.x_attacco - 0.75;
    auto fondo = [&](V3 l) { V3 m = v.in_mondo(l); m.z = s.per_terra({m.x, m.y, s.terra(m)}); return m; };
    auto uomo = [&](int i) -> Uomo& { return s.uomini[S(chi[S(i)])]; };
    auto in_gamba = [&](int i) { return chi[S(i)] >= 0 && uomo(i).abile() && uomo(i).allarme <= 0; };
    auto posa = [&](int i, const Intento& t) {
        auto& u = uomo(i);
        if (u.fare != Fare::ruolo) u.da_fuori = t, u.imposta(Fare::ruolo, 0.55);
        u.da_fuori = t, u.vel_mezzo = {}, u.ha_meta = false;
    };
    auto cammina = [&](int i, V3 dove, double passo, double guarda) {
        auto& u = uomo(i);
        if (u.fare == Fare::ruolo) u.imposta(Fare::fermo, 0.5);
        if (std::hypot(u.pos.x - dove.x, u.pos.y - dove.y) > 0.25) u.meta = dove, u.ha_meta = true, u.passo_voluto = passo;
        else u.ha_meta = false, u.prua += std::clamp(std::remainder(guarda - u.prua, 2 * PI), -3 * dt, 3 * dt);
    };
    const auto [perno, coperta, giu, montante, bordo_, coda] = posti_di(v.scheda());
    auto alla_manovella = [&](double g, double sale) {           // sale: 0 in acqua, 1 sullo scafo
        const V3 a = fondo(giu), b = v.in_mondo(coperta), piedi{misto(a.x, b.x, liscio(0.35, 1, sale)), misto(a.y, b.y, liscio(0.35, 1, sale)), misto(a.z, b.z, liscio(0, 0.65, sale))};
        Corpo c = in_piedi(piedi, pr - 0.45 * sale - (1 - sale) * PI / 2, 0.05 + 0.25 * sale * (1 - sale) * 4, 0.12 + 0.18 * sale, uomo(0).mis, uomo(0).tempo);
        const V3 m = v.in_mondo(perno + V3{0.05, 0.15 * std::sin(g), -0.15 * std::cos(g)}), orlo = v.in_mondo(bordo_);
        c.i.mano[1] = sale > 0.9 ? m : orlo - av * 0.2, c.i.mano[0] = sale > 0.9 ? v.in_mondo(montante) : orlo + av * 0.2;      // la sinistra a un montante della gondola
        c.i.sguardo = unita((sale > 0.9 ? m : orlo) - (piedi + V3{0, 0, 1.6}));
        posa(0, c.i);
    };
    auto tiene_l_ala = [&](int i, double l) {
        const V3 piedi = fondo({xw + 0.05, l * (tip + 0.42), 0}), bordo = v.in_mondo({xw, l * (tip - 0.04), v.scheda().inferiore.z + 0.05 * tip});
        Corpo c = in_piedi(piedi, pr - l * PI / 2, 0.06, 0.16, uomo(i).mis, uomo(i).tempo + i);
        c.i.mano[0] = bordo + av * (0.16 * l), c.i.mano[1] = bordo - av * (0.16 * l), c.i.sguardo = unita(v.in_mondo({1.0, 0, 0.7}) - (piedi + V3{0, 0, 1.6}));
        posa(i, c.i);
        const double su = V3(v.in_mondo({xw, l * tip, 0.5})).z - v.in_mondo({xw, -l * tip, 0.5}).z;      // chi ha l'ala alta la tira giù, e lo scafo sta pari
        if (su > 0.1 && !v.fermo) v.spinte.push_back({v.id.fus, v.q.inversa({0, 0, -140}), {xw, l * tip, 0.5}, dt - 1e-6});
    };
    auto tiene_la_coda = [&] {
        const V3 piedi = fondo({coda.x, 0.62, 0}), dorso = v.in_mondo(coda);
        Corpo c = in_piedi(piedi, pr - PI / 2, 0.08, 0.20, uomo(3).mis, uomo(3).tempo);
        c.i.mano[0] = dorso + av * 0.20, c.i.mano[1] = dorso - av * 0.18, c.i.sguardo = unita(av + V3{0, 0, 0.1});
        posa(3, c.i);
        const double storta = std::remainder(pr - rotta_, 2 * PI);                                   // e tiene il muso dove deve andare, che l'elica lo porterebbe di lato
        if (!v.fermo) v.spinte.push_back({v.id.fus, {0, std::clamp(storta * 2500 + v.w.z * 1500, -350.0, 350.0), 0}, {coda.x, 0, coda.z - 0.10}, dt - 1e-6});
    };
    auto tutti_tengono = [&] {
        for (int i = 1; i < 3; ++i) if (in_gamba(i)) tiene_l_ala(i, i == 1 ? 1.0 : -1.0);
        if (in_gamba(3)) tiene_la_coda();
    };
    const Motore& mo = v.motore;
    if (!v.a_terra && s.alto(v.pos) > 4 && fase != Fase::liberi) vai(Fase::liberi), v.tacchi = false;
    switch (fase) {
        case Fase::pronti: if (da > 0.4) tutti_tengono(); break;
        case Fase::all_elica:
            tutti_tengono();
            if (!in_gamba(0)) break;
            if (const V3 q = fondo(giu); da < 0.1 && !lanciato_ && std::hypot(uomo(0).pos.x - q.x, uomo(0).pos.y - q.y) > 0.4) { cammina(0, q, 1.4, pr - PI / 2), da = std::min(da, 0.05); break; }
            angolo_ = 0, alla_manovella(0, lanciato_ ? 1.0 : liscio(0.0, 1.6, da)), v.sveglia();
            if (da > 1.9 && da - dt <= 1.9) dice = "«Contatto?»  «Contatto!»";
            if (da > 2.8) v.comandi.contatto = true, lanciato_ = false, vai(Fase::lancio);
            break;
        case Fase::lancio:
            tutti_tengono();
            if (!in_gamba(0)) { vai(Fase::pronti); break; }
            if (da < 2.2) angolo_ = 2.6 * da * da, v.piega_elica(0.5 * angolo_, dt, 0);       // due giri e mezzo di manovella, sempre più svelti
            alla_manovella(angolo_, 1);
            if (da > 2.2 && !lanciato_) lanciato_ = true, v.lancia_elica(s.amb, 0);
            if (da > 4.6 && (da > 8.6 || mo.giri > 0.20 * mo.giri0 || mo.giri < 0.09 * mo.giri0)) {
                if (mo.giri > 0.20 * mo.giri0) dice = "il motore gira", lanciato_ = false, vai(Fase::gira);
                else dice = mo.lanci > 2 ? "ancora niente: si riprova" : "non prende: si riprova", v.comandi.contatto = false, vai(Fase::all_elica);      // resta sullo scafo
            }
            break;
        case Fase::gira:
            tutti_tengono();
            if (in_gamba(0)) {
                if (da < 1.5) alla_manovella(angolo_, 1 - liscio(0, 1.4, da));
                else cammina(0, fondo({2.9, 2.6, 0}), 1.3, pr + PI);
            }
            if (!v.gira_qualcosa(3) && da > 2) vai(Fase::pronti);
            break;
        case Fase::via_tacchi:
            if (da < 0.5) tutti_tengono();
            else {
                v.tacchi = false;
                for (int i = 1; i < 4; ++i) if (in_gamba(i)) uomo(i).guarda = v.pos, uomo(i).interesse = 1, cammina(i, uomo(i).pos, 1, std::atan2(v.pos.y - uomo(i).pos.y, v.pos.x - uomo(i).pos.x));
            }
            if (in_gamba(0) && da < 0.5) cammina(0, fondo({2.2, tip + 2.2, 0}), 1.6, pr);
            if (da > 6) vai(Fase::liberi);
            break;
        default: break;                  // liberi, corre: come sul prato
    }
}

void Avieri::passo(Scena& s, double dt) {
    if (fase == Fase::nessuno) return;
    da += dt;
    if (in_acqua && fase < Fase::liberi) return in_laguna(s, dt);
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
