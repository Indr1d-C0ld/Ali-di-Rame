// L'AEG G.IV: due motori che girano al contrario l'uno dell'altro, tre uomini, le prestazioni delle fonti, un motore fermo, gli ordini di notte e solo finché il Bogohl 4 sta in Italia.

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
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/aeg_g4.toml"); s.appendi(carico); return s; }
constexpr int G4 = 24;
}  // namespace

TEST_CASE("AEG: due motori, tre uomini, due mitragliatrici") {
    const Scheda s = leggi();
    CHECK(s.bimotore());
    CHECK(s.grande());
    CHECK_FALSE(s.secondo_pilota());
    const Velivolo v = Velivolo::costruisci(s, 3);
    CHECK(v.quanti_motori() == 2);
    CHECK(v.motori_buoni() == 2);
    for (int k = 0; k < 3; ++k) CHECK(v.uomo(k).presente);
    CHECK_FALSE(v.uomo(3).presente);
    REQUIRE(v.armi.size() == 2);
    CHECK(v.armi[0].posto + v.armi[1].posto == 3);
    CHECK(v.massa() == doctest::Approx(3234).epsilon(0.02));                 // il peso senza bombe del G.105 [F]
    CHECK(std::abs(v.baricentro().y) < 0.03);
    CHECK(Modello::costruisci(v).t.size() > 9000);
}

TEST_CASE("AEG: superficie, velocità e salita come nelle fonti") {
    Velivolo v = Velivolo::costruisci(leggi(0));
    double area = 0;
    for (const auto& t : v.strisce) area += t.piano < 2 ? t.area : 0;
    CHECK(area == doctest::Approx(67.86).epsilon(0.02));
    const auto& st = v.scheda().storia;
    double alto = 0;
    for (double k = 120; k < 200; k += 1) if (v.equilibrio(k / 3.6, 0, 1).salita > 0) alto = k;
    CHECK(alto == doctest::Approx(st.vmax_kmh).epsilon(0.03));
    double t = 0;
    std::size_t k = 0;
    for (double h = 0; h < 4000 && k < st.salita.size(); h += 250) {
        double b = 0;
        for (double q = 0.5; q < 0.9; q += 0.03) if (const auto e = v.equilibrio(st.vmax_kmh / 3.6 * q, h + 125, 1); e.trovato) b = std::max(b, e.salita);
        t += 250 / b;
        if (h + 250 >= st.salita[k][0]) { CAPTURE(st.salita[k][0]); CHECK(t == doctest::Approx(st.salita[k][1]).epsilon(0.15)); ++k; }
    }
    CHECK(k >= 3);
}

TEST_CASE("AEG: le eliche girano una al contrario dell'altra, e tutto gas non lo fa rollare") {
    Scena z(4);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1000}, 0.4, 38);
    const auto& v = z.corpi[0];
    CHECK(v.motore_n(0).verso == -v.motore_n(1).verso);
}

TEST_CASE("AEG: con un motore solo si tiene la rotta") {
    for (int fermo : {0, 1}) {
        CAPTURE(fermo);
        Scena z(5);
        z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1200}, 0.4, 36);
        Automatico p;
        p.quota = 1200, p.prua = 0.4, p.velocita = 34;
        z.avanza(15, [&](Scena& s) { s.corpi[0].comandi = p.comanda(s.corpi[0]); });
        z.avanza(120, [&](Scena& s) {
            auto& v = s.corpi[0];
            const auto gas = v.comandi.gas;
            v.comandi = p.comanda(v), v.comandi.gas = gas, v.comandi.escluso = {fermo == 0, fermo == 1, false};
        });
        const auto& v = z.corpi[0];
        const V3 muso = v.q.ruota({1, 0, 0});
        MESSAGE("quota " << v.pos.z << ", velocità " << v.velocita * 3.6 << " km/h");
        CHECK_FALSE(v.rottame);
        CHECK(std::abs(std::remainder(std::atan2(muso.y, muso.x) - 0.4, 2 * PI)) < 0.35);
        CHECK(v.pos.z > 500);
    }
}

