// Il Sopwith Camel: gira a destra come nessuno e il muso cade, il manettino della benzina va regolato con la quota, le bombe solo se si chiedono, i segni dei reparti

#include <doctest.h>

#include <cmath>
#include <set>
#include <string>

#include "grafica/cabina.hpp"
#include "grafica/modello.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/teatro.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
struct Giro { double gradi = 0, quota = 0; };
Giro vira(const char* n, int lato) {   // dodici secondi a 63 gradi di inclinazione, con la stessa barra
    Scena s(3);
    const Scheda sc = leggi(n);
    s.metti(Velivolo::costruisci(sc, 3), {0, 0, 1500}, 0, 0.8 * sc.storia.vmax_kmh / 3.6);
    Giro g;
    double prima = 0;
    s.avanza(12, [&](Scena& z) {
        auto& v = z.corpi[0];
        const auto a = assetto_di(v.q);
        v.comandi.manetta = 1, v.comandi.rollio = std::clamp((lato * 1.1 - a.rollio) * 1.6, -1.0, 1.0), v.comandi.beccheggio = 0.40, v.comandi.imbardata = 0;
        g.gradi += std::remainder(a.prua - prima, 2 * PI) * 180 / PI, prima = a.prua;
    });
    g.quota = s.corpi[0].pos.z - 1500;
    return g;
}
}  // namespace

TEST_CASE("Camel: pesa come sulle carte, senza bombe finché non si chiedono") {
    const Scheda s = leggi("sopwith_camel");
    CHECK(s.bombe.quante == 0);
    CHECK(s.miscela.c_e);
    CHECK_FALSE(leggi("hanriot_hd1").miscela.c_e);
    CHECK(e_britannica(s.nazione)); CHECK(e_italiana(s.nazione));       // dalla nostra parte
    Scheda b = s;
    b.appendi(0);
    CHECK(b.bombe.quante == 4);
    const double senza = Velivolo::costruisci(s, 3).massa(), con = Velivolo::costruisci(b, 3).massa();
    CHECK(con - senza > 38); CHECK(con - senza < 56);
}

TEST_CASE("Camel: in virata perde quota a destra e non a sinistra, e gira più stretto degli altri") {
    const Giro d = vira("sopwith_camel", -1), s = vira("sopwith_camel", 1);
    CAPTURE(d.gradi); CAPTURE(s.gradi); CAPTURE(d.quota); CAPTURE(s.quota);
    CHECK(std::abs(d.gradi) > std::abs(s.gradi));
    CHECK(d.quota < s.quota - 40);
    CHECK(std::abs(d.gradi) > std::abs(vira("spad7", -1).gradi) + 40);
    CHECK(std::abs(d.gradi) > std::abs(vira("albatros_d3_oef153", -1).gradi));
}

TEST_CASE("Camel: troppo ricca soffoca, troppo povera si spegne, e da solo il pilota la tiene giusta") {
    Scena s(3);
    s.metti(Velivolo::costruisci(leggi("sopwith_camel"), 3), {0, 0, 300}, 0, 45);
    Automatico a;
    a.quota = 300, a.velocita = 42;
    auto vola = [&](double t) { s.avanza(t, [&](Scena& z) { z.corpi[0].comandi = a.comanda(z.corpi[0]); }); };
    auto& v = s.corpi[0];
    CHECK(v.miscela() > 0.97);          // chi nasce in volo l'ha già regolata
    vola(5);
    CHECK(v.miscela() > 0.97);
    v.manettino = 1;
    CHECK(v.miscela() < 0.60);
    vola(6);
    CHECK(v.miscela() > 0.97);          // ha sentito il motore, e l'ha tirata indietro
    v.manettino_a_mano = true, v.manettino = 0.25;
    vola(2);
    CHECK(v.manettino == doctest::Approx(0.25)); CHECK(v.miscela() < 0.35);
    v.manettino_a_mano = false;
    vola(8);
    CHECK(v.miscela() > 0.97);
    const double basso = v.manettino_giusto();
    Scena q(3);
    q.metti(Velivolo::costruisci(leggi("sopwith_camel"), 3), {0, 0, 5000}, 0, 45);
    q.avanza(1);
    CHECK(q.corpi[0].manettino_giusto() < basso - 0.15);
    CHECK(q.corpi[0].miscela() > 0.97);
}

TEST_CASE("Camel: si vola con gli ordini inglesi, dal 28 novembre 1917, da Grossa") {
    CHECK(arrivo_di(10) == giorno_di(1917, 11, 28));
    CHECK(aereo_nostro(10)); CHECK(aereo_britannico(10)); CHECK_FALSE(aereo_biposto(10));
    const Ordine o = Ordine::scrivi(Compito::caccia, 10, 0, 1, true, 2, giorno_di(1918, 3, 1), 10);
    CHECK(o.casa == "Grossa"); CHECK(o.reparto == "28 Squadron"); CHECK(o.carico == SENZA_BOMBE);
    CHECK(sceglie_le_bombe(Compito::colonna, 10)); CHECK(sceglie_le_bombe(Compito::campo, 10)); CHECK_FALSE(sceglie_le_bombe(Compito::caccia, 10));
    CHECK(Ordine::scrivi(Compito::caccia, 10, 0, 1, true, 2, giorno_di(1917, 11, 12), 10).giorno >= arrivo_di(10));
}

TEST_CASE("Camel: i segni sono del reparto o della macchina, e quelli di Barker stanno solo sul suo Camel") {
    const auto& sc = Schieramento::piave();
    for (const auto& p : sc.assi) if (p.nome == "William Barker") { CHECK(pittura_di(p, 10) == "barker"); CHECK(pittura_di(p, 0) == "senza"); }
    bool c_e = false;
    for (const auto& t : sc.tipi) c_e |= t.modello == "sopwith_camel";
    CHECK(c_e);                         // sul fronte vivo i Camel sono Camel
}

TEST_CASE("Camel: nel piano centrale c'è il foro per guardare in su, e attorno le sponde di legno") {
    const Modello m = Modello::costruisci(Velivolo::costruisci(leggi("sopwith_camel"), 3));
    int sponde = 0, tubo = 0;
    const Velivolo v = Velivolo::costruisci(leggi("sopwith_camel"), 3);
    for (const auto& t : m.t) sponde += t.parte == v.id.centro && t.mat == Mat::legno, tubo += t.chi == TUBO_DI_MIRA;
    CHECK(sponde > 20); CHECK(tubo > 50);
}
