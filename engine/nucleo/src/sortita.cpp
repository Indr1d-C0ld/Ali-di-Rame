// La sortita: mette in scena l'ordine, fa volare tutti gli altri, e tiene il conto di quello che è successo davvero.

#include "nucleo/guerra.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/clima.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace kots {

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda scheda_di(int aereo, int giorno) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(aereo) + ".toml").al(giorno); }
int caccia_di(bool nostro, const Ordine& o, int quale) {      // chi viene incontro: Hanriot di qua, due volte su sette uno SPAD della 77a, una un Camel del 28 [le quote sono S], e ogni tanto, al posto dello SPAD VII, il XIII della 91a; di là l'Albatros, e da gennaio, due volte su cinque, l'Aviatik delle Flik di S. Fior; dal 10 giugno una su cinque è il Phönix della 30/J [S]
    const auto dado = (o.seme * 7 + static_cast<std::uint64_t>(quale) * 3 + 1) % 5;
    const auto noi = (o.seme * 5 + static_cast<std::uint64_t>(quale) * 3 + 2) % 7;
    if (nostro && aereo_idro(o.aereo)) return 27;        // sul golfo di Trieste ci arrivano i Macchi di Sant'Andrea [F, dossier 63]
    if (!nostro && aereo_idro(o.aereo) && o.giorno >= arrivo_di(28) && dado < 3) return 28;      // e sulla laguna, tre volte su cinque, quelli che stanno a Trieste [S]
    if (!nostro && in_servizio(18, o.giorno) && o.zona != Zona::altopiano && (o.seme * 11 + static_cast<std::uint64_t>(quale) * 5 + 3) % 5 < 2) return 18;      // finché ci sono, due volte su cinque è una delle tre Jasta: lavoravano fra il Grappa e il Piave [S]
    return nostro ? (noi == 0 && o.giorno >= arrivo_di(12) && o.seme % 3 == 0 ? 12 : noi < 2 ? 8 : noi == 2 && o.giorno >= arrivo_di(10) ? 10 : 0) : o.giorno >= arrivo_di(6) && dado < 2 ? 6 : o.giorno >= arrivo_di(9) && dado == 2 ? (o.giorno >= arrivo_di(13) && o.seme % 2 == 0 ? 13 : 9) : 1;
}
int biposto_di(bool nostro, const Ordine& o) {               // il ricognitore da scortare, o da cacciare: dall'estate 1918, due volte su cinque, l'UFAG [settantasei al fronte il primo agosto, F; la quota è S]; dal 20 maggio, una su cinque, il Phönix C.I [sedici, F]
    if (aereo_idro(o.aereo) && !aereo_nostro(o.aereo)) return nostro ? o.giorno >= arrivo_di(17) ? 17 : 27 : 29;      // sul golfo: la SVA di S. Pelagio viene a fotografare Trieste, prima ci andavano gli idrovolanti [S]; e si scorta uno dei battelli di casa
    if (!nostro && in_servizio(19, o.giorno) && (aereo_nostro(o.aereo) ? o.zona != Zona::altopiano && (o.seme * 7 + 2) % 5 < 2 : aereo_tedesco(o.aereo))) return 19;      // il DFW: sette Flieger-Abteilungen fino a marzo [F; la quota è S]; la caccia tedesca scorta i suoi
    if (nostro && o.giorno >= arrivo_di(16) && (o.seme * 3 + 1) % 5 == 4) return 16;      // l'R.E.8: due Squadron in inverno, uno fino all'autunno [F; la quota è S]
    if (nostro && o.giorno >= arrivo_di(15) && (o.seme * 3 + 1) % 5 < (o.giorno >= giorno_di(1918, 6, 24) ? 3u : 1u)) return 15;      // il Pomilio: un reparto solo in inverno, sette dall'estate [F; le quote sono S]
    if (const auto q = (o.seme * 3 + 1) % 5; nostro && ((q == 2 && o.giorno < giorno_di(1918, 6, 1)) || (q == 3 && o.giorno < giorno_di(1918, 2, 15)))) return 21;      // l'SP.3: cinquantacinque al fronte il 20 novembre 1917, una quarantina in primavera, dieci da giugno [F; la quota è S]
    if (nostro && in_servizio(23, o.giorno) && o.zona == Zona::altopiano && (o.seme * 3 + 1) % 5 == 3) return 23;      // il Bristol del 139, sugli altipiani [F; la quota è S]
    if (nostro && in_servizio(20, o.giorno) && (o.seme * 3 + 1) % 5 == 1) return 20;      // il SIA 7B: quattro squadriglie fra Istrana e il mare, fino al 24 giugno [F; la quota è S]
    if (!nostro && o.giorno >= arrivo_di(11) && (o.seme * 3 + 2) % 5 == 2) return 11;
    return !nostro && o.giorno >= arrivo_di(7) + 30 && (o.seme * 3 + 2) % 5 < 2 ? 7 : kots::biposto_di(nostro);
}
Mezzo mezzo_di(const char* n, std::uint64_t seme, int carico = 0) { return Mezzo::costruisci(SchedaMezzo::carica(std::string(KOTS_DATI "/mezzi/") + n + ".toml"), seme, carico == 1, carico == 2); }      // 1: granate, 2: benzina
int tele_a_terra(const Base& b) {     // hangar e tende fuori uso, o che lo saranno
    return static_cast<int>(std::count_if(b.cose.begin(), b.cose.end(), [](const Cosa& c) { return (c.tipo == Arredo::hangar || c.tipo == Arredo::tenda) && (c.fuoco > 0.1 || c.bruciato > 0.4 || c.rotta > 0.5); }));
}
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
std::string f(const char* s, double a = 0, double b = 0) {
    char r[220];
    std::snprintf(r, sizeof r, s, a, b);
    return r;
}
// «un uomo e 2 autocarri»: solo ciò che c'è, e al singolare quando è uno
std::string elenco(double a, const char* uno_a, const char* piu_a, double b, const char* uno_b, const char* piu_b) {
    auto parte = [](double n, const char* uno, const char* piu) { return n < 0.5 ? std::string() : n < 1.5 ? std::string(uno) : f("%.0f ", n) + piu; };
    const std::string x = parte(a, uno_a, piu_a), y = parte(b, uno_b, piu_b);
    return x.empty() ? y : y.empty() ? x : x + " e " + y;
}
std::string maiuscola(std::string s) { return s.empty() ? s : (s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0]))), s); }
int ora_di(V3 d) {                 // il quadrante dell'osservatore: dodici a nord, tre a oriente
    const int h = static_cast<int>(std::lround(std::remainder(PI / 2 - std::atan2(d.y, d.x), 2 * PI) / (PI / 6)));
    return (h + 11) % 12 + 1;
}
const char* rosa(V3 d) {
    static constexpr const char* N[8]{"est", "nord-est", "nord", "nord-ovest", "ovest", "sud-ovest", "sud", "sud-est"};
    return N[static_cast<std::size_t>(static_cast<int>(std::lround(std::atan2(d.y, d.x) / (PI / 4)) + 8) % 8)];
}
bool finito(const Scena& z, const Velivolo& v) { return !z.pilota_di(v.numero).vivo || v.rottame || (v.a_terra && norma(v.vel) < 3) || (v.a_terra && v.pezzi_attivi() < 40); }
bool nemici(const Velivolo& a, const Velivolo& b) { return e_italiana(a.scheda().nazione) != e_italiana(b.scheda().nazione); }
}  // namespace

V3 Sortita::caduta(const Velivolo& v, const Suolo& s) {
    const int r = v.trova("rastrelliera delle bombe");
    V3 p = r >= 0 ? v.in_mondo(v.parti[S(r)].cg) : v.pos, u = v.vel;
    constexpr double DT = 1 / 40.0;
    for (int i = 0; i < 1600; ++i) {
        const V3 a = u * (-4.2e-4 * norma(u)) + V3{0, 0, -G0};
        p += u * DT + a * (0.5 * DT * DT), u += a * DT;
        if (p.z <= s.in(p.x, p.y).quota) break;
    }
    return p;
}

// ---------------------------------------------------------------- la scena

