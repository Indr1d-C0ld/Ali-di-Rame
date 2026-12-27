// Il Caproni: tre motori che si governano uno per uno, quattro uomini che fanno ognuno il suo, una coda su due travi
#include <algorithm>
#include <cmath>
#include <set>

#include "../app/volo.hpp"
#include "doctest.h"
#include "grafica/cabina.hpp"
#include "nucleo/avversario.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/equipaggio.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda caproni() { return Scheda::carica(KOTS_DATI "/aerei/caproni_ca3.toml"); }
int in_quota(Scena& z, double h, double v = 33) { return z.metti(Velivolo::costruisci(caproni(), 3), {0, -3000, h}, 0.4, v); }
}  // namespace

TEST_CASE("trimotore: com'e fatto") {
    const Velivolo v = Velivolo::costruisci(caproni(), 3);
    CHECK(v.quanti_motori() == 3);
    CHECK(v.motori_buoni() == 3);
    CHECK(v.massa() > 3200);
    CHECK(v.massa() < 3600);
    for (int k = 0; k < Velivolo::POSTI; ++k) CHECK(v.uomo(k).presente);
    std::set<int> parti;
    for (int n = 0; n < 3; ++n) {
        REQUIRE(v.parte_motore(n) >= 0);
        parti.insert(v.parte_motore(n)), parti.insert(v.mozzo_n(n)), parti.insert(v.pale_n(n)[0]), parti.insert(v.pale_n(n)[1]);
        CHECK(v.parti[S(v.parte_motore(n))].tipo == Tipo::motore);
    }
    CHECK(parti.size() == 12);                       // ognuno coi suoi pezzi
    CHECK(v.parti[S(v.parte_motore(1))].cg.y > 1.5);      // sinistro
    CHECK(v.parti[S(v.parte_motore(2))].cg.y < -1.5);     // destro
    CHECK(std::abs(v.parti[S(v.parte_motore(0))].cg.y) < 0.1);
}

TEST_CASE("trimotore: con un motore di lato escluso si tiene la rotta e si resta in aria; con uno solo si scende") {
    for (int fermi : {1, 2}) {
        Scena z(5);
        const int k = in_quota(z, 600);
        Automatico p;
        p.quota = 600, p.prua = 0.4, p.velocita = 31;
        double storto = 0;
        z.avanza(20, [&](Scena& s) { s.corpi[S(k)].comandi = p.comanda(s.corpi[S(k)]); });
        z.avanza(240, [&](Scena& s) {
            auto& v = s.corpi[S(k)];
            const auto gas = v.comandi.gas;
            v.comandi = p.comanda(v), v.comandi.gas = gas;
            v.comandi.escluso = {fermi > 1, true, false};
            if (s.t > 60) storto = std::max(storto, std::abs(std::remainder(std::atan2(v.vel.y, v.vel.x) - 0.4, 2 * PI)));
        });
        const auto& v = z.corpi[S(k)];
        CAPTURE(fermi);
        CAPTURE(v.pos.z);
        if (fermi == 1) {
            CHECK(v.pos.z > 420);
            CHECK(storto < 0.20);
        } else CHECK(v.pos.z < 420);
        CHECK(v.motore_n(1).giri < 0.75 * v.motore_n(1).giri0);     // gira al vento, non tira
        CHECK(v.motore_n(2).giri > 0.75 * v.motore_n(2).giri0);
        CHECK(v.motori_buoni() == 3 - fermi);
        CHECK_FALSE((v.motore_n(1).grippato || v.motore_n(1).biella));       // è spento, non rotto
    }
}

TEST_CASE("trimotore: finche l'elica gira il motore si riprende; quando si e fermata, in volo non riparte") {
    for (double pausa : {1.0, 60.0}) {
        Scena z(6);
        const int k = in_quota(z, 1500);
        Automatico p;
        p.quota = 1500, p.prua = 0.4, p.velocita = 32;
        bool chiuso = false;
        auto vola = [&](Scena& s) { auto& x = s.corpi[S(k)]; x.comandi = p.comanda(x), x.comandi.escluso = {false, chiuso, false}; };
        z.avanza(5, vola);
        chiuso = true, z.avanza(pausa, vola);
        chiuso = false, z.avanza(12, vola);
        CAPTURE(pausa);
        CHECK((z.corpi[S(k)].motore_n(1).giri > 0.75 * z.corpi[S(k)].motore_n(1).giri0) == (pausa < 5));
    }
}

