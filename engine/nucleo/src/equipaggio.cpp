#include "nucleo/equipaggio.hpp"

#include <algorithm>

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
const Arma* sua(const Velivolo& v, int posto) {
    for (const auto& m : v.armi)
        if (m.mobile && m.posto == posto) return &m;
    return nullptr;
}
}  // namespace

bool Mitragliere::scorge(const Velivolo& io, V3 p, int posto) {
    const V3 d = p - io.pos, b = io.q.inversa(d) * (1 / std::max(0.1, norma(d)));
    if (io.scheda().gotha()) {
        if (posto == 1) return b.x > -0.20 && b.z > -0.80 && !(b.x < 0.05 && std::abs(b.y) > 0.70 && std::abs(b.z) < 0.30);      // a prua è tutto suo: le eliche stanno dietro, e di fianco finisce solo sulle gondole
        if (b.z < -0.06) return b.x < -0.40 && std::abs(b.y) < 0.42 && b.z > -0.87;      // la galleria: venticinque gradi per parte e sessanta in giù [F]
        if (b.x > 0.10 && b.z < 0.40) return false;                          // davanti ha i serbatoi, i piloti, l'ala alta
        if (std::abs(b.y) > 0.62 && b.z < 0.50 && b.x > -0.45) return false;  // ai due lati girano le eliche: ci sono i ripari di rete [F]
        return !(b.x < -0.40 && b.z < 0.16 && std::abs(b.y) < 0.10);           // la deriva, davanti agli occhi
    }
    if (io.scheda().bimotore()) {
        if (posto == 1) return b.x > -0.20 && b.z > -0.80 && !(b.x < 0.45 && std::abs(b.y) > 0.60 && std::abs(b.z) < 0.25);      // a prua è tutto suo, salvo le eliche ai due lati: c'è una sbarra che gli ferma la canna [F]
        if (b.z < -0.35) return b.x < -0.25 && std::abs(b.y) < 0.60;          // la botola dietro il posto: di lì si vede, e si spara, sotto la coda [F]
        if (b.x > 0.10 && b.z < 0.30) return false;                          // davanti ha i piloti, l'ala, i motori
        return !(b.x < -0.40 && b.z < 0.10 && std::abs(b.y) < 0.28);           // la coda, col suo timone alto
    }
    if (io.scheda().grande()) {
        if (posto == 1) return b.x > -0.30 && b.z > -0.80 && !(b.x < 0.25 && std::abs(b.z) < 0.30);      // a prua si vede tutto quello che sta davanti; dietro ci sono i piloti, le eliche, le ali
        if (b.z < -0.10 && b.x > -0.20) return false;                       // chi sta in piedi dietro spara sopra l'ala di sopra, e quella gli nasconde quello che c'è sotto e davanti
        if (b.x < 0 && b.z < -0.13 && std::abs(b.y) < 0.52) return false;   // il piano di coda, largo sette metri: è l'ombra da cui attaccare un Caproni
        return b.z > -0.55;
    }
    if (io.scheda().voisin()) {       // in piedi dietro a chi pilota: davanti e sopra è tutto suo, dietro ha i radiatori, il motore e l'elica
        return b.x > 0.05 ? b.z > (std::abs(b.y) < 0.35 ? -0.22 : -0.50) : b.x > -0.35 && std::abs(b.y) > 0.75 && b.z > -0.20;
    }
    if (io.scheda().affiancati()) {   // davanti e in alto è suo, ma alla sua sinistra ha chi pilota; dietro ci sono le ali, il radiatore, il motore e l'elica
        if (b.x > 0.15) return b.z > -0.55 && !(b.y > 0.30 && b.x < 0.70 && std::abs(b.z) < 0.30);
        return b.x > -0.45 && b.y < -0.70 && b.z > -0.35 && b.z < 0.30;      // a dritta fin dietro la traversa, fra le due ali
    }
    if (io.scheda().a_prua()) {       // davanti è tutto suo; dietro ha chi pilota, l'ala, il motore e l'elica, e vede solo quello che sta più in alto
        if (b.x > -0.25) return b.z > -0.80;
        const Arma* w = sua(io, posto);
        return w && w->perni.size() > 1 && b.z > 0.12;
    }
    if (b.z < -0.42 && std::abs(b.y) < 0.55) return false;                 // sotto la fusoliera
    if (b.x < -0.4 && b.z < -0.16 && std::abs(b.y) < 0.24) return false;   // coperto dalla coda: è di lì che si attaccano i ricognitori
    if (b.x > 0.35 && std::abs(b.z) < 0.35) return false;                  // davanti c'è il pilota, e l'ala
    return true;
}

