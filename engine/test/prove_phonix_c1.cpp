// Il Phönix C.I: lento, stabile, con i montanti a V che reggono lo sbalzo, il collare che non si strappa, la coda senza deriva. E il 121.17 sul Montello.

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
Scheda leggi(const std::string& n = "phonix_c1", int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); s.appendi(carico); return s; }
double sale(Velivolo& v, double quota) { double b = -9; for (double u = 24; u < 46; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) b = std::max(b, e.salita); return b; }
struct Tirata { std::size_t corpi = 1; double g = 0; };
Tirata richiama(bool senza_gamba, double g, double ms = 66) {
    Scena s(3);
    s.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 2000}, 0, ms);
    if (senza_gamba) for (int t = 0; t < 2; ++t) s.corpi[0].parti[S(s.corpi[0].id.puntone[0][t])].attiva = false;
    Tirata t;
    double b = 0;
    while (s.t < 4 && s.corpi.size() == 1) s.avanza(1 / 60.0, [&](Scena& z) { auto& v = z.corpi[0]; v.comandi.beccheggio = b = std::clamp(b + (g - v.carico) * 0.02, -1.0, 1.0), v.comandi.manetta = 1; t.g = std::max(t.g, v.carico); });
    t.corpi = s.corpi.size();
    return t;
}
}  // namespace

TEST_CASE("Phönix C.I: peso, velocità, salita e tangenza stanno vicino a quelli d'epoca") {
    const Scheda s = leggi();
    Velivolo v = Velivolo::costruisci(s, 3);
    CHECK(v.massa() == doctest::Approx(1240).epsilon(0.02));
    double k = 38;
    while (k < 70 && v.equilibrio(k, 0, 1).salita > 0) k += 0.25;
    CHECK(k * 3.6 == doctest::Approx(175).epsilon(0.03));
    double t = 0;
    std::size_t q = 0;
    for (double h = 0; q < s.storia.salita.size() && h < 5000; h += 250) {
        t += 250 / sale(v, h + 125);
        if (h + 250 >= s.storia.salita[q][0]) { CAPTURE(h); CHECK(t == doctest::Approx(s.storia.salita[q][1]).epsilon(0.17)); ++q; }
    }
    CHECK(q == s.storia.salita.size());
    CHECK(sale(v, 4500) > 0.5);
}

TEST_CASE("Phönix C.I: meno svelto dell'UFAG, ma in quota sale meglio, e in salita il muso resta fermo") {
    Velivolo p = Velivolo::costruisci(leggi(), 3), u = Velivolo::costruisci(leggi("ufag_c1"), 3);
    CHECK(sale(p, 2000) > 0.85 * sale(u, 2000));
    CHECK(sale(p, 4500) > sale(u, 4500));
    CHECK(leggi().storia.vmax_kmh < leggi("ufag_c1").storia.vmax_kmh);
    double balla[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena z(7);
        z.metti(Velivolo::costruisci(leggi(k ? "ufag_c1" : "phonix_c1"), 3), {0, 0, 1500}, 0, 36);
        Automatico a;
        a.quota = 3000, a.velocita = 36;
        z.avanza(8, [&](Scena& x) { x.corpi[0].comandi = a.comanda(x.corpi[0]); });
        z.avanza(40, [&](Scena& x) { x.corpi[0].comandi = a.comanda(x.corpi[0]), balla[k] += x.corpi[0].w.y * x.corpi[0].w.y; });
    }
    CHECK(balla[0] < balla[1]);
    // senza deriva sta dritto lo stesso
    CHECK(p.momento_a(40, 1000, 0.05, 0.05, 0).z * p.momento_a(40, 1000, 0.05, -0.05, 0).z < 0);
}

TEST_CASE("Phönix C.I: persa la gamba esterna della V, in volo piano tiene e in una richiamata no") {
    const Velivolo v = Velivolo::costruisci(leggi(), 3);
    for (int l = 0; l < 2; ++l) for (int t = 0; t < 2; ++t) REQUIRE(v.id.puntone[l][t] >= 0);
    const Tirata sano = richiama(false, 5.2), piano = richiama(true, 1.2, 44), rotto = richiama(true, 5.2);
    CAPTURE(sano.g); CAPTURE(rotto.g);
    CHECK(sano.corpi == 1);
    CHECK(sano.g > 4.5);
    CHECK(piano.corpi == 1);
    CHECK(rotto.corpi > 1);
}

