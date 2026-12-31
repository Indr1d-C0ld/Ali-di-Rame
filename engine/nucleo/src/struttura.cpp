// Struttura: che cosa passa in ogni giunto, che cosa cede, che cosa si stacca. Più la taratura delle resistenze dai limiti della scheda.

#include <algorithm>
#include <cstdio>

#include "nucleo/velivolo.hpp"

namespace kots {

namespace {
constexpr double PRESA = 0.88;      // parte del momento che i tiranti sani tolgono al longherone
constexpr double PRESA_V = 0.52;    // parte del momento che la gamba esterna di un montante a V toglie allo sbalzo dell'ala alta [S]
constexpr double PUNTA = 0.18;      // quanto li carica di punta, in cambio
constexpr double SNERVA = 0.65;     // dell'abete: oltre questa parte della rottura non torna più com'era (35,2 su 54,5 MPa) [R44]
std::size_t S(int i) { return static_cast<std::size_t>(i); }
}  // namespace

void Velivolo::richieste() {
    static thread_local std::vector<V3> F, M;
    const std::size_t n = parti.size();
    F.assign(n, {}), M.assign(n, {});
    auto spec = [&](V3 r) { return acc_ + vett(wp_, r) + vett(w, vett(w, r)); };
    for (std::size_t i = 0; i < n; ++i) {
        const auto& p = parti[i];
        if (!p.attiva) continue;
        double m = p.massa;
        if (p.tipo == Tipo::serbatoio)
            for (const auto& t : serbatoi)
                if (t.parte == static_cast<int>(i)) m += t.kg;
        const V3 in = spec(p.cg - cg_) * -m;
        F[i] += p.f + in, M[i] += p.m + vett(p.cg, in);
    }
    for (std::size_t i = n; i-- > 1;) {
        const auto& p = parti[i];
        if (p.attiva && !sciolto(p)) F[S(p.genitore)] += F[i], M[S(p.genitore)] += M[i];
    }
    for (auto& c : cavi) c.tiro = 0;
    // Momento di un pannello diviso fra i longheroni; con uno solo, flessione e torsione
    struct Riparto { double a = 0, b = 0; bool due = true; };
    auto riparto = [&](int i, const SchedaAla& s) {
        const auto& p = parti[S(i)];
        const V3 m = M[S(i)] - vett(p.giunto.pos, F[S(i)]);
        const int l = p.lato != 0 ? p.lato : 1;
        const double flex = l * punto(m, p.ax), tor = -punto(m, p.ay), N = punto(F[S(i)], p.az);
        if (s.longheroni.size() == 1) return Riparto{flex, tor + N * (s.longheroni[0] - 0.35) * s.corda, false};
        const double d = (s.longheroni[1] - s.longheroni[0]) * s.corda, af = (s.longheroni[1] - 0.35) / (s.longheroni[1] - s.longheroni[0]);
        const double braccio = std::clamp(std::abs(N) > 50 ? std::abs(flex / N) : 0.8, 0.3, 1.6);
        return Riparto{flex * af + tor / d * braccio, flex * (1 - af) - tor / d * braccio, true};
    };
    for (std::size_t i = 0; i < n; ++i) {
        auto& p = parti[i];
        p.giunto.ra = p.giunto.rb = p.giunto.uso = 0;
        if (!p.attiva || sciolto(p)) continue;
        if (p.tipo == Tipo::ala && p.tratto >= 1) {
            const auto r = riparto(static_cast<int>(i), p.piano > 0 ? scheda_->superiore : scheda_->inferiore);
            p.giunto.ra = std::abs(r.a), p.giunto.rb = std::abs(r.b);
            // montanti a V: finché la gamba esterna c'è, lo sbalzo si appoggia; quando manca, il longherone fa tutto da solo
            if (const auto& su = scheda_->superiore; su.esterno_y > 0 && p.piano > 0 && p.tratto == 1)
                for (std::size_t t = 0; t < 2; ++t)
                    if (const int j = id.puntone[p.lato > 0 ? 0 : 1][t]; j >= 0 && parti[S(j)].attiva && !sciolto(parti[S(j)])) {
                        double& r_ = t == 0 ? p.giunto.ra : p.giunto.rb;
                        parti[S(j)].giunto.ra = PRESA_V * r_ / (su.esterno_y - su.montante_y), r_ *= 1 - PRESA_V;
                    }
        } else if (p.tipo != Tipo::ala || p.tratto < 0) {
            p.giunto.ra = norma(F[i]), p.giunto.rb = norma(M[i] - vett(p.giunto.pos, F[i]));
            if (p.tipo == Tipo::pala) p.giunto.ra = p.massa * 0.85 * motore_n(p.gruppo).raggio_elica * 0.5 * motore_n(p.gruppo).giri * motore_n(p.gruppo).giri, p.giunto.rb = 0;
        }
    }
    // la travatura, campata per campata: pannello, montanti in fondo, tiranti che lo incrociano
    const auto ys = scheda_->superiore.tratti();
    for (std::size_t k = 0; k < 2; ++k)
        for (std::size_t c_ = 0; c_ < S(scheda_->superiore.campate()); ++c_) {
            const int is = id.sup[k][c_], ii = id.inf[k][c_];
            const bool cs = parti[S(is)].attiva && !sciolto(parti[S(is)]), ci = parti[S(ii)].attiva && !sciolto(parti[S(ii)]);
            Riparto rs{}, ri{};
            if (cs) rs = riparto(is, scheda_->superiore);
            if (ci) ri = riparto(ii, scheda_->inferiore);
            const int lato = k == 0 ? 1 : -1;
            const double largo = ys[c_ + 1] - ys[c_];
            double presa[2]{};
            for (int t = 0; t < 2; ++t) {
                const double ms = cs ? (t == 0 ? rs.a : rs.b) : 0, mi = ci ? (ri.due ? (t == 0 ? ri.a : ri.b) : 0.5 * ri.a) : 0, tot = ms + mi;
                const int im = id.montante[k][c_][S(t)];
                const bool mont = im >= 0 && parti[S(im)].attiva;
                const Fune serve = tot >= 0 ? Fune::volo : Fune::atterraggio;
                int sani = 0;
                double molle = 0;
                for (const auto& c : cavi) if ((c.tipo == serve || (c.asta && c.tipo == Fune::volo)) && c.lato == lato && c.trave == t && c.campata == static_cast<int>(c_) && c.integro) ++sani, molle += c.lento;
                const bool regge = sani > 0 && mont && cs && ci;
                // la campata esterna si aggrappa al piede del montante interno: senza quello tira a vuoto per metà
                const double quanta = c_ == 0 || (id.montante[k][c_ - 1][S(t)] >= 0 && parti[S(id.montante[k][c_ - 1][S(t)])].attiva) ? 1.0 : 0.5;
                presa[t] = regge ? PRESA * quanta * (1 - 0.30 * molle / sani) : 0.0;      // un tirante lento lascia lavorare il longherone
                if (!regge) continue;
                const double R = presa[t] * std::abs(tot) / largo;
                for (auto& c : cavi)
                    if ((c.tipo == serve || (c.asta && c.tipo == Fune::volo)) && c.lato == lato && c.trave == t && c.campata == static_cast<int>(c_) && c.integro) {
                        const V3 d = c.punti.back() - c.punti.front();
                        c.tiro = R * norma(d) / std::max(0.2, std::abs(d.z)) / sani;
                    }
                parti[S(im)].giunto.ra += R;
            }
            auto metti = [&](int i, const Riparto& r) {
                auto& g = parti[S(i)].giunto;
                auto d = [&](double m, double p) { return std::abs(m) * (1 - p + PUNTA * p); };
                if (r.due) g.ra = d(r.a, presa[0]), g.rb = d(r.b, presa[1]);
                else g.ra = d(r.a, 0.5 * (presa[0] + presa[1])), g.rb = std::abs(r.b) * (presa[0] + presa[1] > 1 ? 1.0 : 1.6);
            };
            if (cs) metti(is, rs);
            if (ci) metti(ii, ri);
        }
    // ala bassa a un longherone: vicino alla velocità limite la corda si torce e torna, e ogni volta torce di più
    if (trema > 0)
        for (std::size_t k = 0; k < 2; ++k)
            for (int j = 0; j < 2; ++j) {
                auto& p = parti[S(id.inf[k][S(j)])];
                if (p.attiva && !p.giunto.due) p.giunto.rb += trema * 1.35 * p.giunto.t * (0.5 + 0.5 * std::sin(trema_fase + (k ? PI : 0.0)));
            }
    // uso = richiesta su resistenza
    for (auto& p : parti) {
        if (!p.attiva || sciolto(p)) continue;
        auto& g = p.giunto;
        const double le = p.tipo == Tipo::ala || p.tipo == Tipo::montante || p.tipo == Tipo::pala || p.tipo == Tipo::fusoliera ? legno_ : 1.0;
        const double v0 = std::max(0.01, g.vivo[0] * misto(0.25, 1.0, p.sano) * le), v1 = std::max(0.01, g.vivo[1] * misto(0.25, 1.0, p.sano) * le);
        if (p.tipo == Tipo::ala && p.tratto >= 0) {
            g.uso = g.due ? std::max(g.ra / (g.m * v0), g.rb / (g.t * v1)) : std::max(g.ra / (g.m * v0), g.rb / (g.t * v0));
        } else {
            double k = v0;
            if (p.tipo == Tipo::ala && p.piano > 0) {   // il piano centrale sta su quattro montanti di cabana
                int c = 0;
                for (const auto& l : id.cabana)
                    for (int i : l) c += i >= 0 && parti[S(i)].attiva;
                k *= c >= 4 ? 1.0 : c == 3 ? 0.62 : c == 2 ? 0.30 : 0.05;
            }
            if (p.tipo == Tipo::asse && !scheda_->larga()) {   // l'asse sta su due gambe
                int c = 0;
                for (int i : id.gamba) c += i >= 0 && parti[S(i)].attiva && parti[S(i)].sano > 0.1;
                k *= c == 2 ? 1.0 : c == 1 ? 0.30 : 0.02;
            }
            g.uso = g.ra / (g.f * k) + g.rb / (g.m * k);
        }
        g.picco = std::max(g.picco, g.uso);
    }
}

void Velivolo::carichi(double dt, Ambiente* a, std::vector<Velivolo>* nuovi) {
    if (attivi_ == 1) return;   // un pezzo solo: niente giunti
    richieste();
    auto scrivi = [&](const std::string& s, Evento::Peso p) {
        if (a && a->cronaca) a->cronaca->scrivi(numero, s, p);
    };
    for (auto& c : cavi) {
        if (!c.integro) continue;
        for (int i : c.passa)
            if (i >= 0 && !parti[S(i)].attiva) c.integro = false;
        if (c.integro && c.tiro > c.limite) {   // quattro volte su cinque non è il filo a rompersi: si sfila dal suo attacco [R46]
            c.integro = false;
            scrivi(c.asta ? "si piega e cede il " + c.nome : "salta il " + c.nome + (static_cast<int>(c.punti.front().x * 1000 + c.punti.back().y * 7000) % 5 ? ": si sfila dall'attacco" : ": si spezza il filo"), Evento::Peso::danno);
        } else if (c.integro && !c.asta && c.tiro > 0.82 * c.limite) {
            const double prima = c.lento;
            c.lento = std::min(1.0, c.lento + dt * 0.9 * (c.tiro / c.limite - 0.82) / 0.18);
            if (prima < 0.35 && c.lento >= 0.35) scrivi("pende il " + c.nome + ": si è allungato", Evento::Peso::danno);
        }
    }
    // tela e superfici mobili oltre la velocità limite
    const double ecc = 0.5 * 1.225 * velocita * velocita / q_limite_;
    if (ecc > 0.80)
        for (const auto& t : strisce) {
            auto& p = parti[S(t.parte)];
            if (!p.attiva) continue;
            const double resta = (0.90 + 0.22 * std::fmod(p.giunto.m * 0.013, 1.0)) * (1 - 0.45 * (1 - p.tela)) * (1 - 0.012 * static_cast<double>(std::min<std::size_t>(20, p.fori.size())));
            if (ecc > resta && p.tela > 0) {
                const double prima = p.tela;
                p.tela = std::max(0.0, p.tela - dt * 2.2 * (ecc / resta - 1 + 0.08));
                if (prima > 0.85 && p.tela <= 0.85) scrivi("si strappa il rivestimento: " + p.nome, Evento::Peso::danno);
            }
            if (t.mobile >= 0 && ecc > 1.12) {
                auto& m = parti[S(t.mobile)];
                if (m.attiva) m.sano = std::max(0.0, m.sano - dt * 0.8 * (ecc - 1.12));
            }
        }
    // centine sottili: cedono prima dei longheroni, una alla volta, e l'ala resta attaccata ma porta meno [dossier 10 §4.1]
    if (const auto& c = scheda_->centine; c.tenuta > 0 && !rottame)
        for (auto& p : parti) {
            if (!p.attiva || p.tipo != Tipo::ala || p.tratto < 0 || p.lato == 0) continue;
            const double area = 4 * p.semi.x * p.semi.y, regge = c.tenuta * (p.piano > 0 && p.lato < 0 ? c.scarico : 1.0) * legno_ * misto(0.55, 1.0, p.tela) * (0.94 + 0.12 * std::fmod(p.giunto.m * 0.0173, 1.0));
            p.pressione = std::abs(punto(p.f, p.az)) / std::max(0.1, area) + 0.16 * 0.5 * 1.225 * velocita * velocita;      // la portanza, e l'aria che in picchiata piega le code sottili delle centine [S]
            const double u = p.pressione / regge;
            if (u < 0.90 || p.tela < 0.10) { p.cede = std::max(0.0, p.cede - 0.3 * dt); continue; }
            const double prima = p.cede;
            p.cede += dt * (u < 1 ? 1.5 * (u - 0.90) / 0.10 : 1.5 + 14 * (u - 1));
            if (p.tela > 0.97 && prima < 0.35 && p.cede >= 0.35 && tempo - avviso_ > 4) avviso_ = tempo, scrivi("scricchiolano le centine: " + p.nome, Evento::Peso::nota);
            if (p.cede < 1) continue;
            p.cede = 0.25;
            const double dove = std::fmod(p.giunto.t * 0.0191 + 7.31 * p.tela, 1.0) * 2 - 1;
            const bool prima_volta = p.tela > 0.90;
            p.tela = std::max(0.0, p.tela - 0.11);
            for (int k = 0; k < 3 && p.fori.size() < 96; ++k) {      // la tela si apre lungo la centina, dietro il longherone
                Foro f;
                f.u = static_cast<float>(-p.semi.x * (0.15 + 0.32 * k)), f.v = static_cast<float>(dove * 0.86 * p.semi.y), f.w = static_cast<float>(p.semi.z), f.sopra = true, f.segno = Segno::strappo, f.r = 0.045f, f.lungo = 3.2f;
                p.fori.push_back(f);
            }
            if (a) batti(Botta::Che::legno, static_cast<int>(&p - parti.data()), p.cg - p.ax * (0.4 * p.semi.x) + p.ay * (dove * 0.8 * p.semi.y), p.az, 2.5, *a);
            scrivi((prima_volta ? "cede una centina: " : "se ne va un'altra centina: ") + p.nome, prima_volta ? Evento::Peso::grave : Evento::Peso::danno);
        }
    if (a && !rottame && !scheda_->inferiore.longheroni.empty() && scheda_->inferiore.longheroni.size() == 1) {   // sbattimento: nasce verso l'85 % della velocità limite, prima se il longherone è ferito
        double debole = 1;
        for (const auto& l : id.inf) debole = std::min(debole, parti[S(l[0])].attiva ? parti[S(l[0])].giunto.vivo[0] * parti[S(l[0])].sano : 1.0);
        const double soglia = 0.70 * misto(0.35, 1.0, debole), prima = trema;
        trema = std::clamp(trema + dt * (ecc > soglia ? 0.9 * (ecc - soglia) + 1.1 * trema * (ecc - soglia) / 0.3 : -1.2), 0.0, 1.0), trema_fase += dt * 2 * PI * 13;
        if (prima < 0.05 && trema >= 0.05) scrivi("vibra l'ala inferiore: troppo veloce", Evento::Peso::grave);
    }
    int peggio = -1;
    double u = 1.0;
    for (std::size_t i = 0; i < parti.size(); ++i) {
        auto& p = parti[i];
        if (!p.attiva || sciolto(p) || p.tipo == Tipo::corpo) continue;
        auto& g = p.giunto;
        if (g.uso > SNERVA && p.tipo == Tipo::ala && p.tratto >= 0 && p.lato != 0) {   // oltre il limite elastico l'ala non torna: cede un poco più da una parte, e poi si vola storti
            const double era = std::abs(svergolata()), mio = 0.4 + 1.2 * std::fmod(g.m * 0.0137 + (p.lato > 0 ? 0.31 : 0.0), 1.0);
            p.svergola = std::clamp(p.svergola - (carico >= 0 ? 1 : -1) * dt * 0.013 * mio * (g.uso - SNERVA) / (1 - SNERVA), -0.045, 0.045);
            if (const double ora = std::abs(svergolata()); era < 0.005 && ora >= 0.005) scrivi("le ali non sono più pari: svergolate dalla richiamata", Evento::Peso::grave);
        }
        if (g.uso > 0.85 + (legno_ - 1) && p.tipo == Tipo::ala) {   // il legno che scricchiola perde fibre: quello umido avverte prima, quello secco tiene e poi schianta
            const double prima = g.vicino_;
            g.vicino_ += dt;
            g.vivo[0] -= dt * 0.05, g.vivo[1] -= dt * 0.05;
            if (prima < 0.10 && g.vicino_ >= 0.10) scrivi("scricchiola: " + p.nome, Evento::Peso::nota);
        }
        if (p.tipo == Tipo::motore && scheda_->difetti.castello_g > 0 && g.uso > 0.80) {   // un castello debole avverte tardi, e ogni volta tiene un poco meno
            const double prima = g.vicino_;
            g.vicino_ += dt, g.vivo[0] -= dt * 0.04;
            if (prima < 0.08 && g.vicino_ >= 0.08) scrivi("geme il castello del motore", Evento::Peso::danno);
        }
        for (std::size_t k = 0; k < 2; ++k)          // il legno ferito non guarisce: ogni richiamata apre un poco di più la spaccatura
            if (g.crepa[k] > 0.01 && g.uso > 0.40 && g.vivo[k] > 0.02) {
                const double via = dt * 0.10 * g.crepa[k] * std::pow(g.uso, 4) * (1 + 1.5 * motore_n(p.gruppo).batte * (p.tipo == Tipo::pala || p.tipo == Tipo::motore)), era = g.corsa_;
                g.vivo[k] = std::max(0.02, g.vivo[k] - via), g.crepa[k] = std::min(1.0, g.crepa[k] + 0.6 * via), g.corsa_ += via;
                if (p.tipo != Tipo::ala) p.sano = std::max(0.0, p.sano - via);
                if (era < 0.08 && g.corsa_ >= 0.08) scrivi("la spaccatura si allarga: " + p.nome, Evento::Peso::grave);
            }
        if (p.sano <= 0.02) g.uso = std::max(g.uso, 1.01);
        if (g.uso > u) u = g.uso, peggio = static_cast<int>(i);
    }
    // Il cerchio di legno dell'osservatore: lo consumano il vento sull'arma di traverso, le vibrazioni e le botte a terra. Nell'agosto 1918 due reparti ne persero in volo [dossier 18; i numeri sono S]
    if (const int k = id.cerchio; k >= 0 && a && nuovi && !rottame && parti[S(k)].attiva && peggio != k) {
        auto& p = parti[S(k)];
        double lato = 0;
        for (const auto& m : armi) if (m.mobile && parti[S(m.parte)].attiva) lato = std::abs(std::sin(m.giro));
        const double vento = 0.5 * 1.225 * velocita * velocita / 1000 * (0.42 + 0.58 * lato), regge = scheda_->cerchio_tiene * p.sano * (0.85 + 0.30 * std::fmod(p.giunto.m * 0.0191, 1.0)), prima = p.cede;
        p.cede = std::max(0.0, p.cede + dt * (0.16 * std::max(0.0, vento / regge - 1) + 0.012 * batte() + (a_terra ? 0.9 * std::max(0.0, std::abs(carico) - 3.4) : 0.0)));
        if (prima < 0.45 && p.cede >= 0.45) scrivi("il cerchio dell'osservatore si allenta", Evento::Peso::danno);
        if (p.cede >= 1) {
            spezza(k, *a, *nuovi, a_terra ? "strappato dalla botta" : "strappato dal vento");
            if (osservatore.presente && a->caso && a->caso->uniforme() < 0.45) ferita(id.torace2 >= 0 && a->caso->uniforme() < 0.3 ? id.torace2 : trova(a->caso->uniforme() < 0.5 ? "avambraccio destro dell'osservatore" : "braccio sinistro dell'osservatore"), a->caso->uniforme(60, 240), *a);
            return;
        }
    }
    if (peggio >= 0 && a && nuovi) {
        const auto& p = parti[S(peggio)];
        std::string perche;
        if (p.bruciato > 0.35) perche = "bruciato";
        else if (p.sano <= 0.02) perche = "distrutto";
        else if (p.tipo == Tipo::motore && motore_n(p.gruppo).sbilancio > 5e3) perche = "strappato dalle vibrazioni";
        else if (p.tipo == Tipo::motore && scheda_->difetti.castello_g > 0) perche = "cede il castello non rinforzato";
        else if (p.tipo == Tipo::ala && p.piano > 0 && p.tratto >= scheda_->superiore.campate() && scheda_->difetti.punte_g > 0) perche = "l'estremità si ripiega";
        else if (p.tipo == Tipo::ala && p.tratto == 0 && scheda_->difetti.attacchi_g > 0) perche = "cedono gli attacchi alla fusoliera";
        else if (p.tipo == Tipo::ala && p.giunto.rb / (p.giunto.t * std::max(0.01, p.giunto.vivo[p.giunto.due ? 1 : 0])) >= 0.98 * p.giunto.uso) perche = p.giunto.due ? "cede il longherone posteriore" : "cede in torsione";
        else if (p.tipo == Tipo::ala && p.tratto >= 0) perche = p.giunto.due ? "cede il longherone anteriore" : "cede il longherone";
        else perche = a_terra ? "ceduto nell'urto" : "ceduto per il carico";
        spezza(peggio, *a, *nuovi, perche);
    }
}

void Velivolo::spezza(int parte, Ambiente& a, std::vector<Velivolo>& nuovi, const std::string& perche) {
    if (!parti[S(parte)].attiva || sciolto(parti[S(parte)])) return;
    std::vector<bool> ramo(parti.size(), false);
    ramo[S(parte)] = true;
    for (std::size_t i = S(parte) + 1; i < parti.size(); ++i)
        if (parti[i].attiva && parti[i].genitore >= 0 && ramo[S(parti[i].genitore)]) ramo[i] = true;
    for (std::size_t i = 0; i < parti.size(); ++i)      // un montante senza più l'ala sopra non resta in piedi: lo strappo se lo porta via
        if (const auto& p = parti[i]; p.tipo == Tipo::montante && p.attiva && p.capo >= 0 && ramo[S(p.capo)]) ramo[i] = true;
    char g[64];
    std::snprintf(g, sizeof g, " (%.1f g, %.0f km/h)", carico, velocita * 3.6);
    if (a.cronaca) a.cronaca->scrivi(numero, "si stacca: " + parti[S(parte)].nome + ", " + perche + g, Evento::Peso::grave);
    Velivolo r = *this;
    r.rottame = true, r.vampata = 0, r.scoppi = 0, r.bombe = 0, r.miccia.fill(SPENTA), r.numero = 0, r.origine = rottame ? origine : numero;
    for (std::size_t k = 0; k < id.toraci.size(); ++k) r.uomo(static_cast<int>(k)).presente = uomo(static_cast<int>(k)).presente && id.toraci[k] >= 0 && ramo[S(id.toraci[k])];
    if (scheda_->bombe_sotto_ali && bombe > 0)          // appese all'ala bassa: se ne va un tronco, lo strappo le sgancia tutte
        for (std::size_t i = 0; i < parti.size(); ++i)
            if (ramo[i] && parti[i].tipo == Tipo::ala && parti[i].piano < 0 && std::abs(parti[i].cg.y) < 3.0) {
                if (a.cronaca) a.cronaca->scrivi(numero, "con l'ala se ne vanno le bombe", Evento::Peso::grave);
                bombe = 0;
                if (const int k = trova("rastrelliera delle bombe"); k >= 0) parti[S(k)].attiva = false;
                break;
            }
    for (std::size_t i = 0; i < parti.size(); ++i) {
        if (ramo[i]) parti[i].attiva = false;
        else r.parti[i].attiva = false;
    }
    for (int k = 0; k < POSTI; ++k) if (r.uomo(k).presente) uomo(k).presente = false;
    for (auto* v : {this, &r})
        for (auto& c : v->cavi) {
            if (c.tipo == Fune::benzina && v == this && c.integro && !parti[S(c.passa.back())].attiva) {
                c.integro = false;
                continue;
            }
            for (int i : c.passa)
                if (i >= 0 && !v->parti[S(i)].attiva) c.integro = false;
        }
    r.ricalcola_masse(), ricalcola_masse();
    // lo strappo non è mai pulito: un poco di moto proprio
    if (a.caso) r.w += V3{a.caso->uniforme(-0.8, 0.8), a.caso->uniforme(-0.8, 0.8), a.caso->uniforme(-0.8, 0.8)};
    if (a.caso && a_terra && velocita > 15) {   // nell'urto i pezzi schizzano in fuori, non solo avanti
        const double g_ = a.caso->uniforme(0, 2 * PI), k = velocita * a.caso->uniforme(0.02, 0.13);
        r.vel += V3{std::cos(g_) * k, std::sin(g_) * k, 0.4 * k};
    }
    r.fermo = false;
    std::erase_if(r.strisce, [&](const Striscia& t) { return !r.parti[S(t.parte)].attiva; });
    r.cavi.erase(std::remove_if(r.cavi.begin(), r.cavi.end(), [](const Cavo& c) { return !c.integro; }), r.cavi.end());
    nuovi.push_back(std::move(r));
}

void Velivolo::tara() {
    const double vm = scheda_->storia.vmax_kmh / 3.6, vr = scheda_->limiti.picchiata_rottura_kmh / 3.6;
    q_limite_ = 0.5 * 1.225 * vr * vr;
    // 1. incidenza dello stabilizzatore: a velocità di crociera la barra sta al centro. 2. resistenza dei pezzi: quella che dà la velocità storica
    for (int giro = 0; giro < 3; ++giro) {
        Velivolo t = *this;
        const auto e = t.risolvi(0.88 * vm, 0, 0.8, 1);
        for (auto& s : strisce)
            if (s.piano == 2) {
                const Quat r = Quat::asse({0, 1, 0}, -s.comando[1] * e.equilibratore);
                s.c = r.ruota(s.c), s.n = r.ruota(s.n);
            }
        double lo = 0.05, hi = 6.0;
        for (int i = 0; i < 16; ++i) {
            cda_scala = 0.5 * (lo + hi);
            Velivolo p = *this;
            (p.risolvi(vm, 0, 1, 1).salita > 0 ? lo : hi) = cda_scala;
        }
    }
    // 3. resistenze: la richiesta più alta fra quattro prove, per un margine
    const double cl = 0.92 * scheda_->profilo.cl_max;
    double S0 = 0;
    for (const auto& s : strisce) S0 += s.piano < 2 ? s.area : 0;
    const double vs = std::sqrt(2 * massa_ * G0 / (1.225 * S0 * cl)), n = scheda_->limiti.rottura_g, m = scheda_->limiti.rottura_g_negativi;
    struct Caso { double v, n; } casi[]{{vs * std::sqrt(n) * 1.06, n}, {1.35 * vm, n}, {0.93 * vr, 1.0}, {1.1 * vm, -m}, {vs * std::sqrt(m) * 1.45, -m}};
    std::vector<double> ra(parti.size(), 0.0), rb(parti.size(), 0.0), tiro(cavi.size(), 0.0);
    for (const auto& c : casi) {
        Velivolo t = *this;
        t.risolvi(c.v, 0, 0.7, c.n);
        t.richieste();
        for (std::size_t i = 0; i < parti.size(); ++i) ra[i] = std::max(ra[i], t.parti[i].giunto.ra), rb[i] = std::max(rb[i], t.parti[i].giunto.rb);
        for (std::size_t i = 0; i < cavi.size(); ++i) tiro[i] = std::max(tiro[i], t.cavi[i].tiro);
    }
    for (std::size_t i = 0; i < parti.size(); ++i) {
        auto& p = parti[i];
        auto& g = p.giunto;
        if (p.tipo == Tipo::ala && p.tratto >= 0) {
            // oltre il montante il longherone cala poco di sezione mentre il momento cala col quadrato: l'estremità ha margine da vendere, e regge anche il rollio [C]
            const int cam = scheda_->superiore.campate();
            const bool molle = p.piano > 0 && p.tratto >= cam && scheda_->difetti.punte_g > 0;      // le punte del Phönix D.II prima del rinforzo
            const double k = molle ? scheda_->difetti.punte_g / n : p.tratto == 0 && scheda_->difetti.attacchi_g > 0 ? scheda_->difetti.attacchi_g / n : p.tratto == 0 ? 1.03 : p.tratto < cam ? 1.08 : p.tratto == 1 ? 1.20 : 2.40;
            g.m = std::max(60.0, ra[i] * k), g.t = std::max(60.0, rb[i] * k);
            if (g.due && !scheda_->grande()) g.t = std::max(g.t, 0.65 * g.m);      // il longherone di dietro è dello stesso abete: con un profilo che non torce lavora meno, ma sottile non lo fanno
            continue;
        }
        const double grosso = std::max(1.0, massa_ / 1500);   // i minimi crescono col peso di chi li porta
        double k = 2.0, f = 1500, mm = 400;   // margine e minimi: un pezzo deve reggere anche mani, buche, urti [S]
        switch (p.tipo) {
            case Tipo::ala: k = 2.6, f = 2.0e4, mm = 9.0e3; break;
            case Tipo::fusoliera: k = 3.2, f = 3.0e4 * grosso, mm = 6.0e3 * grosso; break;
            case Tipo::motore: k = 2.4, f = 22 * G0 * p.massa, mm = 7.0e3; break;
            case Tipo::cofano: f = 3.0e3, mm = 1.2e3; break;
            case Tipo::mozzo: f = 3.0e4, mm = 9.0e3; break;
            case Tipo::pala: k = 1.0, f = 2.4 * p.massa * 0.85 * motore.raggio_elica * 0.5 * motore.giri0 * motore.giri0, mm = 1e9; break;   // le eliche di uno stesso aereo sono uguali
            case Tipo::montante: k = 1.5, f = 1.5e3, mm = 1e9; break;
            case Tipo::cabana: f = 6.0e3, mm = 2.0e3; break;
            case Tipo::alettone: k = 2.6, f = 2600, mm = 1500; break;
            case Tipo::stabilizzatore: k = 2.4, f = 3400, mm = 1500; break;
            case Tipo::equilibratore: case Tipo::timone: k = 2.6, f = 3000, mm = 1100; break;
            case Tipo::deriva: k = 2.6, f = 3200, mm = 1200; break;
            case Tipo::pattino: k = 1, f = 1.5e4 * grosso, mm = 1.2e4 * grosso; break;
            case Tipo::gamba: k = 1, f = 9.0e3 * grosso * grosso, mm = 4.0e3 * grosso * grosso; break;   // sui grandi la gamba regge anche l'asse
            case Tipo::asse: k = 1, f = 1.0e5, mm = 1.0e6; break;   // riscritto qui sotto
            case Tipo::ruota: k = 1, f = 4.0e4 * grosso, mm = 2.4e4 * grosso; break;
            case Tipo::galleggiante: k = 1.5, f = 1.3e4, mm = 5.0e3; break;      // due montantini e un paio di fili: a una virata stretta sull'acqua reggono, a uno schianto no [S]
            case Tipo::serbatoio: case Tipo::serbatoio_olio: k = 1, f = 26 * G0 * p.massa + 1.4e4, mm = 9.0e3; break;
            case Tipo::radiatore: k = 2, f = 6.0e3, mm = 3.0e3; break;
            case Tipo::arma: case Tipo::munizioni: {
                k = 1, f = 30 * G0 * p.massa, mm = 4.0e3;
                if (p.nome == "rastrelliera delle bombe") for (const auto& c : scheda_->carichi) f = std::max(f, 14 * G0 * (c.peso(c.quante()) + 2));      // le staffe si fanno per il carico più pesante, non per quello di oggi
                break;
            }
            case Tipo::sedile: k = 1, f = 2.4e4, mm = 2.0e4; break;
            case Tipo::corpo: k = 1, f = 1e9, mm = 1e9; break;
        }
        if (scheda_->larga() && (p.tipo == Tipo::alettone || p.tipo == Tipo::equilibratore || p.tipo == Tipo::timone || p.tipo == Tipo::stabilizzatore)) {   // superfici larghe, attacchi in proporzione: 350 kg al metro quadrato [S]
            const double lungo = std::max(p.semi.y, p.semi.z), regge_ = 3400 * 4 * p.semi.x * lungo;
            f = std::max(f, regge_), mm = std::max(mm, regge_ * lungo);
        }
        if (scheda_->z_deriva < -0.40 && (p.tipo == Tipo::timone || p.tipo == Tipo::deriva)) {      // la pinna sopra e sotto la fusoliera, incernierata per tutta l'altezza: stessa regola [S]
            const double regge_ = 3400 * 4 * p.semi.x * p.semi.z;
            f = std::max(f, regge_), mm = std::max(mm, regge_ * p.semi.z * 1.5);
        }
        if (p.tipo == Tipo::fusoliera) k *= scheda_->limiti.schiena, f *= scheda_->limiti.schiena, mm *= scheda_->limiti.schiena;      // l'UFAG si spezzava sui campi cattivi: regge il volo, meno le botte [dossier 18]
        g.f = std::max(f, 2 * ra[i] * k), g.m = std::max(mm, 2 * rb[i] * k);   // il 2: forza e momento si sommano nell'uso
        if (p.tipo == Tipo::motore && scheda_->difetti.castello_g > 0) k = scheda_->difetti.castello_g / n, g.f = 2 * ra[i] * k, g.m = 2 * rb[i] * k;      // il castello cede a quei g, e non oltre
    }
    // il carrello cede alla velocità di discesa della scheda
    if (id.asse >= 0) {
        const auto& c = scheda_->carrello;
        const double picco = massa_ * c.discesa_rottura * c.discesa_rottura / (c.corsa + 0.05);
        for (auto& p : parti)
            if (p.tipo == Tipo::asse) p.giunto.f = picco * 0.80 * (scheda_->larga() ? 0.62 : 1.0), p.giunto.m = picco * 0.62 * (scheda_->larga() ? 0.62 : 1.0);   // due assi: un poco più di metà per uno
        if (scheda_->larga())
            for (int i : id.gamba) parti[S(i)].giunto.f = picco * 0.70, parti[S(i)].giunto.m = picco * 0.80;
        if (scheda_->voisin())      // davanti è lo stesso ferro che c'è dietro, e la prua è fatta per reggerlo [S]
            for (auto& p : parti) if (p.tipo == Tipo::gamba && p.cg.x > 1) { auto& c_ = parti[S(p.genitore)].giunto; p.giunto.f = picco * 0.55, p.giunto.m = picco * 0.62, c_.f = std::max(c_.f, picco * 1.3), c_.m = std::max(c_.m, picco * 1.3); }
        if (scheda_->travi.traliccio || scheda_->bimotore())      // le gambe pendono dall'ala bassa: il tratto fra le travi è fatto per reggerle tutte e due, e a rompersi è il carrello
            for (int i : id.gamba) { auto& c_ = parti[S(parti[S(i)].genitore)].giunto; c_.f = std::max(c_.f, picco * 2.6), c_.m = std::max(c_.m, picco * 2.6); }
    }
    for (std::size_t i = 0; i < cavi.size(); ++i)
        cavi[i].limite = cavi[i].tipo == Fune::volo || cavi[i].tipo == Fune::atterraggio ? std::max(4500.0 * std::max(1.0, massa_ / 1000), tiro[i] * 1.12) : 1e9;
}

// Il piano centrale non ha due longheroni a sbalzo ma un attacco solo, quello sulla cabana: conta il primo
double Velivolo::regge() const {
    double m = 1;
    int interi[2][3]{}, tutti[2][3]{};
    for (const auto& c : cavi) if (c.tipo == Fune::volo) ++tutti[c.lato > 0][c.campata], interi[c.lato > 0][c.campata] += c.integro;
    for (int l = 0; l < 2; ++l) for (int k = 0; k < 3; ++k) if (tutti[l][k]) m = std::min(m, 0.40 + 0.60 * std::pow(static_cast<double>(interi[l][k]) / tutti[l][k], 0.8));
    for (const auto& p : parti) if (p.tipo == Tipo::ala) m = std::min(m, p.attiva ? 0.35 + 0.65 * (p.giunto.due && p.tratto >= 0 ? std::min(p.giunto.vivo[0], p.giunto.vivo[1]) : p.giunto.vivo[0]) * p.sano : 0.35);
    return std::max(0.3, m);
}

}  // namespace kots