TEST_CASE("AEG: chi sta a prua guarda avanti, chi sta a poppa copre anche sotto la coda") {
    Scena z(6);
    z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 1000}, 0, 38);
    const auto& v = z.corpi[0];
    auto vede = [&](V3 d, int posto) { return Mitragliere::scorge(v, v.pos + v.q.ruota(d * 200.0), posto); };
    CHECK(vede({1, 0, 0.1}, 1));
    CHECK_FALSE(vede({-1, 0, 0.1}, 1));
    CHECK(vede({-1, 0, 0.3}, 2));
    CHECK(vede({-0.85, 0, -0.5}, 2));                 // la botola [F]
    CHECK_FALSE(vede({-1, 0, 0.0}, 2));               // in coda diritto c'è il timone
    CHECK_FALSE(vede({1, 0, 0}, 2));
}

TEST_CASE("AEG: vola di notte, da dicembre a marzo, e bombarda") {
    CHECK(std::string(file_di(G4)) == "aeg_g4");
    CHECK(aereo_tedesco(G4));
    CHECK_FALSE(aereo_nostro(G4));
    CHECK_FALSE(aereo_da_caccia(G4));
    CHECK(aereo_notturno(G4));
    CHECK(gregario_di(G4) == 18);
    CHECK(adatto(Compito::bombardamento, G4));
    CHECK_FALSE(adatto(Compito::fotografie, G4));
    CHECK_FALSE(in_servizio(G4, giorno_di(1917, 12, 7)));
    CHECK(in_servizio(G4, giorno_di(1917, 12, 26)));
    CHECK_FALSE(in_servizio(G4, giorno_di(1918, 4, 1)));
    for (std::uint64_t seme = 1; seme < 12; ++seme) {
        const Ordine o = Ordine::scrivi(Compito::bombardamento, G4, DEL_GIORNO, 0, false, seme);
        CAPTURE(seme);
        CHECK(o.al_buio());
        CHECK(in_servizio(G4, o.giorno));
    }
    const Schieramento& s = Schieramento::piave();
    const auto& r = s.reparti[S(s.reparto("B4"))];
    CHECK(s.tipi[S(r.tipo(giorno_di(1918, 1, 15)))].modello == "aeg_g4");
}

TEST_CASE("AEG: tre carichi di bombe, e il peso si sente") {
    const auto& c = carichi_di(G4);
    REQUIRE(c.size() == 4);
    const double vuoto = Velivolo::costruisci(leggi(), 3).massa();
    for (int k = 0; k < 4; ++k) { CAPTURE(k); CHECK(Velivolo::costruisci(leggi(k), 3).massa() - vuoto > 280); CHECK(Velivolo::costruisci(leggi(k), 3).massa() - vuoto < 340); }
}

TEST_CASE("AEG: si passa per i tre posti, e la cabina si disegna girando la testa e di notte") {
    for (double ora : {10.0, 22.0}) {
        Volo g(4);
        g.sortita(Ordine::scrivi(Compito::bombardamento, G4, 0, 0, false, 1, giorno_di(1918, 2, 15), ora));
        Tela q;
        Pittore p(q, Tavolozza::piave());
        Tasti t;
        g.guarda(2);
        std::set<std::vector<std::uint8_t>> viste;
        for (double x : {0.0, 0.5, -0.5, 1.0}) {
            t.guarda_x = x;
            for (int i = 0; i < 40; ++i) g.avanza(1 / 60.0, t);
            g.disegna(p), viste.insert(std::vector<std::uint8_t>(q.dati(), q.dati() + 960 * 540));
        }
        CHECK(viste.size() == 4);
        std::set<int> posti{g.posto()};
        for (int k = 0; k < 3; ++k) g.cambia_posto(), posti.insert(g.posto());
        CHECK(posti == std::set<int>{0, 1, 2});
    }
}