std::unique_ptr<Scena> Sortita::apri(const Orme* orme) {
    auto zz = std::make_unique<Scena>(ordine.seme * 31 + 17);
    Scena& z = *zz;
    const Teatro& te = Teatro::piave();
    const bool noi = aereo_nostro(ordine.aereo);
    z.ambienta(te), z.bersaglio = -1, z.linea = ordine.linea;
    if (ordine.tempo == DEL_GIORNO) z.dal_calendario(ordine.giorno, ordine.solare());
    else z.dal_calendario(ordine.giorno, ordine.solare(), tempo_numero(ordine.tempo));
    for (std::size_t i = 0; i < z.basi.size(); ++i)
        if (z.basi[i].campo->nome == ordine.casa) base = static_cast<int>(i);
    macchina = MacchinaAerea::di(noi), macchina.diaframma = std::clamp(static_cast<int>(std::lround(MacchinaAerea::luce(z.meteo, 2000))), 0, 5);     // regolata sul campo, per la luce di adesso
    const Base& b = z.basi[S(base)];
    Scheda s = scheda_di(ordine.aereo, ordine.giorno);
    s.appendi(ordine.carico), s.aggiunta = ordine.allestimento.aggiunta;
    const std::uint64_t seme = ordine.seme * 100;
    if (ordine.da_terra) {
        z.metti(Velivolo::costruisci(s, seme + 3), {}, 0, 0);
        posa_a_terra(z.corpi[0], b.partenza(), b.prua()), z.corpi[0].spegni_e_raffredda();
        for (int i = 0; i < 4; ++i) {
            Velivolo p = Velivolo::costruisci(s, seme + 40 + static_cast<std::uint64_t>(i));
            p.senza_equipaggio();
            const int k = z.metti(std::move(p), {}, 0, 0);
            posa_a_terra(z.corpi[S(k)], b.linea(3 + i + (i > 1)), b.campo->prua - PI / 2 + 0.03 * (i % 3 - 1)), z.corpi[S(k)].spegni_e_raffredda();
        }
    } else if (ordine.duello) {    // al suo posto nello scontro
        const auto& c = ordine.duello->chi[S(ordine.lato)];
        z.metti(Velivolo::costruisci(s, seme + 3), ordine.duello->punto + c.posto, c.prua, c.velocita > 0 ? c.velocita : s.biposto() ? 38 : 44);
        decollato_ = true;
    } else if (ordine.scenario) {
        z.metti(Velivolo::costruisci(s, seme + 3), ordine.scenario->p, ordine.scenario->prua, s.motore.rotativo ? 42 : s.doppia() ? 33 : s.biposto() ? 38 : 46);
        decollato_ = true;
    } else {                       // già in quota, due chilometri e mezzo prima della linea
        const V3 a = ordine.tappe[0].p, via = unita(V3{b.campo->x - a.x, b.campo->y - a.y, 0});
        z.metti(Velivolo::costruisci(s, seme + 3), a + via * (ordine.lavoro ? 2500 : 5200), std::atan2(-via.y, -via.x), s.motore.rotativo ? 42 : s.doppia() ? 33 : s.biposto() ? 38 : 46);
        decollato_ = true;
    }
    allestisci(z.corpi[0], corretto(ordine.allestimento, z.corpi[0].scheda(), ordine.giorno));
    if (auto& v = z.corpi[0]; v.scheda().voisin() && (ordine.compito == Compito::agente || ordine.compito == Compito::piccioni)) v.bombe = 0, v.pesa_bombe(false);      // chi porta un informatore non porta bombe
    if (ordine.da_terra) posa_a_terra(z.corpi[0], b.partenza(), b.prua()), z.corpi[0].spegni_e_raffredda();
    if (ordine.usura > 0) {        // le canne perdono un po', le bronzine hanno gioco: alla scadenza manca il 4 per cento della forza, molto dopo l'8 [S]
        Motore& mo = z.corpi[0].motore;
        Casuale kk(seme + 77);
        for (double& q : mo.salute) q = std::min(q, 1 - ordine.usura * kk.uniforme(0.02, 0.06));
        mo.usura = std::max(mo.usura, 0.02 * ordine.usura);
    }
    interi_ = z.corpi[0].pezzi_attivi();
    if (ordine.compito == Compito::pallone && ordine.allestimento.miscela == Allestimento::Nastro::regola)            // il nastro per i palloni: una incendiaria ogni tre [S]
        for (auto& a : z.corpi[0].armi) if (!a.mobile) a.cartucce = {Munizione::incendiaria, Munizione::ordinaria, Munizione::tracciante};
    // --- chi sta a terra dalla parte del nemico
    const V3 m = ordine.meta, mb = ordine.meta_b, d = norma(mb - m) > 1 ? unita(mb - m) : V3{1, 0, 0}, l{-d.y, d.x, 0};
    auto contraerea = [&](V3 p, bool nostra_, int pezzi, std::uint64_t k) {
        if (aereo_idro(ordine.aereo) && Teatro::piave().terreno(p.x, p.y) == Terreno::acqua) {      // sul golfo e sulla laguna i pezzi stanno a riva, dalla parte più vicina; se è troppo lontana, non ci sono
            bool riva = false;
            for (double r = 200; r <= 9000 && !riva; r += 200)
                for (int i = 0; i < 24 && !riva; ++i)
                    if (const V3 q = p + V3{std::cos(i * PI / 12), std::sin(i * PI / 12), 0} * r; Teatro::piave().terreno(q.x, q.y) != Terreno::acqua && Teatro::piave().terreno(q.x + 0.02 * (q.x - p.x), q.y + 0.02 * (q.y - p.y)) != Terreno::acqua) p = q, riva = true;
            if (!riva) return;
        }
        z.batterie.emplace_back(nostra_ == noi ? CK_75_27 : k % 3 == 2 ? M14_R : LFA_M5_8, z.giu(p), pezzi, seme + 80 + k);   // ognuno coi suoi pezzi
        batterie_.push_back(nostra_);
    };
    auto nido = [&](V3 p, double pr, std::uint64_t k) { z.metti_nido({p.x, p.y, 0}, !noi, pr, seme + 60 + k); };
    switch (ordine.compito) {
        case Compito::caccia: if (!ordine.duello && !ordine.scenario) contraerea(m + l * 500, true, 4, 0), contraerea(mb - l * 600, true, 4, 1); break;
        case Compito::scorta: case Compito::fotografie: contraerea(m + l * 900, false, 3, 0), contraerea((m + mb) * 0.5 - l * 1500, false, 4, 1); break;
        case Compito::pallone:
            if (ordine.duello) {       // quelli dello scontro, ognuno con le sue due batterie e le mitragliatrici attorno al verricello
                std::uint64_t k = 0;
                for (const auto& p : ordine.duello->palloni) {
                    z.metti_pallone(Pallone::alza_a(noi ? Pallone::Tipo::drachen : Pallone::Tipo::avorio, !noi, p.dove, std::min(p.quota, z.meteo.nubi > 0.8 ? z.meteo.base - 250 : 1e9), seme + 5 + k));
                    contraerea(p.dove + V3{420, 260, 0}, false, p.pezzi, k), contraerea(p.dove + V3{-380, -330, 0}, false, p.pezzi, k + 1);
                    nido(p.dove + V3{60, 45, 0}, 2.0, k + 1), nido(p.dove + V3{-55, -48, 0}, -1.0, k + 2), k += 2;
                }
                break;
            }
            z.metti_pallone(Pallone::alza_a(noi ? Pallone::Tipo::drachen : Pallone::Tipo::avorio, !noi, m, std::min(noi ? 820.0 : 760.0, z.meteo.nubi > 0.8 ? z.meteo.base - 250 : 1e9), seme + 5));
            contraerea(m + V3{420, 260, 0}, false, 3, 0), contraerea(m + V3{-380, -330, 0}, false, 3, 1);
            nido(m + V3{60, 45, 0}, 2.0, 1), nido(m + V3{-55, -48, 0}, -1.0, 2);
            break;
        case Compito::colonna: {
            const int u0 = static_cast<int>(z.uomini.size());
            Percorso via{guerra::strada(m - d * 200, mb)};           // la strada vera, con le sue curve; se la carta ci porterebbe altrove, dritti
            if (via.vuoto() || via.lungo() > 1.2 * piano(m, mb) + 500 || piano(via.a(via.metri(m)), m) > 40) via.n = {m - d * 200, mb};
            const double qui = via.metri(m);
            auto manda = [&](int k, double metri, double v) { z.manda(k, via.da(metri), v); };
            auto sulla = [&](Mezzo x, double metri) { V3 u; const V3 p = via.a(metri, &u); return z.metti_mezzo(std::move(x), p, std::atan2(u.y, u.x)); };
            if (noi) for (int i = 0; i < 3; ++i) z.schiera(Divisa::fante_au, 14, via.da(qui - 34.0 * i), seme + 5 + static_cast<std::uint64_t>(i));
            else {
                z.schiera(Divisa::fante_it, 14, via.da(qui), seme + 5), z.schiera(Divisa::fante_it, 14, via.da(qui - 92), seme + 6);
                for (int i = 0; i < 4; ++i) {
                    const int k = sulla(mezzo_di("fiat_18bl", seme + 20 + static_cast<std::uint64_t>(i), i % 2 == 0 ? 0 : i == 1 ? 2 : 1), qui - (32.0 + 14 * i));
                    z.equipaggia(k, i % 2 == 0), manda(k, qui - (32.0 + 14 * i), 1.40), mezzi_.push_back(k);
                }
                const int a = sulla(mezzo_di("fiat_15ter_sanita", seme + 31), qui - 122);      // in coda, staccata: le sezioni di sanità seguono le truppe [F]; la distanza è [S]
                z.equipaggia(a, false), manda(a, qui - 122, 1.40);
            }
            truppe_ = {u0, static_cast<int>(z.uomini.size())};
            nido(m + d * 260 + l * 26, std::atan2(-l.y, -l.x), 1);
            Percorso contro = via;                                    // le nostre vengono dalla linea: incontro a chi ci va, alle spalle di chi se ne va
            if (noi && std::abs(ordine.linea.dal(m.x, m.y)) < std::abs(ordine.linea.dal(mb.x, mb.y))) {
                contro.n = guerra::strada(m - d * 1600, mb);
                if (contro.vuoto() || contro.lungo() > 1.3 * piano(m, mb) + 2600 || piano(contro.a(contro.metri(m)), m) > 40) contro.n = {m - d * 1600, mb};
            } else std::reverse(contro.n.begin(), contro.n.end());
            const double partono = std::max(0.0, contro.metri(m) - 1700);
            for (int i = 0, n = blindate_di(ordine); i < n; ++i) {       // dalla parte italiana una apre e una chiude; le nostre vanno a trecento metri l'una dall'altra [F la distanza]
                const Percorso& v = noi ? contro : via;
                const double metri = noi ? partono + 300.0 * (n - 1 - i) : qui + (i ? -150.0 : 34.0);
                V3 u;
                const V3 p = v.a(metri, &u);
                const int k = z.metti_mezzo(mezzo_di(blindata_di(ordine.giorno), seme + 33 + static_cast<std::uint64_t>(i)), p, std::atan2(u.y, u.x));
                z.equipaggia(k), z.manda(k, v.da(metri), noi ? 0 : 1.40), blindate_.push_back(k);
            }
            break;
        }
        case Compito::campo: {
            const Scheda loro[2]{scheda_di(noi ? 1 : 0, ordine.giorno), scheda_di(noi ? 3 : 2, ordine.giorno)};
            for (std::size_t i = 0; i < z.basi.size(); ++i) {
                const auto& c = z.basi[i];
                if (piano(c.linea(5), (m + mb) * 0.5) > 60) continue;
                for (int j = 0; j < 6; ++j) {
                    Velivolo p = Velivolo::costruisci(loro[j == 1 || j == 4], seme + 40 + static_cast<std::uint64_t>(j));
                    p.senza_equipaggio();
                    const int k = z.metti(std::move(p), {}, 0, 0);
                    posa_a_terra(z.corpi[S(k)], c.linea(2 + j), c.campo->prua - PI / 2 + 0.04 * (j % 3 - 1)), z.corpi[S(k)].spegni_e_raffredda(), parcheggiati_.push_back(k), crivelli_.push_back(0);
                }
            }
            nido(m - l * 62, std::atan2(-l.y, -l.x), 1), nido(mb - l * 66, std::atan2(-l.y, -l.x), 2), contraerea(m - l * 700, false, 3, 0);
            break;
        }
        case Compito::artiglieria:
            for (int i = 0; i < 4; ++i) {
                const int k = z.metti_mezzo(mezzo_di(noi ? "cannone_8cm_m5_8" : "autocannone_75_27_ck", seme + 7 + static_cast<std::uint64_t>(i)), m + V3{14.0 * i - 21, 5.0 * (i % 2), 0}, noi ? 3.6 : 0.6);
                z.equipaggia(k), mezzi_.push_back(k);
            }
            contraerea(m + V3{-900, 500, 0}, false, 3, 0);
            break;
        case Compito::ponte:
            z.metti_ponte(Ponte::getta(m, mb, !noi));
            z.schiera(noi ? Divisa::fante_au : Divisa::fante_it, 12, m - d * 8, mb + d * 160, seme + 5);   // m è sempre la riva di chi l'ha gettata: si passa da lì verso di noi
            nido(m - d * 22 + l * 16, std::atan2(l.y, l.x), 1), nido(mb + d * 24 - l * 15, std::atan2(-l.y, -l.x), 2);
            contraerea(m - d * 1400, false, 3, 0);
            break;
        case Compito::sommergibile: {
            Casuale k(seme * 31 + 9);
            static constexpr const char* N[]{"F 14", "F 12", "F 7", "F 10", "F 18", "F 5"};
            V3 dove = m + (mb - m) * k.uniforme(0.25, 0.85) + l * k.uniforme(-1300, 1300);
            if (piano(dove, z.corpi[0].pos) < 4200) dove = m + mb - dove;      // non sotto il naso appena si comincia
            z.sommergibili.push_back(Sommergibile::in_agguato(dove, k.uniforme(0, 2 * PI), !noi, N[k.prossimo() % std::size(N)], seme + 11));
            break;
        }
        case Compito::bombardamento:
            contraerea((m + mb) * 0.5 + l * 620, false, 3, 0), nido((m + mb) * 0.5 - l * 130, std::atan2(-l.y, -l.x), 1);
            break;
        default: break;              // i voli per il servizio informazioni: spie.cpp
    }
    auto& occupati = occupati_;
    occupati = {m, mb, (m + mb) * 0.5};
    if (ordine.compito == Compito::fotografie || ordine.compito == Compito::scorta || ordine.compito == Compito::caccia || ordine.compito == Compito::bombardamento) occupati.clear();      // qui si va proprio a cercarle
    for (const auto& q : z.batterie) occupati.push_back(q.pos);
    if (ordine.scenario) prepara_a_terra(z);
    else if (fronte && !ordine.duello && fronte->giorno() == ordine.giorno) {
        z.popola(fronte->retrovie(ordine.giorno), occupati);
        z.guerra(fronte->tiri(), guerra::convogli(fronte->terra(), ordine.giorno, fronte->seme()));
    } else z.popola(ordine.giorno, occupati);
    if (fronte && !ordine.scenario && !ordine.duello && fronte->giorno() == ordine.giorno)          // gli altri ponti gettati quel giorno; quelli già spezzati, com'erano rimasti
        for (std::size_t i = 0; i < passaggi().size(); ++i) {
            const Passerella& p = passaggi()[i];
            const double ora = z.ora();
            if (!guerra::aperta(fronte->terra(), static_cast<int>(i), ordine.giorno) || !p.gettata(ordine.giorno, ora) || norma(p.b - p.a) < 20) continue;
            if (ordine.compito == Compito::ponte && piano(p.p, (m + mb) * 0.5) < 600) continue;
            Ponte k = Ponte::getta(p.a, p.b, p.nostro);
            if (!guerra::su(fronte->terra(), static_cast<int>(i), ordine.giorno, ora))
                for (std::size_t j = 0; j < k.c.size(); ++j)
                    if (const double q = static_cast<double>(j) / static_cast<double>(k.c.size()); q > 0.30 && q < 0.72) k.c[j].sano = 0, k.c[j].via = -100, k.c[j].scarto = V3{-k.asse().y, k.asse().x, 0} * (1.0 + 0.7 * static_cast<double>(j % 3));
            z.metti_ponte(std::move(k));
        }
    if (ordine.compito == Compito::bombardamento)
        for (std::size_t i = 0; i < z.retrovie.size(); ++i) if (z.retrovie[i].nostra != noi && !z.retrovie[i].finta && z.retrovie[i].tipo != Retro::convoglio && piano(z.retrovie[i].p, (m + mb) * 0.5) < 3) retro_ = static_cast<int>(i);
    if (ordine.compito == Compito::bombardamento && retro_ < 0)      // un ordine scritto senza guardare il fronte: quello che la carta mette lì, lo si trova
        for (const auto& r : retrovie_del(Teatro::piave(), ordine.giorno)) if (r.nostra != noi && !r.finta && piano(r.p, (m + mb) * 0.5) < 3) { retro_ = static_cast<int>(z.retrovie.size()), z.retrovie.push_back(r); break; }
    if (orme) {
        orme->stendi(z);
        for (auto& r : z.retrovie) if (r.montata) r.gia = r.fuori();      // quello che era già rotto non è opera di oggi
        for (const auto& c : z.basi) if (piano(c.linea(5), (m + mb) * 0.5) < 60) gia_tele_ = tele_a_terra(c);
    }
    gia_rotti_.clear();
    for (const auto& k : z.ponti) gia_rotti_.push_back(k.rotte());
    if (ordine.compito == Compito::ponte && !z.ponti.empty()) gia_campate_ = z.ponti[0].rotte();
    prepara_spie(z);
    // --- chi volerà
    const int lv = ordine.avversari;
    const int quanti = lv == 0 ? 0 : lv == 1 ? 1 : aereo_biposto(ordine.aereo) ? (lv == 3 ? 2 : 1) : 2;
    const double brav = lv == 1 ? 0.22 : lv == 2 ? 0.55 : 0.90;
    if (z.notte() ? lv == 3 && ordine.compito != Compito::caccia : quanti > 0) ondate_.push_back({ordine.compito == Compito::caccia ? 4200.0 : ordine.compito == Compito::scorta ? 1e9 : 3600.0, ordine.tappe[S(ordine.lavoro)].p, z.notte() ? 1 : quanti, brav});      // di notte i caccia quasi non volano: la prima vittoria notturna italiana è del 24 luglio 1918 [F WE-77]
    if (ordine.pattuglia.altri > 1) for (auto& o : ondate_) o.quanti = std::min(4, o.quanti + ordine.pattuglia.altri / 2);      // più si è, più se ne incontrano
    schiera_ = ordine.pattuglia.schiera;
    if (!ordine.pittura.empty()) z.corpi[0].pittura = ordine.pittura;
    if (ordine.da_terra) avieri.schiera(z, 0, base, seme + 77);
    prepara_notte(z);
    if (ordine.duello) prepara_duello(z);
    if (ordine.scenario) prepara_missione(z);
    comincia_ = z.ora();
    if (fronte) prepara_attorno(z);
    if (!aereo_da_caccia(ordine.aereo)) ordine.pattuglia = {};
    if (!ordine.da_terra && ordine.pattuglia.posto != Pattuglia::Posto::nessuno) raduna(z);
    for (int g = 0; g < 90; ++g) avieri.passo(z, 1 / 60.0), z.avanza(1 / 60.0);
    spia_.casa = noi ? -2.4 : 0.6;
    if (!ordine.duello) spia_.nervi = 0.8, duello_.bravura = 0.7, duello_.casa = spia_.casa;
    conta(z);
    return zz;
}

Sortita::Volante& Sortita::metti_volante(Scena& z, int aereo, V3 pos, double prua, Ruolo_ r, double bravura) {
    Scheda s = scheda_di(aereo, ordine.giorno);
    s.aggiunta = s.arma_in_piu() ? (ordine.seme + chi_.size()) % 5 == 0 : (ordine.seme + chi_.size()) % 2;      // il treppiede dell'SP.3: metà degli esemplari fotografati ce l'ha; la Lewis sul Nieuport 27, pochi [S]
    const double tetto = z.meteo.nubi > 0.8 ? z.meteo.base - 100 : 1e9;
    pos.z = std::min(pos.z, tetto);
    Volante k;
    k.corpo = z.metti(Velivolo::costruisci(s, ordine.seme * 100 + 300 + static_cast<std::uint64_t>(chi_.size())), pos, prua, s.doppia() ? 33 : s.biposto() ? 38 : 44);
    k.nostro = aereo_nostro(aereo) == aereo_nostro(ordine.aereo), k.ruolo = r;
    const bool italiano = aereo_nostro(aereo);
    k.a.bravura = bravura, k.a.prudenza = bravura > 0.8 ? 0.35 : 0.5, k.a.casa = italiano ? -2.4 : 0.6, k.r.casa = k.a.casa, k.r.nervi = 0.35 + 0.3 * bravura, k.m.bravura = k.m2.bravura = 0.25 + 0.3 * bravura, k.m2.posto = 2;
    if (r == Ruolo_::caccia) k.a.pazienza = z.caso.uniforme(100, 190) * (0.45 + 0.55 * liscio(0.2, 0.55, bravura));   // un novellino fa una passata o due e se ne torna
    k.p.quota = pos.z, k.p.prua = prua, k.nato = z.t, k.occhi = 0.35 + 0.5 * bravura;
    chi_.push_back(std::move(k));
    return chi_.back();
}

void Sortita::metti_nemici(Scena& z, Ondata& o) {
    o.fatta = true;
    const auto& v = z.corpi[0];
    const bool noi = aereo_nostro(ordine.aereo);
    // arrivano da casa loro, più alti: chi difende sa da che parte guardare
    const V3 centro = ordine.compito == Compito::scorta && amico_ >= 0 ? z.corpi[S(chi_[S(amico_)].corpo)].pos : v.pos;
    const double g = (noi ? 0.75 : -2.4) + z.caso.uniforme(-0.55, 0.55);
    const V3 da = centro + V3{std::cos(g), std::sin(g), 0} * z.caso.uniforme(3000, 3500);
    const double quota = std::max(centro.z, 700.0) + z.caso.uniforme(180, 420);
    int primo = -1;
    std::vector<int> nomi;
    const int tipo = caccia_di(!noi, ordine, static_cast<int>(&o - ondate_.data()));
    if (fronte) nomi = fronte->chiama(!noi, file_di(tipo), o.quanti, da, z.ora(), o.bravura, z.caso);
    for (int i = 0; i < o.quanti; ++i) {
        const V3 p = da + V3{-std::sin(g), std::cos(g), 0} * (90.0 * i) + V3{std::cos(g), std::sin(g), 0} * (70.0 * i);
        metti_volante(z, tipo, {p.x, p.y, quota + 30 * i}, std::atan2(centro.y - p.y, centro.x - p.x), Ruolo_::caccia, std::max(0.15, o.bravura - 0.22 * i));
        auto& k = chi_.back();
        if (i == 0) primo = k.corpo; else k.capo = primo;         // il più bravo è davanti, e gli altri guardano lui
        k.cerca = centro, k.ha_cerca = true, k.visto = z.t;       // li hanno mandati qui: sanno da che parte guardare, il resto lo fanno gli occhi
        if (S(i) < nomi.size()) veste(k, nomi[S(i)], -1, z);
    }
    dillo((o.quanti > 1 ? f("%.0f caccia nemici", o.quanti) : std::string("un caccia nemico")) + " a " + rosa(da - centro) + ", più in alto");
}

// ---------------------------------------------------------------- chi vola attorno a noi

