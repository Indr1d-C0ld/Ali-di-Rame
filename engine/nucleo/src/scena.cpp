#include "nucleo/scena.hpp"

#include "nucleo/clima.hpp"

namespace kots {

int Scena::metti(Velivolo v, V3 pos, double prua, double velocita, double beccheggio) {
    v.numero = static_cast<int>(corpi.size()) + 1;
    v.pos = pos, v.q = Quat::assetto(prua, beccheggio, 0), v.vel = v.q.ruota({velocita, 0, 0}), v.w = {};
    if (velocita > 5) v.per_ogni_motore([&] { v.motore.giri = v.motore.giri0 * 0.92; });
    if (v.scheda().miscela.c_e) v.manettino = (velocita > 5 ? 1.0 : 1.10) * (0.10 + 0.52 * isa(pos.z).rho / 1.225);      // chi è in volo l'ha già regolata; a terra si mette in moto un filo più ricchi
    corpi.push_back(std::move(v));
    return static_cast<int>(corpi.size()) - 1;
}

const Pilota& Scena::pilota_di(int numero) const {
    const Velivolo* suo = nullptr;
    for (const auto& c : corpi) {
        if (c.numero != numero && c.origine != numero) continue;
        if (!suo) suo = &c;
        if (c.pilota.presente) return c.pilota;
    }
    return suo ? suo->pilota : corpi.front().pilota;
}

const Pilota& Scena::uomo_di(int numero, int posto) const {
    const Velivolo* suo = nullptr;
    for (const auto& c : corpi) {
        if (c.numero != numero && c.origine != numero) continue;
        if (!suo) suo = &c;
        if (c.uomo(posto).presente) return c.uomo(posto);
    }
    return (suo ? *suo : corpi.front()).uomo(posto);
}

const Pilota& Scena::osservatore_di(int numero) const {
    const Velivolo* suo = nullptr;
    for (const auto& c : corpi) {
        if (c.numero != numero && c.origine != numero) continue;
        if (!suo) suo = &c;
        if (c.osservatore.presente) return c.osservatore;
    }
    return suo ? suo->osservatore : corpi.front().osservatore;
}

void Scena::passo() {
    cronaca.t = t;
    std::vector<Velivolo> nuovi;
    const std::size_t n = corpi.size();
    urti(nuovi);
    for (std::size_t i = 0; i < n; ++i) {
        for (const Colpo& c : corpi[i].spara(PASSO, amb))
            if (colpi.push_back({c, 2.2, corpi[i].numero}), ++corpi[i].sparati; c.arma == Colpo::MOSCHETTO) botti.push_back({t, c.p, 0.003, caso.prossimo(), true, unita(c.v - corpi[i].vel)});
            else spari.push_back({t, c.p, c.v, corpi[i].numero, c.arma, c.tipo, corpi[i].armi[static_cast<std::size_t>(c.arma)].colpi});
        if (Velivolo::Bomba b; corpi[i].sgancia(b, amb)) cadute.push_back({b.p, b.v, b.kg, corpi[i].numero, b.che, b.esplosivo});
        if (corpi[i].razzi) corpi[i].lancia_razzi(PASSO, amb, razzi);
        const double prima = corpi[i].scavo;
        corpi[i].passo(PASSO, amb, nuovi);
        if (const double e = corpi[i].scavo - prima; e > 0 && corpi[i].toccato != Terreno::acqua) {   // la buca dell'urto: una per aereo e per posto
            const int chi = corpi[i].origine ? corpi[i].origine : corpi[i].numero;
            const V3 p = corpi[i].dove_terra;
            auto b = std::find_if(buche.begin(), buche.end(), [&](const Buca& q) { return q.chi == chi && std::hypot(q.p.x - p.x, q.p.y - p.y) < 5; });
            if (b == buche.end()) b = buche.insert(buche.end(), {p, 0.0, chi, t});
            b->lavoro += e;
        }
    }
    for (auto& r : nuovi) r.numero = static_cast<int>(corpi.size()) + 1, corpi.push_back(std::move(r));
    for (std::size_t k = 0; k < cadute.size();) {   // le bombe: cadono, resistono un poco all'aria, e scoppiano dove toccano
        auto& b = cadute[k];
        b.v += (b.v * (-4.2e-4 * norma(b.v)) + V3{0, 0, -G0}) * PASSO, b.p += b.v * PASSO;
        const double q = amb.suolo->in(b.p.x, b.p.y).quota;
        if (b.p.z > q) { ++k; continue; }
        const V3 dove{b.p.x, b.p.y, q};
        const Caduta c = b;
        if (c.che != Ordigno::incendiaria) for (auto& s : sommergibili) s.scoppio(dove, c.esplosivo * c.kg, c.che == Ordigno::mina ? 8.0 : 0.6, c.chi);      // quelle contro i sommergibili hanno la spoletta a tempo: scoppiano a otto metri [S]
        cadute.erase(cadute.begin() + static_cast<std::ptrdiff_t>(k));
        if (c.che != Ordigno::incendiaria) granata(dove, c.esplosivo * c.kg, (0.96 - c.esplosivo) * c.kg, c.v, c.che == Ordigno::mina), botti.back().chi = c.chi;           // una bomba a schegge è quasi tutta ghisa: la Cooper aveva il 17–19 % di esplosivo [R43]; una mina il doppio
        else {                                         // una carica piccola apre l'involucro; il resto brucia
            granata(dove, 0.05, 0.05 * c.kg, c.v), botti.back().chi = c.chi;
            if (amb.suolo->in(dove.x, dove.y).tipo != Terreno::acqua) incendi.push_back({dove, 1.2 + 0.05 * c.kg, t, 110 + 5.0 * std::min(20.0, c.kg), static_cast<int>(incendi.size()) + 1, caso.prossimo()});
        }
    }
    if (!razzi.empty()) volano_i_razzi();
    if (!stelle.empty()) volano_le_stelle();
    const double rada = 288.15 / (273.15 + meteo.t0);         // aria fredda, aria densa
    for (std::size_t k = 0; k < colpi.size();) {
        auto& c = colpi[k];
        const double v = norma(c.c.v), corsa = v * PASSO;
        const double sopra = alto(c.c.p);
        const bool interra = sopra < 0;
        bool via = (c.vita -= PASSO) <= 0 || interra || (v < 50 && c.c.tipo == Munizione::scheggia);
        const bool palla = c.c.massa > 0.005;
        if (interra && v > 120 && (palla || (c.c.tipo == Munizione::scheggia && c.c.massa > 0.0015 && altrove_.uniforme() < 0.15))) {      // le palle tutte; delle schegge piccole, quelle che si notano
            const auto qui = amb.suolo->in(c.c.p.x, c.c.p.y);
            const V3 dove{c.c.p.x, c.c.p.y, qui.quota};
            impatti.push_back({t, dove, palla ? caso.prossimo() : altrove_.prossimo(), qui.tipo == Terreno::acqua ? Impatto::Su::acqua : qui.tipo == Terreno::ghiaia ? Impatto::Su::pietra : Impatto::Su::terra, c.c.v, c.c.tipo == Munizione::scheggia, bagnato(dove.x, dove.y)});
            if (impatti.back().sotto.che == Bagnato::Che::pozza) impatti.back().p.z = impatti.back().sotto.pelo;
            // di striscio non entra: salta via storta, più lenta. L'acqua e i sassi la rimandano più della terra smossa
            const double di_taglio = -c.c.v.z / v, limite = qui.tipo == Terreno::acqua ? 0.12 : qui.tipo == Terreno::ghiaia ? 0.24 : qui.tipo == Terreno::arato ? 0.10 : 0.16;
            if (palla && c.c.tipo != Munizione::scheggia && c.rimbalzi < 2 && v > 220 && di_taglio > 0 && di_taglio < limite && altrove_.uniforme() < 0.65 * (1 - di_taglio / limite) + 0.1) {
                ++c.rimbalzi, via = false, c.passato = 0, c.vita = std::min(c.vita, 1.3);
                const double resta = altrove_.uniforme(0.35, 0.65), storta = altrove_.uniforme(-0.12, 0.12);
                const V3 d = unita(V3{c.c.v.x - storta * c.c.v.y, c.c.v.y + storta * c.c.v.x, 0});
                c.c.v = unita(d + V3{0, 0, altrove_.uniforme(0.4, 1.8) * di_taglio + 0.01}) * (v * resta), c.c.p = dove + V3{0, 0, 0.05}, c.c.k *= 3;      // gira su se stessa, e l'aria la frena il triplo
            }
        }
        auto prende = [&](Impatto::Su su) { if (via && c.c.massa > 0.005 && v > 120) impatti.push_back({t, c.c.p, altrove_.prossimo(), su, c.c.v, c.c.tipo == Munizione::scheggia}); };
        for (std::size_t i = 0; i < n && !via; ++i) {
            if (corpi[i].numero == c.tiratore || corpi[i].numero == c.passato || norma(corpi[i].pos - c.c.p) > corpi[i].raggio() + corsa + 1) continue;
            // il corpo intero in un colpo solo: la corsa si allunga fino a uscirne, così un proietto non attraversa due volte lo stesso pezzo
            const double lungo = 2 * corpi[i].raggio() + corsa;
            amb.tira = c.tiratore;
            const bool nostro = raggi.osserva >= 0 && (c.tiratore == raggi.osserva || c.di == raggi.osserva);
            const auto prima = nostro ? Raggi::guarda(corpi[i]) : Raggi::Prima{};
            const auto e = corpi[i].colpisci(c.c, lungo, amb);
            if (nostro && e.parti > 0) raggi.colpo(t, corpi[i], c.c, prima);
            amb.tira = -1;
            if (e.parti > 0) {
                if (corpi[i].fermo && !corpi[i].rottame) corpi[i].sveglia();
                centri.push_back({t, c.tiratore, corpi[i].numero, e.parti, e.energia_ceduta, c.c.p, c.c.arma == Colpo::MOSCHETTO});
                c.passato = corpi[i].numero, via = !e.esce;     // chi è passato da parte a parte prosegue, più lento e storto
                if (e.esce) c.c.p = e.p - e.v * PASSO, c.c.v = e.v;
                break;
            }
        }
        if (!via && !(mezzi.empty() && uomini.empty())) via = attraversa(c, corsa);
        if (!via && sopra < 9 && !basi.empty()) tira_ = c.tiratore, di_ = c.di, via = colpo_sulle_cose(c.c, corsa), tira_ = di_ = -1, prende(su_);
        if (!via && carta && sopra < 35) { via = colpo_in_campagna(c.c.p); if (via) prende(Impatto::Su::pietra); }
        for (auto& p : palloni)
            if (!via && !p.giu && norma(p.pos - c.c.p) < 24) p.colpisci(c.c, corsa, c.tiratore, amb);   // la seta non ferma niente: si passa
        if (via) {
            c = colpi.back(), colpi.pop_back();
            continue;
        }
        c.c.p += c.c.v * PASSO, c.c.eta += PASSO;
        c.c.v += (c.c.v * (-c.c.k * rada * (1 - c.c.p.z * (9.61e-5 - 3.4e-9 * c.c.p.z)) * misto(0.55, 1.0, liscio(250, 380, v)) * v) + V3{0, 0, -G0}) * PASSO;   // sotto la velocità del suono l'aria resiste la metà
        ++k;
    }
    for (auto& b : batterie) {
        const int k = b.bersaglio >= 0 ? b.bersaglio : bersaglio;
        b.cielo = &corpi;
        b.passo(PASSO, t, k >= 0 && k < static_cast<int>(corpi.size()) ? &corpi[static_cast<std::size_t>(k)] : nullptr, amb);
        for (const auto& c : b.cadute) granata(c.p, c.tipo == Proietto::granata ? c.kg : 0.10);   // la percussione funziona ancora: chi sta sotto lo sa
        b.cadute.clear();
    }
    if (!mezzi.empty() || !uomini.empty() || letti_ < botti.size()) terra();
    if (!uomini.empty()) condotta(PASSO);
    if (passi_++ % 8 == 0) {
        constexpr double DT = 8 * PASSO;
        for (auto& p : palloni) {
            double m = 1e9;
            for (const auto& c : corpi)
                if (!c.rottame && !c.fermo && e_italiana(c.scheda().nazione) != p.nostro) m = std::min(m, norma(c.pos - p.pos));
            p.passo(DT, amb, m);
        }
        if (!palloni.empty()) addosso_ai_palloni(DT);
        for (auto& s : sommergibili) {
            double d = 1e9, h = 0, abbaglia = 0;
            for (const auto& c : corpi)
                if (!c.rottame && !c.fermo && !c.lontano && e_italiana(c.scheda().nazione) != s.nostro)
                    if (const V3 r{c.pos.x - s.pos.x, c.pos.y - s.pos.y, 0}; norma(r) < d) {      // il sole basso dietro a chi arriva, e il mare tutto un luccichio
                        d = std::max(1.0, norma(r)), h = c.pos.z;
                        const double piana = std::max(0.05, std::hypot(meteo.sole.x, meteo.sole.y));
                        abbaglia = meteo.sole.z > 0 ? meteo.diretta() * liscio(0.77, 0.97, (r.x * meteo.sole.x + r.y * meteo.sole.y) / (d * piana)) * liscio(0.88, 0.45, meteo.sole.z / norma(meteo.sole)) : 0.0;
                    }
            s.passo(DT, d, h, std::min(1.0, meteo.visibile_a(std::max(200.0, h)) / 9000) * (notte() ? 0.12 : 1.0), abbaglia);
        }
        if (!nidi.empty()) serve_nidi(DT);
        if (std::any_of(mezzi.begin(), mezzi.end(), [](const Mezzo& m) { return !m.armi.empty(); })) serve_blindate(DT);
        if (!basi.empty() || !retrovie.empty()) cose(DT);
        if (!case_accese.empty()) ardono_le_case(DT);
        if (!incendi.empty()) cammina_il_fuoco(DT);
        if (passi_ % 240 == 1) contagio(0.5);
        if (passi_ % 240 == 1 && !raggi.lastre.empty()) raggi.segui(t, corpi, uomini);
        if (!incendi.empty()) incendiarie(DT);
        for (auto& c : corpi) if (c.faretti && !c.a_terra && (c.acceso_faretto(0) || c.acceso_faretto(1))) c.in_luce = 0.3; else if (c.in_luce > 0) c.in_luce -= DT;     // chi accende le luci lo vedono tutti
        for (auto& f : fari) f.passo(DT, t, corpi, rombi, meteo);
        for (auto& l : lanci) {
            const bool prima = l.sparso();
            l.passo(DT, meteo, *amb.suolo);
            if (l.sparso() && !prima && !l.a_terra()) { Manifestini f; f.p = l.p, f.seme = l.seme; fogli.push_back(f); }
        }
        std::erase_if(lanci, [](const Lancio& l) { return l.sparso(); });
        for (auto& f : fogli) f.passo(DT, meteo, *amb.suolo);
        if (!retrovie.empty()) retro(DT);
    }
    if (passi_ % 480 == 0) brucia_la_terra(1.0);
    if (passi_ % 480 == 0)
        for (auto& b : basi) {     // i fuochi si accendono per chi parte e per chi torna, e si spengono subito dopo
            b.accesi = false;
            if (meteo.buio() > 0.45)
                for (const auto& c : corpi)
                    b.accesi |= !c.lontano && !c.rottame && c.pilota.presente && e_italiana(c.scheda().nazione) == b.campo->nostro && std::hypot(c.pos.x - b.campo->x, c.pos.y - b.campo->y) < (c.a_terra ? 700 : 8000) && (!c.a_terra || c.motore.giri > 5);
        }
    if (passi_ % 480 == 0) {       // una volta al secondo: le nubi camminano, e il tempo segue l'ora
        const V3 d = meteo.deriva + meteo.vento_a(meteo.base);
        if (orologio.giorno >= 0 && !orologio.fisso) meteo = Clima::piave().alle(orologio.giorno, ora());
        else meteo.ora = ora();
        if (orologio.giorno >= 0) metti_gli_astri(meteo, orologio.giorno, ora());
        meteo.deriva = d;
    }
    t += PASSO;
}

void Scena::dal_calendario(int giorno, double h) {
    orologio = {giorno, h, false}, tempo_che_fa(Clima::piave().alle(giorno, h));
}
void Scena::dal_calendario(int giorno, double h, const Meteo& scelto) {
    orologio = {giorno, h, true};
    Meteo m = scelto;
    m.ora = h, m.anno = giorno % 365, m.seme = static_cast<std::uint32_t>(giorno), m.cumuli = true, metti_gli_astri(m, giorno, h);
    tempo_che_fa(m);
}

void Scena::avanza(double secondi, const std::function<void(Scena&)>& comanda) {
    const auto n = static_cast<long>(std::lround(secondi / PASSO));
    for (long i = 0; i < n; ++i) {
        if (comanda && i % 8 == 0) comanda(*this);
        passo();
    }
}

// La mano di chi sa che le ali hanno un limite: più si va forte meno si muove la barra, e il carico non passa dove il legno scricchiola
static void con_garbo(Comandi& c, const Velivolo& v) {
    if (v.motore.riduttore < 1) c.manetta = std::min(c.manetta, 0.58);      // gli ingranaggi urlano: meno gas, e reggono fino a casa
    const double k = std::min(1.0, std::pow(54 / std::max(20.0, v.velocita), 2));
    c.beccheggio = std::clamp(c.beccheggio, -0.8 * k, k);
    const double u = v.regge(), tetto = 1.25 + 2.25 * liscio(0.35, 0.95, u);     // con un tirante che sbatte non si passa il g e mezzo
    if (v.carico > tetto - 0.9) c.beccheggio = std::min(c.beccheggio, (tetto - v.carico) * 0.6);
    if (v.carico < 0.3) c.beccheggio = std::max(c.beccheggio, (-0.5 - v.carico) * 0.6);
}

// Chi vola fra i monti guarda avanti: per ogni direzione segue col pensiero la virata che ci vuole e poi la strada dritta, per quattro chilometri, salendo come sa salire,
// e conta due cose: dove andrebbe a sbattere, e quanto gli manca per passare sopra a tutto con agio. Se dritto non ci si passa, si gira dalla parte dove si passa;
// in fondo a una valle chiusa da tutte le parti si gira in tondo, dove è più larga, finché la quota non basta
void Automatico::guarda_i_monti(const Velivolo& v) {
    if (sopra <= 0) { monte_ = {}, scansa_ = false; return; }
    if (--monte_.fra > 0) return;
    monte_.fra = scansa_ ? 30 : 60;
    const Rilievo& r = Rilievo::piave();
    const double basso = v.pos.z - sopra - 250, vista = sopra < 100 ? 1500 : 4200;      // chi gira attorno a un campo in una valle ha i monti davanti a ogni lato del giro: per lui conta solo quello vicino
    if (r.attorno(v.pos.x, v.pos.y, vista) < std::min(basso, quota - sopra)) { monte_ = {monte_.fra, -1e9, 0, 0}, scansa_ = false; return; }
    const double g0 = std::atan2(v.vel.y, v.vel.x), vuole = std::remainder(prua - g0, 2 * PI), corre = std::max(20.0, v.velocita);
    const bool largo = v.scheda().larga();
    const double raggio = corre * corre / (G0 * (largo ? 0.42 : 0.75)) + 0.9 * corre, sale = std::clamp(0.05 + (corre / std::max(1.0, stacco(v)) - 1.35) * 0.05, 0.03, 0.075);      // il raggio, col tempo che ci vuole a inclinarsi
    struct Via { double urto = 1e9, manca = -1e9, serve = -1e9; };
    auto prova = [&](double gira) {       // rad da girare, col segno: anche tutto un cerchio
        Via k;
        V3 p = v.pos;
        double g = g0, resta = std::abs(gira);
        const double verso = gira < 0 ? -1 : 1, tondo = resta > 5 ? resta * raggio : vista;      // chi gira in tondo torna dov'era: più in là non c'è altro
        for (double l = 0; l <= tondo;) {
            const double c = std::cos(g), s = std::sin(g), fianco = 25 + 0.03 * std::min(l, 1500.0), q = std::max({r.quota(p.x, p.y), r.quota(p.x - s * fianco, p.y + c * fianco), r.quota(p.x + s * fianco, p.y - c * fianco)});
            if (q >= 4) {
                const double alta = q + sopra * liscio(-200, 500, l + 100), su = alta - v.pos.z - 0.045 * l;
                k.manca = std::max(k.manca, su > 0 ? su * (1 - 0.6 * liscio(1200, 4200, l)) : su), k.serve = std::max(k.serve, alta + 40 - 0.02 * l);      // la parete lontana preme meno: c'è tempo di rigirarsi
                if (k.urto > 1e8 && q + std::min(35.0, 0.3 * sopra) > v.pos.z + sale * l) k.urto = l;
            }
            const double passo = l < 1200 || resta > 0 ? 60 : 150;
            if (resta > 0) { const double d = std::min(resta, passo / raggio); g += verso * d, resta -= d; }
            p.x += std::cos(g) * passo, p.y += std::sin(g) * passo, l += passo;
        }
        return k;
    };
    double meglio = 1e18, dove = 0, quota_ = -1e9;
    auto conta = [&](double gira, double in_piu) {
        const Via k = prova(gira);
        const double costo = 4 * std::max(0.0, k.manca) + 5 * std::max(0.0, std::min(1800.0, vista) - k.urto) + in_piu + (monte_.di_lato * gira < 0 ? 80 : 0);      // chi ha già scelto da che parte girare non cambia idea a ogni occhiata
        if (costo < meglio) meglio = costo, dove = gira, quota_ = k.serve;
    };
    conta(vuole, 0);
    if (meglio <= 0) { monte_ = {monte_.fra, quota_, 0, 0}, scansa_ = false; }
    else {
        for (int i = -14; i <= 14; ++i) { const double gira = i * PI / 12; conta(gira, 90 * std::abs(std::remainder(gira - vuole, 2 * PI)) + 25 * std::max(0.0, std::abs(gira) - PI)); }
        conta(2 * PI, 260), conta(-2 * PI, 260);
        const bool gira = std::abs(dove - vuole) > 1e-6;
        monte_ = {monte_.fra, quota_, gira ? dove : 0.0, g0 + dove}, scansa_ = gira;
    }
    monte_.quota = std::max(monte_.quota, std::min(prova(0).serve, v.pos.z + 200));      // e intanto si sta virando: anche quello che c'è davanti al muso conta
}

static double a_prua(const Velivolo& v) { return assetto_di(v.q).prua; }

Comandi Automatico::comanda(const Velivolo& v) {
    guarda_i_monti(v);
    struct Rimetti { double &q, &p, a, b; ~Rimetti() { q = a, p = b; } } rimetti{quota, prua, quota, prua};       // gli ordini restano quelli: cambia solo dove si va adesso
    if (monte_.quota > quota) quota = monte_.quota;
    const bool stretto = monte_.di_lato != 0 && !tieni_rollio && sopra > 20;
    if (stretto) {                     // si gira dalla parte scelta, anche se è la più lunga
        const double g = std::atan2(v.vel.y, v.vel.x), resta = std::remainder(monte_.rotta - g, 2 * PI);
        prua = a_prua(v) + (std::abs(monte_.di_lato) > 1.8 && (resta * monte_.di_lato < 0 || std::abs(resta) > 1.2 || std::abs(monte_.di_lato) > 5) ? std::copysign(1.2, monte_.di_lato) : std::clamp(resta, -1.2, 1.2));
    }
    Comandi c = v.comandi;
    c.fuoco = false;                   // chi guida e basta non resta col dito sul grilletto
    const Assetto a = assetto_di(v.q);
    // Un'ala che ha perso la tela porta meno: per stare dritti ci vuole barra, e più si va piano più ce ne vuole. Chi se ne accorge
    // non si arrampica più, cerca velocità, aiuta col piede e gira dalla parte dell'ala buona, anche se è la strada più lunga
    const double zoppo = liscio(0.30, 0.75, std::abs(storto_) * v.scheda().presa_alettoni()), svelto = 0.80 * v.scheda().storia.vmax_kmh / 3.6;
    // un bimotore con un motore fermo: prima la velocità, che è quella a dare forza al timone; poi un filo d'ala dalla parte di chi tira. La quota va come può
    double tira_uno = 0;               // +1: tira solo il destro
    if (v.scheda().bimotore()) { double s[2]; for (int n = 0; n < 2; ++n) s[n] = v.comandi.escluso[static_cast<std::size_t>(n)] ? 0 : std::min(1.0, v.motore_n(n).giri / std::max(1.0, 0.7 * v.motore_n(n).giri0)); if (std::max(s[0], s[1]) > 0.6) tira_uno = std::clamp((s[1] - s[0]) * 1.4, -1.0, 1.0); }
    const double sale = std::min({4.0 + (std::clamp((v.velocita - svelto) * 0.5, -1.2, 2.5) - 4.0) * zoppo, std::max(-3.0, v.velocita - 1.20 * stacco(v)), tira_uno != 0 ? misto(4.0, std::max(-3.0, (v.velocita - 1.36 * stacco(v)) * 0.8), std::abs(tira_uno)) : 4.0});      // e prima della quota viene la velocità
    const double vs = v.vel.z, err = std::min(std::clamp((quota - v.pos.z) * 0.12, -scesa, 4.0), sale) - vs;
    const double bec = std::clamp(0.02 + err * 0.035 + integ_, -0.35, 0.30);
    integ_ = std::clamp(integ_ + err * 0.0004, -0.15, 0.15);
    double dp = std::remainder(prua - a.prua, 2 * PI);
    if (zoppo > 0.6 && !tieni_rollio && std::abs(dp) > 0.5 && dp * storto_ > 0) dp -= std::copysign(2 * PI, dp);
    const double cauto = 0.30 + 0.70 * liscio(0.35, 0.90, v.regge());
    const bool largo = v.scheda().larga() || v.scheda().affiancati();                                      // un bombardiere rolla piano e scivola in fuori: virate larghe, e il piede insieme al volante
    const double tetto = largo ? misto(0.42, 0.20, std::abs(tira_uno)) : stretto && v.velocita > 1.35 * stacco(v) ? 0.78 : 0.6;      // fra le pareti si stringe
    const double roll = cauto * (tieni_rollio ? rollio : std::clamp(-dp * (largo ? 0.9 : 1.4), -tetto * std::clamp(1.1 - 1.8 * std::max(0.0, storto_), 0.25, 1.0), tetto * std::clamp(1.1 + 1.8 * std::min(0.0, storto_), 0.25, 1.0)));   // un'ala ferita non regge la virata dalla sua parte
    // velocità angolari: beccheggio a cabrare = −w.y; rollio a destra = +w.x; imbardata a destra = −w.z
    c.beccheggio = std::clamp((bec - a.beccheggio) * 2.2 + v.w.y * 0.9 + 0.35 * (1 / std::max(0.4, std::cos(a.rollio)) - 1), -1.0, 1.0);
    c.rollio = std::clamp((roll + 0.07 * tira_uno - a.rollio) * 1.8 - v.w.x * (largo ? 1.5 : 0.5) + 0.8 * zoppo * storto_, -1.0, 1.0);
    // barra tutta da una parte e l'ala che non torna su: si smette di tirare, il muso cade, la velocità la rialza
    const double preme = c.rollio * a.rollio < 0 ? liscio(0.75, 1.0, std::abs(c.rollio)) * liscio(0.40, 0.75, std::abs(a.rollio)) : 0.0;
    affanno_ += (preme - affanno_) * 0.035;
    // quanta barra di lato ci vuole per stare dritti, tolta quella che sta facendo rollare: chi vola lo sente nella mano, e un aereo sano in virata non è zoppo
    const double rolla = v.w.x / std::max(0.25, 0.62 * v.velocita / svelto);
    storto_ += (std::clamp(c.rollio - rolla, -1.0, 1.0) - storto_) * (0.002 + 0.030 * affanno_);
    c.beccheggio = std::min(c.beccheggio, misto(1.0, 0.02, liscio(0.30, 0.70, affanno_)));
    c.beccheggio -= std::max(0.0, v.alfa - 0.19 + 0.07 * zoppo) * 6;            // e lo stallo pure
    c.imbardata = std::clamp(-v.beta * 3.0 + 0.25 * tira_uno + 4.0 * std::abs(tira_uno) * v.w.z + 0.30 * zoppo * storto_ + (largo ? 0.45 * c.rollio : 0.0), -1.0, 1.0);
    c.manetta = (zoppo > 0.5 && velocita < svelto) || affanno_ > 0.5 ? 1.0 : std::clamp(0.75 + (std::min(velocita, velocita * (0.86 + 0.14 * liscio(0.5, 0.9, v.regge()))) - v.velocita) * 0.10, 0.0, 1.0);
    if (monte_.quota > v.pos.z + 30) c.manetta = 1;
    con_garbo(c, v);
    return c;
}

Comandi Automatico::mitraglia(const Velivolo& v, V3 b, double tiro) {
    const V3 r = b - v.pos;
    const Assetto a = assetto_di(v.q);
    // la palla si porta dietro anche la deriva: col vento di fianco il muso sta un poco sopravvento al bersaglio
    const double piano = std::hypot(r.x, r.y), lato = -v.vel.x * std::sin(a.prua) + v.vel.y * std::cos(a.prua), dp = std::remainder(std::atan2(r.y, r.x) - a.prua, 2 * PI) - std::clamp(lato / 760, -0.03, 0.03), vz = std::max(0.0, -v.vel.z);
    // la richiamata mangia quota: v²/(2·n·g) per la discesa, con n ≈ 2 g utili e la reazione del pilota
    const double serve = 14 + vz * 0.45 + vz * v.velocita / (2 * 1.9 * 9.81);
    if (sale_ ? (piano > 800 && v.pos.z > b.z + 0.55 * (quota - b.z)) : (v.pos.z - b.z < serve || piano < 60 || (std::abs(dp) > 0.6 && piano < 520))) sale_ = !sale_;   // chi ce l'ha di fianco da vicino non gli gira attorno: si allontana e torna
    if (sale_ || std::abs(dp) > 0.6) {
        if (sale_) prua = piano > 1000 ? std::atan2(r.y, r.x) : a.prua;               // via dritti, lontano da chi spara; si vira quando si è fuori tiro
        else prua = std::atan2(r.y, r.x);
        integ_ = std::clamp(integ_, -0.15, 0.15);
        Comandi c = comanda(v);
        c.fuoco = false;
        return c;
    }
    Comandi c = v.comandi;
    // la linea dell'arma: bocche sopra il baricentro, alzo di due millesimi, caduta della palla, e la velocità dell'aereo che si somma alla sua
    const double scende = std::atan2(v.vel.z, std::hypot(v.vel.x, v.vel.y)), dritta = std::atan2(r.z - 0.65 + 0.5 * 9.81 * std::pow(norma(r) / 700, 2), piano) - 0.002, k = v.velocita / 760, mira = dritta + k * (dritta - scende);
    // il mirino si porta sul bersaglio e ci resta: la correzione lenta toglie l'errore che la barra lascia
    double alza = 0;                               // l'arma sull'ala dei biposti italiani è inclinata in su, per sparare fuori dal disco dell'elica: il muso sta più basso di altrettanto
    for (const auto& w : v.armi) if (!w.mobile && w.colpi > 0) { alza = w.alzo; break; }
    const double ey = mira - alza - a.beccheggio;
    if (std::abs(ey) < 0.10) integ_ = std::clamp(integ_ + ey * 0.09, -0.6, 0.6);
    c.beccheggio = std::clamp(ey * 5.0 + integ_ + v.w.y * 1.6, -0.8, 0.8);
    c.rollio = std::clamp((std::clamp(-dp * 4.0, -0.6, 0.6) - a.rollio) * 1.8 - v.w.x * 0.5, -1.0, 1.0);      // ci si mette in fila con l'ala: di solo piede si scivola di fianco, e la mira resta indietro
    c.imbardata = std::clamp(-dp * 4.0 + v.w.z * 0.8 - v.beta * 1.5, -0.6, 0.6);
    c.manetta = v.velocita > 1.22 * v.scheda().storia.vmax_kmh / 3.6 ? 0.0 : 0.55;
    con_garbo(c, v);
    c.fuoco = norma(r) < tiro && std::abs(dp) < 0.03 && std::abs(ey) < 0.03 && v.in_fase();
    return c;
}

// La velocità sotto cui le ali non reggono più il peso: dalla scheda, senza bararci sopra
double Automatico::stacco(const Velivolo& v) {
    const auto& s = v.scheda();
    const double area = 2 * (s.superiore.semiapertura * s.superiore.corda + s.inferiore.semiapertura * s.inferiore.corda) * 0.95 * std::max(1.0, s.piena);
    return std::sqrt(2 * v.massa() * G0 / (1.225 * area * 0.85 * s.profilo.cl_max));
}

Comandi Automatico::decolla(const Velivolo& v, double pista, double terra) const {
    Comandi c = v.comandi;
    const Assetto a = assetto_di(v.q);
    const double vs = stacco(v), k = v.velocita / vs, dp = std::remainder(pista - a.prua, 2 * PI), h = v.pos.z - terra;
    c.fuoco = false, c.contatto = true, c.manetta = 1;
    if (v.scheda().idro() && h < 15) {      // dall'acqua: barra al petto finché lo scafo non sale sulla sua onda, poi in assetto sul redan, e uno strappo quando l'ala porta [C63]
        const double bec = k < 0.62 ? 0.16 : misto(0.085, 0.13, liscio(0.80, 1.0, k));
        c.beccheggio = v.a_terra && k < 0.50 ? 1.0 : std::clamp((bec - a.beccheggio) * (v.a_terra ? 10.0 : 4.0) + v.w.y * (v.a_terra ? 3.0 : 1.4), -0.6, 1.0);
        c.rollio = std::clamp(-a.rollio * 3.0 - v.w.x * 0.8 - (v.a_terra ? v.beta * 0.8 : 0.0), -1.0, 1.0);      // l'ala giusta la tengono gli alettoni: il galleggiante, in corsa, frena e fa girare
        const double corre = norma(V3{v.vel.x, v.vel.y, 0}), esce = corre > 5 ? std::clamp(std::remainder(pista - std::atan2(v.vel.y, v.vel.x), 2 * PI), -0.3, 0.3) : 0.0;      // di quanto la strada fatta scappa di lato
        c.imbardata = v.a_terra ? std::clamp(-(dp + 0.5 * esce) * 4.0 + v.w.z * 4.5 + 0.6 * (1 - liscio(6, 14, corre)), -1.0, 1.0) : std::clamp(-v.beta * 2.5 - dp * 0.3, -1.0, 1.0);      // piede destro in anticipo: la coppia dell'elica affonda il galleggiante sinistro, e il muso va di là
        return c;
    }
    double bec;
    const double alza = v.a_terra ? std::clamp(0.30 + 1.6 * std::abs(v.beta), 0.45, 0.80) : 0.45;                      // col vento di traverso la coda resta giù più a lungo: è il pattino che tiene
    if (v.a_terra || h < 3.5) bec = k < alza ? 0.16 : k < 1.12 ? misto(0.10, v.scheda().gotha() ? -0.055 : 0.025, liscio(alza, alza + 0.25, k)) : v.scheda().gotha() ? 0.05 : 0.125;   // la barra al petto finché il timone non sente l'aria
    else bec = std::clamp(0.10 + (k - 1.30) * 0.25, 0.03, 0.17);                                                       // poi la velocità prima della quota
    const bool pianta = v.a_terra && a.beccheggio < std::min(bec, 0.02);      // il fango prende le ruote e il muso scende: si tira subito, prima che tocchi l'elica
    c.beccheggio = std::clamp((bec - a.beccheggio) * (pianta ? 9.0 : 3.0) + v.w.y * (pianta ? 3.0 : 1.2), -1.0, 1.0);
    c.rollio = std::clamp((std::clamp(h > 15 ? -dp * 0.8 : 0.0, -0.25, 0.25) - a.rollio) * (v.scheda().bimotore() ? 3.0 : 2.0) - v.w.x * (v.scheda().bimotore() ? 1.6 : 0.6) - (v.a_terra && k > 0.3 ? v.beta * 1.5 : 0.0), -1.0, 1.0);
    c.imbardata = v.a_terra ? std::clamp(-dp * 3.0 + v.w.z * 1.2, -1.0, 1.0) : std::clamp(-v.beta * 2.5 - dp * 0.3, -1.0, 1.0);
    return c;
}

Comandi Automatico::rientra(const Velivolo& v, const Base& b) {
    const double vs = stacco(v), pr = b.prua(), zoppo = liscio(0.10, 0.34, std::abs(storto_) * v.scheda().presa_alettoni());      // con un'ala rovinata si arriva veloci e si posa veloci: piano, la barra non basta più
    const V3 av{std::cos(pr), std::sin(pr), 0}, si{-av.y, av.x, 0}, t = b.t() + si * (b.traverso || b.verso > 0 ? 22.0 : -22.0), r = v.pos - t;
    const double lungo = punto(r, av), storto = punto(r, si);          // davanti alla T negativo
    const Assetto a = assetto_di(v.q);
    const double deriva = v.a_terra || norma(v.vel) < 15 ? 0.0 : std::clamp(std::remainder(std::atan2(v.vel.y, v.vel.x) - a.prua, 2 * PI), -0.6, 0.6);   // il vento di traverso: si punta il muso dove serve perché la rotta sia giusta
    const double dp = std::remainder(a.prua + (tratto_ < 3 ? deriva : 0.0) - pr, 2 * PI);
    if (tratto_ < 2) {   // 0: ci si porta fuori, di fianco e indietro; 1: si taglia l'asse della pista
        const double lato = storto > 0 ? 1 : -1, dist = std::hypot(lungo + 1900, storto), oltre = 60 * std::clamp(v.velocita - 42, 0.0, 12.0);      // chi va forte vira largo: prende l'asse più lontano
        if (tratto_ == 0 && lungo < -1650 - oltre && std::abs(storto) < 2500) tratto_ = 1;
        if (tratto_ == 1 && std::abs(storto) < 70 && std::abs(dp) < 0.35 && lungo > -1900 && v.pos.z - b.quota < 56 + (-lungo - 90) * 0.110) tratto_ = 2, spinta_ = 0;   // troppo alto non ci si butta: un altro giro
        if (tratto_ == 1 && lungo > -650) tratto_ = 0;                                                             // troppo corto: un altro giro
        const V3 meta = t - av * (2000 + oltre) + si * (lato * std::max(lungo > -1500 ? 620.0 : 0.0, std::min(std::abs(storto), 900.0) * 0.8));
        prua = tratto_ == 1 ? pr - std::clamp(storto * 0.0040, -1.15, 1.15) : std::atan2(meta.y - v.pos.y, meta.x - v.pos.x), prua -= deriva;
        const double solita = scesa;
        bool giu = false;
        sopra = 70, quota = b.quota + (dist > 5000 ? std::max(400.0, std::min(v.pos.z - b.quota, 900.0)) : misto(170, 420, liscio(700, 5000, dist))), velocita = std::max(1.55 * vs, (0.72 + 0.08 * zoppo) * v.scheda().storia.vmax_kmh / 3.6);
        if (tratto_ == 1 && std::abs(storto) < 160 && std::abs(dp) < 0.6 && lungo > -1900) {
            quota = std::min(quota, b.quota + 25 + (-lungo - 90) * 0.105);
            if (v.pos.z > quota + 15) scesa = 8, velocita = 1.35 * vs, giu = true;
        }      // in asse ma un po' alto: si scende incontro al sentiero, invece di tenere la quota e ritrovarselo sotto
        if (tratto_ == 0 && v.pos.z - b.quota < 110 && dist < 5000) prua = a.prua, quota = b.quota + 260;      // chi riattacca sale dritto: si vira quando c'è aria sotto l'ala
        Comandi c = comanda(v);
        scesa = solita;
        c.fuoco = false, c.contatto = true;
        if (giu) c.manetta = std::clamp((velocita - v.velocita) * 0.15, 0.0, 1.0), c.contatto = !(v.motore.rotativo && v.velocita > velocita);      // e col motore al minimo, il rotativo senza contatto: se no non si scende mai più ripidi del sentiero
        if (tratto_ == 0 && v.pos.z - b.quota < 110) c.manetta = 1;
        return c;
    }
    const double h = v.pos.z - b.quota - v.sulle_ruote(), avanza = std::max(5.0, punto(v.vel, av)), contro = std::clamp(v.velocita - avanza, -5.0, 18.0);   // quanto vento si ha in faccia
    if (tratto_ == 2 && (h < 8 || v.a_terra)) tratto_ = 3, forte_ = std::abs(deriva) > (zoppo < 0.02 ? 0.045 : 0.09) || contro > 5 || zoppo > 0.08 || v.scheda().voisin() || v.scheda().idro(), mosso_ = std::abs(deriva) > 0.09 ? deriva : 0.0;
    if (tratto_ == 2) {
        const double piano = std::max(5.0, (-lungo - 90) * 0.110);                  // sei gradi
        prua = pr - std::clamp(storto * 0.006, -0.5, 0.5) * (1 - 0.85 * zoppo * (1 - liscio(10, 50, h))) - deriva, sopra = 12, quota = b.quota + piano, velocita = (1.27 + 0.28 * zoppo) * vs + 0.45 * std::max(0.0, contro - 2);   // con le raffiche si tiene un po' di velocità in mano
        Comandi c = comanda(v);
        const double vz = std::clamp((piano - h) * 0.25, -3.0, 2.0) - 0.110 * avanza * (lungo < -90 ? 1 : 0.3), nulla = v.scheda().gotha() || v.scheda().voisin() ? v.scheda().portanza_nulla() : 0.0, bec = std::clamp((0.17 + nulla) * std::min(1.3, vs * vs / std::max(60.0, v.velocita * v.velocita)) - nulla - 0.02 + (vz - v.vel.z) * 0.05 - 0.02 - 0.0025 * std::clamp(h - piano - 5, 0.0, 30.0), -0.25, 0.2);
        c.beccheggio = std::clamp((bec - a.beccheggio) * 2.4 + v.w.y * 1.2, -1.0, 1.0);
        peso_ += (std::clamp(c.beccheggio + 0.06, -0.30, 0.0) + std::clamp(c.beccheggio, 0.0, 0.22) - peso_) * 0.01;                 // quanto si tiene in mano la barra in discesa: serve a richiamare, e un biposto carico pesa di più
        // sotto una certa velocità più si alza il muso più si frena: il solo scarto non basta, il gas cresce finché la velocità non è tornata
        spinta_ = std::clamp(spinta_ + (velocita - v.velocita) * 0.0012, v.scheda().bimotore() || v.scheda().voisin() ? -0.35 : -0.15, 0.55);      // un bimotore scarico, o un Voisin, plana lungo: motori al minimo davvero
        c.manetta = std::clamp(0.35 + (velocita - v.velocita) * 0.12 + spinta_, 0.0, 1.0), c.fuoco = false;
        c.contatto = !(v.motore.rotativo && v.velocita > velocita + 1.0);           // il rotativo si regola togliendo e ridando il contatto
        if (lungo > 330) tratto_ = 0;                                                // lungo: si riprova
        return c;
    }
    prua = pr;
    if (v.scheda().idro() && v.a_terra) return ammarato(v, pr);
    if (!v.a_terra && !forte_ && std::abs(storto_) * v.scheda().presa_alettoni() < 0.06 && h < 3.5 && v.vel.z < -1.15) peso_ = std::min(0.30, peso_ + (-1.15 - v.vel.z) * 0.0030);      // scende ancora forte: si tira finché non smette
    Comandi c = atterra(v, b.quota, 1 + 9 * std::max(0.0, peso_ - 0.03));
    if (!v.a_terra) c.beccheggio = std::min(1.0, c.beccheggio + peso_), c.rollio = std::clamp(c.rollio + 0.8 * zoppo * storto_, -1.0, 1.0);
    if (!v.a_terra && h < 6) {   // via la deriva prima di toccare: ala bassa sopravvento, e il piede che tiene il muso sulla pista
        const double via = punto(v.vel, si), piega = std::clamp(via * 0.055 + storto * 0.002, -0.17, 0.17);
        c.rollio = std::clamp((piega - a.rollio) * (v.scheda().bimotore() ? 3.0 : 1.9) - v.w.x * (v.scheda().bimotore() ? 1.6 : 0.6) + 0.8 * zoppo * storto_, -1.0, 1.0), c.imbardata = std::clamp(dp * 3.0 + v.w.z * 1.3, -1.0, 1.0);
    }
    if (forte_) {                      // a raffiche non si galleggia aspettando lo stallo: si posano le ruote con velocità in mano, e la coda scende da sola
        if (!v.a_terra) {
            const double vz = -std::clamp(0.35 + 0.24 * h, 0.35, 2.0), nulla = v.scheda().portanza_nulla(), regge = (0.17 + nulla) * std::min(1.2, vs * vs / std::max(60.0, v.velocita * v.velocita)) - nulla;
            const double bec = std::clamp(regge - 0.03 + (vz - v.vel.z) * (v.scheda().gotha() ? 0.15 : 0.065), v.scheda().gotha() ? -0.16 : -0.10, 0.16);
            c.beccheggio = std::clamp((bec - a.beccheggio) * 2.4 + v.w.y * 1.4 - std::max(0.0, v.alfa - 0.20) * 5 + peso_, -1.0, 1.0);
            if (v.scheda().gotha()) c.contatto = true;      // al minimo ma accesi: spenti, la botta di motore non arriva
            if (h > 0.5 && ((v.velocita < (1.12 + 0.22 * zoppo) * vs && (v.vel.z < vz + 0.2 || (v.velocita < 1.04 * vs && v.vel.z < vz + 0.4))) || v.vel.z < vz - 0.7)) c.manetta = 0.7, c.contatto = true;      // una botta di motore se manca l'aria sotto; ma chi non scende più ha già abbastanza motore, e se ne mangia il campo
        } else if (v.velocita > (0.90 - 0.42 * zoppo) * vs) c.beccheggio = std::clamp((0.05 - 0.05 * zoppo - a.beccheggio) * 2.2 + v.w.y * 1.2, -0.5 - 0.3 * zoppo, 0.6);   // poi coda a terra: è il pattino che tiene la rotta
    }
    if (const double su = 0.06 - a.beccheggio; v.a_terra && v.scheda().biposto() && zoppo < 0.02 && v.velocita > 0.5 * vs) c.beccheggio = std::clamp(su * (su > 0 ? 9.0 : 2.6) + v.w.y * (su > 0 ? 3.0 : 1.2), -1.0, 1.0);      // coda alta finché l'ala porta: a coda bassa è quasi in stallo, e il primo soffio di fianco ne fa cadere una
    if (v.a_terra) c.imbardata = zoppo < 0.02 ? std::clamp(v.w.z * 3.0 + dp * 6.0, -1.0, 1.0) : std::clamp(v.w.z * 1.5 + dp * 2.6, -1.0, 1.0), c.rollio = std::clamp(-a.rollio * 3.0 - v.w.x * 0.6 + mosso_ * 2.5 + 1.2 * zoppo * storto_, -1.0, 1.0);   // barra dalla parte del vento
    if (v.velocita > 6 && !(forte_ && !v.a_terra && h > 0.5 && (v.velocita < (1.12 + 0.22 * zoppo) * vs || c.manetta > 0.5))) c.contatto = false;
    return c;
}

// Toccata l'acqua si resta in assetto sul redan, a motore al minimo, finché la carena non si siede da sola: chi affonda il muso si ferma di colpo, chi tira rimbalza
Comandi Automatico::ammarato(const Velivolo& v, double rotta) const {
    Comandi c = v.comandi;
    const Assetto a = assetto_di(v.q);
    const double k = v.velocita / stacco(v), dp = std::remainder(a.prua - rotta, 2 * PI);
    c.fuoco = false, c.manetta = 0, c.contatto = norma(v.vel) > 4;
    c.beccheggio = k < 0.55 ? 0.8 : std::clamp((0.055 - a.beccheggio) * 4.0 + v.w.y * 1.6, -0.5, 0.8);
    c.rollio = std::clamp(-a.rollio * 3.0 - v.w.x * 0.8, -1.0, 1.0), c.imbardata = std::clamp(dp * 2.0 + v.w.z * 1.6, -1.0, 1.0);
    return c;
}

Comandi Automatico::atterra(const Velivolo& v, double terra, double mano) const {      // mano: quanto più forte si tira, per un aereo che pesa sulla barra
    if (v.sull_acqua()) return ammarato(v, prua);
    Comandi c;
    c.rubinetto = v.comandi.rubinetto, c.pompa = v.comandi.pompa, c.persiana = v.comandi.persiana, c.da_se = v.comandi.da_se, c.gas = v.comandi.gas, c.escluso = v.comandi.escluso;   // i rubinetti restano come sono
    c.contatto = false, c.manetta = 0;
    const Assetto a = assetto_di(v.q);
    const double h = v.pos.z - terra - v.sulle_ruote();
    if (v.a_terra) {
        // barra al petto, ma non finché l'ala porta ancora: tirando subito si riparte sulla coda, e si cade d'ala
        const double porta = liscio(0.50, 0.85, v.velocita / std::min(v.scheda().storia.vmax_kmh / 3.6 * 0.42, 1.06 * stacco(v)));
        c.beccheggio = 0.9 - porta * std::clamp((v.alfa - 0.19) * 14 - v.w.y * 1.6, 0.0, 1.3) - std::min(1.4, 14 * liscio(0.30, 0.55, v.velocita / stacco(v)) * std::max(0.0, std::abs(a.rollio) - 0.03));      // un'ala che cade mentre si corre sulla coda: giù il muso, che le ruote tornino a reggere
        c.imbardata = std::clamp(v.w.z * 1.5 + std::remainder(a.prua - prua, 2 * PI) * 0.8, -1.0, 1.0);
    } else {
        // l'incidenza che regge il peso cresce man mano che la velocità cala: il muso sale piano, senza inseguire la quota
        const double vs = std::clamp(v.scheda().storia.vmax_kmh / 3.6 * 0.42, stacco(v), 1.06 * stacco(v)), nulla = v.scheda().portanza_nulla(), regge = (0.17 + nulla) * std::min(1.3, vs * vs / std::max(60.0, v.velocita * v.velocita)) - nulla;
        const double vz = -std::clamp(0.35 + 0.35 * h, 0.35, 4.0), bec = std::clamp(regge - 0.02 + (vz - v.vel.z) * (v.scheda().gotha() ? 0.15 : 0.035) * mano, v.scheda().gotha() ? -0.16 : -0.12, 0.23);      // il Gotha galleggia: va accompagnato giù, o si siede da quattro metri
        c.beccheggio = std::clamp((bec - a.beccheggio) * 2.0 * mano + v.w.y * 1.5 * std::sqrt(mano), -1.0, 1.0);
        c.imbardata = std::clamp(-v.beta * 3.0 - a.rollio * 0.6, -1.0, 1.0);
    }
    c.rollio = std::clamp(-a.rollio * (v.scheda().bimotore() ? 3.0 : 1.6) - v.w.x * (v.scheda().bimotore() ? 1.6 : 0.6), -1.0, 1.0);       // ventitré metri d'ala bassa: basta poco perché la punta tocchi
    return c;
}

}  // namespace kots
