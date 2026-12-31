// La missione scritta: si legge senza fidarsi, si controlla, si riscrive. Come si vola sta in sortita.cpp e in missione.cpp.

#include "nucleo/scenario.hpp"

#include <toml.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

#include "nucleo/clima.hpp"
#include "nucleo/linea.hpp"
#include "nucleo/retrovie.hpp"
#include "nucleo/scrittura.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/teatro.hpp"

namespace kots {

namespace {
using Volo = Scenario::Volo;
using Roba = Scenario::Roba;
using Scopo = Scenario::Scopo;
using Innesco = Scenario::Evento;
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr int FORMATO = 1;
constexpr const char* FA[]{"caccia", "rotta", "scorta", "assalto"};
constexpr const char* CHE[]{"batteria", "contraerea", "pallone", "nido", "deposito", "accampamento", "parco", "treno", "ospedale", "ponte", "colonna", "fanteria", "blindate", "ciclisti"};
static_assert(std::size(CHE) == static_cast<std::size_t>(Roba::Che::CHE));
constexpr const char* SCOPO[]{"abbatti", "distruggi", "proteggi", "raggiungi", "resisti", "torna", "rifornisci"};
constexpr const char* QUANDO[]{"tempo", "vicino", "scopo", "perduto"};
static_assert(std::size(FA) == static_cast<std::size_t>(Volo::Fa::FA) && std::size(CHE) == static_cast<std::size_t>(Roba::Che::CHE) && std::size(SCOPO) == static_cast<std::size_t>(Scopo::Che::CHE) && std::size(QUANDO) == static_cast<std::size_t>(Innesco::Quando::QUANDO));

[[noreturn]] void no(const std::string& s) { throw std::runtime_error(s); }
std::string f(const char* s, double a, double b = 0) {
    char r[200];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }

// Solo lettere: niente a capo né caratteri di comando, e non più lunghe di così
std::string pulito(const std::string& s, std::size_t lettere) {
    std::string r;
    std::size_t n = 0;
    for (const char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if ((u & 0xC0) != 0x80 && ++n > lettere) break;
        r += u < 32 || u == 127 ? ' ' : c;
    }
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return r;
}

// ---- leggere: ogni sbaglio dice dove
struct Lettore {
    const toml::table& t;
    std::string dove;
    std::string testo(const char* k, std::size_t lettere, const std::string& se_manca = {}) const {
        const auto n = t[k];
        if (!n) return se_manca;
        if (!n.is_string()) no(dove + ": «" + k + "» va scritto fra virgolette");
        return pulito(*n.value<std::string>(), lettere);
    }
    double numero(const char* k, double da, double a, double se_manca) const {
        const auto n = t[k];
        if (!n) return se_manca;
        const auto v = n.is_number() ? n.value<double>() : std::nullopt;
        if (!v || !std::isfinite(*v)) no(dove + ": «" + k + "» dev'essere un numero");
        if (*v < da || *v > a) no(dove + ": «" + k + f("» va da %g a %g", da, a));
        return *v;
    }
    int intero(const char* k, int da, int a, int se_manca) const { return static_cast<int>(std::lround(numero(k, da, a, se_manca))); }
    bool si(const char* k, bool se_manca) const {
        const auto n = t[k];
        if (!n) return se_manca;
        if (!n.is_boolean()) no(dove + ": «" + k + "» è true o false");
        return *n.value<bool>();
    }
    template <std::size_t N> int una(const char* k, const char* const (&voci)[N], int se_manca) const {
        const std::string s = testo(k, 40);
        if (s.empty()) return se_manca;
        for (std::size_t i = 0; i < N; ++i) if (s == voci[i]) return static_cast<int>(i);
        no(dove + ": «" + k + " = " + s + "» non lo conosco");
    }
    V3 luogo(const toml::array* a, const char* k) const {      // [lat, lon] oppure [lat, lon, quota]
        if (!a || a->size() < 2 || a->size() > 3) no(dove + ": «" + k + "» è [latitudine, longitudine] o [latitudine, longitudine, quota]");
        double v[3]{};
        for (std::size_t i = 0; i < a->size(); ++i) {
            const auto x = a->get(i)->is_number() ? a->get(i)->value<double>() : std::nullopt;
            if (!x || !std::isfinite(*x)) no(dove + ": «" + k + "» vuole numeri");
            v[i] = *x;
        }
        if (std::abs(v[0]) > 90 || std::abs(v[1]) > 180) no(dove + ": «" + k + "» non è un punto della terra");
        const Teatro& te = Teatro::piave();
        V3 p = te.da_geo(v[0], v[1]);
        if (p.x < te.ovest || p.x > te.est || p.y < te.sud || p.y > te.nord) no(dove + ": «" + k + "» è fuori dalla carta");
        if (v[2] < 0 || v[2] > 6500) no(dove + ": la quota di «" + k + "» va da 0 a 6500 metri");
        p.z = v[2];
        return p;
    }
    V3 punto(const char* k, bool serve = true) const {
        if (!t[k] && !serve) return {};
        return luogo(t[k].as_array(), k);
    }
    double prua() const { return PI / 2 - numero("prua", -360, 360, 0) * PI / 180; }
    int aereo(int se_manca) const {
        const std::string s = testo("aereo", 40);
        if (s.empty()) return se_manca;
        for (int i = 0; i < AEREI_IN_VOLO; ++i) if (s == file_di(i)) return i;
        no(dove + ": l'aereo «" + s + "» qui non c'è");
    }
    // le tabelle di un elenco, una alla volta
    template <class F> void ognuna(const char* k, int al_piu, F fai) const {
        if (!t[k]) return;
        const auto* a = t[k].as_array();
        if (!a) no(dove + ": «" + k + "» si scrive [[" + k + "]]");
        if (static_cast<int>(a->size()) > al_piu) no("troppe voci «" + std::string(k) + f("»: al massimo %.0f", al_piu));
        int n = 0;
        for (const auto& e : *a) {
            if (!e.is_table()) no(dove + ": «" + k + "» si scrive [[" + k + "]]");
            fai(Lettore{*e.as_table(), std::string(k) + " " + std::to_string(++n)});
        }
    }
};

// ---- scrivere
std::string virgolette(const std::string& s) {
    std::string r = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') r += '\\';
        r += static_cast<unsigned char>(c) < 32 || c == 127 ? ' ' : c;
    }
    return r + "\"";
}
std::string luogo_scritto(V3 p, bool quota) {
    double la = 0, lo = 0;
    Teatro::piave().in_geo(p, la, lo);
    char r[90];
    if (quota) std::snprintf(r, sizeof r, "[%.6f, %.6f, %.0f]", la, lo, p.z);
    else std::snprintf(r, sizeof r, "[%.6f, %.6f]", la, lo);
    return r;
}
double bussola(double prua) {
    const double g = std::fmod(90 - prua * 180 / PI, 360.0);
    const double r = std::round((g < 0 ? g + 360 : g) * 10) / 10;
    return r >= 360 ? 0 : r;
}
// Ci si chiama per nome: due uguali diventano «Pattuglia» e «Pattuglia (2)»
template <class T> std::vector<std::string> nomi_di(const std::vector<T>& v, const char* se_vuoto) {
    std::vector<std::string> r;
    std::set<std::string> visti;
    for (const auto& x : v) {
        const std::string base = x.nome.empty() ? se_vuoto : x.nome;
        std::string s = base;
        for (int i = 2; !visti.insert(s).second; ++i) s = base + " (" + std::to_string(i) + ")";
        r.push_back(s);
    }
    return r;
}
template <class T> int chi_si_chiama(const std::vector<T>& v, const std::string& n) {
    for (std::size_t i = 0; i < v.size(); ++i) if (v[i].nome == n) return static_cast<int>(i);
    return -1;
}
bool a_gruppi(Roba::Che c) { return c != Roba::Che::pallone && c != Roba::Che::nido && c != Roba::Che::ponte; }
}  // namespace

