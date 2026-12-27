// Le missioni scritte: il file, i controlli, e come si volano.
#include <doctest.h>

#include <filesystem>
#include <fstream>

#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
V3 geo(double la, double lo, double q = 0) { V3 p = Teatro::piave().da_geo(la, lo); return p.z = q, p; }
Scenario piena() {
    Scenario s = Scenario::nuovo();
    s.titolo = "La \"prova\" di Zenson", s.autore = "Chi prova", s.limite = 40, s.compagni = 2;
    Scenario::Volo c;
    c.nome = "La scorta", c.aereo = 1, c.quanti = 2, c.fa = Scenario::Volo::Fa::scorta, c.di = 0, c.p = geo(45.84, 12.475, 2200), c.entra = 2;
    s.voli.push_back(c);
    Scenario::Roba r;
    r.che = Scenario::Roba::Che::deposito, r.nome = "Il deposito", r.p = geo(45.80, 12.50), r.quanti = 10;
    s.robe.push_back(r);
    r.che = Scenario::Roba::Che::pallone, r.nome = "Il pallone", r.p = geo(45.79, 12.47), r.quota = 700;
    s.robe.push_back(r);
    Scenario::Scopo q;
    q.che = Scenario::Scopo::Che::distruggi, q.chi = 1, q.facoltativo = true;
    s.scopi.push_back(q);
    Scenario::Evento e;
    e.quando = Scenario::Evento::Quando::scopo, e.chi = 0, e.testo = "Bravi: adesso il pallone";
    s.eventi.push_back(e);
    return s;
}
std::string sbaglio(const std::string& t) {
    try { Scenario::da_testo(t); } catch (const std::runtime_error& e) { return e.what(); }
    return "";
}
std::string cambia(std::string s, const std::string& a, const std::string& b) {
    const auto i = s.find(a);
    REQUIRE(i != std::string::npos);
    return s.replace(i, a.size(), b);
}
struct Volata_ { std::unique_ptr<Sortita> s; std::unique_ptr<Scena> z; std::vector<std::string> detto; };
Volata_ vola(const Scenario& m, double secondi, std::uint64_t seme = 3) {
    Volata_ r;
    r.s = std::make_unique<Sortita>(m.ordine(seme)), r.z = r.s->apri(nullptr);
    for (int i = 0; i < static_cast<int>(secondi * 60) && !r.s->finita(*r.z); ++i) {
        r.z->corpi[0].comandi = r.s->da_solo(*r.z);
        r.s->comanda(*r.z), r.z->avanza(1 / 60.0), r.s->passo(*r.z, 1 / 60.0);
        if (!r.s->dice.empty()) r.detto.push_back(r.s->dice), r.s->dice.clear();
    }
    return r;
}
}  // namespace

TEST_CASE("missione scritta: il file riletto è la stessa missione") {
    const Scenario a = piena(), b = Scenario::da_testo(a.a_testo());
    CHECK(b.a_testo() == a.a_testo());
    CHECK(b.titolo == a.titolo);
    REQUIRE(b.voli.size() == 2);
    CHECK(b.voli[1].di == 0);
    CHECK(norma(b.voli[1].p - a.voli[1].p) < 2);
    CHECK(std::abs(std::remainder(b.prua - a.prua, 2 * PI)) < 0.01);
    REQUIRE(b.scopi.size() == 2);
    CHECK(b.scopi[1].chi == 1);
    CHECK(b.scopi[1].facoltativo);
    for (const auto& g : a.guasti()) { INFO(g.testo); CHECK_FALSE(g.grave); }
    const auto dove = std::filesystem::temp_directory_path() / "ali_prova_missione" / "una.toml";
    REQUIRE(a.salva(dove.string()));
    CHECK(Scenario::leggi(dove.string()).id == "una");
    std::filesystem::remove_all(dove.parent_path());
}

