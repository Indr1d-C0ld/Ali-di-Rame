#include "leve.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include <toml.hpp>

#include "nucleo/scenario.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
std::size_t I(Funzione f) { return static_cast<std::size_t>(f); }
struct Voce { const char *chiave, *dicitura, *spiega; };
constexpr Voce VOCI[]{
    {"rollio", "barra a destra e a sinistra", "gli alettoni, coi loro cavi e le squadrette"},
    {"beccheggio", "barra avanti e indietro", "l'equilibratore: indietro il muso sale"},
    {"imbardata", "pedaliera", "il timone; a terra anche il pattino"},
    {"manetta", "manetta del gas", "sul rotativo aria e benzina insieme"},
    {"guarda_x", "testa di lato", "da una spalla all'altra"},
    {"guarda_y", "testa su e giù", "l'ala sopra, gli strumenti sotto"},
    {"fuoco", "mitragliatrici", "il cavo Bowden dal grilletto al sincronizzatore"},
    {"bomba", "bombe o razzi", "la leva accanto al sedile, o il contatto elettrico dei Le Prieur"},
    {"taglia", "togli contatto", "il pulsante sulla barra che spegne l'accensione finché lo si tiene"},
    {"piu_gas", "avanti la manetta", "per chi non ha una leva"},
    {"meno_gas", "indietro la manetta", "per chi non ha una leva"},
    {"dietro", "guarda dietro", "chi vi segue sta sempre lì"},
    {"sinistra", "guarda a sinistra", "oltre il bordo della cabina"},
    {"destra", "guarda a destra", "oltre il bordo della cabina"},
    {"sopra", "guarda in alto", "nel sole, o nell'apertura dell'ala"},
    {"strumenti", "guarda gli strumenti", "giù, dentro la cabina"},
    {"motore", "contatto, poi via i tacchi", "si chiamano gli avieri"},
    {"vista", "cambia vista", "da fuori, di fianco, dalla cabina, verso il bersaglio"},
    {"ginocchio", "carta sul ginocchio", "la rotta a matita"},
    {"automatico", "pilota automatico", "quello che allora non c'era"},
    {"rientro", "si torna a casa", "l'automatico riporta al campo e atterra"},
    {"svelto", "tempo più svelto", "per i tratti di viaggio"},
    {"lento", "tempo più lento", "fino al tempo vero"},
    {"numeri", "numeri sullo schermo", "velocità, quota, giri"},
    {"aiuto", "elenco dei tasti", "si accende e si spegne"},
    {"rapporto", "rapporto di volo", "com'è andata fin qui"},
    {"ordini", "torna agli ordini", "il volo si interrompe"},
    {"posto", "cambia posto", "dalla barra alle armi degli altri, e ritorno"},
    {"lampada", "lampada sugli strumenti", "di notte: accesa si leggono, spenta si vede meglio fuori"},
    {"un_motore", "una manetta alla volta", "sul trimotore: comandi a un motore solo. Dall'osservatore: il moschetto"},
    {"fari", "luci d'atterraggio", "due fari sotto l'ala, per vedere il prato; si vedono anche da sotto"},
    {"paracadute", "ci si lancia", "due volte di fila. Solo dove c'è il Tubus: gli italiani non l'avevano"},
    {"persiane_chiudi", "chiudi le persiane", "sullo SPAD, con l'acqua fredda. Sul Camel: miscela più povera"},
    {"persiane_apri", "apri le persiane", "con l'acqua calda. Sul Camel: miscela più ricca"},
    {"serbatoio_via", "via il serbatoio", "due volte di fila. Sullo SPAD la pancia si butta, se brucia"},
    {"gesti", "segnali alla pattuglia", "le ali che dondolano, il braccio fuori dalla cabina. Aperta la lavagna, il cappello sceglie"},
};
static_assert(std::size(VOCI) == static_cast<std::size_t>(FUNZIONI));
std::string minuscolo(std::string s) {
    for (char& c : s) c = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c;
    return s;
}
const std::pair<const char*, int> VERSI[]{{"su", 1}, {"destra", 2}, {"giù", 4}, {"sinistra", 8}};

