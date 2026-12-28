// Volare insieme: mettersi al proprio posto, seguire un capo, comandare chi segue noi (nucleo/pattuglia.hpp).

#include <algorithm>
#include <cmath>

#include "nucleo/sortita.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
constexpr double SI_VEDE = 850;    // m: oltre, un'ala che dondola non si distingue dal vento [S]
}  // namespace

const char* nome_di(Schiera s) {
    static constexpr const char* N[SCHIERE]{"a cuneo", "in fila", "affiancati", "a scala, a destra", "a scala, a sinistra", "a rombo"};
    return N[S(static_cast<int>(s))];
}
const char* nome_di(Segnale s) {
    static constexpr const char* N[]{"", "con me, in formazione", "all'attacco", "attaccate quello", "copritemi dall'alto", "a casa", "nemici in vista"};
    return N[S(static_cast<int>(s))];
}
V3 posto_in(Schiera s, int n) {
    if (n < 1) return {};
    const double lato = n % 2 ? 1 : -1, giro = (n + 1) / 2;
    switch (s) {
        case Schiera::cuneo: return {-52 * giro, lato * 58 * giro, 26 * giro};
        case Schiera::fila: return {-85.0 * n, 0, 24.0 * n};
        case Schiera::fronte: return {-8 * giro, lato * 75 * giro, 10 * giro};
        case Schiera::scala_destra: return {-50.0 * n, -55.0 * n, 26.0 * n};
        case Schiera::scala_sinistra: return {-50.0 * n, 55.0 * n, 26.0 * n};
        case Schiera::rombo: return n == 1 ? V3{-60, 62, 25} : n == 2 ? V3{-60, -62, 25} : n == 3 ? V3{-120, 0, 50} : V3{-120.0 - 52 * (n - 3), lato * 58, 50 + 22.0 * (n - 3)};
    }
    return {};
}

Sortita::Volante* Sortita::volante(int corpo) {
    for (auto& k : chi_) if (k.corpo == corpo) return &k;
    return nullptr;
}
bool Sortita::in_pattuglia(const Volante& k) const { return k.posto > 0 && !k.contato && !k.in_salvo; }
int Sortita::pattuglia_in_volo() const {
    int n = 0;
    for (const auto& k : chi_) n += in_pattuglia(k);
    return n;
}
int Sortita::capo_pattuglia() const {
    for (const auto& k : chi_) if (k.posto > 0 && k.guida && in_pattuglia(k)) return k.corpo;
    return -1;
}
std::vector<Sortita::Compagno> Sortita::compagni(const Scena& z) const {
    std::vector<Compagno> r;
    for (const auto& k : chi_) {
        if (k.posto <= 0) continue;
        const auto& v = z.corpi[S(k.corpo)];
        Compagno c;
        c.corpo = k.corpo, c.posto = k.posto, c.guida = k.guida, c.ordine = k.segnale;
        c.come = k.contato ? Compagno::Come::perduto : k.in_salvo ? Compagno::Come::via : k.a.fa == Avversario::Fa::rientra ? Compagno::Come::rientra : k.preda >= 0 && norma(z.corpi[S(k.preda)].pos - v.pos) < 650 ? Compagno::Come::combatte : k.preda >= 0 && !k.al_posto && norma(z.corpi[S(k.preda)].pos - v.pos) < 3500 ? Compagno::Come::insegue : norma(v.pos - z.corpi[0].pos) < 700 ? Compagno::Come::vicino : Compagno::Come::lontano;
        if (const Persona* p = fronte && k.persona >= 0 ? fronte->persona(k.persona) : nullptr) c.nome = p->cognome();
        else c.nome = k.guida ? "il capo" : "il numero " + std::to_string(k.posto + 1);
        r.push_back(std::move(c));
    }
    return r;
}