const char* nome_di(Volo::Fa f_) {
    static constexpr const char* N[]{"va a caccia", "segue la rotta", "scorta", "mitraglia a terra"};
    return N[static_cast<std::size_t>(f_)];
}
const char* nome_di(Roba::Che c) {
    static constexpr const char* N[]{"batteria", "contraerea", "pallone frenato", "nido di mitragliatrice", "deposito di munizioni", "accampamento", "parco di carri", "treno", "ospedale da campo", "passerella", "colonna di carri", "fanteria in marcia", "autoblindo", "bersaglieri ciclisti"};
    static_assert(std::size(N) == static_cast<std::size_t>(Roba::Che::CHE));
    return N[static_cast<std::size_t>(c)];
}
const char* nome_di(Scopo::Che c) {
    static constexpr const char* N[]{"abbattere", "distruggere", "proteggere", "raggiungere", "resistere", "tornare a casa", "rifornire"};
    return N[static_cast<std::size_t>(c)];
}
const char* nome_di(Innesco::Quando q) {
    static constexpr const char* N[]{"dopo un certo tempo", "quando si arriva in un punto", "quando uno scopo è raggiunto", "quando un volo è perduto"};
    return N[static_cast<std::size_t>(q)];
}

int Scenario::massimo(Roba::Che c) {
    static constexpr int N[]{8, 8, 1, 1, 30, 60, 40, 20, 12, 1, 24, 24, 6, 12};
    static_assert(std::size(N) == static_cast<std::size_t>(Roba::Che::CHE));
    return N[static_cast<std::size_t>(c)];
}

std::string nome_seguito(const std::string& s) {           // un nome di file e basta: niente cartelle, niente punti
    std::string r;
    for (const char c : s) if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') r += c;
    return r;
}
std::string nome_file(const std::string& titolo) {
    static constexpr struct { const char* da; char a; } ACCENTI[]{{"à", 'a'}, {"á", 'a'}, {"è", 'e'}, {"é", 'e'}, {"ì", 'i'}, {"í", 'i'}, {"ò", 'o'}, {"ó", 'o'}, {"ö", 'o'}, {"ù", 'u'}, {"ú", 'u'}, {"ü", 'u'}, {"À", 'a'}, {"È", 'e'}, {"É", 'e'}, {"Ì", 'i'}, {"Ò", 'o'}, {"Ù", 'u'}};
    std::string r;
    for (std::size_t i = 0; i < titolo.size() && r.size() < 48; ++i) {
        const char c = titolo[i];
        char m = 0;
        if (c >= 'A' && c <= 'Z') m = static_cast<char>(c + 32);
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) m = c;
        else for (const auto& a : ACCENTI) if (titolo.compare(i, 2, a.da) == 0) { m = a.a, ++i; break; }
        if (m) r += m;
        else if (!r.empty() && r.back() != '_') r += '_';
    }
    while (!r.empty() && r.back() == '_') r.pop_back();
    return r.empty() ? "missione" : r;
}

int ceste_di(int aereo) { return aereo_grande(aereo) ? 18 : aereo_biposto(aereo) ? 8 : aereo_solitario(aereo) ? 6 : 2; }       // [S]

Scenario Scenario::nuovo() {
    const Teatro& te = Teatro::piave();
    Scenario s;
    auto geo = [&](double la, double lo, double q) { V3 p = te.da_geo(la, lo); return p.z = q, p; };
    s.titolo = "Missione nuova", s.giorno = giorno_di(1918, 5, 12), s.ora = 9, s.tempo = 0;
    s.racconto = "Un ricognitore passa il Piave ogni mattina alla stessa ora. Oggi lo si aspetta.";
    s.bene = "Il ricognitore non è tornato a raccontare quello che ha visto.", s.male = "Il ricognitore è passato, e con lui le sue lastre.";
    s.aereo = 0, s.campo = casa_di(0), s.p = geo(45.745, 12.330, 2300), s.prua = 0.6;
    s.rotta = {{geo(45.785, 12.400, 2300), "il Piave"}};
    Volo v;
    v.nome = "Il ricognitore", v.aereo = 3, v.fa = Volo::Fa::rotta, v.p = geo(45.835, 12.470, 1900), v.prua = -2.4, v.rotta = {geo(45.770, 12.360, 1900), geo(45.720, 12.300, 1900), geo(45.840, 12.500, 1700)};
    s.voli.push_back(v);
    Scopo a;
    a.che = Scopo::Che::abbatti, a.chi = 0;
    s.scopi.push_back(a);
    return s;
}

