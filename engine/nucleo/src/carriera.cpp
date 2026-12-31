// Le regole della carriera (nucleo/carriera.hpp). Ogni soglia è [S] se non è detto altro: docs/ricerca/23.

#include "nucleo/carriera.hpp"
#include "nucleo/classifica.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "nucleo/clima.hpp"
#include "nucleo/scrittura.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
const Schieramento& sc() { return Schieramento::piave(); }
std::string f(const char* s, double a) { char r[200]; std::snprintf(r, sizeof r, s, a); return r; }
std::string pulito(std::string s) { for (char& c : s) if (c == '|' || c == '\n' || c == '\r') c = ' '; return s; }
std::vector<std::string> spezza(const std::string& s) {
    std::vector<std::string> r(1);
    for (char c : s) if (c == '|') r.emplace_back(); else r.back() += c;
    return r;
}
std::string al(const Reparto& r) { return "a" + r.del().substr(2); }
bool vocale(int g) { const int d = data_di(g).giorno; return d == 8 || d == 11; }
std::string il_giorno(int g) { return (vocale(g) ? "l'" : "il ") + data_scritta(g); }
std::string al_giorno(int g) { return (vocale(g) ? "all'" : "al ") + data_scritta(g); }
std::string maiuscola(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32); return s; }
int volabile(const std::string& modello) {
    for (int a = 0; a < AEREI_IN_VOLO; ++a) if (modello == file_di(a)) return a;
    return -1;
}
double lungi(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }

// Il prossimo grado: quanti punti di merito e quanti giorni dall'ultimo
struct Gradino { double punti; int giorni; Incarico serve = Incarico::gregario; };
std::optional<Gradino> gradino(Bandiera p, int g) {
    switch (p) {
        case Bandiera::italiana:
            switch (g) {
                case 1: return Gradino{14, 15};
                case 2: return Gradino{26, 28};
                case 3: return Gradino{45, 50};
                case 4: return Gradino{60, 70};
                case 6: return Gradino{22, 25};
                case 7: return Gradino{65, 75};
                case 8: return Gradino{150, 110, Incarico::capopattuglia};
                case 9: return Gradino{250, 140, Incarico::comandante};
                default: return {};                       // il maresciallo resta maresciallo: fra truppa e ufficiali c'è un muro [F 09 §4.2]
            }
        case Bandiera::britannica:
            switch (g) {
                case 1: return Gradino{65, 75};
                case 2: return Gradino{150, 100, Incarico::capopattuglia};      // il Captain comanda una squadriglia di sei [F]
                case 3: return Gradino{250, 140, Incarico::comandante};
                default: return {};
            }
        case Bandiera::austriaca:
            switch (g) {
                case 0: return Gradino{14, 15};
                case 1: return Gradino{26, 28};
                case 2: return Gradino{45, 50};
                case 3: return Gradino{60, 70};
                case 5: return Gradino{22, 25};
                case 6: return Gradino{65, 80};
                case 7: return Gradino{160, 120, Incarico::capopattuglia};
                case 8: return Gradino{260, 150, Incarico::comandante};
                default: return {};                       // senza maturità non si diventa ufficiali [F 09 §4.3]
            }
        case Bandiera::tedesca: return {};                // nelle Jasta non ci si presenta
    }
    return {};
}
constexpr int ANTIQUA = -1;
}  // namespace

std::string nome_di(Incarico i, Bandiera p, Mestiere m, bool marina) {
    const bool soli = m != Mestiere::caccia;
    switch (i) {
        case Incarico::gregario: return soli ? "pilota" : "gregario";
        case Incarico::capocoppia: return soli ? "pilota anziano" : "capocoppia";
        case Incarico::capopattuglia: return soli ? "capo sezione" : p == Bandiera::austriaca ? "capo di una Kette" : p == Bandiera::britannica ? "capo di un Flight" : "capopattuglia";
        case Incarico::comandante: return p == Bandiera::austriaca ? marina ? "comandante della stazione" : "comandante della Flik" : p == Bandiera::britannica ? "comandante dello Squadron" : "comandante di squadriglia";
    }
    return "";
}

const std::vector<Medaglia>& medagliere() {
    using B = Bandiera;
    const int croce = giorno_di(1918, 1, 19);              // la croce al merito di guerra nasce allora
    static const std::vector<Medaglia> M{
        {B::italiana, "croce al merito di guerra", 0, 1 << 20, 30, 0, croce}, {B::italiana, "medaglia di bronzo al valor militare", 0, 2, 70, 0, ANTIQUA}, {B::italiana, "medaglia d'argento al valor militare", 0, 5, 160, 0, ANTIQUA},
        {B::italiana, "seconda medaglia d'argento", 0, 10, 270, 0, ANTIQUA}, {B::italiana, "croce di cavaliere dell'Ordine militare di Savoia", 1, 14, 340, 0, ANTIQUA}, {B::italiana, "medaglia d'oro al valor militare", 0, 18, 1e9, 0, ANTIQUA},
        {B::britannica, "Military Cross", 1, 4, 110, 0, ANTIQUA}, {B::britannica, "barretta alla Military Cross", 1, 9, 220, 0, ANTIQUA}, {B::britannica, "medaglia d'argento italiana al valor militare", 0, 12, 1e9, 0, ANTIQUA}, {B::britannica, "Distinguished Service Order", 1, 15, 330, 0, ANTIQUA},
        {B::austriaca, "medaglia di bronzo al valore", 2, 1, 25, 0, ANTIQUA}, {B::austriaca, "medaglia d'argento al valore di 2ª classe", 2, 3, 70, 7.5, ANTIQUA}, {B::austriaca, "medaglia d'argento al valore di 1ª classe", 2, 5, 140, 15, ANTIQUA}, {B::austriaca, "medaglia d'oro al valore", 2, 9, 290, 30, ANTIQUA},
        {B::austriaca, "croce al merito militare", 1, 2, 70, 0, ANTIQUA}, {B::austriaca, "Corona di ferro di 3ª classe", 1, 6, 170, 0, ANTIQUA}, {B::austriaca, "croce di cavaliere dell'Ordine di Leopoldo", 1, 14, 340, 0, ANTIQUA}};
    return M;
}

double Volata::punti() const {
    double p = (compiuto ? 3.0 : 0.8) + (rientrato ? 0.6 : 0) + 7.0 * riconosciute + 2.0 * (chieste - riconosciute) + 5.0 * palloni - (perso ? 3.0 : 0);
    if (incarico >= 1) p -= 2.0 * compagni_persi;                      // chi comanda risponde di chi porta
    if (posto == 1 && altri > 0) p += stretto > 0.7 ? 1.4 : stretto < 0.35 ? -1.4 : 0;
    if (falsi >= 3) p -= 1;
    if (croce) p -= 6;                                                  // un ospedale colpito pesa più di una missione riuscita [S]
    return p + (ferita > 0 ? 1.5 : 0);
}

// ---------------------------------------------------------------- dove ci si può presentare

int Carriera::aereo_del(int reparto, int giorno) {
    if (reparto < 0) return -1;
    const Reparto& r = sc().reparti[S(reparto)];
    int a = -1;
    for (const auto& t : r.tipi) if (t.giorno <= giorno || a < 0) if (const int v = volabile(sc().tipi[S(t.quale)].modello); v >= 0 && t.giorno <= std::max(giorno, r.nasce())) a = v;       // arriva un tipo che non c'è ancora: si tiene il vecchio
    return a;
}
Provenienza sede_in(Zona z, int aereo, int giorno) {
    const Bandiera p = aereo_britannico(aereo) ? Bandiera::britannica : aereo_nostro(aereo) ? Bandiera::italiana : aereo_tedesco(aereo) ? Bandiera::tedesca : Bandiera::austriaca;
    for (int r : Carriera::reparti_aperti(p, giorno))
        if (zona_del(r) == z && Carriera::aereo_del(r, giorno) == aereo) return {Carriera::campo_del(r, giorno), sc().reparti[S(r)].nome, r, z};
    Provenienza q{casa_di(aereo), reparto_di(aereo) + std::string(", distaccamento"), -1, z};
    for (std::size_t i = 0; i < sc().reparti.size(); ++i) if (const auto& w = sc().reparti[i]; w.nome == reparto_di(aereo) || w.sigla == std::string(reparto_di(aereo)).substr(0, std::string(reparto_di(aereo)).find(" Sq"))) q.numero = static_cast<int>(i);
    if (aereo_grande(aereo) || aereo_notturno(aereo) || aereo_solitario(aereo) || aereo_idro(aereo)) return q.reparto = reparto_di(aereo), q;       // chi va lontano parte da dove sta sempre
    const auto& te = Teatro::piave();
    const V3 qui = z == Zona::altopiano ? te.da_geo(45.87, 11.52) : te.da_geo(45.87, 11.80);
    double meglio = 1e18;
    for (const auto& c : te.campi) if (c.nostro == aereo_nostro(aereo) && c.acqua == aereo_idro(aereo)) if (const double d = lungi(qui, {c.x, c.y, 0}); d < meglio) meglio = d, q.campo = c.nome;
    return q;
}
int Carriera::aereo() const {
    const int r = voi().reparto, a = aereo_del(r, giorno_);
    if (r < 0 || a < 0) return a;
    const auto* m = sc().reparti[S(r)].misto(giorno_);
    const int b = m ? volabile(sc().tipi[S(m->quale)].modello) : -1;
    return b == 12 && (incarico() >= Incarico::capopattuglia || voi().vittorie() >= 3) ? b : a;      // lo SPAD XIII: pochi, e per chi se li merita [dossier 10; la soglia è S]
}
std::string Carriera::campo_del(int reparto, int giorno, bool* prestito) {
    const Reparto& r = sc().reparti[S(reparto)];
    const auto& suo = sc().luoghi[S(r.campo(std::max(giorno, r.nasce())))];
    if (prestito) *prestito = !suo.sulla_carta;
    if (suo.sulla_carta) return suo.nome;
    std::string m;
    double d = 1e18;
    for (const auto& c : Teatro::piave().campi) if (c.nostro == alleata(r.parte) && !c.acqua) if (const double q = lungi(suo.p, {c.x, c.y, 0}); q < d) d = q, m = c.nome;
    return m;
}
std::string Carriera::campo_oggi() const {             // quello di sempre, se la linea non gli è passata sopra; se no il più vicino dei suoi ancora al sicuro
    const std::string suo = campo_del(voi().reparto, giorno_);
    const Linea& l = fronte_->linea();
    if (!l.mossa() || reparto().marina) return suo;
    const bool noi = alleata(voi().parte);
    V3 da{};
    for (const auto& c : Teatro::piave().campi) if (c.nome == suo) da = {c.x, c.y, 0};
    std::string m;
    double d = 1e18;
    for (const auto& c : Teatro::piave().campi) if (c.nostro == noi && !c.acqua && l.dal(c.x, c.y) * (noi ? 1 : -1) > 5000) if (const double q = lungi(da, {c.x, c.y, 0}); q < d) d = q, m = c.nome;
    return m;
}
std::vector<int> Carriera::reparti_aperti(Bandiera p, int giorno) {
    std::vector<int> v;
    for (std::size_t i = 0; i < sc().reparti.size(); ++i) {
        const Reparto& r = sc().reparti[i];
        const int k = static_cast<int>(i);
        if (r.parte != p || !r.c_e(giorno) || aereo_del(k, giorno) < 0) continue;
        const auto& suo = sc().luoghi[S(r.campo(giorno))];
        if (const std::string c = campo_del(k, giorno); !suo.sulla_carta)
            for (const auto& q : Teatro::piave().campi) if (q.nome == c && lungi(suo.p, {q.x, q.y, 0}) > 32000) goto lontano;
        v.push_back(k);
    lontano:;
    }
    return v;
}

