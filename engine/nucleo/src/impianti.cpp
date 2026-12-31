// Benzina, olio, acqua: dove stanno, chi li spinge, che cosa succede quando escono. Quello che esce finisce nella corrente dell'elica,
// e la corrente dell'elica finisce sul pilota. I ritmi sono [S], legati fra loro da portate e livelli veri.

#include <algorithm>

#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr double SCARICO_ACCENDE = 0.0007;   // al secondo, per ogni 0,05 kg/s persi vicino al motore caldo [S]
constexpr double FORO_TIPO = 6.4e-5;        // m²: il foro pulito di una 7,7
constexpr double POMPA_MOTORE = 1.0e-4, POMPA_MANO = 1.6e-4;   // m³/s d'aria libera [S]: bastano per il consumo, non per un foro
}  // namespace

// un occhio perso toglie la distanza e metà del campo
double Velivolo::vista() const {
    const auto& o = uomo(chi_guida()).occhio;
    const double vetro = std::min(1.0, sporco.vetro_olio + 0.35 * sporco.vetro_acqua), lenti = std::min(1.0, sporco.lenti_olio + 0.45 * sporco.lenti_acqua);
    return std::clamp((1 - 0.45 * vetro) * (1 - 0.92 * lenti) * (sporco.pulisce > 0 ? 0.35 : 1.0) * (0.15 + 0.60 * std::max(o[0], o[1]) + 0.25 * std::min(o[0], o[1])), 0.02, 1.0);
}

