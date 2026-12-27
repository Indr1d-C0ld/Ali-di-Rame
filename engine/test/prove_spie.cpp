#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
double piano(V3 a, V3 b) { return std::hypot(a.x - b.x, a.y - b.y); }
Meteo col_vento(double vx, double vy) {
    Meteo m = Meteo::sereno();
    m.vento = {vx, vy, 0};
    return m;
}
// l'aereo già sull'ultimo tratto, col motore al minimo e il prato davanti
void in_finale(Sortita& s, Scena& z) {
    auto& v = z.corpi[0];
    const double p = s.prato(0).prua();
    const V3 av{std::cos(p), std::sin(p), 0};
    v.pos = s.ordine.meta - av * 1750 + V3{0, 0, 168}, v.vel = av * 31, v.q = Quat::assetto(p, 0.02, 0), v.w = {};
    s.tappa = s.ordine.lavoro;
}
}  // namespace

TEST_CASE("lanci: la seta frena, il vento porta, la carta va dove vuole lui") {
    const Suolo prato{};
    for (double q : {200.0, 600.0}) {
        CAPTURE(q);
        Lancio u;
        u.p = {0, 0, q}, u.v = {34, 0, 0};
        const Lancio parte = u;
        double t = 0;
        for (; !u.a_terra() && t < 400; t += 1 / 120.0) u.passo(1 / 120.0, col_vento(0, 4), prato);
        CHECK(u.intero());
        CHECK(u.botta > 4.8);
        CHECK(u.botta < 6.2);
        CHECK(t > (q - 45) / 6.2);
        CHECK(u.p.y > 0.5 * 4 * (t - 6) * 0.6);                    // portato dal vento
        CHECK(piano(dove_cade(parte, col_vento(0, 4), prato), u.p) < 3);        // il conto di chi mira è lo stesso
    }
    Lancio fermo;
    fermo.p = {0, 0, 500}, fermo.v = {34, 0, 0};
    CHECK(dove_cade(fermo, col_vento(0, 0), prato).x < 90);         // la corsa dell'aereo si perde subito
    Lancio basso;
    basso.p = {0, 0, 20}, basso.v = {34, 0, 0};
    for (int i = 0; i < 4000 && !basso.a_terra(); ++i) basso.passo(1 / 120.0, col_vento(0, 0), prato);
    CHECK_FALSE(basso.intero());                                    // la seta non ha fatto in tempo
    Manifestini m;
    m.p = {0, 0, 400};
    double t = 0;
    for (; m.giu_da < 0 && t < 900; t += 0.1) m.passo(0.1, col_vento(5, 0), prato);
    CHECK(t == doctest::Approx(400 / CADE_UN_FOGLIO).epsilon(0.02));
    CHECK(m.p.x > 1200);
    CHECK(m.largo > 30);
    CHECK(m.largo < 90);
}

TEST_CASE("spie: gli ordini mandano dove si può andare, e quando si può") {
    const Teatro& te = Teatro::piave();
    for (int c = static_cast<int>(Compito::agente); c <= static_cast<int>(Compito::volantini); ++c)
        for (std::uint64_t s = 1; s <= 12; ++s) {
            CAPTURE(c);
            CAPTURE(s);
            const Compito k = static_cast<Compito>(c);
            const Ordine o = Ordine::scrivi(k, 2, DEL_GIORNO, 0, true, s);
            REQUIRE(o.compito == k);
            CHECK_FALSE(te.nostra(o.meta.x, o.meta.y));
            const Meteo m = o.cielo(o.solare());
            if (di_notte(k)) CHECK(m.buio() > 0.6);
            else CHECK(m.buio() < 0.3);
            if (di_notte(k)) CHECK(m.lunare() > 0.25);
            if (per_le_spie(k)) CHECK(o.giorno >= giorno_di(1918, 5, 20));
            if (k == Compito::agente) {
                CHECK(piano(o.meta, o.meta_b) > 1400);
                for (int i = 0; i < 2; ++i) {                       // quattrocento metri d'erba, senza niente in mezzo
                    const V3 p = i ? o.meta_b : o.meta;
                    const double a = i ? o.corsa_b : o.corsa;
                    for (double u = -200; u <= 200; u += 25) CHECK(te.terreno(p.x + u * std::cos(a), p.y + u * std::sin(a)) == Terreno::prato);
                }
            }
            if (k == Compito::segnali) {
                CHECK(o.teli_a - o.teli_da == doctest::Approx(0.5));
                CHECK(o.teli_da > o.solare());
            }
        }
    CHECK_FALSE(adatto(Compito::agente, 3));                        // dall'altra parte non ne sappiamo niente: non si inventa
    CHECK(adatto(Compito::volantini, 1));
}

TEST_CASE("spie: si atterra, scende, volta la coda, e l'aereo riparte da dove è venuto") {
    Sortita s(Ordine::scrivi(Compito::agente, 2, DEL_GIORNO, 0, false, 1));
    const auto z = s.apri();
    REQUIRE(s.agente == Sortita::Agente::a_bordo);
    in_finale(s, *z);
    const double pieno = z->corpi[0].massa(), arrivo = s.prato(0).prua();
    double sceso = -1, fine = 0, vuoto = 0, prua = 0;
    while (z->t < 420 && !(sceso > 0 && z->corpi[0].pos.z > 60)) {
        z->avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = s.da_solo(x), s.comanda(x); });
        s.passo(*z, 1 / 60.0);
        const auto& v = z->corpi[0];
        if (sceso < 0 && s.agente == Sortita::Agente::scende) sceso = z->t, vuoto = v.massa();
        if (s.agente == Sortita::Agente::saluta) prua = assetto_di(v.q).prua, fine = z->t;
        CAPTURE(z->t);
        CAPTURE(v.pos.z);
        CAPTURE(norma(v.vel));
        CAPTURE(static_cast<int>(s.agente));
        CAPTURE(s.dice);
        CAPTURE(v.pezzi_attivi());
        REQUIRE_FALSE(s.finita(*z));
    }
    REQUIRE(sceso > 0);
    CHECK(pieno - vuoto > 60);                                      // ottanta chili in meno
    CHECK(s.quale_prato() == 0);
    CHECK(std::abs(std::remainder(prua - arrivo - PI, 2 * PI)) < 0.35);      // la coda è voltata
    CHECK(fine - sceso < 90);
    CHECK(s.agente == Sortita::Agente::al_sicuro);
    CHECK(s.compiuto());
    CHECK(s.a_casa);
    CHECK(z->corpi[0].pezzi_attivi() > 85);
    CHECK_FALSE(z->corpi[0].osservatore.presente);
    const auto& u = z->uomini.back();
    CHECK(u.divisa == Divisa::borghese);
    CHECK(u.corpo.vivo);
}