// Chi si attacca: solo chi si è visto, coi propri occhi o perché il capo batte le ali. Perso di vista, ci si ricorda dov'era per venti secondi
int Sortita::cerca_preda(Scena& z, Volante& k) const {
    const auto& io = z.corpi[S(k.corpo)];
    if ((k.che == Impiego::bombardamento || k.che == Impiego::assalto) && k.ruolo == Ruolo_::pattuglia && io.scheda().biposto()) return -1;      // un biposto con le bombe non va a caccia: tira dritto, e spara chi siede dietro
    int m = -1;
    double d = 6500;
    if (k.indicata >= 0 && z.t < k.fino_a)             // gliel'hanno indicato: quello, finché vola
        if (const auto& c = z.corpi[S(k.indicata)]; !c.lontano && c.comandabile() && !c.a_terra && norma(c.pos - io.pos) < 6500) return k.indicata;
    // Chi ha un compito non insegue fino al mare: uno che scappa, già lontano dal posto dell'ordine, si lascia andare
    auto non_vale_la_corsa = [&](const Velivolo& c, int i) {
        if (k.uscita >= 0 || ordine.duello || ordine.scenario) return false;
        const V3 r = c.pos - io.pos;
        const double l = norma(r), via = piano(c.pos, ordine.meta);
        if (l < 300 || via < 9000 || punto(r, c.vel) < 0.5 * l * norma(c.vel)) return false;      // a portata di tiro, vicino al posto, o non se ne sta andando
        return via > 15000 || std::any_of(chi_.begin(), chi_.end(), [&](const Volante& a) { return a.corpo == i && a.a.fa == Avversario::Fa::rientra; });
    };
    auto prova = [&](int i, double peso) {
        const auto& c = z.corpi[S(i)];
        if (i == k.risparmiato && (battuto(c, 400) || norma(c.pos - io.pos) > 700)) return;        // l'ha lasciato andare: se si riprende e gli torna sotto è un'altra cosa
        if (c.lontano || !c.comandabile() || c.a_terra || z.alto(c.pos) < 25 || !nemici(io, c) || (i == k.rifiutata && z.t < k.fino_a && norma(c.pos - io.pos) > 380)) return;
        if (non_vale_la_corsa(c, i)) return;
        const double q = norma(c.pos - io.pos) * peso * (i == k.preda ? 0.65 : 1.0);
        if (q >= d) return;
        // una stella Very chiama i suoi, e dice anche agli altri dove si è
        const bool tradito = std::any_of(z.stelle.begin(), z.stelle.end(), [&](const Scena::Stella& w) {
            const V3 r = w.p - io.pos;
            return w.chi == c.numero && w.arde() > 0.3 && norma(r) < 2200 + 2800 * k.occhi && punto(unita(r), io.q.ruota({1, 0, 0})) > -0.4 && !(z.amb.meteo && z.meteo.velo(io.pos, w.p) > 0.6);
        });
        if (tradito || avvista(io, c, k.occhi, z)) { if (i == k.preda) k.visto = z.t; }
        else if (i != k.preda || z.t - k.visto > 20) return;
        d = q, m = i;
    };
    prova(0, !k.nostro && norma(z.corpi[0].pos - io.pos) < 650 ? 0.45 : 1.0);   // chi si mette in mezzo se li tira addosso
    for (const auto& a : chi_) {       // un caccia vicino viene prima di tutto: è lui che spara
        const double vicino = norma(z.corpi[S(a.corpo)].pos - io.pos);
        prova(a.corpo, a.ruolo == Ruolo_::ricognitore ? (k.nostro ? 0.9 : 0.55) : vicino < 700 ? 0.45 : k.nostro ? 1.0 : 1.3);
    }
    if (m < 0 && k.ruolo == Ruolo_::gregario)          // il capo ha visto qualcuno: si guarda dove guarda lui
        for (const auto& a : chi_) if (a.corpo == k.capo && a.preda >= 0 && a.combattuto) m = a.preda;
    if (m >= 0 && m != k.preda) k.visto = z.t;
    return m;
}

Comandi Sortita::segue(const Scena& z, Volante& k, const Velivolo& io, const Velivolo& capo, V3 scarto) const {
    const double p = std::atan2(capo.vel.y, capo.vel.x);
    const V3 av{std::cos(p), std::sin(p), 0}, si{-av.y, av.x, 0}, posto = capo.pos + av * scarto.x + si * scarto.y + V3{0, 0, scarto.z}, r = posto - io.pos;
    const double lungo = punto(r, av), storto = punto(r, si);
    k.p.quota = posto.z;
    if (norma(r) > 700) k.p.prua = std::atan2(r.y, r.x), k.p.velocita = 60;
    else k.p.prua = p + std::clamp(storto * 0.006, -0.6, 0.6), k.p.velocita = std::clamp(capo.velocita + lungo * 0.06, 0.62 * io.scheda().storia.vmax_kmh / 3.6, 60.0);
    // Nessuno addosso a nessuno: chi sta per arrivare a una quarantina di metri da un amico si allarga, e chi è più alto resta più alto
    for (const auto& c : z.corpi) {
        if (&c == &io || c.lontano || c.a_terra || !c.pilota.presente || nemici(io, c)) continue;
        const V3 d = c.pos - io.pos, w = c.vel - io.vel;
        if (norma(d) > 260) continue;
        const double t = std::clamp(-punto(d, w) / std::max(1.0, punto(w, w)), 0.0, 5.0), l = norma(d + w * t);
        if (l > 42) continue;
        const double quanto = std::clamp((42 - l) / 25, 0.0, 1.0), lato = punto(d, si);
        k.p.quota = io.pos.z + ((std::abs(d.z) > 1 ? d.z < 0 : &io > &c) ? 45 : -45) * quanto;
        k.p.prua += (lato > 0 ? -0.35 : 0.35) * quanto;
        if (punto(d, av) > 0) k.p.velocita = std::min(k.p.velocita, capo.velocita - 5 * quanto);       // chi è dietro rallenta
    }
    return k.p.comanda(io);
}

// Il grado di difficoltà tocca chi sta di là, una volta sola, appena entra in scena. Il suo aereo e la nostra aria restano quelli
void Sortita::fa_gli_sconti(Scena& z) {
    const double n = ordine.regole.nemici, c = ordine.regole.cannoni;
    for (auto& k : chi_) {
        if (k.scontato) continue;
        k.scontato = true;
        if (k.nostro || n == 1) continue;
        auto meno = [&](double& b) { if (b >= 0) b = std::clamp(b * n, 0.05, 1.0); };
        meno(k.a.bravura), meno(k.a.tempra.mira), meno(k.a.tempra.guida), meno(k.a.tempra.occhi), meno(k.m.bravura), meno(k.m2.bravura), meno(k.occhi);
    }
    for (; sconti_fuoco_ < z.batterie.size() && sconti_fuoco_ < batterie_.size(); ++sconti_fuoco_)
        if (auto& b = z.batterie[sconti_fuoco_]; !batterie_[sconti_fuoco_] && c != 1) b.err_mira /= c, b.err_quota /= c, b.err_velocita /= c, b.err_rotta /= c, b.err_spoletta /= std::sqrt(c), b.ritardo /= std::sqrt(c);
    for (; sconti_nidi_ < z.nidi.size(); ++sconti_nidi_)
        if (auto& q = z.nidi[sconti_nidi_]; q.nostro != aereo_nostro(ordine.aereo)) q.imprecisa = 1 / c;
    if (!aereo_nostro(ordine.aereo)) for (const int k : blindate_) z.mezzi[S(k)].imprecisa = 1 / c;
}

void Sortita::comanda(Scena& z) {
    fa_gli_sconti(z);
    auto& io = z.corpi[0];
    if (io.scheda().biposto() && agente == Agente::nessuno) dietro_.passo(io, z);      // un informatore non tocca l'arma
    if (io.scheda().grande()) poppa_.posto = 2, poppa_.passo(io, z);
    if (const bool leva = io.comandi.bombe; leva_diversa(z) || leva_giu_) {
        io.comandi.bombe = false;
        if (leva && !leva_giu_) tira_la_leva(z);
        leva_giu_ = leva;
    }
    pensa_squadre(z);
    struct Alla_fine { Sortita& s; Scena& z; ~Alla_fine() { s.dondola(z); } } alla_fine{*this, z};
    for (auto& k : chi_) {
        auto& v = z.corpi[S(k.corpo)];
        if (v.lontano) continue;
        if (v.scheda().biposto()) k.m.passo(v, z);
        if (v.scheda().grande()) k.m2.passo(v, z);
        struct Chi_spara_dietro {          // chi pilota scrive i suoi comandi da capo: l'arma dell'altro resta dov'era
            Velivolo& v;
            const Comandi c;
            ~Chi_spara_dietro() { if (v.scheda().biposto()) v.comandi.mira = c.mira, v.comandi.fuoco_dietro = c.fuoco_dietro, v.comandi.mira_poppa = c.mira_poppa, v.comandi.fuoco_poppa = c.fuoco_poppa; }
        } chi_spara_dietro{v, v.comandi};
        if (z.t > k.scelta) {
            const int prima = k.preda;
            const bool bada = prima >= 0 && k.a.guarda_la_fine() && !z.corpi[S(prima)].lontano;      // sta ancora guardando come va a finire
            if (prima >= 0 && !bada && k.a.sentenza != Sentenza::nessuna) k.risparmiato = prima;
            k.scelta = z.t + (bada ? 0.25 : 1.0);
            if (!bada) k.preda = cerca_preda(z, k);
            if (k.preda >= 0 && k.preda != prima && k.uscita >= 0 && k.ruolo == Ruolo_::pattuglia && !conviene(z, k, k.preda)) k.rifiutata = k.preda, k.fino_a = z.t + 45, k.preda = -1;
            k.vuoto = k.preda < 0 && !k.ha_cerca ? k.vuoto + 1 : 0;
            if (k.preda >= 0) k.ha_cerca = false;
        }
        const bool si_volta = k.ruolo == Ruolo_::ricognitore && v.scheda().fusoliera.stile == "bristol" && k.preda >= 0 && v.bombe == 0 && v.comandabile() && k.a.fa != Avversario::Fa::rientra && k.a.fa != Avversario::Fa::spegne && k.a.fa != Avversario::Fa::atterra &&
                              norma(z.corpi[S(k.preda)].pos - v.pos) < (k.combattuto ? 1500 : 800);      // il Bristol non scappa come gli altri biposto: attacca [F, dossier 58; le distanze sono S]
        if (si_volta) k.combattuto = true;
        if (k.ruolo == Ruolo_::ricognitore && !si_volta) {
            v.comandi = k.r.comanda(v, z, k.m2.bersaglio >= 0 ? k.m2.bersaglio : k.m.bersaglio);
            if (k.corpo == spia_corpo_ && v.bombe > 0 && caccia_notturna(ordine))        // una alla volta, da quando sotto la croce c'è il paese
                v.comandi.bombe = v.comandabile() && std::fmod(z.t, 0.9) < 0.45 && piano(caduta(v, *z.amb.suolo), (ordine.meta + ordine.meta_b) * 0.5) < 420;
            continue;
        }
        if (k.a.impegnato() && v.comandabile()) {           // a mezzo looping non si torna in formazione
            v.comandi = k.a.comanda(v, z.corpi[S(std::max(0, k.preda))], z), k.al_posto = false;
            continue;
        }
        if (k.al_posto = k.posto > 0 && !k.guida && tiene_il_posto(z, k, v); k.al_posto) continue;
        if (k.posto == 0 && fa_la_sua_parte(z, k, v)) continue;
        if (k.guida && (k.preda < 0 || norma(z.corpi[S(k.preda)].pos - v.pos) > (ordine.compito == Compito::scorta ? 1900 : 4200) || k.aspetta) && k.a.fa != Avversario::Fa::spegne && k.a.fa != Avversario::Fa::atterra && k.a.fa != Avversario::Fa::inerte) {
            guida_il_capo(z, k, v);
            continue;
        }
        const bool molla = k.a.fa == Avversario::Fa::rientra || k.a.fa == Avversario::Fa::spegne || k.a.fa == Avversario::Fa::atterra || k.a.fa == Avversario::Fa::inerte;
        const double d = k.preda < 0 ? 1e9 : norma(z.corpi[S(k.preda)].pos - v.pos);
        if (d < 1000) k.combattuto = true;
        if (k.ruolo == Ruolo_::gregario && k.posto == 0 && !molla && d > (k.persona < 0 ? 1500.0 : 2300 - 1500 * k.disciplina)) {   // resta col capo finché non c'è da combattere, e non combatte lontano da lui. Chi è indisciplinato parte prima
            const Velivolo& capo = z.corpi[S(k.capo >= 0 ? k.capo : capo_ >= 0 ? capo_ : 0)];
            if (capo.lontano || capo.a_terra || !capo.comandabile()) k.p.prua = k.a.casa, k.p.quota = std::max(400.0, v.pos.z), k.p.velocita = 45, v.comandi = k.p.comanda(v);
            else v.comandi = segue(z, k, v, capo, {-45, k.corpo % 2 ? 55.0 : -55.0, 35});
            v.comandi.fuoco = false;
        } else if (molla || d < 1700) {
            v.comandi = k.a.comanda(v, z.corpi[S(std::max(0, k.preda))], z);
            if (v.comandi.fuoco && amico_davanti(z, v)) v.comandi.fuoco = false;
        }
        else {                     // si avvicina, tenendosi alto; se non c'è nessuno torna a casa
            if (k.preda >= 0) {
                const auto& p = z.corpi[S(k.preda)];
                const V3 r = p.pos + p.vel * std::min(12.0, d / 90) - v.pos;
                k.p.prua = std::atan2(r.y, r.x), k.p.quota = p.pos.z + std::min(220.0, d * 0.10) * (1 + 1.6 * k.a.maniera.alto), k.p.velocita = 60;
                if (k.a.apposta(v, p, z)) k.p.prua = std::atan2(k.a.posta.y - v.pos.y, k.a.posta.x - v.pos.x), k.p.quota = k.a.posta.z;
            } else if (k.ruolo == Ruolo_::pattuglia) {
                in_rotta(z, k, v);
                continue;
            } else if (k.ha_cerca) {     // va dove gli hanno detto; poi gira attorno ancora un minuto e mezzo
                const V3 r = k.cerca - v.pos;
                if (std::hypot(r.x, r.y) > 700 && k.giri == 0) k.p.prua = std::atan2(r.y, r.x);
                else if (k.giri += PASSO; k.giri < 90) k.p.prua += 0.10 * PASSO;
                else k.ha_cerca = false;
                k.p.quota = std::max(700.0, k.cerca.z + 250), k.p.velocita = 60;
            } else k.p.prua = k.a.casa, k.p.quota = std::max(500.0, v.pos.z), k.p.velocita = 44;
            v.comandi = k.p.comanda(v), v.comandi.fuoco = false;
        }
    }
}

// Con uno dei suoi davanti al muso non si spara
bool Sortita::amico_davanti(const Scena& z, const Velivolo& io) const {
    const V3 a = io.q.ruota({1, 0, 0});
    return std::any_of(z.corpi.begin(), z.corpi.end(), [&](const Velivolo& c) {
        if (&c == &io || c.lontano || !c.pilota.presente || nemici(io, c)) return false;
        const V3 r = c.pos - io.pos;
        const double l = punto(r, a);
        return l > 0 && l < 420 && norma(r - a * l) < 7 + 0.02 * l;
    });
}

// ---------------------------------------------------------------- che cosa si sta facendo

double Sortita::chiaro_sul_mare(const Scena& z) { return std::min(1.0, z.meteo.visibile_a(std::max(200.0, z.corpi[0].pos.z)) / 9000) * (z.notte() ? 0.2 : 1.0); }
bool Sortita::ci_vede(const Scena& z) const {
    const auto& v = z.corpi[0];
    const Pilota& u = aereo_solitario(ordine.aereo) ? v.pilota : v.osservatore;      // chi vola da solo guarda da sé
    return u.presente && u.vivo && u.coscienza > 0.5 && z.meteo.velo(v.pos, z.giu(v.pos)) < 0.7;
}

