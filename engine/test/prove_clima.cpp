// Il tempo del Piave: il sole al suo posto, i giorni che la storia racconta, le nubi che nascondono davvero. Le fonti: docs/ricerca/08_meteo.md
#include <doctest.h>

#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

TEST_CASE("il sole sta dove dicono le effemeridi, e l'orologio di guerra e' avanti d'un'ora") {
    struct Caso { int a, m, g; double ora, el, az; };          // ora solare; gradi, da docs/ricerca/08 §8
    for (const Caso& c : {Caso{1917, 12, 26, 9.0, 8, 137}, Caso{1918, 6, 21, 8.0, 35, 91}, Caso{1918, 10, 27, 6.75, 0, 108}}) {
        const V3 s = sole_alle(giorno_di(c.a, c.m, c.g), c.ora);
        CAPTURE(c.m);
        CHECK(std::asin(s.z) / GRADI == doctest::Approx(c.el).epsilon(0.02).scale(60));
        CHECK(std::fmod(450 - std::atan2(s.y, s.x) / GRADI, 360) == doctest::Approx(c.az).epsilon(0.015).scale(100));
        CHECK(norma(s) == doctest::Approx(1));
    }
    CHECK(legale(giorno_di(1918, 3, 9)) == 0);
    CHECK(legale(giorno_di(1918, 3, 10)) == 1);
    CHECK(legale(giorno_di(1918, 10, 7)) == 0);
    CHECK(legale_austriaca(giorno_di(1918, 4, 1)) == 0);       // dal 10 marzo al 15 aprile i due fronti avevano un'ora di differenza
    CHECK(data_scritta(giorno_di(1918, 11, 1)) == "1° novembre 1918");
    for (int n = 0; n < 730; ++n) {
        const Data d = data_di(n);
        REQUIRE(giorno_di(d.anno, d.mese, d.giorno) == n);
    }
}

TEST_CASE("i giorni che la storia racconta") {
    const Clima& k = Clima::piave();
    auto alle = [&](int a, int m, int g, double h) { return k.alle(giorno_di(a, m, g), h); };
    CHECK(alle(1917, 12, 26, 7.5).nebbia_cima > 40);           // il giorno di Istrana
    CHECK(alle(1917, 12, 26, 14).nebbia_cima == 0);
    CHECK(alle(1917, 12, 23, 10).nevica);
    CHECK(alle(1917, 12, 24, 10).neve > 3);
    CHECK(alle(1918, 6, 15, 5).pioggia == 0);                  // la battaglia del Solstizio: buono solo nelle prime ore
    CHECK(alle(1918, 6, 15, 5).nubi < 0.4);
    CHECK(alle(1918, 6, 15, 11).coperto());
    CHECK(alle(1918, 6, 17, 10).base < 1000);
    CHECK(alle(1918, 8, 9, 6).visibile > 15000);               // il volo su Vienna
    CHECK(alle(1918, 6, 20, 12.5).nubi < 0.8);
    CHECK(k.livello(giorno_di(1918, 10, 18), 0) == doctest::Approx(3.80));
    CHECK(k.livello(giorno_di(1918, 6, 9), 0) < 0.15);
    CHECK(k.giornata(giorno_di(1918, 6, 15)).documentata);
    CHECK(k.bollettino(giorno_di(1918, 6, 15)).find("prime ore") != std::string::npos);
}