TEST_CASE("spie: chi indugia sul prato con l'allarme dato finisce preso") {
    Sortita s(Ordine::scrivi(Compito::agente, 2, DEL_GIORNO, 0, false, 1));
    const auto z = s.apri();
    in_finale(s, *z);
    double giu = -1;
    while (z->t < 520 && !s.finita(*z)) {
        z->avanza(1 / 60.0, [&](Scena& x) {
            x.corpi[0].comandi = s.da_solo(x);
            if (s.agente != Sortita::Agente::a_bordo) x.corpi[0].comandi.manetta = 0.03;      // fermo lì, col motore al minimo
            s.comanda(x);
        });
        s.passo(*z, 1 / 60.0);
        if (giu < 0 && s.agente != Sortita::Agente::a_bordo) giu = z->t, s.allarme = 5;
    }
    REQUIRE(giu > 0);
    CHECK(s.finita(*z));
    CHECK(z->t - giu > 25);
    CHECK(z->t - giu < 200);
    const auto e = s.esito(*z);
    CHECK(e.perso);
    CHECK(std::any_of(s.fatti.begin(), s.fatti.end(), [](const Fatto& f) { return f.titolo == "Arriva una pattuglia"; }));
}

TEST_CASE("spie: la botola può non scattare al primo strappo, e chi scende tocca terra vicino") {
    int inceppate = 0;
    for (std::uint64_t seme = 1; seme <= 4; ++seme) {
        CAPTURE(seme);
        Sortita s(Ordine::scrivi(Compito::paracadute, 2, DEL_GIORNO, 0, false, seme));
        const auto z = s.apri();
        auto& v = z->corpi[0];
        s.tappa = s.ordine.lavoro;
        v.pos = s.ordine.meta - V3{900, 0, 0} + V3{0, 0, 520}, v.vel = {34, 0, 0}, v.q = Quat::assetto(0, 0.02, 0);
        int tirate = 0;
        std::string detto;
        while (z->t < 260 && s.agente != Sortita::Agente::al_sicuro) {
            z->avanza(1 / 60.0, [&](Scena& x) {
                auto& io = x.corpi[0];
                io.comandi = s.da_solo(x);
                s.comanda(x);
            });
            s.passo(*z, 1 / 60.0);
            if (s.dice.find("non scatta") != std::string::npos) ++tirate;
            s.dice.clear();
        }
        inceppate += tirate > 0;
        CHECK(tirate <= 1);
        CHECK(s.agente == Sortita::Agente::al_sicuro);
        CHECK(s.compiuto());
        REQUIRE(z->lanci.size() == 1);
        CHECK(piano(z->lanci[0].p, s.ordine.meta) < 700);
    }
    CHECK(inceppate >= 1);
    CHECK(inceppate <= 3);
}

TEST_CASE("spie: i teli stanno sul prato solo nella loro mezz'ora") {
    Sortita s(Ordine::scrivi(Compito::segnali, 2, DEL_GIORNO, 0, false, 2));
    const auto z = s.apri();
    auto passa = [&](double ora) {
        z->orologio.ora += ora - z->ora();
        s.passo(*z, 1 / 60.0);
        return z->teli.size();
    };
    CHECK(passa(s.ordine.teli_da - 0.1) == 0);
    CHECK(passa(s.ordine.teli_da + 0.1) == 6);
    CHECK(passa(s.ordine.teli_a - 0.05) == 6);
    CHECK(passa(s.ordine.teli_a + 0.05) == 0);
}

TEST_CASE("spie: chi è di là resta di là per settimane, e si può rifornire") {
    Fronte f(1918);
    const int g = giorno_di(1918, 6, 5);
    using C = Cenno::Che;
    f.fatti.push_back({g, 0.5, {{C::informatore, VOI_ALLEATI, 1, 1, {}, 40}}});
    CHECK(f.rete(g - 1).uomini == 0);
    CHECK(f.rete(g).uomini == 1);
    CHECK(f.rete(g + 17).uomini == 1);
    CHECK(f.rete(g + 90).uomini == 0);
    CHECK(f.rete(g + 90).presi == 1);
    int fino = 0;
    for (int d = 0; d < 90; ++d) fino += f.rete(g + d).uomini;
    f.fatti.push_back({g + 10, 0.5, {{C::rifornito, VOI_ALLEATI, -1, 2, {}, 40}}});
    int dopo = 0;
    for (int d = 0; d < 110; ++d) dopo += f.rete(g + d).uomini;
    CHECK(dopo == fino + 14);
    f.fatti.push_back({g + 12, 0.5, {{C::informatore, VOI_ALLEATI, 0, 0, {}, 40}}});       // questo l'hanno preso subito
    CHECK(f.rete(g + 13).uomini == 1);
}
