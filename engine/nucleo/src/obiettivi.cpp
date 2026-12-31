#include "nucleo/obiettivi.hpp"

#include "nucleo/scuola.hpp"
#include "nucleo/classifica.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <locale>
#include <set>
#include <sstream>

#include "nucleo/clima.hpp"
#include "nucleo/scrittura.hpp"

namespace kots {

namespace { std::size_t S(int i) { return static_cast<std::size_t>(i); } }

const std::vector<const char*>& Obiettivi::gruppi() {
    static const std::vector<const char*> G{"Il mestiere", "La caccia", "I lavori", "Gli aerei", "La pellaccia", "La pattuglia", "La carriera"};
    return G;
}

const std::vector<Obiettivo>& Obiettivi::tutti() {
    using I = Icona;
    static const std::vector<Obiettivo> T{
        // --- il mestiere
        {"primo_volo", "Battesimo", "Portate a termine un volo di guerra, comunque sia andata.", 0, "voli", 1, I::rosa, 0},
        {"voli_10", "Ci si abitua", "Dieci voli di guerra.", 0, "voli", 10, I::elica_ferma, 0, 10},
        {"voli_50", "Pilota fatto", "Cinquanta voli di guerra. Molti, su questo fronte, non ci arrivarono.", 0, "voli", 50, I::elica_ferma, 1, 50},
        {"voli_150", "Una vita in aria", "Centocinquanta voli di guerra.", 0, "voli", 150, I::elica_ferma, 2, 150},
        {"ore_10", "Dieci ore sul libretto", "Dieci ore di volo di guerra.", 0, "minuti", 600, I::tempo, 0, 10},
        {"ore_50", "Cinquanta ore sul libretto", "Cinquanta ore di volo di guerra.", 0, "minuti", 3000, I::tempo, 2, 50},
        {"km_1000", "Mille chilometri", "Mille chilometri, tutti sopra lo stesso fiume.", 0, "km", 1000, I::strada, 0, 1000},
        {"km_5000", "Da qui a Pechino", "Cinquemila chilometri, e il Piave è sempre lì sotto.", 0, "km", 5000, I::strada, 1, 5000},
        {"lezione_1", "Alla lavagna", "Passate una lezione della scuola di volo.", 0, "lezioni", 1, I::lavagna, 0},
        {"lezioni_10", "Tutto il quaderno", "Passate tutte e dieci le lezioni, brevetto compreso.", 0, "lezioni", 10, I::lavagna, 1, 10},
        {"brevetto", "L'aquila sul petto", "Prendete il brevetto di pilota.", 0, "brevetto", 1, I::aquila, 1},
        {"trenta", "Trenta, e il maestro tace", "Prendete trenta in tutte le lezioni.", 0, "trenta", 10, I::aquila, 2, 30},
        {"quota_4000", "Aria sottile", "Salite a 4000 metri.", 0, "quota", 4000, I::quota, 0, 4000},
        {"quota_5500", "Dove gela l'olio", "Salite a 5500 metri, senza ossigeno.", 0, "quota", 5500, I::quota, 2, 5500},
        {"svelto", "Duecentocinquanta all'ora", "Toccate i 250 km/h: in picchiata, e con le ali ancora al loro posto.", 0, "veloce", 250, I::sole, 1},
        {"peso_6", "Sei volte il proprio peso", "Tirate 6 g, e portate a casa l'aereo.", 0, "carico_casa", 6, I::peso, 1},
        {"notte_1", "Prima notte", "Volate di notte e tornate.", 0, "notte", 1, I::luna, 0},
        {"notte_15", "Gufo", "Quindici voli di notte.", 0, "notte", 15, I::luna, 2},
        {"pioggia", "Con quel tempo lì", "Volate sotto la pioggia e tornate.", 0, "pioggia", 1, I::pioggia, 0},
        {"neve", "Bianco su bianco", "Decollate o volate con la neve sul terreno.", 0, "neve", 1, I::neve, 0},
        {"serie_5", "Cinque di fila", "Cinque ordini eseguiti di fila, tornando sempre a casa.", 0, "serie", 5, I::strada, 1, 5},
        // --- la caccia
        {"vittoria_1", "La prima", "Abbattete un aereo.", 1, "vinte", 1, I::croce, 0, 1},
        {"vittoria_5", "Cinque", "Cinque aerei. I giornali cominciano a scrivere il vostro nome.", 1, "vinte", 5, I::croce, 1, 5},
        {"vittoria_15", "Quindici", "Quindici aerei.", 1, "vinte", 15, I::croce, 1, 15},
        {"vittoria_34", "Trentaquattro", "Trentaquattro aerei: tanti quanti Francesco Baracca.", 1, "vinte", 34, I::croce, 2, 34},
        {"doppietta", "Coppia", "Due aerei nello stesso volo.", 1, "vinte_volo", 2, I::coppia, 1},
        {"tripletta", "Terno", "Tre aerei nello stesso volo.", 1, "vinte_volo", 3, I::terno, 2},
        {"parco", "Cartucce contate", "Abbattete un aereo con non più di 60 colpi.", 1, "parco", 1, I::proiettile, 1},
        {"mira", "Occhio fermo", "Un volo con almeno 80 colpi sparati e uno su cinque a segno.", 1, "mira", 1, I::mirino, 2},
        {"pallone_1", "Il drago", "Incendiate un pallone.", 1, "palloni", 1, I::pallone, 0},
        {"pallone_5", "Cacciatore di draghi", "Cinque palloni.", 1, "palloni", 5, I::pallone, 2, 5},
        {"razzo_1", "Coda di fuoco", "Incendiate un pallone con un razzo Le Prieur.", 1, "da_razzo", 1, I::razzo, 1},
        {"vampa", "Rustignè, cinque dicembre", "Attraversate la fiammata di un pallone e tornate a casa.", 1, "vampa", 1, I::vampa, 2},
        {"moschetto", "Finite le cartucce", "Un nemico colpito col moschetto dell'osservatore.", 1, "moschetto", 1, I::moschetto, 1},
        {"asso", "Un nome da libro", "Abbattete qualcuno che di vittorie ne aveva cinque o più.", 1, "assi", 1, I::asso, 2},
        {"duello_1", "Ricostruzione storica", "Vincete uno scontro del libro dei duelli.", 1, "duelli", 1, I::spade, 0},
        {"duello_10", "La storia rifatta", "Vincete dieci scontri del libro dei duelli.", 1, "duelli", 10, I::spade, 2, 10},
        {"ancillotto", "Perficitur igne", "Incendiate tutti e tre i palloni di Ancillotto: Fossalta, San Polo, Rustignè.", 1, "ancillotto", 3, I::pallone, 3},
        {"missione_1", "Agli ordini", "Portate a termine una missione scritta.", 1, "missioni", 1, I::foglio, 0},
        {"missione_gioco", "Tutte quante", "Riuscite in tutte le missioni che vengono col gioco.", 1, "missioni_gioco", 14, I::foglio, 2},
        {"solstizio", "Solstizio", "Portate fino in fondo la campagna scritta del giugno 1918.", 1, "riuscita_solstizio_3_chi_torna_indietro", 1, I::ponte, 2},
        {"missione_vostra", "Ordine del giorno, firmato voi", "Scrivete una missione, salvatela e portatela a termine.", 1, "missioni_vostre", 1, I::pennello, 1},
        // --- i lavori
        {"c_caccia", "Vietato passare", "Tre pattuglie di caccia riuscite.", 2, "ok0", 3, I::mirino, 0},
        {"c_scorta", "Angelo custode", "Tre biposto scortati fino alla fine.", 2, "ok1", 3, I::occhio, 0},
        {"c_colonna", "Strada interrotta", "Colpite una colonna in marcia.", 2, "ok3", 1, I::bomba, 0},
        {"c_campo", "Buongiorno", "Un'incursione riuscita su un campo nemico.", 2, "ok4", 1, I::campo, 0},
        {"c_foto", "Mettetevi in posa", "Una striscia fotografata per intero.", 2, "ok5", 1, I::macchina, 0},
        {"lastre_100", "Archivio", "Cento lastre esposte.", 2, "lastre", 100, I::macchina, 2, 100},
        {"c_tiro", "Più a destra, cinquanta", "Dirigete il tiro di una batteria fino al bersaglio.", 2, "ok6", 1, I::cannone, 0},
        {"c_ponte", "Il Piave mormorava", "Colpite un ponte.", 2, "ok7", 1, I::ponte, 1},
        {"c_agente", "Passeggero senza nome", "Lasciate un informatore di là dal fiume e tornate.", 2, "ok8", 1, I::spia, 1},
        {"c_seta", "Nel buio, dal pavimento", "Un informatore sceso col paracadute dove doveva.", 2, "ok9", 1, I::paracadute, 1},
        {"c_teli", "Lenzuola stese", "Leggete i segnali di chi sta di là.", 2, "ok10", 1, I::segnali, 0},
        {"c_piccioni", "Posta viaggiatrice", "Consegnate le ceste coi piccioni.", 2, "ok11", 1, I::piccione, 0},
        {"c_fogli", "Volantini", "Un lancio di manifestini sul posto giusto.", 2, "ok12", 1, I::foglio, 0},
        {"c_bombe", "Carico consegnato", "Un bombardamento riuscito.", 2, "ok13", 1, I::bomba, 0},
        {"c_sommergibile", "Davanti al gorgo", "Una caccia a un sommergibile portata a termine: le bombe vanno dove sarà, non dove è sparito.", 2, "ok14", 1, I::sommergibile, 1},
        {"foucault", "Come il Foucault", "Un sommergibile costretto a galla o mandato a fondo. La prima volta, al mondo, furono due Lohner: 15 settembre 1916, davanti a Cattaro.", 2, "affondati", 1, I::sommergibile, 2},
        {"bombe_5000", "Cinque tonnellate", "Cinquemila chili di bombe sganciate.", 2, "bombe", 5000, I::treno, 2},
        {"tutti_i_lavori", "Tuttofare", "Portate a termine almeno una volta dieci lavori diversi.", 2, "lavori", 10, I::secchio, 2},
        {"fusto_1", "Vietato fumare", "Fate scoppiare un fusto di benzina nemico.", 2, "fusti", 1, I::fusto, 0},
        {"fusti_40", "Pompa chiusa", "Quaranta fusti di benzina nemici in fumo.", 2, "fusti", 40, I::fusto, 1, 40},
        {"fusti_volo", "Uno tira l'altro", "Otto fusti nello stesso volo: il fuoco ha fatto il resto.", 2, "fusti_volo", 8, I::fusto, 2, 8},
        {"catasta", "Si è sentito fino a Treviso", "Fate saltare una catasta di munizioni nemica.", 2, "cataste", 1, I::catasta, 1},
        {"caldaia", "A tutto vapore", "Bucate la caldaia di una locomotiva con una perforante.", 2, "caldaie", 1, I::vapore, 1},
        {"g_batteria", "Una voce di meno", "Colpite con le vostre armi una batteria o un deposito nemico: il fronte se ne accorge.", 2, "pezzi_terra", 1, I::cannone, 1},
        {"g_carri", "Stanotte non si mangia", "Fermate dieci carri o autocarri nemici per strada.", 2, "carri", 10, I::ruota, 1, 10},
        {"g_treno", "In ritardo", "Colpite un treno nemico.", 2, "treni", 1, I::treno, 1},
        {"g_occhi", "Gli occhi dei cannoni", "Riportate sulle lastre venti fra batterie e depositi nemici.", 2, "lette", 20, I::occhio, 2, 20},
        {"g_ordine", "Il cerchio rosso", "Compite cinque missioni su un bersaglio segnato dal comando.", 2, "voluti", 5, I::carta, 1, 5},
        {"g_vostre", "Erano le vostre lastre", "In carriera: qualcun altro distrugge quello che avevate fotografato voi.", 2, "vostre", 1, I::carta, 2},
        {"g_dieci", "Fra i primi dieci", "In carriera: entrate fra i primi dieci di tutto il fronte, amici e nemici.", 2, "dieci", 1, I::elenco, 1},
        {"g_primo", "Davanti nessuno", "In carriera: siete soli in testa alla classifica di tutto il fronte.", 2, "primo", 1, I::asso, 2},
        {"g_nome", "Si comunica ufficialmente", "In carriera: il bollettino racconta una vostra vittoria. Vienna fa il nome; il Comando Supremo no, e bisogna essere stati i soli.", 2, "bollettino", 1, I::foglio, 2},
        {"g_linea", "Fino a ieri era loro", "Atterrate sulla terra che i vostri hanno preso di là dal Piave, o di qua.", 2, "terra_presa", 1, I::bandiera, 2},
        // --- gli aerei
        {"a0", "Il ballerino", "Tornate a casa con l'Hanriot HD.1.", 3, "casa0", 1, I::aereo, 0, 0},
        {"a1", "Lo squalo di betulla", "Tornate a casa con l'Albatros D.III.", 3, "casa1", 1, I::aereo, 0, 1},
        {"a2", "Il mulo", "Tornate a casa col S.A.M.L. S.2.", 3, "casa2", 1, I::aereo, 0, 2},
        {"a3", "Occhi dell'Impero", "Tornate a casa col Brandenburg C.I.", 3, "casa3", 1, I::aereo, 0, 3},
        {"a4", "Tre motori e quattro uomini", "Tornate a casa col Caproni.", 3, "casa4", 1, I::aereo, 1, 4},
        {"a5", "Vestito da notte", "Tornate a casa col Brandenburg notturno.", 3, "casa5", 1, I::aereo, 1, 5},
        {"a6", "Il viennese", "Tornate a casa con l'Aviatik D.I.", 3, "casa6", 1, I::aereo, 0, 6},
        {"a7", "Fatto a Budapest", "Tornate a casa con l'UFAG C.I.", 3, "casa7", 1, I::aereo, 0, 7},
        {"a8", "Un ferro da stiro col cuore", "Tornate a casa con lo SPAD VII.", 3, "casa8", 1, I::aereo, 0, 8},
        {"a9", "La fenice", "Tornate a casa col Phönix D.I.", 3, "casa9", 1, I::aereo, 0, 9},
        {"a10", "La gobba", "Tornate a casa col Sopwith Camel, che non perdona chi si distrae.", 3, "casa10", 1, I::aereo, 1, 10},
        {"a11", "Il cuore in coda", "Tornate a casa col Phönix C.I.", 3, "casa11", 1, I::aereo, 0, 11},
        {"a12", "Contro mano", "Tornate a casa con lo SPAD XIII: l'elica gira al contrario, e il riduttore non perdona.", 3, "casa12", 1, I::aereo, 1, 12},
        {"a13", "Due manopole di legno", "Tornate a casa col Phönix D.II, e con tutte e due le estremità dell'ala.", 3, "casa13", 1, I::aereo, 1, 13},
        {"a14", "Il bebè", "Tornate a casa col Nieuport 11, che nel 1917 era già un pezzo da museo.", 3, "casa14", 1, I::aereo, 1, 14},
        {"a15", "Senza scorta", "Tornate a casa col Pomilio PE, che andava di là da solo perché era più svelto di chi lo inseguiva.", 3, "casa15", 1, I::aereo, 0, 15},
        {"a16", "Harry Tate", "Tornate a casa con l'R.E.8, che gli inglesi chiamavano come un comico di varietà, per la rima.", 3, "casa16", 1, I::aereo, 0, 16},
        {"a17", "Il leone di San Marco", "Tornate a casa con lo SVA 5: chi lo inseguiva lo vedeva rimpicciolire.", 3, "casa17", 1, I::aereo, 1, 17},
        {"a18", "Pressione alta", "Tornate a casa con l'Albatros D.V, e con tutte e due le ali basse.", 3, "casa18", 1, I::aereo, 1, 18},
        {"a19", "L'artiglio", "Tornate a casa col DFW C.V. Se il prato è corto, tirate la leva che gratta.", 3, "casa19", 1, I::aereo, 0, 19},
        {"a20", "Con le ali ancora attaccate", "Tornate a casa col SIA 7B. Più di un equipaggio le vide andar via tutte insieme.", 3, "casa20", 1, I::aereo, 1, 20},
        {"a21", "Siamo perduti", "Tornate a casa con l'SP.3: si racconta che la sigla la leggessero così, perché alle spalle non si vedeva niente.", 3, "casa21", 1, I::aereo, 1, 21},
        {"a22", "L'asso di bastoni", "Tornate a casa col Nieuport 27.", 3, "casa22", 1, I::aereo, 0, 22},
        {"a23", "Cinque in cinque minuti", "Tornate a casa col Bristol F.2b. Il 30 luglio 1918 Simon e Smith tornarono dopo averne affrontati sedici.", 3, "casa23", 1, I::aereo, 1, 23},
        {"a24", "La notte di Padova", "Tornate a casa con l'AEG G.IV, il bombardiere tedesco dell'inverno del 1918.", 3, "casa24", 1, I::aereo, 1, 24},
        {"a25", "Trentasette sulla carta", "Tornate a casa col Gotha G.IV. Il primo agosto 1918 ne figuravano trentasette, e pochissimi potevano volare.", 3, "casa25", 1, I::aereo, 1, 25},
        {"a26", "La lampada rossa", "Tornate a casa col Voisin. Da terra, di notte, del suo silenziatore rovente si vedeva una lampada rossa che vagava nel cielo.", 3, "casa26", 1, I::aereo, 1, 26},
        {"a27", "Il nido sull'acqua", "Tornate a casa col Macchi M.5, il caccia a scafo delle squadriglie di Venezia: si parte dalla laguna e ci si torna.", 3, "casa27", 1, I::aereo, 0, 27},
        {"a28", "L'aquila di Trieste", "Tornate a casa col Brandenburg W.18, il caccia a scafo che Banfield volava a guardia del golfo.", 3, "casa28", 1, I::aereo, 0, 28},
        {"a29", "Fianco a fianco", "Tornate a casa col Lohner, i due uomini seduti uno accanto all'altro. Due marinai, col loro, a casa non tornarono: atterrarono a Fano, dagli italiani.", 3, "casa29", 1, I::aereo, 1, 29},
        {"tutti_gli_aerei", "Collaudatore", "Tornate a casa con tutti gli aerei del gioco.", 3, "aerei", AEREI_IN_VOLO, I::tenda, 2},
        // --- la pellaccia
        {"senza_motore", "Aliante", "Posatevi interi dopo almeno trenta secondi a motore spento.", 4, "planate", 1, I::elica_ferma, 1},
        {"senza_ruote", "Di pancia", "Atterrate senza una ruota, o senza carrello, e uscitene con le vostre gambe.", 4, "ruote", 1, I::ruota, 1},
        {"colabrodo", "Colabrodo", "Tornate a casa con almeno quaranta colpi nell'aereo.", 4, "buchi", 40, I::toppe, 1},
        {"pezzi", "Ne avete lasciato un po' in giro", "Tornate a casa dopo aver perso almeno tre pezzi.", 4, "pezzi", 3, I::toppe, 2},
        {"fuoco", "Spento", "L'aereo ha preso fuoco, e siete tornati a raccontarlo.", 4, "fuoco", 1, I::secchio, 2},
        {"ferito", "Un graffio", "Tornate al campo feriti.", 4, "ferito", 1, I::cerotto, 0},
        {"seta", "La seta", "Salvatevi col paracadute.", 4, "seta", 1, I::seta, 1},
        {"a_piedi", "A piedi", "Perdete l'aereo e tornate lo stesso.", 4, "a_piedi", 1, I::valigia, 0},
        {"disarmato", "Neanche un colpo", "Eseguite un ordine senza sparare e senza farvi colpire, con la caccia nemica in giro.", 4, "pulito", 1, I::rosa, 1},
        // --- la pattuglia
        {"al_posto", "Ala contro ala", "Cinque voli da gregario restando al vostro posto.", 5, "al_posto", 5, I::cuneo, 0},
        {"vedetta", "Occhi buoni", "Avvistate i nemici prima del capo e fatevi capire, tre volte.", 5, "avvisi", 3, I::occhio, 1},
        {"capo_1", "Guardano voi", "Guidate una pattuglia.", 5, "da_capo", 1, I::capo, 0},
        {"capo_tutti", "Tutti a casa", "Dieci voli da capo senza perdere nessuno.", 5, "capo_tutti", 10, I::capo, 2},
        {"segnali", "Parlare con le ali", "Trenta segnali capiti dai vostri.", 5, "segnali", 30, I::segnali, 1},
        {"in_sei", "In sei", "Tornate da un volo guidato con cinque compagni.", 5, "in_sei", 1, I::cuneo, 2},
        // --- la carriera
        {"carriera", "Ci si presenta", "Cominciate una carriera.", 6, "carriere", 1, I::foglio, 0},
        {"grado", "Fili nuovi sulla manica", "Ottenete una promozione.", 6, "promozioni", 1, I::spalline, 0},
        {"ufficiale_alto", "Capitano", "Arrivate a capitano, a Captain o a Hauptmann.", 6, "capitano", 1, I::spalline, 2},
        {"medaglia_1", "Sul petto", "Ricevete una medaglia.", 6, "medaglie", 1, I::medaglia, 0},
        {"medaglia_4", "Quattro nastri", "Quattro medaglie nella stessa carriera.", 6, "medaglie", 4, I::medaglia, 2},
        {"comando", "Il reparto è vostro", "Prendete il comando di un reparto.", 6, "comando", 1, I::comando, 2},
        {"trasferito", "Valigie", "Cambiate reparto.", 6, "trasferito", 1, I::valigia, 0},
        {"licenza", "Un treno verso casa", "Andate in licenza.", 6, "licenza", 1, I::licenza, 0},
        {"toppe_50", "Più toppe che tela", "Tenetevi la stessa macchina finché non ha cinquanta toppe.", 6, "toppe_mie", 50, I::toppe, 1, 50},
        {"cento_ore", "Vecchia amica", "Cento ore della stessa macchina, e la volate ancora voi.", 6, "vita_mia", 6000, I::elica_ferma, 2, 100},
        {"consegna", "A modo vostro", "Date al reparto che comandate una consegna vostra.", 6, "consegna", 1, I::comando, 1},
        {"pittura", "Il vostro segno", "Fatevi dipingere un segno sull'aereo.", 6, "pittura", 1, I::pennello, 1},
        {"tutte_le_bandiere", "Tre bandiere", "Cominciate una carriera con ognuna delle tre parti.", 6, "bandiere", 3, I::bandiera, 1},
        {"pace", "Quattro novembre", "Arrivate vivi alla fine della guerra.", 6, "pace", 1, I::pace, 2},
        {"elenco", "Nell'elenco", "Cinque vittorie che reggono anche alla commissione del 1919.", 6, "elenco", 1, I::elenco, 2},
    };
    return T;
}

bool Obiettivi::massimo(const std::string& k) {
    static const std::set<std::string> M{"lezioni", "brevetto", "trenta", "missioni_gioco", "toppe_mie", "vita_mia", "consegna", "ancillotto", "dieci", "primo", "bollettino", "quota", "veloce", "carico_casa", "serie", "vinte_volo", "fusti_volo", "buchi", "pezzi", "medaglie", "promozioni", "capitano", "comando", "trasferito", "licenza", "pittura", "pace", "elenco", "aerei", "lavori", "bandiere"};
    return M.contains(k);
}
void Obiettivi::metti(std::map<std::string, double>& m, const std::string& k, double v) const {
    double& x = m[k];
    x = massimo(k) ? std::max(x, v) : x + v;
}
double Obiettivi::conto(const std::string& k) const {
    const auto a = libro_.find(k), b = volo_.find(k);
    const double x = a == libro_.end() ? 0 : a->second, y = b == volo_.end() ? 0 : b->second;
    return massimo(k) ? std::max(x, y) : x + y;
}

Obiettivi Obiettivi::leggi(const std::string& percorso) {
    Obiettivi o;
    o.percorso_ = percorso;
    std::ifstream in(percorso);
    std::string riga;
    while (std::getline(in, riga)) {
        std::istringstream i(riga);
        i.imbue(std::locale::classic());
        std::string che, k;
        double v = 0;
        if (!(i >> che >> k)) continue;
        if (che == "CONTA" && i >> v && std::isfinite(v)) o.metti(o.libro_, k, v);
        else if (che == "PRESO") {
            std::string data;
            i >> data;
            if (std::any_of(tutti().begin(), tutti().end(), [&](const Obiettivo& q) { return k == q.chiave; })) o.presi_.emplace(k, data);
        }
    }
    return o;
}
void Obiettivi::scrivi(const std::string& k, double v) {
    if (massimo(k) && libro_[k] >= v) return;
    if (v == 0) return;
    metti(libro_, k, v);
    if (percorso_.empty()) return;
    std::ofstream f = in_coda(percorso_);
    f << "CONTA " << k << ' ' << v << '\n';
}
std::string Obiettivi::quando(int i) const {
    const auto k = presi_.find(tutti()[S(i)].chiave);
    return k == presi_.end() ? "" : k->second;
}
void Obiettivi::guarda() {
    for (int i = 0; i < static_cast<int>(tutti().size()); ++i) {
        const Obiettivo& o = tutti()[S(i)];
        if (presi_.contains(o.chiave) || conto(o.conta) < o.quanto) continue;
        char d[32] = "";
        const std::time_t ora = std::time(nullptr);
        std::strftime(d, sizeof d, "%d.%m.%Y", std::localtime(&ora));
        presi_[o.chiave] = d, nuovi.push_back(i);
        if (!percorso_.empty()) in_coda(percorso_) << "PRESO " << o.chiave << ' ' << d << '\n';
    }
}

// ---------------------------------------------------------------- in volo

void Obiettivi::comincia() { volo_.clear(), guarda_ = planato_ = alto_ = fuoco_era_ = 0, a_terra_da_ = -1, staccato_ = sceso_ = false, vinte_era_ = sparati_era_ = 0, botti_ = eventi_ = 0, provato_ = false; }

void Obiettivi::segui(const Sortita& s, const Scena& z) {
    if (s.ordine.duello || z.t < guarda_) return;
    const double dt = std::clamp(z.t - guarda_ + 0.5, 0.0, 2.0);
    guarda_ = z.t + 0.5;
    const auto& v = z.corpi[0];
    if (const Lancio* l = s.il_nostro_salto(z); l && l->a_terra() && l->intero()) volo_["seta"] = 1, guarda();
    const bool vivo = z.pilota_di(v.numero).vivo && !v.rottame;
    if (!vivo) return;
    if (!v.a_terra) {
        const double su = v.pos.z - z.terra(v.pos.x, v.pos.y);
        staccato_ |= su > 40, alto_ = std::max(alto_, su);
        planato_ = v.spento(z.t > 5) ? planato_ + dt : 0;
        a_terra_da_ = -1;
        metti(volo_, "quota", v.pos.z), metti(volo_, "veloce", v.velocita * 3.6);
    } else if (staccato_) {
        if (a_terra_da_ < 0) a_terra_da_ = z.t;
        if (!sceso_ && z.t - a_terra_da_ > 4 && v.velocita < 3) {      // fermi, e vivi
            sceso_ = true;
            if (const bool noi = e_italiana(v.scheda().nazione); z.linea.nostra(v.pos.x, v.pos.y) == noi && Teatro::piave().nostra(v.pos.x, v.pos.y) != noi) metti(volo_, "terra_presa", 1);
            if (planato_ > 30) metti(volo_, "planate", 1);
            for (const auto& p : v.parti) if (p.tipo == Tipo::ruota && !p.attiva) { metti(volo_, "ruote", 1); break; }
        }
    }
    fuoco_era_ = std::max(fuoco_era_, v.fuoco_massimo());
    if (s.vittorie > vinte_era_) {                                      // i colpi si contano da una vittoria all'altra
        const int n = v.sparati;
        if (n > 0 && n - sparati_era_ <= 60) metti(volo_, "parco", 1);
        metti(volo_, "vinte", s.vittorie - vinte_era_), metti(volo_, "vinte_volo", s.vittorie), vinte_era_ = s.vittorie, sparati_era_ = n;
    }
    // quello che salta dall'altra parte, se si è lì attorno e si è fatto qualcosa perché succedesse
    const bool io = e_italiana(v.scheda().nazione), provato = provato_ |= v.sparati > 0 || std::any_of(z.cadute.begin(), z.cadute.end(), [&](const Scena::Caduta& c) { return c.chi == v.numero; });
    auto suo = [&](V3 p) {
        for (const auto& b : z.basi) if (std::hypot(p.x - b.campo->x, p.y - b.campo->y) < 700) return b.campo->nostro != io;
        for (const auto& r : z.retrovie) if (std::hypot(p.x - r.p.x, p.y - r.p.y) < r.raggio + 120) return r.nostra != io;
        return true;                                                    // un autocarro per strada: ci si vola contro solo se è dell'altro
    };
    for (; botti_ < z.botti.size(); ++botti_) {
        const Botto& b = z.botti[botti_];
        if (b.vampa || !provato || (b.benzina < 1 && b.kg < 50) || norma(b.p - v.pos) > 2500 || !suo(b.p)) continue;
        if (b.benzina > 0) metti(volo_, "fusti", 1), volo_["fusti_volo"] = volo_["fusti_volo"] + 1;
        else metti(volo_, "cataste", 1);
    }
    for (; eventi_ < z.cronaca.eventi.size(); ++eventi_)
        if (const auto& e = z.cronaca.eventi[eventi_]; e.soggetto == 5001 && provato && e.testo.starts_with("bucata la caldaia")) metti(volo_, "caldaie", 1);
    if (v.vampate > 0) volo_["vampa_"] = 1;
    double presi = 0, accesi = 0;
    for (const auto& b : z.palloni) accesi += b.da_razzo && b.da_chi == v.numero;
    for (const auto& c : z.centri) {
        if (!c.moschetto || c.tiratore != v.numero) continue;
        for (const auto& q : z.corpi) if (q.numero == c.colpito && e_italiana(q.scheda().nazione) != io) { ++presi; break; }
    }
    if (accesi > 0) volo_["da_razzo"] = accesi;
    if (const auto giu = std::count_if(z.sommergibili.begin(), z.sommergibili.end(), [&](const Sommergibile& q) { return q.chi == v.numero && (q.finito() || q.fa == Sommergibile::Fa::risale); }); giu > 0) volo_["affondati"] = static_cast<double>(giu);
    if (presi > 0) volo_["moschetto"] = presi;
    if (s.pericolo(z)) volo_["nemici_"] = 1;
    volo_["avvisi"] = s.condotta().avvisi, volo_["segnali"] = s.condotta().visti;
    if (z.meteo.pioggia > 0.15 && staccato_) volo_["pioggia_"] = 1;
    if (z.meteo.neve > 1 && staccato_) volo_["neve"] = 1;
    guarda();
}

void Obiettivi::chiudi(const Volata& v, int assi) {
    auto piu = [&](const std::string& k, double n = 1) { metti(volo_, k, n); };
    const std::string a = std::to_string(v.aereo), c = std::to_string(v.compito);
    const bool casa = v.rientrato && v.ferita >= 0;
    piu("voli"), piu("minuti", v.minuti), piu("km", v.km);
    if (volo_["vinte"] < v.chieste - v.palloni) volo_["vinte"] = v.chieste - v.palloni;
    piu("assi", assi), piu("palloni", v.palloni), piu("lastre", v.lastre), piu("bombe", v.bombe);
    piu("pezzi_terra", v.pezzi_terra), piu("carri", v.carri), piu("treni", v.treni), piu("lette", v.lette);
    if (v.sparati >= 80 && v.a_segno * 5 >= v.sparati) piu("mira");
    if (v.compiuto && v.voluto) piu("voluti");
    if (v.compiuto) piu("ok" + c);
    if (casa) {
        piu("casa" + a), piu("carico_casa", v.carico), piu("buchi", v.subiti), piu("pezzi", v.pezzi);
        if (v.ora < alba_di(v.giorno) - 0.4 || v.ora > tramonto_di(v.giorno) + 0.4) piu("notte");
        if (volo_["pioggia_"] > 0) piu("pioggia");
        if (fuoco_era_ > 0.10) piu("fuoco");
        if (volo_["vampa_"] > 0) piu("vampa");
        if (v.compiuto && !v.sparati && !v.subiti && volo_["nemici_"] > 0) piu("pulito");
    }
    if (v.ferita > 0) piu("ferito");
    if (v.perso && v.ferita >= 0) piu("a_piedi");
    if (v.posto == 1 && v.altri > 0 && v.stretto > 0.7 && casa) piu("al_posto");
    if (v.posto == 2 && v.altri > 0) {
        piu("da_capo");
        if (!v.compagni_persi && casa) piu("capo_tutti");
        if (v.altri >= 5 && casa) piu("in_sei");
    }
    volo_.erase("pioggia_"), volo_.erase("nemici_");
    const double serie = v.compiuto && casa ? libro_["serie_ora"] + 1 : 0;
    piu("serie", serie);
    const auto giu = std::map<std::string, double>(volo_);
    volo_.clear();
    for (const auto& [k, n] : giu) scrivi(k, n);
    scrivi("serie_ora", serie - libro_["serie_ora"]);
    int aerei = 0, lavori = 0;
    for (int i = 0; i < AEREI_IN_VOLO; ++i) aerei += conto("casa" + std::to_string(i)) > 0;
    for (int i = 0; i < COMPITI; ++i) lavori += conto("ok" + std::to_string(i)) > 0;
    scrivi("aerei", aerei), scrivi("lavori", lavori), guarda();
}

void Obiettivi::scuola(const Pagelle& p) {
    int passate = 0, trenta = 0;
    for (int i = 0; i < Lezione::QUANTE; ++i) {
        const int v = p.migliore(static_cast<Lezione::Tema>(i));
        passate += v >= Lezione::SUFFICIENTE, trenta += v >= 30;
    }
    if (passate) scrivi("lezioni", passate);
    if (trenta) scrivi("trenta", trenta);
    if (p.migliore(Lezione::Tema::brevetto) >= Lezione::SUFFICIENTE) scrivi("brevetto", 1);
    guarda();
}

void Obiettivi::duello(int esito, const std::string& id) {
    if (esito != 1) return;
    scrivi("duelli", 1);
    if (id.starts_with("ancillotto_")) {
        scrivi("vinto_" + id, 1);
        int n = 0;
        for (const char* k : {"fossalta", "san_polo", "rustigne"}) n += conto(std::string("vinto_ancillotto_") + k) > 0;
        scrivi("ancillotto", n);
    }
    guarda();
}

void Obiettivi::missione(int esito, const std::string& id) {
    if (esito != 1 || id == "missione:bozza") return;          // una prova non fa testo
    scrivi("missioni", 1);
    if (id.starts_with("missione:gioco/")) {
        scrivi("riuscita_" + id.substr(15), 1);
        int n = 0;
        for (const auto& [k, x] : libro_) n += k.starts_with("riuscita_") && x > 0;
        scrivi("missioni_gioco", n);
    } else if (id.find('/') == std::string::npos) scrivi("missioni_vostre", 1);
    guarda();
}

void Obiettivi::carriera(const Carriera& c) {
    const Persona& p = c.voi();
    int promozioni = 0, medaglie = 0, reparti = 0, licenze = 0;
    for (const auto& i : const_cast<Carriera&>(c).fronte().fatti)
        for (const auto& v : i.voci) {
            if (v.chi != p.id) continue;
            promozioni += v.che == Cenno::Che::promosso, medaglie += v.che == Cenno::Che::medaglia, reparti += v.che == Cenno::Che::reparto, licenze += v.che == Cenno::Che::licenza;
        }
    for (const auto& n : const_cast<Carriera&>(c).fronte().cronaca()) if (n.testo.find("vostre lastre") != std::string::npos) { scrivi("vostre", 1); break; }
    // --- la classifica e il bollettino
    const Fronte& fr = const_cast<Carriera&>(c).fronte();
    const auto tutti = classifica::di(fr);
    if (const Piazza* z = classifica::di_chi(tutti, p.id)) scrivi("dieci", z->posto <= 10 && z->quanto >= 5), scrivi("primo", z->posto == 1 && tutti.size() > 1 && tutti[1].posto > 1);
    for (const int g : p.vinti) {
        if (g >= fr.giorno()) continue;
        const auto& bo = fr.bollettino(g);
        if (alleata(p.parte) ? bo.chieste[0] + bo.da_terra[0] == 1 : std::find(bo.nominati.begin(), bo.nominati.end(), p.id) != bo.nominati.end()) { scrivi("bollettino", 1); break; }
    }
    const std::string b = "bandiera" + std::to_string(static_cast<int>(p.parte));
    if (conto(b) == 0) scrivi(b, 1);
    if (c.libretto().empty() && c.giorno() == c.anagrafe().giorno && conto("carriera" + std::to_string(c.anagrafe().seme)) == 0) scrivi("carriera" + std::to_string(c.anagrafe().seme), 1), scrivi("carriere", 1);
    scrivi("bandiere", (conto("bandiera0") > 0) + (conto("bandiera1") > 0) + (conto("bandiera2") > 0));
    if (const Macchina* m = c.officina().sua(p.id)) scrivi("toppe_mie", m->toppe), scrivi("vita_mia", m->vita);
    for (const auto& i : fr.fatti) for (const auto& v : i.voci) if (v.che == Cenno::Che::consegna && v.chi == p.id && v.quanto > 0) scrivi("consegna", 1);
    scrivi("promozioni", promozioni), scrivi("medaglie", medaglie), scrivi("trasferito", reparti > 0), scrivi("licenza", licenze > 0), scrivi("pittura", !c.segno().empty()), scrivi("comando", c.incarico() == Incarico::comandante);
    scrivi("capitano", p.parte == Bandiera::italiana ? p.grado >= 9 : p.parte == Bandiera::britannica ? p.grado >= 3 : p.grado >= 8);
    if (c.fine() == Carriera::Fine::pace) scrivi("pace", 1), scrivi("elenco", c.epilogo().confermate >= 5);
    guarda();
}

}  // namespace kots
