// Il Voisin della SIT: due uomini, quattro ruote, le travi che si chiudono a V, il silenziatore che si arroventa, e la notte dell'informatore. Dossier 62.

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
Scheda leggi() { return Scheda::carica(KOTS_DATI "/aerei/voisin_sit.toml"); }
constexpr int VOISIN = 26;
}  // namespace

TEST_CASE("Voisin: due uomini, un motore che spinge, quattro ruote, un timone solo") {
    const Scheda s = leggi();
    CHECK(s.voisin());
    CHECK(s.spinta());
    CHECK(s.doppia());
    CHECK_FALSE(s.grande());
    CHECK_FALSE(s.a_prua());                             // chi osserva siede dietro a chi pilota [F]
    CHECK(s.y_carrello() == 0);
    const Velivolo v = Velivolo::costruisci(s, 3);
    CHECK(v.uomo(0).presente);
    CHECK(v.uomo(1).presente);
    CHECK_FALSE(v.uomo(2).presente);
    CHECK(v.serbatoi.size() == 2);
    REQUIRE(v.armi.size() == 1);
    int ruote = 0, timoni = 0;
    for (const auto& p : v.parti) ruote += p.tipo == Tipo::ruota, timoni += p.tipo == Tipo::timone;
    CHECK(ruote == 4);
    CHECK(timoni == 1);
    CHECK(v.massa() == doctest::Approx(1400).epsilon(0.03));      // [S]
    CHECK(std::abs(v.baricentro().y) < 0.03);
    CHECK(Modello::costruisci(v).t.size() > 9000);
}

TEST_CASE("Voisin: superficie, velocità e salita della scheda") {
    double area = 0;
    for (const auto& t : Velivolo::costruisci(leggi()).strisce) area += t.piano < 2 ? t.area : 0;
    CHECK(area == doctest::Approx(53.6).epsilon(0.11));           // quella della SIT [F]; le strisce non contano gli alettoni che si allargano né le estremità
    Velivolo v = Velivolo::costruisci(leggi());
    const auto& st = v.scheda().storia;
    double alto = 0;
    for (double k = 70; k < 140; k += 1) if (v.equilibrio(k / 3.6, 0, 1).salita > 0) alto = k;
    CHECK(alto == doctest::Approx(st.vmax_kmh).epsilon(0.03));
    double t = 0;
    std::size_t k = 0;
    for (double h = 0; h < 2500 && k < st.salita.size(); h += 250) {
        double b = 0;
        for (double q = 0.55; q < 0.95; q += 0.03) if (const auto e = v.equilibrio(st.vmax_kmh / 3.6 * q, h + 125, 1); e.trovato) b = std::max(b, e.salita);
        REQUIRE(b > 0);
        t += 250 / b;
        if (h + 250 >= st.salita[k][0]) { CAPTURE(st.salita[k][0]); CHECK(t == doctest::Approx(st.salita[k][1]).epsilon(0.12)); ++k; }
    }
    CHECK(k == 2);
}

TEST_CASE("Voisin: il silenziatore toglie forza, copre il rumore e a tutto gas si sfonda") {
    auto vola = [](bool dentro, double gas, double quanto) {
        Scena z(5);
        z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 900}, 0, 25);
        Automatico p;
        p.quota = 900, p.prua = 0, p.velocita = 24;
        z.avanza(quanto, [&](Scena& s) { auto& v = s.corpi[0]; v.comandi = p.comanda(v), v.comandi.manetta = gas, v.silenziato = dentro, v.silenziatore_a_mano = true; });
        return z.corpi[0];
    };
    const Velivolo libero = vola(false, 1.0, 60), zitto = vola(true, 1.0, 60);
    CHECK(si_sente(zitto) < 0.45 * si_sente(libero));             // a ottocento metri quasi non si udiva [F]
    CHECK(zitto.motore.giri < libero.motore.giri);
    CHECK(zitto.velocita < libero.velocita - 0.5);
    CHECK(libero.silenziatore_caldo < zitto.silenziatore_caldo);
    CHECK_FALSE(zitto.silenziatore_sfondato);
    CHECK(vola(true, 1.0, 420).silenziatore_sfondato);
    CHECK_FALSE(vola(true, 0.55, 420).silenziatore_sfondato);
    CHECK_FALSE(vola(false, 1.0, 420).silenziatore_sfondato);
}

TEST_CASE("Voisin: se chi gioca non ci bada, il pilota molla la maniglia prima che il tubo si sfondi") {
    Scena z(5);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 900}, 0, 25);
    Automatico p;
    p.quota = 900, p.prua = 0, p.velocita = 24;
    z.corpi[0].silenziato = true;
    z.avanza(420, [&](Scena& s) { auto& v = s.corpi[0]; v.comandi = p.comanda(v), v.comandi.manetta = 1; });
    CHECK_FALSE(z.corpi[0].silenziatore_sfondato);
    CHECK_FALSE(z.corpi[0].silenziato);
}

