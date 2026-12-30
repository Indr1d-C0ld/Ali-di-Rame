// Il Bristol F.2b: le prestazioni della prova del 1918, la Vickers nel tunnel del serbatoio, i due posti schiena contro schiena, gli ordini da caccia e quelli da ricognitore, chi si volta e combatte.

#include <doctest.h>

#include <cmath>
#include <string>

#include "grafica/modello.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/bristol_f2b.toml"); s.appendi(carico); return s; }
constexpr int B = 23;
}  // namespace

TEST_CASE("Bristol: due posti schiena contro schiena, una Vickers in mezzo e una Lewis sull'anello") {
    const Scheda s = leggi();
    CHECK(s.biposto());
    CHECK_FALSE(s.doppia());
    CHECK_FALSE(s.a_prua());
    REQUIRE(s.armi.size() == 2);
    CHECK(std::abs(s.armi[0].y) < 0.01);
    CHECK_FALSE(s.armi[0].mobile);
    CHECK(s.armi[1].mobile);
    CHECK(s.armi[1].colpi == 7 * 97);
    const Velivolo v = Velivolo::costruisci(s, 3);
    CHECK(v.massa() == doctest::Approx(1277).epsilon(0.02));
    double testa[2]{-9, -9};
    for (const auto& p : v.parti) if (p.tipo == Tipo::corpo && p.membro == Membro::testa) testa[S(std::clamp(p.posto, 0, 1))] = p.cg.x;
    CHECK(testa[0] - testa[1] > 0.4);
    CHECK(testa[0] - testa[1] < 0.9);
    CHECK(Modello::costruisci(v).t.size() > 5000);
}

TEST_CASE("Bristol: due serbatoi, e ognuno si può bucare da solo") {
    const Velivolo v = Velivolo::costruisci(leggi(), 3);
    REQUIRE(v.serbatoi.size() == 2);
    CHECK(v.serbatoi[0].capienza + v.serbatoi[1].capienza == doctest::Approx(204.6 * 0.72).epsilon(0.03));
}

TEST_CASE("Bristol: la Vickers tace quando il motore si ferma, la Lewis no") {
    auto sparati = [](bool motore, bool dietro) {
        Scena z(9);
        z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 2000}, 0, 45);
        Automatico p;
        p.quota = 2000, p.velocita = 45;
        z.avanza(4, [&](Scena& q) {
            q.corpi[0].comandi = p.comanda(q.corpi[0]);
            if (!motore) q.corpi[0].motore.giri = 0, q.corpi[0].comandi.manetta = 0;
            if (dietro) q.corpi[0].in_piedi = true, q.corpi[0].comandi.fuoco_dietro = true, q.corpi[0].comandi.mira = unita(V3{-1, 0, 0.3});
            else q.corpi[0].comandi.fuoco = true;
        });
        return z.corpi[0].sparati;
    };
    CHECK(sparati(true, false) > 15);
    CHECK(sparati(false, false) < 6);            // i primi giri, finché l'elica non si ferma
    CHECK(sparati(false, true) > 10);
}

TEST_CASE("Bristol: va a caccia come un monoposto e fotografa come un biposto") {
    CHECK(std::string(file_di(B)) == "bristol_f2b");
    CHECK(aereo_nostro(B));
    CHECK(aereo_britannico(B));
    CHECK(aereo_biposto(B));
    CHECK(aereo_da_caccia(B));
    CHECK_FALSE(aereo_da_caccia(16));
    for (Compito c : {Compito::caccia, Compito::scorta, Compito::pallone, Compito::fotografie, Compito::bombardamento, Compito::colonna}) CHECK(adatto(c, B));
    CHECK(gregario_di(B) == B);
    CHECK_FALSE(in_servizio(B, giorno_di(1918, 7, 2)));
    CHECK(in_servizio(B, giorno_di(1918, 7, 3)));
    CHECK(in_servizio(B, armistizio()));
    const Schieramento& s = Schieramento::piave();
    const auto& r = s.reparti[S(s.reparto("139"))];
    CHECK(s.tipi[S(r.tipo(giorno_di(1918, 8, 1)))].modello == "bristol_f2b");
}

TEST_CASE("Bristol: chi guida una sezione la trova in volo, tutta di Bristol") {
    Ordine o = Ordine::scrivi(Compito::caccia, B, 0, 0, false, 7, giorno_di(1918, 7, 30), 10);
    o.pattuglia.posto = Pattuglia::Posto::capo, o.pattuglia.altri = 2;
    Sortita s(o);
    const auto z = s.apri();
    int altri = 0;
    for (std::size_t i = 1; i < z->corpi.size(); ++i) altri += z->corpi[i].scheda().fusoliera.stile == "bristol";
    CHECK(altri == 2);
}

TEST_CASE("Bristol: porta dodici Cooper o due bombe da 112 libbre") {
    const auto& c = carichi_di(B);
    REQUIRE(c.size() == 2);
    CHECK(c[0].quante() == 12);
    CHECK(c[1].quante() == 2);
    const double vuoto = Velivolo::costruisci(leggi(), 3).massa(), carico = Velivolo::costruisci(leggi(0), 3).massa();
    CHECK(carico - vuoto == doctest::Approx(12 * 10.9).epsilon(0.05));
}