Presa presa_da(const std::string& s, const std::string& dove) {   // «asse 3», «asse 6 +», «tasto 1», «cappello 1 su»: si conta da uno, come sull'apparecchio
    std::istringstream in(s);
    std::string che, verso;
    int n = 0;
    in >> che >> n >> verso;
    Presa p;
    if (n < 1 || n > 64) throw std::runtime_error(dove + ": non capisco il comando «" + s + "»");
    p.n = n - 1;
    if (che == "asse") p.che = Presa::Che::asse, p.verso = verso == "-" ? -1 : 1;
    else if (che == "tasto") p.che = Presa::Che::tasto;
    else if (che == "cappello") {
        p.che = Presa::Che::cappello;
        for (const auto& [k, v] : VERSI) if (verso == k) p.verso = v;
        if (!p.verso) throw std::runtime_error(dove + ": manca il verso in «" + s + "»");
    } else throw std::runtime_error(dove + ": non capisco il comando «" + s + "»");
    return p;
}
std::string scritta(const Presa& p) {
    const std::string n = std::to_string(p.n + 1);
    if (p.che == Presa::Che::asse) return "asse " + n + (p.verso < 0 ? " -" : " +");
    if (p.che == Presa::Che::tasto) return "tasto " + n;
    if (p.che == Presa::Che::cappello) for (const auto& [k, v] : VERSI) if (v == p.verso) return "cappello " + n + " " + k;
    return "";
}
double grezzo(const Periferica& p, const Presa& d) {
    if (d.che != Presa::Che::asse || d.n >= static_cast<int>(p.assi.size())) return 0;
    return p.assi[S(d.n)];
}
bool giu(const Periferica& p, const Presa& d) {
    switch (d.che) {
        case Presa::Che::tasto: return d.n < static_cast<int>(p.tasti.size()) && p.tasti[S(d.n)];
        case Presa::Che::cappello: return d.n < static_cast<int>(p.cappelli.size()) && (p.cappelli[S(d.n)] & d.verso);
        case Presa::Che::asse: return grezzo(p, d) * d.verso > 0.5;      // un grilletto analogico, o una leva spinta in fondo
        default: return false;
    }
}
std::string virgolette(const std::string& s) {
    std::string r = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') r += '\\';
        if (static_cast<unsigned char>(c) >= 32) r += c;
    }
    return r + "\"";
}
std::string numero(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.4g", v);
    std::string s = b;
    if (s.find_first_of(".e") == std::string::npos) s += ".0";
    return s;
}
}  // namespace

const char* chiave(Funzione f) { return VOCI[I(f)].chiave; }
const char* dicitura(Funzione f) { return VOCI[I(f)].dicitura; }
const char* spiega(Funzione f) { return VOCI[I(f)].spiega; }

double Asse::leggi(double g) const {
    double x = g >= centro ? (g - centro) / std::max(1e-6, massimo - centro) : (g - centro) / std::max(1e-6, centro - minimo);
    const double a = std::abs(x);
    if (a <= zona) return 0;
    const double u = std::min(1.0, (a - zona) / std::max(1e-6, (1 - zona) * std::clamp(corsa, 0.2, 1.0)));
    return (x < 0 ? -1 : 1) * ((1 - curva) * u + curva * u * u * u) * (da.verso < 0 ? -1 : 1);
}
double Asse::leva(double g) const {
    const double x = std::clamp((g - minimo) / std::max(1e-6, massimo - minimo), 0.0, 1.0), y = da.verso < 0 ? 1 - x : x;
    return std::clamp((y - zona) / std::max(1e-6, 1 - 2 * zona), 0.0, 1.0);      // i due fondi corsa si raggiungono sempre
}

Profilo Profilo::leggi_file(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error(percorso + ": non si apre");
    std::stringstream s;
    s << f.rdbuf();
    Profilo p = da_testo(s.str(), percorso);
    p.file = percorso;
    return p;
}

