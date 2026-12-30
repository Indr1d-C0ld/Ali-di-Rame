// L'autoblindo Lancia: il peso, le lastre che tengono la palla ordinaria e non quella col nucleo d'acciaio, le armi che non arrivano sopra, l'equipaggio che si dà il cambio, la bomba che la ferma.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/figura.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/scenario.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/teatro.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
void avanti(Sortita& s, Scena& z) { s.comanda(z), z.avanza(1 / 60.0), s.passo(z, 1 / 60.0); }
V3 geo(double lat, double lon, double q = 0) { const auto p = Teatro::piave().da_geo(lat, lon); return {p.x, p.y, q}; }
Mezzo leggi(const std::string& n = "lancia_1zm", std::uint64_t seme = 3) { return Mezzo::costruisci(SchedaMezzo::carica(KOTS_DATI "/mezzi/" + n + ".toml"), seme); }
int dice(const Scena& z, const char* che) { return static_cast<int>(std::count_if(z.cronaca.eventi.begin(), z.cronaca.eventi.end(), [&](const Evento& e) { return e.testo.find(che) != std::string::npos; })); }
struct Una : Scena {               // sul prato, con l'equipaggio a bordo
    explicit Una(std::uint64_t seme, const std::string& n = "lancia_1zm") : Scena(seme) { a_caccia = false, equipaggia(metti_mezzo(leggi(n), {0, 0, 0}, 0)), avanza(0.4); }
};
int bucano(Munizione tipo, double da, double alza, double v0 = 620) {
    Una z(9);
    Casuale c(5);
    const V3 u{0, std::cos(alza * GRADI), std::sin(alza * GRADI)};
    for (int i = 0; i < 60; ++i) {
        Traccia t;
        t.c.p = V3{-1.1 + c.uniforme(-1.2, 1.2), c.uniforme(-0.4, 0.4), 1.3 + c.uniforme(-0.4, 0.6)} + u * da, t.c.v = u * -v0, t.c.massa = 0.0158, t.c.calibro = 0.008, t.c.tipo = tipo, t.c.k = 0.0013, t.c.sbanda = 0.3, t.vita = 2;
        z.colpi.push_back(t), z.avanza(0.02);
    }
    z.avanza(0.8);
    return dice(z, "bucata la corazza");
}
}  // namespace

TEST_CASE("autoblindo: il peso delle fonti con l'equipaggio e la benzina, e tutti i pezzi che si disegnano") {
    for (const auto& [n, kg, armi] : {std::tuple{"lancia_1zm", 3950.0, 3}, std::tuple{"lancia_1z", 4200.0, 3}}) {
        CAPTURE(std::string(n));
        const Mezzo m = leggi(n);
        CHECK(m.blindata());
        CHECK(m.massa() + 75 * m.scheda().equipaggio + m.benzina + m.acqua == doctest::Approx(kg).epsilon(0.02));
        CHECK(static_cast<int>(m.armi.size()) == armi);
        CHECK(m.posti.size() == 6);
        CHECK(m.torri.size() == (std::string(n) == "lancia_1z" ? 2 : 1));
        CHECK_NOTHROW(ModelloMezzo::costruisci(m));
        for (const auto& l : m.lamiere) for (const V3& p : l.a) CHECK(std::abs(punto(p - l.a[0], l.n)) < 0.03);      // quattro angoli su un piano, o quasi
    }
}

TEST_CASE("autoblindo: sei millimetri tengono la pallottola ordinaria, non quella col nucleo d'acciaio; dall'alto e da vicino il tetto cede") {
    CHECK(bucano(Munizione::ordinaria, 100, 0) == 0);
    CHECK(bucano(Munizione::ordinaria, 60, 30) == 0);
    CHECK(bucano(Munizione::perforante, 100, 0) > 25);
    CHECK(bucano(Munizione::perforante, 400, 0) == 0);
    CHECK(bucano(Munizione::ordinaria, 60, 65) > 5);
    CHECK(bucano(Munizione::ordinaria, 300, 65) == 0);
}

TEST_CASE("autoblindo: spara all'aereo basso e lontano; a chi le sta sopra le finestre non arrivano") {
    auto spara = [](double x, double quota) {
        Una z(4);
        z.a_caccia = true;
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/brandenburg_c1.toml"), 3), {x, 60, quota}, 0, 0);
        int n = 0;
        for (int i = 0; i < 80; ++i) {
            z.corpi[0].pos = {x, 60, quota}, z.corpi[0].vel = {}, z.corpi[0].w = {};
            z.avanza(0.1);
        }
        for (const auto& a : z.mezzi[0].armi) {
            n += a.sparati;
            CHECK(a.el <= 35.1 * GRADI);
            CHECK(a.el >= -15.1 * GRADI);
        }
        return n;
    };
    CHECK(spara(500, 160) > 15);
    CHECK(spara(-500, 160) > 15);          // la torretta gira, e dietro c'è la terza arma
    CHECK(spara(90, 330) == 0);
}

