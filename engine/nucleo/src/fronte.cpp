// Il fronte, giorno per giorno: chi parte, dove va, chi incontra, chi torna. I numeri di taratura e le loro fonti stanno in docs/ricerca/12_fronte_vivo.md.

#include "nucleo/carriera.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/bollettino.hpp"
#include "nucleo/classifica.hpp"
#include "nucleo/rumore.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <locale>
#include <sstream>
#include <utility>

#include "nucleo/clima.hpp"
#include "nucleo/scrittura.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
constexpr const char* VERSO = "ALI DI RAME FRONTE 1", *VERSO_DI_PRIMA = "KOTS FRONTE 1";      // idem: chi ha un diario cominciato prima lo tiene
constexpr double PIU = 0.88;               // i voli chiesti per averne quanti ne contano le fonti: il maltempo se ne porta via il resto
std::size_t S(int i) { return static_cast<std::size_t>(i); }
double piano_(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
int primo() { static const int g = giorno_di(1917, 11, 10); return g; }
int ultimo() { static const int g = giorno_di(1918, 11, 4); return g; }
std::string f(const char* s, double a = 0, double b = 0) {
    char r[240];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
bool dado(Casuale& k, double p) { return k.uniforme() < p; }
std::string maiuscola(std::string s) { return s.empty() ? s : (s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0]))), s); }
std::string al(const Reparto& r) {          // «alla 78ª Squadriglia», «all'82ª», «al 66 Squadron»
    const std::string s = r.del();
    return "a" + s.substr(2);
}
int quante(Casuale& k, double media) {     // Poisson
    double p = std::exp(-media), s = p, u = k.uniforme();
    int n = 0;
    while (u > s && n < 60) ++n, p *= media / n, s += p;
    return n;
}
// il tempo di un giorno, ora per ora: lo si guarda molte volte. Se ne dà una copia: la scorta ogni tanto si svuota, e chi ne tiene due insieme non deve restare con niente in mano
Meteo cielo(int g, double ora) {
    thread_local std::map<int, Meteo> m;
    const int k = g * 24 + std::clamp(static_cast<int>(ora), 0, 23);
    if (const auto i = m.find(k); i != m.end()) return i->second;
    if (m.size() > 400) m.clear();
    return m.emplace(k, Clima::piave().alle(g, k % 24 + 0.5)).first->second;
}
}  // namespace
Meteo cielo_di(int g, double ora) { return cielo(g, ora); }

const char* nome_di(Impiego i) {
    static constexpr const char* N[]{"pattuglia", "scorta", "ricognizione", "direzione del tiro", "attacco al suolo", "bombardamento", "attacco a un pallone", "allarme", "ricognizione lontana"};
    return N[static_cast<std::size_t>(i)];
}

V3 sulla_linea(double metro, double oltre) {
    const Teatro& te = Teatro::piave();
    const auto& n = te.fronte.n;
    for (std::size_t i = 0; i + 1 < n.size(); ++i) {
        const V3 a{n[i].x, n[i].y, 0}, b{n[i + 1].x, n[i + 1].y, 0};
        const double l = norma(b - a);
        if (metro > l && i + 2 < n.size()) { metro -= l; continue; }
        // la normale si prende larga, sul tratto di qualche chilometro: le anse del fiume non girano una pattuglia
        const std::size_t u = i > 2 ? i - 2 : 0, w = std::min(n.size() - 1, i + 3);
        const V3 d = unita(V3{n[w].x - n[u].x, n[w].y - n[u].y, 0});
        return a + (b - a) * std::max(0.0, metro / l) + V3{d.y, -d.x, 0} * oltre;       // la linea va dalla foce ai monti: il nemico degli alleati sta a destra
    }
    return {};
}

V3 posto_pallone(int posto) {
    static const std::vector<V3> P = [] {
        const Teatro& te = Teatro::piave();
        const auto& s = Schieramento::piave().settori;
        double a = 1e18, b = 0;
        for (const auto& q : s) a = std::min({a, q.da, q.a}), b = std::max({b, q.da, q.a});
        std::vector<V3> v;
        for (int i = 0; i < 16; ++i) {
            const double metro = misto(a, b, (i % 8 + 0.5 + (i < 8 ? -0.12 : 0.15)) / 8);
            const V3 c = sulla_linea(metro, i < 8 ? -4700 : 5000);
            V3 m = c;
            for (int k = 0; k < 160; ++k) {            // un prato vero, lontano dalle case e dall'acqua
                const double g = k * 2.399963, l = 40 * std::sqrt(static_cast<double>(k));
                const V3 q = c + V3{l * std::cos(g), l * std::sin(g), 0};
                if (const auto x = te.qui(q.x, q.y); x.fiume > 80 && x.strada > 60 && x.ferro > 60 && x.paese_d > 1.3 && te.terreno(q.x, q.y) != Terreno::acqua) { m = q; break; }
            }
            v.push_back({m.x, m.y, 0});
        }
        return v;
    }();
    return P[S(std::clamp(posto, 0, 15))];
}

V3 Uscita::dove(double ora) const {
    if (via.empty()) return {};
    if (ora <= quando.front()) return via.front();
    for (std::size_t i = 0; i + 1 < via.size(); ++i)
        if (ora < quando[i + 1]) return via[i] + (via[i + 1] - via[i]) * ((ora - quando[i]) / std::max(1e-6, quando[i + 1] - quando[i]));
    return via.back();
}
double Uscita::prua(double ora) const {
    for (std::size_t i = 0; i + 1 < via.size(); ++i)
        if (ora < quando[i + 1] || i + 2 == via.size()) return std::atan2(via[i + 1].y - via[i].y, via[i + 1].x - via[i].x);
    return 0;
}

// ---------------------------------------------------------------- il tempo e la guerra

// Le soglie sono una proposta nostra (docs/ricerca/08 §5.1 [S]): oltre non è vietato, è sempre più raro
double Fronte::si_vola(const Meteo& m, Impiego i) {
    struct Limite { double vento, base, visibile, pioggia; };
    const Limite l = i == Impiego::ricognizione || i == Impiego::lontana ? Limite{12, 2000, 9000, 0.3} : i == Impiego::tiro ? Limite{14, 900, 6000, 0.8} : i == Impiego::pallone ? Limite{15, 700, 6000, 0.6}
                   : i == Impiego::assalto ? Limite{17, 160, 1200, 4} : i == Impiego::allarme ? Limite{17, 300, 2000, 3} : i == Impiego::bombardamento ? Limite{11, 1200, 6000, 0.4} : Limite{15, 420, 2500, 2};
    auto sotto = [](double v, double lim) { return liscio(1.15 * lim, 0.85 * lim, v); };
    auto sopra = [](double v, double lim) { return liscio(0.80 * lim, 1.20 * lim, v); };
    const double tetto = m.nubi > 0.6 ? misto(1.0, sopra(m.base, l.base), liscio(0.55, 0.85, m.nubi)) : 1.0;
    const double terra = m.nebbia_cima > 25 ? sopra(m.nebbia_vis, 900) : 1.0;                              // con la nebbia sul prato non si parte
    return sotto(norma(m.vento) + m.raffica, l.vento) * tetto * terra * sopra(m.visibile, l.visibile) * sotto(m.pioggia, l.pioggia + 0.2);
}

// Quanto si combatte: la battaglia d'arresto, il solstizio, Vittorio Veneto; e gli aerei austro-ungarici che a ottobre non ci sono quasi più (29 pronti il 26 ottobre [F])
double Fronte::battaglia(int g, bool alleati) {
    struct Pezzo_ { int da; double noi, loro; };
    static const std::vector<Pezzo_> T{{giorno_di(1917, 11, 10), 1.35, 1.35}, {giorno_di(1917, 12, 28), 0.85, 0.85}, {giorno_di(1918, 1, 27), 1.05, 0.95}, {giorno_di(1918, 2, 5), 0.75, 0.75}, {giorno_di(1918, 3, 10), 0.85, 0.85},
        {giorno_di(1918, 5, 1), 1.05, 1.05}, {giorno_di(1918, 6, 10), 1.25, 1.25}, {giorno_di(1918, 6, 15), 2.6, 2.3}, {giorno_di(1918, 6, 25), 1.5, 1.1}, {giorno_di(1918, 7, 8), 1.0, 0.85}, {giorno_di(1918, 9, 1), 0.9, 0.62},
        {giorno_di(1918, 10, 1), 0.8, 0.42}, {giorno_di(1918, 10, 24), 2.4, 0.55}, {giorno_di(1918, 11, 2), 1.8, 0.15}};
    double r = 1;
    for (const auto& t : T) if (g >= t.da) r = alleati ? t.noi : t.loro;
    return r;
}

// ---------------------------------------------------------------- le persone

Persona* Fronte::trova(Mondo& m, int id) {
    const auto i = std::lower_bound(m.gente.begin(), m.gente.end(), id, [](const Persona& p, int k) { return p.id < k; });
    return i != m.gente.end() && i->id == id ? &*i : nullptr;
}
const Persona* Fronte::trova(const Mondo& m, int id) { return trova(const_cast<Mondo&>(m), id); }
const Persona* Fronte::persona(int id) const { return trova(visto_, id); }
void Fronte::aggiungi(Mondo& m, Persona p) const {
    const auto i = std::lower_bound(m.gente.begin(), m.gente.end(), p.id, [](const Persona& q, int k) { return q.id < k; });
    if (i == m.gente.end() || i->id != p.id) m.gente.insert(i, std::move(p));
}
void Fronte::evento(Mondo& m, Notizia e) { m.cronaca.push_back(std::move(e)); }

namespace {
const Persona* comandante(const std::vector<Persona>& gente, int rep, int giorno) {
    const Reparto& r = Schieramento::piave().reparti[S(rep)];
    int vuole = -1;
    for (const auto& c : r.comando) if (c.giorno <= giorno) vuole = std::stoi(c.chi);
    const Persona* m = nullptr;
    double meglio = -1;
    for (const auto& p : gente) {
        if (p.reparto != rep || (p.stato != Stato::attivo && p.stato != Stato::licenza) || (p.id >= VOI_ALLEATI && p.id <= VOI_IMPERIALI && p.incarico < 3)) continue;
        const double v = (p.id == vuole ? 1000 : 0) + (p.incarico == 3 ? 2000 : 0) + p.grado * 10 + p.indole.comando * 6 + p.esperienza * 4 + (p.pilota ? 1 : 0);
        if (p.ufficiale() && v > meglio) meglio = v, m = &p;
    }
    return m;
}
}  // namespace

const Persona* Fronte::capo(int reparto) const { return comandante(visto_.gente, reparto, visto_.giorno); }
std::vector<const Persona*> Fronte::organico(int reparto) const {
    std::vector<const Persona*> r;
    for (const auto& p : visto_.gente) if (p.reparto == reparto && p.stato != Stato::caduto && p.stato != Stato::prigioniero && p.stato != Stato::congedo && p.stato != Stato::disperso) r.push_back(&p);
    return r;
}

// ---------------------------------------------------------------- da un giorno all'altro

void Fronte::comincia(Mondo& m) const {
    m = Mondo{};
    m.giorno = primo() - 1;
    m.prossimo.assign(2 * Schieramento::piave().reparti.size(), 0);
    m.pallone_da.assign(16, 0);
    m.capi.assign(Schieramento::piave().reparti.size(), "");
    for (int i = 0; i < 2; ++i) {          // chi gioca: una persona per parte, che comincia quando vola la prima volta
        const Schieramento& sc = Schieramento::piave();
        Persona p = sc.inventa(seme_ + 41, sc.reparto(i ? "51J" : "78a"), 400, true, false);
        p.id = VOI_ALLEATI + i, p.nome = "Voi", p.vita.clear(), p.stato = Stato::atteso, p.grado = i ? 6 : 7, p.prima = "cavalleria", p.nata = giorno_di(1896, 3, 4) + 97 * i, p.esperienza = 0.3;
        if (io_.c_e && !alleata(io_.parte) == (i == 1)) p.nome = io_.nome, p.dove = io_.dove, p.prima = io_.prima, p.parte = io_.parte, p.grado = io_.grado, p.lingua = i ? "tedesco" : p.lingua;
        aggiungi(m, std::move(p));
    }
}