// La pallottola parte con la nostra velocità, rallenta, cade; il bersaglio intanto si sposta
V3 Mitragliere::anticipo(const Velivolo& io, V3 bocca, double v0, double k0, V3 p, V3 v) {
    const V3 da = io.in_mondo(bocca);
    const double k = k0 * aria_rada(io.pos.z);
    double t = norma(p - da) / v0;
    for (int i = 0; i < 3; ++i) t = (std::exp(k * norma(p + (v - io.vel) * t - da)) - 1) / (k * v0);
    return p + (v - io.vel) * t + V3{0, 0, 0.5 * G0 * t * t} - da;
}

void Mitragliere::passo(Velivolo& io, Scena& s) {
    const double dt = prima_ < 0 ? PASSO : std::max(1e-4, s.t - prima_);
    prima_ = s.t, spara = false;
    bool& tira = posto == 2 ? io.comandi.fuoco_poppa : io.comandi.fuoco_dietro;
    tira = false;
    const Arma* m = sua(io, posto);
    if (!m || !io.in_se(posto)) {
        bersaglio = -1;
        return;
    }
    const auto& o = io.uomo(posto);
    const Moschetto* fucile = io.imbracciato(posto);
    const double sveglio = o.coscienza * (1 - 0.4 * o.dolore);
    if (s.t >= guarda_) {              // quattro occhiate al secondo: chi è il più pericoloso
        guarda_ = s.t + 0.25;
        int chi = -1;
        double peggio = 0;
        for (std::size_t i = 0; i < s.corpi.size(); ++i) {
            const auto& c = s.corpi[i];
            if (c.rottame || &c == &io || c.fermo || !c.comandabile() || c.a_terra || e_italiana(c.scheda().nazione) == e_italiana(io.scheda().nazione)) continue;
            const V3 r = io.pos - c.pos;
            const double l = norma(r), vista = s.chiaro(c, io.pos.z) * sveglio;
            if (l > std::max(60.0, (700 + 900 * bravura) * vista)) continue;
            if (s.amb.meteo && l > 90 && l > (700 + 900 * bravura) * vista * (1 - 0.94 * s.meteo.abbaglio(c.pos - io.pos))) continue;     // dal sole
            if (!scorge(io, c.pos, posto) && !(static_cast<int>(i) == bersaglio && l < 120)) continue;
            const double punta = punto(c.q.ruota({1, 0, 0}), r * (1 / std::max(1.0, l))), male = (1.3 + punta) / (60 + l) * (static_cast<int>(i) == bersaglio ? 1.3 : 1.0);
            if (male > peggio) peggio = male, chi = static_cast<int>(i);
        }
        if (chi != bersaglio) bersaglio = chi, memoria_.clear(), errore_ = {}, raffica_ = 0, pausa_ = std::max(pausa_, 0.5 - 0.3 * bravura);
        if (chi >= 0) {
            const auto& c = s.corpi[S(chi)];
            const double l = norma(c.pos - io.pos);
            if ((chi != seguito_ && s.t - avviso_ > 6) || (s.t - avviso_ > 25 && l < 400)) {
                const V3 b = io.q.inversa(c.pos - io.pos) * (1 / std::max(1.0, l));
                const int ore = (static_cast<int>(std::lround(std::remainder(std::atan2(-b.y, b.x), 2 * PI) / (PI / 6))) + 12) % 12;
                static const char* const ORE[]{"dodici", "una", "due", "tre", "quattro", "cinque", "sei", "sette", "otto", "nove", "dieci", "undici"};
                dice = std::string(io.nome_uomo(posto)) + ": «Caccia a ore " + ORE[ore] + (b.z > 0.25 ? ", in alto!»" : b.z < -0.18 ? ", sotto!»" : "!»");
                avviso_ = s.t, seguito_ = chi;
            }
        }
    }
    if (io.scheda().a_prua() && posto == 1) {
        if (bersaglio >= 0) alzato_ = s.t;
        io.in_piedi = s.t - alzato_ < 12;
    }
    V3 mira = io.scheda().arma_avanti() && posto == 1 ? V3{1, 0, 0.12} : V3{-1, 0, 0.18};      // a riposo la canna guarda indietro; a prua, avanti
    if (bersaglio >= 0 && bersaglio < static_cast<int>(s.corpi.size())) {
        const auto& c = s.corpi[S(bersaglio)];
        if (memoria_.empty() || s.t - memoria_.back().t > 0.08) {
            memoria_.push_back({s.t, c.pos, c.vel});
            // in piedi nel vento, con l'arma su un anello: sbaglia di più se il bersaglio attraversa, se l'aereo si muove, se gli sparano addosso, e a raffica lunga
            const V3 r = c.pos - io.pos, u = unita(r), w = c.vel - io.vel;
            const double corre = norma(w - u * punto(w, u)) / std::max(30.0, norma(r)), sotto_tiro = c.comandi.fuoco && punto(c.q.ruota({1, 0, 0}), u) < -0.97 ? 1.6 - 0.4 * bravura : 1.0;
            const double sbaglia = ((0.052 - 0.028 * bravura) * sotto_tiro + 0.10 * (1.1 - bravura) * std::min(0.6, corre)) / std::max(0.25, sveglio) * (1 + 0.6 * std::max(0.0, std::abs(io.carico - 1) - 0.3)) * (raffica_ > 0 ? 1.25 : 1.0);
            errore_ = errore_ * 0.94 + V3{s.caso.uniforme(-1, 1), s.caso.uniforme(-1, 1), s.caso.uniforme(-1, 1)} * (sbaglia * 0.5);
        }
        const double ritardo = 0.42 - 0.24 * bravura;
        while (memoria_.size() > 1 && memoria_[1].t < s.t - ritardo) memoria_.pop_front();
        const V3 p = memoria_.front().p + memoria_.front().v * (s.t - memoria_.front().t), v = memoria_.front().v;
        const V3 d = unita(fucile ? anticipo(io, fucile->bocca(), fucile->v0, fucile->k, p, v) : anticipo(io, m->bocca, m->v0, m->k, p, v)) + errore_;
        distanza = norma(p - io.pos), mira = io.q.inversa(unita(d));
        const double fuori = std::acos(std::clamp(punto(unita(mira), fucile ? fucile->asse() : m->asse()), -1.0, 1.0)), tiro = 170 + 130 * (1 - bravura), largo = 3.0 / std::max(25.0, distanza) + 0.018;
        pausa_ -= dt;
        if (fucile) {                  // un colpo per volta, e da vicino: di più non serve
            raffica_ = 0;
            if (fucile->pronto() && distanza < 0.75 * tiro && fuori < 0.8 * largo) spara = true, ++raffiche;
        } else if (raffica_ > 0) {
            raffica_ -= dt, spara = fuori < 2 * largo;
            if (raffica_ <= 0) pausa_ = s.caso.uniforme(0.35, 1.1);
        } else if (distanza < tiro && fuori < largo && pausa_ <= 0) raffica_ = s.caso.uniforme(0.6, 1.5), ++raffiche, spara = true;
        // mai verso gli amici che gli stanno alle spalle
        for (const auto& a : s.corpi)
            if (spara && !a.rottame && &a != &io && e_italiana(a.scheda().nazione) == e_italiana(io.scheda().nazione)) {
                const V3 r = a.pos - io.pos;
                const double l = norma(r);
                if (l < distanza + 150 && l > 1 && std::acos(std::clamp(punto(r * (1 / l), io.q.ruota(fucile ? fucile->asse() : m->asse())), -1.0, 1.0)) < 0.05 + 8 / l) spara = false;
            }
    }
    (posto == 2 ? io.comandi.mira_poppa : io.comandi.mira) = mira, tira = spara;
}