Scenario Scenario::da_testo(const std::string& testo) {
    if (testo.size() > PESO) no("il file è troppo grande per essere una missione");
    toml::table tab;
    try {
        tab = toml::parse(testo);
    } catch (const toml::parse_error& e) {
        no("riga " + std::to_string(e.source().begin.line) + ": non è scritta come vuole il TOML");
    }
    const Lettore l{tab, "missione"};
    if (!tab["missione"]) no("non è una missione di Ali di Rame: manca «missione = 1» in cima");
    if (l.intero("missione", 1, 1000000, 1) > FORMATO) no("è scritta per una versione più nuova del gioco");
    Scenario s;
    s.titolo = l.testo("titolo", TITOLO, s.titolo), s.autore = l.testo("autore", NOME), s.racconto = l.testo("racconto", RACCONTO), s.bene = l.testo("bene", TESTO * 2), s.male = l.testo("male", TESTO * 2);
    s.poi_bene = nome_seguito(l.testo("poi_bene", 60)), s.poi_male = nome_seguito(l.testo("poi_male", 60));
    int a = 1918, m = 5, g = 12;
    if (const std::string d = l.testo("data", 12); !d.empty() && (std::sscanf(d.c_str(), "%4d-%2d-%2d", &a, &m, &g) != 3 || a < 1917 || a > 1918 || m < 1 || m > 12 || g < 1 || g > 31)) no("la data si scrive così: \"1918-06-15\"");
    s.giorno = giorno_di(a, m, g);
    if (s.giorno < primo_giorno() || s.giorno > armistizio()) no("la data va dal " + data_scritta(primo_giorno()) + " al " + data_scritta(armistizio()));
    s.ora = l.numero("ora", 0, 23.99, 10), s.tempo = l.intero("tempo", 0, DEL_GIORNO, DEL_GIORNO), s.limite = l.numero("limite", 0, 180, 0), s.retrovie = l.si("retrovie", true);

    const auto* io = tab["voi"].as_table();
    if (!io) no("manca [voi]: chi gioca, con che aereo e da dove");
    const Lettore v{*io, "voi"};
    s.aereo = v.aereo(0), s.campo = v.testo("campo", NOME, casa_di(s.aereo)), s.da_terra = v.si("da_terra", false), s.prua = v.prua(), s.compagni = v.intero("compagni", 0, 3, 0);
    s.carico = v.intero("carico", -1, 64, SENZA_BOMBE);
    s.razzi = v.si("razzi", false);
    s.p = v.punto("punto", !s.da_terra);
    v.ognuna("rotta", TAPPE, [&](const Lettore& r) { s.rotta.push_back({r.punto("punto"), r.testo("nome", NOME)}); });

    // chi nomina un altro lo fa per nome: prima si leggono tutti, poi si cercano
    struct Rimando { std::size_t chi; std::string nome, dove; };
    std::vector<Rimando> scorte, assalti;
    l.ognuna("volo", VOLI, [&](const Lettore& r) {
        Volo x;
        x.nome = r.testo("nome", NOME, "Volo " + std::to_string(s.voli.size() + 1)), x.aereo = r.aereo(1), x.quanti = r.intero("quanti", 1, 6, 1), x.bravura = r.numero("bravura", 0, 1, 0.5);
        x.p = r.punto("punto"), x.prua = r.prua(), x.fa = static_cast<Volo::Fa>(r.una("fa", FA, 0)), x.entra = r.numero("entra", -1, 180, 0);
        if (x.entra < 0) x.entra = -1;
        if (r.t["rotta"]) {
            const auto* q = r.t["rotta"].as_array();
            if (!q || q->size() > S(TAPPE)) no(r.dove + f(": la rotta è un elenco di al massimo %.0f punti", TAPPE));
            for (const auto& e : *q) x.rotta.push_back(r.luogo(e.as_array(), "rotta"));
        }
        const std::string di = r.testo("di", NOME);
        if (x.fa == Volo::Fa::scorta && !di.empty() && di != "voi") scorte.push_back({s.voli.size(), di, r.dove});
        if (x.fa == Volo::Fa::assalto && !di.empty()) assalti.push_back({s.voli.size(), di, r.dove});
        s.voli.push_back(std::move(x));
    });
    l.ognuna("terra", ROBE, [&](const Lettore& r) {
        Roba x;
        x.che = static_cast<Roba::Che>(r.una("che", CHE, static_cast<int>(Roba::Che::deposito))), x.nome = r.testo("nome", NOME, std::string(nome_di(x.che)) + " " + std::to_string(s.robe.size() + 1));
        x.nostra = r.si("nostra", false), x.p = r.punto("punto"), x.prua = r.prua(), x.quota = r.numero("cavo", 100, 1500, 800), x.quanti = r.intero("quanti", 1, 60, 4), x.p.z = 0;
        if (x.che == Roba::Che::ponte) x.b = r.punto("altra_riva"), x.b.z = 0;
        if (in_marcia(x.che)) x.b = r.punto("arriva"), x.b.z = 0;
        s.robe.push_back(std::move(x));
    });
    for (const auto& r : scorte) if ((s.voli[r.chi].di = chi_si_chiama(s.voli, r.nome)) < 0) no(r.dove + ": non c'è nessun volo che si chiami «" + r.nome + "»");
    for (const auto& r : assalti) if ((s.voli[r.chi].di = chi_si_chiama(s.robe, r.nome)) < 0) no(r.dove + ": a terra non c'è niente che si chiami «" + r.nome + "»");
    l.ognuna("scopo", SCOPI, [&](const Lettore& r) {
        Scopo x;
        x.che = static_cast<Scopo::Che>(r.una("che", SCOPO, 0)), x.quanti = r.intero("quanti", 1, 60, 1), x.minuti = r.numero("minuti", 0.5, 120, 5), x.raggio = r.numero("raggio", 100, 10000, 600), x.facoltativo = r.si("facoltativo", false), x.testo = r.testo("testo", TESTO);
        if (x.che == Scopo::Che::raggiungi || x.che == Scopo::Che::rifornisci) x.p = r.punto("punto");
        const std::string chi = r.testo("chi", NOME), cosa = x.che == Scopo::Che::proteggi ? r.testo("cosa", NOME) : "";
        if (!cosa.empty()) {
            if (x.cosa = true, (x.chi = chi_si_chiama(s.robe, cosa)) < 0) no(r.dove + ": a terra non c'è niente che si chiami «" + cosa + "»");
        } else
        if (x.che == Scopo::Che::abbatti || x.che == Scopo::Che::proteggi) {
            if (!chi.empty() && (x.chi = chi_si_chiama(s.voli, chi)) < 0) no(r.dove + ": non c'è nessun volo che si chiami «" + chi + "»");
        } else if (x.che == Scopo::Che::distruggi && !chi.empty() && (x.chi = chi_si_chiama(s.robe, chi)) < 0) no(r.dove + ": a terra non c'è niente che si chiami «" + chi + "»");
        s.scopi.push_back(std::move(x));
    });
    l.ognuna("evento", EVENTI, [&](const Lettore& r) {
        Innesco x;
        x.quando = static_cast<Innesco::Quando>(r.una("quando", QUANDO, 0)), x.minuti = r.numero("minuti", 0, 180, 1), x.raggio = r.numero("raggio", 100, 20000, 1500), x.testo = r.testo("testo", TESTO);
        if (x.quando == Innesco::Quando::vicino) x.p = r.punto("punto");
        if (x.quando == Innesco::Quando::scopo) {
            x.chi = r.intero("scopo", 0, SCOPI, 0) - 1;
            if (x.chi >= static_cast<int>(s.scopi.size())) no(r.dove + ": aspetta uno scopo che non c'è");
        }
        if (x.quando == Innesco::Quando::perduto)
            if (const std::string n = r.testo("volo", NOME); (x.chi = -1), !n.empty() && (x.chi = chi_si_chiama(s.voli, n)) < 0) no(r.dove + ": non c'è nessun volo che si chiami «" + n + "»");
        if (const std::string n = r.testo("entra", NOME); !n.empty() && (x.entra = chi_si_chiama(s.voli, n)) < 0) no(r.dove + ": non c'è nessun volo che si chiami «" + n + "»");
        s.eventi.push_back(std::move(x));
    });
    int in_aria = 1 + s.compagni;
    for (const auto& x : s.voli) in_aria += x.quanti;
    if (in_aria > IN_ARIA) no(f("troppi aerei: %.0f, e se ne possono avere %.0f", in_aria, IN_ARIA));
    return s;
}

