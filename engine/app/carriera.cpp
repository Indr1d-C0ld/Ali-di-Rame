#include "carriera.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>

#include "grafica/rumore.hpp"
#include "icone.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr int PER_FILA = 13;      // icone per ogni fila
constexpr Rettangolo LIBRO{12, 12, 574, 516}, FIANCO{598, 12, 350, 516};
constexpr int X0 = 28, X1 = 572, MX0 = 612, MX1 = 934, FONDO = 520;
const char* const FOGLI_[]{"Oggi", "Posta", "Libretto", "Reparto", "Officina", "Conti", "Obiettivi", "Aereo"};
const char* const MESI[]{"nov", "dic", "gen", "feb", "mar", "apr", "mag", "giu", "lug", "ago", "set", "ott", "nov"};
const char* const EMBLEMI[]{"-", "stella", "cuore", "quadri", "fiori", "picche", "ferro", "fulmine", "luna", "sole", "ancora", "freccia", "quadrifoglio", "rondine", "scacchi", "bersaglio", "ics"};
const char* const EMBLEMI_[]{"nessuno", "una stella", "un cuore", "un quadro di carte", "un fiore di carte", "una picca", "un ferro di cavallo", "un fulmine", "la luna", "il sole", "un'ancora", "una freccia", "un quadrifoglio", "una rondine", "una scacchiera", "un bersaglio", "una ics"};
constexpr int DISEGNI = 17, LETTERE = 36;             // poi le lettere e le cifre
const char* const COLORI[]{"-", "bianco", "nero", "rosso", "giallo", "verde", "blu"};
const char* const COSE[]{"emblema", "colore", "tondo sotto", "fascia", "muso"};
const char* arma_di(Bandiera p, int giorno, bool marina = false) {         // il 1° aprile 1918 il Royal Flying Corps e l'aviazione della Marina diventano la Royal Air Force
    return p == Bandiera::italiana ? marina ? "Regia Marina" : "Regio Esercito" : p == Bandiera::austriaca ? marina ? "k.u.k. Kriegsmarine" : "k.u.k. Luftfahrtruppen" : p == Bandiera::tedesca ? "Deutsche Luftstreitkräfte" : giorno < giorno_di(1918, 4, 1) ? "Royal Flying Corps" : "Royal Air Force";
}

void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string f(const char* s, double a = 0, double b = 0, double c = 0) {
    char r[240];
    std::snprintf(r, sizeof r, s, a, b, c);
    return r;
}
std::string ore(double h) { h = std::fmod(h + 24, 24.0); return f("%.0f.%02.0f", std::floor(h), std::floor((h - std::floor(h)) * 60 + 1e-6)); }
std::string breve(int g) { const Data d = data_di(g); return f("%.0f.%.0f.%02.0f", d.giorno, d.mese, d.anno % 100); }
double orologio(Bandiera p, int g) { return alleata(p) ? legale(g) : legale_austriaca(g); }
bool assente(Stato s) { return s != Stato::attivo; }
std::vector<int> inizi() {                            // il primo di ogni mese, e le vigilie che contano
    std::vector<int> v{primo_giorno()};
    for (int m = 12; m <= 22; ++m) v.push_back(giorno_di(1917 + (m - 1) / 12, (m - 1) % 12 + 1, 1));
    v.push_back(giorno_di(1918, 6, 10)), std::sort(v.begin(), v.end());
    std::erase_if(v, [](int g) { return g < primo_giorno() || g > ultimo_giorno() - 7; });
    return v;
}
}  // namespace

Scrivania::Scrivania(Obiettivi& o, std::string cartella)
    : ob_(o), cartella_(std::move(cartella)), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")), grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")),
      medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")), macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")) {
    legno(tavolo_), foglio_bianco(tavolo_, LIBRO, 0.89, 1810), foglio_bianco(tavolo_, FIANCO, 0.92, 1820);
    rileggi();
}

void Scrivania::rileggi() {
    elenco_.clear();
    for (int i = 0; i < POSTI; ++i) elenco_.push_back(cartella_.empty() ? Carriera::Riassunto{} : Carriera::riassunto(file(i) + ".txt"));
}