Profilo Profilo::da_testo(const std::string& toml_, const std::string& dove) {
    toml::table t;
    try {
        t = toml::parse(toml_);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(dove + ": " + std::string(e.description()));
    }
    Profilo p;
    p.nome = t["nome"].value_or(std::string());
    if (p.nome.empty()) throw std::runtime_error(dove + ": manca il nome");
    p.nota = t["nota"].value_or(std::string()), p.pad = t["pad"].value_or(false), p.provato = t["provato"].value_or(false), p.sagoma = t["sagoma"].value_or(std::string("leva"));
    p.vibra = std::clamp(t["vibrazione"].value_or(0.7), 0.0, 1.0);
    if (const auto* v = t["usb"].as_array())
        for (const auto& e : *v) {
            unsigned a = 0, b = 0;
            if (std::sscanf(e.value_or(std::string()).c_str(), "%4x:%4x", &a, &b) == 2) p.usb.emplace_back(static_cast<std::uint16_t>(a), static_cast<std::uint16_t>(b));
        }
    if (const auto* v = t["parole"].as_array())
        for (const auto& e : *v) if (const std::string s = minuscolo(e.value_or(std::string())); !s.empty()) p.parole.push_back(s);
    if (const auto* a = t["assi"].as_table())
        for (int i = 0; i < ASSI_DI_VOLO; ++i)
            if (const auto* q = (*a)[VOCI[i].chiave].as_table()) {
                Asse& x = p.assi[S(i)];
                if (const auto s = (*q)["da"].value<std::string>()) x.da = presa_da(*s, dove);
                if (const auto s = (*q)["contro"].value<std::string>()) x.contro = presa_da(*s, dove);
                x.minimo = (*q)["minimo"].value_or(x.minimo), x.centro = (*q)["centro"].value_or(x.centro), x.massimo = (*q)["massimo"].value_or(x.massimo);
                x.zona = std::clamp((*q)["zona"].value_or(x.zona), 0.0, 0.5), x.curva = std::clamp((*q)["curva"].value_or(x.curva), 0.0, 1.0), x.corsa = std::clamp((*q)["corsa"].value_or(x.corsa), 0.2, 1.0);
                if (!(x.minimo < x.centro && x.centro < x.massimo)) throw std::runtime_error(dove + ": la calibrazione di «" + VOCI[i].chiave + "» non torna");
            }
    if (const auto* a = t["tasti"].as_table())
        for (int i = ASSI_DI_VOLO; i < FUNZIONI; ++i) {
            const auto v = (*a)[VOCI[i].chiave];
            if (const auto s = v.value<std::string>()) p.tasti[S(i)].push_back(presa_da(*s, dove));
            else if (const auto* e = v.as_array()) for (const auto& q : *e) p.tasti[S(i)].push_back(presa_da(q.value_or(std::string()), dove));
        }
    if (const auto* a = t["nomi"].as_table())
        for (const auto& [k, v] : *a) if (const int n = std::atoi(std::string(k.str()).c_str()); n > 0) p.nomi[n - 1] = v.value_or(std::string());
    return p;
}

std::string Profilo::testo() const {
    std::ostringstream o;
    o << "# Profilo dei comandi. Si scrive a mano o dal gioco (F2). Assi e tasti si contano da uno, come sull'apparecchio.\n";
    o << "nome = " << virgolette(nome) << "\n";
    if (!nota.empty()) o << "nota = " << virgolette(nota) << "\n";
    o << "pad = " << (pad ? "true" : "false") << "\nprovato = " << (provato ? "true" : "false") << "\nsagoma = " << virgolette(sagoma) << "\nvibrazione = " << numero(vibra) << "\nusb = [";
    for (std::size_t i = 0; i < usb.size(); ++i) {
        char b[16];
        std::snprintf(b, sizeof b, "%04x:%04x", usb[i].first, usb[i].second);
        o << (i ? ", " : "") << '"' << b << '"';
    }
    o << "]\nparole = [";
    for (std::size_t i = 0; i < parole.size(); ++i) o << (i ? ", " : "") << virgolette(parole[i]);
    o << "]\n\n[assi]\n";
    for (int i = 0; i < ASSI_DI_VOLO; ++i) {
        const Asse& x = assi[S(i)];
        if (x.da.che == Presa::Che::niente) continue;
        o << VOCI[i].chiave << " = { da = \"" << scritta(x.da) << '"';
        if (x.contro.che != Presa::Che::niente) o << ", contro = \"" << scritta(x.contro) << '"';
        o << ", minimo = " << numero(x.minimo) << ", centro = " << numero(x.centro) << ", massimo = " << numero(x.massimo) << ", zona = " << numero(x.zona) << ", curva = " << numero(x.curva) << ", corsa = " << numero(x.corsa) << " }\n";
    }
    o << "\n[tasti]\n";
    for (int i = ASSI_DI_VOLO; i < FUNZIONI; ++i) {
        if (tasti[S(i)].empty()) continue;
        o << VOCI[i].chiave << " = [";
        for (std::size_t k = 0; k < tasti[S(i)].size(); ++k) o << (k ? ", " : "") << '"' << scritta(tasti[S(i)][k]) << '"';
        o << "]\n";
    }
    if (!nomi.empty()) {
        o << "\n[nomi]\n";
        for (const auto& [k, v] : nomi) o << k + 1 << " = " << virgolette(v) << "\n";
    }
    return o.str();
}

