// Chi porta granate e pane: di notte le file di carri dai depositi alle batterie, sulle strade della carta; i treni fino alle ultime stazioni fuori tiro.
// Le strade maestre vengono dalla carta; orari, passo e quanti carri sono stime [S], docs/ricerca/34_guerra_a_terra.md.

#include <algorithm>
#include <cmath>
#include <queue>

#include "nucleo/clima.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano_(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }

struct Rete {                          // le strade della carta come maglia: un nodo ogni duecento metri, e dove due si incontrano si passa dall'una all'altra
    struct Ramo { int a; double l; };
    std::vector<V3> n;
    std::vector<std::vector<Ramo>> r;
    static const Rete& strade() {
        static const Rete R = [] {
            Rete q;
            for (const auto& s : Teatro::piave().strade) {
                int prima = -1;
                auto metti = [&](V3 p) {
                    q.n.push_back(p), q.r.emplace_back();
                    const int i = static_cast<int>(q.n.size()) - 1;
                    if (prima >= 0) { const double l = piano_(q.n[S(prima)], p); q.r[S(prima)].push_back({i, l}), q.r[S(i)].push_back({prima, l}); }
                    prima = i;
                };
                for (std::size_t i = 0; i < s.n.size(); ++i) {
                    const V3 b{s.n[i].x, s.n[i].y, 0};
                    if (i) { const V3 a{s.n[i - 1].x, s.n[i - 1].y, 0}; const int k = static_cast<int>(piano_(a, b) / 200); for (int j = 1; j <= k; ++j) metti(a + (b - a) * (static_cast<double>(j) / (k + 1))); }
                    metti(b);
                }
            }
            for (std::size_t i = 0; i < q.n.size(); ++i)
                for (std::size_t j = i + 2; j < q.n.size(); ++j)
                    if (std::abs(q.n[i].x - q.n[j].x) < 160 && piano_(q.n[i], q.n[j]) < 160) { const double l = piano_(q.n[i], q.n[j]) + 1; q.r[i].push_back({static_cast<int>(j), l}), q.r[j].push_back({static_cast<int>(i), l}); }
            return q;
        }();
        return R;
    }
    int vicino(V3 p, double entro) const {
        int m = -1;
        for (std::size_t i = 0; i < n.size(); ++i) if (const double d = piano_(n[i], p); d < entro) entro = d, m = static_cast<int>(i);
        return m;
    }
    // Da un punto a tutti gli altri, senza passare dalla parte del nemico né sotto le sue mitragliatrici
    std::vector<int> da(int s, bool nostra, std::vector<double>& d) const {
        const Teatro& te = Teatro::piave();
        d.assign(n.size(), 1e18);
        std::vector<int> prima(n.size(), -1);
        std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> q;
        d[S(s)] = 0, q.push({0, s});
        while (!q.empty()) {
            const auto [l, i] = q.top();
            q.pop();
            if (l > d[S(i)] || l > 26000) continue;
            for (const Ramo& a : r[S(i)]) {
                if (l + a.l >= d[S(a.a)]) continue;
                const double f = te.dal_fronte(n[S(a.a)].x, n[S(a.a)].y);
                if ((f > 0) != nostra || std::abs(f) < 1100) continue;
                d[S(a.a)] = l + a.l, prima[S(a.a)] = i, q.push({l + a.l, a.a});
            }
        }
        return prima;
    }
};
}  // namespace

double Convoglio::lungo() const {
    double l = 0;
    for (std::size_t i = 0; i + 1 < via.size(); ++i) l += piano_(via[i], via[i + 1]);
    return l;
}
V3 Convoglio::a(double s, double* prua) const {
    if (via.size() < 2) return via.empty() ? V3{} : via[0];
    for (std::size_t i = 0; i + 1 < via.size(); ++i) {
        const double l = piano_(via[i], via[i + 1]);
        if (s > l && i + 2 < via.size()) { s -= l; continue; }
        const V3 u = unita(via[i + 1] - via[i]);
        if (prua) *prua = std::atan2(u.y, u.x);
        return via[i] + u * std::clamp(s, 0.0, l);
    }
    return via.back();
}
double Convoglio::posto() const { return treno ? 9.8 : motori ? 21.0 : sella == Sella::bici ? 27.0 : sella != Sella::piedi ? 18.0 : fanti ? 9.5 : 13.5; }
double Convoglio::arriva() const { return parte + lungo() / vel / 3600; }

