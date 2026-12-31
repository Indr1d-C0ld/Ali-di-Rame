// L'altra riva del golfo: il Brandenburg W.18 di Trieste, il Lohner di Parenzo e la caccia ai sommergibili (dossier 64 e 65).

#include <doctest.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

#include "nucleo/avieri.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/sommergibile.hpp"
#include "nucleo/rilievo.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
constexpr int W18 = 28, LOHNER = 29;
Scheda leggi(int a) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(a) + ".toml"); }
struct Via { Esito e; double t = 0, basso = 1e9, piegato = 0; };
Via caccia(std::uint64_t seme) {
    Sortita s(Ordine::scrivi(Compito::sommergibile, LOHNER, 0, 0, false, seme));
    auto z = s.apri();
    Via v;
    while (z->t < 3400 && !s.finita(*z)) {
        z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
        s.passo(*z, 1 / 60.0), s.dice.clear();
        if (!s.a_casa) v.basso = std::min(v.basso, z->corpi[0].pos.z), v.piegato = std::max(v.piegato, std::abs(assetto_di(z->corpi[0].q).rollio));
    }
    v.e = s.esito(*z), v.t = z->t;
    return v;
}
}  // namespace

TEST_CASE("golfo: il W.18 è un caccia a scafo con due armi, il Lohner porta due uomini fianco a fianco") {
    const Scheda w = leggi(W18), l = leggi(LOHNER);
    CHECK(w.idro());
    CHECK(l.idro());
    CHECK_FALSE(w.biposto());
    CHECK(l.biposto());
    CHECK_FALSE(w.affiancati());
    CHECK(l.affiancati());
    CHECK(w.fusoliera.y_pilota == 0);
    CHECK(l.fusoliera.y_pilota > 0);
    CHECK(l.fusoliera.y_osservatore < 0);
    const Velivolo a = Velivolo::costruisci(w), b = Velivolo::costruisci(l);
    CHECK(std::count_if(a.armi.begin(), a.armi.end(), [](const auto& q) { return !q.mobile && q.colpi > 0; }) == 2);
    CHECK(std::count_if(b.armi.begin(), b.armi.end(), [](const auto& q) { return q.mobile && q.colpi > 0; }) == 1);
    for (const auto& v : {a, b}) {
        CHECK(v.id.ruota[0] < 0);
        CHECK(v.massa() > 0);
    }
}

TEST_CASE("golfo: i marinai della k.u.k. Kriegsmarine mettono in moto, e l'aereo si stacca dall'acqua") {
    CHECK_FALSE(italiana(Divisa::marinaio_au));                  // con la divisa dell'altro scapperebbero dal loro stesso aereo
    CHECK(marinaio(Divisa::marinaio_au));
    for (int a : {W18, LOHNER}) {
        CAPTURE(a);
        Sortita s(Ordine::scrivi(a == LOHNER ? Compito::sommergibile : Compito::caccia, a, 0, 0, true, 2));
        auto z = s.apri();
        REQUIRE(s.avieri.in_acqua);
        for (int k : s.avieri.chi) {
            REQUIRE(k >= 0);
            CHECK(z->uomini[static_cast<std::size_t>(k)].divisa == Divisa::marinaio_au);
            CHECK(z->uomini[static_cast<std::size_t>(k)].allarme <= 0);
        }
        double mossa = -1, staccato = -1;
        while (z->t < 260 && z->corpi[0].pos.z < 60) {
            z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
            s.passo(*z, 1 / 60.0), s.dice.clear();
            const auto& v = z->corpi[0];
            if (mossa < 0 && norma(v.vel) > 4) mossa = z->t;
            if (staccato < 0 && v.pos.z > 4) staccato = z->t;
        }
        CHECK(mossa > 5);
        CHECK(mossa < 80);
        CHECK(staccato - mossa > 12);
        CHECK(staccato - mossa < (a == LOHNER ? 60 : 32));
        CHECK(z->corpi[0].pos.z >= 60);
        CHECK_FALSE(z->corpi[0].rottame);
    }
}

