// I pezzi delle batterie: quali sono, quanto tirano, come sparano e quando tacciono.

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& id) { return Scheda::carica(std::string(KOTS_DATI) + "/aerei/" + id + ".toml"); }
Retrovia* batteria_nostra(Scena& z) {
    for (auto& r : z.retrovie) if (r.tipo == Retro::batteria && !r.finta) { if (!r.montata) r.monta(Teatro::piave(), z.campagna); return &r; }
    return nullptr;
}
}  // namespace

TEST_CASE("pezzi: ognuno dalla sua parte, i pesanti sono uno su quattro o poco più, il nome li dice") {
    Scena z(3);
    z.ambienta(Teatro::piave()), z.popola(giorno_di(1918, 6, 21));
    std::map<Pezzo, int> n;
    int vere = 0, pesanti = 0;
    for (const auto& r : z.retrovie) {
        if (r.tipo != Retro::batteria || r.finta) continue;
        const Pezzo p = pezzo_di(r.nostra, r.quanti, r.seme);
        ++n[p], ++vere, pesanti += bocca_di(p).pesante;
        CHECK((p == Pezzo::c75_06 || p == Pezzo::c75_11 || p == Pezzo::c149_35) == r.nostra);
        CHECK(r.nome().find(bocca_di(p).nome) != std::string::npos);
        if (bocca_di(p).pesante) CHECK(r.quanti == 4);
    }
    MESSAGE("batterie " << vere << ", pesanti " << pesanti);
    REQUIRE(vere > 60);
    CHECK(n.size() == 6);
    CHECK(pesanti > vere * 0.12);
    CHECK(pesanti < vere * 0.42);
}

TEST_CASE("pezzi: chi si vede in piazzola è lo stesso che tira nella guerra") {
    const int g = giorno_di(1918, 6, 10);
    Fronte f(1918);
    f.porta(g, 10);
    int viste = 0;
    for (const auto& r : f.retrovie(g)) {
        if (r.tipo != Retro::batteria) continue;
        const Postazione* b = f.terra().trova(r.chi);
        if (!b) continue;
        CHECK(b->media == bocca_di(pezzo_di(r.nostra, r.quanti, r.seme)).pesante);
        ++viste;
    }
    CHECK(viste > 60);
}

TEST_CASE("pezzi: la vampa esce dalla volata, il pezzo rincula e torna, il 149 ci mette di più") {
    Scena z(5);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno()), z.popola(giorno_di(1918, 6, 21));
    Retrovia* r = batteria_nostra(z);
    REQUIRE(r);
    z.metti(Velivolo::costruisci(leggi("spad7"), 3), r->p + V3{600, 0, 900}, 0, 45);
    r->spara_a = 0.2;
    bool visto = false;
    for (int i = 0; i < 400 && !visto; ++i) {
        const std::size_t prima = z.botti.size();
        z.avanza(1.0 / 60);
        for (std::size_t q = prima; q < z.botti.size(); ++q)
            for (const auto& c : r->cose) if (c.tipo == Arredo::piazzola && norma(z.botti[q].p - c.volata()) < 0.01) {
                visto = true;
                CHECK(c.rinculo > 0.9);
                CHECK(c.volata().z - c.pos.z > 1.0);
            }
    }
    REQUIRE(visto);
    auto quanto = [&](Pezzo p) { for (auto& c : r->cose) if (c.tipo == Arredo::piazzola) { c.pezzo = p, c.rinculo = 1, r->spara_a = 1e9; double s = 0; while (c.rinculo > 0 && s < 10) z.avanza(1.0 / 60), s += 1.0 / 60; return s; } return 0.0; };
    const double corto = quanto(Pezzo::c75_06), lungo = quanto(Pezzo::c149_35);
    CHECK(corto > 0.5);
    CHECK(corto < 1.4);
    CHECK(lungo > corto * 2.5);
}

TEST_CASE("pezzi: una bomba vicina manda i serventi al ricovero, e per un po' il pezzo tace") {
    Scena z(5);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno()), z.popola(giorno_di(1918, 6, 21));
    Retrovia* r = batteria_nostra(z);
    REQUIRE(r);
    Cosa* c = nullptr;
    for (auto& k : r->cose) if (k.tipo == Arredo::piazzola) { c = &k; break; }
    REQUIRE(c);
    z.granata(c->pos + V3{0, 24, 0}, 5.0), z.avanza(0.1);
    CHECK(c->rotta < 0.6);
    CHECK(c->paura > 20);
    Cosa* lontana = nullptr;
    for (auto& k : r->cose) if (k.tipo == Arredo::piazzola && norma(k.pos - c->pos) > 75) lontana = &k;
    if (lontana) CHECK(lontana->paura == 0);
}