bool Profilo::salva(const std::string& percorso) const {      // prima accanto, poi al suo posto: un file a metà non resta mai
    const std::string prova = percorso + ".nuovo";
    {
        std::ofstream f(prova, std::ios::binary);
        f << testo();
        if (!f.flush()) return false;
    }
    std::error_code e;
    std::filesystem::rename(prova, percorso, e);
    return !e;
}

int Profilo::adatto(const Periferica& p) const {
    if (pad != (p.tipo == Periferica::Tipo::pad)) return 0;
    int v = 0;
    for (const auto& [a, b] : usb) if (a == p.casa && b == p.prodotto) v = 100;
    const std::string n = minuscolo(p.nome);
    for (const auto& s : parole) if (n.find(s) != std::string::npos) v = std::max(v, 40 + static_cast<int>(s.size()));
    if (pad && !p.marca.empty()) for (const auto& s : parole) if (s == p.marca) v = std::max(v, 60);
    if (!v && parole.empty() && usb.empty()) v = 1;            // il profilo generico
    return v ? v * 2 + (di_serie ? 0 : 1) : 0;                 // a parità, quello che ha salvato chi gioca
}

void Profilo::assegna(Funzione f, Presa p) {
    if (static_cast<int>(f) < ASSI_DI_VOLO) {
        for (auto& a : assi) if (a.da.che == p.che && a.da.n == p.n) a = Asse{};
        for (auto& v : tasti) std::erase_if(v, [&](const Presa& q) { return q.che == Presa::Che::asse && q.n == p.n; });
        assi[I(f)].da = p, assi[I(f)].contro = {};
        return;
    }
    for (auto& v : tasti) std::erase(v, p);
    if (p.che == Presa::Che::asse) for (auto& a : assi) if (a.da.n == p.n && a.da.che == p.che) a = Asse{};
    tasti[I(f)] = {p};
}
void Profilo::togli(Funzione f) {
    if (static_cast<int>(f) < ASSI_DI_VOLO) assi[I(f)] = Asse{};
    else tasti[I(f)].clear();
}

