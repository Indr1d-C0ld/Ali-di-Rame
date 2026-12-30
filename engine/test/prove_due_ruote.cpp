// Portaordini, ciclisti e motomitragliatrici: docs/ricerca/60_moto_e_ciclisti.md
#include <algorithm>
#include <bit>
#include <cmath>

#include "doctest.h"
#include "grafica/figura.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/scenario.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/teatro.hpp"

using namespace kots;

namespace {
V3 geo(double lat, double lon) { V3 p = Teatro::piave().da_geo(lat, lon); return p.z = 0, p; }
struct Strada_ {                       // un rettifilo lontano dal fronte, e chi ci corre sopra
    Scena z{11};
    Strada_(Sella sella, int quanti, double vel, double fatti = 200) {
        const auto& te = Teatro::piave();
        z.ambienta(te), z.tempo_che_fa(Meteo::sereno());
        for (const auto& s : te.strade)
            for (std::size_t i = 0; i + 1 < s.n.size(); ++i) {
                const V3 a{s.n[i].x, s.n[i].y, 0}, b{s.n[i + 1].x, s.n[i + 1].y, 0};
                if (norma(b - a) < 900 || std::abs(te.dal_fronte(a.x, a.y)) < 4000) continue;
                Convoglio c;
                c.via = {a, b}, c.nostra = c.fanti = true, c.sella = sella, c.vel = vel, c.carri = quanti, c.parte = z.ora() - fatti / vel / 3600;
                z.guerra({}, {c}), z.avanza(0.05);
                return;
            }
    }
    Retrovia& r() { return z.retrovie.back(); }
    void gira(double s) { for (double t = 0; t < s; t += 1 / 30.0) z.avanza(1 / 30.0); }
};
}  // namespace

TEST_CASE("due ruote: una colonna di ciclisti va tre volte più svelta dei fanti, in due file che non si toccano") {
    Strada_ s(Sella::bici, 3, 3.9);
    REQUIRE(s.r().cose.size() == 3);
    CHECK(s.r().nome().find("ciclisti") != std::string::npos);
    const V3 prima = s.r().cose[0].pos;
    s.gira(10);
    CHECK(norma(s.r().cose[0].pos - prima) == doctest::Approx(39).epsilon(0.04));
    std::vector<V3> posti;
    for (const auto& c : s.r().cose) for (int i = 0; i < c.quanti(); ++i) { CHECK(c.in_sella(i)); posti.push_back(c.mondo(c.fante(i))); }
    CHECK(posti.size() == 48);
    for (std::size_t i = 0; i < posti.size(); ++i) for (std::size_t j = 0; j < i; ++j) CHECK(norma(posti[i] - posti[j]) > 0.75);
}

TEST_CASE("due ruote: sotto una bomba si salta nei fossi, le biciclette restano in strada, e poi si riparte") {
    Strada_ s(Sella::bici, 3, 3.9);
    const Cosa& c = s.r().cose[0];
    s.z.granata(c.pos + c.fianco() * 30 + c.asse() * 26, 4.2);
    s.gira(4);
    CHECK(c.paura > 0);
    CHECK(c.scarto > 0.9);
    if (!c.caduti)
        for (int i = 0; i < c.quanti(); ++i) {
            CHECK(std::abs(c.fante(i).y) > 1.8);         // l'uomo è nel fosso
            CHECK(std::abs(c.in_strada(i).y) < 0.8);     // la macchina no
            CHECK(c.steso(i));
        }
    const V3 li = c.pos;
    s.gira(60);
    if (!c.inchiodato()) { CHECK(norma(c.pos - li) > 20); CHECK(c.in_sella(0)); }
}

TEST_CASE("due ruote: chi è colpito cade e lascia la sua bicicletta; la compagnia si ferma con lui") {
    Strada_ s(Sella::bici, 3, 3.9);
    Cosa& c = s.r().cose[0];
    c.cade(5);
    CHECK(c.a_piedi() == 15);
    CHECK_FALSE(c.in_sella(5));
    CHECK(c.inchiodato());
    const V3 li = c.pos;
    s.gira(20);
    CHECK(norma(c.pos - li) < 0.5);
    CHECK(c.scarto > 0.9);
}

TEST_CASE("due ruote: un portaordini su due non si ferma sotto il fuoco") {
    for (const bool dritto : {false, true}) {
        CAPTURE(dritto);
        Strada_ s(Sella::moto, 1, 9.5);
        Cosa& c = s.r().cose[0];
        CHECK(c.quanti() == 1);
        c.seme = (c.seme & ~32u) | (dritto ? 32u : 0u), c.paura = 6;
        CHECK(c.tira_dritto() == dritto);
        const V3 da = c.pos;
        s.gira(4);
        if (dritto) CHECK(norma(c.pos - da) > 34);
        else CHECK(norma(c.pos - da) < 3);
        c.paura = 40, s.gira(20);
        CHECK(std::hypot(s.r().p.x - c.pos.x, s.r().p.y - c.pos.y) < s.r().raggio);      // chi sta fermo non resta fuori dal cerchio della sua colonna: è quello che si guarda e si colpisce
        CHECK(s.r().fuori() == 0);
    }
}

