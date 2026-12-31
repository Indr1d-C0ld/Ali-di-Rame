#include "nucleo/scheda.hpp"

#include <filesystem>
#include <stdexcept>

#include <toml.hpp>

#include "dati_toml.hpp"

#include "nucleo/clima.hpp"

namespace kots {

namespace {
struct Lettore {
    const toml::table& t;
    std::string dove;
    double num(const char* k) const {
        const auto v = t[k].value<double>();
        if (!v) throw std::runtime_error(dove + ": manca il numero «" + k + "»");
        return *v;
    }
    double num(const char* k, double predefinito) const { return t[k].value_or(predefinito); }
    std::string testo(const char* k) const {
        const auto v = t[k].value<std::string>();
        if (!v) throw std::runtime_error(dove + ": manca il testo «" + k + "»");
        return *v;
    }
    Lettore dentro(const char* k) const {
        const auto* s = t[k].as_table();
        if (!s) throw std::runtime_error(dove + ": manca la sezione [" + k + "]");
        return {*s, dove + " [" + k + "]"};
    }
};

SchedaAla ala(const Lettore& l) {
    SchedaAla a;
    a.semiapertura = l.num("semiapertura"), a.corda = l.num("corda"), a.semicentro = l.num("semicentro");
    a.montante_y = l.num("montante_y"), a.x_attacco = l.num("x_attacco"), a.z = l.num("z");
    a.diedro = l.num("diedro"), a.incidenza = l.num("incidenza");
    a.longheroni.clear();
    if (const auto* v = l.t["longheroni"].as_array())
        for (const auto& e : *v) a.longheroni.push_back(e.value_or(0.3));
    if (a.longheroni.empty() || a.longheroni.size() > 2) throw std::runtime_error(l.dove + ": servono uno o due longheroni");
    a.alettoni = l.t["alettoni"].value_or(false);
    a.inizio_alettone = l.num("inizio_alettone", a.montante_y), a.corda_alettone = l.num("corda_alettone", 0.25), a.presa_alettone = l.num("presa_alettone", 1.0), a.giro_dietro = l.num("giro_dietro", 0.36), a.trapezia = l.t["trapezia"].value_or(false), a.diritta = l.t["diritta"].value_or(false), a.raccordata = l.t["raccordata"].value_or(false), a.svaso = l.num("svaso", 0.0), a.fondo_svaso = l.num("fondo_svaso", 0.36), a.ausiliario_y = l.num("ausiliario_y", 0.0), a.esterno_y = l.num("esterno_y", 0.0), a.aste = l.t["aste"].value_or(false), a.freccia = l.num("freccia", 0.0), a.freccia_da = l.num("freccia_da", 0.0), a.aeg = l.t["punta_aeg"].value_or(false), a.squadrata = l.t["squadrata"].value_or(false), a.ellittica = l.t["ellittica"].value_or(false), a.sbieca = l.t["sbieca"].value_or(false), a.interno_y = l.num("interno_y", 0.0), a.medio_y = l.num("medio_y", 0.0);
    a.rastremata = l.t["rastremata"].value_or(false), a.festonata = l.t["festonata"].value_or(false), a.sva = l.t["sva"].value_or(false), a.gotha = l.t["punta_gotha"].value_or(false), a.sporge = l.num("sporge", a.aeg && a.alettoni ? 0.48 : 0.0), a.rigida = l.t["rigida"].value_or(false), a.passo_centine = l.num("passo_centine", 0.0), a.angoli_tondi = l.num("angoli_tondi", 0.0), a.allarga_alettone = l.num("allarga_alettone", 0.0);
    if (a.interno_y > 0 && (a.interno_y <= a.semicentro || a.interno_y >= a.montante_y)) throw std::runtime_error(l.dove + ": i montanti interni stanno fra il piano centrale e quelli esterni");
    if (a.esterno_y > 0 && (a.esterno_y <= a.montante_y || a.esterno_y >= a.semiapertura)) throw std::runtime_error(l.dove + ": la gamba esterna della V sta fra il montante e l'estremità");
    if (a.medio_y > 0 && (a.medio_y <= a.interno_y || a.medio_y >= a.montante_y)) throw std::runtime_error(l.dove + ": i montanti di mezzo stanno fra gli interni e gli esterni");
    return a;
}
}  // namespace

namespace {
Munizione munizione(const std::string& n) {
    static const std::pair<const char*, Munizione> TUTTE[]{{"ordinaria", Munizione::ordinaria}, {"perforante", Munizione::perforante}, {"tracciante", Munizione::tracciante}, {"incendiaria", Munizione::incendiaria}, {"esplosiva", Munizione::esplosiva}};
    for (const auto& [k, m] : TUTTE)
        if (n == k) return m;
    throw std::runtime_error("cartuccia sconosciuta: «" + n + "»");
}
// «1918-07-15»; se la voce non c'è, −1
int giorno(toml::node_view<const toml::node> n, const std::string& dove) {
    const auto s = n.value<std::string>();
    if (!s) return -1;
    int a = 0, m = 0, g = 0;
    if (std::sscanf(s->c_str(), "%d-%d-%d", &a, &m, &g) != 3) throw std::runtime_error(dove + ": «" + *s + "» non è un giorno (1918-07-15)");
    return giorno_di(a, m, g);
}
}  // namespace

Scheda Scheda::carica(const std::string& percorso) {
    toml::table radice;
    try {
        radice = dati::tabella(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    const Lettore r{radice, percorso};
    Scheda s;
    s.nome = r.testo("nome"), s.sigla = r.testo("sigla"), s.nazione = r.testo("nazione"), s.archivio = std::filesystem::path(percorso).stem().string();
    s.livrea = r.dentro("aspetto").testo("livrea");
    {
        const auto l = r.dentro("storia");
        s.storia.vmax_kmh = l.num("vmax_kmh"), s.storia.tangenza = l.num("tangenza");
        if (const auto* v = l.t["salita"].as_array())
            for (const auto& e : *v)
                if (const auto* c = e.as_array(); c && c->size() == 2) s.storia.salita.push_back({c->get(0)->value_or(0.0), c->get(1)->value_or(0.0)});
    }
    {
        const auto l = r.dentro("masse");
        auto& m = s.masse;
        m.motore = l.num("motore"), m.elica = l.num("elica"), m.cofano = l.num("cofano"), m.castello = l.num("castello"), m.fusoliera = l.num("fusoliera");
        m.ala_superiore = l.num("ala_superiore"), m.ala_inferiore = l.num("ala_inferiore"), m.montanti = l.num("montanti"), m.cavi = l.num("cavi");
        m.cabane = l.num("cabane"), m.impennaggi = l.num("impennaggi"), m.carrello = l.num("carrello"), m.pattino = l.num("pattino");
        m.serbatoi = l.num("serbatoi"), m.comandi = l.num("comandi"), m.pilota = l.num("pilota"), m.arma = l.num("arma"), m.munizioni = l.num("munizioni");
        m.equipaggiamento = l.num("equipaggiamento"), m.benzina_l = l.num("benzina_l"), m.olio_l = l.num("olio_l"), m.acqua_l = l.num("acqua_l", 0.0), m.osservatore = l.num("osservatore", 0.0), m.bombe = l.num("bombe", 0.0), m.capienza_l = l.num("capienza_l", 0.0);
    }
    {
        const auto l = r.dentro("limiti");
        s.limiti = {l.num("rottura_g"), l.num("rottura_g_negativi"), l.num("picchiata_rottura_kmh"), l.num("schiena", 1.0)};
    }
    if (radice["leve"].is_table()) {
        const auto l = r.dentro("leve");
        const auto* f = l.t["sforzo"].as_array();
        if (!f || f->size() != 3) throw std::runtime_error(l.dove + ": «sforzo» vuole tre numeri: alettoni, equilibratore, timone");
        for (std::size_t i = 0; i < 3; ++i) s.leve.sforzo[i] = f->get(i)->value_or(1.0);
        s.leve.prontezza = l.num("prontezza");
    }
    {
        const auto l = r.dentro("profilo");
        s.profilo = {l.num("pendenza"), l.num("alfa0"), l.num("cl_max"), l.num("cl_min"), l.num("cd0"), l.num("cm0"), l.num("cd_porta", 0.0)};
    }
    s.superiore = ala(r.dentro("ala_superiore"));
    s.inferiore = ala(r.dentro("ala_inferiore"));
    {
        const auto l = r.dentro("coda");
        s.coda = {l.num("x_stabilizzatore"), l.num("z_stabilizzatore"), l.num("semiapertura"), l.num("corda_stabilizzatore"), l.num("corda_equilibratore"),
                  l.num("incidenza"), l.num("x_deriva"), l.num("altezza"), l.num("corda_deriva"), l.num("corda_timone")};
        s.z_deriva = l.num("z_deriva", 0.2), s.piena_deriva = l.num("piena_deriva", 0.8), s.piena_coda = l.num("piena", 0.90), s.x_punta = l.num("x_punta", 0.0), s.corno = l.num("corno", 0.0);
    }
    {
        const auto l = r.dentro("fusoliera");
        s.fusoliera = {l.testo("stile"), l.num("x_muso"), l.num("x_abitacolo"), l.num("x_posteriore"), l.num("x_coda"), l.num("x_fine"),
                       l.num("semilarghezza"), l.num("semialtezza"), l.num("resistenza_perforata"), l.num("x_osservatore", 0.0), l.num("z_osservatore", 0.0), l.num("z_pilota", 0.0), l.num("z_centro", 0.0), l.num("y_pilota", 0.0), {}, l.num("y_osservatore", 0.0), false};
        s.fusoliera.tondo = l.t["tondo"].value_or(false);
        if (const auto* v = l.t["sezioni"].as_array())
            for (const auto& e : *v)
                if (const auto* c = e.as_array(); c && c->size() == 5) s.fusoliera.sezioni.push_back({c->get(0)->value_or(0.0), c->get(1)->value_or(0.0), c->get(2)->value_or(0.0), c->get(3)->value_or(0.0), c->get(4)->value_or(2.0)});
    }
    if (radice["scafo"].is_table()) s.carrello = {0, s.fusoliera.sezioni.empty() ? -0.5 : -s.fusoliera.semialtezza, s.fusoliera.semilarghezza, 0.1, 0.1, 3, -s.fusoliera.semialtezza};      // un idrovolante a scafo non ha ruote
    else {
        const auto l = r.dentro("carrello");
        s.x_pattino = l.num("x_pattino", s.fusoliera.x_fine + 0.35);
        s.carrello = {l.num("x"), l.num("z_asse"), l.num("semicarreggiata"), l.num("raggio_ruota"), l.num("corsa"), l.num("discesa_rottura"), l.num("z_pattino"), l.num("x_prua", 0.0), l.num("z_prua", 0.0), l.num("raggio_prua", 0.0), l.num("artiglio", 0.0), l.num("y", 0.0), l.num("y_prua", 0.0)};
    }
    {
        const auto l = r.dentro("motore");
        const std::string tipo = l.testo("tipo");
        if (tipo != "rotativo" && tipo != "in_linea" && tipo != "a_v") throw std::runtime_error(l.dove + ": tipo «" + tipo + "» sconosciuto (rotativo, in_linea, a_v)");
        s.motore = {tipo == "rotativo", l.testo("nome"), static_cast<int>(l.num("cilindri")), l.num("cavalli"), l.num("giri"), l.num("inerzia"),
                    l.num("x"), l.num("raggio"), l.num("diametro_elica"), l.num("consumo_kg_h"), l.num("olio_kg_h"), tipo == "a_v", l.num("lungo", 0.72), l.num("rende", 0.68), l.num("stallo", 0.0),
                    l.num("riduzione", 1.0), l.t["sinistrorsa"].value_or(false), l.num("guasti_h", 0.0), static_cast<int>(l.num("pale", 2)), l.num("z_albero", 0.02), l.num("mezzo_angolo", 45.0), l.num("z_elica", 0.02), l.num("valvole_h", 0.0)};
        if (s.motore.pale != 2 && s.motore.pale != 4) throw std::runtime_error(l.dove + ": l'elica ha due pale o quattro");
        s.tagliafiamma = l.t["tagliafiamma"].value_or(false);
    }
    if (radice["travi"].is_table()) {
        const auto l = r.dentro("travi");
        s.travi = {true, l.num("y"), l.num("x_muso"), l.num("x_giunto"), l.num("z"), l.num("semilarghezza"), l.num("semialtezza"), l.num("z_coda"), l.num("semilarghezza_coda"), l.num("semialtezza_coda"), l.num("x_navicella"), l.t["traliccio"].value_or(false), l.t["a_punta"].value_or(false)};
    }
    if (const auto* v = radice["gruppi"].as_array())
        for (const auto& e : *v)
            if (const auto* t = e.as_table()) {
                const Lettore l{*t, percorso + " [[gruppi]]"};
                SchedaGruppo g{l.testo("nome"), l.num("x"), l.num("y"), l.num("z"), (*t)["spinge"].value_or(false), {}, {}, (*t)["due_radiatori"].value_or(false), (*t)["contrario"].value_or(false)};
                for (std::size_t i = 0; i < 6; ++i) g.radiatore[i] = (*t)["radiatore"][i].value_or(0.0);
                for (std::size_t i = 0; i < 3; ++i) g.olio[i] = (*t)["olio"][i].value_or(0.0);
                s.gruppi.push_back(std::move(g));
            }
    if (const auto* v = radice["uomini"].as_array())
        for (const auto& e : *v)
            if (const auto* t = e.as_table()) {
                const Lettore l{*t, percorso + " [[uomini]]"};
                s.uomini.push_back({static_cast<int>(l.num("posto")), l.num("x"), l.num("y"), l.num("z"), l.num("kg")});
                if (s.uomini.back().posto < 2 || s.uomini.back().posto > 3) throw std::runtime_error(l.dove + ": posto 2 (mitragliere di poppa) o 3 (secondo pilota)");
            }
    if (radice["scafo"].is_table()) {
        const auto l = r.dentro("scafo");
        s.scafo = {true, l.num("x_redan"), l.num("redan"), l.num("z_linea"), l.num("carena"), l.num("y"), l.num("x"), l.num("z"), l.num("lungo"), l.num("largo"), l.num("alto"), l.num("regge")};
        if (s.fusoliera.sezioni.size() < 4 || s.gruppi.size() != 1 || s.scafo.lungo <= 0 || s.scafo.largo <= 0 || s.scafo.alto <= 0 || s.scafo.regge <= 1) throw std::runtime_error(l.dove + ": uno scafo vuole le sezioni della fusoliera, un motore solo in [[gruppi]] e galleggianti con le loro misure");
    }
    if (s.idro() ? false : s.doppia() ? s.gruppi.empty() : !s.gruppi.empty() && (s.gruppi.size() != 2 || s.carrello.y <= 0)) throw std::runtime_error(percorso + ": con le travi ci vogliono i gruppi; senza, i gruppi sono due e ogni carrello ha la sua «y»");
    if (radice["radiatore"].is_table()) {
        const auto l = r.dentro("radiatore");
        s.radiatore = {l.num("x"), l.num("y"), l.num("z"), l.num("sx"), l.num("sy"), l.num("sz"), true};
    }
    if (radice["bombe"].is_table()) {
        const auto l = r.dentro("bombe");
        s.bombe = {static_cast<int>(l.num("quante")), l.num("kg"), l.num("x"), l.num("y"), l.num("z"), l.num("resistenza", 0.02), l.t["nelle_prestazioni"].value_or(true)};
        const auto quale = [&](const std::string& t) {
            if (t == "schegge") return Ordigno::schegge;
            if (t == "mina") return Ordigno::mina;
            if (t == "incendiaria") return Ordigno::incendiaria;
            throw std::runtime_error(l.dove + ": bomba «" + t + "» sconosciuta (schegge, mina, incendiaria)");
        };
        s.carichi.push_back({l.t["nome"].value_or(std::string()), {{s.bombe.quante, s.bombe.kg, quale(l.t["tipo"].value_or(std::string("schegge"))), l.num("esplosivo", 0.18)}}});
        if (const auto* v = l.t["anche"].as_array())                       // a completare il carico di regola: [quante, kg, tipo, esplosivo]
            if (v->size() == 4) s.carichi[0].lotti.push_back({v->get(0)->value_or(0), v->get(1)->value_or(0.0), quale(v->get(2)->value_or(std::string())), v->get(3)->value_or(0.18)});
        if (s.carichi[0].nome.empty()) s.carichi[0].nome = std::to_string(s.bombe.quante) + " da " + std::to_string(static_cast<int>(s.bombe.kg)) + " kg";
        if (const auto* v = radice["carichi"].as_array())
            for (const auto& e : *v)
                if (const auto* t = e.as_table()) {
                    const Lettore c{*t, percorso + " [[carichi]]"};
                    SchedaCarico k{c.testo("nome"), {}};
                    if (const auto* b = (*t)["bombe"].as_array())
                        for (const auto& x : *b)
                            if (const auto* q = x.as_array(); q && q->size() == 4) k.lotti.push_back({q->get(0)->value_or(0), q->get(1)->value_or(0.0), quale(q->get(2)->value_or(std::string())), q->get(3)->value_or(0.18)});
                    if (k.quante() < 1) throw std::runtime_error(c.dove + ": «" + k.nome + "» è vuoto");
                    s.carichi.push_back(std::move(k));
                }
        s.appendi(l.t["a_richiesta"].value_or(false) ? -1 : 0);
    }
    if (radice["razzi"].is_table()) {
        const auto l = r.dentro("razzi");
        s.razzi = {static_cast<int>(l.num("quanti")), l.num("tubo_kg", 0.6), l.num("resistenza", 0.006)};
        if (s.razzi.quanti < 0 || s.razzi.quanti > 8 || s.razzi.quanti % 2) throw std::runtime_error(l.dove + ": i razzi vanno a coppie, otto al massimo");
    }
    if (radice["coda_prima"].is_table()) {
        const auto l = r.dentro("coda_prima");
        s.coda_prima = {giorno(l.t["fino_al"], l.dove), l.num("x_deriva"), l.num("altezza"), l.num("corda_deriva"), l.num("corda_timone")};
    }
    if (radice["indole"].is_table()) {
        const auto l = r.dentro("indole");
        s.indole = {l.num("cabra"), l.num("quota")};
    }
    if (radice["motore_dopo"].is_table()) {
        const auto l = r.dentro("motore_dopo");
        s.motore_dopo = {giorno(l.t["dal"], l.dove), l.testo("nome"), l.num("cavalli"), l.num("giri"), l.num("consumo_kg_h"), l.num("rende"), l.num("vmax_kmh"), l.num("tangenza"), {}, l.num("riduzione", 0.0), l.num("guasti_h", 0.0)};
        if (const auto* v = l.t["salita"].as_array())
            for (const auto& e : *v)
                if (const auto* c = e.as_array(); c && c->size() == 2) s.motore_dopo.salita.push_back({c->get(0)->value_or(0.0), c->get(1)->value_or(0.0)});
    }
    if (radice["olio"].is_table()) {
        const auto l = r.dentro("olio");
        s.olio = {true, l.num("x"), l.num("y"), l.num("z")};
    }
    if (radice["persiane"].is_table()) {
        const auto l = r.dentro("persiane");
        s.persiane = {true, l.num("caldo"), l.num("fermo"), l.num("fredda")};
    }
    if (radice["silenziatore"].is_table()) {
        const auto l = r.dentro("silenziatore");
        s.silenziatore = {true, l.num("toglie"), l.num("sente"), l.num("brucia_s")};
        if (s.silenziatore.toglie < 0 || s.silenziatore.toglie >= 1 || s.silenziatore.sente <= 0 || s.silenziatore.brucia_s <= 0) throw std::runtime_error(l.dove + ": «toglie» fra zero e uno, «sente» e «brucia_s» più di zero");
    }
    if (radice["miscela"].is_table()) {
        const auto l = r.dentro("miscela");
        s.miscela = {true, l.num("ricca"), l.num("povera")};
    }
    if (radice["cabane"].is_table()) {
        const auto l = r.dentro("cabane");
        s.piedi_cabane = {l.num("x_davanti"), l.num("z_davanti"), l.num("x_dietro"), l.num("z_dietro"), l.num("y")};
    }
    s.piena = radice["ala_superiore"]["piena"].value_or(1.0);
    s.gambe = {radice["carrello"]["gamba_davanti"].value_or(0.42), radice["carrello"]["gamba_dietro"].value_or(-0.34)};
    s.cerchio_tiene = radice["fusoliera"]["cerchio_tiene"].value_or(0.0), s.paracadute = radice["fusoliera"]["paracadute"].value_or(0), s.bombe_sotto_ali = radice["bombe"]["sotto_ali"].value_or(false), s.bombe_ai_fianchi = radice["bombe"]["ai_fianchi"].value_or(false);
    if (radice["centine"].is_table()) {
        const auto l = r.dentro("centine");
        s.centine = {l.num("tenuta"), l.num("scarico", 1.0), l.num("rinforzo", 1.0), giorno(l.t["rinforzate_dal"], l.dove)};
    }
    if (radice["difetti"].is_table()) {
        const auto l = r.dentro("difetti");
        s.difetti = {l.num("castello_g", 0.0), l.num("punte_g", 0.0), giorno(l.t["castello_rinforzato_dal"], l.dove), giorno(l.t["punte_rinforzate_dal"], l.dove), l.num("attacchi_g", 0.0), l.num("attacchi_varia", 0.0), l.num("coppia_varia", 0.0)};
        if (s.difetti.coppia_varia < 0 || s.difetti.coppia_varia > 0.3) throw std::runtime_error(l.dove + ": «coppia_varia» sta fra 0 e 0.3");
        if (s.difetti.attacchi_varia < 0 || s.difetti.attacchi_varia > 0.5) throw std::runtime_error(l.dove + ": «attacchi_varia» sta fra 0 e 0.5");
    }
    if (radice["faretti"].is_table()) {
        const auto l = r.dentro("faretti");
        s.faretto = {l.num("x"), l.num("y"), l.num("z"), l.num("forza"), l.num("cono"), l.num("in_giu")};
    }
    if (const auto* v = radice["serbatoi"].as_array())
        for (const auto& e : *v)
            if (const auto* t = e.as_table()) {
                const Lettore l{*t, percorso + " [[serbatoi]]"};
                s.serbatoi.push_back({l.testo("nome"), l.num("x"), l.num("y"), l.num("z"), l.num("sx"), l.num("sy"), l.num("sz"), l.num("parte"), (*t)["pressione"].value_or(false), (*t)["fuori"].value_or(false), (*t)["nell_ala"].value_or(false), (*t)["sganciabile"].value_or(false)});
            }
    if (const auto* v = radice["armi"].as_array())
        for (const auto& e : *v)
            if (const auto* t = e.as_table()) {
                const Lettore l{*t, percorso + " [[armi]]"};
                std::vector<Munizione> nastro;
                if (const auto* k = (*t)["cartucce"].as_array())
                    for (const auto& x : *k) nastro.push_back(munizione(x.value_or(std::string())));
                s.armi.push_back({l.testo("nome"), static_cast<int>(l.num("colpi")), l.num("cadenza"), l.num("v0"), l.num("massa_g"), l.num("x"), l.num("y"),
                                  l.num("z"), (*t)["sepolta"].value_or(false), std::move(nastro), (*t)["mobile"].value_or(false), (*t)["sopra_ala"].value_or(false), static_cast<int>(l.num("caricatore", 0.0)), l.num("alzo", 0.0),
                                  l.num("calibro_mm", 7.7), l.num("frena_km", 0.9), l.num("si_rovescia", 1.0), l.num("giri_colpo", 0.0), (*t)["fascia_giri"][0].value_or(0.0), (*t)["fascia_giri"][1].value_or(1e9),
                                  (*t)["gelo"][0].value_or(-15.0), (*t)["gelo"][1].value_or(-40.0), l.num("incrocio_m", 0.0), static_cast<int>(l.num("posto", 1.0)), l.num("cerchio", 0.44), giorno((*t)["a_portata_dal"], l.dove), l.num("arretra", 0.0), l.num("alza", 0.0), l.num("cambio_s", 0.0), (*t)["poppa"][0].value_or(0.0), (*t)["poppa"][1].value_or(0.0), (*t)["facoltativa"].value_or(false), l.num("pesa", 0.0), l.num("pesa_nastro", 0.0)});
                if (s.armi.back().mobile && !s.biposto()) throw std::runtime_error(l.dove + ": un'arma mobile vuole un osservatore");
            }
    return s;
}

Scheda Scheda::al(int g) const {
    Scheda s = *this;
    if (centine.rinforzate_dal >= 0 && g >= centine.rinforzate_dal) s.centine.tenuta *= centine.rinforzo, s.centine.scarico = 1;
    if (difetti.castello_dal >= 0 && g >= difetti.castello_dal) s.difetti.castello_g = 0;
    if (difetti.punte_dal >= 0 && g >= difetti.punte_dal) s.difetti.punte_g = 0;
    for (auto& a : s.armi) if (a.a_portata_dal >= 0 && g >= a.a_portata_dal) a.sepolta = false, a.x -= a.arretra, a.z += a.alza;
    if (const auto& c = coda_prima; c.fino_al >= 0 && g < c.fino_al) s.coda.x_deriva = c.x_deriva, s.coda.altezza = c.altezza, s.coda.corda_deriva = c.corda_deriva, s.coda.corda_timone = c.corda_timone, s.senza_deriva = true, s.piena_deriva = 1;
    if (const auto& m = motore_dopo; m.dal >= 0 && g >= m.dal)
        s.motore.riduzione = m.riduzione > 0 ? m.riduzione : s.motore.riduzione, s.motore.guasti_h = m.guasti_h, s.motore.nome = m.nome, s.motore.cavalli = m.cavalli, s.motore.giri = m.giri, s.motore.consumo_kg_h = m.consumo_kg_h, s.motore.rende = m.rende, s.storia.vmax_kmh = m.vmax_kmh, s.storia.tangenza = m.tangenza, s.storia.salita = m.salita;
    return s;
}

void Scheda::appendi(int quale) {
    carico = quale >= 0 && quale < static_cast<int>(carichi.size()) ? quale : -1;
    if (carico < 0) { bombe.quante = 0; return; }
    const auto& c = carichi[static_cast<std::size_t>(carico)];
    bombe.quante = c.quante(), bombe.kg = c.lotti.front().kg;
}
const SchedaLotto& Scheda::bomba(int n) const {
    static const SchedaLotto niente;
    if (carico < 0 || carichi.empty()) return niente;
    const auto& l = carichi[static_cast<std::size_t>(carico)].lotti;
    for (const auto& x : l) { if (n < x.quante) return x; n -= x.quante; }
    return l.back();
}

}  // namespace kots