void Fronte::alba(Mondo& m, int g) const {
    const Schieramento& sc = Schieramento::piave();
    Casuale k(seme_ * 69069 + static_cast<std::uint64_t>(g) * 1103515245 + 17);
    m.giorno = g;
    auto riga = [&](Persona& p, std::string t) { p.vita.push_back({g, std::move(t)}); };
    if (!m.consegne.empty())                            // chi si addestra, impara dietro le linee [S]
        for (auto& p : m.gente) if (const auto i = m.consegne.find(p.reparto); i != m.consegne.end() && i->second == Consegna::addestrare && p.stato == Stato::attivo && p.esperienza < 0.6) p.esperienza += 0.012 * (0.6 - p.esperienza) / 0.5;
    // --- i reparti che arrivano e quelli che vanno via
    for (std::size_t i = 0; i < sc.reparti.size(); ++i) {
        const Reparto& r = sc.reparti[i];
        const int rep = static_cast<int>(i);
        if (!conosce(r.marina, r.parte)) continue;
        if (g == std::max(r.nasce(), primo())) {
            int noti = 0;
            for (const auto& a : sc.assi) if (a.pilota && a.percorso.front().sigla == r.sigla && a.percorso.front().giorno <= g + 12) ++noti;
            for (int n = noti; n < r.piloti; ++n) aggiungi(m, sc.inventa(seme_, rep, m.prossimo[i]++, true, false)), m.gente.back().arrivo = g;
            if (sc.tipi[S(r.tipo(g))].posti > 1)
                for (int n = 0; n < r.piloti + 1; ++n) aggiungi(m, sc.inventa(seme_, rep, m.prossimo[sc.reparti.size() + i]++, false, false));
            for (auto& p : m.gente) if (p.reparto == rep && !p.vera && p.stato != Stato::atteso && p.vita.empty()) p.arrivo = g, p.vita.push_back({g, "Al fronte con " + r.il() + "."});
        }
        if (g == r.fine)
            for (auto& p : m.gente)
                if (p.reparto == rep && p.stato != Stato::caduto && p.stato != Stato::prigioniero && p.stato != Stato::congedo) p.stato = Stato::congedo, riga(p, maiuscola(r.il()) + " lascia questo fronte.");
    }
    // --- chi è documentato arriva, cambia reparto, prende un grado, se ne va, quando le fonti lo dicono
    for (const auto& a : sc.assi) {
        if (!conosce(a.marina, a.parte)) continue;
        const int primo_suo = std::max(a.percorso.front().giorno, primo());
        if (g == primo_suo) {
            Persona p = a;
            p.vita.clear(), p.reparto = sc.reparto(a.percorso.front().sigla), p.arrivo = g;
            if (p.stato != Stato::atteso) p.vita.push_back({g, "Al fronte con " + sc.reparti[S(p.reparto)].il() + "."});
            aggiungi(m, std::move(p));
            continue;
        }
        if (g < primo_suo) continue;
        Persona* p = trova(m, a.id);
        if (!p) continue;
        const bool c_e = p->stato == Stato::attivo || p->stato == Stato::licenza || p->stato == Stato::ferito;
        if (c_e)
            for (const auto& t : a.percorso) if (t.giorno == g && sc.reparto(t.sigla) != p->reparto) p->reparto = sc.reparto(t.sigla), riga(*p, "Passa " + al(sc.reparti[S(p->reparto)]) + ".");
        if (c_e || p->stato == Stato::prigioniero)
            for (const auto& t : a.vita)
                if (t.giorno == g && t.giorno > a.percorso.front().giorno) {
                    const auto& G = gradi_di(p->parte, p->marina);
                    p->grado = static_cast<int>(std::find(G.begin(), G.end(), t.testo) - G.begin()), riga(*p, "Promosso " + t.testo + ".");
                    evento(m, {g, 6, Notizia::Che::promosso, p->id, -1, {}, 0, false, false, 1, p->nome + " è promosso " + t.testo + "."});
                }
        if (!c_e) continue;
        for (const auto& s : a.storia) {
            if (s.giorno != g || (s.come != Stato::congedo && !storico)) continue;
            p->stato = s.come, riga(*p, storico || s.aperto.empty() ? s.testo : s.aperto);
            if (s.come == Stato::ferito) p->fino = g + 150, ++p->conto.ferite;
            if (s.come != Stato::congedo) evento(m, {g, 9, s.come == Stato::caduto ? Notizia::Che::morto : s.come == Stato::ferito ? Notizia::Che::ferito : Notizia::Che::preso, p->id, -1, {}, 0, false, false, 3, p->nome + ". " + s.testo});
        }
    }
    // --- riposo, ospedali, licenze
    for (auto& p : m.gente) {
        if ((p.stato == Stato::ferito || p.stato == Stato::licenza) && p.fino <= g) riga(p, p.stato == Stato::ferito ? "Esce dall'ospedale e torna al reparto." : "Rientra dalla licenza."), p.stato = Stato::attivo, p.fatica *= 0.3;
        p.fatica = std::max(0.0, p.fatica - (p.stato == Stato::attivo ? 0.040 : 0.10));
        if (p.stato == Stato::attivo && p.fatica > 0.70 && p.id < VOI_ALLEATI + 100 && p.id != VOI_ALLEATI && p.id != VOI_IMPERIALI && dado(k, 0.16)) p.stato = Stato::licenza, p.fino = g + 7 + static_cast<int>(k.uniforme(0, 8)), riga(p, "In licenza: è stanco.");
    }
    // --- i vuoti si riempiono, piano. Chi arriva ha poche ore di volo
    for (std::size_t i = 0; i < sc.reparti.size(); ++i) {
        const Reparto& r = sc.reparti[i];
        if (!conta(r, g) || g == std::max(r.nasce(), primo())) continue;
        const int rep = static_cast<int>(i);
        for (int pil = 0; pil < (sc.tipi[S(r.tipo(g))].posti > 1 ? 2 : 1); ++pil) {
            const bool pilota = pil == 0;
            int n = 0;
            for (const auto& p : m.gente) n += p.reparto == rep && p.pilota == pilota && (p.stato == Stato::attivo || p.stato == Stato::licenza || (p.stato == Stato::ferito && p.fino - g < 45));
            for (const auto& a : m.attesi) n += a.reparto == rep && a.pilota == pilota;
            const int vuole = static_cast<int>(std::lround((pilota ? r.piloti : r.piloti + 1) * (r.parte == Bandiera::austriaca && g > giorno_di(1918, 9, 1) ? 0.75 : 1.0)));    // a settembre i rimpiazzi austro-ungarici finiscono [S]
            for (; n < vuole; ++n) m.attesi.push_back({g + 4 + static_cast<int>(k.uniforme(0, r.parte == Bandiera::austriaca ? 20 : 11)), rep, pilota});
        }
        const Persona* c = comandante(m.gente, rep, g);
        const std::string adesso = c ? c->nome : "";
        if (adesso != m.capi[i]) {
            if (c && !m.capi[i].empty()) evento(m, {g, 6, Notizia::Che::comando, c->id, -1, {}, 0, false, false, 2, c->firma() + " prende il comando " + r.del() + "."}), trova(m, c->id)->vita.push_back({g, "Prende il comando " + r.del() + "."});
            m.capi[i] = adesso;
        }
    }
    for (std::size_t i = 0; i < m.attesi.size();) {
        if (m.attesi[i].giorno > g) { ++i; continue; }
        const auto a = m.attesi[i];
        m.attesi.erase(m.attesi.begin() + static_cast<std::ptrdiff_t>(i));
        const Reparto& r = sc.reparti[S(a.reparto)];
        if (!r.c_e(g)) continue;
        Persona p = sc.inventa(seme_, a.reparto, m.prossimo[S(a.reparto) + (a.pilota ? 0 : sc.reparti.size())]++, a.pilota, dado(k, 0.82));
        p.arrivo = g, p.vita.push_back({g, "Arriva " + al(r) + (p.esperienza < 0.15 ? ", appena uscito di scuola." : ", da un altro fronte.")});
        aggiungi(m, std::move(p));
    }
    // --- le promozioni dei sottufficiali e dei sottotenenti: tempo, voli, vittorie. La barriera fra truppa e ufficiali non si passa [F 09 §4.2, §4.3]
    if (g % 7 == 0)
        for (auto& p : m.gente) {
            if (p.stato != Stato::attivo || p.vera || p.id >= VOI_ALLEATI) continue;
            const int mesi = (g - p.arrivo) / 30, tetto = p.parte == Bandiera::italiana ? (p.ufficiale() ? 8 : 5) : p.parte == Bandiera::britannica ? (p.ufficiale() ? 3 : 0) : p.parte == Bandiera::tedesca ? (p.ufficiale() ? 5 : 2) : p.ufficiale() ? 7 : 4;
            const double merito = 0.16 * p.conto.riconosciute + p.conto.voli / 110.0 + mesi / 9.0;
            if (p.grado < tetto && merito > 0.75 && dado(k, 0.035 * merito)) ++p.grado, riga(p, "Promosso " + p.titolo() + "."), evento(m, {g, 6, Notizia::Che::promosso, p.id, -1, {}, 0, false, false, 1, p.nome + " è promosso " + p.titolo() + "."});
        }
    // --- la guerra a terra: il fuoco di ieri, i carri della notte, chi ha cambiato piazzole
    std::vector<V3> nostri, loro;
    for (int i = 0; i < 16; ++i) if (m.pallone_da[S(i)] <= g) if (regge(m.terra.linea, i)) (i < 8 ? nostri : loro).push_back(posto_pallone(i));
    std::vector<Caso> f_;
    const int ieri_ = m.terra.giorno;
    guerra::alba(m.terra, g, seme_, nostri, loro, f_);
    linea::alba(m.terra, g, seme_, storico, f_);
    for (const auto& x : f_) racconta(m, x.che == Caso::Che::linea || x.che == Caso::Che::piena || x.che == Caso::Che::fame || ieri_ < 0 ? g : ieri_, {x});
    for (int s : {0, 1}) m.terra.conti[g].km[s] = linea::chilometri(m.terra.linea, s == 0);
    if (g > primo()) dirama(m, g - 1);
    for (auto& p : m.gente) p.sette[S(g % 8)] = p.conto, p.c_era = static_cast<std::uint8_t>(p.stato == Stato::atteso ? p.c_era & ~(1u << g % 8) : p.c_era | 1u << g % 8);
    // --- e i comandi, con le carte della notte sul tavolo, decidono che cosa conta oggi
    Organici aria;
    const std::size_t n_ = sc.settori.size();
    auto dove_ = [&](int rep) { for (std::size_t i = 0; i < n_; ++i) if (sc.settori[i].nome == sc.reparti[S(rep)].settore) return i; return std::size_t{0}; };
    for (int parte : {0, 1}) aria.persi[S(parte)].assign(n_, 0), aria.forza[S(parte)].assign(n_, 1);
    for (auto e = m.cronaca.rbegin(); e != m.cronaca.rend() && e->giorno >= g - 7; ++e)
        if (e->che == Notizia::Che::abbattuto || e->che == Notizia::Che::contraerea || e->che == Notizia::Che::costretto)
            if (const Persona* p = e->altro >= 0 ? trova(std::as_const(m), e->altro) : nullptr; p && p->reparto >= 0) aria.persi[alleata(p->parte) ? 0 : 1][dove_(p->reparto)] += sc.reparti[S(p->reparto)].lavoro == Mestiere::caccia ? 0.6 : 1.0;
    std::array<std::vector<double>, 2> ci_sono{std::vector<double>(n_, 0), std::vector<double>(n_, 0)}, posti = ci_sono;
    for (const auto& p : m.gente) if (p.pilota && p.reparto >= 0 && p.stato == Stato::attivo) ci_sono[alleata(p.parte) ? 0 : 1][dove_(p.reparto)] += 1;
    for (const auto& r : sc.reparti) if (conta(r, g)) posti[alleata(r.parte) ? 0 : 1][dove_(static_cast<int>(&r - sc.reparti.data()))] += r.piloti;
    for (int parte : {0, 1}) for (std::size_t i = 0; i < n_; ++i) if (posti[S(parte)][i] > 0) aria.forza[S(parte)][i] = ci_sono[S(parte)][i] / posti[S(parte)][i];
    comandi::alba(m.terra, g, seme_, aria);
}

// ---------------------------------------------------------------- gli ordini del giorno

namespace {
struct Turno { double da, a; };
// Da casa all'area di lavoro e ritorno, con le ore di passaggio
void rotta(Uscita& u, V3 casa, const std::vector<V3>& lavoro, double vel_kmh) {
    const double v = vel_kmh * 0.80 / 3.6 * 3600;                         // m/h
    casa.z = 0;
    u.via = {casa}, u.quando = {u.parte};
    double t = u.parte + 0.03 + std::max(0.0, u.quota - 1500) / 1500 * 0.06;     // la salita si fa girando: qualche minuto in più
    for (const V3& p : lavoro) {
        const V3 q{p.x, p.y, u.quota};
        t += piano_(q, u.via.back()) / v + 0.012, u.via.push_back(q), u.quando.push_back(t);
    }
    t += piano_(casa, u.via.back()) / v, u.via.push_back(casa), u.quando.push_back(t), u.torna = t;
}
}  // namespace

