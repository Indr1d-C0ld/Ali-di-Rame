// I duelli: si leggono, si mettono in scena, se ne tiene il conto.

#include "nucleo/duello.hpp"

#include <toml.hpp>

#include "dati_toml.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

#include "nucleo/clima.hpp"
#include "nucleo/scrittura.hpp"
#include "nucleo/sortita.hpp"

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
int aereo_da(const std::string& f) {
    for (int i = 0; i < AEREI_IN_VOLO; ++i) if (f == file_di(i)) return i;
    throw std::runtime_error("duelli: aereo sconosciuto, " + f);
}
int data_da(const std::string& s) {
    int a = 0, m = 0, g = 0;
    if (std::sscanf(s.c_str(), "%d-%d-%d", &a, &m, &g) != 3) throw std::runtime_error("duelli: data illeggibile, " + s);
    return giorno_di(a, m, g);
}
std::string maiuscola(std::string s) { return s.empty() || s[0] < 'a' || s[0] > 'z' ? s : (s[0] = static_cast<char>(s[0] - 32), s); }
V3 terna(const toml::array* a) {
    V3 p;
    if (a) p.x = a->size() > 0 ? a->get(0)->value_or(0.0) : 0, p.y = a->size() > 1 ? a->get(1)->value_or(0.0) : 0, p.z = a->size() > 2 ? a->get(2)->value_or(0.0) : 0;
    return p;
}
Duelli carica() {
    const auto& sc = Schieramento::piave();
    const Teatro& te = Teatro::piave();
    Duelli r;
    const toml::table f = dati::tabella(std::string(KOTS_DATI) + "/duelli/duelli.toml");
    auto testo = [](const toml::table& t, const char* k) { return t[k].value_or(std::string()); };
    if (const auto* a = f["duello"].as_array())
        for (const auto& e : *a) {
            const auto& t = *e.as_table();
            Duello d;
            d.id = testo(t, "id"), d.titolo = testo(t, "titolo"), d.luogo = testo(t, "luogo"), d.racconto = testo(t, "racconto"), d.fine = testo(t, "fine"), d.stima = testo(t, "stima");
            d.giorno = data_da(testo(t, "data")), d.ora = t["ora"].value_or(10.0);
            const V3 g = terna(t["punto"].as_array());
            d.punto = te.da_geo(g.x, g.y), d.punto.z = t["quota"].value_or(2000.0);
            if (const auto* c = t["chi"].as_array())
                for (const auto& q : *c) {
                    const auto& u = *q.as_table();
                    Combattente x;
                    x.aereo = aereo_da(testo(u, "aereo"));
                    if (const std::string p = testo(u, "pilota"); !p.empty()) {
                        for (std::size_t i = 0; i < sc.assi.size(); ++i) if (sc.assi[i].nome == p) x.asso = static_cast<int>(i);
                        if (x.asso < 0) throw std::runtime_error("duelli: " + p + " non è nell'albo");
                        x.nome = maiuscola(grado_al(sc.assi[S(x.asso)], d.giorno)) + " " + p;
                    } else x.nome = testo(u, "nome");
                    x.dietro = testo(u, "dietro"), x.reparto = testo(u, "reparto"), x.campo = testo(u, "campo"), x.nota = testo(u, "nota"), x.pittura = testo(u, "insegna");
                    if (x.pittura.empty()) x.pittura = x.asso >= 0 ? pittura_di(sc.assi[S(x.asso)], x.aereo) : "senza";
                    x.posto = terna(u["posto"].as_array()), x.prua = PI / 2 - u["prua"].value_or(0.0) * PI / 180, x.velocita = u["velocita"].value_or(0.0);
                    const std::string ru = testo(u, "ruolo");
                    x.ruolo = ru == "gregario" ? Combattente::Ruolo::gregario : ru == "ricognitore" ? Combattente::Ruolo::ricognitore : Combattente::Ruolo::caccia;
                    x.di = static_cast<int>(u["di"].value_or(std::int64_t{-1}));
                    if (const auto* v = u["rotta"].as_array()) for (const auto& w : *v) x.rotta.push_back(terna(w.as_array()));
                    x.meta = u["meta"].value_or(false), x.protetto = u["protetto"].value_or(false), x.si_vola = u["si_vola"].value_or(true), x.bravura = u["bravura"].value_or(0.55);
                    if (std::none_of(te.campi.begin(), te.campi.end(), [&](const auto& k) { return k.nome == x.campo; })) throw std::runtime_error("duelli: campo sconosciuto, " + x.campo);
                    d.chi.push_back(std::move(x));
                }
            if (const auto* c = t["pallone"].as_array())
                for (const auto& q : *c) {
                    const auto& u = *q.as_table();
                    const V3 g2 = terna(u["punto"].as_array());
                    Frenato b;
                    b.luogo = testo(u, "luogo"), b.dove = te.da_geo(g2.x, g2.y), b.dove.z = 0, b.quota = u["quota"].value_or(800.0), b.pezzi = static_cast<int>(u["pezzi"].value_or(std::int64_t{3}));
                    if (te.nostra(b.dove.x, b.dove.y) == aereo_nostro(d.chi.at(0).aereo)) throw std::runtime_error("duelli: il pallone di " + b.luogo + " è dalla parte sbagliata del fronte");
                    d.palloni.push_back(std::move(b));
                }
            r.v.push_back(std::move(d));
        }
    if (const auto* a = f["manca"].as_array())
        for (const auto& e : *a) { const auto& t = *e.as_table(); r.manca.push_back({testo(t, "titolo"), testo(t, "serve"), data_da(testo(t, "data"))}); }
    std::stable_sort(r.v.begin(), r.v.end(), [](const auto& a, const auto& b) { return a.giorno < b.giorno; });
    return r;
}
}  // namespace

