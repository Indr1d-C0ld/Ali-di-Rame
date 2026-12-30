// I ponti d'ottobre e la fanteria che si muove: docs/ricerca/43_vittorio_veneto.md
#include <algorithm>
#include <cmath>

#include "doctest.h"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/teatro.hpp"

using namespace kots;

namespace {
const Passerella& nostro(const char* dove) {
    for (const auto& p : passaggi()) if (p.nostro && std::string(p.dove) == dove) return p;
    throw std::runtime_error(dove);
}
void campo(Scena& z, int g = giorno_di(1918, 10, 29), double ora = 12) {
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno()), z.orologio = {g, ora, true};
}
Convoglio fila(V3 a, V3 b, bool nostra, int plotoni, double ora, double fatti) {
    Convoglio c;
    c.via = {a, b}, c.nostra = nostra, c.fanti = true, c.carri = plotoni, c.parte = ora - fatti / c.vel / 3600;
    return c;
}
}  // namespace

TEST_CASE("fanteria: i ponti d'ottobre stanno in piedi quando ci stavano davvero") {
    const int g27 = giorno_di(1918, 10, 27);
    const auto& pe = nostro("Pederobba");
    CHECK_FALSE(pe.gettata(g27, 1));
    CHECK(pe.in_piedi(g27, 5));
    CHECK_FALSE(pe.in_piedi(g27, 12));
    CHECK(pe.gettata(g27, 12));
    CHECK(pe.in_piedi(g27 + 1, 7));
    CHECK_FALSE(pe.in_piedi(g27 + 1, 12));
    CHECK(pe.in_piedi(g27 + 3, 12));
    CHECK_FALSE(nostro("Vidor").gettata(g27 + 1, 12));
    CHECK(nostro("le grave di Papadopoli").in_piedi(giorno_di(1918, 10, 24), 8));
    for (const auto& p : passaggi()) {
        CAPTURE(p.dove);
        CHECK(Teatro::piave().terreno(p.a.x, p.a.y) != Terreno::acqua);
        CHECK(Teatro::piave().terreno(p.b.x, p.b.y) != Terreno::acqua);
        CHECK(Teatro::piave().terreno((p.a.x + p.b.x) / 2, (p.a.y + p.b.y) / 2) == Terreno::acqua);
        CHECK((norma(p.b - p.a) > 36 && norma(p.b - p.a) < 260));
        CHECK((Teatro::piave().dal_fronte(p.a.x, p.a.y) > Teatro::piave().dal_fronte(p.b.x, p.b.y)) == p.nostro);
    }
}

TEST_CASE("fanteria: marcia nei giorni delle due battaglie, e passa i ponti; in primavera sta nelle trincee") {
    Fronte f(1918);
    auto conta = [&](int g, bool nostra) {
        f.porta(g, 12);
        std::array<int, 3> n{};
        for (const auto& c : guerra::convogli(f.terra(), g, f.seme())) if (c.fanti && c.sella == Sella::piedi && c.nostra == nostra) ++n[c.sparsi ? 2 : c.a_chi ? 1 : 0];
        return n;
    };
    CHECK(conta(giorno_di(1918, 5, 10), true) == std::array<int, 3>{});
    const auto giu = conta(giorno_di(1918, 6, 16), false);
    CHECK((giu[1] > 10 && giu[2] > 3));
    const auto ott = conta(giorno_di(1918, 10, 29), true);
    CHECK((ott[1] > 5 && ott[2] > 3));
    for (const int g : {30, 31}) {                             // sulle strade: davanti chi si ritira, dietro chi insegue
        CAPTURE(g);
        CHECK(conta(giorno_di(1918, 10, g), false)[0] >= 6);
        CHECK(conta(giorno_di(1918, 10, g), true)[0] >= 4);
    }
    CHECK(conta(giorno_di(1918, 11, 2), false)[0] >= 4);
}

TEST_CASE("fanteria: una colonna passa sulle tavole, e davanti a una campata che manca si ferma") {
    for (const bool rotto : {false, true}) {
        CAPTURE(rotto);
        Scena z(5);
    campo(z);
        const auto& p = nostro("Salettuol");
        const V3 u = unita(p.b - p.a);
        const int k = z.metti_ponte(Ponte::getta(p.a, p.b, true));
        if (rotto) z.ponti[static_cast<std::size_t>(k)].c[8].sano = 0;
        z.guerra({}, {fila(p.a - u * 60, p.b + u * 300, true, 4, z.ora(), 50)});
        double sul = 0, piu_alto = 0, avanti = -1e9;
        for (int i = 0; i < 1500; ++i) {
            z.avanza(0.1);
            for (const auto& c : z.retrovie.back().cose) {
                const double l = punto(c.pos - p.a, u);
                avanti = std::max(avanti, l), piu_alto = std::max(piu_alto, c.pos.z);
                if (l > 2 && l < norma(p.b - p.a) - 2) { ++sul; REQUIRE(c.pos.z > 0.5); }
            }
        }
        CHECK(sul > 100);
        CHECK(piu_alto < 1.0);
        const double manca = 8 * z.ponti[0].passo;
        if (rotto) CHECK((avanti > manca - 9 && avanti < manca));
        else CHECK(avanti > norma(p.b - p.a) + 20);
    }
}