std::vector<Uscita> Fronte::piano(const Mondo& m, int g) const {
    const Schieramento& sc = Schieramento::piave();
    const Teatro& te = Teatro::piave();
    Casuale k(seme_ * 40503 + static_cast<std::uint64_t>(g) * 2654435761u + 3);
    std::vector<Uscita> u;
    const double alba_ = alba_di(g), notte = tramonto_di(g);
    std::map<int, std::vector<Turno>> occupato;
    auto a_terra = [&](int id, double da, double a, int massimo) {
        const auto& t = occupato[id];
        return static_cast<int>(t.size()) < massimo && std::none_of(t.begin(), t.end(), [&](const Turno& x) { return da < x.a + 0.6 && a > x.da - 0.4; });
    };
    // un'ora in cui quel lavoro si può fare. Le fotografie vogliono luce; i caccia escono a tutte le ore, di più al mattino e verso sera
    auto quando = [&](Impiego i, double dura) {
        for (int prova = 0; prova < 5; ++prova) {
            double h = i == Impiego::ricognizione || i == Impiego::lontana ? misto(alba_ + 1.2, notte - 2.2, 0.5 * (k.uniforme() + k.uniforme()))
                       : i == Impiego::bombardamento && dado(k, 0.6)          ? notte + k.uniforme(0.6, 3.5)
                                                                               : k.uniforme(alba_ - 0.1, notte - dura - 0.1);
            if (dado(k, si_vola(cielo(g, h), i) * si_vola(cielo(g, h + 0.6 * dura), i))) return h;
            if (dado(k, 0.55)) return -1.0;        // rinviato, e quel giorno non se ne parla più
        }
        return -1.0;
    };
    // chi vola solo di notte aspetta la luna: dopo il tramonto, o nelle ore prima dell'alba. Senza luna si parte di rado
    auto al_buio = [&](Impiego i, double dura) {
        for (int prova = 0; prova < 5; ++prova) {
            const double h = dado(k, 0.65) ? notte + k.uniforme(0.7, 3.4) : alba_ - 0.4 - dura - k.uniforme(0, 2.4);
            if (h < 0.05) continue;
            const Meteo c = cielo(g, h);
            if (dado(k, si_vola(c, i) * (0.10 + 0.90 * std::min(1.0, 1.5 * c.lunare())))) return h;
        }
        return -1.0;
    };
    // l'equipaggio: chi è riposato, chi non ha già volato troppo. Il capo è quello che sa comandare
    auto uomini = [&](Uscita& q, int rep, int n, bool due, int massimo) {
        const Persona* c = comandante(m.gente, rep, g);
        std::vector<std::pair<double, const Persona*>> v, d;
        for (const auto& p : m.gente) {
            if (p.reparto != rep || p.stato != Stato::attivo || p.id == VOI_ALLEATI || p.id == VOI_IMPERIALI || !a_terra(p.id, q.parte, q.torna, massimo)) continue;
            const double voto = k.uniforme() - 0.9 * p.fatica - (&p == c ? (sc.reparti[S(rep)].lavoro == Mestiere::caccia ? 0.10 : 0.45) : 0.0) + 0.25 * p.indole.coraggio;
            (p.pilota ? v : d).push_back({voto, &p});
        }
        auto piu = [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second->id < b.second->id; };
        std::sort(v.begin(), v.end(), piu), std::sort(d.begin(), d.end(), piu);
        n = std::min<int>(n, static_cast<int>(v.size()));
        if (due) n = std::min<int>(n, static_cast<int>(d.size()));
        if (n <= 0) return false;
        v.resize(S(n));
        std::sort(v.begin(), v.end(), [&](const auto& a, const auto& b) {
            auto sa = [&](const Persona* p) { return 0.6 * p->indole.comando + 0.5 * p->esperienza + 0.02 * p->grado + (p->ufficiale() ? 0.15 : 0) + (p == c ? 0.5 : 0); };
            return sa(a.second) != sa(b.second) ? sa(a.second) > sa(b.second) : a.second->id < b.second->id;
        });
        for (int i = 0; i < n; ++i) {
            q.piloti.push_back(v[S(i)].second->id), q.dietro.push_back(due ? d[S(i)].second->id : -1);
            occupato[q.piloti.back()].push_back({q.parte, q.torna});
            if (due) occupato[q.dietro.back()].push_back({q.parte, q.torna});
        }
        return true;
    };
    // i dadi dei comandi stanno a parte
    Casuale kc(seme_ * 6700417 + static_cast<std::uint64_t>(g) * 1000003 + 35);
    auto vuole = [&](const Reparto& r, const std::string& settore) -> const Disegno& {
        static const Disegno nessuno;
        for (std::size_t j = 0; j < sc.settori.size(); ++j) if (sc.settori[j].nome == settore) if (const Disegno* d = comandi::di(m.terra.comandi, alleata(r.parte), static_cast<int>(j))) return *d;
        return nessuno;
    };
    // la striscia da fotografare: quelle che non si guardano da più giorni passano davanti
    auto da_vedere = [&](const Reparto& r, double a, double b, double metro) {
        const auto& f = m.terra.foto[alleata(r.parte) ? 0 : 1];
        double meglio = 0;
        for (int s = 0; s < comandi::STRISCE && !f.empty(); ++s) {
            const double q = comandi::metro_della(s);
            if (q < a || q > b) continue;
            if (const double voto = std::max(0.2, g - f[S(s)] / 24.0) * kc.uniforme(0.4, 1); voto > meglio) meglio = voto, metro = q;
        }
        return std::clamp(metro + kc.uniforme(-1500, 1500), a, b);
    };
    auto metti = [&](Uscita q) { q.id = g * 1000 + static_cast<int>(u.size()), u.push_back(std::move(q)); };
    // il punto di lavoro: un metro a caso del settore, a una certa profondità di là dalla linea di chi parte
    auto punto_ = [&](const Reparto& r, double metro, double oltre) { return m.terra.linea.punto(metro, alleata(r.parte) ? oltre : -oltre); };
    auto da_colpire = [&](V3 p, Impiego che, bool noi) -> V3 {
        if (che != Impiego::tiro)
            for (std::size_t i = 0; i < passaggi().size(); ++i) if (passaggi()[i].nostro != noi && guerra::su(m.terra, static_cast<int>(i), g, 6) && piano_(passaggi()[i].p, p) < 4500) return passaggi()[i].p;
        const Postazione* b = che == Impiego::bombardamento ? guerra::vicino(m.terra, p, 6000, !noi, true) : guerra::vicino(m.terra, p, 2600, !noi, false, che == Impiego::tiro ? 0.0 : 0.3);
        if (che == Impiego::bombardamento && b && static_cast<int>(p.x + p.y) % 5 < 2) b = nullptr;       // due volte su cinque la stazione o il campo, come prima
        return b ? b->p : V3{};
    };
    auto quanto_lavora = [&](int rep) {                 // la consegna del comandante [S]
        if (sc.reparti[S(rep)].fermo(g)) return 0.0;
        const auto i = m.consegne.find(rep);
        if (i == m.consegne.end()) return 1.0;
        return i->second == Consegna::spingere ? 1.35 : i->second == Consegna::risparmiare ? 0.65 : i->second == Consegna::fermi ? 0.0 : i->second == Consegna::addestrare ? 0.6 : 1.0;
    };
    // --- prima chi ha un lavoro da fare
    for (std::size_t i = 0; i < sc.reparti.size(); ++i) {
        const Reparto& r = sc.reparti[i];
        if (!conta(r, g) || r.lavoro == Mestiere::caccia || campo_di(m.terra.linea, r, g) < 0) continue;
        const int rep = static_cast<int>(i), tipo = r.tipo(g);
        const TipoAereo& t = sc.tipi[S(tipo)];
        const double spinta = battaglia(g, alleata(r.parte));
        // un settore che nessuno guarda da troppo: il comando d'armata ci manda i vicini
        std::string cieco;
        for (std::size_t j = 0; j < sc.settori.size(); ++j)
            if (const Disegno& w = vuole(r, sc.settori[j].nome); sc.settori[j].nome != r.settore && w.vecchie > 8 && w.visto < 0.35 && piano_(m.terra.linea.punto(w.buio, 0), sc.luoghi[S(campo_di(m.terra.linea, r, g))].p) < 48000 && (cieco.empty() || w.vecchie > vuole(r, cieco).vecchie)) cieco = sc.settori[j].nome;
        for (int n = quante(k, r.voli * PIU * spinta * (vuole(r, r.settore).che == Mira::risparmiare ? 0.8 : 1.03) * quanto_lavora(rep)); n > 0;) {
            const std::string dove_va = !cieco.empty() && r.lavoro != Mestiere::bombardamento && kc.uniforme() < 0.28 ? cieco : r.settore;
            const auto& se = sc.settore(dove_va);
            const Disegno& dis = vuole(r, dove_va);
            Uscita q;
            q.reparto = rep, q.tipo = tipo;
            double metro = k.uniforme(std::min(se.da, se.a), std::max(se.da, se.a));
            std::vector<V3> via;
            const double c = k.uniforme();
            const double tiro_ = dis.che == Mira::battere ? 0.66 : dis.che == Mira::vedere || dis.che == Mira::prepararsi ? 0.36 : 0.48;      // quanti lavorano per i cannoni, e quanti per l'ufficio fotografico [S]
            q.che = r.lavoro == Mestiere::lontana ? Impiego::lontana : r.lavoro == Mestiere::bombardamento ? Impiego::bombardamento : c < (r.lavoro == Mestiere::assalto ? 0.75 : 0.06 + 0.10 * std::max(0.0, spinta - 1) + (dis.che == Mira::affamare ? 0.06 : 0.0)) ? Impiego::assalto : c < tiro_ ? Impiego::tiro : Impiego::ricognizione;
            double dura = 1.6;
            int aerei = 1;
            if (q.che == Impiego::ricognizione) metro = da_vedere(r, std::min(se.da, se.a), std::max(se.da, se.a), metro);
            const bool in_rosso = kc.uniforme() < (q.che == Impiego::bombardamento ? (dis.che == Mira::affamare ? 0.75 : 0.35) : dis.che == Mira::battere || dis.che == Mira::prepararsi ? 0.6 : 0.25);      // si va su quello che il comando ha segnato, o si cerca da sé [S]
            if (in_rosso && dis.batteria && q.che == Impiego::tiro) metro = comandi::metro_di(dis.batteria_p);
            switch (q.che) {
                case Impiego::tiro: {
                    q.quota = k.uniforme(1200, 2000);
                    q.meta = punto_(r, metro, k.uniforme(2500, 5500));
                    const V3 a = punto_(r, metro - 2200, -900), b = punto_(r, metro + 2200, -900);
                    const int giri = 9 + static_cast<int>(k.uniforme(0, 9));
                    for (int j = 0; j < giri; ++j) via.push_back(j % 2 ? a : b);
                    q.oltre = 0.6 * giri;
                    break;
                }
                case Impiego::assalto: {
                    q.quota = k.uniforme(350, 900), q.meta = punto_(r, metro, k.uniforme(700, 5000));
                    via = {punto_(r, metro, -2500), q.meta, punto_(r, metro + 1500, 1500), q.meta, punto_(r, metro, -2500)}, aerei = dado(k, 0.5) ? 2 : 1, q.oltre = 12;
                    break;
                }
                case Impiego::bombardamento: {     // un campo, una stazione, un deposito: dieci, venti chilometri di là
                    q.quota = t.notte ? k.uniforme(900, 2100) : k.uniforme(2200, 3400);
                    std::vector<V3> dove_;
                    for (const auto& w : sc.reparti) if (conta(w, g) && alleata(w.parte) != alleata(r.parte) && campo_di(m.terra.linea, w, g) >= 0) dove_.push_back(sc.luoghi[S(campo_di(m.terra.linea, w, g))].p);
                    for (const auto& w : te.paesi) if (w.x <= te.est_guerra && m.terra.linea.nostra(w.x, w.y) != alleata(r.parte) && w.raggio > 400) dove_.push_back({w.x, w.y, 0});
                    if (dove_.empty()) dove_.push_back(punto_(r, metro, 9000));      // non è rimasto un paese da colpire: le strade della ritirata
                    q.meta = dove_[static_cast<std::size_t>(k.uniforme() * static_cast<double>(dove_.size()))], via = {q.meta}, aerei = 1 + static_cast<int>(k.uniforme(0, 2.6)), q.oltre = 34;
                    break;
                }
                case Impiego::lontana: {
                    q.quota = k.uniforme(3600, 4800), q.meta = punto_(r, metro, k.uniforme(22000, 48000)), via = {q.meta, punto_(r, metro + 9000, 20000)}, q.oltre = 45;
                    break;
                }
                default: {
                    q.quota = std::clamp(k.uniforme(2200, 4300), 1500.0, 4500.0);
                    const double fondo = k.uniforme(3000, 11000), l = k.uniforme(1800, 4200) * (dado(k, 0.5) ? 1 : -1);
                    q.meta = punto_(r, metro, fondo), via = {punto_(r, metro, -1000), punto_(r, metro - l, fondo), punto_(r, metro + l, fondo), punto_(r, metro + l, fondo * 0.6), punto_(r, metro - l, fondo * 0.6), punto_(r, metro - 1.6 * l, fondo * 0.8), punto_(r, metro + 1.6 * l, fondo * 0.8), punto_(r, metro, -1000)}, q.oltre = 22 + fondo / 900;
                }
            }
            if (r.marina) {      // dall'altra parte del golfo: su e giù lungo la costa, a cercare sommergibili [F, dossier 65]
                const V3 a = te.da_geo(45.50, 13.42), b = te.da_geo(45.08, 13.42);
                const double f = kc.uniforme(0.2, 0.8);
                q.che = Impiego::pattuglia, q.quota = kc.uniforme(350, 700), q.meta = a + (b - a) * f, q.oltre = 0, aerei = 1;
                via = {q.meta, q.meta + V3{kc.uniforme(-9000, -3000), kc.uniforme(-6000, 6000), 0}, q.meta + (b - a) * 0.15, q.meta};
            }
            // chi attacca o dirige il tiro va su qualcosa che c'è: il più vicino al punto scelto, fra quello che i comandi conoscono
            if (q.che == Impiego::assalto || q.che == Impiego::tiro || q.che == Impiego::bombardamento)
                if (const V3 b = in_rosso && q.che == Impiego::bombardamento && dis.deposito ? dis.deposito_p : in_rosso && q.che != Impiego::bombardamento && dis.batteria && spinta < 1.8 ? dis.batteria_p : da_colpire(q.meta, q.che, alleata(r.parte)); norma(b) > 1) {
                    for (auto& w : via) if (norma(w - q.meta) < 1) w = b;
                    q.meta = b;
                }
            aerei = std::min(aerei, n), n -= aerei;
            q.parte = 0, rotta(q, sc.luoghi[S(campo_di(m.terra.linea, r, g))].p, via, t.vel), dura = q.torna;
            const double h = t.notte ? al_buio(q.che, dura) : quando(q.che, dura);
            if (h < 0) continue;
            q.parte = h, rotta(q, sc.luoghi[S(campo_di(m.terra.linea, r, g))].p, via, t.vel);
            if (!uomini(q, rep, aerei, t.posti > 1, spinta > 1.8 ? 3 : 2)) continue;
            q.luogo = te.dove(q.meta.x, q.meta.y), metti(std::move(q));
        }
    }
    const std::size_t lavori = u.size();
    // --- poi i caccia
    for (std::size_t i = 0; i < sc.reparti.size(); ++i) {
        const Reparto& r = sc.reparti[i];
        if (!conta(r, g) || r.lavoro != Mestiere::caccia || campo_di(m.terra.linea, r, g) < 0) continue;
        const int rep = static_cast<int>(i), tipo = r.tipo(g);
        const TipoAereo& t = sc.tipi[S(tipo)];
        const bool noi = alleata(r.parte);
        const double spinta = battaglia(g, noi);
        // la massa: dove il comando ha più bisogno si mandano anche i vicini. Nel giugno 1918 la caccia italiana fu raccolta e gettata sul Piave [F]; quanta parte, è stima [S]
        std::string altrove;
        for (std::size_t j = 0; j < sc.settori.size(); ++j) {
            if (sc.settori[j].nome == r.settore) continue;
            const Disegno& w = vuole(r, sc.settori[j].nome);
            const V3 li = m.terra.linea.punto(0.5 * (sc.settori[j].da + sc.settori[j].a), 0);
            if ((w.che == Mira::cielo || (w.che == Mira::battaglia && w.batterie > vuole(r, r.settore).batterie)) && vuole(r, r.settore).che != Mira::cielo && piano_(li, sc.luoghi[S(campo_di(m.terra.linea, r, g))].p) < 38000 && (altrove.empty() || w.persi > vuole(r, altrove).persi)) altrove = sc.settori[j].nome;
        }
        const V3 casa = sc.luoghi[S(campo_di(m.terra.linea, r, g))].p;
        const double presta = altrove.empty() ? 0.0 : noi && g >= giorno_di(1918, 6, 6) && g <= giorno_di(1918, 6, 26) ? 0.55 : 0.30;
        int presenti = 0;
        for (const auto& p : m.gente) presenti += p.reparto == rep && p.pilota && p.stato == Stato::attivo;
        for (int n = quante(k, r.voli * PIU * spinta * std::min(1.1, presenti / (0.85 * r.piloti)) * quanto_lavora(rep)); n > 0;) {
            Uscita q;
            q.reparto = rep, q.tipo = r.misti.empty() ? tipo : r.tipo(g, Casuale(static_cast<std::uint64_t>(g) * 977 + i * 31 + u.size() * 7 + 5).uniforme());      // un dado a parte: quelli del giorno restano gli stessi
            int aerei = r.parte == Bandiera::britannica ? 3 + static_cast<int>(k.uniforme(0, 3)) : 2 + static_cast<int>(k.uniforme(0, 2.7));
            aerei = std::min(aerei, std::max(1, n)), n -= aerei;
            const std::string dove_va = kc.uniforme() < presta ? altrove : r.settore;
            const auto& se = sc.settore(dove_va);
            // una scorta, se qualcuno dei nostri va a fotografare da queste parti e non ne ha già una. I ricognitori britannici volano da soli [F 09 §5.5]
            int da_scortare = -1;
            if (dado(k, r.parte == Bandiera::britannica ? 0.10 : vuole(r, dove_va).che == Mira::cielo ? 0.50 : 0.31))
                for (std::size_t j = 0; j < lavori; ++j) {
                    const auto& w = u[j];
                    const Reparto& wr = sc.reparti[S(w.reparto)];
                    if (alleata(wr.parte) != noi || wr.parte == Bandiera::britannica || sc.settori[S(comandi::settore_di(comandi::metro_di(w.meta)))].nome != dove_va || w.parte > notte || w.che == Impiego::tiro || w.che == Impiego::lontana) continue;
                    if (std::none_of(u.begin(), u.end(), [&](const Uscita& x) { return x.protegge == w.id; })) { da_scortare = static_cast<int>(j); break; }
                }
            if (da_scortare >= 0) {        // partono prima, per arrivare in quota insieme, e gli stanno sopra
                const Uscita& w = u[S(da_scortare)];
                q.che = Impiego::scorta, q.protegge = w.id, q.quota = w.quota + 250, q.meta = w.meta, q.luogo = w.luogo, q.oltre = w.oltre;
                q.via = {casa}, q.quando = {w.quando[1] - 0.05 - piano_(casa, w.via[1]) / (t.vel * 0.8 * 1000)}, q.parte = q.quando[0];
                for (std::size_t j = 1; j + 1 < w.via.size(); ++j) q.via.push_back(w.via[j] + V3{120, 80, 250}), q.quando.push_back(w.quando[j]);
                q.torna = q.quando.back() + piano_(casa, q.via.back()) / (t.vel * 0.8 * 1000), q.via.push_back(casa), q.quando.push_back(q.torna);
                if (q.parte > alba_ - 0.2 && dado(k, si_vola(cielo(g, q.parte), q.che)) && uomini(q, rep, aerei, false, spinta > 1.8 ? 3 : 2)) metti(std::move(q));
                continue;
            }
            const double metro = k.uniforme(std::min(se.da, se.a), std::max(se.da, se.a)), c = k.uniforme();
            q.che = c < 0.03 ? Impiego::pallone : c < 0.03 + (spinta > 1.8 ? 0.22 : 0.05) ? Impiego::assalto : Impiego::pattuglia;
            std::vector<V3> via;
            if (q.che == Impiego::pallone) {
                q.quota = k.uniforme(1400, 2200), q.posto = noi ? 8 : 0;
                for (int j = 0; j < 8; ++j) if (const int w = (noi ? 8 : 0) + j; regge(m.terra.linea, w) && piano_(posto_pallone(w), punto_(r, metro, 0)) < piano_(posto_pallone(q.posto), punto_(r, metro, 0))) q.posto = w;
                q.meta = posto_pallone(q.posto), via = {punto_(r, metro, -1500), q.meta, punto_(r, metro, -2500)}, q.oltre = 8, aerei = std::min(aerei, 3);
            } else if (q.che == Impiego::assalto) {
                q.quota = k.uniforme(300, 700), q.meta = punto_(r, metro, k.uniforme(600, 4500)), via = {punto_(r, metro, -2500), q.meta, punto_(r, metro + 1500, 1200), q.meta, punto_(r, metro, -2500)}, q.oltre = 11;
            } else {                       // su e giù per il settore. I britannici stanno di là, gli altri a cavallo della linea [F 09 §6.7; S]
                const double fondo = r.parte == Bandiera::britannica ? k.uniforme(1500, 8000) : r.parte == Bandiera::italiana ? k.uniforme(-2500, 4000) : k.uniforme(-3500, 3000), l = k.uniforme(4500, 8500);
                q.quota = k.uniforme(2300, 4400), q.meta = punto_(r, metro, fondo);
                const int giri = 8 + static_cast<int>(k.uniforme(0, 7));
                for (int j = 0; j < giri; ++j) via.push_back(punto_(r, metro + (j % 2 ? l : -l), fondo + (j / 2 % 2 ? 800 : 0)));
                q.oltre = fondo > 0 ? 4.2 * giri : fondo > -1500 ? 1.3 * giri : 0;
            }
            if (r.marina && !noi && q.che == Impiego::pattuglia && kc.uniforme() < 0.7) {      // sette volte su dieci stanno sul golfo, a coprire Trieste e la costa [S]
                const V3 a = te.da_geo(45.62, 13.45), b = te.da_geo(45.22, 13.38);
                q.meta = a + (b - a) * kc.uniforme(0, 1), q.oltre = 0, via = {q.meta, a, b, a, q.meta}, aerei = std::min(aerei, 3);
            }
            q.parte = 0, rotta(q, casa, via, t.vel);
            const double h = quando(q.che, q.torna);
            if (h < 0) continue;
            q.parte = h, rotta(q, casa, via, t.vel);
            if (!uomini(q, rep, aerei, false, spinta > 1.8 ? 3 : 2)) continue;
            q.luogo = te.dove(q.meta.x, q.meta.y), metti(std::move(q));
        }
    }
    // --- infine gli allarmi: una vedetta telefona, e qualcuno parte incontro a chi ha passato la linea
    const std::size_t tutti = u.size();
    for (std::size_t j = 0; j < tutti; ++j) {
        const Uscita w = u[j];
        if (w.oltre < 6 || w.parte > notte - 0.5 || w.via.size() < 3 || !dado(k, w.che == Impiego::pattuglia ? 0.05 : w.che == Impiego::bombardamento ? 0.45 : 0.16)) continue;
        const bool loro = !alleata(sc.reparti[S(w.reparto)].parte);
        const std::size_t meta_ = w.via.size() / 2;
        const double h = w.quando[meta_];
        int meglio = -1;
        double d = 34000;
        for (std::size_t i = 0; i < sc.reparti.size(); ++i) {
            const Reparto& r = sc.reparti[i];
            if (r.lavoro != Mestiere::caccia || !conta(r, g) || alleata(r.parte) != loro || quanto_lavora(static_cast<int>(i)) <= 0 || campo_di(m.terra.linea, r, g) < 0) continue;
            if (const double q = piano_(sc.luoghi[S(campo_di(m.terra.linea, r, g))].p, w.via[meta_]) * k.uniforme(0.8, 1.3); q < d) d = q, meglio = static_cast<int>(i);
        }
        if (meglio < 0) continue;
        const Reparto& r = sc.reparti[S(meglio)];
        Uscita q;
        q.reparto = meglio, q.tipo = r.misti.empty() ? r.tipo(g) : r.tipo(g, Casuale(static_cast<std::uint64_t>(g) * 977 + S(meglio) * 31 + u.size() * 7 + 5).uniforme()), q.che = Impiego::allarme, q.quota = w.quota + k.uniforme(-300, 350), q.meta = w.via[meta_], q.luogo = w.luogo, q.oltre = 2;
        const V3 casa = sc.luoghi[S(campo_di(m.terra.linea, r, g))].p;
        const double v = sc.tipi[S(q.tipo)].vel * 0.86 * 1000;
        q.parte = h - 0.10 - piano_(casa, q.meta) / v;
        if (q.parte < alba_ - 0.1 || !dado(k, si_vola(cielo(g, q.parte), q.che))) continue;
        q.via = {casa, q.meta, w.via[std::min(meta_ + 1, w.via.size() - 2)], casa}, q.quando = {q.parte, h, w.quando[std::min(meta_ + 1, w.via.size() - 2)] + 0.02, 0};
        q.quando[3] = q.torna = q.quando[2] + piano_(casa, q.via[2]) / v;
        for (std::size_t i = 1; i < 3; ++i) q.via[i].z = q.quota;
        if (uomini(q, meglio, 2 + static_cast<int>(k.uniforme(0, 2)), false, 3)) metti(std::move(q));
    }
    return u;
}

