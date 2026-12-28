// I due aerei tedeschi, l'Albatros D.V e il DFW C.V: misure, prestazioni, l'ala bassa che vibra, l'artiglio; e i reparti che restano sul Piave fino a marzo 1918.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/modello.hpp"
#include "nucleo/avieri.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n, int carico = SENZA_BOMBE) {
    Scheda s = Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml");
    if (carico == SENZA_BOMBE) s.bombe.quante = 0;
    return s;
}
double sale(Velivolo& v, double quota) { double b = -9; for (double u = 24; u < 48; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) b = std::max(b, e.salita); return b; }
}  // namespace

TEST_CASE("tedeschi: superficie, peso, velocità e salita vicino alle fonti") {
    const struct { const char* n; double m2, kg; } Q[]{{"albatros_d5", 20.86, 915}, {"dfw_c5", 41.5, 1470}};
    for (const auto& q : Q) {
        CAPTURE(q.n);
        const Scheda s = leggi(q.n);
        Velivolo v = Velivolo::costruisci(s, 3);
        double ali = 0;
        for (const auto& t : v.strisce) ali += t.piano < 2 ? t.area : 0;
        CHECK(ali == doctest::Approx(q.m2).epsilon(0.02));
        CHECK(v.massa() == doctest::Approx(q.kg).epsilon(0.01));
        double k = 36;
        while (k < 75 && v.equilibrio(k, 0, 1).salita > 0) k += 0.25;
        CHECK(k * 3.6 == doctest::Approx(s.storia.vmax_kmh).epsilon(0.03));
        double t = 0;
        std::size_t i = 0;
        for (double h = 0; i < s.storia.salita.size() && h < 4000; h += 250) {
            t += 250 / sale(v, h + 125);
            if (h + 250 >= s.storia.salita[i][0]) { CAPTURE(h); CHECK(t == doctest::Approx(s.storia.salita[i][1]).epsilon(h < 1000 ? 0.22 : 0.12)); ++i; }
        }
        CHECK(i >= 4);
        CHECK(sale(v, 4750) > 0.4);
    }
}

TEST_CASE("tedeschi: il D.V è più lento dell'Oeffag, picchia meno, e il suo guscio è tondo") {
    const Scheda v = leggi("albatros_d5"), o = leggi("albatros_d3_oef153");
    CHECK(v.storia.vmax_kmh < o.storia.vmax_kmh);
    CHECK(v.limiti.picchiata_rottura_kmh < o.limiti.picchiata_rottura_kmh - 50);
    CHECK(v.fusoliera.tondo);
    CHECK(!o.fusoliera.tondo);
    CHECK(e_tedesca(v.nazione));
    CHECK(Modello::costruisci(Velivolo::costruisci(v, 3)).t.size() > 4000);
    CHECK(Modello::costruisci(Velivolo::costruisci(leggi("dfw_c5"), 3)).t.size() > 5000);
}

TEST_CASE("tedeschi: l'artiglio del DFW accorcia la corsa sul prato") {
    double corre[2]{};
    for (int k = 0; k < 2; ++k) {
        Scheda s = leggi("dfw_c5");
        if (!k) s.carrello.artiglio = 0;
        Scena z(5);
        z.metti(Velivolo::costruisci(s, 3), {}, 0, 0);
        auto& v = z.corpi[0];
        posa_a_terra(v, {0, 0, 0}, 0), v.spegni_e_raffredda();
        const V3 via = v.pos;
        const V3 u = v.q.ruota({1, 0, 0});
        v.fermo = false, v.vel = V3{u.x, u.y, 0} * (14 / std::hypot(u.x, u.y));
        z.avanza(25, [&](Scena& x) { x.corpi[0].comandi = {}, x.corpi[0].comandi.beccheggio = 1; });
        CHECK(z.corpi.size() == 1);
        corre[k] = std::hypot(z.corpi[0].pos.x - via.x, z.corpi[0].pos.y - via.y);
    }
    CAPTURE(corre[0]); CAPTURE(corre[1]);
    CHECK(corre[0] > 15);
    CHECK(corre[1] < 0.75 * corre[0]);
}

TEST_CASE("tedeschi: volano sul Piave da novembre a marzo, e poi non ci sono più") {
    CHECK(std::string(file_di(18)) == "albatros_d5");
    CHECK(std::string(file_di(19)) == "dfw_c5");
    for (int a : {18, 19}) {
        CAPTURE(a);
        CHECK(!aereo_nostro(a));
        CHECK(aereo_tedesco(a));
        for (std::uint64_t s = 1; s < 40; ++s) for (int t = 0; t <= DEL_GIORNO; ++t) CHECK(in_servizio(a, Ordine::scrivi(a == 18 ? Compito::caccia : Compito::fotografie, a, t, 1, true, s).giorno));
        CHECK(Ordine::scrivi(a == 18 ? Compito::caccia : Compito::fotografie, a, 0, 1, true, 5, giorno_di(1918, 6, 15), 10).giorno == partenza_di(a));
    }
    CHECK(aereo_biposto(19));
    CHECK(gregario_di(19) == 18);
    CHECK(!in_servizio(18, giorno_di(1918, 6, 15)));
    for (int a = 0; a < 18; ++a) CHECK(partenza_di(a) == armistizio());
}