TEST_CASE("missione scritta: due nomi uguali non si confondono") {
    Scenario a = piena();
    a.voli[1].nome = a.voli[0].nome, a.scopi[0].chi = 1, a.voli[1].fa = Scenario::Volo::Fa::caccia;
    const Scenario b = Scenario::da_testo(a.a_testo());
    CHECK(b.scopi[0].chi == 1);
    CHECK(b.voli[1].nome != b.voli[0].nome);
}

TEST_CASE("missione scritta: un file guasto si rifiuta con una frase") {
    const std::string t = piena().a_testo();
    CHECK(sbaglio("ciao = [").find("riga") != std::string::npos);
    CHECK(sbaglio("titolo = \"x\"").find("missione = 1") != std::string::npos);
    CHECK(sbaglio(cambia(t, "missione = 1", "missione = 99")).find("più nuova") != std::string::npos);
    CHECK(sbaglio(cambia(t, "quanti = 2", "quanti = 999")).find("quanti") != std::string::npos);
    CHECK(sbaglio(cambia(t, "bravura = 0.50", "bravura = nan")).find("bravura") != std::string::npos);
    CHECK(sbaglio(cambia(t, "di = \"Il ricognitore\"", "di = \"Nessuno\"")).find("Nessuno") != std::string::npos);
    CHECK(sbaglio(cambia(t, "albatros_d3_oef153", "../../etc/passwd")).find("qui non c'è") != std::string::npos);
    CHECK(sbaglio(cambia(t, "data = \"1918", "data = \"1917-01-01\" #")).find("data") != std::string::npos);
    CHECK(sbaglio(std::string(Scenario::PESO + 1, '#')).find("grande") != std::string::npos);
    std::string tanti = t;
    for (int i = 0; i < 20; ++i) tanti += "\n[[volo]]\npunto = [45.8, 12.4, 1000]\n";
    CHECK(sbaglio(tanti).find("al massimo") != std::string::npos);
    const Scenario lungo = Scenario::da_testo(cambia(t, "autore = \"Chi prova\"", "autore = \"" + std::string(500, 'a') + "\""));
    CHECK(lungo.autore.size() == Scenario::NOME);
    // tagliato in un punto qualunque: o si legge, o lo dice. Mai altro
    for (std::size_t n = 0; n < t.size(); n += 37) { try { (void)Scenario::da_testo(t.substr(0, n)).guasti(); } catch (const std::runtime_error&) {} }
}

TEST_CASE("missione scritta: chi si toglie porta via chi lo nominava") {
    Scenario s = piena();
    s.togli_volo(0);
    REQUIRE(s.voli.size() == 1);
    CHECK(s.voli[0].fa == Scenario::Volo::Fa::caccia);
    REQUIRE(s.scopi.size() == 1);
    CHECK(s.scopi[0].chi == 1);
    CHECK(s.eventi.empty());
    s.togli_roba(0);
    CHECK(s.scopi[0].chi == 0);
    s.togli_roba(0);
    CHECK(s.scopi.empty());
    const auto g = s.guasti();
    REQUIRE_FALSE(g.empty());
    CHECK(g[0].grave);
}

TEST_CASE("missione scritta: i controlli vedono quello che non torna") {
    auto dice = [](const Scenario& s, const char* che) { for (const auto& g : s.guasti()) if (g.testo.find(che) != std::string::npos) return true; return false; };
    Scenario s = piena();
    s.voli[0].fa = Scenario::Volo::Fa::scorta, s.voli[0].di = 1;
    CHECK(dice(s, "a vicenda"));
    s = piena(), s.scopi[0].quanti = 5;
    CHECK(dice(s, "più aerei"));
    s = piena(), s.robe[0].p = geo(45.70, 12.30);
    CHECK(dice(s, "parte sbagliata"));
    s = piena(), s.voli[1].entra = -1;
    CHECK(dice(s, "non entrerà mai"));
    s = piena(), s.campo = casa_di(1);
    CHECK(dice(s, "altra parte"));
}

