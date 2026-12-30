// Il Nieuport 27: la pinna fissa e il cofano chiuso, la Vickers nell'elica, la Lewis che si aggiunge a richiesta. La lupa della 79ª e il bastone di Cerutti.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "nucleo/allestimento.hpp"
#include "nucleo/avieri.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/raggi.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/segni.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n = "nieuport27") { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
double sale(const Scheda& s, double quota) {
    Velivolo v = Velivolo::costruisci(s, 3);
    double r = -9;
    for (double u = 24; u < 46; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) r = std::max(r, e.salita);
    return r;
}
}  // namespace

TEST_CASE("Nieuport 27: sale meglio del Bébé e un po' meglio dell'Hanriot, e in piano resta indietro") {
    const Scheda s = leggi();
    CHECK(s.nieuport27());
    CHECK_FALSE(leggi("nieuport11").nieuport27());
    CHECK(s.storia.vmax_kmh == doctest::Approx(172));
    CHECK(s.storia.vmax_kmh < leggi("hanriot_hd1").storia.vmax_kmh);
    CHECK(s.storia.vmax_kmh < leggi("albatros_d3_oef153").storia.vmax_kmh);
    CHECK(sale(s, 2000) > sale(leggi("nieuport11"), 2000) + 1.0);
    CHECK(sale(s, 2000) > 4.2);
    CHECK(sale(s, 5000) > 1.0);
    CHECK(sale(s, 7000) < 0.5);
    CHECK(s.inferiore.corda < 0.60 * s.superiore.corda);
    const double massa = Velivolo::costruisci(s, 3).massa();
    CHECK(massa > 560);
    CHECK(massa < 590);
}

TEST_CASE("Nieuport 27: di serie ha la Vickers sola; la Lewis si aggiunge, pesa, e sta fuori dal disco") {
    const Scheda s = leggi();
    CHECK(s.arma_in_piu());
    CHECK(s.ha_aggiunta());
    CHECK_FALSE(s.due_sostegni());
    Velivolo v = Velivolo::costruisci(s, 3);
    REQUIRE(v.armi.size() == 1);
    CHECK(v.armi[0].colpi == 400);
    CHECK_FALSE(v.armi[0].fuori_disco);
    CHECK(v.armi[0].cambio == 0);
    Scheda q = s;
    q.aggiunta = true;
    Velivolo w = Velivolo::costruisci(q, 3);
    REQUIRE(w.armi.size() == 2);
    CHECK(w.armi[1].fuori_disco);
    CHECK(w.armi[1].colpi == 194);
    CHECK(w.armi[1].dentro == 97);
    CHECK(w.massa() - v.massa() == doctest::Approx(23).epsilon(0.02));
    CHECK(w.parti[static_cast<std::size_t>(w.armi[1].parte)].cg.z > s.superiore.z + 0.2);
    for (const auto& p : w.parti) CHECK(p.massa > 0);
    // chi non ha niente da aggiungere non cambia
    Scheda h = leggi("hanriot_hd1");
    CHECK_FALSE(h.ha_aggiunta());
    const double prima = Velivolo::costruisci(h, 3).massa();
    h.aggiunta = true;
    CHECK(Velivolo::costruisci(h, 3).massa() == doctest::Approx(prima));
}

TEST_CASE("Nieuport 27: con la Lewis sparano tutt'e due, e vuotato il tamburo la Vickers continua") {
    Scheda q = leggi();
    q.aggiunta = true;
    Scena z(5);
    z.tempo_che_fa(Meteo::sereno());
    z.metti(Velivolo::costruisci(q, 3), {0, 0, 1500}, 0, 44);
    Automatico p;
    p.quota = 1500, p.velocita = 44;
    auto& v = z.corpi[0];
    REQUIRE(v.armi.size() == 2);
    v.armi[1].dentro = 3, v.armi[1].colpi = 100;
    auto vola = [&](double s) { z.avanza(s, [&](Scena& x) { auto& w = x.corpi[0]; w.comandi = p.comanda(w), w.comandi.fuoco = true, w.comandi.da_se = true; }); };
    vola(1.0);
    CHECK(v.armi[0].colpi < 400);
    CHECK(v.armi[1].dentro == 0);
    CHECK(v.armi[1].mani > 0);
    CHECK(v.armi[1].colpi == 97);
    const int vickers = v.armi[0].colpi;
    vola(1.0);
    CHECK(v.armi[1].colpi == 97);
    CHECK(v.armi[0].colpi <= vickers);
}

TEST_CASE("Nieuport 27: il foglio di carico monta la Lewis solo a chi la può avere") {
    Allestimento a;
    a.aggiunta = true;
    CHECK(corretto(a, leggi(), 0).aggiunta);
    CHECK_FALSE(corretto(a, leggi("spad7"), 0).aggiunta);
    Velivolo v = Velivolo::costruisci(leggi(), 3);
    v.arma_razzi(99);
    CHECK(v.razzi == 4);
}

