// Il Nieuport 11: un'ala e un quarto, la Lewis sopra la testa, otto razzi sui montanti. E i tre palloni di Ancillotto.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "nucleo/clima.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n = "nieuport11") { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
double sale(const Scheda& s, double quota) {
    Velivolo v = Velivolo::costruisci(s, 3);
    double r = -9;
    for (double u = 24; u < 42; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) r = std::max(r, e.salita);
    return r;
}
}  // namespace

TEST_CASE("Nieuport 11: vola coi numeri del 1916, e nel 1917 è indietro a tutti") {
    const Scheda s = leggi();
    CHECK(s.storia.vmax_kmh == doctest::Approx(155));
    CHECK(sale(s, 200) > 3.6);
    CHECK(sale(s, 3000) > 1.0);
    CHECK(sale(s, 3000) < sale(leggi("hanriot_hd1"), 3000));
    CHECK(sale(s, 4500) > 0);
    CHECK(sale(s, 6000) < 0.3);
    CHECK(s.inferiore.corda < 0.65 * s.superiore.corda);
}

TEST_CASE("Nieuport 11: vuotato il tamburo lo si cambia a mani, e in virata stretta no") {
    Scena z(5);
    z.tempo_che_fa(Meteo::sereno());
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1500}, 0, 38);
    Automatico p;
    p.quota = 1500, p.velocita = 38;
    auto& v = z.corpi[0];
    REQUIRE(v.armi.size() == 1);
    CHECK(v.armi[0].colpi == 194);
    CHECK(v.armi[0].dentro == 97);
    auto vola = [&](double s, double inclina) {
        z.avanza(s, [&](Scena& x) {
            auto& w = x.corpi[0];
            w.comandi = p.comanda(w), w.comandi.fuoco = true, w.comandi.da_se = true;
            if (inclina > 0) w.carico = inclina;
        });
    };
    v.armi[0].dentro = 3, v.armi[0].colpi = 100;
    vola(0.8, 0);
    CHECK(v.armi[0].dentro == 0);
    CHECK(v.armi[0].mani > 0);
    CHECK(v.armi[0].colpi == 97);
    const double prima = v.armi[0].mani;
    vola(2, 0);
    CHECK(v.armi[0].mani < prima);
    CHECK(v.armi[0].ribaltata() > 0.3);
    CHECK(v.armi[0].colpi == 97);                     // col grilletto premuto non parte niente
    vola(14, 0);
    CHECK(v.armi[0].mani <= 0);
    CHECK(v.armi[0].colpi < 97);
    CHECK(z.cronaca.contiene("tamburo nuovo"));
}

TEST_CASE("Nieuport 11: otto razzi, niente deriva, una mitragliatrice sola fuori dal disco") {
    Velivolo v = Velivolo::costruisci(leggi(), 3);
    v.arma_razzi(99);
    CHECK(v.razzi == 8);
    CHECK(v.razzi_su() == 8);
    CHECK(v.armi[0].fuori_disco);
    CHECK(leggi().coda.corda_deriva < 0.12);          // solo il palo su cui gira il timone
    CHECK(std::string(casa_di(14)) == "Marcon");
    CHECK(aereo_nostro(14));
    CHECK_FALSE(aereo_biposto(14));
    CHECK(segno_del_reparto(14, "77a").empty());
}

TEST_CASE("Nieuport 11: tirato fuori limite in picchiata, a cedere per prima è l'ala piccola") {
    const Scheda sc = leggi();
    Scena s(3);
    s.metti(Velivolo::costruisci(sc, 3), {0, 0, 5000}, 0, 45);
    s.corpi[0].q = s.corpi[0].q * Quat::asse({0, 1, 0}, 1.35), s.corpi[0].vel = s.corpi[0].q.ruota({45, 0, 0});
    double vm = 0;
    for (int i = 0; i < 4000 && s.corpi.size() == 1 && s.corpi[0].pos.z > 300; ++i) {
        auto& v = s.corpi[0];
        const double muso = std::asin(v.q.ruota({1, 0, 0}).z);
        v.comandi.manetta = 1, v.comandi.rollio = 0, v.comandi.beccheggio = std::clamp((-1.35 - muso) * 2 + v.w.y * 0.8, -0.6, 0.6);
        s.avanza(0.01), vm = std::max(vm, s.corpi[0].velocita * 3.6);
    }
    CAPTURE(vm);
    REQUIRE(s.corpi.size() > 1);
    CHECK(vm > 0.9 * sc.limiti.picchiata_rottura_kmh);
    bool sotto = false;
    for (std::size_t i = 0; i < s.corpi[0].parti.size(); ++i) sotto |= !s.corpi[0].parti[i].attiva && s.corpi[0].parti[i].nome.find("inf") != std::string::npos;
    CHECK(sotto);
}

TEST_CASE("Ancillotto: i tre palloni ci sono, di là dalle linee, coi razzi appesi e i cannoni attorno") {
    int k = 0;
    for (const char* id : {"ancillotto_fossalta", "ancillotto_san_polo", "ancillotto_rustigne"}) {
        const Duello* d = Duelli::tutti().trova(id);
        REQUIRE(d);
        CAPTURE(id);
        CHECK(d->chi[0].aereo == 14);
        CHECK(d->chi[0].asso >= 0);
        CHECK(d->compito(0).find("pallone") != std::string::npos);
        for (const auto& b : d->palloni) CHECK_FALSE(Teatro::piave().nostra(b.dove.x, b.dove.y));
        Sortita s(d->ordine(0, 3));
        auto z = s.apri();
        REQUIRE(z->palloni.size() == d->palloni.size());
        CHECK_FALSE(z->palloni[0].nostro);
        CHECK(z->corpi.size() == 1);
        CHECK(z->corpi[0].razzi_su() == 8);
        CHECK(z->batterie.size() >= 2 * d->palloni.size());
        z->palloni[0].fuoco = 0.2, z->palloni[0].da_razzo = true;
        for (int i = 0; i < 60; ++i) z->avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = s.da_solo(x), s.comanda(x); }), s.passo(*z, 1 / 60.0);
        CHECK(s.partita(*z).esito == 1);
        CHECK_FALSE(s.finita(*z));                  // la torcia si guarda cadere
        Obiettivi o;
        (void)o;
        ++k;
    }
    CHECK(k == 3);
}

TEST_CASE("Ancillotto: se lo tirano giù resta un minuto, poi non è vinto né perso") {
    Sortita s(Duelli::tutti().trova("ancillotto_san_polo")->ordine(0, 3));
    auto z = s.apri();
    Automatico p;
    p.quota = 1500, p.velocita = 40;
    z->palloni[0].cavo = z->palloni[0].voluto = 5, z->palloni[0].pos.z = z->palloni[0].ancora.z + 9;
    auto vola = [&](int quanto) { for (int i = 0; i < 60 * quanto; ++i) z->palloni[0].allarme = 12, z->avanza(1 / 60.0, [&](Scena& x) { p.prua = x.t * 0.12, x.corpi[0].comandi = p.comanda(x.corpi[0]), s.comanda(x); }), s.passo(*z, 1 / 60.0); };
    vola(40);
    CHECK(s.partita(*z).esito == 0);
    vola(30);
    CHECK(s.partita(*z).esito == 3);
}
