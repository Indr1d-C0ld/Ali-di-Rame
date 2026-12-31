// I reparti e le persone: letti dai dati, o messi insieme con giudizio quando le fonti tacciono.

#include "nucleo/albo.hpp"

#include <algorithm>
#include <stdexcept>
#include <toml.hpp>

#include "dati_toml.hpp"

#include "nucleo/clima.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
int data_da(const std::string& s) {        // «1918-06-15»
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') throw std::runtime_error("reparti: data non valida «" + s + "»");
    return giorno_di(std::stoi(s.substr(0, 4)), std::stoi(s.substr(5, 2)), std::stoi(s.substr(8, 2)));
}
std::string testo(const toml::table& t, const char* k, const char* se = "") { return t[k].value_or(std::string(se)); }
Bandiera parte_da(const std::string& s) { return s == "it" ? Bandiera::italiana : s == "gb" ? Bandiera::britannica : s == "au" ? Bandiera::austriaca : s == "de" ? Bandiera::tedesca : throw std::runtime_error("reparti: parte sconosciuta «" + s + "»"); }
toml::table leggi(const std::string& f) {
    try {
        return dati::tabella(f);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(f + ": " + std::string(e.description()));
    }
}
template <class F> void coppie(const toml::table& t, const char* k, F&& fa) {
    if (const auto* a = t[k].as_array())
        for (const auto& e : *a) if (const auto* c = e.as_array(); c && c->size() >= 2) fa(data_da(c->get(0)->value_or(std::string())), c->get(1)->value_or(std::string()), *c);
}
template <class F> void tabelle(const toml::table& t, const char* k, F&& fa) {
    if (const auto* a = t[k].as_array())
        for (const auto& e : *a) if (const auto* x = e.as_table()) fa(*x);
}
std::vector<std::string> parole(const toml::table& t, const char* k) {
    std::vector<std::string> r;
    if (const auto* a = t[k].as_array()) for (const auto& e : *a) r.push_back(e.value_or(std::string()));
    return r;
}
constexpr const char* TRATTI[Indole::QUANTI]{"mira", "guida", "coraggio", "prudenza", "disciplina", "occhi", "comando"};
// una campana fra 0,08 e 0,96, col centro dove si vuole
double campana(Casuale& k, double m, double s) { return std::clamp(m + s * (k.uniforme() + k.uniforme() + k.uniforme() + k.uniforme() - 2) * 1.73, 0.08, 0.96); }
}  // namespace

const char* nome_di(Bandiera p) { return p == Bandiera::italiana ? "Italia" : p == Bandiera::britannica ? "Gran Bretagna" : p == Bandiera::tedesca ? "Germania" : "Austria-Ungheria"; }
const char* nome_di(Stato s, Bandiera) {
    static constexpr const char* N[]{"non ancora arrivato", "in servizio", "in licenza", "in ospedale", "prigioniero", "disperso", "caduto", "trasferito"};
    return N[static_cast<std::size_t>(s)];
}
const char* nome_di(Mestiere l) {
    static constexpr const char* N[]{"caccia", "ricognizione", "attacco al suolo", "bombardamento", "ricognizione lontana"};
    return N[static_cast<std::size_t>(l)];
}
const char* Indole::nome(int i) {
    static constexpr const char* N[QUANTI]{"Mira", "Mano", "Coraggio", "Prudenza", "Disciplina", "Occhi", "Comando"};
    return N[static_cast<std::size_t>(i)];
}
const std::vector<std::string>& gradi_di(Bandiera p, bool marina) {
    static const std::vector<std::string> M{"marinaio", "marinaio scelto", "sottocapo", "secondo capo", "capo di terza classe", "capo di seconda classe", "aspirante", "guardiamarina", "sottotenente di vascello", "tenente di vascello", "capitano di corvetta", "capitano di fregata"};      // dagli ufficiali in su [F, dossier 63]; i sottufficiali messi a fianco di quelli dell'esercito [S]
    static const std::vector<std::string> K{"Marsgast", "Quartiermeister", "Unterbootsmann", "Bootsmann", "Stabsbootsmann", "Seekadett", "Seefähnrich", "Fregattenleutnant", "Linienschiffsleutnant", "Korvettenkapitän"};      // dagli ufficiali in su [F, dossier 64]; i primi cinque sono in ordine, il pari grado è [S]
    if (marina && p == Bandiera::italiana) return M;
    if (marina && p == Bandiera::austriaca) return K;
    static const std::vector<std::string> G[BANDIERE]{
        {"soldato", "caporale", "caporal maggiore", "sergente", "sergente maggiore", "maresciallo", "aspirante", "sottotenente", "tenente", "capitano", "maggiore", "tenente colonnello"},
        {"Sergeant", "2nd Lieutenant", "Lieutenant", "Captain", "Major"},
        {"Korporal", "Zugsführer", "Feldwebel", "Stabsfeldwebel", "Offiziersstellvertreter", "Fähnrich", "Leutnant", "Oberleutnant", "Hauptmann", "Major"},
        {"Gefreiter", "Unteroffizier", "Vizefeldwebel", "Offiziersstellvertreter", "Leutnant", "Oberleutnant", "Hauptmann", "Rittmeister"}};      // il Rittmeister è un capitano di cavalleria
    return G[static_cast<std::size_t>(p)];
}
int primo_ufficiale(Bandiera p) { return p == Bandiera::italiana ? 6 : p == Bandiera::britannica ? 1 : p == Bandiera::tedesca ? 4 : 5; }