// ---------------------------------------------------------------- uno scontro, a giri di venti secondi

struct Fronte::Mischia {
    struct Chi {
        int uscita = 0, posto = 0, id = 0, dietro = -1;
        bool alleato = true, caccia = true, protetto = false;
        double forza = 1, difesa = 0, vel = 180, mano = 0.5, coraggio = 0.5, prudenza = 0.5, disciplina = 0.5, mira = 0.5, tiro_dietro = 0.3;
        int stato = 0;                             // 0 combatte, 1 se n'è andato, 2 cade
        std::vector<int> da;                       // chi l'ha colpito
        double colpi = 1;                          // quanto gli resta nei nastri
    };
    std::vector<Chi> v;
};

void Fronte::perde(Mondo& m, Persona& q, int g, double ora, V3 p, Stato come, int giorni, const std::string& testo) {
    if (q.stato == Stato::caduto) return;
    q.stato = come, q.fino = g + giorni, q.vita.push_back({g, testo});
    if (come == Stato::ferito) ++q.conto.ferite;
    const auto che = come == Stato::caduto ? Notizia::Che::morto : come == Stato::ferito ? Notizia::Che::ferito : Notizia::Che::preso;
    evento(m, {g, ora, che, q.id, -1, p, 0, false, false, q.gia + q.conto.riconosciute >= 5 ? 3 : 1, q.firma() + ": " + testo});
}

// Chiedere una vittoria e vedersela riconoscere sono due cose. Servono testimoni; di là dalla linea è più difficile; ogni parte ha le sue regole [F 09 §4.2, §4.3]
void Fronte::vittoria(Mondo& m, Persona& chi, const Persona* vinto, int g, double ora, V3 p, bool certa, bool vista_da_terra, Casuale& k) const {
    ++chi.conto.chieste, ++m.conti[g].chieste[alleata(chi.parte) ? 0 : 1];
    const double si = certa ? (vista_da_terra ? 0.96 : 0.62) : chi.parte == Bandiera::austriaca ? 0.42 : chi.parte == Bandiera::britannica ? 0.80 : chi.parte == Bandiera::tedesca ? 0.45 : 0.20;
    if (!dado(k, si)) return;
    const int prima = chi.vittorie();
    chi.vince(g);
    const std::string dove_ = Teatro::piave().dove(p.x, p.y);
    chi.vita.push_back({g, f("Vittoria numero %.0f, ", chi.vittorie()) + dove_ + (vinto && certa ? " (" + vinto->cognome() + ")" : std::string()) + "."});
    const int dopo = chi.vittorie();
    // le medaglie arrivano col numero: non c'era una soglia scritta, questa è una stima [S]
    struct Premio { Bandiera parte; int n; bool ufficiale; const char* nome; };
    static constexpr Premio PREMI[]{{Bandiera::italiana, 2, false, "medaglia di bronzo"}, {Bandiera::italiana, 5, false, "medaglia d'argento"}, {Bandiera::italiana, 10, false, "seconda medaglia d'argento"}, {Bandiera::italiana, 18, false, "medaglia d'oro"},
        {Bandiera::britannica, 4, true, "Military Cross"}, {Bandiera::britannica, 9, true, "barretta alla Military Cross"}, {Bandiera::britannica, 15, true, "Distinguished Service Order"},
        {Bandiera::austriaca, 1, false, "medaglia di bronzo al valore"}, {Bandiera::austriaca, 3, false, "medaglia d'argento di 2ª classe"}, {Bandiera::austriaca, 5, false, "medaglia d'argento di 1ª classe"}, {Bandiera::austriaca, 9, false, "medaglia d'oro al valore"},
        {Bandiera::tedesca, 1, false, "croce di ferro di 2ª classe"}, {Bandiera::tedesca, 3, false, "croce di ferro di 1ª classe"}, {Bandiera::tedesca, 8, true, "croce di cavaliere di Hohenzollern con le spade"}};
    for (const auto& q : PREMI)
        if (q.parte == chi.parte && prima < q.n && dopo >= q.n && (!q.ufficiale || chi.ufficiale())) {
            chi.medaglie += (chi.medaglie.empty() ? "" : ", ") + std::string(q.nome), chi.vita.push_back({g, "Riceve la " + std::string(q.nome) + "."});
            if (dopo >= 5) evento(m, {g, 20, Notizia::Che::medaglia, chi.id, -1, {}, 0, false, false, 1, chi.nome + ": " + q.nome + "."});
        }
    sorpassi(m, chi, g, ora, p);
    if (prima < 5 && dopo >= 5) evento(m, {g, ora, Notizia::Che::medaglia, chi.id, -1, p, 0, false, false, 3, chi.nome + " è un asso: cinque vittorie."});
}

// Chi sale lo si nota: chi arriva in testa, chi entra fra i primi dieci. Di chi gioca si dice sempre chi ha passato
void Fronte::sorpassi(Mondo& m, const Persona& chi, int g, double ora, V3 p) {
    const int ora_ne_ha = chi.vittorie(), prima = ora_ne_ha - 1;
    const bool voi = chi.id == VOI_ALLEATI || chi.id == VOI_IMPERIALI;
    int primo_ = 0, primo_suo = 0, davanti = 0, davanti_prima = 0, passati = 0;
    const Persona *in_testa = nullptr, *suo = nullptr, *ultimo = nullptr;
    for (const auto& q : m.gente) {
        if (q.id == chi.id || q.stato == Stato::atteso) continue;
        const int v = q.vittorie();
        if (v > primo_) primo_ = v, in_testa = &q;
        if (q.parte == chi.parte && v > primo_suo) primo_suo = v, suo = &q;
        davanti += v > ora_ne_ha, davanti_prima += v > prima;
        if (v == prima && v > 0) ++passati, ultimo = !ultimo || (q.vera && !ultimo->vera) ? &q : ultimo;
    }
    auto di = [&](int peso, std::string s, const Persona* altro) { evento(m, {g, ora, Notizia::Che::classifica, chi.id, altro ? altro->id : -1, p, 0, false, voi, peso, std::move(s)}); };
    static const char* const SUOI[]{"gli italiani", "i britannici", "gli austro-ungarici", "i tedeschi"};
    const std::string n = std::to_string(ora_ne_ha) + " vittorie";
    if (ora_ne_ha >= 5 && in_testa && ora_ne_ha > primo_ && prima <= primo_) return di(3, chi.nome + " è solo in testa a tutti i piloti del fronte: " + n + ", una più di " + in_testa->cognome() + ".", in_testa);
    if (ora_ne_ha >= 5 && in_testa && ora_ne_ha == primo_) return di(2, chi.nome + " raggiunge " + in_testa->cognome() + " in testa a tutti: " + n + ".", in_testa);
    if (ora_ne_ha >= 5 && suo && ora_ne_ha > primo_suo && prima <= primo_suo) return di(2, chi.nome + " è il primo fra " + SUOI[S(static_cast<int>(chi.parte))] + ": " + n + ", una più di " + suo->cognome() + ".", suo);
    if (ora_ne_ha >= 5 && davanti < 10 && davanti_prima >= 10) return di(voi ? 2 : 1, chi.nome + " entra fra i primi dieci del fronte: " + n + ".", nullptr);
    if (voi && passati) di(1, chi.nome + " passa avanti a " + ultimo->nome + (passati > 1 ? " e ad altri " + std::to_string(passati - 1) : std::string()) + ": posto " + std::to_string(davanti + 1) + " fra tutti.", ultimo);
}

void Fronte::dirama(Mondo& m, int g) {
    Bollettino& b = m.conti[g];
    bollettino::Giornata d;
    d.giorno = g, d.voli = b.voli, d.scontri = b.scontri;
    if (const auto i = m.terra.conti.find(g); i != m.terra.conti.end()) d.terra = &i->second;
    if (const auto i = m.terra.conti.find(g - 1); i != m.terra.conti.end()) d.prima = &i->second;
    for (int s : {0, 1}) d.chiesti[s] = b.chieste[s] - b.palloni_di[s], d.da_terra[s] = b.da_terra[s], d.palloni[s] = b.palloni_di[s], d.bombe[s] = b.bombe_di[s];
    d.perduti[0] = b.alleati_giu, d.perduti[1] = b.imperiali_giu;
    b.nominati.clear();
    for (const auto& p : m.gente) {
        if (alleata(p.parte) || p.vinti.empty() || p.vinti.back() < g) continue;
        const int a = classifica::vittorie_al(p, g), da = classifica::vittorie_al(p, g - 1) + 1;
        if (a >= da && a >= bollettino::NOMINA) d.nomi.push_back({(std::string("AEIOUÖÜ").find(p.titolo()[0]) != std::string::npos ? "l'" : "il ") + p.titolo() + " " + p.cognome(), da, a}), b.nominati.push_back(p.id);
    }
    b.testo[0] = bollettino::scrivi(d, true), b.testo[1] = bollettino::scrivi(d, false);
}