TEST_CASE("Nieuport 27: la pinna fissa si può perdere, e il timone resta") {
    const Scheda s = leggi();
    CHECK(s.coda.corda_deriva > 0.4);
    Velivolo v = Velivolo::costruisci(s, 3);
    CHECK(v.trova("deriva") >= 0);
    CHECK(v.trova("timone") >= 0);
    CHECK(v.trova("deriva") != v.trova("timone"));
}

TEST_CASE("Nieuport 27: in picchiata oltre il limite cede l'ala di sotto, come a Nicelli") {
    const Scheda sc = leggi();
    Scena s(3);
    s.metti(Velivolo::costruisci(sc, 3), {0, 0, 5500}, 0, 45);
    s.corpi[0].q = s.corpi[0].q * Quat::asse({0, 1, 0}, 1.35), s.corpi[0].vel = s.corpi[0].q.ruota({45, 0, 0});
    double vm = 0;
    for (int i = 0; i < 4500 && s.corpi.size() == 1 && s.corpi[0].pos.z > 300; ++i) {
        auto& v = s.corpi[0];
        const double muso = std::asin(v.q.ruota({1, 0, 0}).z);
        v.comandi.manetta = 1, v.comandi.rollio = 0, v.comandi.beccheggio = std::clamp((-1.35 - muso) * 2 + v.w.y * 0.8, -0.6, 0.6);
        s.avanza(0.01), vm = std::max(vm, s.corpi[0].velocita * 3.6);
    }
    CAPTURE(vm);
    REQUIRE(s.corpi.size() > 1);
    CHECK(vm > 0.9 * sc.limiti.picchiata_rottura_kmh);
    bool sotto = false;
    for (const auto& p : s.corpi[0].parti) sotto |= !p.attiva && p.nome.find("inferiore") != std::string::npos;
    CHECK(sotto);
}

TEST_CASE("La 79ª: la lupa a tutti, il bastone e «MIR» solo a Cerutti") {
    CHECK(std::string(file_di(22)) == "nieuport27");
    CHECK(std::string(casa_di(22)) == "S. Luca");
    CHECK(aereo_nostro(22));
    CHECK_FALSE(aereo_biposto(22));
    CHECK(segno_del_reparto(22, "79a") == "lupa");
    CHECK(segno_del_reparto(22, "81a") == "senza");
    Persona p;
    p.pittura = "mir";
    CHECK(pittura_di(p, 22).empty());                 // la livrea del tipo è già la sua macchina
    CHECK(pittura_di(p, 0) == "senza");
}

TEST_CASE("Nieuport 27: a coda giù sull'erba non tocca col timone") {
    Scena z(5);
    z.tempo_che_fa(Meteo::sereno());
    z.metti(Velivolo::costruisci(leggi(), 3), {}, 0, 0);
    auto& v = z.corpi[0];
    posa_a_terra(v, {0, 0, z.amb.suolo->in(0, 0).quota}, 0), v.spegni_e_raffredda();
    const int interi = v.pezzi_attivi();
    z.avanza(3, [](Scena& x) { x.corpi[0].comandi.beccheggio = 1, x.corpi[0].comandi.manetta = 0; });
    CHECK(v.pezzi_attivi() == interi);
    CHECK(v.parti[static_cast<std::size_t>(v.trova("timone"))].sano > 0.99);
}

TEST_CASE("Nieuport 27: il relitto con la Lewis si ritrova il giorno dopo, con la Lewis") {
    const int g = giorno_di(1918, 7, 9);
    auto ordine = [&](double ora) { return Ordine::scrivi(Compito::campo, 0, 0, 0, false, 4, g, ora); };
    Orme guerra;
    {
        Sortita s(ordine(9));
        const auto z = s.apri(&guerra);
        Scheda q = leggi();
        q.aggiunta = true;
        const int k = z->metti(Velivolo::costruisci(q, 3), {}, 0, 0);
        auto& v = z->corpi[static_cast<std::size_t>(k)];
        posa_a_terra(v, V3{s.ordine.meta.x, s.ordine.meta.y, 0} + V3{900, 200, 0}, 0.4), v.spegni_e_raffredda();
        z->granata(v.pos + V3{0.5, 0.5, -0.8}, 3);
        for (int i = 0; i < 40; ++i) z->avanza(0.1);
        guerra.tutti = raccogli(*z);
    }
    const auto z = Sortita(ordine(14)).apri(&guerra);
    int trovati = 0;
    for (const int k : z->antichi) {
        const auto& v = z->corpi[static_cast<std::size_t>(k)];
        if (v.scheda().nome != "Nieuport 27") continue;
        ++trovati;
        CHECK(v.armi.size() == 2);
    }
    CHECK(trovati >= 1);                              // in tanti pezzi quanti ne ha fatti la granata
    Radiografia a, b;
    a.nome = b.nome = "Nieuport 27", b.aggiunta = true;
    CHECK(a.sagoma() != b.sagoma());                  // e nel rapporto i due modelli non si confondono
}
