// La missione scritta, in volo: mette in scena voli e bersagli, fa succedere gli eventi, e sa quando uno scopo è raggiunto. Chi vola lo fa con le stesse teste di sempre.

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "nucleo/guerra.hpp"
#include "nucleo/retrovie.hpp"
#include "nucleo/sortita.hpp"

namespace kots {

namespace {
using Che = Scenario::Roba::Che;
using Meta = Scenario::Scopo::Che;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
std::string f(const char* s, double a = 0, double b = 0) {
    char r[200];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
bool vale(Retro t, Arredo a) {     // che cosa conta, di un gruppo
    switch (t) {
        case Retro::batteria: return a == Arredo::piazzola;
        case Retro::deposito: return a == Arredo::mucchio;
        case Retro::treno: return a == Arredo::vagone || a == Arredo::locomotiva;
        default: return a == Arredo::conica || a == Arredo::tendina || a == Arredo::baracca || a == Arredo::carro;
    }
}
bool rotta(const Cosa& c) { return c.rotta > 0.6 || c.bruciato > 0.5; }
Retro retro_di(Che c) {
    switch (c) {
        case Che::batteria: return Retro::batteria;
        case Che::accampamento: return Retro::accampamento;
        case Che::parco: return Retro::parco;
        case Che::treno: return Retro::treno;
        case Che::ospedale: return Retro::ospedale;
        case Che::colonna: case Che::fanteria: case Che::ciclisti: return Retro::convoglio;
        default: return Retro::deposito;
    }
}
}  // namespace

// Un treno sta sui binari: il punto più vicino, se ce n'è uno a portata
bool sui_binari(const Teatro& te, V3& p, double& prua, double entro) {
    double d = entro;
    bool si = false;
    const V3 q{p.x, p.y, 0};
    for (const auto& l : te.ferrovie)
        for (std::size_t i = 0; i + 1 < l.n.size(); ++i) {
            const V3 a{l.n[i].x, l.n[i].y, 0}, b{l.n[i + 1].x, l.n[i + 1].y, 0}, t = b - a;
            const V3 x = a + t * std::clamp(punto(q - a, t) / std::max(1.0, punto(t, t)), 0.0, 1.0);
            if (const double k = norma(x - q); k < d) d = k, p.x = x.x, p.y = x.y, prua = std::atan2(t.y, t.x), si = true;
        }
    return si;
}

void Sortita::prepara_a_terra(Scena& z) {
    const Scenario& s = *ordine.scenario;
    const bool noi = aereo_nostro(ordine.aereo);
    const std::uint64_t seme = ordine.seme * 100;
    for (const auto& r : s.robe) occupati_.push_back(r.p);
    if (s.retrovie) z.popola(ordine.giorno, occupati_);
    else z.popola(std::vector<Retrovia>{});
    roba_.assign(s.robe.size(), -1);
    for (std::size_t i = 0; i < s.robe.size(); ++i) {
        const auto& r = s.robe[i];
        const int quanti = std::min(r.quanti, Scenario::massimo(r.che));
        switch (r.che) {
            case Che::contraerea:
                roba_[i] = static_cast<int>(z.batterie.size());
                z.batterie.emplace_back(r.nostra ? CK_75_27 : i % 3 == 2 ? M14_R : LFA_M5_8, z.giu(r.p), quanti, seme + 80 + i), batterie_.push_back(r.nostra == noi);
                break;
            case Che::nido: roba_[i] = z.metti_nido({r.p.x, r.p.y, 0}, r.nostra, r.prua, seme + 60 + i); break;
            case Che::pallone:
                roba_[i] = z.metti_pallone(Pallone::alza_a(r.nostra ? Pallone::Tipo::avorio : Pallone::Tipo::drachen, r.nostra, r.p, std::min(r.quota, z.meteo.nubi > 0.8 ? z.meteo.base - 250 : 1e9), seme + 5 + i));
                frenati_.push_back({roba_[i], -1});
                break;
            case Che::ponte: roba_[i] = z.metti_ponte(Ponte::getta(r.p, r.b, r.nostra)); break;
            case Che::blindate: {                      // in fila sulla strada, a quaranta metri l'una dall'altra; l'ultima è al punto di partenza
                const Percorso via{guerra::strada(r.p, r.b)};
                roba_[i] = static_cast<int>(z.mezzi.size());
                for (int j = 0; j < quanti; ++j) {
                    const double s0 = 40.0 * (quanti - 1 - j);
                    V3 u;
                    const V3 p = via.a(s0, &u);
                    const int k = z.metti_mezzo(Mezzo::costruisci(SchedaMezzo::carica(std::string(KOTS_DATI "/mezzi/") + blindata_di(ordine.giorno) + ".toml"), seme + 33 + 7 * i + S(j)), p, std::atan2(u.y, u.x));
                    z.equipaggia(k), z.manda(k, via.da(s0), 4), blindate_.push_back(k);
                }
                break;
            }
            default: {
                Retrovia x;
                x.tipo = retro_di(r.che), x.p = r.p, x.prua = r.prua, x.nostra = r.nostra, x.quanti = quanti, x.seme = static_cast<std::uint32_t>(seme + 7 * i + 11);
                x.raggio = x.tipo == Retro::accampamento ? 85 : x.tipo == Retro::deposito ? 80 : x.tipo == Retro::parco ? 60 : x.tipo == Retro::treno ? 5.2 * quanti : 62;
                if (x.tipo == Retro::treno) sui_binari(Teatro::piave(), x.p, x.prua, 80);
                if (x.tipo == Retro::convoglio) {      // sulla strada, già in fila quando si arriva
                    const bool ciclisti = r.che == Che::ciclisti, fanti = r.che == Che::fanteria || ciclisti;
                    const double coda = (ciclisti ? 27.0 : fanti ? 9.5 : 13.5) * quanti;
                    if (ciclisti) x.marcia.sella = Sella::bici;
                    x.marcia.via = guerra::strada(r.p, r.b), x.marcia.vel = ciclisti ? 3.9 : fanti ? 1.15 : 1.25, x.marcia.fanti = x.marcia.ponte = fanti;
                    x.raggio = coda / 2 + 8, x.p = x.marcia.via.front(), x.marcia.parte = z.t - coda / x.marcia.vel;
                }
                roba_[i] = static_cast<int>(z.retrovie.size()), z.retrovie.push_back(std::move(x));
            }
        }
    }
}

void Sortita::prepara_missione(Scena& z) {
    const Scenario& s = *ordine.scenario;
    voli_.assign(s.voli.size(), {}), scopi_.assign(s.scopi.size(), {}), successi_.assign(s.eventi.size(), false);
    spia_messa_ = true;                        // qui non si manda in aria nessuno che non sia scritto
    ordine.lavoro = static_cast<int>(ordine.tappe.size()) - 1;
    parte_ = z.t;
    if (std::any_of(s.scopi.begin(), s.scopi.end(), [](const auto& q) { return q.che == Meta::rifornisci; })) carichi_ = ceste_di(ordine.aereo);
    for (int giro = 0; giro < 2; ++giro)       // prima chi sa dove va, poi chi lo accompagna
        for (int i = 0; i < static_cast<int>(s.voli.size()); ++i)
            if (s.voli[S(i)].entra == 0 && (s.voli[S(i)].fa == Scenario::Volo::Fa::scorta) == (giro == 1)) entra_volo(z, i);
}

void Sortita::entra_volo(Scena& z, int i) {
    using Fa = Scenario::Volo::Fa;
    const Scenario& s = *ordine.scenario;
    const auto& v = s.voli[S(i)];
    if (!voli_[S(i)].empty()) return;
    const V3 av{std::cos(v.prua), std::sin(v.prua), 0}, si{-av.y, av.x, 0};
    const bool biposto = aereo_biposto(v.aereo) || aereo_grande(v.aereo);
    int scortato = -1;                         // −1: chi gioca. Se chi va scortato non c'è ancora, lo si aspetta girando lì
    bool c_e = v.fa == Fa::scorta;
    if (v.fa == Fa::scorta && v.di >= 0) {
        c_e = !voli_[S(v.di)].empty();
        if (c_e) scortato = voli_[S(v.di)].front();
    }
    int capo = -1;
    for (int n = 0; n < v.quanti; ++n) {
        const double fila = (n + 1) / 2, lato = n % 2 ? 1 : -1;
        Ruolo_ r = capo >= 0 ? Ruolo_::gregario : Ruolo_::pattuglia;
        if (biposto && v.fa == Fa::rotta) r = Ruolo_::ricognitore;
        else if (biposto && v.fa == Fa::assalto) r = Ruolo_::pattuglia;      // ognuno porta le sue bombe sul bersaglio
        else if (v.fa == Fa::scorta && c_e) r = Ruolo_::gregario;
        else if (v.fa == Fa::caccia && v.rotta.empty() && capo < 0) r = Ruolo_::caccia;
        auto& k = metti_volante(z, v.aereo, v.p - av * (55 * fila) + si * (lato * 60 * fila) + V3{0, 0, 30 * fila}, v.prua, r, std::max(0.05, v.bravura - 0.05 * n));
        k.capo = r != Ruolo_::gregario ? -1 : v.fa == Fa::scorta && c_e ? (scortato < 0 ? 0 : scortato) : capo;
        k.a.pazienza = 260 + 240 * v.bravura;
        if (r == Ruolo_::ricognitore) {
            for (const V3& p : v.rotta) k.r.tappe.push_back(p - av * (55 * fila) + si * (lato * 60 * fila));
            k.r.nervi = 0.35 + 0.55 * v.bravura;
        } else if (v.fa == Fa::assalto && v.di >= 0) {
            const auto& b = s.robe[S(v.di)];
            k.che = b.che == Che::pallone ? Impiego::pallone : biposto ? Impiego::bombardamento : Impiego::assalto, k.meta = b.che == Che::ponte ? (b.p + b.b) * 0.5 : b.p;
            k.via = v.rotta, k.via.push_back({k.meta.x, k.meta.y, b.che == Che::pallone ? b.quota + 330 : biposto ? 650.0 + 40 * n : 420.0});
            if (biposto) k.meta = k.meta + V3{z.caso.uniforme(-1, 1) + z.caso.uniforme(-1, 1), z.caso.uniforme(-1, 1) + z.caso.uniforme(-1, 1), 0} * (10 * (1.2 - v.bravura));      // chi mira, mira a occhio [S]
            if (b.che == Che::ponte && biposto) {      // un ponte si prende per il lungo: ci si mette in asse da lontano, dalla parte da cui si viene
                V3 asse = unita(V3{b.b.x - b.p.x, b.b.y - b.p.y, 0});
                if (punto(k.meta - v.p, asse) < 0) asse = asse * -1.0;
                const V3 q = k.via.back();
                k.via.pop_back(), k.via.push_back(q - asse * 2600.0), k.via.push_back(q), k.via.push_back(q + asse * 2200.0);
            }
            if (b.che == Che::pallone) for (auto& a : z.corpi[S(k.corpo)].armi) if (!a.mobile) a.cartucce = {Munizione::incendiaria, Munizione::ordinaria, Munizione::tracciante};
        } else if (r == Ruolo_::caccia) k.cerca = v.fa == Fa::caccia ? z.corpi[0].pos : v.p, k.ha_cerca = true, k.visto = z.t;
        else if (r == Ruolo_::pattuglia) {
            k.via = v.rotta;
            if (k.via.empty()) k.via = {v.fa == Fa::scorta && v.di >= 0 ? s.voli[S(v.di)].p : v.p};
        }
        if (capo < 0) capo = k.corpo;
        voli_[S(i)].push_back(k.corpo);
    }
}

// Quanti pezzi di una cosa a terra non servono più
int Sortita::guasta(const Scena& z, int roba) const {
    const int i = roba_[S(roba)];
    switch (ordine.scenario->robe[S(roba)].che) {
        case Che::contraerea: return 0;
        case Che::pallone: return !z.palloni[S(i)].vivo();
        case Che::ponte: return z.ponti[S(i)].rotte() > 0;
        case Che::nido: return std::none_of(z.nidi[S(i)].chi.begin(), z.nidi[S(i)].chi.end(), [&](int u) { return z.uomini[S(u)].abile(); });
        case Che::blindate: {
            int n = 0;
            for (int k = i, fine = i + std::min(ordine.scenario->robe[S(roba)].quanti, Scenario::massimo(Che::blindate)); k < fine; ++k) n += blindata_ferma(z, k);
            return n;
        }
        default: break;
    }
    const auto& r = z.retrovie[S(i)];
    if (r.marcia.fanti) return static_cast<int>(std::count_if(r.cose.begin(), r.cose.end(), [](const Cosa& c) { return c.paura > 0 || c.caduti; }));      // plotoni nei fossi
    if (r.tipo == Retro::convoglio) return r.fuori();
    return static_cast<int>(std::count_if(r.cose.begin(), r.cose.end(), [&](const Cosa& c) { return vale(r.tipo, c.tipo) && rotta(c); }));
}

// Dov'è la prima cosa ancora in piedi, vista da chi gioca: a quella si mira
V3 Sortita::pezzo_vicino(const Scena& z, int roba) const {
    const int i = roba_[S(roba)];
    const auto& s = ordine.scenario->robe[S(roba)];
    if (s.che == Che::pallone) return z.palloni[S(i)].pos;
    if (s.che == Che::ponte) return V3{(s.p.x + s.b.x) / 2, (s.p.y + s.b.y) / 2, z.ponti[S(i)].piano};
    V3 m = s.p;
    if (s.che == Che::contraerea || s.che == Che::nido) return m;
    double d = 1e18;
    if (s.che == Che::blindate) {
        m = z.mezzi[S(i)].pos;
        for (int k = i, fine = i + std::min(s.quanti, Scenario::massimo(s.che)); k < fine; ++k) if (!blindata_ferma(z, k)) if (const double q = piano(z.mezzi[S(k)].pos, z.corpi[0].pos); q < d) d = q, m = z.mezzi[S(k)].pos;
        return m;
    }
    if (const auto& r = z.retrovie[S(i)]; r.tipo == Retro::convoglio) {      // cammina: si mira al mezzo di quelli ancora in fila
        V3 somma{};
        int n = 0;
        for (const auto& c : r.cose) if (r.marcia.fanti ? c.paura <= 0 && !c.caduti : !rotta(c)) somma = somma + c.pos, ++n;
        return n ? somma * (1.0 / n) : r.p;
    }
    for (const auto& c : z.retrovie[S(i)].cose)
        if (vale(z.retrovie[S(i)].tipo, c.tipo) && !rotta(c)) if (const double q = piano(c.pos, s.p); q < d) d = q, m = c.pos;
    return m;
}

int Sortita::scopo_aperto() const {            // il primo necessario ancora da fare; tornare a casa viene per ultimo
    for (std::size_t i = 0; i < scopi_.size(); ++i)
        if (const auto& q = ordine.scenario->scopi[i]; scopi_[i].stato == 0 && !q.facoltativo && q.che != Meta::torna) return static_cast<int>(i);
    return -1;
}

int Sortita::corpo_cercato(const Scena& z, const Scenario::Scopo& q) const {
    int m = -1;
    double d = 1e18;
    for (const auto& k : chi_) {
        const auto& v = z.corpi[S(k.corpo)];
        if (v.lontano || k.contato || k.in_salvo) continue;
        if (q.chi >= 0 && !q.cosa ? std::find(voli_[S(q.chi)].begin(), voli_[S(q.chi)].end(), k.corpo) == voli_[S(q.chi)].end() : k.nostro) continue;
        if (const double l = norma(v.pos - z.corpi[0].pos); l < d) d = l, m = k.corpo;
    }
    return m;
}

V3 Sortita::dove_adesso(const Scena& z, bool* a_terra, std::string* nome) const {
    const int i = scopo_aperto();
    const auto& ultima = ordine.tappe.back();
    if (a_terra) *a_terra = false;
    if (nome) *nome = ultima.nome;
    if (i < 0) return ultima.p;
    const auto& q = ordine.scenario->scopi[S(i)];
    if (q.che == Meta::distruggi) {
        if (a_terra) *a_terra = true;
        if (nome) *nome = ordine.scenario->robe[S(q.chi)].nome;
        return pezzo_vicino(z, q.chi);
    }
    if (q.che == Meta::raggiungi || q.che == Meta::rifornisci) {
        if (nome) *nome = q.testo.empty() ? q.che == Meta::rifornisci ? "chi aspetta i viveri" : "il punto da raggiungere" : q.testo;
        return {q.p.x, q.p.y, ultima.p.z};
    }
    if (q.che == Meta::abbatti || q.che == Meta::proteggi)
        if (const int c = corpo_cercato(z, q); c >= 0) {
            if (nome) *nome = q.chi >= 0 && !q.cosa ? ordine.scenario->voli[S(q.chi)].nome : "il nemico";
            return z.corpi[S(c)].pos;
        }
    if (q.che == Meta::proteggi && q.cosa) {      // nessuno in vista: si resta sopra
        if (nome) *nome = ordine.scenario->robe[S(q.chi)].nome;
        const auto& b = ordine.scenario->robe[S(q.chi)];
        return {b.p.x, b.p.y, ultima.p.z};
    }
    return ultima.p;
}

void Sortita::conta_missione(Scena& z) {
    const Scenario& s = *ordine.scenario;
    const auto& io = z.corpi[0];
    const bool noi = aereo_nostro(ordine.aereo);
    const double minuti = (z.t - parte_) / 60;
    // --- chi ha finito se ne va davvero
    for (auto& k : chi_) {
        auto& v = z.corpi[S(k.corpo)];
        if (k.posto > 0 || k.contato || v.lontano) continue;
        const bool lascia = k.ruolo == Ruolo_::ricognitore ? k.r.fa == Ricognitore::Fa::rientra
                          : k.ruolo == Ruolo_::pattuglia  ? k.preda < 0 && (k.passo >= k.via.size() || k.a.fa == Avversario::Fa::rientra)
                          : k.ruolo == Ruolo_::gregario   ? k.a.fa == Avversario::Fa::rientra || (k.capo > 0 && z.corpi[S(k.capo)].lontano)
                                                          : k.a.fa == Avversario::Fa::rientra || k.vuoto > 25;
        const bool di_qua = ordine.linea.nostra(v.pos.x, v.pos.y) == (k.nostro == noi);
        if (lascia && norma(v.pos - io.pos) > (k.nostro ? 2600.0 : 6000.0) && (di_qua || !k.nostro)) v.lontano = true, v.fermo = true, v.pos = {3e5, 3e5, 50}, v.vel = {}, k.in_salvo = true;
    }
    // --- gli eventi
    auto stato_di = [&](int volo, int& giu, int& salvi, int& in_aria) {
        giu = salvi = in_aria = 0;
        for (const int c : voli_[S(volo)]) for (const auto& k : chi_) if (k.corpo == c) (k.contato ? giu : k.in_salvo ? salvi : in_aria)++;
    };
    for (std::size_t i = 0; i < s.voli.size(); ++i) if (s.voli[i].entra > 0 && minuti >= s.voli[i].entra) entra_volo(z, static_cast<int>(i));
    for (std::size_t i = 0; i < s.eventi.size(); ++i) {
        if (successi_[i]) continue;
        const auto& e = s.eventi[i];
        using Q = Scenario::Evento::Quando;
        bool ora = false;
        if (e.quando == Q::tempo) ora = minuti >= e.minuti;
        else if (e.quando == Q::vicino) ora = piano(io.pos, e.p) < e.raggio;
        else if (e.quando == Q::scopo) ora = scopi_[S(e.chi)].stato == 1;
        else if (!voli_[S(e.chi)].empty()) {
            int giu = 0, salvi = 0, su = 0;
            stato_di(e.chi, giu, salvi, su), ora = giu > 0 && su + salvi == 0;
        }
        if (!ora) continue;
        successi_[i] = true;
        if (e.entra >= 0) entra_volo(z, e.entra);
        if (!e.testo.empty()) voci_.push_back(e.testo);
    }
    if (tornati_ && compiuto_) return;
    // --- gli scopi
    const bool scaduto = s.limite > 0 && minuti >= s.limite;
    const auto arriva = [&](int volo) {        // può ancora entrare?
        return voli_[S(volo)].empty() && (s.voli[S(volo)].entra >= 0 || std::any_of(s.eventi.begin(), s.eventi.end(), [&](const auto& e) { return e.entra == volo && !successi_[static_cast<std::size_t>(&e - s.eventi.data())]; }));
    };
    for (auto& l : z.lanci) {                  // le ceste arrivate a terra
        if (!l.a_terra() || l.contato || l.che != Lancio::Che::cesta) continue;
        l.contato = true;
        const bool acqua = Teatro::piave().terreno(l.p.x, l.p.y) == Terreno::acqua;
        for (std::size_t i = 0; i < s.scopi.size(); ++i) {
            const auto& q = s.scopi[i];
            if (q.che != Meta::rifornisci) continue;
            const double d = piano(l.p, q.p);
            if (acqua) voci_.push_back("una cesta è finita nel fiume");
            else if (!l.intero()) voci_.push_back("una cesta si è sfasciata a terra");
            else if (d > q.raggio) voci_.push_back(f("una cesta è caduta %.0f metri fuori: non andranno a prenderla", d - q.raggio));
            else if (scopi_[i].tempo += 1; scopi_[i].stato == 0) voci_.push_back(f("una cesta è fra i nostri: %.0f su %.0f", scopi_[i].tempo, q.quanti));
        }
    }
    double somma = 0;
    int necessari = 0, fatti_ = 0, falliti = 0, da_fare = 0;
    for (std::size_t i = 0; i < s.scopi.size(); ++i) {
        const auto& q = s.scopi[i];
        auto& a = scopi_[i];
        if (a.stato == 0) {
            bool no = scaduto && q.che != Meta::torna;
            if (q.che == Meta::abbatti) {
                int giu = 0, possibili = 0;
                for (std::size_t v = 0; v < s.voli.size(); ++v) {
                    if (q.chi >= 0 ? static_cast<int>(v) != q.chi : aereo_nostro(s.voli[v].aereo) == noi) continue;
                    int g = 0, sa = 0, su = 0;
                    stato_di(static_cast<int>(v), g, sa, su);
                    giu += g, possibili += g + su + (arriva(static_cast<int>(v)) ? s.voli[v].quanti : 0);
                }
                a.quanto = std::min(1.0, static_cast<double>(giu) / q.quanti);
                if (giu >= q.quanti) a.stato = 1; else no |= possibili < q.quanti;
            } else if (q.che == Meta::distruggi) {
                const int n = guasta(z, q.chi);
                a.quanto = std::min(1.0, static_cast<double>(n) / q.quanti);
                if (n >= q.quanti) a.stato = 1;
            } else if (q.che == Meta::rifornisci) {
                a.quanto = std::min(1.0, a.tempo / q.quanti);
                if (a.tempo >= q.quanti) a.stato = 1;
                else no |= carichi_ + a.tempo + static_cast<double>(std::count_if(z.lanci.begin(), z.lanci.end(), [](const Lancio& l) { return !l.contato; })) < q.quanti;
            } else if (q.che == Meta::proteggi && q.cosa) {      // resta in piedi finché non c'è più nessuno che possa colpirla
                const bool nemici_ = std::any_of(chi_.begin(), chi_.end(), [&](const Volante& c) { return !c.nostro && !c.contato && !c.in_salvo && (c.che == Impiego::bombardamento || c.che == Impiego::assalto) && !c.lavorato && c.passo < c.via.size() && c.a.fa != Avversario::Fa::rientra; });
                bool altri = false;
                for (std::size_t v = 0; v < s.voli.size(); ++v) altri |= s.voli[v].fa == Scenario::Volo::Fa::assalto && s.voli[v].di == q.chi && arriva(static_cast<int>(v));
                no = guasta(z, q.chi) >= q.quanti;
                if (!no && ((!nemici_ && !altri) || tornati_ || scaduto)) a.stato = 1;
                a.quanto = a.stato ? 1 : 0;
            } else if (q.che == Meta::proteggi) {
                int giu = 0, salvi = 0, su = 0;
                stato_di(q.chi, giu, salvi, su);
                for (const int c : voli_[S(q.chi)])         // finita la rotta, di qua dalla linea: è arrivato, anche se chi lo scorta gli sta ancora accanto
                    for (const auto& k : chi_)
                        if (k.corpo == c && !k.contato && !k.in_salvo && (k.ruolo == Ruolo_::ricognitore ? k.r.finito() : !k.via.empty() && k.passo >= k.via.size()) && ordine.linea.nostra(z.corpi[S(c)].pos.x, z.corpi[S(c)].pos.y) == noi) --su, ++salvi;
                const int restano = salvi + su, servono = std::min(q.quanti, s.voli[S(q.chi)].quanti);
                if (voli_[S(q.chi)].empty()) no |= !arriva(q.chi);
                else if (no = restano < servono; !no && (su == 0 || tornati_ || scaduto)) a.stato = 1;      // chi è ancora in volo quando si atterra se l'è cavata
                a.quanto = a.stato ? 1 : 0;
            } else if (q.che == Meta::raggiungi) {
                a.stato = decollato_ && piano(io.pos, q.p) < q.raggio, a.quanto = a.stato;
            } else if (q.che == Meta::resisti) {
                if (decollato_ && !io.a_terra && io.comandabile()) a.tempo += 0.5;
                a.quanto = std::min(1.0, a.tempo / (60 * q.minuti)), a.stato = a.quanto >= 1;
            } else a.stato = tornati_, a.quanto = tornati_;
            if (a.stato == 0 && (no || (tornati_ && q.che != Meta::torna))) a.stato = 2;
            if (a.stato == 1 && q.che != Meta::torna) voci_.push_back("fatto: " + s.detto(q)), fatti.push_back({q.che == Meta::abbatti ? Azione::nemico_abbattuto : q.che == Meta::distruggi ? Azione::bersaglio : Azione::incontro, 3, "Scopo raggiunto", s.detto(q)});
            if (a.stato == 2) voci_.push_back((scaduto ? "tempo scaduto: " : "non ce la si fa più: ") + s.detto(q));
        }
        if (q.facoltativo) continue;
        ++necessari, somma += a.stato == 1 ? 1 : 0.9 * a.quanto, fatti_ += a.stato == 1, falliti += a.stato == 2, da_fare += a.stato == 0 && q.che != Meta::torna;
    }
    if (compiuto_ || fallito_) return;
    fatto_ = necessari ? somma / necessari : 0;
    if (falliti) return void(fallito_ = true), void(a_casa = true);
    if (fatti_ == necessari) return compi("Missione compiuta", s.titolo, Azione::incontro);
    if (da_fare == 0 && !a_casa) {
        const bool altri = std::any_of(chi_.begin(), chi_.end(), [&](const Volante& c) { return !c.nostro && !c.contato && !c.in_salvo && norma(z.corpi[S(c.corpo)].pos - io.pos) < 2500; });
        if (!altri) a_casa = true, voci_.push_back("è fatta: si torna a " + ordine.casa);
    }
}

std::vector<Sortita::StatoScopo> Sortita::scopi() const {
    std::vector<StatoScopo> r;
    if (ordine.scenario) for (std::size_t i = 0; i < scopi_.size(); ++i) r.push_back({ordine.scenario->detto(ordine.scenario->scopi[i]), scopi_[i].stato, scopi_[i].quanto, ordine.scenario->scopi[i].facoltativo});
    return r;
}

void Sortita::righe_missione(std::vector<std::string>& r) const {
    const Scenario& s = *ordine.scenario;
    for (const auto& q : scopi()) r.push_back(q.testo + (q.stato == 1 ? ": fatto." : q.stato == 2 ? ": non riuscito." : q.quanto > 0 ? f(": al %.0f per cento.", std::floor(100 * q.quanto)) : ": non ancora.") + (q.facoltativo ? " Era facoltativo." : ""));
    if (compiuto_ && !s.bene.empty()) r.push_back(s.bene);
    if (fallito_ && !s.male.empty()) r.push_back(s.male);
}

// L'automatico, arrivato sul posto
Comandi Sortita::lavora_missione(Scena& z, Velivolo& v, const std::function<Comandi(V3, double, double)>& vai) {
    const double vmax = v.scheda().storia.vmax_kmh / 3.6;
    const V3 ultima = ordine.tappe.back().p;
    const int i = scopo_aperto();
    auto gira = [&] {
        const double g = z.t / 40;
        return vai(ultima + V3{1400 * std::cos(g), 1400 * std::sin(g), 0}, ultima.z, 0.80 * vmax);
    };
    if (i < 0) return gira();
    const auto& q = ordine.scenario->scopi[S(i)];
    if (q.che == Meta::raggiungi) return vai(q.p, ultima.z, 0.90 * vmax);
    if (q.che == Meta::rifornisci) {               // bassi, contro la meta; chi la manca torna indietro
        const double l = piano(q.p, v.pos), e = piano(cadrebbe(z), q.p);
        pilota_.scesa = 6;
        if (e < 0.55 * q.raggio && z.alto(v.pos) < 420) tira_la_leva(z);
        if (l < 500 && giro_ == 0) giro_ = 1;
        if (l > 1500) giro_ = 0;
        const V3 meta = giro_ ? v.pos + unita(V3{v.vel.x, v.vel.y, 0}) * 1500 : q.p;
        return vai(meta, l < 3500 ? 260.0 : ultima.z, 0.75 * vmax);
    }
    if (q.che == Meta::abbatti || q.che == Meta::proteggi) {
        const int c = corpo_cercato(z, q);
        if (c < 0) return gira();
        const auto& b = z.corpi[S(c)];
        if (q.che == Meta::abbatti || q.cosa) return vai(b.pos + b.vel * 10, b.pos.z + 150, 60);
        Volante finto;
        finto.p = pilota_;
        const Comandi k = segue(z, finto, v, b, {-60, 70, 90});
        return pilota_ = finto.p, k;
    }
    if (q.che != Meta::distruggi) return gira();
    int colpi = 0;
    for (const auto& a : v.armi) colpi += a.mobile || !a.serve() ? 0 : a.colpi;
    if (colpi == 0 && v.bombe == 0 && v.razzi_su() == 0 && z.cadute.empty()) return a_casa = true, dillo("niente più con cui colpire: si torna"), gira();
    const auto& r = ordine.scenario->robe[S(q.chi)];
    const V3 b = pezzo_vicino(z, q.chi);
    pilota_.scesa = 9;
    if (r.che == Che::pallone) {
        pilota_.quota = b.z + 330;
        if (piano(b, v.pos) > 1000) return pilota_.prua = std::atan2(b.y - v.pos.y, b.x - v.pos.x), pilota_.velocita = 60, pilota_.comanda(v);
        Comandi c = pilota_.mitraglia(v, b + V3{0, 0, 1.5} - z.meteo.vento_a(z.alto(b)) * (v.razzi_su() > 0 ? 1.4 : 0.3), 330);
        return c.bombe = v.razzi_su() > 0 && c.fuoco && norma(b - v.pos) < 235, c;
    }
    if (v.bombe > 0) return bombarda(v, z, b, r.che == Che::ponte ? unita(V3{r.b.x - r.p.x, r.b.y - r.p.y, 0}) : V3{std::cos(r.prua), std::sin(r.prua), 0});
    const double l = piano(b, v.pos);
    pilota_.quota = 330 + std::max(0.0, l - 1400) * 0.11;
    if (l > 1100) return pilota_.prua = std::atan2(b.y - v.pos.y, b.x - v.pos.x), pilota_.velocita = 0.95 * vmax, pilota_.comanda(v);
    return pilota_.quota = 330, pilota_.mitraglia(v, b + V3{0, 0, 1.0}, 460);
}

}  // namespace kots