TEST_CASE("il tempo cambia piano, sta nei limiti, e per lo stesso giorno e' sempre lo stesso") {
    const Clima& k = Clima::piave();
    int piove = 0, tutti = 0, caldi = 0;
    for (int n = Clima::DA; n < Clima::A; ++n) {
        Meteo prima = k.alle(n, 0);
        const Giornata& g = k.giornata(n);
        CAPTURE(data_scritta(n));
        REQUIRE(g.tn < g.tx);
        REQUIRE(g.alba < 8);
        REQUIRE(g.tramonto > 16);
        double massima = -99, quando = 0;
        for (int i = 1; i <= 288; ++i) {                       // ogni cinque minuti
            const double h = i / 12.0;
            const Meteo m = k.alle(n, h);
            CAPTURE(h);
            REQUIRE(std::abs(m.t0 - prima.t0) < 0.6);
            REQUIRE(m.umido > 0.1);
            REQUIRE(m.umido <= 1.0);
            REQUIRE(m.visibile > 500);
            REQUIRE(m.base > 250);
            REQUIRE(std::abs(std::log(m.visibile / prima.visibile)) < 0.75);
            REQUIRE(norma(m.vento) < 16);
            REQUIRE(std::abs(m.nebbia_cima - prima.nebbia_cima) < 60);
            if (m.t0 > massima) massima = m.t0, quando = h;
            prima = m;
        }
        REQUIRE(std::abs(k.alle(n + 1, 0).t0 - prima.t0) < 0.6);           // la mezzanotte non fa salti
        if (g.tipo == g.dopo && g.tipo == Tempo::sereno) CHECK(quando == doctest::Approx(14.5).epsilon(0.05));
        ++tutti, piove += g.tipo == Tempo::pioggia || g.tipo == Tempo::temporale || g.tipo == Tempo::bora_scura, caldi += data_di(n).mese == 7 && g.tx > 24;
        const Meteo a = k.alle(n, 9.3), b = k.alle(n, 9.3);
        REQUIRE(a.visibile == b.visibile);
        REQUIRE(a.pioggia == b.pioggia);
    }
    CHECK(piove > tutti / 5);                                  // Treviso: fra cento e centoventi giorni l'anno, e il 1918 di primavera fu bagnato
    CHECK(piove < tutti * 2 / 5);
    CHECK(caldi > 15);
}

TEST_CASE("dietro una nube non si vede: ne' chi vola, ne' chi punta") {
    Meteo m = Clima::piave().alle(giorno_di(1918, 6, 21), 13);
    std::vector<Cumulo> q;
    m.presso({0, 0, 0}, 9000, q);
    REQUIRE(q.size() > 8);
    int dentro = 0;
    q.erase(std::remove_if(q.begin(), q.end(), [](const Cumulo& c) { return c.sfatta > 0.3 || c.r < 150; }), q.end());      // gli stracci e quelle che si sciolgono si bucano
    REQUIRE(q.size() > 8);
    for (const auto& c : q) {
        const V3 cuore = c.pos + V3{0, 0, 0.4 * std::min(c.h, 0.75 * c.r)};
        dentro += m.dentro_nube(cuore);
        const V3 a = cuore + V3{-1.6 * c.r - 60, 0, 0}, b = cuore + V3{1.6 * c.r + 60, 0, 0};
        CHECK(m.velo(a, b) > 1);
        CHECK(m.velo(a + V3{0, 0, 2500}, b + V3{0, 0, 2500}) < 0.2);
    }
    CHECK(dentro == static_cast<int>(q.size()));
    // la bolla: sale sotto il cumulo, scende dove il cielo è vuoto, e in tutto fa quasi zero
    double somma = 0, su = -9, giu = 9;
    for (int i = -40; i < 40; ++i)
        for (int j = -40; j < 40; ++j) {
            const double w = m.bolla({i * 200.0, j * 200.0, 400}).z;
            somma += w, su = std::max(su, w), giu = std::min(giu, w);
        }
    CHECK(su > 1.0);
    CHECK(su < 6.0);
    CHECK(giu < -0.05);
    CHECK(std::abs(somma / 6400) < 0.5);
    // la nebbia: di traverso è un muro, dall'alto si intravede
    Meteo n;
    n.nebbia_cima = 120, n.nebbia_vis = 300;
    CHECK(n.velo({0, 0, 20}, {500, 0, 20}) > 1);
    CHECK(n.velo({0, 0, 1000}, {0, 0, 0}) < 0.6);
    CHECK(n.velo({0, 0, 1000}, {3000, 0, 0}) > 1);
    // lo strato: sopra e sotto sono due mondi
    const Meteo p = Meteo::pioggia_di_giugno();
    CHECK(p.velo({0, 0, 500}, {200, 0, 1700}) > 1);
    CHECK(p.velo({0, 0, 500}, {200, 0, 800}) < 0.2);
}

TEST_CASE("la batteria non spara a quello che sta sopra le nubi") {
    int colpi[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena s(4);
        Meteo m = Meteo::sereno();
        if (k) m.nubi = 0.95, m.base = 800;
        s.tempo_che_fa(m);
        s.batterie.push_back(Batteria(LFA_M5_8, {0, 0, 0}, 4, 11));
        s.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/saml_s2.toml"), 2), {-1500, 900, 2000}, 0, 40), s.bersaglio = 0;
        for (int i = 0; i < 25 * 20; ++i) s.avanza(0.05), colpi[k] = std::max(colpi[k], static_cast<int>(s.batterie[0].in_volo() + s.batterie[0].scoppi.size()));
    }
    CHECK(colpi[0] > 0);
    CHECK(colpi[1] == 0);
}