void Velivolo::impianti(double dt, Ambiente& a) {
    auto scrivi = [&](std::string s, Evento::Peso p = Evento::Peso::danno) {
        if (a.cronaca) a.cronaca->scrivi(numero, std::move(s), p);
    };
    if (a.meteo) gradi_ = a.meteo->gradi(pos.z), umido_ = piove_ > 0.1 || nube_ ? 1.0 : a.meteo->umido, legno_ = 1 - 0.18 * (a.meteo->legno() - 0.55);   // il legno verniciato segue la stagione piano: fra l'undici e il quattordici per cento, tre punti di resistenza per ognuno [R45, S]
    const double piove = piove_;
    bagnato = std::clamp(bagnato + dt * (piove > 0 ? 0.012 * std::sqrt(piove) : -0.004 * std::min(1.5, velocita / 30) * std::max(0.2, 1 + gradi_ / 25)), 0.0, 1.0);

    // --- benzina: esce da ogni foro sotto il livello (Torricelli); i fori sopra fanno scappare la pressione che la spinge al motore
    fumo_benzina = 0;
    double libero = 0;
    const bool sveglio = comandabile();
    double gira = 0;
    for (int n = 0; n < quanti_motori(); ++n) gira = std::max(gira, std::clamp(motore_n(n).giri / motore_n(n).giri0, 0.0, 1.2));
    for (auto& t : serbatoi) {
        auto& p = parti[S(t.parte)];
        t.perdita = t.sfiato = 0;
        if (!p.attiva) continue;
        const double alto = 2 * p.semi.z, livello = t.kg / t.capienza;
        for (const auto& [h, area] : t.buchi) {
            if (livello > h) t.perdita += 0.6 * area * std::sqrt(2 * (G0 * std::max(0.2, std::abs(carico)) * (livello - h) * alto + (t.pressione ? t.aria * 101325 / 720 : 0.0))) * 720;
            else t.sfiato += area;
        }
        if (p.sano < 0.3) t.perdita += 1.2, t.sfiato += 4 * FORO_TIPO;   // squarciato
        if (t.pressione) {             // la pompa sul motore, quella a mano, e gli sfiati
            const bool a_mano = comandi.pompa && sveglio && &t == &serbatoi[S(std::clamp(comandi.rubinetto, 0, static_cast<int>(serbatoi.size()) - 1))];
            // l'aria sopra la benzina: la pompa la comprime, il liquido che esce le lascia posto, un foro la fa fischiare via in meno di un secondo
            const double posto = std::max(0.002, (t.capienza - t.kg) / 720), fischia = 0.6 * t.sfiato * std::sqrt(2 * t.aria * 101325 / 1.2);
            const double entra = POMPA_MOTORE * gira + (a_mano ? POMPA_MANO * braccia() : 0.0), nuova = t.aria + dt * (entra - (1 + t.aria) * (t.perdita + 0.007) / 720) / posto;
            t.aria = std::clamp(nuova / (1 + dt * fischia / std::max(1e-4, t.aria) / posto), 0.0, 0.22);
        }
        t.perdita = t.kg <= 0 ? 0 : t.perdita, t.kg = std::max(0.0, t.kg - t.perdita * dt), libero += t.perdita;
        respira(t, dt);
    }
    if (covata >= 0 && (covata -= dt) < 0 && fuoco_massimo() < 0.1) prende_a_terra(a);
    per_ogni_motore([&] { libero += alimenta(dt, a); });
    if (scheda_->grande() && comandi.da_se && sveglio)              // un motore che brucia o che si è rotto: gli si chiude la benzina, e si va avanti con gli altri
        for (int n = 0; n < quanti_motori(); ++n) {
            const int p = parte_motore(n);
            const bool brucia = p >= 0 && parti[S(p)].attiva && parti[S(p)].fuoco > 0.15;
            if (comandi.escluso[S(n)] || !(brucia || motore_n(n).grippato || motore_n(n).biella)) continue;
            comandi.escluso[S(n)] = true, scrivi("si chiude la benzina al motore " + sede_n(n).nome, Evento::Peso::grave);
        }
    fumo_benzina = libero;
    bool caldo = false;
    per_ogni_motore([&] { caldo |= id.motore >= 0 && parti[S(id.motore)].attiva && motore.giri > 10 && motore.coppia_motore > 0; });
    if (libero > 0.002 && caldo && a.caso->uniforme() < SCARICO_ACCENDE * std::min(3.0, libero / 0.05) * (1 - 0.5 * umido_ * (piove > 0)) * dt) {
        auto& p = parti[S(id.fus)];
        if (p.fuoco <= 0 && p.attiva) {
            p.fuoco = 0.25;
            scrivi("lo scarico accende la benzina che perde", Evento::Peso::grave);
        }
    }
    if (scheda_->persiane.ci_sono && !persiana_a_mano && sveglio) {      // un'occhiata al termometro e una mano alla leva: aperte se scalda, chiuse finché è fredda
        const double vuole = liscio(0.40, 0.56, motore.calore);
        if (std::abs(vuole - persiana) > 0.10 || vuole == 0 || vuole == 1) persiana += std::clamp(vuole - persiana, -0.20 * dt, 0.20 * dt);
    }
    if (scheda_->silenziatore.c_e && id.motore >= 0) {      // il tubo si arroventa sempre un poco; inserito il silenziatore, a tutto gas arriva a sfondarsi, e al minimo si raffredda
        const auto& s = scheda_->silenziatore;
        const double spinge = motore.giri > 20 ? std::pow(std::clamp(motore.giri / motore.giri0, 0.0, 1.1), 3) * (0.35 + 0.65 * comandi.manetta) : 0.0;
        const double vuole = spinge * (silenziato && !silenziatore_sfondato ? 1.6 : 0.42);
        silenziatore_caldo += (vuole - silenziatore_caldo) * std::min(1.0, dt / (s.brucia_s * (vuole > silenziatore_caldo ? 1.02 : 0.5)));      // a tutto gas arriva a uno in «brucia_s» secondi [C]
        if (silenziato && !silenziatore_a_mano && sveglio && silenziatore_caldo > 0.92) silenziato = false;      // chi pilota lo vede rosso, e molla la maniglia
        if (silenziatore_caldo >= 1 && silenziato && !silenziatore_sfondato) silenziatore_sfondato = true, scrivi("il silenziatore, rovente, si sfonda: adesso ci sentono tutti", Evento::Peso::grave);
    }
    if (scheda_->miscela.c_e && !manettino_a_mano && sveglio && motore.giri > 60) {      // a orecchio: la leva fine torna indietro di un dito, finché il motore gira tondo
        const double vuole = manettino_giusto();
        if (std::abs(vuole - manettino) > 0.02) manettino += std::clamp(vuole - manettino, -0.12 * dt, 0.12 * dt);
    }
    if (comandi.da_se && sveglio && !a_terra && pilota.forza_braccia() > 0.2)      // brucia il serbatoio che si può buttare: un secondo o due per crederci, poi la mano va alla maniglia
        for (std::size_t k = 0; k < scheda_->serbatoi.size() && k < serbatoi.size(); ++k)
            if (scheda_->serbatoi[k].sganciabile && parti[S(serbatoi[k].parte)].attiva && std::max(parti[S(serbatoi[k].parte)].fuoco, 0.8 * parti[S(id.fus)].fuoco) > 0.20 && a.caso->uniforme() < 0.80 * dt) via_il_serbatoio = true;
    per_ogni_motore([&] { lubrifica(dt, a, piove); });
    sporca(dt, a);
    ragna(dt, a);
}