Scenario Scenario::leggi(const std::string& percorso) {
    std::error_code e;
    if (!std::filesystem::is_regular_file(percorso, e)) no("il file non c'è, o non è un file");
    if (std::filesystem::file_size(percorso, e) > PESO || e) no("il file è troppo grande per essere una missione");
    std::ifstream in(percorso, std::ios::binary);
    std::stringstream b;
    b << in.rdbuf();
    if (!in) no("il file non si lascia leggere");
    Scenario s = da_testo(b.str());
    s.id = std::filesystem::path(percorso).stem().string();
    return s;
}

std::string Scenario::a_testo() const {
    std::ostringstream o;
    const Data d = data_di(giorno);
    const auto nv = nomi_di(voli, "Volo"), nr = nomi_di(robe, "Bersaglio");
    char data[24];
    std::snprintf(data, sizeof data, "%04d-%02d-%02d", d.anno, d.mese, d.giorno);
    auto testo = [&](const char* k, const std::string& s) { if (!s.empty()) o << k << " = " << virgolette(s) << '\n'; };
    auto prua_ = [&](double g) { o << "prua = " << f("%.1f", bussola(g)) << '\n'; };
    o << "# Una missione di Ali di Rame. I punti sono [latitudine, longitudine, quota in metri]; la prua è in gradi, 0 a nord e 90 a est; l'ora è quella del sole.\n";
    o << "missione = " << FORMATO << '\n';
    testo("titolo", titolo), testo("autore", autore), testo("racconto", racconto), testo("bene", bene), testo("male", male), testo("poi_bene", poi_bene), testo("poi_male", poi_male);
    o << "data = \"" << data << "\"\nora = " << f("%.2f", ora) << "\ntempo = " << tempo << "      # 5: quello che fece davvero quel giorno\n";
    if (limite > 0) o << "limite = " << f("%.1f", limite) << '\n';
    o << "retrovie = " << (retrovie ? "true" : "false") << "\n\n[voi]\naereo = \"" << file_di(aereo) << "\"\n";
    testo("campo", campo);
    o << "da_terra = " << (da_terra ? "true" : "false") << '\n';
    if (!da_terra) o << "punto = " << luogo_scritto(p, true) << '\n', prua_(prua);
    o << "carico = " << carico << "\ncompagni = " << compagni << '\n' << (razzi ? "razzi = true\n" : "");
    for (const auto& t : rotta) o << "[[voi.rotta]]\npunto = " << luogo_scritto(t.p, true) << '\n', testo("nome", t.nome);
    for (std::size_t i = 0; i < voli.size(); ++i) {
        const Volo& v = voli[i];
        o << "\n[[volo]]\nnome = " << virgolette(nv[i]) << "\naereo = \"" << file_di(v.aereo) << "\"\nquanti = " << v.quanti << "\nbravura = " << f("%.2f", v.bravura) << "\npunto = " << luogo_scritto(v.p, true) << '\n';
        prua_(v.prua);
        o << "fa = \"" << FA[static_cast<std::size_t>(v.fa)] << "\"\n";
        if (v.fa == Volo::Fa::scorta) o << "di = " << (v.di < 0 ? "\"voi\"" : virgolette(nv.at(S(v.di)))) << '\n';
        if (v.fa == Volo::Fa::assalto && v.di >= 0) o << "di = " << virgolette(nr.at(S(v.di))) << '\n';
        if (!v.rotta.empty()) {
            o << "rotta = [";
            for (std::size_t k = 0; k < v.rotta.size(); ++k) o << (k ? ", " : "") << luogo_scritto(v.rotta[k], true);
            o << "]\n";
        }
        if (v.entra != 0) o << "entra = " << f("%.1f", v.entra) << (v.entra < 0 ? "      # solo quando un evento lo chiama\n" : "\n");
    }
    for (std::size_t i = 0; i < robe.size(); ++i) {
        const Roba& r = robe[i];
        o << "\n[[terra]]\nche = \"" << CHE[static_cast<std::size_t>(r.che)] << "\"\nnome = " << virgolette(nr[i]) << "\nnostra = " << (r.nostra ? "true" : "false") << "\npunto = " << luogo_scritto(r.p, false) << '\n';
        if (r.che == Roba::Che::ponte) o << "altra_riva = " << luogo_scritto(r.b, false) << '\n';
        else if (in_marcia(r.che)) o << "arriva = " << luogo_scritto(r.b, false) << '\n';
        else prua_(r.prua);
        if (r.che == Roba::Che::pallone) o << "cavo = " << f("%.0f", r.quota) << '\n';
        if (a_gruppi(r.che)) o << "quanti = " << r.quanti << '\n';
    }
    for (const auto& s : scopi) {
        o << "\n[[scopo]]\nche = \"" << SCOPO[static_cast<std::size_t>(s.che)] << "\"\n";
        if ((s.che == Scopo::Che::abbatti || s.che == Scopo::Che::proteggi) && s.chi >= 0 && !s.cosa) o << "chi = " << virgolette(nv.at(S(s.chi))) << '\n';
        if (s.che == Scopo::Che::proteggi && s.chi >= 0 && s.cosa) o << "cosa = " << virgolette(nr.at(S(s.chi))) << '\n';
        if (s.che == Scopo::Che::distruggi && s.chi >= 0) o << "chi = " << virgolette(nr.at(S(s.chi))) << '\n';
        if (s.che == Scopo::Che::abbatti || s.che == Scopo::Che::distruggi || s.che == Scopo::Che::rifornisci || (s.che == Scopo::Che::proteggi && (!s.cosa || s.chi < 0))) o << "quanti = " << s.quanti << '\n';
        if (s.che == Scopo::Che::resisti) o << "minuti = " << f("%.1f", s.minuti) << '\n';
        if (s.che == Scopo::Che::raggiungi || s.che == Scopo::Che::rifornisci) o << "punto = " << luogo_scritto(s.p, false) << "\nraggio = " << f("%.0f", s.raggio) << '\n';
        if (s.facoltativo) o << "facoltativo = true\n";
        testo("testo", s.testo);
    }
    for (const auto& e : eventi) {
        o << "\n[[evento]]\nquando = \"" << QUANDO[static_cast<std::size_t>(e.quando)] << "\"\n";
        if (e.quando == Innesco::Quando::tempo) o << "minuti = " << f("%.1f", e.minuti) << '\n';
        if (e.quando == Innesco::Quando::vicino) o << "punto = " << luogo_scritto(e.p, false) << "\nraggio = " << f("%.0f", e.raggio) << '\n';
        if (e.quando == Innesco::Quando::scopo && e.chi >= 0) o << "scopo = " << e.chi + 1 << '\n';
        if (e.quando == Innesco::Quando::perduto && e.chi >= 0) o << "volo = " << virgolette(nv.at(S(e.chi))) << '\n';
        if (e.entra >= 0) o << "entra = " << virgolette(nv.at(S(e.entra))) << '\n';
        testo("testo", e.testo);
    }
    return o.str();
}