// ---------------------------------------------------------------- il file

void Carriera::scrivi(const std::string& riga) const {
    if (percorso_.empty()) return;
    std::ofstream o = in_coda(percorso_);
    o << riga << '\n';
    if (!o.flush()) std::fprintf(stderr, "la carriera non si è scritta: %s\n", percorso_.c_str()), al_sicuro_ = false;
}

std::unique_ptr<Carriera> Carriera::crea(const std::string& percorso, const Anagrafe& a) {
    if (!percorso.empty() && c_e_scritto(percorso)) return nullptr;     // lì c'è già qualcosa, anche se non si legge: non si scrive sopra a niente
    auto c = std::make_unique<Carriera>();
    c->a_ = a, c->a_.nome = pulito(a.nome), c->a_.giorno = std::clamp(a.giorno, primo_giorno(), ultimo_giorno());
    c->percorso_ = percorso, c->giorno_ = c->a_.giorno, c->ora_ = alba_di(c->giorno_);
    if (c->a_.parte == Bandiera::britannica) c->a_.ufficiale = true;    // nei reparti da caccia inglesi quasi tutti lo erano; i Sergeant non salgono [S]
    c->fronte_ = std::make_unique<Fronte>(a.seme);
    if (!percorso.empty()) {
        std::error_code e;
        std::filesystem::create_directories(std::filesystem::path(percorso).parent_path(), e);
        std::ofstream o(percorso, std::ios::binary | std::ios::trunc);
        o << "ALI DI RAME FRONTE 1\nSEME " << a.seme << "\nMARINA 2\n";
        if (!o.flush()) c->al_sicuro_ = false;
    }
    char r[200];
    std::snprintf(r, sizeof r, "CARRIERA 1 %d %d %s %d %d|", static_cast<int>(c->a_.parte), c->a_.ufficiale ? 1 : 0, sc().reparti[S(a.reparto)].sigla.c_str(), c->a_.giorno, a.clemente ? 1 : 0);
    c->scrivi(r + c->a_.nome + "|" + pulito(a.dove) + "|" + pulito(a.prima));
    if (a.storico && !c->fronte_->destino(percorso, true)) c->al_sicuro_ = false;
    const int grado = c->a_.parte == Bandiera::italiana ? (a.ufficiale ? 6 : 1) : c->a_.parte == Bandiera::britannica ? 1 : a.ufficiale ? 5 : 0;
    c->fronte_->voi_siete({true, c->a_.nome, a.dove, a.prima, c->a_.parte, grado});
    c->succede({{Cenno::Che::presentato, c->id(), a.reparto, static_cast<double>(grado), {}, 0}});
    c->porta();
    c->officina_.forma(*c->fronte_, c->voi().reparto, c->giorno_, c->id()), c->segna_officina();
    std::vector<Lettera> via;
    const Reparto& q = c->reparto();
    const Persona* capo = c->fronte_->capo(c->voi().reparto);
    bool prestito = false;
    const std::string campo = campo_del(c->voi().reparto, c->giorno_, &prestito);
    c->consegna(via, {c->giorno_, Lettera::Che::servizio, capo ? capo->firma() : "Il comando", "Benvenuto " + al(q),
                      "Siete assegnato " + al(q) + (prestito ? ", che sta a " + sc().luoghi[S(q.campo(c->giorno_))].nome + ". Volerete dal campo avanzato di " + campo + "." : ", campo di " + campo + ".") + " Per i primi voli state " + (q.lavoro == Mestiere::caccia ? "attaccato a chi vi guida e guardatevi alle spalle." : "a sentire il vostro osservatore: il lavoro lo sa lui.")});
    return c;
}

std::unique_ptr<Carriera> Carriera::leggi(const std::string& percorso) {
    std::ifstream in(percorso);
    if (!in) return nullptr;
    auto c = std::make_unique<Carriera>();
    c->percorso_ = percorso;
    bool c_e = false;
    std::string riga;
    while (std::getline(in, riga)) {
        const std::size_t sp = riga.find(' ');
        const std::string k = riga.substr(0, sp), resto = sp == std::string::npos ? "" : riga.substr(sp + 1);
        if (k.size() < 3) continue;                                     // le righe di una lettera sono del fronte
        auto p = spezza(resto);
        std::istringstream i(p[0]);
        i.imbue(std::locale::classic());
        if (k == "CARRIERA" && p.size() >= 4) {
            int v = 0, parte = 0, uff = 0, cl = 0;
            std::string sigla;
            if (!(i >> v >> parte >> uff >> sigla >> c->a_.giorno >> cl) || v != 1 || parte < 0 || parte > 2 || sc().reparto(sigla) < 0) return nullptr;
            c->a_.parte = static_cast<Bandiera>(parte), c->a_.ufficiale = uff, c->a_.clemente = cl, c->a_.reparto = sc().reparto(sigla), c->a_.nome = p[1], c->a_.dove = p[2], c->a_.prima = p[3], c->giorno_ = std::clamp(c->a_.giorno, primo_giorno(), ultimo_giorno()), c->ora_ = alba_di(c->giorno_), c_e = true;
        } else if (k == "ORA") {
            int g = 0;
            double o = 0;
            if (i >> g >> o && g >= c->a_.giorno && g <= Clima::A + 1 && o >= 0 && o < 48) c->giorno_ = g, c->ora_ = o;
        } else if (k == "OFFICINA" || k == "MACCHINA") c->officina_.riga(riga);
        else if (k == "CONSEGNA") { int x = -1; if (i >> x) c->voluta_ = x >= 0 && x < CONSEGNE ? x : -1; }
        else if (k == "SEGNO") c->segno_ = p[0];
        else if (k == "CHIUSA") { int x = 0; if (i >> x && x > 0 && x < 4) c->fine_ = static_cast<Fine>(x); }
        else if (k == "VOLO" && p.size() >= 4) {
            Volata v;
            int si = 0;
            if (i >> v.giorno >> v.ora >> v.minuti >> v.compito >> v.aereo >> v.reparto >> v.incarico >> v.posto >> v.altri >> si >> v.chieste >> v.riconosciute >> v.palloni >> v.compagni_persi >> v.sparati >> v.a_segno >> v.subiti >> v.pezzi >> v.km >> v.quota >> v.veloce >> v.carico >> v.stretto >> v.falsi >> v.dati >> v.visti >> v.lastre >> v.bombe >> v.ferita) {
                if (v.compito < 0 || v.compito >= COMPITI || v.aereo < 0 || v.aereo >= AEREI_IN_VOLO) continue;
                v.compiuto = si & 1, v.rientrato = si & 2, v.perso = si & 4, v.croce = si & 8, v.titolo = p[1], v.luogo = p[2], v.con = p[3], c->libretto_.push_back(std::move(v));
            }
        } else if (k == "POSTA" && p.size() >= 4) {
            Lettera l;
            int x = 0;
            if (i >> l.giorno >> x && x >= 0 && x <= 10) l.che = static_cast<Lettera::Che>(x), l.da = p[1], l.oggetto = p[2], l.testo = p[3], c->posta_.push_back(std::move(l));
        } else if (k == "PROPOSTA") {
            Proposta q;
            int x = 0;
            if (i >> q.numero >> x >> q.giorno >> q.scade >> q.dato && x >= 0 && x <= 2) q.che = static_cast<Proposta::Che>(x), c->proposte_.push_back(q);
        } else if (k == "RISPOSTA") {
            int n = 0, s = 0;
            if (i >> n >> s) for (auto& q : c->proposte_) if (q.numero == n) q.risposta = s;
        }
    }
    if (!c_e) return nullptr;
    c->fronte_ = std::make_unique<Fronte>(Fronte::leggi(percorso));
    c->a_.seme = c->fronte_->seme(), c->a_.storico = c->fronte_->storico;
    int grado = 0;
    for (const auto& i : c->fronte_->fatti) for (const auto& v : i.voci) if (v.che == Cenno::Che::presentato) grado = static_cast<int>(v.quanto);
    c->fronte_->voi_siete({true, c->a_.nome, c->a_.dove, c->a_.prima, c->a_.parte, grado});
    c->porta();
    if (c->voi().reparto < 0) return nullptr;
    if (c->officina_.reparto != c->voi().reparto) c->officina_.forma(*c->fronte_, c->voi().reparto, c->giorno_, c->id());      // una carriera di prima dell'officina
    return c;
}