TEST_CASE("trimotore: a un motore in fiamme si chiude la benzina, e agli altri no") {
    Scena z(7);
    const int k = in_quota(z, 1200);
    Automatico p;
    p.quota = 1200, p.prua = 0.4, p.velocita = 32;
    auto vola = [&](Scena& s) {
        auto& v = s.corpi[S(k)];
        Comandi c = p.comanda(v);
        c.gas = v.comandi.gas, c.escluso = v.comandi.escluso, v.comandi = c;
    };
    z.avanza(3, vola);
    z.corpi[S(k)].incendia(z.corpi[S(k)].parte_motore(1), 0.4);
    z.avanza(12, vola);
    const auto& c = z.corpi[S(k)].comandi;
    CHECK(c.escluso[1]);
    CHECK_FALSE(c.escluso[0]);
    CHECK_FALSE(c.escluso[2]);
}

TEST_CASE("trimotore: a prua si siede in crociera e ci si alza per sparare") {
    Scena z(9);
    const int k = in_quota(z, 1200);
    auto& v = z.corpi[S(k)];
    const int petto = v.id.toraci[1];
    REQUIRE(petto >= 0);
    auto arma = [&](int posto) -> const Arma& { return *std::find_if(v.armi.begin(), v.armi.end(), [&](const Arma& m) { return m.mobile && m.posto == posto; }); };
    Automatico p;
    p.quota = 1200, p.prua = 0.4, p.velocita = 32;
    bool su = false, prua = false, poppa = false;
    auto vola = [&](Scena& s) {
        auto& x = s.corpi[S(k)];
        x.comandi = p.comanda(x), x.in_piedi = su, x.comandi.mira = {1, 0, 0.1}, x.comandi.mira_poppa = {-1, 0, 0.3}, x.comandi.fuoco_dietro = prua, x.comandi.fuoco_poppa = poppa;
    };
    z.avanza(2, vola);
    CHECK(v.ritto < 0.05);
    const double seduto = v.parti[S(petto)].cg.z;
    const int c0 = arma(1).colpi, d0 = arma(2).colpi;
    prua = true, z.avanza(1, vola);
    CHECK(arma(1).colpi == c0);                       // da seduto l'arma non si prende
    su = true, z.avanza(3, vola);
    CHECK(v.ritto > 0.95);
    CHECK(v.parti[S(petto)].cg.z - seduto == doctest::Approx(0.55).epsilon(0.05));
    CHECK(arma(1).colpi < c0);
    CHECK(arma(2).colpi == d0);                       // ognuno la sua
    const int c1 = arma(1).colpi;
    prua = false, poppa = true, z.avanza(2, vola);
    CHECK(arma(1).colpi >= c1 - 1);
    CHECK(arma(2).colpi < d0);
}

TEST_CASE("trimotore: se il primo pilota non c'e piu, guida il secondo") {
    Scena z(11);
    const int k = in_quota(z, 1000);
    auto& v = z.corpi[S(k)];
    CHECK(v.chi_guida() == 0);
    v.pilota.vivo = false, v.pilota.coscienza = 0;
    CHECK(v.chi_guida() == 3);
    CHECK(v.comandabile());
    Automatico p;
    p.quota = 1000, p.prua = 0.4, p.velocita = 32;
    z.avanza(60, [&](Scena& s) { s.corpi[S(k)].comandi = p.comanda(s.corpi[S(k)]); });
    CHECK(std::abs(z.corpi[S(k)].pos.z - 1000) < 80);
    v.uomo(3).vivo = false, v.uomo(3).coscienza = 0;
    CHECK_FALSE(v.comandabile());
}

TEST_CASE("trimotore: chi gioca passa per i tre posti e comanda un motore alla volta") {
    Volo g(4);
    g.sortita(Ordine::scrivi(Compito::bombardamento, 4, 0, 0, false, 1, giorno_di(1918, 6, 21), 10));
    Tasti t;
    auto passa = [&](double s) { for (int i = 0; i < s * 60; ++i) g.avanza(1 / 60.0, t); };
    CHECK(g.posto() == 0);
    g.quale_motore();
    CHECK(g.motore_scelto() == 1);                    // da sinistra a destra
    const double insieme = g.manetta();
    t.manetta = -1, passa(1), t.manetta = 0;
    CHECK(g.manetta() == doctest::Approx(insieme));
    CHECK(g.mio().comandi.gas[1] < 0.4);
    CHECK(g.mio().comandi.gas[0] == doctest::Approx(1));
    CHECK(g.mio().motore_n(1).giri < g.mio().motore_n(2).giri);
    g.quale_motore(), g.quale_motore();
    CHECK(g.motore_scelto() == 2);
    t.taglia = true, passa(0.5), t.taglia = false, passa(0.2);
    CHECK(g.mio().comandi.escluso[2]);
    CHECK_FALSE(g.mio().comandi.escluso[0]);
    CHECK(g.mio().comandi.contatto);
    t.taglia = true, passa(0.1), t.taglia = false, passa(0.1);
    CHECK_FALSE(g.mio().comandi.escluso[2]);          // la seconda volta lo ridà
    g.quale_motore();
    CHECK(g.motore_scelto() == -1);
    // --- i posti
    g.cambia_posto();
    CHECK(g.posto() == 1);
    passa(2);
    CHECK(g.mio().ritto > 0.9);
    g.china();
    CHECK(g.chinato());
    g.cambia_posto();
    CHECK(g.posto() == 2);
    CHECK_FALSE(g.chinato());
    const auto& io = g.mio();
    const auto poppa = std::find_if(io.armi.begin(), io.armi.end(), [](const Arma& m) { return m.posto == 2 && m.mobile; });
    const int c0 = poppa->colpi;
    t.fuoco = true, passa(1.5), t.fuoco = false;
    CHECK(poppa->colpi < c0);
    g.cambia_posto();
    CHECK(g.posto() == 0);
    // --- si sentono tre motori, ognuno per conto suo
    g.guarda(2), passa(0.5);
    std::set<int> voci;
    for (const auto& m : g.suono().motori) voci.insert(m.chi);
    CHECK(voci.size() == 3);
}