std::string Profilo::nome_presa(const Presa& p, const std::string& marca) const {
    static const std::pair<const char*, const char*> PADS[]{{"A", "croce"}, {"B", "cerchio"}, {"X", "quadrato"}, {"Y", "triangolo"}, {"Back", "Share"}, {"Guida", "PS"}, {"Start", "Options"}, {"leva sinistra premuta", "L3"}, {"leva destra premuta", "R3"},
        {"LB", "L1"}, {"RB", "R1"}, {"freccia su", "freccia su"}, {"freccia giù", "freccia giù"}, {"freccia sinistra", "freccia sinistra"}, {"freccia destra", "freccia destra"}};
    static const std::pair<const char*, const char*> LEVE[]{{"leva sinistra, di lato", "leva sinistra, di lato"}, {"leva sinistra, su e giù", "leva sinistra, su e giù"}, {"leva destra, di lato", "leva destra, di lato"}, {"leva destra, su e giù", "leva destra, su e giù"}, {"LT", "L2"}, {"RT", "R2"}};
    const bool sony = marca == "playstation" || (marca.empty() && sagoma == "playstation");
    switch (p.che) {
        case Presa::Che::niente: return "";
        case Presa::Che::cappello: for (const auto& [k, v] : VERSI) if (v == p.verso) return std::string("cappello ") + k; return "cappello";
        case Presa::Che::tasto:
            if (pad && p.n < static_cast<int>(std::size(PADS))) return sony ? PADS[p.n].second : PADS[p.n].first;
            if (const auto i = nomi.find(p.n); i != nomi.end() && !i->second.empty()) return i->second + " (" + std::to_string(p.n + 1) + ")";
            return "pulsante " + std::to_string(p.n + 1);
        case Presa::Che::asse:
            if (pad && p.n < static_cast<int>(std::size(LEVE))) return sony ? LEVE[p.n].second : LEVE[p.n].first;
            return "asse " + std::to_string(p.n + 1);
    }
    return "";
}
std::string Profilo::presa_di(Funzione f, const std::string& marca) const {
    if (static_cast<int>(f) < ASSI_DI_VOLO) {
        const Asse& a = assi[I(f)];
        std::string s = nome_presa(a.da, marca);
        if (a.contro.che != Presa::Che::niente) s = nome_presa(a.contro, marca) + " e " + s;
        return s;
    }
    std::string s;
    for (const auto& p : tasti[I(f)]) s += (s.empty() ? "" : ", ") + nome_presa(p, marca);
    return s;
}

// ---------------------------------------------------------------- tutte insieme

Leve::Leve(const std::string& di_serie, const std::string& mie) : mie_(mie) {
    for (int k = 0; k < 2; ++k) {
        const std::string& dove = k ? mie : di_serie;
        std::error_code e;
        if (dove.empty() || !std::filesystem::is_directory(dove, e)) continue;
        std::vector<std::string> nomi;
        for (const auto& f : std::filesystem::directory_iterator(dove, e)) if (f.path().extension() == ".toml") nomi.push_back(f.path().string());
        std::sort(nomi.begin(), nomi.end());
        for (const auto& n : nomi) try {
            libreria_.push_back(Profilo::leggi_file(n)), libreria_.back().di_serie = !k;
        } catch (const std::exception& x) {
            errori.push_back(x.what());
        }
    }
    if (std::ifstream f(std::filesystem::path(mie) / "scelte.txt"); !mie.empty() && f)
        for (std::string r; std::getline(f, r);) if (const auto i = r.find('|'); i != std::string::npos) scelte_[r.substr(i + 1)] = r.substr(0, i);
    if (libreria_.empty()) throw std::runtime_error(di_serie + ": nessun profilo di comandi");
}

void Leve::aggiorna(const std::vector<Periferica>& ora) {
    std::erase_if(attaccate_, [&](const Attaccata& a) { return std::none_of(ora.begin(), ora.end(), [&](const Periferica& p) { return p.id == a.p.id; }); });
    for (const auto& p : ora) {
        const auto i = std::find_if(attaccate_.begin(), attaccate_.end(), [&](const Attaccata& a) { return a.p.id == p.id; });
        if (i != attaccate_.end()) {
            i->p = p;
            continue;
        }
        const Profilo* meglio = &libreria_.front();
        int v = -1;
        for (const auto& q : libreria_) if (const int w = q.adatto(p); w > v) v = w, meglio = &q;
        if (const auto sua = scelte_.find(chi_e(p)); sua != scelte_.end())      // l'ultimo che si è scelto per lui, se c'è ancora
            for (const auto& q : libreria_) if (std::filesystem::path(q.file).filename() == sua->second) meglio = &q;
        attaccate_.push_back({p, *meglio, p.assi, false});
        manetta_vista_ = -1, manetta_viva_ = false;
    }
    premute_.clear();
    prima_ = tenute_, tenute_.fill(false);
    for (const auto& a : attaccate_)
        for (int f = ASSI_DI_VOLO; f < FUNZIONI; ++f)
            for (const auto& q : a.profilo.tasti[S(f)]) tenute_[S(f)] = tenute_[S(f)] || giu(a.p, q);
    for (int f = ASSI_DI_VOLO; f < FUNZIONI; ++f) if (tenute_[S(f)] && !prima_[S(f)]) premute_.push_back(static_cast<Funzione>(f));
}