Carriera::Riassunto Carriera::riassunto(const std::string& percorso) {
    Riassunto r;
    std::ifstream in(percorso);
    std::string riga;
    while (std::getline(in, riga)) {
        const std::size_t sp = riga.find(' ');
        if (sp == std::string::npos) continue;
        const std::string k = riga.substr(0, sp);
        auto p = spezza(riga.substr(sp + 1));
        std::istringstream i(p[0]);
        i.imbue(std::locale::classic());
        if (k == "CARRIERA" && p.size() >= 4) {
            int v = 0, parte = 0, uff = 0;
            std::string sigla;
            const bool scritta = static_cast<bool>(i >> v >> parte >> uff >> sigla >> r.giorno);
            r.nome = p[1];
            if (scritta && v != 1) r.perche = "l'ha scritto una versione più nuova del gioco";
            else if (scritta && sc().reparto(sigla) < 0) r.perche = "il reparto «" + sigla + "» non c'è: forse è di una mod spenta";
            else if (scritta && parte >= 0 && parte <= 2) r.c_e = true, r.parte = static_cast<Bandiera>(parte), r.reparto = sc().reparto(sigla), r.grado = parte == 0 ? (uff ? 6 : 1) : parte == 1 ? 1 : uff ? 5 : 0;
        } else if (k == "ORA") i >> r.giorno;
        else if (k == "CHIUSA") { int x = 0; if (i >> x && x > 0 && x < 4) r.fine = static_cast<Fine>(x); }
        else if (k == "VOLO") {
            double x = 0;
            int n = 0;
            while (n < 12 && i >> x) ++n;
            ++r.voli, r.vittorie += static_cast<int>(x);
        }
    }
    if (!r.c_e && c_e_scritto(percorso)) {
        r.guasto = true;
        if (r.perche.empty()) r.perche = "non è scritto come una carriera";
    }
    if (r.c_e) for (const auto& f : Fronte::leggi(percorso).fatti) for (const auto& v : f.voci) {
        if (v.che == Cenno::Che::promosso) r.grado = static_cast<int>(v.quanto);
        if (v.che == Cenno::Che::reparto) r.reparto = v.altro;
    }
    return r;
}

void Carriera::segna_ora() const { char r[60]; std::snprintf(r, sizeof r, "ORA %d %.3f", giorno_, ora_), scrivi(r); }
void Carriera::succede(std::vector<Cenno> v) {
    Intervento i;
    i.giorno = giorno_, i.ora = ora_, i.voci = std::move(v);
    if (!fronte_->registra(percorso_, i)) al_sicuro_ = false;
}
void Carriera::consegna(std::vector<Lettera>& r, Lettera l) {
    l.da = pulito(l.da), l.oggetto = pulito(l.oggetto), l.testo = pulito(l.testo);
    scrivi("POSTA " + std::to_string(l.giorno) + " " + std::to_string(static_cast<int>(l.che)) + "|" + l.da + "|" + l.oggetto + "|" + l.testo);
    posta_.push_back(l), r.push_back(std::move(l));
}
void Carriera::proponi(Proposta::Che c, int dato, int giorni) {
    Proposta p;
    p.numero = static_cast<int>(proposte_.size()) + 1, p.che = c, p.giorno = giorno_, p.scade = giorno_ + giorni, p.dato = dato;
    char r[100];
    std::snprintf(r, sizeof r, "PROPOSTA %d %d %d %d %d", p.numero, static_cast<int>(c), p.giorno, p.scade, p.dato), scrivi(r);
    proposte_.push_back(p);
}
double Carriera::dado(int che) const {
    Casuale k(a_.seme * 2654435761u + static_cast<std::uint64_t>(giorno_) * 40503 + static_cast<std::uint64_t>(che) * 7919 + 11);
    k.uniforme();
    return k.uniforme();
}

// ---------------------------------------------------------------- l'officina e la consegna

bool Carriera::rotativo() const {
    static std::map<int, bool> visti;                      // la scheda si legge una volta sola
    const int a = aereo();
    if (a < 0) return false;
    if (const auto i = visti.find(a); i != visti.end()) return i->second;
    return visti[a] = Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(a) + ".toml").motore.rotativo;
}
int Carriera::macchina() const { return officina_.prende(id(), giorno_); }
std::string Carriera::prendi_macchina(int n) {
    const Macchina* m = officina_.numero(n);
    if (!m || !in_servizio()) return "Non siete in servizio.";
    if (m->di == id()) return "È già la vostra.";
    if (m->di >= 0 && incarico() != Incarico::comandante) return "È di un altro: solo chi comanda può toglierla.";
    if (m->pronta > giorno_) return "Non è pronta.";
    officina_.scambia(n, id()), segna_officina(), fogli_g_ = -1;
    return "Da adesso la numero " + std::to_string(n) + " è vostra.";
}
std::string Carriera::revisiona(int n) {
    const Macchina* m = officina_.numero(n);
    if (!m || !in_servizio()) return "Non siete in servizio.";
    if (m->di != id() && incarico() != Incarico::comandante) return "Della macchina di un altro decide chi comanda.";
    if (m->pronta > giorno_) return "È già in officina.";
    if (m->minuti < Officina::intervallo(rotativo()) / 4) return "Il motore è quasi nuovo: non lo si apre.";
    officina_.revisiona(n, giorno_, rotativo()), segna_officina(), fogli_g_ = -1;
    return "Il motore si smonta oggi. Pronta " + il_giorno(officina_.numero(n)->pronta) + ".";
}
std::string Carriera::dai_precedenza(int n) {
    const Macchina* m = officina_.numero(n);
    if (!m || !in_servizio()) return "Non siete in servizio.";
    if (incarico() < Incarico::capopattuglia && !(m->di == id() && stima() > 0.55)) return "Le precedenze le dà chi guida, o chi ha un nome.";
    if (m->pronta <= giorno_) return "È già pronta.";
    if (!officina_.prima(n, giorno_)) return m->pronta <= giorno_ + 1 ? "Domattina è pronta: più svelti di così non si può." : m->guaio.find("deposito") != std::string::npos ? "Deve ancora arrivare: qui nessuno può farci niente." : "Per oggi i motoristi hanno già fatto gli straordinari.";
    segna_officina(), fogli_g_ = -1;
    return "Un giorno prima. Un'altra, se ce n'è, aspetta il suo.";
}
const char* Carriera::nome_di(Consegna c) {
    static const char* const N[]{"ordinaria", "spingere", "risparmiare", "stare a terra", "addestrare i nuovi"};
    return N[static_cast<int>(c)];
}
const char* Carriera::spiega(Consegna c) {
    static const char* const N[]{"Il reparto fa quello che il gruppo gli chiede.", "Un terzo di voli in più: si vede sulla linea, e nelle facce.", "Un terzo di voli in meno: uomini e motori riposano.", "Non parte nessuno. Se si combatte, il gruppo non lo permette a lungo.", "Meno voli di guerra, e i nuovi imparano senza che nessuno spari."};
    return N[static_cast<int>(c)];
}
void Carriera::consegna(Consegna c) {
    if (incarico() != Incarico::comandante || fine_ != Fine::no) return;
    voluta_ = c == fronte_->consegna(voi().reparto) ? -1 : static_cast<int>(c), scrivi("CONSEGNA " + std::to_string(voluta_));
}
void Carriera::parte_la_consegna() {
    if (voluta_ < 0) return;
    if (incarico() == Incarico::comandante) succede({{Cenno::Che::consegna, id(), voi().reparto, static_cast<double>(voluta_), {}, 0}});
    voluta_ = -1, scrivi("CONSEGNA -1");
}

// ---------------------------------------------------------------- quanto si vale

double Carriera::punti() const { return punti_dal(-1); }
double Carriera::punti_dal(int g) const {
    double p = 0;
    for (const auto& v : libretto_) if (v.giorno >= g) p += v.punti();
    return p;
}
int Carriera::ultima(Cenno::Che c) const {
    int g = a_.giorno;
    for (const auto& i : fronte_->fatti) for (const auto& v : i.voci) if (v.che == c && v.chi == id()) g = std::max(g, i.giorno);
    return g;
}
bool Carriera::data(int m) const {
    for (const auto& i : fronte_->fatti) for (const auto& v : i.voci) if (v.che == Cenno::Che::medaglia && v.chi == id() && v.altro == m) return true;
    return false;
}
double Carriera::stima() const {
    double p = 0, n = 0;
    int k = 0;
    for (auto v = libretto_.rbegin(); v != libretto_.rend() && k < 12; ++v, ++k) p += v->punti(), n += 1;       // contano gli ultimi dodici voli
    return std::clamp(0.30 + (n > 0 ? 0.11 * (p / n - 2.0) * std::min(1.0, n / 5) : 0) + 0.02 * std::min(10, voi().vittorie()), 0.0, 1.0);
}
std::string Carriera::stima_scritta() const {
    const double s = stima();
    if (libretto_.empty()) return "Il comandante non vi conosce ancora.";
    return s < 0.15 ? "Il comandante non si fida di voi." : s < 0.32 ? "Il comandante aspetta di vedere di più." : s < 0.55 ? "Il comandante è contento di voi." : s < 0.80 ? "Il comandante conta su di voi." : "Il comandante parla di voi al gruppo.";
}
std::string Carriera::prossimo_grado() const {
    const Persona& p = voi();
    const auto q = gradino(p.parte, p.grado);
    if (!q) return p.ufficiale() ? "Più su si comanda da una scrivania." : "Da qui non si sale: per il grado di ufficiale servono studi che non avete.";
    const int g = ultima(Cenno::Che::promosso);
    const double manca = q->punti - punti_dal(g);
    const int giorni = q->giorni - (giorno_ - g);
    const std::string nome = gradi_di(p.parte, p.marina)[S(p.grado + 1)];
    if (incarico() < q->serve) return "Per diventare " + nome + " bisogna prima essere " + kots::nome_di(q->serve, p.parte, reparto().lavoro) + ".";
    if (manca <= 0 && giorni <= 0) return "La proposta a " + nome + " è partita.";
    std::string s = "A " + nome + (manca <= 0 ? ": il merito c'è" : manca < 12 ? ": manca poco" : manca < 0.5 * q->punti ? ": si è oltre la metà" : ": c'è da lavorare");
    return s + (giorni > 0 ? ", e l'anzianità " + (giorni == 1 ? std::string("domani.") : f("fra %.0f giorni.", giorni)) : ".");
}
double Carriera::assegno() const {
    double c = 0;
    for (int i = 0; i < static_cast<int>(medagliere().size()); ++i) if (medagliere()[S(i)].corone > 0 && data(i)) c += medagliere()[S(i)].corone;
    return c;
}
void Carriera::dipingi(const std::string& s) { segno_ = pulito(s), scrivi("SEGNO " + segno_), fogli_g_ = -1; }

