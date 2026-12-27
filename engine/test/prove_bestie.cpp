// Cavalli, muli, cucine: dove stanno, e che cosa fanno quando arriva una bomba o un aereo basso.

#include <doctest.h>

#include <algorithm>
#include <cmath>

#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
int quante(const Retrovia& r, Arredo t) { return static_cast<int>(std::count_if(r.cose.begin(), r.cose.end(), [&](const Cosa& c) { return c.tipo == t; })); }
struct Rettifilo {                        // una colonna di sei carri su un rettifilo fuori dai paesi, già in marcia
    Scena z{11};
    explicit Rettifilo(std::uint64_t seme = 11) : z(seme) {
        const auto& te = Teatro::piave();
        z.ambienta(te), z.tempo_che_fa(Meteo::sereno());
        for (const auto& s : te.strade)
            for (std::size_t i = 0; i + 1 < s.n.size(); ++i) {
                const V3 a{s.n[i].x, s.n[i].y, 0}, b{s.n[i + 1].x, s.n[i + 1].y, 0};
                if (norma(b - a) < 700 || std::abs(te.dal_fronte(a.x, a.y)) < 4000) continue;
                Convoglio c;
                c.via = {a, b}, c.nostra = false, c.vel = 1.25, c.carri = 6, c.parte = z.ora() - 300 / c.vel / 3600;
                z.guerra({}, {c}), z.avanza(0.05);
                return;
            }
    }
    Retrovia& fila() { return z.retrovie.back(); }
    void passa(double s) { z.avanza(s); }
};
}  // namespace

TEST_CASE("bestie: i parchi e gli accampamenti hanno le loro file di cavalli e la cucina, le batterie no") {
    Scena z(3);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno()), z.popola(giorno_di(1918, 6, 21));
    int parchi = 0, coi_cavalli = 0, campi = 0, con_cucina = 0;
    for (auto& r : z.retrovie) {
        if (parchi > 25 && campi > 25) break;
        if (r.tipo != Retro::parco && r.tipo != Retro::accampamento && r.tipo != Retro::batteria) continue;
        r.monta(Teatro::piave(), z.campagna);
        if (r.tipo == Retro::batteria) { CHECK(quante(r, Arredo::filare) == 0); continue; }
        if (r.tipo == Retro::parco) ++parchi, coi_cavalli += quante(r, Arredo::filare) > 0;
        else ++campi, con_cucina += quante(r, Arredo::cucina) > 0;
        for (const auto& c : r.cose) if (c.bestie()) CHECK(Teatro::piave().qui(c.pos.x, c.pos.y).strada > 3);
    }
    CAPTURE(parchi); CAPTURE(coi_cavalli); CAPTURE(campi); CAPTURE(con_cucina);
    REQUIRE((parchi > 10 && campi > 10));
    CHECK(coi_cavalli > 0.8 * parchi);
    CHECK(con_cucina > 0.7 * campi);
}

TEST_CASE("bestie: una bomba vicina ferma la colonna, che poi riparte") {
    Rettifilo s;
    REQUIRE(!s.z.retrovie.empty());
    REQUIRE(s.fila().montata);
    const V3 prima = s.fila().cose[0].pos;
    s.passa(10);
    CHECK(norma(s.fila().cose[0].pos - prima) == doctest::Approx(12.5).epsilon(0.05));
    s.z.granata(s.fila().cose[0].pos + s.fila().cose[0].fianco() * 30.0, 1.0), s.passa(0.1);
    CHECK(s.fila().cose[0].paura > 10);
    s.passa(3);
    const V3 ferma = s.fila().cose[0].pos;
    s.passa(5);
    if (s.fila().cose[0].rotta < 0.6) CHECK(norma(s.fila().cose[0].pos - ferma) < 0.8);
    s.passa(60);
    for (const auto& c : s.fila().cose) CHECK(c.paura == 0);
    const V3 poi = s.fila().cose[0].pos;
    s.passa(10);
    if (s.fila().cose[0].rotta < 0.6) CHECK(norma(s.fila().cose[0].pos - poi) > 11);
}

TEST_CASE("bestie: chi si impunta non viene attraversato da chi segue") {
    Rettifilo s;
    s.z.granata(s.fila().cose[0].pos + s.fila().cose[0].fianco() * 25.0, 0.3);
    for (int k = 0; k < 40; ++k) {
        s.passa(1);
        const auto& v = s.fila().cose;
        for (std::size_t i = 0; i + 1 < v.size(); ++i) CHECK(norma(v[i].pos - v[i + 1].pos) > 3.0);
    }
}

TEST_CASE("bestie: un carro su dodici finisce nel fosso, e gli altri restano sani") {
    int carri = 0, fossi = 0;
    for (std::uint64_t k = 1; k <= 60; ++k) {
        Rettifilo s(k * 7);
        auto& f = s.fila();
        Casuale dado(k);
        for (std::size_t i = 0; i < f.cose.size(); ++i) if (f.cose[i].tipo == Arredo::traino) ++carri, fossi += f.spaventa(i, 10, dado);
        for (std::size_t i = 0; i < f.cose.size(); ++i) CHECK_FALSE(f.spaventa(i, 10, dado));      // già spaventata: non si tira a sorte due volte
        CHECK(f.fuori() == static_cast<int>(std::count_if(f.cose.begin(), f.cose.end(), [](const Cosa& c) { return c.rotta > 0.6; })));
    }
    CAPTURE(fossi);
    CHECK(carri == 360);
    CHECK((fossi > 14 && fossi < 50));
}