void Scrivania::rumore(Specie s, double p, double fr) {
    Impulso i;
    i.t = t_, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(t_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

// ---------------------------------------------------------------- cominciare e riprendere

std::vector<int> Scrivania::reparti_possibili() const { return Carriera::reparti_aperti(a_.parte, a_.giorno); }

void Scrivania::suggerisci() {                        // un nome del posto, un paese, un mestiere: si può cambiare
    const auto v = reparti_possibili();
    if (v.empty()) return;
    const Persona p = Schieramento::piave().inventa(a_.seme + static_cast<std::uint64_t>(altro_nome_) * 131, v[S(quale_ % static_cast<int>(v.size()))], 90 + altro_nome_ % 300, true, true);
    a_.nome = p.nome, a_.dove = p.dove, a_.prima = p.prima;
}

void Scrivania::apri(int posto) {
    posto_ = posto;
    c_ = Carriera::leggi(file(posto) + ".txt");
    if (!c_) return di("quel foglio non si legge");
    foglio_ = oggi, scelto_ = 0, foto_.clear(), fermo_ = 0;
    std::fill(std::begin(riga_), std::end(riga_), 0), std::fill(std::begin(cima_), std::end(cima_), 0);
    leggi_segno(), prendi(0), ob_.carriera(*c_), rumore(Specie::carta, 0.5, 260);
}

bool Scrivania::comincia(const Carriera::Anagrafe& a, int posto) {
    posto_ = posto;
    c_ = Carriera::crea(cartella_.empty() ? "" : file(posto) + ".txt", a);
    if (!c_) return nuova_ = false, rileggi(), di("in quel posto c'è già un foglio: non ci si scrive sopra"), false;
    if (!cartella_.empty()) { std::error_code e; std::filesystem::remove(segni(), e); }       // le buche di chi c'era prima
    nuova_ = false, foglio_ = posta, scelto_ = 0, foto_.clear(), fermo_ = 0;
    std::fill(std::begin(riga_), std::end(riga_), 0), std::fill(std::begin(cima_), std::end(cima_), 0);
    leggi_segno(), prendi(0), ob_.carriera(*c_), rumore(Specie::timbro, 0.8, 200);
    return true;
}

// ---------------------------------------------------------------- il segno

std::string Scrivania::segno_scritto() const {
    const int e = segno_[0];
    std::string s = e < DISEGNI ? EMBLEMI[e] : std::string(1, static_cast<char>(e - DISEGNI < 26 ? 'A' + e - DISEGNI : '0' + e - DISEGNI - 26));
    s += std::string(":") + COLORI[segno_[1] + 1];
    for (int i = 2; i < 5; ++i) s += std::string(":") + COLORI[segno_[S(i)]];
    return segno_[0] == 0 && segno_[3] == 0 && segno_[4] == 0 ? "" : s;
}
void Scrivania::leggi_segno() {
    segno_ = {0, 1, 0, 0, 0};
    std::vector<std::string> v(1);
    for (char ch : c_->segno()) if (ch == ':') v.emplace_back(); else v.back() += ch;
    if (v.size() < 5) return;
    for (int i = 0; i < DISEGNI; ++i) if (v[0] == EMBLEMI[i]) segno_[0] = i;
    if (v[0].size() == 1 && v[0] != "-") segno_[0] = DISEGNI + (v[0][0] >= 'A' ? v[0][0] - 'A' : 26 + v[0][0] - '0');
    for (int k = 1; k < 5; ++k) for (int i = 0; i < 7; ++i) if (v[S(k)] == COLORI[i]) segno_[S(k)] = k == 1 ? std::max(0, i - 1) : i;
}

// ---------------------------------------------------------------- scegliere

void Scrivania::prendi(int quale) {
    if (!c_) return;
    const auto& v = c_->ordini();
    if (v.empty()) return;
    scelto_ = std::clamp(quale, 0, static_cast<int>(v.size()) - 1), ordine_ = v[S(scelto_)].o, perche_ = v[S(scelto_)].perche;
}

std::vector<std::pair<std::string, std::string>> Scrivania::voci() const {
    std::vector<std::pair<std::string, std::string>> v;
    if (!c_ || c_->incarico() == Incarico::gregario || ordine_.aereo != c_->aereo()) return v;
    if (c_->incarico() == Incarico::comandante) v.push_back({"il reparto", Carriera::nome_di(c_->consegna())}), v.push_back({"compito", nome_di(ordine_.compito)}), v.push_back({"partenza", "ore " + ore(ordine_.ora)});
    if (c_->massimo_pattuglia() > 0) {
        if (c_->incarico() >= Incarico::capopattuglia) v.push_back({"formazione", nome_di(ordine_.pattuglia.schiera)}), v.push_back({"con voi", std::to_string(ordine_.pattuglia.altri)});
        for (std::size_t i = 0; i < ordine_.pattuglia.chi.size(); ++i) if (const Persona* p = c_->fronte().persona(ordine_.pattuglia.chi[i])) v.push_back({"n. " + std::to_string(i + 2), p->firma()});
    }
    return v;
}

int Scrivania::righe() const {
    if (!c_) return nuova_ ? 8 : POSTI;
    switch (foglio_) {
        case oggi: return const_cast<Carriera&>(*c_).ordini().empty() ? 0 : static_cast<int>(const_cast<Carriera&>(*c_).ordini().size() + voci().size());
        case posta: return static_cast<int>(c_->posta().size());
        case libretto: return static_cast<int>(c_->libretto().size());
        case il_reparto: return static_cast<int>(altri_.size());
        case officina: return static_cast<int>(c_->officina().macchine.size());
        case obiettivi: return static_cast<int>(Obiettivi::tutti().size());
        case aereo: return 5;
        default: return 0;
    }
}

void Scrivania::cambia(int d) {
    if (!c_ && nuova_) {
        const auto gg = inizi();
        switch (voce_) {
            case 0: altro_nome_ = std::max(0, altro_nome_ + d), suggerisci(); break;
            case 1: a_.parte = static_cast<Bandiera>((static_cast<int>(a_.parte) + d + 3) % 3), quale_ = 0, suggerisci(); break;
            case 2: if (a_.parte == Bandiera::britannica) return di("negli Squadron da caccia si vola quasi solo da ufficiali"); a_.ufficiale = !a_.ufficiale; break;
            case 3: { const int n = static_cast<int>(reparti_possibili().size()); if (n) quale_ = (quale_ + d + n) % n; break; }
            case 4: quando_ = std::clamp(quando_ + d, 0, static_cast<int>(gg.size()) - 1), a_.giorno = gg[S(quando_)], quale_ = 0; break;
            case 5: a_.clemente = !a_.clemente; break;
            case 6: a_.storico = !a_.storico; break;
            default: return;
        }
        return rumore(Specie::tasto, 0.25, 320);
    }
    if (!c_) return;
    if (foglio_ == oggi) {
        const int n = static_cast<int>(c_->ordini().size()), k = riga_[oggi] - n;
        const auto v = voci();
        if (k < 0 || k >= static_cast<int>(v.size())) return;
        auto& p = ordine_.pattuglia;
        const std::string& che = v[S(k)].first;
        const auto liberi = c_->disponibili(ordine_.solare());
        if (che == "il reparto") {
            c_->consegna(static_cast<Consegna>((static_cast<int>(c_->consegna()) + d + CONSEGNE) % CONSEGNE));
            di(std::string("Da domani. ") + Carriera::spiega(c_->consegna()));
        } else if (che == "compito" || che == "partenza") {
            int c = static_cast<int>(ordine_.compito);
            double h = ordine_.solare();
            if (che == "compito") do c = (c + d + COMPITI) % COMPITI; while (!adatto(static_cast<Compito>(c), ordine_.aereo));
            else {
                h += 0.5 * d;
                const bool buio = aereo_notturno(ordine_.aereo) || aereo_grande(ordine_.aereo) || ordine_.al_buio();
                const double su = alba_di(c_->giorno()) + 0.2, giu = tramonto_di(c_->giorno());
                if (h < c_->ora() + 0.2 || (!buio && (h < su || h > giu - 1.0)) || h > 23.7) return di("a quell'ora no");
            }
            const Schiera s = p.schiera;
            auto q = c_->foglio(static_cast<Compito>(c), h, ordine_.avversari, ordine_.seme + (che == "compito" ? 1 : 0), scelto_);
            { const Allestimento era = ordine_.allestimento; ordine_ = std::move(q.o), ordine_.pattuglia.schiera = s, ordine_.allestimento = era; }
        } else if (che == "formazione") p.schiera = static_cast<Schiera>((static_cast<int>(p.schiera) + d + SCHIERE) % SCHIERE);
        else if (che == "con voi") {
            const int m = std::min(c_->massimo_pattuglia(), static_cast<int>(liberi.size()));
            p.altri = std::clamp(p.altri + d, 0, m);
            while (static_cast<int>(p.chi.size()) > p.altri) p.chi.pop_back();
            for (const Persona* l : liberi) if (static_cast<int>(p.chi.size()) < p.altri && std::find(p.chi.begin(), p.chi.end(), l->id) == p.chi.end()) p.chi.push_back(l->id);
            p.posto = p.altri ? Pattuglia::Posto::capo : Pattuglia::Posto::nessuno;
        } else {                                      // un nome: il prossimo che non vola già
            const std::size_t i = S(std::atoi(che.c_str() + 3) - 2);
            int da = 0;
            for (std::size_t j = 0; j < liberi.size(); ++j) if (liberi[j]->id == p.chi[i]) da = static_cast<int>(j);
            for (std::size_t j = 1; j <= liberi.size(); ++j) {
                const int id = liberi[S(((da + d * static_cast<int>(j)) % static_cast<int>(liberi.size()) + static_cast<int>(liberi.size())) % static_cast<int>(liberi.size()))]->id;
                if (std::find(p.chi.begin(), p.chi.end(), id) == p.chi.end()) { p.chi[i] = id; break; }
            }
        }
        rumore(Specie::tasto, 0.25, 320);
    } else if (foglio_ == aereo) {
        const int k = riga_[aereo], n = k == 0 ? DISEGNI + LETTERE : k == 1 ? 6 : 7;
        segno_[S(k)] = (segno_[S(k)] + d + n) % n, fermo_ = 0, rumore(Specie::tasto, 0.25, 320);
    } else if (foglio_ == obiettivi) riga_[obiettivi] = std::clamp(riga_[obiettivi] + d, 0, righe() - 1), rumore(Specie::tasto, 0.2, 340);
}

void Scrivania::vai(Foglio q) {
    foglio_ = q, fermo_ = 0, rumore(Specie::carta, 0.4, 300);
    if (q == il_reparto && c_) {
        altri_ = Carriera::reparti_aperti(c_->anagrafe().parte, c_->giorno());
        std::erase_if(altri_, [&](int k) { return Schieramento::piave().reparti[S(k)].marina != c_->reparto().marina; });
        std::erase(altri_, c_->voi().reparto);
        riga_[q] = std::clamp(riga_[q], 0, std::max(0, static_cast<int>(altri_.size()) - 1));
    }
}
void Scrivania::lettere(const std::vector<Lettera>& l) {
    ob_.carriera(*c_), prendi(0), riga_[oggi] = 0;
    if (l.empty()) return;
    foto_.erase("voi"), riga_[posta] = cima_[posta] = static_cast<int>(l.size()) - 1, vai(posta), cima_[posta] = 0;       // si comincia dalla più vecchia delle nuove
    rumore(Specie::carta, 0.6, 240);
}
void Scrivania::tornati(const std::vector<Lettera>& l) { foglio_ = libretto, riga_[libretto] = cima_[libretto] = 0, foto_.clear(), lettere(l); }

Scrivania::Fa Scrivania::firma() {
    if (c_->ordini().empty()) return di(c_->niente()), Fa::niente;
    c_->prepara(ordine_), rumore(Specie::timbro, 0.9, 190);
    return Fa::vola;
}

Scrivania::Fa Scrivania::premi(Tasto k) {
    using T = Tasto;
    if (k != T::cancella) cancella_ = 0;
    if (k == T::carico) return sugli_ordini() ? Fa::carico : Fa::niente;
    if (!c_) {
        if (nuova_) {
            if (k == T::su || k == T::giu) voce_ = std::clamp(voce_ + (k == T::giu ? 1 : -1), 0, 7), rumore(Specie::tasto, 0.2, 340);
            else if (k == T::prima || k == T::dopo) cambia(k == T::dopo ? 1 : -1);
            else if (k == T::foglio || k == T::un_altro) ++altro_nome_, suggerisci();
            else if (k == T::cancella && voce_ == 0) { while (!a_.nome.empty() && (static_cast<unsigned char>(a_.nome.back()) & 0xC0) == 0x80) a_.nome.pop_back(); if (!a_.nome.empty()) a_.nome.pop_back(); }
            else if (k == T::esci) nuova_ = false;
            else if (k == T::apri) {
                const auto v = reparti_possibili();
                while (!a_.nome.empty() && a_.nome.back() == ' ') a_.nome.pop_back();
                if (a_.nome.empty()) return di("manca il nome"), Fa::niente;
                if (v.empty()) return di("quel giorno non c'è nessun reparto a cui presentarsi"), Fa::niente;
                a_.reparto = v[S(quale_ % static_cast<int>(v.size()))], comincia(a_, posto_);
            }
            return Fa::niente;
        }
        if (k == T::su || k == T::giu) posto_ = (posto_ + (k == T::giu ? 1 : POSTI - 1)) % POSTI, rumore(Specie::tasto, 0.2, 340);
        else if (k == T::esci) return Fa::chiudi;
        else if (const auto& r = elenco_[S(posto_)]; k == T::cancella && (r.c_e || r.guasto)) {         // non si butta niente: il foglio cambia nome
            if (++cancella_ < 2) return di("ancora una volta, e il foglio " + (r.nome.empty() ? "" : "di " + r.nome + " ") + "va in archivio"), Fa::niente;
            std::error_code e, senza;
            for (int n = 1; n < 1000; ++n) if (const std::string via = cartella_ + "carriera/archivio_" + std::to_string(n); !std::filesystem::exists(via + ".txt")) { std::filesystem::rename(file(posto_) + ".txt", via + ".txt", e); if (!e) std::filesystem::rename(segni(), via + ".segni", senza); break; }
            if (e) di("il foglio non si è potuto mettere in archivio: la cartella non si lascia scrivere");
            cancella_ = 0, rileggi(), rumore(Specie::carta, 0.6, 240);
        } else if (k == T::apri) {
            if (elenco_[S(posto_)].c_e) apri(posto_);
            else if (elenco_[S(posto_)].guasto) di("questo foglio c'è, ma non si legge: " + elenco_[S(posto_)].perche + ". Canc lo mette in archivio, senza buttarlo");
            else {
                nuova_ = true, voce_ = 0, a_ = {}, a_.ufficiale = true, a_.seme = static_cast<std::uint64_t>(Casuale(static_cast<std::uint64_t>(t_ * 1000) * 7919 + static_cast<std::uint64_t>(posto_)).uniforme() * 1e6) + 1;
                quando_ = 4, a_.giorno = inizi()[4], quale_ = 0, altro_nome_ = 0, suggerisci(), rumore(Specie::carta, 0.5, 260);
            }
        }
        return Fa::niente;
    }
    if (k == T::esci) return c_.reset(), rileggi(), Fa::niente;
    if (k == T::foglio || k == T::foglio_prima) return vai(static_cast<Foglio>((foglio_ + (k == T::foglio ? 1 : FOGLI - 1)) % FOGLI)), Fa::niente;
    const auto aperte = c_->aperte();
    if ((k == T::si || k == T::no) && !aperte.empty()) return lettere(c_->rispondi(aperte[0]->numero, k == T::si)), foto_.clear(), Fa::niente;
    if (k == T::giorno || k == T::settimana) {
        if (c_->fine() != Carriera::Fine::no) return Fa::niente;
        const int da = c_->giorno();
        const auto l = c_->riposa(k == T::giorno ? 1 : c_->in_servizio() ? 7 : 200);
        lettere(l), rumore(Specie::carta, 0.4, 280);
        if (l.empty()) di(c_->giorno() - da == 1 ? "È passato un giorno." : f("Sono passati %.0f giorni.", c_->giorno() - da));
        return Fa::niente;
    }
    if (k == T::licenza) return di(c_->chiedi_licenza()), lettere({}), Fa::niente;
    if (k == T::reparto && foglio_ == il_reparto && !altri_.empty()) {
        const std::size_t n = c_->posta().size();
        di(c_->chiedi_reparto(altri_[S(riga_[il_reparto])]));
        if (c_->posta().size() > n) foto_.clear(), lettere({c_->posta().back()});
        return Fa::niente;
    }
    if ((k == T::revisione || k == T::precedenza) && foglio_ == officina) {
        if (const Macchina* m = macchina_scelta()) di(k == T::revisione ? c_->revisiona(m->numero) : c_->dai_precedenza(m->numero)), prendi(0), rumore(Specie::tasto, 0.4, 200);
        return Fa::niente;
    }
    if (k == T::su || k == T::giu || k == T::pagina_su || k == T::pagina_giu) {
        const int colonne = foglio_ == obiettivi ? PER_FILA : 1, d = (k == T::su || k == T::pagina_su ? -1 : 1) * (k == T::su || k == T::giu ? colonne : 10);
        if (const int n = righe(); n > 0) riga_[foglio_] = std::clamp(riga_[foglio_] + d, 0, n - 1);
        if (foglio_ == oggi && riga_[oggi] < static_cast<int>(c_->ordini().size()) && riga_[oggi] != scelto_) prendi(riga_[oggi]);
        return rumore(Specie::tasto, 0.2, 340), Fa::niente;
    }
    if (k == T::prima || k == T::dopo) return cambia(k == T::dopo ? 1 : -1), Fa::niente;
    if (k == T::apri) {
        if (foglio_ == oggi) return firma();
        if (foglio_ == officina) {
            if (const Macchina* m = macchina_scelta()) di(c_->prendi_macchina(m->numero)), prendi(0), rumore(Specie::timbro, 0.4, 240);
            return Fa::niente;
        }
        if (foglio_ == aereo) {
            if (!c_->puo_dipingere()) return di("Il capo dei motoristi scuote la testa: prima cinque vittorie, o una pattuglia vostra."), Fa::niente;
            c_->dipingi(segno_scritto()), ob_.carriera(*c_), prendi(scelto_), foto_.erase("voi"), di(segno_scritto().empty() ? "Si torna alla livrea del reparto." : "Domattina la vernice è asciutta."), rumore(Specie::timbro, 0.7, 220);
        } else vai(oggi);
    }
    return Fa::niente;
}

void Scrivania::scrivi(const std::string& s) {
    if (!scrive() || a_.nome.size() > 26) return;
    std::string q = s;
    if (q.size() == 1 && q[0] >= 'a' && q[0] <= 'z' && (a_.nome.empty() || a_.nome.back() == ' ' || a_.nome.back() == '\'')) q[0] = static_cast<char>(q[0] - 32);
    if (q == "|" || (q == " " && (a_.nome.empty() || a_.nome.back() == ' '))) return;
    a_.nome += q, rumore(Specie::tasto, 0.3, 300);
}

Scrivania::Fa Scrivania::clicca(int x, int y) {
    for (const auto& z : std::vector<Zona>(zone_)) {
        if (x < z.r.x || y < z.r.y || x >= z.r.x + z.r.w || y >= z.r.y + z.r.h) continue;
        auto dito = [&] { if (!c_) (nuova_ ? voce_ : posto_) = z.id; else riga_[foglio_] = z.id; };
        switch (z.che) {
            case 0: vai(static_cast<Foglio>(z.id)); return Fa::niente;
            case 1: {
                const bool gia = c_ ? riga_[foglio_] == z.id : !nuova_ && posto_ == z.id;
                dito();
                if (c_ && foglio_ == oggi && z.id < static_cast<int>(c_->ordini().size()) && z.id != scelto_) prendi(z.id);
                if (!c_ && !nuova_ && gia) return premi(Tasto::apri);
                rumore(Specie::tasto, 0.25, 320);
                return Fa::niente;
            }
            case 2: case 3: dito(), cambia(z.che == 3 ? 1 : -1); return Fa::niente;
            case 4:
                if (static_cast<Tasto>(z.id) == Tasto::apri && !c_ && nuova_) voce_ = 7;
                return premi(static_cast<Tasto>(z.id));
            default: return Fa::niente;
        }
    }
    return Fa::niente;
}
void Scrivania::rotella(int, int, double d) { premi(d > 0 ? Tasto::su : Tasto::giu); }

void Scrivania::avanza(double dt) {
    t_ += dt, fermo_ += dt, detto_t_ = std::max(0.0, detto_t_ - dt);
    if (c_ && !c_->al_sicuro() && t_ > ridillo_ && detto_t_ <= 0) ridillo_ = t_ + 30, di("attenzione: questa carriera non si sta salvando. Guardate se il disco è pieno, o se la cartella non si lascia scrivere");
    suono_ = {}, suono_.t = t_, suono_.impulsi.swap(rumori_), rumori_.clear();
    if (!c_ || fermo_ < 0.12) return;
    if (!foto_.contains("voi")) {
        Persona p = c_->voi();
        p.id = 1000 + static_cast<int>(std::hash<std::string>{}(p.nome) % 90000);        // ognuno il suo volto
        if (const int a = c_->aereo(); p.aerei.empty() && a < 0) p.reparto = -1;
        Ordine o;
        o.aereo = std::max(0, c_->aereo()), c_->prepara(o);
        foto_.emplace("voi", ritratto(p, c_->giorno(), 126, 150, pal_, hangar_, o.pittura));
    } else if (foglio_ == aereo && c_->aereo() >= 0) {
        const std::string k = "mio:" + segno_scritto();
        if (!foto_.contains(k)) {
            if (foto_.size() > 40) foto_.clear();
            const std::string sotto = segno_del_reparto(c_->aereo(), c_->reparto().sigla), pittura = segno_scritto().empty() ? sotto : k + ":" + sotto;
            foto_.emplace(k, foto_aereo(c_->aereo(), pittura, c_->giorno(), 528, 236, pal_, hangar_, -1.35)), foto_.insert_or_assign("ultimo", foto_.at(k));
        }
    } else if (foglio_ == officina && c_->aereo() >= 0) {
        if (!foto_.contains("officina")) foto_.emplace("officina", foto_aereo(c_->aereo(), segno_del_reparto(c_->aereo(), c_->reparto().sigla), c_->giorno(), 310, 126, pal_, hangar_, 0.75));
    } else if (foglio_ == il_reparto && !altri_.empty()) {
        const int a = Carriera::aereo_del(altri_[S(riga_[il_reparto])], c_->giorno());
        if (const std::string k = "tipo" + std::to_string(a); a >= 0 && !foto_.contains(k)) foto_.emplace(k, foto_aereo(a, segno_del_reparto(a, Schieramento::piave().reparti[S(altri_[S(riga_[il_reparto])])].sigla), c_->giorno(), 310, 120, pal_, hangar_, 0.95));
    }
}

// ---------------------------------------------------------------- si disegna

void Scrivania::incolla(Tela& t, const Tela& q, int x, int y) {
    ombra(t, {x - 5, y - 5, q.larghezza() + 10, q.altezza() + 10}, 3, 3);
    for (int j = -5; j < q.altezza() + 5; ++j) for (int i = -5; i < q.larghezza() + 5; ++i) t.pixel(x + i, y + j, tono(TELA, 0.97, x + i, y + j));
    for (int j = 0; j < q.altezza(); ++j) std::memcpy(t.riga(y + j) + x, q.riga(j), S(q.larghezza()));
}
const Tela* Scrivania::foto(const std::string& k) { const auto i = foto_.find(k); return i == foto_.end() ? nullptr : &i->second; }

int Scrivania::tasto(Tela& t, int x, int y, const std::string& s, Tasto k, bool acceso) {
    const int w = piccolo_.misura(s) + 12;
    if (acceso) t.rettangolo_pieno(x, y - 3, w, 14, OCRA.in(8));
    t.cornice(x, y - 3, w, 14, acceso ? ROSSO.in(3) : TERRA.in(6)), testo(t, piccolo_, x + 6, y, s, acceso ? ROSSO.in(2) : CUOIO.in(3));
    if (acceso) zone_.push_back({{x, y - 3, w, 14}, 4, static_cast<int>(k)});
    return x + w + 5;
}
void Scrivania::scelta(Tela& t, int x, int y, int w, const std::string& nome, const std::string& valore, bool qui, int id) {
    if (qui) t.rettangolo_pieno(x - 4, y - 3, w + 8, 15, OCRA.in(8));
    testo(t, piccolo_, x, y, nome, CUOIO.in(2));
    const int a = x + 82, b = x + w - 8;
    testo(t, piccolo_, a, y, "<", ROSSO.in(3)), testo(t, piccolo_, b, y, ">", ROSSO.in(3)), testo(t, medio_, (a + b) / 2 + 2, y - 2, taglia(medio_, valore, b - a - 16), qui ? ROSSO.in(2) : NERO.in(1), Allinea::centro);
    zone_.push_back({{a - 5, y - 4, 16, 16}, 2, id}), zone_.push_back({{b - 5, y - 4, 16, 16}, 3, id}), zone_.push_back({{x - 4, y - 4, w + 8, 16}, 1, id});
}

void Scrivania::linguette(Tela& t) {
    testo(t, titolo_, X0, 20, "CARRIERA", NERO.in(1));
    int x = X1 + 6;
    for (const char* n : FOGLI_) x -= medio_.misura(n) + 9;
    for (int i = 0, w = 0; i < FOGLI; ++i, x += w + 1) {
        w = medio_.misura(FOGLI_[i]) + 8;
        const int su = foglio_ == i ? 22 : 25;
        for (int y = su; y < 46; ++y)
            for (int q = x; q < x + w; ++q) {
                const int o = std::min(q - x, x + w - 1 - q);
                if (y - su + o < 3) continue;
                t.pixel(q, y, y - su + o == 3 || o == 0 || y == su ? CUOIO.in(1) : tono(TELA, foglio_ == i ? 0.96 : 0.70, q, y));
            }
        testo(t, medio_, x + w / 2, su + 8, FOGLI_[i], foglio_ == i ? ROSSO.in(2) : CUOIO.in(1), Allinea::centro), zone_.push_back({{x, su, w, 46 - su}, 0, i});
    }
    t.linea_orizzontale(X0 - 6, X1 + 4, 46, CUOIO.in(1)), t.linea_orizzontale(X0 - 6, X1 + 4, 48, CUOIO.in(1));
}

void Scrivania::pagina_posti(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    testo(t, titolo_, X0, 19, "CARRIERA", ink), testo(t, piccolo_, X1, 30, "sei fogli matricolari: uno per guerra", grigio, Allinea::destra);
    t.linea_orizzontale(X0 - 6, X1 + 4, 46, CUOIO.in(1)), t.linea_orizzontale(X0 - 6, X1 + 4, 48, CUOIO.in(1));
    for (int i = 0; i < POSTI; ++i) {
        const int y = 60 + 72 * i;
        const auto& r = elenco_[S(i)];
        if (i == posto_) t.rettangolo_pieno(X0 - 4, y - 4, X1 - X0 + 8, 66, OCRA.in(8));
        t.cornice(X0 - 4, y - 4, X1 - X0 + 8, 66, i == posto_ ? ROSSO.in(3) : TERRA.in(6)), testo(t, titolo_, X0 + 8, y + 16, std::to_string(i + 1), i == posto_ ? ROSSO.in(3) : TERRA.in(5));
        if (r.guasto) testo(t, medio_, X0 + 44, y + 14, taglia(medio_, "Un foglio che non si legge" + (r.nome.empty() ? "" : ": " + r.nome), X1 - X0 - 60), ROSSO.in(2)), testo(t, piccolo_, X0 + 44, y + 34, taglia(piccolo_, r.perche + ". Resta dov'è: qui non si scrive niente", X1 - X0 - 60), grigio);
        else if (!r.c_e) testo(t, medio_, X0 + 44, y + 22, "Un foglio bianco: ci si presenta a un reparto", grigio);
        else {
            testo(t, grande_, X0 + 44, y + 4, taglia(grande_, gradi_di(r.parte, r.reparto >= 0 && Schieramento::piave().reparti[S(r.reparto)].marina)[S(r.grado)] + " " + r.nome, 380), ink);
            if (r.reparto >= 0) testo(t, medio_, X0 + 44, y + 24, Schieramento::piave().reparti[S(r.reparto)].nome + ", " + arma_di(r.parte, r.giorno, Schieramento::piave().reparti[S(r.reparto)].marina), CIELO.in(1));
            testo(t, piccolo_, X0 + 44, y + 42, data_scritta(std::min(r.giorno, ultimo_giorno() + 6)) + f(r.voli == 1 ? "   un volo" : "   %.0f voli", r.voli) + f(r.vittorie == 1 ? "   una vittoria" : "   %.0f vittorie", r.vittorie), grigio);
            if (r.fine != Carriera::Fine::no) timbro(t, stampo_, X1 - 14, y + 18, r.fine == Carriera::Fine::caduto ? "CADUTO" : r.fine == Carriera::Fine::prigioniero ? "PRIGIONIERO" : "CONGEDATO", r.fine == Carriera::Fine::pace ? VERDE.in(2) : ROSSO.in(3), static_cast<std::uint32_t>(i) + 40);
        }
        zone_.push_back({{X0 - 4, y - 4, X1 - X0 + 8, 66}, 1, i});
    }
    const bool c_e = elenco_[S(posto_)].c_e, guasto = elenco_[S(posto_)].guasto;
    int x = X0;
    x = tasto(t, x, 504, guasto ? "Invio: perché" : c_e ? "Invio: si riprende" : "Invio: si comincia", Tasto::apri), x = tasto(t, x, 504, "Canc: in archivio", Tasto::cancella, c_e || guasto), tasto(t, x, 504, "Esc: agli ordini di volo", Tasto::esci);
    // --- a destra: che cos'è una carriera
    testo(t, stampo_, MX0, 26, "UNA GUERRA VOSTRA", ink);
    int y = 52;
    for (const char* s : {"Ci si presenta a un reparto vero, in un giorno vero, da gregario. Attorno il fronte vive per conto suo: chi vola con voi ha un nome, un carattere e un foglio come il vostro.", "Il comando dà gli ordini; con l'incarico cresce la scelta. Prima una coppia, poi una pattuglia, poi, se siete ufficiale, il reparto.", "Gradi, medaglie, licenze e trasferimenti arrivano con la posta. Una vittoria chiesta non è una vittoria riconosciuta.", "Tutto quello che succede si scrive subito e non si cancella: un volo finito è finito."})
        { for (const auto& r : a_capo(medio_, s, MX1 - MX0)) testo(t, medio_, MX0, y, r, ink), y += 14; y += 8; }
    y += 6, t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 12;
    testo(t, medio_, MX0, y, f("Obiettivi: %.0f su %.0f", ob_.quanti(), static_cast<double>(Obiettivi::tutti().size())), CIELO.in(1)), y += 18;
    int k = 0;
    for (int i = 0; i < static_cast<int>(Obiettivi::tutti().size()); ++i) if (ob_.preso(i) && k < 28) icona(t, MX0 + (k % 7) * 46, y + (k / 7) * 45, Obiettivi::tutti()[S(i)], true), ++k;
    if (!k) testo(t, piccolo_, MX0, y, "ancora nessuno: si comincia col primo volo", grigio);
}

void Scrivania::modulo(Tela& t) {
    const Schieramento& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    testo(t, titolo_, X0, 19, "SI PRESENTA", ink), testo(t, piccolo_, X1, 30, "foglio " + std::to_string(posto_ + 1), grigio, Allinea::destra);
    t.linea_orizzontale(X0 - 6, X1 + 4, 46, CUOIO.in(1)), t.linea_orizzontale(X0 - 6, X1 + 4, 48, CUOIO.in(1));
    const auto v = reparti_possibili();
    const int rep = v.empty() ? -1 : v[S(quale_ % static_cast<int>(v.size()))];
    const int primo = a_.parte == Bandiera::italiana ? (a_.ufficiale ? 6 : 1) : a_.parte == Bandiera::britannica ? 1 : a_.ufficiale ? 5 : 0;
    const std::string V[]{a_.nome + (voce_ == 0 && std::fmod(t_, 0.8) < 0.4 ? "_" : ""), arma_di(a_.parte, a_.giorno, rep >= 0 && sc.reparti[S(rep)].marina), a_.parte == Bandiera::britannica || a_.ufficiale ? "ufficiale" : "dalla truppa", rep < 0 ? "nessuno" : sc.reparti[S(rep)].nome, data_scritta(a_.giorno), a_.clemente ? "clemente" : "com'era davvero", a_.storico ? "quello dei libri" : "aperto"};
    const std::string N[]{"nome", "sotto le armi", "si viene", "reparto", "dal giorno", "il destino", "quello degli altri"};
    const std::string D[]{a_.dove.empty() && a_.prima.empty() ? "" : "Di " + a_.dove + (a_.prima.empty() ? "" : "; prima: " + a_.prima) + ".", "", "Si comincia da " + gradi_di(a_.parte, rep >= 0 && sc.reparti[S(rep)].marina)[S(primo)] + ". " + (a_.parte == Bandiera::britannica ? "" : a_.ufficiale ? "Si può arrivare al comando di un reparto." : "Fra truppa e ufficiali c'è un muro: si arriva alla pattuglia, non al reparto."),
        "", "", a_.clemente ? "Chi cadrebbe si sveglia in ospedale; chi sarebbe preso ritrova la strada di casa. Costa mesi." : "Chi cade è caduto, chi è preso torna a guerra finita. La carriera si chiude lì.", a_.storico ? "Baracca, Brumowski, Barker e gli altri fanno la fine che fecero." : "Chi è nei libri può vivere di più, o di meno."};
    int y = 66;
    for (int i = 0; i < 7; ++i) {
        const bool qui = voce_ == i;
        if (qui) t.rettangolo_pieno(X0 - 4, y - 5, X1 - X0 + 8, 20, OCRA.in(8));
        testo(t, medio_, X0, y, N[i], grigio), testo(t, i == 0 ? macchina_ : grande_, X0 + 150, y - (i == 0 ? 0 : 3), V[i], qui ? ROSSO.in(2) : ink);
        testo(t, medio_, X0 + 134, y, "<", ROSSO.in(3)), testo(t, medio_, X1 - 12, y, ">", ROSSO.in(3));
        zone_.push_back({{X0 + 126, y - 5, 20, 20}, 2, i}), zone_.push_back({{X1 - 20, y - 5, 24, 20}, 3, i}), zone_.push_back({{X0 - 4, y - 5, X1 - X0 + 8, 20}, 1, i});
        y += 20;
        for (const auto& r : a_capo(piccolo_, D[i], X1 - X0 - 154)) testo(t, piccolo_, X0 + 150, y, r, grigio), y += 10;
        y += D[i].empty() ? 12 : 10;
    }
    tasto(t, X0, 480, "Invio: si firma", Tasto::apri), testo(t, piccolo_, X0, 506, "frecce: si sceglie    Tab: un altro nome    le lettere: il vostro    Esc: indietro", grigio);
    // --- a destra: dove si va
    if (rep < 0) return;
    const Reparto& q = sc.reparti[S(rep)];
    testo(t, stampo_, MX0, 26, taglia(stampo_, maiuscole(q.nome), MX1 - MX0), ink);
    y = 50;
    bool prestito = false;
    const std::string campo = Carriera::campo_del(rep, a_.giorno, &prestito), suo = sc.luoghi[S(q.campo(a_.giorno))].nome;
    const int a = Carriera::aereo_del(rep, a_.giorno);
    for (const auto& r : a_capo(medio_, std::string(nome_di(q.lavoro)) + ". " + (prestito ? "Sta a " + suo + "; da lì si passa al campo avanzato di " + campo + "." : "Campo di " + campo + "."), MX1 - MX0)) testo(t, medio_, MX0, y, r, ink), y += 14;
    if (a >= 0) {
        const std::string k = "nuovo" + std::to_string(a) + q.sigla;
        if (!foto_.contains(k)) { if (foto_.size() > 40) foto_.clear(); foto_.emplace(k, foto_aereo(a, segno_del_reparto(a, q.sigla), a_.giorno, 310, 140, pal_, hangar_, 0.95)); }
        incolla(t, foto_.at(k), MX0 + 6, y + 12), y += 172, testo(t, medio_, MX0, y, "Si vola su " + nome_aereo(a), CIELO.in(1)), y += 20;
    }
    const auto altri = Schieramento::piave().reparti[S(rep)].comando;
    std::string capo;
    for (const auto& k : altri) if (k.giorno <= a_.giorno) capo = k.chi;
    if (!capo.empty() && (capo[0] < '0' || capo[0] > '9')) for (const auto& r : a_capo(medio_, "Comanda " + capo + ".", MX1 - MX0)) if (y < FONDO - 12) testo(t, medio_, MX0, y, r, ink), y += 14;
}

void Scrivania::pagina_oggi(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const Bandiera parte = c_->anagrafe().parte;
    const int g = std::min(c_->giorno(), ultimo_giorno() + 6);
    testo(t, grande_, X0, 56, data_scritta(g), ink), testo(t, medio_, X1, 59, c_->fine() == Carriera::Fine::no ? "ore " + ore(c_->ora() + orologio(parte, g)) : "", CIELO.in(1), Allinea::destra);
    int y = 76;
    if (c_->fine() != Carriera::Fine::no) {                             // com'è finita
        timbro(t, titolo_, X1 - 6, 70, c_->fine() == Carriera::Fine::caduto ? "CADUTO" : c_->fine() == Carriera::Fine::prigioniero ? "PRIGIONIERO" : "CONGEDATO", c_->fine() == Carriera::Fine::pace ? VERDE.in(2) : ROSSO.in(3), 71);
        y = 120;
        if (!c_->posta().empty()) for (const auto& r : a_capo(grande_, c_->posta().back().testo, X1 - X0)) testo(t, grande_, X0, y, r, ink), y += 18;
        y += 14;
        for (const auto& s : c_->epilogo().righe) { for (const auto& r : a_capo(macchina_, s, X1 - X0)) testo(t, macchina_, X0, y, r, ink), y += 15; y += 8; }
        tasto(t, X0, 504, "Esc: le altre carriere", Tasto::esci);
        return;
    }
    for (const auto& r : a_capo(piccolo_, Clima::piave().bollettino(g), X1 - X0)) if (y < 98) testo(t, piccolo_, X0, y, r, grigio), y += 10;
    y += 2;
    int n_ = 0;
    for (const auto& r : a_capo(piccolo_, c_->fronte().ieri(), X1 - X0)) if (n_++ < 4) testo(t, piccolo_, X0, y, r, ink), y += 10;
    if (const Disegno* w = c_->fronte().vuole(c_->voi().reparto)) for (const auto& r : a_capo(piccolo_, "Il comando: " + w->perche, X1 - X0)) testo(t, piccolo_, X0, y, r, CUOIO.in(1)), y += 10;
    y += 5, t.linea_orizzontale(X0 - 6, X1 + 4, y, TERRA.in(5)), y += 9;
    // --- chi aspetta una risposta
    for (const auto* p : c_->aperte()) {
        const auto& sc = Schieramento::piave();
        const std::string s = p->che == Proposta::Che::licenza ? f("Il medico vi propone %.0f giorni di licenza.", p->dato) : p->che == Proposta::Che::comando ? "Vi si offre il comando " + sc.reparti[S(p->dato)].del() + "." : "C'è un posto per voi: " + sc.reparti[S(p->dato)].nome + ".";
        t.rettangolo_pieno(X0 - 4, y - 3, X1 - X0 + 8, 20, ROSSO.in(7)), t.cornice(X0 - 4, y - 3, X1 - X0 + 8, 20, ROSSO.in(3));
        testo(t, medio_, X0 + 4, y + 2, taglia(medio_, s, 370), ink), testo(t, piccolo_, X1 - 128, y + 3, "fino al " + breve(p->scade), grigio, Allinea::destra), tasto(t, tasto(t, X1 - 118, y + 3, "S: accetto", Tasto::si), y + 3, "N: no", Tasto::no), y += 26;
        break;
    }
    const auto& v = c_->ordini();
    if (v.empty()) {
        for (const auto& r : a_capo(grande_, c_->niente(), X1 - X0)) testo(t, grande_, X0, y + 10, r, ink), y += 18;
        y += 30;
    }
    for (int i = 0; i < static_cast<int>(v.size()); ++i) {
        const bool qui = i == scelto_;
        const Ordine& o = qui ? ordine_ : v[S(i)].o;
        const int alto = 58;
        if (qui) t.rettangolo_pieno(X0 - 4, y - 4, X1 - X0 + 8, alto, OCRA.in(8));
        t.cornice(X0 - 4, y - 4, X1 - X0 + 8, alto, qui ? ROSSO.in(3) : TERRA.in(6));
        testo(t, stampo_, X0 + 4, y, maiuscole(titolo_di(o)), qui ? ROSSO.in(2) : ink), testo(t, macchina_, X1 - 4, y + 2, "ore " + ore(o.ora), ink, Allinea::destra);
        testo(t, medio_, X0 + 4, y + 18, taglia(medio_, o.luogo, X1 - X0 - 10), CIELO.in(1));
        std::string con;
        for (int id : o.pattuglia.chi) if (const Persona* p = c_->fronte().persona(id)) con += (con.empty() ? "" : ", ") + p->cognome();
        const std::string chi = o.pattuglia.posto == Pattuglia::Posto::gregario ? "Guida " + (o.pattuglia.chi.empty() ? std::string("il più anziano") : c_->fronte().persona(o.pattuglia.chi[0])->firma()) + f(". Siete in %.0f.", o.pattuglia.altri + 1) : con.empty() ? "Da solo." : "Guidate voi: " + con + ".";
        testo(t, piccolo_, X0 + 4, y + 32, taglia(piccolo_, aereo_biposto(o.aereo) ? "Voi e il vostro osservatore." : chi, 330), ink), testo(t, piccolo_, X0 + 4, y + 43, [&] { const std::string c = v[S(i)].perche + " Cielo alla partenza: " + o.cielo(o.solare()).nome + "."; return piccolo_.misura(c) <= X1 - X0 - 8 ? c : taglia(piccolo_, v[S(i)].perche, X1 - X0 - 8); }(), o.voluto ? ROSSO.in(2) : grigio);
        zone_.push_back({{X0 - 4, y - 4, X1 - X0 + 8, alto}, 1, i}), y += alto + 6;
    }
    const auto w = v.empty() ? std::vector<std::pair<std::string, std::string>>{} : voci();
    if (!w.empty()) {
        y += 4;
        const int colonna = (X1 - X0 - 20) / 2, meta = static_cast<int>(w.size() + 1) / 2;
        for (int i = 0; i < static_cast<int>(w.size()); ++i) scelta(t, X0 + (i / meta) * (colonna + 20), y + (i % meta) * 17, colonna, w[S(i)].first, w[S(i)].second, riga_[oggi] == static_cast<int>(v.size()) + i, static_cast<int>(v.size()) + i);
        y += meta * 17 + 4;
    }
    // --- l'ultima posta
    if (y < 408 && !c_->posta().empty()) {
        y = std::max(y + 6, 400);
        t.linea_orizzontale(X0 - 6, X1 + 4, y, TERRA.in(5)), y += 7;
        for (int i = 0; i < 6 && i < static_cast<int>(c_->posta().size()) && y < 484; ++i, y += 13) {
            const Lettera& l = c_->posta()[c_->posta().size() - 1 - S(i)];
            testo(t, piccolo_, X0, y, breve(l.giorno), grigio), testo(t, piccolo_, X0 + 48, y, taglia(piccolo_, l.oggetto + ": " + l.testo, X1 - X0 - 50), ink);
        }
    }
    int x = X0;
    x = tasto(t, x, 504, "Invio: si vola", Tasto::apri, !v.empty()), x = tasto(t, x, 504, "F6: il carico", Tasto::carico, !v.empty()), x = tasto(t, x, 504, "D: a domani", Tasto::giorno), x = tasto(t, x, 504, c_->in_servizio() ? "W: una settimana" : "W: fino al ritorno", Tasto::settimana), x = tasto(t, x, 504, "L: chiedere licenza", Tasto::licenza, c_->in_servizio()), tasto(t, x, 504, "Esc: le altre carriere", Tasto::esci);
}

void Scrivania::pagina_posta(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const auto& v = c_->posta();
    const int n = static_cast<int>(v.size()), RIGHE = 27;
    if (!n) return testo(t, medio_, X0, 64, "Nessuna lettera.", grigio);
    int& cima = cima_[posta];
    cima = std::clamp(cima, std::max(0, riga_[posta] - RIGHE + 1), riga_[posta]);
    for (int i = 0; i < RIGHE && cima + i < n; ++i) {
        const int k = cima + i, y = 60 + i * 16;
        const Lettera& l = v[S(n - 1 - k)];
        if (k == riga_[posta]) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, 15, OCRA.in(8));
        const bool forte = l.che == Lettera::Che::promozione || l.che == Lettera::Che::medaglia || l.che == Lettera::Che::incarico || l.che == Lettera::Che::fine;
        testo(t, piccolo_, X0, y + 2, breve(l.giorno), grigio), testo(t, medio_, X0 + 54, y, taglia(medio_, l.oggetto, 270), forte ? ROSSO.in(2) : ink), testo(t, piccolo_, X1, y + 2, taglia(piccolo_, l.da, 190), grigio, Allinea::destra), zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, 16}, 1, k});
    }
    testo(t, piccolo_, X0, 506, std::to_string(n) + (n == 1 ? " foglio" : " fogli") + "    frecce: si scorre    Invio: agli ordini di oggi", grigio);
    // --- la lettera, a destra
    const Lettera& l = v[S(n - 1 - riga_[posta])];
    int y = 34;
    testo(t, macchina_, MX1, y, data_scritta(l.giorno), ink, Allinea::destra), y += 26;
    for (const auto& r : a_capo(macchina_, l.da, MX1 - MX0)) testo(t, macchina_, MX0, y, r, ink), y += 15;
    y += 10, testo(t, macchina_, MX0, y, (l.che == Lettera::Che::fine ? std::string("Alla famiglia ") : std::string("Al pilota ")) + c_->voi().cognome(), ink), y += 26;
    for (const auto& r : a_capo(grande_, l.oggetto, MX1 - MX0)) testo(t, grande_, MX0, y, r, CIELO.in(1)), y += 18;
    t.linea_orizzontale(MX0, MX1, y + 2, CUOIO.in(2)), y += 14;
    for (const auto& r : a_capo(macchina_, l.testo, MX1 - MX0)) testo(t, macchina_, MX0, y, r, ink), y += 16;
    using C = Lettera::Che;
    static const std::map<C, std::pair<const char*, std::uint8_t>> TIMBRI{{C::promozione, {"APPROVATO", CIELO.in(2)}}, {C::medaglia, {"AL VALORE", ROSSO.in(3)}}, {C::trasferimento, {"TRASFERITO", CIELO.in(2)}}, {C::ospedale, {"SANITÀ", ROSSO.in(3)}}, {C::licenza, {"LICENZA", VERDE.in(2)}}, {C::voce, {"RISERVATO", ROSSO.in(3)}}, {C::incarico, {"VISTO", CIELO.in(2)}}, {C::fine, {"CHIUSO", ROSSO.in(2)}}};
    if (const auto i = TIMBRI.find(l.che); i != TIMBRI.end()) timbro(t, stampo_, MX1 - 6, std::min(y + 26, 440), i->second.first, i->second.second, static_cast<std::uint32_t>(l.giorno) + 90);
    if (l.che == C::medaglia) {                       // l'astuccio
        static const Obiettivo M{"", "", "", 6, "", 1, Icona::medaglia, 0};
        icona(t, MX0 + 4, std::min(y + 14, 430), M, true);
    }
    if (const auto a = c_->aperte(); !a.empty() && a[0]->giorno == l.giorno && (l.che == C::invito || l.che == C::incarico || l.che == C::licenza)) tasto(t, tasto(t, MX0, 494, "S: accetto", Tasto::si), 494, "N: no", Tasto::no);
}

