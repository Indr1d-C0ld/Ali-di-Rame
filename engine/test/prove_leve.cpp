// Le leve: profili, assi, pulsanti, la schermata per regolarle

#include <doctest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>

#include "banco_leve.hpp"
#include "leve.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Periferica leva(std::uint16_t casa, std::uint16_t prodotto, const std::string& nome, int assi = 4, int tasti = 17) {
    Periferica p;
    p.id = 7, p.nome = nome, p.casa = casa, p.prodotto = prodotto, p.assi.assign(S(assi), 0.0), p.tasti.assign(S(tasti), false), p.cappelli.assign(1, 0);
    return p;
}
Periferica pad(const std::string& marca) {
    Periferica p = leva(0, 0, "Controller", 6, 26);
    p.tipo = Periferica::Tipo::pad, p.marca = marca, p.cappelli.clear();
    return p;
}
const std::string DI_SERIE = KOTS_DATI "/leve";
std::string mia() {
    static int k = 0;
    const auto d = std::filesystem::temp_directory_path() / ("kots_leve_" + std::to_string(reinterpret_cast<std::uintptr_t>(&k) % 100000) + "_" + std::to_string(++k));
    std::filesystem::remove_all(d);
    return d.string();
}
}  // namespace

TEST_CASE("leve: tutta la libreria si legge, e ogni profilo riscritto torna uguale") {
    const Leve l(DI_SERIE);
    CHECK(l.errori.empty());
    CHECK(l.libreria().size() >= 15);
    std::set<std::string> nomi;
    for (const auto& p : l.libreria()) {
        CAPTURE(p.nome);
        CHECK(nomi.insert(p.nome).second);
        CHECK_FALSE(p.nota.empty());
        const Profilo q = Profilo::da_testo(p.testo(), "prova");
        CHECK(q.testo() == p.testo());
        for (int f = ASSI_DI_VOLO; f < FUNZIONI; ++f) CHECK(q.tasti[S(f)] == p.tasti[S(f)]);
        if (p.nota.find("Airbus") != std::string::npos || p.nome.find("Sidestick") != std::string::npos) CHECK_FALSE(p.tasti[static_cast<std::size_t>(Funzione::posto)].empty());      // sui biposto si passa dietro senza lasciare la leva
        // nessun comando fa due cose
        std::set<std::string> prese;
        for (int f = ASSI_DI_VOLO; f < FUNZIONI; ++f) for (const auto& d : p.tasti[S(f)]) CHECK(prese.insert(p.nome_presa(d)).second);
        if (p.sagoma != "manetta" && p.sagoma != "pedaliera") {
            CHECK(p.assi[0].da.che == Presa::Che::asse);
            CHECK(p.assi[1].da.che == Presa::Che::asse);
            CHECK_FALSE(p.tasti[static_cast<std::size_t>(Funzione::fuoco)].empty());
        }
    }
}

TEST_CASE("leve: ogni apparecchio trova il suo profilo, dal numero o dal nome") {
    const auto quale = [](const Periferica& p) { Leve l(DI_SERIE); l.aggiorna({p}); return l.attaccate()[0].profilo.nome; };
    CHECK(quale(leva(0x044f, 0x0405, "qualunque")) == "Thrustmaster TCA Sidestick Airbus");
    CHECK(quale(leva(0, 0, "Thrustmaster T.A320 Pilot")) == "Thrustmaster TCA Sidestick Airbus");
    CHECK(quale(leva(0x046d, 0xc215, "Logitech Extreme 3D")) == "Logitech Extreme 3D Pro");
    CHECK(quale(leva(0x0738, 0x2221, "Saitek Pro Flight X-56 Rhino Stick")) == "Logitech X-55 e X-56, barra");
    CHECK(quale(leva(0, 0, "Saitek Pro Flight X-56 Rhino Throttle")) == "Logitech X-55 e X-56, manetta");
    CHECK(quale(leva(0, 0, "WINWING Orion Joystick")) == "WinWing (WinCtrl), barra");
    CHECK(quale(leva(0x1234, 0x5678, "Marca mai vista")) == "Joystick generico");
    CHECK(quale(pad("xbox")) == "Xbox 360, One e Series");
    CHECK(quale(pad("playstation")) == "PlayStation 3, 4 e 5");
    CHECK(quale(pad("")) == "Gamepad generico");
}

