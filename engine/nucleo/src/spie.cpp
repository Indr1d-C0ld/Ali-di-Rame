// La sortita di notte: chi ascolta e chi illumina. E i voli per il servizio informazioni: portare un uomo di là, rifornirlo, leggere quello che ha da dire.

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "gesti.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/rumore.hpp"
#include "nucleo/sortita.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
}  // namespace

// ---------------------------------------------------------------- la notte

void Sortita::prepara_notte(Scena& z) {
    const double ora = z.ora(), da = tramonto_di(ordine.giorno) - 1.5, a = alba_di(ordine.giorno) + 0.2;
    if (ora < da && ora > a) return;               // la sortita finisce prima che faccia buio
    const Teatro& te = Teatro::piave();
    const bool noi = aereo_nostro(ordine.aereo);
    Casuale k(static_cast<std::uint64_t>(ordine.giorno) * 7 + 4201);      // quella sera stanno lì, chiunque voli
    auto metti = [&](V3 p, bool nostro) {
        for (int i = 0; i < 60; ++i) {
            const double g = i * 2.399963, r = 40 * std::sqrt(static_cast<double>(i));
            const V3 q = p + V3{r * std::cos(g), r * std::sin(g), 0};
            if (const auto c = te.qui(q.x, q.y); c.fiume < 40 || c.strada < 14 || c.paese_d < 1.1 || te.terreno(q.x, q.y) == Terreno::acqua) continue;
            Faro f;
            f.pos = {q.x, q.y, z.amb.suolo->in(q.x, q.y).quota}, f.nostro = nostro, f.seme = k.prossimo();
            z.fari.push_back(f), z.sgombra(f.pos, f.pos, 9);
            return;
        }
    };
    for (double s = 3000; s < 90000; s += 8500)
        for (int l = 0; l < 2; ++l) {
            const V3 p = ordine.linea.punto(s + k.uniforme(-1500, 1500), (l ? 1 : -1) * k.uniforme(2600, 5200));
            if (norma(p) > 1) metti(p, !l);
        }
    for (const auto& b : z.basi) if (k.uniforme() < 0.6) metti(b.mondo(k.uniforme(-700, 700), k.uniforme() < 0.5 ? -900 : 1000), b.campo->nostro);
    for (std::size_t i = 0; i < z.batterie.size() && i < batterie_.size(); ++i)          // la contraerea ha il suo
        if (!batterie_[i] || ordine.avversari >= 2 || caccia_notturna(ordine)) metti(z.batterie[i].pos + V3{160, 90, 0}, batterie_[i] ? noi : !noi);
    if (caccia_notturna(ordine)) {                 // il paese che si aspetta la visita ha i suoi, dalla parte da cui vengono
        const V3 c = (ordine.meta + ordine.meta_b) * 0.5, su = unita(V3{std::cos(noi ? 0.75 : -2.4), std::sin(noi ? 0.75 : -2.4), 0}), l{-su.y, su.x, 0};
        for (int i = -1; i <= 1; ++i) metti(c + su * (1900.0 - 500 * std::abs(i)) + l * (1300.0 * i), noi);
    }
}

void Sortita::notte(Scena& z) {
    if (z.fari.empty() || z.t < rombi_) return;
    rombi_ = z.t + 1;
    z.rombi.clear();
    if (!fronte) return;
    const double ora = z.ora();                    // chi passa lontano, per i fatti suoi
    for (const auto& u : fronte->oggi()) {
        if (!u.in_volo(ora) || u.piloti.empty()) continue;
        if (std::find(presi_.begin(), presi_.end(), u.id) != presi_.end()) continue;
        const V3 p = u.dove(ora), q = u.dove(ora + 1 / 60.0);
        z.rombi.push_back({p, (q - p) * (1 / 60.0), alleata(Schieramento::piave().reparti[S(u.reparto)].parte)});
    }
}

// ---------------------------------------------------------------- il servizio informazioni

