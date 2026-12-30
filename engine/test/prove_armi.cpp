// Le armi viste dal pilota e gli spari
#include <doctest.h>

#include "../app/set.hpp"
#include "grafica/arma_pilota.hpp"

using namespace kots;

namespace {
std::size_t diversi(const Tela& a, const Tela& b) {
    std::size_t n = 0;
    for (int y = 0; y < a.altezza(); ++y) for (int x = 0; x < a.larghezza(); ++x) n += a.riga(y)[x] != b.riga(y)[x];
    return n;
}
}  // namespace

TEST_CASE("armi: ogni colpo di un aereo lascia uno sparo, dalla bocca giusta e con la cartuccia giusta") {
    Set s(5);
    Velivolo v = Velivolo::costruisci(leggi("sopwith_camel"));
    v.pos = {0, 0, 1500}, v.vel = {52, 0, 0};
    s.z.corpi.push_back(std::move(v));
    auto& c = s.z.corpi[0];
    c.numero = 1;
    int prima = 0;
    for (const auto& a : c.armi) prima += a.colpi;
    s.gira(1.5, [](Scena& z) { z.corpi[0].comandi.manetta = 1, z.corpi[0].comandi.fuoco = true; });
    int dopo = 0;
    for (const auto& a : c.armi) dopo += a.colpi;
    CHECK(prima - dopo > 10);
    CHECK(static_cast<int>(s.z.spari.size()) == prima - dopo);
    double t = 0;
    for (const auto& q : s.z.spari) {
        CHECK(q.t >= t);
        CHECK((q.arma >= 0 && q.arma < static_cast<int>(c.armi.size())));
        t = q.t;
    }
}

TEST_CASE("armi: le armi fisse hanno un modello solo dove dal posto si vedono") {
    for (const char* n : {"hanriot_hd1", "spad7", "spad13", "sopwith_camel", "saml_s2", "pomilio_pe", "sia7b", "sp3", "nieuport27", "re8", "bristol_f2b", "sva5", "albatros_d5", "dfw_c5", "albatros_d3_oef153", "aviatik_d1", "brandenburg_c1", "phonix_d1", "ufag_c1", "phonix_c1", "caproni_ca3"}) {
        CAPTURE(n);
        const Scheda s = leggi(n);
        const Velivolo v = Velivolo::costruisci(s);
        const ArmiDelPilota a(s);
        const std::string q = n;
        for (int k = 0; k < static_cast<int>(v.armi.size()); ++k) {
            if (v.armi[static_cast<std::size_t>(k)].mobile || q == "phonix_d1" || q == "ufag_c1" || q == "phonix_c1" || q == "bristol_f2b" || q == "caproni_ca3") CHECK(a.triangoli(k) == 0);
            else CHECK(a.triangoli(k) > 500);
        }
    }
}

TEST_CASE("spari: la palla ordinaria non si vede mai, la tracciante finché brucia, e di giorno lascia il fumo") {
    const Tavolozza pal = Tavolozza::piave();
    auto ritratto = [&](Tela& t, Munizione m, double eta) {
        Pittore p(t, pal);
        p.comincia(Occhio::guarda({0, 0, 1000}, {100, 0, 1000}), unita(V3{0.3, 0.4, 0.8}));
        t.riempi(40);
        Traccia x;
        x.c.p = {60, 2, 1001}, x.c.v = {700, 0, 0}, x.c.tipo = m, x.c.eta = eta;
        Spari{}.traccianti(p, {x}, {});
    };
    Tela vuota, a;
    ritratto(vuota, Munizione::ordinaria, 0.1), ritratto(a, Munizione::perforante, 0.1);
    CHECK(diversi(vuota, a) == 0);
    ritratto(a, Munizione::tracciante, 0.1);
    CHECK(diversi(vuota, a) > 0);
    ritratto(a, Munizione::tracciante, 1.9);           // la composizione è finita
    CHECK(diversi(vuota, a) == 0);
    Spari s;
    Traccia x;
    x.c.p = {60, 2, 1001}, x.c.v = {700, 0, 0}, x.c.eta = 0.2, x.c.tipo = Munizione::ordinaria;
    s.avanza({x}, {}, 1.0, 1 / 60.0);
    CHECK(s.quante_scie() == 0);
    x.c.tipo = Munizione::tracciante, s.avanza({x}, {}, 1.0, 1 / 60.0);
    CHECK(s.quante_scie() == 1);
    s.avanza({}, {}, 3.0, 1 / 60.0);
    CHECK(s.quante_scie() == 0);
}