const Duelli& Duelli::tutti() {
    static const Duelli d = carica();
    return d;
}
void Duelli::prova() { carica(); }
const Duello* Duelli::trova(const std::string& id) const {
    for (const auto& d : v) if (d.id == id) return &d;
    return nullptr;
}

std::string grado_al(const Persona& p, int giorno) {
    std::string g = p.titolo();
    for (const auto& r : p.vita) if (r.giorno <= giorno) g = r.testo;
    return g;
}

// Linke-Crawford aveva il falco sull'Albatros e la L sull'Aviatik; Baracca il cavallino a sinistra e il grifone della squadriglia a destra. Gli altri si portano dietro il loro segno
// Il cuore è della 77ª, la stella della 30/J, la fascia della 74/J: sugli aerei degli altri non ci vanno
std::string segno_del_reparto(int aereo, const std::string& sigla) {
    if (sigla == "91a" && aereo == 8) return "grifone";
    if (sigla == "91a" && aereo == 12) return "";              // la livrea del XIII è già la sua
    if (((aereo == 8 || aereo == 14) && sigla == "77a") || (aereo == 9 && sigla == "30J") || (aereo == 6 && sigla == "74J") || (aereo == 13 && sigla == "68J")) return "";
    if (aereo == 18) return sigla == "J39" ? "corvo_nero" : "senza";      // la Jasta 39 il corvo, la 1 niente; della 31 si sa solo del diavolo di Boldt [dossier 46]
    if (aereo == 22) return sigla == "79a" ? "lupa" : "senza";            // la lupa nera sul fianco di tutta la squadriglia [fotografia, dossier 57]
    return aereo == 10 && (sigla == "28" || sigla == "45" || sigla == "66") ? "sq" + sigla : "senza";
}
std::string pittura_di(const Persona& p, int aereo) {
    if (p.pittura.empty()) return "senza";
    if (p.pittura == "falco") return aereo == 1 ? "falco" : aereo == 6 ? "lettera_l" : "senza";
    if (p.pittura == "cavallino" || p.pittura == "teschio") return aereo == 8 || aereo == 12 ? p.pittura : "senza";       // le fonti li mettono sullo SPAD
    if (p.pittura.starts_with("corvo") || p.pittura == "strisce" || p.pittura == "diavolo") return aereo == 18 ? p.pittura : "senza";
    if (p.pittura == "brumowski") return aereo == 1 ? "brumowski" : "senza";
    if (p.pittura == "mir") return aereo == 22 ? "" : "senza";            // la livrea del 27 è la macchina di Cerutti
    if (p.pittura == "barker") return aereo == 10 ? "barker" : "senza";
    return p.pittura;
}