std::string Persona::cognome() const {
    if (sconosciuta) return nome;
    static constexpr const char* PARTICELLE[]{" Ruffo di", " Fiala von", " Dal ", " Linke-", " von "};      // i cognomi di due parole
    for (const char* q : PARTICELLE) if (const auto i = nome.find(q); i != std::string::npos) return nome.substr(i + 1);
    const auto i = nome.rfind(' ');
    return i == std::string::npos ? nome : nome.substr(i + 1);
}
static std::size_t mese_di(int giorno) {
    const Data d = data_di(giorno);
    return static_cast<std::size_t>(std::clamp((d.anno - 1917) * 12 + d.mese - 11, 0, 12));
}
void Persona::vola(int tipo, int giorno, int minuti) {
    ++conto.voli, conto.minuti += minuti, ++mesi[mese_di(giorno)].voli;
    for (auto& a : aerei) if (a.tipo == tipo) { a.minuti += minuti, ++a.voli; return; }
    if (tipo >= 0) aerei.push_back({tipo, minuti, 1});
}
void Persona::vince(int giorno) { ++conto.riconosciute, ++mesi[mese_di(giorno)].vinte, vinti.push_back(static_cast<std::int16_t>(giorno)); }
int Persona::preferito() const {
    int q = -1, m = -1;
    for (const auto& a : aerei) if (a.minuti > m) m = a.minuti, q = a.tipo;
    return q;
}
double Persona::mano() const {
    const double pratica = 0.42 + 0.58 * esperienza, dote = 0.42 * indole.mira + 0.38 * indole.guida + 0.20 * indole.occhi;
    return std::clamp(dote * pratica * (1 - 0.28 * liscio(0.35, 1.0, fatica)) * 1.12, 0.03, 0.98);
}

std::string Reparto::il() const {
    if (parte == Bandiera::britannica || nome.starts_with("Bogohl")) return "il " + nome;
    return (nome[0] == '8' || nome.starts_with("11ª") ? "l'" : "la ") + nome;          // ottantaduesima, undicesima
}
std::string Reparto::del() const {
    const std::string s = il();
    return s.starts_with("il ") ? "del " + nome : s.starts_with("l'") ? "dell'" + nome : "della " + nome;
}

int Schieramento::tipo(const std::string& q) const {
    for (std::size_t i = 0; i < tipi.size(); ++i) if (tipi[i].sigla == q) return static_cast<int>(i);
    return -1;
}
int Schieramento::luogo(const std::string& q) const {
    for (std::size_t i = 0; i < luoghi.size(); ++i) if (luoghi[i].nome == q) return static_cast<int>(i);
    return -1;
}
int Schieramento::reparto(const std::string& q) const {
    for (std::size_t i = 0; i < reparti.size(); ++i) if (reparti[i].sigla == q) return static_cast<int>(i);
    return -1;
}
const Schieramento::Settore& Schieramento::settore(const std::string& q) const {
    for (const auto& s : settori) if (s.nome == q) return s;
    throw std::runtime_error("reparti: settore sconosciuto «" + q + "»");
}

const Schieramento& Schieramento::piave() {
    static const Schieramento s = carica(std::string(KOTS_DATI) + "/reparti");
    return s;
}

