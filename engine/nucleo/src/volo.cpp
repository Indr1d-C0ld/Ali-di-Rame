// Volo: strisce alari, resistenza dei pezzi, elica e motore, comandi, integrazione, prova d'equilibrio.

#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
struct Polare {
    double cl, cd, cm;
};
double avvolgi(double a) {
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}
// Attaccata fino allo stallo, lastra piana oltre. Vale a 360 gradi: serve anche ai pezzi che cadono.
Polare polare(double a, double pend, double a0, double clx, double cln, double cd0, double cm0) {
    a = avvolgi(a);
    const double lin = pend * (a - a0), lim = lin >= 0 ? clx : -cln, x = std::abs(lin) / lim;
    const double att = (lin >= 0 ? 1 : -1) * std::abs(lin) / std::pow(1 + std::pow(x, 8), 0.125);
    const double su = a0 + clx / pend, giu = a0 + cln / pend;
    const double sep = a > a0 ? liscio(su - 0.01, su + 0.15, a) : liscio(-giu - 0.01, -giu + 0.15, -a);
    const double s = std::sin(a), cl_l = 1.05 * std::sin(2 * a), cd_l = 1.85 * s * s;
    return {misto(att, cl_l, sep), cd0 + 0.008 * lin * lin * (1 - sep) + sep * cd_l, misto(cm0, -0.22 * s * 1.6, sep)};
}
}  // namespace

void Velivolo::azzera_forze() {
    for (auto& p : parti) p.f = {}, p.m = {};
}