std::vector<Occasione> occasioni_di(const Persona& p) {
    const auto& sc = Schieramento::piave();
    std::vector<Occasione> r;
    if (!p.pilota || p.sconosciuta) return r;
    int ultimo = ultimo_giorno();
    for (const auto& f : p.storia) if (f.come == Stato::caduto || f.come == Stato::prigioniero || f.come == Stato::congedo) ultimo = std::min(ultimo, f.giorno);
    for (std::size_t i = 0; i < p.percorso.size(); ++i) {
        const int q = sc.reparto(p.percorso[i].sigla);
        if (q < 0) continue;
        const Reparto& rep = sc.reparti[S(q)];
        const int da = std::max({p.percorso[i].giorno, primo_giorno(), rep.nasce()}), a = std::min({i + 1 < p.percorso.size() ? p.percorso[i + 1].giorno - 1 : ultimo, ultimo, rep.fine - 1});
        for (int giro = 0; giro < 2; ++giro) for (int g = da; g <= a; ++g) {      // al secondo giro l'altro tipo, dove i reparti ne avevano due
            if (giro && !rep.misto(g)) continue;
            const std::string& m = sc.tipi[S(giro ? rep.misto(g)->quale : rep.tipo(g))].modello;
            int aereo = -1;
            for (int k = 0; k < AEREI_IN_VOLO; ++k) if (m == file_di(k)) aereo = k;
            if (aereo < 0 || aereo_biposto(aereo) || std::any_of(p.storia.begin(), p.storia.end(), [&](const auto& f) { return f.come == Stato::ferito && g > f.giorno && g < f.giorno + 30; })) continue;
            if (!r.empty() && r.back().a == g - 1 && r.back().aereo == aereo && r.back().reparto == q) r.back().a = g;
            else r.push_back({g, g, aereo, q});
        }
    }
    return r;
}

const char* Sfida::nome(Come c) {
    static constexpr const char* N[]{"di fronte, alla pari", "voi più in alto", "più in alto l'altro", "voi in coda", "l'altro in coda"};
    return N[static_cast<std::size_t>(c)];
}

Duello Sfida::duello() const {
    const auto& sc = Schieramento::piave();
    const Persona& p = sc.assi[S(asso)];
    const Teatro& te = Teatro::piave();
    Duello d;
    d.libero = true, d.id = "sfida:" + p.nome, d.titolo = "Sfida a " + p.nome, d.luogo = "sul Piave, fra Nervesa e Ponte di Piave", d.giorno = giorno;
    const double alba = alba_di(giorno), sera = tramonto_di(giorno);
    d.ora = std::clamp(10.5, alba + 1, sera - 2);
    d.punto = te.da_geo(45.79, 12.36), d.punto.z = quota;
    Combattente lui, io;
    for (const auto& o : occasioni_di(p)) if (giorno >= o.da && giorno <= o.a) lui.aereo = o.aereo, lui.reparto = sc.reparti[S(o.reparto)].nome;
    lui.asso = asso, lui.nome = maiuscola(grado_al(p, giorno)) + " " + p.nome, lui.campo = casa_di(lui.aereo), lui.pittura = pittura_di(p, lui.aereo), lui.meta = true;
    io.nome = "Voi", io.aereo = aereo, io.reparto = "sfida libera", io.campo = casa_di(aereo), io.meta = true, io.bravura = 0.7;
    // si vengono incontro lungo il Piave, chi gioca da casa sua; in coda, a duecentocinquanta metri
    const V3 v = unita(aereo_nostro(aereo) ? V3{0.7, 0.7, 0} : V3{-0.7, -0.7, 0});
    const double av = std::atan2(v.y, v.x);
    io.prua = av, lui.prua = av + PI;
    io.posto = v * -1100.0, lui.posto = v * 1100.0;
    if (come == io_sopra) io.posto.z = 450;
    if (come == lui_sopra) lui.posto.z = 450;
    if (come == io_dietro) lui.prua = av, lui.posto = {}, io.posto = v * -260.0 + V3{0, 0, 60};
    if (come == lui_dietro) lui.prua = av, io.posto = {}, lui.posto = v * -260.0 + V3{0, 0, 60};
    d.chi = {io, lui};
    for (int parte = 0; parte < 2; ++parte)
        for (int i = 0; i < std::clamp(suoi, 0, 2); ++i) {
            Combattente g = parte ? lui : io;
            const V3 o{std::cos(g.prua), std::sin(g.prua), 0}, l{-o.y, o.x, 0};
            g.asso = -1, g.nome = parte ? "Un gregario di " + p.nome : "Un vostro gregario", g.dietro.clear(), g.pittura = "senza", g.meta = false, g.si_vola = false, g.bravura = 0.5;
            g.ruolo = Combattente::Ruolo::gregario, g.di = parte, g.posto = g.posto - o * 70.0 + l * (i ? 70.0 : -70.0) + V3{0, 0, 35};
            d.chi.push_back(std::move(g));
        }
    d.racconto = "Uno scontro che non c'è mai stato, con chi c'era davvero: " + lui.nome + ", " + lui.reparto + ". " + p.nota;
    d.stima = "Tutto, tranne chi è, quando c'era e con che cosa volava.";
    return d;
}