void Carriera::giudica(std::vector<Lettera>& r, bool settimana) {
    if (fine_ != Fine::no) return;
    const Persona p = voi();
    const Persona* c = fronte_->capo(p.reparto);
    const std::string da = c && c->id != p.id ? c->firma() : "Il comando di gruppo";
    std::vector<Cenno> v;
    // --- medaglie: una alla volta, la prima della scala che spetta
    for (int i = 0; i < static_cast<int>(medagliere().size()); ++i) {
        const Medaglia& m = medagliere()[S(i)];
        if (m.parte != p.parte || (m.chi == 1 && !p.ufficiale()) || (m.chi == 2 && p.ufficiale()) || giorno_ < m.dal || data(i)) continue;
        if (p.vittorie() < m.vittorie && punti() < m.punti) continue;
        v.push_back({Cenno::Che::medaglia, p.id, i, 0, {}, 0});
        consegna(r, {giorno_, Lettera::Che::medaglia, "Il comando d'armata", maiuscola(m.nome), (p.vittorie() >= m.vittorie ? f(p.vittorie() == 1 ? "Per la prima vittoria" : "Per %.0f vittorie", p.vittorie()) : f("Per %.0f voli di guerra", static_cast<double>(libretto_.size()))) + " e per il modo in cui avete volato: " + m.nome + "." + (m.corone > 0 ? f(" Porta con sé un assegno di %g corone al mese.", m.corone) : "")});
        break;
    }
    // --- il grado: lo si rivede una volta la settimana
    if (const auto q = gradino(p.parte, p.grado); settimana && q && p.stato == Stato::attivo) {
        const int g = ultima(Cenno::Che::promosso);
        if (giorno_ - g >= q->giorni && punti_dal(g) >= q->punti && incarico() >= q->serve) {
            const std::string nome = gradi_di(p.parte, p.marina)[S(p.grado + 1)];
            v.push_back({Cenno::Che::promosso, p.id, -1, static_cast<double>(p.grado + 1), {}, 0});
            consegna(r, {giorno_, Lettera::Che::promozione, da, "Promozione", "Con decorrenza da oggi siete " + nome + ". Le spalline le trovate in fureria."});
        }
    }
    // --- l'incarico: quanta gente vi si affida
    const int voli = static_cast<int>(libretto_.size());
    const double merito = punti();
    const int gr = p.grado;
    Incarico nuovo = incarico();
    if (incarico() == Incarico::gregario && voli >= 6 && merito >= 22) nuovo = Incarico::capocoppia;
    else if (incarico() == Incarico::capocoppia && voli >= 14 && merito >= 75 && (p.parte == Bandiera::britannica ? gr >= 2 : p.parte == Bandiera::italiana ? gr >= 3 : gr >= 2)) nuovo = Incarico::capopattuglia;
    if (nuovo != incarico() && p.stato == Stato::attivo) {
        v.push_back({Cenno::Che::incarico, p.id, -1, static_cast<double>(static_cast<int>(nuovo)), {}, 0});
        const bool cc = reparto().lavoro == Mestiere::caccia;
        consegna(r, {giorno_, Lettera::Che::incarico, da, "Da oggi " + kots::nome_di(nuovo, p.parte, reparto().lavoro),
                     nuovo == Incarico::capocoppia ? (cc ? "Avrete un gregario, e lo riporterete a casa. Potrete scegliere fra due ordini." : "Avete visto abbastanza da scegliere fra due ordini.")
                                                   : (cc ? "Vi affido una pattuglia. Formazione e compagni li scegliete voi, e di quello che succede rispondete voi. Il segno sull'aereo, se ne volete uno, ve lo siete guadagnato." : "Gli ordini della sezione li distribuite voi. Il segno sull'aereo, se ne volete uno, ve lo siete guadagnato.")});
    }
    // --- il comando di un reparto: si propone, non si impone
    const bool abbastanza = p.ufficiale() && (p.parte == Bandiera::italiana ? gr >= 8 : p.parte == Bandiera::britannica ? gr >= 3 : gr >= 7);
    if (settimana && incarico() == Incarico::capopattuglia && abbastanza && voli >= 28 && merito >= 185 && stima() > 0.45 && std::none_of(proposte_.begin(), proposte_.end(), [&](const Proposta& q) { return q.che == Proposta::Che::comando && (q.risposta < 0 || giorno_ - q.giorno < 30); })) {
        int dove = -1;
        const Persona* capo = fronte_->capo(p.reparto);
        if (!capo || !capo->vera) dove = p.reparto;                      // il proprio, se non lo tiene qualcuno che c'era davvero
        else
            for (int k : reparti_aperti(p.parte, giorno_)) if (sc().reparti[S(k)].lavoro == reparto().lavoro && sc().reparti[S(k)].marina == reparto().marina && k != p.reparto) if (const Persona* q = fronte_->capo(k); (!q || !q->vera) && (dove < 0 || dado(60 + k) > 0.6)) dove = k;
        if (dove < 0) dove = p.reparto;
        proponi(Proposta::Che::comando, dove, 12);
        const Reparto& q = sc().reparti[S(dove)];
        consegna(r, {giorno_, Lettera::Che::incarico, "Il comando d'armata", "Il comando " + q.del(), "Vi si propone il comando " + q.del() + (dove == p.reparto ? "." : ", campo di " + sc().luoghi[S(q.campo(giorno_))].nome + ".") + " Gli ordini di volo li scriverete voi, e i nomi sulla lavagna anche. Si aspetta una risposta entro dodici giorni."});
    }
    if (!v.empty()) succede(std::move(v));
    porta();
}

// ---------------------------------------------------------------- gli ordini

int Carriera::massimo_pattuglia() const {
    if (aereo() < 0 || !aereo_da_caccia(aereo())) return 0;
    return incarico() == Incarico::capocoppia ? 1 : incarico() == Incarico::capopattuglia ? 4 : incarico() == Incarico::comandante ? 5 : 0;
}
std::vector<const Persona*> Carriera::disponibili(double ora) const {
    std::vector<const Persona*> r;
    for (const Persona* p : fronte_->organico(voi().reparto)) if (p->pilota && p->id != id() && fronte_->libero(p->id, ora - 0.05, ora + 0.6)) r.push_back(p);
    std::stable_sort(r.begin(), r.end(), [](const Persona* a, const Persona* b) { return a->grado != b->grado ? a->grado > b->grado : a->conto.voli > b->conto.voli; });
    if (officina_.reparto == voi().reparto) {              // chi ha la sua in officina prende una scorta, finché ce n'è
        const Macchina* mia = officina_.sua(id());
        int scorte = 0;
        for (const auto& m : officina_.macchine) scorte += m.di < 0 && m.pronta <= giorno_;
        if (!mia || mia->pronta > giorno_) --scorte;
        std::erase_if(r, [&](const Persona* p) { const Macchina* m = officina_.sua(p->id); return !(m && m->pronta <= giorno_) && --scorte < 0; });
    }
    return r;
}
void Carriera::prepara(Ordine& o) const {
    o.sul_serio = true, o.reparto_n = voi().reparto;
    const std::string sigla = reparto().sigla;
    o.pittura = segno_del_reparto(o.aereo, sigla);
    const Macchina* m = officina_.numero(macchina());
    o.usura = m ? Officina::usura(*m, rotativo()) : 0;
    if (!segno_.empty() && (!m || m->di == id())) o.pittura = "mio:" + segno_ + ":" + o.pittura;       // il segno è sulla propria macchina, non su una di scorta; le insegne sotto restano del reparto
}

