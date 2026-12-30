// Il rilievo: quote dei luoghi noti, campi in piano, fiumi nel fondovalle, aerei che i monti li evitano.
#include <cmath>
#include <set>

#include <doctest.h>
#include "nucleo/campagna.hpp"
#include "nucleo/campo.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/rilievo.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/teatro.hpp"

using namespace kots;

TEST_CASE("rilievo: le cime sono dove devono, la pianura è a zero e la griglia è continua") {
    const Teatro& te = Teatro::piave();
    const Rilievo& r = Rilievo::piave();
    // sul mare 1775, 1570, 371, 2106, 2232 metri; nel gioco si conta dalla pianura vicina, e la maglia di cento metri smussa le punte
    for (const auto& [la, lo, da, a] : {std::array{45.8728, 11.7994, 1540.0, 1720.0}, {45.945, 12.010, 1300.0, 1520.0}, {45.812, 12.125, 150.0, 330.0}, {45.987, 11.505, 1750.0, 2110.0}, {45.792, 11.178, 1850.0, 2200.0}}) {
        const V3 p = te.da_geo(la, lo);
        CAPTURE(la);
        CHECK(r.attorno(p.x, p.y, 300) > da);
        CHECK(r.quota(p.x, p.y) < a);
    }
    for (const auto& [la, lo] : {std::pair{45.666, 12.245}, {45.437, 12.335}, {45.780, 12.488}, {45.547, 11.60}, {45.396, 11.848}}) {
        const V3 p = te.da_geo(la, lo);
        CHECK(quota_vera(p.x, p.y) == 0);
    }
    Casuale k(3);
    for (int i = 0; i < 4000; ++i) {
        const double x = k.uniforme(te.ovest, te.est), y = k.uniforme(te.sud, te.nord);
        const V3 n = r.normale(x, y);
        CHECK(norma(n) == doctest::Approx(1));
        CHECK(std::abs(r.quota(x + 0.01, y) - r.quota(x, y)) < 0.1);
        CHECK(r.attorno(x, y, 500) >= r.quota(x, y) - 1e-6);
    }
}

TEST_CASE("rilievo: i campi di volo sono in piano, e quello che ci sta sopra poggia per terra") {
    const Teatro& te = Teatro::piave();
    for (const auto& c : te.campi) {
        CAPTURE(c.nome);
        const double q = quota_vera(c.x, c.y);
        for (int i = -4; i <= 4; ++i)
            for (int j = -2; j <= 2; ++j) {
                const double u = i * 100.0, v = j * 100.0;
                CHECK(std::abs(quota_vera(c.x + u * std::cos(c.prua) - v * std::sin(c.prua), c.y + u * std::sin(c.prua) + v * std::cos(c.prua)) - q) < 2.5);
            }
        const Base b = Base::apri(c);
        CHECK(b.quota == doctest::Approx(q));
    }
}

TEST_CASE("rilievo: i fiumi corrono nel fondovalle e le ferrovie non scalano le pareti") {
    const Teatro& te = Teatro::piave();
    for (const auto& f : te.fiumi) {
        CAPTURE(f.nome);
        int alti = 0, quanti = 0;
        for (const auto& n : f.n) {
            double intorno = 0;
            for (int g = 0; g < 8; ++g) intorno += quota_vera(n.x + 1500 * std::cos(g * PI / 4), n.y + 1500 * std::sin(g * PI / 4)) / 8;
            ++quanti, alti += quota_vera(n.x, n.y) > intorno + 15;
        }
        CHECK(alti * 12 <= quanti);
    }
    for (const auto& l : te.ferrovie) {
        int ripidi = 0;
        for (std::size_t i = 0; i + 1 < l.n.size(); ++i) ripidi += std::abs(quota_vera(l.n[i + 1].x, l.n[i + 1].y) - quota_vera(l.n[i].x, l.n[i].y)) > 0.16 * std::max(200.0, l.n[i + 1].s - l.n[i].s);
        CHECK(ripidi * 8 <= static_cast<int>(l.n.size()));
    }
}