bool Duello::nostro(int i) const { return aereo_nostro(chi[S(i)].aereo); }
bool Duello::ha_mete(bool nostri) const {
    return std::any_of(chi.begin(), chi.end(), [&](const auto& c) { return c.meta && aereo_nostro(c.aereo) == nostri; });
}
std::string Duello::compito(int lato) const {
    const auto& io = chi[S(lato)];
    const bool noi = nostro(lato);
    std::vector<std::string> n;
    for (std::size_t i = 0; i < chi.size(); ++i) if (chi[i].meta && nostro(static_cast<int>(i)) != noi) n.push_back(chi[i].asso >= 0 ? Schieramento::piave().assi[S(chi[i].asso)].nome : aereo_biposto(chi[i].aereo) ? "il biposto" : "l'altro caccia");
    if (!palloni.empty()) return "Dare fuoco al pallone prima che lo tirino giù, e uscirne vivo.";
    if (io.ruolo == Combattente::Ruolo::ricognitore) return "Passare le linee e restare interi.";
    if (std::any_of(chi.begin(), chi.end(), [&](const auto& c) { return c.protetto && aereo_nostro(c.aereo) == noi; })) return "Il biposto deve tornare a casa.";
    if (n.empty()) return "Uscirne vivi: abbatterli o farli desistere.";
    if (n.size() > 1) return "Abbatterli o costringerli a terra, tutti e " + std::string(n.size() == 2 ? "due." : n.size() == 3 ? "tre." : "quattro.");
    return "Abbattere o costringere a terra " + n[0] + ".";
}

Ordine Duello::ordine(int lato, std::uint64_t seme) const {
    const auto& io = chi[S(lato)];
    Ordine o;
    o.compito = Compito::caccia, o.aereo = io.aereo, o.avversari = 0, o.da_terra = false, o.seme = seme, o.giorno = giorno;
    o.ora = std::fmod(ora + (nostro(lato) ? legale(giorno) : legale_austriaca(giorno)) + 24, 24.0);
    o.tempo = DEL_GIORNO;
    // quel giorno si volò: se il clima che ricostruiamo dice il contrario, ha torto lui, e il cielo è sereno
    if (const Meteo m = o.cielo(ora); m.nubi > 0.55 || m.pioggia > 0.05 || m.visibile < 9000 || m.nebbia_cima > 30) o.tempo = 0;
    o.casa = io.campo, o.reparto = io.reparto, o.luogo = luogo, o.data = data_scritta(giorno);
    o.testo = {racconto, compito(lato)};
    const V3 dove = io.rotta.empty() ? punto : punto + io.posto + io.rotta.back();       // un ricognitore ha la sua strada, chi combatte resta lì
    o.meta = o.meta_b = punto, o.tappe = {io.rotta.size() > 2 ? Tappa{punto + io.posto + io.rotta.front(), "le ultime lastre"} : Tappa{dove, io.rotta.empty() ? luogo : "di qua dalle linee"}, {dove, io.rotta.empty() ? luogo : "di qua dalle linee"}};
    if (!palloni.empty()) {        // coi razzi, contro un pallone: il resto lo sa già il compito
        o.compito = Compito::pallone, o.allestimento.razzi = 8, o.lavoro = 0;
        o.meta = o.meta_b = palloni[0].dove, o.tappe = {{V3{palloni[0].dove.x, palloni[0].dove.y, punto.z}, "il pallone"}};
    }
    o.duello = std::make_shared<const Duello>(*this), o.lato = lato;
    return o;
}

