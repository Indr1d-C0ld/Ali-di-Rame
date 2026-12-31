#include "ordini.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "grafica/rumore.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/astri.hpp"
#include "nucleo/clima.hpp"
#include "tavolo.hpp"

namespace kots {

using namespace rampa;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr Rettangolo FOGLIO_CARTA{12, 10, 566, 408}, CARTA{22, 20, 546, 388}, FOGLIO{592, 12, 356, 516}, FOTO{366, 392, 212, 136}, CARTELLINO{12, 426, 342, 106};
constexpr int PRIMA = FOGLIO.y + 101, PASSO_VOCI = 15;       // le voci da riempire
const char* const AEREO[]{"Hanriot HD.1", "Albatros D.III (Oef.)", "SAML S.2", "Brandenburg C.I", "Caproni Ca.3", "Brandenburg notturno", "Aviatik (Berg) D.I", "UFAG C.I", "SPAD S.VII", "Phönix D.I", "Sopwith Camel", "Phönix C.I", "SPAD S.XIII", "Phönix D.II", "Nieuport 11", "Pomilio PE", "R.E.8", "SVA 5", "Albatros D.V", "DFW C.V", "SIA 7B", "SP.3", "Nieuport 27", "Bristol F.2b", "AEG G.IV", "Gotha G.IV", "Voisin", "Macchi M.5", "Brandenburg W.18", "Lohner L"};
static_assert(std::size(AEREO) == AEREI_IN_VOLO);
static_assert(std::size(AEREO) == static_cast<std::size_t>(AEREI_IN_VOLO));
const char* const TEMPO[]{"sempre sereno", "gelo, foschia", "tramontana", "pioggia, nubi basse", "afa", "quello del giorno"};
const char* const CHI[]{"nessuno in vista", "novellini", "piloti esperti", "assi"};
const char* const VOCE[]{"AEREO", "COMPITO", "GIORNO", "ORA", "TEMPO", "SI INCONTRANO", "PARTENZA", "BOMBE", "SETTORE", "DOVE"};
// che cosa se ne diceva allora, in due righe [S]
const char* const NOTA[]{"Un posto. Il rotativo lo fa virare stretto a destra; perdona molto, ma ha una mitragliatrice sola.", "Un posto, sei cilindri in linea. Due mitragliatrici, veloce in picchiata; l'ala bassa non ama i carichi.",
                         "Due posti. Pesante, solido, lento a salire. L'osservatore ha una Revelli sull'anello, il pilota la sua.", "Due posti. Stabile, sale bene anche carico. La Schwarzlose dell'osservatore copre la coda.",
                         "Quattro uomini, tre motori. Lento a tutto, ma torna a casa anche con due. Il timone va premuto prima del bisogno.",
                         "Due posti. Di notte, al posto dei Gotha: vernice scura, scarico senza fiamma, luci d'atterraggio. Carico, sale adagio.",
                         "Un posto. Sale come pochi e gira stretto, ma scalda e in picchiata cedono le centine: non tirate a fondo.",
                         "Due posti. Il più svelto fra i biposto. Cabra da solo in salita, e sul prato va posato piano: la schiena è sottile.",
                         "Un posto, otto cilindri a V. Il più svelto in picchiata, e robusto; ma non gira, plana come un sasso e il radiatore va curato.",
                         "Un posto. Robusto, picchia senza paura e sale bene; ma è lento a rispondere, e se un'arma s'inceppa resta inceppata.",
                         "Un posto, due Vickers. Gira come nessuno, soprattutto a destra, dove il muso cade; tirato troppo va in vite. Mai distrarsi.",
                         "Due posti. Grande, stabile, senza capricci: sale poco ma sta su. Dietro non ha deriva, e chi osserva spara quasi dappertutto.",
                         "Un posto, due Vickers. Il più veloce di tutti. L'elica gira al contrario degli altri SPAD, e il riduttore si rompe: se urla, meno gas.",
                         "Un posto. Più leggero e più pronto del D.I. Fino a luglio il castello del motore cede: niente strattoni, e atterraggi morbidi.",
                         "Un posto, ottanta cavalli. Vecchio di due anni: leggero e docile, ma lento, e l'ala bassa non regge le picchiate. Porta i razzi.",
                         "Due posti. Veloce come un caccia, e sale: spesso va senza scorta. Ma il motore pianta, e gli attacchi delle ali non amano gli strappi.",
                         "Due posti. Stabile, lento, ostinato. Non fidatevi della planata: sotto i cento all'ora cade, e il serbatoio sta contro il motore.",
                         "Un posto. Lontano e in fretta: tre ore d'aria, le fotografie le fa da sé. Se vi attaccano non girate: manetta, e via diritto.",
                         "Un posto, della Jasta. Pesante e lento a girare, ma picchia e spara forte. Oltre i 270 l'ala bassa trema: rallentate, o si stacca.",
                         "Due posti, della Flieger-Abteilung. Docile e svelto a girare per la sua mole. Un artiglio sotto l'asse lo ferma sul prato.",
                         "Due posti. Veloce, sale bene, ma il cofano copre la vista. E le ali, tutte insieme, si staccano dalla fusoliera: mai strappare.",
                         "Due posti, e il motore dietro. Davanti si vede tutto e si spara dappertutto; dietro niente, e i caccia lo sanno. Pesante di comandi.",
                         "Un posto. Sale bene e gira stretto, ma nel 1918 è già vecchio e i nemici corrono di più. L'ala di sotto sta su un longherone solo: in picchiata non si insiste.",
                         "Due posti, ma volatelo come un caccia: la Vickers davanti, e le spalle coperte. Forte in picchiata, pigro a rollare. All'atterraggio gli scappa la coda.",
                         "Tre uomini, due motori: il bombardiere della Bogohl. Con uno solo non resta su a pieno carico. Duro di quota: all'atterraggio tirate presto, e deciso.",
                         "Tre uomini, due motori che spingono e non girano mai alla stessa maniera: la rotta va tenuta a mano. Sganciate le bombe, la coda si fa pesante. Se un motore vi lascia, scendete.",
                         "Due posti, e quattro ruote. Vecchio e lento: vola di notte, per chi va di là. Il silenziatore lo fa tacere, ma si arroventa: mai a tutto gas.",
                         "Un posto, su uno scafo. In acqua barra alla pancia finché non sale sul gradino, poi lasciatelo correre. Davanti non ha niente, dietro la testa ha il motore. Ammarate piano, e col muso su.",
                         "Un posto, su uno scafo, e duecentotrenta cavalli: sale meglio del Macchi. Le due armi sono fuori, a portata di mano: se s'inceppano si sbloccano. L'elica è dietro la testa.",
                         "Due posti affiancati, sedici metri d'ala, cento all'ora. Non combatte: cerca. In acqua gli serve tutto il golfo per staccarsi, e in aria va tenuto per mano."};
static_assert(std::size(NOTA) == std::size(AEREO));
void testo(Tela& t, const Carattere& c, int x, int y, const std::string& s, std::uint8_t col, Allinea a = Allinea::sinistra) { c.disegna(t, x, y, s, col, a); }
std::string piana(std::string s) {   // il carattere piccolo non ha l'accento circonflesso
    for (std::size_t i; (i = s.find("ô")) != std::string::npos;) s.replace(i, std::strlen("ô"), "o");
    return s;
}
std::string f(const char* s, double a = 0, double b = 0, double c = 0) {
    char r[200];
    std::snprintf(r, sizeof r, s, a, b, c);
    return r;
}
int gira_(int x, int d, int quanti) { return ((x + d) % quanti + quanti) % quanti; }
std::string ora_scritta(double h) { return f("%.0f.%02.0f", std::floor(h), (h - std::floor(h)) * 60); }
}  // namespace

