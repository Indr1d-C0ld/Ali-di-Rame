#pragma once
// La scheda di un aereo: i dati di data/aerei/<nome>.toml, con le stesse sezioni. I numeri e le loro fonti stanno là.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "nucleo/materia.hpp"

namespace kots {

// Le nazioni nei dati: «italia», «gran_bretagna», «austria_ungheria» e «germania», scritte così in tutte le schede; ogni altra parola è un errore.
// Italiana vuol dire della nostra parte: in Veneto gli inglesi volano con noi
inline bool e_italiana(const std::string& nazione) {
    if (nazione != "italia" && nazione != "gran_bretagna" && nazione != "austria_ungheria" && nazione != "germania") throw std::runtime_error("nazione sconosciuta: " + nazione);
    return nazione != "austria_ungheria" && nazione != "germania";
}
inline bool e_britannica(const std::string& nazione) { return nazione == "gran_bretagna"; }
inline bool e_tedesca(const std::string& nazione) { return nazione == "germania"; }

struct SchedaAla {
    double semiapertura = 4, corda = 1.2, semicentro = 0.4, montante_y = 2.7, x_attacco = 0.8, z = 0, diedro = 0, incidenza = 2;
    std::vector<double> longheroni{0.12, 0.62};
    bool alettoni = false;
    double inizio_alettone = 2.7, corda_alettone = 0.25;
    double presa_alettone = 1;         // quanto comandano: corsa e compensazione
    bool trapezia = false;             // l'estremità: tonda, o tagliata di sbieco verso dietro
    bool diritta = false;              // o quasi diritta, con gli angoli smussati e il bordo d'uscita che rientra
    bool squadrata = false;            // appena arrotondata agli angoli
    double giro_dietro = 0.36;         // m, quanto prima della punta comincia l'angolo dietro, se è squadrata
    bool raccordata = false;           // lo SPAD XIII dei primi: un gran giro di legno curvato, e l'alettone che si allarga verso l'estremità
    bool sbieca = false;               // tagliata in fuori e all'indietro, con gli angoli tondi
    bool ellittica = false;            // un gran giro di legno curvato: la punta sta oltre metà corda, verso dietro
    double fondo_svaso = 0.36;         // quanto è profondo lo scavo, in frazioni di corda
    double ausiliario_y = 0;           // a metà campata, i montanti sottili che tengono fermi gli incroci dei tiranti: non portano
    double esterno_y = 0;              // montanti a V: la gamba di fuori, che dal piede di quella interna va a reggere l'estremità dell'ala alta
    double freccia = 0;                // gradi: di quanto l'ala va indietro verso l'estremità
    bool aeg = false;                  // l'AEG: davanti l'angolo gira largo, e il compenso dell'alettone sporge oltre la punta come un'aletta
    bool gotha = false;                // il Gotha: angolo davanti stretto, estremità dritta, e il compenso come una tavola che sporge
    double sporge = 0;                 // m: di quanto il compenso dell'alettone va oltre l'estremità dell'ala
    double freccia_da = 0;             // m: fin qui il piano centrale è diritto, e la freccia comincia dopo
    double indietro(double y) const { return freccia == 0 ? 0.0 : std::max(0.0, std::abs(y) - freccia_da) * std::tan(freccia * 0.017453292519943295); }      // m, a quella distanza dalla mezzeria
    bool aste = false;                 // gli alettoni li muovono aste rigide e squadre, non cavi
    double svaso = 0;                  // m dall'asse: fin qui il bordo d'uscita è scavato, perché chi pilota veda
    double passo_centine = 0;          // m; zero: il solito
    bool festonata = false;            // il Pomilio: l'estremità scappa in fuori verso dietro, e il bordo d'uscita si allarga dove comincia l'alettone
    bool rastremata = false;           // l'R.E.8: angolo davanti tondo, poi l'estremità scappa in fuori quasi diritta; gli incavi dietro hanno i fianchi di sbieco
    bool sva = false;                  // lo SVA: estremità tagliate di sbieco in fuori e all'indietro, e gli alettoni che si allargano oltre il bordo d'uscita
    double angoli_tondi = 0;           // m: ala diritta fino in cima, coi due angoli raccordati con questo raggio; zero: non è così
    double allarga_alettone = 0;       // m: di quanto l'alettone è più largo in punta che alla radice
    bool rigida = false;               // travatura Warren: i montanti fanno una W, e al posto dei tiranti ci sono puntoni di tubo
    double centina() const { return passo_centine > 0 ? passo_centine : trapezia ? 0.27 : 0.32; }     // m, da una centina all'altra
    double interno_y = 0;              // i montanti interni, se le campate sono due
    double medio_y = 0;                // e quelli di mezzo, se sono tre
    int campate() const { return medio_y > 0 ? 3 : interno_y > 0 ? 2 : 1; }
    int pannelli() const { return medio_y > 0 ? 4 : 3; }      // di ogni semiala: uno per campata, più l'estremità; con una campata sola lo sbalzo è diviso in due
    std::array<double, 5> tratti() const {   // dove cominciano e finiscono
        if (medio_y > 0) return {semicentro, interno_y, medio_y, montante_y, semiapertura};
        if (interno_y > 0) return {semicentro, interno_y, montante_y, semiapertura, semiapertura};
        return {semicentro, montante_y, montante_y + 0.55 * (semiapertura - montante_y), semiapertura, semiapertura};
    }
};
struct SchedaSerbatoio {
    std::string nome;
    double x = 0, y = 0, z = 0, sx = 0.2, sy = 0.2, sz = 0.2, parte = 1;   // centro, semilati, quota della benzina totale
    bool pressione = false, fuori = false, nell_ala = false, sganciabile = false;      // nell'ala: dentro il piano centrale. Sganciabile: chi pilota lo può buttare.  fuori: appeso all'ala, non in fusoliera
};
struct Sezione { double x = 0, w = 0, su = 0, giu = 0, n = 2; };   // una centina della fusoliera: mezza larghezza, dorso, ventre, quanto è squadrata
struct SchedaArma {
    std::string nome;
    int colpi = 0;
    double cadenza = 500, v0 = 740, massa_g = 11.3, x = 0, y = 0, z = 0;
    bool sepolta = false;
    std::vector<Munizione> cartucce;   // il nastro, che si ripete
    bool mobile = false, sopra_ala = false;     // mobile: dell'osservatore, sul cerchio. Sopra l'ala: spara fuori dal disco dell'elica
    int caricatore = 0;                // colpi prima di doverne mettere un altro; 0: tutti di fila
    double alzo = 0;                   // gradi: quanto guarda in su un'arma fissa
    double calibro_mm = 7.7, frena_km = 0.9, sbanda = 1;           // la pallottola: diametro, velocità lasciata per chilometro (1/km), quanto si rovescia
    double giri_colpo = 0, giri_min = 0, giri_max = 1e9, gelo_da = -15, gelo_a = -40, incrocio = 0;   // sincronizzatore, freddo, regolazione
    int posto = 1;                     // di chi è, se è mobile: 1 osservatore, 2 mitragliere di poppa
    double cerchio = 0.44;             // m, raggio del cerchio su cui gira
    int a_portata_dal = -1;            // il giorno da cui le officine la montarono più indietro, dove il pilota ci arriva; −1: mai
    double arretra = 0, alza = 0;      // m, di quanto: indietro, e in su perché la culatta esca dal dorso
    double cambio_s = 0;               // s che il pilota ci mette a cambiare il tamburo, ribaltando l'arma indietro; zero: non ci arriva
    double poppa_x = 0, poppa_z = 0;   // un secondo sostegno, fra i due posti, dove chi sta a prua porta l'arma per sparare indietro; zero: non c'è
    bool facoltativa = false;          // c'è solo se il reparto la monta
    double pesa = 0, pesa_nastro = 0;  // kg dell'arma e delle sue cartucce, se non sono quelli delle altre
};
// Un motore coi suoi annessi, sui plurimotori. Il primo è quello di [motore]; gli altri sono uguali, in un altro posto
struct SchedaGruppo {
    std::string nome;                  // «sinistro»: così lo chiamano gli eventi
    double x = 0, y = 0, z = 0;        // il centro del motore
    bool spinge = false;               // l'elica sta dietro
    std::array<double, 6> radiatore{}; // centro e semilati
    std::array<double, 3> olio{};      // il suo serbatoio
    bool due_radiatori = false;        // un altro uguale dall'altro lato
    bool contrario = false;            // l'elica gira all'incontrario del primo motore
};
struct SchedaUomo { int posto = 2; double x = 0, y = 0, z = 0, kg = 80; };   // chi non è né il pilota né l'osservatore: 2 mitragliere di poppa, 3 secondo pilota
// Che cosa c'è dentro una bomba: ghisa spessa che va in schegge; parete sottile e molto esplosivo; termite o liquido che brucia
enum class Ordigno : std::uint8_t { schegge, mina, incendiaria };
inline double raggio_di_bomba(double kg) { return 0.0245 * std::cbrt(kg); }      // m: la Skoda da 20 kg, 65 cm per 13 [F]; le altre in proporzione, cinque diametri di lunghezza
struct SchedaLotto { int quante = 0; double kg = 0; Ordigno che = Ordigno::schegge; double esplosivo = 0.18; };      // esplosivo: frazione del peso
struct SchedaCarico {              // quello che si può appendere: uno o più lotti, e parte per prima l'ultima appesa
    std::string nome;
    std::vector<SchedaLotto> lotti;
    int quante() const { int n = 0; for (const auto& l : lotti) n += l.quante; return n; }
    double peso(int prime) const { double p = 0; for (const auto& l : lotti) { const int k = std::min(prime, l.quante); p += k * l.kg, prime -= k; } return p; }     // kg delle prime n
    double fronte(int prime) const { double a = 0; for (const auto& l : lotti) { const int k = std::min(prime, l.quante); a += k * std::cbrt(l.kg * l.kg), prime -= k; } return a; }    // quanto aria spostano, in proporzione
};
struct SchedaFaretto { double x = 0, y = 0, z = 0, forza = 0, cono = 0.3, in_giu = 0.2; };      // sotto l'ala bassa, uno per parte: m² di luce come per i proiettori, rad
struct Scheda {
    std::string nome, sigla, nazione, livrea;
    std::string archivio;          // il nome del file, senza cartella né «.toml»: è così che i segni e le missioni la ritrovano
    struct { double vmax_kmh = 180, tangenza = 5000; std::vector<std::array<double, 2>> salita; } storia;
    struct {
        double motore, elica, cofano, castello, fusoliera, ala_superiore, ala_inferiore, montanti, cavi, cabane, impennaggi, carrello, pattino, serbatoi,
            comandi, pilota, arma, munizioni, equipaggiamento, benzina_l, olio_l, acqua_l, osservatore, bombe;
        double capienza_l = 0;         // dei serbatoi pieni, se si parte con meno
    } masse{};
    struct { double rottura_g, rottura_g_negativi, picchiata_rottura_kmh, schiena = 1; } limiti{};      // schiena: quanto regge la fusoliera dietro gli abitacoli, rispetto alle altre
    struct { double pendenza, alfa0, cl_max, cl_min, cd0, cm0, cd_porta = 0; } profilo{};      // cd_porta: quanto resiste in più un profilo sottile quando porta molto, per cl²
    struct { std::array<double, 3> sforzo{1, 1, 1}; double prontezza = 0.07; } leve{};   // quanto poco pesano alettoni, equilibratore e timone in mano a un uomo solo (1: un aereo piccolo); secondi per portarli dove si vuole
    SchedaAla superiore, inferiore;
    struct {
        double x_stabilizzatore, z_stabilizzatore, semiapertura, corda_stabilizzatore, corda_equilibratore, incidenza, x_deriva, altezza, corda_deriva, corda_timone;
    } coda{};
    double x_pattino = 0;              // dove il pattino di coda tocca; zero: al solito posto, poco davanti alla fine
    double piena_coda = 0.90;          // quanto del rettangolo del piano di coda è tela davvero
    double z_deriva = 0.2, piena_deriva = 0.8;      // dove comincia, sopra l'asse; quanto riempie il suo rettangolo
    struct { int fino_al = -1; double x_deriva = 0, altezza = 0, corda_deriva = 0, corda_timone = 0; } coda_prima{};      // l'impennaggio verticale delle prime macchine, fino a quel giorno
    double x_punta = 0;                // dove comincia un piano di coda a triangolo; zero: non lo è
    double corno = 0;                  // m, in punta: l'equilibratore che sporge davanti alla cerniera; zero: non è compensato
    bool senza_deriva = false;         // solo timone, compensato
    struct { double cabra = 0, quota = 1e9; } indole{};      // cabra: momento (come cm) delle impennate improvvise in salita; quota: m, da dove balla anche in piano
    double cerchio_tiene = 0;          // kPa di vento di traverso che il cerchio dell'osservatore regge a lungo; zero: più del resto
    int paracadute = 0;                // quanti a bordo ce l'hanno: due, o nessuno
    bool bombe_sotto_ali = false, bombe_ai_fianchi = false;      // ai fianchi: una fila per parte della fusoliera
    double piena = 1;                  // quanto della pianta rettangolare delle ali è tela davvero, oltre alle estremità
    struct { double davanti = 0.42, dietro = -0.34; } gambe{};               // m dall'asse: dove le V del carrello salgono alla fusoliera
    struct { double x_davanti = 0, z_davanti = 0, x_dietro = 0, z_dietro = 0, y = 0; } piedi_cabane{};      // y zero: sotto i longheroni
    struct {
        std::string stile;
        double x_muso, x_abitacolo, x_posteriore, x_coda, x_fine, semilarghezza, semialtezza, resistenza_perforata;
        double x_osservatore = 0, z_osservatore = 0.0;   // il busto di chi sta dietro; zero: monoposto
        double z_pilota = 0;                             // quanto siede più su degli altri, dove i fianchi sono alti
        double z_centro = 0;                             // il mezzo della navicella, se pende sotto l'asse
        double y_pilota = 0;                             // quanto siede a sinistra, se i piloti sono due
        std::vector<Sezione> sezioni;                    // dal muso alla coda; vuoto: quelle dello stile
        double y_osservatore = 0;                        // quanto siede di lato: diverso da zero, sta accanto a chi pilota
        bool tondo = false;                              // il guscio di compensato dell'Albatros D.V: sezione ellittica, timone tondo, pinna ventrale tagliata a 45°
    } fusoliera{};
    struct {
        double x, z_asse, semicarreggiata, raggio_ruota, corsa, discesa_rottura, z_pattino;
        double x_prua = 0, z_prua = 0, raggio_prua = 0;  // le ruote davanti, che servono a non capottare
        double artiglio = 0;       // il freno a uncino in mezzo all'asse: quanta parte del peso trattiene sull'erba, 0 non c'è
        double y = 0;              // sui bimotori: quanto ogni carrello sta di lato, sotto il suo motore
        double y_prua = 0;         // quanto stanno di lato le ruote davanti; zero: accostate, come sul Caproni
    } carrello{};
    // Le due travi che reggono la coda, coi motori in punta. In mezzo resta la navicella, che finisce a x_navicella
    struct { bool ci_sono = false; double y = 0, x_muso = 0, x_giunto = 0, z = 0, semilarghezza = 0, semialtezza = 0, z_coda = 0, semilarghezza_coda = 0, semialtezza_coda = 0, x_navicella = 0; bool traliccio = false; bool a_punta = false; } travi{};      // a_punta: le due travi si chiudono sul timone, che è uno solo.       // traliccio: due longheroni, ritti e croci di filo, senza pelle, attaccati alle ali
    struct {
        bool rotativo;
        std::string nome;
        int cilindri;
        double cavalli, giri, inerzia, x, raggio, diametro_elica, consumo_kg_h, olio_kg_h;
        bool a_v = false;              // due file di cilindri
        double lungo = 0.72;           // mezza lunghezza di un motore in linea
        double rende = 0.68, stallo = 0.0;   // elica: rendimento alla velocità massima; quanta spinta perde a pale stallate, da fermo
        double riduzione = 1;          // giri dell'elica per ogni giro dell'albero: meno di uno, c'è il riduttore
        bool sinistrorsa = false;      // vista dal pilota gira in senso antiorario
        double guasti_h = 0;           // ogni quante ore, a pieno gas, gli ingranaggi si rovinano da soli: volte per ora
        int pale = 2;
        double z_albero = 0.02, mezzo_angolo = 45;      // dei motori a V: a che quota gira l'albero, m; gradi di ogni fila dalla verticale
        double z_elica = 0.02, valvole_h = 0;     // valvole_h: ogni quante ore, a pieno gas, una valvola si brucia da sola: volte per ora. z_elica, m: l'asse dell'elica; col riduttore sta più in alto dell'albero
    } motore{};
    struct { int dal = -1; std::string nome; double cavalli = 0, giri = 0, consumo_kg_h = 0, rende = 0, vmax_kmh = 0, tangenza = 0; std::vector<std::array<double, 2>> salita; double riduzione = 0, guasti_h = 0; } motore_dopo{};      // lo stesso aereo con un motore più forte, da quel giorno
    struct { bool ci_sono = false; double caldo = 0.0045, fermo = 0, fredda = 0; } persiane{};      // davanti al radiatore, e le apre chi pilota. caldo: per grado sopra i quindici; fermo: andando piano; fredda: potenza che manca finché l'acqua non è calda
    struct { bool c_e = false; double toglie = 0, sente = 1, brucia_s = 0; } silenziatore{};      // toglie: potenza che si mangia; sente: a che frazione della distanza lo si ode; brucia_s: secondi a tutto gas prima che si sfondi
    struct { bool c_e = false; double ricca = 0, povera = 0; } miscela{};      // la leva fine della benzina, sui rotativi inglesi: quanta coppia si perde con troppa, e con troppo poca
    // Lo scafo di un idrovolante. x_redan: il gradino della carena; redan: quanto è alto; z_linea: dove arriva l'acqua a pieno carico, da fermo; carena: rad, quanto la chiglia sale davanti al redan.
    // I galleggianti d'ala: y, x, z del fondo, e quanto sono grandi. regge: g che la carena sopporta battendo sull'acqua
    struct { bool c_e = false; double x_redan = 0, redan = 0.1, z_linea = 0, carena = 0.08, y = 3, x = 0, z = 0, lungo = 1, largo = 0.3, alto = 0.3, regge = 6; } scafo{};
    std::vector<SchedaGruppo> gruppi;  // tutti i motori, il primo compreso; vuoto: ce n'è uno solo
    std::vector<SchedaUomo> uomini;    // oltre al pilota e all'osservatore
    struct { double x = 0, y = 0, z = 0, sx = 0, sy = 0, sz = 0; bool a_parte = false; } radiatore{};   // a parte: una cassetta fuori dall'ala
    std::vector<SchedaSerbatoio> serbatoi;
    struct { bool c_e = false; double x = 0, y = 0, z = 0; } olio{};      // il serbatoio dell'olio, se non sta al solito posto
    struct { int quante = 0; double kg = 0, x = 0, y = 0, z = 0, resistenza = 0.02; bool pesata = true; } bombe{};       // quante: tutte; kg: del primo lotto; resistenza: m², col carico di regola; pesata: le prestazioni in [storia] sono con quel carico appeso
    struct { int quanti = 0; double tubo_kg = 0.6, resistenza = 0.006; } razzi{};      // Le Prieur sui montanti: quanti ne porta; kg di tubo e ganci, m² di resistenza per ognuno
    std::vector<SchedaCarico> carichi; // il primo è quello di regola
    bool aggiunta = false;             // quello che il reparto può montare in più: il secondo sostegno di chi sta a prua, o un'arma facoltativa. Un esemplare sì e uno no
    int carico = 0;                    // quale è appeso; -1 nessuno
    double portanza_nulla() const { return gotha() ? 0.187 : voisin() ? 0.16 : spinta() && !grande() ? 0.21 : 0; }      // rad, di quanto il muso sta sotto la rotta quando un'ala larga e molto calettata non porta più: chi richiama ne tiene conto [M sul banco]; agli altri basta la regola comune
    bool due_sostegni() const { for (const auto& a : armi) if (a.poppa_x != 0) return true; return false; }      // si può montare il secondo?
    bool arma_in_piu() const { for (const auto& a : armi) if (a.facoltativa) return true; return false; }
    bool ha_aggiunta() const { return due_sostegni() || arma_in_piu(); }
    void appendi(int quale);           // un altro carico, prima di costruire l'aereo; fuori dall'elenco: senza bombe
    const SchedaLotto& bomba(int n) const;      // la n-esima appesa, da zero
    bool tagliafiamma = false;         // una scatola forata in cima allo scarico: di notte la fiamma non si vede
    SchedaFaretto faretto{};           // forza zero: non ne ha
    std::vector<SchedaArma> armi;
    struct { double tenuta = 0, scarico = 1, rinforzo = 1; int rinforzate_dal = -1; } centine{};      // N/m² che le centine reggono prima di cedere (zero: più dei longheroni); quanto meno dal lato dello scarico; quanto di più dopo la modifica
    struct { double castello_g = 0, punte_g = 0; int castello_dal = -1, punte_dal = -1; double attacchi_g = 0, attacchi_varia = 0, coppia_varia = 0; } difetti{};      // i g a cui cedevano il castello del motore, le punte dell'ala alta e gli attacchi delle ali alla fusoliera (zero: non cedono prima del resto), e il giorno dei rinforzi. attacchi_varia: quanto cambia da un esemplare all'altro, in più o in meno. coppia_varia: di quanto, al massimo, la coppia di ogni motore ondeggia per conto suo
    double tirabile() const { return std::min({limiti.rottura_g, difetti.castello_g > 0 ? difetti.castello_g : 1e9, difetti.punte_g > 0 ? difetti.punte_g : 1e9, difetti.attacchi_g > 0 ? difetti.attacchi_g : 1e9}); }      // g oltre i quali qualcosa se ne va: chi ci vola lo sa
    bool phonix_due() const { return fusoliera.stile == "phonix" && corno > 0; }      // il Phönix D.II
    Scheda al(int giorno) const;       // com'era quel giorno: lo stesso aereo, prima e dopo le modifiche dei parchi
    double z_vetro() const { return (biposto() ? 0.61 : fusoliera.stile == "aviatik" ? 0.66 : fusoliera.stile == "spad" || fusoliera.stile == "phonix" ? 0.62 : fusoliera.stile == "camel" ? 0.64 : fusoliera.stile == "sva" ? 0.65 : 0.58) + fusoliera.z_pilota; }      // il piede del parabrezza
    bool nieuport27() const { return fusoliera.stile == "nieuport" && coda.corda_deriva > 0.2; }      // quello con la pinna fissa, il cofano chiuso e la Vickers
    bool spad13() const { return fusoliera.stile == "spad" && motore.riduzione != 1; }      // lo SPAD col motore a riduttore
    bool compensato() const { return fusoliera.stile == "compensato" || fusoliera.stile == "aviatik" || fusoliera.stile == "ufag" || fusoliera.stile == "phonix" || fusoliera.stile == "phonix_c" || fusoliera.stile == "pomilio" || fusoliera.stile == "sva" || fusoliera.stile == "dfw" || fusoliera.stile == "sia"; }      // la fusoliera è rivestita di legno, non di tela
    bool biposto() const { return fusoliera.x_osservatore != 0; }      // c'è chi osserva e spara: biposto o più
    double presa_alettoni() const { return superiore.presa_alettone + (inferiore.alettoni && !grande() ? inferiore.presa_alettone : 0.0); }      // tutti insieme: dice quanta ala storta c'è dietro una certa barra
    bool doppia() const { return travi.ci_sono; }      // la coda sta su due travi, e in mezzo c'è una navicella
    bool grande() const { return gruppi.size() > 1; }  // un plurimotore, con tre o quattro uomini a bordo
    bool bimotore() const { return grande() && !doppia(); }      // due motori sull'ala bassa e una fusoliera sola: l'AEG e il Gotha
    bool voisin() const { return fusoliera.stile == "voisin"; }   // spinge, chi osserva siede dietro ma spara in avanti, sopra la testa di chi pilota
    bool affiancati() const { return fusoliera.y_osservatore != 0; }      // chi osserva siede accanto a chi pilota, con l'arma davanti a sé: il Lohner
    bool arma_avanti() const { return a_prua() || voisin() || affiancati(); }      // la sua arma a riposo guarda avanti
    bool gotha() const { return fusoliera.stile == "gotha"; }     // le eliche spingono, e nella poppa c'è una galleria per sparare in giù
    bool larga() const { return grande() || doppia(); }          // un carrello per parte, l'ala bassa tutta d'un pezzo, chi è a bordo sparso in tronchi diversi
    double y_carrello() const { return travi.a_punta ? 0.0 : doppia() ? travi.y : grande() ? carrello.y : 0.0; }      // da mezzo a ogni carrello
    bool secondo_pilota() const { for (const auto& u : uomini) if (u.posto == 3) return true; return false; }
    bool spinta() const { return !gruppi.empty() && gruppi[0].spinge; }      // l'elica del primo motore sta dietro
    bool a_prua() const { return biposto() && fusoliera.x_osservatore > fusoliera.x_abitacolo; }      // chi osserva siede davanti a chi pilota
    double alzata() const { return grande() ? 0.55 : 0.40; }      // m: di quanto sale chi sta a prua, quando si alza per sparare
    bool idro() const { return scafo.c_e; }                      // parte dall'acqua e si posa sull'acqua
    int motori() const { return gruppi.empty() ? 1 : static_cast<int>(gruppi.size()); }

    static Scheda carica(const std::string& percorso);   // lancia std::runtime_error, col nome della voce che manca
};

}  // namespace kots