TEST_CASE("rilievo: la neve scende d'inverno e d'estate non c'è") {
    double prima = 0;
    for (const auto& [g, da, a] : {std::tuple{giorno_di(1918, 1, 20), 0.0, 900.0}, {giorno_di(1918, 4, 10), 0.0, 1500.0}, {giorno_di(1918, 5, 24), 1500.0, 2300.0}, {giorno_di(1918, 8, 1), 3000.0, 1e10}}) {
        const Meteo m = Clima::piave().alle(g, 12);
        CAPTURE(g);
        CHECK(m.neve_da >= da);
        CHECK(m.neve_da <= a);
        CHECK(m.neve_da >= prima);
        prima = m.neve_da;
    }
}

TEST_CASE("rilievo: un monte in mezzo nasconde, e i cumuli non posano sui prati") {
    const Teatro& te = Teatro::piave();
    Meteo m = Meteo::sereno();
    auto a = [&](double la, double lo, double su) { V3 p = te.da_geo(la, lo); p.z = quota_vera(p.x, p.y) + su; return p; };
    const V3 sud = a(45.80, 11.76, 300), nord = a(46.02, 11.90, 300);        // dal piede del Grappa alla conca di Feltre
    CHECK(m.velo(sud, nord) > 1);
    CHECK(m.velo(sud + V3{0, 0, 2600}, nord + V3{0, 0, 2600}) < 1);
    const V3 t = a(45.70, 12.20, 0);
    CHECK(m.velo(t, t + V3{3000, 0, 2}) < 1);                                // in pianura, da terra a terra
    m.cumuli = true, m.nubi = 0.5, m.base = 700, m.seme = 5;
    std::vector<Cumulo> q;
    m.presso(a(45.92, 11.75, 0), 9000, q);
    REQUIRE(q.size() > 4);
    int bassi = 0;
    for (const auto& c : q) bassi += c.pos.z < quota_vera(c.pos.x, c.pos.y) + 60;
    CHECK(bassi * 10 <= static_cast<int>(q.size()));
    m.presso(a(45.60, 12.40, 0), 9000, q);
    for (const auto& c : q) CHECK(std::abs(c.pos.z - 700) <= 61);
}

TEST_CASE("rilievo: chi vola alla cieca verso un monte lo scavalca o lo aggira") {
    const Teatro& te = Teatro::piave();
    Casuale k(7);
    for (const char* chi : {"hanriot_hd1", "brandenburg_c1", "albatros_d3_oef153", "spad13"})
        for (int i = 0; i < 3; ++i) {
            Scena z(1);
            z.ambienta(te), z.tempo_che_fa(Meteo::sereno());
            V3 a = te.da_geo(k.uniforme(45.80, 46.02), k.uniforme(11.30, 12.10));
            const double g = k.uniforme(0, 2 * PI);
            a.z = z.terra(a) + 450;
            z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + chi + ".toml"), 1), a, g, 44);
            Automatico p;
            p.quota = 700, p.prua = g, p.velocita = 46;
            double minimo = 1e9;
            while (z.t < 240 && z.corpi[0].comandabile()) z.avanza(0.1, [&](Scena& s) { s.corpi[0].comandi = p.comanda(s.corpi[0]); }), minimo = std::min(minimo, z.alto(z.corpi[0].pos));
            CAPTURE(chi);
            CAPTURE(i);
            CHECK(minimo > 20);
            CHECK_FALSE(z.corpi[0].a_terra);
        }
}

TEST_CASE("rilievo: chi esce basso da un attacco in fondo alla Valsugana gira fra le pareti e non le tocca") {
    int persi = 0;
    for (int i = 0; i < 8; ++i) {
        Scena z(1);
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        const Base* b = nullptr;
        for (const auto& q : z.basi) if (q.campo->nome == "Grigno") b = &q;
        REQUIRE(b);
        const double g = i * PI / 4 + 0.26;
        const V3 t{b->campo->x, b->campo->y, 0};
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/sopwith_camel.toml"), 1), {t.x + 300 * std::cos(g), t.y + 300 * std::sin(g), b->quota + 90}, g, 46);
        Automatico au;
        double basso = 1e9;
        while (z.t < 240 && !z.corpi[0].a_terra) {
            z.avanza(1 / 60.0, [&](Scena& s) { auto& v = s.corpi[0]; au.prua = std::atan2(t.y - v.pos.y, t.x - v.pos.x), au.sopra = 130, au.quota = 330, au.velocita = 50, v.comandi = au.comanda(v); });
            basso = std::min(basso, z.alto(z.corpi[0].pos));
        }
        persi += basso < 25;
    }
    CHECK(persi == 0);
}

