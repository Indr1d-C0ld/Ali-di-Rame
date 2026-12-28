// Chi si tocca: aereo contro aereo, contro un rottame, contro un hangar, contro un uomo. Le forze passano dai giunti come tutte le altre: un'ala si stacca perché il longherone non regge, non perché si è «colliso».

#include "nucleo/scena.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scatola scatola(const Velivolo& v, const Parte& p) { return {v.in_mondo(p.cg), {v.q.ruota(p.ax), v.q.ruota(p.ay), v.q.ruota(p.az)}, p.semi}; }
bool tocca(const Parte& p) { return p.attiva && !p.interna && p.tipo != Tipo::corpo && p.tipo != Tipo::sedile; }
double spesso(const Scatola& q, V3 n) { return 0.9 * q.lungo(n) + 0.03; }
bool si_stacca(Tipo t) { return t == Tipo::ala || t == Tipo::alettone || t == Tipo::montante || t == Tipo::cabana || t == Tipo::stabilizzatore || t == Tipo::equilibratore || t == Tipo::deriva || t == Tipo::timone || t == Tipo::gamba || t == Tipo::asse || t == Tipo::ruota || t == Tipo::pattino || t == Tipo::pala; }
}  // namespace

void Scena::urti_in_campagna(std::vector<Ostacolo>& r, const Velivolo& x, std::vector<std::pair<Cosa*, Verde>>& chi) {
    const double R = x.raggio() + 1.5, m = R + 6;
    for (int j = Campagna::quadro(x.pos.y - m); j <= Campagna::quadro(x.pos.y + m); ++j)
        for (int i = Campagna::quadro(x.pos.x - m); i <= Campagna::quadro(x.pos.x + m); ++i) {
            Quadro& q = campagna.in(i, j);
            for (const Pianta& p : q.piante) {
                const double dx = p.p.x - x.pos.x, dy = p.p.y - x.pos.y, l = R + p.r;
                if (p.p.z + p.h < x.pos.z - R || dx * dx + dy * dy > l * l) continue;
                ostacoli(p, r);
                chi.resize(r.size(), {nullptr, p.tipo});
            }
            for (Cosa& c : q.case_) {
                if (c.pos.z + 2 * c.semi.z + c.semi.y * FALDA < x.pos.z - R || std::hypot(c.pos.x - x.pos.x, c.pos.y - x.pos.y) > R + std::hypot(c.semi.x, c.semi.y)) continue;
                for (const Scatola& s : pareti(c)) r.push_back({s, tenuta(c.tipo) * (1 - 0.6 * c.rotta), 1});
                chi.resize(r.size(), {&c, Verde::pioppo});
            }
        }
}

