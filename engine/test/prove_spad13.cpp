// Lo SPAD XIII: l'elica col riduttore, che gira più lenta e al contrario; gli ingranaggi che cedono; due motori con le loro date; la 91ª con due tipi insieme.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/pittore.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n = "spad13") { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
double scappa(const std::string& n) {           // barra ferma, tutto gas, poca velocità: da che parte s'inclina, in gradi
    Scena z(5);
    z.tempo_che_fa(Meteo::sereno());
    z.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 1500}, 0, 36);
    auto& v = z.corpi[0];
    v.comandi = {}, v.comandi.contatto = true, v.comandi.manetta = 1;
    z.avanza(1.2, [&](Scena& x) { x.corpi[0].comandi.manetta = 1; });
    return v.q.ruota({0, 1, 0}).z * 57.3;
}
struct Ritorno { bool gira = false; double riduttore = 0, quota = 0; };
Ritorno col_dente_rotto(double gas, double minuti) {
    Scena z(7);
    z.tempo_che_fa(Meteo::sereno());
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1500}, 0, 45);
    z.corpi[0].motore.riduttore = 0.72;
    Automatico p;
    p.quota = 1500, p.velocita = 40;
    z.avanza(60 * minuti, [&](Scena& x) { auto& v = x.corpi[0]; v.comandi = p.comanda(v), v.comandi.manetta = std::min(gas, gas < 1 ? v.comandi.manetta : 1.0); if (gas >= 1) v.comandi.manetta = 1; });
    const auto& v = z.corpi[0];
    return {!v.motore.scollegato, v.motore.riduttore, v.pos.z};
}
}  // namespace

TEST_CASE("SPAD XIII: l'elica gira piu' piano dell'albero, e al contrario del VII") {
    const Velivolo a = Velivolo::costruisci(leggi(), 3), b = Velivolo::costruisci(leggi("spad7"), 3);
    CHECK(a.scheda().spad13());
    CHECK_FALSE(b.scheda().spad13());
    CHECK(a.motore.giri_elica() == doctest::Approx(a.motore.giri * 0.585));
    CHECK(b.motore.giri_elica() == doctest::Approx(b.motore.giri));
    CHECK(a.motore.verso * b.motore.verso < 0);
    const double x = scappa("spad13"), y = scappa("spad7");
    CAPTURE(x);
    CAPTURE(y);
    CHECK(x * y < 0);
    CHECK(std::abs(x) > 0.5);
}

TEST_CASE("SPAD XIII: il dente rotto regge col gas a meta', a tutto gas no") {
    const Ritorno piano = col_dente_rotto(0.5, 8), forte = col_dente_rotto(1.0, 4);
    CAPTURE(piano.riduttore);
    CAPTURE(forte.riduttore);
    CHECK(piano.gira);
    CHECK(piano.riduttore > 0.4);
    CHECK(piano.quota > 900);                                 // con mezzo gas non si precipita
    CHECK_FALSE(forte.gira);
    CHECK(leggi("spad7").motore.guasti_h == doctest::Approx(0));
}

TEST_CASE("SPAD XIII: duecento cavalli, e dall'estate duecentoventi") {
    const Scheda s = leggi(), prima = s.al(giorno_di(1918, 7, 1)), dopo = s.al(giorno_di(1918, 8, 1));
    CHECK(prima.motore.cavalli == doctest::Approx(200));
    CHECK(dopo.motore.cavalli == doctest::Approx(220));
    CHECK(dopo.motore.riduzione == doctest::Approx(0.75));
    CHECK(dopo.motore.guasti_h < prima.motore.guasti_h);
    auto massima = [](const Scheda& q, double h) { Velivolo v = Velivolo::costruisci(q, 3); double k = 40; while (k < 80 && v.equilibrio(k, h, 1).salita > 0) k += 0.25; return k * 3.6; };
    CHECK(massima(prima, 2000) == doctest::Approx(208.5).epsilon(0.03));
    CHECK(massima(dopo, 2000) == doctest::Approx(218).epsilon(0.03));
    CHECK(massima(prima, 2000) > massima(leggi("spad7").al(giorno_di(1918, 3, 1)), 2000) + 10);
}

TEST_CASE("SPAD XIII: due Vickers, e il modello si costruisce") {
    const Velivolo v = Velivolo::costruisci(leggi(), 3);
    REQUIRE(v.armi.size() == 2);
    CHECK(v.armi[0].colpi == 400);
    CHECK(v.armi[1].colpi == 400);
    CHECK(Modello::costruisci(v).t.size() > 3000);
}

TEST_CASE("SPAD XIII: e' della 91a, a Quinto, accanto agli SPAD VII") {
    CHECK(aereo_nostro(12));
    CHECK_FALSE(aereo_biposto(12));
    CHECK(std::string(casa_di(12)) == "Quinto di Treviso");
    const Ordine o = Ordine::scrivi(Compito::caccia, 12, 0, 1, true, 5, giorno_di(1918, 6, 16), 10);
    CHECK(o.casa == "Quinto di Treviso");
    CHECK(o.reparto == "91a Squadriglia");
    const auto& sc = Schieramento::piave();
    const Reparto& r = sc.reparti[static_cast<std::size_t>(sc.reparto("91a"))];
    auto modello = [&](int g, double dado) { return sc.tipi[static_cast<std::size_t>(r.tipo(g, dado))].modello; };
    CHECK(modello(giorno_di(1918, 5, 1), 0.1) == "spad13");
    CHECK(modello(giorno_di(1918, 5, 1), 0.9) == "spad7");
    CHECK(modello(giorno_di(1918, 9, 1), 0.9) == "spad13");
    CHECK(modello(giorno_di(1918, 9, 1), 0.1) == "spad7");
    CHECK(segno_del_reparto(12, "91a").empty());                // la livrea ha già il grifone
    CHECK(segno_del_reparto(12, "77a") == "senza");
}
