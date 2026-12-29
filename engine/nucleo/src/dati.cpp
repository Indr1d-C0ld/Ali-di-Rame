#include "nucleo/dati.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

#include "dati_toml.hpp"
#include "nucleo/albo.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/mezzo.hpp"
#include "nucleo/scenario.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/scrittura.hpp"
#include "nucleo/teatro.hpp"
#include "nucleo/velivolo.hpp"

namespace kots {
namespace fs = std::filesystem;

namespace {
std::vector<std::string> accese_;
const char* const CARTELLE[]{"aerei", "mezzi", "teatro", "clima", "reparti", "duelli", "missioni", "enciclopedia", "stile", "suoni"};      // quelle che una mod può toccare
const char* const ESEMPIO = "esempio";

toml::table leggi(const std::string& p) { return toml::parse_file(p); }
bool intero(const toml::table& t) { return t["mod"]["intero"].value_or(false); }

// Un elenco di tabelle si sovrappone nome per nome: chi c'è già cambia, chi manca si aggiunge, chi ha «togli» se ne va
const char* chiave_di(const toml::array& a) {
    for (const char* k : {"id", "nome"}) {
        bool tutti = !a.empty();
        for (const auto& e : a) tutti = tutti && e.is_table() && (*e.as_table())[k].is_string();
        if (tutti) return k;
    }
    return nullptr;
}
void elenco(toml::array& sotto, const toml::array& sopra) {
    const char* k = chiave_di(sopra);
    if (!k || chiave_di(sotto) != k) { sotto = sopra; return; }
    std::vector<bool> toccati(sotto.size(), false);          // due mitragliatrici uguali: la prima della mod parla alla prima, la seconda alla seconda
    std::set<std::size_t> via;
    for (const auto& e : sopra) {
        const toml::table& n = *e.as_table();
        std::size_t i = 0;
        while (i < toccati.size() && (toccati[i] || (*sotto.get(i)->as_table())[k].value<std::string>() != n[k].value<std::string>())) ++i;
        const bool togli = n["togli"].value_or(false);
        if (i == toccati.size()) { if (!togli) sotto.push_back(n); continue; }
        toccati[i] = true;
        if (togli) via.insert(i);
        else dati::sovrapponi(*sotto.get(i)->as_table(), n);
    }
    for (auto i = via.rbegin(); i != via.rend(); ++i) sotto.erase(sotto.cbegin() + static_cast<std::ptrdiff_t>(*i));
}
std::string scritto_male(const toml::parse_error& e) {
    std::ostringstream s;
    s << "riga " << e.source().begin.line << ": non si capisce (" << e.description() << ")";
    return s.str();
}
struct Intanto {                   // si guarda che cosa succederebbe con altre mod accese, poi tutto torna com'era
    std::vector<std::string> prima = accese_;
    explicit Intanto(std::vector<std::string> c) { accese_ = std::move(c); }
    ~Intanto() { accese_ = prima; }
    Intanto(const Intanto&) = delete;
    Intanto& operator=(const Intanto&) = delete;
};
std::string virgolette(const std::string& s) {
    std::string r = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') r += '\\';
        if (static_cast<unsigned char>(c) >= 32) r += c;
    }
    return r + "\"";
}
}  // namespace