LibroDuelli LibroDuelli::leggi(const std::string& percorso) {
    LibroDuelli l;
    l.dove = percorso;
    std::ifstream f(percorso);
    for (std::string r; std::getline(f, r);) {          // esito lato secondi vittorie id: l'id in fondo, che può avere spazi
        std::istringstream s(r);
        Partita p;
        if (s >> p.esito >> p.lato >> p.secondi >> p.vittorie && std::getline(s >> std::ws, p.id) && !p.id.empty() && p.esito >= 0 && p.esito <= 3) {
            if (p.id[0] == '~') p.lento = true, p.id.erase(0, 1);      // la tilde: al rallentatore
            l.fatte.push_back(std::move(p));
        }
    }
    return l;
}
bool LibroDuelli::aggiungi(const Partita& p) {
    fatte.push_back(p);
    if (dove.empty()) return true;
    std::ofstream f = in_coda(dove);
    f << p.esito << ' ' << p.lato << ' ' << p.secondi << ' ' << p.vittorie << ' ' << (p.lento ? "~" : "") << p.id << '\n';
    return static_cast<bool>(f.flush());
}
LibroDuelli::Somma LibroDuelli::somma(const std::string& id, int lato) const {
    Somma s;
    for (const auto& p : fatte)
        if (p.id == id && (lato < 0 || p.lato == lato)) {
            ++s.volte, s.vinti += p.esito == 1, s.persi += p.esito == 2;
            int& meglio = p.lento ? s.svelto_lento : s.svelto;
            if (p.esito == 1 && (!meglio || p.secondi < meglio)) meglio = p.secondi;
        }
    return s;
}

// ---------------------------------------------------------------- in scena

void Sortita::prepara_duello(Scena& z) {
    const Duello& d = *ordine.duello;
    const auto& sc = Schieramento::piave();
    const bool noi = d.nostro(ordine.lato);
    std::vector<int> corpo(d.chi.size(), -1);
    corpo[S(ordine.lato)] = 0;
    duello_chi_ = {{ordine.lato, 0}};
    z.corpi[0].pittura = d.chi[S(ordine.lato)].pittura;
    Volante mio;                                         // l'automatico vola come chi sta in quel posto
    mio.a.bravura = d.chi[S(ordine.lato)].bravura;
    if (const int a = d.chi[S(ordine.lato)].asso; a >= 0) vesti(mio, sc.assi[S(a)], nullptr);
    duello_ = mio.a, duello_.casa = noi ? -2.4 : 0.6, spia_.nervi = 0.9;
    for (int giro = 0; giro < 2; ++giro)                 // prima chi comanda, poi chi segue
        for (std::size_t i = 0; i < d.chi.size(); ++i) {
            const auto& c = d.chi[i];
            const bool segue_ = c.ruolo == Combattente::Ruolo::gregario;
            if (static_cast<int>(i) == ordine.lato || segue_ != (giro == 1)) continue;
            auto& k = metti_volante(z, c.aereo, d.punto + c.posto, c.prua, c.ruolo == Combattente::Ruolo::ricognitore ? Ruolo_::ricognitore : segue_ ? Ruolo_::gregario : Ruolo_::caccia, c.bravura);
            auto& v = z.corpi[S(k.corpo)];
            v.pittura = c.pittura, corpo[i] = k.corpo, duello_chi_.push_back({static_cast<int>(i), k.corpo});
            if (c.velocita > 0) v.vel = unita(v.vel) * c.velocita;
            if (c.asso >= 0) vesti(k, sc.assi[S(c.asso)], nullptr);
            k.a.pazienza = d.libero ? 900 : d.ha_mete(!d.nostro(static_cast<int>(i))) ? z.caso.uniforme(300, 420) : z.caso.uniforme(200, 300);
            if (segue_) k.capo = c.di >= 0 && corpo[S(c.di)] >= 0 ? corpo[S(c.di)] : 0;
            if (c.ruolo == Combattente::Ruolo::ricognitore) for (const V3& r : c.rotta) k.r.tappe.push_back(d.punto + c.posto + r);
        }
    for (auto& k : chi_) {                               // ognuno sa da che parte sono gli altri
        double q = 1e18;
        for (std::size_t i = 0; i < d.chi.size(); ++i) {
            const V3 p = d.punto + d.chi[i].posto;
            if ((d.nostro(static_cast<int>(i)) == noi) == k.nostro) continue;
            if (const double l = norma(p - z.corpi[S(k.corpo)].pos) * (d.chi[i].meta ? 0.5 : 1); l < q) q = l, k.cerca = p, k.ha_cerca = true;
        }
    }
    in_lavoro_ = decollato_ = spia_messa_ = true, t0_ = z.t, tappa = 0;
}