TEST_CASE("Voisin: chi osserva spara in avanti, sopra la testa di chi pilota, e non all'indietro") {
    Scena z(6);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1000}, 0, 26);
    const auto& v = z.corpi[0];
    auto vede = [&](V3 d) { return Mitragliere::scorge(v, v.pos + v.q.ruota(unita(d) * 200.0), 1); };
    CHECK(vede({1, 0, 0.1}));
    CHECK(vede({1, 0.6, 0.1}));
    CHECK_FALSE(vede({-1, 0, 0.0}));                              // dietro ci sono il motore e l'elica
    CHECK_FALSE(vede({-1, 0, -0.3}));
}

TEST_CASE("Voisin: vola di notte per il servizio informazioni, dal 15 maggio 1918, e nient'altro") {
    CHECK(std::string(file_di(VOISIN)) == "voisin_sit");
    CHECK(aereo_nostro(VOISIN));
    CHECK(aereo_delle_spie(VOISIN));
    CHECK_FALSE(aereo_da_caccia(VOISIN));
    CHECK_FALSE(in_servizio(VOISIN, giorno_di(1918, 5, 1)));
    CHECK(in_servizio(VOISIN, giorno_di(1918, 5, 31)));
    for (int c = 0; c <= static_cast<int>(Compito::volantini); ++c) {
        const Compito k = static_cast<Compito>(c);
        CAPTURE(c);
        CHECK(adatto(k, VOISIN) == (k == Compito::agente || k == Compito::piccioni));
    }
    for (std::uint64_t seme = 1; seme < 10; ++seme) {
        const Ordine o = Ordine::scrivi(Compito::agente, VOISIN, DEL_GIORNO, 0, false, seme);
        CAPTURE(seme);
        CHECK(o.al_buio());
        CHECK(in_servizio(VOISIN, o.giorno));
        CHECK(Sortita(o).apri()->corpi[0].bombe == 0);
    }
}

TEST_CASE("Voisin: di là col silenziatore, a terra, la coda voltata sulle ruote di dietro, e via") {
    for (std::uint64_t seme : {1u, 2u, 3u}) {
        CAPTURE(seme);
        Sortita s(Ordine::scrivi(Compito::agente, VOISIN, DEL_GIORNO, 0, false, seme));
        const auto z = s.apri();
        const double p = s.prato(0).prua();
        const V3 av{std::cos(p), std::sin(p), 0};
        auto& v = z->corpi[0];
        v.pos = s.ordine.meta - av * 1750 + V3{0, 0, 168}, v.vel = av * 25, v.q = Quat::assetto(p, 0.0, 0), v.w = {};
        s.tappa = s.ordine.lavoro;
        const std::size_t pezzi = static_cast<std::size_t>(v.pezzi_attivi());
        bool zitto = false;
        double sceso = -1, voltato = -1, prua = 0;
        while (z->t < 480 && !(sceso > 0 && z->corpi[0].pos.z > 60) && !s.finita(*z)) {
            z->avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = s.da_solo(x), s.comanda(x); });
            s.passo(*z, 1 / 60.0);
            const auto& w = z->corpi[0];
            zitto |= w.silenziato;
            if (sceso < 0 && s.agente == Sortita::Agente::scende) sceso = z->t;
            if (voltato < 0 && s.agente == Sortita::Agente::saluta) voltato = z->t, prua = assetto_di(w.q).prua;
        }
        CAPTURE(z->t);
        CAPTURE(s.dice);
        CAPTURE(static_cast<int>(s.agente));
        CHECK(zitto);
        REQUIRE(sceso > 0);
        REQUIRE(voltato > 0);
        MESSAGE("seme " << seme << ": sceso a " << sceso << " s, voltato in " << voltato - sceso << " s, prua cambiata di " << std::abs(std::remainder(prua - p, 2 * PI)) * 180 / PI << " gradi, pezzi " << z->corpi[0].pezzi_attivi() << " su " << pezzi);
        CHECK(voltato - sceso < 90);
        CHECK(s.agente == Sortita::Agente::al_sicuro);
        CHECK(z->corpi[0].pos.z > 60);
        CHECK(z->uomini.back().corpo.vivo);
        CHECK(static_cast<std::size_t>(z->corpi[0].pezzi_attivi()) + 2 >= pezzi);
    }
}

TEST_CASE("Voisin: la cabina si disegna girando la testa, di giorno e di notte, e la maniglia fa quello che dice") {
    for (double ora : {10.0, 22.0}) {
        Volo g(4);
        g.sortita(Ordine::scrivi(Compito::piccioni, VOISIN, 0, 0, false, 1, giorno_di(1918, 6, 15), ora));
        Tela q;
        Pittore p(q, Tavolozza::piave());
        Tasti t;
        g.guarda(2);
        std::set<std::string> viste;
        for (double x : {0.0, 0.5, -0.5, 1.0}) {
            t.guarda_x = x;
            for (int i = 0; i < 40; ++i) g.avanza(1 / 60.0, t);
            g.disegna(p), viste.insert(std::string(q.dati(), q.dati() + 960 * 540));
        }
        CHECK(viste.size() == 4);
        g.persiane(-1);
        CHECK(g.scena().corpi[0].silenziato);
        CHECK(g.scena().corpi[0].silenziatore_a_mano);
        g.persiane(1);
        CHECK_FALSE(g.scena().corpi[0].silenziato);
        g.persiane(1);
        CHECK_FALSE(g.scena().corpi[0].silenziatore_a_mano);       // ci bada di nuovo il pilota
    }
}