Carriera::Foglio Carriera::foglio(Compito c, double h, int lv, std::uint64_t seme, int i) const {
    const Persona& p = voi();
    const int A = aereo();
    const double lotta = Fronte::battaglia(giorno_, alleata(p.parte)), legale_ = alleata(p.parte) ? legale(giorno_) : legale_austriaca(giorno_), giu = tramonto_di(giorno_);
    const Persona* capo = fronte_->capo(p.reparto);
    Provenienza via{campo_oggi(), reparto().nome, p.reparto};
    const bool buio = di_notte(c);
    Foglio q;
    // un reparto lavora davanti al suo campo: si prova qualche luogo e si tiene il primo a portata, o il più vicino
    double meglio = 1e18;
    V3 da{};
    for (const auto& x : Teatro::piave().campi) if (x.nome == via.campo) da = {x.x, x.y, 0};
    const auto retro = fronte_->retrovie(giorno_);
    const Disegno* vuole = fronte_->vuole(p.reparto);
    for (int k = 0; k < 14 && meglio > 30000; ++k) {
        const std::uint64_t altro = seme + static_cast<std::uint64_t>(k) * 7919;
        Ordine o = Ordine::scrivi(c, A, DEL_GIORNO, lotta > 1.5 ? std::max(1, lv) : lv, true, altro, giorno_, buio ? -1 : std::fmod(h + legale_, 24.0), CARICO_DEL_COMANDO, &via, &retro, vuole, &fronte_->linea());
        if (buio && (o.solare() < std::max(ora_, 12.0) || o.giorno != giorno_)) o = Ordine::scrivi(c, A, DEL_GIORNO, lv, true, altro, giorno_, std::fmod(std::min(23.0, giu + 2.5) + legale_, 24.0), CARICO_DEL_COMANDO, &via, &retro, vuole, &fronte_->linea());
        if (const double d = std::hypot(o.meta.x - da.x, o.meta.y - da.y); d < meglio) meglio = d, q.o = std::move(o);
    }
    prepara(q.o);
    if (aereo_da_caccia(A)) {
        const auto liberi = disponibili(q.o.solare());
        auto& t = q.o.pattuglia;
        t.schiera = p.parte == Bandiera::britannica ? Schiera::rombo : Schiera::cuneo;
        if (incarico() == Incarico::gregario) {
            t.posto = Pattuglia::Posto::gregario, t.altri = std::min<int>(2 + static_cast<int>(dado(400 + i) * 2.4), static_cast<int>(liberi.size()));
            const Persona* g = nullptr;                              // guida il più alto in grado fra chi ha testa per farlo
            for (const Persona* l : liberi) if (!g || l->grado * 0.08 + l->indole.comando + 0.6 * l->esperienza > g->grado * 0.08 + g->indole.comando + 0.6 * g->esperienza) g = l;
            if (g) t.chi.push_back(g->id);
            if (capo && g && capo->id != g->id && dado(410 + i) < 0.25) for (const Persona* l : liberi) if (l->id == capo->id) t.chi = {capo->id};
            for (const Persona* l : liberi) if (static_cast<int>(t.chi.size()) < t.altri && l->id != t.chi[0]) t.chi.push_back(l->id);
            if (t.altri == 0) t.posto = Pattuglia::Posto::nessuno;
        } else {
            t.posto = Pattuglia::Posto::capo, t.altri = std::min<int>(incarico() == Incarico::capocoppia ? 1 : 3, static_cast<int>(liberi.size()));
            const int primo = liberi.empty() ? 0 : static_cast<int>(dado(420 + i) * static_cast<double>(liberi.size()));
            for (int j = 0; j < t.altri; ++j) t.chi.push_back(liberi[S((j + primo) % static_cast<int>(liberi.size()))]->id);
        }
    }
    if (q.o.voluto) q.perche = q.o.perche;
    else if (vuole && (lotta > 1.5 || (c == Compito::scorta && vuole->che == Mira::cielo))) q.perche = vuole->perche;       // quando è il comando a volerlo, dice perché
    else q.perche = lotta > 1.5 ? "Si combatte su tutta la linea." : lv == 0 ? "Nessuno ha segnalato caccia nemici." : lv == 3 ? "In zona è stato visto qualcuno che sa il suo mestiere." : lv == 2 ? "La caccia nemica è attiva." : "Poca caccia nemica in giro.";
    return q;
}

const std::vector<Carriera::Foglio>& Carriera::ordini() {
    if (fogli_g_ == giorno_ && fogli_o_ == ora_ && fogli_n_ == static_cast<int>(libretto_.size())) return fogli_;
    fogli_.clear(), fogli_g_ = giorno_, fogli_o_ = ora_, fogli_n_ = static_cast<int>(libretto_.size()), niente_.clear();
    const Persona& p = voi();
    const int A = aereo();
    if (fine_ != Fine::no) return niente_ = "La vostra guerra è finita.", fogli_;
    if (p.stato == Stato::ferito) return niente_ = "Siete in ospedale fino " + al_giorno(p.fino) + ".", fogli_;
    if (p.stato == Stato::licenza) return niente_ = "Siete in licenza fino " + al_giorno(p.fino) + ".", fogli_;
    if (p.stato == Stato::prigioniero) return niente_ = "Siete prigioniero.", fogli_;
    if (A < 0) return niente_ = "Il reparto aspetta gli aerei.", fogli_;
    if (const auto* f = reparto().fermo(giorno_)) return niente_ = "Gli aerei del reparto restano a terra per ordine, fino " + al_giorno(f->al - 1) + ". " + f->perche, fogli_;
    if (giorno_ > ultimo_volo()) return niente_ = "La linea è oltre la Livenza e il Tagliamento, fuori dalla carta: di qui non c'è più nessuno da cercare. Si aspetta la fine.", fogli_;
    if (campo_oggi().empty()) return niente_ = "Il reparto è in ritirata, e gli aerei sono rimasti indietro: non c'è un campo da cui volare.", fogli_;
    if (macchina() == 0) { const Macchina* m = officina_.sua(id()); return niente_ = "Non c'è una macchina per voi. " + (m ? "La vostra, la numero " + std::to_string(m->numero) + ", è pronta " + il_giorno(m->pronta) + ": " + m->guaio + "." : std::string("Si aspetta il deposito.")), fogli_; }
    int oggi = 0;
    for (const auto& v : libretto_) oggi += v.giorno == giorno_;
    const double lotta = Fronte::battaglia(giorno_, alleata(p.parte));
    if (oggi >= (lotta > 1.5 ? 4 : 2)) return niente_ = oggi == 2 ? "Per oggi avete volato due volte: basta così." : "Per oggi avete volato abbastanza.", fogli_;
    const bool notturno = aereo_notturno(A) || aereo_grande(A);
    // --- quando: la prima ora buona, poi le altre
    std::vector<double> ore;
    const double su = alba_di(giorno_), giu = tramonto_di(giorno_);
    const double da = std::max(ora_ + (oggi ? 0.75 : 0.25), notturno ? giu + 0.6 : su + 0.3);
    double peggio = 0;
    bool pantano = false;
    for (double h = std::ceil(da * 4) / 4; h < (notturno ? 23.6 : giu - 1.4); h += 0.25) {
        Meteo x = Clima::piave().alle(giorno_, h);
        x.base -= sotto_le_nubi(zona_del(p.reparto));        // chi lavora sui monti le nubi se le trova addosso prima
        const double si = Fronte::si_vola(x, notturno ? Impiego::bombardamento : Impiego::pattuglia);
        peggio = std::max(peggio, si);
        if (aereo_biposto(A) && x.fango > (A == 16 ? 0.65 : 0.90) && x.t0 > -1) { pantano = true; continue; }      // le ruote affondano, e un biposto carico non arriva alla velocità di stacco [C: la fisica del gioco; S: la soglia]
        if (si > 0.35 && x.nebbia_cima < 60 && !(x.nubi > 0.8 && x.base < 450)) ore.push_back(h);
    }
    if (ore.empty() && pantano) return niente_ = "Il campo è un pantano: con un biposto carico non ci si stacca. Si aspetta che asciughi.", fogli_;
    if (ore.empty()) return niente_ = da >= (notturno ? 23.6 : giu - 1.4) ? (oggi ? "Il sole è basso: per oggi è finita." : "È tardi per partire: domani.") : "Non si vola: " + std::string(kots::nome_di(Clima::piave().giornata(giorno_).tipo)) + ".", fogli_;
    // --- che cosa: secondo il mestiere del reparto e secondo quanto si combatte
    std::vector<std::pair<Compito, double>> dadi;
    const bool affonda = A == 16 && Clima::piave().alle(giorno_, ore.front()).molle(Terreno::prato) >= PRATO_MOLLE;      // l'R.E.8 ha la corsa più lunga di tutti: con le bombe, dal fango, finisce nella siepe [C]
    auto puo = [&](Compito c, double peso) { if (adatto(c, A) && !(affonda && servono_le_bombe(c))) dadi.push_back({c, peso}); };
    const Mestiere m = reparto().lavoro;
    if (adatto(Compito::sommergibile, A)) puo(Compito::sommergibile, 5);
    if (m == Mestiere::caccia) {
        puo(Compito::caccia, 5), puo(Compito::scorta, 2.6), puo(Compito::pallone, 0.9 + 0.4 * lotta), puo(Compito::colonna, 0.4 + 1.3 * std::max(0.0, lotta - 0.8)), puo(Compito::campo, 0.4 + 0.3 * lotta), puo(Compito::volantini, 0.2);
    } else if (notturno || m == Mestiere::bombardamento) puo(Compito::bombardamento, 6), puo(Compito::campo, 1), puo(Compito::volantini, 0.6), puo(Compito::ponte, 0.6 + lotta);
    else {
        if (aereo_da_caccia(A)) puo(Compito::caccia, 3), puo(Compito::scorta, 1.6);      // il 139: ricognizione, e pattuglie offensive [F]
        puo(Compito::fotografie, m == Mestiere::assalto ? 1.5 : 5), puo(Compito::artiglieria, aereo_da_caccia(A) ? 0.4 : m == Mestiere::assalto ? 0.5 : 2.6), puo(Compito::bombardamento, m == Mestiere::assalto ? 2.5 : 0.9), puo(Compito::ponte, 0.3 + 0.9 * std::max(0.0, lotta - 0.8)), puo(Compito::colonna, m == Mestiere::assalto ? 3 : 0.3), puo(Compito::volantini, 0.5);
        if (giorno_ >= giorno_di(1918, 5, 20)) puo(Compito::segnali, 0.5), puo(Compito::piccioni, 0.3), puo(Compito::paracadute, 0.3), puo(Compito::agente, incarico() >= Incarico::capocoppia ? 0.4 : 0.0);
    }
    if (const Disegno* w = fronte_->vuole(p.reparto))              // quello che vuole il comando esce più spesso [S]
        for (auto& [c, peso] : dadi) {
            if (w->che == Mira::vedere || w->che == Mira::prepararsi) peso *= c == Compito::fotografie ? 1.9 : 1;
            if (w->che == Mira::battere) peso *= c == Compito::artiglieria ? 2.3 : 1;
            if (w->che == Mira::affamare) peso *= c == Compito::bombardamento ? 2.5 : c == Compito::colonna ? 1.6 : 1;
            if (w->che == Mira::cielo) peso *= c == Compito::scorta ? 1.8 : c == Compito::caccia ? 1.2 : 1;
            if (w->che == Mira::battaglia) peso *= c == Compito::ponte || c == Compito::colonna ? 1.6 : 1;
        }
    const int quanti = incarico() == Incarico::gregario ? 1 : incarico() == Incarico::capocoppia ? 2 : 3;
    for (int i = 0; i < quanti && !dadi.empty(); ++i) {
        double tutto = 0;
        for (const auto& [c, w] : dadi) tutto += w;
        double x = dado(100 + 10 * oggi + i) * tutto;
        std::size_t k = 0;
        while (k + 1 < dadi.size() && (x -= dadi[k].second) > 0) ++k;
        const Compito c = dadi[k].first;
        dadi.erase(dadi.begin() + static_cast<std::ptrdiff_t>(k));
        const double caso = dado(200 + 10 * oggi + i);
        const int lv = caso < 0.20 ? 0 : caso < 0.50 ? 1 : caso < 0.86 ? 2 : 3;      // un volo su cinque senza vedere nessuno. Davvero erano molti di più: uno scontro ogni diciassette voli, alla 70ª [F]
        const double h = ore[S(static_cast<int>(dado(300 + 10 * oggi + i) * std::min<double>(static_cast<double>(ore.size()) - 1, 10)))];
        fogli_.push_back(foglio(c, h, lv, a_.seme * 31 + static_cast<std::uint64_t>(giorno_ * 16 + oggi * 4 + i) + 1, i));
    }
    return fogli_;
}