void Scrivania::pagina_libretto(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    const auto& v = c_->libretto();
    const int n = static_cast<int>(v.size()), RIGHE = 27;
    struct Testa { int x; const char* s; A a; };
    for (const auto& q : {Testa{X0, "giorno", A::sinistra}, Testa{X0 + 54, "ora", A::sinistra}, Testa{X0 + 88, "compito", A::sinistra}, Testa{X0 + 238, "luogo", A::sinistra}, Testa{X0 + 436, "min", A::destra}, Testa{X0 + 474, "vinte", A::destra}, Testa{X1, "esito", A::destra}}) testo(t, piccolo_, q.x, 56, q.s, grigio, q.a);
    if (!n) return testo(t, medio_, X0, 76, "Il libretto è nuovo: la prima riga la scrivete voi.", grigio), matricola(t);
    int& cima = cima_[libretto];
    cima = std::clamp(cima, std::max(0, riga_[libretto] - RIGHE + 1), riga_[libretto]);
    for (int i = 0; i < RIGHE && cima + i < n; ++i) {
        const int k = cima + i, y = 70 + i * 16;
        const Volata& q = v[S(n - 1 - k)];
        if (k == riga_[libretto]) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, 15, OCRA.in(8));
        testo(t, piccolo_, X0, y + 2, breve(q.giorno), grigio), testo(t, piccolo_, X0 + 54, y + 2, ore(q.ora + orologio(c_->anagrafe().parte, q.giorno)), CIELO.in(1)), testo(t, medio_.misura(q.titolo) > 146 ? piccolo_ : medio_, X0 + 88, medio_.misura(q.titolo) > 146 ? y + 2 : y, medio_.misura(q.titolo) > 146 ? taglia(piccolo_, q.titolo, 146) : q.titolo, ink), testo(t, piccolo_, X0 + 238, y + 2, taglia(piccolo_, q.luogo, 172), ink);
        testo(t, piccolo_, X0 + 436, y + 2, std::to_string(q.minuti), ink, A::destra);
        if (q.chieste) testo(t, macchina_, X0 + 474, y, q.riconosciute == q.chieste ? std::to_string(q.chieste) : f("%.0f di %.0f", q.riconosciute, q.chieste), q.riconosciute ? ROSSO.in(2) : grigio, A::destra);
        const bool male = q.ferita < 0 || !q.rientrato;
        testo(t, piccolo_, X1, y + 2, q.ferita == -1 ? "caduto" : q.ferita == -2 ? "preso" : q.ferita > 0 ? "ferito" : !q.rientrato ? "non rientrato" : q.compiuto ? "compiuto" : "a vuoto", male || q.ferita > 0 ? ROSSO.in(3) : q.compiuto ? VERDE.in(1) : grigio, A::destra);
        zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, 16}, 1, k});
    }
    // --- il volo, a destra
    const Volata& q = v[S(n - 1 - riga_[libretto])];
    int y = 28;
    testo(t, stampo_, MX0, y, taglia(stampo_, maiuscole(q.titolo), MX1 - MX0), ink), y += 22, testo(t, medio_, MX0, y, data_scritta(q.giorno) + ", ore " + ore(q.ora + orologio(c_->anagrafe().parte, q.giorno)), CIELO.in(1)), y += 16;
    for (const auto& r : a_capo(medio_, q.luogo, MX1 - MX0)) testo(t, medio_, MX0, y, r, ink), y += 14;
    if (q.reparto >= 0) testo(t, piccolo_, MX0, y + 2, Schieramento::piave().reparti[S(q.reparto)].nome + ", su " + nome_aereo(q.aereo) + ", da " + nome_di(static_cast<Incarico>(q.incarico), c_->anagrafe().parte, Schieramento::piave().reparti[S(q.reparto)].lavoro), grigio), y += 14;
    if (!q.con.empty()) for (const auto& r : a_capo(piccolo_, (q.posto == 2 ? "Guidavate: " : "Con: ") + q.con + ".", MX1 - MX0)) testo(t, piccolo_, MX0, y, r, ink), y += 10;
    y += 8, t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 10;
    std::vector<std::pair<std::string, std::string>> d{{"durata", std::to_string(q.minuti) + " minuti"}, {"strada", f("%.0f km", q.km)}, {"quota più alta", f("%.0f m", q.quota)}, {"velocità più alta", f("%.0f km/h", q.veloce)}, {"carico più forte", f("%.1f g", q.carico)}, {"colpi sparati", std::to_string(q.sparati)}, {"a segno", q.sparati ? std::to_string(q.a_segno) + f(" (%.0f %%)", 100.0 * q.a_segno / q.sparati) : "0"},
        {"colpi presi", std::to_string(q.subiti)}, {"pezzi perduti", std::to_string(q.pezzi)}, {"vittorie chieste", std::to_string(q.chieste)}, {"riconosciute", std::to_string(q.riconosciute)}};
    if (q.lastre) d.push_back({"lastre", std::to_string(q.lastre)});
    if (q.bombe) d.push_back({"bombe", std::to_string(q.bombe) + " kg"});
    if (q.posto == 1 && q.altri) d.push_back({"al vostro posto", f("%.0f %% del viaggio", 100 * q.stretto)});
    if (q.posto == 2) d.push_back({"segnali dati", std::to_string(q.dati)}), d.push_back({"compagni perduti", std::to_string(q.compagni_persi)});
    if (q.ferita > 0) d.push_back({"ospedale", std::to_string(q.ferita) + " giorni"});
    for (const auto& [a, b] : d) {
        testo(t, medio_, MX0, y, a, grigio), testo(t, macchina_, MX1, y, b, ink, A::destra);
        for (int x = MX0 + medio_.misura(a) + 6; x < MX1 - macchina_.misura(b) - 6; x += 4) t.pixel(x, y + 8, TERRA.in(5));
        y += 17;
    }
    y += 6, testo(t, medio_, MX0, y, "merito", grigio), testo(t, macchina_, MX1, y, f("%+.1f", q.punti()), q.punti() > 0 ? VERDE.in(1) : ROSSO.in(3), A::destra);
    testo(t, piccolo_, X0, 506, std::to_string(n) + (n == 1 ? " volo" : " voli") + "    frecce: si scorre    PagSu, PagGiù: dieci alla volta", grigio);
}

