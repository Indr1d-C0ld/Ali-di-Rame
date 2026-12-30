// La memoria dei nostri colpi a segno. Non tocca niente: legge quello che la fisica ha appena fatto.

#include "nucleo/raggi.hpp"

#include <algorithm>

#include "nucleo/campo.hpp"
#include "nucleo/mezzo.hpp"
#include "nucleo/uomo.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Membro TUTTI_I_MEMBRI[]{Membro::testa, Membro::collo, Membro::torace, Membro::addome, Membro::braccio, Membro::avambraccio, Membro::mano, Membro::coscia, Membro::gamba, Membro::piede};

void stato(Radiografia::Corpo& c, const Pilota& u, std::size_t da, bool era_vivo) {
    for (std::size_t i = da; i < u.lesioni.size(); ++i) c.ferite.push_back(u.lesioni[i]);
    if (era_vivo && !u.vivo) c.morto = true, c.causa = u.causa;
    c.sangue = u.sangue, c.emorragia = u.emorragia, c.coscienza = u.coscienza;
}
}  // namespace

Radiografia& Raggi::lastra(double t, Radiografia::Che che, int numero) {
    for (std::size_t i = lastre.size(); i-- > 0 && t - lastre[i].ultimo < Radiografia::INSIEME;)
        if (lastre[i].che == che && lastre[i].numero == numero) return lastre[i];
    if (lastre.size() >= 60) {     // se ne vanno prima quelle dove non si è fatto male nessuno
        auto k = std::find_if(lastre.begin(), lastre.end(), [](const Radiografia& r) { return r.corpi.empty(); });
        lastre.erase(k == lastre.end() ? lastre.begin() : k);
    }
    Radiografia r;
    r.che = che, r.numero = numero, r.t = r.ultimo = t;
    lastre.push_back(std::move(r)), ++fatte;
    return lastre.back();
}

void Raggi::aggiungi(Radiografia& r, double t, const Colpo& c, double v, std::vector<Attraversato> tratti) {
    r.ultimo = t, ++r.colpi;
    if (r.vie.size() >= Radiografia::VIE) r.vie.erase(r.vie.begin());
    r.vie.push_back({std::move(tratti), c.tipo, c.massa, v, 0.5 * c.massa * v * v, t});
}

Raggi::Prima Raggi::guarda(const Velivolo& v) {
    Prima p;
    for (int k = 0; k < Velivolo::POSTI; ++k) p.ferite[S(k)] = v.uomo(k).lesioni.size(), p.vivo[S(k)] = v.uomo(k).vivo;
    return p;
}

void Raggi::colpo(double t, const Velivolo& v, const Colpo& c, const Prima& p) {
    if (v.strada.empty()) return;
    Radiografia& r = lastra(t, Radiografia::Che::aereo, v.numero);
    if (r.nome.empty()) r.nome = v.scheda().nome, r.carico = v.scheda().carico, r.aggiunta = v.scheda().arma_in_piu() && v.scheda().aggiunta;
    for (const auto& q : v.strada) {
        if (q.parte < 0) continue;
        auto k = std::find_if(r.pezzi.begin(), r.pezzi.end(), [&](const Radiografia::Pezzo& x) { return x.parte == q.parte; });
        if (k == r.pezzi.end()) r.pezzi.push_back({q.parte, v.parti[S(q.parte)].nome, 0, 0, q.sorte, v.parti[S(q.parte)].tipo == Tipo::corpo}), k = r.pezzi.end() - 1;
        k->J += static_cast<double>(q.J), ++k->volte;
        if (q.sorte != Sorte::passa) k->sorte = q.sorte;
    }
    std::stable_sort(r.pezzi.begin(), r.pezzi.end(), [](const Radiografia::Pezzo& a, const Radiografia::Pezzo& b) { return a.J > b.J; });
    for (int k = 0; k < Velivolo::POSTI; ++k) {
        const Pilota& u = v.uomo(k);
        if (!u.presente || u.lesioni.size() <= p.ferite[S(k)]) continue;
        auto q = std::find_if(r.corpi.begin(), r.corpi.end(), [&](const Radiografia::Corpo& x) { return x.posto == k; });
        if (q == r.corpi.end()) r.corpi.push_back({}), q = r.corpi.end() - 1, q->posto = k, q->chi = v.nome_uomo(k);
        q->membri.clear();
        for (const auto& x : v.parti)
            if (x.tipo == Tipo::corpo && x.posto == k) q->membri.push_back({x.membro, x.lato, assi_membro(x), perduto(u, x.membro, x.lato)});
        stato(*q, u, p.ferite[S(k)], p.vivo[S(k)]);
    }
    aggiungi(r, t, c, norma(c.v - v.vel), v.strada);
}