// Entrano in scena: in volo già al loro posto; da terra il capo aspetta alto sul campo, e chi segue noi ci arriva alle spalle
void Sortita::raduna(Scena& z) {
    radunata_ = true;
    auto& io = z.corpi[0];
    const auto& pt = ordine.pattuglia;
    const bool da_gregario = pt.posto == Pattuglia::Posto::gregario;
    std::vector<int> nomi;
    if (fronte) {
        for (int id : pt.chi) if (static_cast<int>(nomi.size()) < pt.altri && fronte->libero(id, z.ora() - 0.05, z.ora() + 0.6)) nomi.push_back(id);
        if (static_cast<int>(nomi.size()) < pt.altri)
            for (int id : fronte->liberi_di(ordine.reparto_n, z.ora(), z.caso)) if (static_cast<int>(nomi.size()) < pt.altri && std::find(nomi.begin(), nomi.end(), id) == nomi.end()) nomi.push_back(id);
        if (da_gregario && pt.chi.empty())                  // guida il più alto in grado
            std::stable_sort(nomi.begin(), nomi.end(), [&](int a, int b) { return fronte->persona(a)->grado > fronte->persona(b)->grado; });
    }
    const double p = std::atan2(io.vel.y, io.vel.x);
    V3 av{std::cos(p), std::sin(p), 0}, testa = io.pos;
    double prua = p;
    if (da_gregario) {
        if (ordine.da_terra) {
            const auto& c = *z.basi[S(base)].campo;
            const V3 via = unita(V3{ordine.tappe[0].p.x - c.x, ordine.tappe[0].p.y - c.y, 0});
            testa = V3{c.x, c.y, 0} + via * 2300, testa.z = std::max(z.terra(io.pos) + 560.0, io.pos.z + 260), prua = std::atan2(via.y, via.x) + 1.4;
        } else testa = io.pos + av * 60 + V3{-av.y, av.x, 0} * -58 + V3{0, 0, -26};       // noi siamo il numero due, a sinistra e un poco più alti
        av = {std::cos(prua), std::sin(prua), 0};
    }
    const V3 si{-av.y, av.x, 0};
    int capo = -1;
    for (int i = 0; i < pt.altri; ++i) {
        const bool guida = da_gregario && i == 0;
        const int n = guida ? 1 : i + 1;                    // da gregari il posto uno è il nostro: gli altri vengono dopo
        V3 s = guida ? V3{} : posto_in(pt.schiera, n);
        if (!da_gregario && ordine.da_terra) s.x -= 420;
        auto& k = metti_volante(z, gregario_di(ordine.aereo), testa + av * s.x + si * s.y + V3{0, 0, s.z}, prua, guida ? Ruolo_::pattuglia : Ruolo_::gregario, 0.5);
        k.posto = n, k.guida = guida, k.capo = guida ? -1 : capo, k.a.pazienza = 1e9;
        if (S(i) < nomi.size()) veste(k, nomi[S(i)], -1, z), k.a.pazienza = 1e9;
        if (guida) {
            capo = k.corpo, k.aspetta = ordine.da_terra, k.nato = z.t;
            k.meta = ordine.meta, k.che = ordine.compito == Compito::pallone ? Impiego::pallone : ordine.compito == Compito::colonna || ordine.compito == Compito::campo ? Impiego::assalto : Impiego::pattuglia;
            for (const auto& t : ordine.tappe) k.via.push_back(t.p);
        }
        if (ordine.compito == Compito::pallone) for (auto& a : z.corpi[S(k.corpo)].armi) if (!a.mobile) a.cartucce = {Munizione::incendiaria, Munizione::ordinaria, Munizione::tracciante};
    }
    const Volante* g = capo >= 0 ? volante(capo) : nullptr;
    if (g) dillo((ordine.da_terra ? std::string("il capo gira alto sul campo e vi aspetta") : std::string("siete in formazione dietro al capo")) + (g->persona >= 0 ? ": " + fronte->persona(g->persona)->firma() : std::string()));
    else if (pt.altri) dillo(pt.altri == 1 ? "il gregario vi ha raggiunto" + (nomi.empty() ? std::string() : ": " + fronte->persona(nomi[0])->firma()) : "la pattuglia vi ha raggiunto: con voi sono in " + std::to_string(pt.altri));
}

