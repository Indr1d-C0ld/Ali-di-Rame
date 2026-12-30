#include "enciclopedia.hpp"

#include "nucleo/dati.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

#include <toml.hpp>

#include "grafica/rumore.hpp"
#include "nucleo/mezzo.hpp"
#include "nucleo/velivolo.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo PAG_S{22, 28, 457, 494}, PAG_D{480, 28, 458, 494}, VISTA{43, 74, 416, 234};
constexpr int SX0 = 40, SX1 = 462, DX0 = 500, DX1 = 920, TESTO_SU = 42, TESTO_GIU = 498, DATI_SU = 346, PASSO_DATI = 11;
constexpr Rampa TINTE[]{GRIGIOVERDE, METALLO, NERO, FUOCO, FUMO, TERRA, CUOIO, NUBE, PRATO, CIELO, ROSSO, LEGNO};

std::string num(double v, int decimali = 0) {   // alla nostra maniera: la virgola, e il punto alle migliaia
    char r[64];
    std::snprintf(r, sizeof r, "%.*f", decimali, v);
    std::string s = r;
    const std::size_t p = s.find('.');
    if (p != std::string::npos) s[p] = ',';
    for (int i = static_cast<int>(p == std::string::npos ? s.size() : p) - 3; i > (s[0] == '-' ? 1 : 0); i -= 3) if (std::abs(v) >= 10000) s.insert(S(i), ".");
    return s;
}
std::string leggi_file(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) throw std::runtime_error(p + ": non si apre");
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
// La provenienza di un numero sta nel commento accanto, dentro il foglio dei dati: [F…], [C], [S]
char provenienza(const std::string& testo, const std::string& sezione, const std::string& chiave) {
    std::istringstream f(testo);
    std::string riga, dove;
    char di_sezione = ' ';
    auto segno = [](const std::string& r) {
        const std::size_t c = r.find('#');
        if (c == std::string::npos) return ' ';
        for (std::size_t i = r.find('[', c); i != std::string::npos; i = r.find('[', i + 1)) if (i + 1 < r.size() && (r[i + 1] == 'F' || r[i + 1] == 'C' || r[i + 1] == 'S')) return r[i + 1];
        return ' ';
    };
    while (std::getline(f, riga)) {
        const std::size_t i = riga.find_first_not_of(" \t");
        if (i == std::string::npos || riga[i] == '#') continue;
        if (riga[i] == '[') { dove = riga.substr(i, riga.find(']', i) - i), dove.erase(std::remove(dove.begin(), dove.end(), '['), dove.end()), di_sezione = segno(riga); continue; }
        if (dove == sezione && riga.compare(i, chiave.size(), chiave) == 0 && riga.find_first_not_of(" \t", i + chiave.size()) == riga.find('=')) { const char s = segno(riga); return s == ' ' ? di_sezione : s; }
    }
    return ' ';
}
std::vector<std::string> paragrafi(const std::string& s) {   // una riga vuota separa; gli a capo semplici non contano
    std::vector<std::string> r;
    std::string p;
    std::istringstream f(s);
    for (std::string q; std::getline(f, q);) {
        const std::size_t a = q.find_first_not_of(" \t\r"), b = q.find_last_not_of(" \t\r");
        if (a == std::string::npos) { if (!p.empty()) r.push_back(p), p.clear(); continue; }
        p += (p.empty() ? "" : " ") + q.substr(a, b - a + 1);
    }
    if (!p.empty()) r.push_back(p);
    return r;
}
std::string minuscole(const std::string& s) {      // per cercare: senza maiuscole né accenti
    std::string r;
    for (char32_t c : decodifica_utf8(s)) {
        static const std::pair<const char32_t*, char> A[]{{U"àáâäÀÁÄ", 'a'}, {U"èéêëÈÉ", 'e'}, {U"ìíîÌÍ", 'i'}, {U"òóôöÒÓÖ", 'o'}, {U"ùúûüÙÚÜ", 'u'}};
        char q = c < 128 ? static_cast<char>(std::tolower(static_cast<int>(c))) : '?';
        for (const auto& [da, a] : A) if (std::u32string_view(da).find(c) != std::u32string_view::npos) q = a;
        r += q;
    }
    return r;
}
bool dentro(Rettangolo r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

// il libro: la copertina di cuoio, il taglio delle pagine, i due fogli che si incurvano verso la cucitura
void libro(Tela& t) {
    legno(t);
    ombra(t, {12, 20, 936, 510}, 6, 6);
    for (int y = 20; y < 530; ++y) for (int x = 12; x < 948; ++x) t.pixel(x, y, tono(CUOIO, 0.30 + 0.12 * (trama(x / 3.0, y / 3.0, 701) - 0.5) + (x < 14 || y < 22 ? 0.12 : x > 945 || y > 527 ? -0.14 : 0.0), x, y));
    for (int y = 24; y < 526; ++y) for (int x = 16; x < 944; ++x) t.pixel(x, y, tono(TELA, (std::min(x - 16, 943 - x) % 2 || y > 522 ? 0.62 : 0.80) + 0.06 * (trama(x / 2.0, y / 40.0, 702) - 0.5), x, y));   // il taglio
    for (int y = PAG_S.y; y < PAG_S.y + PAG_S.h; ++y)
        for (int x = PAG_S.x; x < PAG_D.x + PAG_D.w; ++x) {
            const double u = std::abs(x - 479.5);
            const double piega = -0.36 * std::exp(-u / 5.0) - 0.10 * std::exp(-u / 26.0) + 0.035 * std::exp(-(u - 60) * (u - 60) / 1800);
            t.pixel(x, y, tono(TELA, 0.93 + piega + 0.07 * (trama(x / 80.0, y / 80.0, 703) - 0.5) + 0.035 * (trama(x / 2.0, y / 5.0, 704) - 0.5) - (std::min(y - PAG_S.y, PAG_S.y + PAG_S.h - 1 - y) == 0 ? 0.12 : 0.0), x, y));
        }
}
}  // namespace