bool Leve::tenuta(Funzione f) const { return tenute_[I(f)]; }

void Leve::in(Tasti& t) {
    double v[ASSI_DI_VOLO]{}, gas = -1;
    for (const auto& a : attaccate_)
        for (int f = 0; f < ASSI_DI_VOLO; ++f) {
            const Asse& x = a.profilo.assi[S(f)];
            if (x.da.che != Presa::Che::asse || x.da.n >= static_cast<int>(a.p.assi.size())) continue;
            if (f == static_cast<int>(Funzione::manetta)) {
                gas = std::max(gas, x.leva(grezzo(a.p, x.da)));
                continue;
            }
            double q = 0;
            if (x.contro.che == Presa::Che::asse) {      // due mezzi assi: ciascuno va da zero a uno
                const auto meta = [&](const Presa& d) { Asse m = x; m.da.verso = 1, m.minimo = -1, m.centro = 0, m.massimo = 1; return std::max(0.0, m.leggi(grezzo(a.p, d) * d.verso)); };
                q = meta(x.da) - meta(x.contro);
            } else q = x.leggi(grezzo(a.p, x.da));
            if (std::abs(q) > std::abs(v[f])) v[f] = q;
        }
    auto prendi = [&](double& dove, double q) { if (std::abs(q) > std::abs(dove)) dove = q, t.diretta = true; };
    const bool tasti = t.rollio != 0 || t.beccheggio != 0 || t.imbardata != 0;
    prendi(t.rollio, v[0]), prendi(t.beccheggio, v[1]), prendi(t.imbardata, v[2]);
    if (!tasti && !attaccate_.empty()) t.diretta = true;       // anche il ritorno al centro è quello della leva vera
    if (tenuta(Funzione::piu_gas)) t.manetta = 1;
    if (tenuta(Funzione::meno_gas)) t.manetta = -1;
    if (gas >= 0) {                                            // all'inizio la leva sta dove sta: comanda da quando la si muove
        if (manetta_vista_ < 0) manetta_vista_ = gas;
        if (std::abs(gas - manetta_vista_) > 0.03) manetta_viva_ = true;
        if (t.manetta != 0) manetta_viva_ = false, manetta_vista_ = gas;
        if (manetta_viva_) t.manetta_a = gas;
    }
    t.fuoco |= tenuta(Funzione::fuoco), t.bomba |= tenuta(Funzione::bomba), t.taglia |= tenuta(Funzione::taglia);
    const double gx = (tenuta(Funzione::sinistra) ? 1.0 : 0.0) - (tenuta(Funzione::destra) ? 1.0 : 0.0) - v[4];
    if (std::abs(gx) > std::abs(t.guarda_x)) t.guarda_x = gx;
    if (std::abs(v[5]) > std::abs(t.guarda_y)) t.guarda_y = v[5] > 0 ? 0.6 * v[5] : 0.62 * v[5];
    if (tenuta(Funzione::dietro)) t.guarda_x = 2.1;
    if (tenuta(Funzione::sopra)) t.guarda_y = 0.6;
    if (tenuta(Funzione::strumenti)) t.guarda_y = -0.62;
}

void Leve::profilo(int quale, int di_libreria) {
    if (quale < 0 || quale >= static_cast<int>(attaccate_.size()) || di_libreria < 0 || di_libreria >= static_cast<int>(libreria_.size())) return;
    attaccate_[S(quale)].profilo = libreria_[S(di_libreria)], manetta_vista_ = -1, manetta_viva_ = false;
}