Ordini::Ordini(int seme)
    : grande_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_a14.fnt")), medio_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b10.fnt")), piccolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/gost_b7.fnt")),
      macchina_(Carattere::carica(KOTS_DATI "/stile/caratteri/macchina.fnt")), stampo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino16.fnt")), titolo_(Carattere::carica(KOTS_DATI "/stile/caratteri/stampino24.fnt")) {
    legno(tavolo_);
    foglio_bianco(tavolo_, FOGLIO_CARTA, 0.86, 440), tavolo_.cornice(CARTA.x - 2, CARTA.y - 2, CARTA.w + 4, CARTA.h + 4, NERO.in(1));
    foglio_bianco(tavolo_, FOGLIO, 0.90, 455), foglio_bianco(tavolo_, CARTELLINO, 0.80, 465);
    for (int k = 0; k < 2; ++k)        // i fori del raccoglitore
        for (int j = -4; j <= 4; ++j)
            for (int i = -4; i <= 4; ++i)
                if (i * i + j * j <= 14) tavolo_.pixel(FOGLIO.x + 10 + i, FOGLIO.y + 170 + 180 * k + j, i * i + j * j > 9 ? TELA.in(5) : LEGNO.in(2));
    riscrivi(Compito::caccia, 0, DEL_GIORNO, 1, true, static_cast<std::uint64_t>(seme), -1, -1);
}

void Ordini::rumore(Specie s, double p, double fr, double tra) {
    Impulso i;
    i.t = vero_ + tra, i.specie = s, i.p = static_cast<float>(p), i.f = static_cast<float>(fr), i.seme = static_cast<std::uint64_t>(vero_ * 6007) * 31 + rumori_.size() + 1;
    rumori_.push_back(i);
}