bool Scenario::salva(const std::string& percorso) const {
    namespace fs = std::filesystem;
    std::error_code e;
    if (const auto d = fs::path(percorso).parent_path(); !d.empty()) fs::create_directories(d, e);
    return scrivi_intero(percorso, [&](std::ofstream& o) { o << a_testo(); });
}

std::string Scenario::detto(const Scopo& s) const {
    if (!s.testo.empty()) return s.testo;
    auto volo = [&](int i) { return i >= 0 && i < static_cast<int>(voli.size()) ? "«" + voli[S(i)].nome + "»" : std::string("«?»"); };
    auto roba = [&](int i) { return i >= 0 && i < static_cast<int>(robe.size()) ? "«" + robe[S(i)].nome + "»" : std::string("«?»"); };
    switch (s.che) {
        case Scopo::Che::abbatti: return s.chi < 0 ? (s.quanti == 1 ? "Abbattere un aereo nemico" : f("Abbattere %.0f aerei nemici", s.quanti)) : (s.quanti == 1 ? "Abbattere un aereo di " : f("Abbattere %.0f aerei di ", s.quanti)) + volo(s.chi);
        case Scopo::Che::distruggi: return (s.chi >= 0 && s.chi < static_cast<int>(robe.size()) && (robe[S(s.chi)].che == Roba::Che::fanteria || robe[S(s.chi)].che == Roba::Che::ciclisti) ? "Disperdere " : "Distruggere ") + roba(s.chi) + (s.chi >= 0 && s.chi < static_cast<int>(robe.size()) && a_gruppi(robe[S(s.chi)].che) ? f(": almeno %.0f", s.quanti) + f(" su %.0f", robe[S(s.chi)].quanti) : std::string());
        case Scopo::Che::proteggi: return s.cosa ? "Difendere " + roba(s.chi) : "Riportare a casa " + volo(s.chi);
        case Scopo::Che::rifornisci: return f(s.quanti == 1 ? "Far arrivare una cesta di viveri " : "Far arrivare %.0f ceste di viveri ", s.quanti) + Teatro::piave().dove(s.p.x, s.p.y);
        case Scopo::Che::raggiungi: return "Raggiungere un punto " + Teatro::piave().dove(s.p.x, s.p.y);
        case Scopo::Che::resisti: return f("Restare in volo %.0f minuti", s.minuti);
        default: return "Tornare a terra dalla propria parte";
    }
}