TEST_CASE("golfo: da Trieste caccia e scorta, da Parenzo i sommergibili, e nessuno prima che ci fosse") {
    CHECK(std::string(casa_di(W18)) == "Trieste");
    CHECK(std::string(casa_di(LOHNER)) == "Parenzo");
    CHECK(adatto(Compito::caccia, W18));
    CHECK(adatto(Compito::scorta, W18));
    CHECK_FALSE(adatto(Compito::bombardamento, W18));
    CHECK(adatto(Compito::sommergibile, LOHNER));
    CHECK_FALSE(adatto(Compito::caccia, LOHNER));
    const auto& te = Teatro::piave();
    for (std::uint64_t s = 1; s <= 8; ++s) {
        CAPTURE(s);
        const Ordine o = Ordine::scrivi(Compito::sommergibile, LOHNER, 0, 0, true, s);
        CHECK(te.terreno(o.meta.x, o.meta.y) == Terreno::acqua);
        CHECK(te.terreno(o.meta_b.x, o.meta_b.y) == Terreno::acqua);
        CHECK(o.carico >= 0);
        CHECK(carichi_di(LOHNER)[static_cast<std::size_t>(o.carico)].nome.find("sommergibili") != std::string::npos);
    }
}

TEST_CASE("golfo: dietro Trieste c'è il Carso, in Istria i colli, e il mare resta piatto") {
    const Teatro& te = Teatro::piave();
    const Rilievo& r = Rilievo::piave();
    for (const auto& [la, lo, da, a] : {std::array{45.688, 13.788, 280.0, 340.0}, {45.6402, 13.8963, 560.0, 680.0}, {45.795, 13.650, 100.0, 260.0}, {45.337, 13.828, 180.0, 280.0}, {45.277, 13.739, 210.0, 280.0}}) {      // Opicina, Cocusso, Hermada, Montona, Visignano: dal mare
        const V3 p = te.da_geo(la, lo);
        CAPTURE(la);
        CHECK(r.attorno(p.x, p.y, 200) > da);
        CHECK(r.quota(p.x, p.y) < a);
    }
    for (const auto& [la, lo] : {std::pair{45.905, 13.310}, {45.779, 13.001}}) { const V3 p = te.da_geo(la, lo); CHECK(quota_vera(p.x, p.y) == 0); }      // Palmanova e Latisana: pianura
    Casuale k(9);
    int bagnati = 0;
    for (int i = 0; i < 40000; ++i) {
        const V3 p = te.da_geo(k.uniforme(45.07, 45.80), k.uniforme(13.0, 13.86));
        if (te.terreno(p.x, p.y) != Terreno::acqua) continue;
        ++bagnati;
        CHECK(quota_vera(p.x, p.y) < 0.5);
    }
    CHECK(bagnati > 10000);
    for (const auto& c : te.campi) if (c.acqua) CHECK(r.attorno(c.x, c.y, 450) == 0);
}

TEST_CASE("golfo: la contraerea sta a riva, mai in mezzo al mare") {
    for (int a : {27, W18})
        for (std::uint64_t s = 1; s <= 6; ++s) {
            CAPTURE(a);
            CAPTURE(s);
            Sortita q(Ordine::scrivi(Compito::caccia, a, 0, 0, false, s));
            const auto z = q.apri();
            CHECK_FALSE(z->batterie.empty());
            for (const auto& b : z->batterie) CHECK(Teatro::piave().terreno(b.pos.x, b.pos.y) != Terreno::acqua);
        }
}

TEST_CASE("sommergibile: chi lo vede arrivare gli lascia un minuto e mezzo, poi resta un'ombra") {
    auto s = Sommergibile::in_agguato({0, 0, 0}, 0, true, "F 14", 3);
    for (int i = 0; i < 6000; ++i) s.passo(0.1, 9000, 400, 1);
    CHECK(s.fa == Sommergibile::Fa::emerso);                      // nessuno in vista: resta a galla
    CHECK(s.si_vede({3000, 0, 400}, 1) > 0.9);
    double t = 0;
    while (s.in_vista() && t < 400) s.passo(0.1, 900, 400, 1), t += 0.1;
    CHECK(t > 25);
    CHECK(t < 110);
    for (int i = 0; i < 900; ++i) s.passo(0.1, 900, 400, 1);
    CHECK(s.fa == Sommergibile::Fa::sotto);
    CHECK(s.giu > 11);
    CHECK(s.giu < 18);
    CHECK(s.ombra() > 0.05);
    CHECK(s.ombra() < 0.40);
    CHECK(s.si_vede(s.pos + V3{100, 0, 400}, 1) > s.si_vede(s.pos + V3{1500, 0, 100}, 1));      // di striscio l'acqua fa da specchio
}