std::string Leve::chi_e(const Periferica& p) {
    char b[16];
    std::snprintf(b, sizeof b, "%04x:%04x", p.casa, p.prodotto);
    return p.casa || p.prodotto ? std::string(b) : minuscolo(p.nome);
}
void Leve::ricorda(const Periferica& p, const std::string& file) {
    scelte_[chi_e(p)] = std::filesystem::path(file).filename().string();
    if (mie_.empty()) return;
    std::error_code e;
    std::filesystem::create_directories(mie_, e);
    std::ofstream f(std::filesystem::path(mie_) / "scelte.txt", std::ios::binary);
    for (const auto& [k, v] : scelte_) if (!v.empty()) f << v << '|' << k << '\n';
}
std::string Leve::libero(const std::string& nome) const {
    const std::string base = (std::filesystem::path(mie_) / ("mio_" + nome_file(nome))).string();
    std::error_code e;
    std::string f = base + ".toml";
    for (int n = 2; std::filesystem::exists(f, e) && n < 1000; ++n) f = base + "_" + std::to_string(n) + ".toml";
    return f;
}
std::string Leve::nome_nuovo(std::string nome) const {
    const std::string base = nome;
    for (int n = 2; std::any_of(libreria_.begin(), libreria_.end(), [&](const Profilo& p) { return p.nome == nome; }); ++n) nome = base + " " + std::to_string(n);
    return nome;
}
int Leve::in_uso(int quale) const {
    if (quale < 0 || quale >= static_cast<int>(attaccate_.size())) return -1;
    for (int i = 0; i < static_cast<int>(libreria_.size()); ++i) if (libreria_[S(i)].file == attaccate_[S(quale)].profilo.file) return i;
    return -1;
}

std::string Leve::salva(int quale) {
    if (quale < 0 || quale >= static_cast<int>(attaccate_.size()) || mie_.empty()) return "";
    auto& a = attaccate_[S(quale)];
    if (in_uso(quale) < 0 || a.profilo.di_serie) {         // quello del gioco non si tocca: se ne fa una copia propria
        Profilo p = a.profilo;
        p.di_serie = false, p.usb = {{a.p.casa, a.p.prodotto}}, p.pad = a.p.tipo == Periferica::Tipo::pad;
        if (a.p.casa == 0 && a.p.prodotto == 0) p.usb.clear(), p.parole = {minuscolo(a.p.nome)};
        if (p.nome.find("(mio)") == std::string::npos) p.nome += " (mio)";
        p.nome = nome_nuovo(p.nome);
        std::error_code e;
        std::filesystem::create_directories(mie_, e);
        p.file = libero(p.nome);
        if (!p.salva(p.file)) return "";
        libreria_.push_back(p), a.profilo = p;
    } else {
        if (!a.profilo.salva(a.profilo.file)) return "";
        libreria_[S(in_uso(quale))] = a.profilo;
    }
    ricorda(a.p, a.profilo.file);
    return a.profilo.file;
}