// La benzina a un motore: dal serbatoio scelto, per il suo tubo. Rende quella che si versa per strada, kg/s
double Velivolo::alimenta(double dt, Ambiente& a) {
    if (id.motore < 0 || !parti[S(id.motore)].attiva || rottame) return 0.0;
    auto scrivi = [&](std::string s, Evento::Peso p = Evento::Peso::danno) {
        if (a.cronaca) a.cronaca->scrivi(numero, std::move(s), p);
    };
    auto& m = motore;
    const bool sveglio = comandabile();
    const double gira = std::clamp(m.giri / m.giri0, 0.0, 1.2);
    double libero = 0;
    bool tubo = true;
    for (const auto& c : cavi) tubo &= c.tipo != Fune::benzina || c.gruppo != sede.numero || c.integro;
    auto& t = serbatoi[S(std::clamp(comandi.rubinetto, 0, static_cast<int>(serbatoi.size()) - 1))];
    const bool arriva = tubo && comandi.benzina && !comandi.escluso[S(sede.numero)] && parti[S(t.parte)].attiva && t.manda();
    const double serve = m.coppia_motore > 0 ? scheda_->motore.consumo_kg_h / 3600.0 * std::max(0.25, m.coppia_motore * m.giri / (m.coppia0 * m.giri0)) : 0.0;
    if (!tubo && comandi.benzina && t.kg > 0) t.kg = std::max(0.0, t.kg - 0.05 * dt), libero += 0.05;   // il tubo tranciato versa
    if (arriva) t.kg = std::max(0.0, t.kg - serve * dt);
    const double prima = m.mancanza;
    m.mancanza = std::clamp(m.mancanza + dt * (arriva ? -0.9 : 0.45 + 0.4 * gira), 0.0, 1.0);
    if (prima < 0.5 && m.mancanza >= 0.5 && comandi.benzina && m.giri > 5 && !comandi.escluso[S(sede.numero)]) scrivi(il_motore() + (tubo ? (t.kg > 0.05 ? " tossisce: non c'è pressione nel serbatoio" : " tossisce: serbatoio vuoto") : " tossisce: la benzina non arriva"), Evento::Peso::grave);
    // chi pilota sente tossire, e fa quello che gli hanno insegnato: pompa a mano, poi l'altro serbatoio
    if (comandi.da_se && sveglio && tubo && !comandi.escluso[S(sede.numero)] && !(arriva && scheda_->grande())) {
        comandi.pompa = t.pressione && t.kg > 0.05 && t.aria < 0.10 && t.sfiato < 0.3 * FORO_TIPO;   // con un foro sopra il livello pompare non serve
        if (m.mancanza > (comandi.pompa ? 0.97 : 0.75))   // se pompare non basta, si cambia serbatoio
            for (std::size_t k = 0; k < serbatoi.size(); ++k)
                if (static_cast<int>(k) != comandi.rubinetto && parti[S(serbatoi[k].parte)].attiva && serbatoi[k].manda()) {
                    comandi.rubinetto = static_cast<int>(k), scrivi("il pilota gira il rubinetto: " + parti[S(serbatoi[k].parte)].nome, Evento::Peso::nota);
                    break;
                }
    }
    return libero;
}