TEST_CASE("rilievo: nei campi di montagna ogni aereo che ci stava atterra intero e in tempo") {
    struct C { const char *chi, *campo; };
    for (const C& c : {C{"phonix_d1", "Romagnano"}, C{"phonix_d1", "Ospedaletto"}, C{"albatros_d3_oef153", "Pergine"}, C{"phonix_d2", "Casona di Feltre"}, C{"dfw_c5", "Ospedaletto"}, C{"dfw_c5", "Pergine"}, C{"brandenburg_c1", "Grigno"}, C{"ufag_c1", "S. Pietro in Campo"}}) {
        Scena z(1);
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        const Base* b = nullptr;
        for (const auto& q : z.basi) if (q.campo->nome == c.campo) b = &q;
        REQUIRE(b);
        const V3 p{b->campo->x + 2063, b->campo->y + 1412, 0};
        z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + c.chi + ".toml"), 1), {p.x, p.y, std::max(z.terra(p) + 300, b->quota + 700)}, 0.6 + PI, 42);
        auto& v = z.corpi[0];
        const int interi = v.pezzi_attivi();
        Automatico au;
        while (z.t < 900 && !(v.a_terra && v.velocita < 0.5)) z.avanza(1 / 60.0, [&](Scena&) { v.comandi = au.rientra(v, *b); });
        CAPTURE(c.chi);
        CAPTURE(c.campo);
        CHECK(v.a_terra);
        CHECK(v.pezzi_attivi() == interi);
        CHECK(std::abs(b->u(v.pos)) < 400);
    }
}

TEST_CASE("dal prato fradicio un biposto lascia a terra le bombe che non servono") {
    int molli = 0, sodi = 0;
    for (int g = giorno_di(1918, 3, 10); g < giorno_di(1918, 6, 10); g += 3) {
        const Ordine foto = Ordine::scrivi(Compito::fotografie, 16, DEL_GIORNO, 1, true, 5, g), bombe = Ordine::scrivi(Compito::bombardamento, 16, DEL_GIORNO, 1, true, 5, g);
        const double m = foto.cielo(foto.solare()).molle(Terreno::prato);
        CHECK(foto.carico == (m < PRATO_MOLLE ? 0 : SENZA_BOMBE));
        CHECK(bombe.carico != SENZA_BOMBE);        // chi va a bombardare le bombe le porta
        (m < PRATO_MOLLE ? sodi : molli)++;
    }
    CHECK(molli > 0);
    CHECK(sodi > 0);
}

TEST_CASE("col vento di fianco i biposto atterrano interi") {
    for (const char* n : {"dfw_c5", "phonix_c1", "ufag_c1", "pomilio_pe", "re8", "sva5", "sia7b", "sp3", "bristol_f2b"})
        for (const V3 vento : {V3{-1.5, -1.9, 0}, V3{-3.0, 2.0, 0}}) {
            Scena z(1);
            z.ambienta(Teatro::piave());
            Meteo m = Meteo::sereno();
            m.t0 = 15, m.vento = vento, z.tempo_che_fa(m);
            const Base* b = nullptr;
            for (const auto& q : z.basi) if (q.campo->nome == "Villaverla") b = &q;
            REQUIRE(b);
            z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"), 1), {b->campo->x + 2500 * std::cos(0.6), b->campo->y + 2500 * std::sin(0.6), 500}, 0.6 + PI, 36);
            auto& v = z.corpi[0];
            v.vel += m.vento_a(500);
            const int interi = v.pezzi_attivi();
            Automatico a;
            while (z.t < 700 && !(v.a_terra && v.velocita < 0.5)) z.avanza(1 / 60.0, [&](Scena&) { v.comandi = a.rientra(v, *b); });
            CAPTURE(n);
            CAPTURE(vento.y);
            CHECK(v.a_terra);
            CHECK(interi - v.pezzi_attivi() <= 2);      // una botta al carrello può capitare, un'ala no
        }
}
