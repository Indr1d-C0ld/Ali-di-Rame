// Il Pomilio PE: le misure del disegno, le prestazioni delle fonti, il motore che pianta, i serbatoi sull'ala, e i reparti che l'hanno avuto.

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
Scheda leggi(const std::string& n = "pomilio_pe", int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); s.appendi(carico); return s; }
double sale(Velivolo& v, double quota) { double b = -9; for (double u = 26; u < 48; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) b = std::max(b, e.salita); return b; }
}  // namespace

TEST_CASE("Pomilio PE: quarantaquattro metri quadri, peso, velocità, salita e tangenza vicino alle fonti") {
    const Scheda s = leggi();
    Velivolo v = Velivolo::costruisci(s, 3);
    double ali = 0;
    for (const auto& t : v.strisce) ali += t.piano < 2 ? t.area : 0;
    CHECK(ali == doctest::Approx(44.0).epsilon(0.03));
    CHECK(v.massa() == doctest::Approx(1540).epsilon(0.015));
    double k = 40;
    while (k < 75 && v.equilibrio(k, 0, 1).salita > 0) k += 0.25;
    CHECK(k * 3.6 == doctest::Approx(194).epsilon(0.03));
    double t = 0;
    std::size_t q = 0;
    for (double h = 0; q < s.storia.salita.size() && h < 5000; h += 250) {
        t += 250 / sale(v, h + 125);
        if (h + 250 >= s.storia.salita[q][0]) { CAPTURE(h); CHECK(t == doctest::Approx(s.storia.salita[q][1]).epsilon(0.12)); ++q; }
    }
    CHECK(q == s.storia.salita.size());
    CHECK(sale(v, 4750) > 0.5);
    CHECK(sale(v, 5750) < 0.5);
}

TEST_CASE("Pomilio PE: più svelto del SAML, e anche dell'Albatros che lo insegue in quota") {
    CHECK(leggi().storia.vmax_kmh > leggi("saml_s2").storia.vmax_kmh + 20);
    CHECK(leggi().storia.vmax_kmh > leggi("brandenburg_c1").storia.vmax_kmh);
}

TEST_CASE("Pomilio PE: col gas aperto le valvole si bruciano, il motore perde colpi e non riparte; col gas tolto dura") {
    CHECK(leggi().motore.valvole_h > 0);
    CHECK(leggi("hanriot_hd1").motore.valvole_h == 0);
    int guai[2]{};
    for (int piano = 0; piano < 2; ++piano)
        for (std::uint64_t k = 0; k < 12; ++k) {
            Scena z(40 + k);
            Scheda s = leggi();
            s.motore.valvole_h = 30;                 // trecento volte più fragile, per non aspettare dieci ore
            z.metti(Velivolo::costruisci(s, 3), {0, 0, 2000}, 0, 44);
            Automatico p;
            p.quota = piano ? -1 : 4500, p.velocita = piano ? 40 : 37;
            z.avanza(120, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]); if (piano) x.corpi[0].comandi.manetta = 0.35; });
            for (double h : z.corpi[0].motore.salute) if (h < 0.92) { ++guai[piano]; break; }
        }
    CAPTURE(guai[0]); CAPTURE(guai[1]);
    CHECK(guai[0] >= 5);
    CHECK(guai[1] < guai[0]);
    // e un cilindro andato si sente nella salita
    Velivolo v = Velivolo::costruisci(leggi(), 3);
    const double sana = sale(v, 1000);
    v.motore.cilindri[2] = false, v.motore.salute[2] = 0;
    CHECK(sale(v, 1000) < sana - 0.8);
}

TEST_CASE("Pomilio PE: due serbatoi, uno dietro il motore e uno sull'ala, e la benzina di ognuno basta a volare") {
    Velivolo v = Velivolo::costruisci(leggi(), 3);
    REQUIRE(v.serbatoi.size() == 2);
    const V3 giu = v.parti[S(v.serbatoi[0].parte)].cg, su = v.parti[S(v.serbatoi[1].parte)].cg;
    CHECK(giu.z < 0.7);
    CHECK(su.z > 1.45);
    CHECK(v.serbatoi[0].capienza > 2 * v.serbatoi[1].capienza);
    Scena z(4);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1500}, 0, 45);
    z.corpi[0].serbatoi[0].kg = 0;
    Automatico p;
    p.quota = 1500, p.velocita = 45;
    z.avanza(60, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]), x.corpi[0].comandi.rubinetto = 1; });
    CHECK(z.corpi[0].motore.giri > 100);
    CHECK(z.corpi[0].pos.z > 1300);
}

TEST_CASE("Pomilio PE: il modello è intero, e chi ci sta seduto non buca la fusoliera") {
    const Velivolo v = Velivolo::costruisci(leggi(), 3);
    const Modello m = Modello::costruisci(v);
    CHECK(m.t.size() > 5000);
    int uomini = 0;
    for (const auto& p : v.parti) if (p.tipo == Tipo::corpo && p.membro == Membro::testa) ++uomini;
    CHECK(uomini >= 2);
}

TEST_CASE("Pomilio PE: dal 15 febbraio 1918 è alla 23ª Squadriglia, a Marcon, e lo si scorta") {
    CHECK(aereo_biposto(15));
    CHECK(aereo_nostro(15));
    CHECK(std::string(casa_di(15)) == "Marcon");
    CHECK(Ordine::scrivi(Compito::fotografie, 15, 0, 1, true, 5, giorno_di(1917, 12, 1), 10).giorno >= giorno_di(1918, 2, 15));
}

TEST_CASE("Pomilio PE: gli attacchi delle ali tengono in volo, e cedono a chi strappa in fondo a una picchiata") {
    for (const double k : {1.0, 1.35}) {
        Scena z(3);
        const Scheda s = leggi();
        z.metti(Velivolo::costruisci(s, 3), {0, 0, 2500}, 0, s.storia.vmax_kmh / 3.6 * k);
        for (int i = 0; i < 300 && z.corpi.size() == 1; ++i) z.corpi[0].comandi.beccheggio = std::min(1.0, i * 0.01), z.avanza(0.005);
        CHECK((z.corpi.size() > 1) == (k > 1.2));
    }
}

TEST_CASE("Pomilio PE: le bombe ci sono solo a chi le chiede, e cadono una per tirata") {
    CHECK(leggi().bombe.quante == 0);
    REQUIRE(leggi().carichi.size() >= 2);
    const Scheda s = leggi("pomilio_pe", 0);
    REQUIRE(s.bombe.quante > 0);
    Scena z(5);
    z.metti(Velivolo::costruisci(s, 3), {0, 0, 400}, 0, 42);
    Automatico p;
    p.quota = 400, p.velocita = 42;
    z.avanza(1, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]), q.corpi[0].comandi.bombe = true; });
    CHECK(z.corpi[0].bombe == s.bombe.quante - 1);
}
