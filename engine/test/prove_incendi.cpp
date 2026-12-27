// Il fuoco a terra che passa da una cosa all'altra, la benzina, le case, e dove finiscono le pallottole.
#include <doctest.h>

#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
Scena& piave(Scena& z, int mese, double ora = 11) {
    z.ambienta(Teatro::piave()), z.dal_calendario(giorno_di(1918, mese, 21), ora), z.meteo = Meteo::sereno(), z.meteo.anno = mese * 30 - 10, z.meteo.umido = 0.35, z.orologio.giorno = -1;
    return z;
}
V3 dove(Scena& z, Terreno t) {      // il primo punto di quel terreno, lontano dalle case
    const V3 o{Teatro::piave().campi[0].x, Teatro::piave().campi[0].y, 0};
    for (int k = 0; k < 160000; ++k) {
        const double g = 0.7 * k, l = 45.0 * std::sqrt(k) + 600;
        const V3 p{o.x + l * std::cos(g), o.y + l * std::sin(g), 0};
        bool tutto = true;
        for (double a = 0; a < 6; a += 1) tutto = tutto && z.amb.suolo->in(p.x + 14 * std::cos(a), p.y + 14 * std::sin(a)).tipo == t;
        if (tutto) return {p.x, p.y, z.amb.suolo->in(p.x, p.y).quota};
    }
    return {};
}
Cosa fusto(V3 p, std::uint32_t seme) { return {Arredo::fusto, p, 0, {0.30, 0.30, 0.45}, seme}; }
int benzina(const Scena& z) { return static_cast<int>(std::count_if(z.botti.begin(), z.botti.end(), [](const Botto& b) { return b.benzina > 0; })); }
Mezzo autocarro(bool granate, bool benz) { return Mezzo::costruisci(SchedaMezzo::carica(KOTS_DATI "/mezzi/fiat_18bl.toml"), 3, granate, benz); }
}  // namespace

TEST_CASE("incendi: un fusto nel fuoco cede, versa benzina accesa, e i vicini vengono dietro uno alla volta") {
    Scena z(3);
    piave(z, 6);
    auto& c = z.basi[0].cose;
    c.clear();
    const V3 p{z.basi[0].campo->x, z.basi[0].campo->y, 0};
    for (int i = 0; i < 6; ++i) c.push_back(fusto(p + V3{1.0 * (i % 3), 1.0 * (i / 3), 0}, static_cast<std::uint32_t>(4 * i + 1)));
    c.push_back(fusto(p + V3{60, 0, 0}, 1));                        // lontano: resta intero
    c[0].fuoco = 0.3;
    z.avanza(5);
    CHECK(benzina(z) <= 3);                                          // non tutti insieme
    z.avanza(170);
    CHECK(benzina(z) >= 4);
    CHECK(c.back().fuoco == doctest::Approx(0));
    CHECK(c.back().rotta < 0.1);
    REQUIRE(!z.incendi.empty());
    int pozze = 0;
    for (const auto& i : z.incendi) if (i.che == Scena::Incendio::Che::benzina) { ++pozze; CHECK(i.massimo <= 9.0); }
    CHECK(pozze < benzina(z));                                       // le pozze vicine si uniscono
    double nero = 0;
    for (const auto& r : z.roghi) nero = std::max(nero, r.r);
    CHECK(nero > 1.0);
}

TEST_CASE("incendi: la tela sottovento prende molto più spesso di quella sopravvento") {
    int sotto = 0, sopra = 0;
    for (std::uint64_t s = 1; s <= 12; ++s) {
        Scena z(s);
        piave(z, 6);
        z.meteo.vento = {7, 0, 0};
        auto& c = z.basi[0].cose;
        c.clear();
        const V3 v = unita(z.vento_basso()), p{z.basi[0].campo->x, z.basi[0].campo->y, 0};
        const V3 semi{2.45, 2.45, 1.45};
        c.push_back({Arredo::baracca, p, 0, {2.6, 5.5, 1.75}, 1}), c.push_back({Arredo::conica, p + v * 12.5, 0, semi, 2}), c.push_back({Arredo::conica, p - v * 12.5, 0, semi, 3});
        c[0].fuoco = 0.9;
        z.avanza(12);
        for (int k = 0; k < 4; ++k) z.avanza(6);
        sotto += c[1].fuoco > 0 || c[1].bruciato > 0, sopra += c[2].fuoco > 0 || c[2].bruciato > 0;
    }
    CAPTURE(sotto);
    CAPTURE(sopra);
    CHECK(sotto > sopra);
}