const std::vector<std::string>& capitoli() {
    static const std::vector<std::string> c{"Aerei", "Motori", "Armi", "Colpi", "Contraerea", "Mezzi", "Uomini", "Bersagli", "Luoghi", "Cielo e terreno", "Volo e danni", "Storia"};
    return c;
}

// ---------------------------------------------------------------- le voci

std::vector<Dato> righe_di_scheda(const std::string& scheda, const std::string& dati) {
    const std::string dove = dati + "/" + scheda + ".toml", testo = leggi_file(dove);
    std::vector<Dato> r;
    auto P = [&](const char* s, const char* k) { return dati::ritoccato(dove, s, k) ? 'M' : provenienza(testo, s, k); };      // un numero cambiato da una mod non ha più la fonte di prima
    if (scheda.rfind("aerei/", 0) == 0) {
        const Scheda s = Scheda::carica(dove);
        const Velivolo v = Velivolo::costruisci(s, 3);
        const auto& a = s.superiore;
        const auto& b = s.inferiore;
        r.push_back({"Equipaggio", s.bimotore() ? "tre: comandante a prua, pilota, mitragliere" : s.grande() ? "quattro: due piloti, osservatore a prua, mitragliere a poppa" : s.biposto() ? "due: pilota e osservatore" : "uno", ' '});
        r.push_back({"Apertura alare", num(2 * a.semiapertura, 2) + " m, sotto " + num(2 * b.semiapertura, 2) + " m", P("ala_superiore", "semiapertura")});
        r.push_back({"Peso al decollo", num(v.massa()) + " kg", 'C'});
        r.push_back({(s.motori() == 1) ? "Motore" : "Motori", ((s.motori() == 1) ? "" : "tre ") + s.motore.nome + (s.motore.rotativo ? ", rotativo a " : s.motore.a_v ? ", a V, " : ", in linea, ") + std::to_string(s.motore.cilindri) + " cilindri", P("motore", "nome")});
        r.push_back({"Potenza usata qui", num(s.motore.cavalli) + ((s.motori() == 1) ? " CV a " : " CV ciascuno, a ") + num(s.motore.giri) + " giri", P("motore", "cavalli")});
        r.push_back({"Benzina, olio, acqua", num(s.masse.benzina_l) + " / " + num(s.masse.olio_l) + " / " + num(s.masse.acqua_l) + " litri", P("masse", "benzina_l")});
        r.push_back({"Velocità massima", num(s.storia.vmax_kmh) + " km/h", P("storia", "vmax_kmh")});
        std::string sal;
        const bool tonde = std::any_of(s.storia.salita.begin(), s.storia.salita.end(), [](const auto& q) { return std::fmod(q[0], 1000) < 1; });      // le prove inglesi sono in piedi: 1.981, 3.048 metri
        for (const auto& q : s.storia.salita) if ((!tonde || std::fmod(q[0], 1000) < 1) && q[0] < 3500) sal += (sal.empty() ? "" : ", ") + num(q[0]) + " m in " + num(std::floor(q[1] / 60)) + "'" + (std::fmod(q[1], 60) < 9.5 ? "0" : "") + num(std::fmod(q[1], 60)) + "\"";
        r.push_back({"Salita", sal, P("storia", "salita")});
        r.push_back({"Quota di tangenza", num(s.storia.tangenza) + " m", P("storia", "tangenza")});
        r.push_back({"Le ali cedono a", num(s.limiti.rottura_g, 1) + " g", P("limiti", "rottura_g")});
        for (const auto& w : s.armi) r.push_back({w.mobile ? "Arma mobile" : "Arma fissa", w.nome + ", " + std::to_string(w.colpi) + " colpi" + (w.facoltativa ? ", a richiesta" : ""), ' '});
        if (s.bombe.quante) r.push_back({"Bombe", std::to_string(s.bombe.quante) + " da " + num(s.bombe.kg) + " kg", P("bombe", "kg")});
        r.push_back({"Pezzi che si rompono", std::to_string(v.parti.size()) + ", e " + std::to_string(v.cavi.size()) + " fra funi e tubi", 'C'});
        return r;
    }
    if (scheda.rfind("mezzi/", 0) == 0) {
        const SchedaMezzo s = SchedaMezzo::carica(dove);
        const Mezzo m = Mezzo::costruisci(s, 3);
        r.push_back({"Equipaggio", std::to_string(s.equipaggio) + (s.cassone ? ", e " + std::to_string(s.cassone) + " sul cassone" : ""), ' '});
        double kg = 0;
        for (const auto& c : m.pezzi) if (c.tipo != Organo::carico) kg += c.massa;
        r.push_back({s.fisso ? "Pezzo, sacchi, pedana" : "Peso a vuoto", num(kg) + " kg", 'C'});
        if (!s.fisso) {
            r.push_back({"Lunghezza, larghezza", num(s.misure.lunghezza, 2) + " × " + num(s.misure.larghezza, 2) + " m", P("misure", "lunghezza")});
            r.push_back({"Motore", s.motore.nome + ", " + std::to_string(s.motore.cilindri) + " cilindri, " + num(s.motore.cavalli) + " CV", P("motore", "cavalli")});
            r.push_back({"Velocità", num(s.motore.kmh) + " km/h, " + std::to_string(s.motore.marce.size()) + " marce", P("motore", "kmh")});
            r.push_back({"Benzina", num(s.motore.benzina_l) + " litri", P("motore", "benzina_l")});
        }
        if (s.blindata()) {
            const auto& a = s.mitragliatrici;
            r.push_back({"Corazza, fianchi e tetto", num(s.corazza.fianchi, 1) + " e " + num(s.corazza.tetto, 1) + " mm", P("corazza", "tetto")});
            r.push_back({"Mitragliatrici", std::to_string(a.torretta + a.torrettina + a.coda) + " " + a.nome, P("armi", "nome")});
            r.push_back({"Dove", std::to_string(a.torretta) + " nella torretta" + (a.torrettina ? ", " + std::to_string(a.torrettina) + " sopra" : "") + (a.coda ? ", " + std::to_string(a.coda) + " in coda" : ""), P("armi", "torretta")});
            r.push_back({"Calibro, cartucce", num(a.calibro * 1000, 1) + " mm, " + num(a.colpi), P("armi", "colpi")});
            r.push_back({"Si alzano di", num(a.el_max) + " gradi", P("armi", "el_max")});
        }
        if (s.cannone.c_e) {
            r.push_back({"Bocca da fuoco", s.cannone.nome, ' '});
            r.push_back({"Calibro, canna", num(s.cannone.calibro * 1000, 1) + " mm, lunga " + num(s.cannone.canna, 2) + " m", P("cannone", "calibro")});
            r.push_back({"Granata", num(s.cannone.granata_kg, 2) + " kg a " + num(s.cannone.v0) + " m/s", P("cannone", "granata_kg")});
            r.push_back({"Cadenza", num(s.cannone.cadenza) + " colpi al minuto", P("cannone", "cadenza")});
            r.push_back({"Arriva a", num(s.cannone.tangenza) + " m", P("cannone", "tangenza")});
        }
        r.push_back({"Pezzi che si rompono", std::to_string(m.pezzi.size()), 'C'});
        return r;
    }
    throw std::runtime_error("scheda: non conosco «" + scheda + "»");
}

