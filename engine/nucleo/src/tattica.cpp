// La pattuglia che pensa: chi attacca, chi resta in quota a coprire, chi fa da esca, chi va a togliere un nemico dalla coda di un compagno, chi prende il comando
// quando il capo cade. Le regole sono quelle dell'istruzione di Piccio del giugno 1918 [F]; quanto spesso si rispettano dipende da chi le deve rispettare [S].
// Niente radio: un ordine arriva solo a chi vede il segno (docs/ricerca/50_piloti.md).

#include <algorithm>
#include <cmath>

#include "nucleo/sortita.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr double SI_VEDE = 850;
bool nemici(const Velivolo& a, const Velivolo& b) { return e_italiana(a.scheda().nazione) != e_italiana(b.scheda().nazione); }
bool punta(const Velivolo& a, const Velivolo& b, double quanto) { return punto(a.q.ruota({1, 0, 0}), unita(b.pos - a.pos)) > quanto; }
}  // namespace

const char* nome_di(Gesto g) {
    static constexpr const char* N[]{"", "dondola le ali", "alza il braccio", "indica", "batte il pugno in avanti", "saluta con la mano", "pollice in giù verso il motore", "indica in alto", "alza le mani"};
    return N[static_cast<std::size_t>(g)];
}

// La pistola Very: una stella colorata, che si vede da molto più lontano di un braccio. La vedono anche gli altri
void Scena::spara_stella(const Velivolo& v, int colore) {
    Stella s;
    s.p = v.in_mondo({v.scheda().fusoliera.x_abitacolo, 0.5, 0.9}), s.v = v.vel + v.q.ruota({0, 12, 42}), s.colore = colore, s.chi = v.numero;
    s.coda.fill(s.p);
    stelle.push_back(s);
}
void Scena::volano_le_stelle() {
    for (auto& s : stelle) {
        const V3 w = amb.meteo ? meteo.vento_a(std::max(2.0, alto(s.p))) : V3{}, r = s.v - w;
        s.v += (r * (-0.016 * norma(r)) + V3{0, 0, -G0}) * PASSO, s.p += s.v * PASSO, s.eta += PASSO;
        if (s.eta > (s.punti + 1) * 0.28 && s.punti < static_cast<int>(s.coda.size())) s.coda[static_cast<std::size_t>(s.punti++)] = s.p;
        for (int i = 0; i < s.punti; ++i) s.coda[static_cast<std::size_t>(i)] += w * PASSO;
    }
    std::erase_if(stelle, [&](const Stella& s) { return s.eta > Stella::DURA + 5 || s.p.z < amb.suolo->in(s.p.x, s.p.y).quota; });
}

void Sortita::accenna(Scena& z, int corpo, Gesto g, double dura, V3 dove) {
    auto& v = z.corpi[S(corpo)];
    if (!v.comandabile() || v.pilota.forza_braccia() < 0.3 || v.cenno.in_corso(v.tempo)) return;
    v.cenno = {g, v.tempo, dura, dove};
}

// Il dondolio passa dalla barra: le ali si muovono perché si muovono gli alettoni
void Sortita::dondola(Scena& z) const {
    for (int i = -1; i < static_cast<int>(chi_.size()); ++i) {
        auto& v = z.corpi[S(i < 0 ? 0 : chi_[S(i)].corpo)];
        if (v.cenno.che != Gesto::ali || !v.cenno.in_corso(v.tempo) || v.a_terra || !v.comandabile() || z.alto(v.pos) < 60) continue;
        if (i >= 0 && chi_[S(i)].a.impegnato()) continue;
        const double t = v.tempo - v.cenno.da;
        v.comandi.rollio = std::clamp(v.comandi.rollio * 0.4 + 0.75 * std::sin(2 * PI * 0.75 * t), -1.0, 1.0);
    }
}

bool Sortita::vivo(const Scena& z, const Volante& k) const {
    const auto& v = z.corpi[S(k.corpo)];
    return !k.contato && !k.in_salvo && !v.lontano && !v.a_terra && v.comandabile();
}