void Ordini::riscrivi(Compito c, int a, int t, int n, bool terra, std::uint64_t seme, int quando, double alle, int bombe) {
    const Allestimento era = a == o_.aereo ? o_.allestimento : Allestimento{};       // con un altro aereo si ricomincia dal carico di regola
    const bool so = com_e_del_ >= 0 && com_e_del_ == quando;
    const Provenienza via = zona_ == Zona::piave ? Provenienza{} : sede_in(zona_, a, quando);
    o_ = Ordine::scrivi(c, a, t, n, terra, seme, quando, alle, bombe, zona_ == Zona::piave ? nullptr : &via, so ? &com_e_ : nullptr, so ? vuole(a) : nullptr, so ? &linea_ : nullptr);
    o_.allestimento = era;
    rifare_ = true, battuto_ = 0, sentito_ = 0;
    rumore(Specie::carta, 0.22);
}
const Disegno* Ordini::vuole(int a) const {
    if (zona_ != Zona::piave) return comandi::di(comandi_, aereo_nostro(a), zona_ == Zona::grappa ? 3 : 4);
    const std::string casa = Ordine::scrivi(Compito::campo, a, 0, 0, true, 1).casa;
    for (const auto& c : Teatro::piave().campi) if (c.nome == casa) return comandi::di(comandi_, aereo_nostro(a), comandi::settore_di(comandi::metro_di({c.x, c.y, 0})));
    return nullptr;
}
void Ordini::guarda(std::vector<Retrovia> r, int del, std::vector<Disegno> comandi, const Linea& linea) {
    const bool altra = linea.avanti != o_.linea.avanti;
    com_e_ = std::move(r), com_e_del_ = del, comandi_ = std::move(comandi), linea_ = linea;
    if (o_.giorno == del && altra) return riscrivi(o_.compito, o_.aereo, o_.tempo, o_.avversari, o_.da_terra, o_.seme, o_.giorno, o_.ora, o_.carico);
    if (o_.giorno != del || (o_.compito != Compito::fotografie && o_.compito != Compito::artiglieria && o_.compito != Compito::bombardamento)) return;
    const Provenienza via = zona_ == Zona::piave ? Provenienza{} : sede_in(zona_, o_.aereo, o_.giorno);
    const Ordine n = Ordine::scrivi(o_.compito, o_.aereo, o_.tempo, o_.avversari, o_.da_terra, o_.seme, o_.giorno, o_.ora, o_.carico, zona_ == Zona::piave ? nullptr : &via, &com_e_, vuole(o_.aereo), &linea_);
    if (norma(n.meta - o_.meta) > 1) riscrivi(o_.compito, o_.aereo, o_.tempo, o_.avversari, o_.da_terra, o_.seme, o_.giorno, o_.ora, o_.carico);
}
void Ordini::imposta(int a, Compito c, int cielo, int chi, bool da_terra, std::uint64_t seme, int quando, double alle, int bombe, Zona zona) { zona_ = zona, riscrivi(c, a, cielo, chi, da_terra, seme, quando, alle, bombe); }

void Ordini::scegli(Voce v, int d) {
    int a = o_.aereo, t = o_.tempo, n = o_.avversari, c = static_cast<int>(o_.compito), b = CARICO_DEL_COMANDO;        // con un altro aereo, compito o bersaglio le bombe le risceglie il comando
    bool terra = o_.da_terra;
    std::uint64_t seme = o_.seme;
    int di_ = o_.giorno;
    double h = v == giorno || (v == aereo && aereo_notturno(gira_(a, d, AEREI_IN_VOLO)) != aereo_notturno(a)) ? -1 : o_.ora;    // un altro giorno, un'altra alba: l'ora la riscrive il comando; e così fra chi vola di giorno e chi di notte
    if (v == giorno || v == ora || v == tempo || v == avversari || v == partenza || v == settore) b = o_.carico;
    auto gira = [&](int x, int quanti) { return gira_(x, d, quanti); };
    switch (v) {
        case aereo: a = gira(a, AEREI_IN_VOLO); break;
        case compito:
            do c = gira(c, COMPITI);
            while (!adatto(static_cast<Compito>(c), a));
            break;
        case giorno: di_ += d; break;           // con PagSu e PagGiù un mese per volta
        case ora: h += 0.25 * d; break;
        case tempo: t = gira(t, DEL_GIORNO + 1); break;
        case avversari: n = gira(n, 4); break;
        case partenza: terra = !terra; break;
        case carico: {
            const int quanti = static_cast<int>(carichi_di(a).size());
            if (!sceglie_le_bombe(o_.compito, a) || quanti == 0) return;
            b = gira(o_.carico + 1, quanti + 1) - 1;
            break;
        }
        case settore: zona_ = static_cast<Zona>(gira(static_cast<int>(zona_), ZONE)); break;
        case luogo: seme = d > 0 ? seme + 1 : std::max<std::uint64_t>(1, seme - 1); break;
        case VOCI: return;
    }
    const int da = arrivo_di(a), quanti = std::min(ultimo_volo(), partenza_di(a)) - da + 1;
    riscrivi(static_cast<Compito>(c), a, t, n, terra, seme, da + ((di_ - da) % quanti + quanti) % quanti, h, b);
}