Voce Voce::da_testo(const std::string& testo, const std::string& id, const std::string& dati) {
    toml::table t;
    try {
        t = toml::parse(testo);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(id + ", riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    auto str = [&](const toml::table& q, const char* k, bool serve) {
        const auto s = q[k].value<std::string>();
        if (!s && (serve || q.contains(k))) throw std::runtime_error(id + ": «" + k + "» " + (q.contains(k) ? "dev'essere un testo" : "manca"));
        return s.value_or("");
    };
    static const std::set<std::string> NOTE{"titolo", "occhiello", "capitolo", "ordine", "scheda", "dati", "viste", "sezioni", "fonti", "vedi"};
    for (const auto& [k, v] : t) if (!NOTE.contains(std::string(k.str()))) throw std::runtime_error(id + ": non conosco «" + std::string(k.str()) + "»");
    Voce v;
    v.id = id, v.titolo = str(t, "titolo", true), v.occhiello = str(t, "occhiello", false), v.capitolo = str(t, "capitolo", true), v.scheda = str(t, "scheda", false), v.ordine = static_cast<int>(t["ordine"].value_or(std::int64_t{100}));
    if (std::find(capitoli().begin(), capitoli().end(), v.capitolo) == capitoli().end()) throw std::runtime_error(id + ": il capitolo «" + v.capitolo + "» non c'è");
    if (!v.scheda.empty()) v.dati = righe_di_scheda(v.scheda, dati);
    if (const auto* a = t["dati"].as_array())
        for (const auto& q : *a) {
            const auto* r = q.as_array();
            if (!r || r->size() < 2 || !(*r)[0].is_string() || !(*r)[1].is_string()) throw std::runtime_error(id + ": ogni riga di «dati» è [nome, valore, provenienza]");
            const std::string s = r->size() > 2 ? (*r)[2].value_or(std::string()) : "";
            if (!s.empty() && s != "F" && s != "C" && s != "S") throw std::runtime_error(id + ": la provenienza è F, C o S, non «" + s + "»");
            const Dato d{(*r)[0].value_or(std::string()), (*r)[1].value_or(std::string()), s.empty() ? ' ' : s[0]};
            const auto gia = std::find_if(v.dati.begin(), v.dati.end(), [&](const Dato& x) { return x.nome == d.nome; });
            if (gia != v.dati.end()) *gia = d;                                   // la voce corregge il foglio
            else v.dati.push_back(d);
        }
    if (const auto* a = t["viste"].as_array())
        for (const auto& q : *a) {
            const auto* r = q.as_table();
            if (!r) throw std::runtime_error(id + ": ogni vista è una tabella");
            Figurina f{str(*r, "tipo", true), str(*r, "che", false), str(*r, "come", false), str(*r, "testo", false), {}};
            if (std::find(Veduta::tipi().begin(), Veduta::tipi().end(), f.tipo) == Veduta::tipi().end()) throw std::runtime_error(id + ": non conosco la figura «" + f.tipo + "»");
            if (const auto* b = (*r)["segni"].as_array())
                for (const auto& z : *b) if (const auto* c = z.as_array(); c && c->size() == 3) f.segni.push_back({(*c)[0].value_or(0.0), (*c)[1].value_or(0.0), (*c)[2].value_or(std::string())});
            v.viste.push_back(std::move(f));
        }
    if (const auto* a = t["sezioni"].as_array())
        for (const auto& q : *a) {
            const auto* r = q.as_table();
            if (!r) throw std::runtime_error(id + ": ogni sezione è una tabella");
            v.sezioni.push_back({str(*r, "titolo", false), paragrafi(str(*r, "testo", true))});
        }
    for (const auto& [k, dove] : {std::pair{"fonti", &v.fonti}, std::pair{"vedi", &v.vedi}})
        if (const auto* a = t[k].as_array()) for (const auto& q : *a) dove->push_back(q.value_or(std::string()));
    return v;
}

Biblioteca Biblioteca::carica(const std::vector<std::string>& cartelle) {
    Biblioteca b;
    std::map<std::string, Voce> m;
    for (const auto& c : cartelle) {
        std::error_code e;
        std::vector<std::filesystem::path> nomi;
        for (const auto& f : std::filesystem::directory_iterator(c, e)) if (f.path().extension() == ".toml") nomi.push_back(f.path());
        std::sort(nomi.begin(), nomi.end());
        for (const auto& f : nomi) {
            const std::string id = f.stem().string();
            try {
                Voce v = Voce::da_testo(leggi_file(f.string()), id);
                v.dove = c, m[id] = std::move(v);
            } catch (const std::exception& x) { b.errori.push_back(f.filename().string() + ": " + x.what()); }
        }
    }
    for (auto& [k, v] : m) b.voci.push_back(std::move(v));
    auto cap = [](const Voce& v) { return std::find(capitoli().begin(), capitoli().end(), v.capitolo) - capitoli().begin(); };
    std::stable_sort(b.voci.begin(), b.voci.end(), [&](const Voce& a, const Voce& c) { return std::tuple(cap(a), a.ordine, minuscole(a.titolo)) < std::tuple(cap(c), c.ordine, minuscole(c.titolo)); });
    if (b.voci.empty()) {              // un libro bianco, ma un libro
        Voce v;
        v.id = "vuota", v.titolo = "Pagina bianca", v.capitolo = capitoli()[0], v.sezioni.push_back({"", {"Non si è trovata nessuna voce."}});
        for (const auto& e : b.errori) v.sezioni[0].testo.push_back(e);
        b.voci.push_back(v);
    }
    return b;
}
int Biblioteca::trova(const std::string& id) const {
    for (std::size_t i = 0; i < voci.size(); ++i) if (voci[i].id == id) return static_cast<int>(i);
    return -1;
}

// ---------------------------------------------------------------- il libro

Enciclopedia::Enciclopedia(const std::vector<std::string>& cartelle, const std::string& voce)
    : b_(Biblioteca::carica(cartelle)), cartelle_(cartelle), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")),
      testo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), quadro_(VISTA.w, VISTA.h) {
    libro(libro_);
    if (voce.empty() || !apri(voce)) apri(b_.voci[0].id), indice_ = voce.empty(), dita_ = quale_;
}

