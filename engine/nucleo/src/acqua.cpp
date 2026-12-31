// Lo scafo di un idrovolante sull'acqua. Tre cose lo reggono, e si passano il peso: il galleggiamento da fermo, la carena che plana quando corre, le ali quando parte.
// Il galleggiamento si conta a colonnine, tre per ogni fetta di scafo. La planata è quella di una lastra corta e larga: portanza = ρ π/2 c² U Vn, con c la mezza larghezza bagnata al redan
// e Vn la velocità con cui la chiglia preme l'acqua [C; con lo scafo lungo quanto largo torna con la formula di Savitsky, 1964]. Numeri e confronti nel dossier 63.

#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
constexpr double RHO = 1000.0;
constexpr int FETTE = 22;
constexpr std::size_t S(int i) { return static_cast<std::size_t>(i); }
double chiglia(const std::vector<Sezione>& s, double x, double& w, double& su) {
    for (std::size_t i = 1; i < s.size(); ++i)
        if (x <= s[i - 1].x && x >= s[i].x) {
            const double k = (s[i - 1].x - x) / std::max(1e-6, s[i - 1].x - s[i].x);
            return w = misto(s[i - 1].w, s[i].w, k), su = misto(s[i - 1].su, s[i].su, k), misto(s[i - 1].giu, s[i].giu, k);
        }
    return w = su = 0, 0;
}
}  // namespace

// Tre onde corte che si incrociano. In laguna, col vento di un buon giorno, dieci centimetri [S]
double Velivolo::onda(double x, double y) const {
    const double h = std::min(0.10, 0.009 * vento_sul_mare);
    if (h < 0.003) return 0;
    return h * (0.5 * std::sin(0.90 * x + 0.35 * y - 2.9 * tempo) + 0.3 * std::sin(-0.55 * x + 1.20 * y - 3.4 * tempo + 1.3) + 0.2 * std::sin(1.9 * x - 1.1 * y - 4.6 * tempo + 0.4));
}

