#include "nucleo/bollettino.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

#include "nucleo/clima.hpp"

namespace kots::bollettino {
namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
std::string grande(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32); return s; }
std::string fila(const std::vector<std::string>& v, std::size_t al_piu) {      // «Nervesa, Fossalta e Zenson»; se sono tanti, «e altri sei paesi»
    std::string s;
    const std::size_t n = std::min(v.size(), v.size() > al_piu ? al_piu - 1 : al_piu);
    for (std::size_t i = 0; i < n; ++i) s += (i == 0 ? "" : i + 1 == n && n == v.size() ? " e " : ", ") + v[i];
    if (n < v.size()) s += " e altri " + in_lettere(static_cast<int>(v.size() - n)) + " paesi";
    return s;
}
// I settori, come li chiama un bollettino. L'ordine è quello di comandi::settore_di, dalla foce ai monti
const std::array<const char*, 5> DOVE{"sul Piave inferiore", "lungo il medio Piave", "sul Montello", "nel settore del Grappa", "sull'Altopiano d'Asiago"};
std::vector<int> vivi(const GiornoTerra& t, const GiornoTerra& ieri) {      // dove i cannoni si sono fatti sentire più del solito
    const double tutti = std::accumulate(t.settori.begin(), t.settori.end(), 0.0);
    const double prima = std::accumulate(ieri.settori.begin(), ieri.settori.end(), 0.0);
    std::vector<int> v;
    for (int i = 0; i < 5; ++i) if (tutti > 0 && t.settori[S(i)] > 0.17 * tutti && (prima <= 0 || t.settori[S(i)] / tutti > 1.15 * ieri.settori[S(i)] / prima)) v.push_back(i);
    std::sort(v.begin(), v.end(), [&](int a, int b) { return t.settori[S(a)] > t.settori[S(b)]; });
    if (v.size() > 2) v.resize(2);
    return v;
}
std::string dove(const std::vector<int>& v) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? " e " : "") + std::string(DOVE[S(v[i])]);
    return s;
}
std::string ordinale(int n) { return std::to_string(n) + "ª"; }
}  // namespace

std::string in_lettere(int n) {
    static const char* const U[]{"nessuno", "uno", "due", "tre", "quattro", "cinque", "sei", "sette", "otto", "nove", "dieci", "undici", "dodici", "tredici", "quattordici", "quindici", "sedici", "diciassette", "diciotto", "diciannove"};
    static const char* const D[]{"", "", "venti", "trenta", "quaranta", "cinquanta", "sessanta", "settanta", "ottanta", "novanta"};
    if (n < 0 || n > 99) return std::to_string(n);
    if (n < 20) return U[n];
    std::string d = D[n / 10];
    if (n % 10 == 0) return d;
    if (n % 10 == 1 || n % 10 == 8) d.pop_back();
    return d + (n % 10 == 3 ? "tré" : U[n % 10]);
}

std::string testata(int g, bool alleati) { return alleati ? "Comando Supremo, " + data_scritta(g) + "." : "Vienna, " + data_scritta(g) + ". Si comunica ufficialmente:"; }
std::string firma(bool alleati) { return alleati ? "Diaz" : "Il capo dello Stato Maggiore"; }