void Sortita::compi(std::string titolo, std::string testo, Azione a) {
    if (!compiuto_) compiuto_ = true, fatto_ = 1;
    fatti.push_back({a, 3, std::move(titolo), std::move(testo)});
}

double Sortita::lungo_la_striscia(V3 p, double* storto) const {
    const V3 t = ordine.meta_b - ordine.meta, d = unita(t);
    if (storto) *storto = punto(p - ordine.meta, V3{-d.y, d.x, 0});
    return punto(p - ordine.meta, d) / std::max(1.0, norma(t));
}

double Sortita::coperta(int volte) const {      // la striscia e duecento metri per parte
    const V3 t = ordine.meta_b - ordine.meta, d = unita(t), l{-d.y, d.x, 0};
    int si = 0, tutti = 0;
    for (int i = 0; i <= 42; ++i)
        for (int j = -2; j <= 2; ++j) {
            V3 q = ordine.meta + t * (i / 42.0) + l * (100.0 * j);
            int n = 0;
            for (const auto& x : lastre) if (x.buona() && (q.z = x.suolo, x.vede(q)) && ++n >= volte) break;
            si += n >= volte, ++tutti;
        }
    return static_cast<double>(si) / tutti;
}

double Sortita::angolo_di_caduta(double alta, double vel) {
    double x = 0, z = alta, u = vel, w = 0;
    constexpr double DT = 1 / 40.0;
    for (int i = 0; i < 1600 && z > 0; ++i) {
        const double r = 4.2e-4 * std::hypot(u, w);
        x += u * DT, z += w * DT, u -= r * u * DT, w -= (G0 + r * w) * DT;
    }
    return std::atan2(x, std::max(10.0, alta));
}

void Sortita::sviluppa(Lastra& l, Scena& z) {   // la lastra è in cassetta
    const int prima = static_cast<int>(lastre.size());
    l.posto = ordine.compito == Compito::segnali ? std::min(prima, LASTRE - 1) : std::clamp(static_cast<int>(lungo_la_striscia(l.p) * LASTRE), 0, LASTRE - 1);
    lastre.push_back(l);
    if (prima == 0) fatti.push_back({Azione::lastra, 2, "La prima lastra", ordine.luogo});
    (void)z;
}

// Chi gioca ha la macchina in mano: scatta quando vuole, e la lastra è quella che è
bool Sortita::scatta(Scena& z) {
    const auto& v = z.corpi[0];
    if (!fotografico() || !v.scheda().biposto() || !v.osservatore.vivo || v.osservatore.coscienza < 0.3) return false;
    Lastra l;
    if (!macchina.scatta(l, v, z.meteo, z.t, z.terra(v.pos.x, v.pos.y))) return false;
    mani_mie_ = true, sviluppa(l, z);
    if (ordine.compito == Compito::segnali) return true;       // che cosa c'è sopra lo guarda legge_i_teli()
    fatto_ = std::min(1.0, coperta() / COPERTA);
    if (!compiuto_ && fatto_ >= 1) compi("La striscia è coperta", f("%.0f lastre, ", static_cast<double>(lastre.size())) + ordine.luogo, Azione::lastra);
    return true;
}

void Sortita::fotografa(Scena& z) {
    const auto& v = z.corpi[0];
    if (ordine.compito == Compito::segnali) {   // un prato solo: si scatta quando sta sotto
        const Assetto q = assetto_di(v.q);
        if (a_mano || macchina.finita() || compiuto_ || z.t < sveglia_ || !ci_vede(z) || piano(v.pos, ordine.meta) > 0.20 * z.alto(v.pos) || std::abs(q.rollio) > 0.16 || std::abs(q.beccheggio) > 0.19 || norma(v.w) > 0.16) return;
        Lastra nuova;
        sveglia_ = z.t + 2.2;
        if (macchina.scatta(nuova, v, z.meteo, z.t, z.terra(v.pos.x, v.pos.y))) sviluppa(nuova, z);
        return;
    }
    if (a_mano) {                               // il pilota tiene la rotta, e lo dice
        double storto = 0;
        const double u = lungo_la_striscia(v.pos, &storto);
        const bool dentro = u > -0.06 && u < 1.03 && std::abs(storto) < 420;
        if (dentro != (passaggio_ != 0)) {
            passaggio_ = dentro;
            if (dentro) dillo("il pilota: «siamo sulla striscia. Tengo la rotta»");
            else if (macchina.finita()) a_casa = true, dillo("il pilota: «lastre finite? Allora a casa»");
            else if (compiuto_) a_casa = true, dillo("il pilota: «fine della striscia. Ci basta: si torna»");
            else if (u > 0.9) dillo("il pilota: «fine della striscia. Giro e la rifacciamo»");
        }
        return;
    }
    const V3 a = ordine.meta, d = unita(ordine.meta_b - a), l{-d.y, d.x, 0}, r = v.pos - a;
    const double lungo = punto(r, d), storto = punto(r, l), tratto = norma(ordine.meta_b - a) / LASTRE;
    const int i = static_cast<int>(std::floor(lungo / tratto));
    if (i < 0 || i >= LASTRE || std::abs(storto) > 420 || prese_[S(i)] || z.t < sveglia_) return;
    const Assetto q = assetto_di(v.q);
    const bool basso = z.alto(v.pos) < std::min(550.0, 0.85 * ordine.tappe[S(ordine.lavoro)].p.z), mosso = std::abs(q.rollio) > 0.16 || std::abs(q.beccheggio) > 0.19 || norma(v.w) > 0.16;
    if (!ci_vede(z)) {
        if (z.t - avviso_ > 20) avviso_ = z.t, dillo(v.osservatore.vivo || aereo_solitario(ordine.aereo) ? "dentro le nubi la macchina non vede niente" : "l'osservatore non risponde");
        return;
    }
    if (basso || mosso) {
        if (z.t - avviso_ > 9) avviso_ = z.t, aereo_solitario(ordine.aereo) ? dillo(basso ? "troppo basso per le lastre: su" : "ali in piano, o le lastre vengono mosse") : osservatore(basso ? "siamo troppo bassi, sali!" : "tienila in piano, viene mossa!");
        return;
    }
    // una nube che entra nel quadro: si aspetta che passi, finché la striscia lo permette [S]
    int sgombri = 0;
    for (int k = 0; k < 9; ++k) {
        const V3 giu = z.giu(v.pos + (d * (k / 3 - 1) + l * (k % 3 - 1)) * (0.18 * z.alto(v.pos)));
        sgombri += z.meteo.nube_fra(v.pos, giu) < 6;
    }
    if (sgombri < 6) return;
    prese_[S(i)] = true, sveglia_ = z.t + 2.2;
    Lastra nuova;                               // la scatta lui, al momento buono
    if (!macchina.scatta(nuova, v, z.meteo, z.t, z.terra(v.pos.x, v.pos.y))) return;
    nuova.posto = i, lastre.push_back(nuova);
    const int n = static_cast<int>(lastre.size());
    fatto_ = std::max(fatto_, std::min(1.0, static_cast<double>(n) / BASTANO));
    if (n == 1) fatti.push_back({Azione::lastra, 2, "La prima lastra", ordine.luogo}), osservatore("comincio: dritta così");
    if (n == LASTRE) osservatore("dodici su dodici: a casa!");
    else if (n > 1) osservatore(f("%.0f…", n));
    if (n >= BASTANO && !compiuto_) compi("Le lastre ci sono", f("%.0f metri, ", v.pos.z) + ordine.luogo, Azione::lastra);
    if (n == LASTRE) a_casa = true;
}

void Sortita::tira(Scena& z) {
    const auto& v = z.corpi[0];
    const V3 b = ordine.meta;
    const V3 giu = v.q.inversa(b - v.pos);
    const bool vede = ci_vede(z) && piano(v.pos, b) < 3300 && z.alto(v.pos) > 350 && giu.z < 0.15 * norma(giu);   // il bersaglio sotto l'orizzonte, non coperto dalla pancia
    if (!in_postazione_ && vede) {
        in_postazione_ = true, prossimo_tiro_ = z.t + 9;
        const double g = z.caso.uniforme(0, 2 * PI), r = z.caso.uniforme(240, 340);
        errore_ = {r * std::cos(g), r * std::sin(g), 0};
        osservatore("la vedo. Trasmetto: pronti al tiro");
    }
    for (std::size_t i = 0; i < tiri_.size();) {
        if (z.t < tiri_[i].cade) { ++i; continue; }
        const Tiro t = tiri_[i];
        tiri_.erase(tiri_.begin() + static_cast<std::ptrdiff_t>(i));
        z.granata(t.dove, 5.5);                                          // un 149, non lontano [S]
        if (t.efficacia) continue;
        const double e = norma(errore_);
        if (!vede) {
            if (z.t - avviso_ > 12) avviso_ = z.t, osservatore("non l'ho visto cadere: portami in vista"), prossimo_tiro_ = z.t + 14;
        } else if (e < 42) {
            osservatore("sul bersaglio! Efficacia!"), salve_ = 1, prossimo_tiro_ = z.t + 14;
            fatti.push_back({Azione::tiro, 2, "Tiro centrato", f("al colpo numero %.0f", corretti_ + 1)});
        } else {
            osservatore("ore " + std::to_string(ora_di(errore_)) + f(", %.0f metri. Correggo", std::round(e / 10) * 10));
            ++corretti_, prossimo_tiro_ = z.t + z.caso.uniforme(15, 20);
            const double g = z.caso.uniforme(0, 2 * PI), r = z.caso.uniforme(6, 26);
            errore_ = errore_ * z.caso.uniforme(0.22, 0.40) + V3{r * std::cos(g), r * std::sin(g), 0};
        }
        fatto_ = std::max(fatto_, salve_ ? 0.6 : std::min(0.5, 0.15 * corretti_));
    }
    if (in_postazione_ && prossimo_tiro_ > 0 && z.t > prossimo_tiro_ && tiri_.empty()) {
        if (salve_ == 0) {
            if (!vede) { if (z.t - avviso_ > 15) avviso_ = z.t, osservatore("non vedo più la batteria"); return; }
            tiri_.push_back({z.t + 11, {b.x + errore_.x, b.y + errore_.y, 0}, false}), prossimo_tiro_ = -1, dillo("teli a terra: il colpo è partito");
        } else if (salve_ <= 3) {
            for (int i = 0; i < 6; ++i) {
                const double g = z.caso.uniforme(0, 2 * PI), r = 34 * std::sqrt(z.caso.uniforme());
                tiri_.push_back({z.t + 11 + 0.5 * i + z.caso.uniforme(0, 0.4), {b.x + 0.4 * errore_.x + r * std::cos(g), b.y + 0.4 * errore_.y + r * std::sin(g), 0}, true});
            }
            ++salve_, prossimo_tiro_ = z.t + 17;
        } else prossimo_tiro_ = -1, compi("Batteria ridotta al silenzio", ordine.luogo, Azione::tiro), osservatore("tace. Basta così, a casa!"), a_casa = true;
    }
}

// Chi spara sulla croce rossa se lo sente dire subito, e poi lo ritrova scritto. Processi ad aviatori per questo non ne abbiamo trovati: resta nel rapporto, e in mensa nessuno ne parla [dossier 32]
void Sortita::guarda_croci(const Scena& z) {
    const int io = z.corpi[0].numero;
    int p = 0, b = 0;
    bool mezzo = false, casa = false;
    for (const auto& c : z.croci) if (c.chi == io) p += c.pallottole, b += c.bombe, (c.mezzo ? mezzo : casa) = true;
    croce_pallottole_ = p, croce_bombe_ = b, croce_mezzo_ = mezzo, croce_casa_ = casa;
    if (croce_ || (p < 3 && !b)) return;         // una pallottola persa può capitare a tutti
    croce_ = true, dillo("quella è una croce rossa!");
    fatti.push_back({Azione::bersaglio, 2, "Colpita la Croce Rossa", !casa ? "un'ambulanza" : "un ospedale da campo"});
}

// Un'autoblindo è fuori combattimento quando brucia, quando non va più, o quando dentro non c'è più nessuno in piedi
bool Sortita::blindata_ferma(const Scena& z, int k) {
    const auto& m = z.mezzi[S(k)];
    return m.fuoco_massimo() > 0.15 || !m.puo_andare() || m.zoppo() || std::none_of(m.posti.begin(), m.posti.end(), [&](const auto& p) { return p.uomo >= 0 && z.uomini[S(p.uomo)].abile(); });
}
std::string Sortita::colpiti_in_strada() const {      // «sei uomini, un autocarro e un'autoblindo»
    const std::string blinde = blinde_fuori_ == 0 ? "" : blinde_fuori_ == 1 ? "un'autoblindo" : f("%.0f autoblindo", blinde_fuori_);
    if (blinde.empty()) return elenco(fuori_, "un uomo", "uomini", mezzi_fuori_, "un autocarro", "autocarri");
    if (fuori_ && mezzi_fuori_) return elenco(fuori_, "un uomo", "uomini", 0, "", "") + ", " + elenco(mezzi_fuori_, "un autocarro", "autocarri", 0, "", "") + " e " + blinde;
    const std::string a = elenco(fuori_, "un uomo", "uomini", mezzi_fuori_, "un autocarro", "autocarri");
    return a.empty() ? blinde : a + " e " + blinde;
}