void Velivolo::lubrifica(double dt, Ambiente& a, double) {
    auto scrivi = [&](std::string s, Evento::Peso p = Evento::Peso::danno) {
        if (a.cronaca) a.cronaca->scrivi(numero, std::move(s), p);
    };
    auto& m = motore;
    const double gira = std::clamp(m.giri / m.giri0, 0.0, 1.2), denso = 1 + 1.6 * liscio(12, -25, gradi_ + 40 * std::min(1.0, m.calore));   // l'olio freddo è colla
    // dal serbatoio per gravità, dal carter e dai tubi finché la pompa spinge
    double cola = 0;
    const Parte* io = sede.olio >= 0 ? &parti[S(sede.olio)] : nullptr;
    if (io && io->attiva && m.olio0 > 0)
        for (const auto& [h, area] : buchi_olio)
            if (const double l = m.olio_kg / m.olio0; l > h) cola += 0.35 / denso * area * std::sqrt(2 * G0 * std::max(0.2, std::abs(carico)) * (l - h) * 2 * io->semi.z) * 950;
    bool tubo = true;
    for (const auto& c : cavi) tubo &= c.tipo != Fune::olio || c.gruppo != sede.numero || c.integro;
    const double spinge = m.giri > 5 ? 1.0 : 0.2, sfugge = m.perdita_olio * spinge + (tubo ? 0.0 : 0.045 * spinge);
    const double usa = m.giri > 5 ? scheda_->motore.olio_kg_h / 3600.0 : 0.0;
    olio_perso = m.olio_kg > 0 ? cola + sfugge : 0.0;
    m.olio_kg = std::max(0.0, m.olio_kg - (usa + cola + sfugge) * dt);
    // pressione: cala con ciò che sfugge, con l'usura, e di colpo quando la pompa aspira aria
    const double meta = m.olio_kg < 0.02 ? 0.0 : m.olio_p0 * std::min(1.0, 0.25 + 0.85 * gira) * (m.giri > 5 ? 1.0 : 0.0) * std::min(1.35, 0.85 + 0.15 * denso) * std::max(0.0, 1 - sfugge / 0.11) * (1 - 0.45 * m.usura) * std::min(1.0, m.olio_kg / std::max(0.2, 0.06 * m.olio0));
    m.olio_p += (meta - m.olio_p) * std::min(1.0, dt / 0.8);
    m.pompa_fase = std::fmod(m.pompa_fase + dt * (m.olio_p > 0.15 ? 1.4 * gira : 0.0), 1.0);
    // a secco le bronzine si mangiano da sole; un gioco che comincia non si ferma più
    const double secco = m.giri > 20 && m.olio_p < 0.5 * m.olio_p0 && !rottame ? 1 - m.olio_p / (0.5 * m.olio_p0) : 0.0, prima = m.usura;
    m.usura = std::min(1.0, m.usura + dt * gira * gira * (secco / 95 + 0.0055 * m.usura * m.usura * (0.4 + gira)));
    m.batte = std::clamp(1.3 * (m.usura - 0.15) + 0.5 * (1 - m.resa()) + 0.4 * m.mancanza + (m.scollegato ? 0.0 : 1.1 * (1 - m.riduttore)), 0.0, 1.0) * std::min(1.0, gira * 1.5);
    if (secco > 0.6 && prima < 0.05 && m.usura >= 0.05) scrivi("la pressione dell'olio è a zero" + suo(), Evento::Peso::grave);
    if (prima < 0.35 && m.usura >= 0.35) scrivi(il_motore() + " batte: le bronzine se ne vanno", Evento::Peso::grave);
    const bool c_motore = id.motore >= 0 && parti[S(id.motore)].attiva;
    // una valvola che si brucia: il cilindro perde colpi, e dopo un po' tace. Col gas tolto dura di più [i guasti F, i tempi S]
    if (c_motore && scheda_->motore.valvole_h > 0 && !rottame && m.giri > 20 && !m.cilindri.empty()) {
        const double sforzo = std::clamp(m.coppia_motore / m.coppia0, 0.0, 1.2) * gira;
        if (a.caso->uniforme() < dt * scheda_->motore.valvole_h / 3600 * (0.1 + 0.9 * sforzo * sforzo)) {
            const std::size_t j = static_cast<std::size_t>(a.caso->uniforme() * static_cast<double>(m.cilindri.size())) % m.cilindri.size();
            if (m.cilindri[j] && m.salute[j] > 0.92) m.salute[j] = 0.82, scrivi("una valvola non chiude più: il cilindro " + std::to_string(j + 1) + " perde colpi" + suo(), Evento::Peso::grave);
        }
    }
    // il riduttore: denti cementati male, e un olio che non ci arriva. Comincia con un urlo; col gas tolto regge fino a casa, a tutto gas dura un paio di minuti [i guasti F, i tempi S]
    if (c_motore && m.riduzione != 1 && !m.scollegato && !rottame && m.giri > 20) {
        const double sforzo = std::clamp(m.coppia_motore / m.coppia0, 0.0, 1.2) * gira;
        if (m.riduttore >= 1) {
            if (a.caso->uniforme() < dt * scheda_->motore.guasti_h / 3600 * (0.1 + 0.9 * sforzo * sforzo) * (1 + 40 * secco)) m.riduttore = 0.72, scrivi("il riduttore urla: un dente se n'è andato. Meno gas" + suo(), Evento::Peso::grave);
        } else m.riduttore -= dt * (0.00012 + 0.0125 * std::max(0.0, sforzo - 0.50));
        if (m.riduttore <= 0.05) m.riduttore = 0, m.scollegato = true, m.perdita_olio += 0.02, parti[S(id.motore)].sano = std::max(0.2, parti[S(id.motore)].sano - 0.15), scrivi("il riduttore cede: l'elica gira da sola" + suo(), Evento::Peso::fine), batti(Botta::Che::metallo, id.motore, parti[S(id.motore)].cg + V3{0.4, 0, 0.1}, {0.3, 0.4, 0.8}, 3, a);
    }
    if (m.scollegato && m.giri > 1.2 * m.giri0) m.usura = std::min(1.0, m.usura + dt * 0.05 * (m.giri / m.giri0 - 1));      // senza carico scappa di giri
    for (std::size_t j = 0; j < m.salute.size(); ++j) {   // la canna ammaccata sfiata, scalda, e peggiora girando
        double& h = m.salute[j];
        if (!m.cilindri[j] || h > 0.92) continue;
        h = std::max(0.0, h - dt * gira * 0.0013 * (1.2 - h));
        if (h < 0.15) m.cilindri[j] = false, h = 0, scrivi("il cilindro " + std::to_string(j + 1) + " tace" + suo(), Evento::Peso::grave);
    }
    if (c_motore && !m.biella && m.usura > 0.82 && m.giri > 45 && a.caso->uniforme() < 0.10 * (m.usura - 0.80) * 5 * dt) {   // la biella esce dal carter
        const std::size_t j = static_cast<std::size_t>(a.caso->uniforme() * static_cast<double>(m.cilindri.size()));
        m.biella = true, m.cilindri[j] = false, m.salute[j] = 0, m.usura = 1, m.perdita_olio += 0.10, parti[S(id.motore)].sano = std::max(0.2, parti[S(id.motore)].sano - 0.25);
        scrivi("una biella sfonda il carter" + suo(), Evento::Peso::fine), batti(Botta::Che::olio, id.motore, parti[S(id.motore)].cg, {-0.5, 0, 0.6}, 3, a), batti(Botta::Che::metallo, id.motore, parti[S(id.motore)].cg, {0, 0.5, 0.8}, 3, a);
        if (a.caso->uniforme() < 0.35) m.grippato = true;
        if (comandi.benzina && a.caso->uniforme() < 0.25) parti[S(id.motore)].fuoco = std::max(parti[S(id.motore)].fuoco, 0.3), scrivi("prende fuoco " + il_motore(), Evento::Peso::grave);
    }
    // --- acqua: bolle, se ne va in vapore, e il poco che resta bolle prima
    m.vapore = 0;
    if (m.acqua0 > 0) {
        m.acqua_t += (std::clamp(gradi_ + (100 - gradi_) * std::sqrt(m.calore / 0.80), gradi_, 101.0) - m.acqua_t) * std::min(1.0, dt / 6);
        const double era = m.acqua_kg;
        if (m.calore > 0.78 && m.acqua_kg > 0) m.vapore = 0.05 * liscio(0.78, 1.0, m.calore);
        m.acqua_kg = std::max(0.0, m.acqua_kg - (m.perdita_acqua + m.vapore) * dt);
        if (era > 0.25 * m.acqua0 && m.acqua_kg <= 0.25 * m.acqua0) scrivi("l'acqua bolle: ne resta un quarto" + suo(), Evento::Peso::grave);
    }
}

