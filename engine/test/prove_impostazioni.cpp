// Le impostazioni, la tastiera, le mod, il rallentatore.
#include <doctest.h>

#include <filesystem>
#include <fstream>

#include "aspetto.hpp"
#include "enciclopedia.hpp"
#include "foglio_impostazioni.hpp"
#include "impostazioni.hpp"
#include "nucleo/dati.hpp"
#include "nucleo/duello.hpp"
#include "suono/sintesi.hpp"
#include "volo.hpp"

using namespace kots;
namespace fs = std::filesystem;

namespace {
struct Cartella {                  // una cartella tutta sua, che alla fine sparisce; e nessuna mod resta accesa
    std::string d;
    explicit Cartella(const char* n) : d((fs::temp_directory_path() / (std::string("ali-prove-") + n)).string()) { fs::remove_all(d), fs::create_directories(d); }
    ~Cartella() { dati::accendi({}), fs::remove_all(d); }
    std::string operator/(const char* f) const { return d + "/" + f; }
    void scrivi(const std::string& f, const std::string& s) const { fs::create_directories(fs::path(d + "/" + f).parent_path()), std::ofstream(d + "/" + f) << s; }
};
std::string aereo(const char* n) { return dati::serie() + "/aerei/" + n + ".toml"; }
}  // namespace

TEST_CASE("impostazioni: ogni voce ha una spiegazione, si salva e si rilegge, e torna com'era") {
    const Cartella c("imp");
    const auto& tutte = Impostazioni::tutte();
    auto a = Impostazioni::leggi(c / "i.toml", c / "topo.toml");
    for (std::size_t i = 0; i < tutte.size(); ++i) {
        CAPTURE(tutte[i].chiave);
        const int k = static_cast<int>(i);
        CHECK(Impostazioni::trova(tutte[i].chiave) == k);
        CHECK(std::string(tutte[i].spiega).size() > 20);
        CHECK(a.di_serie(k));
        CHECK((tutte[i].serie >= tutte[i].minimo && tutte[i].serie <= tutte[i].massimo));
        if (std::string(tutte[i].chiave) == "gioco.grado") continue;       // non è una scelta sua: muove le sei che seguono
        a.cambia(k, tutte[i].serie >= tutte[i].massimo ? -1 : 1);
        CHECK(!a.di_serie(k));
    }
    REQUIRE(a.salva());
    auto b = Impostazioni::leggi(c / "i.toml", c / "topo.toml");
    CHECK(b.errori.empty());
    for (std::size_t i = 0; i < tutte.size(); ++i) { CAPTURE(tutte[i].chiave); CHECK(b.valore(static_cast<int>(i)) == doctest::Approx(a.valore(static_cast<int>(i)))); }
    for (const auto g : {Capitolo_::video, Capitolo_::audio, Capitolo_::comandi, Capitolo_::gioco, Capitolo_::interfaccia}) b.ripristina(g);
    for (std::size_t i = 0; i < tutte.size(); ++i) CHECK(b.di_serie(static_cast<int>(i)));
}

TEST_CASE("impostazioni: un file scritto male non ferma niente, e si dice che cosa non si capisce") {
    const Cartella c("male");
    c.scrivi("i.toml", "suono.tutto = 9999\nschermo.modo = ciao\nboh = 3\n\n# un commento\nsuono.armi = nan\ntasto.fuoco = 41\nsuono.vento = 33\n");
    const auto a = Impostazioni::leggi(c / "i.toml");
    CHECK(a["suono.tutto"] == 100);              // dentro i limiti
    CHECK(a["schermo.modo"] == 0);
    CHECK(a["suono.vento"] == 35);               // al passo più vicino
    CHECK(a.tastiera.di_serie(Comando::fuoco));  // Esc non si dà
    CHECK(a.errori.size() == 4);
}