std::string scrivi(const Giornata& d, bool noi) {
    static const GiornoTerra VUOTO{};
    const GiornoTerra &t = d.terra ? *d.terra : VUOTO, &ieri = d.prima ? *d.prima : VUOTO;
    const int me = noi ? 0 : 1, lui = 1 - me;
    const std::size_t g = S(std::max(0, d.giorno));
    auto scegli = [&](std::initializer_list<const char*> v, std::size_t giro) { return std::string(*(v.begin() + (g * 7 + giro * 5 + g / 3) % v.size())); };
    std::string s;
    auto di = [&](const std::string& f) { if (!f.empty()) s += (s.empty() ? "" : " ") + f; };

    // --- la terra
    const double mio = t.km[me], suo = t.km[lui], mio_ieri = ieri.km[me], suo_ieri = ieri.km[lui];      // km² tenuti di là dal fiume, da me e da lui
    const bool battaglia = mio > 1 || suo > 1 || suo_ieri > 1 || mio_ieri > 1;
    const double colpi = t.colpi[0] + t.colpi[1];
    if (battaglia) {
        if (mio > 1 || mio_ieri > 1) {                 // siamo noi di là
            if (!t.paesi[me].empty()) di((noi ? (mio_ieri < 1 ? "Le nostre armate hanno passato il Piave. " : scegli({"L'avanzata prosegue. ", "Il nemico è in ritirata, incalzato dai nostri. ", "L'inseguimento continua. "}, 9)) + (t.paesi[me].size() == 1 ? "Liberato "  : "Liberati ") : mio_ieri < 1 ? "Le nostre truppe hanno forzato il Piave. " : "L'attacco guadagna terreno. ") + (noi ? "" : t.paesi[me].size() == 1 ? "Preso " : "Presi ") + fila(t.paesi[me], 5) + ".");
            else if (mio < mio_ieri - 1) {             // si torna indietro: e qui ognuno ha la sua scusa
                if (noi) di("Alcuni reparti avanzati sono stati ricondotti su posizioni più adatte.");
                else if (mio > 1 && !ieri.paesi[lui].empty() && g % 2) di("Sulla destra del Piave le nostre retroguardie tengono testa a forti attacchi.");
                else di(mio < 1 ? "La piena del fiume e il maltempo ci hanno indotti a sgombrare la riva destra. Il movimento era ordinato da giorni e si è compiuto senza che il nemico se ne accorgesse."
                                : "Per la piena del Piave alcuni tratti della riva destra sono stati sgombrati secondo gli ordini.");
            } else if (mio > mio_ieri + 1) di("Le posizioni di là dal fiume sono state allargate.");
            else di("Di là dal Piave tutti i contrattacchi sono stati respinti.");
        }
        if (suo > 1 || suo_ieri > 1) {                 // è lui di qua: i paesi perduti non si nominano
            if (suo < 1) di(noi ? "La riva destra del Piave è di nuovo tutta nostra." : "Il nemico ha ripassato il fiume.");
            else if (!t.paesi[me].empty() && mio < 1 && mio_ieri < 1) di((noi ? "Abbiamo ripreso " : "Le nostre truppe hanno ripreso ") + fila(t.paesi[me], 5) + ".");
            else if (suo > suo_ieri + 1) {
                if (noi) di(suo_ieri < 1 ? "Una grande battaglia è cominciata. L'avversario è riuscito a metter piede sulla riva destra del Piave in più punti: i nostri lo contengono."
                                         : "La lotta continua accanita. Qualche tratto è stato ceduto dopo aspra difesa.");
                else if (d.giorno >= giorno_di(1918, 10, 29)) di("Per affrettare la fine delle ostilità le nostre truppe sgombrano il territorio occupato. Il movimento si svolge secondo gli ordini.");
                else di(suo_ieri < 1 ? "Con forze superiori l'avversario ha passato il Piave. I nostri si battono con valore." : "Nella pianura il nemico ha potuto allargare le sue teste di ponte, a prezzo di forti perdite.");
            } else if (suo < suo_ieri - 1) di(noi ? "Il nemico, premuto da ogni parte, cede terreno verso il fiume." : "Contrattacchi riusciti hanno ristretto le teste di ponte nemiche.");
            else di(noi ? "Sulla destra del Piave il nemico non ha fatto un passo avanti." : "Gli attacchi nemici si sono infranti davanti alle nostre linee.");
        }
        if (t.presi[lui] > 0) di(t.presi[lui] == 1 ? "Un cannone è rimasto nelle nostre mani." : grande(in_lettere(t.presi[lui])) + " cannoni sono rimasti nelle nostre mani.");
    } else {
        const auto v = vivi(t, ieri);
        if (colpi < 5000) di(noi ? scegli({"Su tutta la fronte giornata calma.", "Rade azioni d'artiglieria, di poco conto.", "Nessun avvenimento di rilievo.", "Attività combattiva scarsa."}, 1)
                                 : scegli({"Alla fronte italiana nessuna azione di rilievo.", "Sul teatro di guerra italiano nulla di nuovo.", "Alla fronte italiana poca attività."}, 2));
        else if (colpi < 20000) di((noi ? scegli({"Moderata attività delle artiglierie", "Consuete azioni d'artiglieria", "Tiri di disturbo e di controbatteria"}, 3) : scegli({"Attività d'artiglieria", "Alla fronte italiana il solito fuoco d'artiglieria", "I cannoni hanno sparato a intervalli"}, 4)) + (v.empty() ? "." : ", soprattutto " + dove(v) + "."));
        else di((noi ? scegli({"Lotta d'artiglieria intensa", "Vivaci concentramenti di fuoco"}, 5) : scegli({"Il fuoco d'artiglieria è salito a grande violenza", "Lotta d'artiglieria molto viva"}, 6)) + (v.empty() ? " su tutta la fronte." : " " + dove(v) + "."));
    }
    const int zitti = static_cast<int>(t.pezzi[lui] + 0.5);
    if (zitti >= (battaglia ? 12 : colpi < 20000 ? 4 : 6)) di((noi ? "Le nostre batterie hanno fatto tacere " : "Le nostre batterie hanno messo fuori combattimento ") + in_lettere(zitti) + " pezzi nemici.");
    if (t.depositi[lui]) di(t.depositi[lui] == 1 ? "Un deposito di munizioni nemico è saltato in aria." : grande(in_lettere(t.depositi[lui])) + " depositi di munizioni nemici sono saltati in aria.");
    if (t.ponti[lui]) di(t.ponti[lui] == 1 ? "Spezzata una passerella sul Piave." : "Spezzate " + in_lettere(t.ponti[lui]) + " passerelle sul Piave.");

    // --- l'aria, sempre per ultima
    if (d.voli == 0) return di(noi ? "Il maltempo ha impedito ogni attività aerea." : "Per il maltempo non si è volato."), s;
    const int tutti = d.chiesti[me] + d.da_terra[me];
    std::string nomi;
    int detti = 0;
    if (!noi) for (const auto& n : d.nomi) {
        const int k = n.a - n.da + 1;
        detti += k;
        nomi += (nomi.empty() ? "" : " ") + grande(n.chi) + (k == 1 ? " ha ottenuto la sua " + ordinale(n.a) + " vittoria." : " ha ottenuto " + std::string(k == 2 ? "la " : "dalla ") + ordinale(n.da) + (k == 2 ? " e la " : " alla ") + ordinale(n.a) + " vittoria.");
    }
    if (tutti == 1) di(noi ? (d.da_terra[me] ? "Un velivolo nemico è stato abbattuto dal tiro delle batterie." : "Un velivolo nemico è stato abbattuto.") : detti ? "" : d.da_terra[me] ? "Il fuoco da terra ha abbattuto un velivolo nemico." : "Un velivolo nemico è stato abbattuto in combattimento.");
    else if (tutti > 1) {
        std::string f = grande(in_lettere(tutti)) + (noi ? " velivoli nemici sono stati abbattuti" + std::string(d.chiesti[me] ? " da aviatori nostri e alleati" : " dal tiro delle batterie") : " velivoli nemici sono stati abbattuti" + std::string(d.chiesti[me] ? "" : " dal fuoco da terra"));
        if (d.chiesti[me] && d.da_terra[me]) f += ", " + (d.da_terra[me] == 1 ? std::string("uno") : in_lettere(d.da_terra[me])) + " dalle batterie";
        di(f + ".");
    }
    if (!nomi.empty()) di(nomi);
    while (!s.empty() && s.back() == ' ') s.pop_back();
    if (d.palloni[me]) di(d.palloni[me] == 1 ? "Un pallone frenato è caduto in fiamme." : grande(in_lettere(d.palloni[me])) + " palloni frenati sono caduti in fiamme.");
    if (d.bombe[me] > 1500) di(noi ? scegli({"Campi e strade nelle retrovie nemiche sono stati bombardati con efficacia.", "I nostri velivoli da bombardamento hanno colpito gli impianti nemici."}, 7)
                                   : scegli({"Nostre squadriglie hanno bombardato con buon effetto campi e stazioni.", "Lanciate bombe su impianti militari dietro la fronte italiana."}, 8));
    if (d.perduti[me] == 0 && d.scontri > 0) di(noi ? "Tutti i nostri apparecchi sono rientrati." : "I nostri velivoli sono tornati tutti.");
    return s;
}

}  // namespace kots::bollettino