void Enciclopedia::volta() {
    Impulso i;
    i.t = t_, i.specie = Specie::carta, i.p = 0.35f, i.f = 300, i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

void Enciclopedia::figura(int k) {
    const auto& f = voce().viste;
    guasto_.clear(), v_.reset();
    if (f.empty()) { vista_ = 0, grande_ = false; return; }
    vista_ = (k % static_cast<int>(f.size()) + static_cast<int>(f.size())) % static_cast<int>(f.size());
    try {
        std::vector<std::string> foto;
        for (const auto& c : cartelle_) foto.push_back(c);
        v_ = std::make_unique<Veduta>(f[S(vista_)], foto);
    } catch (const std::exception& e) { guasto_ = e.what(); }
}

bool Enciclopedia::apri(const std::string& id, int vista) {
    const int k = b_.trova(id);
    if (k < 0) return false;
    quale_ = k, pagina_ = 0, indice_ = false, cerca_.clear();
    figura(vista), impagina(), volta();
    return true;
}

int Enciclopedia::dati_a_sinistra() const { return std::min(static_cast<int>(voce().dati.size()), (PAG_S.y + PAG_S.h - 10 - DATI_SU) / PASSO_DATI); }

void Enciclopedia::impagina() {        // il testo in righe, le righe in pagine: un titolo non resta mai solo in fondo
    std::vector<Riga> r;
    const Voce& v = voce();
    const int largo = DX1 - DX0;
    for (const auto& s : v.sezioni) {
        if (!s.titolo.empty()) { if (!r.empty()) r.push_back({2, "", "", ' '}); r.push_back({1, s.titolo, "", ' '}); }
        for (std::size_t i = 0; i < s.testo.size(); ++i) {
            for (const auto& q : a_capo(testo_, s.testo[i], largo)) r.push_back({0, q, "", ' '});
            if (i + 1 < s.testo.size()) r.push_back({2, "", "", ' '});
        }
    }
    if (const int n = dati_a_sinistra(); n < static_cast<int>(v.dati.size())) {
        r.push_back({2, "", "", ' '}), r.push_back({1, "Altri dati", "", ' '});
        for (std::size_t i = S(n); i < v.dati.size(); ++i) r.push_back({5, v.dati[i].nome, v.dati[i].valore, v.dati[i].segno});
    }
    if (!v.vedi.empty()) {
        r.push_back({2, "", "", ' '}), r.push_back({1, "Vedi anche", "", ' '});
        for (const auto& id : v.vedi) if (const int k = b_.trova(id); k >= 0) r.push_back({4, b_.voci[S(k)].titolo, id, ' '});
    }
    if (!v.fonti.empty()) {
        r.push_back({2, "", "", ' '}), r.push_back({1, "Fonti", "", ' '});
        for (const auto& s : v.fonti) { bool primo = true; for (const auto& q : a_capo(piccolo_, s, largo - 10)) r.push_back({3, q, primo ? "·" : "", ' '}), primo = false; }
    }
    static const int ALTE[]{14, 21, 7, 10, 14, 12};
    pagine_.assign(1, {});
    int y = TESTO_SU;
    for (std::size_t i = 0; i < r.size(); ++i) {
        const int h = ALTE[r[i].tipo], serve = r[i].tipo == 1 ? h + 28 : h;
        if (y + serve > TESTO_GIU) { pagine_.emplace_back(), y = TESTO_SU; }
        if (r[i].tipo == 2 && pagine_.back().empty()) continue;
        pagine_.back().push_back(r[i]), y += h;
    }
    pagina_ = std::clamp(pagina_, 0, pagine() - 1);
}

bool Enciclopedia::premi(Tasto k) {
    const int n = static_cast<int>(b_.voci.size());
    auto cap = [&](int v) { return std::find(capitoli().begin(), capitoli().end(), b_.voci[S(v)].capitolo) - capitoli().begin(); };
    if (indice_) {
        auto va = [&](int d) { for (int i = 0; i < n; ++i) { dita_ = (dita_ + d + n) % n; if (cerca_.empty() || minuscole(b_.voci[S(dita_)].titolo).find(minuscole(cerca_)) != std::string::npos) return; } };
        switch (k) {
            case Tasto::su: va(-1); break;
            case Tasto::giu: va(1); break;
            case Tasto::prima: case Tasto::capitolo_prima: { const auto c = cap(dita_); while (dita_ > 0 && cap(dita_) == c) --dita_; const auto d = cap(dita_); while (dita_ > 0 && cap(dita_ - 1) == d) --dita_; break; }
            case Tasto::dopo: case Tasto::capitolo: { const auto c = cap(dita_); int i = dita_; while (i < n && cap(i) == c) ++i; dita_ = i < n ? i : 0; break; }
            case Tasto::grande: apri(std::string(b_.voci[S(dita_)].id)); break;
            case Tasto::cancella: if (!cerca_.empty()) { while (cerca_.size() > 1 && (static_cast<unsigned char>(cerca_.back()) & 0xC0) == 0x80) cerca_.pop_back(); cerca_.pop_back(); } break;
            case Tasto::esci: if (!cerca_.empty()) { cerca_.clear(); break; } return false;
            default: break;
        }
        return true;
    }
    if (grande_) {
        switch (k) {
            case Tasto::esci: case Tasto::grande: grande_ = false; break;
            case Tasto::vista: case Tasto::dopo: figura(vista_ + 1); break;
            case Tasto::prima: figura(vista_ - 1); break;
            case Tasto::pezzo_prima: if (v_) v_->pezzo(-1); break;
            case Tasto::pezzo_dopo: if (v_) v_->pezzo(1); break;
            case Tasto::su: if (v_) v_->zoom(1.12); break;
            case Tasto::giu: if (v_) v_->zoom(1 / 1.12); break;
            default: break;
        }
        return true;
    }
    switch (k) {
        case Tasto::su: apri(std::string(b_.voci[S((quale_ + n - 1) % n)].id)); break;
        case Tasto::giu: apri(std::string(b_.voci[S((quale_ + 1) % n)].id)); break;
        case Tasto::prima: if (pagina_ > 0) --pagina_, volta(); break;
        case Tasto::dopo: if (pagina_ + 1 < pagine()) ++pagina_, volta(); break;
        case Tasto::capitolo: case Tasto::capitolo_prima: {
            const int m = static_cast<int>(capitoli().size());
            for (int d = 1; d <= m; ++d) {
                const int c = (static_cast<int>(cap(quale_)) + (k == Tasto::capitolo ? d : m - d)) % m;
                for (int i = 0; i < n; ++i) if (cap(i) == c) return apri(std::string(b_.voci[S(i)].id)), true;
            }
            break;
        }
        case Tasto::vista: figura(vista_ + 1); break;
        case Tasto::grande: if (v_) grande_ = true; break;
        case Tasto::pezzo_prima: if (v_) v_->pezzo(-1); break;
        case Tasto::pezzo_dopo: if (v_) v_->pezzo(1); break;
        case Tasto::indice: indice_ = true, dita_ = quale_, cerca_.clear(), volta(); break;
        case Tasto::cancella: break;
        case Tasto::esci: return false;
    }
    return true;
}

void Enciclopedia::scrivi(const std::string& s) {
    if (!indice_ || cerca_.size() + s.size() > 24) return;
    cerca_ += s;
    const std::string q = minuscole(cerca_);
    const int n = static_cast<int>(b_.voci.size());
    int meglio = -1;                   // prima chi comincia così, poi chi lo contiene
    for (int i = 0; i < n && meglio < 0; ++i) if (minuscole(b_.voci[S(i)].titolo).rfind(q, 0) == 0) meglio = i;
    for (int i = 0; i < n && meglio < 0; ++i) if (minuscole(b_.voci[S(i)].titolo).find(q) != std::string::npos) meglio = i;
    if (meglio >= 0) dita_ = meglio;
}

void Enciclopedia::clicca(int x, int y) {
    if (grande_) { if (v_ && v_->ha_pezzi()) v_->tocca(static_cast<double>(x) / LARGHEZZA_TELA, static_cast<double>(y) / ALTEZZA_TELA); return; }
    for (const auto& z : std::vector<Zona>(zone_))
        if (dentro(z.r, x, y)) {
            if (z.che == 0) { apri(z.id); return; }
            if (z.che == 1) { for (const auto& v : b_.voci) if (v.capitolo == z.id) { apri(std::string(v.id)); return; } return; }
            if (z.che == 2) { figura(vista_ + 1); return; }
            if (z.che == 3) { premi(z.id == "+" ? Tasto::dopo : Tasto::prima); return; }
        }
    if (!indice_ && dentro(VISTA, x, y) && v_ && v_->ha_pezzi()) v_->tocca(static_cast<double>(x - VISTA.x) / VISTA.w, static_cast<double>(y - VISTA.y) / VISTA.h);
}
void Enciclopedia::trascina(int x, int y, double dx, double dy) {
    if (!v_ || (!grande_ && (indice_ || !dentro(VISTA, x, y)))) return;
    v_->gira(-dx * 0.008, dy * 0.006), v_->sposta(-dx / LARGHEZZA_TELA, -dy / ALTEZZA_TELA);
}
void Enciclopedia::rotella(int x, int y, double d) {
    if (v_ && (grande_ || (!indice_ && dentro(VISTA, x, y)))) v_->zoom(std::pow(1.12, d));
    else premi(indice_ ? (d > 0 ? Tasto::su : Tasto::giu) : d > 0 ? Tasto::prima : Tasto::dopo);
}

void Enciclopedia::avanza(double dt) {
    t_ += dt;
    if (v_ && !indice_) v_->avanza(dt);
    // leggendo si sta in silenzio; la figura ingrandita si sente, ma dalla stanza accanto
    const QuadroSonoro* q = grande_ && v_ ? v_->suono() : nullptr;
    if (q) {
        suono_ = *q;
        for (auto& m : suono_.motori) { m.scarico *= 0.12f, m.scia *= 0.12f; for (auto& e : m.elica) e *= 0.12f; }
        for (auto& f : suono_.fili) for (auto& p : f.p) p *= 0.12f;
        for (auto& s : suono_.soffi) s.p *= 0.12f;
        for (auto& i : suono_.impulsi) i.p *= 0.12f;
        suono_.sordo = suono_.fischia = 0;
    } else suono_ = {}, suono_.t = t_, suono_.soffi.push_back({9001, Timbro::fronte, 0.03f, 48, 1, {}});
    for (auto& r : rumori_) r.t = suono_.t, suono_.impulsi.push_back(r);
    rumori_.clear();
}

// ---------------------------------------------------------------- il disegno

void Enciclopedia::linguette(Tela& t) {
    const auto& c = capitoli();
    const int passo = 912 / static_cast<int>(c.size());
    for (std::size_t i = 0; i < c.size(); ++i) {
        const int x = 26 + static_cast<int>(i) * passo, w = passo - 4;
        const bool qui = !indice_ && voce().capitolo == c[i], ha = std::any_of(b_.voci.begin(), b_.voci.end(), [&](const Voce& v) { return v.capitolo == c[i]; });
        const int su = qui ? 7 : 11;
        for (int y = su; y < 28; ++y)
            for (int q = x; q < x + w; ++q) {
                const int o = std::min(q - x, x + w - 1 - q);
                if (y - su + o < 3) continue;                                    // gli angoli smussati
                t.pixel(q, y, y - su + o == 3 || o == 0 || y == su ? CUOIO.in(1) : qui ? tono(TELA, 0.92, q, y) : tono(TELA, 0.66 + 0.05 * (trama(q / 3.0, y / 3.0, 710) - 0.5), q, y));
            }
        for (int q = x + 5; q < x + w - 5; ++q) for (int y = su + 2; y < su + 4; ++y) t.pixel(q, y, tono(TINTE[i % std::size(TINTE)], 0.55, q, y));      // il colore del capitolo
        piccolo_.disegna(t, x + w / 2, su + 7, c[i], qui ? NERO.in(0) : ha ? CUOIO.in(1) : TERRA.in(5), Allinea::centro);
        if (ha) zone_.push_back({{x, su, w, 28 - su}, 1, c[i]});
    }
}

void Enciclopedia::scrivi_titolo(Tela& t, int x, int y, const std::string& s, std::uint8_t col) const {   // a stampino, se ha tutte le lettere e ci sta
    const std::string m = maiuscole(s);
    bool ok = titolo_.misura(m) <= SX1 - SX0;
    for (char32_t c : decodifica_utf8(m)) ok &= c == U' ' || titolo_.ha(c);
    if (ok) titolo_.disegna(t, x, y, m, col);
    else medio_.disegna(t, x, y + 1, s, col);
}

void Enciclopedia::tavola(Tela& t) {   // la pagina di sinistra: la figura, la sua didascalia, i dati
    const Voce& v = voce();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    piccolo_.disegna(t, SX0, 34, v.occhiello, ROSSO.in(3));
    scrivi_titolo(t, SX0, 48, v.titolo, ink), t.linea_orizzontale(SX0, SX1, 67, grigio);
    t.cornice(VISTA.x - 3, VISTA.y - 3, VISTA.w + 6, VISTA.h + 6, CUOIO.in(1));
    for (int y = VISTA.y - 2; y < VISTA.y + VISTA.h + 2; ++y) for (int x = VISTA.x - 2; x < VISTA.x + VISTA.w + 2; ++x) if (!dentro(VISTA, x, y)) t.pixel(x, y, TELA.in(11));
    if (v_) {
        v_->disegna(quadro_, pal_);
        for (int y = 0; y < VISTA.h; ++y) std::memcpy(t.riga(VISTA.y + y) + VISTA.x, quadro_.riga(y), S(VISTA.w));
    } else {
        for (int y = VISTA.y; y < VISTA.y + VISTA.h; ++y) for (int x = VISTA.x; x < VISTA.x + VISTA.w; ++x) t.pixel(x, y, tono(TELA, 0.80, x, y));
        for (int q = 0; const auto& s : a_capo(testo_, guasto_, VISTA.w - 40)) testo_.disegna(t, VISTA.x + VISTA.w / 2, VISTA.y + 90 + 14 * q++, s, ROSSO.in(3), Allinea::centro);
    }
    int y = VISTA.y + VISTA.h + 7;
    if (!v.viste.empty()) {
        const std::string di = std::to_string(vista_ + 1) + "/" + std::to_string(v.viste.size());
        if (v.viste.size() > 1) piccolo_.disegna(t, SX1, y, "V  " + di, ROSSO.in(3), Allinea::destra), zone_.push_back({{SX1 - 34, y - 3, 36, 14}, 2, ""});
        const Tratto p = v_ ? v_->scelto() : Tratto{};
        const std::string s = p.nome.empty() ? v.viste[S(vista_)].testo : p.nome + ": " + p.riga;
        for (int q = 0; const auto& r : a_capo(piccolo_, s, SX1 - SX0 - 44)) if (q < 2) piccolo_.disegna(t, SX0, y + 10 * q++, r, p.nome.empty() ? CUOIO.in(1) : ROSSO.in(2));
    }
    if (!v.dati.empty()) t.linea_orizzontale(SX0, SX1, DATI_SU - 6, grigio);
    const int n = dati_a_sinistra();
    for (int i = 0; i < n; ++i) {
        const auto& d = v.dati[S(i)];
        y = DATI_SU + i * PASSO_DATI;
        const int a = piccolo_.disegna(t, SX0, y, d.nome, grigio), m = SX0 + 128;
        for (int x = a + 4; x < m - 4; x += 3) t.pixel(x, y + 7, TERRA.in(7));
        piccolo_.disegna(t, std::max(m, a + 6), y, taglia(piccolo_, d.valore, SX1 - 14 - std::max(m, a + 6)), ink);
        if (d.segno != ' ') piccolo_.disegna(t, SX1, y, std::string(1, d.segno), d.segno == 'F' ? VERDE.in(3) : d.segno == 'C' ? CIELO.in(2) : d.segno == 'M' ? ROSSO.in(3) : FUOCO.in(4), Allinea::destra);
    }
}

void Enciclopedia::pagina(Tela& t) {   // quella di destra
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    int y = TESTO_SU;
    for (const auto& r : pagine_[S(pagina_)]) {
        if (r.tipo == 0) testo_.disegna(t, DX0, y, r.a, ink), y += 14;
        else if (r.tipo == 1) medio_.disegna(t, DX0, y, r.a, ROSSO.in(2)), y += 21;
        else if (r.tipo == 2) y += 7;
        else if (r.tipo == 3) piccolo_.disegna(t, DX0, y, r.b, grigio), piccolo_.disegna(t, DX0 + 8, y, r.a, CUOIO.in(1)), y += 10;
        else if (r.tipo == 4) {
            const int a = testo_.disegna(t, DX0 + 10, y, r.a, CIELO.in(1));
            t.linea_orizzontale(DX0 + 10, a, y + 11, CIELO.in(4)), t.rettangolo_pieno(DX0 + 1, y + 3, 4, 4, CIELO.in(1)), zone_.push_back({{DX0, y - 2, a - DX0 + 4, 14}, 0, r.b}), y += 14;
        } else {
            piccolo_.disegna(t, DX0, y, r.a, grigio), piccolo_.disegna(t, DX0 + 140, y, taglia(piccolo_, r.b, DX1 - DX0 - 156), ink);
            if (r.segno != ' ') piccolo_.disegna(t, DX1, y, std::string(1, r.segno), r.segno == 'F' ? VERDE.in(3) : r.segno == 'C' ? CIELO.in(2) : r.segno == 'M' ? ROSSO.in(3) : FUOCO.in(4), Allinea::destra);
            y += 12;
        }
    }
    const int cx = (DX0 + DX1) / 2, py = PAG_D.y + PAG_D.h - 14;
    if (pagine() > 1) {
        piccolo_.disegna(t, cx, py, std::to_string(pagina_ + 1) + " di " + std::to_string(pagine()), grigio, Allinea::centro);
        auto freccia = [&](int x, int d) { for (int j = 0; j < 5; ++j) t.linea_verticale(x + d * j, py + 3 - (4 - j), py + 3 + (4 - j), ROSSO.in(3)); zone_.push_back({{x - 10, py - 8, 22, 20}, 3, d > 0 ? "+" : "-"}); };
        if (pagina_ > 0) freccia(cx - 34, -1);
        if (pagina_ + 1 < pagine()) freccia(cx + 34, 1);
    }
}

void Enciclopedia::pagina_indice(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    titolo_.disegna(t, SX0, 42, "INDICE", ink);
    testo_.disegna(t, SX0 + 100, 45, cerca_.empty() ? "scrivete per cercare" : cerca_ + (std::fmod(t_, 0.8) < 0.4 ? "_" : ""), cerca_.empty() ? grigio : ROSSO.in(3));
    t.linea_orizzontale(SX0, SX1, 64, grigio);
    piccolo_.disegna(t, DX1, 48, std::to_string(b_.voci.size()) + " voci", grigio, Allinea::destra), t.linea_orizzontale(DX0, DX1, 64, grigio);
    // quattro colonne; se le voci sono tante, più fogli: si mostra quello dove sta il dito
    struct Casella { int foglio, colonna, y; };
    constexpr int SU = 74, GIU = 504;
    std::vector<Casella> dove(b_.voci.size()), teste(b_.voci.size(), {-1, 0, 0});
    int foglio = 0, col = 0, y = SU;
    auto oltre = [&] { y = SU; if (++col == 4) col = 0, ++foglio; };
    for (std::size_t i = 0; i < b_.voci.size(); ++i) {
        if (i == 0 || b_.voci[i].capitolo != b_.voci[i - 1].capitolo) {
            if (y > SU) y += 8;
            if (y + 34 > GIU) oltre();
            teste[i] = {foglio, col, y}, y += 18;
        }
        if (y + 13 > GIU) oltre();
        dove[i] = {foglio, col, y}, y += 13;
    }
    static const int X[]{SX0, SX0 + 214, DX0, DX0 + 214};
    const int qui = dove[S(dita_)].foglio;
    const std::string q = minuscole(cerca_);
    for (std::size_t i = 0; i < b_.voci.size(); ++i) {
        const auto& v = b_.voci[i];
        if (const auto& h = teste[i]; h.foglio == qui) medio_.disegna(t, X[h.colonna], h.y, v.capitolo, ROSSO.in(2)), t.linea_orizzontale(X[h.colonna], X[h.colonna] + 200, h.y + 15, TERRA.in(7));
        const auto& p = dove[i];
        if (p.foglio != qui) continue;
        const bool trovata = q.empty() || minuscole(v.titolo).find(q) != std::string::npos, scelta = static_cast<int>(i) == dita_;
        if (scelta) t.rettangolo_pieno(X[p.colonna] - 4, p.y - 2, 206, 13, OCRA.in(8));
        testo_.disegna(t, X[p.colonna], p.y, taglia(testo_, v.titolo, 198), !trovata ? TERRA.in(7) : scelta ? ROSSO.in(2) : ink);
        zone_.push_back({{X[p.colonna] - 4, p.y - 2, 206, 13}, 0, v.id});
    }
}

void Enciclopedia::disegna(Tela& t) {
    zone_.clear();
    const std::uint8_t chiaro = TELA.in(9);
    if (grande_ && v_) {
        v_->disegna(t, pal_);
        const Tratto p = v_->scelto();
        const std::string s = p.nome.empty() ? voce().viste[S(vista_)].testo : p.nome + ": " + p.riga;
        const auto righe = a_capo(testo_, s, 560);
        int m = std::min(SX1 - SX0, titolo_.misura(maiuscole(voce().titolo)));
        for (const auto& r : righe) m = std::max(m, testo_.misura(r));
        const int h = 26 + 14 * static_cast<int>(righe.size()), y = ALTEZZA_TELA - h - 12;
        if (!v_->sola_grande()) {      // nella cabina il cartiglio coprirebbe gli strumenti
            foglio_bianco(t, {12, y, m + 20, h}, 0.90, 720), scrivi_titolo(t, 22, y + 6, voce().titolo, NERO.in(1));
            for (int q = 0; const auto& r : righe) testo_.disegna(t, 22, y + 25 + 14 * q++, r, p.nome.empty() ? CUOIO.in(1) : ROSSO.in(2));
        }
        const std::string aiuto = std::string(voce().viste.size() > 1 ? "V  un'altra figura    " : "") + (v_->girevole() ? "mouse  gira    rotella  avvicina    " : v_->figurina().tipo == "foto" ? "rotella  avvicina    mouse  sposta    " : "") + (v_->ha_pezzi() ? "virgola, punto  i pezzi    " : "") + "Invio  torna al libro";
        const int w = piccolo_.misura(aiuto) + 12;
        t.rettangolo_pieno(LARGHEZZA_TELA - w - 8, 8, w, 13, NERO.in(1)), piccolo_.disegna(t, LARGHEZZA_TELA - w - 2, 11, aiuto, chiaro);
        return;
    }
    for (int y = 0; y < ALTEZZA_TELA; ++y) std::memcpy(t.riga(y), libro_.riga(y), S(LARGHEZZA_TELA));
    linguette(t);
    if (indice_) pagina_indice(t);
    else tavola(t), pagina(t);
    piccolo_.disegna(t, LARGHEZZA_TELA / 2, 531, indice_ ? "frecce  scelgono    Invio  apre    lettere  cercano    Esc  chiude il libro"
                                                       : dati::accese().empty() ? "su, giù  altra voce    destra, sinistra  pagina    Tab  capitolo    V  altra figura    Invio  ingrandisce    I  indice    F1  chiude        F fonte   C calcolo   S stima" : "su, giù  altra voce    destra, sinistra  pagina    Tab  capitolo    V  altra figura    Invio  ingrandisce    I  indice    F1  chiude        F fonte   C calcolo   S stima   M mod", chiaro, Allinea::centro);
}

}  // namespace kots