TEST_CASE("incendi: l'erba brucia d'estate, cammina col vento, e con la pioggia o la neve non parte") {
    Scena z(5);
    piave(z, 7);
    const V3 p = dove(z, Terreno::prato);
    REQUIRE(norma(p) > 1);
    CHECK(z.secca(p) > 0.5);
    for (int k = 0; k < 40 && z.incendi.empty(); ++k) z.accendi_erba(p, 1);
    REQUIRE(z.incendi.size() == 1);
    z.meteo.vento = {6, 0, 0};
    z.avanza(20);
    const V3 passo = z.incendi[0].p - p;
    CHECK(z.incendi[0].r > 1.5);
    CHECK(punto(passo, z.vento_basso()) > 0);
    z.meteo.pioggia = 3;
    CHECK(z.secca(p) == doctest::Approx(0));
    z.meteo.pioggia = 0, z.meteo.neve = 5;
    CHECK(z.secca(p) == doctest::Approx(0));
    z.meteo.neve = 0, z.meteo.anno = 20;
    CHECK(z.secca(p) == doctest::Approx(0));
}

TEST_CASE("incendi: una casa brucia per minuti, perde il tetto, e il segno resta") {
    Scena z(7);
    piave(z, 6);
    V3 q{};
    const int i0 = Campagna::quadro(z.basi[0].campo->x), j0 = Campagna::quadro(z.basi[0].campo->y);
    for (int j = -14; j < 15 && norma(q) < 1; ++j)
        for (int i = -14; i < 15 && norma(q) < 1; ++i)
            for (const Cosa& c : z.campagna.in(i0 + i, j0 + j).case_) if (c.tipo == Arredo::casa) { q = c.pos; break; }
    REQUIRE(norma(q) > 1);
    REQUIRE(z.accendi_casa(q, 0.3));
    CHECK_FALSE(z.accendi_casa(q, 0.3));                              // brucia già
    z.avanza(30);
    int accese = 0;
    z.ogni_casa_accesa([&](const Cosa& c) { ++accese; CHECK(c.tipo == Arredo::casa); CHECK(c.fuoco > 0.4); });
    CHECK(accese >= 1);
    for (int k = 0; k < 40 && !z.cronaca.contiene("tetto"); ++k) z.avanza(15);
    CHECK(z.t > 100);
    CHECK(z.cronaca.contiene("crolla"));
    CHECK(std::any_of(z.segni.begin(), z.segni.end(), [&](const Orma& s) { return s.che == Orma::Che::casa && std::hypot(s.p.x - q.x, s.p.y - q.y) < 0.5 && s.q > 0.5; }));
}

TEST_CASE("incendi: un autocarro di benzina scoppia, e quello accanto prende fuoco") {
    Scena z(4);
    const int a = z.metti_mezzo(autocarro(false, true), {0, 0, 0}, 0), b = z.metti_mezzo(autocarro(false, false), {8.5, 0, 0}, 0), l = z.metti_mezzo(autocarro(false, false), {80, 0, 0}, 0);
    z.avanza(0.5);
    auto& m = z.mezzi[static_cast<std::size_t>(a)];
    m.incendia(m.trova(Organo::carico), 0.6);
    double preso = 0;
    for (int k = 0; k < 24; ++k) z.avanza(5), preso = std::max(preso, z.mezzi[static_cast<std::size_t>(b)].fuoco_massimo());
    CHECK(benzina(z) >= 2);
    CHECK(preso > 0.2);
    CHECK(z.mezzi[static_cast<std::size_t>(l)].fuoco_massimo() == doctest::Approx(0));
}

TEST_CASE("impatti: acqua, sassi e terra non sono uguali, e di striscio si rimbalza") {
    Scena z(6);
    piave(z, 6);
    auto tira = [&](V3 p, double taglio, int quanti) {              // seno dell'angolo col suolo; torna quanti colpi volano ancora dopo aver toccato
        z.impatti.clear(), z.colpi.clear();
        for (int i = 0; i < quanti; ++i) {
            Traccia t;
            const V3 d = unita(V3{1, 0, -taglio});
            t.c.p = p + V3{0, 0.05 * i, 0} - d * 8, t.c.v = d * 600, t.c.massa = 0.0115, t.vita = 0.6, t.c.tipo = Munizione::ordinaria;
            z.colpi.push_back(t);
        }
        z.avanza(0.08);
        CHECK(static_cast<int>(z.impatti.size()) >= quanti);
        return static_cast<int>(std::count_if(z.colpi.begin(), z.colpi.end(), [](const Traccia& t) { return t.rimbalzi > 0 && norma(t.c.v) < 420; }));
    };
    const V3 acqua = dove(z, Terreno::acqua), greto = dove(z, Terreno::ghiaia), prato = dove(z, Terreno::prato);
    REQUIRE(norma(acqua) > 1);
    REQUIRE(norma(greto) > 1);
    tira(greto, 0.8, 5);
    REQUIRE(!z.impatti.empty());
    CHECK(z.impatti[0].su == Impatto::Su::pietra);
    CHECK(tira(acqua, 0.8, 20) == 0);                                // a picco entra
    CHECK(z.impatti[0].su == Impatto::Su::acqua);
    CHECK(tira(acqua, 0.04, 20) > 0);                                // radente salta
    CHECK(tira(prato, 0.8, 20) == 0);
    CHECK(z.impatti[0].su == Impatto::Su::terra);
}
