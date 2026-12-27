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
        cadute.erase(cadute.begin() + static_cast<std::ptrdiff_t>(k));
        if (c.che != Ordigno::incendiaria) granata(dove, c.esplosivo * c.kg, (0.96 - c.esplosivo) * c.kg), botti.back().chi = c.chi;           // una bomba a schegge è quasi tutta ghisa: la Cooper aveva il 17–19 % di esplosivo [R43]; una mina il doppio
        else {                                         // una carica piccola apre l'involucro; il resto brucia
            granata(dove, 0.05, 0.05 * c.kg), botti.back().chi = c.chi;
            if (amb.suolo->in(dove.x, dove.y).tipo != Terreno::acqua) incendi.push_back({dove, 1.2 + 0.05 * c.kg, t, 110 + 5.0 * std::min(20.0, c.kg), static_cast<int>(incendi.size()) + 1, caso.prossimo()});
        }
    }
    if (!razzi.empty()) volano_i_razzi();
    const double rada = 288.15 / (273.15 + meteo.t0);         // aria fredda, aria densa
    for (std::size_t k = 0; k < colpi.size();) {
        auto& c = colpi[k];
        const double v = norma(c.c.v), corsa = v * PASSO;
        const bool interra = c.c.p.z < suolo.in(c.c.p.x, c.c.p.y).quota;
        bool via = (c.vita -= PASSO) <= 0 || interra || (v < 50 && c.c.tipo == Munizione::scheggia);
        const bool palla = c.c.massa > 0.005;
        if (interra && v > 120 && (palla || (c.c.tipo == Munizione::scheggia && c.c.massa > 0.0015 && altrove_.uniforme() < 0.15))) {      // le palle tutte; delle schegge piccole, quelle che si notano
            const auto qui = amb.suolo->in(c.c.p.x, c.c.p.y);
            const V3 dove{c.c.p.x, c.c.p.y, qui.quota};
            impatti.push_back({t, dove, palla ? caso.prossimo() : altrove_.prossimo(), qui.tipo == Terreno::acqua ? Impatto::Su::acqua : qui.tipo == Terreno::ghiaia ? Impatto::Su::pietra : Impatto::Su::terra, c.c.v, c.c.tipo == Munizione::scheggia});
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
            const auto e = corpi[i].colpisci(c.c, lungo, amb);
            if (e.parti > 0) {
                if (corpi[i].fermo && !corpi[i].rottame) corpi[i].sveglia();
                centri.push_back({t, c.tiratore, corpi[i].numero, e.parti, e.energia_ceduta, c.c.p, c.c.arma == Colpo::MOSCHETTO});
                c.passato = corpi[i].numero, via = !e.esce;     // chi è passato da parte a parte prosegue, più lento e storto
                if (e.esce) c.c.p = e.p - e.v * PASSO, c.c.v = e.v;
                break;
            }
        }
        if (!via && !(mezzi.empty() && uomini.empty())) via = attraversa(c, corsa);
        if (!via && c.c.p.z < 9 && !basi.empty()) tira_ = c.tiratore, via = colpo_sulle_cose(c.c, corsa), tira_ = -1, prende(su_);
        if (!via && carta && c.c.p.z < 35) { via = colpo_in_campagna(c.c.p); if (via) prende(Impatto::Su::pietra); }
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
    if (passi_++ % 8 == 0) {
        constexpr double DT = 8 * PASSO;
        for (auto& p : palloni) {
            double m = 1e9;
            for (const auto& c : corpi)
                if (!c.rottame && !c.fermo && e_italiana(c.scheda().nazione) != p.nostro) m = std::min(m, norma(c.pos - p.pos));
            p.passo(DT, amb, m);
        }
        if (!palloni.empty()) addosso_ai_palloni(DT);
        if (!nidi.empty()) serve_nidi(DT);
        if (!basi.empty() || !retrovie.empty()) cose(DT);
        if (!case_accese.empty()) ardono_le_case(DT);
        if (!incendi.empty()) cammina_il_fuoco(DT);
        if (passi_ % 240 == 1) contagio(0.5);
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

Comandi Automatico::comanda(const Velivolo& v) {
    Comandi c = v.comandi;
    c.fuoco = false;                   // chi guida e basta non resta col dito sul grilletto
    const Assetto a = assetto_di(v.q);
    // Un'ala che ha perso la tela porta meno: per stare dritti ci vuole barra, e più si va piano più ce ne vuole. Chi se ne accorge
    // non si arrampica più, cerca velocità, aiuta col piede e gira dalla parte dell'ala buona, anche se è la strada più lunga
    const double zoppo = liscio(0.30, 0.75, std::abs(storto_) * v.scheda().presa_alettoni()), svelto = 0.80 * v.scheda().storia.vmax_kmh / 3.6;
    const double sale = std::min(4.0 + (std::clamp((v.velocita - svelto) * 0.5, -1.2, 2.5) - 4.0) * zoppo, std::max(-3.0, v.velocita - 1.20 * stacco(v)));      // e prima della quota viene la velocità
    const double vs = v.vel.z, err = std::min(std::clamp((quota - v.pos.z) * 0.12, -scesa, 4.0), sale) - vs;
    const double bec = std::clamp(0.02 + err * 0.035 + integ_, -0.35, 0.30);
    integ_ = std::clamp(integ_ + err * 0.0004, -0.15, 0.15);
    double dp = std::remainder(prua - a.prua, 2 * PI);
    if (zoppo > 0.6 && !tieni_rollio && std::abs(dp) > 0.5 && dp * storto_ > 0) dp -= std::copysign(2 * PI, dp);
    const double cauto = 0.30 + 0.70 * liscio(0.35, 0.90, v.regge());
    const bool largo = v.scheda().grande();                                      // un bombardiere rolla piano e scivola in fuori: virate larghe, e il piede insieme al volante
    const double roll = cauto * (tieni_rollio ? rollio : std::clamp(-dp * (largo ? 0.9 : 1.4), -(largo ? 0.42 : 0.6) * std::clamp(1.1 - 1.8 * std::max(0.0, storto_), 0.25, 1.0), (largo ? 0.42 : 0.6) * std::clamp(1.1 + 1.8 * std::min(0.0, storto_), 0.25, 1.0)));   // un'ala ferita non regge la virata dalla sua parte
    // velocità angolari: beccheggio a cabrare = −w.y; rollio a destra = +w.x; imbardata a destra = −w.z
    c.beccheggio = std::clamp((bec - a.beccheggio) * 2.2 + v.w.y * 0.9 + 0.35 * (1 / std::max(0.4, std::cos(a.rollio)) - 1), -1.0, 1.0);
    c.rollio = std::clamp((roll - a.rollio) * 1.8 - v.w.x * (largo ? 1.5 : 0.5) + 0.8 * zoppo * storto_, -1.0, 1.0);
    // barra tutta da una parte e l'ala che non torna su: si smette di tirare, il muso cade, la velocità la rialza
    const double preme = c.rollio * a.rollio < 0 ? liscio(0.75, 1.0, std::abs(c.rollio)) * liscio(0.40, 0.75, std::abs(a.rollio)) : 0.0;
    affanno_ += (preme - affanno_) * 0.035;
    // quanta barra di lato ci vuole per stare dritti, tolta quella che sta facendo rollare: chi vola lo sente nella mano, e un aereo sano in virata non è zoppo
    const double rolla = v.w.x / std::max(0.25, 0.62 * v.velocita / svelto);
    storto_ += (std::clamp(c.rollio - rolla, -1.0, 1.0) - storto_) * (0.002 + 0.030 * affanno_);
    c.beccheggio = std::min(c.beccheggio, misto(1.0, 0.02, liscio(0.30, 0.70, affanno_)));
    c.beccheggio -= std::max(0.0, v.alfa - 0.19 + 0.07 * zoppo) * 6;            // e lo stallo pure
    c.imbardata = std::clamp(-v.beta * 3.0 + 0.30 * zoppo * storto_ + (largo ? 0.45 * c.rollio : 0.0), -1.0, 1.0);
    c.manetta = (zoppo > 0.5 && velocita < svelto) || affanno_ > 0.5 ? 1.0 : std::clamp(0.75 + (std::min(velocita, velocita * (0.86 + 0.14 * liscio(0.5, 0.9, v.regge()))) - v.velocita) * 0.10, 0.0, 1.0);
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
    double bec;
    const double alza = v.a_terra ? std::clamp(0.30 + 1.6 * std::abs(v.beta), 0.45, 0.80) : 0.45;                      // col vento di traverso la coda resta giù più a lungo: è il pattino che tiene
    if (v.a_terra || h < 3.5) bec = k < alza ? 0.16 : k < 1.12 ? misto(0.10, 0.025, liscio(alza, alza + 0.25, k)) : 0.125;   // la barra al petto finché il timone non sente l'aria
    else bec = std::clamp(0.10 + (k - 1.30) * 0.25, 0.03, 0.17);                                                       // poi la velocità prima della quota
    c.beccheggio = std::clamp((bec - a.beccheggio) * 3.0 + v.w.y * 1.2, -1.0, 1.0);
    c.rollio = std::clamp((std::clamp(h > 15 ? -dp * 0.8 : 0.0, -0.25, 0.25) - a.rollio) * 2.0 - v.w.x * 0.6 - (v.a_terra && k > 0.3 ? v.beta * 1.5 : 0.0), -1.0, 1.0);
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
        if (tratto_ == 1 && std::abs(storto) < 70 && std::abs(dp) < 0.35 && lungo > -1900 && v.pos.z < 47 + (-lungo - 90) * 0.110) tratto_ = 2, spinta_ = 0;   // troppo alto non ci si butta: un altro giro
        if (tratto_ == 1 && lungo > -650) tratto_ = 0;                                                             // troppo corto: un altro giro
        const V3 meta = t - av * (2000 + oltre) + si * (lato * std::max(lungo > -1500 ? 620.0 : 0.0, std::min(std::abs(storto), 900.0) * 0.8));
        prua = tratto_ == 1 ? pr - std::clamp(storto * 0.0040, -1.15, 1.15) : std::atan2(meta.y - v.pos.y, meta.x - v.pos.x), prua -= deriva;
        quota = dist > 5000 ? std::max(400.0, std::min(v.pos.z, 900.0)) : misto(170, 420, liscio(700, 5000, dist)), velocita = std::max(1.55 * vs, (0.72 + 0.08 * zoppo) * v.scheda().storia.vmax_kmh / 3.6);
        if (tratto_ == 0 && v.pos.z < 110 && dist < 5000) prua = a.prua, quota = 260;      // chi riattacca sale dritto: si vira quando c'è aria sotto l'ala
        Comandi c = comanda(v);
        c.fuoco = false, c.contatto = true;
        if (tratto_ == 0 && v.pos.z < 110) c.manetta = 1;
        return c;
    }
    const double h = v.pos.z - v.sulle_ruote(), avanza = std::max(5.0, punto(v.vel, av)), contro = std::clamp(v.velocita - avanza, -5.0, 18.0);   // quanto vento si ha in faccia
    if (tratto_ == 2 && (h < 8 || v.a_terra)) tratto_ = 3, forte_ = std::abs(deriva) > 0.09 || contro > 5 || zoppo > 0.08, mosso_ = std::abs(deriva) > 0.09 ? deriva : 0.0;
    if (tratto_ == 2) {
        const double piano = std::max(5.0, (-lungo - 90) * 0.110);                  // sei gradi
        prua = pr - std::clamp(storto * 0.006, -0.5, 0.5) * (1 - 0.85 * zoppo * (1 - liscio(10, 50, h))) - deriva, quota = piano, velocita = (1.27 + 0.28 * zoppo) * vs + 0.45 * std::max(0.0, contro - 2);   // con le raffiche si tiene un po' di velocità in mano
        Comandi c = comanda(v);
        const double vz = std::clamp((piano - h) * 0.25, -3.0, 2.0) - 0.110 * avanza * (lungo < -90 ? 1 : 0.3), bec = std::clamp(0.17 * std::min(1.3, vs * vs / std::max(60.0, v.velocita * v.velocita)) - 0.02 + (vz - v.vel.z) * 0.05 - 0.02 - 0.0025 * std::clamp(h - piano - 5, 0.0, 30.0), -0.25, 0.2);
        c.beccheggio = std::clamp((bec - a.beccheggio) * 2.4 + v.w.y * 1.2, -1.0, 1.0);
        peso_ += (std::clamp(c.beccheggio + 0.06, -0.30, 0.0) + std::clamp(c.beccheggio, 0.0, 0.22) - peso_) * 0.01;                 // quanto si tiene in mano la barra in discesa: serve a richiamare, e un biposto carico pesa di più
        // sotto una certa velocità più si alza il muso più si frena: il solo scarto non basta, il gas cresce finché la velocità non è tornata
        spinta_ = std::clamp(spinta_ + (velocita - v.velocita) * 0.0012, -0.15, 0.55);
        c.manetta = std::clamp(0.35 + (velocita - v.velocita) * 0.12 + spinta_, 0.0, 1.0), c.fuoco = false;
        c.contatto = !(v.motore.rotativo && v.velocita > velocita + 1.0);           // il rotativo si regola togliendo e ridando il contatto
        if (lungo > 330) tratto_ = 0;                                                // lungo: si riprova
        return c;
    }
    prua = pr;
    if (!v.a_terra && !forte_ && std::abs(storto_) * v.scheda().presa_alettoni() < 0.06 && h < 3.5 && v.vel.z < -1.15) peso_ = std::min(0.30, peso_ + (-1.15 - v.vel.z) * 0.0030);      // scende ancora forte: si tira finché non smette
    Comandi c = atterra(v, 0, 1 + 9 * std::max(0.0, peso_ - 0.03));
    if (!v.a_terra) c.beccheggio = std::min(1.0, c.beccheggio + peso_), c.rollio = std::clamp(c.rollio + 0.8 * zoppo * storto_, -1.0, 1.0);
    if (!v.a_terra && h < 6) {   // via la deriva prima di toccare: ala bassa sopravvento, e il piede che tiene il muso sulla pista
        const double via = punto(v.vel, si), piega = std::clamp(via * 0.055 + storto * 0.002, -0.17, 0.17);
        c.rollio = std::clamp((piega - a.rollio) * 1.9 - v.w.x * 0.6 + 0.8 * zoppo * storto_, -1.0, 1.0), c.imbardata = std::clamp(dp * 3.0 + v.w.z * 1.3, -1.0, 1.0);
    }
    if (forte_) {                      // a raffiche non si galleggia aspettando lo stallo: si posano le ruote con velocità in mano, e la coda scende da sola
        if (!v.a_terra) {
            const double vz = -std::clamp(0.35 + 0.24 * h, 0.35, 2.0), regge = 0.17 * std::min(1.2, vs * vs / std::max(60.0, v.velocita * v.velocita));
            const double bec = std::clamp(regge - 0.03 + (vz - v.vel.z) * 0.065, -0.10, 0.16);
            c.beccheggio = std::clamp((bec - a.beccheggio) * 2.4 + v.w.y * 1.4 - std::max(0.0, v.alfa - 0.20) * 5 + peso_, -1.0, 1.0);
            if (h > 0.5 && (v.velocita < (1.12 + 0.22 * zoppo) * vs || v.vel.z < vz - 0.7)) c.manetta = 0.7, c.contatto = true;                  // una botta di motore se manca l'aria sotto
        } else if (v.velocita > (0.90 - 0.42 * zoppo) * vs) c.beccheggio = std::clamp((0.05 - 0.05 * zoppo - a.beccheggio) * 2.2 + v.w.y * 1.2, -0.5 - 0.3 * zoppo, 0.6);   // poi coda a terra: è il pattino che tiene la rotta
    }
    if (v.a_terra) c.imbardata = std::clamp(v.w.z * 1.5 + dp * 2.6, -1.0, 1.0), c.rollio = std::clamp(-a.rollio * 3.0 - v.w.x * 0.6 + mosso_ * 2.5 + 1.2 * zoppo * storto_, -1.0, 1.0);   // barra dalla parte del vento
    if (v.velocita > 6 && !(forte_ && !v.a_terra && h > 0.5 && (v.velocita < (1.12 + 0.22 * zoppo) * vs || c.manetta > 0.5))) c.contatto = false;
    return c;
}

Comandi Automatico::atterra(const Velivolo& v, double terra, double mano) const {      // mano: quanto più forte si tira, per un aereo che pesa sulla barra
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
        const double vs = std::clamp(v.scheda().storia.vmax_kmh / 3.6 * 0.42, stacco(v), 1.06 * stacco(v)), regge = 0.17 * std::min(1.3, vs * vs / std::max(60.0, v.velocita * v.velocita));
        const double vz = -std::clamp(0.35 + 0.35 * h, 0.35, 4.0), bec = std::clamp(regge - 0.02 + (vz - v.vel.z) * 0.035 * mano, -0.12, 0.23);
        c.beccheggio = std::clamp((bec - a.beccheggio) * 2.0 * mano + v.w.y * 1.5 * std::sqrt(mano), -1.0, 1.0);
        c.imbardata = std::clamp(-v.beta * 3.0 - a.rollio * 0.6, -1.0, 1.0);
    }
    c.rollio = std::clamp(-a.rollio * 1.6 - v.w.x * 0.6, -1.0, 1.0);
    return c;
}

}  // namespace kots
