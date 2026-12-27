// Il Phönix D.I: robusto e lento a rispondere, le armi sotto il cofano, la coda a triangolo, il 10 giugno alla Flik 30/J.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(const std::string& n = "phonix_d1") { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
// in quanti secondi s'inclina di sessanta gradi con la barra tutta da una parte
double rolla(const std::string& n) {
    Scena z(4);
    z.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 1500}, 0, 42);
    Automatico p;
    p.quota = 1500, p.velocita = 42;
    z.avanza(3, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]); });
    const double t0 = z.t;
    double t = -1;
    z.avanza(6, [&](Scena& x) {
        auto& v = x.corpi[0];
        v.comandi = p.comanda(v), v.comandi.rollio = 1;
        if (t < 0 && std::abs(v.q.ruota({0, 1, 0}).z) > std::sin(PI / 3)) t = z.t - t0;
    });
    return t;
}
struct Tirata { double tela = 1, g = 0; std::size_t corpi = 1; };
Tirata tirata(const std::string& n, int giorno, double kmh, double chiesti) {        // livellato, poi barra alla pancia
    Scena s(3);
    s.metti(Velivolo::costruisci(leggi(n).al(giorno), 3), {0, 0, 2000}, 0, kmh / 3.6);
    Tirata t;
    double b = 0;
    while (s.t < 3) {
        s.avanza(1 / 60.0, [&](Scena& z) { auto& v = z.corpi[0]; v.comandi.beccheggio = b = std::clamp(b + (chiesti - v.carico) * 0.03, -1.0, 1.0), v.comandi.manetta = 1; });
        t.g = std::max(t.g, s.corpi[0].carico);
    }
    for (const auto& p : s.corpi[0].parti) if (p.tipo == Tipo::ala) t.tela = std::min(t.tela, p.tela);
    t.corpi = s.corpi.size();
    return t;
}
double rimette(const std::string& n) {       // la coppia che lo rimette in linea a quaranta metri al secondo, per radiante e per unità d'inerzia
    Velivolo v = Velivolo::costruisci(leggi(n), 3);
    return (v.momento_a(40, 0, 0.06, 0, 0).y - v.momento_a(40, 0, 0.02, 0, 0).y) / 0.04 / v.inerzia().yy;
}
}  // namespace

TEST_CASE("Phönix: i tempi di salita e la massima stanno vicino a quelli d'epoca") {
    const Scheda s = leggi();
    Velivolo v = Velivolo::costruisci(s, 3);
    double k = 40;
    while (k < 70 && v.equilibrio(k, 0, 1).salita > 0) k += 0.25;
    CHECK(k * 3.6 == doctest::Approx(178).epsilon(0.05));
    Velivolo a = Velivolo::costruisci(leggi("aviatik_d1"), 3);
    double sale = 0, sale_a = 0;
    for (double u = 26; u < 45; u += 1) {
        if (const auto e = v.equilibrio(u, 2000, 1); e.trovato) sale = std::max(sale, e.salita);
        if (const auto e = a.equilibrio(u, 2000, 1); e.trovato) sale_a = std::max(sale_a, e.salita);
    }
    CHECK(sale > 3.2);
    CHECK(sale < sale_a);
}

TEST_CASE("Phönix: piega l'ala più adagio dell'Aviatik, ma si rimette dritto da solo") {
    const double ph = rolla("phonix_d1"), av = rolla("aviatik_d1");
    CAPTURE(ph);
    CAPTURE(av);
    CHECK(ph > 0);
    CHECK(av > 0);
    CHECK(ph > 1.05 * av);
    CHECK(rimette("phonix_d1") > 8);         // stabile
}

TEST_CASE("Phönix: la tirata in velocita' che strappa le centine all'Aviatik non gli fa niente") {
    const int giugno = giorno_di(1918, 6, 12);
    const Tirata ph = tirata("phonix_d1", giugno, 240, 6), av = tirata("aviatik_d1", giugno, 240, 6);
    CHECK(ph.g > 4.5);
    CHECK(ph.tela == doctest::Approx(1.0));
    CHECK(ph.corpi == 1);
    CHECK(av.tela < 0.95);
}

TEST_CASE("Phönix: due armi sotto il cofano, e un'arma inceppata resta inceppata, qualunque sia la data") {
    for (int g : {giorno_di(1918, 6, 10), giorno_di(1918, 10, 20)}) {
        auto v = Velivolo::costruisci(leggi().al(g), 3);
        REQUIRE(v.armi.size() == 2);
        for (auto& a : v.armi) {
            a.inceppata = true;
            CHECK(a.sepolta);
            CHECK_FALSE(a.si_libera());
        }
        CHECK(v.parti[S(v.armi[0].parte)].cg.x > v.scheda().fusoliera.x_abitacolo + 0.8);        // un metro davanti alle mani
    }
}

TEST_CASE("Phönix: le parti ci sono, la coda e' un triangolo che comincia a meta' fusoliera e il pattino sta avanti") {
    const Scheda s = leggi();
    CHECK(s.x_punta > s.coda.x_stabilizzatore + 1);
    CHECK(s.x_pattino > s.fusoliera.x_fine + 0.5);
    CHECK(s.superiore.ellittica);
    Velivolo v = Velivolo::costruisci(s, 3);
    int montanti = 0, attive = 0;
    for (const auto& p : v.parti) montanti += p.tipo == Tipo::montante, attive += p.attiva;
    CHECK(montanti == 4);                    // una campata per parte
    CHECK(attive == static_cast<int>(v.parti.size()));
    CHECK(v.regge() == doctest::Approx(1.0));
}

TEST_CASE("ordini: il Phönix parte da S. Pietro in Campo con la Flik 30/J, e non prima del 10 giugno 1918") {
    const Ordine o = Ordine::scrivi(Compito::caccia, 9, 0, 1, true, 5, giorno_di(1918, 2, 1), 10);
    CHECK(o.giorno >= giorno_di(1918, 6, 10));
    CHECK(std::string(casa_di(9)) == "S. Pietro in Campo");
    CHECK(std::string(o.reparto) == "Flik 30/J");
    CHECK_FALSE(aereo_nostro(9));
    CHECK_FALSE(aereo_biposto(9));
}