void Ordini::passa_il_tempo(double durata) {
    const double pronti = o_.ora + durata + 1.5, fuso = o_.ora - o_.solare();      // benzina, nastri, toppe, un caffè
    const bool domani = pronti > tramonto_di(o_.giorno) + fuso - 1.25, dorme = pronti < alba_di(o_.giorno) + fuso + 0.25;      // chi ha volato di notte la mattina dorme
    riscrivi(o_.compito, o_.aereo, o_.tempo, o_.avversari, o_.da_terra, o_.seme, o_.giorno + domani, domani || dorme ? -1 : std::ceil(pronti * 4) / 4, o_.carico);
}

void Ordini::premi(Tasto k) {
    if (k == Tasto::su) voce_ = (voce_ + VOCI - 1) % VOCI, rumore(Specie::tasto, 0.35);
    if (k == Tasto::giu) voce_ = (voce_ + 1) % VOCI, rumore(Specie::tasto, 0.35);
    if (k == Tasto::prima) scegli(static_cast<Voce>(voce_), -1);
    if (k == Tasto::dopo) scegli(static_cast<Voce>(voce_), 1);
    if (k == Tasto::mese_prima) scegli(giorno, -30);
    if (k == Tasto::mese_dopo) scegli(giorno, 30);
}

bool Ordini::clicca(int x, int y) {
    if (x < FOGLIO.x || x >= FOGLIO.x + FOGLIO.w) return false;
    if (y >= FOGLIO.y + FOGLIO.h - 50) return true;                     // il timbro
    const int r = (y - PRIMA + 4) / PASSO_VOCI;
    if (y >= PRIMA - 4 && r < VOCI) voce_ = r, scegli(static_cast<Voce>(r), x < FOGLIO.x + 150 ? -1 : 1);
    return false;
}

void Ordini::avanza(double dt) {
    vero_ += dt;
    std::size_t tutto = 0;
    for (const auto& r : corpo().righe) tutto += r.size();
    battuto_ = std::min(battuto_ + dt * 150, static_cast<double>(tutto));
    if (battuto_ < static_cast<double>(tutto) && battuto_ - sentito_ > 10) sentito_ = battuto_, rumore(Specie::tasto, 0.16, 520);   // l'attendente batte svelto
    suono_.t = vero_, suono_.impulsi.swap(rumori_), rumori_.clear(), suono_.soffi.clear();
    suono_.soffi.push_back({9001, Timbro::fronte, 0.04f, 48, 1, {}});
}

// Quello che c'è scritto a macchina, riga per riga
// Il bollettino e il comando occupano quello che occupano; l'ordine si stringe finché sta sopra la firma: prima l'interlinea, poi il carattere
Ordini::Corpo Ordini::corpo() const {
    constexpr int LARGO = FOGLIO.w - 40, FIRMA = FOGLIO.y + FOGLIO.h - 78;
    Corpo c;
    std::string cielo = o_.tempo == DEL_GIORNO ? Clima::piave().bollettino(o_.giorno) : "";       // il bollettino: che tempo farà, e com'è il fiume
    if (o_.al_buio()) {                // e di notte la luna: quando sorge, con l'orologio di chi vola
        std::string l = luna_a_parole(o_.solare() < 12 ? o_.giorno - 1 : o_.giorno, o_.ora - o_.solare());
        l[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(l[0])));
        cielo += (cielo.empty() ? "" : " ") + l + ".";
    }
    if (!cielo.empty()) c.cielo = a_capo(piccolo_, cielo, LARGO);
    if (c.cielo.size() > 4) c.cielo.resize(4);
    if (const Disegno* w = com_e_del_ == o_.giorno ? vuole(o_.aereo) : nullptr) c.comando = a_capo(piccolo_, o_.voluto ? o_.perche : "Il comando: " + w->perche, LARGO);      // che cosa vuole il comando, e se è per questo che si parte
    if (c.comando.size() > 2) c.comando.resize(2);
    c.y = PRIMA + VOCI * PASSO_VOCI + 6;
    const int da = c.y + 10 * static_cast<int>(c.cielo.size() + c.comando.size()) + (c.cielo.empty() ? 4 : 3);
    struct Modo { const Carattere* con; int passo; };
    for (const Modo m : {Modo{&macchina_, 13}, Modo{&macchina_, 12}, Modo{&macchina_, 11}, Modo{&piccolo_, 10}}) {
        c.con = m.con, c.passo = m.passo, c.righe = foglio(*m.con), c.resta = FIRMA - da + (m.passo - 10);
        for (const auto& q : c.righe) c.resta -= q.empty() ? 5 : m.passo;
        if (c.resta >= 0) break;
    }
    return c;
}