// Il capo che non siamo noi: aspetta chi parte, porta tutti sul posto, gira finché c'è da fare, riporta a casa
void Sortita::guida_il_capo(Scena& z, Volante& k, Velivolo& v) {
    const auto& io = z.corpi[0];
    const double vmax = v.scheda().storia.vmax_kmh / 3.6;
    if (k.aspetta) {
        const auto& c = *z.basi[S(base)].campo;
        const V3 r = V3{c.x, c.y, 0} - v.pos;
        k.p.prua = std::atan2(r.y, r.x) + (piano(v.pos, {c.x, c.y, 0}) < 2400 ? 1.75 : 0.75), k.p.quota = std::max(620.0, k.p.quota), k.p.velocita = 0.70 * vmax;
        if ((decollato_ && norma(io.pos - v.pos) < 750 && z.alto(io.pos) > 260) || z.t - k.nato > 420) k.aspetta = false, dillo("il capo dondola le ali: si va");
        v.comandi = k.p.comanda(v), v.comandi.fuoco = false, v.comandi.bombe = false;
        return;
    }
    const bool lavora = (k.che == Impiego::pallone && !z.palloni.empty() && z.palloni[0].vivo()) || k.che == Impiego::assalto;
    if (a_casa) {
        const auto& c = *z.basi[S(base)].campo;
        k.p.prua = std::atan2(c.y - v.pos.y, c.x - v.pos.x), k.p.quota = std::max(700.0, std::min(v.pos.z, 1900.0));
        if (piano(v.pos, {c.x, c.y, 0}) < 1500) k.p.prua = std::atan2(v.vel.y, v.vel.x) + 0.35;       // sul campo si gira, e si lascia scendere chi deve
    } else if (ordine.compito == Compito::scorta && amico_ >= 0) {
        const auto& b = z.corpi[S(chi_[S(amico_)].corpo)];
        v.comandi = segue(z, k, v, b, {-70, 60, 130}), v.comandi.fuoco = false;
        return;
    } else if (lavora && piano(v.pos, k.meta) < 1100 && !k.lavorato) {
        if ((k.giri += PASSO) > 150) k.lavorato = true;
        v.comandi = k.che == Impiego::pallone ? k.p.mitraglia(v, z.palloni[0].pos + V3{0, 0, 1.5}, 330) : k.p.mitraglia(v, bersaglio_a_terra(z) + V3{0, 0, 1}, 440);
        return;
    } else if (const Velivolo* q = ordine.compito == Compito::caccia && spia_corpo_ >= 0 ? &z.corpi[S(spia_corpo_)] : nullptr; q && !q->lontano && !q->a_terra && q->comandabile() && norma(q->pos - v.pos) < 7500) {
        const V3 r = q->pos + q->vel * std::min(40.0, norma(q->pos - v.pos) / 70) - v.pos;      // gli scoppi della contraerea dicono dov'è: si va a tagliargli la strada
        k.p.prua = std::atan2(r.y, r.x), k.p.quota = q->pos.z + 180;
    } else if (!k.via.empty()) {
        if (piano(v.pos, k.via[k.passo]) < 650) k.passo = k.passo + 1 < k.via.size() ? k.passo + 1 : ordine.compito == Compito::caccia ? 0 : k.passo;
        const V3 r = k.via[k.passo] - v.pos;
        k.p.prua = std::atan2(r.y, r.x), k.p.quota = std::max(250.0, k.via[k.passo].z);
        if (k.lavorato && lavora) k.p.prua += 0.9;           // ha finito lui: gira attorno e guarda chi segue
    }
    // non si lascia indietro nessuno: se il due arranca il capo toglie gas
    const double dietro = punto(v.pos - io.pos, unita(v.vel));
    k.p.velocita = vmax * (decollato_ && dietro > 260 && dietro < 5000 ? 0.70 : 0.82);
    v.comandi = k.p.comanda(v), v.comandi.fuoco = false, v.comandi.bombe = false;
}

// Chi segue: vero se per adesso sta in formazione, falso se è libero di combattere
bool Sortita::tiene_il_posto(Scena& z, Volante& k, Velivolo& v) {
    const Velivolo& capo = z.corpi[S(k.capo >= 0 ? k.capo : 0)];
    const double d = k.preda < 0 ? 1e9 : norma(z.corpi[S(k.preda)].pos - v.pos);
    const bool molla = k.a.fa == Avversario::Fa::rientra || k.a.fa == Avversario::Fa::spegne || k.a.fa == Avversario::Fa::atterra || k.a.fa == Avversario::Fa::inerte;
    if (molla) return false;
    if (d < 380 && z.corpi[S(k.preda)].scheda().biposto() == false) return false;       // con uno addosso non c'è ordine che tenga
    if (k.segnale == Segnale::a_casa || (a_casa && k.segnale != Segnale::attaccate)) {
        const auto& c = *z.basi[S(base)].campo;
        if (k.segnale == Segnale::a_casa) {
            k.p.prua = std::atan2(c.y - v.pos.y, c.x - v.pos.x), k.p.quota = std::max(600.0, std::min(v.pos.z, 1500.0)), k.p.velocita = 45, v.comandi = k.p.comanda(v), v.comandi.fuoco = false;
            return true;
        }
    }
    double lascia = 2300 - 1500 * k.disciplina;             // a giudizio suo: chi è indisciplinato parte prima
    if (k.segnale == Segnale::seguitemi) lascia = 420 + 500 * (1 - k.disciplina);
    if (k.segnale == Segnale::attaccate || k.segnale == Segnale::quello) lascia = 6000;
    const bool copre = k.segnale == Segnale::copritemi || (k.segnale == Segnale::nessuno && k.parte == Parte::copre);      // l'ha chiesto chi gioca, o tocca a lui (tattica.cpp)
    if (copre) {                  // resta su, e scende solo su chi si mette in coda al capo
        lascia = 0;
        if (k.preda >= 0 && norma(z.corpi[S(k.preda)].pos - capo.pos) < 520) lascia = 1500;
    }
    if (d < lascia) return false;
    if (capo.lontano || capo.a_terra || !capo.comandabile()) {
        k.p.prua = k.a.casa, k.p.quota = std::max(400.0, v.pos.z), k.p.velocita = 45, v.comandi = k.p.comanda(v), v.comandi.fuoco = false;
        return true;
    }
    V3 s = posto_in(schiera_, k.posto);
    if (copre) s = V3{-160, s.y * 0.8, 240 + 20.0 * k.posto};
    v.comandi = segue(z, k, v, capo, s), v.comandi.fuoco = false;
    return true;
}