TEST_CASE("autoblindo: marcia, e se cade chi guida il volante lo prende un altro") {
    Una z(6);
    auto& m = z.mezzi[0];
    m.velocita_voluta = 8, m.meta = {3000, 0, 0}, m.ha_meta = true;
    z.avanza(25);
    CHECK(norma(m.vel) > 6);
    CHECK(std::abs(m.pos.y) < 4);
    const int guida = m.posti[0].uomo;
    z.uomini[S(guida)].corpo.vivo = false, z.uomini[S(guida)].corpo.coscienza = 0;
    z.avanza(3);
    CHECK(m.velocita_voluta == doctest::Approx(0));
    z.avanza(9);
    CHECK(m.posti[0].uomo != guida);
    REQUIRE(m.posti[0].uomo >= 0);
    CHECK(z.uomini[S(m.posti[0].uomo)].abile());
    CHECK(z.uomini[S(guida)].mezzo == 0);        // chi è caduto resta a bordo
    CHECK(std::hypot(z.uomini[S(guida)].centro().x - m.pos.x, z.uomini[S(guida)].centro().y - m.pos.y) < 3);
}

TEST_CASE("autoblindo: una bomba da dieci chili accanto la ferma o la sfonda, a trenta metri no") {
    int ferme = 0, intere = 0;
    for (std::uint64_t s = 1; s <= 6; ++s) {
        Una z(20 + s);
        z.granata({-0.5, 1.8, 0.1}, 4.5, 5.5), z.avanza(2);
        ferme += !z.mezzi[0].puo_andare() || z.mezzi[0].zoppo() || std::none_of(z.uomini.begin(), z.uomini.end(), [](const Uomo& u) { return u.abile(); }) || z.mezzi[0].fuoco_massimo() > 0.2;
        Una q(40 + s);
        q.granata({4, 30, 0.1}, 4.5, 5.5), q.avanza(2);
        intere += q.mezzi[0].puo_andare() && !q.mezzi[0].zoppo() && std::all_of(q.uomini.begin(), q.uomini.end(), [](const Uomo& u) { return u.abile(); });
    }
    CHECK(ferme >= 4);
    CHECK(intere >= 5);
}

TEST_CASE("autoblindo: se brucia, chi può salta fuori") {
    Una z(8);
    auto& m = z.mezzi[0];
    m.incendia(m.trova(Organo::serbatoio), 0.6);
    z.avanza(8);
    int fuori = 0;
    for (const auto& u : z.uomini) fuori += u.mezzo < 0;
    CHECK(fuori >= 4);
}

TEST_CASE("autoblindo: due partite con lo stesso seme finiscono uguali") {
    auto impronta = [] {
        Una z(12);
        z.a_caccia = true;
        auto& m = z.mezzi[0];
        m.velocita_voluta = 6, m.meta = {900, 100, 0}, m.ha_meta = true;
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/brandenburg_c1.toml"), 3), {700, -300, 260}, 2.6, 38);
        z.avanza(12);
        double s = m.pos.x * 3 + m.pos.y;
        for (const auto& a : z.mezzi[0].armi) s += a.sparati * 7 + a.az + a.el;
        return s + z.corpi[0].pos.x;
    };
    CHECK(impronta() == impronta());
}

TEST_CASE("autoblindo: i giorni in cui ci sono, e quale") {
    const auto o = [](int aereo, int giorno, std::uint64_t seme = 3) { return Ordine::scrivi(Compito::colonna, aereo, 0, 0, false, seme, giorno); };
    int loro = 0, nostro = 0;
    while (aereo_nostro(loro) || !adatto(Compito::colonna, loro)) ++loro;
    while (!aereo_nostro(nostro) || !adatto(Compito::colonna, nostro)) ++nostro;
    CHECK(blindate_di(o(loro, giorno_di(1918, 6, 18))) == 2);
    CHECK(blindate_di(o(loro, giorno_di(1918, 10, 27))) == 2);
    CHECK(blindate_di(o(nostro, giorno_di(1918, 6, 18))) == 0);
    CHECK(blindate_di(o(nostro, giorno_di(1918, 11, 1))) == 2);
    CHECK(o(nostro, giorno_di(1918, 11, 1)).testo.back().find("autoblindo") != std::string::npos);
    CHECK(o(loro, giorno_di(1918, 6, 18)).testo.back().find("autoblindo") != std::string::npos);
    int volte = 0;
    for (std::uint64_t s = 1; s <= 60; ++s) volte += blindate_di(o(loro, giorno_di(1918, 4, 10), s)) > 0;
    CHECK(volte > 3); CHECK(volte < 20);
    CHECK(std::string(blindata_di(giorno_di(1917, 12, 31))) == "lancia_1z");
    CHECK(std::string(blindata_di(giorno_di(1918, 6, 15))) == "lancia_1zm");
}