void Scrivania::pagina_reparto(Tela& t) {
    const auto& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    const Reparto& r = c_->reparto();
    const int g = c_->giorno(), mio = c_->voi().reparto;
    testo(t, stampo_, X0, 56, maiuscole(r.nome), ink), testo(t, medio_, X1, 58, "campo di " + sc.luoghi[S(r.campo(g))].nome, CIELO.in(1), A::destra);
    testo(t, piccolo_, X0, 78, std::string(nome_di(r.lavoro)) + "; aerei: " + sc.tipi[S(r.tipo(g))].nome, grigio);
    for (const auto& [x, s] : {std::pair{X0, "chi"}, std::pair{X0 + 270, "vittorie"}, std::pair{X0 + 330, "voli"}, std::pair{X0 + 376, "ore"}, std::pair{X0 + 424, "stato"}}) testo(t, piccolo_, x, 96, s, grigio);
    auto v = c_->fronte().organico(mio);
    std::erase_if(v, [](const Persona* p) { return !p->pilota; });
    std::stable_sort(v.begin(), v.end(), [](const Persona* a, const Persona* b) { return a->grado > b->grado; });
    const Persona* capo = c_->fronte().capo(mio);
    int y = 110;
    for (const Persona* p : v) {
        if (y > 478) break;
        const bool voi = p->id == c_->id();
        if (voi) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, 15, OCRA.in(8));
        testo(t, medio_, X0, y, taglia(medio_, p->firma() + (capo && capo->id == p->id ? " (comanda)" : ""), 264), voi ? ROSSO.in(2) : assente(p->stato) ? grigio : ink), testo(t, macchina_, X0 + 304, y, std::to_string(p->vittorie()), p->vittorie() >= 5 ? ROSSO.in(2) : ink, A::destra);
        testo(t, piccolo_, X0 + 350, y + 2, std::to_string(p->conto.voli), ink, A::destra), testo(t, piccolo_, X0 + 394, y + 2, std::to_string(p->conto.minuti / 60), ink, A::destra);
        testo(t, piccolo_, X0 + 424, y + 2, std::string(nome_di(p->stato)) + (p->stato == Stato::ferito || p->stato == Stato::licenza ? " fino al " + breve(p->fino) : ""), assente(p->stato) ? ROSSO.in(3) : VERDE.in(1)), y += 16;
    }
    testo(t, piccolo_, X0, 506, "F4: l'albo di tutto il fronte, coi fogli di ciascuno", grigio);
    // --- a destra: gli altri reparti
    testo(t, stampo_, MX0, 26, "ALTRI REPARTI", ink);
    if (altri_.empty()) return testo(t, medio_, MX0, 54, "Nessuno, in questo momento.", grigio);
    const int RIGHE = 15;
    int& cima = cima_[il_reparto];
    cima = std::clamp(cima, std::max(0, riga_[il_reparto] - RIGHE + 1), riga_[il_reparto]);
    for (int i = 0; i < RIGHE && cima + i < static_cast<int>(altri_.size()); ++i) {
        const int k = cima + i, yy = 52 + i * 15;
        const Reparto& q = sc.reparti[S(altri_[S(k)])];
        if (k == riga_[il_reparto]) t.rettangolo_pieno(MX0 - 5, yy - 2, MX1 - MX0 + 10, 14, OCRA.in(8));
        const int a = Carriera::aereo_del(altri_[S(k)], g);
        testo(t, medio_, MX0, yy, taglia(medio_, q.nome, 120), k == riga_[il_reparto] ? ROSSO.in(2) : ink), testo(t, piccolo_, MX0 + 126, yy + 2, taglia(piccolo_, nome_di(q.lavoro), 90), grigio), testo(t, piccolo_, MX1, yy + 2, taglia(piccolo_, nome_aereo(a), 100), ink, A::destra), zone_.push_back({{MX0 - 5, yy - 2, MX1 - MX0 + 10, 15}, 1, k});
    }
    const int k = altri_[S(riga_[il_reparto])], a = Carriera::aereo_del(k, g);
    y = 52 + RIGHE * 15 + 14;
    if (const Tela* q = foto("tipo" + std::to_string(a))) incolla(t, *q, MX0 + 6, y);
    y += 134;
    const Persona* suo = c_->fronte().capo(k);
    testo(t, medio_, MX0, y, "campo di " + sc.luoghi[S(sc.reparti[S(k)].campo(g))].nome, CIELO.in(1)), y += 14;
    if (suo) testo(t, medio_, MX0, y, taglia(medio_, "comanda: " + suo->firma(), MX1 - MX0), ink);
    y += 22, tasto(t, MX0, std::min(y, 502), "T: chiedere il trasferimento", Tasto::reparto, c_->in_servizio());
}