Schieramento Schieramento::carica(const std::string& cartella) {
    const Teatro& te = Teatro::piave();
    Schieramento s;
    const toml::table r = leggi(cartella + "/piave.toml"), p = leggi(cartella + "/piloti.toml"), n = leggi(cartella + "/nomi.toml");
    if (const auto* t = r["tipi"].as_table())
        for (const auto& [k, v] : *t)
            if (const auto* x = v.as_table()) {
                TipoAereo q;
                q.sigla = std::string(k.str()), q.nome = testo(*x, "nome"), q.modello = testo(*x, "modello");
                q.vel = (*x)["vel"].value_or(180.0), q.forza = (*x)["forza"].value_or(0.0), q.dietro = (*x)["dietro"].value_or(0.0), q.posti = static_cast<int>((*x)["posti"].value_or(std::int64_t{1}));
                q.kg = static_cast<int>((*x)["kg"].value_or(std::int64_t{q.posti > 2 ? 350 : q.posti == 2 ? 50 : 36})), q.notte = (*x)["notte"].value_or(false), q.dopo = static_cast<int>((*x)["dopo"].value_or(std::int64_t{0}));
                s.tipi.push_back(std::move(q));
            }
    std::stable_sort(s.tipi.begin(), s.tipi.end(), [](const TipoAereo& a, const TipoAereo& b) { return a.dopo < b.dopo; });
    for (const auto& c : te.campi) s.luoghi.push_back({c.nome, {c.x, c.y, 0}, true});
    if (const auto* t = r["campi"].as_table())
        for (const auto& [k, v] : *t)
            if (const auto* c = v.as_array(); c && c->size() == 2) s.luoghi.push_back({std::string(k.str()), te.da_geo(c->get(0)->value_or(0.0), c->get(1)->value_or(0.0)), false});
    // i settori sono pezzi della linea della carta: si cerca a che metro cadono i loro capi
    auto metro = [&](const toml::array& a) {
        const V3 q = te.da_geo(a.get(0)->value_or(0.0), a.get(1)->value_or(0.0));
        double d = 1e18, m = 0, s0 = 0;
        for (std::size_t i = 0; i + 1 < te.fronte.n.size(); ++i) {
            const V3 u{te.fronte.n[i].x, te.fronte.n[i].y, 0}, w{te.fronte.n[i + 1].x, te.fronte.n[i + 1].y, 0};
            const double l = norma(w - u), k = std::clamp(punto(q - u, w - u) / (l * l), 0.0, 1.0);
            if (const double e = norma(u + (w - u) * k - q); e < d) d = e, m = s0 + k * l;
            s0 += l;
        }
        return m;
    };
    if (const auto* t = r["settori"].as_table())
        for (const auto& [k, v] : *t)
            if (const auto* c = v.as_array(); c && c->size() == 2) s.settori.push_back({std::string(k.str()), metro(*c->get(0)->as_array()), metro(*c->get(1)->as_array())});
    tabelle(r, "reparto", [&](const toml::table& t) {
        Reparto q;
        q.sigla = testo(t, "sigla"), q.nome = testo(t, "nome"), q.settore = testo(t, "settore"), q.parte = parte_da(testo(t, "parte"));
        const std::string l = testo(t, "compito");
        q.lavoro = l == "caccia" ? Mestiere::caccia : l == "assalto" ? Mestiere::assalto : l == "bombardamento" ? Mestiere::bombardamento : l == "lontana" ? Mestiere::lontana : Mestiere::ricognizione;
        q.piloti = static_cast<int>(t["piloti"].value_or(std::int64_t{8})), q.voli = t["voli"].value_or(3.0), q.marina = t["marina"].value_or(false);
        if (const auto f = t["fine"].value<std::string>()) q.fine = data_da(*f);
        coppie(t, "campi", [&](int g, const std::string& c, const toml::array&) { q.campi.push_back({g, s.luogo(c)}); });
        coppie(t, "aerei", [&](int g, const std::string& c, const toml::array&) { q.tipi.push_back({g, s.tipo(c)}); });
        coppie(t, "misti", [&](int g, const std::string& c, const toml::array& a) { q.misti.push_back({g, s.tipo(c), a.size() > 2 ? a[2].value_or(0.3) : 0.3}); });
        coppie(t, "fermo", [&](int g, const std::string& c, const toml::array& a) { q.fermi.push_back({g, data_da(c), a.size() > 2 ? a.get(2)->value_or(std::string()) : std::string()}); });
        coppie(t, "comando", [&](int g, const std::string& c, const toml::array&) { q.comando.push_back({g, c}); });
        for (const auto& c : q.campi) if (c.quale < 0) throw std::runtime_error("reparti: " + q.sigla + " sta su un campo sconosciuto");
        for (const auto& c : q.misti) if (c.quale < 0) throw std::runtime_error("reparti: " + q.sigla + " vola anche su un tipo sconosciuto");
        for (const auto& c : q.tipi) if (c.quale < 0) throw std::runtime_error("reparti: " + q.sigla + " vola su un tipo sconosciuto");
        if (q.campi.empty() || q.tipi.empty()) throw std::runtime_error("reparti: a " + q.sigla + " mancano il campo o gli aerei");
        (void)s.settore(q.settore);
        s.reparti.push_back(std::move(q));
    });
    tabelle(n, "gente", [&](const toml::table& t) { s.gente_.push_back({parte_da(testo(t, "parte")), testo(t, "lingua"), t["quota"].value_or(100.0), parole(t, "nomi"), parole(t, "cognomi"), parole(t, "luoghi")}); });
    int ordine = 0;                                             // chi entra nell'albo dopo porta un «numero» suo: così gli altri tengono il loro, e le carriere già cominciate non cambiano
    tabelle(p, "pilota", [&](const toml::table& t) {
        Persona q;
        const int numero = static_cast<int>(t["numero"].value_or(std::int64_t{0}));
        q.id = 900000 + (numero > 0 ? numero : ordine++), q.vera = true, q.pilota = !t["osservatore"].value_or(false);
        q.nome = testo(t, "nome"), q.parte = parte_da(testo(t, "parte")), q.dove = testo(t, "dove"), q.prima = testo(t, "arma"), q.insegna = testo(t, "insegna"), q.nota = testo(t, "nota");
        if (const auto d = t["nato"].value<std::string>()) q.nata = data_da(*d);
        else q.nata = -1 << 20;
        q.nata_circa = t["incerto"].value_or(false);
        q.gia = static_cast<int>(t["vittorie"].value_or(std::int64_t{0})), q.vere = static_cast<int>(t["totale"].value_or(std::int64_t{0}));
        coppie(t, "reparto", [&](int g, const std::string& c, const toml::array&) {
            if (s.reparto(c) < 0) throw std::runtime_error("piloti: " + q.nome + " sta in un reparto sconosciuto");
            q.percorso.push_back({g, c}), q.marina |= s.reparti[S(s.reparto(c))].marina;
        });
        coppie(t, "storia", [&](int g, const std::string& c, const toml::array& a) {
            q.storia.push_back({g, c == "caduto" ? Stato::caduto : c == "ferito" ? Stato::ferito : c == "prigioniero" ? Stato::prigioniero : Stato::congedo, a.size() > 2 ? a.get(2)->value_or(std::string()) : std::string(), a.size() > 3 ? a.get(3)->value_or(std::string()) : std::string()});
        });
        coppie(t, "grado", [&](int g, const std::string& c, const toml::array&) {
            const auto& G = gradi_di(q.parte, q.marina);
            const auto i = std::find(G.begin(), G.end(), c);
            if (i == G.end()) throw std::runtime_error("piloti: " + q.nome + " ha un grado sconosciuto");
            if (q.vita.empty()) q.grado = static_cast<int>(i - G.begin());
            q.vita.push_back({g, c});                       // Fronte ne fa le promozioni, e poi ripulisce
        });
        // quello che le fonti non dicono viene dalle vittorie che ebbe davvero, più un poco di caso: è una stima, e il profilo lo dichiara
        Casuale k(static_cast<std::uint64_t>(q.id) * 7717 + 5);
        const double fama = 1 - std::exp(-q.vere / 13.0);
        q.indole = {campana(k, 0.52 + 0.36 * fama, 0.05), campana(k, 0.54 + 0.32 * fama, 0.06), campana(k, 0.55 + 0.25 * fama, 0.09), campana(k, 0.48, 0.11), campana(k, 0.58, 0.12), campana(k, 0.55 + 0.30 * fama, 0.07), campana(k, 0.40 + 0.25 * fama, 0.10)};
        if (const auto* d = t["tratti"].as_table())
            for (int i = 0; i < Indole::QUANTI; ++i)
                if (const auto v = (*d)[TRATTI[S(i)]].value<double>()) q.indole.di(i) = *v, q.detti |= 1u << i;
        if (const auto* d = t["maniera"].as_table()) q.maniera = {(*d)["alto"].value_or(-1.0), (*d)["vicino"].value_or(-1.0), (*d)["sole"].value_or(-1.0), (*d)["accanito"].value_or(-1.0)};
        q.pittura = testo(t, "pittura");
        q.esperienza = std::clamp(0.55 + 0.03 * q.gia, 0.0, 0.95);
        if (q.percorso.empty()) throw std::runtime_error("piloti: " + q.nome + " non ha un reparto");
        s.assi.push_back(std::move(q));
    });
    // --- i comandanti di cui si sa solo il cognome: ci sono anche loro, e del resto si dice che non si sa. Fra parentesi, nei dati, sta quello che serve a distinguere due omonimi
    for (auto& r_ : s.reparti)
        for (std::size_t i = 0; i < r_.comando.size(); ++i) {
            auto& c = r_.comando[i];
            Persona* chi = nullptr;
            for (auto& q : s.assi)
                if (q.parte == r_.parte && (q.nota == c.chi || (!q.sconosciuta && ((" " + q.nome + " ").find(" " + c.chi + " ") != std::string::npos)))) chi = &q;
            if (!chi) {
                Persona q;
                q.id = 900000 + ordine++, q.vera = q.sconosciuta = true, q.parte = r_.parte, q.marina = r_.marina, q.reparto = -1, q.nata = -1 << 20;
                q.nome = c.chi.substr(0, c.chi.find(" (")), q.nota = c.chi;
                q.grado = primo_ufficiale(q.parte) + (q.parte == Bandiera::tedesca ? 0 : q.parte == Bandiera::britannica ? 2 : 3);      // le Jasta le comandava spesso un Leutnant [F, dossier 46]
                Casuale k(static_cast<std::uint64_t>(q.id) * 7717 + 5);
                q.indole = {campana(k, 0.52, 0.10), campana(k, 0.54, 0.10), campana(k, 0.55, 0.12), campana(k, 0.50, 0.12), campana(k, 0.62, 0.10), campana(k, 0.52, 0.10), campana(k, 0.62, 0.10)}, q.esperienza = 0.55;
                q.pilota = r_.lavoro != Mestiere::ricognizione || k.uniforme() < 0.5;       // nei reparti da ricognizione comandava spesso un osservatore [F 11]
                s.assi.push_back(std::move(q)), chi = &s.assi.back();
            }
            if (chi->sconosciuta) {
                chi->percorso.push_back({c.giorno, r_.sigla});
                if (i + 1 < r_.comando.size()) chi->storia.push_back({r_.comando[i + 1].giorno, Stato::congedo, "Lascia il comando del reparto.", {}});
            }
            c.chi = std::to_string(chi->id);
        }
    for (auto& q : s.assi) {
        if (!q.sconosciuta) continue;
        q.nota.clear();
        std::sort(q.percorso.begin(), q.percorso.end(), [](const auto& a, const auto& b) { return a.giorno < b.giorno; });
        std::erase_if(q.storia, [&](const auto& f) { return std::any_of(q.percorso.begin(), q.percorso.end(), [&](const auto& t) { return t.giorno > f.giorno - 20 && t.giorno > q.percorso.front().giorno; }); });
    }
    return s;
}