// ---------------------------------------------------------------- il ritorno

Volata Carriera::volata_di(const Sortita& s, const Scena& z, const Registro& r, const Intervento& i, int chi) {
    const Ordine& o = s.ordine;
    const Esito e = s.esito(z);
    Volata v;
    v.voluto = o.voluto;
    v.giorno = o.giorno, v.ora = i.ora, v.compito = static_cast<int>(o.compito), v.aereo = o.aereo, v.reparto = o.reparto_n, v.posto = static_cast<int>(o.pattuglia.posto), v.altri = o.pattuglia.altri;
    v.compiuto = e.compiuto, v.rientrato = e.rientrato, v.perso = e.perso, v.croce = e.croce, v.titolo = titolo_di(o), v.luogo = o.luogo;
    v.sparati = r.somma.sparati, v.a_segno = r.somma.a_segno, v.subiti = r.somma.subiti, v.pezzi = r.somma.pezzi_persi, v.km = r.somma.percorsi / 1000, v.quota = r.somma.quota_max, v.veloce = r.somma.v_max, v.carico = r.somma.g_max;
    v.stretto = s.condotta().stretto(), v.falsi = s.condotta().falsi, v.dati = s.condotta().dati, v.visti = s.condotta().visti, v.compagni_persi = s.condotta().persi, v.lastre = static_cast<int>(s.lastre.size());
    for (const auto& c : s.compagni(z)) v.con += (v.con.empty() ? "" : ", ") + c.nome;
    conta_voci(v, i, chi);
    return v;
}
void Carriera::conta_voci(Volata& v, const Intervento& i, int chi) {
    v.chieste = v.riconosciute = v.palloni = v.bombe = v.pezzi_terra = v.carri = v.treni = v.lette = 0;
    for (const auto& c : i.voci) {
        if (c.chi != chi) continue;
        if (c.che == Cenno::Che::volo) v.minuti = static_cast<int>(std::lround(c.quanto));
        if (c.che == Cenno::Che::abbatte) ++v.chieste, v.riconosciute += c.quanto > 0.5;
        if (c.che == Cenno::Che::pallone) ++v.palloni, ++v.chieste, ++v.riconosciute;
        if (c.che == Cenno::Che::bombe) v.bombe = static_cast<int>(c.quanto);
        if (c.che == Cenno::Che::colpita) v.pezzi_terra += c.quanto > 0;
        if (c.che == Cenno::Che::carri) (c.altro == 1 ? v.treni : v.carri) += c.altro == 1 ? 1 : static_cast<int>(c.quanto);
        v.lette += c.che == Cenno::Che::scoperta;
        if (c.che == Cenno::Che::cade) v.ferita = -1;
        if (c.che == Cenno::Che::preso) v.ferita = -2;
        if (c.che == Cenno::Che::ferito) v.ferita = static_cast<int>(c.quanto);
    }
}
int Carriera::assi_in(const Intervento& i, int chi, const Fronte& f) {
    int n = 0;
    for (const auto& c : i.voci) if (c.che == Cenno::Che::abbatte && c.chi == chi) if (const Persona* p = f.persona(c.altro)) n += p->vittorie() >= 5;
    return n;
}
std::vector<Lettera> Carriera::chiudi(const Sortita& s, const Scena& z, const Registro& r) {
    Intervento i = s.racconta(z);
    Volata v = volata_di(s, z, r, i, id());
    v.incarico = static_cast<int>(incarico());
    return segna(std::move(v), std::move(i), z.t / 3600);
}

std::vector<Lettera> Carriera::segna(Volata v, Intervento i, double ore) {
    std::vector<Lettera> via;
    for (auto& c : i.voci) {
        if (c.chi != id()) continue;
        // il destino: chi ha scelto quello clemente si sveglia in un letto, o ritrova la strada
        if (c.che == Cenno::Che::cade && a_.clemente) c.che = Cenno::Che::ferito, c.quanto = 70 + std::floor(60 * dado(500));
        else if (c.che == Cenno::Che::preso && a_.clemente) c.che = Cenno::Che::ferito, c.quanto = 12 + std::floor(20 * dado(501));
    }
    conta_voci(v, i, id());
    giorno_ = v.giorno;
    if (!fronte_->registra(percorso_, i)) al_sicuro_ = false;
    char q[400];
    std::snprintf(q, sizeof q, "VOLO %d %.3f %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %.1f %.0f %.0f %.2f %.3f %d %d %d %d %d %d|", v.giorno, v.ora, v.minuti, v.compito, v.aereo, v.reparto, v.incarico, v.posto, v.altri, (v.compiuto ? 1 : 0) | (v.rientrato ? 2 : 0) | (v.perso ? 4 : 0) | (v.croce ? 8 : 0), v.chieste, v.riconosciute, v.palloni, v.compagni_persi, v.sparati, v.a_segno,
                  v.subiti, v.pezzi, v.km, v.quota, v.veloce, v.carico, v.stretto, v.falsi, v.dati, v.visti, v.lastre, v.bombe, v.ferita);
    scrivi(q + pulito(v.titolo) + "|" + pulito(v.luogo) + "|" + pulito(v.con));
    libretto_.push_back(v);
    if (const int n = macchina(); n && officina_.reparto == v.reparto) {
        const bool sua_ = officina_.numero(n)->di == id();
        officina_.rientra(n, {v.minuti, v.subiti, v.pezzi, v.perso, !v.rientrato && !v.perso}, giorno_), segna_officina();
        if (const Macchina* m = officina_.sua(id()); m && sua_ && m->pronta > giorno_ && (v.perso || m->pronta > giorno_ + 2 || macchina() == 0))
            consegna(via, {giorno_, Lettera::Che::servizio, "Il capo dei motoristi", v.perso ? "Una macchina nuova" : "La vostra macchina",
                           v.perso ? "La vostra non torna. Dal deposito ne mandano un'altra: sarà la numero " + std::to_string(m->numero) + ", e arriva " + il_giorno(m->pronta) + "." + (macchina() ? " Intanto c'è una scorta." : " Scorte non ce n'è.")
                                   : "La numero " + std::to_string(m->numero) + ": " + m->guaio + ". Pronta " + il_giorno(m->pronta) + "." + (macchina() ? " Intanto c'è una scorta." : " Scorte non ce n'è: fino ad allora si guarda volare gli altri.")});
    }
    ora_ = std::max(ora_, i.ora) + std::max(0.5, ore) + 0.75;
    if (ora_ >= 23.9) ora_ = 23.9;
    segna_ora(), porta();
    const Persona p = voi();
    if (p.stato == Stato::caduto) return finisci(Fine::caduto, via), via;
    if (p.stato == Stato::prigioniero) return finisci(Fine::prigioniero, via), via;
    if (p.stato == Stato::ferito) consegna(via, {giorno_, Lettera::Che::ospedale, "Ospedale da campo", "Ferito", "Ne avrete fino " + al_giorno(p.fino) + ". Il reparto vi tiene il posto."});
    if (v.croce) consegna(via, {giorno_, Lettera::Che::voce, "Il comando " + reparto().del(), "La croce rossa", "Oggi si è sparato su un ospedale o su un'ambulanza. Il segno si vedeva. L'ho scritto nel rapporto col vostro nome; il nemico lo stamperà sui suoi giornali. Non voglio sentirne parlare in mensa."});
    giudica(via, false);
    return via;
}

void Carriera::finisci(Fine x, std::vector<Lettera>& r) {
    fine_ = x, scrivi("CHIUSA " + std::to_string(static_cast<int>(x)));
    const Persona& p = voi();
    const std::string voli = f(libretto_.size() == 1 ? "un volo di guerra" : "%.0f voli di guerra", static_cast<double>(libretto_.size())), vinte = p.vittorie() == 0 ? "nessuna vittoria" : f(p.vittorie() == 1 ? "una vittoria" : "%.0f vittorie", p.vittorie());
    consegna(r, {giorno_, Lettera::Che::fine, "Il comando " + reparto().del(), x == Fine::caduto ? "Caduto" : x == Fine::prigioniero ? "Prigioniero" : "La guerra è finita",
                 (x == Fine::caduto ? p.firma() + " è caduto " + il_giorno(giorno_) + " dopo " : x == Fine::prigioniero ? p.firma() + " è prigioniero. Tornerà a guerra finita, dopo " : p.firma() + " torna a casa dopo ") + voli + " e " + vinte + "."});
    porta();
}