void Scenario::togli_volo(int i) {
    if (i < 0 || i >= static_cast<int>(voli.size())) return;
    voli.erase(voli.begin() + i);
    auto giu = [i](int& k) { if (k > i) --k; };
    for (auto& v : voli) if (v.fa == Volo::Fa::scorta) { if (v.di == i) v.fa = Volo::Fa::caccia, v.di = -1; else giu(v.di); }
    for (int k = static_cast<int>(scopi.size()) - 1; k >= 0; --k) {
        Scopo& s = scopi[S(k)];
        if ((s.che != Scopo::Che::abbatti && s.che != Scopo::Che::proteggi) || s.cosa) continue;
        if (s.chi == i) togli_scopo(k); else giu(s.chi);
    }
    std::erase_if(eventi, [i](const Innesco& e) { return (e.quando == Innesco::Quando::perduto && e.chi == i) || (e.entra == i && e.testo.empty()); });
    for (auto& e : eventi) {
        if (e.quando == Innesco::Quando::perduto) giu(e.chi);
        if (e.entra == i) e.entra = -1; else giu(e.entra);
    }
}
void Scenario::togli_roba(int i) {
    if (i < 0 || i >= static_cast<int>(robe.size())) return;
    robe.erase(robe.begin() + i);
    for (auto& v : voli) if (v.fa == Volo::Fa::assalto) { if (v.di == i) v.fa = Volo::Fa::caccia, v.di = -1; else if (v.di > i) --v.di; }
    for (int k = static_cast<int>(scopi.size()) - 1; k >= 0; --k) {
        Scopo& s = scopi[S(k)];
        if (s.che != Scopo::Che::distruggi && !(s.che == Scopo::Che::proteggi && s.cosa)) continue;
        if (s.chi == i) togli_scopo(k); else if (s.chi > i) --s.chi;
    }
}
void Scenario::togli_scopo(int i) {
    if (i < 0 || i >= static_cast<int>(scopi.size())) return;
    scopi.erase(scopi.begin() + i);
    std::erase_if(eventi, [i](const Innesco& e) { return e.quando == Innesco::Quando::scopo && e.chi == i; });
    for (auto& e : eventi) if (e.quando == Innesco::Quando::scopo && e.chi > i) --e.chi;
}

