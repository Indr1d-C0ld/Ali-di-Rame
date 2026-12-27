// Il Phönix D.II: più leggero del D.I e più pronto, coi difetti della primavera 1918 e il giorno in cui finirono.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n = "phonix_d2") { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
double sale(const Scheda& s, double quota) {
    Velivolo v = Velivolo::costruisci(s, 3);
    double r = -9;
    for (double u = 26; u < 45; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) r = std::max(r, e.salita);
    return r;
}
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
struct Tirata { double g = 0; std::size_t corpi = 1; bool motore = true, geme = false, ripiega = false, castello = false; };
Tirata tirata(const Scheda& s, double kmh, double chiesti) {        // livellato, poi barra alla pancia fino ai g che si vogliono
    Scena z(3);
    z.metti(Velivolo::costruisci(s, 3), {0, 0, 2000}, 0, kmh / 3.6);
    Tirata t;
    double b = 0;
    while (z.t < 3) {
        z.avanza(1 / 60.0, [&](Scena& x) { auto& v = x.corpi[0]; v.comandi.beccheggio = b = std::clamp(b + (chiesti - v.carico) * 0.03, -1.0, 1.0), v.comandi.manetta = 1; });
        t.g = std::max(t.g, z.corpi[0].carico);
    }
    t.corpi = z.corpi.size();
    for (const auto& p : z.corpi[0].parti) if (p.tipo == Tipo::motore) t.motore = p.attiva;
    t.geme = z.cronaca.contiene("geme il castello"), t.ripiega = z.cronaca.contiene("si ripiega"), t.castello = z.cronaca.contiene("castello non rinforzato");
    return t;
}
}  // namespace

TEST_CASE("Phönix D.II: sale meglio del D.I, e col motore da 230 cavalli ancora di più") {
    const double uno = sale(leggi("phonix_d1"), 3000), due = sale(leggi(), 3000), dopo = sale(leggi().al(giorno_di(1918, 9, 1)), 3000);
    CAPTURE(uno);
    CAPTURE(due);
    CAPTURE(dopo);
    CHECK(due > 1.05 * uno);
    CHECK(dopo > uno);
    CHECK(leggi().al(giorno_di(1918, 9, 1)).motore.cavalli == doctest::Approx(230));
    CHECK(leggi().al(giorno_di(1918, 6, 10)).motore.cavalli == doctest::Approx(200));
}

TEST_CASE("Phönix D.II: piega l'ala prima del D.I") {
    const double uno = rolla("phonix_d1"), due = rolla("phonix_d2");
    CAPTURE(uno);
    CAPTURE(due);
    CHECK(due > 0);
    CHECK(due < 0.96 * uno);
}

TEST_CASE("Phönix D.II: a giugno uno strappo secco si porta via qualcosa, ad agosto inoltrato no") {
    const Tirata prima = tirata(leggi().al(giorno_di(1918, 6, 10)), 255, 7.4), dopo = tirata(leggi().al(giorno_di(1918, 8, 20)), 255, 7.4), piano = tirata(leggi().al(giorno_di(1918, 6, 10)), 185, 3.4);
    CAPTURE(prima.g);
    CAPTURE(dopo.g);
    CAPTURE(piano.g);
    CHECK(prima.corpi > 1);
    CHECK((prima.castello || prima.ripiega));
    CHECK(dopo.g > 6.0);
    CHECK(dopo.corpi == 1);
    CHECK(piano.corpi == 1);
    CHECK(piano.g > 3.0);
    CHECK_FALSE(piano.geme);
}

TEST_CASE("Phönix D.II: i due difetti finiscono in due giorni diversi, e chi vola ne tiene conto") {
    const Scheda s = leggi(), giugno = s.al(giorno_di(1918, 6, 10)), luglio = s.al(giorno_di(1918, 7, 25)), agosto = s.al(giorno_di(1918, 8, 20));
    CHECK(giugno.tirabile() == doctest::Approx(6.0));
    CHECK(luglio.difetti.castello_g == 0);
    CHECK(luglio.tirabile() == doctest::Approx(6.4));
    CHECK(agosto.tirabile() == doctest::Approx(agosto.limiti.rottura_g));
    CHECK(tirata(luglio, 255, 7.6).ripiega);
    CHECK_FALSE(tirata(luglio, 255, 7.6).castello);
}

TEST_CASE("Phönix D.II: niente poggiatesta né diedro, montanti dritti, coda compensata; e parte da Colle Umberto") {
    const Scheda s = leggi();
    CHECK(s.phonix_due());
    CHECK_FALSE(leggi("phonix_d1").phonix_due());
    CHECK(s.superiore.diedro == 0);
    CHECK(std::abs(s.superiore.montante_y - s.inferiore.montante_y) < 0.03);
    CHECK(s.superiore.semiapertura - s.superiore.inizio_alettone > leggi("phonix_d1").superiore.semiapertura - leggi("phonix_d1").superiore.inizio_alettone);
    const Ordine o = Ordine::scrivi(Compito::caccia, 13, 0, 1, true, 5, giorno_di(1918, 2, 1), 10);
    CHECK(o.giorno == giorno_di(1918, 6, 5));
    CHECK(std::string(casa_di(13)) == "Colle Umberto");
    CHECK(std::string(o.reparto) == "Flik 68/J");
    CHECK_FALSE(aereo_nostro(13));
    CHECK_FALSE(aereo_biposto(13));
}