// Un ordine: chi è abbastanza vicino, guarda da questa parte e non ha altro a cui pensare lo vede. Gli altri no, ed è questo il bello
std::string Sortita::segnala(Scena& z, Segnale che, Schiera nuova) {
    const auto& io = z.corpi[0];
    const bool capo = ordine.pattuglia.posto == Pattuglia::Posto::capo || condotta_.capo_caduto;
    if (ordine.pattuglia.posto == Pattuglia::Posto::nessuno) return "volate da soli: non c'è nessuno a cui dirlo";
    if (z.t < muto_) return "";
    if (che == Segnale::nemici) {                           // anche un gregario può battere le ali
        muto_ = z.t + 4;
        accenna(z, 0, Gesto::ali, 2.7);
        int m = -1;
        double d = 5200;
        for (const auto& k : chi_) {
            const auto& c = z.corpi[S(k.corpo)];
            if (k.nostro || k.contato || c.lontano || c.a_terra || !c.comandabile() || norma(c.pos - io.pos) >= d) continue;
            if (!avvista(io, c, 0.95, z)) continue;
            d = norma(c.pos - io.pos), m = k.corpo;
        }
        if (m < 0) {
            ++condotta_.falsi;
            return condotta_.falsi >= 3 ? "non vi guarda più nessuno: avete gridato al lupo troppe volte" : "guardano dove indicate, e non c'è niente";
        }
        if (condotta_.falsi >= 3) return "non vi guarda più nessuno: avete gridato al lupo troppe volte";
        ++condotta_.avvisi;
        int visti = 0;
        for (auto& k : chi_)
            if (in_pattuglia(k) && norma(z.corpi[S(k.corpo)].pos - io.pos) < 1.3 * SI_VEDE) {
                ++visti, k.visto = z.t;
                if (k.preda < 0) k.preda = m, k.indicata = m, k.fino_a = z.t + 20;
            }
        return visti ? "hanno visto il segnale: guardano da quella parte" : "nessuno è abbastanza vicino per vedervi";
    }
    if (!capo) return "comanda chi sta davanti: voi potete solo segnalare i nemici";
    muto_ = z.t + 1.2;
    // «quello»: chi abbiamo davanti al muso; se no il più vicino che si vede
    int m = -1;
    if (che == Segnale::quello) {
        double meglio = 1e18;
        const V3 a = io.q.ruota({1, 0, 0});
        for (const auto& k : chi_) {
            const auto& c = z.corpi[S(k.corpo)];
            if (k.nostro || k.contato || c.lontano || c.a_terra || !c.comandabile()) continue;
            const V3 r = c.pos - io.pos;
            const double l = norma(r);
            if (l > 4500 || !avvista(io, c, 0.95, z)) continue;
            if (const double voto = l * (1.6 - punto(r, a) / std::max(1.0, l)); voto < meglio) meglio = voto, m = k.corpo;
        }
        if (m < 0) return "indicate, ma non c'è nessuno da attaccare";
    }
    ++condotta_.dati;
    if (che == Segnale::seguitemi || che == Segnale::a_casa) z.spara_stella(io, che == Segnale::a_casa ? 2 : 1);
    if (che == Segnale::attaccate) accenna(z, 0, Gesto::ali, 2.7);
    else if (che == Segnale::quello) accenna(z, 0, Gesto::indica, 2.6, unita(z.corpi[S(m)].pos - io.pos));
    else if (che == Segnale::copritemi) accenna(z, 0, Gesto::alto, 2.6);
    else accenna(z, 0, Gesto::braccio, 2.6);
    if (che == Segnale::seguitemi) schiera_ = nuova;
    int vivi = 0, visti = 0;
    for (auto& k : chi_) {
        if (!in_pattuglia(k)) continue;
        const auto& v = z.corpi[S(k.corpo)];
        ++vivi;
        const double d = norma(v.pos - io.pos);
        const bool mischia = k.preda >= 0 && k.combattuto && norma(z.corpi[S(k.preda)].pos - v.pos) < 700;
        if (d > SI_VEDE || z.caso.uniforme() > (mischia ? 0.12 + 0.38 * k.disciplina : 0.88 + 0.12 * k.disciplina)) continue;
        ++visti, k.segnale = che;
        if (!mischia) accenna(z, k.corpo, Gesto::ali, 1.4 + 0.5 * z.caso.uniforme());         // ha capito
        if (che == Segnale::quello) k.preda = m, k.indicata = m, k.visto = z.t, k.fino_a = z.t + 40;
        if (che == Segnale::seguitemi || che == Segnale::copritemi) k.indicata = -1;
    }
    condotta_.visti += visti;
    if (!vivi) return "siete rimasti soli";
    const std::string che_ = che == Segnale::seguitemi ? std::string(nome_di(schiera_)) : nome_di(che);
    if (!visti) return che_ + ": non vi ha visto nessuno";
    if (visti == vivi) return che_ + (vivi == 1 ? ": dondola le ali, ha capito" : ": dondolano le ali, hanno capito tutti");
    return che_ + ": hanno capito in " + std::to_string(visti) + " su " + std::to_string(vivi);
}

