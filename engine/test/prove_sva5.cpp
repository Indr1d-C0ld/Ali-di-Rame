// Lo SVA 5: le misure del disegno, le prestazioni dei libri, la travatura Warren senza un solo tirante, le bombe ai fianchi, e un pilota che fa tutto da solo.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/modello.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/sva5.toml"); s.appendi(carico); return s; }
double sale(Velivolo& v, double quota) { double b = -9; for (double u = 26; u < 60; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) b = std::max(b, e.salita); return b; }
}  // namespace

TEST_CASE("SVA 5: superficie, peso, velocità, salita e tangenza dei libri") {
    const Scheda s = leggi();
    Velivolo v = Velivolo::costruisci(s, 3);
    double ali = 0;
    for (const auto& t : v.strisce) ali += t.piano < 2 ? t.area : 0;
    CHECK(ali == doctest::Approx(24.2).epsilon(0.03));
    CHECK(v.massa() > 900);
    CHECK(v.massa() < 1050);
    double k = 45;
    while (k < 90 && v.equilibrio(k, 0, 1).salita > 0) k += 0.25;
    CHECK(k * 3.6 == doctest::Approx(230).epsilon(0.03));
    double t = 0;
    std::size_t q = 0;
    for (double h = 0; q < s.storia.salita.size() && h < 5000; h += 250) {
        t += 250 / sale(v, h + 125);
        if (h + 250 >= s.storia.salita[q][0]) { CAPTURE(h); CHECK(t == doctest::Approx(s.storia.salita[q][1]).epsilon(0.10)); ++q; }
    }
    CHECK(q == s.storia.salita.size());
    CHECK(sale(v, 5600) > 0.5);
    CHECK(sale(v, 6600) < 0.5);
}

TEST_CASE("SVA 5: niente tiranti: quattro puntoni di tubo, e la W regge finché ci sono") {
    Scena z(4);
    z.metti(Velivolo::costruisci(leggi(), 5), {0, 0, 2000}, 0, 52);
    auto& v = z.corpi[0];
    int rigidi = 0;
    for (const auto& c : v.cavi) {
        CHECK(c.tipo != Fune::atterraggio);
        if (c.tipo == Fune::volo) { CHECK(c.asta); CHECK(c.lento == 0); ++rigidi; }
    }
    CHECK(rigidi == 4);
    z.avanza(1, [](Scena& x) { x.corpi[0].comandi.manetta = 1; });
    auto uso = [&](int lato) { double u = 0; for (const auto& p : v.parti) if (p.tipo == Tipo::ala && p.piano > 0 && p.lato == lato) u = std::max(u, p.giunto.uso); return u; };
    CHECK(uso(1) < 0.6);
    CHECK(v.regge() > 0.95);
    for (auto& c : v.cavi) if (c.tipo == Fune::volo && c.lato == 1) c.integro = false;
    z.avanza(0.2, [](Scena&) {});
    CHECK(uso(1) > 1.25 * uso(-1));
    CHECK(v.regge() < 0.9);
}

TEST_CASE("SVA 5: il modello è intero, e un puntone che cede sparisce") {
    Velivolo v = Velivolo::costruisci(leggi(0), 5);
    const Modello m = Modello::costruisci(v);
    CHECK(m.t.size() > 9000);
    std::vector<int> quanti(v.parti.size(), 0);
    for (const auto& t : m.t) ++quanti[S(t.parte)];
    for (std::size_t i = 0; i < v.parti.size(); ++i) { CAPTURE(v.parti[i].nome); CHECK(quanti[i] > 0); }
    auto visti = [&] { return std::count_if(m.t.begin(), m.t.end(), [&](const Triangolo& t) { return t.chi <= PUNTONE && appeso(t.chi, v); }); };
    const auto prima = visti();
    CHECK(prima > 0);
    for (auto& c : v.cavi) if (c.tipo == Fune::volo && c.lato == 1) c.integro = false;
    CHECK(visti() * 2 == prima);
}

TEST_CASE("SVA 5: le bombe stanno ai fianchi, e se ne va una per parte") {
    Scena z(4);
    z.ambienta(Teatro::piave());
    z.metti(Velivolo::costruisci(leggi(0), 5), {0, 0, 1500}, 0, 52);
    auto& v = z.corpi[0];
    REQUIRE(v.bombe == 2);
    const double pieno = v.massa();
    double t = 0;
    z.avanza(4, [&](Scena& x) { t += 1; x.corpi[0].comandi.bombe = std::fmod(x.t, 1.0) < 0.3; });
    CHECK(v.bombe == 0);
    CHECK(pieno - v.massa() > 45);
}

TEST_CASE("SVA 5: dal 20 maggio 1918 è con l'87a a S. Pelagio; fotografa, bombarda, lancia manifestini, e la caccia non la fa") {
    CHECK(std::string(file_di(17)) == "sva5");
    CHECK(std::string(reparto_di(17)) == "87a Squadriglia");
    CHECK(std::string(casa_di(17)) == "S. Pelagio");
    CHECK(arrivo_di(17) == giorno_di(1918, 5, 20));
    CHECK(aereo_nostro(17));
    CHECK(aereo_solitario(17));
    for (const Compito c : {Compito::fotografie, Compito::volantini, Compito::bombardamento, Compito::colonna, Compito::campo}) CHECK(adatto(c, 17));
    for (const Compito c : {Compito::caccia, Compito::scorta, Compito::pallone, Compito::artiglieria, Compito::agente}) CHECK_FALSE(adatto(c, 17));
}

TEST_CASE("SVA 5: il pilota fotografa senza osservatore, e lancia i suoi quattordici pacchi") {
    {
        Sortita s(Ordine::scrivi(Compito::fotografie, 17, 0, 0, false, 1));
        auto z = s.apri();
        while (z->t < 900 && s.lastre.size() < 2) {
            z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
            s.passo(*z, 1 / 60.0);
            CHECK(s.dice.find("l'osservatore") == std::string::npos);
            s.dice.clear();
        }
        CHECK(s.lastre.size() == 2);
        for (const auto& l : s.lastre) CHECK(l.buona());
    }
    Sortita s(Ordine::scrivi(Compito::volantini, 17, 0, 0, false, 1));
    auto z = s.apri();
    while (z->t < 2000 && !s.finita(*z)) {
        z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
        s.passo(*z, 1 / 60.0);
        s.dice.clear();
    }
    CHECK(s.esito(*z).compiuto);
    CHECK(s.esito(*z).rientrato);
}