void Fronte::scontro(Mondo& m, std::vector<Uscita>& u, int a, int b, int g, double ora, V3 dove_, Casuale& k, bool da_a, bool da_b) const {
    const Schieramento& sc = Schieramento::piave();
    const Teatro& te = Teatro::piave();
    Mischia z;
    std::vector<int> dentro{a, b};
    for (std::size_t i = 0; i < u.size(); ++i)         // chi scorta e chi è scortato combattono insieme
        for (int q : {a, b})
            if (static_cast<int>(i) != a && static_cast<int>(i) != b && u[i].in_volo(ora) && !u[i].interrotta && !u[i].vista && (u[i].protegge == u[S(q)].id || u[S(q)].protegge == u[i].id)) dentro.push_back(static_cast<int>(i));
    for (int q : dentro) {
        Uscita& w = u[S(q)];
        const TipoAereo& t = sc.tipi[S(w.tipo)];
        for (std::size_t i = 0; i < w.piloti.size(); ++i) {
            const Persona* p = trova(m, w.piloti[i]);
            if (!p || p->stato != Stato::attivo) continue;
            Mischia::Chi c;
            c.uscita = q, c.posto = static_cast<int>(i), c.id = p->id, c.dietro = w.dietro[i], c.alleato = alleata(p->parte), c.caccia = t.forza > 0 && t.posti < 3, c.protetto = !c.caccia;
            c.forza = std::max(0.25, t.forza), c.difesa = t.dietro, c.vel = t.vel, c.mano = p->mano(), c.coraggio = p->indole.coraggio, c.prudenza = p->indole.prudenza, c.disciplina = p->indole.disciplina, c.mira = p->indole.mira * (0.5 + 0.5 * p->esperienza);
            if (const Persona* o = c.dietro >= 0 ? trova(m, c.dietro) : nullptr) c.tiro_dietro = o->indole.mira * (0.45 + 0.55 * o->esperienza);
            z.v.push_back(std::move(c));
        }
    }
    int noi = 0, loro = 0;
    for (const auto& c : z.v) (c.alleato ? noi : loro)++;
    if (!noi || !loro) return;
    const double sorpresa_a = da_a && !da_b ? 2.6 : 1, sorpresa_b = da_b && !da_a ? 2.6 : 1;    // chi non ha visto arrivare l'altro paga il primo giro
    const bool a_alleata = alleata(sc.reparti[S(u[S(a)].reparto)].parte);
    const int giri = 6 + static_cast<int>(k.uniforme(0, 9));
    int giu = 0;
    std::string chi_cade;
    auto cade = [&](Mischia::Chi& c, double t_) {
        c.stato = 2, ++giu;
        Persona& p = *trova(m, c.id);
        Persona* o = c.dietro >= 0 ? trova(m, c.dietro) : nullptr;
        const V3 qui = dove_ + V3{k.uniforme(-1500, 1500), k.uniforme(-1500, 1500), 0};
        const bool di_qua = m.terra.linea.nostra(qui.x, qui.y) == c.alleato, fuoco = dado(k, 0.24);
        ++p.conto.abbattuto;
        const double sorte_ = k.uniforme();        // perché cade: il pilota, il fuoco, il legno, il motore
        const bool motore = !fuoco && sorte_ > 0.52, legno = !fuoco && sorte_ > 0.40 && !motore;
        const bool paracadute = c.alleato ? false : dado(k, 0.25) && g > giorno_di(1918, 4, 1);              // da parte austro-ungarica qualcuno l'aveva [F: Bönsch]
        const double muore = motore ? 0.10 : fuoco ? (paracadute ? 0.25 : 0.86) : legno ? (paracadute ? 0.30 : 0.95) : 0.82;
        const std::string luogo_ = te.dove(qui.x, qui.y);
        auto sorte = [&](Persona& q, double pm) {
            if (dado(k, pm)) perde(m, q, g, t_, qui, Stato::caduto, 0, std::string(fuoco ? "abbattuto in fiamme, " : legno ? "l'aereo si spezza in volo, " : "abbattuto, ") + luogo_ + ".");
            else if (const std::string come = paracadute && (fuoco || legno) ? "si lancia col paracadute" : fuoco ? "a terra con l'aereo in fiamme" : legno ? "cade con l'aereo a pezzi e si salva" : "costretto a terra"; !di_qua && !dado(k, 0.05))
                perde(m, q, g, t_, qui, Stato::prigioniero, 0, come + " oltre le linee, " + luogo_ + ": prigioniero.");
            else if (dado(k, motore ? 0.18 : 0.75)) perde(m, q, g, t_, qui, Stato::ferito, 15 + static_cast<int>(k.uniforme(0, 150)), "abbattuto e ferito, " + luogo_ + ".");
            else q.vita.push_back({g, "Abbattuto " + luogo_ + ", torna al reparto a piedi."});
        };
        // chi l'ha colpito la chiede, tutti e intera [F 09 §4.3]; prima si scrive la caduta, poi la vittoria
        sorte(p, muore);
        if (o) sorte(*o, muore * 0.95);
        Notizia e{g, t_, Notizia::Che::abbattuto, c.da.empty() ? -1 : c.da.back(), p.id, qui, 0, fuoco, false, p.vittorie() >= 5 ? 3 : 2, ""};
        const Persona* v = c.da.empty() ? nullptr : trova(m, c.da.back());
        e.testo = (v ? v->firma() + " (" + sc.reparti[S(v->reparto)].nome + ") abbatte " : std::string("Cade ")) + p.firma() + " (" + sc.reparti[S(p.reparto)].nome + "), " + luogo_ + ".";
        evento(m, std::move(e));
        Bollettino& bo = m.conti[g];
        (c.alleato ? bo.alleati_giu : bo.imperiali_giu)++;
        const bool vista = m.terra.linea.nostra(qui.x, qui.y) != c.alleato || std::abs(m.terra.linea.dal(qui.x, qui.y)) < 2500;
        std::vector<int> da = c.da;
        std::sort(da.begin(), da.end()), da.erase(std::unique(da.begin(), da.end()), da.end());
        for (int q : da) if (Persona* w = trova(m, q); w && w->pilota) vittoria(m, *w, &p, g, t_, qui, true, vista, k);
    };
    for (int giro = 0; giro < giri; ++giro) {
        const double t_ = ora + giro / 180.0;
        std::vector<int> ordine(z.v.size());
        for (std::size_t i = 0; i < ordine.size(); ++i) ordine[i] = static_cast<int>(i);
        for (std::size_t i = ordine.size(); i > 1; --i) std::swap(ordine[i - 1], ordine[static_cast<std::size_t>(k.uniforme() * static_cast<double>(i))]);
        int vivi[2]{0, 0}, cacce[2]{0, 0};
        for (const auto& c : z.v) if (c.stato == 0) ++vivi[c.alleato], cacce[c.alleato] += c.caccia;
        if (!vivi[0] || !vivi[1]) break;
        for (int i : ordine) {
            auto& c = z.v[S(i)];
            if (c.stato || !c.caccia || c.colpi <= 0) continue;
            // la preda: chi è scortato vale di più, chi è già colpito anche
            int preda = -1;
            double meglio = -1;
            for (std::size_t j = 0; j < z.v.size(); ++j) {
                const auto& x = z.v[j];
                if (x.stato || x.alleato == c.alleato) continue;
                if (const double v = k.uniforme() + (x.protetto ? 0.55 : 0) + 0.5 * static_cast<double>(x.da.size()); v > meglio) meglio = v, preda = static_cast<int>(j);
            }
            if (preda < 0) break;
            auto& x = z.v[S(preda)];
            const double primo_giro = giro == 0 ? (c.alleato == a_alleata ? sorpresa_a : sorpresa_b) : 1;
            const double contro = x.caccia ? std::pow(c.forza / x.forza, 1.6) * std::exp(2.0 * (c.mano - x.mano)) : 1.5 * std::exp(0.9 * (c.mano - x.mano)) * std::clamp(c.vel / x.vel, 0.7, 1.5);
            if (!dado(k, std::clamp(0.098 * contro * primo_giro * (0.6 + 0.8 * c.coraggio), 0.0, 0.6))) continue;
            c.colpi -= 0.18;
            // chi è attaccato da dietro e ha un uomo che spara risponde
            if (x.difesa > 0 && dado(k, 0.13 * x.difesa * (0.4 + 1.2 * x.tiro_dietro))) {
                const double q = k.uniforme();
                if (x.dietro >= 0) c.da.push_back(x.dietro);
                if (q < 0.16) { cade(c, t_); continue; }
                if (q < 0.60) {
                    c.stato = 1;
                    if (dado(k, 0.25)) perde(m, *trova(m, c.id), g, t_, dove_, Stato::ferito, 10 + static_cast<int>(k.uniforme(0, 80)), "ferito attaccando un biposto, " + te.dove(dove_.x, dove_.y) + ".");
                    continue;
                }
            }
            if (!dado(k, 0.26 + 0.62 * c.mira)) continue;
            x.da.push_back(c.id);
            const double q = k.uniforme() - 0.06 * static_cast<double>(x.da.size() - 1);
            if (q < 0.27) cade(x, t_);
            else if (q < 0.62) {               // colpito, molla: giù in picchiata verso casa. Chi l'ha preso può credere d'averlo abbattuto
                x.stato = 1;
                if (dado(k, 0.22)) perde(m, *trova(m, x.id), g, t_, dove_, Stato::ferito, 10 + static_cast<int>(k.uniforme(0, 100)), "ferito in combattimento, " + te.dove(dove_.x, dove_.y) + ".");
                else if (x.dietro >= 0 && dado(k, 0.22)) perde(m, *trova(m, x.dietro), g, t_, dove_, dado(k, 0.3) ? Stato::caduto : Stato::ferito, 10 + static_cast<int>(k.uniforme(0, 100)), "colpito in combattimento, " + te.dove(dove_.x, dove_.y) + ".");
                if (Persona* w = trova(m, c.id); w && dado(k, w->parte == Bandiera::britannica ? 0.75 : w->parte == Bandiera::italiana ? 0.42 : 0.36)) vittoria(m, *w, nullptr, g, t_, dove_, false, false, k);
            }
        }
        // chi ne ha abbastanza se ne va. Chi resta solo, chi è prudente, chi ha finito i nastri
        for (auto& c : z.v) {
            if (c.stato) continue;
            const double soli = std::clamp(static_cast<double>(cacce[!c.alleato]) / std::max(1, vivi[c.alleato]) - 1, 0.0, 2.0);
            if (dado(k, 0.045 + 0.13 * c.prudenza * (1 + soli) - 0.05 * c.coraggio + (c.colpi <= 0 ? 0.5 : 0) + (c.protetto ? 0.06 : 0))) c.stato = 1;
        }
    }
    // --- si torna a casa: chi ha combattuto non ha più munizioni né benzina per il resto; chi doveva fotografare, se è rimasto intero, a volte finisce
    int capi_[2]{-1, -1};
    for (int q : dentro) {
        Uscita& w = u[S(q)];
        ++w.scontri;
        const Persona* c = w.piloti.empty() ? nullptr : trova(m, w.piloti[0]);
        const bool parte_ = alleata(sc.reparti[S(w.reparto)].parte);
        if (capi_[parte_] < 0 && c) capi_[parte_] = c->id;
        int salvi = 0;
        for (const auto& x : z.v) {
            if (x.uscita != q) continue;
            salvi += x.stato != 2;
            if (Persona* p = trova(m, x.id)) ++p->conto.scontri, p->fatica = std::min(1.0, p->fatica + 0.05), p->esperienza += (1 - p->esperienza) * 0.03;
            if (Persona* p = x.dietro >= 0 ? trova(m, x.dietro) : nullptr) ++p->conto.scontri, p->esperienza += (1 - p->esperienza) * 0.03;
        }
        const bool prosegue = salvi && sc.tipi[S(w.tipo)].forza <= 0 && c && dado(k, 0.35 + 0.5 * c->indole.coraggio);
        if (prosegue) continue;
        w.interrotta = true;
        const V3 qui = w.dove(ora), casa = w.via.front();
        std::vector<V3> via;
        std::vector<double> qd;
        for (std::size_t i = 0; i < w.via.size() && w.quando[i] < ora; ++i) via.push_back(w.via[i]), qd.push_back(w.quando[i]);
        const double fine = ora + giri / 180.0;
        via.push_back(qui), qd.push_back(ora), via.push_back(qui), qd.push_back(fine), via.push_back(casa), qd.push_back(fine + piano_(qui, casa) / (sc.tipi[S(w.tipo)].vel * 850));
        w.via = std::move(via), w.quando = std::move(qd), w.torna = w.quando.back();
    }
    ++m.conti[g].scontri;
    if (!giu) {
        const Persona *x = trova(m, capi_[1]), *y = trova(m, capi_[0]);
        evento(m, {g, ora, Notizia::Che::scontro, capi_[1], capi_[0], dove_, 0, false, false, 1, maiuscola(x ? sc.reparti[S(x->reparto)].il() : std::string("gli Alleati")) + " e " + (y ? sc.reparti[S(y->reparto)].il() : std::string("gli austro-ungarici")) + " si scontrano " + te.dove(dove_.x, dove_.y) + f(": %.0f contro %.0f, nessuno cade.", noi, loro)});
    }
}

// ---------------------------------------------------------------- a terra

void Fronte::atterra(Mondo& m, Uscita& u, int g, Casuale& k) const {
    const Schieramento& sc = Schieramento::piave();
    const TipoAereo& t = sc.tipi[S(u.tipo)];
    const Meteo c = cielo(g, std::min(23.0, u.torna));
    const bool buio = u.torna > tramonto_di(g) + 0.4;
    u.fatta = true;
    const double ore = u.torna - u.parte;
    // --- quello che chi è tornato ha visto o colpito a terra. I dadi sono a parte: chi vola non se ne accorge
    const bool tornato = !u.interrotta && std::any_of(u.piloti.begin(), u.piloti.end(), [&](int i) { const Persona* p = trova(m, i); return p && p->stato == Stato::attivo; });
    if (tornato) {
        const bool noi = alleata(sc.reparti[S(u.reparto)].parte);
        Casuale kt(seme_ * 48271 + static_cast<std::uint64_t>(u.id) * 69621 + 5);
        const double lavoro = std::min(23.9, 0.5 * (u.parte + u.torna)), sa = g * 24.0 + std::min(23.9, u.torna) + 1.0;       // sviluppare, leggere, telefonare: un'ora [S]
        std::vector<Caso> f_;
        if (u.che == Impiego::ricognizione) guerra::vista(m.terra, u.meta, 2600, 0.62, noi, sa, u.dietro[0] >= 0 ? u.dietro[0] : u.piloti[0]), comandi::fotografata(m.terra, u.meta, noi, sa);
        else if (u.che == Impiego::tiro) {
            if (const Postazione* b = guerra::vicino(m.terra, u.meta, 3000, !noi, false, 0.2)) {      // coi colpi corretti dall'alto la controbatteria arriva a segno
                guerra::vista(m.terra, b->p, 60, 0.8, noi, sa);
                if (dado(kt, 0.30)) guerra::colpita(m.terra, b->p, kt.uniforme(0.08, 0.40), noi, g, lavoro, f_);
            }
        } else if (u.che == Impiego::assalto || u.che == Impiego::bombardamento) {
            const bool con_bombe = t.posti > 1 || u.che == Impiego::bombardamento || sc.reparti[S(u.reparto)].parte == Bandiera::britannica;
            if (con_bombe) guerra::bombe(m.terra, u.meta, static_cast<double>(t.kg) * static_cast<double>(u.piloti.size()), noi, g, lavoro, kt, f_);
        }
        racconta(m, g, f_, u.piloti[0]);
    }
    for (std::size_t i = 0; i < u.piloti.size(); ++i) {
        Persona* p = trova(m, u.piloti[i]);
        if (!p) continue;
        ++m.conti[g].voli, p->vola(u.tipo, g, static_cast<int>(ore * 60));        // chi è caduto quel volo l'ha fatto lo stesso
        Persona* o = u.dietro[i] >= 0 ? trova(m, u.dietro[i]) : nullptr;
        if (o) o->vola(u.tipo, g, static_cast<int>(ore * 60));
        for (Persona* q : {p, o})
            if (q && q->stato == Stato::attivo) q->esperienza += (1 - q->esperienza) * 0.0085 * ore, q->fatica = std::min(1.0, q->fatica + (0.028 + (u.quota > 3500 ? 0.012 : 0)) * ore);
        if (p->stato != Stato::attivo) continue;
        // il lavoro
        if (!u.interrotta) {
            if (u.che == Impiego::ricognizione || u.che == Impiego::lontana) (o ? o : p)->conto.lastre += 8 + static_cast<int>(k.uniforme(0, 17));
            if (u.che == Impiego::tiro && o) ++o->conto.tiri;
            if ((u.che == Impiego::assalto && t.posti > 1) || u.che == Impiego::bombardamento || (u.che == Impiego::assalto && p->parte == Bandiera::britannica)) {
                const int kg = t.kg;
                p->conto.bombe += kg, m.conti[g].bombe += kg, m.conti[g].bombe_di[alleata(p->parte) ? 0 : 1] += kg;
                if (i == 0) evento(m, {g, 0.5 * (u.parte + u.torna), Notizia::Che::bombe, p->id, -1, u.meta, static_cast<double>(kg) * static_cast<double>(u.piloti.size()), false, false, 1, maiuscola(sc.reparti[S(u.reparto)].il()) + " bombarda " + u.luogo + "."});
            }
        }
        // l'atterraggio rompe più aerei del nemico: chi è alle prime ore, il vento, il buio, il fango [F: Ticconi, tre incidenti in 74 voli]
        const double rischio = misto(0.034, 0.0045, liscio(0.05, 0.6, p->esperienza)) * misto(1.4, 0.7, p->indole.guida) * (1 + 0.9 * liscio(7, 15, norma(c.vento) + c.raffica) + 0.6 * c.fango + (buio ? 2.0 : 0.0)) * (1 + 0.8 * p->fatica);
        if (!dado(k, rischio)) continue;
        ++p->conto.incidenti;
        const double q = k.uniforme();
        const V3 casa = u.via.back();
        const std::string dove_ = sc.luoghi[S(std::max(0, campo_di(m.terra.linea, sc.reparti[S(u.reparto)], g)))].nome;
        if (q < 0.055) {
            perde(m, *p, g, u.torna, casa, Stato::caduto, 0, "muore in un incidente di volo a " + dove_ + ".");
            if (o && dado(k, 0.6)) perde(m, *o, g, u.torna, casa, Stato::caduto, 0, "muore in un incidente di volo a " + dove_ + ".");
        } else if (q < 0.16) perde(m, *p, g, u.torna, casa, Stato::ferito, 12 + static_cast<int>(k.uniforme(0, 90)), "ferito in un incidente di volo a " + dove_ + ".");
        else p->vita.push_back({g, "Rompe l'aereo atterrando a " + dove_ + "."});
    }
}