void Velivolo::aerodinamica(V3 vb, V3 wb, double rho, V3 vento_b, double dt) {
    const V3 va = vb - vento_b;
    const double v = norma(va), qr = 0.5 * rho * v * v;
    velocita = v, alfa = std::atan2(-va.z, va.x), beta = v > 1 ? std::asin(std::clamp(va.y / v, -1.0, 1.0)) : 0.0;
    double clas[2]{}, sb[2]{}, cla_coda = 0, cla_der = 0, semi_coda = 0.1;
    bool piani[2]{};
    const auto& pr = scheda_->profilo;
    struct Soffio { double vi, R, y, z; bool spinge; } soffi[3];      // la scia di ogni elica
    int quanti = 0;
    for (int n = 0; n < quanti_motori(); ++n)
        if (const int p = parte_motore(n); p >= 0 && parti[static_cast<std::size_t>(p)].attiva && motore_n(n).velocita_indotta > 0.01)
            soffi[quanti++] = altri.empty() && !scheda_->idro() ? Soffio{motore.velocita_indotta, motore.raggio_elica, 0, 0, false} : Soffio{motore_n(n).velocita_indotta, motore_n(n).raggio_elica, sede_n(n).elica.y, sede_n(n).elica.z, sede_n(n).spinge};
    for (auto& t : strisce) {
        auto& p = parti[static_cast<std::size_t>(t.parte)];
        if (!p.attiva) {
            t.cl = t.q = 0;
            continue;
        }
        V3 u = va + vett(wb, t.pos - cg_);
        for (int n = 0; n < quanti; ++n) {       // davanti a un'elica che spinge l'aria è appena richiamata: a un metro e mezzo, un quinto [C]
            const Soffio& s = soffi[n];
            const double r = std::hypot(t.pos.y - s.y, (t.pos.z - s.z) * 0.8), f = 1 - liscio(0.70 * s.R, 1.15 * s.R, r);
            u.x += f * s.vi * (t.coda ? 1.85 : s.spinge ? 0.22 : 1.35);
        }
        const bool mob = t.mobile >= 0 && parti[static_cast<std::size_t>(t.mobile)].attiva;
        const double area = t.area * (t.mobile >= 0 && !mob ? 1 - t.quota_mobile : 1.0);
        const double uc = punto(u, t.c), un = punto(u, t.n), qs = 0.5 * rho * (uc * uc + un * un);
        const double ae = std::atan2(-un, uc) - t.eps + (t.piano < 2 ? p.svergola : 0.0);
        const double d = mob ? t.comando[0] * alettoni + t.comando[1] * equilibratore + t.comando[2] * timone : 0.0;
        Polare k = t.coda ? polare(ae + d, 5.6, 0, 1.05, -1.05, 0.012, 0) : polare(ae + d, pr.pendenza, pr.alfa0 * GRADI, pr.cl_max, pr.cl_min, pr.cd0, pr.cm0);
        if (!t.coda) k.cd += pr.cd_porta * k.cl * k.cl;
        // tela persa e fori: meno portanza, più resistenza
        double buchi = 0;
        for (const auto& b : p.fori) buchi += static_cast<double>(b.r) * static_cast<double>(b.r) * PI;
        // un foro sfiata per circa tre volte la sua area, su ognuna delle due facce [S]; si misura sul pezzo intero, non sulla sola striscia
        const double tela = p.tela * std::max(0.25, 1 - 3.0 * buchi / std::max(0.1, p.velo));
        k.cl *= tela, k.cm *= tela;
        k.cd = k.cd * misto(0.25, 1.0, tela) + 0.09 * (1 - tela);
        const double ca = std::cos(ae), sa = std::sin(ae);
        const V3 porta = t.n * ca + t.c * sa, resiste = t.n * sa - t.c * ca;
        const V3 f = (porta * k.cl + resiste * k.cd) * (qs * area);
        p.f += f;
        const double smorza = 0.18 * rho * std::sqrt(uc * uc + un * un) * area * t.corda * t.corda * punto(wb, t.s);
        p.m += vett(t.pos, f) - t.s * (k.cm * qs * area * t.corda + smorza);
        t.cl = k.cl, t.alfa = ae + d, t.q = qs;
        const double cla = qr > 1 ? k.cl * area * qs / qr : 0.0;
        if (t.piano < 2) {
            const int lato = t.pos.y > 0 ? 0 : 1;
            clas[lato] += cla, piani[t.piano] = true;
            sb[lato] = std::max(sb[lato], std::abs(t.pos.y) + 0.5 * area / t.corda);
        } else if (t.piano == 2) cla_coda += cla, semi_coda = scheda_->doppia() ? 0.96 * scheda_->coda.semiapertura : std::max(semi_coda, std::abs(t.pos.y) * 2);
        else cla_der += cla;
    }
    // Le impennate dell'UFAG: in salita, all'improvviso, e nessuna centratura le toglieva; oltre i quattromila balla anche in piano [dossier 18; i numeri sono S]
    if (const auto& d = scheda_->indole; dt > 0 && d.cabra > 0 && !rottame && !a_terra) {
        const double seme = 40 * std::fmod(parti.front().giunto.m * 0.0171, 1.0), alto = liscio(d.quota - 200, d.quota + 900, pos.z), sale = liscio(0.8, 3.0, vel.z) * liscio(0.05, 0.10, alfa + 0.03);
        const double onda = std::max(0.0, std::sin(0.53 * tempo + seme) * std::sin(0.197 * tempo + 1.7 * seme)), S_ = scheda_->superiore.corda * 2 * scheda_->superiore.semiapertura * 1.8;
        const double m = d.cabra * onda * onda * onda * std::min(1.0, sale + 0.6 * alto) * qr * S_ * scheda_->superiore.corda;
        auto& p = parti[static_cast<std::size_t>(std::max(0, id.fus))];
        p.m += V3{0, -m, 0.30 * d.cabra * alto * std::sin(0.71 * tempo + seme) * std::sin(0.31 * tempo) * qr * S_ * scheda_->superiore.corda};
    }
    // Deflessione indotta: un'ala biplana si comporta come una sola, un po' più larga (Munk). Per lato, così alettoni e mutilazioni contano
    const double b = std::max(1.0, sb[0] + sb[1]), munk = piani[0] && piani[1] ? 1.10 : 1.0;
    double e[2]{};
    for (int k = 0; k < 2; ++k) e[k] = std::clamp(2 * clas[k] / (PI * b * b * munk), -0.35, 0.35);
    const double em = 0.5 * (e[0] + e[1]);
    const double ec = std::clamp(cla_coda / (PI * 4 * semi_coda * semi_coda), -0.3, 0.3) + 1.45 * em;
    const double h = scheda_->coda.altezza, ed = std::clamp(cla_der / (scheda_->doppia() && !scheda_->travi.a_punta ? 3 : 1) / (PI * 1.7 * h * h), -0.35, 0.35);
    for (auto& t : strisce) {
        const double m = t.piano < 2 ? 0.35 * em + 0.65 * e[t.pos.y > 0 ? 0 : 1] : t.piano == 2 ? ec : ed;
        const double k = dt < 0 ? 0.5 : std::min(1.0, dt * std::max(4.0, v) / (1.3 * t.corda));
        t.eps += (m - t.eps) * k;
    }
    for (auto& p : parti) {
        if (!p.attiva || p.interna) continue;
        const V3 u = va + vett(wb, p.cg - cg_), l{punto(u, p.ax), punto(u, p.ay), punto(u, p.az)};
        const double c = cda_scala * 0.5 * rho * norma(u);
        const V3 f = (p.ax * (p.cda.x * l.x) + p.ay * (p.cda.y * l.y) + p.az * (p.cda.z * l.z)) * -c;
        p.f += f, p.m += vett(p.cg, f);
    }
    if (rottame) {   // un rottame che gira muove aria: senza questo una striscia sola non si frena
        const int r = radice();
        if (r >= 0) parti[static_cast<std::size_t>(r)].m += wb * (-0.06 * rho * (v + raggio_ * norma(wb)) * std::pow(raggio_, 3) * 0.5);
    }
}