void Sortita::pensa_squadre(Scena& z) {
    if (z.t < pensa_) return;
    pensa_ = z.t + 1.0;
    // i nastri di chi comanda: il nostro, o quello della nostra pattuglia
    if (ordine.pattuglia.posto == Pattuglia::Posto::capo) z.corpi[0].nastri = true;
    for (const auto& k : chi_) if (k.guida) z.corpi[S(k.corpo)].nastri = true;
    std::vector<int> nemici_;
    // --- chi ha perso il capo: il primo dopo di lui prende il suo posto, con la sua rotta
    for (auto& c : chi_) {
        if (c.finito_capo || vivo(z, c)) continue;
        c.finito_capo = true;
        Volante* vice = nullptr;
        for (auto& k : chi_) if (k.capo == c.corpo && k.posto == 0 && vivo(z, k) && (!vice || k.a.bravura > vice->a.bravura)) vice = &k;
        if (!vice) continue;
        vice->capo = -1, vice->ruolo = c.ruolo, vice->che = c.che, vice->via = c.via, vice->passo = c.passo, vice->meta = c.meta, vice->parte = Parte::libero;
        if (vice->ruolo == Ruolo_::ricognitore) vice->ruolo = Ruolo_::pattuglia;
        for (auto& k : chi_) if (k.capo == c.corpo && &k != vice) k.capo = vice->corpo;
        accenna(z, vice->corpo, Gesto::ali, 3.0);
        ++tattica_.successioni;
    }
    // --- quanto manca alle proprie linee; e chi ha perso un compagno se ne ricorda
    for (auto& k : chi_) {
        const auto& io = z.corpi[S(k.corpo)];
        if (io.lontano) continue;
        k.a.ripiego.casa_m = k.r.ripiego.casa_m = -z.linea.dal(io.pos.x, io.pos.y) * (e_italiana(io.scheda().nazione) ? 1 : -1);
        if (k.a.ripiego.alza && !k.arreso) {
            k.arreso = true, accenna(z, k.corpo, Gesto::resa, 12.0), ++tattica_.rese;
            if (!k.nostro && norma(io.pos - z.corpi[0].pos) < 350) traduci("alza le mani: si arrende");
        }
        if ((k.a.ripiego.scelto || k.r.ripiego.scelto) && !k.ripiegato) k.ripiegato = true, ++tattica_.ripieghi;
        if (k.pianto || (!io.rottame && z.pilota_di(io.numero).vivo && !(io.a_terra && io.pezzi_attivi() < 40))) continue;
        k.pianto = true;
        for (auto& q : chi_) if (q.corpo != k.corpo && q.nostro == k.nostro && !z.corpi[S(q.corpo)].lontano && norma(z.corpi[S(q.corpo)].pos - io.pos) < 2500) q.a.rancore += (0.20 + 0.35 * q.a.cuore()) * (k.arreso ? 1.7 : 1.0);
    }
    for (auto& k : chi_) {
        if (!vivo(z, k)) continue;
        auto& io = z.corpi[S(k.corpo)];
        const bool rinuncia = k.a.fa >= Avversario::Fa::rientra && k.a.fa <= Avversario::Fa::inerte;
        // --- gli amici attorno: da chi si può scappare, e chi ha bisogno
        k.a.ha_amici = false;
        double vicino = 2800;
        int chi_soffre = -1, da_chi = -1;
        double peggio = 1700;
        auto guarda = [&](int corpo) {
            const auto& c = z.corpi[S(corpo)];
            if (corpo == k.corpo || c.lontano || c.a_terra || !c.comandabile() || nemici(io, c)) return;
            const double d = norma(c.pos - io.pos);
            if (d > 220 && d < vicino && !c.scheda().biposto()) vicino = d, k.a.ha_amici = true, k.a.amici = c.pos + c.vel * 4.0;
            if (d > peggio || d > SI_VEDE * 2) return;
            for (int j = -1; j < static_cast<int>(chi_.size()); ++j) {
                const int e = j < 0 ? 0 : chi_[S(j)].corpo;
                const auto& n = z.corpi[S(e)];
                if (e == corpo || n.lontano || n.a_terra || !n.comandabile() || !nemici(n, c) || norma(n.pos - c.pos) > 330) continue;
                if (punta(n, c, 0.93) && !punta(c, n, 0.2)) peggio = d, chi_soffre = corpo, da_chi = e;
            }
        };
        guarda(0);
        for (const auto& j : chi_) guarda(j.corpo);
        const bool caccia = !io.scheda().biposto() && !io.scheda().grande();
        const bool in_pericolo = k.a.fa == Avversario::Fa::schiva || k.a.impegnato() || k.a.fa == Avversario::Fa::allunga;
        if (caccia && !rinuncia && da_chi >= 0 && da_chi != k.preda && z.t > k.riposa && !in_pericolo && k.a.fa != Avversario::Fa::spara && !k.guida && (k.preda < 0 || norma(z.corpi[S(k.preda)].pos - io.pos) > 260) &&
            z.caso.uniforme() < (0.10 + 0.35 * k.disciplina + 0.30 * k.a.cuore()) * (k.parte == Parte::copre ? 1.6 : 1.0)) {
            k.preda = k.indicata = da_chi, k.visto = z.t, k.fino_a = z.t + 14, k.parte = Parte::soccorre, k.riposa = z.t + 30, k.scelta = z.t + 1;
            ++tattica_.soccorsi;
            if (chi_soffre == 0 && k.nostro) traduci((k.persona >= 0 && fronte ? fronte->persona(k.persona)->cognome() : std::string("un compagno")) + " si butta su chi vi sta in coda");
        } else if (k.parte == Parte::soccorre && (z.t > k.fino_a || da_chi < 0)) k.parte = Parte::libero;
        // --- chi sta in formazione con chi gioca vede qualcuno: lo dice come può
        if (k.posto > 0 && k.nostro && k.preda >= 0 && k.annunciata != k.preda && !rinuncia) {
            const auto& e = z.corpi[S(k.preda)];
            const auto& noi = z.corpi[0];
            const V3 r = e.pos - noi.pos;
            const double d = norma(r);
            if (d > 700 && d < 5500 && norma(io.pos - noi.pos) < SI_VEDE && z.t - detto_ > 12) {
                k.annunciata = k.preda, detto_ = z.t;
                accenna(z, k.corpo, Gesto::indica, 4.0, unita(e.pos - io.pos));
                const double ora = std::remainder(std::atan2(noi.vel.y, noi.vel.x) - std::atan2(r.y, r.x), 2 * PI) * 6 / PI;
                const int h = static_cast<int>(std::lround(ora < 0 ? ora + 12 : ora)) % 12;
                traduci((k.persona >= 0 && fronte ? fronte->persona(k.persona)->cognome() : k.guida ? std::string("il capo") : std::string("un compagno")) + " indica: a ore " + std::to_string(h ? h : 12) + (r.z > 180 ? ", più in alto" : r.z < -180 ? ", più in basso" : ""));
            }
        }
        // --- chi se ne va lo dice, se può
        if (rinuncia && !k.salutato) {
            k.salutato = true;
            if (k.a.fa == Avversario::Fa::rientra) accenna(z, k.corpo, io.motore.resa() < 0.85 || io.motore.usura > 0.25 || io.fumo_benzina > 0.02 ? Gesto::motore : Gesto::braccio, 4.0);
        }
        // --- il capo, e i suoi
        if (rinuncia || (!k.guida && (k.capo >= 0 || k.posto > 0))) continue;
        std::vector<Volante*> suoi;
        for (auto& q : chi_) if (q.capo == k.corpo && q.corpo != k.corpo && vivo(z, q)) suoi.push_back(&q);
        io.nastri = !suoi.empty();
        if (suoi.empty()) continue;
        nemici_.clear();
        for (int j = -1; j < static_cast<int>(chi_.size()); ++j) {
            const int e = j < 0 ? 0 : chi_[S(j)].corpo;
            const auto& n = z.corpi[S(e)];
            if (!n.lontano && !n.a_terra && n.comandabile() && nemici(n, io) && norma(n.pos - io.pos) < 4200) nemici_.push_back(e);
        }
        const double sapere = 0.6 * k.a.bravura + 0.4 * k.a.occhi();
        if (k.preda >= 0 && !k.schierata && norma(z.corpi[S(k.preda)].pos - io.pos) < 3400) {
            k.schierata = true, k.lasciati = z.t;
            // decide il capo, e sceglie chi è più staccato dagli altri [F: Piccio]
            if (nemici_.size() > 1 && z.caso.uniforme() < 0.3 + sapere) {
                double solo = -1;
                for (int e : nemici_) {
                    double d = 4000;
                    for (int g : nemici_) if (g != e) d = std::min(d, norma(z.corpi[S(g)].pos - z.corpi[S(e)].pos));
                    d -= 0.35 * norma(z.corpi[S(e)].pos - io.pos);
                    if (d > solo) solo = d, k.indicata = e;
                }
                if (k.indicata >= 0) k.preda = k.indicata, k.fino_a = z.t + 25, k.visto = z.t;
            }
            // le ali, o la pistola Very se i suoi sono sparsi: quella la vedono tutti, nemici compresi
            double sparsi = 0;
            for (auto* q : suoi) sparsi = std::max(sparsi, norma(z.corpi[S(q->corpo)].pos - io.pos));
            const bool razzo = sparsi > 450 && z.caso.uniforme() < 0.65;
            razzo ? z.spara_stella(io, 0) : accenna(z, k.corpo, Gesto::ali, 2.7);
            ++tattica_.attacchi;
            std::sort(suoi.begin(), suoi.end(), [&](const Volante* a, const Volante* b) { return z.corpi[S(a->corpo)].pos.z > z.corpi[S(b->corpo)].pos.z; });
            const double alto = io.pos.z - z.corpi[S(k.preda)].pos.z;
            const bool trappola = !k.guida && suoi.size() >= 2 && sapere > 0.55 && alto > 250 && z.caso.uniforme() < 0.45 * sapere;
            for (std::size_t n = 0; n < suoi.size(); ++n) {
                auto& q = *suoi[n];
                const double d = norma(z.corpi[S(q.corpo)].pos - io.pos);
                q.parte = Parte::libero;
                if (d > (razzo ? 3 : 1) * SI_VEDE || z.caso.uniforme() > 0.55 + 0.45 * q.disciplina) continue;          // non ha visto: farà di testa sua
                if (trappola && n + 1 == suoi.size()) q.parte = Parte::esca, q.lasciati = z.t, ++tattica_.esche;
                else if (n == 0 && (suoi.size() >= 2 || sapere > 0.5)) q.parte = Parte::copre, ++tattica_.coperture;             // prima del volo si è detto chi resta in quota [F: Piccio]
                else q.preda = q.indicata = k.preda, q.visto = z.t, q.fino_a = z.t + 25;
            }
            k.aspetta_esca = trappola;
        }
        // l'esca ha fatto il suo, o non ha funzionato
        if (k.aspetta_esca) {
            bool morso = z.t - k.lasciati > 45, c_e = false;
            for (auto* q : suoi) if (q->parte == Parte::esca) {
                c_e = true;
                for (int e : nemici_) morso |= norma(z.corpi[S(e)].pos - z.corpi[S(q->corpo)].pos) < 520;
                if (morso) q->parte = Parte::libero;
            }
            if (morso || !c_e) k.aspetta_esca = false, accenna(z, k.corpo, Gesto::pugno, 2.0);
        }
        if (k.schierata && nemici_.empty()) {                                                        // formazione ripresa subito [F: Piccio]
            if (z.t - k.lasciati > 8) {
                k.schierata = k.aspetta_esca = false, ++tattica_.raccolte;
                z.caso.uniforme() < 0.5 ? z.spara_stella(io, 1) : accenna(z, k.corpo, Gesto::ali, 3.2);
                for (auto* q : suoi) q->parte = Parte::libero, q->indicata = -1;
            }
        } else if (!nemici_.empty()) k.lasciati = k.aspetta_esca ? k.lasciati : z.t;
    }
}