void Scrivania::pagina_conti(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    const auto c = c_->conti();
    struct Voce { const char* s; std::string v; };
    const std::vector<Voce> V{{"voli", std::to_string(c.voli)}, {"compiuti", std::to_string(c.compiuti)}, {"ore", f("%.0f.%02.0f", std::floor(c.minuti / 60.0), c.minuti % 60)}, {"km", f("%.0f", c.km)}, {"scontri", std::to_string(c.scontri)}, {"di notte", std::to_string(c.di_notte)}, {"chieste", std::to_string(c.chieste)}, {"vittorie", std::to_string(c.riconosciute)}, {"palloni", std::to_string(c.palloni)}, {"colpi sparati", std::to_string(c.sparati)},
        {"a segno", c.sparati ? f("%.1f %%", 100.0 * c.a_segno / c.sparati) : "0"}, {"colpi presi", std::to_string(c.subiti)}, {"aerei perduti", std::to_string(c.persi)}, {"ferite", std::to_string(c.ferite)}, {"alla guida", std::to_string(c.da_capo)}, {"compagni persi", std::to_string(c.compagni_persi)}, {"lastre", std::to_string(c.lastre)}, {"bombe, kg", std::to_string(c.bombe)}};
    for (std::size_t i = 0; i < V.size(); ++i) {
        const int x = X0 + 44 + 91 * static_cast<int>(i % 6), y = 58 + 32 * static_cast<int>(i / 6);
        testo(t, macchina_, x, y, V[i].v, V[i].v == "0" ? TERRA.in(5) : V[i].s == std::string("vittorie") ? ROSSO.in(2) : ink, A::centro), testo(t, piccolo_, x, y + 14, V[i].s, grigio, A::centro);
    }
    auto riquadro = [&](int x, int y, const char* s) { t.linea_orizzontale(x, x + 260, y, TERRA.in(5)), testo(t, medio_, x, y + 6, s, CIELO.in(1)); };
    // --- mese per mese
    riquadro(X0, 158, "Mese per mese: voli, e in rosso le vittorie");
    int massimo = 4;
    for (int m : c.per_mese) massimo = std::max(massimo, m);
    for (int m = 0; m < 13; ++m) {
        const int x = X0 + m * 20, base = 262, h = c.per_mese[S(m)] * 74 / massimo, r = c.vinte_per_mese[S(m)] * 74 / massimo;
        for (int j = 0; j < h; ++j) for (int i = 0; i < 14; ++i) t.pixel(x + 2 + i, base - 1 - j, tono(CIELO, 0.36 + 0.25 * i / 14.0, x + i, base - j));
        for (int j = 0; j < r; ++j) for (int i = 0; i < 5; ++i) t.pixel(x + 6 + i, base - 1 - j, ROSSO.in(4));
        if (h) testo(t, piccolo_, x + 9, base - h - 10, std::to_string(c.per_mese[S(m)]), ink, A::centro);
        testo(t, piccolo_, x + 9, base + 4, MESI[m], grigio, A::centro);
    }
    t.linea_orizzontale(X0, X0 + 260, 262, CUOIO.in(1));
    // --- l'ora del giorno
    riquadro(X0 + 284, 158, "A che ora si vola");
    int mo = 3;
    for (int h : c.per_ora) mo = std::max(mo, h);
    for (int h = 0; h < 24; ++h) {
        const int x = X0 + 286 + h * 11, a = c.per_ora[S(h)] * 74 / mo;
        for (int j = 0; j < a; ++j) for (int i = 0; i < 9; ++i) t.pixel(x + i, 261 - j, tono(h < 6 || h > 19 ? NERO : OCRA, 0.45 + 0.3 * i / 9.0, x + i, j));
        if (h % 3 == 0) testo(t, piccolo_, x + 4, 266, std::to_string(h), grigio, A::centro);
    }
    t.linea_orizzontale(X0 + 284, X1, 262, CUOIO.in(1));
    // --- per lavoro
    riquadro(X0, 288, "Per lavoro: riusciti su dati");
    int y = 310;
    std::vector<int> o;
    for (int i = 0; i < COMPITI; ++i) if (c.per_compito[S(i)]) o.push_back(i);
    std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return c.per_compito[S(a)] > c.per_compito[S(b)]; });
    for (int i : o) {
        if (y > 488) break;
        const int n = c.per_compito[S(i)], b = c.buoni_per_compito[S(i)];
        testo(t, piccolo_, X0, y, taglia(piccolo_, nome_di(static_cast<Compito>(i)), 116), ink);
        for (int q = 0; q < 100; ++q) for (int j = 0; j < 7; ++j) t.pixel(X0 + 122 + q, y + j, q * n < b * 100 ? tono(VERDE, 0.55 - 0.03 * j, X0 + q, y + j) : tono(TELA, 0.68, X0 + q, y + j));
        testo(t, piccolo_, X0 + 260, y, f("%.0f su %.0f", b, n), ink, A::destra), y += 13;
    }
    if (o.empty()) testo(t, piccolo_, X0, y, "ancora nessuno", grigio);
    // --- per aereo, e i primati
    riquadro(X0 + 284, 288, "Per aereo");
    y = 310;
    for (int i = 0; i < AEREI_IN_VOLO; ++i) if (c.per_aereo[S(i)] && y < 380) testo(t, piccolo_, X0 + 284, y, nome_aereo(i), ink), testo(t, piccolo_, X1, y, f(c.per_aereo[S(i)] == 1 ? "%.0f volo, %.0f ore e %.0f min" : "%.0f voli, %.0f ore e %.0f min", c.per_aereo[S(i)], std::floor(c.minuti_per_aereo[S(i)] / 60.0), c.minuti_per_aereo[S(i)] % 60), grigio, A::destra), y += 13;
    if (!c.voli) testo(t, piccolo_, X0 + 284, y, "ancora nessuno", grigio), y += 13;
    y = std::max(y + 8, 388), riquadro(X0 + 284, y, "Primati"), y += 24;
    for (const auto& [a, b] : std::vector<std::pair<std::string, std::string>>{{"quota", f("%.0f m", c.quota)}, {"velocità", f("%.0f km/h", c.veloce)}, {"carico", f("%.1f g", c.carico)}, {"volo più lungo", f("%.0f min", c.lungo)}, {"riusciti di fila", std::to_string(c.serie)}, {"merito", f("%.0f punti", c_->punti())}}) testo(t, piccolo_, X0 + 284, y, a, grigio), testo(t, piccolo_, X1, y, b, ink, A::destra), y += 13;
    matricola(t);
}

