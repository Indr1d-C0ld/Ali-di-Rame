// Il Gotha G.IV della LVG: due motori che spingono, tre uomini, le prestazioni della tabella, un motore fermo, la galleria per sparare sotto la coda, gli ordini di notte fra aprile e settembre del 1918.

#include <doctest.h>

#include <cmath>
#include <set>
#include <string>

#include "../app/volo.hpp"
#include "grafica/modello.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/equipaggio.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/gotha_g4.toml"); s.appendi(carico); return s; }
constexpr int GOTHA = 25;
}  // namespace

TEST_CASE("Gotha: due motori spingenti, tre uomini, due mitragliatrici, quattro serbatoi") {
    const Scheda s = leggi();
    CHECK(s.gotha());
    CHECK(s.bimotore());
    CHECK_FALSE(s.secondo_pilota());
    for (const auto& g : s.gruppi) CHECK(g.spinge);
    const Velivolo v = Velivolo::costruisci(s, 3);
    CHECK(v.motori_buoni() == 2);
    CHECK(v.serbatoi.size() == 4);
    for (int k = 0; k < 3; ++k) CHECK(v.uomo(k).presente);
    CHECK_FALSE(v.uomo(3).presente);
    REQUIRE(v.armi.size() == 2);
    CHECK(v.massa() == doctest::Approx(3200).epsilon(0.02));                 // 3.500 kg con trecento di bombe [F GHS]
    CHECK(std::abs(v.baricentro().y) < 0.03);
    CHECK(Modello::costruisci(v).t.size() > 9000);
}

TEST_CASE("Gotha: superficie, velocità e salita della tabella") {
    double area = 0;
    for (const auto& t : Velivolo::costruisci(leggi()).strisce) area += t.piano < 2 ? t.area : 0;
    CHECK(area == doctest::Approx(89.5).epsilon(0.02));
    Velivolo v = Velivolo::costruisci(leggi(0));
    const auto& st = v.scheda().storia;
    double alto = 0;
    for (double k = 100; k < 180; k += 1) if (v.equilibrio(k / 3.6, 0, 1).salita > 0) alto = k;
    CHECK(alto == doctest::Approx(st.vmax_kmh).epsilon(0.03));
    double t = 0;
    std::size_t k = 0;
    for (double h = 0; h < 4000 && k < st.salita.size(); h += 250) {
        double b = 0;
        for (double q = 0.5; q < 0.95; q += 0.03) if (const auto e = v.equilibrio(st.vmax_kmh / 3.6 * q, h + 125, 1); e.trovato) b = std::max(b, e.salita);
        REQUIRE(b > 0);
        t += 250 / b;
        if (h + 250 >= st.salita[k][0]) { CAPTURE(st.salita[k][0]); CHECK(t == doctest::Approx(st.salita[k][1]).epsilon(0.15)); ++k; }
    }
    CHECK(k == 3);
}

TEST_CASE("Gotha: con un motore solo si tiene la rotta, e si scende piano") {
    for (int fermo : {0, 1}) {
        CAPTURE(fermo);
        Scena z(5);
        z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1500}, 0.4, 34);
        Automatico p;
        p.quota = 1500, p.prua = 0.4, p.velocita = 32;
        z.avanza(15, [&](Scena& s) { s.corpi[0].comandi = p.comanda(s.corpi[0]); });
        z.avanza(120, [&](Scena& s) {
            auto& v = s.corpi[0];
            const auto gas = v.comandi.gas;
            v.comandi = p.comanda(v), v.comandi.gas = gas, v.comandi.escluso = {fermo == 0, fermo == 1, false};
        });
        const auto& v = z.corpi[0];
        const V3 muso = v.q.ruota({1, 0, 0});
        MESSAGE("quota " << v.pos.z << ", velocità " << v.velocita * 3.6 << " km/h, prua " << std::remainder(std::atan2(muso.y, muso.x) - 0.4, 2 * PI));
        CHECK_FALSE(v.rottame);
        CHECK(std::abs(std::remainder(std::atan2(muso.y, muso.x) - 0.4, 2 * PI)) < 0.35);
        CHECK(v.pos.z > 700);
    }
}

TEST_CASE("Gotha: i due motori non girano mai uguali, e chi pilota ci bada") {
    Scena z(8);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1200}, 0, 34);
    Automatico p;
    p.quota = 1200, p.prua = 0, p.velocita = 34;
    double piu = 0, meno = 0;
    z.avanza(120, [&](Scena& s) {
        auto& v = s.corpi[0];
        v.comandi = p.comanda(v);
        if (s.t > 15) { const double d = (v.motore_n(0).giri - v.motore_n(1).giri) * 60 / (2 * PI); piu = std::max(piu, d), meno = std::min(meno, d); }
    });
    MESSAGE("scarto fra i due, in giri al minuto: " << meno << " e " << piu);
    CHECK(piu > 12);
    CHECK(meno < -12);
    CHECK(piu - meno < 200);
    CHECK_FALSE(z.corpi[0].rottame);
    CHECK(std::abs(z.corpi[0].pos.z - 1200) < 120);
}

