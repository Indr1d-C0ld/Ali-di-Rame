// Lo sguardo col topo: la testa resta dove la si lascia, ha i limiti di un collo, non trascina l'arma; e le scelte di chi gioca si ritrovano.

#include <doctest.h>

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "banco_leve.hpp"
#include "topo.hpp"
#include "volo.hpp"

using namespace kots;

namespace {
constexpr double GR = PI / 180;
void passa(Volo& v, Tasti t, double s) { for (int i = 0; i < static_cast<int>(s * 60); ++i) v.avanza(1 / 60.0, t); }
void gira(Volo& v, double giro, double alzo, bool tiene = false) {      // un colpo di topo, poi la mano ferma
    Tasti t;
    t.sguardo_x = giro * GR, t.sguardo_y = alzo * GR, t.tiene_sguardo = tiene;
    v.avanza(1 / 60.0, t);
    t.sguardo_x = t.sguardo_y = 0, passa(v, t, 1);
}
}  // namespace

TEST_CASE("La testa resta dove il topo la lascia, e torna davanti quando glielo si chiede") {
    Volo v(0);
    v.guarda(2), v.automatico(), passa(v, {}, 0.5);
    gira(v, 60, -20);
    CHECK(v.testa_giro() == doctest::Approx(60 * GR).epsilon(0.02));
    CHECK(v.testa_alzo() == doctest::Approx(-20 * GR).epsilon(0.02));
    passa(v, {}, 2);
    CHECK(v.testa_giro() == doctest::Approx(60 * GR).epsilon(0.02));
    Tasti occhiata;                    // coi tasti ci si volta un momento, poi si torna dov'era il topo
    occhiata.guarda_x = -1, passa(v, occhiata, 1);
    CHECK(v.testa_giro() < -60 * GR);
    passa(v, {}, 1.5);
    CHECK(v.testa_giro() == doctest::Approx(60 * GR).epsilon(0.03));
    Tasti avanti;
    avanti.raddrizza = true, v.avanza(1 / 60.0, avanti), passa(v, {}, 1.5);
    CHECK(std::abs(v.testa_giro()) < 1 * GR);
    CHECK(std::abs(v.testa_alzo()) < 1 * GR);
}

TEST_CASE("Il collo ha un fine corsa, e chi non è in sé non si guarda attorno") {
    Volo v(0);
    v.guarda(2), v.automatico(), passa(v, {}, 0.5);
    gira(v, 900, 900);
    CHECK(v.testa_giro() < 155 * GR);
    CHECK(v.testa_giro() > 140 * GR);
    CHECK(v.testa_alzo() < 65 * GR);
    gira(v, -900, -900);
    CHECK(v.testa_giro() > -155 * GR);
    CHECK(v.testa_alzo() > -40 * GR);
    const double ferma = v.testa_giro();
    v.mio_().pilota.coscienza = 0, v.mio_().pilota.vivo = false;
    gira(v, 90, 30);
    CHECK(v.testa_giro() == doctest::Approx(ferma));
}

TEST_CASE("Quasi davanti è davanti: l'occhio ritrova il mirino da solo") {
    Volo v(0);
    v.guarda(2), v.automatico(), passa(v, {}, 0.5);
    gira(v, 3, 1), passa(v, {}, 2);
    CHECK(std::abs(v.testa_giro()) < 0.3 * GR);
    gira(v, 8, 0), passa(v, {}, 2);
    CHECK(v.testa_giro() == doctest::Approx(8 * GR).epsilon(0.03));
}

TEST_CASE("Dietro l'arma si guarda altrove senza muovere la canna") {
    Volo v(3);
    v.guarda(2), v.automatico(), v.cambia_posto(), passa(v, {}, 1);
    REQUIRE(v.all_arma());
    const double giro = v.mira_giro(), alzo = v.mira_alzo();
    gira(v, 50, 10, true);
    CHECK(v.testa_giro() == doctest::Approx(50 * GR).epsilon(0.03));
    CHECK(v.mira_giro() == doctest::Approx(giro));
    CHECK(v.mira_alzo() == doctest::Approx(alzo));
    passa(v, {}, 1.5);                 // lasciato il tasto, gli occhi tornano al mirino
    CHECK(std::abs(v.testa_giro()) < 1 * GR);
    v.cambia_posto(), passa(v, {}, 0.5);
    CHECK(std::abs(v.testa_giro()) < 1 * GR);
}

