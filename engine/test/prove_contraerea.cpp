// Gli scoppi in cielo: che cosa c'è dentro la granata, quanto fumo fa, quanto dura, che cosa colpisce.
#include <doctest.h>

#include <deque>

#include "grafica/pittore.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda scheda(const char* n) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"); }
Scoppio con(Carica c, double z = 1500, std::uint64_t seme = 7) {
    const bool n = c == Carica::nera;
    return {0, {0, 0, z}, {180, 0, 170}, n ? Proietto::shrapnel : Proietto::granata, seme, c, n ? 0.080 : 0.45, 1, 1, false};
}
void in_volo(Velivolo& v, V3 dove, double prua, double velocita) { v.pos = dove, v.q = Quat::assetto(prua, 0, 0), v.vel = v.q.ruota({velocita, 0, 0}), v.w = {}; }
double dura(const Nube& n) {
    double t = 1;
    while (t < 900 && n.coperta(t) > 0.05) t += 1;
    return t;
}
}  // namespace

TEST_CASE("nube: cresce sempre, copre sempre meno, e in quota i gas si allargano di piu") {
    for (Carica c : {Carica::nera, Carica::ammonal, Carica::ekrasit, Carica::tritolo}) {
        const Nube n = Nube::di(con(c), Meteo::sereno());
        double r = 0, k = 1e9;
        for (double t = 0.02; t < 300; t *= 1.3) {
            CHECK(n.largo(t) > r);
            CHECK(n.coperta(t) < k);
            r = n.largo(t), k = n.coperta(t);
        }
        CHECK(n.largo(1) > 1.0);
        CHECK(n.largo(1) < 4.0);      // un pezzo da campo, non un grosso calibro
        CHECK(n.largo(60) < 16);
        CHECK(Nube::di(con(c, 5000), Meteo::sereno()).r0 > 1.1 * n.r0);
    }
}

TEST_CASE("nube: il carbonio del tritolo copre piu della polvere nera, e l'aria bagnata ingrossa il fumo bianco") {
    const Meteo m = Meteo::sereno();
    CHECK(Nube::di(con(Carica::tritolo), m).velo > 1.4 * Nube::di(con(Carica::nera), m).velo);
    Meteo secco = m, bagnato = m;
    secco.umido = 0.2, bagnato.umido = 0.95;
    CHECK(Nube::di(con(Carica::nera), bagnato).velo > 1.3 * Nube::di(con(Carica::nera), secco).velo);
    CHECK(Nube::di(con(Carica::tritolo), bagnato).velo == doctest::Approx(Nube::di(con(Carica::tritolo), secco).velo));
}

TEST_CASE("nube: con l'aria ferma resta minuti, con la tramontana si strappa presto") {
    const double calma = dura(Nube::di(con(Carica::tritolo), Meteo::sereno())), vento = dura(Nube::di(con(Carica::tritolo), Meteo::tramontana()));
    CAPTURE(calma);
    CAPTURE(vento);
    CHECK(calma > 120);
    CHECK(calma < 420);
    CHECK(vento < 0.5 * calma);
    CHECK(vento > 20);
}

TEST_CASE("nuvola: il vento la porta via, il lampo e breve e alla fine svanisce") {
    Fumi f(1);
    f.scoppio(con(Carica::tritolo), Meteo::tramontana());
    REQUIRE(f.nuvole.size() == 1);
    const V3 da = f.nuvole[0].centro();
    for (int k = 0; k < 600; ++k) f.avanza(1 / 60.0, {5, 0, 0});
    REQUIRE(f.nuvole.size() == 1);
    CHECK(f.nuvole[0].centro().x - da.x == doctest::Approx(50).epsilon(0.12));
    for (int k = 0; k < 60 * 200 && !f.nuvole.empty(); ++k) f.avanza(1 / 60.0, {5, 0, 0});
    CHECK(f.nuvole.empty());
}

TEST_CASE("nuvola: un aereo che ci passa dentro la taglia, uno lontano no") {
    const auto s = scheda("hanriot_hd1");
    auto scarto = [&](double lato) {
        Nuvola n = Nuvola::nasce(con(Carica::tritolo), Meteo::sereno());
        for (int k = 0; k < 120; ++k) n.passo(1 / 60.0, {});
        Velivolo v = Velivolo::costruisci(s);
        in_volo(v, n.centro() + V3{-60, lato, 0}, 0, 50);
        v.motore.giri = 1200, v.velocita = 50;
        for (int k = 0; k < 150; ++k) v.pos.x += 50 / 60.0, n.rompi(v, 1 / 60.0), n.passo(1 / 60.0, {});
        double via = 0;
        for (const auto& l : n.lobi) via = std::max(via, norma(l.via));
        return via;
    };
    CHECK(scarto(0) > 1.0);
    CHECK(scarto(60) == 0);
}

TEST_CASE("contraerea: ogni esercito coi suoi pezzi e le sue granate") {
    CHECK(LFA_M5_8.giberna->granate[0].carica == Carica::ammonal);
    CHECK(CK_75_27.giberna->granate[0].rosso);
    int quante = 0;
    for (int compito = 0; compito < 8; ++compito) for (int aereo : {2, 3}) {
        CAPTURE(compito);
        CAPTURE(aereo);
        Sortita sor(Ordine::scrivi(static_cast<Compito>(compito), aereo, 0, 1, false, 3));
        const auto pz = sor.apri();
        const Scena& z = *pz;
        quante += static_cast<int>(z.batterie.size());
        for (const auto& b : z.batterie) {
            const bool nostre = b.dati.giberna == &ITALIANA;
            CHECK(nostre == (Teatro::piave().nostra(b.pos.x, b.pos.y)));
        }
    }
    CHECK(quante > 8);
}