// ---------------------------------------------------------------- una giornata, in ordine di tempo

void Fronte::giornata(Mondo& m, std::vector<Uscita>& u, int g, double fino) const {
    const Schieramento& sc = Schieramento::piave();
    const Teatro& te = Teatro::piave();
    struct Accade { double ora; int tipo, a, b; bool da_a = false, da_b = false; };      // 0 decollo, 1 incontro, 2 contraerea, 3 sortita di chi gioca, 4 pallone, 5 atterraggio
    std::vector<Accade> q;
    const double alba_ = alba_di(g), notte = tramonto_di(g);
    Casuale k0(seme_ * 7368787 + static_cast<std::uint64_t>(g) * 15485863 + 9);
    // --- dove passa ciascuno, minuto per minuto
    struct Passo { int da = 0; std::vector<V3> p; double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; };
    std::vector<Passo> passi(u.size());
    for (std::size_t i = 0; i < u.size(); ++i) {
        auto& w = passi[i];
        w.da = static_cast<int>(std::ceil(u[i].parte * 60));
        for (int t = w.da; t < u[i].torna * 60; ++t) {
            const V3 p = u[i].dove(t / 60.0);
            w.p.push_back(p), w.x0 = std::min(w.x0, p.x), w.x1 = std::max(w.x1, p.x), w.y0 = std::min(w.y0, p.y), w.y1 = std::max(w.y1, p.y);
        }
    }
    auto noi = [&](std::size_t i) { return alleata(sc.reparti[S(u[i].reparto)].parte); };
    auto capo_ = [&](std::size_t i) { return u[i].piloti.empty() ? nullptr : trova(m, u[i].piloti[0]); };
    auto occhi = [&](std::size_t i) {          // più teste guardano, prima si vede; chi siede dietro guarda dietro
        double s = 0;
        for (std::size_t j = 0; j < u[i].piloti.size(); ++j) {
            if (const Persona* p = trova(m, u[i].piloti[j])) s = std::max(s, p->indole.occhi * (0.6 + 0.4 * p->esperienza));
            if (const Persona* p = u[i].dietro[j] >= 0 ? trova(m, u[i].dietro[j]) : nullptr) s = std::max(s, 0.9 * p->indole.occhi * (0.6 + 0.4 * p->esperienza));
        }
        return s + 0.05 * static_cast<double>(u[i].piloti.size());
    };
    for (std::size_t i = 0; i < u.size(); ++i) {
        q.push_back({u[i].parte, 0, static_cast<int>(i), -1}), q.push_back({u[i].torna, 5, static_cast<int>(i), -1});
        Casuale k(seme_ * 31337 + static_cast<std::uint64_t>(u[i].id) * 2147483629u);
        // la contraerea: poco in quota, molto di più per chi vola basso sulle trincee [S]
        const double basso = u[i].che == Impiego::assalto ? 9.0 : u[i].quota < 2000 ? 1.8 : 1.0;
        if (u[i].oltre > 0 && dado(k, 1 - std::exp(-u[i].oltre * 5.5e-5 * basso * static_cast<double>(u[i].piloti.size())))) q.push_back({misto(u[i].parte, u[i].torna, k.uniforme(0.35, 0.7)), 2, static_cast<int>(i), -1});
        if (u[i].che == Impiego::pallone) q.push_back({u[i].quando[std::min<std::size_t>(2, u[i].quando.size() - 1)], 4, static_cast<int>(i), -1});
        if (!noi(i)) continue;
        for (std::size_t j = 0; j < u.size(); ++j) {
            if (noi(j) || passi[i].x0 > passi[j].x1 + 5000 || passi[j].x0 > passi[i].x1 + 5000 || passi[i].y0 > passi[j].y1 + 5000 || passi[j].y0 > passi[i].y1 + 5000) continue;
            const TipoAereo &ti = sc.tipi[S(u[i].tipo)], &tj = sc.tipi[S(u[j].tipo)];
            if (ti.forza <= 0 && tj.forza <= 0) continue;
            Casuale kk(seme_ * 104651 + static_cast<std::uint64_t>(u[i].id) * 50331653u + static_cast<std::uint64_t>(u[j].id) * 12582917u);
            const int da = std::max(passi[i].da, passi[j].da), a = std::min(passi[i].da + static_cast<int>(passi[i].p.size()), passi[j].da + static_cast<int>(passi[j].p.size()));
            double oi = -1, oj = -1;
            for (int t = da; t < a; ++t) {
                const V3 pi = passi[i].p[S(t - passi[i].da)], pj = passi[j].p[S(t - passi[j].da)];
                const double d = norma(pi - pj);
                if (d > 5000 || pi.z < 200 || pj.z < 200) continue;
                if (oi < 0) oi = occhi(i), oj = occhi(j);
                const Meteo c = cielo(g, t / 60.0);
                const double luce = t / 60.0 < alba_ - 0.2 || t / 60.0 > notte + 0.2 ? 0.12 : 1.0, vista = std::min(4800.0, 0.32 * c.visibile) * luce, nubi = 1 - 0.55 * liscio(0.3, 0.9, c.nubi) * (std::max(pi.z, pj.z) > c.base ? 1 : 0.4);
                auto vede = [&](double o) { return dado(kk, std::clamp(0.145 * (0.4 + o) * (1 - d / std::max(300.0, vista)) * nubi, 0.0, 0.95)); };
                const bool vi = vede(oi), vj = vede(oj);
                if (!vi && !vj) continue;
                // vedere non è attaccare. Si va se si è mandati per quello, se si è più alti o di più, se il capo è uno che va
                auto vuole = [&](std::size_t x, std::size_t y, const TipoAereo& tx) {
                    if (tx.forza <= 0 || tx.posti > 2 || (tx.posti == 2 && tx.forza < 0.9)) return false;
                    const Persona* c_ = capo_(x);
                    const double alto = std::clamp((u[x].quota - u[y].quota) / 1200, -1.0, 1.0), tanti = std::clamp(static_cast<double>(u[x].piloti.size()) - static_cast<double>(u[y].piloti.size()) * (sc.tipi[S(u[y].tipo)].forza > 0 ? 1.0 : 0.4), -3.0, 3.0) / 3;
                    const double base_ = u[x].che == Impiego::allarme ? 0.80 : u[x].che == Impiego::pattuglia ? 0.50 : u[x].che == Impiego::scorta ? 0.10 : 0.12;
                    return dado(kk, base_ + 0.45 * ((c_ ? c_->indole.coraggio : 0.5) - 0.5) + 0.18 * alto + 0.16 * tanti);
                };
                const bool ai = vi && vuole(i, j, ti), aj = vj && vuole(j, i, tj);
                if (!ai && !aj) { if (dado(kk, 0.5)) break; continue; }
                // raggiungerlo è un'altra cosa ancora
                const double corre = ai ? ti.vel - tj.vel : tj.vel - ti.vel, sopra = (ai ? pi.z - pj.z : pj.z - pi.z) / 1000;
                if (!dado(kk, std::clamp(0.60 + corre / 90 + 0.22 * sopra - 0.45 * d / 5000, 0.05, 0.95))) { if (dado(kk, 0.4)) break; continue; }
                q.push_back({t / 60.0 + 0.02, 1, static_cast<int>(i), static_cast<int>(j), ai, aj || (vj && !ai)});
                if (vi && vj) q.back().da_a = q.back().da_b = true;
                break;
            }
        }
    }
    for (std::size_t i = 0; i < fatti.size(); ++i) if (fatti[i].giorno == g) q.push_back({fatti[i].ora, 3, static_cast<int>(i), -1});
    std::stable_sort(q.begin(), q.end(), [](const Accade& a, const Accade& b) { return a.ora < b.ora; });
    for (const auto& e : q) {
        if (e.tipo == 3) { if (e.ora <= fino) applica(m, u, fatti[S(e.a)]); continue; }
        Uscita& w = u[S(e.a)];
        const double ora = e.tipo == 5 ? w.torna : e.ora;          // dopo uno scontro si torna prima
        if (ora > fino || w.annullata || w.vista || w.fatta) continue;
        Casuale k(seme_ * 1299709 + static_cast<std::uint64_t>(w.id) * 15487469 + static_cast<std::uint64_t>(e.tipo) * 7 + static_cast<std::uint64_t>(e.b + 1) * 911);
        switch (e.tipo) {
            case 0: {                          // chi nel frattempo è caduto o ferito non parte
                for (std::size_t i = 0; i < w.piloti.size();) {
                    const Persona *p = trova(m, w.piloti[i]), *o = w.dietro[i] >= 0 ? trova(m, w.dietro[i]) : nullptr;
                    if (p && p->stato == Stato::attivo && (w.dietro[i] < 0 || (o && o->stato == Stato::attivo))) ++i;
                    else w.piloti.erase(w.piloti.begin() + static_cast<std::ptrdiff_t>(i)), w.dietro.erase(w.dietro.begin() + static_cast<std::ptrdiff_t>(i));
                }
                w.annullata = w.piloti.empty();
                break;
            }
            case 1: {
                Uscita& x = u[S(e.b)];
                if (!w.in_volo(ora) || !x.in_volo(ora) || w.interrotta || x.interrotta || x.vista) break;
                scontro(m, u, e.a, e.b, g, ora, (w.dove(ora) + x.dove(ora)) * 0.5, k, e.da_a, e.da_b);
                break;
            }
            case 2: {
                if (!w.in_volo(ora)) break;
                Persona* p = trova(m, w.piloti[static_cast<std::size_t>(k.uniforme() * static_cast<double>(w.piloti.size()))]);
                if (!p || p->stato != Stato::attivo) break;
                const V3 qui = w.dove(ora);
                const bool basso = w.che == Impiego::assalto;
                const std::string luogo_ = te.dove(qui.x, qui.y), causa = basso ? "dal fuoco da terra" : "dalla contraerea";
                if (dado(k, basso ? 0.34 : 0.24)) {
                    ++p->conto.abbattuto, (alleata(p->parte) ? m.conti[g].alleati_giu : m.conti[g].imperiali_giu)++, ++m.conti[g].da_terra[alleata(p->parte) ? 1 : 0];
                    const bool di_qua = m.terra.linea.nostra(qui.x, qui.y) == alleata(p->parte), fuoco = dado(k, 0.2);
                    evento(m, {g, ora, Notizia::Che::contraerea, -1, p->id, qui, 0, fuoco, false, p->vittorie() >= 5 ? 3 : 2, p->firma() + " (" + sc.reparti[S(p->reparto)].nome + ") abbattuto " + causa + ", " + luogo_ + "."});
                    if (dado(k, 0.55)) perde(m, *p, g, ora, qui, Stato::caduto, 0, "abbattuto " + causa + ", " + luogo_ + ".");
                    else if (!di_qua) perde(m, *p, g, ora, qui, Stato::prigioniero, 0, "abbattuto " + causa + " oltre le linee, " + luogo_ + ": prigioniero.");
                    else perde(m, *p, g, ora, qui, Stato::ferito, 20 + static_cast<int>(k.uniforme(0, 90)), "abbattuto " + causa + " e ferito, " + luogo_ + ".");
                    const auto i = std::find(w.piloti.begin(), w.piloti.end(), p->id) - w.piloti.begin();
                    if (Persona* o = w.dietro[static_cast<std::size_t>(i)] >= 0 ? trova(m, w.dietro[static_cast<std::size_t>(i)]) : nullptr)
                        perde(m, *o, g, ora, qui, dado(k, 0.5) ? Stato::caduto : di_qua ? Stato::ferito : Stato::prigioniero, 40, "abbattuto " + causa + " col suo pilota, " + luogo_ + ".");
                } else if (dado(k, 0.3)) perde(m, *p, g, ora, qui, Stato::ferito, 8 + static_cast<int>(k.uniforme(0, 70)), "ferito " + causa + ", " + luogo_ + ".");
                break;
            }
            case 4: {                          // un pallone: metà delle volte lo tirano giù prima che si arrivi, o il fuoco da terra è troppo
                if (!w.in_volo(ora) || w.interrotta) break;
                const std::size_t posto = S(w.posto);
                if (m.pallone_da[posto] > g || Fronte::si_vola(cielo(g, ora), Impiego::pallone) < 0.4) break;
                Persona& p = *trova(m, w.piloti[0]);
                if (!dado(k, 0.16 + 0.45 * p.mano() * (0.5 + p.indole.coraggio))) break;
                m.pallone_da[posto] = g + 2 + static_cast<int>(k.uniforme(0, 4)), ++p.conto.palloni, ++m.conti[g].palloni, ++m.conti[g].palloni_di[alleata(p.parte) ? 0 : 1];
                evento(m, {g, ora, Notizia::Che::pallone, p.id, -1, w.meta, 0, true, false, 2, p.firma() + " (" + sc.reparti[S(p.reparto)].nome + ") incendia un pallone, " + te.dove(w.meta.x, w.meta.y) + "."});
                vittoria(m, p, nullptr, g, ora, w.meta, true, true, k);
                break;
            }
            default: atterra(m, w, g, k); break;
        }
    }
}