int Sortita::sorte_di(const Scena& z, int posto) const {      // 0 vola, 1 a terra o perduto, 2 se n'è andato
    for (const auto& [i, c] : duello_chi_) {
        if (i != posto) continue;
        if (c == 0) return !z.pilota_di(z.corpi[0].numero).vivo || z.corpi[0].rottame || saltato_ || (z.corpi[0].a_terra && !tornati_) ? 1 : 0;
        for (const auto& k : chi_) if (k.corpo == c) return k.contato ? 1 : k.in_salvo ? 2 : 0;
    }
    return 2;
}

void Sortita::conta_duello(const Scena& z) {
    if (compiuto_ || fallito_) return;
    const Duello& d = *ordine.duello;
    const bool noi = d.nostro(ordine.lato);
    const auto& io = d.chi[S(ordine.lato)];
    if (sorte_di(z, ordine.lato) == 1) return void(fallito_ = true), void(fine_duello_ = z.t);
    int mete = 0, giu = 0, via = 0, nemici_ = 0, fuori = 0, protetti = 0, salvi = 0, perduti = 0;
    for (std::size_t i = 0; i < d.chi.size(); ++i) {
        const auto& c = d.chi[i];
        const int s = sorte_di(z, static_cast<int>(i));
        if (d.nostro(static_cast<int>(i)) != noi) {
            ++nemici_, fuori += s != 0;
            for (const auto& k : chi_)                    // chi ha voltato la prua a casa non è più un pericolo
                for (const auto& [j, corpo] : duello_chi_)
                    if (j == static_cast<int>(i) && corpo == k.corpo && s == 0 && c.ruolo != Combattente::Ruolo::ricognitore && k.a.fa == Avversario::Fa::rientra && norma(z.corpi[S(corpo)].pos - z.corpi[0].pos) > 1800) ++fuori;
            if (c.meta) ++mete, giu += s == 1, via += s == 2;
        } else if (c.protetto) {
            ++protetti, perduti += s == 1, salvi += s == 2;
        }
    }
    auto finisce = [&](bool bene, const char* t, const char* perche) {
        fine_duello_ = z.t;
        if (bene) compi(t, perche, d.palloni.empty() ? Azione::nemico_abbattuto : Azione::pallone);
        else fallito_ = true, fatti.push_back({Azione::incontro, 3, t, perche});
        dillo(perche);
    };
    if (!d.palloni.empty() && !z.palloni.empty()) {
        const auto& b = z.palloni[0];
        fatto_ = b.vivo() ? std::min(0.6, b.fori / 60.0) : 1;
        if (!b.vivo()) return finisce(true, "Pallone in fiamme", b.da_razzo ? "un razzo ha acceso l'idrogeno: il pallone è vostro" : "il pallone è vostro");
        if (b.cavo >= 25) a_verricello_ = -1;
        else if (a_verricello_ < 0) a_verricello_ = z.t, dillo("il pallone è a terra: resta un minuto per dargli fuoco lì");
        if (a_verricello_ >= 0 && z.t - a_verricello_ > 60) return finisce(false, "Pallone a terra", "l'hanno tirato giù in tempo: oggi non osserva più, ma domani sì");
        if (tornati_ || (z.t - t0_ > 45 && norma(V3{b.pos.x - z.corpi[0].pos.x, b.pos.y - z.corpi[0].pos.y, 0}) > 9000)) return finisce(false, "Niente di fatto", "siete lontano, e il pallone è ancora su");
        return;
    }
    if (perduti) return finisce(false, "Il biposto è perduto", "il biposto che scortavate è perduto");
    if (mete && giu == mete) return finisce(true, "Duello vinto", mete == 1 ? "è a terra: il duello è vostro" : "sono a terra: il duello è vostro");
    if (protetti && salvi == protetti) return finisce(true, "Il biposto è salvo", "il biposto è lontano, al sicuro");
    if (protetti && fuori == nemici_) return finisce(true, "Il biposto è salvo", "se ne vanno: il biposto è salvo");
    const V3 p = z.corpi[0].pos;
    if (io.ruolo == Combattente::Ruolo::ricognitore && std::abs(Teatro::piave().dal_fronte(p.x, p.y)) > 1500 && Teatro::piave().nostra(p.x, p.y) == noi) return finisce(true, "Di qua dalle linee", "siete di qua dalle linee: ce l'avete fatta");
    if (!mete && fuori == nemici_) return finisce(true, "Se ne sono andati", "non ne resta nessuno: ce l'avete fatta");
    if (mete && giu && giu + via == mete && !protetti) return finisce(true, "Duello vinto", giu > 1 ? "gli altri se ne sono andati: il cielo è vostro" : "uno è a terra, e non ne resta nessuno: il cielo è vostro");
    if (mete && giu + via == mete && !protetti) return finisce(false, "Niente di fatto", via > 1 ? "se ne sono andati" : "se n'è andato, è troppo lontano");
    fatto_ = mete ? static_cast<double>(giu) / mete : static_cast<double>(fuori) / std::max(1, nemici_);
}

