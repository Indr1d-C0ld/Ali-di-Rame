// L'UFAG C.I: quello che aveva di suo. La coda che cambia, il muso che si impenna in salita, il cerchio dell'osservatore, la schiena debole, le bombe sotto le ali, il Tubus.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/modello.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(const std::string& n = "ufag_c1") { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
// quanto balla il muso: scarto medio della velocità di beccheggio, a comandi tenuti dall'automatico
double balla(double cabra, double quota, double velocita, bool sale) {
    Scheda s = leggi();
    s.indole.cabra = cabra;
    Scena z(7);
    z.metti(Velivolo::costruisci(s, 3), {0, 0, quota}, 0, velocita);
    Automatico p;
    p.quota = quota + (sale ? 1500 : 0), p.velocita = velocita;
    double q = 0;
    int n = 0;
    z.avanza(8, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]); });
    z.avanza(50, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]), q += x.corpi[0].w.y * x.corpi[0].w.y, ++n; });
    CHECK(z.corpi[0].pezzi_attivi() == Velivolo::costruisci(s, 3).pezzi_attivi());
    return std::sqrt(q / n);
}
}  // namespace

TEST_CASE("UFAG: la coda delle prime macchine, e quella dalla 161.91") {
    const Scheda s = leggi(), prima = s.al(giorno_di(1918, 6, 30)), dopo = s.al(giorno_di(1918, 7, 2));
    CHECK(prima.senza_deriva);
    CHECK_FALSE(dopo.senza_deriva);
    CHECK(prima.coda.corda_timone > dopo.coda.corda_timone);
    for (const auto& q : {prima, dopo}) {          // tutt'e due stanno dritte da sole
        Velivolo v = Velivolo::costruisci(q, 3);
        CHECK(v.momento_a(40, 1000, 0.05, 0.05, 0).z * v.momento_a(40, 1000, 0.05, -0.05, 0).z < 0);
        const Modello m = Modello::costruisci(v);
        CHECK(m.t.size() > 5000);
    }
}

TEST_CASE("UFAG: in salita il muso si impenna da solo, e sopra i quattromila balla anche in piano") {
    const double c = leggi().indole.cabra;
    const double sale = balla(c, 1500, 36, true), sale_senza = balla(0, 1500, 36, true), piano = balla(c, 1500, 45, false), alto = balla(c, 4300, 42, false);
    CAPTURE(sale);
    CAPTURE(sale_senza);
    CAPTURE(piano);
    CAPTURE(alto);
    CHECK(sale > 1.5 * sale_senza);
    CHECK(sale > 1.3 * piano);
    CHECK(alto > 1.3 * piano);
}

TEST_CASE("UFAG: il cerchio dell'osservatore regge il volo, e si strappa in picchiata con l'arma di traverso") {
    for (const bool picchia : {false, true}) {
        CAPTURE(picchia);
        Scheda s = leggi();
        s.appendi(-1);
        Scena z(5);
        z.metti(Velivolo::costruisci(s, 3), {0, 0, 3000}, 0, picchia ? 60 : 42);
        REQUIRE(z.corpi[0].id.cerchio >= 0);
        Automatico p;
        p.quota = picchia ? 300 : 3000, p.velocita = picchia ? 74 : 45;
        const int cerchio = z.corpi[0].id.cerchio;
        z.avanza(picchia ? 45 : 60, [&](Scena& x) {
            auto& v = x.corpi[0];
            v.comandi = p.comanda(v), v.comandi.mira = {0, 1, 0};
            if (picchia) v.comandi.beccheggio = std::clamp((-0.42 - assetto_di(v.q).beccheggio) * 2.0, -0.4, 0.4), v.comandi.manetta = 1;
            if (v.pos.z < 700) v.comandi = p.comanda(v);
        });
        CHECK(z.corpi[0].parti[S(cerchio)].attiva != picchia);
    }
}

TEST_CASE("UFAG: la schiena e' piu' debole, il resto no") {
    Scheda forte = leggi();
    forte.limiti.schiena = 1;
    const Velivolo a = Velivolo::costruisci(leggi(), 3), b = Velivolo::costruisci(forte, 3);
    int deboli = 0;
    for (std::size_t i = 0; i < a.parti.size(); ++i) {
        if (a.parti[i].tipo == Tipo::fusoliera && a.parti[i].genitore >= 0) deboli += a.parti[i].giunto.m < 0.9 * b.parti[i].giunto.m;
        else if (a.parti[i].tipo == Tipo::ala) CHECK(a.parti[i].giunto.m == doctest::Approx(b.parti[i].giunto.m).epsilon(0.02));
    }
    CHECK(deboli >= 1);
}

TEST_CASE("UFAG: dodici bombe sotto le ali, una per parte; e se l'ala se ne va, vanno con lei") {
    Scheda s = leggi();
    s.appendi(0);
    Scena z(5);
    z.metti(Velivolo::costruisci(s, 3), {0, 0, 1200}, 0, 42);
    auto& v = z.corpi[0];
    REQUIRE(v.bombe == 12);
    Automatico p;
    p.quota = 1200, p.velocita = 42;
    std::vector<double> y;
    for (int i = 0; i < 2; ++i) {
        const std::size_t prima = z.cadute.size();
        z.avanza(1.0, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]), x.corpi[0].comandi.bombe = x.t - std::floor(x.t) < 0.3; });
        REQUIRE(z.cadute.size() > prima);
        y.push_back(z.cadute.back().p.y - z.corpi[0].pos.y);
    }
    CHECK(y[0] * y[1] < 0);
    CHECK(std::abs(y[0]) > 0.9);
    std::vector<Velivolo> nuovi;
    int ala = -1;
    for (std::size_t i = 0; i < z.corpi[0].parti.size(); ++i) if (const auto& q = z.corpi[0].parti[i]; q.tipo == Tipo::ala && q.piano < 0 && q.lato > 0 && q.tratto == 0) ala = static_cast<int>(i);
    REQUIRE(ala >= 0);
    z.corpi[0].spezza(ala, z.amb, nuovi, "prova");
    CHECK(z.corpi[0].bombe == 0);
    CHECK(nuovi.size() == 1);
}