std::vector<Scenario::Guasto> Scenario::guasti() const {
    std::vector<Guasto> r;
    const Teatro& te = Teatro::piave();
    const int nv = static_cast<int>(voli.size()), nr = static_cast<int>(robe.size());
    const bool noi = aereo_nostro(aereo);
    const Linea di_oggi = linea::del(giorno);
    enum { MISSIONE, VOLO, ROBA, SCOPO_, EVENTO };
    auto dice = [&](bool grave, const std::string& t, int di = MISSIONE, int i = -1) {
        Guasto g;
        g.grave = grave, g.testo = t;
        (di == VOLO ? g.volo : di == ROBA ? g.roba : di == SCOPO_ ? g.scopo : g.evento) = i;
        r.push_back(std::move(g));
    };
    auto fuori = [&](V3 q) { return q.x < te.ovest || q.x > te.est || q.y < te.sud || q.y > te.nord; };
    auto c_era = [&](int a) { return in_servizio(a, giorno); };
    auto quando_c_era = [&](int a) { return giorno < arrivo_di(a) ? "al fronte ci arriva il " + data_scritta(arrivo_di(a)) : "da questo fronte se ne va il " + data_scritta(partenza_di(a)); };
    if (giorno < primo_giorno() || giorno > armistizio()) dice(true, "la data è fuori dalla guerra sul Piave");
    if (!c_era(aereo)) dice(false, "il vostro aereo quel giorno non c'era: " + quando_c_era(aereo));
    const auto c = std::find_if(te.campi.begin(), te.campi.end(), [&](const auto& k) { return k.nome == campo; });
    if (c == te.campi.end()) dice(true, "il campo di chi gioca non è sulla carta");
    else if (c->nostro != noi) dice(true, "il campo di chi gioca è dall'altra parte del fronte");
    else if (c->acqua != aereo_idro(aereo)) dice(da_terra, c->acqua ? "quella base è sull'acqua: ci stanno solo gli idrovolanti" : noi ? "un idrovolante sul prato non ci sta: la sua base è Sant'Andrea" : "un idrovolante sul prato non ci sta: le sue basi sono Trieste e Parenzo");
    if (!da_terra && (fuori(p) || p.z - quota_vera(p.x, p.y) < 150)) dice(true, "chi gioca comincia fuori dalla carta, o troppo basso");
    if (carico != SENZA_BOMBE && (carico < 0 || carico >= static_cast<int>(carichi_di(aereo).size()))) dice(true, "quel carico di bombe non è del vostro aereo");
    if (razzi && !Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(aereo) + ".toml").razzi.quanti) dice(false, "il vostro aereo non porta razzi: si parte senza");
    if (compagni && !aereo_da_caccia(aereo)) dice(false, "chi vola un biposto è da solo: i compagni restano a terra");
    if (scopi.empty()) dice(true, "manca uno scopo: senza, non si sa quando è riuscita");
    else if (std::all_of(scopi.begin(), scopi.end(), [](const Scopo& s) { return s.facoltativo; })) dice(true, "gli scopi sono tutti facoltativi: almeno uno dev'essere necessario");
    int in_aria = 1 + compagni, nemici = 0;
    for (const auto& v : voli) in_aria += v.quanti, nemici += aereo_nostro(v.aereo) != noi ? v.quanti : 0;
    if (in_aria > IN_ARIA) dice(true, f("troppi aerei: %.0f, e se ne possono avere %.0f", in_aria, IN_ARIA));
    if (nv > VOLI || nr > ROBE || static_cast<int>(scopi.size()) > SCOPI || static_cast<int>(eventi.size()) > EVENTI) dice(true, "troppe cose per una missione sola");
    auto chiamato = [&](int i) { return std::any_of(eventi.begin(), eventi.end(), [&](const Innesco& e) { return e.entra == i; }); };
    for (int i = 0; i < nv; ++i) {
        const Volo& v = voli[S(i)];
        const std::string n = "«" + v.nome + "»";
        for (int k = 0; k < i; ++k) if (voli[S(k)].nome == v.nome) dice(true, "due voli si chiamano tutti e due " + n, VOLO, i);
        if (v.nome.empty()) dice(true, "un volo non ha nome", VOLO, i);
        if (fuori(v.p) || v.p.z - quota_vera(v.p.x, v.p.y) < 150) dice(true, n + " comincia fuori dalla carta, o troppo basso", VOLO, i);
        if (!c_era(v.aereo)) dice(false, n + ": quell'aereo quel giorno non c'era, " + quando_c_era(v.aereo), VOLO, i);
        if (v.fa == Volo::Fa::rotta && v.rotta.empty()) dice(true, n + " segue una rotta, ma la rotta è vuota", VOLO, i);
        if (v.fa == Volo::Fa::caccia && aereo_grande(v.aereo)) dice(false, n + " va a caccia con un bombardiere", VOLO, i);
        if (v.fa == Volo::Fa::assalto && (v.di < 0 || v.di >= nr)) dice(true, n + " non sa che cosa mitragliare", VOLO, i);
        else if (v.fa == Volo::Fa::assalto && robe[S(v.di)].nostra == aereo_nostro(v.aereo)) dice(true, n + " mitraglierebbe i suoi", VOLO, i);
        if (v.fa == Volo::Fa::scorta) {
            if (v.di >= nv || v.di == i) dice(true, n + " non sa chi scortare", VOLO, i);
            else if ((v.di < 0 ? noi : aereo_nostro(voli[S(v.di)].aereo)) != aereo_nostro(v.aereo)) dice(true, n + " scorterebbe un nemico", VOLO, i);
            int k = v.di, passi = 0;                       // chi scorta chi scorta chi…: alla fine ci dev'essere qualcuno che sa dove va
            while (k >= 0 && k < nv && voli[S(k)].fa == Volo::Fa::scorta && ++passi <= nv) k = voli[S(k)].di;
            if (passi > nv) dice(true, n + ": si scortano a vicenda, e nessuno sa dove andare", VOLO, i);
        }
        if (v.entra < 0 && !chiamato(i)) dice(false, n + " aspetta un evento che non c'è: non entrerà mai", VOLO, i);
        if (v.entra == 0 && !da_terra && piano(v.p, p) < 250 && std::abs(v.p.z - p.z) < 120) dice(false, n + " comincia addosso a chi gioca", VOLO, i);
    }
    for (int i = 0; i < nr; ++i) {
        const Roba& x = robe[S(i)];
        const std::string n = "«" + x.nome + "»";
        for (int k = 0; k < i; ++k) if (robe[S(k)].nome == x.nome) dice(true, "due cose a terra si chiamano tutte e due " + n, ROBA, i);
        if (x.nome.empty()) dice(true, "una cosa a terra non ha nome", ROBA, i);
        if (fuori(x.p) || ((x.che == Roba::Che::ponte || in_marcia(x.che)) && fuori(x.b))) { dice(true, n + " è fuori dalla carta", ROBA, i); continue; }
        if (x.che == Roba::Che::ponte) {
            const double l = piano(x.p, x.b);
            if (l < 25 || l > 260) dice(true, n + f(": da una riva all'altra ci sono %.0f metri, e ne vuole da 25 a 260", l), ROBA, i);
            const V3 m = (x.p + x.b) * 0.5;
            if (te.terreno(m.x, m.y) != Terreno::acqua) dice(false, n + " non passa sopra l'acqua", ROBA, i);
        } else if (in_marcia(x.che)) {
            if (x.che == Roba::Che::blindate && !x.nostra) dice(true, n + ": sul Piave le autoblindo le aveva solo il Regio Esercito", ROBA, i);
            if (x.che == Roba::Che::ciclisti && !x.nostra) dice(true, n + ": i bersaglieri ciclisti sono del Regio Esercito", ROBA, i);
            if (piano(x.p, x.b) < 400) dice(true, n + " arriva dove è già: dategli almeno quattrocento metri di strada", ROBA, i);
        } else if (x.che == Roba::Che::treno) {
            if (te.qui(x.p.x, x.p.y).ferro > 6) dice(false, n + " è fuori dai binari", ROBA, i);
        } else if (te.terreno(x.p.x, x.p.y) == Terreno::acqua) dice(true, n + " è nell'acqua", ROBA, i);
        else if (a_gruppi(x.che) && x.che != Roba::Che::contraerea && !campo_libero(te, x.p, 60)) dice(false, n + " sta stretto: strade, case o un fiume lì vicino", ROBA, i);
        if (x.quanti > massimo(x.che) && a_gruppi(x.che)) dice(true, n + f(": al massimo %.0f", massimo(x.che)), ROBA, i);
        if (x.che != Roba::Che::ponte && (di_oggi.dal(x.p.x, x.p.y) > 0) != x.nostra && std::abs(di_oggi.dal(x.p.x, x.p.y)) > 2500) dice(false, n + " è dalla parte sbagliata del fronte", ROBA, i);
        for (int k = 0; k < i; ++k) if (a_gruppi(x.che) && a_gruppi(robe[S(k)].che) && !in_marcia(x.che) && !in_marcia(robe[S(k)].che) && piano(x.p, robe[S(k)].p) < 90) dice(false, n + " sta sopra «" + robe[S(k)].nome + "»", ROBA, i);
    }
    for (int i = 0; i < static_cast<int>(scopi.size()); ++i) {
        const Scopo& s = scopi[S(i)];
        const std::string n = f("lo scopo %.0f", i + 1);
        if (s.che == Scopo::Che::abbatti) {
            if (s.chi >= nv) dice(true, n + " nomina un volo che non c'è", SCOPO_, i);
            else if (s.chi >= 0 && aereo_nostro(voli[S(s.chi)].aereo) == noi) dice(true, n + " chiede di abbattere un amico", SCOPO_, i);
            else if (s.quanti > (s.chi < 0 ? nemici : voli[S(s.chi)].quanti)) dice(true, n + " chiede più aerei di quanti ce ne sono", SCOPO_, i);
        }
        if (s.che == Scopo::Che::proteggi && s.cosa) {
            if (s.chi < 0 || s.chi >= nr || robe[S(s.chi)].nostra != noi) dice(true, n + " deve nominare una cosa vostra", SCOPO_, i);
        } else if (s.che == Scopo::Che::proteggi && (s.chi < 0 || s.chi >= nv || aereo_nostro(voli[S(s.chi)].aereo) != noi)) dice(true, n + " deve nominare un volo della vostra parte", SCOPO_, i);
        else if (s.che == Scopo::Che::proteggi && s.quanti > voli[S(s.chi)].quanti) dice(true, n + " vuole salvi più aerei di quanti ce ne sono", SCOPO_, i);
        if (s.che == Scopo::Che::distruggi) {
            if (s.chi < 0 || s.chi >= nr) dice(true, n + " non dice che cosa distruggere", SCOPO_, i);
            else if (robe[S(s.chi)].nostra == noi) dice(true, n + " chiede di distruggere una cosa vostra", SCOPO_, i);
            else if (robe[S(s.chi)].che == Roba::Che::contraerea) dice(true, n + ": la contraerea si può solo evitare", SCOPO_, i);
            else if (robe[S(s.chi)].che == Roba::Che::ospedale) dice(true, n + ": un ospedale non è un bersaglio", SCOPO_, i);
            else if (s.quanti > (a_gruppi(robe[S(s.chi)].che) ? robe[S(s.chi)].quanti : 1)) dice(true, n + " chiede più pezzi di quanti ce ne sono", SCOPO_, i);
            else if (const auto genere = robe[S(s.chi)].che; carico == SENZA_BOMBE && !razzi && genere != Roba::Che::nido && genere != Roba::Che::pallone && (!in_marcia(genere) || genere == Roba::Che::blindate)) dice(false, n + ": con le sole mitragliatrici «" + robe[S(s.chi)].nome + "» non si distrugge. Servono le bombe", SCOPO_, i);
        }
        if (s.che == Scopo::Che::rifornisci && s.quanti > ceste_di(aereo)) dice(true, n + f(": il vostro aereo porta %.0f ceste", ceste_di(aereo)), SCOPO_, i);
        if ((s.che == Scopo::Che::raggiungi || s.che == Scopo::Che::rifornisci) && fuori(s.p)) dice(true, n + " è fuori dalla carta", SCOPO_, i);
        if (s.che == Scopo::Che::resisti && limite > 0 && s.minuti > limite) dice(true, n + " dura più della missione", SCOPO_, i);
    }
    for (int i = 0; i < static_cast<int>(eventi.size()); ++i) {
        const Innesco& e = eventi[S(i)];
        const std::string n = f("l'evento %.0f", i + 1);
        if ((e.quando == Innesco::Quando::scopo && (e.chi < 0 || e.chi >= static_cast<int>(scopi.size()))) || (e.quando == Innesco::Quando::perduto && (e.chi < 0 || e.chi >= nv)) || e.entra >= nv) dice(true, n + " nomina qualcosa che non c'è", EVENTO, i);
        else if (e.testo.empty() && e.entra < 0) dice(false, n + " non fa niente", EVENTO, i);
        if (e.quando == Innesco::Quando::tempo && limite > 0 && e.minuti > limite) dice(false, n + " arriva quando la missione è già finita", EVENTO, i);
    }
    std::stable_sort(r.begin(), r.end(), [](const Guasto& a, const Guasto& b) { return a.grave > b.grave; });
    return r;
}

