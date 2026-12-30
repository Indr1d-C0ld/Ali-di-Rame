#include "nucleo/avversario.hpp"

#include <algorithm>

namespace kots {

namespace {
double carico_alare(const Velivolo& v) {   // kg/m²: chi ne ha di più gira più largo
    const auto& s = v.scheda();
    return v.massa() / (2 * (s.superiore.semiapertura * s.superiore.corda + s.inferiore.semiapertura * s.inferiore.corda) * 0.95);
}
double verso(double a, double b, double passo) { return a < b ? std::min(b, a + passo) : std::max(b, a - passo); }
}  // namespace

const char* Avversario::nome(Fa f) {
    static constexpr const char* N[]{"cerca", "avvicina", "insegue", "spara", "schiva", "richiama", "rientra", "spegne", "atterra", "inerte", "vite", "allunga", "figura"};
    return N[static_cast<std::size_t>(f)];
}

// Un biplano è pieno di angoli ciechi: sotto il muso, dietro la coda in basso, coperto dall'ala alta
bool Avversario::scorge(const Velivolo& io, V3 p, const Scena& s) const {
    const V3 d = p - io.pos;
    const double l = norma(d), vista = io.vista();
    double chiaro = std::min(1.0, s.meteo.visibile_a(std::max(io.pos.z, p.z)) / 9000);
    if (s.meteo.buio() > 0) {
        chiaro *= s.meteo.ci_si_vede();
        for (const auto& c : s.corpi) if (&c != &io && !c.lontano && norma(c.pos - p) < 25) chiaro = std::max(chiaro, s.chiaro(c, io.pos.z));
    }
    const double lontano = (900 + 2600 * occhi()) * vista * chiaro;
    if (l > lontano || l < 1) return l < 1;
    if (s.amb.meteo && l > 90 && l > lontano * (1 - 0.96 * s.meteo.abbaglio(d))) return false;      // dal sole
    if (s.amb.meteo && l > 45 && s.meteo.velo(io.pos, p) > 0.8) return false;     // la nebbia, le nubi, un temporale in mezzo
    const V3 b = io.q.inversa(d) * (1 / l);
    if (l < 45) return true;
    if (b.x > 0.3 && b.z < -0.42 - 0.25 * b.x) return false;                    // il muso e l'ala bassa
    if (b.x < -0.35 && b.z < -0.12) return false;                              // sotto la coda
    if (b.z > 0.35 && b.z < 0.80 && b.x > 0.15 && std::abs(b.y) < 0.75) return s.t - visto_l_ < 1.2;   // l'ala alta: per un attimo ci si ricorda
    return b.x > -0.5 || std::fmod(s.t * 0.23 + bravura, 1.0) < 0.25 + 0.45 * occhi();   // alle spalle, solo quando si volta
}

void Avversario::punta(const Velivolo& io, V3 dove, double tiro, Comandi& c, bool mira) {
    dove = unita(dove);
    // la quota e la velocità sono soldi: si spendono, ma non si va in rosso. Il mirino vicino al bersaglio resta sul bersaglio
    const bool quasi = mira && std::acos(std::clamp(punto(dove, io.q.ruota({1, 0, 0})), -1.0, 1.0)) < 0.10;
    if (!quasi || alto_ < 160) {
        const double scende = -std::max(0.0, alto_ - 220) / 16.0;                               // quanto si può scendere da qui, m/s
        dove.z += std::clamp((scende - io.vel.z) * 0.07, 0.0, 1.4);
        // chi scappa in picchiata non si insegue a rotta di collo: oltre la propria andatura si spiana e la velocità torna quota
        const double andatura = io.scheda().storia.vmax_kmh / 3.6 * (io.scheda().motore.rotativo ? 1.06 : 1.26) + 3 * guida();
        dove.z += std::clamp((io.velocita - andatura) * 0.05, 0.0, 0.9);
        if (io.velocita < 40) dove.z = std::min(dove.z, std::max(-0.35, (io.velocita - 32) * 0.07));
        dove = unita(dove);
    }
    const V3 f = io.q.ruota({1, 0, 0}), b = io.q.inversa(dove);
    const double fuori = std::acos(std::clamp(b.x, -1.0, 1.0)), v = std::max(24.0, io.velocita);
    const auto& lim = io.scheda().limiti;
    double regge = io.scheda().tirabile() * (0.50 + 0.17 * guida()), stanco = 0;                        // nessuno tira fino a rompere: si ferma al primo scricchiolio
    for (const auto& p : io.parti)
        if (p.attiva && p.tipo == Tipo::ala) stanco = std::max(stanco, p.giunto.uso + 0.5 * p.giunto.crepa[0]);
    regge *= 1 - 0.7 * liscio(0.62, 0.95, stanco);
    // L'accelerazione che porta il muso dove si vuole, più il peso da reggere: la portanza deve puntare lì. Così l'inclinazione è quella che serve, e non un coltello per ogni correzione
    V3 e = dove - f * punto(dove, f);
    e = norma(e) > 1e-6 ? unita(e) : V3{0, 0, 1};
    const V3 su = V3{0, 0, 1} - f * f.z;
    const double gira = std::min((mira ? 1.5 + 0.7 * guida() : 1.1) * fuori, 1.6);
    V3 a = (e * gira + (mira ? linea_ - f * punto(linea_, f) : V3{})) * v + su * G0;
    // un biplano rolla piano: chi si rovescia per seguire uno che sta sotto si ritrova in picchiata verticale. Si vira al coltello, non di più, a meno d'avere quota da spendere
    const V3 ab = io.q.inversa(a);
    const double sbanda = std::atan2(io.q.ruota({0, 1, 0}).z, io.q.ruota({0, 0, 1}).z), massimo = (1.25 + 0.20 * guida() + 0.6 * liscio(900, 1600, alto_) * liscio(48, 40, io.velocita)) * misto(0.66, 1.0, liscio(90, 300, alto_));   // vicino a terra nessuno si mette di coltello: un'ala che molla lì non si riprende
    const double giu = std::clamp(std::remainder(sbanda + std::atan2(-ab.y, ab.z), 2 * PI), -massimo, massimo) - sbanda;
    double vuole = std::clamp(norma(a) / G0 * std::max(0.0, std::cos(giu)), 0.0, 1 + (regge - 1) * tiro * (1 - 0.38 * std::min(1.0, std::abs(io.w.x) / 1.2) * liscio(42, 54, io.velocita)));   // g: prima si mette la portanza dalla parte giusta, poi si tira
    // in giostra vince chi conserva la velocità: l'inesperto tira finché l'ala trema e resta lì appeso, l'esperto molla un filo e gira quanto l'aereo regge senza rallentare
    if (!quasi) vuole = std::min(vuole, misto(9.0, std::max(1.0, 0.80 * std::pow(io.velocita / Manovra::stallo(io), 2.0)), liscio(0.35, 0.80, guida())));
    const double dolce = std::clamp((42 / v) * (42 / v), 0.22, 1.0);      // in velocità la stessa barra porta tre volte il carico: la mano deve essere tre volte più leggera
    // la mano smorza: con meno di così l'Hanriot, che è leggero di muso, balla fra mezzo g e quattro due volte al secondo, e il legno si stanca fino a cedere
    integ_ = std::clamp(integ_ + passo_ * 0.9 * dolce * (vuole - io.carico), -0.45 * dolce, 0.9);
    c.beccheggio = std::clamp(integ_ + 0.16 * dolce * (vuole - io.carico) + io.w.y * 0.60 * dolce, -0.6 * dolce, 1.0);
    // chi conosce una macchina lenta a rispondere toglie barra prima: col gesto di tutte il Phönix ondeggiava da un'ala all'altra dietro al bersaglio, e non lo prendeva
    const double smorza = 0.55 + std::clamp((io.scheda().leve.prontezza - 0.10) * 8, 0.0, 0.30);
    c.rollio = std::clamp(giu * 1.9 - io.w.x * smorza, -1.0, 1.0);
    c.imbardata = std::clamp(-io.beta * 2.5, -0.6, 0.6);
    if (mira && fuori < 0.12) c.imbardata = std::clamp(c.imbardata - std::atan2(b.y, b.x) * 4.0 * liscio(0.12, 0.05, fuori) + io.w.z * 0.35, -0.8, 0.8);   // l'ultimo grado lo mette il piede
    c.beccheggio -= std::max(0.0, io.alfa - (0.215 - 0.025 * guida())) * (6 + 3 * guida()) + std::max(0.0, io.carico - regge) * 0.45;   // lo stallo e il carico si sentono nella barra
    if (io.velocita < 27) c.beccheggio = std::min(c.beccheggio, 0.10 - (27 - io.velocita) * 0.06);
    const double troppo = lim.picchiata_rottura_kmh / 3.6 * (0.62 + 0.06 * guida());
    if (io.velocita > troppo) c.manetta = 0.2, c.beccheggio = std::max(c.beccheggio, 0.12);
    c.imbardata *= std::clamp((40 / io.velocita) * (40 / io.velocita), 0.15, 1.0);                                                    // piede leggero, in velocità
    if (io.scheda().motore.rotativo && io.velocita > 62) c.manetta = 0.35;                                                          // l'Hanriot non insegue in picchiata chi pesa di più
    // più si va forte, meno barra si dà, e meno ancora mentre le ali girano: tirare e rollare insieme carica una semiala sola
    c.beccheggio = std::clamp(c.beccheggio, -0.7, std::clamp(1.18 * (36 / io.velocita) * (36 / io.velocita) * (1 - 0.6 * liscio(0.55, 0.90, stanco)) * (1 - 0.40 * std::min(1.0, std::abs(io.w.x) / 1.4) * liscio(42, 55, io.velocita)), 0.10, 1.0));
    c.rollio *= std::clamp((50 / io.velocita) * (50 / io.velocita), 0.35, 1.0);
    const double roll = std::atan2(io.q.ruota({0, 1, 0}).z, io.q.ruota({0, 0, 1}).z), piega = alto_ < 260 ? 0.95 + 0.7 * alto_ / 260 : 9.0;
    if (std::abs(roll) > piega) c.rollio = std::clamp((std::copysign(piega, roll) - roll) * 2.2 - io.w.x * 0.5, -1.0, 1.0);          // vicino a terra niente ali a coltello
}

// Un aereo pesante contro uno che gira meglio: la quota è l'arma. Si scende, si tira una raffica, e con la velocità che resta si torna su dritti; mai più di mezzo giro.
// Chi non ha quota se la prende prima, lontano
void Avversario::picchia(const Velivolo& io, V3 davanti, double l, double dt, Comandi& c) {
    const V3 avanti = io.q.ruota({1, 0, 0}), o = unita(V3{avanti.x, avanti.y, 1e-6}), r = stima_p_ - io.pos;
    const double fuori = std::acos(std::clamp(punto(unita(davanti), avanti), -1.0, 1.0)), chiude = -punto(stima_v_ - io.vel, unita(r));
    const bool mi_punta = punto(unita(stima_v_), unita(-r)) > 0.86 && punto(avanti, unita(r)) < 0.3;
    auto passa_a = [&](Passata p) { if (passata_ != p) passata_ = p, passata_da_ = 0; };
    passata_da_ += dt;
    switch (passata_) {
        case Passata::attacca:
            linea_ = ((stima_v_ - io.vel) - unita(r) * punto(stima_v_ - io.vel, unita(r))) * (0.85 / std::max(40.0, l));
            // si arriva da dietro, non di fronte: da lontano si mira un poco oltre la sua coda, da vicino al punto dove sarà
            punta(io, l > 300 ? unita(davanti - unita(stima_v_) * std::min(150.0, 0.4 * (l - 300) + 20)) : unita(davanti) + errore_, 1.0, c, l < 300);
            // in picchiata l'elica trascina il motore oltre la fascia in cui il sincronizzatore è in passo: il gas si toglie prima, non quando si vuole sparare
            for (const auto& m : io.armi)
                if (!m.mobile && !m.fuori_disco && l < 600 && m.giri_max > 0) c.manetta = std::min(c.manetta, std::clamp(1 - (io.giri_minuto() - 0.95 * m.giri_max) / (0.06 * m.giri_max), 0.25, 1.0));
            if ((l < 330 && fuori > 0.75) || (l < 260 && chiude < 2 && fuori > 0.30) || l < 38) passa_a(Passata::risale);
            break;
        case Passata::risale: {        // su dritti finché la velocità paga; se lui è in coda e a tiro, prima giù e via
            const bool scappa = mi_punta && l < 300;
            // si risale voltandosi verso di lui: andando dritti ci si ritrovava a mezzo chilometro, e lui aveva il tempo di girarsi e venire incontro
            const V3 torna = scappa || io.velocita < 38 ? V3{} : unita(V3{r.x, r.y, 1e-6}) * 1.5;
            punta(io, o + torna + V3{0, 0, scappa ? (alto_ > 350 ? -0.20 : 0.0) : 0.08 + 0.50 * liscio(38, 60, io.velocita)}, 0.8, c, false);
            // la velocità è finita, oppure si è già larghi: con quota da spendere si torna giù, senza si va a prenderla. In salita a regime non si scende mai sotto la velocità di salita
            if (!scappa && (io.velocita < 41 || passata_da_ > 9 || l > 520)) passa_a(io.pos.z - stima_p_.z > 90 + 60 * maniera.alto && l > 260 ? Passata::attacca : Passata::prende_quota);
            break;
        }
        case Passata::prende_quota: {  // via da lui, alla velocità di salita, e si volta quando c'è spazio
            const V3 via = unita(V3{-r.x, -r.y, 1e-6});
            punta(io, o * 0.8 + via * 0.6 + V3{0, 0, io.velocita > 36 ? 0.16 : 0.04}, 0.6, c, false);
            const double sopra_ = io.pos.z - stima_p_.z;
            if (l > 620 || (l > 330 && sopra_ > 90) || passata_da_ > 22) passa_a(Passata::attacca);
            else if (mi_punta && l < 260) passa_a(Passata::risale);
        }
    }
}

// Prima di attaccare, da lontano: vale la pena di fare un giro più lungo per non essere visti? Si guarda dov'è il sole e che nubi ci sono, non attraverso.
// Il sole chiede quota: se per averlo alle spalle bisognerebbe arrampicarsi troppo, si lascia stare
bool Avversario::apposta(const Velivolo& io, const Velivolo& lui, Scena& s) {
    if (!s.amb.meteo || (maniera.sole <= 0 && maniera.nubi <= 0)) return false;
    const bool nuovo = memoria_.empty() || s.t - visto_l_ > 15;
    const V3 p = nuovo ? lui.pos : stima_p_, v = nuovo ? lui.vel : stima_v_, r = p - io.pos;
    const double l = norma(r);
    auto lascia = [&](double fra) { agguato = Agguato::no, posta_poi_ = s.t + fra; return false; };
    const bool scoperto = l < 1100 && punto(unita(v), unita(-r)) > 0.88;       // ci viene incontro: la sorpresa è finita
    if (l < 480 || l > 5000 || scoperto || mischia > 25) return agguato == Agguato::no ? false : lascia(30);
    const V3 sole = unita(s.meteo.sole);
    auto dal_sole = [&](V3 q, V3& dove) {                                       // fin dove si riesce a mettersi fra lui e il sole
        if (sole.z < 0.06 || s.meteo.coperto() || s.meteo.buio() > 0.3) return false;
        const double sale = io.pos.z - q.z + 0.07 * norma(V3{r.x, r.y, 0}), fino = std::min(1300.0, sale / sole.z);
        return fino > 450 && (dove = q + sole * std::clamp(punto(io.pos - q, sole), 450.0, fino), true);      // il punto più comodo di quella linea
    };
    if (agguato != Agguato::no) {
        if (s.t - posta_da_ > 100) return lascia(45);
        if (agguato == Agguato::sole) {
            if (s.meteo.abbaglio(unita(io.pos - p)) > 0.55 || !dal_sole(p + v * std::min(20.0, norma(posta - io.pos) / 50), posta)) return lascia(40);      // ci siamo: giù
        }
        if (agguato == Agguato::nube && norma(posta - io.pos) < 220) return lascia(40);
        return true;
    }
    if (s.t < posta_poi_ || l < 750) return false;
    posta_poi_ = s.t + 5;
    double meglio = 0.12;
    if (V3 q; maniera.sole > 0 && s.meteo.abbaglio(unita(io.pos - p)) < 0.4 && dal_sole(p + v * std::min(25.0, l / 50), q)) {
        const double giro = norma(q - io.pos) + norma(p + v * 15 - q) - l;
        if (const double vale = maniera.sole - giro / 3200; vale > meglio) meglio = vale, agguato = Agguato::sole, posta = q;
    }
    if (maniera.nubi > 0 && !s.meteo.coperto()) {
        std::vector<Cumulo> q;
        s.meteo.presso(p + r * -0.3, 0.5 * l + 500, q);
        for (const auto& c : q) {
            if (c.r < 240 || c.h < 180 || c.sfatta > 0.4) continue;
            const double z = std::clamp(io.pos.z, c.pos.z + 0.3 * c.h, c.pos.z + 1.05 * c.h);
            const V3 cuore{c.pos.x, c.pos.y, z}, fra = p + v * (norma(cuore - io.pos) / 48);          // dove sarà lui quando saremo là
            const V3 via = unita(V3{cuore.x - fra.x, cuore.y - fra.y, 1e-6}), dove = cuore + via * (1.15 * c.r);
            const double esce = norma(cuore - fra) - c.r, giro = norma(dove - io.pos) + norma(fra - dove) - l;
            if (esce < 120 || esce > 900 || z < fra.z - 60 || z - io.pos.z > 0.07 * norma(dove - io.pos) + 20) continue;       // si sbuca vicino, e non da sotto
            if (const double vale = maniera.nubi - giro / 2600 - esce / 4000; vale > meglio) meglio = vale, agguato = Agguato::nube, posta = dove;
        }
    }
    if (agguato == Agguato::no) return false;
    posta_da_ = s.t, ++agguati[static_cast<std::size_t>(agguato)];
    return true;
}

Comandi Avversario::comanda(const Velivolo& io, const Velivolo& lui, Scena& s) {
    const double dt = prima_ < 0 ? PASSO : std::max(1e-4, s.t - prima_);
    prima_ = s.t, da += dt, passo_ = dt;
    Comandi c;
    c.rubinetto = io.comandi.rubinetto, c.pompa = io.comandi.pompa, c.manetta = 1;
    auto diventa = [&](Fa f) { if (fa != f) fa = f, da = 0; };
    const V3 poi = io.pos + io.vel * 2.5, dopo = io.pos + io.vel * 6;
    const double terra = std::max({s.terra(io.pos), s.terra(poi), s.terra(dopo)}), alto = io.pos.z - terra;
    const bool spento = io.motore.grippato || io.motore.scollegato || !io.parti[static_cast<std::size_t>(io.id.motore)].attiva || io.motore.resa() < 0.2 || (io.motore.mancanza > 0.95 && io.motore.giri < 0.4 * io.motore.giri0 && da > 0.0);
    if (!io.comandabile()) {
        diventa(Fa::inerte);
        return c_ = Comandi{};
    }
    // --- chi e dove: si guarda dieci volte al secondo, e si reagisce a quello che si è visto un attimo prima
    if (memoria_.empty() || s.t - memoria_.back().t > 0.1) {
        vede = scorge(io, lui.pos, s);
        if (vede) memoria_.push_back({s.t, lui.pos, lui.vel, 0}), visto_l_ = s.t;
        const double sbaglia = (0.022 - 0.016 * occhio() + 0.035 * std::max(0.0, 0.42 - occhio())) / std::max(0.25, io.vista());        // rad: l'anticipo a occhio non è mai esatto
        errore_ = errore_ * 0.93 + V3{s.caso.uniforme(-1, 1), s.caso.uniforme(-1, 1), s.caso.uniforme(-1, 1)} * (sbaglia * 0.55);
    }
    const double ritardo = 0.55 - 0.16 * (occhi() + guida());
    while (memoria_.size() > 1 && memoria_[1].t < s.t - ritardo) memoria_.pop_front();
    if (!memoria_.empty()) stima_p_ = memoria_.front().p + memoria_.front().v * (s.t - memoria_.front().t), stima_v_ = memoria_.front().v;
    const bool sa = s.t - visto_l_ < (agguato == Agguato::nube ? 16.0 : 6.0);        // chi si è nascosto dietro una nube tiene a mente dov'era
    const V3 r = stima_p_ - io.pos, avanti = io.q.ruota({1, 0, 0});
    const double l = norma(r);
    const double roll_ = std::atan2(io.q.ruota({0, 1, 0}).z, io.q.ruota({0, 0, 1}).z);
    const bool in_figura = fa == Fa::figura && figura.in_corso(), avvitato_apposta = in_figura && figura.f == Acrobazia::vite;
    // --- la vite: barra avanti, piede contrario, gas ridotto, e aspettare. Chi è bravo la riconosce prima
    if (fa != Fa::vite && !avvitato_apposta && std::abs(io.alfa) > 0.23 && std::abs(io.w.x) > 1.9) avvita_ += dt;
    else if (fa != Fa::vite) avvita_ = std::max(0.0, avvita_ - 2 * dt);
    if (fa != Fa::vite && fa != Fa::inerte && !in_figura && avvita_ > 0.75 - 0.45 * guida()) prima_di_ = fa, diventa(Fa::vite), ++viti;
    if (fa == Fa::vite) {
        c.beccheggio = -0.45, c.rollio = 0, c.imbardata = std::clamp(io.w.z * 2.0 + io.w.x * 0.35, -1.0, 1.0), c.manetta = 0.25;
        if (std::abs(io.w.x) < 1.0 && std::abs(io.alfa) < 0.17 && da > 0.3) avvita_ = 0, diventa(prima_di_ >= Fa::rientra && prima_di_ < Fa::vite ? prima_di_ : Fa::richiama);
        else return c_ = c;
    }
    // --- ha ancora senso combattere?
    int armi = 0;
    for (const auto& a : io.armi) armi += a.serve();
    double ferita = 0;
    ferita += 1.2 * (1 - io.pilota.coscienza) + 0.10 * (5.0 - io.pilota.sangue) + 0.9 * (1 - io.pilota.forza_braccia()) + 1.4 * io.pilota.ustioni;
    ferita += 0.9 * io.motore.usura + 1.5 * (1 - io.motore.resa()) + (io.motore.perdita_acqua > 0.04 ? 0.5 : 0.0) + (io.olio_perso > 0.02 ? 0.45 : 0.0) + (io.fumo_benzina > 0.02 ? 0.35 : 0.0) + 0.6 * (1 - io.vista());
    for (const auto& p : io.parti)
        if (p.tipo == Tipo::ala) ferita += !p.attiva ? 1.0 : 0.35 * (1 - std::min(p.giunto.vivo[0], p.giunto.due ? p.giunto.vivo[1] : 1.0) * p.sano) + 0.15 * (1 - p.tela);
    // chi ha visto l'altro finire non gli gira sopra: un'occhiata e si torna
    rancore = std::max(0.0, rancore - 0.0015 * dt);
    if (lui.numero != chi_) chi_ = lui.numero, vinto_ = freddo_ = 0, fine_ = 4, sentenza = Sentenza::nessuna;
    if (vede && battuto(lui, l)) {
        vinto_ += dt, freddo_ = 0;
        if (sentenza == Sentenza::nessuna && vinto_ > 0.4 + 0.9 * (1 - occhi())) {        // ci vuole un momento per capirlo: intanto si spara ancora
            giudica(io, lui, s, l);
            fine_ = vinto_ + (sentenza == Sentenza::finisce ? 9 + 12 * accanimento : sentenza == Sentenza::segue ? 14.0 : 3.5);
        }
        if (sentenza != Sentenza::nessuna && (lui.a_terra || (sentenza == Sentenza::segue && alto < sotto + 120))) fine_ = std::min(fine_, vinto_ + 2);
    } else if (vede && vinto_ > 0 && (freddo_ += dt) > 1.2) vinto_ = 0, sentenza = Sentenza::nessuna;       // si è ripreso: fingeva, o ha riavuto il motore
    if (io.fuoco_massimo() > 0.12) diventa(Fa::spegne);
    else if (fa != Fa::atterra && (spento || (fa != Fa::spegne && !in_figura && ripiego.pensa(io, s, ferita, cuore(), prudenza)))) diventa(Fa::atterra);
    else if (fa != Fa::rientra && fa != Fa::atterra && fa != Fa::spegne && !in_figura && (armi == 0 || vinto_ > fine_ || ferita > 1.35 - 0.7 * prudenza + 0.5 * (cuore() - 0.5) || io.benzina() < 6)) diventa(Fa::rientra);
    if (sa && l < 900) mischia += dt;
    if (mischia > pazienza && !in_figura && fa != Fa::rientra && fa != Fa::atterra && fa != Fa::spegne && fa != Fa::spara && !(l < 260 && punto(unita(r), avanti) > 0.8) && !(l < 260 && punto(unita(-r), unita(stima_v_)) > 0.9)) diventa(Fa::rientra);   // non quando sta per tirare, né con l'altro già in coda
    if (fa == Fa::spegne && io.fuoco_massimo() <= 0.02) diventa(io.motore.contatto && !spento ? Fa::rientra : Fa::atterra);
    if (fa == Fa::spegne) {            // chiudere la benzina, scivolare d'ala perché le fiamme vadano dall'altra parte, e giù
        c.benzina = false, c.manetta = 0, c.contatto = false;
        const double roll = roll_;
        c.rollio = std::clamp((0.45 - roll) * 1.8 - io.w.x * 0.5, -1.0, 1.0), c.imbardata = -1.0, c.beccheggio = std::clamp((-0.22 - std::asin(std::clamp(avanti.z, -1.0, 1.0))) * 2.0 + io.w.y * 1.2, -0.6, 0.6);
        if (alto < 90) return c_ = plana_.atterra(io, terra), c_.benzina = false, c_;
        return c_ = c;
    }
    const bool addosso_ora = sa && punto(unita(r), avanti) < 0.1 && punto(lui.q.ruota({1, 0, 0}), unita(-r)) > 0.8;
    if (fa == Fa::atterra) {
        if (da <= dt * 1.5) plana_.prua = std::atan2(avanti.y, avanti.x);
        c = plana_.plana(io, s, nullptr);
        ripiego.mano(io, alto, guida(), c);
        // chi ha il nemico alle spalle e non può più difendersi, a volte alza le mani
        if (da > 1.5 && addosso_ora && l < 260 && !ripiego.alza) ripiego.alza = s.caso.uniforme() < dt * (0.10 + 0.45 * prudenza) * (1.2 - cuore());
        return c_ = c;
    }
    if (fa == Fa::rientra) {           // muso verso casa, in leggera discesa per fare velocità; a zigzag se lo inseguono
        const bool braccato = sa && l < 350 && punto(unita(r), avanti) < -0.3;
        if (s.t > cambia_) cambia_ = s.t + s.caso.uniforme(1.5, 3.2), lato_ = -lato_;
        plana_.prua = casa + (braccato ? 0.5 * lato_ : 0.0), plana_.quota = std::max(terra + 260.0, io.pos.z - 60), plana_.velocita = 45;
        c = plana_.comanda(io);
        if (std::abs(roll_) > 0.95) c.rollio = std::clamp(-roll_ * 1.6 - io.w.x * 0.5, -1.0, 1.0), c.beccheggio = 0.12, c.imbardata = std::clamp(-io.beta * 2.5, -0.6, 0.6);   // prima le ali, poi la barra
        c.beccheggio -= std::max(0.0, io.alfa - 0.19) * 7;
        c.manetta = io.motore.usura > 0.3 || io.motore.acqua_t > 95 ? 0.6 : 1.0;
        return c_ = c;
    }
    // --- la terra viene prima di tutto
    const double cade = std::max(0.0, -io.vel.z), serve = 46 + cade * 1.3 + cade * io.velocita / 15.0 + cade * 1.3 * std::max(0.0, std::abs(roll_) - 0.5);   // con le ali storte prima bisogna raddrizzarle
    alto_ = alto;
    if (alto < std::max(serve, 60.0) && io.vel.z < 1.5) diventa(Fa::richiama);
    if (fa == Fa::richiama) {
        if (alto > serve + 70 && io.vel.z > -1) diventa(Fa::cerca);
        const double roll = roll_;
        c.rollio = std::clamp(-roll * 2.0 - io.w.x * 0.5, -1.0, 1.0), c.beccheggio = std::clamp((std::abs(roll) < 0.9 ? 0.80 : 0.05) - std::max(0.0, io.alfa - 0.20) * 7 - std::max(0.0, io.carico - 0.62 * io.scheda().tirabile()) * 0.45, -0.3, 0.9), c.manetta = io.velocita > 55 ? 0.3 : 1.0;
        // in velocità si tira piano, e meno ancora finché le ali girano: tirare e rollare insieme carica una semiala sola
        c.beccheggio = std::min(c.beccheggio, std::clamp(1.35 * (36 / io.velocita) * (36 / io.velocita), 0.18, 0.9) * (1 - 0.55 * std::min(1.0, std::abs(io.w.x) / 1.4)));
        c.rollio *= std::clamp((44 / io.velocita) * (44 / io.velocita), 0.35, 1.0);
        if (const double muso = std::asin(std::clamp(avanti.z, -1.0, 1.0)); muso > 0.12) c.beccheggio = std::min(c.beccheggio, std::clamp((0.26 - muso) * 2.2 + io.w.y * 0.5 + 0.12, -0.5, 0.9));   // fuori dalla picchiata si sale piano: a candela si resta senza velocità
        c.beccheggio = verso(c_.beccheggio, c.beccheggio, dt * 2.2);
        return c_ = c;
    }
    for (double& x : delusa_) x = std::max(0.0, x - 0.02 * dt);
    if (fa == Fa::figura) {
        if (figura.in_corso()) return c_ = figura.passo(io, alto, dt);
        if (figura.fine == Manovra::Fine::mancata) ++sbagliate[static_cast<std::size_t>(mossa)], delusa_[static_cast<std::size_t>(mossa)] += 0.45;
        diventa(sa ? Fa::insegue : Fa::cerca), prossima_ = s.t + 0.6;
    }
    // chi pesa sensibilmente di più, e lo sa, non accetta la giostra
    const bool pesante = bravura > 0.22 && !io.scheda().biposto() && !lui.scheda().biposto() && (maniera.alto > 0.6 || carico_alare(io) > 1.12 * carico_alare(lui) || io.scheda().motore.a_v);      // lo SPAD non fa la giostra con nessuno: picchia, spara, risale
    // --- mi sta addosso?
    const V3 suo = unita(stima_v_);
    if (fa == Fa::vite) diventa(Fa::cerca);
    const bool addosso = sa && l < 330 && punto(suo, unita(-r)) > 0.90 && punto(avanti, unita(r)) < 0.2;
    if (addosso && fa != Fa::schiva && !(pesante && l > 120 && io.velocita > 44 && passata_ != Passata::attacca)) {
        diventa(Fa::schiva), cambia_ = s.t + s.caso.uniforme(1.8, 4.0);
        const V3 b = io.q.inversa(r);
        lato_ = b.y > 0 ? 1 : -1;      // si vira verso chi attacca: gli si toglie il tiro
        if (io.scheda().motore.rotativo && s.caso.uniforme() < 0.4 + 0.4 * guida()) lato_ = -1;   // il rotativo a destra gira prima
        prossima_ = 0;
    }
    // si pensa a scatti: chi ha esperienza più spesso, e ricorda che cosa un momento fa non è servito
    if (acrobazia && fa == Fa::schiva && addosso && s.t > prossima_) {
        if (prossima_ > 0) delusa_[static_cast<std::size_t>(mossa)] += 0.22;
        prossima_ = s.t + 2.6 - 1.4 * bravura;
        const Mossa m = scegli(io, lui, s, alto, ferita, true);
        forbice_ = m == Mossa::forbice;
        if (intraprende(m, io, s)) return diventa(Fa::figura), c_ = figura.passo(io, alto, dt);
        if (m == Mossa::picchiata) via_ = {}, fuga_ = s.caso.uniforme(7, 12);
        else if (m == Mossa::nube) via_ = rifugio_, fuga_ = s.caso.uniforme(12, 18);
        else if (m == Mossa::amici) via_ = amici, fuga_ = s.caso.uniforme(9, 14);
        if (fuga_ > 0) diventa(Fa::allunga), braccato_ = 0;
    }
    // passato dietro senza essere una minaccia: come ci si volta è una scelta
    visto_dietro_ = sa && !addosso && l > 110 && l < 800 && punto(avanti, unita(r)) < -0.30 ? visto_dietro_ + dt : 0;
    if (acrobazia && visto_dietro_ > 0.35 && fuga_ <= 0 && s.t > prossima_ && fa != Fa::schiva && fa != Fa::allunga && !lui.scheda().biposto()) {
        prossima_ = s.t + 4.5 - 1.5 * bravura;
        if (const Mossa m = scegli(io, lui, s, alto, ferita, false); figura_di(m) != Acrobazia::nessuna && intraprende(m, io, s)) return passata_ = Passata::attacca, diventa(Fa::figura), c_ = figura.passo(io, alto, dt);
    }
    if (fa == Fa::schiva) {
        if (!addosso && da > 1.6) diventa(Fa::insegue);
        // la forbice: appena chi insegue passa di là per lo slancio, si rovescia la virata e lui resta davanti
        if (forbice_ && da > 0.8 && l < 260 && io.q.inversa(r).x > -0.75 * l && io.q.inversa(r).y * lato_ < 0) lato_ = -lato_, da = 0, cambia_ = s.t + s.caso.uniforme(2.0, 3.6);
        if (s.t > cambia_) cambia_ = s.t + s.caso.uniforme(1.6, 3.6), lato_ = s.caso.uniforme() < 0.35 ? -lato_ : lato_;
        const V3 o = unita(V3{avanti.x, avanti.y, 0}), fianco = V3{-o.y, o.x, 0} * lato_;
        punta(io, o * 0.25 + fianco + V3{0, 0, alto > 500 ? -0.22 : io.velocita > 38 ? 0.05 : -0.05}, 1.0, c, false);
    } else if (!sa) {                  // perso di vista: si allarga il cerchio e si guarda
        diventa(Fa::cerca);
        const V3 o = unita(V3{avanti.x, avanti.y, 0}), verso_ = da < 4 && visto_l_ > 0 ? unita(r) : o + V3{-o.y, o.x, 0} * (0.5 * lato_);
        punta(io, verso_ + V3{0, 0, io.velocita > 36 ? 0.10 : -0.02}, 0.55, c, false);
    } else {
        const double v0 = io.armi.empty() ? 700 : io.armi[0].v0, ka = (io.armi.empty() ? 0.0011 : io.armi[0].k) * aria_rada(io.pos.z), tempo_ = (std::exp(ka * l) - 1) / (ka * (v0 + 5));
        const V3 davanti = r + (stima_v_ - io.vel) * tempo_ + V3{0, 0, 0.5 * G0 * tempo_ * tempo_};      // dove sarà, meno la caduta
        const double mira = std::acos(std::clamp(punto(unita(davanti), avanti), -1.0, 1.0));
        const bool biposto = lui.scheda().biposto() && (lui.scheda().grande() ? lui.in_se(2) : lui.scheda().a_prua() ? false : lui.c_e_osservatore()) && bravura > 0.35;
        if (l > 420 && !(pesante && !biposto && passata_ != Passata::attacca)) {
            diventa(Fa::avvicina);
            // da lontano si guadagna quota, e si punta un poco dietro la coda
            // e chi ha una sua maniera ci mette la sua: più in alto, o dalla parte del sole
            const V3 sole_ = maniera.sole > 0 && s.amb.meteo && s.meteo.sole.z > 0.05 && l > 500 ? s.meteo.sole * (maniera.sole * std::min(700.0, 0.5 * l)) : V3{};
            const V3 dietro = sole_ + V3{0, 0, maniera.alto * std::min(320.0, 0.30 * (l - 420))} + (biposto && alto > 320 ? r - suo * std::min(320.0, 0.45 * l) + V3{0, 0, -std::min(90.0, 0.10 * l + 20)} : r - suo * std::min(160.0, 0.25 * l) + V3{0, 0, std::min(120.0, 0.18 * l) * (0.3 + bravura)});
            punta(io, apposta(io, lui, s) ? posta - io.pos : dietro, 0.7, c, false);
        } else {
            if (fa != Fa::spara) diventa(Fa::insegue);
            const double chiude = -punto(stima_v_ - io.vel, unita(r));
            const double tiro = misto(185 + 75 * (1 - occhio()), 70.0, maniera.vicino);        // quasi tutti sparavano troppo presto e da troppo lontano
            // un biposto si difende da dietro: ci si porta nell'ombra della sua coda, più in basso, all'andatura sua, e si sale a sparare di lì.
            // Se lui vira e l'ombra scappa via non si resta a fare da bersaglio: o si spara lo stesso, da vicino, o ci si butta giù e si ricomincia
            const V3 vista_ = lui.q.inversa(-r) * (1 / std::max(1.0, l));
            const bool coperto = vista_.x < -0.4 && vista_.z < -0.15 && std::abs(vista_.y) < 0.25;
            if (biposto && forza_ > 0) {
                forza_ -= maniera.vicino > 0 && l > 1.2 * tiro && chiude > 2 ? dt * std::max(0.0, 1 - 1.15 * maniera.vicino) : dt;       // chi spara solo da vicino non volta prima di esserci arrivato
                if (forza_ <= 0 && !coperto && l < 230) allo_scoperto_ = 0, fuga_ = s.caso.uniforme(5, 8), via_ = {}, diventa(Fa::allunga);   // la passata è finita: giù, fuori tiro
            } else if (biposto) {
                allo_scoperto_ = coperto || l > 260 ? std::max(0.0, allo_scoperto_ - dt) : allo_scoperto_ + dt;
                if (l < 125 || allo_scoperto_ > 3.5 - 1.5 * cuore()) forza_ = 3.5 + 3.0 * cuore(), allo_scoperto_ = 0;
            }
            if (pesante && !biposto) picchia(io, davanti, l, dt, c);
            else if (biposto && !coperto && forza_ <= 0 && alto > 260) {
                const V3 ombra = stima_p_ - suo * 95.0 + V3{0, 0, -30.0} - io.pos;
                const double manca = norma(ombra), vorrei = norma(stima_v_) + std::clamp((punto(ombra, suo)) / 5.0, -8.0, 16.0);
                linea_ = {};
                punta(io, manca > 25 ? ombra + stima_v_ * std::clamp(manca / 45, 0.8, 3.0) : suo * 60.0 + ombra, 0.85, c, false);
                c.manetta = std::min(c.manetta, std::clamp(0.62 + (vorrei - io.velocita) * 0.09, 0.15, 1.0));
            } else if (l < 55 - 15 * maniera.vicino && chiude > 6 && punto(unita(r), avanti) > 0.6) {   // si sta per finirgli addosso: via, di lato e in su
                punta(io, avanti + io.q.ruota({0, lato_ * 0.6, 0.8}), 0.8, c, false);
            } else {
                linea_ = ((stima_v_ - io.vel) - unita(r) * punto(stima_v_ - io.vel, unita(r))) * (0.85 / std::max(40.0, l));   // il bersaglio attraversa: il muso deve già muoversi con lui
                punta(io, unita(davanti) + errore_, 1.0, c, true);
                if (l < 160 && chiude > 10 && mira < 0.5) c.manetta = 0.45;                          // non sorpassarlo
            }
            const double largo = (3.2 - 0.9 * occhio()) / std::max(20.0, l) + 0.011;
            pausa_ -= dt;
            if (raffica_ > 0) {
                raffica_ -= dt, c.fuoco = mira < 2.2 * largo && l < 1.5 * tiro;
                if (raffica_ <= 0) pausa_ = s.caso.uniforme(0.25, 0.9);
            } else if (l < tiro * (io.scheda().armi.size() > 1 ? 1.15 : 1.0) && mira < largo && pausa_ <= 0) {
                raffica_ = s.caso.uniforme(0.5, 1.1) + (occhio() > 0.6 && l < 80 ? 0.7 : 0.0), ++raffiche, diventa(Fa::spara), c.fuoco = true;
            } else if (fa == Fa::spara && da > 1.5) diventa(Fa::insegue);
        }
    }
    // Due che si vengono incontro si scansano: si guarda dove passerà l'altro, amico o nemico, com'è inclinato adesso, e si fa la cosa più svelta che ce ne toglie:
    // tirare dove già punta la portanza, o mollare e lasciarsi cadere sotto. Raddrizzare e inclinarsi dall'altra parte non si fa in tempo. Il novellino se ne accorge tardi
    scansa_ -= dt;
    if (scansa_ < 0.35) {
        const V3 alto_mio = io.q.ruota({0, 0, 1}), giu_{0, 0, -G0};
        double prima_di = 1.75 - 0.30 * guida();        // chi ha mano aspetta di più e passa più vicino: scansarsi presto vuol dire regalare il tiro
        for (const auto& x : s.corpi) {
            if (&x == &io || x.lontano || x.rottame || !x.pilota.presente || norma(x.pos - io.pos) > 320) continue;
            const V3 q = x.pos - io.pos, w = x.vel - io.vel, suo_a = x.q.ruota({0, 0, 1}) * (std::clamp(x.carico, -1.0, 4.0) * G0) + giu_;
            if (norma(q) < 18 && norma(w) < 9) { scansa_ = 0.7, tira_ = alto < 70 || q.z < 0 || (q.z < 2 && io.numero < x.numero); break; }      // fianco a fianco, le ali quasi si toccano: uno sale, l'altro scende
            const double fra = -punto(q, w) / std::max(1.0, punto(w, w));
            if (fra <= 0 || fra >= prima_di || norma(w) < 5) continue;
            const double tempo = 0.5 * std::pow(std::max(0.0, fra - 0.22), 2);       // la mano e il timone ci mettono un attimo
            auto passa = [&](double g) { return norma(q + w * fra + (suo_a - alto_mio * (g * G0) - giu_) * tempo); };
            if (passa(std::clamp(io.carico, -1.0, 4.0)) > (13 + 4 * fra) * (1.10 - 0.35 * guida())) continue;
            // anche lui si scansa: se si sceglie da soli, due che la pensano uguale fanno la stessa cosa e si centrano. Si guarda quale coppia di mosse lascia più aria,
            // e i conti di lui danno lo stesso risultato. Il novellino spesso non ci pensa, e conta che l'altro tiri dritto
            const double forte = 1 + 0.45 * io.scheda().tirabile(), lui_forte = 1 + 0.45 * x.scheda().tirabile(), suo_g = std::clamp(x.carico, -1.0, 4.0);
            const V3 alto_suo = x.q.ruota({0, 0, 1});
            const bool prevede = x.comandabile() && s.caso.uniforme() < 0.35 + 0.8 * guida();
            double meglio = -1;
            for (int m = 0; m < 2; ++m)
                for (int n = 0; n < (prevede ? 2 : 1); ++n) {
                    if (m && alto <= 70) continue;
                    const double r_ = norma(q + w * fra + (alto_suo * ((prevede ? n ? 0.0 : lui_forte : suo_g) * G0) - alto_mio * ((m ? 0.0 : forte) * G0)) * tempo);
                    if (r_ > meglio) meglio = r_, tira_ = m == 0;
                }
            prima_di = fra, scansa_ = std::max(0.6, fra + 0.2);
        }
    }
    if (scansa_ > 0 && (fa != Fa::schiva || l < 90)) {
        c.fuoco = false, c.manetta = 1;
        if (tira_) punta(io, avanti + io.q.ruota({0, 0, 1}) * 0.8, 1.0, c, false);
        else c.beccheggio = std::clamp(-0.30 + io.w.y * 0.5, -0.4, 0.2), c.rollio = std::clamp(-io.w.x * 0.5, -1.0, 1.0);
    }
    // Chi vira peggio non fa la giostra: dà un passaggio, si allontana in velocità, risale e torna. Il rotativo invece resta a girare
    if (!pesante && !io.scheda().motore.rotativo && lui.scheda().motore.rotativo && fuga_ <= 0) {
        const bool gira_a_vuoto = fa == Fa::schiva || (fa == Fa::insegue && punto(unita(r), avanti) < 0.80);   // finché il muso è quasi sul bersaglio si resta
        giostra_ = std::max(0.0, giostra_ + (gira_a_vuoto ? dt : -0.6 * dt));
        if (giostra_ > 7 + 9 * (1 - bravura) && fa != Fa::spara && !(sa && l < 200 && punto(unita(r), avanti) > 0.85) && alto > 260) giostra_ = 0, fuga_ = s.caso.uniforme(9, 14), via_ = {}, diventa(Fa::allunga);
    }
    if (fuga_ > 0) {                   // e chi attacca un biposto ed è finito nel suo tiro si butta sotto
        fuga_ -= dt, diventa(Fa::allunga);
        // la fuga in linea serve se si stacca: con uno ancora in coda a tiro dopo qualche secondo si torna a virare
        braccato_ = addosso && l < 270 ? braccato_ + dt : 0;
        if (braccato_ > 3.2 - 1.2 * bravura) braccato_ = fuga_ = giostra_ = 0, prossima_ = s.t, diventa(Fa::schiva), cambia_ = s.t + s.caso.uniforme(1.8, 4.0);
    }
    if (fuga_ > 0) {
        const V3 o = unita(V3{avanti.x, avanti.y, 0}), via = norma(via_) > 0 ? unita(V3{via_.x - io.pos.x, via_.y - io.pos.y, 1e-6}) : sa ? unita(V3{-r.x, -r.y, 0}) : o;
        const bool lontano = !sa || l > 380;
        c.fuoco = false, c.manetta = 1;
        punta(io, unita(o * 0.6 + via) + V3{0, 0, norma(via_) > 0 && mossa == Mossa::nube ? std::clamp((via_.z - io.pos.z) / 600, -0.1, 0.2) : lontano ? 0.22 : alto > 700 ? -0.16 : alto > 350 ? -0.07 : 0.02}, 0.7, c, false);   // prima giù a prendere velocità, poi su
        if (norma(via_) > 0 && std::hypot(via_.x - io.pos.x, via_.y - io.pos.y) < 120) fuga_ = std::min(fuga_, 2.5);
        if (fuga_ <= 0 || (sa && l > 750)) fuga_ = 0, via_ = {}, diventa(Fa::avvicina);
    }
    if (alto < sotto && c.beccheggio < 0.2 && io.vel.z < 0) c.beccheggio = 0.25;
    if (sentenza == Sentenza::lascia || sentenza == Sentenza::segue) c.fuoco = false;
    if (c.fuoco && bravura > 0.3 && !io.in_fase()) {   // chi conosce il suo sincronizzatore guarda il contagiri: in picchiata l'elica corre troppo, si toglie gas e si aspetta
        c.fuoco = false;
        for (const auto& m : io.armi) if (!m.mobile && !m.fuori_disco && io.giri_minuto() > m.giri_max) c.manetta = std::min(c.manetta, 0.35);
    }
    if (io.motore.riduttore < 1) c.manetta = std::min(c.manetta, 0.58);      // gli ingranaggi urlano: meno gas, e regge
    // mani di carne: i comandi non scattano, e chi ha un braccio ferito è lento
    const double passo = dt * 5.5 * std::max(0.2, io.pilota.forza_braccia());
    c.rollio = verso(c_.rollio, c.rollio, passo), c.beccheggio = verso(c_.beccheggio, c.beccheggio, passo), c.imbardata = verso(c_.imbardata, c.imbardata, passo);
    return c_ = c;
}

}  // namespace kots