TEST_CASE("UFAG: ci si lancia in due, la seta si apre, e il rapporto lo racconta") {
    for (const double quota : {900.0, 24.0}) {
        CAPTURE(quota);
        Sortita q(Ordine::scrivi(Compito::fotografie, 7, 0, 0, false, 3, giorno_di(1918, 8, 10), 11));
        const auto zp = q.apri();
        Scena& z = *zp;
        auto& io = z.corpi[0];
        io.pos.z = z.suolo.in(io.pos.x, io.pos.y).quota + quota, io.vel = io.q.ruota({42, 0, 0});
        Automatico p;
        p.quota = io.pos.z, p.velocita = 42, p.prua = assetto_di(io.q).prua;
        auto gira = [&](double s) {
            for (const double fine = z.t + s; z.t < fine;) z.avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]), q.comanda(x); }), q.passo(z, 1 / 60.0);
        };
        gira(0.5);
        CHECK_FALSE(q.si_lancia(z).empty());         // la prima volta avverte soltanto
        CHECK(z.lanci.empty());
        q.si_lancia(z), gira(2.0);
        CHECK(z.lanci.size() == 2);
        CHECK(q.il_nostro_salto(z) != nullptr);
        CHECK_FALSE(z.corpi[0].pilota.presente);
        for (int i = 0; i < 400 && !q.finita(z); ++i) gira(1);
        REQUIRE(q.finita(z));
        const Esito e = q.esito(z);
        CHECK(e.perso);
        CHECK_FALSE(e.compiuto);
        CHECK(z.pilota_di(z.corpi[0].numero).vivo == (quota > 500));
        CHECK(std::any_of(e.righe.begin(), e.righe.end(), [&](const std::string& s) { return s.find(quota > 500 ? "sceso col paracadute" : "lanciato troppo basso") != std::string::npos; }));
    }
    Sortita h(Ordine::scrivi(Compito::caccia, 0, 0, 0, false, 3));      // gli italiani non l'avevano
    const auto z = h.apri();
    h.si_lancia(*z), h.si_lancia(*z);
    CHECK(z->lanci.empty());
}

TEST_CASE("UFAG: dal luglio 1918 vola anche per conto suo, dalla parte degli imperiali") {
    CHECK(aereo_biposto(7));
    CHECK_FALSE(aereo_nostro(7));
    CHECK(std::string(casa_di(7)) == "Gajarine");
    CHECK(Ordine::scrivi(Compito::fotografie, 7, 0, 1, true, 5, giorno_di(1918, 1, 1), 10).giorno >= giorno_di(1918, 6, 1));
}

TEST_CASE("UFAG: anche un equipaggio nemico lascia l'aereo che brucia, ma non tutti si decidono") {
    int saltati = 0, provati = 0;
    for (int k = 0; k < 6; ++k) {
        Sortita q(Ordine::scrivi(Compito::caccia, 0, 0, 0, false, static_cast<std::uint64_t>(k + 1), giorno_di(1918, 8, 10), 11));
        const auto zp = q.apri();
        Scena& z = *zp;
        const V3 p = z.corpi[0].pos;
        const std::size_t i = z.corpi.size();
        z.metti(Velivolo::costruisci(leggi(), 40 + k), p + V3{400, 200, 100}, 0, 40);
        z.corpi[i].incendia(z.corpi[i].id.abitacolo, 0.6);
        Automatico a, b;
        a.quota = p.z, b.quota = p.z + 100;
        for (const double fine = z.t + 9; z.t < fine;)
            z.avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = a.comanda(x.corpi[0]), x.corpi[i].comandi = b.comanda(x.corpi[i]), q.comanda(x); }), q.passo(z, 1 / 60.0);
        for (int posto : {0, 1}) ++provati, saltati += Sortita::saltato(z, z.corpi[i].numero, posto);
    }
    CAPTURE(saltati);
    CHECK(saltati >= 3);
    CHECK(saltati < provati);
}

TEST_CASE("UFAG: dall'estate e' uno dei biposto da scortare, prima no") {
    int estate = 0, inverno = 0;
    for (std::uint64_t s = 1; s <= 10; ++s)
        for (const bool tardi : {true, false}) {
            Sortita q(Ordine::scrivi(Compito::scorta, 1, 0, 0, false, s, tardi ? giorno_di(1918, 8, 10) : giorno_di(1918, 3, 10), 11));
            const auto z = q.apri();
            auto& io = z->corpi[0];
            const V3 c = q.ordine.tappe[0].p;
            io.pos = {c.x + 900, c.y, c.z}, io.vel = io.q.ruota({42, 0, 0});
            Automatico p;
            p.quota = c.z;
            for (int i = 0; i < 30; ++i) z->avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]), q.comanda(x); }), q.passo(*z, 1 / 60.0);
            for (const auto& v : z->corpi) (tardi ? estate : inverno) += v.scheda().fusoliera.stile == "ufag";
        }
    CAPTURE(estate);
    CHECK((estate >= 1 && estate <= 8));
    CHECK(inverno == 0);
}