TEST_CASE("contraerea: una spoletta su tante non parte, e il proietto torna a terra") {
    Batteria b(LFA_M5_8, {0, 0, 0}, 4, 11);
    Casuale c(3);
    Ambiente a;
    a.caso = &c;
    b.cilecca = 1;
    b.ordine.tempo = 4;
    for (int k = 0; k < 6; ++k) b.partito({0, 0, 2}, unita({0.6, 0.1 * k, 1}), 1);
    for (int k = 0; k < 480 * 70; ++k) b.passo(PASSO, k * PASSO, nullptr, a);
    CHECK(b.scoppi.empty());
    CHECK(b.cadute.size() == 6);
    CHECK(b.in_volo() == 0);
    for (const auto& q : b.cadute) CHECK(q.p.z < 1);
}

TEST_CASE("contraerea: preso in pieno. Il motore arma la spoletta, la tela dell'ala no") {
    const auto s = scheda("hanriot_hd1");
    int scoppiati = 0, passati = 0;
    for (int giro = 0; giro < 24; ++giro) {
        std::deque<Velivolo> cielo;
        cielo.push_back(Velivolo::costruisci(s));
        auto& v = cielo[0];
        in_volo(v, {0, 0, 1000}, 0, 45);
        const bool ala = giro % 2;
        const V3 segno = v.in_mondo(ala ? v.parti[static_cast<std::size_t>(v.trova("ala superiore destra esterna"))].cg + V3{0.13, 0.11, 0} : v.parti[static_cast<std::size_t>(v.id.motore)].cg);
        Casuale c(static_cast<std::uint64_t>(50 + giro));
        Cronaca cr;
        Ambiente a;
        a.caso = &c, a.cronaca = &cr;
        Batteria b(LFA_M5_8, {0, 0, 0}, 1, static_cast<std::uint64_t>(giro));
        b.cilecca = 0, b.err_spoletta = 0, b.ordine.tempo = 9, b.cielo = &cielo;
        const V3 da = segno + V3{-10, 6, -60};
        b.partito(da, unita(segno - da), 0);
        for (int k = 0; k < 200; ++k) b.passo(PASSO, k * PASSO, nullptr, a);
        CHECK(b.in_pieno == 1);
        if (!b.scoppi.empty()) {
            CHECK(norma(b.scoppi[0].p - v.pos) < v.raggio());
            if (!ala) ++scoppiati;
        } else if (ala) ++passati;
    }
    CHECK(scoppiati >= 10);
    CHECK(passati >= 8);
}

TEST_CASE("contraerea: le schegge non guardano le coccarde, colpiscono chi c'e") {
    const auto s = scheda("hanriot_hd1");
    int altri = 0;
    for (int giro = 0; giro < 20; ++giro) {
        std::deque<Velivolo> cielo;
        for (int k = 0; k < 2; ++k) cielo.push_back(Velivolo::costruisci(s)), cielo.back().numero = k + 1, in_volo(cielo.back(), {0, 2000.0 * k, 1000}, 0, 45);
        Casuale c(static_cast<std::uint64_t>(90 + giro));
        Ambiente a;
        a.caso = &c;
        Batteria b(LFA_M5_8, {0, 0, 0}, 1, static_cast<std::uint64_t>(giro));
        b.cilecca = 0, b.err_spoletta = 0, b.parte_granate = 1, b.ordine.tempo = 0.40, b.cielo = &cielo;
        const V3 d = unita({0.3, 0.2, 1}), p = cielo[1].pos + V3{6, 4, -9};
        b.partito(p - d * 198, d, 0);
        for (int k = 0; k < 260; ++k) altri += b.passo(PASSO, k * PASSO, &cielo[0], a);
    }
    CHECK(altri > 20);
}

TEST_CASE("contraerea: chi passa basso e lontano resta dietro gli alberi; chi si avvicina si scopre") {
    int visto = 0, coperto = 0;
    for (std::uint64_t k = 1; k <= 40; ++k) {
        const Batteria b(LFA_M5_8, {0, 0, 0}, 4, k * 977);
        for (int g = 0; g < 36; ++g) {
            const V3 d{std::cos(g * PI / 18), std::sin(g * PI / 18), 0};
            CHECK(b.orizzonte(d) >= std::tan(5 * GRADI));
            CHECK(b.orizzonte(d) <= std::tan(10.1 * GRADI));
            CHECK(b.vede(d * 6000 + V3{0, 0, 2000}));        // in quota lo vedono tutti
            CHECK_FALSE(b.vede(d * 4000 + V3{0, 0, 300}));   // a trecento metri, da quattro chilometri, nessuno
            const bool v = b.vede(d * 2600 + V3{0, 0, 330});
            v ? ++visto : ++coperto;
        }
    }
    CHECK(visto > 200);                                      // in mezzo dipende dai filari
    CHECK(coperto > 200);
}
