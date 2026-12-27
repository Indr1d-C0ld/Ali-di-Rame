// Lo SPAD VII: due motori con le loro date, le persiane davanti al radiatore, il serbatoio che si butta, le aste rigide, le due file di cilindri, i montanti in mezzo.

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
Scheda leggi(const std::string& n = "spad7") { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
// si sale a tutto gas per qualche minuto; rende l'acqua e la forza che resta al motore
struct Caldo { double acqua = 0, resa = 0, persiana = 0; };
Caldo sali(double gradi, int a_mano, double velocita, bool sale, double minuti = 5, double gas = 1) {
    Scena z(5);
    Meteo m = Meteo::sereno();
    m.t0 = gradi, z.tempo_che_fa(m);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 500}, 0, velocita);
    auto& v = z.corpi[0];
    if (a_mano >= 0) v.persiana_a_mano = true, v.persiana = a_mano;
    Automatico p;
    p.quota = sale ? 6000 : 500, p.velocita = velocita;
    z.avanza(60 * minuti, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]); if (gas < 1) x.corpi[0].comandi.manetta = gas; });
    return {v.motore.acqua_t, v.motore.resa(), v.persiana};
}
}  // namespace

TEST_CASE("SPAD: centocinquanta cavalli fino ai primi di aprile, poi centottanta") {
    const Scheda s = leggi(), prima = s.al(giorno_di(1918, 4, 10)), dopo = s.al(giorno_di(1918, 4, 20));
    CHECK(prima.motore.cavalli == doctest::Approx(150));
    CHECK(dopo.motore.cavalli == doctest::Approx(180));
    Velivolo a = Velivolo::costruisci(prima, 3), b = Velivolo::costruisci(dopo, 3);
    auto massima = [](Velivolo& v, double h) { double k = 40; while (k < 80 && v.equilibrio(k, h, 1).salita > 0) k += 0.25; return k * 3.6; };
    const double va = massima(a, 2000), vb = massima(b, 2000);
    CAPTURE(va);
    CAPTURE(vb);
    CHECK(va == doctest::Approx(187).epsilon(0.05));       // le due tabelle, a duemila metri
    CHECK(vb == doctest::Approx(212).epsilon(0.05));
    CHECK(b.equilibrio(36, 1000, 1).salita > 1.15 * a.equilibrio(36, 1000, 1).salita);
}

TEST_CASE("SPAD: le persiane chiuse fanno bollire, aperte d'inverno l'acqua resta fredda, e il pilota sta in mezzo") {
    const Caldo chiuse = sali(28, 0, 33, true), aperte = sali(28, 1, 33, true), pilota = sali(28, -1, 33, true);
    CAPTURE(chiuse.acqua);
    CAPTURE(aperte.acqua);
    CAPTURE(pilota.acqua);
    CHECK(chiuse.acqua > aperte.acqua + 5);
    CHECK(pilota.persiana > 0.5);
    const Caldo gelo = sali(-6, 1, 50, false, 5, 0.45), riparo = sali(-6, -1, 50, false, 5, 0.45);
    CAPTURE(gelo.acqua);
    CAPTURE(riparo.acqua);
    CHECK(gelo.acqua < riparo.acqua);
    CHECK(riparo.persiana < 0.6);
    CHECK_FALSE(leggi("albatros_d3_oef153").persiane.ci_sono);
}

TEST_CASE("SPAD: il serbatoio della pancia si butta, e si torna con quello dell'ala") {
    Scena z(5);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1200}, 0, 46);
    REQUIRE(z.corpi[0].serbatoi.size() == 2);
    const double massa = z.corpi[0].massa();
    const int interi = z.corpi[0].pezzi_attivi();
    Automatico p;
    p.quota = 1200;
    auto vola = [&](double t) { z.avanza(t, [&](Scena& x) { const int r = x.corpi[0].comandi.rubinetto; x.corpi[0].comandi = p.comanda(x.corpi[0]), x.corpi[0].comandi.rubinetto = r; }); };
    vola(2);
    z.corpi[0].via_il_serbatoio = true;
    vola(30);
    const auto& v = z.corpi[0];
    CHECK_FALSE(v.parti[S(v.serbatoi[0].parte)].attiva);
    CHECK(v.massa() < massa - 50);
    CHECK(v.pezzi_attivi() >= interi - 2);                 // se ne va lui, non mezza pancia
    CHECK(v.comandi.rubinetto == 1);
    CHECK(v.motore.giri > 0.7 * v.motore.giri0);           // il motore non se n'è accorto
    CHECK(std::abs(v.pos.z - 1200) < 150);
    CHECK(z.corpi.size() >= 2);                            // e il serbatoio cade per conto suo
}