TEST_CASE("Il topo sa a chi dare il movimento") {
    Topo m;
    Tasti t;
    m.mosso(-100, -50, false, false), m.consuma(t);          // a sinistra e in avanti
    CHECK(t.sguardo_x > 0);
    CHECK(t.sguardo_y > 0);
    CHECK(t.mira_x == 0);
    m.consuma(t);
    CHECK(t.sguardo_x == 0);           // una volta sola, anche quando il tempo corre
    m.mosso(-100, 0, true, false), m.consuma(t);
    CHECK(t.mira_x > 0);
    CHECK(t.sguardo_x == 0);
    m.mosso(-100, 0, true, true), m.consuma(t);
    CHECK(t.mira_x == 0);
    CHECK(t.sguardo_x > 0);
    m.guarda = false, m.mosso(-100, 0, false, false), m.consuma(t);
    CHECK(t.sguardo_x == 0);
    m.guarda = true, m.rovescio = true, m.mosso(0, -50, false, false), m.consuma(t);
    CHECK(t.sguardo_y < 0);
}

TEST_CASE("Le scelte sul topo si cambiano dalla pagina dei comandi, senza apparecchi, e si ritrovano") {
    const auto dove = std::filesystem::temp_directory_path() / "topo_di_prova.toml";
    std::filesystem::remove(dove);
    CHECK(Topo::leggi(dove.string()).guarda);
    Topo m;
    Leve l(KOTS_DATI "/leve");
    BancoLeve b(l, 0, &m, dove.string());
    using T = BancoLeve::Tasto;
    Tela prima, dopo;
    b.vai(BancoLeve::voci() - 2), b.disegna(prima);
    b.premi(T::dopo), b.premi(T::dopo), b.disegna(dopo);
    int diversi = 0;
    for (int y = 0; y < prima.altezza(); ++y) for (int x = 0; x < prima.larghezza(); ++x) diversi += prima.at(x, y) != dopo.at(x, y);
    CHECK(diversi > 4);
    b.premi(T::giu), b.premi(T::scegli);
    Topo q = Topo::leggi(dove.string());
    CHECK(q.svelto == doctest::Approx(1.2));
    CHECK(q.rovescio);
    CHECK(q.guarda);
    b.premi(T::su), b.premi(T::su), b.premi(T::prima), b.premi(T::toglie), b.premi(T::inverti);       // togliere e rovesciare lì non fanno danni
    CHECK_FALSE(Topo::leggi(dove.string()).guarda);
    for (int i = 0; i < 99; ++i) m.regola(1, 1);
    CHECK(m.svelto == doctest::Approx(3.0));
    std::ofstream(dove) << "=\n= =\nsensibilita = pippo\nsensibilita\nrovescio=true\nsensibilita = -4\n";      // scritto male a mano
    q = Topo::leggi(dove.string());
    CHECK(q.svelto == 1.0);
    CHECK(q.rovescio);
    std::filesystem::remove(dove);
}

TEST_CASE("Voltata la testa, l'abitacolo resta intero su ogni aereo") {
    const Tavolozza pal = Tavolozza::piave();
    for (int a = 0; a < 13; ++a) {
        CAPTURE(a);
        Tela t;
        Pittore p(t, pal);
        Volo v(a);
        v.guarda(2), v.aiuto(), v.automatico(), passa(v, {}, 0.3);
        gira(v, 35, -30), v.disegna(p);
        int buchi = 0;                 // il colore che fa da trasparenza non deve arrivare sullo schermo a macchie
        for (int y = 60; y < 480; ++y) {
            int fila = 0;
            for (int x = 0; x < 960; ++x) fila = t.at(x, y) == 7 ? fila + 1 : 0, buchi += fila == 12;
        }
        CHECK(buchi == 0);
    }
}