void Sortita::conta(Scena& z) {
    guarda_croci(z);
    const auto& io = z.corpi[0];
    // --- a terra
    auto fuori = [&] {             // uomini che non marceranno più, e autocarri
        int n = 0;
        for (int i = truppe_[0]; i < truppe_[1]; ++i) {
            const auto& u = z.uomini[S(i)];
            n += (!u.corpo.vivo || !u.macchie.empty()) && !u.dalla_blindata;
        }
        return n;
    };
    if (ordine.compito == Compito::colonna) {
        int rotti = 0;
        for (int k : mezzi_) rotti += z.mezzi[S(k)].fuoco_massimo() > 0.1 || !z.mezzi[S(k)].puo_andare();
        const bool noi = aereo_nostro(ordine.aereo);
        if (!noi) {
            const int n = static_cast<int>(std::count_if(blindate_.begin(), blindate_.end(), [&](int k) { return blindata_ferma(z, k); }));
            if (n > blinde_fuori_) fatti.push_back({Azione::bersaglio, 3, n > 1 ? "Ferme tutte e due le autoblindo" : "Autoblindo fuori combattimento", "sei millimetri di corazza non sono bastati"});
            blinde_fuori_ = std::max(blinde_fuori_, n);
        } else if (!blindate_.empty() && !blindate_via_ && piano(io.pos, ordine.meta) < 4200) {      // si muovono quando sentono i motori: l'attacco è insieme
            blindate_via_ = true;
            for (const int k : blindate_) z.mezzi[S(k)].velocita_voluta = 12;
        } else if (blindate_via_)                   // a duecento metri dagli ultimi si fermano e tirano
            for (const int k : blindate_) {
                auto& b = z.mezzi[S(k)];
                double q = 1e9;
                for (int i = truppe_[0]; i < truppe_[1]; i += 3) if (const auto& u = z.uomini[S(i)]; u.abile()) q = std::min(q, piano(u.pos, b.pos));
                b.velocita_voluta = q < 200 ? 0 : q < 420 ? 3 : 12;
            }
        fuori_ = fuori(), mezzi_fuori_ = std::max(mezzi_fuori_, rotti);
        const auto loro_ = noi ? static_cast<double>(std::count_if(z.uomini.begin() + truppe_[0], z.uomini.begin() + truppe_[1], [](const Uomo& u) { return u.dalla_blindata; })) : 0.0;
        fatto_ = std::min(1.0, fuori_ / 5.0 + mezzi_fuori_ / 2.0 + blinde_fuori_ / 2.0 + std::min(0.4, loro_ / 25));      // quello che fanno le autoblindo aiuta, ma non basta da solo
        if (!compiuto_ && fatto_ >= 1) compi("Colonna dispersa", colpiti_in_strada() + " fuori combattimento", Azione::bersaglio);
    }
    if (ordine.compito == Compito::campo) {
        int n = 0, tele = 0;
        for (; centri_ < z.centri.size(); ++centri_)
            for (std::size_t j = 0; j < parcheggiati_.size(); ++j) crivelli_[j] += z.centri[centri_].colpito == z.corpi[S(parcheggiati_[j])].numero;
        for (std::size_t j = 0; j < parcheggiati_.size(); ++j) {   // brucia, è a pezzi, o ha tanti buchi che resta settimane in officina
            const auto& v = z.corpi[S(parcheggiati_[j])];
            n += v.fuoco_massimo() > 0.10 || v.rottame || v.motore.grippato || v.pezzi_attivi() < 40 || crivelli_[j] >= 16;
        }
        for (const auto& b : z.basi)
            if (piano(b.linea(5), (ordine.meta + ordine.meta_b) * 0.5) < 60)
                tele += tele_a_terra(b) - gia_tele_;
        if (n > aerei_fuori_ || tele > tele_fuori_) {
            fatti.push_back({Azione::bersaglio, 2, n > aerei_fuori_ ? "Un aereo a terra fuori uso" : "Brucia la tela", ordine.luogo});
            aerei_fuori_ = std::max(aerei_fuori_, n), tele_fuori_ = std::max(tele_fuori_, tele);
        }
        fatto_ = std::min(1.0, 0.5 * (aerei_fuori_ + tele_fuori_));
        if (!compiuto_ && fatto_ >= 1) compi("Campo colpito", elenco(aerei_fuori_, "un aereo", "aerei", tele_fuori_, "un hangar", "fra hangar e tende") + " fuori uso", Azione::bersaglio);
    }
    if (ordine.compito == Compito::bombardamento && retro_ >= 0 && z.retrovie[S(retro_)].montata) {
        const Retrovia& r = z.retrovie[S(retro_)];
        int n = 0;
        retro_rotte_.resize(r.cose.size(), 0);
        for (std::size_t i = 0; i < r.cose.size(); ++i) {
            const Cosa& c = r.cose[i];
            const bool vale = r.tipo == Retro::batteria ? c.tipo == Arredo::piazzola : r.tipo == Retro::deposito ? c.tipo == Arredo::mucchio : r.tipo == Retro::treno ? c.tipo == Arredo::vagone || c.tipo == Arredo::locomotiva
                              : c.tipo == Arredo::conica || c.tipo == Arredo::tendina || c.tipo == Arredo::baracca || c.tipo == Arredo::carro;
            const bool rotta = vale && (c.rotta > 0.6 || c.bruciato > 0.5);
            if (rotta && !retro_rotte_[i]) retro_rotte_[i] = 1, retro_segno_ = c.pos;
            n += rotta;
        }
        if (gia_retro_ < 0) gia_retro_ = n;            // quello che era già rotto non conta
        n -= gia_retro_;
        if (n > retro_fuori_) {
            if (!retro_fuori_) fatti.push_back({Azione::bersaglio, 2, r.tipo == Retro::deposito ? "Salta il deposito" : "A segno", ordine.luogo});
            retro_fuori_ = n;
        }
        fatto_ = std::min(1.0, retro_fuori_ / (r.tipo == Retro::batteria || r.tipo == Retro::treno ? 1.0 : 2.0));
        if (!compiuto_ && fatto_ >= 1) compi("Bersaglio colpito", danno_retro(r) + ", " + ordine.luogo, Azione::bersaglio), dillo("a segno!");
    }
    if (ordine.compito == Compito::ponte && !z.ponti.empty()) {
        const int n = z.ponti[0].rotte() - gia_campate_;
        if (n > campate_) {
            if (!compiuto_) compi("Passerella spezzata", f(n == 1 ? "una campata è andata" : "%.0f campate sono andate", n), Azione::bomba), dillo("la passerella è spezzata!");
            campate_ = n;
        }
        fatto_ = n ? 1 : 0;
    }
    if (ordine.compito == Compito::pallone && !z.palloni.empty() && !ordine.duello) {
        const auto& b = z.palloni[0];
        fatto_ = b.vivo() ? std::min(0.6, b.fori / 60.0) : 1;
        if (!b.vivo() && !compiuto_) compi(b.fuoco > 0 || b.bruciato > 0 ? "Pallone in fiamme" : "Pallone a terra", b.da_razzo ? "un razzo ha acceso l'idrogeno" : b.dove == Pallone::Uomo_::cesta ? ordine.luogo : "l'osservatore si è buttato col paracadute", Azione::pallone);
    }
    if (ordine.compito == Compito::sommergibile && !z.sommergibili.empty()) {
        const auto& s = z.sommergibili[0];
        if (!avvistato_ && annunciato_ && in_lavoro_ && io.comandabile() && s.si_vede(io.pos, chiaro_sul_mare(z)) > 0.35) {
            const V3 d = s.pos - io.pos;
            avvistato_ = true, sparito_ = z.t, osservatore((s.in_vista() ? "sommergibile a galla, a " : "un'ombra sott'acqua, a ") + std::string(rosa(d)) + "!");
            fatti.push_back({Azione::incontro, 2, "Sommergibile in vista", ordine.luogo});
        }
        if (avvistato_ && !gorgo_detto_ && s.giu >= Sommergibile::TORRE) gorgo_detto_ = true, osservatore("si è immerso: davanti al gorgo, seguite la rotta!");
        if (s.scoppi > sentiti_) {
            sentiti_ = s.scoppi;
            if (s.falla >= 0.30) osservatore("preso! viene su acqua mista a nafta!");
            else if (s.perde > 0) osservatore("c'è nafta a galla: perde!");
            else osservatore("vicino, ma tiene");
        }
        fatto_ = s.finito() ? 1 : std::min(0.8, s.falla * 2 + (s.perde > 0 ? 0.4 : 0.0));
        if (!compiuto_ && s.chi == io.numero && (s.finito() || s.perde > 0)) {
            const bool a_fondo = s.falla >= 0.30;
            compi(a_fondo ? "Sommergibile colpito a fondo" : "Sommergibile danneggiato", a_fondo ? "l'" + s.nome + " non può più stare sotto" : "si allontana e lascia una scia di nafta", Azione::bomba);
        }
        if (!perduto_detto_ && s.fa == Sommergibile::Fa::vinto && s.da > 6) perduto_detto_ = true, osservatore("è a galla, la gente sale in coperta: hanno finito");
    }
    // --- in aria
    int spia = -1;
    for (std::size_t i = 0; i < chi_.size(); ++i) {
        auto& k = chi_[i];
        auto& v = z.corpi[S(k.corpo)];
        if (k.corpo == spia_corpo_) spia = static_cast<int>(i);
        if (k.contato || v.lontano) continue;
        if (finito(z, v)) {
            k.contato = true, k.finito_a = z.t;
            if (!k.nostro) {
                bool nostro = false;
                for (const auto& c : z.centri) nostro |= c.tiratore == io.numero && (c.colpito == v.numero);
                vittorie += nostro, caduti_ += !nostro && norma(v.pos - io.pos) < 9000;
            } else persi_ += k.uscita < 0;
        } else if (k.uscita >= 0 || ordine.scenario) continue;              // chi era in volo per conto suo se ne va quando ha finito (attorno.cpp)
        else if (const bool lascia = k.ruolo == Ruolo_::ricognitore ? k.r.fa == Ricognitore::Fa::rientra : k.ruolo == Ruolo_::gregario || k.guida ? (k.segnale == Segnale::a_casa && norma(v.pos - io.pos) > 5000) || ((a_casa || k.segnale == Segnale::a_casa) && piano(io.pos, {z.basi[S(base)].campo->x, z.basi[S(base)].campo->y, 0}) < 3000) : k.a.fa == Avversario::Fa::rientra || k.vuoto > 25;
                   lascia && !(ordine.compito == Compito::scorta && static_cast<int>(i) == amico_ && !compiuto_ && !fallito_) && norma(v.pos - io.pos) > (k.nostro ? 2600.0 : 6000.0)) v.lontano = true, v.fermo = true, v.pos = {3e5, 3e5, 50}, v.vel = {}, k.in_salvo = true;   // è tornato a casa sua
    }
    if (ordine.compito == Compito::caccia && spia >= 0) {
        auto& k = chi_[S(spia)];
        const double n = static_cast<double>(k.r.tappe.size());
        if (caccia_notturna(ordine)) {               // un bombardiere: conta quello che ha ancora appeso
            const auto& b = z.corpi[S(k.corpo)];
            const double tutte = std::max(1, b.scheda().bombe.quante);
            if (!compiuto_ && !fallito_) {
                if (k.contato) compi("Il bombardiere non tornerà", ordine.luogo, Azione::nemico_abbattuto);
                else if (b.bombe == 0) fallito_ = true, fatti.push_back({Azione::bomba, 2, "Il bombardiere ha sganciato", ordine.luogo}), dillo("ha sganciato: non lasciatelo tornare");
                else if (k.r.fa == Ricognitore::Fa::rientra) compi("Bombardiere respinto", "torna a casa con le bombe che gli restano", Azione::nemico_colpito), dillo("il bombardiere volta la prua a casa");
                fatto_ = compiuto_ ? 1 : b.bombe / tutte;
            } else if (fallito_ && k.contato && !compiuto_) compi("Il bombardiere non tornerà", "ma le bombe le aveva già lasciate", Azione::nemico_abbattuto);
        } else if (!compiuto_ && !fallito_) {
            if (k.contato) compi("Il ricognitore non tornerà", ordine.luogo, Azione::nemico_abbattuto);
            else if (k.r.fa == Ricognitore::Fa::rientra && !k.r.finito()) compi("Ricognitore respinto", "torna a casa senza le sue lastre", Azione::nemico_colpito), dillo("il ricognitore volta la prua a casa");
            else if (k.r.finito()) fallito_ = true, fatti.push_back({Azione::lastra, 2, "Il ricognitore ha finito", "le sue lastre passano la linea"}), dillo("il ricognitore ha finito il lavoro: non lasciatelo tornare");
            fatto_ = compiuto_ ? 1 : 1 - std::min(1.0, k.r.tappa / n);
        } else if (fallito_ && k.contato && !compiuto_) compi("Il ricognitore non tornerà", "e le sue lastre con lui", Azione::nemico_abbattuto);
        if (compiuto_ && !a_casa && z.t - t0_ > 30) {
            bool altri = false;
            for (const auto& c : chi_) altri |= !c.nostro && !c.contato && !c.in_salvo && norma(z.corpi[S(c.corpo)].pos - io.pos) < 2500;
            a_casa = !altri;
        }
        if (fallito_ && (k.in_salvo || k.contato)) a_casa = true;
    }
    if (ordine.duello) conta_duello(z);
    if (ordine.scenario) conta_missione(z);
    if (ordine.compito == Compito::scorta && amico_ >= 0) {
        auto& k = chi_[S(amico_)];
        const auto& v = z.corpi[S(k.corpo)];
        const double casa = ordine.linea.dal(v.pos.x, v.pos.y) * (aereo_nostro(ordine.aereo) ? 1 : -1);
        if (k.partito && !k.contato) fatto_ = std::max(fatto_, std::min(0.9, 0.3 * k.r.tappa));
        if (!compiuto_ && !fallito_) {
            if (k.contato || !v.comandabile()) fallito_ = true, a_casa = true, dillo("il biposto è perduto"), fatti.push_back({Azione::caduta, 3, "Il biposto è perduto", Teatro::piave().dove(v.pos.x, v.pos.y)});
            else if (k.partito && k.r.finito() && casa > 900) compi("Il biposto è di qua", "con le sue lastre", Azione::lastra), a_casa = true, dillo("il biposto è di qua dalla linea, con le sue lastre");
            else if (k.partito && k.r.fa == Ricognitore::Fa::rientra && !k.r.finito() && casa > 900) fallito_ = true, a_casa = true, dillo("il biposto è tornato indietro senza le lastre"), fatti.push_back({Azione::lastra, 2, "Lastre mancate", "il biposto è dovuto tornare"});
        }
    }
}

// ---------------------------------------------------------------- ogni quadro