double Velivolo::bagna_d_olio(V3 P) const {
    auto scia = [](double quanto, double x, V3 Q) {
        const double dx = x - Q.x, giro = Q.y * 0.8;   // la scia dell'elica gira: l'olio va di più da una parte e in basso
        if (dx < -0.35) return 0.0;
        const double fuori = std::exp(-std::pow(std::max(0.0, std::hypot(Q.y, 0.75 * (Q.z + 0.10)) - 0.42) / 0.50, 2)), dietro = std::exp(-std::max(0.0, dx) / 2.6), basso = std::clamp(0.62 - 0.75 * (Q.z - 0.05) - giro, 0.18, 1.15);
        return 1 - std::exp(-2.1 * quanto * fuori * dietro * basso);
    };
    if (altri.empty()) return scia(olio_addosso, scheda_->motore.x, P);
    double asciutto = 1 - scia(olio_addosso, sede.dove.x, P - V3{0, sede.dove.y, sede.dove.z});
    for (const auto& g : altri) asciutto *= 1 - scia(g.olio_addosso, g.sede.dove.x, P - V3{0, g.sede.dove.y, g.sede.dove.z});
    return 1 - asciutto;
}

// L'olio che esce segue l'aria: fianchi, ala bassa, coda; e il pilota, che sta in mezzo
void Velivolo::sporca(double dt, Ambiente& a) {
    auto& s = sporco;
    const bool c_motore = id.motore >= 0 && parti[S(id.motore)].attiva, davanti = altri.empty();      // sui grandi i motori stanno dietro o di fianco a chi pilota
    for (auto& g : altri) g.olio_addosso += dt * g.olio_perso * liscio(8, 40, velocita + 1.4 * g.motore.velocita_indotta);
    const double soffia = liscio(8, 40, velocita + 1.4 * (davanti ? motore.velocita_indotta : 0.0)), piove = piove_;
    // il rotativo butta sempre un velo d'olio di ricino, che la capotta manda in basso; il resto sono perdite
    const double velo = c_motore && motore.giri > 20 ? (motore.rotativo ? 0.00005 : 0.0) : 0.0, getto = (velo + olio_perso) * soffia;
    if (getto > 0 || !davanti) {
        olio_addosso += dt * getto;
        for (auto& p : parti)
            if (p.attiva && !p.interna) p.unto = std::max(p.unto, bagna_d_olio(p.cg));
        if (davanti) s.vetro_olio = std::min(1.0, s.vetro_olio + dt * getto * 0.70);
        if (davanti) s.lenti_olio = std::min(1.0, s.lenti_olio + dt * getto * 0.24), s.viso = std::min(1.0, s.viso + dt * getto * 0.40);
    }
    s.vetro_olio *= std::exp(-dt * soffia / 420);   // la corrente lo assottiglia, non lo toglie
    const double nebbia = 3.0 * davanti * (motore.vapore + (motore.calore > 0.4 ? 0.35 : 0.0) * std::min(motore.perdita_acqua, 0.3) * (motore.acqua_kg > 0.1)) * (motore.acqua0 > 0), nube = nube_ || (a.meteo && pos.z < a.meteo->nebbia_cima) ? 0.5 : 0.0;
    s.vetro_acqua = std::clamp(s.vetro_acqua + dt * (0.10 * std::sqrt(piove) + 0.12 * nebbia + 0.1 * nube - s.vetro_acqua * (0.10 + 0.35 * soffia)), 0.0, 1.0);
    s.lenti_acqua = std::clamp(s.lenti_acqua + dt * (0.05 * std::sqrt(piove) + 0.05 * nebbia + 0.08 * nube - s.lenti_acqua * (0.08 + 0.25 * soffia)), 0.0, 1.0);
    if (!pilota.presente || !pilota.vivo) return;
    // l'acqua del radiatore è bollente, e su certi Albatros sta sopra la testa del pilota: qui è spostata a destra, ne arriva poca [F12]
    if (davanti && motore.perdita_acqua > 0.03 && motore.acqua_kg > 0.2 && motore.calore > 0.45 && pilota.ustioni < 0.10) {
        const double prima = pilota.ustioni;
        pilota.ustioni += dt * 0.0011 * std::min(1.0, motore.perdita_acqua / 0.1), pilota.dolore = std::min(1.0, pilota.dolore + dt * 0.01);
        if (prima < 0.03 && pilota.ustioni >= 0.03 && a.cronaca) a.cronaca->scrivi(numero, "l'acqua bollente schizza sul pilota");
    }
    if (s.pulisce > 0) {
        s.pulisce -= dt;
        if (s.pulisce <= 0) {
            const double resta = 0.12 + 0.55 * s.guanto;
            s.guanto = std::min(1.0, s.guanto + 0.30 * s.lenti_olio), s.lenti_olio *= resta, s.lenti_acqua *= 0.15, s.pulisce = 0;
        }
    } else if (comandabile() && pilota.forza_braccia() > 0.2 && (comandi.pulisci || (comandi.da_se && s.lenti_olio + 0.5 * s.lenti_acqua > 0.42))) {
        s.pulisce = 1.3;
        if (a.cronaca && s.lenti_olio > 0.3 && s.gesti++ == 0) a.cronaca->scrivi(numero, "il pilota si pulisce gli occhiali dall'olio", Evento::Peso::nota);
    }
    comandi.pulisci = false;
}