TEST_CASE("leve: il TCA comanda dalla parte giusta") {
    Leve l(DI_SERIE);
    Periferica p = leva(0x044f, 0x0405, "T.A320 Pilot");
    const auto con = [&](double x, double y, double z, double s) { p.assi = {x, y, z, s}; l.aggiorna({p}); Tasti t; l.in(t); return t; };
    con(0, 0, 0, 0.2);
    CHECK(con(1, 0, 0, 0.2).rollio == doctest::Approx(1));                // a destra: ala destra giù
    CHECK(con(0, 1, 0, 0.2).beccheggio == doctest::Approx(1));            // indietro: si tira
    CHECK(con(0, 0, 1, 0.2).imbardata == doctest::Approx(1));             // torsione a destra: piede destro
    CHECK(con(0.03, -0.03, 0.05, 0.2).rollio == 0);                       // la zona morta
    CHECK(con(0.3, 0, 0, 0.2).rollio < 0.3);                              // dolce al centro
    CHECK(con(0.3, 0, 0, 0.2).rollio > 0.1);
    CHECK(con(-1, 0, 0, 0.2).rollio == doctest::Approx(-1));
    CHECK(con(0, 0, 0, -1).manetta_a == doctest::Approx(1));              // levetta avanti: tutto gas
    CHECK(con(0, 0, 0, 1).manetta_a == doctest::Approx(0));
}

TEST_CASE("leve: la manetta non scatta appena si attacca l'apparecchio, e la tastiera la riprende") {
    Leve l(DI_SERIE);
    Periferica p = leva(0x044f, 0x0405, "T.A320 Pilot");
    p.assi[3] = 1;                                                         // la levetta è rimasta indietro
    l.aggiorna({p});
    Tasti t;
    l.in(t);
    CHECK(t.manetta_a < 0);                                                // il motore resta com'era
    p.assi[3] = 0.6, l.aggiorna({p}), t = Tasti{}, l.in(t);
    CHECK(t.manetta_a > 0.1);
    t = Tasti{}, t.manetta = 1, l.in(t);
    t = Tasti{}, l.in(t);
    CHECK(t.manetta_a < 0);
}

TEST_CASE("leve: il volo sente la mano, e la manetta arriva dove sta la levetta") {
    Volo v(0);
    Tasti t;
    t.diretta = true, t.rollio = 0.5, t.manetta_a = 0.4;
    for (int i = 0; i < 30; ++i) v.avanza(1 / 60.0, t);
    CHECK(v.mio().comandi.rollio == doctest::Approx(0.5));
    CHECK(v.manetta() == doctest::Approx(0.4));
    t.rollio = -1, v.avanza(1 / 60.0, t), v.avanza(1 / 60.0, t), v.avanza(1 / 60.0, t), v.avanza(1 / 60.0, t);
    CHECK(v.mio().comandi.rollio == doctest::Approx(-1));                  // quattro quadri, non mezzo secondo
}