TEST_CASE("tastiera: un tasto fa una cosa sola, quelli di servizio non si toccano, e i testi seguono") {
    Tastiera t;
    for (int i = 0; i < COMANDI; ++i) {
        const auto c = static_cast<Comando>(i);
        CAPTURE(Tastiera::riga(c).chiave);
        CHECK(t.di(t.tasto(c)) == i);            // nessun doppione di serie
        CHECK(!Tastiera::di_servizio(t.tasto(c)));
        CHECK(!t.nome(c).empty());
    }
    CHECK(t.assegna(Comando::vista, 41) == -2);
    CHECK(t.assegna(Comando::vista, t.tasto(Comando::posto)) == static_cast<int>(Comando::posto));
    CHECK(t.tasto(Comando::posto) == 0);
    CHECK(t.nome(Comando::posto) == "nessuno");
    CHECK(t.di(25) == -1);                       // la V di prima è libera
    const Tastiera era = Tastiera::in_uso();
    Tastiera::in_uso() = {};
    CHECK(Tastiera::scrivi("{barra}: barra, {vista}: vista") == "frecce: barra, V: vista");
    Tastiera::in_uso().assegna(Comando::tira, 5);
    CHECK(Tastiera::scrivi("{barra}: barra") == "sinistra destra su B: barra");
    Tastiera::in_uso() = era;

    const Cartella c("tasti");                   // due che si scambiano il tasto, e uno senza
    auto a = Impostazioni::leggi(c / "i.toml");
    a.tastiera.assegna(Comando::vista, 23), a.tastiera.assegna(Comando::posto, 25), a.tastiera.togli(Comando::lampada);
    REQUIRE(a.salva());
    CHECK(Impostazioni::leggi(c / "i.toml").tastiera == a.tastiera);
}

TEST_CASE("schermo: in proporzione riempie un lato, stirata tutti e due, a multipli interi i punti sono quadrati") {
    for (const auto& [w, h] : {std::pair{1920, 1080}, {1366, 768}, {2560, 1600}, {1280, 1024}, {800, 480}, {3440, 1440}}) {
        CAPTURE(w); CAPTURE(h);
        const auto p = riquadro(w, h, Aspetto::Modo::proporzione), s = riquadro(w, h, Aspetto::Modo::stirata), i = riquadro(w, h, Aspetto::Modo::interi);
        CHECK((std::abs(p[2] - static_cast<float>(w)) < 1 || std::abs(p[3] - static_cast<float>(h)) < 1));
        CHECK(p[2] / p[3] == doctest::Approx(16.0 / 9).epsilon(0.002));
        CHECK((s[2] == static_cast<float>(w) && s[3] == static_cast<float>(h)));
        if (w >= 960 && h >= 540) CHECK((std::fmod(i[2], 960.0f) == 0 && std::fmod(i[3], 540.0f) == 0));
        for (const auto& q : {p, s, i}) CHECK((q[0] >= 0 && q[1] >= 0 && q[0] + q[2] <= static_cast<float>(w) + 0.5f && q[1] + q[3] <= static_cast<float>(h) + 0.5f));
    }
    Aspetto a;
    const std::array<std::uint8_t, 3> c{180, 90, 30};
    CHECK(regola_colore(c, a) == c);
    a.colore = 0;
    const auto g = regola_colore(c, a);
    CHECK((g[0] == g[1] && g[1] == g[2]));
    a.colore = 1, a.luce = 0.5;
    CHECK(regola_colore(c, a)[1] > 90);
    CHECK(regola_colore({0, 0, 0}, a)[0] == 0);
    CHECK(regola_colore({255, 255, 255}, a)[0] == 255);
}