void Sortita::passo(Scena& z, double dt) {
    avieri.passo(z, dt);
    auto& v = z.corpi[0];
    macchina.passo(dt, v, v.osservatore.vivo ? v.osservatore.forza_braccia() * v.osservatore.coscienza : 0.0);
    if (!avieri.dice.empty()) dillo(avieri.dice), avieri.dice.clear();
    if (!dietro_.dice.empty()) dillo(dietro_.dice), dietro_.dice.clear();
    if (!poppa_.dice.empty()) dillo(poppa_.dice), poppa_.dice.clear();
    salti(z);
    const bool vola = !v.a_terra && z.alto(v.pos) > 40;
    if (vola && !decollato_) decollato_ = true, partito_ = z.t;
    // --- la rotta
    if (decollato_ && !a_casa && tappa < ordine.lavoro && piano(v.pos, ordine.tappe[S(tappa)].p) < 700) ++tappa;
    if (decollato_ && !in_lavoro_ && !a_casa && tappa >= ordine.lavoro && piano(v.pos, ordine.tappe[S(ordine.lavoro)].p) < (ordine.compito == Compito::caccia ? 4000 : ordine.compito == Compito::scorta ? 1500 : 6500)) in_lavoro_ = true, t0_ = z.t;
    if (!annunciato_ && decollato_ && z.t > (ordine.da_terra ? partito_ + 6 : 2.0)) annunciato_ = true, dillo(std::string(titolo_di(ordine)) + ": " + ordine.luogo);
    if (!voci_.empty() && z.t > voce_ && dice.empty()) dillo(voci_.front()), voci_.erase(voci_.begin()), voce_ = z.t + 5;
    // --- chi entra in scena
    if (ordine.compito == Compito::scorta && amico_ < 0 && decollato_ && piano(v.pos, ordine.tappe[0].p) < 5200) {
        const V3 c = ordine.tappe[0].p;
        auto& k = metti_volante(z, biposto_di(aereo_nostro(ordine.aereo), ordine), c + V3{0, -500, 0}, 0.4, Ruolo_::ricognitore, 0.5);
        k.r.tappe = {c + V3{450, 0, 0}, c + V3{0, 450, 0}, c + V3{-450, 0, 0}, c + V3{0, -450, 0}}, k.r.ripete = true, amico_ = static_cast<int>(chi_.size()) - 1;
        if (fronte) {
            std::vector<int> die;
            const auto n = fronte->chiama(aereo_nostro(ordine.aereo), file_di(biposto_di(aereo_nostro(ordine.aereo), ordine)), 1, c, z.ora(), -1, z.caso, &die);
            if (!n.empty()) veste(k, n[0], die[0], z);
        }
    }
    if (amico_ >= 0 && !chi_[S(amico_)].partito && norma(z.corpi[S(chi_[S(amico_)].corpo)].pos - v.pos) < 750) {
        auto& k = chi_[S(amico_)];
        const V3 c = ordine.tappe[0].p;
        k.partito = true, in_lavoro_ = true, t0_ = z.t, k.r.tappe = {ordine.tappe[1].p, ordine.tappe[2].p, c}, k.r.ripete = false, k.r.tappa = 0, tappa = 1;
        dillo("il biposto dondola le ali: si va"), fatti.push_back({Azione::incontro, 2, "Il biposto è con noi", "si passa la linea"});
    }
    if (ordine.compito == Compito::caccia && in_lavoro_ && !spia_messa_ && z.t - t0_ > 12 && (!caccia_notturna(ordine) || v.pos.z > ordine.tappe[0].p.z - 450 || z.t - t0_ > 260)) {      // di notte si dà il tempo di salire
        spia_messa_ = true;
        const bool noi = aereo_nostro(ordine.aereo);
        const double g = noi ? 0.75 : -2.4;
        const bool buio = caccia_notturna(ordine);
        const int che = buio ? (noi ? 5 : 4) : biposto_di(!noi, ordine);
        const V3 mezzo = (ordine.meta + ordine.meta_b) * 0.5, da = (buio ? mezzo : ordine.meta) + V3{std::cos(g), std::sin(g), 0} * (buio ? 6200.0 : 3600.0);
        const double q = std::max(900.0, ordine.tappe[0].p.z - 250);
        auto& k = metti_volante(z, che, {da.x, da.y, q}, std::atan2((buio ? mezzo : ordine.meta).y - da.y, (buio ? mezzo : ordine.meta).x - da.x), Ruolo_::ricognitore, std::max(0.3, 0.3 * ordine.avversari));
        spia_corpo_ = k.corpo;
        if (fronte) {
            std::vector<int> die;
            const auto n = fronte->chiama(!noi, file_di(che), 1, da, z.ora(), -1, z.caso, &die);
            if (!n.empty()) veste(k, n[0], die[0], z);
        }
        if (buio) k.r.tappe = {{mezzo.x, mezzo.y, q}, {2 * mezzo.x - da.x, 2 * mezzo.y - da.y, q}, {mezzo.x, mezzo.y, q}};      // passa sul paese, gira largo, e se ne ha ancora ripassa
        else k.r.tappe = {{ordine.meta.x, ordine.meta.y, q}, {ordine.meta_b.x, ordine.meta_b.y, q}, {ordine.meta.x, ordine.meta.y, q}};
        if (buio) dillo(std::string("i posti d'ascolto sentono un motore a ") + rosa(da - v.pos));
        else dillo(std::string("la contraerea spara a ") + rosa(ordine.meta - v.pos));
    }
    for (auto& o : ondate_) {
        if (o.fatta || !in_lavoro_) continue;
        const bool ora = ordine.compito == Compito::caccia ? spia_messa_ && z.t - t0_ > 30
                       : ordine.compito == Compito::scorta ? amico_ >= 0 && chi_[S(amico_)].partito && chi_[S(amico_)].r.tappa >= 1
                       : ordine.compito == Compito::fotografie ? !lastre.empty() && lastre.size() >= 3
                       : ordine.compito == Compito::artiglieria ? in_postazione_ && corretti_ >= 1
                                                                 : a_portata(z, o.dove, o.raggio) && z.t - t0_ > 25;
        if (ora) metti_nemici(z, o);
    }
    if (!radunata_ && ordine.pattuglia.posto != Pattuglia::Posto::nessuno && aereo_da_caccia(ordine.aereo) && decollato_ && (ordine.pattuglia.posto == Pattuglia::Posto::gregario ? z.t - partito_ > 4 : z.alto(v.pos) > 350 && z.t - partito_ > 15)) raduna(z);
    if (!compagno_ && !z.notte() && ordine.avversari >= 2 && (ordine.pattuglia.posto == Pattuglia::Posto::nessuno || !aereo_da_caccia(ordine.aereo)) && decollato_ && z.alto(v.pos) > 500 && z.t - partito_ > 20) {   // qualcuno che ci guarda le spalle
        compagno_ = true;
        const double p = std::atan2(v.vel.y, v.vel.x);
        const V3 dietro = v.pos - V3{std::cos(p), std::sin(p), 0} * 420 + V3{0, 0, 60};
        auto& k = metti_volante(z, gregario_di(ordine.aereo), dietro, p, Ruolo_::gregario, 0.5);
        std::string nome;
        if (fronte)
            if (const auto n = fronte->chiama(aereo_nostro(ordine.aereo), file_di(gregario_di(ordine.aereo)), 1, v.pos, z.ora(), 0.5, z.caso); !n.empty()) veste(k, n[0], -1, z), nome = ": " + fronte->persona(n[0])->firma();
        dillo((!aereo_da_caccia(ordine.aereo) ? "la scorta vi ha raggiunto" : "il gregario vi ha raggiunto") + nome);
    }
    // --- la contraerea sceglie: il nemico più vicino, e tace se c'è uno dei suoi in mezzo
    if (z.t > flak_) {
        flak_ = z.t + 0.8;
        for (std::size_t i = 0; i < z.batterie.size() && i < batterie_.size(); ++i) {
            auto& b = z.batterie[i];
            int m = -1;
            double d = 6200;
            for (std::size_t c = 0; c < z.corpi.size(); ++c) {
                const auto& x = z.corpi[c];
                const bool lui = e_italiana(x.scheda().nazione) == aereo_nostro(ordine.aereo);   // dalla parte di chi gioca
                if (x.lontano || x.rottame || !x.pilota.presente || x.a_terra || z.alto(x.pos) < 250 || lui == batterie_[i]) continue;
                const double l = norma(x.pos - b.pos);
                if (l >= d) continue;
                bool misto_ = false;
                for (const auto& y : z.corpi) misto_ |= !y.lontano && !y.rottame && y.pilota.presente && nemici(x, y) && norma(y.pos - x.pos) < 330;
                if (!misto_) d = l, m = static_cast<int>(c);
            }
            b.bersaglio = m;
        }
    }
    // --- il lavoro
    bool missione_a_terra = false;
    if (ordine.scenario) dove_adesso(z, &missione_a_terra);
    if (in_lavoro_ && v.comandabile()) {
        if (fotografico()) fotografa(z);
        if (ordine.compito == Compito::artiglieria) tira(z);
        if (v.scheda().bombe.quante > 0 && v.bombe > 0 && ci_vede(z) && (al_bersaglio(ordine.compito) || missione_a_terra) && z.t - ultimo_ > 2.5) {
            const V3 b = bersaglio_a_terra(z), c = caduta(v, *z.amb.suolo), av = unita(V3{v.vel.x, v.vel.y, 0}), r = b - c;
            const double lungo = punto(r, av), storto = std::abs(punto(r, V3{-av.y, av.x, 0}));
            if (std::abs(v.vel.z) < 14 && storto < 35 && lungo > 0 && lungo < v.velocita * 0.55 + 4) ultimo_ = z.t, osservatore(aereo_biposto(ordine.aereo) ? "adesso! sgancia!" : "adesso");
            else if (std::abs(v.vel.z) < 14 && storto < 60 && lungo > 0 && lungo < v.velocita * 3.2 && z.t - avviso_ > 6) avviso_ = z.t, osservatore("ci siamo quasi…");
        }
    }
    if (z.t > conta_) conta_ = z.t + 0.5, conta(z), conta_pattuglia(z);
    if (fronte) attorno(z);
    notte(z), spie(z, dt);
    if (compiuto_ && !a_casa && (ordine.compito <= Compito::ponte || ((ordine.compito == Compito::bombardamento || ordine.compito == Compito::sommergibile) && v.bombe == 0 && z.cadute.empty())) && ordine.compito != Compito::caccia && ordine.compito != Compito::scorta && ordine.compito != Compito::fotografie) {   // fatto: chi vuole insistere insiste, ma la rotta ora porta a casa
        if (fine_ < 0) fine_ = z.t;
        if (z.t - fine_ > 4) a_casa = true, dillo("missione compiuta: si torna a " + ordine.casa);
    }
    if (!compiuto_ && !a_casa && in_lavoro_ && (ordine.compito <= Compito::ponte || ordine.compito == Compito::bombardamento || ordine.compito == Compito::sommergibile) && ordine.compito != Compito::fotografie && ordine.compito != Compito::artiglieria && ordine.compito != Compito::scorta) {
        int colpi = 0;
        for (const auto& a : v.armi) colpi += a.mobile || !a.serve() ? 0 : a.colpi;
        const bool aiuta = ordine.compito == Compito::sommergibile || ordine.compito == Compito::ponte || ordine.compito == Compito::bombardamento;       // le mitragliatrici non spezzano una passerella
        if ((aiuta || colpi == 0) && v.bombe == 0 && z.cadute.empty()) {
            if (fine_ < 0) fine_ = z.t;
            if (z.t - fine_ > 8) a_casa = true, dillo(aiuta ? "bombe finite: si torna" : "munizioni finite: si torna");
        }
    }
    if (!v.osservatore.vivo && v.scheda().biposto() && !compiuto_ && !a_casa && (fotografico() || ordine.compito == Compito::artiglieria)) a_casa = true, dillo("l'osservatore è morto: si torna");
    // --- il ritorno
    if (decollato_ && !tornati_ && v.a_terra && norma(v.vel) < 3 && v.comandabile() && v.pezzi_attivi() > 40)
        for (const auto& b : z.basi)
            if (b.campo->nostro == aereo_nostro(ordine.aereo) && ordine.linea.nostra(b.campo->x, b.campo->y) == b.campo->nostro && piano(v.pos, {b.campo->x, b.campo->y, 0}) < 700) tornati_ = true, dove_ = b.campo->nome;
}

std::string Sortita::danno_retro(const Retrovia& r) const {
    const int n = retro_fuori_;
    switch (r.tipo) {
        case Retro::batteria: return n == 1 ? "un pezzo" : std::to_string(n) + " pezzi";
        case Retro::accampamento: return n == 1 ? "una fra tende e baracche" : std::to_string(n) + " fra tende e baracche";
        case Retro::deposito: return n == 1 ? "una catasta" : std::to_string(n) + " cataste";
        case Retro::parco: return n == 1 ? "un carro" : std::to_string(n) + " fra carri e baracche";
        case Retro::treno: return n == 1 ? "un vagone" : std::to_string(n) + " fra vagoni e locomotiva";
        case Retro::ospedale: case Retro::convoglio: break;
    }
    return "";
}
V3 Sortita::bersaglio_a_terra(const Scena& z) const {
    const auto& v = z.corpi[0];
    if (ordine.scenario) return dove_adesso(z);
    V3 m = (ordine.meta + ordine.meta_b) * 0.5;
    double d = 1e18;
    auto prova = [&](V3 p) { if (const double q = piano(p, v.pos); q < d) d = q, m = p; };
    if (ordine.compito == Compito::colonna) {
        m = ordine.meta;
        for (int k : mezzi_) if (z.mezzi[S(k)].fuoco_massimo() < 0.1) prova(z.mezzi[S(k)].pos);
        if (mezzi_.empty() || d > 1e17) for (int i = truppe_[0]; i < truppe_[1]; i += 4) if (z.uomini[S(i)].corpo.vivo) prova(z.uomini[S(i)].pos);
    } else if (ordine.compito == Compito::campo) {
        for (std::size_t j = 0; j < parcheggiati_.size(); ++j) if (const auto& c = z.corpi[S(parcheggiati_[j])]; c.fuoco_massimo() < 0.1 && c.pezzi_attivi() > 40 && crivelli_[j] < 16) prova(c.pos);
    } else if (ordine.compito == Compito::bombardamento && retro_ >= 0 && z.retrovie[S(retro_)].montata) {       // quello che è ancora in piedi, più vicino al mezzo
        double meglio = 1e18;
        const V3 mezzo = m;
        for (const auto& c : z.retrovie[S(retro_)].cose)
            if (c.rotta < 0.6 && c.bruciato < 0.5 && (c.tipo == Arredo::piazzola || c.tipo == Arredo::mucchio || c.tipo == Arredo::vagone || c.tipo == Arredo::conica || c.tipo == Arredo::tendina || c.tipo == Arredo::carro))
                if (const double q = piano(c.pos, mezzo); q < meglio) meglio = q, m = c.pos;
    } else if (ordine.compito == Compito::sommergibile && !z.sommergibili.empty()) {      // dove sarà quando la bomba ci arriva
        const auto& s = z.sommergibili[0];
        m = s.fra(std::sqrt(2 * std::max(20.0, v.pos.z) / G0) + (s.giu > 3 ? 1.5 : 0)), m.z = 0;
    } else if (ordine.compito == Compito::ponte && !z.ponti.empty()) m.z = z.ponti[0].a.z + z.ponti[0].piano;
    return m;
}

V3 Sortita::prossima(const Scena& z) const {
    const auto& c = *z.basi[S(base)].campo;
    if (a_casa) return {c.x, c.y, 0};
    if (tappa < ordine.lavoro) return ordine.tappe[S(tappa)].p;
    if (ordine.scenario) return dove_adesso(z);
    if (ordine.compito == Compito::scorta && amico_ >= 0) return z.corpi[S(chi_[S(amico_)].corpo)].pos;
    if (ordine.compito == Compito::fotografie) {
        const V3 d = unita(ordine.meta_b - ordine.meta);
        return punto(z.corpi[0].pos - ordine.meta, d) > -200 && piano(z.corpi[0].pos, ordine.meta_b) < norma(ordine.meta_b - ordine.meta) + 300 ? ordine.tappe[2].p : ordine.tappe[1].p;
    }
    if (ordine.compito == Compito::sommergibile && avvistato_) return bersaglio_a_terra(z);
    if (ordine.compito == Compito::sommergibile) return ordine.tappe[S(ordine.lavoro + static_cast<int>(z.t / 190) % 2)].p;
    if (ordine.compito == Compito::caccia) return ordine.tappe[S(static_cast<int>(z.t / 110) % 2)].p;
    if (ordine.compito == Compito::agente) return ordine.tappe[S(ordine.lavoro + scelto_)].p;
    return ordine.tappe[S(ordine.lavoro)].p;
}
V3 Sortita::mira(const Scena& z) const {
    V3 p = prossima(z);
    const bool li = !a_casa && tappa >= ordine.lavoro;
    if (li && ordine.scenario) {
        bool giu = false;
        const V3 q = dove_adesso(z, &giu);
        if (giu || scopo_aperto() >= 0) return q;
    }
    if (li && ordine.compito == Compito::pallone && !z.palloni.empty()) return z.palloni[0].pos;
    if (li && al_bersaglio(ordine.compito) && (ordine.compito != Compito::sommergibile || avvistato_)) return bersaglio_a_terra(z);
    if (ordine.compito == Compito::scorta && li && amico_ >= 0) return p;
    if (a_casa || (li && ordine.compito == Compito::artiglieria)) return li ? V3{ordine.meta.x, ordine.meta.y, z.terra(ordine.meta.x, ordine.meta.y)} : p;
    return p.z = z.corpi[0].pos.z - 0.12 * piano(p, z.corpi[0].pos), p;      // un punto nell'aria: si guarda là, un poco in basso
}
std::string Sortita::prossima_nome() const {
    if (a_casa) return "casa: " + ordine.casa;
    if (ordine.scenario && tappa < ordine.lavoro) return ordine.tappe[S(tappa)].nome;
    if (ordine.compito == Compito::scorta && amico_ >= 0) return "il biposto";
    if (ordine.compito == Compito::sommergibile && avvistato_) return "il sommergibile";
    if (ordine.compito == Compito::fotografie && !lastre.empty()) return ordine.tappe[2].nome;
    if (ordine.compito == Compito::agente && tappa >= ordine.lavoro) return ordine.tappe[S(ordine.lavoro + scelto_)].nome;
    return ordine.tappe[S(std::min(tappa, ordine.lavoro))].nome;
}

int Sortita::altro(const Scena& z) const {
    int m = -1, amico = -1;
    double d = 1e9, da = 1e9;
    for (const auto& k : chi_) {
        const auto& v = z.corpi[S(k.corpo)];
        if (v.lontano) continue;
        const double l = norma(v.pos - z.corpi[0].pos) * (k.contato ? 6 : 1);
        if (!k.nostro && l < d) d = l, m = k.corpo;
        if (k.nostro && l < da) da = l, amico = k.corpo;
    }
    return m >= 0 ? m : amico;
}

bool Sortita::pericolo(const Scena& z) const {
    const auto& v = z.corpi[0];
    if (!v.comandabile() || v.fuoco_massimo() > 0.02 || (decollato_ && !tornati_ && z.alto(v.pos) < 180) || (!decollato_ && avieri.fase >= Avieri::Fase::via_tacchi)) return true;
    for (const auto& k : chi_)
        if (const auto& c = z.corpi[S(k.corpo)]; !k.nostro && !k.contato && !c.lontano && norma(c.pos - v.pos) < 3800) return true;
    for (auto c = z.centri.rbegin(); c != z.centri.rend() && z.t - c->t < 8; ++c) if (c->colpito == v.numero) return true;
    for (const auto& b : z.batterie)
        if (!b.scoppi.empty() && z.t - b.scoppi.back().t < 5 && norma(b.scoppi.back().p - v.pos) < 500) return true;
    return in_lavoro_ && !a_casa && ordine.compito != Compito::caccia && ordine.compito != Compito::artiglieria && a_portata(z, ordine.tappe[S(std::min(ordine.lavoro, static_cast<int>(ordine.tappe.size()) - 1))].p, 2600);
}

