#include "nucleo/contraerea.hpp"

#include "nucleo/fari.hpp"

namespace kots {

namespace {
double normale(Casuale& c) {   // somma di dodici: basta e non cambia fra librerie
    double s = -6;
    for (int i = 0; i < 12; ++i) s += c.uniforme();
    return s;
}
V3 accelera(V3 v, double z, double k) { return v * (-k * isa(z).rho / 1.225 * norma(v)) + V3{0, 0, -G0}; }
}  // namespace

// Calore, gas e fumo di un chilo di ogni carica. Il fumo è ciò che resta solido: sali di potassio dalla polvere nera, allumina dall'ammonal, carbonio dal tritolo, che ha poco ossigeno [C]
Nube Nube::di(const Scoppio& s, const Meteo& m) {
    struct Chimica { double mj, bolla, solido, copre; };   // MJ/kg; m/kg^⅓: raggio dei gas quando tornano alla pressione dell'aria; kg di fumo per kg; m² per grammo
    static constexpr Chimica C[]{{2.8, 1.85, 0.55, 2.6}, {4.9, 2.15, 0.20, 2.8}, {4.0, 1.90, 0.07, 8.5}, {4.3, 1.90, 0.12, 9.0}};
    const Chimica& c = C[static_cast<std::size_t>(s.carica)];
    const bool nera = s.carica == Carica::nera;
    const Aria a = m.aria(s.p.z);
    Nube n;
    n.rho = a.rho;
    const double w = std::cbrt(s.kg * s.resa * 1.225 / a.rho);
    n.r0 = c.bolla * w;
    n.spinta = G0 * (s.kg * s.resa * c.mj * 1e6 * 0.5) / (a.rho * 1005 * a.t);
    const double secco = s.kg * c.solido * 1000 * c.copre * (nera ? 1 : misto(1.25, 1.0, s.resa));
    n.velo = (secco + (nera ? 60 * 1.6 : 0.0)) * s.velo;                                       // nello shrapnel c'è anche la polvere della resina [F56]
    if (nera || s.carica == Carica::ammonal) n.velo *= 1 + 0.8 * m.umido * m.umido;            // sali e allumina bevono l'umidità: nell'aria bagnata il bianco è più denso
    n.massa = s.kg + (nera ? 0.35 : 0.0);
    n.eps = m.agitazione(s.p.z);
    return n;
}

// Tiro indiretto: vola un proietto di prova, guarda dove passa, corregge. Come facevano le tavole.
bool Batteria::punta(V3 dove, V3 vb, double, V3& dir, double& tempo) const {
    double t = norma(dove - pos) / (0.8 * dati.v0);
    V3 mira = dove + vb * t;
    for (int giro = 0; giro < 8; ++giro) {
        dir = unita(mira - pos);
        V3 p = pos, v = dir * dati.v0;
        const V3 segno = dove + vb * t;
        double best = 1e18, tb = t;
        V3 pb = p;
        for (double s = 0; s < 22; s += 0.1) {
            const double d = norma(p - segno);
            if (d < best) best = d, tb = s, pb = p;
            else if (d > best + 400) break;
            v += accelera(v, p.z, dati.k_aria) * 0.1, p += v * 0.1;
        }
        t = 0.5 * t + 0.5 * tb;
        mira += (dove + vb * tb - pb) * 0.9;
    }
    tempo = t;
    return dir.z > 0.05 && dir.z < std::sin(75 * GRADI) && t < 20;
}

double Batteria::orizzonte(V3 r) const {      // tangente dell'alzo più basso: da 5° dove il campo è sgombro a 10° dietro un filare di platani
    const double g = std::atan2(r.y, r.x), f = static_cast<double>(seme_ % 6283) * 1e-3, o = 0.5 + 0.28 * std::sin(2 * g + f) + 0.22 * std::sin(5 * g + 2.7 * f);
    return 0.088 + 0.088 * std::clamp(o, 0.0, 1.0);
}

int Batteria::passo(double dt, double t, Velivolo* b, Ambiente& a) {
    int segno = 0;
    if (b && t >= guarda_) {
        guarda_ = t + 0.3, limpido_ = !a.meteo || a.meteo->velo(pos, b->pos) < 0.75;
        const bool prima = a_orecchio;
        const double l = norma(b->pos - pos);
        a_orecchio = a.meteo && a.meteo->buio() > 0.3 && b->in_luce <= 0 && b->fuoco_massimo() < 0.1 && l > 7500 * a.meteo->ci_si_vede();
        if (a_orecchio) limpido_ = l < UDITO && l < si_sente(*b) && mezzi.empty();      // attraverso le nubi si sente lo stesso; i pezzi da campagna aspettano di vedere
        if (prima != a_orecchio) aggancio_ = false;
    }
    if (b && !b->rottame && limpido_ && vede(b->pos)) {
        if (!aggancio_) {
            aggancio_ = true, stima_p_ = b->pos, stima_v_ = b->vel, corr_ = {};
            const double e = a_orecchio ? 1.8 : 1.0;
            fq_ = std::clamp(normale(caso_) * err_quota * e, -0.5, 0.6), fv_ = normale(caso_) * err_velocita * e, fr_ = normale(caso_) * err_rotta * e;
            attesa_ = 2.0;
        }
        const double k = std::min(1.0, dt / ritardo);
        stima_p_ = b->pos;                                  // il cannocchiale vede dove sta, non quanto dista
        stima_v_ += (b->vel - stima_v_) * k;
        attesa_ -= dt;
        // la mira segue il bersaglio cinque volte al secondo; la spoletta invece è stata graduata prima, dove si credeva che sarebbe arrivato
        if ((rimira_ -= dt) <= 0) {
            rimira_ = 0.2;
            const V3 r = stima_p_ - pos, creduto = pos + r * (1 + fq_) + corr_, vc = Quat::asse({0, 0, 1}, fr_).ruota(stima_v_) * (1 + fv_);
            const bool alla_portata = norma(r) < 7500 && r.z < dati.tangenza;
            V3 d2;
            double tv = 0, tp = 0;
            if (alla_portata && punta(creduto + vc * morto, vc, 1.225, d2, tp)) graduate_.emplace_back(t, tp);
            while (graduate_.size() > 1 && t - graduate_[1].first >= morto) graduate_.pop_front();
            ordine.valido = alla_portata && attesa_ <= 0 && !graduate_.empty() && t - graduate_.front().first >= morto - 0.25 && punta(creduto, vc, 1.225, ordine.dir, tv);
            ordine.tempo = graduate_.empty() ? tv : graduate_.front().second, ordine.atteso = creduto + vc * tv;
        }
        if (mezzi.empty() && attesa_ <= 0 && ordine.valido) {
            attesa_ += 60.0 / dati.cadenza * (a_orecchio ? 3.0 : 1.0);
            const V3 r = stima_p_ - pos, u = unita(r);
            const double sfila = norma(b->vel - u * punto(b->vel, u)) / std::max(200.0, norma(r));
            const double male = male_(r.z);
            for (int g = 0; g < pezzi_; ++g) {
                const V3 d = unita(ordine.dir + V3{normale(caso_), normale(caso_), normale(caso_)} * (err_mira * male + insegue * sfila));
                volo_.push_back(carica_(pos + V3{12.0 * g, 0, 0}, d * dati.v0, ordine.tempo, err_spoletta * male, ordine.atteso));
                ++sparati;
            }
        } else if (mezzi.empty() && attesa_ < -0.2) attesa_ = -0.2;
    } else aggancio_ = false, ordine.valido = false, graduate_.clear();
    for (std::size_t i = 0; i < volo_.size();) {
        auto& c = volo_[i];
        c.v += accelera(c.v, c.p.z, dati.k_aria) * dt;
        bool via = false;
        segno += in_pieno_(c, dt, t, b, a, via);
        c.p += c.v * dt, c.resta -= dt;
        if (!via && c.muta && c.v.z < 0 && c.p.z < pos.z + 60 && c.p.z < (a.suolo ? a.suolo->in(c.p.x, c.p.y).quota : 0.0)) {
            cadute.push_back({t, c.p, c.v, c.tipo, caso_.prossimo(), c.tipo == Proietto::granata ? c.g.carica : Carica::nera, c.tipo == Proietto::granata ? c.g.kg : dati.giberna->nera, 1, 1, c.g.rosso});
            via = true;
        }
        if (via) {
            volo_[i] = volo_.back(), volo_.pop_back();
            continue;
        }
        if (c.resta > 0 || c.muta) {
            ++i;
            continue;
        }
        segno += scoppia(c, t, b, a);
        if (b && !b->rottame && !a_orecchio) {   // si osserva lo scoppio rispetto all'aereo e si corregge, male, la distanza e bene la direzione
            const V3 e = b->pos - c.p, los = unita(b->pos - pos);
            const double lungo = punto(e, los);
            corr_ += ((e - los * lungo) * 0.034 + los * (lungo * 0.012 + normale(caso_) * 14.0)) * (4.0 / pezzi_);
            if (const double n = norma(corr_); n > 900) corr_ *= 900 / n;
        }
        volo_[i] = volo_.back(), volo_.pop_back();
    }
    return segno;
}

void Batteria::partito(V3 bocca, V3 d, double imprecisione) {
    const double male = male_(ordine.atteso.z - pos.z);
    d = unita(d + V3{normale(caso_), normale(caso_), normale(caso_)} * (err_mira * imprecisione * male));
    volo_.push_back(carica_(bocca, d * dati.v0, ordine.tempo, err_spoletta * male, ordine.atteso));
    ++sparati;
}

Batteria::Colpo_ Batteria::carica_(V3 bocca, V3 v, double tempo, double sbaglio, V3 atteso) {
    Colpo_ c{bocca, v, 0, caso_.uniforme() < parte_granate ? Proietto::granata : Proietto::shrapnel, atteso, dati.giberna->granate[0], false, -1};
    c.resta = std::max(0.4, tempo * (1 + normale(caso_) * sbaglio) - (c.tipo == Proietto::shrapnel ? 0.12 : 0.0));   // lo shrapnel deve scoppiare prima del bersaglio
    if (c.tipo == Proietto::granata && caso_.uniforme() > c.g.parte) c.g = dati.giberna->granate[1];
    c.muta = caso_.uniforme() < cilecca;
    return c;
}

// Un proietto intero che incontra un aereo: nella tela fa un buco e prosegue, sul duro la spoletta a doppio effetto lo fa scoppiare lì
int Batteria::in_pieno_(Colpo_& c, double dt, double t, Velivolo* b, Ambiente& a, bool& via) {
    const double corsa = norma(c.v) * dt;
    auto prova = [&](Velivolo& x) {
        if (x.rottame || x.numero == c.passato) return 0;
        const V3 r = x.pos - c.p, d = unita(c.v);
        const double lungo = punto(r, d);
        if (lungo < 0 || lungo > corsa + x.raggio() || norma(r - d * lungo) > x.raggio()) return 0;
        c.passato = x.numero;
        Colpo k;
        k.p = c.p, k.v = c.v, k.massa = dati.peso, k.calibro = dati.calibro, k.tipo = Munizione::perforante;
        const auto e = x.colpisci(k, lungo + x.raggio() + 1, a);
        if (e.parti == 0) return 0;
        ++in_pieno;
        const double sente = liscio(900, 9000, e.energia_ceduta);                            // la tela non arma una spoletta, un longherone forse, un motore sì [S]
        if (caso_.uniforme() < sente) {
            if (a.cronaca) a.cronaca->scrivi(x.numero, "preso in pieno da un proietto della contraerea", Evento::Peso::grave);
            Colpo_ q = c;
            q.p = c.p + d * lungo;
            const int n = scoppia(q, t, b, a);
            via = true;
            return e.parti + n;
        }
        if (a.cronaca) a.cronaca->scrivi(x.numero, "un proietto della contraerea passa da parte a parte senza scoppiare", Evento::Peso::grave);
        if (e.esce) c.v = e.v;
        return e.parti;
    };
    int n = 0;
    if (cielo) {
        for (auto& x : *cielo) if (!via && norma(x.pos - c.p) < x.raggio() + corsa + 1) n += prova(x);
    } else if (b && norma(b->pos - c.p) < b->raggio() + corsa + 1) n = prova(*b);
    return n;
}

int Batteria::scoppia(const Colpo_& c, double t, Velivolo* b, Ambiente& a) {
    const bool sh = c.tipo == Proietto::shrapnel;
    // una granata su dodici detona a metà: fumo più sporco, meno schegge [S]
    const double resa = !sh && caso_.uniforme() < 0.08 ? caso_.uniforme(0.30, 0.65) : 1.0;
    scoppi.push_back({t, c.p, c.v, c.tipo, caso_.prossimo(), sh ? Carica::nera : c.g.carica, sh ? dati.giberna->nera : c.g.kg, resa, sh ? dati.giberna->velo : 1.0, !sh && c.g.rosso});
    int segno = 0;
    if (cielo) {
        for (auto& x : *cielo) if (&x == b || (!x.lontano && !x.rottame && norma(x.pos - c.p) < 420)) segno += investe(c, resa, x, a);
    } else if (b) segno = investe(c, resa, *b, a);
    return segno;
}

int Batteria::investe(const Colpo_& c, double resa, Velivolo& chi, Ambiente& a) {
    Velivolo* const b = &chi;
    const double dist = norma(b->pos - c.p);
    if (dist > 420) return 0;
    int segno = 0;
    const V3 u = unita(c.v), l = unita(vett(u, {0, 0, 1})), s = vett(l, u);
    const bool sh = c.tipo == Proietto::shrapnel;
    if (!sh && dist < 25) b->pressione(c.p, c.g.kg * resa, a);
    const double rada = aria_rada(c.p.z);
    const int n = sh ? 300 : static_cast<int>(520 * resa);                          // pallette, schegge utili [S]
    for (int i = 0; i < n; ++i) {
        Colpo k;
        V3 v;
        double m, cal, lib;                                // massa, diametro, cammino in cui la velocità scende a 1/e
        if (sh) {
            const double r = std::sqrt(caso_.uniforme()) * 0.17, f = caso_.uniforme(0, 2 * PI);
            v = c.v * 1.0 + u * 83.5 + (l * std::cos(f) + s * std::sin(f)) * (r * norma(c.v));   // cono stretto in avanti
            m = 0.011, cal = 0.0127, lib = 150 / rada, k.tipo = Munizione::palletta;
        } else {
            // le schegge partono soprattutto di fianco: la parete è più lunga dell'ogiva
            const double cz = std::clamp(normale(caso_) * 0.33, -1.0, 1.0), f = caso_.uniforme(0, 2 * PI), r = std::sqrt(1 - cz * cz);
            m = 0.0015 - 0.006 * std::log(std::max(1e-4, caso_.uniforme())), cal = std::cbrt(m / 7800 * 1.9), lib = 340 * std::cbrt(m) / rada;
            v = c.v + (u * cz + (l * std::cos(f) + s * std::sin(f)) * r) * caso_.uniforme(450, 800), k.tipo = Munizione::scheggia;
        }
        // passa vicino? (rette, con la velocità relativa)
        const V3 vr = v - b->vel;
        const double sr = norma(vr);
        const V3 dr = vr * (1 / sr);
        const double lungo = punto(b->pos - c.p, dr);
        if (lungo < 0 || lungo > 400 || norma(c.p + dr * lungo - b->pos) > b->raggio()) continue;
        const double resta = std::exp(-lungo / lib);
        k.v = b->vel + vr * resta, k.massa = m, k.calibro = cal;
        const double prima = std::min(lungo, b->raggio() + 1);
        k.p = c.p + dr * (lungo - prima);
        if (norma(vr) * resta < 60) continue;
        segno += b->colpisci(k, prima + b->raggio() + 1, a).parti > 0;
    }
    return segno;
}

}  // namespace kots