bool Velivolo::galleggia(double dt, Ambiente& a, double pelo) {
    const auto& c = scheda_->scafo;
    const auto& sez = scheda_->fusoliera.sezioni;
    auto viva = [&](int i) { return i >= 0 && parti[S(i)].attiva; };
    mare.scafo = false, mare.plana = 0, mare.pesca = 0, mare.velo = 0, mare.ala = {}, mare.pelo = pelo;
    if (!viva(id.fus) || mare.spezzato) return false;
    vento_sul_mare = norma(V3{a.vento.x, a.vento.y, 0}) + (a.meteo ? norma(a.meteo->vento_a(5)) : 0.0);
    const double prua = sez.front().x, coda_ = sez.back().x, lunga = prua - coda_, dl = lunga / FETTE, peso = massa_ * G0;
    const V3 su_ = q.inversa({0, 0, 1});
    const V3 avanti = q.ruota({1, 0, 0});
    const double U = vel.x * avanti.x + vel.y * avanti.y, corre = std::max(0.0, U), largo = 2 * scheda_->fusoliera.semilarghezza, Cv = corre / std::sqrt(G0 * largo);      // il numero di Froude dello scafo
    const int abit = id.abitacolo, dietro = abit >= 0 ? trova("fusoliera posteriore") : -1, fine = dietro >= 0 ? trova("trave di coda") : -1;
    auto pezzo = [&](double x) { const auto& f = scheda_->fusoliera; const int p = x > f.x_abitacolo ? id.fus : x > f.x_posteriore ? abit : x > f.x_coda ? dietro : fine; return viva(p) ? p : -1; };
    // dietro il redan l'acqua resta scavata, e si richiude tanto più lontano quanto più si corre
    const V3 redan{c.x_redan + 0.001, 0, [&] { double l_, s_; return chiglia(sez, c.x_redan + 0.001, l_, s_); }()};
    const V3 rm = in_mondo(redan);
    const double scava = std::max(0.0, pelo - rm.z) * liscio(1.2, 3.0, Cv) + 0.02 * liscio(1.2, 3.0, Cv), lontano_ = 1.1 * largo * std::max(1.0, Cv);
    double spinta_ = 0, bagnata = 0, lw[2]{}, cw[2]{}, xn[2]{redan.x, 0}, urto = 0;
    int fette[2]{};
    double piega[2]{}, tutta[2]{};      // da che parte la carena è più immersa: di lì la planata spinge di più, e raddrizza
    for (int i = 0; i < FETTE; ++i) {
        const double x = prua - (i + 0.5) * dl;
        const int p = pezzo(x);
        if (p < 0) continue;
        double lar = 0, su = 0;
        const double giu = chiglia(sez, x, lar, su);
        const bool poppa = x < c.x_redan;
        double sommersa = 0, dove = 0;
        for (int k = -1; k <= 1; ++k) {
            const double y = k * lar * 0.70;
            const V3 r{x, y, giu + 0.10 * std::abs(y)};                       // un poco di V sotto
            const V3 m = in_mondo(r);
            double livello = pelo + onda(m.x, m.y);
            if (poppa && scava > 0)
                if (const double s_ = (c.x_redan - x) / lontano_; s_ < 1) livello -= scava * (1 - s_) * (1 - s_);
            const double d = std::min(livello - m.z, (su - giu) * std::max(0.2, su_.z));
            if (d <= 0) continue;
            const double area = dl * lar * 0.64, vz = velocita_punto(r).z;
            const double F = std::max(0.0, RHO * G0 * area * d - 420 * area * vz);      // l'onda che si porta via il moto [S]
            applica(p, su_ * F, r), spinta_ += F, sommersa += d / 3, dove = std::max(dove, d), piega[poppa ? 1 : 0] += d * y, tutta[poppa ? 1 : 0] += d;
        }
        if (sommersa <= 0) continue;
        const std::size_t K = poppa ? 1 : 0;
        lw[K] += dl, cw[K] += lar, ++fette[K];
        if (poppa) xn[1] = std::min(xn[1] == 0 ? 0.0 : xn[1], x);
        // di traverso lo scafo è una lama: poco pescaggio, molta strada
        const V3 r{x, 0, giu + 0.5 * dove};
        const V3 v = q.inversa(velocita_punto(r));
        const double fianco = -RHO * dl * sommersa * v.y * (0.55 * std::abs(v.y) + 0.10 * corre);
        const double pelle = dl * (2 * lar + 2 * sommersa);
        const double attrito_ = -0.5 * RHO * 0.0026 * pelle * v.x * std::abs(v.x) * (poppa && Cv > 2 ? 0.6 : 1.0) - 1.5 * pelle * v.x;
        applica(p, {attrito_, std::clamp(fianco, -0.8 * peso, 0.8 * peso), 0}, r), bagnata += pelle;
    }
    mare.pesca = std::max(0.0, pelo + onda(rm.x, rm.y) - rm.z);
    // appena tocca, la lunghezza bagnata la dice l'angolo della chiglia, non il numero delle fette: se no la spinta salirebbe a gradini
    if (const double sale = std::asin(std::clamp(avanti.z, -1.0, 1.0)) + c.carena; mare.pesca > 0 && sale > 0.02) {
        lw[0] = std::min(mare.pesca / std::tan(sale), lw[0] + dl);
        if (!fette[0]) fette[0] = 1, cw[0] = 0.5 * largo;
    }
    if (bagnata > 0 || fette[0]) {
        mare.scafo = true, bagnata += 1e-6;
        // la carena che plana: davanti al redan, e dietro se la coda tocca
        for (std::size_t K = 0; K < 2; ++K) {
            if (!fette[K] || corre < 1.0) continue;
            const double meta = cw[K] / fette[K] * (K ? 0.7 : 1.0), pend = K ? -std::atan2((sez.back().giu - redan.z - c.redan), lunga) * 1.3 : c.carena;      // la chiglia dietro sale verso poppa, quella davanti verso prua
            const V3 n = unita(V3{-std::sin(pend), 0, std::cos(pend)});
            const double cp = K ? xn[1] + 0.35 * std::min(lw[1], 2 * largo) : redan.x + 0.72 * std::min(lw[0], 2.2 * largo);
            double w_, s_;
            const V3 r{std::min(cp, prua - 0.2), 0.9 * piega[K] / std::max(1e-6, tutta[K]), chiglia(sez, std::min(cp, prua - 0.2), w_, s_)};
            const V3 v = q.inversa(velocita_punto(r));
            const double Vn = -punto(v, n);
            if (Vn <= 0) continue;
            const double L = RHO * PI / 2 * 0.80 * meta * meta * std::hypot(corre, 2 * Vn) * Vn * std::min(1.0, std::sqrt(lw[K] / largo));
            const double esce = velocita_punto(r).z, N = std::min(L, 14 * peso) * (1 - 0.65 * liscio(0.05, 0.8, esce));      // uscendo l'acqua si stacca prima: quello che ha dato entrando non lo rende tutto [S]
            const int p = pezzo(r.x);
            if (p < 0) continue;
            applica(p, n * N, r), spinta_ += N, mare.plana += N, urto = std::max(urto, L / peso);
        }
        mare.plana = std::min(1.0, mare.plana / std::max(1.0, spinta_)) * liscio(0.5, 1.5, Cv);
        // la gobba: finché lo scafo non sale sull'onda che si fa, la spinge davanti a sé
        const double gobba = 0.145 * std::min(spinta_, 1.5 * peso) * std::exp(-std::pow((Cv - 2.0) / 0.85, 2)) * (1 - 0.5 * liscio(2.2, 3.4, Cv));
        const V3 al_centro{redan.x + 0.6, 0, redan.z + 0.1};
        if (corre > 0.2 && viva(id.fus)) applica(id.fus, {-gobba * liscio(0, 1.5, corre), 0, 0}, al_centro);
        mare.velo = liscio(0.6, 2.0, Cv) * std::min(1.0, spinta_ / peso);
        // troppo forte, o di punta: la carena si apre
        const double g = urto;
        mare.colpo = std::max(mare.colpo, g);
        const V3 giu_ = velocita_punto(redan);
        if (g > c.regge) {
            auto& f = parti[S(id.fus)];
            const double sfonda = (g - c.regge) / c.regge * dt * 40;
            f.sano = std::max(0.05, f.sano - 0.5 * sfonda), mare.falla = std::min(0.05, mare.falla + 0.004 * sfonda);
            if (a.cronaca && sfonda > 0 && f.sano < 0.9 && f.sano + 0.5 * sfonda >= 0.9) a.cronaca->scrivi(numero, "la carena si apre, lo scafo fa acqua", Evento::Peso::grave);
        }
        const bool di_punta = avanti.z < -0.30 && norma(vel) > 14, di_fianco = std::abs(su_.y) > 0.62 && norma(vel) > 14;
        if (g > 2.6 * c.regge || di_punta || di_fianco || giu_.z < -9 || su_.z < 0) {
            mare.spezzato = true, mare.scafo = false, arrivo_ = norma(vel);
            if (a.cronaca) a.cronaca->scrivi(numero, "lo scafo si sfascia sull'acqua", Evento::Peso::grave);
            return true;
        }
    }
    // i galleggianti sotto le ali: una scatola che spinge in su, e in corsa plana anche lei
    for (std::size_t k = 0; k < 2; ++k) {
        const int i = id.galleggiante[k];
        if (!viva(i)) continue;
        const auto& p = parti[S(i)];
        for (int e : {1, -1}) {
            const V3 r = p.cg + V3{e * 0.30 * c.lungo, 0, -c.alto / 2};
            const V3 m = in_mondo(r), v = velocita_punto(r);
            const double d = std::min(pelo + onda(m.x, m.y) - m.z, c.alto);
            if (d <= 0) continue;
            const double area = 0.5 * c.lungo * c.largo * 0.85 * p.sano, giu_v = std::max(0.0, -v.z + 0.07 * std::max(0.0, U));
            const double F = std::max(0.0, RHO * G0 * area * d - 420 * area * v.z) + RHO * PI / 2 * 0.25 * c.largo * c.largo * corre * giu_v * std::min(1.0, d / 0.08) * 0.5;
            const V3 vc = q.inversa(v);
            applica(i, su_ * std::min(F, 9000.0) + V3{-0.5 * RHO * 0.10 * c.largo * d * vc.x * std::abs(vc.x), -0.5 * RHO * 0.5 * c.lungo * d * vc.y * std::abs(vc.y), 0} * p.sano, r);
            mare.ala[k] = std::max(mare.ala[k], d), bagnata += 0.1;
        }
    }
    // --- l'acqua che entra: dai fori sotto il pelo, e dalle commessure aperte; con chi sta a bordo a pompare quando si è fermi
    if (tempo >= prossime_falle_) {
        prossime_falle_ = tempo + 0.5;
        double q_ = mare.falla > 0 && mare.scafo ? 0.6 * mare.falla * std::sqrt(2 * G0 * std::max(0.05, mare.pesca)) : 0.0;
        if (mare.scafo)
            for (int i : {id.fus, abit, dietro, fine}) {
                if (!viva(i)) continue;
                const auto& p = parti[S(i)];
                for (const auto& f : p.fori) {
                    const V3 m = in_mondo(p.cg + p.ax * (static_cast<double>(f.u) * p.semi.x) + p.ay * (static_cast<double>(f.v) * p.semi.y) + p.az * (static_cast<double>(f.w) * p.semi.z));
                    if (m.z < pelo) q_ += 0.6 * PI * static_cast<double>(f.r) * static_cast<double>(f.r) * static_cast<double>(f.lungo) * std::sqrt(2 * G0 * (pelo - m.z));
                }
            }
        entra_ = q_ * RHO;
        if (!mare.scafo && mare.dentro > 0) entra_ = -std::min(mare.dentro, 0.4 + 60 * std::sqrt(mare.falla));      // in volo scola
        else if (mare.dentro > 0 && comandabile() && norma(vel) < 3) entra_ -= 0.5;                                     // la pompa a mano, trenta litri al minuto [S]
    }
    mare.dentro = std::max(0.0, mare.dentro + entra_ * dt);
    if (mare.dentro > 0.1 && viva(id.fus)) applica(id.fus, su_ * (-G0 * mare.dentro), {redan.x - 0.4, 0, redan.z + 0.15});
    if (!mare.affonda && mare.dentro > 900) {
        mare.affonda = true;
        if (a.cronaca) a.cronaca->scrivi(numero, "lo scafo è pieno d'acqua: affonda", Evento::Peso::grave);
    }
    if (tacchi && mare.scafo && viva(id.fus)) {            // alla gavitella: una cima dal naso
        const V3 naso{prua - 0.15, 0, 0.30}, m = in_mondo(naso);
        if (!ormeggiato_) ormeggio_ = m, ormeggiato_ = true;
        const V3 tira = ormeggio_ - m, v = velocita_punto(naso);
        applica(id.fus, q.inversa(V3{tira.x * 9000 - v.x * 1500, tira.y * 9000 - v.y * 1500, 0} * std::min(1.0, 4500 / std::max(1.0, norma(V3{tira.x, tira.y, 0}) * 9000))), naso);
    } else ormeggiato_ = false;
    return bagnata > 0;
}

}  // namespace kots