void Scrivania::pagina_obiettivi(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const auto& T = Obiettivi::tutti();
    const int qui = std::clamp(riga_[obiettivi], 0, static_cast<int>(T.size()) - 1), presi = ob_.quanti(), n = static_cast<int>(T.size());
    testo(t, medio_, X0, 56, f("%.0f su %.0f", presi, n), ink), testo(t, piccolo_, X1, 58, "valgono in carriera e fuori; nei duelli conta solo il libro dei duelli", grigio, Allinea::destra);
    for (int i = 0; i < 544; ++i) for (int j = 0; j < 5; ++j) t.pixel(X0 + i, 71 + j, i * n < presi * 544 ? tono(OCRA, 0.7 - 0.05 * j, i, j) : tono(TELA, 0.66, i, j));
    const int file = (n + PER_FILA - 1) / PER_FILA, passo = std::min(51, 418 / file);      // le file si stringono quando crescono
    for (int i = 0; i < n; ++i) {
        const int x = X0 + (i % PER_FILA) * 42 - 1, y = 83 + (i / PER_FILA) * passo;
        if (i == qui) t.rettangolo_pieno(x - 1, y - 2, 42, 45, OCRA.in(8)), t.cornice(x - 1, y - 2, 42, 45, ROSSO.in(3));
        icona(t, x, y, T[S(i)], ob_.preso(i)), zone_.push_back({{x - 1, y - 2, 42, passo}, 1, i});
    }
    testo(t, piccolo_, X0, 506, "frecce: si guarda    il cerchio: bronzo, argento, oro    in ferro quelli che mancano", grigio);
    // --- a destra, da vicino
    const Obiettivo& o = T[S(qui)];
    const bool preso = ob_.preso(qui);
    Tela piccola(LATO_ICONA, LATO_ICONA);
    piccola.riempi(0), icona(piccola, 0, 0, o, preso);
    constexpr int Z = 4;
    const int ox = (MX0 + MX1) / 2 - LATO_ICONA * Z / 2, oy = 34;
    for (int j = 0; j < LATO_ICONA * Z; ++j) for (int i = 0; i < LATO_ICONA * Z; ++i) {
        const double r = std::hypot(i / Z + 0.5 - LATO_ICONA / 2.0, j / Z + 0.5 - LATO_ICONA / 2.0);
        if (r < LATO_ICONA / 2.0 || (o.dato && o.icona != Icona::aereo && j / Z >= LATO_ICONA - 11 && i / Z >= LATO_ICONA - 5 - piccolo_.misura(std::to_string(o.dato)))) t.pixel(ox + i, oy + j, piccola.riga(j / Z)[i / Z]);
    }
    int y = oy + LATO_ICONA * Z + 18;
    testo(t, piccolo_, (MX0 + MX1) / 2, y, Obiettivi::gruppi()[S(o.gruppo)], grigio, Allinea::centro), y += 14;
    for (const auto& r : a_capo(stampo_, maiuscole(o.nome), MX1 - MX0)) testo(t, stampo_, (MX0 + MX1) / 2, y, r, preso ? ROSSO.in(2) : ink, Allinea::centro), y += 20;
    y += 4;
    for (const auto& r : a_capo(grande_, o.testo, MX1 - MX0)) testo(t, grande_, (MX0 + MX1) / 2, y, r, ink, Allinea::centro), y += 18;
    y += 12;
    if (preso) testo(t, medio_, (MX0 + MX1) / 2, y, "preso il " + ob_.quando(qui), VERDE.in(1), Allinea::centro);
    else {
        const double a = ob_.avanti(o), quanto = o.conta == std::string("minuti") ? 60 : 1;
        for (int i = 0; i < 240; ++i) for (int j = 0; j < 10; ++j) t.pixel((MX0 + MX1) / 2 - 120 + i, y + j, i < a * 240 ? tono(OCRA, 0.75 - 0.03 * j, i, j) : tono(TELA, 0.68, i, j));
        t.cornice((MX0 + MX1) / 2 - 121, y - 1, 242, 12, grigio), testo(t, medio_, (MX0 + MX1) / 2, y + 18, f(quanto > 1 ? "%.1f ore su %.0f" : "%.0f su %.0f", std::floor(ob_.conto(o.conta)) / quanto, o.quanto / quanto), grigio, Allinea::centro);
    }
}