namespace {
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
std::string f(const char* s, double a = 0, double b = 0) {
    char r[240];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
const char* rosa(V3 d) {
    static const char* const R[8]{"levante", "greco", "tramontana", "maestro", "ponente", "libeccio", "mezzogiorno", "scirocco"};
    return R[S((static_cast<int>(std::lround(std::atan2(d.y, d.x) / (PI / 4))) + 8) % 8)];
}
V3 verso(double a) { return {std::cos(a), std::sin(a), 0}; }
std::string lontano(double m) { return m < 950 ? f("%.0f metri", std::round(m / 50) * 50) : f("%.1f km", m / 1000); }
}  // namespace

void Sortita::prepara_spie(Scena& z) {
    auto& v = z.corpi[0];
    bombe_prima_ = v.bombe;
    if (ordine.compito < Compito::agente || ordine.compito == Compito::sommergibile) return;
    const bool noi = aereo_nostro(ordine.aereo);
    Casuale k(ordine.seme * 977 + 31 + static_cast<std::uint64_t>(ordine.compito));
    rete_ = fronte ? fronte->rete(ordine.giorno).uomini > 0 : ordine.seme % 2 == 0;
    soglia_ = k.uniforme(0.55, 0.95), inceppa_ = grana(static_cast<int>(ordine.seme & 0xffff), ordine.giorno, 77) < 0.5;
    auto carica = [&](int quanti, double kg) {     // al posto delle bombe
        carichi_ = quanti, v.bombe = bombe_prima_ = 0, v.pesa_bombe();
        const int r = v.trova("rastrelliera delle bombe");
        v.pesa(r >= 0 ? r : v.id.abitacolo, (r >= 0 ? 2.0 : v.parti[S(v.id.abitacolo)].massa) + quanti * kg);
    };
    switch (ordine.compito) {
        case Compito::agente:
            agente = Agente::a_bordo, carica(0, 0);
            for (int i = 0; i < 2; ++i) {
                const V3 p = i ? ordine.meta_b : ordine.meta, d = verso(i ? ordine.corsa_b : ordine.corsa);
                z.sgombra(p - d * 240, p + d * 240, 33), z.sgombra(p - d * 360, p + d * 360, 29);      // chi l'ha scelto ha guardato anche che cosa c'è ai due capi
                auto& c = campi_[S(i)];
                auto& b = prati_[S(i)];
                b.campo = &c, b.verso = punto(z.meteo.vento, d) > 0.3 ? -1 : 1, b.traverso = false;
                c.nome = i ? "il prato di riserva" : "il prato", c.x = p.x, c.y = p.y, c.prua = i ? ordine.corsa_b : ordine.corsa, c.nostro = noi;
                const V3 av = verso(b.prua()), si{-av.y, av.x, 0}, tocca = b.t() + si * (b.verso > 0 ? 22.0 : -22.0), manca = p - av * 130 - tocca;       // come Automatico::rientra: le ruote a ottanta metri dal capo, in mezzo
                c.x += manca.x, c.y += manca.y;
            }
            if (k.uniforme() < 0.30) {             // qualcuno ci bivacca
                occupato_ = true;
                const V3 d = verso(ordine.corsa), l{-d.y, d.x, 0};
                pattuglia_ = static_cast<int>(z.uomini.size()), quanti_ = 9;
                for (int i = 0; i < 2; ++i) z.lumi.push_back({ordine.meta + d * (i ? 34.0 : -26.0) + l * (i ? 5.0 : -4.0) + V3{0, 0, 0.25}, 1.6});
                for (int i = 0; i < quanti_; ++i) {
                    const V3 c = z.lumi[z.lumi.size() - 1 - S(i % 2)].p, g = verso(i * 1.37);
                    z.metti_uomo(Uomo(noi ? Divisa::fante_au : Divisa::fante_it, ordine.seme * 71 + S(i)), c + g * 2.4, std::atan2(-g.y, -g.x));
                }
            }
            break;
        case Compito::paracadute: agente = Agente::a_bordo; break;
        case Compito::piccioni: carica(3, 9); break;
        case Compito::volantini: carica(aereo_biposto(ordine.aereo) || aereo_solitario(ordine.aereo) ? 14 : 6, 5); break;
        case Compito::segnali: carica(0, 0); break;
        default: break;
    }
}

// ---------------------------------------------------------------- la leva

bool Sortita::leva_diversa(const Scena& z) const {
    if (ordine.scenario) {                         // le ceste di viveri: la leva è loro solo dove servono, altrove restano le bombe
        const auto& s = ordine.scenario->scopi;
        return carichi_ > 0 && std::any_of(s.begin(), s.end(), [&](const auto& q) { return q.che == Scenario::Scopo::Che::rifornisci && piano(z.corpi[0].pos, q.p) < 2600; });
    }
    if (ordine.compito == Compito::piccioni || ordine.compito == Compito::volantini) return carichi_ > 0;
    return ordine.compito == Compito::paracadute && agente == Agente::a_bordo && piano(z.corpi[0].pos, ordine.meta) < 2600;
}

static Lancio da_bordo(const Velivolo& v, Lancio::Che che) {
    Lancio l;
    const auto& f = v.scheda().fusoliera;
    l.che = che, l.p = v.in_mondo({(che == Lancio::Che::uomo ? f.x_osservatore : f.x_abitacolo) - 0.2, 0, -1.2}), l.v = v.vel + v.q.ruota({0, 0, -1.5}), l.prua = assetto_di(v.q).prua;
    return l;
}

V3 Sortita::cadrebbe(const Scena& z) const {
    const auto& v = z.corpi[0];
    if (ordine.compito == Compito::volantini) {
        Manifestini m;
        m.p = v.pos + v.vel * 0.9;
        return dove_cade(m, z.meteo, *z.amb.suolo);
    }
    return dove_cade(da_bordo(v, ordine.compito == Compito::paracadute ? Lancio::Che::uomo : Lancio::Che::cesta), z.meteo, *z.amb.suolo);
}

bool Sortita::tira_la_leva(Scena& z) {
    auto& v = z.corpi[0];
    if (!leva_diversa(z) || v.a_terra || z.t - leva_t_ < 0.6) return false;
    leva_t_ = z.t;
    if (ordine.compito == Compito::paracadute) {
        if (inceppa_) return inceppa_ = false, dillo("la botola non scatta: la leva è dura. Ancora!"), false;         // capitò a Tandura: al secondo strappo si aprì [F55]
        Lancio l = da_bordo(v, Lancio::Che::uomo);
        l.seme = ordine.seme * 13 + 1;
        z.lanci.push_back(l), v.scende_l_osservatore(), agente = Agente::appeso, agente_da_ = 0;
        fatti.push_back({Azione::servizio, 3, "Via dalla botola", f("a %.0f metri, ", v.pos.z) + Teatro::piave().dove(v.pos.x, v.pos.y)});
        dillo("è fuori. La seta si apre… "), a_casa = true;
        return true;
    }
    if (ordine.scenario) {
        Lancio l = da_bordo(v, Lancio::Che::cesta);
        l.seme = ordine.seme * 13 + S(++lanciati_);
        z.lanci.push_back(l), --carichi_;
        dillo(carichi_ ? f(carichi_ == 1 ? "via la cesta. Ne resta una" : "via la cesta. Ne restano %.0f", carichi_) : std::string("era l'ultima cesta"));
        if (lanciati_ == 1) fatti.push_back({Azione::servizio, 2, "La prima cesta di viveri", Teatro::piave().dove(v.pos.x, v.pos.y)});
        return true;
    }
    const V3 giu = cadrebbe(z);
    const double d = piano(giu, ordine.meta);
    Lancio l = da_bordo(v, ordine.compito == Compito::piccioni ? Lancio::Che::cesta : Lancio::Che::pacco);
    l.seme = ordine.seme * 13 + S(++lanciati_);
    z.lanci.push_back(l), --carichi_;
    if (const int r = v.trova("rastrelliera delle bombe"); r >= 0) v.pesa(r, 2.0 + carichi_ * (ordine.compito == Compito::piccioni ? 9 : 5));
    else v.pesa(v.id.abitacolo, v.parti[S(v.id.abitacolo)].massa - 5);
    if (lanciati_ == 1) fatti.push_back({Azione::servizio, 2, ordine.compito == Compito::piccioni ? "La prima cesta" : "I primi manifestini", ordine.luogo});
    if (ordine.compito == Compito::volantini) {
        buoni_ += static_cast<int>(2500 * (1 - liscio(700, 1300, d)));
        dillo((d < 1000 ? "cadranno " + std::string(aereo_nostro(ordine.aereo) ? "sugli accantonamenti" : "sull'abitato") : "il vento li porta via: a " + lontano(d) + " verso " + rosa(giu - ordine.meta)) + (carichi_ ? f(carichi_ == 1 ? ". Resta un pacco" : ". Restano %.0f pacchi", carichi_) : std::string(". Era l'ultimo pacco")));
        const double tutti = 2500.0 * (aereo_biposto(ordine.aereo) ? 14 : 6);
        fatto_ = std::min(1.0, buoni_ / (0.4 * tutti));
        if (!compiuto_ && fatto_ >= 1) compi("Manifestini a destinazione", f("%.0f fogli, ", buoni_) + ordine.luogo, Azione::servizio);
        if (!carichi_) a_casa = true;
    } else dillo(carichi_ ? f(carichi_ == 1 ? "una cesta è via. Ne resta una" : "una cesta è via. Ne restano %.0f", carichi_) : std::string("era l'ultima cesta")), a_casa = a_casa || !carichi_;
    return true;
}

// ---------------------------------------------------------------- ogni quadro

void Sortita::spie(Scena& z, double dt) {
    if (ordine.compito < Compito::agente || ordine.compito == Compito::sommergibile) return;
    auto& v = z.corpi[0];
    if (v.scheda().silenziatore.c_e && !v.silenziatore_a_mano && v.pilota.vivo) {      // si parte e si sale a scarico libero, per non sforzare il motore; la maniglia si tira solo di là, e si molla se il tubo è troppo rosso [F: De Carlo]
        const bool di_la = decollato_ && !v.a_terra && !ordine.linea.nostra(v.pos.x, v.pos.y);
        v.silenziato = di_la && !v.silenziatore_sfondato && v.silenziatore_caldo < (v.silenziato ? 0.90 : 0.55);
    }
    const V3 m = scelto_ ? ordine.meta_b : ordine.meta;
    const double d = piano(v.pos, m), forte = si_sente(v) / 5200;
    if (per_le_spie(ordine.compito) && decollato_ && d < 2600 && z.alto(v.pos) < 1000) allarme += dt * (v.a_terra ? 0.0016 + 0.007 * forte : 0.0044 * forte * liscio(900, 300, z.alto(v.pos)));
    if (v.bombe < bombe_prima_ - spinte_) {        // le bombe di copertura: su una ferrovia hanno un perché
        spinte_ = bombe_prima_ - v.bombe;
        if (const auto q = Teatro::piave().qui(v.pos.x, v.pos.y); per_le_spie(ordine.compito) && q.ferro < 350) soglia_ += 0.14, dillo("bombe sulla ferrovia: di noi si ricorderanno per quelle");
    }
    const bool lanterna = ordine.compito == Compito::piccioni || (rete_ && ordine.compito != Compito::segnali && ordine.compito != Compito::volantini);
    if (lanterna && !stesi_ && z.notte() && decollato_ && allarme < soglia_ && d < 5000 && si_sente(v) > 0.8 * norma(v.pos - m)) {      // chi aspetta riconosce il motore, e scopre il lume
        stesi_ = true;
        if (ordine.compito == Compito::agente) {
            const int i = occupato_ ? 1 : 0;
            const Base& b = prati_[S(i)];
            const V3 p = i ? ordine.meta_b : ordine.meta, av = verso(b.prua()), l{-av.y, av.x, 0};
            z.lumi.push_back({p - av * 150 + l * 13 + V3{0, 0, 0.8}, 0.07}), z.lumi.push_back({p - av * 150 - l * 13 + V3{0, 0, 0.8}, 0.07}), z.lumi.push_back({p + av * 190 + V3{0, 0, 0.8}, 0.07});
            informatore(i ? "vedo dei lumi, ma non dove dovevano essere: hanno cambiato prato" : "eccoli: due lanterne in testa, una in fondo");
            if (i) scelto_ = 1, visto_occupato_ = true;
        } else z.lumi.push_back({m + V3{0, 0, 1.0}, 0.09, z.t, 1e18, 1}), dillo("una luce, a " + std::string(rosa(m - v.pos)) + ": tre lampi e una pausa");
    }
    switch (ordine.compito) {
        case Compito::agente: posa_informatore(z, dt); break;
        case Compito::paracadute: case Compito::piccioni: scende_dal_cielo(z); break;
        case Compito::segnali: legge_i_teli(z); break;
        default: break;
    }
    if (ordine.compito == Compito::agente || ordine.compito == Compito::paracadute) insegue(z);
    if ((ordine.compito == Compito::paracadute || ordine.compito == Compito::piccioni) && leva_diversa(z) && v.osservatore.vivo && !v.a_terra && z.t - parla_ > 1.2) {      // chi guarda dal foro dice quando
        const double e = piano(cadrebbe(z), ordine.meta);
        if (e < (ordine.compito == Compito::paracadute ? 260 : 150)) parla_ = z.t + 3, dillo(ordine.compito == Compito::paracadute ? "l'informatore: «adesso! Tirate!»" : "l'osservatore: «adesso! Via la cesta!»");
    }
}

void Sortita::posa_informatore(Scena& z, double dt) {
    const Teatro& te = Teatro::piave();
    auto& v = z.corpi[0];
    const auto& fu = v.scheda().fusoliera;
    agente_da_ += dt;
    auto vai = [&](Agente a) { agente = a, agente_da_ = 0; };
    const bool di_la = ordine.linea.nostra(v.pos.x, v.pos.y) != aereo_nostro(ordine.aereo);
    sul_prato_ = decollato_ && v.a_terra && di_la && v.comandabile() && v.pezzi_attivi() > 40 && !bloccati_;
    const V3 a = v.q.ruota({1, 0, 0}), av = unita(V3{a.x, a.y, 0}), si{-av.y, av.x, 0};
    const double pr = std::atan2(av.y, av.x);
    auto terra = [&](V3 l) { V3 m = v.in_mondo(l); m.z = z.amb.suolo->in(m.x, m.y).quota; return m; };
    if (agente == Agente::a_bordo) {
        const V3 m = scelto_ ? ordine.meta_b : ordine.meta, r = m - v.pos;
        if (occupato_ && !visto_occupato_ && piano(v.pos, ordine.meta) < 1900 && z.alto(v.pos) < 1300 && z.meteo.velo(v.pos, ordine.meta) < 0.6) {
            visto_occupato_ = true, scelto_ = 1, parla_ = z.t;
            const V3 q = ordine.meta_b - v.pos;
            informatore("c'è gente, sul prato: quei fuochi sono un bivacco. All'altro! A " + std::string(rosa(q)) + ", " + lontano(std::hypot(q.x, q.y)));
        } else if (in_lavoro_ && !v.a_terra && !a_casa && z.t - parla_ > 24 && std::hypot(r.x, r.y) > 800) parla_ = z.t, informatore("il prato è a " + std::string(rosa(r)) + ", " + lontano(std::hypot(r.x, r.y)));
        sosta_ = sul_prato_ && norma(v.vel) < 1.2 ? sosta_ + dt : 0;
        if (sosta_ < 1.0) return;
        // giù dal suo posto, dalla parte sinistra
        Uomo u(Divisa::borghese, ordine.seme * 91 + 3);
        u.elmetto = false, u.al_nido = true, u.corpo = v.osservatore, u.corpo.presente = true;
        const V3 da = v.in_mondo({fu.x_osservatore, 0.35, 0.10}), giu = terra({fu.x_osservatore, 1.35, 0});
        agente_uomo_ = z.metti_uomo(std::move(u), giu, pr + PI / 2);
        z.uomini[S(agente_uomo_)].salta(da, giu, 0.95), v.scende_l_osservatore(), sosta_ = 0;
        const int i = piano(v.pos, ordine.meta) < piano(v.pos, ordine.meta_b) ? 0 : 1;
        const V3 p = i ? ordine.meta_b : ordine.meta, d = verso(i ? ordine.corsa_b : ordine.corsa);
        const double lungo = punto(v.pos - p, d), segno = punto(av, d) > 0 ? 1 : -1, storto = punto(v.pos - p, V3{-d.y, d.x, 0});
        const bool dentro = std::abs(lungo) < 260 && std::abs(storto) < 60;
        girato_ = !dentro || 225 - lungo * segno < 290;                // davanti non c'è abbastanza prato: si riparte da dove si è venuti
        const double verso_ = girato_ ? -segno : segno;
        via_ = !dentro ? pr + PI : std::atan2(d.y * verso_, d.x * verso_) - verso_ * std::atan(storto / 260);      // si punta al mezzo del prato, là in fondo
        if (occupato_ && i == 0 && dentro) allarme = soglia_ + 1;
        if (!dentro) scelto_ = i;
        fatti.push_back({Azione::servizio, 3, "Di là, a terra", te.dove(v.pos.x, v.pos.y)});
        vai(Agente::scende);
        return informatore(girato_ ? "ci siamo. Motore al minimo: vi volto la coda" : "ci siamo. Avete prato davanti: motore acceso");
    }
    if (agente_uomo_ < 0) return;
    Uomo& u = z.uomini[S(agente_uomo_)];
    if (!u.corpo.vivo || u.caduto) {
        if (agente != Agente::morto) vai(Agente::morto), fallito_ = !compiuto_, a_casa = true, dillo("l'informatore è caduto"), fatti.push_back({Azione::ferita, 3, "L'informatore è caduto", u.corpo.causa});
        return;
    }
    auto cammina = [&](V3 dove, double passo) {
        if (u.fare == Fare::ruolo) u.imposta(Fare::fermo, 0.4);
        const bool c_e = std::hypot(u.pos.x - dove.x, u.pos.y - dove.y) < 0.35;
        u.ha_meta = !c_e, u.meta = dove, u.passo_voluto = passo;
        return c_e;
    };
    auto posa = [&](const Intento& t) {
        if (u.fare != Fare::ruolo) u.da_fuori = t, u.imposta(Fare::ruolo, 0.45);
        u.da_fuori = t, u.vel_mezzo = {}, u.ha_meta = false;
    };
    // attorno all'ala e all'elica si gira al largo
    const V3 ql = v.in_progetto(u.pos + V3{0, 0, 1});
    const double fuori = v.scheda().superiore.semiapertura + 1.5;
    auto raggiungi = [&](V3 l, double passo) {
        if (ql.x < -1.5 && l.x > 0.9 && ql.y < fuori - 0.7) return cammina(terra({-2.6, fuori, 0}), passo), false;
        if (ql.x < 0.9 && l.x > 0.9 && ql.y > fuori - 1.0 && l.y < fuori - 1.0) return cammina(terra({l.x + 1.2, fuori, 0}), passo), false;
        return cammina(terra(l), passo);
    };
    const bool gira = v.motore.giri > 8;
    switch (agente) {
        case Agente::scende:
            if (agente_da_ > 1.4) vai(girato_ ? Agente::alla_coda : Agente::saluta);
            break;
        case Agente::alla_coda: {                  // la coda di un SAML col pilota a bordo pesa un quintale: la solleva, e la porta in giro coi piedi piantati [F54: lo fecero in due]
            // Sul Voisin le ruote sono quattro: si spinge in giù il traliccio, quelle di prua si alzano, e l'aereo gira su quelle di dietro [F: De Carlo]
            const bool quattro = v.scheda().voisin();
            const double xs = quattro ? -4.30 : fu.x_coda + 0.25, yp = quattro ? 0.43 : 0.10, zp = quattro ? -0.60 : 0.10;
            const V3 posto = terra({xs, quattro ? 0.98 : 0.62, 0});
            const double err = std::remainder(via_ - pr, 2 * PI);
            if (std::abs(err) < 0.10 || agente_da_ > 75) { vai(Agente::saluta); break; }
            if (!v.a_terra || norma(v.vel) > 6) { vai(Agente::saluta); break; }
            if (std::hypot(u.pos.x - posto.x, u.pos.y - posto.y) > 1.3) { cammina(quattro && ql.x > -2.2 && ql.y < 2.2 ? terra({-2.5, 2.7, 0}) : posto, 2.6); break; }      // l'elica gira fra le travi: ci si passa al largo
            Corpo c = in_piedi(posto, pr - PI / 2, 0.14, 0.44, u.mis, u.tempo * 6);      // passi corti, di lato
            const V3 dorso = v.in_mondo({xs, yp, zp});
            c.i.mano[0] = dorso + av * 0.20, c.i.mano[1] = dorso - av * 0.18, c.i.sguardo = unita(av * 0.4 - si + V3{0, 0, 0.1});
            posa(c.i), u.pos = posto;
            const double gira_ = std::clamp(err * 0.8, -0.22, 0.22), alza = v.in_mondo({quattro ? xs : fu.x_coda, 0, 0}).z - v.in_mondo({0, 0, 0}).z;
            // alza finché il pattino non striscia più, e non un dito oltre; col soffio dell'elica e la cloche avanti pesa meno
            v.sveglia(), v.spinte.push_back({v.id.fus, {0, -std::clamp((gira_ - v.w.z) * 5200, -520.0, 520.0), quattro ? -std::clamp(4000 * (alza + 0.30), 0.0, 1000.0) : std::clamp(980 - 4000 * (alza + 0.66), 0.0, 980.0)}, {xs, 0, 0.0}, dt - 1e-6});
            break;
        }
        case Agente::saluta: {
            const auto& mz = v.parti[S(v.id.mozzo)];
            if (!gira) {                           // il motore si è fermato: lo lancia lui, se il pilota ridà il contatto
                sosta_ += dt;
                if (sosta_ > 60) { vai(Agente::corre); break; }
                const bool spinge = v.scheda().spinta();
                if (!raggiungi({mz.cg.x + (spinge ? -0.75 : 0.75), 0.35, 0}, 2.4)) break;
                u.prua = spinge ? pr : pr + PI;
                if (!v.comandi.contatto) { if (z.t - parla_ > 7) parla_ = z.t, informatore("il motore! Date il contatto, lo lancio io"); break; }
                if (z.t - leva_t_ > 3.4) leva_t_ = z.t, v.lancia_elica(z.amb) ? informatore("prende!") : informatore("ancora…");
                break;
            }
            if (sosta_ >= 0 && !raggiungi({1.2, fuori, 0}, 3.2) && agente_da_ < 14) { if (norma(v.vel) > 7) vai(Agente::corre); break; }
            if (sosta_ >= 0) sosta_ = -1, agente_da_ = 20, informatore("la prua è buona. Andate!");
            Corpo c = in_piedi(u.pos, pr - PI / 2, 0.0, 0.0, u.mis, u.tempo);
            c.i.mano[1] = u.pos + V3{0, 0, 1.95 * u.mis.k} + av * (0.16 + 0.12 * std::sin(z.t * 7)), c.i.sguardo = unita(v.pos - u.pos);
            posa(c.i);
            if (agente_da_ > 22.2) vai(Agente::corre);
            break;
        }
        case Agente::corre: {
            if (agente_da_ <= dt * 1.5) {          // di traverso al prato, dalla parte opposta a chi arriva
                V3 q = unita(V3{u.pos.x - v.pos.x, u.pos.y - v.pos.y, 0});
                if (pattuglia_ >= 0) q = unita(q * 0.4 + unita(V3{u.pos.x - z.uomini[S(pattuglia_)].pos.x, u.pos.y - z.uomini[S(pattuglia_)].pos.y, 0}));
                u.imposta(Fare::fermo, 0.3), u.meta = u.pos + q * 210, u.meta.z = 0, u.ha_meta = true, u.passo_voluto = 4.6;
            }
            double loro = 1e9;
            for (int i = 0; i < quanti_; ++i) if (const auto& x = z.uomini[S(pattuglia_ + i)]; x.abile()) loro = std::min(loro, norma(x.pos - u.pos));
            if (loro < 6) { vai(Agente::preso), u.ha_meta = false, fallito_ = true, a_casa = true, dillo("l'hanno preso"), fatti.push_back({Azione::servizio, 3, "L'informatore è preso", ordine.luogo}); break; }
            if (norma(u.pos - v.pos) > 110 && loro > 60) {
                vai(Agente::al_sicuro), lontano_ = piano(u.pos, scelto_ ? ordine.meta_b : ordine.meta);
                compi("L'informatore è passato", "sparito fra le siepi, " + ordine.luogo, Azione::servizio);
            }
            break;
        }
        case Agente::al_sicuro: if (!u.ha_meta) u.imposta(Fare::a_terra, 0.6); break;
        default: break;
    }
    if (agente >= Agente::saluta && !v.a_terra && z.alto(v.pos) > 40 && !a_casa) a_casa = true, pilota_.ricomincia_giro(), dillo("via, si torna");
    if (sul_prato_ && agente >= Agente::corre && !gira) { if (spento_ < 0) spento_ = z.t; if (z.t - spento_ > 18) bloccati_ = true, sul_prato_ = false; }      // nessuno che lanci l'elica: finisce qui
    else spento_ = -1;
}

// La pattuglia: chi ha sentito il motore manda sei uomini a vedere. Metà corrono, metà si buttano giù e sparano, come fa la fanteria (terra.cpp)
void Sortita::insegue(Scena& z) {
    auto& v = z.corpi[0];
    const V3 m = scelto_ ? ordine.meta_b : ordine.meta;
    if (z.t < pattuglia_t_) return;
    pattuglia_t_ = z.t + 0.5;
    const bool su = agente != Agente::a_bordo || (sul_prato_ && allarme > soglia_);
    if (ordine.compito == Compito::paracadute) return;            // chi scende col paracadute lo cercano i gendarmi, a cose fatte
    if (pattuglia_ < 0) {
        if (allarme < soglia_ || !(sul_prato_ || (su && agente < Agente::al_sicuro))) return;
        const V3 d = verso(scelto_ ? ordine.corsa_b : ordine.corsa), l{-d.y, d.x, 0}, da = m + l * (ordine.seme % 2 ? 330.0 : -330.0) + d * 60;
        pattuglia_ = static_cast<int>(z.uomini.size()), quanti_ = 6;
        for (int i = 0; i < quanti_; ++i) z.metti_uomo(Uomo(aereo_nostro(ordine.aereo) ? Divisa::fante_au : Divisa::fante_it, ordine.seme * 57 + S(i)), da + d * (3.5 * i), 0);
        dillo("gente che corre, a " + std::string(rosa(da - v.pos)) + ": ci hanno sentiti!"), fatti.push_back({Azione::servizio, 2, "Arriva una pattuglia", ordine.luogo});
    }
    if (occupato_ && allarme < soglia_) return;                   // attorno al fuoco nessuno sospetta ancora
    const Uomo* fugge = agente_uomo_ >= 0 && agente >= Agente::scende && agente < Agente::al_sicuro ? &z.uomini[S(agente_uomo_)] : nullptr;
    int vicini = 0;
    for (int i = 0; i < quanti_; ++i) {
        auto& u = z.uomini[S(pattuglia_ + i)];
        if (!u.abile()) continue;
        const double dv = v.a_terra ? norma(v.pos - u.pos) : 1e9, da = fugge ? norma(fugge->pos - u.pos) : 1e9;
        u.al_nido = i % 2 == 0;                                   // questi corrono; gli altri li governa la fanteria
        if (!u.al_nido && u.allarme > 0) continue;
        const V3 dove = da < dv ? fugge->pos : dv < 1e8 ? v.in_mondo({0.0, 2.0 + 0.8 * i, 0}) : m;
        if (u.al_nido && u.fare == Fare::a_terra) u.imposta(Fare::fermo, 0.5);
        u.meta = {dove.x, dove.y, 0}, u.ha_meta = piano(u.pos, dove) > 1.5, u.passo_voluto = 4.0, vicini += dv < 7;
    }
    if (vicini && sul_prato_ && norma(v.vel) < 5) bloccati_ = true, sul_prato_ = false, fallito_ = !compiuto_, dillo("«Hände hoch!»"), fatti.push_back({Azione::servizio, 3, "Presi", "la pattuglia è arrivata prima"});
}

void Sortita::scende_dal_cielo(Scena& z) {
    const Teatro& te = Teatro::piave();
    for (auto& l : z.lanci) {
        if (!l.a_terra() || l.contato || l.posto >= 0) continue;
        l.contato = true;
        const double d = piano(l.p, ordine.meta);
        const auto q = te.qui(l.p.x, l.p.y);
        const bool acqua = te.terreno(l.p.x, l.p.y) == Terreno::acqua, di_la = ordine.linea.nostra(l.p.x, l.p.y) != aereo_nostro(ordine.aereo);
        if (ordine.compito == Compito::piccioni) {
            if (!l.intero() || acqua) { dillo("una cesta è perduta"); continue; }
            if (d < 300 && di_la) {
                ++buoni_, dillo(f("una cesta è a %.0f metri dalla lanterna", d));
                if (!compiuto_) compi("Piccioni consegnati", f("a %.0f metri dalla lanterna", d), Azione::servizio);
            } else dillo("una cesta è caduta a " + lontano(d) + ": troppo lontano");
            continue;
        }
        lontano_ = d;
        auto male = [&](Agente a, const char* perche) { agente = a, fallito_ = true, dillo(std::string("l'informatore è perduto: ") + perche), fatti.push_back({Azione::servizio, 3, "Lancio fallito", perche}); };
        if (!l.intero()) { male(Agente::morto, "troppo basso, la seta non ha fatto in tempo"); continue; }
        if (acqua) { male(Agente::morto, "è finito in acqua"); continue; }
        if (!di_la) { male(Agente::al_sicuro, "è sceso dalla parte nostra"); continue; }
        if (q.paese >= 0 && q.paese_d < 1) { male(Agente::preso, "è sceso fra le case"); continue; }
        if (allarme > soglia_) { male(Agente::preso, "lo aspettavano: troppi giri, troppo bassi"); continue; }
        Uomo u(Divisa::borghese, ordine.seme * 91 + 3);
        u.elmetto = false, u.al_nido = true;
        agente_uomo_ = z.metti_uomo(std::move(u), l.p, l.prua);
        auto& w = z.uomini[S(agente_uomo_)];
        w.meta = l.p + V3{std::cos(l.prua), std::sin(l.prua), 0} * 160, w.meta.z = 0, w.ha_meta = true, w.passo_voluto = 3.2;
        agente = Agente::al_sicuro;
        compi("L'informatore è a terra", d < 950 ? f("a %.0f metri dal punto fissato", std::round(d / 10) * 10) : "a " + lontano(d) + " dal punto fissato: camminerà", Azione::servizio);
        dillo("è a terra, a " + lontano(d) + " dal punto");
    }
}

// ---------------------------------------------------------------- i teli

void Sortita::legge_i_teli(Scena& z) {
    auto& v = z.corpi[0];
    const double h = z.ora();
    const bool ora = h > ordine.teli_da && h < ordine.teli_a && !risposto_;
    if (ora && !stesi_) {                          // sei lenzuola su una griglia: ogni posto e ogni verso vuol dire qualcosa [F54; il codice è S]
        stesi_ = true;
        Casuale k(ordine.seme * 313 + 5);
        const double g = k.uniforme(0, PI);
        const V3 x = verso(g), y{-x.y, x.x, 0};
        std::array<bool, 9> preso{};
        for (int n = 0; n < 6;) {
            const int c = static_cast<int>(k.uniforme(0, 8.999));
            if (preso[S(c)]) continue;
            preso[S(c)] = true, ++n;
            const V3 q = ordine.meta + x * (9.0 * (c % 3 - 1)) + y * (9.0 * (c / 3 - 1)), a = (k.uniforme() < 0.5 ? x : y) * 2.6;
            z.teli.push_back({q - a, q + a, 0.75});
        }
        z.sgombra(ordine.meta - x * 18, ordine.meta + x * 18, 20);
    }
    if (!ora && stesi_ && !z.teli.empty() && (risposto_ ? z.t > leva_t_ + 14 : true)) z.teli.clear(), dillo(risposto_ ? "i teli spariscono uno a uno: ha capito" : "i teli non ci sono più: l'ora è passata");
    for (; letti_teli_ < static_cast<int>(lastre.size()); ++letti_teli_) {
        const Lastra& l = lastre[S(letti_teli_)];
        if (!l.vede({ordine.meta.x, ordine.meta.y, l.suolo})) continue;
        if (z.teli.empty()) { osservatore(h < ordine.teli_da ? "il prato è vuoto: è presto" : "il prato è vuoto"); continue; }
        const double grana_ = l.scala() * (0.05 + 0.8 * l.mosso) * 1e-3 / std::max(0.2, 1 - 0.8 * l.velo);      // come in leggi_lastre: un telo è largo un metro e mezzo
        if (!l.buona() || grana_ > 0.62) { osservatore(l.buona() ? "troppo alti: i teli saranno puntini" : "questa è " + l.difetto() + ": un'altra"); continue; }
        ++buoni_;
        if (!compiuto_) compi("I teli sono sulla lastra", f("%.0f metri, ", v.pos.z) + ordine.luogo, Azione::lastra), osservatore("li ho! Una raffica, che lo sappia, e a casa"), spari_ = v.sparati, fine_ = z.t;
    }
    if (compiuto_ && !risposto_ && !z.teli.empty() && v.sparati > spari_ + 3 && piano(v.pos, ordine.meta) < 1800) risposto_ = true, leva_t_ = z.t;
    if (compiuto_ && !a_casa && (risposto_ || z.t - fine_ > 40)) a_casa = true;
}

std::vector<std::string> Sortita::novita(const Scena& z) const {
    std::vector<std::pair<double, const Retrovia*>> v;
    for (const auto& r : z.retrovie) if (r.nostra != aereo_nostro(ordine.aereo) && !r.finta && r.tipo != Retro::ospedale && r.tipo != Retro::convoglio) v.push_back({piano(r.p, ordine.meta), &r});
    std::sort(v.begin(), v.end());
    std::vector<std::string> s;
    for (std::size_t i = 0; i < v.size() && i < (rete_ ? 3u : 2u); ++i) s.push_back(v[i].second->nome() + " " + Teatro::piave().dove(v[i].second->p.x, v[i].second->p.y));
    return s;
}

// ---------------------------------------------------------------- com'è andata

void Sortita::righe_spie(std::vector<std::string>& r, const Scena& z) const {
    auto riga = [&](std::string s) { r.push_back(std::move(s)); };
    switch (ordine.compito) {
        case Compito::agente: case Compito::paracadute:
            switch (agente) {
                case Agente::al_sicuro: riga(!compiuto_ ? "L'informatore è sceso dalla parte nostra." : ordine.compito == Compito::agente ? "L'informatore è di là, e nessuno l'ha seguito." : "L'informatore è a terra, a " + lontano(lontano_) + " dal punto fissato."); break;
                case Agente::preso: riga("L'informatore è stato preso."); break;
                case Agente::morto: riga("L'informatore è morto."); break;
                case Agente::a_bordo: riga("L'informatore è rimasto a bordo."); break;
                case Agente::appeso: riga("L'informatore era ancora in aria, sotto la sua seta."); break;
                default: riga("L'informatore correva ancora verso le siepi."); break;
            }
            if (allarme > soglia_ && compiuto_) riga("Il motore è stato sentito: lo cercheranno.");
            break;
        case Compito::segnali:
            if (!compiuto_) { riga(lastre.empty() ? "Nessuna lastra dei teli." : "Sulle lastre i teli non si leggono."); break; }
            for (const auto& s : novita(z)) riga("Dai teli: " + s + ".");
            riga(risposto_ ? "Alla raffica ha tolto i teli: sa che li abbiamo letti." : "Nessuna raffica: non sa se li abbiamo visti.");
            break;
        case Compito::piccioni: riga(lanciati_ == 0 ? "Le ceste sono tornate a casa." : f("Ceste arrivate vicino alla lanterna: %.0f su %.0f.", buoni_, lanciati_)); break;
        case Compito::volantini: riga(lanciati_ == 0 ? "Nessun manifestino lanciato." : f("Manifestini lanciati: %.0f; %.0f dove dovevano cadere.", 2500.0 * lanciati_, buoni_)); break;
        default: break;
    }
    if (bloccati_) riga("Presi sul prato, con l'aereo intatto.");
}

// ---------------------------------------------------------------- l'automatico

Comandi Sortita::spia_da_solo(Scena& z, const std::function<Comandi(V3, double, double)>& vai) {
    auto& v = z.corpi[0];
    const double vmax = v.scheda().storia.vmax_kmh / 3.6;
    if (ordine.compito == Compito::agente) {
        const V3 m = scelto_ ? ordine.meta_b : ordine.meta;
        const V3 r = v.pos - m, av = verso(prati_[S(scelto_)].prua());
        const double lungo = punto(r, av), storto = av.x * r.y - av.y * r.x, pr = assetto_di(v.q).prua;
        if (agente >= Agente::corre && !pilota_.in_volo(v, z.terra(v.pos))) {
            const double a = prati_[S(scelto_)].prua(), dove = std::cos(via_ - a) > 0 ? a - std::clamp(storto * 0.008, -0.2, 0.2) : a + PI + std::clamp(storto * 0.008, -0.2, 0.2);      // tenendo il mezzo
            return pilota_.decolla(v, std::hypot(lungo, storto) < 420 ? dove : via_, z.terra(v.pos));
        }
        if (sul_prato_ && agente == Agente::a_bordo && lungo < 150 && lungo > -300 && norma(v.vel) < 9) {      // si rulla fino in fondo: per ripartire serve tutto il prato
            Comandi c = v.comandi;
            const double dp = std::remainder(prati_[S(scelto_)].prua() - std::clamp(storto * 0.02, -0.5, 0.5) - pr, 2 * PI);
            c.contatto = true, c.manetta = std::clamp(0.18 + (6.5 - norma(v.vel)) * 0.16, 0.04, 0.85), c.beccheggio = 0.4, c.rollio = 0, c.imbardata = std::clamp(-dp * 3 + v.w.z * 1.5, -1.0, 1.0);
            return c;
        }
        if (sul_prato_ && (agente != Agente::a_bordo || norma(v.vel) < 12)) {
            Comandi c = pilota_.atterra(v, z.terra(v.pos));
            return c.contatto = true, c.manetta = 0.04, c.imbardata = 0, c.beccheggio = agente == Agente::alla_coda ? -0.6 : c.beccheggio, c;      // la cloche avanti alleggerisce la coda
        }
        if (piano(v.pos, m) > 5600 && pilota_.tratto() == 0) return vai(m, ordine.tappe[S(ordine.lavoro)].p.z, 0.90 * vmax);
        Comandi c = pilota_.rientra(v, prati_[S(scelto_)]);
        if (pilota_.tratto() == 3) c.contatto = true, c.manetta = v.a_terra ? 0.0 : c.manetta;
        return c;
    }
    if (ordine.compito == Compito::segnali) {      // una passata dritta sul prato; poi una raffica, e via
        const V3 r = ordine.meta - v.pos;
        const double d = std::hypot(r.x, r.y);
        if (giro_ == 0 && d < 500) giro_ = 1;
        if (giro_ == 1 && d > 1500) giro_ = 0;
        Comandi c = giro_ ? pilota_.comanda(v) : vai(ordine.meta, ordine.tappe[S(ordine.lavoro)].p.z, 0.85 * vmax);
        c.fuoco = compiuto_ && !risposto_ && d < 1700;
        return c;
    }
    // un carico da lasciare: si vola in modo che il punto di caduta passi sul bersaglio
    const double alto = ordine.compito == Compito::paracadute ? 520 : ordine.compito == Compito::piccioni ? 300 : 460;
    pilota_.scesa = 9;
    if (z.t > scelta_leva_) scelta_leva_ = z.t + 0.2, scarto_ = ordine.meta - cadrebbe(z);
    const double e = std::hypot(scarto_.x, scarto_.y), quota = std::min(ordine.tappe[S(ordine.lavoro)].p.z, alto + std::max(0.0, e - 1800) * 0.12);      // conta dove cadrà, non dove siamo: col vento forte si lascia da chilometri
    if (leva_diversa(z) && v.pos.z < alto + 130 && e < (ordine.compito == Compito::piccioni ? 130.0 : ordine.compito == Compito::paracadute ? 220.0 : 650.0)) tira_la_leva(z);
    if (giro_ == 0 && e < 260 && punto(scarto_, v.vel) < 0) giro_ = 1;                    // passati: ci si allontana, e si rifà il giro
    if (giro_ == 1 && e > 1500) giro_ = 0;
    if (giro_ == 1) return vai(v.pos + V3{v.vel.x, v.vel.y, 0} * 30, quota, 0.80 * vmax);
    return vai(v.pos + scarto_ * std::max(1.0, 400 / std::max(1.0, e)), quota, 0.80 * vmax);
}

}  // namespace kots