TEST_CASE("Gotha: dalla galleria si spara sotto la coda, venticinque gradi per parte e sessanta in giù") {
    Scena z(6);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1000}, 0, 34);
    const auto& v = z.corpi[0];
    auto vede = [&](V3 d, int posto) { return Mitragliere::scorge(v, v.pos + v.q.ruota(d * 200.0), posto); };
    auto sotto = [](double lato, double giu) { return V3{-std::cos(giu * PI / 180) * std::cos(lato * PI / 180), std::cos(giu * PI / 180) * std::sin(lato * PI / 180), -std::sin(giu * PI / 180)}; };
    CHECK(vede({1, 0, 0.1}, 1));
    CHECK(vede({0.5, 0.8, 0.0}, 1));                  // di fianco a prua non ci sono eliche
    CHECK_FALSE(vede({-1, 0, 0.1}, 1));
    CHECK(vede({-1, 0, 0.3}, 2));
    CHECK(vede(sotto(0, 20), 2));                     // l'ombra di tutti gli altri [F]
    CHECK(vede(sotto(20, 45), 2));
    CHECK(vede(sotto(0, 58), 2));
    CHECK_FALSE(vede(sotto(0, 66), 2));
    CHECK_FALSE(vede(sotto(35, 10), 2));
    CHECK_FALSE(vede({1, 0, 0}, 2));
    CHECK_FALSE(vede({0, 1, 0.1}, 2));                // lì girano le eliche
}

TEST_CASE("Gotha: vola di notte, da aprile a settembre del 1918, e bombarda") {
    CHECK(std::string(file_di(GOTHA)) == "gotha_g4");
    CHECK_FALSE(aereo_tedesco(GOTHA));
    CHECK_FALSE(aereo_nostro(GOTHA));
    CHECK_FALSE(aereo_da_caccia(GOTHA));
    CHECK(aereo_notturno(GOTHA));
    CHECK(aereo_grande(GOTHA));
    CHECK(gregario_di(GOTHA) == 1);
    CHECK(adatto(Compito::bombardamento, GOTHA));
    CHECK_FALSE(adatto(Compito::fotografie, GOTHA));
    CHECK_FALSE(in_servizio(GOTHA, giorno_di(1918, 3, 1)));
    CHECK(in_servizio(GOTHA, giorno_di(1918, 7, 28)));
    CHECK_FALSE(in_servizio(GOTHA, giorno_di(1918, 10, 1)));
    for (std::uint64_t seme = 1; seme < 12; ++seme) {
        const Ordine o = Ordine::scrivi(Compito::bombardamento, GOTHA, DEL_GIORNO, 0, false, seme);
        CAPTURE(seme);
        CHECK(o.al_buio());
        CHECK(in_servizio(GOTHA, o.giorno));
    }
    const Schieramento& s = Schieramento::piave();
    auto vola = [&](const char* sigla, int giorno) { return s.tipi[S(s.reparti[S(s.reparto(sigla))].tipo(giorno))].modello; };
    CHECK(vola("102G", giorno_di(1918, 7, 28)) == "gotha_g4");      // l'08.16 [F]
    CHECK(vola("102G", giorno_di(1918, 9, 1)) == "brandenburg_c1_notte");
    CHECK(vola("103G", giorno_di(1918, 9, 1)) == "gotha_g4");
    CHECK(vola("103G", giorno_di(1918, 10, 1)) == "brandenburg_c1_notte");
}

TEST_CASE("Gotha: quattro carichi di bombe, e senza bombe la coda si fa pesante") {
    const auto& c = carichi_di(GOTHA);
    REQUIRE(c.size() == 4);
    const Velivolo vuoto = Velivolo::costruisci(leggi(), 3);
    for (int k = 0; k < 4; ++k) {
        CAPTURE(k);
        const Velivolo v = Velivolo::costruisci(leggi(k), 3);
        CHECK(v.massa() - vuoto.massa() > 160);
        CHECK(v.massa() - vuoto.massa() < 340);
        CHECK(v.baricentro().x > vuoto.baricentro().x + 0.01);       // sganciate, il baricentro va indietro [F GHS]
    }
}

TEST_CASE("Gotha: si passa per i tre posti, e la cabina si disegna girando la testa e di notte") {
    for (double ora : {10.0, 22.0}) {
        Volo g(4);
        g.sortita(Ordine::scrivi(Compito::bombardamento, GOTHA, 0, 0, false, 1, giorno_di(1918, 6, 15), ora));
        Tela q;
        Pittore p(q, Tavolozza::piave());
        Tasti t;
        g.guarda(2);
        std::set<std::vector<std::uint8_t>> viste;
        for (double x : {0.0, 0.5, -0.5, 1.0}) {
            t.guarda_x = x;
            for (int i = 0; i < 40; ++i) g.avanza(1 / 60.0, t);
            g.disegna(p), viste.insert(std::vector<std::uint8_t>(q.dati(), q.dati() + 960 * 540));
        }
        CHECK(viste.size() == 4);
        std::set<int> posti{g.posto()};
        for (int k = 0; k < 3; ++k) g.cambia_posto(), posti.insert(g.posto());
        CHECK(posti == std::set<int>{0, 1, 2});
    }
}