TEST_CASE("tedeschi: tre Jasta, sette Flieger-Abteilungen e un Bogohl, fino a marzo del 1918; e fra loro non si fa carriera") {
    const auto& sc = Schieramento::piave();
    int caccia = 0, altri = 0, bombe = 0;
    for (const auto& r : sc.reparti) {
        if (r.parte != Bandiera::tedesca) continue;
        CAPTURE(r.nome);
        CHECK(r.fine <= giorno_di(1918, 3, 25));
        CHECK(r.il() == (r.lavoro == Mestiere::bombardamento ? "il " : "la ") + r.nome);
        ++(r.lavoro == Mestiere::caccia ? caccia : r.lavoro == Mestiere::ricognizione ? altri : bombe);
    }
    CHECK(caccia == 3);
    CHECK(altri == 7);
    CHECK(bombe == 1);
    CHECK(!alleata(Bandiera::tedesca));
    CHECK(gradi_di(Bandiera::tedesca)[static_cast<std::size_t>(primo_ufficiale(Bandiera::tedesca))] == "Leutnant");
    for (int r : Carriera::reparti_aperti(Bandiera::austriaca, giorno_di(1918, 1, 20))) CHECK(sc.reparti[static_cast<std::size_t>(r)].parte == Bandiera::austriaca);
}

TEST_CASE("tedeschi: nel mondo volano, vincono e perdono; a primavera se ne vanno") {
    Fronte f(1918);
    f.porta(giorno_di(1918, 2, 1));
    const auto t = f.totali();
    CHECK(t.voli[3] > 400);
    CHECK(t.persi[3] > 3);
    CHECK(std::any_of(f.gente().begin(), f.gente().end(), [](const Persona& p) { return p.parte == Bandiera::tedesca && p.nome == "Wilhelm Hippert"; }));
    f.porta(giorno_di(1918, 4, 1));
    const int prima = f.totali().voli[3];
    for (const auto& p : f.gente()) if (p.parte == Bandiera::tedesca) CHECK(p.stato != Stato::attivo);
    f.porta(giorno_di(1918, 5, 1));
    CHECK(f.totali().voli[3] == prima);
}

TEST_CASE("tedeschi: ognuno il suo segno, e solo sull'Albatros D.V") {
    CHECK(segno_del_reparto(18, "J39") == "corvo_nero");
    CHECK(segno_del_reparto(18, "J1") == "senza");
    int segni = 0;
    for (const auto& p : Schieramento::piave().assi)
        if (p.parte == Bandiera::tedesca && !p.pittura.empty()) { ++segni; CHECK(pittura_di(p, 18) == p.pittura); CHECK(pittura_di(p, 1) == "senza"); }
    CHECK(segni >= 6);
}

TEST_CASE("tedeschi: chi vola di qua li incontra d'inverno, non d'estate; e la loro caccia scorta i loro biposto") {
    for (int estate = 0; estate < 2; ++estate) {
        Sortita x(Ordine::scrivi(Compito::caccia, 0, 0, 2, false, 2, estate ? giorno_di(1918, 7, 10) : giorno_di(1918, 1, 20), 11));
        const auto z = x.apri();
        auto nemico = [&]() -> const Velivolo* { for (std::size_t i = 1; i < z->corpi.size(); ++i) if (!z->corpi[i].rottame && !e_italiana(z->corpi[i].scheda().nazione)) return &z->corpi[i]; return nullptr; };
        for (int i = 0; i < 900 * 60 && !nemico(); ++i) z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = x.da_solo(q), x.comanda(q); }), x.passo(*z, 1 / 60.0);
        REQUIRE(nemico());
        CHECK((nemico()->scheda().fusoliera.stile == "dfw") == !estate);
    }
    Sortita x(Ordine::scrivi(Compito::scorta, 18, 0, 1, false, 3, giorno_di(1918, 1, 20), 11));
    const auto z = x.apri();
    for (int i = 0; i < 300 * 60 && z->corpi.size() < 6; ++i) z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = x.da_solo(q), x.comanda(q); }), x.passo(*z, 1 / 60.0);
    CHECK(std::any_of(z->corpi.begin() + 1, z->corpi.end(), [](const Velivolo& v) { return v.scheda().fusoliera.stile == "dfw"; }));
}