// Quello che chi gioca ha visto o fatto davvero: si scrive com'è andata, senza dadi
void Fronte::applica(Mondo& m, std::vector<Uscita>& u, const Intervento& i) const {
    const Schieramento& sc = Schieramento::piave();
    const Teatro& te = Teatro::piave();
    for (const auto& v : i.voci) {
        const double ora = i.ora + v.dopo / 60;
        if (v.che == Cenno::Che::uscita) {      // quella uscita l'ha volata la fisica vera: da qui in poi la racconta lei, non questo conto
            if (v.chi / 1000 == i.giorno && S(v.chi % 1000) < u.size())
                if (Uscita& w = u[S(v.chi % 1000)]; !w.piloti.empty() && w.piloti[0] == v.altro) w.vista = true;
            continue;
        }
        Persona* p = trova(m, v.chi);
        if (!p) continue;
        if (p->stato == Stato::atteso) p->stato = Stato::attivo, p->arrivo = i.giorno, p->vita.push_back({i.giorno, v.che == Cenno::Che::presentato && v.altro >= 0 ? "Si presenta " + al(sc.reparti[S(v.altro)]) + "." : "Prima sortita."});
        if (v.altro >= 0 && p->id >= VOI_ALLEATI && p->id <= VOI_IMPERIALI && v.che == Cenno::Che::volo) p->reparto = v.altro, p->marina = S(v.altro) < sc.reparti.size() && sc.reparti[S(v.altro)].marina;      // chi gioca vola col reparto di quell'aereo
        const Persona* altro = v.altro >= 0 ? trova(m, v.altro) : nullptr;
        const std::string luogo_ = te.dove(v.p.x, v.p.y);
        const bool noi = alleata(p->parte);
        const int giorni = static_cast<int>(v.quanto);
        auto manca = [&] {                             // un aereo che non torna si conta una volta sola: chi l'ha abbattuto l'ha già messo in conto
            for (const auto& x : i.voci) if (x.che == Cenno::Che::abbatte && x.altro == v.chi) return;
            ++(noi ? m.conti[i.giorno].alleati_giu : m.conti[i.giorno].imperiali_giu);
        };
        switch (v.che) {
            case Cenno::Che::volo: p->vola(p->reparto >= 0 ? sc.reparti[S(p->reparto)].tipo(i.giorno) : -1, i.giorno, giorni), ++m.conti[i.giorno].voli, p->esperienza += (1 - p->esperienza) * 0.0085 * v.quanto / 60, p->fatica = std::min(1.0, p->fatica + 0.03 * v.quanto / 60); break;
            case Cenno::Che::scontro: ++p->conto.scontri; break;
            case Cenno::Che::abbatte: {
                ++p->conto.chieste;
                ++m.conti[i.giorno].chieste[noi ? 0 : 1];
                    if (v.quanto > 0.5) p->vince(i.giorno), sorpassi(m, *p, i.giorno, ora, v.p), p->vita.push_back({i.giorno, f("Vittoria numero %.0f, ", p->vittorie()) + luogo_ + (altro ? " (" + altro->cognome() + ")" : std::string()) + "."});
                evento(m, {i.giorno, ora, Notizia::Che::abbattuto, p->id, v.altro, v.p, 0, false, true, 3, p->firma() + " abbatte " + (altro ? altro->firma() + " (" + (altro->reparto >= 0 ? sc.reparti[S(altro->reparto)].nome : std::string("?")) + ")" : std::string("un aereo nemico")) + ", " + luogo_ + "."});
                (noi ? m.conti[i.giorno].imperiali_giu : m.conti[i.giorno].alleati_giu)++;
                break;
            }
            case Cenno::Che::cade: ++p->conto.abbattuto, manca(), perde(m, *p, i.giorno, ora, v.p, Stato::caduto, 0, (altro ? "abbattuto da " + altro->cognome() + ", " : std::string("caduto, ")) + luogo_ + "."); break;
            case Cenno::Che::ferito: perde(m, *p, i.giorno, ora, v.p, Stato::ferito, giorni, "ferito, " + luogo_ + "."); break;
            case Cenno::Che::preso: perde(m, *p, i.giorno, ora, v.p, Stato::prigioniero, 0, "a terra oltre le linee, " + luogo_ + ": prigioniero."); break;
            case Cenno::Che::aereo:
                ++p->conto.abbattuto, manca(), p->vita.push_back({i.giorno, (altro ? "Abbattuto da " + altro->cognome() + ", " : std::string("Perde l'aereo, ")) + luogo_ + ". Torna al reparto."});
                evento(m, {i.giorno, ora, Notizia::Che::costretto, v.altro, p->id, v.p, 0, false, true, 2, p->firma() + (altro ? " costretto a terra da " + altro->firma() : std::string(" perde l'aereo")) + ", " + luogo_ + "."});
                break;
            case Cenno::Che::lastre: p->conto.lastre += giorni; break;
            case Cenno::Che::tiro:                     // il tiro era diretto bene: i pezzi di quella batteria l'hanno sentito
                ++p->conto.tiri;
                if (norma(v.p) > 1) { std::vector<Caso> f_; guerra::colpita(m.terra, v.p, 0.6, noi, i.giorno, std::min(23.9, ora), f_), racconta(m, i.giorno, f_, p->id); }
                break;
            case Cenno::Che::colpita: { std::vector<Caso> f_; guerra::colpita(m.terra, v.p, v.quanto / 100, noi, i.giorno, std::min(23.9, ora), f_), racconta(m, i.giorno, f_, p->id); break; }
            case Cenno::Che::spezzata: { std::vector<Caso> f_; guerra::spezza(m.terra, v.p, i.giorno, std::min(23.9, ora), 8 + 5 * v.quanto, f_), racconta(m, i.giorno, f_, p->id); break; }
            case Cenno::Che::scoperta: guerra::vista(m.terra, v.p, 60, v.quanto, noi, i.giorno * 24.0 + ora, p->id), comandi::fotografata(m.terra, v.p, noi, i.giorno * 24.0 + ora); break;
            case Cenno::Che::carri:                    // quello che portavano non arriva
                if (const Postazione* d = guerra::vicino(m.terra, v.p, 15000, !noi, true)) { Postazione* q = m.terra.trova(d->chi); q->scorta = std::max(0.0, q->scorta - v.quanto * (v.altro == 1 ? 420 : 90)); }
                break;
            case Cenno::Che::informatore: p->vita.push_back({i.giorno, (v.quanto > 0.5 ? (v.altro == 1 ? "Lancia un informatore col paracadute, " : "Posa un informatore di là dalle linee, ") : "Porta di là un informatore, che viene preso: ") + luogo_ + "."}); break;
            case Cenno::Che::rifornito: p->vita.push_back({i.giorno, "Rifornisce di piccioni un informatore, " + luogo_ + "."}); break;
            case Cenno::Che::notizie: p->vita.push_back({i.giorno, "Porta a casa i segnali di un informatore, " + luogo_ + "."}); break;
            case Cenno::Che::manifesti: p->vita.push_back({i.giorno, f("Lancia %.0f manifestini, ", v.quanto) + luogo_ + "."}); break;
            case Cenno::Che::presentato: p->grado = giorni, p->reparto = v.altro, p->marina = v.altro >= 0 && S(v.altro) < sc.reparti.size() && sc.reparti[S(v.altro)].marina, p->incarico = 0, p->esperienza = 0.22; break;
            case Cenno::Che::promosso: p->grado = giorni, p->vita.push_back({i.giorno, "Promosso " + p->titolo() + "."}), evento(m, {i.giorno, ora, Notizia::Che::promosso, p->id, -1, {}, 0, false, true, 2, p->nome + " è promosso " + p->titolo() + "."}); break;
            case Cenno::Che::medaglia: {
                const std::string n = S(v.altro) < medagliere().size() ? medagliere()[S(v.altro)].nome : "";
                if (n.empty()) break;
                p->medaglie += (p->medaglie.empty() ? "" : ", ") + n, p->vita.push_back({i.giorno, "Riceve: " + n + "."}), evento(m, {i.giorno, ora, Notizia::Che::medaglia, p->id, -1, {}, 0, false, true, 2, p->nome + ": " + n + "."});
                break;
            }
            case Cenno::Che::reparto: if (v.altro >= 0 && S(v.altro) < sc.reparti.size()) p->reparto = v.altro, p->marina = sc.reparti[S(v.altro)].marina, p->vita.push_back({i.giorno, "Passa " + al(sc.reparti[S(v.altro)]) + "."}); break;
            case Cenno::Che::consegna:
                if (v.altro < 0 || S(v.altro) >= sc.reparti.size() || giorni < 0 || giorni >= CONSEGNE) break;
                if (giorni == 0) m.consegne.erase(v.altro);
                else m.consegne[v.altro] = static_cast<Consegna>(giorni);
                break;
            case Cenno::Che::licenza: p->stato = Stato::licenza, p->fino = i.giorno + giorni, p->vita.push_back({i.giorno, "In licenza."}); break;
            case Cenno::Che::incarico: p->incarico = giorni, p->vita.push_back({i.giorno, giorni == 3 ? "Ha il comando " + sc.reparti[S(p->reparto)].del() + "." : giorni == 2 ? "Può guidare una pattuglia." : "Può guidare una coppia."}); break;
            case Cenno::Che::torna: p->stato = Stato::attivo, p->fatica *= 0.4, p->vita.push_back({i.giorno, "Ripassa le linee e torna al reparto."}); break;
            case Cenno::Che::bombe: p->conto.bombe += giorni, m.conti[i.giorno].bombe += v.quanto, m.conti[i.giorno].bombe_di[noi ? 0 : 1] += v.quanto; break;
            case Cenno::Che::pallone:
                m.pallone_da[S(std::clamp(v.altro, 0, 15))] = std::max(m.pallone_da[S(std::clamp(v.altro, 0, 15))], v.altro >= 0 ? i.giorno + 3 : 0), ++p->conto.palloni, ++p->conto.chieste, p->vince(i.giorno), sorpassi(m, *p, i.giorno, ora, v.p), ++m.conti[i.giorno].palloni, ++m.conti[i.giorno].palloni_di[noi ? 0 : 1], p->vita.push_back({i.giorno, "Un pallone, " + luogo_ + "."});
                evento(m, {i.giorno, ora, Notizia::Che::pallone, p->id, -1, v.p, 0, true, true, 2, p->firma() + " incendia un pallone, " + luogo_ + "."});
                break;
            default: break;
        }
    }
}

// ---------------------------------------------------------------- da fuori

void Fronte::porta(int giorno, double ora) {
    giorno = std::clamp(giorno, primo(), ultimo());
    std::erase_if(tappe_, [&](const Mondo& m) { return m.giorno >= primo_; });
    if (dentro_.giorno < 0 || giorno <= dentro_.giorno || primo_ <= dentro_.giorno) {      // indietro: si riparte dall'ultima tappa buona
        const Mondo* t = nullptr;
        for (const auto& m : tappe_) if (m.giorno < giorno && (!t || m.giorno > t->giorno)) t = &m;
        if (t) dentro_ = Mondo(*t);
        else comincia(dentro_);
    }
    while (dentro_.giorno < giorno - 1) {              // i giorni già passati, interi
        const int g = dentro_.giorno + 1;
        alba(dentro_, g);
        auto u = piano(dentro_, g);
        giornata(dentro_, u, g, 48);
        if ((g - primo()) % 30 == 29 && std::none_of(tappe_.begin(), tappe_.end(), [&](const Mondo& m) { return m.giorno == g; })) tappe_.push_back(dentro_);
    }
    visto_ = dentro_, primo_ = 1 << 20;
    alba(visto_, giorno), oggi_ = piano(visto_, giorno), ora_ = ora;
    giornata(visto_, oggi_, giorno, ora >= 24 ? 48 : ora);
    tiri_ = guerra::tiri(visto_.terra, giorno, seme_);
}

Fronte::Rete Fronte::rete(int giorno) const {
    struct Uno { int fino; };
    std::vector<Uno> u;
    Rete r;
    for (const auto& i : fatti) {
        if (i.giorno > giorno) continue;
        for (const auto& v : i.voci) {
            if (v.che == Cenno::Che::informatore && v.quanto > 0.5) u.push_back({i.giorno + 18 + static_cast<int>(50 * grana(i.giorno, v.chi & 0xff, 77))});      // da due settimane e mezzo a due mesi [S]
            if (v.che == Cenno::Che::rifornito) for (auto& x : u) if (x.fino >= i.giorno) x.fino += 14;
            r.notizie += v.che == Cenno::Che::notizie;
        }
    }
    for (const auto& x : u) ++(x.fino >= giorno ? r.uomini : r.presi);
    return r;
}

bool Fronte::libero(int id, double da, double a) const {
    const Persona* p = persona(id);
    if (!p || p->stato != Stato::attivo) return false;
    return std::none_of(oggi_.begin(), oggi_.end(), [&](const Uscita& u) { return !u.annullata && !u.fatta && da < u.torna + 0.3 && a > u.parte - 0.3 && (std::find(u.piloti.begin(), u.piloti.end(), id) != u.piloti.end() || std::find(u.dietro.begin(), u.dietro.end(), id) != u.dietro.end()); });
}

std::vector<int> Fronte::chiama(bool alleati, const std::string& modello, int quanti, V3 dove, double ora, double bravura, Casuale& k, std::vector<int>* dietro) const {
    const Schieramento& sc = Schieramento::piave();
    std::vector<std::pair<double, int>> v;
    for (std::size_t i = 0; i < sc.reparti.size(); ++i) {
        const Reparto& r = sc.reparti[i];
        if (!conta(r, visto_.giorno) || r.fermo(visto_.giorno) || alleata(r.parte) != alleati || campo(static_cast<int>(i)) < 0 || (sc.tipi[S(r.tipo(visto_.giorno))].modello != modello && !(r.misto(visto_.giorno) && sc.tipi[S(r.misto(visto_.giorno)->quale)].modello == modello))) continue;
        v.push_back({piano_(sc.luoghi[S(campo_di(visto_.terra.linea, r, visto_.giorno))].p, dove) + k.uniforme(0, 14000), static_cast<int>(i)});
    }
    std::sort(v.begin(), v.end());
    for (const auto& [d, rep] : v) {
        std::vector<std::pair<double, int>> p, o;
        for (const auto& q : visto_.gente)
            if (q.reparto == rep && q.id != VOI_ALLEATI && q.id != VOI_IMPERIALI && libero(q.id, ora - 0.3, ora + 0.8)) (q.pilota ? p : o).push_back({(bravura >= 0 && q.pilota ? 2.2 * std::abs(q.mano() - bravura) : 0.0) + k.uniforme(0, 0.5), q.id});
        if (static_cast<int>(p.size()) < quanti || (dietro && static_cast<int>(o.size()) < quanti)) continue;
        std::sort(p.begin(), p.end()), std::sort(o.begin(), o.end());
        std::vector<int> r;
        for (int i = 0; i < quanti; ++i) {
            r.push_back(p[S(i)].second);
            if (dietro) dietro->push_back(o[S(i)].second);
        }
        std::stable_sort(r.begin(), r.end(), [&](int a, int b) { return persona(a)->indole.comando + persona(a)->esperienza > persona(b)->indole.comando + persona(b)->esperienza; });
        return r;
    }
    return {};
}

std::vector<int> Fronte::liberi_di(int reparto, double ora, Casuale& k) const {
    std::vector<std::pair<double, int>> v;
    for (const auto& q : visto_.gente) if (q.pilota && q.reparto == reparto && q.id != VOI_ALLEATI && q.id != VOI_IMPERIALI && libero(q.id, ora - 0.3, ora + 0.8)) v.push_back({k.uniforme() + 0.5 * q.fatica, q.id});
    std::sort(v.begin(), v.end());
    std::vector<int> r;
    for (const auto& [c, id] : v) r.push_back(id);
    return r;
}

std::vector<Retrovia> Fronte::retrovie(int giorno) const {
    auto r = retrovie_del(Teatro::piave(), giorno);
    if (giorno != visto_.giorno) return r;
    std::vector<Retrovia> lasciate;
    const Linea& li = visto_.terra.linea;
    if (li.mossa())                                      // la linea è passata di qui: tende, carri e treni non ci sono più, un ospedale resta e cambia padrone
        std::erase_if(r, [&](Retrovia& x) {
            const double suo = li.dal(x.p.x, x.p.y) * (x.nostra ? 1 : -1);
            if (x.tipo == Retro::ospedale) { if (suo < 0) x.nostra = !x.nostra; return false; }
            if ((x.tipo == Retro::batteria || x.tipo == Retro::deposito) && x.chi) return x.tipo == Retro::deposito && !visto_.terra.trova(x.chi);
            return suo < 700;
        });
    for (auto& x : r) {
        const Postazione* b = x.chi ? visto_.terra.trova(x.chi) : nullptr;
        if (!b) { if (x.chi && x.tipo == Retro::batteria && li.mossa()) x.finta = true, x.coperta = false; continue; }      // piazzole abbandonate
        if (b->deposito) { x.p = b->p, x.resto = std::clamp(std::sqrt(b->scorta / b->piena()), 0.15, 1.0); continue; }
        if (b->mosse) {                                  // le piazzole vuote restano lì, e ci casca chi arriva dopo
            Retrovia v = x;
            v.p = b->prima, v.chi = 0, v.finta = true, v.coperta = false, lasciate.push_back(v);
            x.p = b->p, x.prua = b->prua;
        }
        x.guasti = static_cast<int>(b->fuori + 0.5);
    }
    r.insert(r.end(), lasciate.begin(), lasciate.end());
    return r;
}

void Fronte::racconta(Mondo& m, int g, const std::vector<Caso>& f, int chi) {
    for (const auto& x : f) {
        Notizia n;
        n.giorno = g, n.ora = x.ora, n.p = x.p, n.testo = x.testo, n.peso = x.che == Caso::Che::batteria ? 1 : x.che == Caso::Che::linea ? (x.quanto > 500 ? 3 : x.quanto > 300 ? 2 : 1) : 2, n.chi = chi, n.nostro = chi == VOI_ALLEATI || chi == VOI_IMPERIALI;
        n.che = x.che == Caso::Che::batteria ? Notizia::Che::batteria : x.che == Caso::Che::deposito || x.che == Caso::Che::fame ? Notizia::Che::deposito : x.che == Caso::Che::linea ? Notizia::Che::linea : Notizia::Che::ponte;
        n.fuoco = x.che == Caso::Che::deposito;
        if (const Persona* p = x.trovata >= 0 && x.trovata != chi ? trova(m, x.trovata) : nullptr) {      // il merito è anche di chi l'aveva trovata
            const bool voi = p->id == VOI_ALLEATI || p->id == VOI_IMPERIALI;
            n.testo += voi ? " Era sulle vostre lastre." : " Era sulle lastre di " + p->cognome() + ".", n.peso += voi;
        }
        evento(m, std::move(n));
    }
}