void Velivolo::coppia_e_spinta(double va, double rho, double omega, double& spinta, double& coppia) const {
    const double D = 2 * motore.raggio_elica, n = std::max(0.5, omega * motore.riduzione / (2 * PI)), x = va / (n * D) / motore.j0;
    double ct = motore.ct0 * (1 - x * std::abs(x)), cp = motore.cp0 * (1 - 0.41 * x * std::abs(x));
    if (motore.stallo > 0 && x < 0.80) {   // a pale stallate la spinta non cresce più rallentando: resta quella del massimo, fino a fermo
        const double k = motore.stallo / 0.80, picco = (std::sqrt((1 - motore.stallo) * (1 - motore.stallo) + 3 * k * k) - (1 - motore.stallo)) / (3 * k), y = std::max(x, picco);
        ct = motore.ct0 * (1 - y * y) * (1 - motore.stallo * (1 - y / 0.80));
    }
    ct = std::clamp(ct, -0.9 * motore.ct0, 1.1 * motore.ct0), cp = std::clamp(cp, -0.45 * motore.cp0, 1.1 * motore.cp0);
    int pale = 0;
    double sana = 0;
    for (int k : id.pala)
        if (k >= 0 && parti[static_cast<std::size_t>(k)].attiva) ++pale, sana += misto(0.6, 1.0, parti[static_cast<std::size_t>(k)].sano);
    ct *= sana / 2, cp *= pale / 2.0;
    spinta = ct * rho * n * n * std::pow(D, 4), coppia = cp * rho * n * n * std::pow(D, 5) / (2 * PI) * motore.riduzione;      // riportata sull'albero
    if (motore.scollegato) spinta = -0.045 * rho * std::max(0.0, va) * va * D * D * pale / 2.0, coppia = 0;      // gira da sola col vento
}

// La leva fine: un po' ricca o un po' povera il motore non se ne accorge; oltre soffoca, o scoppietta e si spegne
double Velivolo::miscela() const {
    const auto& k = scheda_->miscela;
    if (!k.c_e) return 1;
    const double x = manettino / manettino_giusto() - 1;
    return 1 - (x > 0 ? k.ricca * liscio(0.10, 0.75, x) : k.povera * liscio(0.10, 0.42, -x));
}