Persona Schieramento::inventa(std::uint64_t seme, int rep, int numero, bool pilota, bool novellino) const {
    const Reparto& r = reparti[S(rep)];
    Casuale k(seme * 1000003 + static_cast<std::uint64_t>(rep) * 7919 + static_cast<std::uint64_t>(numero) * 104729 + (pilota ? 0 : 51));
    for (int i = 0; i < 4; ++i) k.prossimo();
    Persona q;
    q.id = (pilota ? 0 : 500) + rep * 1000 + numero, q.parte = r.parte, q.marina = r.marina, q.pilota = pilota, q.reparto = rep;
    double tot = 0;
    for (const auto& g : gente_) tot += g.parte == r.parte ? g.quota : 0;
    double u = k.uniforme(0, tot);
    const Gente* g = nullptr;
    for (const auto& e : gente_) {
        if (e.parte != r.parte) continue;
        g = &e;
        if ((u -= e.quota) < 0) break;
    }
    auto uno = [&](const std::vector<std::string>& v) -> const std::string& { return v[static_cast<std::size_t>(k.uniforme() * static_cast<double>(v.size()))]; };
    q.nome = uno(g->nomi) + " " + uno(g->cognomi), q.dove = uno(g->luoghi), q.lingua = g->lingua;
    // --- il grado: fra i piloti molti sottufficiali da una parte e dall'altra; gli osservatori sono ufficiali. Fra i britannici quasi nessuno sotto il sottotenente [F 09 §4]
    const double c = k.uniforme();
    if (r.parte == Bandiera::italiana) q.grado = !pilota ? (c < 0.35 ? 7 : c < 0.92 ? 8 : 9) : c < 0.10 ? 0 : c < 0.32 ? 1 : c < 0.58 ? 3 : c < 0.64 ? 4 : c < 0.70 ? 6 : c < 0.84 ? 7 : 8;
    else if (r.parte == Bandiera::britannica) q.grado = c < (pilota ? 0.04 : 0.35) ? 0 : c < 0.70 ? 1 : 2;
    else if (r.parte == Bandiera::tedesca) q.grado = !pilota ? (c < 0.80 ? 4 : 5) : c < 0.08 ? 0 : c < 0.38 ? 1 : c < 0.62 ? 2 : c < 0.65 ? 3 : c < 0.94 ? 4 : 5;      // [S]
    else q.grado = !pilota ? (c < 0.45 ? 6 : 7) : c < 0.26 ? 0 : c < 0.50 ? 1 : c < 0.66 ? 2 : c < 0.70 ? 3 : c < 0.72 ? 4 : c < 0.80 ? 5 : c < 0.91 ? 6 : 7;
    // --- che cosa faceva prima. I sottufficiali piloti venivano spesso dalle officine e dalla guida [F 09 §4.2, §4.3]
    static constexpr const char* TRUPPA[]{"meccanico", "autista", "tornitore", "fuochista delle ferrovie", "falegname", "elettricista", "fabbro", "disegnatore d'officina", "ciclista", "orologiaio", "contadino", "tipografo", "motorista navale", "muratore", "corridore motociclista"};
    static constexpr const char* UFFICIALE[]{"cavalleria", "artiglieria da campagna", "fanteria", "genio", "alpini o cacciatori", "studente d'ingegneria", "studente di legge", "bersaglieri o fucilieri", "artiglieria da montagna", "insegnante", "agronomo", "geometra"};
    if (q.ufficiale()) q.prima = UFFICIALE[static_cast<std::size_t>(k.uniforme() * std::size(UFFICIALE))];
    else q.prima = TRUPPA[static_cast<std::size_t>(k.uniforme() * std::size(TRUPPA))];
    if (r.parte == Bandiera::austriaca && q.prima == "alpini o cacciatori") q.prima = "Kaiserjäger";
    if (r.parte == Bandiera::tedesca && q.prima == "alpini o cacciatori") q.prima = "Jäger";
    if (r.parte == Bandiera::italiana && q.prima == "alpini o cacciatori") q.prima = "alpini";
    if (r.parte == Bandiera::britannica && q.prima == "alpini o cacciatori") q.prima = "fanteria leggera";
    if (q.prima == "bersaglieri o fucilieri") q.prima = r.parte == Bandiera::italiana ? "bersaglieri" : r.parte == Bandiera::britannica ? "fucilieri" : "Landwehr";
    q.nata = giorno_di(1918, 1, 1) - static_cast<int>(365.25 * (q.ufficiale() ? k.uniforme(20.5, 31) : k.uniforme(19.5, 29)));
    // --- il carattere. I tratti non sono indipendenti: chi è molto coraggioso è spesso meno prudente, e chi vola da poco non sa ancora quanto vale
    const double c0 = campana(k, 0.50, 0.15);
    q.indole = {campana(k, 0.46, 0.14), campana(k, 0.50, 0.14), c0, std::clamp(campana(k, 0.52, 0.12) - 0.35 * (c0 - 0.5), 0.08, 0.96), campana(k, 0.55, 0.14), campana(k, 0.50, 0.14), campana(k, q.ufficiale() ? 0.50 : 0.36, 0.13)};
    q.esperienza = (novellino ? k.uniforme(0.03, 0.14) : k.uniforme(0.12, 0.70)) + (r.parte == Bandiera::britannica ? 0.12 : 0.0);     // le scuole britanniche del 1917–18 davano più ore di volo [S]
    return q;
}

}  // namespace kots
