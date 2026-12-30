// Il tavolo delle missioni: quello che si tocca è il file che si salva, e non lo si può rompere.
#include <doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <random>

#include "../app/editor.hpp"
#include "nucleo/dati.hpp"
#include "nucleo/obiettivi.hpp"

using namespace kots;
namespace fs = std::filesystem;
using T = TavoloMissioni::Tasto;
using F = TavoloMissioni::Fa;

namespace {
std::string nuova_cartella(const char* n) {
    const fs::path p = fs::temp_directory_path() / ("ali_di_rame_editor_" + std::string(n));
    fs::remove_all(p), fs::create_directories(p);
    return p.string();
}
void vai(TavoloMissioni& t, int foglio) { while (t.foglio() != foglio) t.premi(T::foglio); }
TEST_CASE("editor: le missioni del gioco reggono, e chi chiede l'impossibile viene avvertito") {
    int quante = 0;
    for (const auto& f : std::filesystem::directory_iterator(std::string(KOTS_DATI) + "/missioni")) {
        if (f.path().extension() != ".toml") continue;
        const auto m = Scenario::leggi(f.path().string());
        for (const auto& g : m.guasti()) FAIL_CHECK(m.titolo << ": " << g.testo);
        ++quante;
    }
    CHECK(quante == 14);
    auto m = Scenario::leggi(std::string(KOTS_DATI) + "/missioni/solstizio_2_i_ponti.toml");
    auto avverte = [&] {
        for (const auto& g : m.guasti()) if (g.testo.find("Servono le bombe") != std::string::npos) return !g.grave;
        return false;
    };
    CHECK_FALSE(avverte());
    m.carico = SENZA_BOMBE;
    CHECK(avverte());
}

}  // namespace

TEST_CASE("editor: si trova quello del gioco, se ne fa una copia, si salva e si ritrova fra le proprie") {
    const std::string d = nuova_cartella("copia");
    TavoloMissioni t(d, "");
    const int n = t.quante();
    REQUIRE(n >= 4);
    CHECK(t.premi(T::toglie) == F::niente);
    CHECK(t.quante() == n);                         // quelle del gioco non si buttano
    const std::string titolo = t.scenario().titolo;
    t.premi(T::modifica);
    REQUIRE(t.in_carta());
    CHECK_FALSE(t.da_salvare());
    t.premi(T::salva);
    CHECK(fs::exists(d + "/" + nome_file(titolo) + ".toml"));
    t.premi(T::esci);
    CHECK_FALSE(t.in_carta());
    CHECK(t.quante() == n + 1);
    CHECK(t.scenario().titolo == titolo);
    CHECK(t.scenario().id.find('/') == std::string::npos);
    t.premi(T::toglie), t.premi(T::toglie);         // la seconda volta va nel cestino
    CHECK(t.quante() == n);
    CHECK(fs::exists(d + "/cestino/" + nome_file(titolo) + ".toml"));
}

TEST_CASE("editor: si aggiunge, si annulla, si rifà; il file segue") {
    TavoloMissioni t(nuova_cartella("annulla"), "");
    t.premi(T::nuova);
    const std::string prima = t.scenario().a_testo();
    vai(t, TavoloMissioni::voli);
    const auto voli = t.scenario().voli.size();
    t.premi(T::nuova);
    CHECK(t.scenario().voli.size() == voli);        // non c'è ancora: si sta indicando dove
    t.premi(T::dopo), t.premi(T::apri);
    CHECK(t.scenario().voli.size() == voli + 1);
    t.premi(T::dopo), t.premi(T::dopo), t.premi(T::dopo);
    t.premi(T::annulla);                            // tre scatti della stessa voce, un passo solo
    t.premi(T::annulla);
    CHECK(t.scenario().a_testo() == prima);
    t.premi(T::rifai);
    CHECK(t.scenario().voli.size() == voli + 1);
}

TEST_CASE("editor: si scrive un titolo con gli accenti, e una bozza lasciata non va persa") {
    const std::string d = nuova_cartella("scrive");
    TavoloMissioni t(d, "");
    t.premi(T::nuova), t.premi(T::apri);
    REQUIRE(t.scrive());
    for (int i = 0; i < 80; ++i) t.premi(T::cancella);
    t.scrivi("Perché no\n?"), t.scrivi("è"), t.premi(T::cancella), t.premi(T::apri);
    CHECK(t.scenario().titolo == "Perché no?");
    CHECK(t.da_salvare());
    t.premi(T::esci);
    CHECK(t.in_carta());                            // chiede prima
    t.premi(T::esci);
    CHECK_FALSE(t.in_carta());
    CHECK(Scenario::leggi(d + "/cestino/ultima_bozza.toml").titolo == "Perché no?");
}