void Velivolo::gruppo_motore(double dt, double rho, double va, Ambiente* a) {
    auto& m = motore;
    m.spinta = m.coppia_elica = m.coppia_motore = m.sbilancio = 0, m.fumo = 0;
    if (id.motore < 0 || !parti[static_cast<std::size_t>(id.motore)].attiva) {
        m.velocita_indotta = 0;
        return;
    }
    const bool elica = parti[static_cast<std::size_t>(id.mozzo)].attiva;
    // quanto brucia: miscela, accensione, cilindri, quota
    const bool benzina_ = m.mancanza < 0.92;   // impianti.cpp: rubinetto, pressione, tubo
    densita_ = rho / 1.225;
    const double sigma = densita_, quota = std::max(0.0, 1.132 * sigma - 0.132);
    const std::size_t N = static_cast<std::size_t>(sede.numero);
    const double leva = std::clamp(comandi.manetta * comandi.gas[N], 0.0, 1.0), apre = m.rotativo ? 0.40 + 0.60 * leva : 0.10 + 0.90 * leva;
    const double vivi = m.resa(), tosse = 1 - 0.85 * m.mancanza * (0.55 + 0.45 * std::sin(tempo * 23) * std::sin(tempo * 7.3));   // a secco va a strappi
    const double scintilla = m.magneti[0] && m.magneti[1] ? 1.0 : m.magneti[0] || m.magneti[1] ? (m.rotativo ? 0.0 : 0.92) : 0.0;
    const bool va_ = benzina_ && comandi.benzina && comandi.contatto && !comandi.escluso[N] && m.contatto && !m.grippato && m.carburatore && !rottame;
    const double gelo = 1 - (m.rotativo ? 0.10 : 0.35) * (1 - liscio(0.04, 0.18, m.calore));   // a freddo l'olio è colla e la miscela non vaporizza [S]
    const double fredda = dt < 0 ? 1.0 : 1 - scheda_->persiane.fredda * (1 - liscio(0.28, 0.46, m.calore));      // l'acqua che non si scalda: la miscela non vaporizza bene
    const double resa_miscela = dt < 0 ? 1.0 : miscela();
    const double miscelata = resa_miscela * (1 - 0.55 * (1 - resa_miscela) * std::max(0.0, std::sin(tempo * 19) * std::sin(tempo * 5.1)));      // e zoppica
    // due carburatori che non si lasciano regolare insieme: un motore va un filo più dell'altro, poi il contrario. Lento, ognuno col suo passo; nelle prove a regime non c'è
    const double varia = dt < 0 || scheda_->difetti.coppia_varia <= 0 ? 1.0 : 1 + scheda_->difetti.coppia_varia * (0.6 * std::sin(tempo * 0.23 + 2.6 * sede.numero) + 0.4 * std::sin(tempo * (0.071 + 0.019 * sede.numero) + 1.1 + 3.0 * sede.numero));
    const double strozza = silenziato && !silenziatore_sfondato && dt >= 0 ? 1 - scheda_->silenziatore.toglie : 1.0;      // i gas escono a fatica
    auto coppia = [&](double om) {
        const double r = om / m.giri0;
        if (!va_ || (r < 0.18 && m.accende <= 0)) return 0.0;
        return m.coppia0 * varia * std::min(gelo, fredda) * miscelata * (r < 0.18 ? 0.5 * std::max(1.0, 0.45 / apre) : 1.0) * quota * tosse * apre * std::max(0.0, vivi * 1.12 - 0.12) * strozza * scintilla * (1 - liscio(0.98, 1.12, m.calore)) * std::clamp(1.12 - 0.12 * r * r, 0.2, 1.1);
    };
    // un motore spento lo trascina il vento: compressioni e cuscinetti, e nel rotativo l'aria che i cilindri smuovono, che va col quadrato [S]
    auto trascina = [&](double om) { const double r = om / m.giri0; return m.coppia0 * (m.rotativo ? 0.024 + 0.076 * r * r : 0.075 + 0.045 * r) * std::min(1.0, om / 8.0) + m.coppia0 * 0.10 * std::exp(-om / 7) * std::min(1.0, om); };   // piano, ogni compressione è uno scalino
    const double giochi = m.coppia0 * 0.45 * m.usura * m.usura;
    auto netta = [&](double om, double& sp, double& cq) {
        sp = cq = 0;
        if (elica) coppia_e_spinta(va, rho, om, sp, cq);
        const double c = coppia(om);
        return c - (c > 0 ? 0.0 : trascina(om)) - giochi * std::min(1.0, om / 8.0) - cq;
    };
    double T = 0, Q = 0;
    if (dt < 0) {
        double lo = 0.2 * m.giri0, hi = 2.2 * m.giri0;
        for (int i = 0; i < 40; ++i) {
            const double om = 0.5 * (lo + hi);
            (netta(om, T, Q) > 0 ? lo : hi) = om;
        }
        m.giri = 0.5 * (lo + hi);
        netta(m.giri, T, Q);
        m.coppia_motore = coppia(m.giri);
    } else {
        const double n = netta(m.giri, T, Q);
        m.coppia_motore = coppia(m.giri) - (coppia(m.giri) > 0 ? 0.0 : trascina(m.giri));
        const double J = m.inerzia * (elica && !m.scollegato ? 1.0 : m.rotativo ? 0.55 : 0.15);
        m.giri = std::max(0.0, m.giri + n / J * dt);
        if (m.grippato) m.giri *= std::exp(-dt * 6);
        fase_ = std::fmod(fase_ + m.verso * (m.scollegato ? std::max(0.0, va) / (m.j0 * m.raggio_elica) * 2.6 : m.giri_elica()) * dt, 2 * PI), m.accende = std::max(0.0, m.accende - dt);
    }
    m.spinta = T, m.coppia_elica = Q;
    const double A = PI * m.raggio_elica * m.raggio_elica, v0 = std::max(0.0, va);
    m.velocita_indotta = T > 0 ? -v0 / 2 + std::sqrt(v0 * v0 / 4 + T / (2 * rho * A)) : 0.0;
    const V3 asse{1, 0, 0}, dove = parti[static_cast<std::size_t>(elica ? id.mozzo : id.motore)].cg;
    applica(elica ? id.mozzo : id.motore, asse * T, dove);
    // reazione sulla cellula: la coppia motrice, e il giroscopio di tutto ciò che gira
    auto& pm = parti[static_cast<std::size_t>(id.motore)];
    const double fuori = m.scollegato ? 0.0 : m.verso / m.riduzione;      // col riduttore l'elica riceve più coppia, e quasi tutto ciò che gira è lei
    pm.m += asse * -m.coppia_motore * fuori - vett(w, asse * (m.inerzia * m.giri * fuori));
    if (dt < 0) return;
    // squilibrio: una pala in meno, o cilindri persi su un rotativo
    double mr = 0;
    if (elica) {
        double k[2]{};
        for (int j = 0; j < 2; ++j) {
            const auto& p = parti[static_cast<std::size_t>(id.pala[static_cast<std::size_t>(j)])];
            k[j] = p.attiva ? p.massa * misto(0.75, 1.0, p.sano) : 0.0;
        }
        mr += std::abs(k[0] - k[1]) * m.raggio_elica * 0.42;
    }
    if (m.rotativo) mr += 0.03 * static_cast<double>(static_cast<int>(m.cilindri.size()) - m.vivi());
    mr += 0.025 * m.batte;
    m.sbilancio = mr * m.giri_elica() * m.giri_elica();
    if (m.sbilancio > 1) applica(id.motore, V3{0, std::cos(fase_), std::sin(fase_)} * m.sbilancio, dove);
    // calore: raffredda l'aria, l'acqua, l'olio
    const double lavoro = coppia(m.giri) * m.giri / (m.coppia0 * m.giri0);
    const double olio = std::clamp(m.olio_p / (0.5 * m.olio_p0), 0.0, 1.0), acqua = m.acqua0 > 0 ? std::clamp(m.acqua_kg / m.acqua0 * 1.5, 0.0, 1.0) : 1.0;
    const auto& gr = scheda_->persiane;
    const double tempera = (gr.ci_sono ? gr.caldo : 0.0045) * (gradi_ - 15) + gr.fermo * (1 - liscio(18, 45, velocita)) + (m.acqua0 > 0 ? 0.42 * (1 - std::clamp(gr.ci_sono ? persiana : comandi.persiana, 0.0, 1.0)) : 0.0);   // il caldo, e la persiana chiusa
    const double equil = lavoro * (0.62 + tempera + 1.2 * (1 - olio) + 1.7 * (1 - acqua)) + 0.05 + 0.35 * m.usura * m.usura * std::min(1.0, m.giri / m.giri0) + 0.6 * liscio(0.95, 1.08, m.calore) * m.giri / m.giri0;   // l'ultimo termine: i pistoni che forzano
    m.calore += (equil - m.calore) * dt / (equil > m.calore ? misto(26.0, 75.0, liscio(0.08, 0.30, m.calore)) : 120.0);
    if (!m.grippato && m.calore > 1.03 && m.giri > 10) {
        m.grippato = true;
        if (a && a->cronaca) a->cronaca->scrivi(numero, il_motore() + (acqua < 0.5 ? " grippa: niente acqua" : olio < 0.5 ? " grippa: niente olio" : " grippa: troppo caldo"), Evento::Peso::grave);
    }
    m.fumo = liscio(0.75, 1.03, m.calore);
}