TEST_CASE("autoblindo: aprono e chiudono la colonna italiana, e quelle fuori combattimento contano nel rapporto") {
    int loro = 0;
    while (aereo_nostro(loro) || !adatto(Compito::colonna, loro)) ++loro;
    Sortita s(Ordine::scrivi(Compito::colonna, loro, 0, 0, false, 3, giorno_di(1918, 6, 18)));
    auto z = s.apri();
    std::vector<std::size_t> b;
    for (std::size_t i = 0; i < z->mezzi.size(); ++i) if (z->mezzi[i].blindata()) b.push_back(i);
    REQUIRE(b.size() == 2);
    for (int i = 0; i < 600; ++i) avanti(s, *z);
    for (const auto i : b) {
        CHECK(norma(z->mezzi[i].vel) > 0.8);
        for (std::size_t j = 0; j < z->mezzi.size(); ++j) if (j != i) CHECK(norma(z->mezzi[j].pos - z->mezzi[i].pos) > 7);
        for (const auto& u : z->uomini) if (u.mezzo < 0) CHECK(std::hypot(u.pos.x - z->mezzi[i].pos.x, u.pos.y - z->mezzi[i].pos.y) > 1.5);
    }
    z->mezzi[b[0]].incendia(z->mezzi[b[0]].trova(Organo::serbatoio), 0.6);
    for (int i = 0; i < 120; ++i) avanti(s, *z);
    const Esito e = s.esito(*z);
    CHECK(std::any_of(e.righe.begin(), e.righe.end(), [](const std::string& r) { return r.find("n'autoblindo") != std::string::npos; }));
}

TEST_CASE("autoblindo: dietro alla colonna austriaca in fuga partono quando si arriva, e i loro colpi non sono i nostri") {
    int nostro = 0;
    while (!aereo_nostro(nostro) || !adatto(Compito::colonna, nostro)) ++nostro;
    const Ordine o = Ordine::scrivi(Compito::colonna, nostro, 0, 0, false, 5, giorno_di(1918, 11, 1));
    Sortita s(o);
    auto z = s.apri();
    std::vector<std::size_t> b;
    for (std::size_t i = 0; i < z->mezzi.size(); ++i) if (z->mezzi[i].blindata()) b.push_back(i);
    REQUIRE(b.size() == 2);
    const V3 prima = z->mezzi[b[0]].pos;
    auto tieni = [&](V3 dove) { z->corpi[0].pos = dove, z->corpi[0].vel = {40, 0, 0}, z->corpi[0].w = {}; };
    for (int i = 0; i < 300; ++i) tieni({o.meta.x, o.meta.y + 9000, o.meta.z + 1500}), avanti(s, *z);
    CHECK(norma(z->mezzi[b[0]].pos - prima) < 3);
    int sparati = 0;
    bool preso = false;
    for (int i = 0; i < 60 * 600 && (sparati < 150 || !preso); ++i) {
        tieni({o.meta.x, o.meta.y + 2500, o.meta.z + 1500}), avanti(s, *z);
        sparati = 0;
        for (const auto k : b) for (const auto& a : z->mezzi[k].armi) sparati += a.sparati;
        preso = std::any_of(z->uomini.begin(), z->uomini.end(), [](const Uomo& u) { return u.dalla_blindata; });
    }
    CHECK(norma(z->mezzi[b[0]].pos - prima) > 200);
    CHECK(sparati >= 150);
    CHECK(preso);
    CHECK(s.esito(*z).righe.front().find("Nessun danno") != std::string::npos);
}