TEST_CASE("fanteria: sotto una bomba ci si butta a terra, e i caduti restano dove sono") {
    Scena z(5);
    campo(z);
    const auto& s = Teatro::piave().strade[0];
    const V3 a{s.n[0].x, s.n[0].y, 0};
    z.guerra({}, {fila(a, a + V3{2000, 0, 0}, true, 6, z.ora(), 300)});
    z.avanza(0.1);
    auto& r = z.retrovie.back();
    REQUIRE(r.cose.size() == 6);
    CHECK(r.nome().find("96 uomini") != std::string::npos);
    const double prima = r.cose[0].pos.x;
    for (int i = 0; i < 100; ++i) z.avanza(0.1);
    CHECK(r.cose[0].pos.x - prima == doctest::Approx(12.5).epsilon(0.05));
    z.granata(r.cose[5].pos + V3{-4, 6, 0}, 4.2);
    for (int i = 0; i < 30; ++i) z.avanza(0.1);
    CHECK((r.uomini_a_terra() > 1 && r.uomini_a_terra() < 40));
    CHECK(r.cose[5].caduti != 0);
    CHECK(r.cose[5].scarto > 0.9);
    CHECK(r.cose[0].paura > 0);
    const V3 li = r.cose[5].pos;
    for (int i = 0; i < 700; ++i) z.avanza(0.1);
    CHECK(norma(r.cose[5].pos - li) < 0.5);                       // chi ha dei caduti si ferma con loro
    CHECK(r.cose[0].pos.x > li.x + 60);                           // la testa, passata la paura, riprende
    CHECK(r.fuori() == 0);
}

TEST_CASE("fanteria: un attacco va avanti a balzi, un plotone alla volta") {
    Scena z(5);
    campo(z);
    const auto& s = Teatro::piave().strade[0];
    const V3 a{s.n[0].x, s.n[0].y, 0};
    Convoglio c = fila(a, a + V3{600, 0, 0}, true, 8, z.ora(), 100);
    c.sparsi = true, c.vel = 1, c.parte = z.ora() - 100 / 3600.0;
    z.guerra({}, {c});
    z.avanza(0.1);
    auto& r = z.retrovie.back();
    REQUIRE(r.cose.size() == 8);
    const V3 prima = r.cose[0].pos;
    int fermi = 0, in_corsa = 0, misti = 0;
    for (int i = 0; i < 1040; ++i) {
        const V3 q0 = r.cose[0].pos, q1 = r.cose[1].pos;
        z.avanza(0.1);
        const bool m0 = norma(r.cose[0].pos - q0) > 0.1, m1 = norma(r.cose[1].pos - q1) > 0.1;
        fermi += !m0, in_corsa += m0, misti += m0 != m1;
    }
    CHECK(r.cose[0].pos.x - prima.x == doctest::Approx(104).epsilon(0.27));
    CHECK((fermi > in_corsa && in_corsa > 200 && misti > 200));
}

TEST_CASE("passo: si posa di tallone, sta in piano, si stacca di punta; il piede a terra non scivola e non affonda") {
    for (const bool corsa : {false, true}) {
        const double giro = corsa ? 2.3 : 1.42, aria = corsa ? 0.62 : 0.42, lungo = giro * (1 - aria) / 2;
        double basso = 1, meno = 1e9, piu = -1e9, salto = 0, prima = -1;
        for (int k = 0; k < 2000; ++k) {
            const double f = k / 2000.0;
            const Rullata q = rulla(f, aria, corsa);
            auto quota = [&](double a) { return q.z - a * std::sin(q.punta) - 0.085 * std::cos(q.punta); };
            basso = std::min({basso, quota(-0.060), quota(0.130)});
            if (q.vola) basso = std::min(basso, quota(0.222));
            else {                       // il punto che tocca: il tacco finché la punta è su, poi l'attacco delle dita
                const double a = q.punta < 0 ? -0.060 : 0.130, x = misto(lungo, -lungo, (f - aria) / (1 - aria)) + q.dx;
                const double tocca = x + a * std::cos(q.punta) - 0.085 * std::sin(q.punta) - a + f * giro;
                meno = std::min(meno, tocca), piu = std::max(piu, tocca);
            }
            if (prima >= 0) salto = std::max(salto, std::abs(q.z - prima));
            prima = q.z;
        }
        CHECK(basso > -1e-6);
        CHECK(piu - meno < 1e-6);
        CHECK(salto < 0.004);
        CHECK(rulla(aria + 1e-6, aria, corsa).punta < -0.05);
        CHECK(std::abs(rulla(aria + 0.35 * (1 - aria), aria, corsa).punta) < 1e-9);
        CHECK(rulla(1 - 1e-6, aria, corsa).punta > 0.6);
    }
}
