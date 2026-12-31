// L'ordine di volo: si sceglie il compito, e la carta dice dove. I luoghi sono quelli veri del Piave; chi c'era quel giorno è inventato, e verosimile.

#include <algorithm>
#include <cstdio>

#include "nucleo/albo.hpp"
#include "nucleo/campagna.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/retrovie.hpp"
#include "nucleo/rilievo.hpp"
#include "nucleo/sortita.hpp"

namespace kots {

namespace {
struct Luogo { double lat, lon; const char* nome; };
constexpr const char* COMPITO[COMPITI]{"Caccia al ricognitore", "Scorta a un ricognitore", "Attacco a un pallone", "Mitragliamento di una colonna", "Incursione su un campo", "Ricognizione fotografica", "Direzione del tiro", "Bombardamento di una passerella",
                                           "Un informatore da posare di là", "Un informatore col paracadute", "Lettura dei teli", "Piccioni per un informatore", "Lancio di manifestini", "Bombardamento delle retrovie", "Caccia a un sommergibile"};
constexpr const char* FILE_[AEREI_IN_VOLO]{"hanriot_hd1", "albatros_d3_oef153", "saml_s2", "brandenburg_c1", "caproni_ca3", "brandenburg_c1_notte", "aviatik_d1", "ufag_c1", "spad7", "phonix_d1", "sopwith_camel", "phonix_c1", "spad13", "phonix_d2", "nieuport11", "pomilio_pe", "re8", "sva5", "albatros_d5", "dfw_c5", "sia7b", "sp3", "nieuport27", "bristol_f2b", "aeg_g4", "gotha_g4", "voisin_sit", "macchi_m5", "brandenburg_w18", "lohner_l"};
constexpr const char* CASA[AEREI_IN_VOLO]{"S. Luca", "Ghirano", "S. Luca", "Motta di Livenza", "Padova", "La Comina", "S. Fior", "Gajarine", "Marcon", "S. Pietro in Campo", "Grossa", "Godega", "Quinto di Treviso", "Colle Umberto", "Marcon", "Marcon", "Istrana", "S. Pelagio", "S. Fior", "Motta di Livenza", "Istrana", "S. Pietro in Gu", "S. Luca", "Villaverla", "La Comina", "La Comina", "Marcon", "Sant'Andrea", "Trieste", "Parenzo"};
constexpr const char* REPARTO[AEREI_IN_VOLO]{"78a Squadriglia", "Flik 51/J", "115a Squadriglia", "Flik 19", "7a Squadriglia Caproni", "Flik 105/G", "Flik 74/J", "Flik 4/D", "77a Squadriglia", "Flik 30/J", "28 Squadron", "Flik 28/D", "91a Squadriglia", "Flik 68/J", "77a Squadriglia", "23a Squadriglia", "34 Squadron", "87a Squadriglia", "Jasta 39", "FA(A) 204", "36a Squadriglia", "33a Squadriglia", "79a Squadriglia", "139 Squadron", "Bogohl 4", "Flik 103/G", "Servizio informazioni, 3a Armata", "260a Squadriglia", "Seeflugstation Triest", "Seeflugstation Parenzo"};      // la 105/G, che era la 33, stava fra La Comina e Aviano [F, dossier 16]; la 7a stava a Padova dal 4 gennaio al 22 luglio 1918 [F, dossier 9]
constexpr int MESE[5]{5, 1, 3, 6, 7};            // del 1918: quando un tempo scelto a piacere è di casa
// dove, di là e di qua: il punto sta quattro o cinque chilometri dietro la linea
constexpr Luogo DI_LA[]{{45.742, 12.503, "le batterie a oriente di Ponte di Piave"}, {45.668, 12.592, "i depositi presso S. Donà"}, {45.868, 12.262, "le riserve fra Susegana e Conegliano"}, {45.802, 12.402, "gli accantonamenti a nord di Cimadolmo"}};
constexpr Luogo DI_QUA[]{{45.782, 12.212, "le batterie fra Spresiano e Arcade"}, {45.702, 12.398, "le retrovie di S. Biagio"}, {45.652, 12.452, "i depositi di Monastier"}, {45.742, 12.318, "gli accantonamenti di Breda"}};
// la laguna e il basso Piave, dove volavano gli idrovolanti di Sant'Andrea: di qua il litorale e Venezia, di là la palude bonificata fra il Piave e la Livenza [F i luoghi; che cosa ci sta è S]
constexpr Luogo MARE_LA[]{{45.606, 12.720, "le batterie di Grisolera"}, {45.590, 12.790, "i depositi di Revedoli"}, {45.655, 12.690, "gli accantonamenti di Torre di Mosto"}, {45.665, 12.600, "le batterie dietro S. Donà"}};
constexpr Luogo MARE_QUA[]{{45.500, 12.590, "le batterie del Cavallino"}, {45.560, 12.480, "le retrovie di Portegrandi"}, {45.437, 12.360, "l'Arsenale di Venezia"}, {45.527, 12.640, "le linee di Cavazuccherina"}};
// dall'altra parte del golfo: quello che i caccia di Trieste difendevano [F, dossier 64 §5], e dove i sommergibili italiani venivano in agguato, sulle rotte fra Trieste e Pola [F la zona, dossier 65 §6; i punti sono S]
constexpr Luogo GOLFO[]{{45.650, 13.757, "il porto di Trieste"}, {45.797, 13.548, "i cantieri di Monfalcone"}, {45.228, 13.594, "la stazione di Parenzo"}, {45.678, 13.392, "la stazione di Grado"}};
constexpr Luogo AGGUATI[]{{45.290, 13.380, "al largo di Parenzo"}, {45.430, 13.370, "al largo di Salvore"}, {45.160, 13.450, "al largo di Orsera"}, {45.370, 13.420, "al largo di Umago"}};
constexpr Luogo GUADI_LORO[]{{45.684, 12.508, "Zenson"}, {45.703, 12.478, "Salgareda"}, {45.722, 12.458, "Ponte di Piave"}};
constexpr Luogo GUADI_NOSTRI[]{{45.776, 12.325, "Maserada"}, {45.774, 12.365, "le grave di Papadopoli"}, {45.800, 12.266, "Nervesa"}};

// dove il servizio informazioni manda la gente: quindici chilometri e più dietro la linea, fra Vittorio, Sacile e la Livenza [F54, F55 per la zona; i punti sono S]
constexpr Luogo PRATI[]{{45.975, 12.330, "il torrente Friga, sotto Vittorio"}, {45.930, 12.420, "Orsago"}, {45.900, 12.560, "Prata"}, {45.960, 12.560, "Fontanafredda"}, {45.830, 12.560, "Mansuè"}, {45.800, 12.700, "Annone"}, {45.930, 12.360, "Cordignano"}};
constexpr Luogo CITTA_LORO[]{{45.887, 12.297, "Conegliano"}, {45.990, 12.297, "Vittorio"}, {45.780, 12.488, "Oderzo"}, {45.779, 12.609, "Motta"}, {45.900, 12.172, "Pieve di Soligo"}};
constexpr Luogo CITTA_NOSTRE[]{{45.666, 12.245, "Treviso"}, {45.722, 12.330, "Breda"}, {45.688, 12.375, "S. Biagio"}, {45.739, 12.236, "Villorba"}, {45.628, 12.375, "Roncade"}};

// il Grappa e l'Altopiano: le stazioni di fondovalle, i baraccamenti sui prati, le batterie nei boschi. I paesi e le valli sono quelli veri [F: la carta], che cosa ci sta è verosimile [S]
constexpr Luogo GRAPPA_LA[]{{45.990, 11.855, "le batterie di Val Seren"}, {46.010, 11.795, "i depositi di Arsiè"}, {45.925, 11.930, "gli accantonamenti di Quero"}, {46.017, 11.905, "la stazione di Feltre"}};
constexpr Luogo GRAPPA_QUA[]{{45.843, 11.875, "le batterie di Crespano"}, {45.822, 11.800, "le retrovie di Borso"}, {45.846, 11.930, "i depositi di Possagno"}, {45.838, 11.990, "gli accantonamenti di Cavaso"}};
constexpr Luogo ALTO_LA[]{{45.905, 11.500, "le riserve di Camporovere"}, {45.893, 11.548, "le batterie di Gallio"}, {45.925, 11.575, "i baraccamenti di Campomulo"}, {45.878, 11.420, "le batterie di Val d'Assa"}, {45.965, 11.702, "la stazione di Primolano"}};
constexpr Luogo ALTO_QUA[]{{45.838, 11.460, "le batterie di Cesuna"}, {45.815, 11.530, "i magazzini di Granezza"}, {45.820, 11.410, "gli accantonamenti di Tresché Conca"}, {45.785, 11.580, "le retrovie di Lusiana"}};
constexpr Luogo CITTA_GRAPPA_LA[]{{46.017, 11.905, "Feltre"}, {46.010, 11.795, "Fonzaso"}, {45.965, 11.702, "Primolano"}}, CITTA_GRAPPA_QUA[]{{45.767, 11.735, "Bassano"}, {45.800, 11.915, "Asolo"}, {45.670, 11.927, "Castelfranco"}};
constexpr Luogo CITTA_ALTO_LA[]{{46.052, 11.457, "Borgo Valsugana"}, {46.010, 11.300, "Levico"}, {45.965, 11.702, "Primolano"}}, CITTA_ALTO_QUA[]{{45.707, 11.478, "Thiene"}, {45.713, 11.357, "Schio"}, {45.745, 11.655, "Marostica"}, {45.767, 11.735, "Bassano"}};

const Teatro::Campo& campo_di(const Teatro& te, const std::string& n) {
    for (const auto& c : te.campi) if (c.nome == n) return c;
    return te.campi.front();
}
V3 libero(const Teatro& te, V3 p, double largo) {   // un prato vero: né acqua né case né strada, attorno al punto che si vorrebbe
    for (int k = 0; k < 240; ++k) {
        const double g = k * 2.399963, r = 28 * std::sqrt(static_cast<double>(k));
        const V3 q = p + V3{r * std::cos(g), r * std::sin(g), 0};
        const auto c = te.qui(q.x, q.y);
        if (c.fiume > largo && c.strada > largo && c.ferro > largo && c.paese_d > 1.25 && te.terreno(q.x, q.y) != Terreno::acqua) return q;
    }
    return p;
}
struct Radura { V3 p; double prua = 0; bool c_e = false; };
Radura prato_lungo(const Teatro& te, V3 presso, const V3* via_da = nullptr) {       // 420 metri d'erba per 44, senza strade né case: dove può scendere un biposto
    for (int k = 0; k < 2200; ++k) {
        const double g = k * 2.399963, r = 70 * std::sqrt(static_cast<double>(k));
        const V3 p = presso + V3{r * std::cos(g), r * std::sin(g), 0};
        if (via_da && std::hypot(p.x - via_da->x, p.y - via_da->y) < 1500) continue;
        const auto a = Appezzamento::in(p.x, p.y);
        for (int j = 0; j < 2; ++j) {
            const V3 d = j ? V3{-a.sx, a.cx, 0} : V3{a.cx, a.sx, 0}, s{-d.y, d.x, 0};
            bool ok = true;
            for (int u = -210; u <= 210 && ok; u += 15)
                for (int w = -1; w <= 1 && ok; ++w) {
                    const V3 x = p + d * u + s * (22.0 * w);
                    const auto e = te.qui(x.x, x.y);
                    ok = te.terreno(x.x, x.y) == Terreno::prato && e.strada > 25 && e.ferro > 40 && e.paese_d > 1.2 && e.fiume > 60 && e.campo < 0 && Cascina::presso(x.x, x.y).distanza(x.x, x.y) > 60;
                }
            if (ok) return {p, std::atan2(d.y, d.x), true};
        }
    }
    return {presso, 0, false};
}
std::string frase(const char* s, const std::string& a = "", const std::string& b = "") {
    char r[300];
    std::snprintf(r, sizeof r, s, a.c_str(), b.c_str());
    return r;
}
}  // namespace

const char* nome_di(Compito c) { return COMPITO[static_cast<std::size_t>(c)]; }
const char* file_di(int a) { return FILE_[static_cast<std::size_t>(a)]; }
const char* reparto_di(int a) { return REPARTO[static_cast<std::size_t>(a)]; }
const char* casa_di(int a) { return CASA[static_cast<std::size_t>(a)]; }
int arrivo_di(int a) { return a == 6 ? giorno_di(1918, 1, 23) : a == 7 ? giorno_di(1918, 6, 1) : a == 9 ? giorno_di(1918, 6, 10) : a == 10 ? giorno_di(1917, 11, 28) : a == 11 ? giorno_di(1918, 5, 20) : a == 12 ? giorno_di(1918, 3, 11) : a == 13 ? giorno_di(1918, 6, 5) : a == 15 ? giorno_di(1918, 2, 15) : a == 16 ? giorno_di(1917, 11, 28) : a == 17 ? giorno_di(1918, 5, 20) : a == 18 ? giorno_di(1917, 11, 12) : a == 20 ? giorno_di(1917, 11, 28) : a == 23 ? giorno_di(1918, 7, 3) : a == 24 ? giorno_di(1917, 12, 8) : a == 25 ? giorno_di(1918, 4, 1) : a == 26 ? giorno_di(1918, 5, 15) : a == 27 ? giorno_di(1917, 11, 10) : primo_giorno(); }      // la 74/J nasce a S. Fior con gli Aviatik [F, dossier 9]; il Voisin è a Marcon per le prove a metà maggio [F, dossier 62]
int partenza_di(int a) { return a == 29 ? giorno_di(1918, 7, 31) : a == 18 ? giorno_di(1918, 3, 24) : a == 19 ? giorno_di(1918, 3, 14) : a == 20 ? giorno_di(1918, 6, 24) : a == 24 ? giorno_di(1918, 3, 25) : a == 25 ? giorno_di(1918, 9, 23) : armistizio(); }      // il Lohner: gli ultimi voli che conosciamo sono di giugno, il resto è scuola [S, dossier 65]; la Jasta 1 passa al fronte occidentale il 25 marzo [F]; l'ultima Flieger-Abteilung va via fra metà febbraio e metà marzo [C, dossier 46]
const std::vector<SchedaCarico>& carichi_di(int a) {
    static const auto tutti = [] {
        std::vector<std::vector<SchedaCarico>> v;
        for (const char* n : FILE_) v.push_back(Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml").carichi);
        return v;
    }();
    return tutti[static_cast<std::size_t>(a)];
}
namespace {
// Che cosa si appende, se lo decide il comando: bombe grosse per quello che va spezzato, incendiarie fra le altre per quello che brucia, il carico di regola per il resto [S]
int adatto_a(int aereo, Compito c, Retro che) {
    const auto& v = carichi_di(aereo);
    if (v.empty()) return SENZA_BOMBE;
    const bool spezza = c == Compito::ponte || (c == Compito::bombardamento && che == Retro::treno), brucia = c == Compito::campo || (c == Compito::bombardamento && (che == Retro::deposito || che == Retro::accampamento || che == Retro::parco));
    int r = 0;
    if (c == Compito::sommergibile) for (std::size_t i = 0; i < v.size(); ++i) if (v[i].lotti[0].che == Ordigno::mina) return static_cast<int>(i);
    for (std::size_t i = 1; i < v.size(); ++i) {
        const auto& l = v[i].lotti;
        const bool fuoco = std::any_of(l.begin(), l.end(), [](const SchedaLotto& x) { return x.che == Ordigno::incendiaria; });
        if (spezza && !fuoco && v[i].quante() >= 4 && l[0].kg > v[static_cast<std::size_t>(r)].lotti[0].kg) r = static_cast<int>(i);      // meno di quattro sono troppo poche per sbagliare
        if (brucia && fuoco && l.size() > 1) return static_cast<int>(i);
    }
    return r;
}
}  // namespace
bool adatto(Compito c, int a) {
    if (a == 29) return c == Compito::sommergibile;      // nel 1918 il Lohner non è più di prima linea: scuola, pattuglia, e la caccia ai sommergibili [F, dossier 65]
    if (a == 28) return c == Compito::caccia || c == Compito::scorta;      // difesa della costa, e qualche scorta: non portava bombe [F, dossier 64]
    if (aereo_idro(a)) return c == Compito::caccia || c == Compito::scorta || c == Compito::pallone || c == Compito::colonna;      // la caccia, la scorta, e negli ultimi giorni le strade della ritirata [F, dossier 63]
    if (aereo_delle_spie(a)) return c == Compito::agente || c == Compito::piccioni;
    if (aereo_grande(a) || aereo_notturno(a)) return c == Compito::bombardamento || c == Compito::ponte || c == Compito::campo || c == Compito::volantini;      // quello che i Caproni facevano davvero, di notte e di giorno
    if (aereo_solitario(a)) return c == Compito::fotografie || c == Compito::volantini || c == Compito::bombardamento || c == Compito::colonna || c == Compito::campo;      // fotografie lontane, manifestini, bombe leggere [F]: la caccia non lo volle
    switch (c) {
        case Compito::caccia: case Compito::scorta: case Compito::pallone: return aereo_da_caccia(a);
        case Compito::fotografie: case Compito::artiglieria: case Compito::ponte: case Compito::bombardamento: return aereo_biposto(a);
        case Compito::agente: case Compito::paracadute: case Compito::segnali: case Compito::piccioni: return a == 2;      // il SAML al posto degli SP.4 che lo fecero davvero [S]; col Voisin, qui sopra; dall'altra parte non ne sappiamo niente
        case Compito::sommergibile: return false;
        default: return true;
    }
}
Meteo tempo_numero(int k) { return k == 1 ? Meteo::inverno() : k == 2 ? Meteo::tramontana() : k == 3 ? Meteo::pioggia_di_giugno() : k == 4 ? Meteo::afa() : Meteo::sereno(); }
constexpr const char* BLINDATE = "Due autoblindo: non sparano sopra di sé. Lasciarle a chi ha bombe.";
// Le Lancia sulla nostra carta: il Solstizio e l'inseguimento sono documentati giorno per giorno; negli altri mesi stavano ferme, e una volta su sei qualcuna si muove [F le date, dossier 55 §6; la quota è S]
const char* blindata_di(int giorno) { return giorno < giorno_di(1918, 3, 1) ? "lancia_1z" : "lancia_1zm"; }
int blindate_di(const Ordine& o) {
    if (o.compito != Compito::colonna || o.zona == Zona::altopiano || o.scenario) return 0;
    const int g = o.giorno;
    if (aereo_nostro(o.aereo)) return g >= giorno_di(1918, 10, 30) ? 2 : 0;       // l'inseguimento: le squadriglie sono passate di là dal Piave
    if ((g >= giorno_di(1918, 6, 15) && g <= giorno_di(1918, 6, 23)) || g >= giorno_di(1918, 10, 24)) return 2;
    return (o.seme * 5 + static_cast<std::uint64_t>(g)) % 6 == 0 ? 2 : 0;
}
int primo_giorno() { return giorno_di(1917, 11, 10); }
int armistizio() { return giorno_di(1918, 11, 4); }
int ultimo_giorno() { return giorno_di(1918, 10, 29); }              // a tirare a sorte
int ultimo_volo() { return giorno_di(1918, 11, 1); }                 // a scegliere: dal due novembre la linea è fuori dalla nostra carta
double Ordine::solare() const { return ora - (aereo_nostro(aereo) ? legale(giorno) : legale_austriaca(giorno)); }
bool Ordine::al_buio() const { return solare() < alba_di(giorno) - 0.4 || solare() > tramonto_di(giorno) + 0.4; }
Meteo Ordine::cielo(double h) const {
    if (tempo == DEL_GIORNO) return Clima::piave().alle(giorno, h);
    Meteo m = tempo_numero(tempo);
    m.ora = h, m.anno = giorno % 365, m.seme = static_cast<std::uint32_t>(giorno), m.cumuli = true;
    metti_gli_astri(m, giorno, h);
    return m;
}

const char* nome_di(Zona z) { constexpr const char* N[ZONE]{"il Piave", "il Grappa", "l'Altopiano"}; return N[static_cast<std::size_t>(z)]; }
Zona zona_del(int reparto) {
    const auto& r = Schieramento::piave().reparti;
    if (reparto < 0 || reparto >= static_cast<int>(r.size())) return Zona::piave;
    const auto& s = r[static_cast<std::size_t>(reparto)].settore;
    return s == "altopiano" ? Zona::altopiano : s == "grappa" ? Zona::grappa : Zona::piave;
}
double sotto_le_nubi(Zona z) { return z == Zona::altopiano ? 1150 : z == Zona::grappa ? 500 : 0; }

Ordine Ordine::scrivi(Compito c, int aereo, int tempo, int avversari, bool da_terra, std::uint64_t seme, int giorno, double ora, int carico, const Provenienza* sede, const std::vector<Retrovia>* retro, const Disegno* vuole, const Linea* linea) {      // retro: le retrovie com'è il fronte quel giorno; senza, quelle della carta
    const Teatro& te = Teatro::piave();
    Ordine o;
    o.aereo = std::clamp(aereo, 0, AEREI_IN_VOLO - 1), o.tempo = std::clamp(tempo, 0, DEL_GIORNO), o.avversari = std::clamp(avversari, 0, 3), o.da_terra = da_terra, o.seme = seme;
    while (!adatto(c, o.aereo)) c = static_cast<Compito>((static_cast<int>(c) + 1) % COMPITI);
    if (sede) o.zona = std::max(sede->zona, zona_del(sede->numero));
    if (c == Compito::ponte && o.zona != Zona::piave) c = Compito::bombardamento;      // lassù fiumi da passare non ce ne sono
    o.compito = c;
    if (linea) o.linea = *linea;
    Casuale k(seme * 7919 + static_cast<std::uint64_t>(c) * 131 + static_cast<std::uint64_t>(o.aereo) * 17);
    const bool noi = aereo_nostro(o.aereo);          // «noi» è chi gioca dalla parte italiana
    const std::size_t A = static_cast<std::size_t>(o.aereo);
    o.casa = CASA[A], o.reparto = REPARTO[A];
    if (sede) o.casa = sede->campo, o.reparto = sede->reparto, o.reparto_n = sede->numero;
    // --- quando. Il giorno e l'ora non toccano i dadi del resto: la stessa missione si può volare in un altro giorno
    Casuale quando(seme * 104729 + 7);
    const int dal = sede ? primo_giorno() : arrivo_di(o.aereo), al = std::min(ultimo_volo(), partenza_di(o.aereo));
    o.giorno = giorno >= 0 ? std::clamp(giorno, dal, al)
               : o.tempo == DEL_GIORNO ? dal + static_cast<int>(quando.uniforme(0, std::min(ultimo_giorno(), al) - dal + 0.999))
                                       : giorno_di(1918, MESE[static_cast<std::size_t>(o.tempo)], 2 + static_cast<int>(quando.uniforme(0, 26)));
    o.giorno = std::max(o.giorno, dal);
    if (o.giorno > al) o.giorno = dal + static_cast<int>(quando.uniforme(0, al - dal + 0.999));      // il mese di quel tempo per lui non viene: un giorno qualunque dei suoi
    if (const int da = giorno_di(1918, 5, 20); giorno < 0 && per_le_spie(c) && o.giorno < da) o.giorno = da + (o.giorno - primo_giorno()) * (ultimo_giorno() - da) / std::max(1, da - primo_giorno());      // cominciarono a fine maggio [F54]
    if (const int da = giorno_di(1918, 4, 1); giorno < 0 && o.aereo == 5 && o.giorno < da) o.giorno = da + (o.giorno - primo_giorno()) * (ultimo_giorno() - da) / std::max(1, da - primo_giorno());      // le compagnie G del gruppo di Aviano, a primavera [S]
    const double orologio = noi ? legale(o.giorno) : legale_austriaca(o.giorno), prima = alba_di(o.giorno) + orologio, buio = tramonto_di(o.giorno) + orologio;
    auto quarto = [](double h) { return std::ceil(h * 4 - 1e-6) / 4; };
    if (ora >= 0) o.ora = std::fmod(quarto(ora), 24.0);                    // anche di notte: allora conta la luna
    else if (di_notte(c) || aereo_notturno(o.aereo) || (c == Compito::bombardamento && seme % 2 == 0)) {      // si bombardava di giorno e, sempre più, di notte                          // la luna alta, il cielo pulito: si guarda la notte del comando, e se non va una delle seguenti
        const int primo = o.giorno;
        double meglio = -1e9;
        for (int g = 0; g < (giorno >= 0 ? 1 : 30) && meglio < 0.48; ++g) {
            const int n = primo + g > ultimo_giorno() ? primo - g : primo + g;
            const double su = alba_di(n), giu = tramonto_di(n), gusto = 0.12 * quando.uniforme();      // un'ora o l'altra, se la luna è alta lo stesso
            for (double h = 0; h < 24; h += 0.5) {
                if (h > su - 3 && h < giu + 1.75) continue;
                Ordine p = o;
                p.giorno = n;
                const Meteo x = p.cielo(h);
                const double voto = x.lunare() - 0.6 * liscio(0.35, 0.9, x.nubi) - (x.nebbia_cima > 30) - 0.3 * std::min(3.0, x.pioggia) - (x.visibile < 4000) + gusto * std::sin(h * 2.3 + 60 * gusto);
                if (voto > meglio + 0.02) meglio = voto, o.giorno = n, o.ora = std::fmod(quarto(h + (noi ? legale(n) : legale_austriaca(n))) + 24.0, 24.0);
            }
        }
    } else {                                           // dal mattino in poi; e se c'è la nebbia si aspetta che si alzi
        o.ora = quarto(std::max(prima + 0.25, 6.25) + std::floor(quando.uniforme(0, 14)) * 0.25);
        for (double h = o.ora; h < buio - 1.5; h += 0.25)
            if (const Meteo x = o.cielo(h - orologio); x.nebbia_cima < 30 && x.pioggia < 2.5 && x.visibile > 3500 && !(x.nubi > 0.8 && x.base < 480 + sotto_le_nubi(o.zona))) { o.ora = h; break; }
    }
    const Meteo m = o.cielo(o.solare());
    const double tetto = m.nubi > 0.8 ? std::max(260.0, m.base - 130) : 1e9;
    const auto& casa = campo_di(te, o.casa);
    const V3 qui{casa.x, casa.y, 0};
    auto geo = [&](const Luogo& l) { return te.da_geo(l.lat, l.lon); };
    const int Z = static_cast<int>(o.zona);
    auto scegli = [&](const auto& v) { return v[static_cast<std::size_t>(k.uniforme(0, static_cast<double>(std::size(v)) - 1e-9))]; };
    auto alta = [&](double q) { return std::min(q, tetto); };
    const double lato = noi ? -1 : 1;                // il segno di dal_fronte() in casa del nemico
    auto verso_la_linea = [&](V3 p) {                // la normale alla linea: verso casa nostra
        const double d = 400;
        V3 g{o.linea.dal(p.x + d, p.y) - o.linea.dal(p.x - d, p.y), o.linea.dal(p.x, p.y + d) - o.linea.dal(p.x, p.y - d), 0};
        return norma(g) < 1 ? unita(qui - p) : unita(g) * -lato;
    };
    double q = 2400;                                 // la quota del viaggio
    std::string chi, che;
    Retro sotto = Retro::batteria;                   // che cosa si va a colpire, per chi sceglie le bombe
    // un luogo può aver cambiato mano: al suo posto il più vicino che stia ancora dalla parte giusta. verso: -1 e 1, il segno di dal() in casa di chi lo deve tenere
    auto di_oggi = [&](Luogo l, double verso, double margine = 1000) {
        if (!o.linea.mossa()) return l;
        const V3 p = geo(l);
        auto suo = [&](double x, double y) { return o.linea.dal(x, y) * verso; };
        if (suo(p.x, p.y) > margine && suo(p.x, p.y) < 16000) return l;
        for (const double fondo : {9000.0, 1e9}) {
            double meglio = 1e18;
            for (const auto& w : te.paesi)
                if (const double d = suo(w.x, w.y), e = std::hypot(w.x - p.x, w.y - p.y); w.x <= te.est_guerra && d > margine + 200 && d < fondo + margine && e < meglio) meglio = e, te.in_geo({w.x, w.y, 0}, l.lat, l.lon), l.nome = w.nome == "Vittorio V." ? "Vittorio" : w.nome.c_str();
            if (meglio < 1e17) break;
        }
        return l;
    };
    const bool idro = aereo_idro(o.aereo);
    const bool golfo = idro && !noi;                 // dalla parte di Trieste: a difendere sono i porti loro, a essere fotografata la laguna nostra
    const Luogo di_la = golfo ? scegli(MARE_QUA) : di_oggi(idro ? scegli(MARE_LA) : noi ? (Z == 2 ? scegli(ALTO_LA) : Z ? scegli(GRAPPA_LA) : scegli(DI_LA)) : (Z == 2 ? scegli(ALTO_QUA) : Z ? scegli(GRAPPA_QUA) : scegli(DI_QUA)), lato), di_qua = golfo ? scegli(GOLFO) : di_oggi(idro ? scegli(MARE_QUA) : noi ? (Z == 2 ? scegli(ALTO_QUA) : Z ? scegli(GRAPPA_QUA) : scegli(DI_QUA)) : (Z == 2 ? scegli(ALTO_LA) : Z ? scegli(GRAPPA_LA) : scegli(DI_LA)), -lato);
    auto citta_di = [&](bool nostre) {
        if (idro && nostre) return Luogo{45.437, 12.340, "Venezia"};
        return Z == 2 ? nostre ? scegli(CITTA_ALTO_QUA) : scegli(CITTA_ALTO_LA) : Z ? nostre ? scegli(CITTA_GRAPPA_QUA) : scegli(CITTA_GRAPPA_LA) : nostre ? scegli(CITTA_NOSTRE) : scegli(CITTA_LORO);
    };
    const bool segnato = vuole && Casuale(seme * 9973 + static_cast<std::uint64_t>(c) + 35).uniforme() < 0.6;        // tre volte su cinque si va dove vuole il comando [S]
    switch (c) {
        case Compito::caccia: {
            const V3 b = geo(di_qua), t = verso_la_linea(b);
            o.meta = b, o.luogo = di_qua.nome, q = alta(2300);
            const V3 l{-t.y, t.x, 0};
            o.meta = b - l * 2600, o.meta_b = b + l * 2600;
            if (o.al_buio()) {                       // caccia di notte: si gira nella luce dei proiettori, come fece Ancillotto sopra Marcon [F N5]
                const Luogo citta = di_oggi(citta_di(noi), -lato);
                const V3 n = geo(citta), v = verso_la_linea(n), w{-v.y, v.x, 0};
                o.meta = n - w * 2200, o.meta_b = n + w * 2200, o.luogo = citta.nome, q = alta(1600);
                o.testo = {frase("Stanotte si aspettano bombardieri su %s.", o.luogo), "Incrociare senza luci e lasciar fare ai proiettori: chi ci resta preso si vede da lontano,", noi ? "e lui, abbagliato, non vede voi. Lo scarico lo tengono coperto: fuori dai fasci cercate una sagoma." : "e lui, abbagliato, non vede voi. Fuori dai fasci cercate le fiamme dei suoi tre motori."};
                break;
            }
            o.testo = {frase("Un ricognitore nemico fotografa ogni mattina %s.", o.luogo), "Incrociare in quota, impedirgli di finire il lavoro. La nostra contraerea vi dirà", "coi suoi fiocchi dove guardare."};
            break;
        }
        case Compito::scorta: {
            const V3 b = geo(di_la), t = verso_la_linea(b), l{-t.y, t.x, 0};
            o.meta = b - l * 2100, o.meta_b = b + l * 2100, o.luogo = di_la.nome, q = alta(2300);
            o.testo = {frase("Un nostro biposto va a fotografare %s.", o.luogo), "Raggiungerlo di qua dalla linea e non perderlo di vista: arrivare con lui, tornare con lui.", "Chi insegue una preda e lascia solo il ricognitore ha sbagliato missione."};
            break;
        }
        case Compito::pallone:
            o.meta = o.meta_b = libero(te, geo(di_la), 60), o.luogo = di_la.nome, q = alta(1700);
            o.testo = {frase("Un pallone frenato osserva da sopra %s.", o.luogo), "Nel nastro ci sono incendiarie: sparare da vicino e insistere nello stesso punto,", "perché l'idrogeno brucia solo dove si mescola all'aria. Una passata, e via."};
            break;
        case Compito::colonna: {
            double meglio = -1e18;
            for (const double lontano : {34000.0, 90000.0}) {      // se la linea è andata avanti si vola di più
            if (meglio > -1e17) break;
            for (const auto& s : te.strade)
                for (std::size_t i = 0; i + 1 < s.n.size(); ++i) {
                    auto nodo = [&](std::size_t j) { return V3{s.n[j].x, s.n[j].y, 0}; };
                    std::size_t j = i + 1;
                    const V3 v0 = unita(nodo(j) - nodo(i));      // un rettifilo: si va avanti finché la strada non gira
                    while (j + 1 < s.n.size() && punto(unita(nodo(j + 1) - nodo(j)), v0) > (Z ? 0.9990 : 0.9998)) ++j;
                    const V3 a = nodo(i), b = nodo(j), h = (a + b) * 0.5;
                    const double lungo = norma(b - a), d = o.linea.dal(h.x, h.y) * lato, via = norma(h - (Z ? geo(di_la) : qui));      // davanti ai monti conta la valle, non il campo da cui si parte
                    if (lungo < (Z ? 700 : 1900) || d < 2600 || d > (Z ? 16000 : 11000) || via > lontano || o.linea.dal(a.x, a.y) * lato < 1500 || o.linea.dal(b.x, b.y) * lato < 1500) continue;
                    if (const double p = k.uniforme(0, 9000) - via * 0.5; p > meglio) {
                        meglio = p;
                        const bool gira = o.linea.dal(a.x, a.y) * lato < o.linea.dal(b.x, b.y) * lato;   // marciano verso la linea
                        o.meta = gira ? b : a, o.meta_b = gira ? a : b;
                    }
                }
            }
            const V3 d = unita(o.meta_b - o.meta);
            o.meta += d * (0.22 * norma(o.meta_b - o.meta)), o.luogo = te.dove(o.meta.x, o.meta.y), q = alta(900);
            if (o.linea.dal(o.meta.x, o.meta.y) * lato < std::abs(te.dal_fronte(o.meta.x, o.meta.y)) - 2500) {      // la linea gli viene addosso: non marciano più verso il fronte, se ne vanno
                std::swap(o.meta, o.meta_b);
                o.testo = {"Colonne in ritirata, " + o.luogo + ".", "Uomini, carri e pezzi su una strada sola: fermare la testa e la strada è chiusa. Attaccare", "lungo la colonna, non di traverso. Le retroguardie hanno mitragliatrici."};
                if (blindate_di(o)) o.testo.push_back(noi ? "Due nostre autoblindo li inseguono: hanno il tricolore sulla torretta." : BLINDATE);
                break;
            }
            o.testo = {"Truppe in marcia verso la linea, " + o.luogo + ".", "Sorprenderle sulla strada e disperderle. Attaccare lungo la colonna, non di traverso,", "e non tornare due volte dalla stessa parte: hanno mitragliatrici."};
            if (blindate_di(o)) o.testo.push_back(noi ? "Due nostre autoblindo li inseguono: hanno il tricolore sulla torretta." : BLINDATE);
            break;
        }
        case Compito::campo: {
            const char* const la[]{"Portobuffolè", "Motta di Livenza"};
            const char* const qua[]{"Istrana", "S. Pelagio"};
            const std::string quale = (noi ? la : qua)[k.uniforme() < 0.5 ? 0 : 1];
            Teatro::Campo b = campo_di(te, quale);
            if (Z) {                                  // davanti ai monti: uno dei due campi loro più vicini
                double primo = 1e18, secondo = 1e18;
                Teatro::Campo x = b, y = b;
                for (const auto& w : te.campi)
                    if (const double e = std::hypot(w.x - geo(di_la).x, w.y - geo(di_la).y); w.nostro != noi && o.linea.dal(w.x, w.y) * lato > 5000) {
                        if (e < primo) secondo = primo, y = x, primo = e, x = w;
                        else if (e < secondo) secondo = e, y = w;
                    }
                b = quale == (noi ? la : qua)[0] ? x : y;
            }
            if (o.linea.dal(b.x, b.y) * lato < 3000) {     // quel campo non è più loro
                double meglio = 1e18;
                const Teatro::Campo era = b;
                for (const auto& w : te.campi) if (const double e = std::hypot(w.x - era.x, w.y - era.y); w.nostro != noi && o.linea.dal(w.x, w.y) * lato > 5000 && e < meglio) meglio = e, b = w;
                if (meglio > 1e17) return scrivi(Compito::colonna, aereo, tempo, avversari, da_terra, seme, giorno, ora, carico, sede, retro, vuole, linea);      // non hanno più campi, qui: restano le strade della ritirata
            }
            const V3 u{std::cos(b.prua), std::sin(b.prua), 0}, v{-u.y, u.x, 0};
            o.meta = V3{b.x, b.y, 0} + v * 156 - u * 140, o.meta_b = o.meta + u * 280, o.luogo = "il campo di " + b.nome, q = alta(900);
            o.testo = {"Colpire gli aerei a terra sul campo di " + b.nome + ".", "Stanno in fila davanti alle tende, e gli hangar sono di tela. Scendere una volta sola,", "in fretta: attorno al prato ci sono mitragliatrici, e i caccia partono presto."};
            break;
        }
        case Compito::fotografie: {
            V3 b = geo(di_la);
            if (segnato && vuole->vecchie > 1)       // il tratto di linea che si è guardato meno
                if (const V3 w = o.linea.punto(vuole->buio, noi ? 4600 : -4600); norma(w) > 1 && norma(w - qui) < 42000 && o.linea.dal(w.x, w.y) * lato > 2500) b = w, o.voluto = true, o.perche = "Lo chiede il comando: di quel tratto le ultime lastre hanno " + std::to_string(vuole->vecchie) + " giorni.";
            const V3 t = verso_la_linea(b), l{-t.y, t.x, 0};
            const double s = k.uniforme() < 0.5 ? 1 : -1;
            o.meta = b - l * (2100 * s), o.meta_b = b + l * (2100 * s), o.luogo = o.voluto ? te.dove(b.x, b.y) : di_la.nome, q = alta(2200);
            o.testo = {frase(o.voluto ? "Una striscia di dodici lastre: %s." : "Una striscia di dodici lastre sopra %s.", o.luogo), aereo_solitario(o.aereo) ? "Quota costante, ali in piano, prua ferma: le due macchine dietro il serbatoio scattano" : "Quota costante, ali in piano, prua ferma: l'osservatore scatta da sé quando l'aereo", aereo_solitario(o.aereo) ? "quando l'aereo sta fermo. Chi vi insegue resta indietro. Le lastre valgono solo se tornano a casa." : "sta fermo sotto di lui. Le lastre valgono solo se tornano a casa."};
            break;
        }
        case Compito::artiglieria:
            o.meta = o.meta_b = libero(te, geo(di_la) + verso_la_linea(geo(di_la)) * 700, 45), o.luogo = di_la.nome, q = alta(1600);
            if (retro) {                             // una batteria che c'è davvero, la più vicina a quel paese che tiri ancora
                double meglio = 7000;
                for (const auto& r : *retro)
                    if (r.tipo == Retro::batteria && r.nostra != noi && !r.finta && r.chi && r.guasti < r.quanti)
                        if (const double d = std::hypot(r.p.x - o.meta.x, r.p.y - o.meta.y); d < meglio) meglio = d, o.meta_b = r.p;
                if (segnato && vuole->batteria)
                    for (const auto& r : *retro) if (r.chi == vuole->batteria && r.tipo == Retro::batteria && norma(r.p - qui) < 42000) meglio = 0, o.meta_b = r.p, o.voluto = true, o.perche = vuole->batterie > 1 ? "Lo chiede il comando: di " + std::to_string(vuole->batterie) + " batterie segnate sulla carta è quella che dà più noia." : "Lo chiede il comando: è la sola batteria che si conosca da queste parti.";
                if (meglio < 7000) o.meta = o.meta_b, o.luogo = te.dove(o.meta.x, o.meta.y);
            }
            o.testo = {frase("Dirigere il fuoco dei 149 su una batteria nemica: %s.", o.luogo), "Girare in vista del bersaglio mentre l'osservatore trasmette le correzioni:", "l'ora sul quadrante, dodici a nord, e i metri. Quando il tiro è centrato, l'efficacia."};
            break;
        case Compito::ponte: {
            const Luogo g = noi ? scegli(GUADI_LORO) : scegli(GUADI_NOSTRI);
            const V3 b = geo(g);
            // di traverso al fiume: il ramo d'acqua più largo sotto i cento metri; dove è tutto un ramo solo, come all'ansa di Zenson, il punto più stretto. I fossi non contano
            double meglio = -1e9;
            for (int j = -8; j <= 8; ++j)
                for (int gg = 0; gg < 6; ++gg) {
                    const V3 t = verso_la_linea(b), l{-t.y, t.x, 0}, c0 = b + l * (j * 140.0), d = t * std::cos((gg - 2.5) * 0.12) + l * std::sin((gg - 2.5) * 0.12);
                    double da = 0;
                    bool in = false;
                    for (double s = -900; s <= 900; s += 3) {
                        const V3 p = c0 + d * s;
                        const bool a = te.terreno(p.x, p.y) == Terreno::acqua;
                        if (a && !in) da = s;
                        if (!a && in) if (const double w = s - da, voto = w < 96 ? w : 30 - (w - 96); w > 36 && voto > meglio) meglio = voto, o.meta = c0 + d * (da - 7), o.meta_b = c0 + d * (s + 7);
                        in = a;
                    }
                }
            o.luogo = g.nome, q = alta(900);
            o.testo = {frase("Il nemico ha gettato una passerella sul Piave, presso %s.", g.nome), "Spezzarla con le bombe. Seguire la passerella per il lungo, sotto i quattrocento metri:", "l'osservatore dice quando tirare la leva. Una campata in meno, e di là restano senza pane."};
            break;
        }
        case Compito::agente: {
            const Luogo l = di_oggi(scegli(PRATI), -1, 4000);
            const Radura a = prato_lungo(te, geo(l) + V3{k.uniforme(-600, 600), k.uniforme(-600, 600), 0}), b = prato_lungo(te, a.p + V3{k.uniforme(-1500, 1500), -2200, 0}, &a.p);
            o.meta = a.p, o.corsa = a.prua, o.meta_b = b.p, o.corsa_b = b.prua, o.luogo = l.nome, q = alta(1900);
            o.testo = {frase("Il passeggero scende su un prato presso %s. Non se ne parla, né prima né dopo.", l.nome), "Avvicinarsi col motore al minimo, atterrare corto e tenerlo acceso: vi volta la coda lui.", "Se sul prato c'è gente, c'è quello di riserva. Prima arriva l'allarme, prima arriva la pattuglia."};
            break;
        }
        case Compito::paracadute: {
            const Luogo l = di_oggi(scegli(PRATI), -1, 4000);
            o.meta = o.meta_b = prato_lungo(te, geo(l) + V3{k.uniforme(-900, 900), k.uniforme(-900, 900), 0}).p, o.luogo = l.nome, q = alta(1500);
            o.testo = {frase("Il passeggero si lancia presso %s: la botola è sotto il suo sedile, la leva è quella delle bombe.", l.nome), "Fra i trecento e i settecento metri, sopravvento. La seta si apre da sé; se la botola non scatta, ripassare.", "Qualche bomba su una ferrovia lì attorno, prima, dà ai posti d'ascolto un'altra ragione per il rumore."};
            break;
        }
        case Compito::segnali: {
            const Luogo l = di_oggi(scegli(PRATI), -1, 4000);
            o.meta = o.meta_b = prato_lungo(te, geo(l) + V3{k.uniforme(-900, 900), k.uniforme(-900, 900), 0}).p, o.luogo = l.nome, q = alta(1500);
            break;                                   // il testo dopo: serve la rotta, per dire l'ora
        }
        case Compito::piccioni: {
            const Luogo l = di_oggi(scegli(PRATI), -1, 4000);
            o.meta = o.meta_b = prato_lungo(te, geo(l) + V3{k.uniforme(-900, 900), k.uniforme(-900, 900), 0}).p, o.luogo = l.nome, q = alta(1300);
            o.testo = {frase("Presso %s qualcuno aspetta piccioni e viveri.", l.nome), "Quando sente il motore accende una lanterna: tre lampi e una pausa. Le ceste sono tre, col loro paracadute:", "lasciarle da basso, che gli cadano entro trecento metri. Più lontano le trova qualcun altro."};
            break;
        }
        case Compito::bombardamento: {               // una cosa che in quei giorni sta davvero lì, dietro la loro linea: un deposito, un treno, carri, tende, cannoni
            Retrovia b;
            b.p = geo(di_la);
            const auto tutte = retro ? *retro : retrovie_del(te, o.giorno);
            const double dado = k.uniforme();        // prima che cosa, poi dove: di batterie ce n'è a decine, di treni pochi
            const Retro tocca = dado < 0.30 ? Retro::deposito : dado < 0.53 ? Retro::treno : dado < 0.71 ? Retro::parco : dado < 0.87 ? Retro::accampamento : Retro::batteria;
            double meglio = -1e18;
            for (const auto& r : tutte) {
                const double d = std::abs(o.linea.dal(r.p.x, r.p.y)), via = norma(r.p - qui);
                if (r.nostra == noi || r.finta || r.resto < 0.15 || (r.guasti && r.guasti >= r.quanti) || r.tipo == Retro::ospedale || d < 2500 || d > 16000 || via > (aereo_grande(o.aereo) ? 95000 : aereo_notturno(o.aereo) ? 75000 : 42000)) continue;
                if (const double p = (r.tipo == tocca ? 2.0 : 0.0) - (r.coperta ? 1.0 : 0.0) + k.uniforme() - (Z ? norma(r.p - geo(di_la)) / 7000 : via / 45000); p > meglio) meglio = p, b = r;
            }
            if (segnato && vuole->deposito)
                for (const auto& r : tutte) if (r.chi == vuole->deposito && r.tipo == Retro::deposito && r.resto > 0.15 && norma(r.p - qui) < (aereo_grande(o.aereo) ? 95000 : aereo_notturno(o.aereo) ? 75000 : 42000)) b = r, o.voluto = true, o.perche = vuole->depositi > 1 ? "Lo chiede il comando: di " + std::to_string(vuole->depositi) + " depositi segnati sulla carta, è quello che serve più cannoni." : "Lo chiede il comando: è il solo deposito che si conosca da queste parti.";
            const V3 a = b.tipo == Retro::treno || b.tipo == Retro::batteria ? V3{std::cos(b.prua), std::sin(b.prua), 0} : V3{-std::sin(b.prua), std::cos(b.prua), 0};
            const double s = (b.tipo == Retro::batteria ? 0.3 : 0.6) * b.raggio * (punto(a, b.p - qui) < 0 ? -1.0 : 1.0);
            o.meta = b.p - a * s, o.meta_b = b.p + a * s, q = alta(o.al_buio() ? 1100 : 1500);
            o.luogo = te.dove(b.p.x, b.p.y), sotto = b.tipo;
            const char* const che_[]{"una batteria", "un accampamento", "un deposito di munizioni", "un parco di carri", "un treno fermo"};
            const char* const come_[]{"Un pezzo in piazzola si mette fuori uso solo con una bomba dentro la piazzola: mirare al centro.", "Le tende stanno in fila: percorrerle per il lungo, e lasciar cadere le bombe a intervalli.",
                                      "Le cataste stanno su due file: una che salta può portarsi dietro le vicine. Non restarci sopra.", "I carri stanno a file serrate: percorrerle per il lungo.", "Seguire il binario: è lungo e stretto, e l'errore di lato conta più di quello in avanti."};
            o.testo = {frase(o.al_buio() ? "Stanotte bombe su %s, %s." : "Bombe su %s, %s.", che_[static_cast<std::size_t>(b.tipo)], o.luogo), come_[static_cast<std::size_t>(b.tipo)],
                       o.al_buio() ? "Ascoltano, prima di accendere i proiettori: gli ultimi chilometri col motore al minimo." : aereo_solitario(o.aereo) ? "Si mira a occhio, dalla mezzaluna alla radice dell'ala: sotto i seicento metri, veloci e in piano, e via." : "Mira l'osservatore, dal foro nel pavimento: tenere quota, velocità e ali in piano finché non ha finito."};
            break;
        }
        case Compito::sommergibile: {
            const Luogo l = scegli(AGGUATI);
            const double g = k.uniforme(0, 2 * PI);
            const V3 b = geo(l) + V3{k.uniforme(-1500, 1500), k.uniforme(-1500, 1500), 0}, d{std::cos(g), std::sin(g), 0};
            o.meta = b - d * 3000, o.meta_b = b + d * 3000, o.luogo = l.nome, q = alta(450);
            o.testo = {frase("Un sommergibile nemico è stato visto stamattina %s. A Pola confermano: non è dei nostri.", l.nome), "Cercarlo sulla rotta segnata, da quattrocento metri: a galla si vede da lontano, sotto resta un'ombra finché l'acqua è chiara.",
                       "Vi vedrà anche lui, e in un minuto e mezzo sparisce. Le bombe vanno davanti al gorgo, non sul gorgo: scoppiano a otto metri di fondo."};
            break;
        }
        case Compito::volantini: {
            const Luogo l = di_oggi(citta_di(!noi), lato);
            o.meta = o.meta_b = geo(l), o.luogo = l.nome, q = alta(noi ? 1400 : 1500);
            o.testo = {frase(!noi ? "Manifestini su %s, in italiano." : o.giorno >= giorno_di(1918, 5, 1) ? "Manifestini su %s: in tedesco e ungherese, ma anche in ceco, polacco, croato e romeno." : "Manifestini su %s, in tedesco e in ungherese.", l.nome), "Un foglio scende di un metro al secondo e va dove va il vento: lasciare i pacchi bassi, o molto sopravvento.", frase("Contano quelli che cadono %s.", noi ? "dove ci sono i soldati" : "sull'abitato")};
            break;
        }
    }
    if (const int quanti = static_cast<int>(carichi_di(o.aereo).size()); quanti == 0) o.carico = SENZA_BOMBE;
    else if (!sceglie_le_bombe(c, o.aereo)) o.carico = aereo_biposto(o.aereo) ? 0 : SENZA_BOMBE;
    else if (carico <= CARICO_DEL_COMANDO && aereo_biposto(o.aereo) && !servono_le_bombe(c) && m.molle(Terreno::prato) >= PRATO_MOLLE) o.carico = SENZA_BOMBE;      // dal prato inzuppato si parte senza le bombe che non servono al compito
    else o.carico = carico <= CARICO_DEL_COMANDO || carico >= quanti ? adatto_a(o.aereo, c, sotto) : carico;
    if (Z) for (const V3 p : {o.meta, (o.meta + o.meta_b) * 0.5, o.meta_b}) q = std::max(q, std::min(tetto, quota_vera(p.x, p.y) + (c == Compito::colonna || c == Compito::campo ? 700 : c == Compito::volantini || c == Compito::bombardamento ? 1100 : 1500)));      // sopra i monti si conta dal bosco, non dal mare
    if (Z) for (int i = 1; i < 40; ++i) if (const V3 p = qui + (o.meta - qui) * (i / 40.0); o.linea.dal(p.x, p.y) * lato > -3500) q = std::max(q, std::min(tetto, quota_vera(p.x, p.y) + 1000));      // e la linea lassù corre sull'orlo dell'altopiano: si passa alti, e poi si scende
    // la rotta: si passa la linea, poi il lavoro
    const V3 arrivo = o.meta;
    auto con = [](V3 p, double z) { return V3{p.x, p.y, z}; };
    if (c == Compito::scorta) {
        const V3 t = verso_la_linea(o.meta);
        V3 a = o.meta;
        for (int i = 0; i < 400 && o.linea.dal(a.x, a.y) * lato > -3200; ++i) a += t * 60;
        o.tappe.push_back({con(a, q), "appuntamento"}), o.lavoro = 0;
    } else if (c != Compito::caccia) {
        for (int i = 1; i < 400; ++i) {
            const V3 p = qui + (arrivo - qui) * (i / 400.0);
            if (o.linea.dal(p.x, p.y) * lato < 0) continue;
            if (norma(arrivo - p) > 2500) o.tappe.push_back({con(p, q), "la linea"}), o.lavoro = 1;
            break;
        }
    }
    switch (c) {
        case Compito::caccia: o.tappe.push_back({con(o.meta, q), "crociera, un capo"}), o.tappe.push_back({con(o.meta_b, q), "crociera, l'altro capo"}), o.lavoro = 0; break;
        case Compito::scorta: case Compito::fotografie: o.tappe.push_back({con(o.meta, q), "inizio della striscia"}), o.tappe.push_back({con(o.meta_b, q), "fine della striscia"}); break;
        case Compito::pallone: o.tappe.push_back({con(o.meta, q), "il pallone"}); break;
        case Compito::colonna: o.tappe.push_back({con(o.meta, q), "la strada"}); break;
        case Compito::campo: o.tappe.push_back({con((o.meta + o.meta_b) * 0.5, q), o.luogo}); break;
        case Compito::artiglieria: o.tappe.push_back({con(o.meta, q), "la batteria"}); break;
        case Compito::ponte: o.tappe.push_back({con((o.meta + o.meta_b) * 0.5, q), "la passerella"}); break;
        case Compito::agente: o.tappe.push_back({con(o.meta, q), "il prato"}), o.tappe.push_back({con(o.meta_b, q), "il prato di riserva"}); break;
        case Compito::paracadute: o.tappe.push_back({con(o.meta, q), "il lancio"}); break;
        case Compito::segnali: o.tappe.push_back({con(o.meta, q), "i teli"}); break;
        case Compito::piccioni: o.tappe.push_back({con(o.meta, q), "la lanterna"}); break;
        case Compito::sommergibile: o.tappe.push_back({con(o.meta, q), "la ricerca, un capo"}), o.tappe.push_back({con(o.meta_b, q), "la ricerca, l'altro capo"}); break;
        case Compito::volantini: o.tappe.push_back({con(o.meta, q), o.luogo}); break;
        case Compito::bombardamento: o.tappe.push_back({con((o.meta + o.meta_b) * 0.5, q), "il bersaglio"}); break;
    }
    if (c == Compito::segnali) {                     // stesi per mezz'ora, da poco prima che si arrivi
        const double viaggio = da_terra ? 0.20 + norma(o.meta - qui) / 36 / 3600 : (norma(o.meta - o.tappe[0].p) + 2500) / 38 / 3600;
        o.teli_da = std::floor((o.solare() + viaggio) * 12) / 12 - 1 / 12.0, o.teli_a = o.teli_da + 0.5;
        auto detta = [&](double h) { const int mi = static_cast<int>(std::lround((h + orologio) * 60)); char r[12]; std::snprintf(r, sizeof r, "%d.%02d", mi / 60 % 24, mi % 60); return std::string(r); };
        o.testo = {frase("Su un prato presso %s un informatore stende dei teli.", o.luogo), "Ci stanno dalle " + detta(o.teli_da) + " alle " + detta(o.teli_a) + ", poi li toglie. Fotografarli da sotto i duemila metri: li legge l'ufficio, a casa.", "Una raffica, dopo, gli dice che li abbiamo visti. Guardare e non girare a lungo: chi gira lo tradisce."};
    }
    k.uniforme(0, 14), o.numero = 20 + static_cast<int>(k.uniforme(0, 180)), o.data = data_scritta(o.giorno);
    return o;
}

}  // namespace kots