TEST_CASE("leve: pulsanti, cappello e grilletti dei pad") {
    Leve l(DI_SERIE);
    Periferica p = pad("xbox");
    l.aggiorna({p});
    p.tasti[2] = true, l.aggiorna({p});
    REQUIRE(l.premute().size() == 1);
    CHECK(l.premute()[0] == Funzione::vista);
    l.aggiorna({p});
    CHECK(l.premute().empty());                                            // tenuto non è premuto di nuovo
    p.tasti[2] = false, p.assi[5] = 1, l.aggiorna({p});
    Tasti t;
    l.in(t);
    CHECK(t.imbardata == doctest::Approx(1));                              // grilletto destro: piede destro
    p.assi[5] = 0, p.assi[4] = 1, l.aggiorna({p}), t = Tasti{}, l.in(t);
    CHECK(t.imbardata == doctest::Approx(-1));
    p.assi[4] = 0, p.assi[3] = -1, l.aggiorna({p}), t = Tasti{}, l.in(t);
    CHECK(t.guarda_y > 0.5);                                               // leva destra in su: si guarda in alto
    Leve m(DI_SERIE);
    Periferica q = leva(0x046d, 0xc215, "Extreme 3D");
    q.cappelli[0] = 8, m.aggiorna({q}), t = Tasti{}, m.in(t);
    CHECK(t.guarda_x == doctest::Approx(1));                               // cappello a sinistra
    q.cappelli[0] = 0, q.tasti[0] = true, m.aggiorna({q}), t = Tasti{}, m.in(t);
    CHECK(t.fuoco);
}

TEST_CASE("leve: barra, manetta e pedaliera insieme") {
    Leve l(DI_SERIE);
    Periferica a = leva(0x044f, 0x0402, "Warthog", 2), b = leva(0x044f, 0x0407, "TCA Q-Eng", 2), c = leva(0x06a3, 0x0763, "Rudder Pedals", 3);
    a.id = 1, b.id = 2, c.id = 3;
    l.aggiorna({a, b, c});
    a.assi[0] = 1, b.assi[0] = -1, c.assi[2] = -1;
    Tasti t;
    l.in(t), l.aggiorna({a, b, c}), t = Tasti{}, l.in(t);
    CHECK(t.rollio == doctest::Approx(1));
    CHECK(t.imbardata == doctest::Approx(-1));
    CHECK(t.manetta_a == doctest::Approx(1));
    l.aggiorna({b, c});                                                    // si stacca la barra: il resto continua
    t = Tasti{}, l.in(t);
    CHECK(t.rollio == 0);
    CHECK(l.attaccate().size() == 2);
}

TEST_CASE("leve: si riassegna, si tara, si salva, e la volta dopo è tutto lì") {
    const std::string dove = mia();
    {
        Leve l(DI_SERIE, dove);
        Periferica p = leva(0x044f, 0x0405, "T.A320 Pilot");
        p.assi[0] = 0.1;                                                   // il centro è storto
        l.aggiorna({p});
        BancoLeve b(l);
        using T = BancoLeve::Tasto;
        const auto passa = [&](int n) { for (int i = 0; i < n; ++i) l.aggiorna({p}), b.avanza(1 / 60.0); };
        passa(2);
        b.premi(T::calibra);
        for (const double x : {-0.8, 0.9, 0.1}) for (auto& y : p.assi) y = x, passa(3);
        b.premi(T::scegli), passa(2), b.premi(T::scegli);
        CHECK(l.attaccate()[0].profilo.assi[0].minimo == doctest::Approx(-0.8));
        CHECK(l.attaccate()[0].profilo.assi[0].centro == doctest::Approx(0.1));
        Tasti t;
        l.in(t);
        CHECK(t.rollio == 0);
        // la bomba sul pulsante 9
        for (int i = 0; i < 1 + static_cast<int>(Funzione::bomba); ++i) b.premi(T::giu);
        b.premi(T::scegli);
        CHECK(b.aspetta());
        passa(25), p.tasti[8] = true, passa(3), p.tasti[8] = false, passa(1);
        CHECK_FALSE(b.aspetta());
        p.tasti[8] = true, l.aggiorna({p});
        CHECK(l.tenuta(Funzione::bomba));
        CHECK_FALSE(l.tenuta(Funzione::lento));                            // il 9 prima faceva questo: adesso una cosa sola
        p.tasti[8] = false;
        b.premi(T::salva);
        CHECK(b.avviso().find("salvato") == 0);
    }
    Leve l(DI_SERIE, dove);
    CHECK(l.errori.empty());
    Periferica p = leva(0x044f, 0x0405, "T.A320 Pilot");
    p.tasti[8] = true, l.aggiorna({p});
    CHECK(l.attaccate()[0].profilo.nome == "Thrustmaster TCA Sidestick Airbus (mio)");
    CHECK(l.tenuta(Funzione::bomba));
    CHECK(l.attaccate()[0].profilo.assi[0].massimo == doctest::Approx(0.9));
    std::filesystem::remove_all(dove);
}