TEST_CASE("suono: si spegne una famiglia e le altre restano come sono") {
    auto suona = [](std::array<float, FAMIGLIE> g, bool motore, bool colpi) {
        Sintesi s;
        s.famiglie(g);
        std::vector<float> tutto(2 * 48000), q(1600);
        for (int k = 0; k < 60; ++k) {
            QuadroSonoro z;
            z.t = k / 60.0;
            if (motore) { VoceMotore m; m.chi = 1, m.giri = 126, m.forza = 1, m.scarico = 9, m.canna.fill(1), z.motori.push_back(m); }
            if (colpi && k % 6 == 0) { Impulso i; i.t = z.t, i.specie = Specie::bocca, i.p = 60, i.f = 900, i.seme = static_cast<std::uint64_t>(k + 1), z.impulsi.push_back(i); }
            s.ricevi(z), s.suona(q.data(), 800), std::copy(q.begin(), q.end(), tutto.begin() + 1600 * k);
        }
        double e = 0;
        for (std::size_t i = tutto.size() / 2; i < tutto.size(); ++i) e += static_cast<double>(tutto[i] * tutto[i]);
        return std::sqrt(e / static_cast<double>(tutto.size() / 2));
    };
    const std::array<float, FAMIGLIE> uno{1, 1, 1, 1, 1, 1, 1}, senza{0, 1, 1, 1, 1, 1, 1}, armi_zitte{1, 1, 0, 1, 1, 1, 1};
    const double solo = suona(uno, true, false);
    CHECK(solo > 0.01);
    CHECK(suona(senza, true, false) < 0.01 * solo);
    CHECK(suona(armi_zitte, true, false) == doctest::Approx(solo));       // chi non suona non cambia niente
    CHECK(suona(senza, true, true) > 0.05 * solo);                        // i colpi si sentono ancora
}

TEST_CASE("suono: ogni rumore ha la sua famiglia") {
    CHECK(famiglia(Specie::bocca) == Famiglia::armi);
    CHECK(famiglia(Specie::scoppio) == Famiglia::scoppi);
    CHECK(famiglia(Specie::tela) == Famiglia::danni);
    CHECK(famiglia(Specie::cuore) == Famiglia::corpo);
    CHECK(famiglia(Specie::timbro) == Famiglia::carte);
    CHECK(famiglia(Timbro::vento) == Famiglia::vento);
}

TEST_CASE("velocità di gioco: la fisica è la stessa, e il duello al rallentatore ha un tempo a parte") {
    auto vola = [](double ritmo) {
        Volo v;
        Preferenze p;
        p.ritmo = ritmo, v.preferisce(p), v.da_capo();
        Tasti t;
        t.rollio = 0.4, t.beccheggio = 0.3;
        for (int i = 0; i < 180; ++i) v.avanza(1 / 60.0, t);
        return std::pair{v.mio().pos, v.al_rallentatore()};
    };
    const auto a = vola(1), b = vola(0.25);
    CHECK(norma(a.first - b.first) == 0);
    CHECK((!a.second && b.second));

    const Cartella c("duelli");
    auto l = LibroDuelli::leggi(c / "d.txt");
    CHECK(l.aggiungi({"mareno", 1, 1, 90, 1, false}));
    CHECK(l.aggiungi({"mareno", 1, 1, 40, 1, true}));
    const auto s = LibroDuelli::leggi(c / "d.txt").somma("mareno");
    CHECK((s.volte == 2 && s.vinti == 2 && s.svelto == 90 && s.svelto_lento == 40));
}

TEST_CASE("mod: solo le righe che cambiano, l'ultima ha ragione, e di serie non si tocca niente") {
    const Cartella c("mod");
    const Scheda prima = Scheda::carica(aereo("spad7"));
    c.scrivi("a/aerei/spad7.toml", "[masse]\nbenzina_l = 82.0\nolio_l = 7.0\n");
    c.scrivi("b/aerei/spad7.toml", "[masse]\nbenzina_l = 60.0\n");
    dati::accendi({c / "a", c / "b"});
    const Scheda due = Scheda::carica(aereo("spad7"));
    CHECK((due.masse.benzina_l == 60 && due.masse.olio_l == 7 && due.masse.acqua_l == prima.masse.acqua_l));
    CHECK(due.armi.size() == prima.armi.size());
    dati::accendi({c / "b", c / "a"});
    CHECK(Scheda::carica(aereo("spad7")).masse.benzina_l == 82);
    CHECK((dati::ritoccato(aereo("spad7"), "masse", "benzina_l") && !dati::ritoccato(aereo("spad7"), "masse", "acqua_l")));
    const auto righe = righe_di_scheda("aerei/spad7");
    CHECK(std::any_of(righe.begin(), righe.end(), [](const Dato& d) { return d.segno == 'M'; }));
    dati::accendi({});
    CHECK(Scheda::carica(aereo("spad7")).masse.benzina_l == prima.masse.benzina_l);
}