const Disegno* Fronte::vuole(bool alleati, V3 campo) const { return comandi::di(visto_.terra.comandi, alleati, comandi::settore_di(comandi::metro_di(campo))); }
const Disegno* Fronte::vuole(int reparto) const {
    const Schieramento& sc = Schieramento::piave();
    if (reparto < 0 || S(reparto) >= sc.reparti.size()) return nullptr;
    for (std::size_t i = 0; i < sc.settori.size(); ++i) if (sc.settori[i].nome == sc.reparti[S(reparto)].settore) return comandi::di(visto_.terra.comandi, alleata(sc.reparti[S(reparto)].parte), static_cast<int>(i));
    return nullptr;
}
bool Fronte::regge(const Linea& l, int posto) {
    if (!l.mossa()) return true;
    const V3 p = posto_pallone(posto);
    const double d = l.dal(p.x, p.y) * (posto < 8 ? 1 : -1);
    return d > 1800 && d < 14000;
}
int Fronte::campo_di(const Linea& l, const Reparto& r, int g) {
    const Schieramento& sc = Schieramento::piave();
    const int suo = r.campo(g);
    const bool noi = alleata(r.parte);
    if (!l.mossa()) return suo;
    auto sicuro = [&](int i) { const V3 p = sc.luoghi[S(i)].p; return l.dal(p.x, p.y) * (noi ? 1 : -1) > 5000; };
    if (sicuro(suo)) return suo;
    if (r.marina) return -1;                             // un idrovolante non ha un altro campo dove andare
    static const std::array<std::vector<int>, 2> TUTTI = [] {      // i campi che ognuna delle due parti ha usato quell'anno
        const Schieramento& q = Schieramento::piave();
        std::array<std::vector<int>, 2> v;
        for (const auto& w : q.reparti) if (!w.marina) for (int i = primo(); i <= ultimo(); i += 15) if (w.c_e(i) && w.campo(i) >= 0) v[alleata(w.parte) ? 0 : 1].push_back(w.campo(i));
        for (auto& x : v) std::sort(x.begin(), x.end()), x.erase(std::unique(x.begin(), x.end()), x.end());
        return v;
    }();
    int m = -1;
    double d = 1e18;
    for (int i : TUTTI[noi ? 0 : 1]) if (const double q = piano_(sc.luoghi[S(i)].p, sc.luoghi[S(suo)].p); q < d && sicuro(i)) d = q, m = i;
    return m;
}
int Fronte::campo(int reparto) const { return reparto < 0 ? -1 : campo_di(visto_.terra.linea, Schieramento::piave().reparti[S(reparto)], visto_.giorno); }
std::string Fronte::ieri_a_terra(bool breve) const {
    const auto i = visto_.terra.conti.find(visto_.giorno - 1);
    if (i == visto_.terra.conti.end()) return "";
    const GiornoTerra& c = i->second;
    const double tutti = c.colpi[0] + c.colpi[1];
    std::string s = tutti < 5000 ? "Artiglierie: giornata quieta" : tutti < 20000 ? "Artiglierie: tiri di disturbo e controbatteria" : tutti < 45000 ? "Artiglierie: fuoco intenso su tutta la linea" : "Artiglierie: fuoco tambureggiante";
    if (breve) return s + ".";
    const int noi = static_cast<int>(c.pezzi[0] + 0.5), loro = static_cast<int>(c.pezzi[1] + 0.5);
    if (noi + loro) s += "; pezzi fuori uso: alleati " + std::to_string(noi) + ", austro-ungarici " + std::to_string(loro);
    if (c.depositi[0] + c.depositi[1]) s += "; depositi saltati: " + std::to_string(c.depositi[0] + c.depositi[1]);
    if (c.ponti[0] + c.ponti[1]) s += "; passerelle spezzate: " + std::to_string(c.ponti[0] + c.ponti[1]);
    for (int p : {1, 0}) if (c.presi[p]) s += std::string("; pezzi presi agli ") + (p ? "austro-ungarici " : "alleati ") + std::to_string(c.presi[p]);
    s += ".";
    const double di_la = linea::chilometri(visto_.terra.linea, true), di_qua = linea::chilometri(visto_.terra.linea, false);
    if (di_qua > 1) s += " Gli austro-ungarici tengono " + std::to_string(static_cast<int>(di_qua + 0.5)) + " chilometri quadrati di qua dal Piave.";
    if (di_la > 1) s += " Gli alleati hanno passato il Piave: " + std::to_string(static_cast<int>(di_la + 0.5)) + " chilometri quadrati.";
    return s;
}

namespace {
V3 via_dalla_linea(V3 p) {                             // il verso in cui vola una granata nemica che arriva qui
    const Teatro& te = Teatro::piave();
    const double d = te.dal_fronte(p.x, p.y);
    const V3 v{te.dal_fronte(p.x + 200, p.y) - d, te.dal_fronte(p.x, p.y + 200) - d, 0};
    return norma(v) > 1 ? unita(v) * (d < 0 ? -1.0 : 1.0) : V3{1, 0, 0};
}
}  // namespace
std::vector<Orma> Fronte::segni(double ora, V3 dove) const {
    std::vector<Orma> r;
    if (const Linea& l = visto_.terra.linea; l.mossa() && norma(dove) > 1) {          // dove si combatte oggi, vicino a dove si va: buche fitte sulla linea, e qualche casolare bruciato
        const double qui = comandi::metro_di(dove);
        Casuale k(seme_ * 15485863 + static_cast<std::uint64_t>(visto_.giorno) * 97 + static_cast<std::uint64_t>(std::max(0.0, qui / 2000)));
        const double corre = std::abs(l.avanti_a(qui)) > 9000 ? 0.3 : 1;              // chi insegue non scava: poche buche, sulle strade
        for (int i = 0; i < static_cast<int>(320 * corre); ++i) {
            const double m = qui + k.uniforme(-3800, 3800);
            if (m < 500 || m > Teatro::piave().fronte.n.back().s - 1000 || l.ferma_a(m)) continue;
            const V3 p = l.punto(m, k.uniforme(-420, 420) + k.uniforme(-260, 260));
            Orma o;
            if (i % 23) {
                const double a = k.uniforme(0, 2 * PI);
                o = buca({p.x, p.y, 0}, k.uniforme(0.8, 2.6), k.uniforme() < 0.3 ? Spoletta::ritardo : Spoletta::pronto, V3{std::cos(a), std::sin(a), -k.uniforme(0.3, 1.5)});
            } else o.che = Orma::Che::rogo, o.p = {p.x, p.y, 0}, o.r = k.uniforme(4, 9);
            o.giorno = visto_.giorno - 1, o.ora = k.uniforme(4, 20);
            r.push_back(o);
        }
    }
    for (auto e = visto_.cronaca.rbegin(); e != visto_.cronaca.rend(); ++e) {
        if (e->giorno < visto_.giorno - 25 || r.size() > 700) break;
        if (e->nostro || (e->giorno == visto_.giorno && e->ora > ora) || (e->p.x == 0 && e->p.y == 0)) continue;
        Casuale k(static_cast<std::uint64_t>(e->giorno) * 131071 + static_cast<std::uint64_t>(e->ora * 3600) + 5);
        auto metti = [&](Orma::Che che, V3 p, double raggio) { Orma o; o.che = che, o.giorno = e->giorno, o.ora = e->ora, o.p = p, o.r = raggio, r.push_back(o); };
        auto scava = [&](V3 p, double raggio, Spoletta come, V3 arrivo) { Orma o = buca(p, raggio, come, arrivo); o.giorno = e->giorno, o.ora = e->ora, r.push_back(o); };
        if (e->che == Notizia::Che::abbattuto || e->che == Notizia::Che::contraerea) {
            scava({e->p.x, e->p.y, 0}, k.uniforme(0.7, 1.3), Spoletta::schianto, V3{k.uniforme(-1, 1), k.uniforme(-1, 1), -1.5});
            if (e->fuoco) metti(Orma::Che::rogo, {e->p.x, e->p.y, 0}, k.uniforme(2.5, 5));
        } else if (e->che == Notizia::Che::deposito && e->fuoco) {
            for (int i = 0; i < 4; ++i) { const V3 q{e->p.x + k.uniforme(-45, 45), e->p.y + k.uniforme(-45, 45), 0}; metti(Orma::Che::buca, q, k.uniforme(2.2, 4.0)), metti(Orma::Che::rogo, q, k.uniforme(6, 11)); }
        } else if (e->che == Notizia::Che::batteria) {
            // la controbatteria: una rosa lunga nel verso del tiro, e i colpi di aggiustamento prima corti, poi lunghi
            V3 v = via_dalla_linea(e->p);
            const double storto = k.uniforme(-0.35, 0.35);
            v = {v.x * std::cos(storto) - v.y * std::sin(storto), v.x * std::sin(storto) + v.y * std::cos(storto), -k.uniforme(0.35, 0.8)};
            const bool grossi = k.uniforme() < 0.4;
            for (int i = 0; i < 30; ++i) {
                const V3 q = i < 4 ? e->p + V3{v.x, v.y, 0} * ((i % 2 ? 1 : -1) * (150.0 - 25 * i)) + V3{-v.y, v.x, 0} * k.uniforme(-18, 18) : sparsa(e->p, v, 62, k);
                const double kg = grossi && i % 3 ? 5.5 : 0.75;
                const bool sotto = kg > 2 && k.uniforme() < 0.45;
                scava({q.x, q.y, 0}, raggio_buca(kg) * (sotto ? 1.35 : 1), sotto ? Spoletta::ritardo : Spoletta::pronto, v);
            }
        } else if (e->che == Notizia::Che::bombe) {
            const double una = e->kg > 200 ? 40 : 11;
            const int n = static_cast<int>(std::min(18.0, e->kg / una));
            const double r_ = k.uniforme(0, 2 * PI), passo = k.uniforme(24, 42);                    // la striscia: una bomba dopo l'altra lungo la rotta
            const V3 av{std::cos(r_), std::sin(r_), 0}, di_lato{-av.y, av.x, 0};
            for (int i = 0; i < n; ++i) {
                const V3 q = e->p + av * ((i % 9 - 0.5 * (std::min(n, 9) - 1)) * passo + k.uniforme(-6, 6)) + di_lato * (k.uniforme(-7, 7) + (i / 9) * 55.0);
                scava({q.x, q.y, 0}, raggio_buca(una * 0.45), una > 20 ? Spoletta::ritardo : Spoletta::pronto, V3{av.x * 0.42, av.y * 0.42, -0.9});
            }
        }
    }
    return r;
}

const Fronte::Bollettino& Fronte::bollettino(int g) const {
    static const Bollettino VUOTO;
    const auto i = visto_.conti.find(g);
    return i == visto_.conti.end() ? VUOTO : i->second;
}
Fronte::Totali Fronte::totali() const {
    Totali t;
    for (const auto& p : visto_.gente) {
        const std::size_t i = static_cast<std::size_t>(p.parte);
        if (p.pilota) t.voli[i] += p.conto.voli, t.scontri[i] += p.conto.scontri, t.persi[i] += p.conto.abbattuto, t.riconosciute[i] += p.conto.riconosciute, t.incidenti[i] += p.conto.incidenti;
        t.morti[i] += p.stato == Stato::caduto;
    }
    return t;
}

// ---------------------------------------------------------------- il diario

Fronte Fronte::leggi(const std::string& percorso) {
    Fronte fr;
    std::ifstream in(percorso);
    std::string riga;
    if (!in || !std::getline(in, riga) || (riga != VERSO && riga != VERSO_DI_PRIMA)) return fr;
    fr.marina_ = 0;                                  // un diario che c'è già tiene il fronte con cui è cominciato
    while (std::getline(in, riga)) {
        std::istringstream r(riga);
        r.imbue(std::locale::classic());
        std::string c;
        if (!(r >> c)) continue;
        if (c == "DESTINO") { int s = 0; if (r >> s) fr.storico = s != 0; continue; }
        if (c == "MARINA") { int n = 1; if (r >> n) fr.marina_ = std::clamp(n, 1, 2); else fr.marina_ = 1; continue; }
        if (c == "SEME") { std::uint64_t s = 0; if (r >> s) fr.seme_ = s; continue; }
        if (c == "S") {
            Intervento i;
            if (r >> i.giorno >> i.ora && i.giorno >= primo() && i.giorno <= ultimo() && i.ora >= 0 && i.ora < 48) fr.fatti.push_back(std::move(i));
            continue;
        }
        Cenno v;
        if (c.size() != 1 || fr.fatti.empty() || std::string("UVCKDFPALBGTIRWMQNHOZEJXsYco").find(c[0]) == std::string::npos) continue;
        v.che = static_cast<Cenno::Che>(c[0]);
        if (r >> v.chi >> v.altro >> v.quanto >> v.p.x >> v.p.y >> v.dopo && std::isfinite(v.quanto + v.p.x + v.p.y + v.dopo) && v.dopo >= 0 && v.dopo < 600) fr.fatti.back().voci.push_back(v);
    }
    return fr;
}

std::string Fronte::ieri(bool breve) const {
    const int g = visto_.giorno - 1;
    if (g < primo()) return "La linea si è fermata sul Piave.";
    const Bollettino& b = bollettino(g);
    const std::string terra_ = ieri_a_terra(breve), sotto = terra_.empty() ? "" : " " + terra_;
    if (b.voli == 0) return "Ieri non si è volato." + sotto;
    auto n = [](int k, const char* uno, const char* tanti) { return (k == 1 ? std::string("un ") + uno : std::to_string(k) + " " + tanti); };
    std::string s = "Ieri sul fronte: " + n(b.voli, "volo", "voli") + ", " + (b.scontri ? n(b.scontri, "combattimento", "combattimenti") : "nessun combattimento") + ".";
    if (b.alleati_giu + b.imperiali_giu == 0) return s + " Tutti tornati." + sotto;
    return s + " Perduti: alleati " + std::to_string(b.alleati_giu) + (g < giorno_di(1918, 3, 25) ? ", austro-ungarici e tedeschi " : ", austro-ungarici ") + std::to_string(b.imperiali_giu) + "." + sotto;
}

static std::ofstream nel_diario(const std::string& percorso, std::uint64_t seme) {
    std::error_code e;
    const bool vuoto = !std::filesystem::exists(percorso, e) || std::filesystem::file_size(percorso, e) == 0;
    std::ofstream o = in_coda(percorso);
    if (o && vuoto) o << VERSO << "\nSEME " << seme << "\nMARINA 2\n";
    return o;
}

bool Fronte::destino(const std::string& percorso, bool vero) {
    if (vero == storico) return true;
    storico = vero, primo_ = 0;
    if (percorso.empty()) return true;
    std::ofstream o = nel_diario(percorso, seme_);
    o << "DESTINO " << (vero ? 1 : 0) << "\n";
    return static_cast<bool>(o.flush());
}

bool Fronte::registra(const std::string& percorso, const Intervento& i) {
    fatti.push_back(i), primo_ = std::min(primo_, i.giorno);
    if (percorso.empty()) return true;
    std::ofstream o = nel_diario(percorso, seme_);
    char r[200];
    std::snprintf(r, sizeof r, "S %d %.3f\n", i.giorno, i.ora), o << r;
    for (const auto& v : i.voci) std::snprintf(r, sizeof r, "%c %d %d %.1f %.0f %.0f %.1f\n", static_cast<char>(v.che), v.chi, v.altro, v.quanto, v.p.x, v.p.y, v.dopo), o << r;
    return static_cast<bool>(o.flush());
}

}  // namespace kots