std::vector<std::string> Ordini::foglio(const Carattere& con) const {
    std::vector<std::string> r;
    std::string tutto;
    for (const auto& q : o_.testo) tutto += (tutto.empty() ? "" : " ") + q;
    for (auto& q : a_capo(con, tutto, FOGLIO.w - 40)) r.push_back(q);
    r.push_back("");
    V3 p{Teatro::piave().campi.front().x, Teatro::piave().campi.front().y, 0};
    for (const auto& c : Teatro::piave().campi) if (c.nome == o_.casa) p = {c.x, c.y, 0};
    r.push_back((o_.da_terra ? "Motori alle " : "Già in volo alle ") + ora_scritta(o_.ora) + f(". Quota %.0f metri.", std::round(o_.tappe.front().p.z / 50) * 50));
    for (const auto& q : o_.tappe) {   // ogni tratto: la bussola e i chilometri
        const V3 d = q.p - p;
        r.push_back(f("per %03.0f, km %.0f: ", std::fmod(450 - std::atan2(d.y, d.x) * 180 / PI, 360), std::hypot(d.x, d.y) / 1000) + q.nome), p = q.p;
    }
    if (o_.al_buio()) {
        r.push_back(o_.compito == Compito::fotografie ? "Senza sole le lastre restano nere." : "Fuochi accesi al ritorno.");
    }
    if (const auto& q = o_.allestimento; !q.di_regola()) {
        const Scheda s = Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(o_.aereo) + ".toml");
        std::string che;
        if (q.benzina >= 0) che += f("benzina %.0f litri", capienza(s) / 0.72 * q.benzina / 100);
        if (q.nastri != 100) che += (che.empty() ? "" : ", ") + f("nastri al %.0f%%", q.nastri);
        if (q.miscela != Allestimento::Nastro::regola) che += (che.empty() ? "" : ", ") + std::string(nome_di(q.miscela));
        if (q.razzi) che += (che.empty() ? "" : ", ") + f("%.0f razzi Le Prieur sui montanti", q.razzi);
        if (q.aggiunta) che += (che.empty() ? "" : ", ") + std::string(s.arma_in_piu() ? "Lewis sull'ala" : "secondo treppiede");
        for (auto& w : a_capo(con, "Caricato a vostro modo" + (che.empty() ? "." : ": " + che + "."), FOGLIO.w - 40)) r.push_back(w);
    }
    if (o_.compito == Compito::pallone && o_.allestimento.miscela == Allestimento::Nastro::regola) r.push_back("Nastro: incendiarie e traccianti.");
    if (o_.compito == Compito::ponte || o_.compito == Compito::sommergibile || ((aereo_biposto(o_.aereo) || aereo_britannico(o_.aereo) || aereo_solitario(o_.aereo)) && (o_.compito == Compito::colonna || o_.compito == Compito::campo || o_.compito == Compito::bombardamento))) for (auto& q : a_capo(con, o_.carico < 0 ? "Senza bombe." : "Bombe: " + carichi_di(o_.aereo)[S(o_.carico)].nome + ".", FOGLIO.w - 40)) r.push_back(q);
    if (o_.compito == Compito::fotografie) r.push_back("Carico: macchina fotografica, 12 lastre.");
    if (o_.compito == Compito::artiglieria) r.push_back("Carico: apparecchio radiotelegrafico.");
    if (o_.compito == Compito::agente) r.push_back("Al posto dell'osservatore, un passeggero.");
    if (o_.compito == Compito::paracadute) r.push_back("Un passeggero, un paracadute, due bombe di copertura.");
    if (o_.compito == Compito::segnali) r.push_back("Carico: macchina fotografica, 12 lastre.");
    if (o_.compito == Compito::piccioni) r.push_back("Carico: tre ceste, coi loro paracadute.");
    if (o_.compito == Compito::volantini) r.push_back(aereo_biposto(o_.aereo) || aereo_solitario(o_.aereo) ? "Carico: 14 pacchi di manifestini." : "Carico: sei pacchi, dentro la carlinga.");
    if (o_.avversari >= 2 && !o_.al_buio() && o_.compito != Compito::scorta) r.push_back(!aereo_da_caccia(o_.aereo) ? "Un caccia vi farà da scorta." : "Un gregario volerà con voi.");
    return r;
}