TEST_CASE("sommergibile: una bomba vale per quanto scoppia vicino") {
    auto nuovo = [] { auto s = Sommergibile::in_agguato({0, 0, 0}, 0, true, "F 14", 3); s.fa = Sommergibile::Fa::sotto, s.giu = 12; return s; };
    auto lontana = nuovo(), media = nuovo(), addosso = nuovo();
    lontana.scoppio({0, 40, 0}, 30, 8, 7);
    media.scoppio({0, 9, 0}, 30, 8, 7);
    addosso.scoppio({5, 1, 0}, 30, 11, 7);
    CHECK(lontana.falla == 0);
    CHECK(media.falla > 0);
    CHECK(media.falla < 0.30);
    CHECK(media.perde > 0);
    CHECK(addosso.falla >= 0.30);
    CHECK(addosso.chi == 7);
    for (int i = 0; i < 20000 && !addosso.finito(); ++i) addosso.passo(0.1, 500, 300, 1);
    CHECK(addosso.finito());
    for (int i = 0; i < 6000; ++i) media.passo(0.1, 500, 300, 1);
    CHECK_FALSE(media.finito());
    CHECK_FALSE(media.scia.empty());                             // la nafta lo segue
}

TEST_CASE("golfo: la caccia al sommergibile si gioca fino in fondo, e il Lohner non si sdraia sull'ala") {
    int riuscite = 0;
    for (std::uint64_t s : {1, 2, 5, 7}) {
        CAPTURE(s);
        const Via v = caccia(s);
        riuscite += v.e.compiuto;
        CHECK(v.basso > 120);
        CHECK(v.piegato < 0.75);
    }
    CHECK(riuscite >= 2);
}

TEST_CASE("Marina austro-ungarica: Banfield a Trieste, i gradi del mare, e le campagne di prima restano com'erano") {
    const auto& sc = Schieramento::piave();
    const int t = sc.reparto("SFT"), p = sc.reparto("SFP"), it = sc.reparto("260a");
    REQUIRE(t >= 0);
    REQUIRE(p >= 0);
    CHECK(gradi_di(Bandiera::austriaca, true).size() == gradi_di(Bandiera::austriaca).size());
    Fronte f(77);
    f.porta(giorno_di(1918, 5, 1));
    REQUIRE(f.capo(t));
    CHECK(f.capo(t)->nome == "Gottfried von Banfield");
    CHECK(f.capo(t)->titolo() == "Linienschiffsleutnant");
    int voli = 0;
    for (int r : {t, p}) {
        int suoi = 0;
        for (const auto* q : f.organico(r)) suoi += q->conto.voli;
        CHECK(suoi > 30);
        voli += suoi;
    }
    CHECK(voli > 90);
    const auto via = std::filesystem::temp_directory_path() / "ali_golfo_diario.txt";
    std::ofstream(via) << "ALI DI RAME FRONTE 1\nSEME 77\nMARINA\n";      // una campagna della 2.14: solo gli italiani
    Fronte v = Fronte::leggi(via.string());
    v.porta(giorno_di(1918, 5, 1));
    CHECK_FALSE(v.organico(it).empty());
    CHECK(v.organico(t).empty());
    CHECK_FALSE(v.conta(sc.reparti[static_cast<std::size_t>(t)], v.giorno()));
    std::filesystem::remove(via);
}

TEST_CASE("Marina austro-ungarica: una carriera a Parenzo vola col Lohner e cerca sommergibili") {
    const auto& sc = Schieramento::piave();
    Carriera::Anagrafe a;
    a.nome = "Prova", a.parte = Bandiera::austriaca, a.reparto = sc.reparto("SFP"), a.giorno = giorno_di(1918, 5, 1), a.ufficiale = true, a.seme = 5;
    auto c = Carriera::crea("", a);
    REQUIRE(c);
    CHECK(c->aereo() == LOHNER);
    CHECK(c->voi().titolo() == "Seekadett");
    CHECK(c->campo_oggi() == "Parenzo");
    int fogli = 0;
    for (int i = 0; i < 25; ++i) {
        for (const auto& [o, perche] : c->ordini()) {
            ++fogli;
            CHECK(o.casa == "Parenzo");
            CHECK(o.aereo == LOHNER);
            CHECK(o.compito == Compito::sommergibile);
        }
        c->domani();
    }
    CHECK(fogli > 8);
    CHECK(sc.reparti[static_cast<std::size_t>(c->voi().reparto)].marina);
}