TEST_CASE("Phönix C.I: se se ne va l'ala alta, i suoi montanti non restano per aria") {
    Scena z(5);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1200}, 0, 42);
    auto& v = z.corpi[0];
    int ala = -1;
    for (std::size_t i = 0; i < v.parti.size(); ++i) if (const auto& q = v.parti[i]; q.tipo == Tipo::ala && q.piano > 0 && q.lato > 0 && q.tratto == 1) ala = static_cast<int>(i);
    REQUIRE(ala >= 0);
    std::vector<Velivolo> nuovi;
    v.spezza(ala, z.amb, nuovi, "prova");
    CHECK_FALSE(v.parti[S(ala)].attiva);
    for (int t = 0; t < 2; ++t) CHECK_FALSE(v.parti[S(v.id.puntone[0][t])].attiva);
    for (int t = 0; t < 2; ++t) CHECK(v.parti[S(v.id.puntone[1][t])].attiva);       // dall'altra parte non è successo niente
}

TEST_CASE("Phönix C.I: il cerchio sta sul suo collare, e la picchiata che lo strappa all'UFAG non gli fa niente") {
    Scena z(5);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 3000}, 0, 60);
    Automatico p;
    p.quota = 300, p.velocita = 74;
    const int armi = static_cast<int>(z.corpi[0].armi.size());
    z.avanza(40, [&](Scena& x) {
        auto& v = x.corpi[0];
        v.comandi = p.comanda(v), v.comandi.mira = {0, 1, 0};
        if (v.pos.z > 900) v.comandi.beccheggio = std::clamp((-0.42 - assetto_di(v.q).beccheggio) * 2.0, -0.4, 0.4), v.comandi.manetta = 1;
    });
    auto& v = z.corpi[0];
    CHECK(static_cast<int>(v.armi.size()) == armi);
    if (v.id.cerchio >= 0) CHECK(v.parti[S(v.id.cerchio)].attiva);
    for (const auto& a : v.armi) CHECK(v.parti[S(a.parte)].attiva);
    CHECK(z.corpi.size() == 1);
}

TEST_CASE("Phönix C.I: i carichi di bombe, e la schiena più robusta di quella dell'UFAG") {
    const Scheda s = leggi();
    REQUIRE(s.carichi.size() >= 3);
    CHECK(leggi("phonix_c1", 0).bombe.quante > leggi().bombe.quante);
    CHECK(s.limiti.schiena > leggi("ufag_c1").limiti.schiena);
    Velivolo pieno = Velivolo::costruisci(leggi("phonix_c1", 1), 3);
    CHECK(sale(pieno, 0) > 1.8);
    CHECK(Modello::costruisci(pieno).t.size() > 5000);
}

TEST_CASE("Phönix C.I: al fronte dal 20 maggio 1918, alla Flik 28/D di Godega") {
    CHECK(aereo_biposto(11));
    CHECK_FALSE(aereo_nostro(11));
    CHECK(std::string(casa_di(11)) == "Godega");
    CHECK(Ordine::scrivi(Compito::fotografie, 11, 0, 1, true, 5, giorno_di(1918, 1, 1), 10).giorno >= giorno_di(1918, 5, 20));
}

TEST_CASE("Montello, 19 giugno 1918: tre posti, il biposto è il 121.17, e il gioco dice che è una delle due versioni") {
    const Duello* d = Duelli::tutti().trova("montello");
    REQUIRE(d);
    CHECK(d->giorno == giorno_di(1918, 6, 19));
    REQUIRE(d->chi.size() == 3);
    CHECK(d->chi[0].nome.find("Baracca") != std::string::npos);
    CHECK(d->chi[2].aereo == 11);
    CHECK(d->stima.find("fuoco da terra") != std::string::npos);
    CHECK(d->fine.find("mai stato chiarito") != std::string::npos);
    const Ordine o = d->ordine(2, 3);                    // chi vola il biposto ha prima le lastre da finire, poi la linea
    CHECK(norma(o.tappe[0].p - o.tappe[1].p) > 5000);
}
