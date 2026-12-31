// Contatto col suolo: ruote e pattino molleggiati, ogni altro pezzo che tocca si schiaccia. Nessun caso speciale per gli atterraggi di fortuna.

#include "nucleo/velivolo.hpp"

namespace kots {

// Un serbatoio schiacciato si apre tutto. La benzina prende se trova il motore caldo, o la scintilla dei magneti ancora attaccati: subito, o dopo qualche secondo.
// Quattordici schianti provocati con lo scarico rovente fecero cinque incendi [F, NACA TM 628]: poco più di uno su tre
void Velivolo::sfonda_serbatoio(std::size_t k, Ambiente& a) {
    auto& t = serbatoi[k];
    if (t.kg < 0.5 || !parti[static_cast<std::size_t>(t.parte)].attiva) return;
    t.buchi.push_back({0.05, 2.5e-3}), t.aperto = true;
    const bool brucia_gia = ardeva_ || fuoco_massimo() > 0.12;      // a chi arriva in fiamme non serve altro
    double calda = 0;
    for (int n = 0; n < quanti_motori(); ++n) calda = std::max(calda, motore_n(n).calore * (parte_motore(n) >= 0 && parti[static_cast<std::size_t>(parte_motore(n))].attiva ? 1.0 : 0.75));      // il motore strappato via di solito è lì accanto
    const double scintilla = motore.contatto && comandi.contatto ? 1.0 : 0.30;              // [S] togliere il contatto prima dell'urto era la regola, e salvava
    double p = liscio(0.10, 0.35, calda) * scintilla * misto(0.10, 0.36, liscio(10, 38, arrivo_)) * (1 - 0.5 * bagnato);
    if (sfondati_++) p *= 0.3;                           // il secondo serbatoio trova la stessa scintilla, o non la trova
    if (a.cronaca) a.cronaca->scrivi(numero, "il serbatoio si sfonda nell'urto", Evento::Peso::grave);
    if (!brucia_gia && !(a.caso && a.caso->uniforme() < p)) return;
    if (!brucia_gia && a.caso->uniforme() < 0.4) {
        if (covata < 0) covata = a.caso->uniforme(1, 12);
        return;
    }
    // la benzina che l'urto nebulizza brucia tutta insieme, tanta di più quanto più forte è l'urto; il resto cola e brucia a terra [S: un terzo a cento all'ora]
    if (a.cronaca) a.cronaca->scrivi(numero, brucia_gia ? "la benzina rimasta divampa" : "la benzina prende fuoco sul motore caldo", Evento::Peso::grave);
    incendia(t.parte, 1.0);
    if (parti[static_cast<std::size_t>(id.fus)].attiva) incendia(id.fus, 0.7);
    divampa(k, t.kg * misto(0.08, 0.40, liscio(8, 45, arrivo_)), a);
}

void Velivolo::cede(int i, double k, double spesso, Ambiente& a) {
    auto& p = parti[static_cast<std::size_t>(i)];
    p.corsa_schiacciata += k;
    const double prima = p.sano;
    p.sano = std::max(0.0, p.sano - k / spesso), p.tela = std::max(0.0, p.tela - 0.6 * k / spesso);
    if (prima > 0.4 && p.sano <= 0.4)
        for (std::size_t t = 0; t < serbatoi.size(); ++t)
            if (serbatoi[t].parte == i || (i == id.fus && !sciolto(parti[static_cast<std::size_t>(serbatoi[t].parte)]))) sfonda_serbatoio(t, a);
    if (prima > 0.5 && p.sano <= 0.5 && a.cronaca) a.cronaca->scrivi(numero, "si schiaccia: " + p.nome, Evento::Peso::danno);
}

void Velivolo::contatto(double dt, Ambiente& a) {
    const bool volava = !a_terra;
    a_terra = false;
    if (pos.z - raggio_ > a.suolo->in(pos.x, pos.y).quota + 0.5) { mare.scafo = false, mare.plana = mare.velo = mare.colpo = 0; return; }
    const double km = std::min(1.5e5, 1.2e4 * massa_), cm = 0.45 * std::sqrt(km * massa_) * std::min(1.0, 5.0 / tocchi_);   // tanti pezzi insieme frenano insieme: divisi, o il passo li rimanda indietro
    bool striscia_ = false;
    int tocchi = 0;
    double sepolto = 0, fondo = 0;
    std::size_t quale_ruota = 0;
    const bool mare_ = scheda_->idro() && !rottame && a.suolo->in(pos.x, pos.y).tipo == Terreno::acqua;
    if (!mare_) mare.scafo = false, mare.plana = mare.velo = 0;
    else if (galleggia(dt, a, a.suolo->in(pos.x, pos.y).quota)) {
        if (volava) arrivo_ = norma(vel), ardeva_ = fuoco_massimo() > 0.12;
        a_terra = true, toccato = Terreno::acqua, dove_terra = pos;
    }
    const bool barca = mare_ && !mare.spezzato;      // lo scafo e i galleggianti hanno già fatto i conti con l'acqua
    for (std::size_t i = 0; i < parti.size(); ++i) {
        auto& p = parti[i];
        const std::size_t w_ = p.tipo == Tipo::ruota ? std::min<std::size_t>(quale_ruota++, ancora_.size() - 1) : 0;
        const bool sbalzato = p.tipo == Tipo::corpo && !parti[static_cast<std::size_t>(id.abitacolo)].attiva;
        if (!p.attiva || (p.interna && p.tipo != Tipo::motore && !sciolto(p) && !sbalzato)) continue;
        if (barca && (p.tipo == Tipo::fusoliera || p.tipo == Tipo::galleggiante)) continue;
        const bool ruota = p.tipo == Tipo::ruota && p.sano > 0.25;
        const V3 c = in_mondo(p.cg);
        const PuntoSuolo s = a.suolo->in(c.x, c.y);
        if (c.z - norma(p.semi) > s.quota) continue;
        // punto più basso della scatola
        const V3 g = q.inversa(s.normale);
        const auto segno = [](double x) { return x > 0.02 ? -1.0 : x < -0.02 ? 1.0 : 0.0; };
        V3 r;
        if (ruota) {
            V3 giu = g - p.ay * punto(g, p.ay);
            r = p.cg - unita(giu) * p.semi.x;
        } else r = p.cg + p.ax * (p.semi.x * segno(punto(g, p.ax))) + p.ay * (p.semi.y * segno(punto(g, p.ay))) + p.az * (p.semi.z * segno(punto(g, p.az)));
        const int di = p.gruppo;
        if (p.tipo == Tipo::pala && mozzo_n(di) >= 0 && parti[static_cast<std::size_t>(mozzo_n(di))].attiva) {   // la pala gira: ferma sta dove sta, in moto spazza il disco
            const double f = fase_n(di) + (static_cast<int>(i) == pale_n(di)[1] ? PI : 0.0), R = motore_n(di).raggio_elica;
            const V3 mz = parti[static_cast<std::size_t>(mozzo_n(di))].cg, basso = unita(V3{0, -g.y, -g.z});
            r = mz + (motore_n(di).giri > 8 ? basso : V3{0, -std::sin(f), std::cos(f)}) * R;   // destrorsa: dall'alto va verso destra
        }
        const V3 m = in_mondo(r);
        const Attrito at = attrito(s.tipo, a.meteo ? a.meteo->molle(s.tipo) : 0.0);
        double d = (s.quota - m.z) * s.normale.z;
        if (d <= 0) {
            p.solco = 0;
            continue;
        }
        if (volava && !tocchi && !rottame && !mare.scafo) arrivo_ = norma(vel), ardeva_ = fuoco_massimo() > 0.12;
        a_terra = true, ++tocchi, toccato = s.tipo, fondo = std::max(fondo, d);
        // la terra cede e resta ceduta: oltre pochi centimetri non è una molla
        auto affonda = [&](double elastico) { p.solco = std::max(p.solco, d - elastico), d -= p.solco, sepolto = std::max(sepolto, p.solco); };
        const V3 v = velocita_punto(r);
        const double vn = punto(v, s.normale);
        const V3 vt = v - s.normale * vn;
        double N = 0;
        V3 forza;
        if (ruota) {
            const auto& k = scheda_->carrello;
            const double mia = massa_ * p.porta, rig = 0.5 * mia * std::pow(k.discesa_rottura / (k.corsa + 0.05), 2);     // la parte di aereo che tocca a questa ruota
            const double r1 = std::min(rig, 6.0e3 * mia);
            affonda(k.corsa + 0.08 + std::min(0.20, 8 * std::sqrt(mia / 4e5)));
            N = std::max(0.0, r1 * d - 0.16 * std::sqrt(r1 * mia) * vn * (vn > 0 ? 1.8 : 1.0));
            if (d > k.corsa + 0.08) N += (d - k.corsa - 0.08) * 4e5;
            const V3 av = q.ruota(p.ax), piano = unita(av - s.normale * punto(av, s.normale)), lat = vett(s.normale, piano);
            const double va_ = punto(vt, piano), vl = punto(vt, lat);
            forza = s.normale * N - piano * ((at.rotola + (sciolto(p) ? 0.12 : 0.0)) * N * va_ / std::max(0.4, std::abs(va_))) - lat * (at.traverso * N * vl / std::max({0.8, std::abs(vl), 0.16 * std::abs(va_)}));   // la gomma cede: tutta la presa solo oltre nove gradi di scarroccio
            if (tacchi) {   // il cuneo tiene finché la spinta non lo scavalca
                if (!ancorata_[w_]) ancora_[w_] = m, ancorata_[w_] = true;
                forza += piano * (at.rotola * N * va_ / std::max(0.4, std::abs(va_)));
                forza -= piano * std::clamp(4.0e4 * punto(m - ancora_[w_], piano) + 2.5e3 * va_, -0.95 * N, 0.95 * N);
            } else ancorata_[w_] = false;
            if (k.artiglio > 0 && !tacchi && s.tipo != Terreno::acqua && comandi.manetta < 0.12 && comandi.beccheggio > 0.35 && pilota.vivo)      // la leva dell'artiglio: la tira il pilota, a motore giù e barra alla pancia, quando la coda è già a terra
                if (V3 su = q.ruota({1, 0, 0}); scheda_->voisin() ? p.porta > 0.4 && va_ > 0 : punto(su, s.normale) > 0.06) forza -= piano * (k.artiglio * N * va_ / std::max(1.0, std::abs(va_)));
            // affondare: un solco ferma la ruota e fa cappottare
            forza -= piano * (at.affonda * 1.2 * N * liscio(1, 12, std::abs(va_)) * (va_ > 0 ? 1 : -1));
        } else if (p.tipo == Tipo::pattino && !sciolto(p)) {   // frassino e gomma: cede, scava, tiene dritta la coda
            affonda(0.40);
            const double grosso = std::max(1.0, massa_ / 1500);
            N = std::max(0.0, (3.0e4 * d - 900 * vn) * grosso);
            const V3 av = q.ruota(p.ax), piano = unita(av - s.normale * punto(av, s.normale)), lat = vett(s.normale, piano);
            const double va_ = punto(vt, piano), vl = punto(vt, lat);
            forza = s.normale * N - piano * (0.45 * N * va_ / std::max(0.4, std::abs(va_))) - lat * (0.95 * N * vl / std::max(0.4, std::abs(vl)));
        } else if (barca && !sciolto(p) && norma(p.semi) > 0) {      // un'ala che pesca: piano si appoggia, in corsa si pianta e gira l'aereo, o si strappa
            const bool verticale = p.tipo == Tipo::timone || p.tipo == Tipo::deriva;      // un timone tocca col filo di sotto, non con tutta l'altezza
            const double fondo_ = std::min(d, 0.25), lungo = verticale ? 2 * p.semi.y + 0.4 * p.semi.x : 2 * (p.semi.y + p.semi.z), vv = norma(vt);
            N = std::max(0.0, 1000 * G0 * 0.10 * lungo * fondo_ - 120 * lungo * vn);
            forza = s.normale * N - vt * (0.5 * 1000 * 0.35 * lungo * fondo_ * vv + 20 * lungo);
        } else {
            d -= p.corsa_schiacciata;
            if (d <= 0) continue;
            striscia_ = true;
            affonda(0.07);
            // si schiaccia finché c'è spessore, poi è un ceppo: da lì l'urto passa intero
            const double lungo = std::abs(punto(g, p.ax)) * p.semi.x + std::abs(punto(g, p.ay)) * p.semi.y + std::abs(punto(g, p.az)) * p.semi.z;
            const double spesso = 0.9 * lungo + 0.03, soglia = p.schiaccia * misto(0.35, 1.0, p.sano);
            N = std::max(0.0, km * d - cm * vn);
            N += massa_ * 2500 * p.solco * liscio(0, 1, -vn);          // più è fonda, più la terra è dura: frena chi entra, non spinge chi esce
            if (vn > 0) N *= misto(1.0, 0.12, liscio(0.1, 1.5, vn));   // legno rotto e terra smossa non restituiscono quasi niente
            if (N > soglia && p.corsa_schiacciata < spesso) {
                N = soglia;
                cede(static_cast<int>(i), std::max(0.0, -vn) * dt, spesso, a);
            }
            const double vv = norma(vt);
            forza = s.normale * N - vt * (at.striscia * (p.sano < 0.5 || sciolto(p) ? 1.9 : 1.0) * N / std::max(0.4, vv));      // il legno spezzato si infilza nell'erba [S]
            // Chi è entrato nella terra la deve spostare: larghezza per profondità per quanto resiste, e la zolla va anche messa in moto. È questo che pianta il motore e fa salire la coda [C; terreno sodo S]
            if (const double sotto = p.solco + d; sotto > 0.03 && vv > 0.3) {
                const V3 lat = q.inversa(vett(s.normale, vt * (1 / vv)));
                const double largo = 2 * (std::abs(punto(lat, p.ax)) * p.semi.x + std::abs(punto(lat, p.ay)) * p.semi.y + std::abs(punto(lat, p.az)) * p.semi.z), sodo = s.tipo == Terreno::acqua ? 0.0 : s.tipo == Terreno::ghiaia ? 2.0e5 : s.tipo == Terreno::arato || s.tipo == Terreno::trincee ? 0.9e5 : 1.4e5;
                const double ara = largo * std::min(0.5, sotto - 0.03) * (sodo + 0.5 * (s.tipo == Terreno::acqua ? 1000 : 1700) * vv * vv);
                applica(static_cast<int>(i), q.inversa(vt * (-std::min({ara, 1.1 * p.schiaccia, 0.03 * massa_ * vv / dt / std::max(1, tocchi_ / 2)}) / vv)), r + (p.cg - r) * 0.75);      // di più non può: il pezzo si schiaccia. La terra spinge su tutta la parte sepolta, non sulla punta: se no il motore parte a trottola
            }
            if (vv > 3 && p.tela > 0) p.tela = std::max(0.0, p.tela - dt * 0.05 * vv * N / 5e3);
            if ((p.tipo == Tipo::pala || p.tipo == Tipo::mozzo) && motore_n(di).giri > 8) {   // l'elica che tocca si spezza, e strappa il motore
                p.sano = 0;
                motore_n(di).giri *= 0.82;
            }
        }
        const double giu = N * std::max(0.0, -vn) * dt;
        lavoro_terra += giu - std::min(0.0, punto(forza - s.normale * punto(forza, s.normale), vt)) * dt * (ruota ? 0.3 : 1.0), dove_terra = m;
        if (vn < -11) scavo += giu;
        applica(static_cast<int>(i), q.inversa(forza), r);
    }
    tocchi_ = std::max(1, tocchi);
    if (striscia_ && sepolto > 0.03) w *= 1 - std::min(0.5, dt * 45 * liscio(0.03, 0.25, sepolto));   // chi è piantato nella terra non fa la trottola
    if (striscia_ && attivi_ < 12) w *= 1 - std::min(0.5, 22 * dt);      // un troncone sfondato ha spuntoni da ogni parte: si impunta, non rotola come una botte
    // i pezzi leggeri non restano sepolti: la terra che salta li riporta a galla; il motore resta mezzo dentro
    // e un'ala di tela schiacciata si affloscia sull'erba, non ci sparisce dentro
    const bool leggero = rottame && massa_ <= 100;
    const double resta = leggero ? 0.03 : 0.45;
    if (leggero) sepolto = fondo;
    if (sepolto > resta && norma(vel) < 9) {
        const double su = std::min(2.2 * dt, sepolto - resta);
        pos.z += su;
        for (auto& p : parti) {
            const double dal_solco = std::min(su, p.solco);
            p.solco -= dal_solco;
            if (leggero) p.corsa_schiacciata = std::max(0.0, p.corsa_schiacciata - (su - dal_solco));
        }
    }
    // quiete: chi non si muove più smette di costare
    const double lento = rottame ? 0.5 : sull_acqua() ? 0.40 : 0.15;
    if (a_terra && rottame && norma(vel) < 2.5) w *= 1 - std::min(0.5, 4.0 * dt), vel *= 1 - std::min(0.5, 1.5 * dt);   // erba, terra smossa, tela che si affloscia
    const bool imbarca = barca && !mare.affonda && (entra_ > 0 || mare.dentro > 0.1);      // finché l'acqua entra o la pompa lavora, lo scafo non sta quieto
    const bool quieto = a_terra && !imbarca && !(barca && vento_sul_mare > 1.0) && norma(vel) < lento && norma(w) < lento * 1.5 && sepolto <= resta + 0.02;
    if (quieto) asciutto_ += dt;
    else asciutto_ = a_terra || rottame ? std::max(0.0, asciutto_ - 2 * dt) : 0.0;        // chi vola ricomincia da capo: l'attesa sul prato, prima del decollo, non vale per l'atterraggio
    if (quieto && asciutto_ > (rottame ? 0.4 : 1.0) && (rottame || !gira_qualcosa(1))) fermo = true, vel = {}, w = {};
    if (striscia_ && !barca && a.suolo->in(pos.x, pos.y).tipo == Terreno::acqua) per_ogni_motore([&] { motore.contatto = false; });
}

}  // namespace kots