// Un uomo lancia l'elica: un giro scarso. Prende se c'è miscela, scintilla e compressione; il freddo e i cilindri morti si pagano in tentativi [S]
bool Velivolo::lancia_elica(Ambiente& a, int quale) {
    if (quale > 0 && sede.numero != quale) {
        if (quale > static_cast<int>(altri.size())) return false;
        auto& g = altri[static_cast<std::size_t>(quale - 1)];
        scambia(g);
        const bool preso = lancia_elica(a, quale);
        return scambia(g), preso;
    }
    auto& m = motore;
    if (id.motore < 0 || id.mozzo < 0 || !parti[static_cast<std::size_t>(id.mozzo)].attiva || m.grippato) return false;
    sveglia(), ++m.lanci;
    m.giri = std::max(m.giri, 8.5);
    const bool puo = comandi.contatto && !comandi.escluso[static_cast<std::size_t>(sede.numero)] && comandi.benzina && m.contatto && m.carburatore && m.mancanza < 0.92 && (m.magneti[0] || m.magneti[1]) && id.fus >= 0;
    const double t = a.meteo ? a.meteo->gradi(pos.z) : 15, p = puo ? (0.62 + 0.12 * std::min(3, m.lanci - 1)) * m.resa() * misto(0.55, 1.0, liscio(-8, 12, t + 40 * m.calore)) : 0;
    if (!a.caso || a.caso->uniforme() > p) return false;
    m.accende = 2.5;
    return true;
}