const Tela& Ordini::foto(int a) {      // davanti alle tende del suo campo, una mattina chiara
    if (const auto i = foto_.find(a); i != foto_.end()) return i->second;
    Tela q(FOTO.w - 12, FOTO.h - 12);
    Pittore p(q, Tavolozza::piave());
    const auto& te = Teatro::piave();
    std::vector<Base> b;
    const std::string casa = Ordine::scrivi(Compito::campo, a, 0, 0, true, 1).casa;
    for (const auto& c : te.campi) if (c.nome == casa) b.push_back(Base::apri(c));
    Velivolo v = Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(a) + ".toml"), 5);
    posa_a_terra(v, b[0].partenza(), b[0].prua()), v.spegni_e_raffredda();
    const Modello m = Modello::costruisci(Velivolo::costruisci(v.scheda()));
    const V3 av = v.q.ruota({1, 0, 0}), d = unita(V3{av.x, av.y, 0}), l{-d.y, d.x, 0};
    const double grande = aereo_grande(a) ? 2.15 : aereo_biposto(a) ? 1.32 : 1.0;
    Occhio o = Occhio::guarda(v.pos + d * (8.2 * grande) + l * (6.2 * grande) + V3{0, 0, 0.7}, v.pos + V3{0, 0, 0.25}, 200);
    o.cx = q.larghezza() / 2.0, o.cy = q.altezza() * 0.52;
    p.comincia(o, unita(d * 0.45 + l * 0.75 + V3{0, 0, 0.55}));      // il sole alle spalle del fotografo
    Arredi arredi;
    prepara_campi(p, b), paesaggio(p, 0), p.campagna(nullptr), disegna_campi(p, b, {2, 1, 0}, 0, arredi);
    p.ombra_a_terra(v, m, b[0].quota), p.aereo(v, m), p.contorni();
    in_seppia(q, Tavolozza::piave(), 520 + static_cast<std::uint32_t>(a));
    return foto_.emplace(a, std::move(q)).first->second;
}

void Ordini::inquadra() {
    const auto& te = Teatro::piave();
    double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
    auto con = [&](double x, double y) { x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y); };
    for (const auto& c : te.campi) if (c.nome == o_.casa) con(c.x, c.y);
    for (const auto& q : o_.tappe) con(q.p.x, q.p.y);
    vista_.r = CARTA, vista_.mpp = std::max({(x1 - x0) / (CARTA.w - 190), (y1 - y0) / (CARTA.h - 170), 34.0});
    vista_.mpp = std::min({vista_.mpp, (te.est - te.ovest) / CARTA.w * 0.99, (te.nord - te.sud) / CARTA.h * 0.99});
    const double mx = vista_.mpp * CARTA.w / 2, my = vista_.mpp * CARTA.h / 2;
    vista_.cx = std::clamp((x0 + x1) / 2 + 14 * vista_.mpp, te.ovest + mx, te.est - mx), vista_.cy = std::clamp((y0 + y1) / 2 - 22 * vista_.mpp, te.sud + my, te.nord - my);
}