int Leve::crea(int da, const std::string& nome, int quale) {
    if (mie_.empty() || nome.empty() || da >= static_cast<int>(libreria_.size())) return -1;
    const Attaccata* a = quale >= 0 && quale < static_cast<int>(attaccate_.size()) ? &attaccate_[S(quale)] : nullptr;
    Profilo p;
    if (da >= 0) p = libreria_[S(da)];
    else {
        p.nota = "Fatto da voi, cominciando da niente.", p.vibra = 0;
        if (a) p.pad = a->p.tipo == Periferica::Tipo::pad, p.sagoma = p.pad ? "xbox" : "leva";
    }
    p.nome = nome_nuovo(nome), p.di_serie = false, p.provato = false;
    if (a && p.pad == (a->p.tipo == Periferica::Tipo::pad)) {
        p.usb.clear(), p.parole.clear();
        if (a->p.casa || a->p.prodotto) p.usb = {{a->p.casa, a->p.prodotto}};
        else p.parole = {minuscolo(a->p.nome)};
    } else a = nullptr;
    if (p.usb.empty() && p.parole.empty()) p.parole = {minuscolo(p.nome)};     // un profilo senza un padrone varrebbe per tutti
    std::error_code e;
    std::filesystem::create_directories(mie_, e);
    p.file = libero(p.nome);
    if (!p.salva(p.file)) return -1;
    libreria_.push_back(p);
    const int k = static_cast<int>(libreria_.size()) - 1;
    if (a) scegli(quale, k);
    return k;
}
bool Leve::rinomina(int k, const std::string& nome) {
    if (k < 0 || k >= static_cast<int>(libreria_.size()) || libreria_[S(k)].di_serie || nome.empty()) return false;
    Profilo p = libreria_[S(k)];
    if (nome == p.nome) return true;
    p.nome = nome_nuovo(nome);
    if (!p.salva(p.file)) return false;                    // il file resta quello: chi lo aveva scelto lo ritrova
    for (auto& a : attaccate_) if (a.profilo.file == p.file) a.profilo.nome = p.nome;
    return libreria_[S(k)] = p, true;
}
bool Leve::butta(int k) {
    if (k < 0 || k >= static_cast<int>(libreria_.size()) || libreria_[S(k)].di_serie) return false;
    const std::filesystem::path da = libreria_[S(k)].file, in = std::filesystem::path(mie_) / "cestino";
    std::error_code e;
    std::filesystem::create_directories(in, e);
    std::filesystem::path verso = in / da.filename();
    for (int n = 2; std::filesystem::exists(verso, e); ++n) verso = in / (da.stem().string() + "_" + std::to_string(n) + ".toml");
    std::filesystem::rename(da, verso, e);
    if (e) return false;
    libreria_.erase(libreria_.begin() + k);
    std::erase_if(scelte_, [&](const auto& x) { return x.second == da.filename().string(); });
    for (auto& a : attaccate_) if (a.profilo.file == da.string()) {      // chi lo usava torna a quello che gli si addice di più
        const Profilo* meglio = &libreria_.front();
        int v = -1;
        for (const auto& q : libreria_) if (const int w = q.adatto(a.p); w > v) v = w, meglio = &q;
        a.profilo = *meglio, ricorda(a.p, meglio->file), manetta_vista_ = -1, manetta_viva_ = false;
    }
    return true;
}
int Leve::importa(const std::string& percorso, std::string& perche) {
    std::error_code e;
    if (mie_.empty()) return perche = "non c'è una cartella dove metterlo", -1;
    if (!std::filesystem::is_regular_file(percorso, e) || std::filesystem::file_size(percorso, e) > 65536 || e) return perche = "non è un file di profilo", -1;
    try {
        Profilo p = Profilo::leggi_file(percorso);
        p.di_serie = false, p.nome = nome_nuovo(p.nome);
        std::filesystem::create_directories(mie_, e);
        p.file = libero(p.nome);
        if (!p.salva(p.file)) return perche = "il profilo è buono, ma non si è potuto scrivere", -1;
        libreria_.push_back(p);
        return static_cast<int>(libreria_.size()) - 1;
    } catch (const std::exception& x) { return perche = x.what(), -1; }
}
bool Leve::esporta(int k, const std::string& percorso) const {
    return k >= 0 && k < static_cast<int>(libreria_.size()) && libreria_[S(k)].salva(std::filesystem::path(percorso).extension() == ".toml" ? percorso : percorso + ".toml");
}
void Leve::scegli(int quale, int k) {
    if (quale < 0 || quale >= static_cast<int>(attaccate_.size()) || k < 0 || k >= static_cast<int>(libreria_.size())) return;
    profilo(quale, k), ricorda(attaccate_[S(quale)].p, libreria_[S(k)].file);
}

void Leve::a_riposo(int quale) {
    if (quale >= 0 && quale < static_cast<int>(attaccate_.size())) attaccate_[S(quale)].riposo = attaccate_[S(quale)].p.assi;
}

Presa Leve::mossa(int quale) const {
    if (quale < 0 || quale >= static_cast<int>(attaccate_.size())) return {};
    const auto& a = attaccate_[S(quale)];
    for (std::size_t i = 0; i < a.p.tasti.size(); ++i) if (a.p.tasti[i]) return {Presa::Che::tasto, static_cast<int>(i), 0};
    for (std::size_t i = 0; i < a.p.cappelli.size(); ++i) for (const auto& [k, v] : VERSI) if (a.p.cappelli[i] == v) return {Presa::Che::cappello, static_cast<int>(i), v};
    int m = -1;
    double d = 0.45;                                           // mezza corsa: un asse che trema non basta
    for (std::size_t i = 0; i < a.p.assi.size() && i < a.riposo.size(); ++i) if (const double q = std::abs(a.p.assi[i] - a.riposo[i]); q > d) d = q, m = static_cast<int>(i);
    return m < 0 ? Presa{} : Presa{Presa::Che::asse, m, a.p.assi[S(m)] > a.riposo[S(m)] ? 1 : -1};
}

}  // namespace kots