TEST_CASE("missione scritta: si apre com'è scritta, e la guerra non ci entra") {
    Scenario s = piena();
    s.retrovie = false, s.compagni = 0;
    auto r = vola(s, 5);
    CHECK(r.z->corpi.size() == 2);             // la scorta arriva dopo due minuti
    CHECK(r.z->palloni.size() == 1);
    CHECK(r.z->retrovie.size() == 1);
    CHECK(norma(r.z->corpi[0].pos - s.p) < 600);
    s.voli[1].entra = 0;
    CHECK(vola(s, 5).z->corpi.size() == 4);
}

TEST_CASE("missione scritta: raggiungere, resistere, tornare; e gli eventi parlano una volta sola") {
    Scenario s = Scenario::nuovo();
    s.voli.clear(), s.scopi.clear(), s.retrovie = false;
    Scenario::Scopo q;
    q.che = Scenario::Scopo::Che::raggiungi, q.p = s.rotta[0].p, q.raggio = 700;
    s.scopi.push_back(q);
    q.che = Scenario::Scopo::Che::resisti, q.minuti = 1;
    s.scopi.push_back(q);
    Scenario::Evento e;
    e.minuti = 0.2, e.testo = "Occhio al sole";
    s.eventi.push_back(e);
    e.quando = Scenario::Evento::Quando::scopo, e.chi = 0, e.testo = "Ecco il Piave", s.eventi.push_back(e);
    const auto r = vola(s, 400);
    CHECK(r.s->compiuto());
    CHECK(std::count(r.detto.begin(), r.detto.end(), "Occhio al sole") == 1);
    CHECK(std::count(r.detto.begin(), r.detto.end(), "Ecco il Piave") == 1);
    CHECK(r.s->partita(*r.z).esito == 1);
}

TEST_CASE("missione scritta: chi lascia passare il tempo l'ha persa, e il rapporto lo dice") {
    Scenario s = Scenario::nuovo();
    s.limite = 0.5, s.voli[0].p = geo(45.95, 12.60, 2000), s.voli[0].rotta = {geo(45.96, 12.65, 2000)};
    const auto r = vola(s, 60);
    CHECK_FALSE(r.s->compiuto());
    const Esito e = r.s->esito(*r.z);
    CHECK_FALSE(e.compiuto);
    CHECK(std::any_of(e.righe.begin(), e.righe.end(), [&](const std::string& x) { return x == s.male; }));
}

TEST_CASE("missione scritta: due con lo stesso nome non si volano, perché gli scopi li chiamano per nome") {
    Scenario s = piena();
    s.robe[1].nome = s.robe[0].nome;
    const auto g = s.guasti();
    REQUIRE_FALSE(g.empty());
    CHECK(g.front().grave);
}

// ---------------------------------------------------------------- Vittorio Veneto: chi cammina, chi aspetta il pane, che cosa si difende

namespace {
Scenario ottobre() {
    Scenario s = Scenario::nuovo();
    s.giorno = giorno_di(1918, 10, 28), s.ora = 11, s.voli.clear(), s.scopi.clear(), s.robe.clear(), s.rotta.clear();
    s.aereo = 17, s.campo = "S. Pelagio", s.compagni = 0, s.carico = -1, s.da_terra = false, s.retrovie = false;
    s.p = geo(45.840, 12.128, 500), s.prua = PI / 2;
    Scenario::Roba r;
    r.che = Scenario::Roba::Che::ponte, r.nome = "Il ponte", r.nostra = true, r.p = geo(45.86040, 12.11373), r.b = geo(45.86139, 12.11367);
    s.robe.push_back(r);
    r.che = Scenario::Roba::Che::fanteria, r.nome = "Il battaglione", r.p = geo(45.8690, 12.1200), r.b = geo(45.8760, 12.1290), r.quanti = 8;
    s.robe.push_back(r);
    r.che = Scenario::Roba::Che::colonna, r.nome = "I carri", r.nostra = false, r.p = geo(45.9130, 12.3800), r.b = geo(45.9500, 12.4950), r.quanti = 6;
    s.robe.push_back(r);
    Scenario::Scopo q;
    q.che = Scenario::Scopo::Che::rifornisci, q.p = geo(45.8735, 12.1245), q.raggio = 450, q.quanti = 3;
    s.scopi.push_back(q);
    return s;
}
bool grave(const Scenario& s) {
    const auto g = s.guasti();
    return std::any_of(g.begin(), g.end(), [](const auto& x) { return x.grave; });
}
}  // namespace