namespace guerra {
std::vector<V3> strada(V3 da, V3 a) {
    const Rete& rete = Rete::strade();
    const int s = rete.vicino(da, 900), m = rete.vicino(a, 900);
    if (s < 0 || m < 0 || s == m) return {da, a};
    std::vector<double> d(rete.n.size(), 1e18);
    std::vector<int> dopo(rete.n.size(), -1);
    std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> q;
    d[S(m)] = 0, q.push({0, m});                       // dalla fine all'inizio: poi si legge in avanti
    while (!q.empty()) {
        const auto [l, i] = q.top();
        q.pop();
        if (i == s) break;
        if (l > d[S(i)]) continue;
        for (const auto& r : rete.r[S(i)]) if (l + r.l < d[S(r.a)]) d[S(r.a)] = l + r.l, dopo[S(r.a)] = i, q.push({l + r.l, r.a});
    }
    if (d[S(s)] > 3 * piano_(da, a) + 2000) return {da, a};
    std::vector<V3> v;
    for (int i = s; i >= 0; i = dopo[S(i)]) v.push_back(rete.n[S(i)]);
    return v.size() < 2 ? std::vector<V3>{da, a} : v;
}

std::vector<Convoglio> convogli(const Linee& t, int g, std::uint64_t seme) {
    std::vector<Convoglio> r;
    const Teatro& te = Teatro::piave();
    const Rete& rete = Rete::strade();
    const double notte = tramonto_di(g), alba = alba_di(g);
    std::vector<double> d;
    for (const auto& dep : t.v) {
        if (!dep.deposito || dep.scorta < 500) continue;
        Casuale k(seme * 5915587277ull + static_cast<std::uint64_t>(dep.chi) * 1500450271ull + static_cast<std::uint64_t>(g) * 3267000013ull);
        std::vector<const Postazione*> clienti;
        double serve = 0;
        for (const auto& b : t.v) if (!b.deposito && b.da == dep.chi && !b.finta) clienti.push_back(&b), serve += (b.piena() - b.scorta) * b.quanti + guerra::razione(g, b.nostra) * b.in_piedi();
        const int s = rete.vicino(dep.p, 2500);
        if (clienti.empty() || s < 0 || serve < 30) continue;
        const auto prima = rete.da(s, dep.nostra, d);
        const bool lotta = guerra::razione(g, dep.nostra) > 14;
        const int file = std::clamp(static_cast<int>(serve / 900 + 0.5), 1, lotta ? 9 : 2);       // una fila di dieci carri porta novecento granate da campagna [S]
        for (int f = 0; f < file; ++f) {
            const Postazione& b = *clienti[static_cast<std::size_t>(k.uniforme() * static_cast<double>(clienti.size()))];
            const double ore = k.uniforme(), dado = k.uniforme(), quanti = k.uniforme();
            int m = -1;
            double meglio = 2600;
            for (std::size_t i = 0; i < rete.n.size(); ++i) if (d[i] < 1e17) if (const double l = piano_(rete.n[i], b.p); l < meglio) meglio = l, m = static_cast<int>(i);
            if (m < 0 || d[S(m)] < 700) continue;
            Convoglio c;
            c.da = dep.chi, c.a_chi = b.chi, c.nostra = dep.nostra, c.motori = dep.nostra && dado < 0.4;
            for (int i = m; i >= 0; i = prima[S(i)]) c.via.push_back(rete.n[S(i)]);
            std::reverse(c.via.begin(), c.via.end());
            c.vel = c.motori ? 3.2 : 1.25, c.carri = std::clamp(static_cast<int>(serve / file / (c.motori ? 160 : 90) * (0.6 + 0.8 * quanti)), 3, c.motori ? 8 : 12);
            c.colpi = c.carri * (c.motori ? 160 : 90);
            // di notte, perché di giorno la strada la vedono i palloni; quando si combatte non si può aspettare
            const double via_ = c.lungo() / c.vel / 3600;
            if (lotta && dado * 7 - std::floor(dado * 7) < 0.45) c.parte = misto(alba, notte - 1, ore);
            else if (ore < 0.6) c.parte = notte + 0.25 + ore / 0.6 * 3.2;
            else c.parte = std::max(0.1, alba - 0.4 - via_ - (ore - 0.6) / 0.4 * 2.6);
            r.push_back(c);
            Convoglio q = c;                              // scaricato, si torna: vuoti e un po' più svelti
            std::reverse(q.via.begin(), q.via.end()), q.parte = c.arriva() + 0.6, q.vel *= 1.12, q.vuoto = true, q.colpi = 0;
            if (q.parte < 23.8) r.push_back(std::move(q));
        }
    }
    // --- la fanteria. Nei giorni delle due battaglie marcia anche col sole: verso i ponti, e di là dal fiume. Quando, quanti e per quali strade è una stima [S]
    const int giu = giorno_di(1918, 6, 15), ott = giorno_di(1918, 10, 24), fine = giorno_di(1918, 11, 3);
    const bool solstizio = g >= giu && g <= giu + 8, veneto = g >= ott && g <= fine;
    if (solstizio || veneto) {
        Casuale k(seme * 2860486313ull + static_cast<std::uint64_t>(g) * 15485863ull);
        auto colonna = [&](bool nostra, const V3& meta, const Passerella* ponte, int quante) {
            int s = -1;
            double meglio = 3800;
            for (std::size_t i = 0; i < rete.n.size(); ++i) {
                const double f = te.dal_fronte(rete.n[i].x, rete.n[i].y);
                if ((f > 0) != nostra || std::abs(f) < 1100) continue;
                if (const double l = piano_(rete.n[i], meta); l < meglio) meglio = l, s = static_cast<int>(i);
            }
            if (s < 0) return;
            const auto prima = rete.da(s, nostra, d);
            std::vector<int> da;
            for (std::size_t i = 0; i < rete.n.size(); ++i) if (d[i] > 4000 && d[i] < 9000) da.push_back(static_cast<int>(i));
            if (da.empty()) return;
            for (int q = 0; q < quante; ++q) {
                Convoglio c;
                c.nostra = nostra, c.fanti = true, c.da = 7000 + s, c.a_chi = ponte ? 1 : 0;
                for (int i = da[S(static_cast<int>(k.uniforme() * static_cast<double>(da.size())))]; i >= 0; i = prima[S(i)]) c.via.push_back(rete.n[S(i)]);
                if (ponte) {
                    const V3 u = unita(ponte->b - ponte->a);
                    c.via.push_back(ponte->a - u * 40), c.via.push_back(ponte->a), c.via.push_back(ponte->b), c.via.push_back(ponte->b + u * 420);
                }
                c.vel = 1.25, c.carri = 8 + static_cast<int>(k.uniforme(0, 13)), c.parte = misto(alba - 1.5, notte - 1.5, (q + k.uniforme()) / quante);
                r.push_back(std::move(c));
            }
        };
        for (std::size_t i = 0; i < passaggi().size(); ++i) {
            const Passerella& p = passaggi()[i];
            if (aperta(t, static_cast<int>(i), g) && (p.gettata(g, 20) || p.retta.empty())) colonna(p.nostro, p.a, &p, 7);
        }
        for (int i = 0; i < 5; ++i) {                     // rincalzi, senza passare il fiume; dopo il 30 ottobre, di là, chi si ritira
            const V3 q = t.linea.punto(8000 + 11000.0 * i + 4000 * k.uniforme());
            colonna(true, q, nullptr, 1);
            if (solstizio || g < ott + 6) colonna(false, q, nullptr, 1);
        }
        if (veneto && g >= ott + 6) {                     // sulle strade di là dal Piave: davanti chi si ritira, dietro chi lo insegue
            std::vector<double> suo(rete.n.size());       // quanto dista dalla linea di oggi: positivo di qua, negativo di là
            for (std::size_t i = 0; i < suo.size(); ++i) suo[i] = te.dal_fronte(rete.n[i].x, rete.n[i].y) < -1100 ? t.linea.dal(rete.n[i].x, rete.n[i].y) : 0;
            for (const bool insegue : {false, true}) {
                const double lato = insegue ? 1 : -1;
                std::vector<int> capi;
                for (std::size_t i = 0; i < suo.size(); ++i) if (suo[i] * lato > 900 && suo[i] * lato < 5000) capi.push_back(static_cast<int>(i));
                for (int prova = 0, fatte = 0; prova < 40 && fatte < (insegue ? 7 : 11) && !capi.empty(); ++prova) {
                    const int s = capi[S(static_cast<int>(k.uniforme() * static_cast<double>(capi.size())))];
                    const auto prima = rete.da(s, false, d);
                    int lontano = -1;                     // l'altro capo, più indietro; e la strada non deve passare la linea
                    for (std::size_t j = 0; j < rete.n.size(); ++j) {
                        if (d[j] < 3500 || d[j] > 13000 || suo[j] * lato < suo[S(s)] * lato + 2000 || (lontano >= 0 && d[j] < d[S(lontano)])) continue;
                        bool passa = true;
                        for (int q = static_cast<int>(j); q >= 0 && passa; q = prima[S(q)]) passa = suo[S(q)] * lato > 600;
                        if (passa) lontano = static_cast<int>(j);
                    }
                    if (lontano < 0) continue;
                    Convoglio c;
                    c.nostra = insegue, c.fanti = true, c.da = 7500 + s;
                    for (int j = lontano; j >= 0; j = prima[S(j)]) c.via.push_back(rete.n[S(j)]);
                    if (!insegue) std::reverse(c.via.begin(), c.via.end());
                    c.vel = 1.15, c.carri = 10 + static_cast<int>(k.uniforme(0, 11)), c.parte = misto(alba - 1, notte - 1, k.uniforme());
                    r.push_back(std::move(c)), ++fatte;
                }
            }
        }
        // le ondate: dove la linea si è mossa, chi avanza le va davanti a balzi
        for (int i = 2; i < Linea::NODI && g <= ott + 6; i += 3) {      // poi non c'è più una linea da attaccare: si insegue
            const double m = i * Linea::PASSO, a = t.linea.avanti_a(m);
            const bool nostra = veneto || (solstizio && g >= giu + 3 && k.uniforme() < 0.7);
            if (std::abs(a) < 250 || (veneto && a < 0) || (solstizio && a > 0)) continue;
            const V3 da = t.linea.punto(m, nostra ? -260 : 260), al = t.linea.punto(m, nostra ? 330 : -330);
            for (int q = 0; q < 3; ++q) {
                Convoglio c;
                c.nostra = nostra, c.fanti = c.sparsi = true, c.via = {da, al}, c.vel = 1.0, c.carri = 8, c.da = 9000 + i, c.parte = misto(alba, notte - 0.5, (q + k.uniforme()) / 3);
                r.push_back(std::move(c));
            }
        }
    }
    // --- chi va su due ruote. I portaordini, tutti i giorni; i ciclisti a giugno come riserva e, dal 30 ottobre, davanti a tutti; dossier 60. Dadi loro: il resto della giornata non cambia
    {
        Casuale k(seme * 1299709ull + static_cast<std::uint64_t>(g) * 104729ull + 60);
        const bool rotta_ = veneto && g >= ott + 6;
        std::vector<int> capi;
        std::vector<double> suo(rete.n.size());
        for (std::size_t i = 0; i < suo.size(); ++i) {
            const double f = te.dal_fronte(rete.n[i].x, rete.n[i].y), l = t.linea.mossa() ? t.linea.dal(rete.n[i].x, rete.n[i].y) : f;
            suo[i] = (f > 0) == !rotta_ && std::abs(f) > 1100 ? l : 0;      // di là dal fiume soltanto quando si insegue
        }
        for (std::size_t i = 0; i < suo.size(); ++i) if (suo[i] > 1500 && suo[i] < 4500) capi.push_back(static_cast<int>(i));
        // da dietro (fino a `lungi` metri di strada) verso la linea
        auto corsa = [&](Sella sella, int carri, double vel, double lungi, double parte, std::int64_t chi) {
            for (int prova = 0; prova < 12 && !capi.empty(); ++prova) {
                const int s = capi[S(static_cast<int>(k.uniforme() * static_cast<double>(capi.size())))];
                const auto prima = rete.da(s, !rotta_, d);
                int lontano = -1;
                for (std::size_t j = 0; j < rete.n.size(); ++j) {
                    if (d[j] < 3000 || d[j] > lungi || suo[j] < suo[S(s)] + 1500 || (lontano >= 0 && d[j] < d[S(lontano)])) continue;
                    bool passa = true;
                    for (int q = static_cast<int>(j); q >= 0 && passa; q = prima[S(q)]) passa = suo[S(q)] > 900;
                    if (passa) lontano = static_cast<int>(j);
                }
                if (lontano < 0) continue;
                Convoglio c;
                c.nostra = c.fanti = true, c.sella = sella, c.carri = carri, c.vel = vel, c.da = chi + s, c.parte = parte;
                for (int j = lontano; j >= 0; j = prima[S(j)]) c.via.push_back(rete.n[S(j)]);
                r.push_back(c);
                if (sella != Sella::moto) return;
                Convoglio q = c;                          // consegnato il plico, aspetta la risposta e torna
                std::reverse(q.via.begin(), q.via.end()), q.parte = c.arriva() + k.uniforme(0.1, 0.5);
                if (q.parte < 23.8) r.push_back(std::move(q));
                return;
            }
        };
        const bool lotta = guerra::razione(g, true) > 14 || solstizio || veneto;
        for (int i = 0, n = lotta ? 16 : 6; i < n; ++i) corsa(Sella::moto, 1, k.uniforme(8.5, 11.5), 14000, misto(alba - 1, notte + 1, (i + k.uniforme()) / n), 9500);
        if ((g >= giu + 2 && g <= giu + 8) || rotta_)
            for (int i = 0, n = rotta_ ? 5 : 3; i < n; ++i) corsa(Sella::bici, 9 + static_cast<int>(k.uniforme(0, 2)), 3.9, 16000, misto(alba - 0.5, notte - 1, (i + k.uniforme()) / n), 9600);
        if (rotta_) for (int i = 0; i < 2; ++i) corsa(Sella::mitraglia, 3, 6.5, 16000, misto(alba, notte - 1, (i + k.uniforme()) / 2), 9700);
    }
    // --- i treni: ogni linea, da ciascuna delle due parti, fino a sette chilometri dalla linea
    for (std::size_t f = 0; f < te.ferrovie.size(); ++f) {
        std::vector<V3> n;
        for (const auto& x : te.ferrovie[f].n) {
            const V3 b{x.x, x.y, 0};
            if (!n.empty()) { const V3 a = n.back(); const int k = static_cast<int>(piano_(a, b) / 500); for (int j = 1; j <= k; ++j) n.push_back(a + (b - a) * (static_cast<double>(j) / (k + 1))); }
            n.push_back(b);
        }
        for (const bool nostra : {true, false}) {
            std::size_t da = 0, a = 0;                      // il tratto più lungo che si possa correre
            for (std::size_t i = 0; i < n.size();) {
                std::size_t j = i;
                for (; j < n.size(); ++j) if (const double q = te.dal_fronte(n[j].x, n[j].y); (q > 0) != nostra || std::abs(q) < 7000 || std::abs(q) > 45000) break;
                if (j - i > a - da) da = i, a = j;
                i = std::max(j, i + 1);
            }
            if (a - da < 8) continue;
            Convoglio c;
            c.treno = true, c.nostra = nostra, c.vel = 7.5;
            c.via.assign(n.begin() + static_cast<std::ptrdiff_t>(da), n.begin() + static_cast<std::ptrdiff_t>(a));
            if (std::abs(te.dal_fronte(c.via.front().x, c.via.front().y)) < std::abs(te.dal_fronte(c.via.back().x, c.via.back().y))) std::reverse(c.via.begin(), c.via.end());
            Casuale k(seme * 1000003 + f * 7001 + static_cast<std::uint64_t>(g) * 911 + nostra);
            const int corse = static_cast<int>((nostra ? 5 : 3) * (guerra::razione(g, nostra) > 14 ? 1.6 : 1.0) + k.uniforme());
            for (int i = 0; i < corse; ++i) {
                Convoglio q = c;
                q.parte = 24.0 * (i + k.uniforme(0.1, 0.9)) / corse, q.carri = 8 + static_cast<int>(k.uniforme(0, 9)), q.colpi = q.carri * 420, q.vuoto = i % 2;
                if (q.vuoto) std::reverse(q.via.begin(), q.via.end()), q.colpi = 0;
                r.push_back(std::move(q));
            }
        }
    }
    // chi si troverebbe la linea di traverso non parte
    if (t.linea.mossa()) std::erase_if(r, [&](const Convoglio& c) { return !c.sparsi && !(c.fanti && c.a_chi) && std::any_of(c.via.begin(), c.via.end(), [&](V3 p) { return t.linea.dal(p.x, p.y) * (c.nostra ? 1 : -1) < 600; }); });
    std::sort(r.begin(), r.end(), [](const Convoglio& a, const Convoglio& b) { return a.parte < b.parte; });
    return r;
}

}  // namespace guerra
}  // namespace kots