TEST_CASE("autoblindo: nelle missioni scritte restano nel file, vanno per la strada e si possono fermare") {
    Scenario m = Scenario::nuovo();
    m.giorno = giorno_di(1918, 6, 18), m.ora = 9, m.voli.clear(), m.scopi.clear(), m.robe.clear(), m.rotta.clear(), m.eventi.clear();
    m.aereo = 1, m.campo = "Motta di Livenza", m.compagni = 0, m.carico = -1, m.da_terra = false, m.retrovie = false, m.p = geo(45.80, 12.40, 1200);
    Scenario::Roba r;
    r.che = Scenario::Roba::Che::blindate, r.nome = "La sezione", r.nostra = true, r.p = geo(45.7430, 12.3300), r.b = geo(45.7600, 12.3900), r.quanti = 2;
    m.robe.push_back(r);
    Scenario::Scopo q;
    q.che = Scenario::Scopo::Che::distruggi, q.chi = 0, q.quanti = 1;
    m.scopi.push_back(q);
    const Scenario b = Scenario::da_testo(m.a_testo());
    CHECK(b.a_testo() == m.a_testo());
    REQUIRE(b.robe.size() == 1);
    CHECK(b.robe[0].che == Scenario::Roba::Che::blindate);
    Scenario altrui = m;
    altrui.robe[0].nostra = false;
    const auto g = altrui.guasti();
    CHECK(std::any_of(g.begin(), g.end(), [](const auto& x) { return x.grave && x.testo.find("Regio Esercito") != std::string::npos; }));
    Sortita s(m.ordine());
    auto z = s.apri();
    std::vector<std::size_t> k;
    for (std::size_t i = 0; i < z->mezzi.size(); ++i) if (z->mezzi[i].blindata()) k.push_back(i);
    REQUIRE(k.size() == 2);
    CHECK(norma(z->mezzi[k[0]].pos - z->mezzi[k[1]].pos) == doctest::Approx(40).epsilon(0.15));
    const V3 da = z->mezzi[k[0]].pos;
    for (int i = 0; i < 60 * 40; ++i) avanti(s, *z);
    CHECK(norma(z->mezzi[k[0]].pos - da) > 90);
    CHECK_FALSE(s.compiuto());
    z->mezzi[k[1]].incendia(z->mezzi[k[1]].trova(Organo::serbatoio), 0.6);
    for (int i = 0; i < 120; ++i) avanti(s, *z);
    CHECK(s.compiuto());
}

TEST_CASE("colonna: autocarri, ambulanza, autoblindo e fanti marciano sulla strada, qualunque campo ci sia attorno e anche in salita") {
    int loro = 0;
    while (aereo_nostro(loro) || !adatto(Compito::colonna, loro)) ++loro;
    for (std::uint64_t seme : {1, 3, 4, 5, 6}) for (int giorno : {giorno_di(1917, 12, 20), giorno_di(1918, 6, 18)}) {
        CAPTURE(seme); CAPTURE(giorno);
        const Ordine o = Ordine::scrivi(Compito::colonna, loro, 0, 0, false, seme, giorno);
        Sortita s(o);
        auto z = s.apri();
        for (int i = 0; i < 60 * 25; ++i) z->corpi[0].pos = {o.meta.x, o.meta.y + 6000, o.meta.z + 1500}, z->corpi[0].vel = {40, 0, 0}, z->corpi[0].w = {}, avanti(s, *z);
        for (const auto& m : z->mezzi) {
            if (!m.ha_meta) continue;
            CAPTURE(m.scheda().nome);
            CHECK(norma(m.vel) == doctest::Approx(1.4).epsilon(0.15));
            CHECK(m.q.ruota({0, 0, 1}).z > 0.95);
            CHECK(Teatro::piave().qui(m.pos.x, m.pos.y).strada < 3.4);
        }
        int fuori = 0, quanti = 0;
        for (const auto& u : z->uomini) if (u.drappello >= 0) ++quanti, fuori += Teatro::piave().qui(u.pos.x, u.pos.y).strada > 4.5;
        CHECK(quanti >= 28); CHECK(fuori <= 2);
    }
}

TEST_CASE("mezzi: posati su un pendio stanno sulle ruote, e lo risalgono") {
    struct Pendio : Suolo { PuntoSuolo in(double x, double) const override { return {0.10 * x, unita(V3{-0.10, 0, 1}), Terreno::prato}; } } pendio;
    for (const char* n : {"fiat_18bl", "fiat_15ter_sanita", "lancia_1zm"}) {
        CAPTURE(std::string(n));
        Scena z(2);
        z.scavato.sotto = &pendio;
        z.equipaggia(z.metti_mezzo(leggi(n), {0, 0, 0}, 0)), z.equipaggia(z.metti_mezzo(leggi(n), {0, 40, 0}, PI / 2));
        z.mezzi[0].velocita_voluta = 2, z.mezzi[0].meta = {900, 0, 0}, z.mezzi[0].ha_meta = true;
        z.avanza(20);
        CHECK(z.mezzi[0].q.ruota({0, 0, 1}).z > 0.95); CHECK(z.mezzi[1].q.ruota({0, 0, 1}).z > 0.95);
        CHECK(z.mezzi[0].pos.x > 8);          // il 18 BL carico sale piano
        CHECK(std::hypot(z.mezzi[1].pos.x, z.mezzi[1].pos.y - 40) < 1);
    }
}