Ordine Scenario::ordine(std::uint64_t seme) const {
    Ordine o;
    const bool noi = aereo_nostro(aereo);
    o.compito = Compito::caccia, o.aereo = aereo, o.avversari = 0, o.da_terra = da_terra, o.seme = seme, o.giorno = giorno, o.tempo = tempo;
    o.ora = std::fmod(ora + (noi ? legale(giorno) : legale_austriaca(giorno)) + 24, 24.0);
    o.casa = campo, o.reparto = kots::reparto_di(aereo), o.data = data_scritta(giorno), o.carico = carico, o.linea = linea::del(giorno);
    const V3 dove = !rotta.empty() ? rotta.front().p : da_terra ? voli.empty() ? p : voli.front().p : p;
    o.luogo = Teatro::piave().dove(dove.x, dove.y);
    if (!racconto.empty()) o.testo.push_back(racconto);
    for (const auto& s : scopi) o.testo.push_back(detto(s) + (s.facoltativo ? " (se si può)." : "."));
    for (const auto& t : rotta) o.tappe.push_back({t.p, t.nome.empty() ? Teatro::piave().dove(t.p.x, t.p.y) : t.nome});
    if (o.tappe.empty()) o.tappe.push_back({V3{dove.x, dove.y, std::max(600.0, dove.z)}, o.luogo});
    o.meta = o.meta_b = o.tappe.back().p, o.meta.z = o.meta_b.z = 0;
    o.allestimento.razzi = razzi ? 8 : 0;
    if (compagni && aereo_da_caccia(aereo)) o.pattuglia.posto = Pattuglia::Posto::capo, o.pattuglia.altri = compagni;
    o.scenario = std::make_shared<const Scenario>(*this);
    return o;
}

}  // namespace kots