TEST_CASE("editor: quello che si esporta torna uguale, e quello che non si capisce non entra") {
    const std::string d = nuova_cartella("scambio");
    TavoloMissioni t(d, "");
    const std::string testo = t.da_copiare(), fuori = d + "_fuori.toml";
    const int n = t.quante();
    CHECK(t.esporta(fuori));
    CHECK(t.ricevi_file(fuori));
    CHECK(t.da_copiare() == testo);
    CHECK(t.ricevi(testo));
    CHECK(t.quante() == n + 2);                     // la stessa due volte: due file
    CHECK_FALSE(t.ricevi("missione = 1\ntitolo = 3\n"));
    CHECK_FALSE(t.avviso().empty());
    CHECK_FALSE(t.ricevi_file(d));
    CHECK(t.quante() == n + 2);
    std::ofstream(d + "/rotta.toml") << "missione = ";
    TavoloMissioni u(d, "");
    CHECK(u.quante() == n + 3);                     // un file guasto si vede, con il perché, e non ferma gli altri
    fs::remove(fuori);
}

TEST_CASE("editor: si annulla mentre si sta posando, e il volo che non c'è più non riceve tappe") {
    TavoloMissioni t(nuova_cartella("annulla"), "");
    t.premi(T::nuova);
    vai(t, TavoloMissioni::voli);
    while (!t.scenario().voli.empty()) t.premi(T::toglie);
    t.premi(T::nuova), t.premi(T::apri);                                    // un volo posato in mezzo alla carta
    REQUIRE(t.scenario().voli.size() == 1);
    const auto prima = t.scenario().voli[0].rotta.size();
    for (int i = 0; i < 40 && t.scenario().voli[0].rotta.size() == prima; ++i) t.premi(T::giu), t.premi(T::apri), t.scrive() ? void(t.premi(T::esci)) : void(t.premi(T::apri));
    REQUIRE(t.scenario().voli[0].rotta.size() == prima + 1);                // si sta ancora posando: la tappa dopo
    while (!t.scenario().voli.empty()) t.premi(T::annulla);
    t.premuto(480, 270, false), t.lasciato(), t.premi(T::apri);
    CHECK(Scenario::da_testo(t.scenario().a_testo()).a_testo() == t.scenario().a_testo());
}

TEST_CASE("editor: un clic su un avviso che intanto è sparito non fa niente") {
    TavoloMissioni t(nuova_cartella("avviso"), "");
    Tela tela;
    t.premi(T::nuova);
    vai(t, TavoloMissioni::scopi);
    while (t.scenario().scopi.size() < 8) t.premi(T::nuova);
    vai(t, TavoloMissioni::voli);
    while (!t.scenario().voli.empty()) t.premi(T::toglie);                  // otto scopi, e nessuno da abbattere
    REQUIRE(t.scenario().guasti().size() > 4);
    t.disegna(tela);
    vai(t, TavoloMissioni::scopi);
    while (!t.scenario().scopi.empty()) t.premi(T::toglie);                 // l'elenco si accorcia, e non si ridisegna
    REQUIRE(t.scenario().guasti().size() <= 1);
    vai(t, TavoloMissioni::terra);
    const std::string prima = t.scenario().a_testo();
    for (int y = 436; y < 494; y += 2) t.premuto(700, y, false), t.lasciato();
    CHECK(t.foglio() == TavoloMissioni::terra);
    CHECK(t.scenario().a_testo() == prima);
}