namespace dati {

void sovrapponi(toml::table& sotto, const toml::table& sopra) {
    for (const auto& [k, v] : sopra) {
        toml::node* c = sotto.get(k.str());
        if (c && c->is_table() && v.is_table()) sovrapponi(*c->as_table(), *v.as_table());
        else if (c && c->is_array() && v.is_array()) elenco(*c->as_array(), *v.as_array());
        else sotto.insert_or_assign(k.str(), v);
    }
}

const std::string& serie() {
    static const std::string s = KOTS_DATI;
    return s;
}
std::string relativo(const std::string& p) {
    const std::string& s = serie();
    return p.size() > s.size() + 1 && p.compare(0, s.size(), s) == 0 && p[s.size()] == '/' ? p.substr(s.size() + 1) : "";
}
void accendi(std::vector<std::string> c) { accese_ = std::move(c); }
const std::vector<std::string>& accese() { return accese_; }

std::vector<std::string> strati(const std::string& p) {
    std::vector<std::string> r;
    const std::string q = relativo(p);
    if (q.empty()) return r;
    std::error_code e;
    for (const auto& m : accese_) if (const std::string f = m + "/" + q; fs::is_regular_file(f, e)) r.push_back(f);
    return r;
}
std::string strada(const std::string& p) {
    const auto s = strati(p);
    return s.empty() ? p : s.back();
}
toml::table tabella(const std::string& p) {
    toml::table t = leggi(p);
    for (const auto& s : strati(p)) {
        toml::table n = leggi(s);
        const bool tutto = intero(n);
        n.erase("mod");
        if (tutto) t = std::move(n);
        else sovrapponi(t, n);
    }
    return t;
}
bool ritoccato(const std::string& p, const std::string& sezione, const std::string& chiave) {
    for (const auto& s : strati(p)) try {
        const toml::table t = leggi(s);
        if (intero(t) || t[sezione][chiave]) return true;
    } catch (const toml::parse_error&) {}
    return false;
}

std::vector<Mod> cerca(const std::string& cartella) {
    std::vector<Mod> r;
    std::error_code e;
    for (const auto& d : fs::directory_iterator(cartella, e)) {
        if (!d.is_directory(e)) continue;
        Mod m;
        m.dove = d.path().string(), m.id = m.nome = d.path().filename().string();
        if (m.id.empty() || m.id[0] == '.') continue;
        if (!fs::is_regular_file(m.dove + "/mod.toml", e)) m.guasti.push_back("manca mod.toml");
        else try {
            const toml::table t = leggi(m.dove + "/mod.toml");
            m.nome = t["nome"].value_or(m.id), m.autore = t["autore"].value_or(std::string()), m.testo = t["testo"].value_or(std::string());
            if (const auto v = t["versione"].value<std::string>()) m.versione = *v;
            else if (const auto n = t["versione"].value<double>()) { std::ostringstream s; s << *n; m.versione = s.str(); }
        } catch (const toml::parse_error& x) { m.guasti.push_back("mod.toml, " + scritto_male(x)); }
        for (const char* c : CARTELLE)
            for (const auto& f : fs::recursive_directory_iterator(m.dove + "/" + c, e))
                if (f.is_regular_file(e)) m.file.push_back(fs::path(f.path()).lexically_relative(m.dove).generic_string());
        std::sort(m.file.begin(), m.file.end());
        if (m.file.empty() && m.guasti.empty()) m.guasti.push_back("non cambia niente: dentro non c'è nessun file di dati");
        r.push_back(std::move(m));
    }
    std::sort(r.begin(), r.end(), [](const Mod& a, const Mod& b) { return a.id < b.id; });
    return r;
}

void prova(Mod& m, const std::vector<std::string>& sotto) {
    auto c = sotto;
    std::erase(c, m.dove), c.push_back(m.dove);
    const Intanto i(std::move(c));
    bool reparti = false, duelli = false;
    for (const auto& f : m.file) try {
        const std::string dir = f.substr(0, f.find('/')), p = serie() + "/" + f;
        std::error_code e;
        if (dir == "reparti") reparti = true;
        if (dir == "duelli") duelli = true;
        if (dir == "missioni") {                       // non cambiano niente: si aggiungono all'elenco
            if (f.ends_with(".toml")) Scenario::leggi(m.dove + "/" + f);
            continue;
        }
        if (!f.ends_with(".toml") || dir == "enciclopedia" || dir == "stile" || dir == "suoni") {        // le voci del libro le legge il libro, e dice lui che cosa non va
            if (f.ends_with(".toml")) leggi(m.dove + "/" + f);
            continue;
        }
        if (!fs::is_regular_file(p, e)) { m.guasti.push_back(f + ": nel gioco non c'è un file con questo nome"); continue; }
        leggi(m.dove + "/" + f);
        if (dir == "aerei") {
            const Velivolo v = Velivolo::costruisci(Scheda::carica(p), 3);
            if (!(v.massa() > 50 && v.massa() < 50000)) m.guasti.push_back(f + ": così l'aereo pesa " + std::to_string(static_cast<long>(std::isfinite(v.massa()) ? v.massa() : -1)) + " kg");
        }
        if (dir == "mezzi") Mezzo::costruisci(SchedaMezzo::carica(p), 3);
        if (dir == "teatro") Teatro::carica(p);
        if (dir == "clima") Clima::carica(p);
    } catch (const toml::parse_error& x) { m.guasti.push_back(f + ", " + scritto_male(x)); }
    catch (const std::exception& x) {
        std::string s = x.what();
        if (const auto k = s.find(serie()); k != std::string::npos) s.erase(k, serie().size() + 1);
        m.guasti.push_back(s);
    }
    if (m.guasti.empty() && reparti) try { Schieramento::carica(serie() + "/reparti"); } catch (const std::exception& x) { m.guasti.push_back(std::string("reparti: ") + x.what()); }
    if (m.guasti.empty() && duelli) try { Duelli::prova(); } catch (const std::exception& x) { m.guasti.push_back(x.what()); }
}

std::string copia(const std::string& file, const std::string& mod) {
    std::error_code e;
    const fs::path a = fs::path(mod) / file;
    if (fs::exists(a, e)) return a.string();                  // quello che c'è già non si tocca
    fs::create_directories(a.parent_path(), e);
    fs::copy_file(serie() + "/" + file, a, e);
    return e ? "" : a.string();
}

std::string nuova(const std::string& cartella) {
    std::error_code e;
    std::string id = ESEMPIO;
    for (int n = 2; fs::exists(cartella + "/" + id, e); ++n) id = std::string(ESEMPIO) + "-" + std::to_string(n);
    const std::string d = cartella + "/" + id;
    fs::create_directories(d + "/aerei", e);
    std::ofstream(d + "/mod.toml") << "# Chi è questa mod. La cartella può avere qualsiasi nome: è quello che si vede nell'elenco se manca «nome».\n"
        << "nome = " << virgolette("Mod d'esempio") << "\nautore = \"\"\nversione = \"1\"\ntesto = \"Lo SPAD VII porta venti litri di benzina in meno. Cambiatela, o copiatene la cartella per farne una vostra.\"\n";
    std::ofstream f(d + "/aerei/spad7.toml");
    f << "# Solo le righe che cambiano: tutto il resto viene dalla scheda di serie, che sta in\n# " << serie() << "/aerei/spad7.toml\n\n[masse]\nbenzina_l = 82.0      # di serie 102\n";
    return f.flush() ? d : "";
}

Elenco Elenco::leggi(const std::string& dove) {
    Elenco l;
    std::ifstream f(dove);
    for (std::string r; std::getline(f, r);) {
        while (!r.empty() && (r.back() == '\r' || r.back() == ' ')) r.pop_back();
        if (!r.empty() && r[0] != '#' && r.find('/') == std::string::npos && r != ".." && std::find(l.ordine.begin(), l.ordine.end(), r) == l.ordine.end()) l.ordine.push_back(r);
    }
    return l;
}
bool Elenco::salva(const std::string& dove) const {
    return scrivi_intero(dove, [&](std::ofstream& f) {
        f << "# Le mod accese, una cartella per riga. Quella più in basso ha ragione su quelle sopra.\n";
        for (const auto& i : ordine) f << i << '\n';
    });
}

}  // namespace dati
}  // namespace kots