TEST_CASE("trimotore: a Padova i motori partono uno dopo l'altro, e poi si decolla") {
    Volo g(4);
    g.sortita(Ordine::scrivi(Compito::bombardamento, 4, 0, 0, true, 2, giorno_di(1918, 6, 21), 10));
    g.automatico();
    Tasti t;
    double via[3]{-1, -1, -1}, su = -1;
    for (int i = 0; i < 60 * 420 && su < 0; ++i) {
        g.avanza(1 / 60.0, t);
        const auto& v = g.mio();
        for (int n = 0; n < 3; ++n) if (via[n] < 0 && v.motore_n(n).giri > 30) via[n] = g.scena().t;
        if (!v.a_terra && v.pos.z > 15) su = g.scena().t;
    }
    CAPTURE(via[0]);
    CAPTURE(via[1]);
    CAPTURE(via[2]);
    CHECK(via[0] > 0);
    CHECK(via[1] > via[0] + 2);
    CHECK(via[2] > via[1] + 2);
    CHECK(su > via[2]);
    CHECK(g.mio().pezzi_attivi() == g.mio().parti.size());
}

TEST_CASE("trimotore: la cabina si disegna anche girando la testa, coi buchi e coi feriti") {
    Volo g(4);
    g.sortita(Ordine::scrivi(Compito::bombardamento, 4, 0, 0, false, 1, giorno_di(1918, 6, 21), 10));
    Tela q;
    Pittore p(q, Tavolozza::piave());
    Tasti t;
    g.guarda(2);
    std::set<std::vector<std::uint8_t>> viste;
    for (double x : {0.0, 0.5, -0.5, 1.0, -1.0}) {
        t.guarda_x = x;
        for (int i = 0; i < 60; ++i) g.avanza(1 / 60.0, t);
        g.disegna(p);
        viste.insert(std::vector<std::uint8_t>(q.dati(), q.dati() + 960 * 540));
    }
    CHECK(viste.size() == 5);
    for (std::size_t k = 0; k < g.mio_().quadro_rotto.size(); ++k) g.mio_().quadro_rotto[k] = true;
    g.mio_().uomo(3).vivo = false, g.mio_().uomo(3).coscienza = 0;
    t.guarda_x = 0, g.avanza(1 / 60.0, t), g.disegna(p);
}

TEST_CASE("trimotore: l'albo sa chi era a bordo, e che cosa ne e stato") {
    Fronte f(1918);
    const Ordine o = Ordine::scrivi(Compito::bombardamento, 4, DEL_GIORNO, 0, false, 11, giorno_di(1918, 5, 20), 10);
    f.porta(o.giorno, o.solare());
    Sortita s(o);
    s.fronte = &f;
    auto z = s.apri();
    for (int i = 0; i < 600; ++i) z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); }), s.passo(*z, 1 / 60.0);
    auto trova = [&](const char* chi) {
        for (const auto& r : s.nomi(s.racconta(*z))) if (r.rfind(chi, 0) == 0) return r;
        return std::string();
    };
    const std::string primo = trova("Osservatore: "), secondo = trova("Secondo pilota: ");
    CHECK_FALSE(primo.empty());
    CHECK_FALSE(secondo.empty());
    CHECK(primo.substr(primo.find(':')) != secondo.substr(secondo.find(':')));
    // il secondo pilota muore: la perdita va al suo nome, e non a quello degli altri
    z->corpi[0].uomo(3).vivo = false;
    z->corpi[0].pos.z = 1, z->corpi[0].a_terra = true;
    int morti = 0;
    for (const auto& v : s.racconta(*z).voci) {
        if (v.che != Cenno::Che::cade) continue;
        ++morti;
        REQUIRE(f.persona(v.chi));
        CHECK(secondo.find(f.persona(v.chi)->firma()) != std::string::npos);
    }
    CHECK(morti == 1);
}