TEST_CASE("editor: mille mosse a caso, e la bozza si rilegge sempre uguale") {
  for (const unsigned dado : {1918u, 15u, 39u, 42u}) {
    CAPTURE(dado);
    TavoloMissioni t(nuova_cartella("caso"), "");
    Tela tela;
    std::mt19937 g(dado);
    t.premi(T::nuova);
    static constexpr T TUTTI[]{T::su, T::giu, T::giu, T::giu, T::prima, T::dopo, T::dopo, T::meno, T::piu, T::foglio, T::foglio_prima, T::apri, T::apri, T::cancella, T::toglie, T::nuova, T::nuova, T::nuova, T::annulla, T::rifai, T::avvicina, T::allontana, T::carta_su, T::carta_destra};
    int storte = 0, vuote = 0;
    for (int i = 0; i < 6000; ++i) {
        t.avanza(0.4);
        if (i % 12 == 0) t.disegna(tela);
        const int x = static_cast<int>(g() % 960), y = static_cast<int>(g() % 440) + 40;
        if (g() % 4 == 0) {
            t.premuto(x, y, g() % 20 == 0);
            const int x1 = static_cast<int>(g() % 960), y1 = static_cast<int>(g() % 540);      // prima uno e poi l'altro: così il caso è lo stesso con tutti i compilatori
            if (g() % 2) t.mosso(x1, y1);
            t.lasciato();
        } else t.premi(TUTTI[g() % std::size(TUTTI)]);
        if (t.scrive() && g() % 3 == 0) t.scrivi("à\"\\b");
        if (!t.in_carta()) t.premi(T::nuova);
        if (i % 5) continue;
        const std::string a = t.scenario().a_testo();
        try { storte += Scenario::da_testo(a).a_testo() != a; } catch (const std::exception& e) { ++storte; if (storte < 4) MESSAGE(std::string(e.what()) << "\n" << a); }
        vuote += t.scenario().voli.empty();
    }
    CHECK(storte == 0);
    CHECK(vuote < 1200);
  }
}

TEST_CASE("editor: in volo ci va solo una missione che regge, e gli obiettivi sanno chi l'ha scritta") {
    TavoloMissioni t(nuova_cartella("vola"), "");
    CHECK(t.premi(T::vola) == F::vola);
    CHECK(t.ordine().scenario != nullptr);
    t.premi(T::nuova);
    CHECK(t.premi(T::vola) == F::vola);
    vai(t, TavoloMissioni::scopi);
    while (!t.scenario().scopi.empty()) t.premi(T::toglie);
    CHECK(t.premi(T::vola) == F::niente);
    Obiettivi o;
    o.missione(1, "missione:bozza");
    CHECK(o.conto("missioni") == 0);
    o.missione(1, "missione:gioco/a"), o.missione(1, "missione:gioco/a"), o.missione(1, "missione:gioco/b"), o.missione(2, "missione:mia"), o.missione(1, "missione:una_mod/c");
    CHECK(o.conto("missioni_gioco") == 2);
    CHECK(o.conto("missioni_vostre") == 0);
    o.missione(1, "missione:mia");
    CHECK(o.conto("missioni_vostre") == 1);
}

TEST_CASE("editor: una campagna scritta va avanti da sola, per la strada giusta") {
    TavoloMissioni t(nuova_cartella("campagna"), "");
    // ogni seguito delle missioni del gioco c'è davvero
    std::vector<std::string> file;
    for (const auto& f : fs::directory_iterator(dati::serie() + "/missioni")) if (f.path().extension() == ".toml") file.push_back(f.path().stem().string());
    for (const auto& f : file) {
        const Scenario s = Scenario::leggi(dati::serie() + "/missioni/" + f + ".toml");
        for (const auto& q : {s.poi_bene, s.poi_male}) if (!q.empty()) CHECK_MESSAGE(std::find(file.begin(), file.end(), q) != file.end(), f, " → ", q);
        CHECK(Scenario::da_testo(s.a_testo()).poi_bene == s.poi_bene);
    }
    t.segna({"missione:gioco/solstizio_1_la_prima_mattina", 0, 1, 300, 1, false});
    CHECK(t.scenario().id == "gioco/solstizio_2_i_ponti");
    t.segna({"missione:gioco/solstizio_2_i_ponti", 0, 2, 300, 0, false});
    CHECK(t.scenario().id == "gioco/solstizio_2_a_volo_radente");
    t.segna({"missione:gioco/solstizio_2_a_volo_radente", 0, 0, 30, 0, false});       // interrotta: non è successo niente
    CHECK(t.scenario().id == "gioco/solstizio_2_a_volo_radente");
    // un seguito non esce dalla sua cartella
    CHECK(nome_seguito("../../casa") == "casa");
}