Esito Sortita::esito(const Scena& z) const {
    if (ordine.duello) return esito_duello(z);
    const auto& v = z.corpi[0];
    Esito e;
    e.compiuto = compiuto_, e.rientrato = tornati_, e.perso = bloccati_ || saltato_ || !z.pilota_di(v.numero).vivo || v.rottame || v.mare.affonda || (v.a_terra && v.pezzi_attivi() < 40);
    // le lastre valgono solo se tornano; il resto resta fatto
    if (fotografico() && compiuto_ && (e.perso || (v.a_terra && !tornati_ && ordine.linea.nostra(v.pos.x, v.pos.y) != aereo_nostro(ordine.aereo)))) e.compiuto = false;
    const int mancano = v.a_terra && interi_ ? std::max(0, interi_ - v.pezzi_attivi()) : 0;      // com'è ridotto chi è tornato
    const bool demolito = mancano >= 14 || !v.parti[S(v.id.fus)].attiva;
    e.titolo = e.compiuto ? (tornati_ && !demolito ? "MISSIONE COMPIUTA" : e.perso || demolito ? "A CARO PREZZO" : "COMPITO ASSOLTO") : fallito_ || a_casa || e.perso || tornati_ ? "MISSIONE NON COMPIUTA" : "MISSIONE INTERROTTA";
    auto riga = [&](std::string s) { e.righe.push_back(std::move(s)); };
    switch (ordine.compito) {
        case Compito::caccia:
            if (ordine.scenario) { righe_missione(e.righe); break; }
            if (caccia_notturna(ordine)) { riga(compiuto_ ? (fallito_ ? "Il bombardiere è caduto, ma dopo aver sganciato." : "Il paese non è stato bombardato, o non del tutto.") : fallito_ ? "Il bombardiere ha sganciato ed è rientrato." : spia_messa_ ? "Il bombardiere era ancora in aria." : "Nessun incontro."); break; }
            riga(compiuto_ ? "Il ricognitore non ha portato a casa le sue lastre." : fallito_ ? "Il ricognitore ha fotografato ed è rientrato." : spia_messa_ ? "Il ricognitore era ancora al lavoro." : "Nessun incontro."); break;
        case Compito::scorta: riga(compiuto_ ? "Il biposto è rientrato con le sue lastre." : fallito_ ? (persi_ ? "Il biposto è perduto." : "Il biposto ha dovuto tornare senza lastre.") : "Il biposto era ancora in volo."); break;
        case Compito::pallone: riga(compiuto_ ? std::string(!z.palloni.empty() && z.palloni[0].da_razzo ? "Il pallone è distrutto: lo ha acceso un razzo Le Prieur." : "Il pallone è distrutto.") : f("Il pallone è ancora su, con %.0f fori nella seta.", z.palloni.empty() ? 0 : z.palloni[0].fori)); break;
        case Compito::colonna: riga(fuori_ + mezzi_fuori_ + blinde_fuori_ < 1 ? "Nessun danno alla colonna." : maiuscola(colpiti_in_strada()) + " fuori combattimento."); break;
        case Compito::campo: riga(aerei_fuori_ + tele_fuori_ < 1 ? "Nessun danno al campo." : maiuscola(elenco(aerei_fuori_, "un aereo a terra", "aerei a terra", tele_fuori_, "un hangar", "fra hangar e tende")) + " fuori uso."); break;
        case Compito::fotografie: {
            const auto buone = static_cast<double>(std::count_if(lastre.begin(), lastre.end(), [](const Lastra& l) { return l.buona(); }));
            const char* fine = compiuto_ && !e.compiuto ? ", perdute con l'aereo." : ".";
            if (!mani_mie_) riga(f("%.0f lastre buone su %.0f", static_cast<double>(lastre.size()), LASTRE) + fine);
            else riga(f(lastre.size() == 1 ? "Una lastra" : "%.0f lastre", static_cast<double>(lastre.size())) + f(buone == 1 ? ", una leggibile" : ", %.0f leggibili", buone) + fine);
            if (!lastre.empty()) riga(f("Striscia coperta al %.0f per cento", std::floor(100 * coperta())) + f(", in rilievo al %.0f.", std::floor(100 * coperta(2))));
            if (!e.perso && (e.compiuto || tornati_) && !lastre.empty()) {
                const std::string s = elenco(leggi_lastre(lastre, z.retrovie, aereo_nostro(ordine.aereo)));
                riga(s.empty() ? "L'ufficio fotografico non ci ha trovato niente." : "Sulle lastre: " + s + ".");
            }
            break;
        }
        case Compito::artiglieria: riga(compiuto_ ? f("Batteria ridotta al silenzio dopo %.0f correzioni.", corretti_) : f("%.0f correzioni trasmesse, tiro non concluso.", corretti_)); break;
        case Compito::ponte: riga(campate_ ? f(campate_ == 1 ? "Una campata spezzata." : "%.0f campate spezzate.", campate_) : "La passerella è intatta."); break;
        case Compito::bombardamento: riga(retro_ >= 0 && retro_fuori_ > 0 ? "Fuori uso: " + danno_retro(z.retrovie[S(retro_)]) + "." : "Il bersaglio è intatto."); break;
        case Compito::sommergibile: {
            if (z.sommergibili.empty() || !avvistato_) { riga("Del sommergibile nessuna traccia."); break; }
            const auto& s = z.sommergibili[0];
            using Fa = Sommergibile::Fa;
            riga(s.fa == Fa::perduto || s.fa == Fa::affonda ? (perduto_detto_ ? "L'" + s.nome + " è affondato. Una torpediniera ha raccolto i ventisei uomini." : "L'" + s.nome + " è andato a fondo con i suoi ventisei uomini.") : s.falla >= 0.30 ? "L'" + s.nome + " è a galla e non può più immergersi: ci va una torpediniera." : s.perde > 0 ? "Il sommergibile perde nafta: per qualche settimana starà in bacino." : "Il sommergibile si è immerso, e per oggi non ha lanciato su nessuno.");
            if (s.scoppi && s.vicina < 60 && s.falla < 0.30) riga(f("La bomba migliore è scoppiata a %.0f metri dallo scafo.", s.vicina));
            break;
        }
        default: righe_spie(e.righe, z); break;
    }
    e.croce = croce_;
    if (croce_) {
        std::string c = "Colpita la Croce Rossa: ";
        if (croce_bombe_) c += f(croce_bombe_ == 1 ? "una bomba" : "%.0f bombe", croce_bombe_);
        if (croce_pallottole_) c += (croce_bombe_ ? " e " : "") + f(croce_pallottole_ == 1 ? "una pallottola" : "%.0f pallottole", croce_pallottole_);
        c += croce_casa_ ? croce_mezzo_ ? " su un ospedale da campo e su un'ambulanza." : " su un ospedale da campo." : " su un'ambulanza.";
        riga(c), riga("In mensa nessuno ne parla. Il comandante l'ha scritto nel rapporto.");
    }
    if (vittorie) riga(f(vittorie == 1 ? "Un aereo nemico abbattuto." : "%.0f aerei nemici abbattuti.", vittorie));
    if (caduti_) riga(f(caduti_ == 1 ? "Un altro è caduto, non per mano nostra." : "Altri %.0f sono caduti, non per mano nostra.", caduti_));
    if (persi_ && ordine.compito != Compito::scorta) riga(persi_ == 1 ? "Un compagno non è tornato." : f("%.0f compagni non sono tornati.", persi_));
    if (v.scheda().biposto() && !z.osservatore_di(v.numero).vivo) riga("L'osservatore è morto: " + z.osservatore_di(v.numero).causa + ".");
    for (int k = 2; k < Velivolo::POSTI && v.scheda().grande(); ++k)
        if (const Pilota& u = z.uomo_di(v.numero, k); !u.vivo) riga((k == 2 ? "Il mitragliere è morto: " : "Il secondo pilota è morto: ") + u.causa + ".");
    righe_salto(e.righe, z);
    const bool idro = v.scheda().idro();
    riga(tornati_ ? (idro ? "Rientrati a " : "Rientrati al campo di ") + dove_ + "." : e.perso ? "L'aereo non è tornato." : !decollato_ ? "Non siete mai decollati." : v.a_terra ? idro && v.sull_acqua() ? "Ammarati lontano dalla base." : "Atterrati lontano dal campo." : "Ancora in volo.");
    if (v.a_terra && !e.perso && demolito) riga("L'aereo si è sfasciato a terra: da demolire.");
    else if (v.a_terra && !e.perso && std::abs(v.svergolata()) > 0.005) riga("Le ali sono svergolate: il montatore dovrà rifare la centratura.");
    if (v.a_terra && !e.perso && !demolito && mancano) riga(f(mancano == 1 ? "L'aereo ha perso un pezzo: va riparato." : "L'aereo ha perso %.0f pezzi: va riparato.", mancano));
    return e;
}

bool Sortita::finita(const Scena& z) const {
    const auto& v = z.corpi[0];
    if (bloccati_ || (fine_duello_ >= 0 && z.t - fine_duello_ > (ordine.duello && !ordine.duello->palloni.empty() ? 20 : 5))) return true;       // una torcia da ottocento metri d'idrogeno si guarda cadere, e ci si può ancora finire dentro
    if (saltato_) {
        const Lancio* l = il_nostro_salto(z);
        return !l || l->giu_da > 3;
    }
    if (sul_prato_) return !z.pilota_di(v.numero).vivo;          // di là, col motore acceso: non è un arrivo
    return !z.pilota_di(v.numero).vivo || v.rottame || (decollato_ && v.a_terra && norma(v.vel) < 1.5) || (v.a_terra && v.pezzi_attivi() < 40);
}

void Sortita::annota(Registro& r, const Scena& z) {
    for (auto& q : fatti) {
        V3 m;                      // che cosa si guarda, nella cartolina
        switch (q.azione) {
            case Azione::pallone: m = z.palloni.empty() ? ordine.meta : z.palloni[0].pos; break;
            case Azione::tiro: m = ordine.meta; break;
            case Azione::servizio: m = agente_uomo_ >= 0 ? z.uomini[S(agente_uomo_)].pos : !z.lanci.empty() ? z.lanci.back().p : ordine.meta; break;
            case Azione::bomba:
                m = (ordine.meta + ordine.meta_b) * 0.5;
                if (ordine.compito == Compito::sommergibile && !z.sommergibili.empty()) m = z.sommergibili[0].pos;
                if (ordine.compito == Compito::ponte && !z.ponti.empty())
                    for (int i = 0; i < static_cast<int>(z.ponti[0].c.size()); ++i)
                        if (z.ponti[0].c[S(i)].via >= 0) m = z.ponti[0].centro(i);
                break;
            case Azione::bersaglio: {
                m = ordine.compito == Compito::bombardamento && retro_fuori_ > 0 ? retro_segno_ : bersaglio_a_terra(z);
                int piu = 0;
                for (std::size_t j = 0; j < parcheggiati_.size(); ++j)
                    if (const auto& v = z.corpi[S(parcheggiati_[j])]; crivelli_[j] + (v.fuoco_massimo() > 0.1 ? 1000 : 0) > piu) piu = crivelli_[j] + (v.fuoco_massimo() > 0.1 ? 1000 : 0), m = v.pos;
                for (int k : mezzi_)
                    if (z.mezzi[S(k)].fuoco_massimo() > 0.1) m = z.mezzi[S(k)].pos;
                break;
            }
            default: break;
        }
        r.annota(z, q.azione, q.peso, std::move(q.titolo), std::move(q.testo), m);
    }
    fatti.clear();
}

Missione Sortita::scheda(const Scena& z) const {
    const Esito e = esito(z);
    Missione m;
    m.titolo = titolo_di(ordine), m.reparto = ordine.reparto + ", campo di " + ordine.casa, m.data = ordine.data, m.esito = e.titolo, m.compiuta = e.compiuto, m.ordine = ordine.testo, m.righe = e.righe;
    m.casa = {z.basi[S(base)].campo->x, z.basi[S(base)].campo->y, 0};
    for (const auto& t : ordine.tappe) m.tappe.push_back({t.nome, t.p});
    m.lastre = lastre, m.meta = ordine.meta, m.meta_b = ordine.meta_b, m.nostra = aereo_nostro(ordine.aereo), m.occupati = occupati_, m.linea = ordine.linea;
    if (fronte) for (auto& s : nomi(racconta(z))) m.righe.push_back(std::move(s));
    if (const Regole& g = ordine.regole; !(g == Regole{})) m.righe.push_back(std::string("Grado di difficoltà: ") + Regole::nome(g.quale()) + ".");
    return m;
}

// ---------------------------------------------------------------- l'automatico: tutta la missione, coi comandi di un pilota

Comandi Sortita::bombarda(const Velivolo& v, const Scena& z, V3 b, V3 asse) {
    // un'entrata lunga lungo l'asse del bersaglio, a quota costante; si sgancia quando la caduta prevista ci arriva sopra
    const V3 l{-asse.y, asse.x, 0}, r = v.pos - b;
    const double lungo = punto(r, asse), storto = punto(r, l), largo = ordine.compito == Compito::bombardamento ? 1.0 : 0.0, h = std::max(b.z, 0.0) + 330 + 320 * largo;      // un deposito è grande: si può stare più su
    if (giro_ == 0 && lungo < -900 && lungo > -2600 && std::abs(storto) < 500) giro_ = 1, segnata_ = false;
    if (giro_ == 1 && lungo > 250) giro_ = 0;
    if (giro_ == 1 && lungo > -500 && std::abs(storto) > 60) giro_ = 0;
    pilota_.velocita = 0.86 * v.scheda().storia.vmax_kmh / 3.6, pilota_.quota = h + std::max(0.0, norma(r) - 1900) * 0.11;
    const double rotta = std::atan2(v.vel.y, v.vel.x), deriva = std::remainder(rotta - assetto_di(v.q).prua, 2 * PI);
    if (giro_ == 0) {
        const V3 da = b - asse * 1700;
        const V3 q = da - v.pos;
        pilota_.prua = std::atan2(q.y, q.x) - deriva;
        if (lungo > -700 && std::abs(storto) < 700) pilota_.prua = std::atan2(l.y * (storto > 0 ? 1 : -1) - asse.y * 0.6, l.x * (storto > 0 ? 1 : -1) - asse.x * 0.6);
    } else pilota_.prua = std::atan2(asse.y, asse.x) - std::clamp((storto + tara_) * 0.012 + punto(v.vel, l) * 0.03, -0.7, 0.7) - deriva;
    Comandi c = pilota_.comanda(v);
    c.fuoco = false, c.bombe = false;
    if (giro_ == 1 && v.bombe > 0) {
        const V3 p = caduta(v, *z.amb.suolo), e = b - p;
        // un aereo colpito non va più dritto: ogni passata insegna di quanto si è fuori, e dopo un po' ci si accontenta
        const double al = punto(e, asse), st = std::abs(punto(e, l)), pazienza = 5.0 * std::min(passate_ - segnata_, 4);
        if (al < 0 && !segnata_) segnata_ = true, ++passate_, tara_ = std::clamp(tara_ - 0.8 * punto(e, l), -45.0, 45.0);
        if (al < 14 + 28 * largo && al > -22 - 38 * largo && st < 9 + (v.scheda().grande() ? 21 : 9) * largo + pazienza && z.t > lascia_) c.bombe = true, lascia_ = z.t + 0.45 + 0.30 * largo;
    }
    return c;
}