void Velivolo::piega_elica(double angolo, double dt, int quale) {
    if (quale > 0 && sede.numero != quale) {
        if (quale > static_cast<int>(altri.size())) return;
        auto& g = altri[static_cast<std::size_t>(quale - 1)];
        return scambia(g), piega_elica(angolo, dt, quale), scambia(g);
    }
    if (motore.giri > 2) return;
    const double d = std::remainder(angolo - fase_, PI);   // due pale: mezzo giro basta
    fase_ += std::clamp(d, -2.5 * dt, 2.5 * dt), motore.giri = 0;
}

void Velivolo::governo(double dt) {
    double r = 0, b = 0, t = 0;
    const double qv = 0.5 * 1.225 * velocita * velocita, qm = 0.5 * 1.225 * std::pow(scheda_->storia.vmax_kmh / 3.6, 2) * 1.25;
    if (!rottame && (pilota.presente || seguito[1].presente)) {
        if (comandabile()) r = std::clamp(comandi.rollio, -1.0, 1.0), b = std::clamp(comandi.beccheggio, -1.0, 1.0), t = std::clamp(comandi.imbardata, -1.0, 1.0);
        else b = -0.12;   // il corpo si abbandona sulla cloche
        const auto& duro = scheda_->leve.sforzo;
        const double puo = std::max(0.05, braccia()), lim = std::min(1.0, puo * duro[1] * qm / std::max(1.0, qv));
        const double fianco = scheda_->grande() ? std::min(1.0, 0.62 * puo * duro[0] * qm / std::max(1.0, qv)) : std::min(1.0, 0.62 * lim * std::max(1.0, qm / std::max(1.0, qv)));   // di lato il braccio dà sei decimi di quello che dà tirando: gli alettoni induriscono per primi [S]
        r = std::clamp(r, -fianco, fianco), b = std::clamp(b, -lim, lim);
        const double pie = piede(t > 0 ? 1 : 0) * duro[2] * 0.65 * qm / std::max(1.0, qv);   // timone senza compenso: corsa intera fino a 0,9 della massima [C]
        t = std::clamp(t, -std::min(1.0, pie), std::min(1.0, pie));
    }
    int al = 0, fili[4]{}, sani[4]{};            // a cabrare, a picchiare, timone a destra, timone a sinistra: sui grandi ce n'è uno per trave
    for (const auto& c : cavi) {
        if (c.tipo == Fune::alettone) al += c.integro;
        if (c.tipo != Fune::equilibratore && c.tipo != Fune::timone) continue;
        const int k = (c.tipo == Fune::timone ? 2 : 0) + (c.verso > 0 ? 0 : 1);
        ++fili[k], sani[k] += c.integro;
    }
    auto resta = [&](int k) { return fili[k] ? static_cast<double>(sani[k]) / fili[k] : 0.0; };
    r *= al / 2.0, b *= resta(b > 0 ? 0 : 1), t *= resta(t > 0 ? 2 : 3);
    const double k = 1 - std::exp(-dt / scheda_->leve.prontezza);
    alettoni += (r - alettoni) * k, equilibratore += (b - equilibratore) * k, timone += (t - timone) * k;
}

void Velivolo::somma(V3& f, V3& m) const {
    f = {}, m = {};
    for (const auto& p : parti)
        if (p.attiva) f += p.f, m += p.m;
    m -= vett(cg_, f);
}