void Ordini::disegna(Tela& t) {
    if (rifare_) {
        inquadra();
        const CaratteriCarta c{&grande_, &medio_, &piccolo_};
        disegna_carta(carta_, vista_, Teatro::piave(), c, &o_.linea);
        std::vector<Missione::Punto> tappe;
        for (const auto& q : o_.tappe) tappe.push_back({q.nome, q.p});
        V3 casa;
        for (const auto& q : Teatro::piave().campi) if (q.nome == o_.casa) casa = {q.x, q.y, 0};
        disegna_tappe(carta_, vista_, tappe, casa, medio_);
        rifare_ = false;
    }
    for (int y = 0; y < ALTEZZA_TELA; ++y) std::memcpy(t.riga(y), tavolo_.riga(y), S(LARGHEZZA_TELA));
    for (int y = CARTA.y; y < CARTA.y + CARTA.h; ++y) std::memcpy(t.riga(y) + CARTA.x, carta_.riga(y) + CARTA.x, S(CARTA.w));
    const std::uint8_t ink = NERO.in(1), grigio = CUOIO.in(2), copia = CIELO.in(1);
    const int a = o_.aereo;
    const bool noi = aereo_nostro(a);
    // --- la fotografia, infilata sotto la carta con una graffa
    ombra(t, FOTO, 4, 4);
    for (int y = 0; y < FOTO.h; ++y)
        for (int x = 0; x < FOTO.w; ++x) t.pixel(FOTO.x + x, FOTO.y + y, tono(TELA, 0.96 - (std::min({x, y, FOTO.w - 1 - x, FOTO.h - 1 - y}) == 0 ? 0.25 : 0.0), x, y));
    const Tela& fo = foto(a);
    for (int y = 0; y < fo.altezza(); ++y) std::memcpy(t.riga(FOTO.y + 6 + y) + FOTO.x + 6, fo.riga(y), S(fo.larghezza()));
    for (int k = 0; k < 2; ++k) {      // la graffa d'acciaio
        const int gx = FOTO.x + 24 + 5 * k;
        t.linea_verticale(gx, FOTO.y - 9 + 3 * k, FOTO.y + 17 - 4 * k, METALLO.in(9)), t.linea_verticale(gx + 1, FOTO.y - 8 + 3 * k, FOTO.y + 17 - 4 * k, METALLO.in(3));
    }
    t.linea_orizzontale(FOTO.x + 24, FOTO.x + 29, FOTO.y - 9, METALLO.in(9)), t.linea_orizzontale(FOTO.x + 24, FOTO.x + 29, FOTO.y + 17, METALLO.in(6));
    // --- il cartellino dell'aereo
    Scheda s = Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(a) + ".toml").al(o_.giorno);      // quello di quel mese: motori e code cambiano
    s.appendi(o_.carico);
    int x = CARTELLINO.x + 12, y = CARTELLINO.y + 8;
    testo(t, grande_, x, y, s.nome, ink), testo(t, piccolo_, CARTELLINO.x + CARTELLINO.w - 12, y + 5, o_.reparto, grigio, Allinea::destra), y += 18;
    t.linea_orizzontale(x, CARTELLINO.x + CARTELLINO.w - 12, y - 1, grigio), y += 4;
    double sale = 0;
    for (const auto& q : s.storia.salita) if (std::abs(q[0] - 2000) < 60) sale = q[1] * 2000 / q[0];
    testo(t, piccolo_, x, y, ((s.motori() == 1) ? std::string() : "tre ") + piana(s.motore.nome) + f((s.motori() == 1) ? ", %.0f cavalli" : ", %.0f cavalli l'uno", s.motore.cavalli), ink), y += 11;
    testo(t, piccolo_, x, y, f("%.0f km/h    tangenza %.0f m", s.storia.vmax_kmh, s.storia.tangenza) + (sale > 0 ? f("    a 2000 m in %.0f min %02.0f s", std::floor(sale / 60), std::fmod(sale, 60)) : std::string()), ink), y += 11;
    std::string armi;
    for (const auto& q : s.armi) if (!q.facoltativa || o_.allestimento.aggiunta) armi += (armi.empty() ? "" : ", ") + q.nome;
    if (s.bombe.quante) armi += "; bombe: " + s.carichi[S(s.carico)].nome;
    for (const auto& q : a_capo(piccolo_, armi, CARTELLINO.w - 24)) testo(t, piccolo_, x, y, q, ink), y += 10;
    y += 3;
    for (const auto& q : a_capo(piccolo_, NOTA[a], CARTELLINO.w - 24)) testo(t, piccolo_, x, y, q, CUOIO.in(1)), y += 10;
    // --- l'ordine
    const int cx = FOGLIO.x + FOGLIO.w / 2, x0 = FOGLIO.x + 24, x1 = FOGLIO.x + FOGLIO.w - 16;
    testo(t, macchina_, cx, FOGLIO.y + 12, aereo_britannico(a) ? (o_.giorno >= giorno_di(1918, 4, 1) ? "ROYAL AIR FORCE - ITALIA" : "ROYAL FLYING CORPS - ITALIA") : noi ? "REGIO ESERCITO - AERONAUTICA" : aereo_tedesco(a) ? "DEUTSCHE LUFTSTREITKRÄFTE" : "K.u.k. LUFTFAHRTRUPPEN", ink, Allinea::centro);
    const std::string chi = o_.reparto + ", campo di " + o_.casa;
    testo(t, macchina_.misura(chi) < FOGLIO.w - 24 ? macchina_ : medio_.misura(chi) < FOGLIO.w - 24 ? medio_ : piccolo_, cx, FOGLIO.y + 26, chi, ink, Allinea::centro);
    testo(t, titolo_, cx, FOGLIO.y + 44, "ORDINE DI VOLO", aereo_britannico(a) ? CIELO.in(1) : noi ? VERDE.in(2) : GRIGIOAZZURRO.in(1), Allinea::centro);
    testo(t, macchina_, x0, FOGLIO.y + 76, f("N. %.0f", o_.numero), ink), testo(t, macchina_, x1, FOGLIO.y + 76, o_.data, ink, Allinea::destra);
    t.linea_orizzontale(x0, x1, FOGLIO.y + 91, grigio), t.linea_orizzontale(x0, x1, FOGLIO.y + 93, grigio);
    const std::string valori[]{AEREO[a], titolo_di(o_), o_.data, ora_scritta(o_.ora), TEMPO[o_.tempo], CHI[o_.avversari], o_.da_terra ? "dal campo" : "già in quota",
                                 carichi_di(a).empty() ? "nessuna" : !sceglie_le_bombe(o_.compito, a) ? "come da compito" : o_.carico < 0 ? "nessuna" : carichi_di(a)[S(o_.carico)].nome, nome_di(o_.zona), f("ordine n. %.0f", o_.numero)};
    for (int k = 0; k < VOCI; ++k) {
        const int ry = PRIMA + k * PASSO_VOCI, vx = x0 + 104;
        const bool questa = k == voce_;
        if (questa) t.rettangolo_pieno(x0 - 6, ry - 5, x1 - x0 + 12, PASSO_VOCI - 1, TELA.in(8));
        testo(t, piccolo_, x0, ry + 1, VOCE[k], questa ? ROSSO.in(3) : grigio);
        for (int i = vx; i < x1; i += 3) t.pixel(i, ry + 11, TERRA.in(5));
        const std::string& che = k == luogo ? o_.luogo : valori[k];
        const int posto = x1 - vx - 16;
        const Carattere& con = macchina_.misura(che) <= posto ? macchina_ : medio_.misura(che) <= posto ? medio_ : piccolo_;   // ciò che non ci sta a macchina si scrive a mano, e se è lungo in piccolo
        testo(t, con, vx + 6, &con == &piccolo_ ? ry + 1 : ry - 1, taglia(con, che, posto), questa ? ink : copia);
        if (questa)                    // le due frecce
            for (int j = 0; j < 5; ++j) t.linea_verticale(vx - 9 + j, ry + 4 - j, ry + 4 + j, ROSSO.in(3)), t.linea_verticale(x1 + 1 - j, ry + 4 - j, ry + 4 + j, ROSSO.in(3));
    }
    y = PRIMA + VOCI * PASSO_VOCI + 5;
    t.linea_orizzontale(x0, x1, y - 4, grigio);
    const Corpo c = corpo();
    y = c.y;
    for (const auto& q : c.cielo) testo(t, piccolo_, x0, y, piana(q), CIELO.in(1)), y += 10;
    for (const auto& q : c.comando) testo(t, piccolo_, x0, y, q, o_.voluto ? ROSSO.in(2) : CUOIO.in(1)), y += 10;
    y += c.cielo.empty() ? 4 : 3;
    double resta = battuto_;
    for (const auto& q : c.righe) {
        if (resta <= 0) break;
        std::size_t n = std::min(q.size(), static_cast<std::size_t>(resta));
        while (n > 0 && n < q.size() && (static_cast<unsigned char>(q[n]) & 0xC0) == 0x80) --n;
        testo(t, *c.con, x0, y, q.substr(0, n), ink), resta -= static_cast<double>(q.size()), y += q.empty() ? 5 : c.passo;
    }
    // la firma del comandante, sempre la stessa, sempre illeggibile
    const int fy = FOGLIO.y + FOGLIO.h - 62;
    testo(t, piccolo_, x0, fy - 14, "Il comandante", grigio);
    for (int k = 0; const auto& q : a_capo(piccolo_, ieri, x1 - x0 - 116)) if (k < 3) testo(t, piccolo_, x0 + 116, fy - 14 + 10 * k++, q, grigio);
    double px = x0 + 2, py = fy + 6;
    for (int i = 1; i < 150; ++i) {
        const double u = i / 150.0, nx = x0 + 2 + 96 * u + 5 * std::sin(u * 31), ny = fy + 6 - 9 * std::sin(u * 23) * (1 - 0.75 * u) - 5 * u;
        linea_spessa(t, px, py, nx, ny, copia, 1), px = nx, py = ny;
    }
    timbro(t, stampo_, x1, FOGLIO.y + FOGLIO.h - 48, "IN VOLO: INVIO", ROSSO.in(3), 530);
    piccolo_.disegna(t, FOGLIO.x + FOGLIO.w / 2, FOGLIO.y + FOGLIO.h - 22, "frecce: si sceglie   Pag: il mese   Invio: si parte   G: volo libero   F10 regole", grigio, Allinea::centro);
    piccolo_.disegna(t, FOGLIO.x + FOGLIO.w / 2, FOGLIO.y + FOGLIO.h - 12, "F1 libro  F2 comandi  F3 duelli  F4 albo  F5 carriera  F6 carico  F7 missioni", grigio, Allinea::centro);
}

}  // namespace kots