// La tela verniciata tiene un foro tondo; uno strappo coi bordi a brani, invece, corre finché trova una centina
void Velivolo::ragna(double dt, Ambiente& a) {
    const double vm = scheda_->storia.vmax_kmh / 3.6, spinta = std::pow(velocita / vm, 3) * (1 + 0.8 * bagnato);
    if (spinta < 0.12) return;
    for (auto& p : parti) {
        if (!p.attiva || p.fori.empty()) continue;
        const bool tela = p.tipo == Tipo::ala || p.tipo == Tipo::alettone || p.tipo == Tipo::stabilizzatore || p.tipo == Tipo::equilibratore || p.tipo == Tipo::timone || p.tipo == Tipo::deriva ||
                          (p.tipo == Tipo::fusoliera && !scheda_->compensato());
        if (!tela) continue;
        for (auto& f : p.fori) {
            if (f.segno != Segno::strappo && f.segno != Segno::bruciatura) continue;
            const float fino = p.tipo == Tipo::ala ? 0.15f : 0.09f;
            if (f.r >= fino) continue;
            const float prima = f.r;
            f.r = std::min(fino, f.r + static_cast<float>(dt * spinta * (0.0004 + 0.055 * static_cast<double>(f.r) * (f.lungo > 1.5f ? 1.4 : 1.0))));
            f.lungo = std::max(1.0f, f.lungo - static_cast<float>(dt * 0.1 * spinta));
            if (prima < 0.10f && f.r >= 0.10f && a.cronaca) a.cronaca->scrivi(numero, "lo strappo corre nella tela: " + p.nome);
        }
    }
}

}  // namespace kots