TEST_CASE("leve: un file rotto si dice, e il gioco va avanti") {
    CHECK_THROWS(Profilo::da_testo("nome = \"x\"\n[tasti]\nfuoco = [\"bottone 1\"]\n", "prova"));
    CHECK_THROWS(Profilo::da_testo("nome = \"x\"\n[assi]\nrollio = { da = \"asse 1\", minimo = 1.0, centro = 0.0, massimo = -1.0 }\n", "prova"));
    CHECK_THROWS(Profilo::da_testo("[assi]\n", "prova"));
    const std::string dove = mia();
    std::filesystem::create_directories(dove);
    std::ofstream(dove + "/rotto.toml") << "nome = [";
    const Leve l(DI_SERIE, dove);
    CHECK(l.errori.size() == 1);
    CHECK(l.libreria().size() >= 15);
    std::filesystem::remove_all(dove);
}

TEST_CASE("leve: la schermata muove davvero le superfici dell'aereo") {
    Leve l(DI_SERIE);
    Periferica p = leva(0x044f, 0x0405, "T.A320 Pilot");
    l.aggiorna({p});
    BancoLeve b(l, 2);
    Tela ferma, mossa;
    b.avanza(1 / 60.0), b.disegna(ferma);
    p.assi = {1, 1, 1, -1}, p.tasti[0] = true;
    for (int i = 0; i < 20; ++i) l.aggiorna({p}), b.avanza(1 / 60.0);
    b.disegna(mossa);
    int aereo = 0, disegno = 0;
    for (int y = 20; y < 290; ++y) for (int x = 20; x < 560; ++x) aereo += ferma.at(x, y) != mossa.at(x, y);
    for (int y = 320; y < 520; ++y) for (int x = 20; x < 370; ++x) disegno += ferma.at(x, y) != mossa.at(x, y);
    CHECK(aereo > 700);
    CHECK(disegno > 2000);
}

TEST_CASE("leve: i profili propri si fanno, si scelgono, si rinominano, si prestano e si buttano") {
    const std::string dove = mia(), fuori = mia();
    std::filesystem::create_directories(fuori);
    const auto nome = [](const Leve& l) { return l.attaccate()[0].profilo.nome; };
    const Periferica p = leva(0x044f, 0x0405, "T.A320 Pilot");
    int caccia = -1;
    {
        Leve l(DI_SERIE, dove);
        const auto quanti = l.libreria().size();
        l.aggiorna({p});
        const int serie = l.in_uso(0);
        REQUIRE(serie >= 0);
        CHECK_FALSE(l.rinomina(serie, "altro"));
        CHECK_FALSE(l.butta(serie));
        caccia = l.crea(serie, "Da caccia", 0);
        REQUIRE(caccia >= 0);
        CHECK(nome(l) == "Da caccia");
        const int vuoto = l.crea(-1, "Da caccia", 0);
        REQUIRE(vuoto >= 0);
        CHECK(nome(l) == "Da caccia 2");                                   // due nomi uguali non si distinguerebbero
        CHECK(l.attaccate()[0].profilo.tasti[S(static_cast<int>(Funzione::fuoco))].empty());
        CHECK(l.rinomina(vuoto, "Da ricognizione"));
        CHECK(nome(l) == "Da ricognizione");
        l.scegli(0, caccia);
        CHECK(l.libreria().size() == quanti + 2);
    }
    {
        Leve l(DI_SERIE, dove);
        CHECK(l.errori.empty());
        l.aggiorna({p});
        CHECK(nome(l) == "Da caccia");                                     // l'ultima scelta, non l'ultimo fatto
        const int k = l.in_uso(0);
        CHECK(l.esporta(k, fuori + "/prestato"));
        std::string perche;
        const int n = l.importa(fuori + "/prestato.toml", perche);
        REQUIRE(n >= 0);
        CHECK(l.libreria()[S(n)].nome == "Da caccia 2");
        std::ofstream(fuori + "/rotto.toml") << "nome = [";
        CHECK(l.importa(fuori + "/rotto.toml", perche) < 0);
        CHECK_FALSE(perche.empty());
        CHECK(l.importa(fuori, perche) < 0);
        CHECK(l.butta(l.in_uso(0)));
        CHECK_FALSE(std::filesystem::is_empty(dove + "/cestino"));
        l.scegli(0, 0);
        CHECK(nome(l) == l.libreria()[0].nome);
    }
    Leve l(DI_SERIE, dove);
    l.aggiorna({p});
    CHECK(nome(l) == l.libreria()[0].nome);                                // anche uno del gioco si può scegliere, e resta
    std::filesystem::remove_all(dove), std::filesystem::remove_all(fuori);
}

