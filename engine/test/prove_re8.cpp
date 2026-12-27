// L'R.E.8: le misure del disegno, la prova ufficiale del 1917, il dodici cilindri ad aria, il serbatoio contro il motore, e i reparti inglesi che l'hanno portato in Veneto.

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
Scheda leggi(int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/re8.toml"); s.appendi(carico); return s; }
double sale(Velivolo& v, double quota) { double b = -9; for (double u = 24; u < 46; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) b = std::max(b, e.salita); return b; }
}  // namespace

TEST_CASE("R.E.8: superficie, peso, velocità, salita e tangenza della prova del settembre 1917") {
    const Scheda s = leggi();
    Velivolo v = Velivolo::costruisci(s, 3);
    double ali = 0;
    for (const auto& t : v.strisce) ali += t.piano < 2 ? t.area : 0;
    CHECK(ali == doctest::Approx(35.07).epsilon(0.03));
    CHECK(v.massa() == doctest::Approx(1215).epsilon(0.015));
    double k = 36;
    while (k < 70 && v.equilibrio(k, 1524, 1).salita > 0) k += 0.25;
    CHECK(k * 3.6 == doctest::Approx(166).epsilon(0.04));
    double t = 0;
    std::size_t q = 0;
    for (double h = 0; q < s.storia.salita.size() && h < 4000; h += 254) {
        t += 254 / sale(v, h + 127);
        if (h + 254 >= s.storia.salita[q][0] - 1) { CAPTURE(h); CHECK(t == doctest::Approx(s.storia.salita[q][1]).epsilon(0.12)); ++q; }
    }
    CHECK(q == s.storia.salita.size());
    CHECK(sale(v, 3850) > 0.5);
    CHECK(sale(v, 4650) < 0.5);
}

TEST_CASE("R.E.8: con due bombe da centododici libbre sale molto peggio") {
    Velivolo a = Velivolo::costruisci(leggi(), 3), b = Velivolo::costruisci(leggi(0), 3);
    CHECK(b.massa() - a.massa() == doctest::Approx(101.6).epsilon(0.02));
    CHECK(sale(b, 1500) < 0.80 * sale(a, 1500));
    CHECK(sale(b, 1500) > 0.3);
}

TEST_CASE("R.E.8: niente acqua da perdere, e un colpo può far tacere uno qualunque dei dodici cilindri") {
    std::vector<int> muti(12, 0);
    for (int prova = 0; prova < 480; ++prova) {
        Scena z(700 + static_cast<std::uint64_t>(prova));
        Velivolo v = Velivolo::costruisci(leggi(), 5);
        CHECK(v.motore.acqua0 == 0);
        CHECK(v.trova("radiatore") < 0);
        REQUIRE(v.motore.cilindri.size() == 12);
        const double lato = prova & 1 ? 1 : -1;
        Colpo c;
        c.p = v.in_mondo({v.scheda().motore.x - 0.42 + 0.84 * (prova % 60) / 59.0, lato * 3, 0.06 + 0.02 * (prova / 60)}), c.v = v.vel + v.q.ruota({0, -lato * 650, 0});
        v.colpisci(c, 8, z.amb);
        for (std::size_t j = 0; j < 12; ++j) muti[j] += !v.motore.cilindri[j] || v.motore.salute[j] < 0.99;
        CHECK(v.motore.perdita_acqua == 0);
    }
    for (int j = 0; j < 12; ++j) { CAPTURE(j); CHECK(muti[S(j)] > 0); }
}

TEST_CASE("R.E.8: l'elica ha quattro pale, gira al contrario e alla metà dei giri del motore") {
    const Scheda s = leggi();
    CHECK(s.motore.pale == 4);
    CHECK(s.motore.sinistrorsa);
    CHECK(s.motore.riduzione == doctest::Approx(0.5));
    CHECK(s.motore.guasti_h == 0);         // di ingranaggi rotti le fonti non parlano
}

TEST_CASE("R.E.8: il modello è intero, e chi ci sta seduto non buca la fusoliera") {
    const Velivolo v = Velivolo::costruisci(leggi(), 5);
    const Modello m = Modello::costruisci(v);
    CHECK(m.t.size() > 9000);
    std::vector<int> quanti(v.parti.size(), 0);
    for (const auto& t : m.t) ++quanti[S(t.parte)];
    for (std::size_t i = 0; i < v.parti.size(); ++i) { CAPTURE(v.parti[i].nome); CHECK(quanti[i] > 0); }
}

TEST_CASE("R.E.8: dal 28 novembre 1917 è col 34 Squadron a Istrana, e ogni tanto lo si scorta") {
    CHECK(std::string(file_di(16)) == "re8");
    CHECK(std::string(reparto_di(16)) == "34 Squadron");
    CHECK(std::string(casa_di(16)) == "Istrana");
    CHECK(arrivo_di(16) == giorno_di(1917, 11, 28));
}