Comandi Sortita::attacca(Scena& z, Velivolo& v) {
    pilota_.scesa = 9;
    const V3 d = norma(ordine.meta_b - ordine.meta) > 1 ? unita(ordine.meta_b - ordine.meta) : V3{1, 0, 0};
    switch (ordine.compito) {
        case Compito::pallone: {
            const auto& b = z.palloni[0];
            pilota_.quota = b.pos.z + 330;
            if (piano(b.pos, v.pos) > 1000) return pilota_.prua = std::atan2(b.pos.y - v.pos.y, b.pos.x - v.pos.x), pilota_.velocita = 60, pilota_.comanda(v);
            const V3 vento = z.meteo.vento_a(z.alto(b.pos));         // il pallone è legato, chi gli spara va col vento: coi razzi, che ci mettono di più, si mira sopravento
            Comandi c = pilota_.mitraglia(v, b.pos + V3{0, 0, 1.5} - vento * (v.razzi_su() > 0 ? 1.4 : 0.3), 330);
            c.bombe = v.razzi_su() > 0 && c.fuoco && norma(b.pos - v.pos) < 235;       // le micce tardano fino a un secondo e mezzo: a quel punto si è a centocinquanta metri
            return c;
        }
        case Compito::ponte: case Compito::bombardamento: return bombarda(v, z, bersaglio_a_terra(z), d);
        case Compito::sommergibile: {                      // lungo la sua rotta, dal verso che costa meno strada
            const double p = z.sommergibili[0].prua;
            const V3 a{std::cos(p), std::sin(p), 0};
            if (giro_ == 0) contro_ = punto(z.sommergibili[0].pos - v.pos, a) < 0;
            return bombarda(v, z, bersaglio_a_terra(z), contro_ ? a * -1.0 : a);
        }
        case Compito::colonna: case Compito::campo: {
            V3 b = bersaglio_a_terra(z);
            b.z = std::max(b.z, z.terra(b));
            if ((v.scheda().biposto() || aereo_solitario(ordine.aereo)) && v.bombe > 0) return bombarda(v, z, b, d);
            const double l = piano(b, v.pos);
            pilota_.quota = b.z + 330 + std::max(0.0, l - 1400) * 0.11;
            const double alto = v.pos.z - b.z, qui = std::atan2(b.y - v.pos.y, b.x - v.pos.x);
            if (l < 2600 && Rilievo::piave().attorno(b.x, b.y, 2500) > b.z + 400) pilota_.sopra = 70;      // in una valle contano le pareti vicine, come quando ci si atterra
            if (alto > 650 && l < 1700) {      // arrivato alto sopra una valle: si scende girandoci attorno, non a piombo
                const double gira = std::remainder(std::atan2(v.vel.y, v.vel.x) - qui, 2 * PI) > 0 ? 1 : -1;
                return pilota_.prua = qui + gira * (PI / 2 - std::clamp((l - 650) / 650, -0.6, 0.6)), pilota_.quota = b.z + 330, pilota_.velocita = 0.80 * v.scheda().storia.vmax_kmh / 3.6, pilota_.comanda(v);
            }
            if (l > 1100) return pilota_.prua = qui, pilota_.velocita = 0.95 * v.scheda().storia.vmax_kmh / 3.6, pilota_.comanda(v);
            pilota_.quota = b.z + 330;
            return pilota_.mitraglia(v, b + V3{0, 0, 1.0}, 460);
        }
        default: break;
    }
    return pilota_.comanda(v);
}

// Chi vola in pattuglia guarda i compagni: se due rotte si incontrano entro un paio di secondi, si passa sopra o sotto
Comandi Sortita::da_solo(Scena& z) {
    duella_ = false;
    Comandi c = guida(z);
    const auto& v = z.corpi[0];
    if (duella_ || v.a_terra || v.rottame || pilota_.tratto() >= 2 || z.alto(v.pos) < 120) return c;
    double presto = 2.5, lato = 0;                    // in formazione si sta a settanta metri: sotto i diciotto è sempre troppo vicino
    for (std::size_t i = 1; i < z.corpi.size(); ++i) {
        const auto& o = z.corpi[i];
        if (o.a_terra) continue;
        const V3 r = o.pos - v.pos, w = o.vel - v.vel;
        if (norma(r) > 250) continue;
        const double ww = std::max(1.0, punto(w, w)), t = std::clamp(-punto(r, w) / ww, 0.0, 1.8);
        const V3 p = r + w * t;
        if (norma(p) < 18 && t < presto) presto = t, lato = p.z + 0.3 * r.z > 0 ? -1 : 1;
    }
    if (lato != 0) c.beccheggio = lato > 0 ? std::max(c.beccheggio, 0.75) : std::min(c.beccheggio, -0.45), c.fuoco = false;
    return c;
}

Comandi Sortita::guida(Scena& z) {
    using F = Avieri::Fase;
    auto& v = z.corpi[0];
    const Base& b = z.basi[S(base)];
    if (!decollato_ || (ordine.da_terra && partito_ > z.t - 25 && !pilota_.in_volo(v, z.terra(v.pos)))) {
        Comandi c = v.comandi;
        c.rollio = c.imbardata = 0, c.beccheggio = 1;
        if (avieri.fase == F::pronti && avieri.da > 1.5) avieri.contatto();
        if (avieri.fase == F::gira) {
            c.manetta = avieri.da < 4 ? 0.35 : avieri.da < 7 ? 1.0 : 0.25;
            bool caldi = true;
            for (int n = 0; n < v.quanti_motori(); ++n) caldi &= v.motore_n(n).calore > (v.motore.rotativo ? 0.07 : 0.12);
            if (avieri.da > 8 && caldi) avieri.via_i_tacchi();
            return c;
        }
        if (avieri.fase < F::liberi && (avieri.fase != F::via_tacchi || avieri.da < 2.2)) return c.manetta = 0.25, c;
        return pilota_.decolla(v, b.prua(), b.quota);
    }
    if (ordine.compito == Compito::agente && (sul_prato_ || (agente >= Agente::scende && !pilota_.in_volo(v, z.terra(v.pos)) && !tornati_ && ordine.linea.nostra(v.pos.x, v.pos.y) != aereo_nostro(ordine.aereo)))) return spia_da_solo(z, {});
    const double vmax = v.scheda().storia.vmax_kmh / 3.6;
    auto vai = [&](V3 p, double q, double vel) {
        if (aereo_solitario(ordine.aereo) && preda_ >= 0 && norma(z.corpi[S(preda_)].pos - v.pos) < 2200) vel = 1.1 * vmax, q = std::min(q, std::max(v.pos.z - 25, 300.0));      // se lo inseguono non gira: tutta manetta, un filo in discesa, e tira diritto
        pilota_.prua = std::atan2(p.y - v.pos.y, p.x - v.pos.x), pilota_.quota = std::max(q, 260.0), pilota_.velocita = vel;
        Comandi c = pilota_.comanda(v);
        return c.fuoco = false, c;
    };
    // il motore fermo, o che non tiene più su l'aereo: si smette di tirare, si cerca un campo
    const bool spento = v.spento(z.t > 5);
    stenta_ = std::clamp(stenta_ + (v.comandi.manetta > 0.97 && v.vel.z < -0.6 && v.pos.z < pilota_.quota - 20 && assetto_di(v.q).beccheggio > -0.10 && z.alto(v.pos) < 420 && !v.a_terra ? 1.0 : -0.5) / 60, 0.0, 14.0);      // vuole salire e scende: chi si butta su un bersaglio scende perché vuole
    if (!v.a_terra && pilota_.tratto() < 2 && (spento || stenta_ > 12)) planiamo_ = true;
    else if (planiamo_ && !spento && stenta_ <= 0 && !v.a_terra && v.vel.z > 1 && z.alto(v.pos) > 600) planiamo_ = false, pilota_ = {};      // il motore tiene, e si sale: non c'è più niente da cercare
    // un motore non va più e a bordo ci sono ancora le bombe: di là dalle linee si buttano, e si è più leggeri
    auto alleggerisce = [&](Comandi c) {
        if (v.bombe <= 0 || v.a_terra || v.motori_buoni() >= v.quanti_motori() || z.alto(v.pos) < 150 || ordine.linea.nostra(v.pos.x, v.pos.y) == aereo_nostro(ordine.aereo)) return c;
        if (!alleggeriti_) alleggeriti_ = true, osservatore("via le bombe, siamo troppo pesanti!");
        return c.bombe = std::fmod(z.t, 0.7) < 0.3, c;
    };
    if (planiamo_ && v.fuoco_massimo() < 0.12) return alleggerisce(pilota_.plana(v, z, ordine.linea.nostra(b.campo->x, b.campo->y) == aereo_nostro(ordine.aereo) ? &b : nullptr, !spento));
    // chi abbiamo addosso
    if (z.t > sceglie_) {
        sceglie_ = z.t + 1;
        Volante finto;
        finto.corpo = 0, finto.nostro = true, finto.preda = preda_, preda_ = cerca_preda(z, finto);
    }
    const double dp = preda_ < 0 ? 1e9 : norma(z.corpi[S(preda_)].pos - v.pos);
    if (v.scheda().biposto()) {
        const int m = poppa_.bersaglio >= 0 ? poppa_.bersaglio : dietro_.bersaglio;
        if (m >= 0 && norma(z.corpi[S(m)].pos - v.pos) < 420) inseguito_ = z.t;
        if (z.t - inseguito_ < 6 || spia_.fa == Ricognitore::Fa::spegne || spia_.fa == Ricognitore::Fa::atterra) {
            const V3 p = prossima(z);
            spia_.tappe = {{p.x, p.y, std::max(p.z, 500.0)}}, spia_.ripete = true;
            return spia_.comanda(v, z, m);
        }
    } else if (!aereo_solitario(ordine.aereo) && ((!a_casa && (ordine.compito == Compito::caccia || ordine.compito == Compito::scorta) && (ordine.scenario || piano(v.pos, ordine.meta) < 9500)) ? dp < (ordine.compito == Compito::scorta ? 1900 : 5000) : dp < 900)) {
        if (duello_.fa == Avversario::Fa::rientra) {   // ne ha abbastanza lui, o ne ho abbastanza io
            if (preda_ >= 0 && preda_ != ultima_) {
                const Avversario prima = duello_;
                duello_ = {}, duello_.bravura = 0.7, duello_.casa = spia_.casa;
                if (ordine.duello) duello_.bravura = prima.bravura, duello_.tempra = prima.tempra, duello_.prudenza = prima.prudenza, duello_.maniera = prima.maniera;
            }
            else a_casa = true;
            if (dp < 450) return duella_ = true, duello_.casa = std::atan2(b.campo->y - v.pos.y, b.campo->x - v.pos.x), duello_.comanda(v, z.corpi[S(preda_)], z);   // con uno in coda non si va dritti
        }
        ultima_ = preda_;
        if (duello_.fa != Avversario::Fa::rientra && dp < 1700) return duella_ = true, duello_.comanda(v, z.corpi[S(preda_)], z);
        if (duello_.fa != Avversario::Fa::rientra) {
            const auto& p = z.corpi[S(preda_)];
            return vai(p.pos + p.vel * 10, p.pos.z + 150, 60);
        }
    }
    pilota_.scesa = 5, pilota_.sopra = 130;
    if (!a_casa && (v.pilota.sangue < 4.4 || v.pilota.coscienza < 0.7 || (v.scheda().grande() ? v.motori_buoni() < v.quanti_motori() : v.motore.resa() < 0.65) || v.fumo_benzina > 0.05)) a_casa = true;   // chi è ferito non insiste
    if (aereo_solitario(ordine.aereo) && !a_casa && dp < 480 && z.alto(v.pos) < 700 && (ordine.compito == Compito::colonna || ordine.compito == Compito::campo)) a_casa = true, dillo("troppa caccia, così in basso: via, a tutta manetta");      // non è un aereo da giostra: vive di velocità
    if (passate_ >= 6 && giro_ == 0) a_casa = true;     // sei passate sotto il tiro sono già troppe
    if (a_casa) {                  // di là dalla linea non si scende
        if (ordine.linea.nostra(v.pos.x, v.pos.y) != aereo_nostro(ordine.aereo)) return alleggerisce(vai({b.campo->x, b.campo->y, 0}, std::max(v.pos.z, std::min(1200.0, ordine.tappe[0].p.z)), 0.95 * vmax));
        return pilota_.rientra(v, b);
    }
    if (const int c = capo_pattuglia(); c >= 0) {       // il nostro automatico sa stare al suo posto
        Volante finto;
        finto.p = pilota_;
        const Comandi k = segue(z, finto, v, z.corpi[S(c)], posto_in(schiera_, 1));
        pilota_ = finto.p;
        return k;
    }
    if (!in_lavoro_ || tappa < ordine.lavoro) return vai(prossima(z), ordine.tappe[S(tappa)].p.z, 0.90 * vmax);
    if (ordine.compito == Compito::scorta && amico_ >= 0) {
        const auto& c = z.corpi[S(chi_[S(amico_)].corpo)];
        Volante finto;
        finto.p = pilota_;
        const Comandi k = segue(z, finto, v, c, {-60, 70, 90});
        pilota_ = finto.p;
        return k;
    }
    if (ordine.scenario) return lavora_missione(z, v, vai);
    if (ordine.compito == Compito::caccia) return vai(prossima(z), ordine.tappe[0].p.z, 0.85 * vmax);
    if (ordine.compito == Compito::artiglieria) {      // un otto fra il bersaglio e la linea
        const V3 q = ordine.meta, via = unita(V3{b.campo->x - q.x, b.campo->y - q.y, 0}), l{-via.y, via.x, 0};
        const V3 a = q + via * 1300 + l * (giro_ ? 900.0 : -900.0);
        if (piano(v.pos, a) < 350) giro_ = !giro_;
        return vai(a, ordine.tappe[1].p.z, 0.80 * vmax);
    }
    if (ordine.compito == Compito::fotografie) {
        const V3 d = unita(ordine.meta_b - ordine.meta), l{-d.y, d.x, 0}, r = v.pos - ordine.meta;
        const double lungo = punto(r, d), storto = punto(r, l), L = norma(ordine.meta_b - ordine.meta);
        if (giro_ == 0 && lungo < -350 && lungo > -2600 && std::abs(storto) < 500) giro_ = 1;
        if (giro_ == 1 && lungo > L + 150) giro_ = 0, a_casa = a_casa || compiuto_;
        const double deriva = std::remainder(std::atan2(v.vel.y, v.vel.x) - assetto_di(v.q).prua, 2 * PI);
        if (giro_ == 0) return vai(ordine.meta - d * (std::abs(storto) > 900 || lungo < 0 ? 1500.0 : 2100.0) + l * (lungo > -300 ? (storto > 0 ? 1300.0 : -1300.0) : 0.0), ordine.tappe[1].p.z, 0.85 * vmax);
        pilota_.prua = std::atan2(d.y, d.x) - std::clamp(storto * 0.004, -0.6, 0.6) - deriva, pilota_.quota = ordine.tappe[1].p.z, pilota_.velocita = 0.80 * vmax;
        return pilota_.comanda(v);
    }
    if (ordine.compito == Compito::sommergibile) {
        if (z.sommergibili.empty()) return vai(prossima(z), ordine.tappe[0].p.z, 0.85 * vmax);
        const auto& s = z.sommergibili[0];
        if (avvistato_ && (s.in_vista() || s.si_vede(v.pos, chiaro_sul_mare(z)) > 0.05 || s.tempo - s.spazzato < 75)) sparito_ = z.t;
        if (!avvistato_ || z.t - sparito_ > 60) {      // non si sa dov'è: si batte la rotta, e dopo un quarto d'ora si torna
            if (z.t - std::max(t0_, sparito_) > 900) a_casa = true, dillo("di lui più niente: si torna");
            return vai(ordine.tappe[S(ordine.lavoro + static_cast<int>(z.t / 190) % 2)].p, ordine.tappe[0].p.z, 0.85 * vmax);
        }
        return attacca(z, v);
    }
    if (ordine.compito >= Compito::agente && ordine.compito != Compito::bombardamento) return spia_da_solo(z, vai);
    return attacca(z, v);
}

}  // namespace kots