TEST_CASE("l'ordine si scrive col suo giorno: la nebbia si aspetta che si alzi, e al buio non si parte") {
    for (int n = primo_giorno(); n <= ultimo_giorno(); n += 3) {
        const Ordine o = Ordine::scrivi(Compito::fotografie, 2, DEL_GIORNO, 1, true, static_cast<std::uint64_t>(n), n);
        CAPTURE(o.data);
        REQUIRE(o.giorno == n);
        REQUIRE(o.solare() > alba_di(n) - 0.3);
        REQUIRE(o.solare() < tramonto_di(n));
        REQUIRE(o.tappe.front().p.z > 200);
    }
    const int istrana = giorno_di(1917, 12, 26);
    const Ordine a = Ordine::scrivi(Compito::colonna, 0, DEL_GIORNO, 1, true, 5, istrana), b = Ordine::scrivi(Compito::colonna, 0, DEL_GIORNO, 1, true, 5, giorno_di(1918, 6, 21));
    CHECK(a.cielo(a.solare()).nebbia_cima < 30);
    CHECK(norma(a.meta - b.meta) < 1);                         // la stessa missione, in un altro giorno
    const Ordine notte = Ordine::scrivi(Compito::colonna, 0, DEL_GIORNO, 1, true, 5, istrana, 3.0);           // alle tre di notte si vola, ma al buio
    CHECK(notte.solare() == doctest::Approx(3.0));
    CHECK(notte.al_buio());
    CHECK_FALSE(a.al_buio());
    CHECK(notte.cielo(notte.solare()).buio() > 0.99);
    // e nella scena il tempo cammina
    Sortita s(b);
    const auto z = s.apri();
    const double ora = z->meteo.ora;
    z->avanza(3.0);
    CHECK(z->meteo.ora > ora);
    CHECK(norma(z->meteo.deriva) > 0);
    CHECK(z->meteo.sole.z > 0.1);
}

TEST_CASE("fango e neve frenano le ruote, il gelo no") {
    Meteo m = Meteo::sereno();
    m.fango = 1, m.t0 = 8;
    CHECK(m.molle(Terreno::prato) == doctest::Approx(0.09));
    m.t0 = -4;
    CHECK(m.molle(Terreno::prato) < 0.005);            // gelato è duro
    m.neve = 10;
    CHECK(m.molle(Terreno::prato) > 0.09);
}
TEST_CASE("chi arriva dal sole non si vede, di lato si'") {
    Meteo m = Clima::piave().alle(giorno_di(1918, 6, 7), 8);
    CHECK(m.abbaglio(m.sole) > 0.9);
    CHECK(m.abbaglio({m.sole.y, -m.sole.x, m.sole.z}) == 0);
    CHECK(m.abbaglio(m.sole * -1) == 0);
    m.nubi = 0.95;
    CHECK(m.abbaglio(m.sole) == 0);
}

TEST_CASE("le nubi non si somigliano: specie, misura e altezza cambiano da una all'altra e da un giorno all'altro") {
    std::array<int, 6> tutte{};
    int torri_afa = 0, piatte_sereno = 0, sereno = 0;
    for (int n = giorno_di(1918, 6, 1); n < giorno_di(1918, 9, 1); ++n) {
        const Meteo m = Clima::piave().alle(n, 14);
        std::vector<Cumulo> q, r;
        m.presso({0, 0, 0}, 15000, q), m.presso({0, 0, 0}, 15000, r);
        REQUIRE(q.size() == r.size());
        for (std::size_t i = 0; i < q.size(); ++i) {
            const Cumulo& c = q[i];
            CHECK(c.h == r[i].h);                      // stesso giorno, stessa ora: le stesse nubi
            CHECK(c.quanti <= Cumulo::LOBI);
            CHECK(c.h < 2790);
            ++tutte[static_cast<std::size_t>(c.specie)];
            if (m.nome == std::string("sereno")) ++sereno, piatte_sereno += c.specie <= Cumulo::Specie::tondo;
            if (m.slancio > 0.7) torri_afa += c.specie == Cumulo::Specie::torreggiante;
        }
    }
    for (int k = 0; k < 5; ++k) CHECK(tutte[static_cast<std::size_t>(k)] > 100);
    CHECK(torri_afa > 100);
    CHECK(piatte_sereno > 0.7 * sereno);
}