// ---------------------------------------------------------------- i giorni

void Carriera::giornata(std::vector<Lettera>& r) {
    parte_la_consegna();
    if (officina_.reparto == voi().reparto) {              // a sera si contano le macchine
        const Macchina* m = officina_.sua(id());
        const bool era = m && Officina::usura(*m, rotativo()) >= 1;
        fronte_->porta(giorno_, 24), officina_.sera(*fronte_, giorno_, id(), rotativo());
        if (m = officina_.sua(id()); m && !era && Officina::usura(*m, rotativo()) >= 1 && in_servizio())
            consegna(r, {giorno_, Lettera::Che::servizio, "Il capo dei motoristi", "Il motore chiede la revisione", "La numero " + std::to_string(m->numero) + f(" ha %.0f ore dall'ultima volta che le ho aperto il motore. Tira ancora, ma meno di prima. Quando me la lasciate, ci metto ", m->minuti / 60) + (rotativo() ? "due" : "quattro") + " giorni."});
    }
    ++giorno_, ora_ = alba_di(std::min(giorno_, Clima::A));
    if (giorno_ > ultimo_giorno() + 6) return giorno_ = ultimo_giorno() + 6, finisci(Fine::pace, r);
    segna_ora();
    const Persona prima = voi();
    porta();
    const Persona p = voi();
    if (prima.stato == Stato::ferito && p.stato == Stato::attivo) consegna(r, {giorno_, Lettera::Che::ospedale, "Ospedale da campo", "Dimesso", "Potete tornare a volare. Il medico raccomanda prudenza, e sa che è fiato sprecato."});
    if (prima.stato == Stato::licenza && p.stato == Stato::attivo) consegna(r, {giorno_, Lettera::Che::licenza, "La fureria", "Rientrato dalla licenza", "Il vostro aereo è pronto."});
    const Reparto& q = reparto();
    if (giorno_ >= q.fine) {                                             // il reparto lascia il fronte: si resta, con un altro
        auto v = reparti_aperti(p.parte, giorno_);
        std::erase_if(v, [&](int k) { return sc().reparti[S(k)].marina != q.marina; });
        int dove = -1;
        for (int k : v) if (sc().reparti[S(k)].lavoro == q.lavoro && (dove < 0 || dado(700 + k) > 0.5)) dove = k;
        if (dove < 0 && !v.empty()) dove = v[0];
        if (dove < 0) return finisci(Fine::pace, r);
        succede({{Cenno::Che::reparto, p.id, dove, 0, {}, 0}}), porta();
        consegna(r, {giorno_, Lettera::Che::trasferimento, "Il comando", "Trasferito " + al(sc().reparti[S(dove)]), maiuscola(q.il()) + " lascia questo fronte. Voi passate " + al(sc().reparti[S(dove)]) + "."});
    } else {
        for (const auto& c : q.campi) if (c.giorno == giorno_) consegna(r, {giorno_, Lettera::Che::servizio, "La fureria", "Si cambia campo", maiuscola(q.il()) + " si sposta a " + sc().luoghi[S(c.quale)].nome + "."});
        for (const auto& t : q.tipi) if (t.giorno == giorno_) consegna(r, {giorno_, Lettera::Che::servizio, "Il capo dei motoristi", "Aerei nuovi", "Arrivano i " + sc().tipi[S(t.quale)].nome + "." + (volabile(sc().tipi[S(t.quale)].modello) < 0 ? " Per voi non ce n'è: tenete la macchina che avete." : "")});
    }
    if (officina_.reparto != voi().reparto) officina_.forma(*fronte_, voi().reparto, giorno_, id());
    segna_officina();
    const bool settimana = (giorno_ - a_.giorno) % 7 == 0;
    giudica(r, settimana);
    if (incarico() == Incarico::comandante && fine_ == Fine::no) {
        // --- il gruppo: a terra, in battaglia, non ci si sta
        if (fronte_->consegna(p.reparto) == Consegna::fermi && Fronte::battaglia(giorno_, alleata(p.parte)) > 1.5) {
            int da = 0;
            for (const auto& i : fronte_->fatti) for (const auto& v : i.voci) if (v.che == Cenno::Che::consegna && v.altro == p.reparto) da = i.giorno;
            if (giorno_ - da >= 3) {
                succede({{Cenno::Che::consegna, p.id, p.reparto, 0, {}, 0}}), porta();
                consegna(r, {giorno_, Lettera::Che::servizio, "Il comando di gruppo", "Si vola", "Si combatte da un capo all'altro della linea, e il vostro reparto sta a terra. Da oggi torna in servizio come gli altri. È un ordine, e non lo ripeterò."});
            }
        }
        // --- la settimana del reparto
        if (settimana) {
            int voli = 0, vinti = 0, persi = 0;
            for (const Persona* x : fronte_->organico(p.reparto)) if (const int fa = (giorno_ + 1) % 8; x->pilota) voli += x->conto.voli - (x->c_era >> fa & 1 ? x->sette[S(fa)].voli : 0);
            for (const auto& n : fronte_->cronaca()) {
                if (n.giorno < giorno_ - 7 || n.giorno >= giorno_) continue;
                const Persona *x = n.chi >= 0 ? fronte_->persona(n.chi) : nullptr, *y = n.altro >= 0 ? fronte_->persona(n.altro) : nullptr;
                vinti += (n.che == Notizia::Che::abbattuto || n.che == Notizia::Che::pallone) && x && x->reparto == p.reparto && n.testo.find("non riconosciut") == std::string::npos;
                persi += (n.che == Notizia::Che::abbattuto || n.che == Notizia::Che::contraerea || n.che == Notizia::Che::costretto) && y && y->reparto == p.reparto;
            }
            consegna(r, {giorno_, Lettera::Che::servizio, "La fureria", "La settimana del reparto", f("Voli di guerra dei piloti: %.0f. ", voli) + f("Aerei e palloni abbattuti: %.0f. ", vinti) + f("Aerei perduti: %.0f. ", persi) + f("Macchine pronte stamattina: %.0f", officina_.pronte(giorno_)) + f(" su %.0f.", static_cast<double>(officina_.macchine.size())) + " Consegna: " + nome_di(fronte_->consegna(p.reparto)) + "."});
        }
    }
    if (fine_ != Fine::no || voi().stato != Stato::attivo) return;
    // --- il medico
    if (voi().fatica > 0.62 && std::none_of(proposte_.begin(), proposte_.end(), [&](const Proposta& x) { return x.che == Proposta::Che::licenza && giorno_ - x.giorno < 15; })) {
        proponi(Proposta::Che::licenza, 10 + static_cast<int>(5 * dado(800)), 5);
        consegna(r, {giorno_, Lettera::Che::licenza, "Il medico del reparto", "Riposo", "Vi tremano le mani e dormite male. Vi propongo una licenza: chi non si ferma, qui, prima o poi si ferma lo stesso."});
    }
    // --- il bollettino di ieri, e la classifica in bacheca
    if (const auto& b = fronte_->bollettino(giorno_ - 1); std::find(b.nominati.begin(), b.nominati.end(), p.id) != b.nominati.end()
        && (voi().vittorie() % 5 == 0 || std::none_of(posta_.begin(), posta_.end(), [](const Lettera& l) { return l.oggetto == "Il vostro nome nel bollettino"; })))      // la prima volta, poi ogni cinque
        consegna(r, {giorno_, Lettera::Che::voce, "La fureria", "Il vostro nome nel bollettino", "Il bollettino di oggi vi chiama per nome, con la vittoria numero " + std::to_string(voi().vittorie()) + ". A quest'ora lo leggono a Vienna, a Budapest e a casa vostra."});
    if (settimana && voi().vittorie() > 0) {
        const auto v = classifica::di(*fronte_);
        const Piazza* z = classifica::di_chi(v, p.id);
        if (z && z->prima != z->posto) {
            const Piazza* su = nullptr;
            for (const auto& w : v) if (w.quanto > z->quanto) su = &w;
            consegna(r, {giorno_, Lettera::Che::voce, "La fureria", "La classifica in bacheca", f("Fra tutti quelli che volano su questo fronte, amici e nemici, siete al posto %.0f", z->posto) + (z->prima ? f(". Una settimana fa eravate al %.0f", z->prima) : std::string()) + "."
                + (su ? " Davanti avete " + su->chi->firma() + f(", con %.0f.", su->quanto) : std::string(" Davanti non c'è nessuno."))});
        }
    }
    // --- le voci sugli assi di là: chi sono, dove si sono fatti vedere
    if (settimana && dado(900) < 0.75) {
        const Notizia* m = nullptr;
        for (const auto& n : fronte_->cronaca()) {
            if (n.giorno < giorno_ - 7 || n.che != Notizia::Che::abbattuto || n.chi < 0 || n.nostro) continue;
            const Persona* x = fronte_->persona(n.chi);
            if (x && alleata(x->parte) != alleata(p.parte) && x->vittorie() >= 5 && x->stato == Stato::attivo && (!m || x->vittorie() > fronte_->persona(m->chi)->vittorie())) m = &n;
        }
        if (m) {
            const Persona& x = *fronte_->persona(m->chi);
            const Reparto& y = sc().reparti[S(x.reparto)];
            consegna(r, {giorno_, Lettera::Che::voce, "L'ufficio informazioni", x.nome, x.firma() + ", " + y.nome + ", è stato visto " + Teatro::piave().dove(m->p.x, m->p.y) + f(". Gli si attribuiscono %.0f vittorie. ", x.vittorie()) + "Vola su " + sc().tipi[S(y.tipo(giorno_))].nome + ", dal campo di " + sc().luoghi[S(y.campo(giorno_))].nome + (x.insegna.empty() ? "." : ". Il suo segno: " + x.insegna + ".")});
        }
    }
    // --- un invito: chi ha un nome lo cercano gli altri
    if (settimana && voi().vittorie() >= 5 && giorno_ - ultima(Cenno::Che::reparto) > 60 && incarico() < Incarico::comandante && dado(950) < 0.22 && std::none_of(proposte_.begin(), proposte_.end(), [&](const Proposta& x) { return x.che == Proposta::Che::reparto && giorno_ - x.giorno < 45; })) {
        int dove = -1;
        double meglio = -1;
        for (int k : reparti_aperti(p.parte, giorno_)) {
            const Reparto& x = sc().reparti[S(k)];
            if (k == p.reparto || x.lavoro != reparto().lavoro || x.marina != reparto().marina) continue;      // dalla Marina all'esercito non si passa con una lettera
            double fama = dado(960 + k);
            for (const Persona* y : fronte_->organico(k)) fama += 0.12 * std::min(20, y->vittorie());
            if (fama > meglio) meglio = fama, dove = k;
        }
        if (dove >= 0) {
            proponi(Proposta::Che::reparto, dove, 10);
            const Persona* c = fronte_->capo(dove);
            consegna(r, {giorno_, Lettera::Che::invito, c ? c->firma() : "Il comando " + sc().reparti[S(dove)].del(), "Un posto " + al(sc().reparti[S(dove)]), "Ho letto il vostro nome nei bollettini. Da noi c'è un posto libero e un aereo buono. Fatemi sapere entro dieci giorni."});
        }
    }
}