const Macchina* Scrivania::macchina_scelta() const {
    const auto& v = c_->officina().macchine;
    return v.empty() ? nullptr : &v[S(std::clamp(riga_[officina], 0, static_cast<int>(v.size()) - 1))];
}

void Scrivania::pagina_officina(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    using A = Allinea;
    const Officina& o = c_->officina();
    const int g = c_->giorno(), n = static_cast<int>(o.macchine.size());
    const bool rot = c_->rotativo();
    testo(t, stampo_, X0, 56, "L'OFFICINA", ink), testo(t, medio_, X1, 58, std::to_string(o.pronte(g)) + " macchine pronte su " + std::to_string(n), CIELO.in(1), A::destra);
    testo(t, piccolo_, X0, 78, "Un motore " + std::string(rot ? "rotativo" : "in linea") + f(" si revisiona ogni %.0f ore. Oltre, tira sempre meno.", Officina::intervallo(rot) / 60), grigio);
    for (const auto& [x, s] : {std::pair{X0, "n."}, std::pair{X0 + 26, "di chi"}, std::pair{X0 + 196, "motore"}, std::pair{X0 + 306, "in tutto"}, std::pair{X0 + 358, "toppe"}, std::pair{X0 + 398, "stato"}}) testo(t, piccolo_, x, 96, s, grigio);
    constexpr int RIGHE = 25;
    int& cima = cima_[officina];
    riga_[officina] = std::clamp(riga_[officina], 0, std::max(0, n - 1)), cima = std::clamp(cima, std::max(0, riga_[officina] - RIGHE + 1), riga_[officina]);
    const int vola = c_->macchina();
    for (int i = cima; i < std::min(n, cima + RIGHE); ++i) {
        const Macchina& m = o.macchine[S(i)];
        const int y = 110 + (i - cima) * 15;
        const bool qui = i == riga_[officina], mia = m.di == c_->id(), su = m.pronta <= g;
        if (qui) t.rettangolo_pieno(X0 - 6, y - 2, X1 - X0 + 11, 14, OCRA.in(8));
        testo(t, macchina_, X0 + 18, y, std::to_string(m.numero), mia ? ROSSO.in(2) : ink, A::destra);
        const Persona* p = m.di >= 0 ? c_->fronte().persona(m.di) : nullptr;
        testo(t, medio_, X0 + 26, y, taglia(medio_, p ? p->firma() : "di scorta", 162), mia ? ROSSO.in(2) : p ? ink : grigio);
        // la barra delle ore: piena alla scadenza
        const double u = Officina::usura(m, rot);
        t.rettangolo_pieno(X0 + 196, y + 2, 62, 6, TELA.in(6)), t.rettangolo_pieno(X0 + 196, y + 2, static_cast<int>(62 * std::min(1.0, u)), 6, u >= 1 ? ROSSO.in(3) : u > 0.75 ? OCRA.in(4) : VERDE.in(3)), t.cornice(X0 + 196, y + 2, 62, 6, grigio);
        testo(t, piccolo_, X0 + 290, y + 2, std::to_string(m.minuti / 60) + " ore", u >= 1 ? ROSSO.in(3) : ink, A::destra), testo(t, piccolo_, X0 + 340, y + 2, std::to_string(m.vita / 60) + " ore", ink, A::destra), testo(t, piccolo_, X0 + 380, y + 2, std::to_string(m.toppe), ink, A::destra);
        testo(t, piccolo_, X0 + 398, y + 2, taglia(piccolo_, su ? (m.numero == vola ? "pronta: la volate voi" : "pronta") : breve(m.pronta) + ", " + m.guaio, X1 - X0 - 396), su ? VERDE.in(1) : ROSSO.in(3));
        zone_.push_back({{X0 - 6, y - 2, X1 - X0 + 11, 15}, 1, i});
    }
    testo(t, piccolo_, X0, 506, "Se le macchine pronte non bastano, i compagni restano a terra, e a volte anche voi.", grigio);
    // --- a destra: quella sotto il dito
    const Macchina* m = macchina_scelta();
    if (!m) return;
    const Persona* p = m->di >= 0 ? c_->fronte().persona(m->di) : nullptr;
    const bool su = m->pronta <= g;
    testo(t, stampo_, MX0, 26, "LA NUMERO " + std::to_string(m->numero), ink), testo(t, medio_, MX0, 48, taglia(medio_, nome_aereo(std::max(0, c_->aereo())) + (p ? ", " + p->firma() : std::string(", di scorta")), MX1 - MX0), CIELO.in(1));
    if (const Tela* q = foto("officina")) incolla(t, *q, MX0 + 6, 68);
    int y = 206;
    auto dice = [&](const std::string& s, std::uint8_t c) { for (const auto& r : a_capo(medio_, s, MX1 - MX0)) testo(t, medio_, MX0, y, r, c), y += 14; y += 4; };
    const double u = Officina::usura(*m, rot);
    dice(su ? "Pronta." : "Pronta dal giorno " + breve(m->pronta) + ": " + m->guaio + ".", su ? VERDE.in(1) : ROSSO.in(3));
    if (m->guaio.find("deposito") == std::string::npos) {
        dice(u < 0.25 ? "Il motore è come nuovo." : u < 0.75 ? "Il motore gira bene." : u < 1 ? "Il motore comincia a perdere qualche giro." : u < 1.5 ? "La revisione è scaduta: manca un po' di forza, e in salita si sente." : "Il motore è stanco: compressione bassa e giochi nelle bronzine.", ink);
        dice(m->toppe == 0 ? "Nemmeno una toppa." : m->toppe < 8 ? "Qualche toppa sulla tela." : m->toppe < 30 ? "Tante toppe, e una vernice che non è più la stessa da una parte all'altra." : "Più toppe che tela. In mensa ne parlano con rispetto.", ink);
    }
    if (m->di == c_->id() && !c_->segno().empty()) dice("Porta il vostro segno. Su una di scorta il segno non c'è.", grigio);
    y = std::max(y + 6, 420);
    const bool mio = m->di == c_->id(), capo = c_->incarico() == Incarico::comandante;
    tasto(t, MX0, y, "Invio: la prendo io", Tasto::apri, su && !mio && (m->di < 0 || capo)), y += 24;
    tasto(t, MX0, y, "R: revisione del motore", Tasto::revisione, su && (mio || capo) && m->minuti >= Officina::intervallo(rot) / 4), y += 24;
    tasto(t, MX0, y, "P: precedenza, un giorno prima", Tasto::precedenza, m->pronta > g + 1 && m->guaio.find("deposito") == std::string::npos && (c_->incarico() >= Incarico::capopattuglia || mio));
}