Partita Sortita::partita(const Scena& z) const {
    Partita p;
    if (ordine.scenario) {
        const Esito e = esito(z);
        p.id = "missione:" + ordine.scenario->id, p.vittorie = vittorie, p.secondi = static_cast<int>(std::lround(z.t - parte_));
        return p.esito = e.compiuto ? 1 : e.perso ? 2 : fallito_ || tornati_ ? 3 : 0, p;
    }
    if (!ordine.duello) return p;
    const bool giu = sorte_di(z, ordine.lato) == 1;
    p.id = ordine.duello->id, p.lato = ordine.lato, p.vittorie = vittorie, p.secondi = static_cast<int>(std::lround((fine_duello_ >= 0 ? fine_duello_ : z.t) - 1.5));
    p.esito = compiuto_ ? 1 : giu ? 2 : fallito_ ? 3 : 0;
    // di due che si perdono di vista nessuno ha vinto; chi doveva riportare a casa il biposto, e l'ha perso, sì che ha perso
    if (p.esito == 3) for (std::size_t i = 0; i < ordine.duello->chi.size(); ++i) if (const auto& c = ordine.duello->chi[i]; c.protetto && aereo_nostro(c.aereo) == aereo_nostro(ordine.aereo) && sorte_di(z, static_cast<int>(i)) == 1) p.esito = 2;
    return p;
}

Esito Sortita::esito_duello(const Scena& z) const {
    const Duello& d = *ordine.duello;
    const Partita p = partita(z);
    Esito e;
    e.compiuto = p.esito == 1, e.rientrato = tornati_, e.perso = sorte_di(z, ordine.lato) == 1;
    e.titolo = p.esito == 1 ? (e.perso ? "A CARO PREZZO" : "DUELLO VINTO") : p.esito == 2 ? "DUELLO PERSO" : p.esito == 3 ? "NIENTE DI FATTO" : "DUELLO INTERROTTO";
    for (std::size_t i = 0; i < d.chi.size(); ++i) {
        const int s = sorte_di(z, static_cast<int>(i));
        const auto& c = d.chi[i];
        const Velivolo* v = nullptr;
        for (const auto& [j, corpo] : duello_chi_) if (j == static_cast<int>(i)) v = &z.corpi[S(corpo)];
        std::string come = "ancora in volo";
        if (s == 2) come = "se ne va";
        if (s == 1 && v) {
            const Pilota& u = z.pilota_di(v->numero);
            come = !u.vivo ? "cade: " + (u.causa.empty() ? std::string("muore") : u.causa) : saltato(z, v->numero, 0) ? "si lancia" : "a terra, vivo";
        }
        e.righe.push_back((static_cast<int>(i) == ordine.lato && !d.libero ? c.nome + " (voi)" : c.nome) + ": " + come + ".");
    }
    for (std::size_t i = 0; i < d.palloni.size() && i < z.palloni.size(); ++i) {
        const auto& b = z.palloni[i];
        const std::string osservatore = !b.uomo.vivo ? " L'osservatore è morto." : b.dove == Pallone::Uomo_::cesta ? "" : " L'osservatore si è salvato col paracadute.";
        e.righe.push_back("Il pallone di " + d.palloni[i].luogo + (b.vivo() ? b.cavo < 25 ? ": tirato giù." : b.allarme > 0 ? ": lo stanno tirando giù." : ": ancora su." : b.da_razzo ? ": in fiamme, acceso da un razzo." : ": in fiamme.") + osservatore);
        if (b.sfondato) e.righe.push_back("Ci siete passati dentro.");
    }
    if (vittorie) e.righe.push_back(vittorie == 1 ? "Uno l'avete colpito voi." : "Li avete colpiti voi.");
    if (!d.fine.empty() && partita(z).esito) e.righe.push_back("Allora andò così. " + d.fine);
    return e;
}

}  // namespace kots