std::vector<Lettera> Carriera::riposa(int giorni) {
    std::vector<Lettera> r;
    for (int i = 0; i < giorni && fine_ == Fine::no; ++i) {
        const Stato prima = voi().stato;
        const std::size_t p = proposte_.size();
        giornata(r);
        if (voi().stato != prima || proposte_.size() != p) break;
    }
    return r;
}

std::vector<const Proposta*> Carriera::aperte() const {
    std::vector<const Proposta*> r;
    if (fine_ == Fine::no) for (const auto& p : proposte_) if (p.risposta < 0 && giorno_ <= p.scade) r.push_back(&p);
    return r;
}
std::vector<Lettera> Carriera::rispondi(int numero, bool si) {
    std::vector<Lettera> r;
    for (auto& p : proposte_) {
        if (p.numero != numero || p.risposta >= 0 || giorno_ > p.scade || fine_ != Fine::no) continue;
        p.risposta = si, scrivi("RISPOSTA " + std::to_string(numero) + (si ? " 1" : " 0"));
        if (!si) break;
        const int io = id();
        switch (p.che) {
            case Proposta::Che::reparto: succede({{Cenno::Che::consegna, io, voi().reparto, 0, {}, 0}, {Cenno::Che::reparto, io, p.dato, 0, {}, 0}}); break;
            case Proposta::Che::comando:
                if (p.dato != voi().reparto) succede({{Cenno::Che::reparto, io, p.dato, 0, {}, 0}});
                succede({{Cenno::Che::incarico, io, -1, 3, {}, 0}});
                break;
            case Proposta::Che::licenza: succede({{Cenno::Che::licenza, io, -1, static_cast<double>(p.dato), {}, 0}}); break;
        }
        porta();
        if (officina_.reparto != voi().reparto) officina_.forma(*fronte_, voi().reparto, giorno_, id()), segna_officina();
        consegna(r, {giorno_, p.che == Proposta::Che::licenza ? Lettera::Che::licenza : Lettera::Che::trasferimento, "La fureria", p.che == Proposta::Che::licenza ? "In licenza" : p.che == Proposta::Che::comando ? "Al comando " + reparto().del() : "Trasferito " + al(reparto()),
                     p.che == Proposta::Che::licenza ? "Fino " + al_giorno(voi().fino) + ". Il treno parte stasera." : "Il campo è quello di " + sc().luoghi[S(reparto().campo(giorno_))].nome + "."});
        break;
    }
    return r;
}
std::string Carriera::chiedi_licenza() {
    if (!in_servizio()) return "Non siete in servizio.";
    const int g = giorno_ - ultima(Cenno::Che::licenza);
    if (g < 45) return "Licenze ogni sei settimane, non prima.";
    if (Fronte::battaglia(giorno_, alleata(a_.parte)) > 1.3) return "Si combatte: niente licenze.";
    succede({{Cenno::Che::licenza, id(), -1, 8, {}, 0}}), porta();
    return "Concessa: otto giorni.";
}
std::string Carriera::chiedi_reparto(int k) {
    if (!in_servizio()) return "Non siete in servizio.";
    const auto v = reparti_aperti(a_.parte, giorno_);
    if (k == voi().reparto || std::find(v.begin(), v.end(), k) == v.end()) return "Lì non c'è posto per voi.";
    const int g = giorno_ - ultima(Cenno::Che::reparto);
    if (g < 60 && voi().vittorie() < 5) return "Siete qui da poco: se ne riparla fra " + std::to_string(60 - g) + " giorni.";
    if (g < 25) return "Siete appena arrivato.";
    if (stima() < 0.30) return "Il comandante non firma: prima fatevi conoscere qui.";
    std::vector<Cenno> c{{Cenno::Che::reparto, id(), k, 0, {}, 0}};
    if (incarico() == Incarico::comandante) c.push_back({Cenno::Che::incarico, id(), -1, 2, {}, 0}), c.push_back({Cenno::Che::consegna, id(), voi().reparto, 0, {}, 0}), voluta_ = -1;      // il comando resta a chi resta
    succede(std::move(c)), porta(), officina_.forma(*fronte_, k, giorno_, id()), segna_officina();
    std::vector<Lettera> via;
    consegna(via, {giorno_, Lettera::Che::trasferimento, "La fureria", "Trasferito " + al(reparto()), "La domanda è accolta. Il campo è quello di " + sc().luoghi[S(reparto().campo(giorno_))].nome + "."});
    return "Domanda accolta.";
}

// ---------------------------------------------------------------- i conti

int Carriera::mese_di(int g) { const Data d = data_di(g); return std::clamp((d.anno - 1917) * 12 + d.mese - 11, 0, 12); }

Carriera::Conti Carriera::conti() const {
    Conti c;
    int ora = 0;
    for (const auto& v : libretto_) {
        ++c.voli, c.compiuti += v.compiuto, c.minuti += v.minuti, c.riconosciute += v.riconosciute, c.chieste += v.chieste, c.palloni += v.palloni, c.persi += v.perso, c.ferite += v.ferita > 0, c.sparati += v.sparati, c.a_segno += v.a_segno, c.subiti += v.subiti, c.compagni_persi += v.compagni_persi, c.lastre += v.lastre, c.bombe += v.bombe;
        c.da_capo += v.posto == 2, c.scontri += v.sparati > 0 || v.subiti > 0;
        c.di_notte += v.ora < alba_di(v.giorno) - 0.4 || v.ora > tramonto_di(v.giorno) + 0.4;
        c.km += v.km, c.quota = std::max(c.quota, v.quota), c.veloce = std::max(c.veloce, v.veloce), c.carico = std::max(c.carico, v.carico), c.lungo = std::max(c.lungo, v.minuti);
        ora = v.compiuto && v.rientrato ? ora + 1 : 0, c.serie = std::max(c.serie, ora);
        ++c.per_compito[S(v.compito)], c.buoni_per_compito[S(v.compito)] += v.compiuto, ++c.per_aereo[S(v.aereo)], c.minuti_per_aereo[S(v.aereo)] += v.minuti, ++c.per_ora[S(std::clamp(static_cast<int>(v.ora), 0, 23))], ++c.per_mese[S(mese_di(v.giorno))], c.vinte_per_mese[S(mese_di(v.giorno))] += v.riconosciute;
    }
    c.serie_ora = ora;
    return c;
}

Carriera::Epilogo Carriera::epilogo() const {
    Epilogo e;
    if (fine_ == Fine::no) return e;
    const Persona& p = voi();
    e.riconosciute = p.vittorie();
    if (p.parte == Bandiera::italiana) {                                 // la commissione rivide tutto e pubblicò l'elenco il 1° febbraio 1919 [F 09 §4.2]
        for (int i = 0; i < e.riconosciute; ++i) {
            Casuale k(a_.seme * 97 + static_cast<std::uint64_t>(i) * 131 + 3);
            k.uniforme(), e.confermate += k.uniforme() < 0.80;
        }
        if (e.riconosciute) e.righe.push_back("Il 1° febbraio 1919 la commissione pubblica l'elenco: delle vostre " + std::to_string(e.riconosciute) + " vittorie ne restano " + std::to_string(e.confermate) + "." + (e.confermate >= 5 ? " Siete nell'elenco degli assi." : e.riconosciute >= 5 ? " Per l'elenco degli assi ne servivano cinque." : ""));
    } else {
        e.confermate = e.riconosciute;
        if (e.riconosciute) e.righe.push_back(p.parte == Bandiera::austriaca ? "L'esercito per cui avete volato non esiste più, e un elenco ufficiale degli assi non lo farà nessuno." : "Le vostre vittorie restano quelle dei rapporti dello Squadron.");
    }
    if (!p.ufficiale() && p.vittorie() >= 15 && p.parte == Bandiera::italiana) e.righe.push_back("La proposta a ufficiale, partita nel 1918, ha effetto nel marzo del 1919: fu così anche per Cerutti.");
    if (fine_ == Fine::prigioniero) e.righe.push_back("Il campo di prigionia si apre nei primi giorni di novembre. Si torna a piedi.");
    if (fine_ == Fine::pace) e.righe.push_back(p.vittorie() >= 5 ? "Un giornalista vi chiede com'era. Non sapete da dove cominciare." : "A casa vi chiedono com'era. Rispondete che faceva freddo.");
    if (fine_ == Fine::caduto) e.righe.push_back("Il vostro posto alla mensa resta vuoto tre giorni, poi arriva un altro.");
    return e;
}

}  // namespace kots