TEST_CASE("missione scritta: colonne, ceste e ponti da difendere restano nel file") {
    Scenario a = ottobre();
    Scenario::Scopo q;
    q.che = Scenario::Scopo::Che::proteggi, q.cosa = true, q.chi = 0;
    a.scopi.push_back(q);
    const Scenario b = Scenario::da_testo(a.a_testo());
    CHECK(b.a_testo() == a.a_testo());
    REQUIRE(b.robe.size() == 3);
    CHECK(std::hypot(b.robe[1].b.x - a.robe[1].b.x, b.robe[1].b.y - a.robe[1].b.y) < 2);
    REQUIRE(b.scopi.size() == 2);
    CHECK(b.scopi[1].cosa);
    CHECK(b.scopi[1].chi == 0);
    CHECK_FALSE(grave(b));
    a.togli_roba(0);                               // se ne va il ponte: e con lui chi lo doveva difendere
    CHECK(a.scopi.size() == 1);
}

TEST_CASE("missione scritta: chi non arriva da nessuna parte, e chi chiede troppe ceste") {
    Scenario s = ottobre();
    s.robe[2].b = s.robe[2].p;
    CHECK(grave(s));
    s = ottobre(), s.scopi[0].quanti = 7;          // lo SVA ne porta sei
    CHECK(grave(s));
    s = ottobre(), s.giorno = armistizio();
    CHECK_FALSE(grave(s));
    s.giorno = armistizio() + 1;
    CHECK(grave(s));
}

TEST_CASE("missione scritta: chi è in marcia sta sulla strada e va dove deve") {
    const Scenario m = ottobre();
    Sortita s(m.ordine(3));
    auto z = s.apri(nullptr);
    const Retrovia* carri = nullptr;
    for (const auto& r : z->retrovie) if (r.tipo == Retro::convoglio && !r.marcia.fanti) carri = &r;
    REQUIRE(carri);
    const V3 meta = m.robe[2].b, prima = carri->p;
    CHECK(carri->marcia.via.size() > 2);           // la strada c'è, e non è una riga dritta
    for (int i = 0; i < 60 * 60; ++i) {
        z->corpi[0].comandi = s.da_solo(*z);
        s.comanda(*z), z->avanza(1 / 60.0), s.passo(*z, 1 / 60.0);
    }
    for (const auto& r : z->retrovie) if (r.tipo == Retro::convoglio && !r.marcia.fanti) carri = &r;
    CHECK(std::hypot(carri->p.x - prima.x, carri->p.y - prima.y) > 30);
    CHECK(std::hypot(carri->p.x - meta.x, carri->p.y - meta.y) < std::hypot(prima.x - meta.x, prima.y - meta.y) + 100);
}

TEST_CASE("missione scritta: le ceste arrivano a chi aspetta") {
    const auto v = vola(ottobre(), 500);
    CHECK(v.s->esito(*v.z).compiuto);
}

TEST_CASE("missione scritta: la campagna di Vittorio Veneto si tiene, dal ponte alle tre del pomeriggio") {
    const auto posto = std::filesystem::path(KOTS_DATI) / "missioni";
    std::vector<std::string> strada{"veneto_1_un_ponte_solo"};
    int giorno = 0;
    for (std::size_t i = 0; i < strada.size(); ++i) {
        CAPTURE(strada[i]);
        REQUIRE(std::filesystem::exists(posto / (strada[i] + ".toml")));
        const Scenario s = Scenario::leggi((posto / (strada[i] + ".toml")).string());
        CHECK(s.giorno >= giorno);
        giorno = std::max(giorno, s.giorno);
        for (const auto& poi : {s.poi_bene, s.poi_male}) if (!poi.empty() && std::find(strada.begin(), strada.end(), poi) == strada.end()) strada.push_back(poi);
    }
    CHECK(strada.size() == 6);
    CHECK(giorno == armistizio());
}