TEST_CASE("due ruote: la motomitragliatrice risponde all'indietro, mai sopra la testa di chi guida") {
    for (const double dove : {1.0, -1.0}) {
        CAPTURE(dove);
        Strada_ s(Sella::mitraglia, 1, 6.5);
        Cosa& c = s.r().cose[0];
        CHECK(c.quanti() == 3);
        const auto k = static_cast<std::size_t>(s.z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/albatros_d3_oef153.toml"))), c.pos + V3{0, 0, 200}, 0, 50));
        int tiri = 0;
        for (int i = 0; i < 300; ++i) {
            c.paura = 10, s.z.corpi[k].pos = c.pos + c.asse() * (200 * dove) + V3{0, 0, 90}, s.z.corpi[k].vel = c.asse() * 50;
            s.z.avanza(1 / 30.0);
            tiri += static_cast<int>(std::count_if(s.z.colpi.begin(), s.z.colpi.end(), [](const auto& x) { return x.tiratore == -2 && x.vita > 1.5 - 1.2 / 30; }));
        }
        CAPTURE(tiri);
        CHECK_FALSE(c.steso(1));                         // resta all'arma
        if (dove < 0) CHECK(tiri > 5);
        else CHECK(tiri < 5);                            // di fronte, al più il moschetto di qualcuno
    }
}

TEST_CASE("due ruote: portaordini tutti i giorni; ciclisti in giugno e dopo il 30 ottobre, motomitragliatrici solo nell'inseguimento") {
    Fronte f(1918);
    auto conta = [&](int g) {
        f.porta(g, 12);
        std::array<int, 4> n{};
        for (const auto& c : guerra::convogli(f.terra(), g, f.seme()))
            if (c.sella != Sella::piedi) {
                ++n[static_cast<std::size_t>(c.sella)];
                CHECK(c.nostra);
                CHECK(c.fanti);
                CHECK(c.lungo() > 2500);
                if (g < giorno_di(1918, 10, 24)) for (const V3& p : c.via) REQUIRE(Teatro::piave().dal_fronte(p.x, p.y) > 900);
            }
        return n;
    };
    const auto maggio = conta(giorno_di(1918, 5, 10)), giugno = conta(giorno_di(1918, 6, 20)), ottobre = conta(giorno_di(1918, 10, 31));
    CHECK(maggio[2] >= 4);
    CHECK(maggio[1] + maggio[3] == 0);
    CHECK(giugno[1] >= 2);
    CHECK(giugno[2] > maggio[2]);
    CHECK(giugno[3] == 0);
    CHECK(ottobre[1] >= 3);
    CHECK(ottobre[3] >= 1);
}

TEST_CASE("due ruote: i ciclisti nelle missioni scritte vanno e tornano dal file, e sono solo italiani") {
    Scenario m = Scenario::nuovo();
    m.giorno = giorno_di(1918, 6, 20), m.ora = 9, m.voli.clear(), m.scopi.clear(), m.robe.clear(), m.rotta.clear(), m.eventi.clear();
    m.da_terra = false, m.retrovie = false;
    Scenario::Roba r;
    r.che = Scenario::Roba::Che::ciclisti, r.nome = "Il battaglione", r.nostra = true, r.p = geo(45.7430, 12.3300), r.b = geo(45.7600, 12.3900), r.quanti = 9;
    m.robe.push_back(r);
    const Scenario b = Scenario::da_testo(m.a_testo());
    CHECK(b.a_testo() == m.a_testo());
    REQUIRE(b.robe.size() == 1);
    CHECK(b.robe[0].che == Scenario::Roba::Che::ciclisti);
    m.robe[0].nostra = false;
    const auto g = m.guasti();
    CHECK(std::any_of(g.begin(), g.end(), [](const auto& x) { return x.grave && x.testo.find("Regio Esercito") != std::string::npos; }));
}

TEST_CASE("due ruote: le figure poggiano per terra, ritte e coricate") {
    for (const Sella sella : {Sella::bici, Sella::moto, Sella::mitraglia})
        for (const int fine : {0, 1, 2})
            for (const bool giu : {false, true}) {
                CAPTURE(static_cast<int>(sella));
                CAPTURE(fine);
                CAPTURE(giu);
                Cosa c;
                c.tipo = Arredo::plotone, c.sella = sella, c.seme = 77, c.semi = sella == Sella::bici ? V3{10, 1, 0.92} : V3{1.1, 0.8, 0.75}, c.scarto = giu ? 1 : 0, c.paura = giu ? 5 : 0;
                Figura f(c.pos);
                metti_cosa(f, c, fine, {}, 0);
                REQUIRE(f.t.size() > 100);
                double basso = 1e9, alto = -1e9;
                for (const auto& v : f.pos) basso = std::min(basso, v.p.z), alto = std::max(alto, v.p.z);
                CAPTURE(basso);
                CHECK((basso > -0.12 && basso < 0.03));
                CHECK((alto > 0.3 && alto < 2.3));
            }
}