// Chi copre sta sopra e dietro al capo, e scende solo su chi si mette in coda a uno dei suoi; l'esca vola bassa e dritta, da sola, e aspetta.
// Vero: i comandi sono già dati
bool Sortita::fa_la_sua_parte(Scena& z, Volante& k, Velivolo& v) {
    if (k.a.fa >= Avversario::Fa::rientra && k.a.fa <= Avversario::Fa::inerte) return false;
    const int c = k.capo;
    if (c < 0 || (k.parte != Parte::copre && k.parte != Parte::esca && k.parte != Parte::libero)) return false;
    const Velivolo& capo = z.corpi[S(c)];
    if (k.parte == Parte::libero) return false;
    if (capo.lontano || capo.a_terra || !capo.comandabile()) return k.parte = Parte::libero, false;
    if (k.preda >= 0 && norma(z.corpi[S(k.preda)].pos - v.pos) < 380 && !z.corpi[S(k.preda)].scheda().biposto()) return k.parte = Parte::libero, false;      // addosso a noi: ognuno per sé
    if (k.parte == Parte::copre) v.comandi = segue(z, k, v, capo, {-140, k.corpo % 2 ? 90.0 : -90.0, 280});
    else {
        const Volante* q = volante(c);
        const V3 dove = q && q->preda >= 0 ? z.corpi[S(q->preda)].pos : capo.pos;
        const V3 r = dove - v.pos;
        k.p.prua = std::atan2(r.y, r.x) + 0.5, k.p.quota = std::max(z.terra(v.pos) + 500.0, dove.z + 60), k.p.velocita = 0.72 * v.scheda().storia.vmax_kmh / 3.6;
        v.comandi = k.p.comanda(v);
    }
    v.comandi.fuoco = false;
    return true;
}

}  // namespace kots