TEST_CASE("SPAD: se la pancia brucia il pilota la butta, e qualcuno si salva. Senza la maniglia nessuno") {
    int salvi[2]{};
    for (int modo = 0; modo < 2; ++modo)
        for (std::uint64_t k = 0; k < 24; ++k) {
            Scheda s = leggi();
            if (modo) for (auto& t : s.serbatoi) t.sganciabile = false;
            Scena z(20 + k);
            z.metti(Velivolo::costruisci(s, 3 + k), {0, 0, 1500}, 0, 46);
            Automatico p;
            p.quota = 1500;
            z.corpi[0].parti[S(z.corpi[0].serbatoi[0].parte)].fuoco = 0.35;        // «la benzina prende fuoco»
            z.avanza(40, [&](Scena& x) { const int r = x.corpi[0].comandi.rubinetto; x.corpi[0].comandi = p.comanda(x.corpi[0]), x.corpi[0].comandi.rubinetto = r; });
            const auto& v = z.corpi[0];
            salvi[modo] += v.pilota.vivo && v.fuoco_massimo() < 0.05 && v.pos.z > 800;
        }
    CAPTURE(salvi[0]);
    CAPTURE(salvi[1]);
    CHECK(salvi[0] >= 4);
    CHECK(salvi[1] <= 1);
}

TEST_CASE("SPAD: le aste degli alettoni si bucano piu' spesso di quanto si tronchino") {
    int prese = 0, tronche = 0;
    for (std::uint64_t k = 0; k < 160; ++k) {
        Scena z(300 + k);
        Velivolo v = Velivolo::costruisci(leggi(), 3 + k);
        std::size_t i = 0;
        while (i < v.cavi.size() && v.cavi[i].nome != "asta dell'alettone sinistro") ++i;
        REQUIRE(i < v.cavi.size());
        const auto& q = v.cavi[i].punti;
        const V3 m = (q[q.size() - 2] + q.back()) * 0.5;       // il tratto che sale fra le due ali
        Colpo c;
        c.p = v.in_mondo(m + V3{-4, 0, 0}), c.v = v.vel + v.q.ruota({650, 0, 0});
        v.colpisci(c, 8, z.amb);
        for (const auto& e : z.cronaca.eventi) prese += e.testo.find("forata: asta") != std::string::npos;
        if (!v.cavi[i].integro) ++prese, ++tronche;
    }
    CAPTURE(prese);
    CAPTURE(tronche);
    CHECK(prese > 80);
    CHECK((tronche > 0.2 * prese && tronche < 0.5 * prese));
}

TEST_CASE("SPAD: un colpo di fianco rovina la fila da quella parte") {
    int sinistra = 0, destra = 0;
    for (std::uint64_t k = 0; k < 60; ++k) {
        Scena z(700 + k);
        Velivolo v = Velivolo::costruisci(leggi(), 3 + k);
        REQUIRE(v.motore.cilindri.size() == 8);
        Colpo c;
        c.p = v.in_mondo({v.scheda().motore.x - 0.3 + 0.01 * static_cast<double>(k), 3, 0.26}), c.v = v.vel + v.q.ruota({0, -650, 0});
        v.colpisci(c, 8, z.amb);
        for (std::size_t i = 0; i < 8; ++i) if (!v.motore.cilindri[i] || v.motore.salute[i] < 0.99) ++(i < 4 ? sinistra : destra);
    }
    CAPTURE(sinistra);
    CAPTURE(destra);
    CHECK(sinistra > 5);
    CHECK(sinistra > 2 * destra);
}

TEST_CASE("SPAD: i montanti in mezzo non portano: persi quelli, l'ala regge lo stesso") {
    Velivolo v = Velivolo::costruisci(leggi(), 3);
    int quanti = 0;
    for (const auto& q : v.parti) quanti += q.nome.find("montante ausiliario") != std::string::npos;
    CHECK(quanti == 4);
    CHECK(v.regge() == doctest::Approx(1.0));
}

TEST_CASE("SPAD: e' della 77a, a Marcon, e dalla nostra parte") {
    CHECK(aereo_nostro(8));
    CHECK(std::string(casa_di(8)) == "Marcon");
    CHECK_FALSE(aereo_biposto(8));
    for (const Compito c : {Compito::caccia, Compito::scorta}) {
        CHECK(adatto(c, 8));
        const Ordine o = Ordine::scrivi(c, 8, 0, 1, true, 5, giorno_di(1918, 6, 16), 10);
        CHECK(o.aereo == 8);
        CHECK_FALSE(o.reparto.empty());
    }
}