TEST_CASE("leve: la guida chiede un comando alla volta, e si può saltare") {
    const std::string dove = mia();
    Leve l(DI_SERIE, dove);
    Periferica p = leva(0x1234, 0x5678, "Mai visto");
    l.aggiorna({p});
    l.crea(-1, "Mio", 0);
    BancoLeve b(l);
    using T = BancoLeve::Tasto;
    const auto passa = [&](int n) { for (int i = 0; i < n; ++i) l.aggiorna({p}), b.avanza(1 / 60.0); };
    passa(2), b.premi(T::guida);
    CHECK(b.guida());
    for (int asse = 0; asse < 4; ++asse) passa(25), p.assi[S(asse)] = 0.9, passa(3), p.assi[S(asse)] = 0, passa(3);
    for (int tasto = 0; tasto < 2; ++tasto) passa(25), p.tasti[S(tasto)] = true, passa(3), p.tasti[S(tasto)] = false, passa(3);
    for (int i = 0; i < 40 && b.guida(); ++i) b.premi(T::scegli), passa(2);
    CHECK_FALSE(b.guida());
    const Profilo& q = l.attaccate()[0].profilo;
    for (int i = 0; i < 4; ++i) CHECK(q.assi[S(i)].da.che == Presa::Che::asse);
    p.tasti[0] = true, l.aggiorna({p});
    CHECK(l.tenuta(Funzione::fuoco));
    p.tasti[0] = false, p.tasti[1] = true, l.aggiorna({p});
    CHECK(l.tenuta(Funzione::bomba));
    std::filesystem::remove_all(dove);
}

TEST_CASE("leve: l'archivio si gira con ogni tasto senza perdersi") {
    const std::string dove = mia();
    Leve l(DI_SERIE, dove);
    Periferica p = leva(0x044f, 0x0405, "T.A320 Pilot");
    l.aggiorna({p});
    BancoLeve b(l);
    using T = BancoLeve::Tasto;
    unsigned s = 5;
    for (int i = 0; i < 3000; ++i) {
        s = s * 1103515245u + 12345u;
        const T k = static_cast<T>((s >> 16) % (static_cast<unsigned>(T::cancella) + 1));
        if (k != T::esci || b.in_archivio() || b.scrive()) b.premi(k);
        if (b.scrive()) b.scrivi("è");
        (void)b.chiede(), (void)b.nome_proposto();
        if (i % 7 == 0) p.tasti[(s >> 20) % 17] = (s >> 25) & 1, l.aggiorna({p}), b.avanza(1 / 60.0);
    }
    CHECK(l.in_uso(0) >= 0);
    std::filesystem::remove_all(dove);
}