void Scrivania::pagina_aereo(Tela& t) {
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const int a = c_->aereo();
    testo(t, stampo_, X0, 56, maiuscole(nome_aereo(a)), ink), testo(t, medio_, X1, 58, c_->reparto().nome, CIELO.in(1), Allinea::destra);
    const std::string k = "mio:" + segno_scritto();
    if (const Tela* q = foto(k) ? foto(k) : foto("ultimo")) incolla(t, *q, X0 + 8, 82);
    else testo(t, medio_, (X0 + X1) / 2, 190, "la lastra è nel bagno", grigio, Allinea::centro);
    const int e = segno_[0];
    const std::string v[]{e < DISEGNI ? EMBLEMI_[e] : std::string("la ") + (e - DISEGNI < 26 ? "lettera " : "cifra ") + static_cast<char>(e - DISEGNI < 26 ? 'A' + e - DISEGNI : '0' + e - DISEGNI - 26), COLORI[segno_[1] + 1], segno_[2] ? COLORI[segno_[2]] : "senza", segno_[3] ? COLORI[segno_[3]] : "senza", segno_[4] ? COLORI[segno_[4]] : "com'è"};
    for (int i = 0; i < 5; ++i) scelta(t, X0, 344 + 20 * i, 330, COSE[i], v[i], riga_[aereo] == i, i);
    int y = 342;
    const bool puo = c_->puo_dipingere();
    for (const auto& r : a_capo(medio_, puo ? "Il segno è vostro e vi segue da un reparto all'altro. Le insegne nazionali e quelle del reparto restano al loro posto." : "Si può provare sulla carta. Per dipingerlo davvero servono cinque vittorie, o una pattuglia da guidare.", X1 - X0 - 356)) testo(t, medio_, X0 + 356, y, r, puo ? ink : ROSSO.in(3)), y += 14;
    y += 8;
    for (const auto& r : a_capo(piccolo_, a == 6 || a == 9 || a == 13 ? "Su questo aereo il muso si dipinge solo dove c'è lamiera." : a == 10 ? "Sul fianco del Camel c'è la coccarda: il segno sta dietro." : "", X1 - X0 - 356)) testo(t, piccolo_, X0 + 356, y, r, grigio), y += 10;
    const bool uguale = segno_scritto() == c_->segno();
    tasto(t, X0, 470, uguale ? "è già così" : segno_scritto().empty() ? "Invio: si toglie" : "Invio: si dipinge", Tasto::apri, puo && !uguale), testo(t, piccolo_, X0, 506, "su e giù: che cosa    destra e sinistra: come", grigio);
    matricola(t);
}

// Il proprio foglio matricolare, a destra
void Scrivania::matricola(Tela& t) {
    const auto& sc = Schieramento::piave();
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2);
    const Persona& p = c_->voi();
    if (const Tela* q = foto("voi")) incolla(t, *q, MX0 + 5, 31);
    else ombra(t, {MX0, 26, 136, 160}, 3, 3), t.rettangolo_pieno(MX0, 26, 136, 160, TERRA.in(7));
    const int x = MX0 + 150, w = MX1 - x;
    int y = 28;
    for (const auto& r : a_capo(grande_, p.nome, w)) testo(t, grande_, x, y, r, ink), y += 17;
    testo(t, medio_, x, y + 2, p.titolo(), ROSSO.in(2)), y += 16, testo(t, medio_, x, y + 2, c_->incarico_scritto(), CIELO.in(1)), y += 18;
    testo(t, medio_, x, y, taglia(medio_, sc.reparti[S(p.reparto)].nome, w), ink), y += 14;
    if (const int a = c_->aereo(); a >= 0) testo(t, piccolo_, x, y, taglia(piccolo_, nome_aereo(a), w), grigio), y += 11;
    bool prestito = false;
    const std::string campo = Carriera::campo_del(p.reparto, c_->giorno(), &prestito);
    for (const auto& r : a_capo(piccolo_, (prestito ? "campo avanzato di " : "campo di ") + campo, w)) testo(t, piccolo_, x, y, r, grigio), y += 10;
    if (assente(p.stato)) testo(t, medio_, x, y + 3, nome_di(p.stato), ROSSO.in(3)), y += 14;
    if (!c_->anagrafe().dove.empty()) for (const auto& r : a_capo(piccolo_, "di " + c_->anagrafe().dove + (c_->anagrafe().prima.empty() ? "" : "; prima: " + c_->anagrafe().prima), w)) if (y < 180) testo(t, piccolo_, x, y + 3, r, grigio), y += 10;
    y = 200, t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 8;
    const std::pair<const char*, std::string> V[]{{"vittorie", std::to_string(p.vittorie())}, {"chieste", std::to_string(p.conto.chieste)}, {"voli", std::to_string(p.conto.voli)}, {"ore", std::to_string(p.conto.minuti / 60)}, {"abbattuto", std::to_string(p.conto.abbattuto)}, {"ferite", std::to_string(p.conto.ferite)}};
    for (int i = 0; i < 6; ++i) testo(t, macchina_, MX0 + 27 + 54 * i, y, V[i].second, i == 0 ? ROSSO.in(2) : ink, Allinea::centro), testo(t, piccolo_, MX0 + 27 + 54 * i, y + 14, V[i].first, grigio, Allinea::centro);
    y += 30, t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 8;
    if (c_->fine() == Carriera::Fine::no) {
        for (const std::string& s : {c_->stima_scritta(), c_->prossimo_grado()}) for (const auto& r : a_capo(medio_, s, MX1 - MX0)) testo(t, medio_, MX0, y, r, ink), y += 14;
        testo(t, piccolo_, MX0, y + 3, "stanchezza", grigio);
        for (int q = 0; q < 120; ++q) for (int j = 0; j < 7; ++j) t.pixel(MX0 + 64 + q, y + 3 + j, q < p.fatica * 120 ? tono(p.fatica > 0.6 ? ROSSO : OCRA, 0.62 - 0.04 * j, q, j) : tono(TELA, 0.68, q, j));
        t.cornice(MX0 + 63, y + 2, 122, 9, grigio), y += 18;
    }
    if (!p.medaglie.empty()) {
        for (const auto& r : a_capo(medio_, p.medaglie + ".", MX1 - MX0)) testo(t, medio_, MX0, y, r, OCRA.in(1)), y += 14;
        if (c_->assegno() > 0) testo(t, piccolo_, MX0, y, f("assegno: %g corone al mese", c_->assegno()), grigio), y += 11;
    }
    y += 5, t.linea_orizzontale(MX0, MX1, y, TERRA.in(5)), y += 7;
    for (auto v = p.vita.rbegin(); v != p.vita.rend() && y < FONDO - 14; ++v) {
        const auto r = a_capo(piccolo_, v->testo, MX1 - MX0 - 48);
        if (y + 10 * static_cast<int>(r.size()) > FONDO - 2) break;
        testo(t, piccolo_, MX0, y, breve(v->giorno), CIELO.in(1));
        for (const auto& s : r) testo(t, piccolo_, MX0 + 48, y, s, ink), y += 10;
        y += 2;
    }
}

void Scrivania::disegna(Tela& t) {
    for (int y = 0; y < t.altezza(); ++y) std::memcpy(t.riga(y), tavolo_.riga(y), S(t.larghezza()));
    zone_.clear();
    if (!c_) nuova_ ? modulo(t) : pagina_posti(t);
    else {
        linguette(t);
        switch (foglio_) {
            case oggi: pagina_oggi(t), matricola(t); break;
            case posta: pagina_posta(t); break;
            case libretto: pagina_libretto(t); break;
            case il_reparto: pagina_reparto(t); break;
            case officina: pagina_officina(t); break;
            case conti: pagina_conti(t); break;
            case obiettivi: pagina_obiettivi(t); break;
            case aereo: pagina_aereo(t); break;
            default: break;
        }
    }
    if (detto_t_ > 0) {                               // un biglietto appoggiato sul foglio
        const auto r = a_capo(medio_, detto_, 360);
        int w = 0;
        for (const auto& s : r) w = std::max(w, medio_.misura(s));
        const Rettangolo q{(X0 + X1) / 2 - w / 2 - 14, 452 - 7 * static_cast<int>(r.size()), w + 28, 14 * static_cast<int>(r.size()) + 16};
        ombra(t, q, 3, 3), foglio_bianco(t, q, 0.99, 77), t.cornice(q.x, q.y, q.w, q.h, ROSSO.in(3));
        for (std::size_t i = 0; i < r.size(); ++i) testo(t, medio_, (X0 + X1) / 2, q.y + 8 + 14 * static_cast<int>(i), r[i], ROSSO.in(2), Allinea::centro);
    }
}

}  // namespace kots