void Velivolo::pesa_nastri() {
    for (const auto& a : armi)
        if (a.nastro >= 0 && a.pieni > 0 && parti[static_cast<std::size_t>(a.nastro)].attiva) parti[static_cast<std::size_t>(a.nastro)].massa = a.pesa_piena * (0.22 + 0.78 * a.colpi / a.pieni);      // un quinto è la cassetta
}
void Velivolo::ricalcola_masse(bool sposta) {
    double M = 0;
    V3 s;
    auto liquido = [&](std::size_t i) {
        double k = 0;
        for (const auto& t : serbatoi)
            if (t.parte == static_cast<int>(i)) k += t.kg;
        return k;
    };
    for (std::size_t i = 0; i < parti.size(); ++i) {
        const auto& p = parti[i];
        if (!p.attiva) continue;
        const double m = p.massa + liquido(i);
        M += m, s += p.cg * m;
    }
    if (M <= 0) return;
    const V3 nuovo = s * (1 / M), d = nuovo - cg_;
    if (sposta) pos += q.ruota(d), vel += q.ruota(vett(w, d));
    cg_ = nuovo, massa_ = M, in_ = {}, raggio_ = 0.2, attivi_ = pezzi_attivi();
    for (std::size_t i = 0; i < parti.size(); ++i) {
        const auto& p = parti[i];
        if (!p.attiva) continue;
        const double m = p.massa + liquido(i);
        in_.punto_massa(m, p.cg - cg_);
        // semilati riportati sugli assi del corpo
        const V3 l{std::abs(p.ax.x) * p.semi.x + std::abs(p.ay.x) * p.semi.y + std::abs(p.az.x) * p.semi.z,
                   std::abs(p.ax.y) * p.semi.x + std::abs(p.ay.y) * p.semi.y + std::abs(p.az.y) * p.semi.z,
                   std::abs(p.ax.z) * p.semi.x + std::abs(p.ay.z) * p.semi.y + std::abs(p.az.z) * p.semi.z};
        in_.scatola(m, l);
        raggio_ = std::max(raggio_, norma(p.cg - cg_) + norma(p.semi));
    }
    const double minimo = M * 0.0004;
    in_.xx += minimo, in_.yy += minimo, in_.zz += minimo;
}

void Velivolo::passo(double dt, Ambiente& a, std::vector<Velivolo>& nuovi) {
    tempo += dt;
    if (fermo) {
        trentesimo(dt, a);
        return;
    }
    if (tempo > prossime_masse_ && attivi_ > 1) pesa_nastri(), ricalcola_masse(), prossime_masse_ = tempo + 0.25;
    governo(dt);
    const double rho = a.meteo ? a.meteo->aria(pos.z).rho : isa(pos.z).rho;
    V3 vento_ = a.vento;
    if (a.meteo) {
        const double h = pos.z - (a.suolo ? a.suolo->in(pos.x, pos.y).quota : 0.0);
        if (tempo >= prossima_aria_) prossima_aria_ = tempo + 0.05, nube_ = a.meteo->dentro_nube(pos), piove_ = a.meteo->pioggia_a(pos), sale_verso_ = a.meteo->bolla(pos);
        sale_ += (sale_verso_ - sale_) * std::min(1.0, dt / 0.4);
        const double forza = a.meteo->scossa(h, nube_);
        if (forza > 0.01 && a.caso) raffica.passo(dt, forza, velocita, *a.caso);
        else raffica.cala(dt, velocita);
        vento_ += a.meteo->vento_a(h) + raffica.a(h) + sale_ * liscio(1, 40, h);
    }
    const V3 vb = q.inversa(vel), vento_b = q.inversa(vento_);
    azzera_forze();
    motori(dt, rho, vb.x - vento_b.x, &a);
    aerodinamica(vb, w, rho, vento_b, dt);
    if (a.suolo) contatto(dt, a);
    for (auto& k : spinte)
        if (k.dura -= dt; parti[static_cast<std::size_t>(k.parte)].attiva) applica(k.parte, k.f, k.p);
    std::erase_if(spinte, [](const Spinta& k) { return k.dura <= 0; });
    V3 f, m;
    somma(f, m);
    acc_ = f * (1 / massa_);
    wp_ = in_.risolvi(m - vett(w, in_.per(w)));
    carico = acc_.z / G0;
    for (std::size_t k = 0; k < id.toraci.size(); ++k) {   // l'urto che ognuno sente, filtrato: le punte di un passo non feriscono
        Pilota& u = uomo(static_cast<int>(k));
        if (!u.presente || id.toraci[k] < 0) continue;
        const V3 r = parti[static_cast<std::size_t>(id.toraci[k])].cg - cg_;
        const double g = norma(acc_ + vett(wp_, r) + vett(w, vett(w, r))) / G0;
        double& f_ = urto_filtrato_[k];
        f_ += (g - f_) * std::min(1.0, dt / 0.018);
        u.urto = f_, u.urto_max = std::max(u.urto_max, f_);
    }
    vel += (q.ruota(acc_) + V3{0, 0, -G0}) * dt;
    w += wp_ * dt;
    if (const double n = norma(w); n > 60) w *= 60 / n;
    pos += vel * dt;
    const V3 g = w * dt;
    q = q * Quat::asse(g, norma(g));
    q.normalizza();
    carichi(dt, &a, &nuovi);
    if (via_il_serbatoio) {
        via_il_serbatoio = false;
        for (std::size_t k = 0; k < scheda_->serbatoi.size() && k < serbatoi.size(); ++k)
            if (scheda_->serbatoi[k].sganciabile && parti[static_cast<std::size_t>(serbatoi[k].parte)].attiva && !rottame) {
                spezza(serbatoi[k].parte, a, nuovi, "lo sgancia il pilota");
                for (std::size_t j = 0; j < serbatoi.size(); ++j) if (j != k && parti[static_cast<std::size_t>(serbatoi[j].parte)].attiva && comandi.da_se) comandi.rubinetto = static_cast<int>(j);      // resta la caduta: un quarto d'ora
                break;
            }
    }
    trentesimo(dt, a);
}