void Scena::urti(std::vector<Velivolo>& nuovi) {
    struct Rotto { std::size_t chi; int parte; };
    static thread_local std::vector<Rotto> rotti;
    static thread_local std::vector<std::pair<int, Scatola>> sa, sb;
    rotti.clear();
    // una parte contro qualcosa che tiene fino a `limite`: la forza sulla parte, mondo
    auto preme = [&](std::size_t chi, int i, const Scatola& q, const Contatto& c, V3 v_altro, double massa, double limite, bool elica_altrui, double duro = 1) {
        Velivolo& v = corpi[chi];
        Parte& p = v.parti[S(i)];
        const V3 r = v.in_progetto(c.p);
        const double vn = punto(v.velocita_punto(r) - v_altro, c.n), k = std::min(1.5e5, 1.2e4 * massa), cm = 0.35 * std::sqrt(k * massa);
        const double soglia = std::min(limite, p.schiaccia * misto(0.15, 1.0, p.sano));
        double N = std::clamp(k * std::min(c.fondo, 0.6) - cm * vn, 0.0, soglia);
        if (vn > 0) N *= misto(1.0, 0.15, liscio(0.1, 1.5, vn));
        const V3 vt = v.velocita_punto(r) - v_altro - c.n * vn;
        if (v.fermo && N > 300) v.sveglia();
        if (elica_altrui && p.sano > 0) v.cede(i, 9.0 * PASSO * spesso(q, c.n), spesso(q, c.n), amb);   // una pala che gira taglia
        else if (N >= soglia * 0.98 && vn < -1) v.cede(i, -vn * PASSO * duro, spesso(q, c.n), amb);
        if (auto& e = v.motore_n(p.gruppo); p.tipo == Tipo::pala && e.giri > 8) p.sano = std::max(0.0, p.sano - 0.12), e.giri *= 0.97;
        if (p.sano <= 0.02 && si_stacca(p.tipo) && v.pezzi_attivi() > 1) rotti.push_back({chi, i});
        return c.n * N - vt * (0.4 * N / std::max(0.5, norma(vt)));
    };
    const std::size_t n = corpi.size();
    for (std::size_t a = 0; a < n; ++a)
        for (std::size_t b = a + 1; b < n; ++b) {
            Velivolo &x = corpi[a], &y = corpi[b];
            if ((x.fermo && y.fermo) || norma(x.pos - y.pos) > x.raggio() + y.raggio()) continue;
            const int fx = x.origine ? x.origine : x.numero, fy = y.origine ? y.origine : y.numero;
            if (fx == fy) continue;                                          // i pezzi di uno stesso aereo nascono incastrati
            sa.clear(), sb.clear();
            for (std::size_t i = 0; i < x.parti.size(); ++i)
                if (tocca(x.parti[i]) && norma(x.in_mondo(x.parti[i].cg) - y.pos) < norma(x.parti[i].semi) + y.raggio()) sa.push_back({static_cast<int>(i), scatola(x, x.parti[i])});
            for (std::size_t i = 0; i < y.parti.size(); ++i)
                if (tocca(y.parti[i]) && norma(y.in_mondo(y.parti[i].cg) - x.pos) < norma(y.parti[i].semi) + x.raggio()) sb.push_back({static_cast<int>(i), scatola(y, y.parti[i])});
            const double massa = x.massa() * y.massa() / (x.massa() + y.massa());
            bool preso = false;
            for (const auto& [i, p] : sa)
                for (const auto& [j, q] : sb) {
                    Contatto c;
                    if (norma(p.c - q.c) > norma(p.semi) + norma(q.semi) || !si_toccano(p, q, c)) continue;
                    const Parte &pi = x.parti[S(i)], &pj = y.parti[S(j)];
                    if ((pi.sano <= 0.02 && pi.tipo != Tipo::fusoliera) || (pj.sano <= 0.02 && pj.tipo != Tipo::fusoliera)) continue;   // già sbriciolato: si passa
                    const V3 vx = x.velocita_punto(x.in_progetto(c.p)), vy = y.velocita_punto(y.in_progetto(c.p));
                    const double altro = pj.schiaccia * misto(0.15, 1.0, pj.sano), mio = pi.schiaccia * misto(0.15, 1.0, pi.sano);
                    const V3 f = preme(a, i, p, c, vy, massa, altro, pj.tipo == Tipo::pala && y.motore_n(pj.gruppo).giri > 8);
                    Contatto d = c;
                    d.n = -c.n;
                    preme(b, j, q, d, vx, massa, mio, pi.tipo == Tipo::pala && x.motore_n(pi.gruppo).giri > 8);
                    x.spinte.push_back({i, x.q.inversa(f), x.in_progetto(c.p), 0}), y.spinte.push_back({j, y.q.inversa(-f), y.in_progetto(c.p), 0});
                    preso = true;
                }
            if (preso && !x.rottame && !y.rottame && t - scontro_ > 3) {
                scontro_ = t;
                cronaca.scrivi(x.numero, "si scontra con " + y.scheda().nome, Evento::Peso::grave), cronaca.scrivi(y.numero, "si scontra con " + x.scheda().nome, Evento::Peso::grave);
            } else if (preso && x.rottame != y.rottame && t - scontro_ > 3) scontro_ = t, cronaca.scrivi(x.rottame ? y.numero : x.numero, "preso in pieno da un rottame", Evento::Peso::grave);
        }
    // --- hangar, tende, baracche
    for (std::size_t a = 0; a < n; ++a) {
        Velivolo& x = corpi[a];
        if (x.fermo || alto(x.pos) > 9 + x.raggio()) continue;
        gruppi(x.pos, 480, [&](std::vector<Cosa>& gruppo, bool&) {
            for (auto& o : gruppo) {
                if (o.tipo == Arredo::telo || o.rotta > 0.95 || norma(o.pos - x.pos) > o.raggio() + o.semi.z + x.raggio()) continue;
                for (const auto& w : pareti(o))
                    for (std::size_t i = 0; i < x.parti.size(); ++i) {
                        if (!tocca(x.parti[i]) || norma(x.in_mondo(x.parti[i].cg) - w.c) > norma(x.parti[i].semi) + norma(w.semi)) continue;
                        const Scatola p = scatola(x, x.parti[i]);
                        Contatto c;
                        if (!si_toccano(p, w, c)) continue;
                        const int k = static_cast<int>(i);
                        const V3 r = x.in_progetto(c.p), v = x.velocita_punto(r);
                        const double limite = tenuta(o.tipo) * (1 - 0.8 * o.rotta), vn = punto(v, c.n);
                        const V3 f = preme(a, k, p, c, {}, x.massa(), limite, false);
                        x.spinte.push_back({k, x.q.inversa(f), r, 0});
                        if (norma(f) > 0.9 * limite && vn < -0.5) {
                            const double prima = o.rotta;
                            o.rotta = std::min(1.0, o.rotta - vn * PASSO / (o.tipo == Arredo::hangar ? 16.0 : o.tipo == Arredo::tenda ? 5.0 : o.tipo == Arredo::baracca ? 6.0 : 0.6));
                            if (prima == 0) cronaca.scrivi(x.numero, o.tipo == Arredo::hangar ? "sbatte contro un hangar" : o.tipo == Arredo::tenda ? "finisce dentro una tenda" : o.tipo == Arredo::baracca ? "sbatte contro una baracca" : o.tipo == Arredo::manica ? "prende il palo della manica a vento" : "travolge gli attrezzi del campo", Evento::Peso::grave);
                        }
                    }
            }
        });
    }
    // --- case e alberi
    if (carta) {
        static thread_local std::vector<Ostacolo> davanti;
        static thread_local std::vector<std::pair<Cosa*, Verde>> chi;
        for (std::size_t a = 0; a < n; ++a) {
            Velivolo& x = corpi[a];
            if (x.fermo || x.lontano || alto(x.pos) > 40 + x.raggio()) continue;
            davanti.clear(), chi.clear();
            urti_in_campagna(davanti, x, chi);
            for (std::size_t w = 0; w < davanti.size(); ++w) {
                const Ostacolo& o = davanti[w];
                if (norma(o.s.vicino(x.pos) - x.pos) > x.raggio()) continue;
                for (std::size_t i = 0; i < x.parti.size(); ++i) {
                    if (!tocca(x.parti[i]) || norma(x.in_mondo(x.parti[i].cg) - o.s.c) > norma(x.parti[i].semi) + norma(o.s.semi)) continue;
                    const Scatola p = scatola(x, x.parti[i]);
                    Contatto c;
                    if (!si_toccano(p, o.s, c)) continue;
                    const V3 r = x.in_progetto(c.p);
                    const double vn = punto(x.velocita_punto(r), c.n);
                    const V3 f = preme(a, static_cast<int>(i), p, c, {}, x.massa(), o.tenuta, false, o.duro);
                    x.spinte.push_back({static_cast<int>(i), x.q.inversa(f), r, 0});
                    if (vn > -3 || norma(f) < 200) continue;
                    auto [casa, verde] = chi[w];
                    if (casa && norma(f) > 0.5 * o.tenuta) casa->rotta = std::min(0.4, casa->rotta - vn * PASSO / 60);
                    if (!x.rottame && t - ramo_ > 4) {
                        ramo_ = t;
                        cronaca.scrivi(x.numero, casa ? casa->tipo == Arredo::campanile ? "si schianta contro un campanile" : casa->tipo == Arredo::rudere ? "finisce contro un muro diroccato" : "finisce contro una casa"
                                                 : verde == Verde::siepe ? "sfonda una siepe" : verde == Verde::tronco ? "urta un tronco spezzato" : verde == Verde::pioppo ? "si infila in un pioppo" : verde == Verde::salice ? "finisce fra i salici" : "finisce fra gli alberi",
                                       verde == Verde::siepe && !casa ? Evento::Peso::nota : Evento::Peso::grave);
                    }
                }
            }
        }
    }
    for (const auto& r : rotti)
        if (auto& v = corpi[r.chi]; v.parti[S(r.parte)].attiva && v.pezzi_attivi() > 1 && r.parte != v.radice()) v.spezza(r.parte, amb, nuovi, "l'urto");
    // --- gli uomini a piedi: chi non si scansa finisce a terra
    for (auto& u : uomini) {
        if (u.mezzo >= 0 || u.caduto) continue;
        for (std::size_t a = 0; a < n; ++a) {
            Velivolo& x = corpi[a];
            if (x.fermo || norma(x.pos - u.pos) > x.raggio() + 2) continue;
            for (const auto& p : x.parti) {
                if (!tocca(p) || p.tipo == Tipo::montante) continue;
                Scatola s = scatola(x, p);
                if (p.tipo == Tipo::pala) {
                    if (x.motore_n(p.gruppo).giri < 12) continue;
                    const V3 m = x.in_progetto(u.centro()), z = x.parti[S(x.mozzo_n(p.gruppo))].cg;
                    if (std::abs(m.x - z.x) > 0.28 || std::hypot(m.y - z.y, m.z - z.z) > x.motore_n(p.gruppo).raggio_elica + 0.15) continue;
                } else if (norma(s.vicino(u.centro()) - u.centro()) > 0.24) continue;
                const double va = p.tipo == Tipo::pala ? 60.0 : norma(x.velocita_punto(p.cg)), v = p.tipo == Tipo::pala ? 60.0 : norma(x.velocita_punto(p.cg) - u.vel);
                if (va < 2.0 || v < 2.5) continue;             // chi corre contro un'ala ferma la scansa: a terra ci finisce chi viene urtato
                if (const char* fine = v > 9 && u.corpo.vivo ? ferisci(u.corpo, v > 20 ? Membro::torace : Membro::gamba, caso.uniforme() < 0.5 ? 1 : -1, 9 * v * v * 0.12, caso) : nullptr) {
                    u.corpo.vivo = false, u.corpo.coscienza = 0, u.corpo.causa = "travolto";
                    cronaca.scrivi(u.numero, u.chi() + ": travolto (" + std::string(fine) + ")", Evento::Peso::fine);
                }
                u.cadi(x.velocita_punto(p.cg) * 0.25 + V3{0, 0, 1.0});
                break;
            }
            if (u.caduto) break;
        }
    }
}

}  // namespace kots