std::string Sortita::saluta(Scena& z) {
    const auto& io = z.corpi[0];
    accenna(z, 0, Gesto::saluto, 2.6);
    std::string r = "salutate: nessuno è abbastanza vicino per vedervi";
    double d = 260;
    for (const auto& k : chi_) {
        const auto& v = z.corpi[S(k.corpo)];
        if (v.lontano || v.a_terra || !v.comandabile() || norma(v.pos - io.pos) >= d || k.a.fa == Avversario::Fa::schiva || k.a.impegnato()) continue;
        if (!k.nostro && (k.preda == 0 || k.a.fa == Avversario::Fa::spara)) continue;                  // con chi ci sta sparando non ci si saluta
        d = norma(v.pos - io.pos);
        accenna(z, k.corpo, Gesto::saluto, 2.8);
        r = (k.persona >= 0 && fronte ? fronte->persona(k.persona)->cognome() : std::string(k.nostro ? "il compagno" : "l'altro")) + " risponde al saluto";
    }
    return r;
}

// Ogni secondo: chi è al suo posto, chi manca, e se il capo è ancora lì
void Sortita::conta_pattuglia(Scena& z) {
    if (ordine.pattuglia.posto == Pattuglia::Posto::nessuno || !radunata_) return;
    const auto& io = z.corpi[0];
    int persi = 0;
    bool mischia = false;
    for (const auto& k : chi_) {
        persi += k.posto > 0 && k.contato;
        mischia |= !k.nostro && !k.contato && !z.corpi[S(k.corpo)].lontano && norma(z.corpi[S(k.corpo)].pos - io.pos) < 2200;
    }
    condotta_.persi = persi;
    if (ordine.pattuglia.posto != Pattuglia::Posto::gregario || condotta_.capo_caduto) return;
    const int c = capo_pattuglia();
    for (const auto& k : chi_) if (k.guida && k.in_salvo) return;       // è già a casa
    if (c < 0) {                                            // qualcuno deve pur riportarli a casa
        condotta_.capo_caduto = true;
        for (auto& k : chi_) if (k.posto > 0 && !k.guida) k.capo = -1, --k.posto, k.posto = std::max(1, k.posto);
        if (!io.a_terra) dillo(pattuglia_in_volo() ? "il capo non c'è più: adesso guardano voi" : "il capo non c'è più: siete solo");
        return;
    }
    const Volante& k = *volante(c);
    if (k.aspetta || mischia || a_casa || !decollato_ || io.a_terra) return;
    condotta_.in_rotta += 0.5, condotta_.al_posto += norma(z.corpi[S(c)].pos - io.pos) < 480 ? 0.5 : 0;
}

}  // namespace kots