// Impianti, fuoco e corpi: trenta volte al secondo. L'ora prossima si conta dalla precedente, non da adesso: se no ogni giro perde un passo, e tutto brucia più adagio del vero
void Velivolo::trentesimo(double dt, Ambiente& a) {
    constexpr double T = 1 / 30.0;
    if (tempo < prossimo_fuoco_ - 0.5 * dt) return;
    prossimo_fuoco_ = std::max(prossimo_fuoco_ + T, tempo + 0.5 * T);
    impianti(T, a), fiamme(T, a), fisiologia(T, a);
}

// --- prova al banco: volo rettilineo o richiamata a n costante, senza integrare ---
Velivolo::Equilibrio Velivolo::risolvi(double v, double quota, double manetta, double n) {
    Equilibrio r;
    const double rho = isa(quota).rho, peso = massa_ * G0;
    comandi.manetta = manetta;
    double al = 0.05, el = 0.0;
    double T = 0, D = 0;
    auto prova = [&](double x, double y, double& e1, double& e2) {
        const V3 dir{std::cos(x), 0, -std::sin(x)}, su{std::sin(x), 0, std::cos(x)};
        w = {0, -(n - 1) * G0 / v, 0}, equilibratore = y;
        for (int i = 0; i < 14; ++i) {
            azzera_forze();
            if (i == 0) motori(-1, rho, v * std::cos(x), nullptr);
            aerodinamica(dir * v, w, rho, {}, -1);
        }
        azzera_forze();
        aerodinamica(dir * v, w, rho, {}, -1);
        V3 f, m;
        somma(f, m);
        D = -punto(f, dir);
        T = 0;
        per_ogni_motore([&] { gruppo_motore(-1, rho, v * std::cos(x), nullptr), T += motore.spinta; });
        somma(f, m);
        acc_ = f * (1 / massa_), wp_ = {};
        e1 = (punto(f, su) - n * peso) / peso, e2 = m.y / (peso * 1.0);
    };
    double e1 = 0, e2 = 0;
    for (int k = 0; k < 14; ++k) {
        prova(al, el, e1, e2);
        if (std::abs(e1) < 2e-4 && std::abs(e2) < 2e-4) {
            r.trovato = true;
            break;
        }
        double a1, a2, b1, b2;
        const double h = 0.004, j = 0.02;
        prova(al + h, el, a1, a2), prova(al, el + j, b1, b2);
        const double A = (a1 - e1) / h, B = (b1 - e1) / j, C = (a2 - e2) / h, E = (b2 - e2) / j, det = A * E - B * C;
        if (std::abs(det) < 1e-9) break;
        al += std::clamp(-(E * e1 - B * e2) / det, -0.06, 0.06), el += std::clamp(-(A * e2 - C * e1) / det, -0.4, 0.4);
        al = std::clamp(al, -0.5, 0.5);
    }
    r.trovato = r.trovato && std::abs(el) <= 1.3;
    r.alfa = al, r.equilibratore = el, r.spinta = T, r.resistenza = D, r.giri = motore.giri * 60 / (2 * PI);
    r.salita = v * (T * std::cos(al) - D) / peso;
    return r;
}
Velivolo::Equilibrio Velivolo::equilibrio(double v, double quota, double manetta, double n) {
    Velivolo t = *this;
    return t.risolvi(v, quota, manetta, n);
}
V3 Velivolo::momento_a(double v, double quota, double al, double be, double equil, double alett, double tim) {
    Velivolo t = *this;
    t.equilibratore = equil, t.alettoni = alett, t.timone = tim, t.w = {}, t.per_ogni_motore([&] { t.motore.velocita_indotta = 0; });
    const V3 dir{std::cos(al) * std::cos(be), std::sin(be), -std::sin(al) * std::cos(be)};
    for (int i = 0; i < 16; ++i) t.azzera_forze(), t.aerodinamica(dir * v, {}, isa(quota).rho, {}, -1);
    V3 f, m;
    t.somma(f, m);
    return m;
}

}  // namespace kots