void Raggi::colpo(double t, const Mezzo& m, const Colpo& c, const std::vector<Attraversato>& tratti) {
    if (tratti.empty()) return;
    Radiografia& r = lastra(t, Radiografia::Che::mezzo, m.numero);
    if (r.nome.empty()) r.nome = m.scheda().nome;
    for (const auto& q : tratti) {
        if (q.parte < 0) continue;
        auto k = std::find_if(r.pezzi.begin(), r.pezzi.end(), [&](const Radiografia::Pezzo& x) { return x.parte == q.parte; });
        if (k == r.pezzi.end()) r.pezzi.push_back({q.parte, m.pezzi[S(q.parte)].nome, 0, 0, q.sorte, false}), k = r.pezzi.end() - 1;
        k->J += static_cast<double>(q.J), ++k->volte;
        if (q.sorte != Sorte::passa) k->sorte = q.sorte;
    }
    std::stable_sort(r.pezzi.begin(), r.pezzi.end(), [](const Radiografia::Pezzo& a, const Radiografia::Pezzo& b) { return a.J > b.J; });
    // un colpo resta dentro un mezzo per più di un passo: è sempre lo stesso, e la sua strada continua
    if (!r.vie.empty()) {
        auto& w = r.vie.back();
        if (t - w.quando < 0.007 && w.massa == c.massa && !w.tratti.empty() && norma(w.tratti.back().a - tratti.front().da) < 2.6 && w.tratti.size() < 40) {
            w.tratti.insert(w.tratti.end(), tratti.begin(), tratti.end()), w.quando = r.ultimo = t;
            return;
        }
    }
    aggiungi(r, t, c, norma(c.v - m.vel), tratti);
}

void Raggi::colpo(double t, const Uomo& u, const Colpo& c, std::size_t ferite, bool vivo) {
    if (u.corpo.lesioni.size() <= ferite) return;
    Radiografia& r = lastra(t, Radiografia::Che::uomo, u.numero);
    if (r.nome.empty()) r.nome = u.chi();
    if (r.corpi.empty()) r.corpi.push_back({}), r.corpi[0].posto = -1, r.corpi[0].chi = u.chi();
    auto& q = r.corpi[0];
    q.membri.clear();
    const V3 o = u.centro();       // l'uomo si muove: i suoi assi restano quelli del mondo, l'origine è lui
    for (Membro m : TUTTI_I_MEMBRI)
        for (int l : {1, -1}) {
            const bool doppio = m >= Membro::braccio;
            if (!doppio && l < 0) continue;
            AssiMembro f = u.telaio(m, doppio ? l : 0);
            f.c -= o, q.membri.push_back({m, doppio ? l : 0, f, perduto(u.corpo, m, l)});
        }
    stato(q, u.corpo, ferite, vivo);
    aggiungi(r, t, c, norma(c.v - u.vel), {});
}

void Raggi::colpo(double t, const Cosa& o, int quale, const Colpo& c, const Lesione& l, bool era) {
    const Bestia& b = o.ferite[S(quale)];
    Radiografia& r = lastra(t, Radiografia::Che::bestia, static_cast<int>(o.seme % 100000u) * 10 + quale);
    if (r.nome.empty()) r.nome = b.mulo ? "un mulo da soma" : o.tipo == Arredo::filare ? "un cavallo al filare" : "un cavallo da tiro";
    if (r.corpi.empty()) r.corpi.push_back({}), r.corpi[0].posto = -2, r.corpi[0].chi = r.nome;
    auto& q = r.corpi[0];
    q.ferite.push_back(l), q.sangue = b.sangue, q.emorragia = b.emorragia, q.coscienza = b.coscienza;
    if (era && !b.vivo) q.morto = true, q.causa = b.causa;
    aggiungi(r, t, c, norma(c.v), {});
}

void Raggi::segui(double t, const std::deque<Velivolo>& corpi, const std::vector<Uomo>& uomini) {
    for (auto& r : lastre)
        for (auto& c : r.corpi) {
            if (c.morto || c.posto < -1 || t - r.t > 1800) continue;
            const Pilota* u = nullptr;
            if (c.posto < 0) { for (const auto& x : uomini) if (x.numero == r.numero) u = &x.corpo; }
            else for (const auto& v : corpi) if (v.numero == r.numero && v.uomo(c.posto).presente) u = &v.uomo(c.posto);
            if (u) c.sangue = u->sangue, c.emorragia = u->emorragia, c.coscienza = u->coscienza;
            if (u && !u->vivo) c.morto = true, c.causa = u->causa, c.dopo = t - r.t;
        }
}

}  // namespace kots