const char* Ricognitore::nome(Fa f) {
    static constexpr const char* N[]{"va", "scappa", "rientra", "spegne", "atterra", "inerte"};
    return N[static_cast<std::size_t>(f)];
}

Comandi Ricognitore::comanda(const Velivolo& io, Scena& s, int minaccia) {
    const double dt = prima_ < 0 ? PASSO : std::max(1e-4, s.t - prima_);
    prima_ = s.t, da += dt;
    auto diventa = [&](Fa f) { if (fa != f) fa = f, da = 0; };
    if (!io.comandabile()) return diventa(Fa::inerte), Comandi{};
    const double terra = s.amb.suolo->in(io.pos.x, io.pos.y).quota, alto = io.pos.z - terra;
    const Assetto a = assetto_di(io.q);
    const bool spento = io.senza_motore();
    double male = 1.1 * (1 - io.pilota.coscienza) + 0.8 * (1 - io.pilota.forza_braccia()) + io.malanno(1, 1.4, 0.5) + (io.fumo_benzina > 0.02 ? 0.5 : 0.0) + (io.osservatore.vivo ? 0.0 : 0.5);
    for (const auto& p : io.parti)
        if (p.tipo == Tipo::ala) male += !p.attiva ? 1.0 : 0.3 * (1 - p.giunto.vivo[0] * p.sano);
    if (io.fuoco_massimo() > 0.12) diventa(Fa::spegne);
    else if (spento || fa == Fa::atterra || (fa != Fa::spegne && ripiego.pensa(io, s, male, nervi, 1 - nervi))) { if (fa != Fa::atterra) diventa(Fa::atterra), vola_.prua = a.prua; }
    else if (fa == Fa::spegne) diventa(Fa::rientra);
    else if (fa == Fa::va && (finito() || male > 0.4 + 0.6 * nervi)) diventa(Fa::rientra);
    Comandi c;
    c.rubinetto = io.comandi.rubinetto, c.pompa = io.comandi.pompa, c.mira = io.comandi.mira, c.gas = io.comandi.gas, c.escluso = io.comandi.escluso;
    auto suoi = [&](Comandi k) { return k.mira = io.comandi.mira, k.fuoco_dietro = io.comandi.fuoco_dietro, k.mira_poppa = io.comandi.mira_poppa, k.fuoco_poppa = io.comandi.fuoco_poppa, k; };   // la canna è affare dell'altro
    if (fa == Fa::spegne) {
        c.benzina = false, c.manetta = 0, c.contatto = false;
        c.rollio = std::clamp((0.42 - a.rollio) * 1.6 - io.w.x * 0.5, -1.0, 1.0), c.imbardata = -1, c.beccheggio = std::clamp((-0.20 - a.beccheggio) * 2.0 + io.w.y * 1.2, -0.6, 0.6);
        if (alto < 110) c = vola_.atterra(io, terra), c.benzina = false;
        return suoi(c);
    }
    if (fa == Fa::atterra) return c = vola_.plana(io, s, base), ripiego.mano(io, alto, 0.35 + 0.6 * nervi, c), suoi(c);
    // chi lo insegue: prima si dà il tiro all'osservatore, poi si pensa a casa
    const bool addosso = minaccia >= 0 && minaccia < static_cast<int>(s.corpi.size()) && norma(s.corpi[S(minaccia)].pos - io.pos) < 480;
    if (addosso && fa == Fa::va && norma(s.corpi[S(minaccia)].pos - io.pos) < 330) diventa(Fa::scappa);
    if (fa == Fa::scappa && !addosso && da > 9) diventa(finito() || nervi < 0.35 ? Fa::rientra : Fa::va);
    const double crociera = 0.80 * io.scheda().storia.vmax_kmh / 3.6;
    vola_.velocita = crociera, vola_.tieni_rollio = false;
    if (fa == Fa::va) {
        const V3 t = tappe[S(tappa)], r = t - io.pos;
        if (std::hypot(r.x, r.y) < 260 && ++tappa >= static_cast<int>(tappe.size()) && ripete) tappa = 0;
        vola_.prua = std::atan2(r.y, r.x), vola_.quota = t.z;
    } else if (fa == Fa::rientra && base && !addosso) return suoi(vola_.rientra(io, *base));
    else {
        const double via = base ? std::atan2(base->campo->y - io.pos.y, base->campo->x - io.pos.x) : casa;
        if (addosso && s.t > cambia_) cambia_ = s.t + s.caso.uniforme(2.2, 4.5), lato_ = -lato_;
        vola_.prua = via + (addosso ? 0.55 * lato_ : 0.0), vola_.quota = std::max(terra + 320.0, io.pos.z - 90), vola_.velocita = 1.02 * io.scheda().storia.vmax_kmh / 3.6;
        // una nube a portata vale più di qualunque virata: ci si butta dentro, e se dall'altra parte ce n'è un'altra si passa di nube in nube
        if (s.amb.meteo && addosso && s.t > cerca_) {
            const bool prima = coperto_;
            cerca_ = s.t + 4, coperto_ = s.meteo.rifugio(io.pos, io.vel, 1400, nube_) && nube_.z > terra + 250;
            if (coperto_ && !prima) ++nelle_nubi;
        }
        if (coperto_ && (!addosso || norma(nube_ - io.pos) < 120)) coperto_ = false;
        if (coperto_) vola_.prua = std::atan2(nube_.y - io.pos.y, nube_.x - io.pos.x), vola_.quota = nube_.z;
    }
    c = vola_.comanda(io);
    if (std::abs(a.rollio) > 0.85) c.rollio = std::clamp(-a.rollio * 1.6 - io.w.x * 0.5, -1.0, 1.0);
    c.beccheggio -= std::max(0.0, io.alfa - 0.17) * 6;
    return suoi(c);
}

}  // namespace kots