TEST_CASE("mod: gli elenchi si sovrappongono per nome; una copia intera non cambia niente") {
    const Cartella c("elenchi");
    REQUIRE(!dati::copia("aerei/caproni_ca3.toml", c / "copia").empty());
    const Scheda s = Scheda::carica(aereo("caproni_ca3"));
    dati::accendi({c / "copia"});
    const Scheda t = Scheda::carica(aereo("caproni_ca3"));
    CHECK((t.armi.size() == s.armi.size() && Velivolo::costruisci(t, 3).massa() == Velivolo::costruisci(s, 3).massa()));
    REQUIRE(!s.armi.empty());
    c.scrivi("meno/aerei/caproni_ca3.toml", "[[armi]]\nnome = \"" + s.armi[0].nome + "\"\ntogli = true\n");
    dati::accendi({c / "meno"});
    CHECK(Scheda::carica(aereo("caproni_ca3")).armi.size() + 1 == s.armi.size());
}

TEST_CASE("mod: quella d'esempio funziona, una rotta dice dove, e il foglio non la accende") {
    const Cartella c("prova");
    fs::create_directories(c / "mod");
    REQUIRE(!dati::nuova(c / "mod").empty());
    c.scrivi("mod/rotta/mod.toml", "nome = \"Rotta\"\n"), c.scrivi("mod/rotta/aerei/spad7.toml", "[masse]\n\nbenzina_l = = 3\n");
    c.scrivi("mod/vuota/mod.toml", "nome = \"Vuota\"\n");
    c.scrivi("mod/peso/mod.toml", "nome = \"Peso\"\n"), c.scrivi("mod/peso/aerei/spad7.toml", "[masse]\npilota = 9e9\n");
    c.scrivi("mod/ignota/mod.toml", "nome = \"Ignota\"\n"), c.scrivi("mod/ignota/aerei/fokker.toml", "nome = \"x\"\n");
    c.scrivi("mod/clima/mod.toml", "nome = \"Clima\"\n"), c.scrivi("mod/clima/clima/piave.toml", "[mesi]\nmassima = [1.0]\n");
    auto m = dati::cerca(c / "mod");
    REQUIRE(m.size() == 6);
    for (auto& x : m) {
        if (x.guasti.empty()) dati::prova(x);
        CAPTURE(x.id);
        CHECK(x.guasti.empty() == (x.id == "esempio"));
        if (x.id == "rotta") CHECK(x.guasti[0].find("riga 3") != std::string::npos);
    }
    CHECK(dati::accese().empty());               // provarle non le accende

    auto imp = Impostazioni::leggi(c / "i.toml");
    FoglioImpostazioni f(imp, c / "mod", Tela());
    using T = FoglioImpostazioni::Tasto;
    f.premi(T::foglio_prima);
    REQUIRE(f.foglio() == FoglioImpostazioni::mod);
    for (int i = 0; i < 6; ++i) f.premi(T::apri), f.premi(T::giu);
    CHECK(dati::Elenco::leggi(c / "mod/accese.txt").ordine == std::vector<std::string>{"esempio"});
    CHECK(f.cambiate_le_mod());
}

TEST_CASE("foglio delle impostazioni: ogni pagina si apre, si percorre e si disegna") {
    const Cartella c("foglio");
    fs::create_directories(c / "mod");
    auto imp = Impostazioni::leggi(c / "i.toml", c / "topo.toml");
    const Tastiera era = Tastiera::in_uso();
    FoglioImpostazioni f(imp, c / "mod", Tela());
    using T = FoglioImpostazioni::Tasto;
    Tela t;
    for (int p = 0; p < FoglioImpostazioni::FOGLI; ++p, f.premi(T::foglio)) {
        CAPTURE(p);
        CHECK(f.foglio() == p);
        for (int k = 0; k < f.righe() + 2; ++k) f.premi(T::giu), f.avanza(0.1), f.disegna(t);
        f.premi(T::su), f.premi(T::dopo), f.premi(T::serie), f.rotella(0, -3), f.rotella(900, -3), f.rotella(0, 9), f.disegna(t);
        for (int y = 45; y < 540; y += 9) f.clicca(200, y), f.premuto(-1);
        f.avanza(9);
    }
    f.premi(T::esci);
    Tastiera::in_uso() = era;
}
