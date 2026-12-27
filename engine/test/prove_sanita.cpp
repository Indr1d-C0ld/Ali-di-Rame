// La sanità: gli ospedali dietro il fronte, l'ambulanza della colonna, e che cosa succede a chi spara sulla croce rossa

#include <doctest.h>

#include <algorithm>
#include <cmath>

#include "nucleo/clima.hpp"
#include "nucleo/retrovie.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
const Teatro& te() { return Teatro::piave(); }
void colpisci(Scena& z, V3 a, int chi, int quanti) {
    for (int i = 0; i < quanti; ++i) {
        const V3 da = a + V3{-40, 12, 30};
        Traccia t;
        t.c.p = da, t.c.v = unita(a + V3{0.15 * i, 0, 0} - da) * 700, t.vita = 1, t.tiratore = chi;
        z.colpi.push_back(t), z.avanza(0.12);
    }
}
}  // namespace

TEST_CASE("sanità: gli ospedali stanno lontano dalla linea, dalla loro parte, sgombri, e non si spostano") {
    const auto a = retrovie_del(te(), giorno_di(1918, 5, 1)), b = retrovie_del(te(), giorno_di(1918, 9, 20));
    std::vector<const Retrovia*> x, y;
    for (const auto& r : a) if (r.tipo == Retro::ospedale) x.push_back(&r);
    for (const auto& r : b) if (r.tipo == Retro::ospedale) y.push_back(&r);
    REQUIRE(x.size() >= 6);
    CHECK(std::count_if(x.begin(), x.end(), [](const Retrovia* r) { return r->nostra; }) >= 3);
    CHECK(std::count_if(x.begin(), x.end(), [](const Retrovia* r) { return !r->nostra; }) >= 3);
    for (const auto* r : x) {
        CAPTURE(r->nome());
        CHECK(te().nostra(r->p.x, r->p.y) == r->nostra);
        CHECK(std::abs(te().dal_fronte(r->p.x, r->p.y)) > 4000);
        CHECK(te().terreno(r->p.x, r->p.y) != Terreno::acqua);
        for (const auto& q : a) if (&q != r) CHECK(std::hypot(q.p.x - r->p.x, q.p.y - r->p.y) > q.raggio + 60);
    }
    int fermi = 0;
    for (const auto* r : x) fermi += std::any_of(y.begin(), y.end(), [&](const Retrovia* q) { return norma(q->p - r->p) < 400; });
    CHECK(fermi >= static_cast<int>(x.size()) - 3);           // si scansano solo se gli arriva addosso qualcun altro
    CHECK(std::any_of(x.begin(), x.end(), [](const Retrovia* r) { return r->numero == 184; }));
}

TEST_CASE("sanità: l'ospedale montato ha la villa, le corsie con la croce e nessuna cosa dentro un'altra") {
    Scena z(4);
    z.ambienta(te()), z.dal_calendario(giorno_di(1918, 6, 21), 9.0), z.popola(giorno_di(1918, 6, 21));
    for (auto& r : z.retrovie) {
        if (r.tipo != Retro::ospedale) continue;
        CAPTURE(r.nome());
        r.monta(te(), z.campagna);
        int corsie = 0;
        for (const auto& c : r.cose) { corsie += c.tipo == Arredo::corsia; CHECK(c.croce == (r.nostra ? 1 : 2)); }
        CHECK(corsie >= 3);
        CHECK(std::any_of(r.cose.begin(), r.cose.end(), [](const Cosa& c) { return c.tipo == Arredo::pennone; }));
        for (std::size_t i = 0; i < r.cose.size(); ++i)
            for (std::size_t j = 0; j < i; ++j) CHECK(norma(r.cose[i].pos - r.cose[j].pos) > 0.6 * (std::min(r.cose[i].semi.x, r.cose[i].semi.y) + std::min(r.cose[j].semi.x, r.cose[j].semi.y)));
    }
}

TEST_CASE("sanità: nessun ordine manda a bombardare un ospedale") {
    for (std::uint64_t s = 1; s <= 60; ++s)
        for (int a : {1, 2, 3, 4, 5, 6, 7, 8}) {
            if (!adatto(Compito::bombardamento, a)) continue;
            const Ordine o = Ordine::scrivi(Compito::bombardamento, a, 0, 0, false, s);
            CHECK(o.luogo.find("ospedale") == std::string::npos);
        }
}

TEST_CASE("sanità: le pallottole sulle corsie si contano a chi le ha tirate, quelle altrui no, e la villa le ferma") {
    Scena z(4);
    z.ambienta(te()), z.dal_calendario(giorno_di(1918, 6, 21), 9.0), z.popola(giorno_di(1918, 6, 21));
    Retrovia* r = nullptr;
    for (auto& q : z.retrovie) if (!r && q.tipo == Retro::ospedale) r = &q;
    REQUIRE(r);
    r->monta(te(), z.campagna);
    V3 corsia{}, villa{};
    for (const auto& c : r->cose) { if (c.tipo == Arredo::corsia && c.semi.x > 3) corsia = c.pos; if (c.tipo == Arredo::villa) villa = c.pos; }
    colpisci(z, corsia + V3{0, 0, 1.5}, 7, 5);
    REQUIRE(z.croci.size() == 1);
    CHECK(z.croci[0].chi == 7); CHECK(z.croci[0].pallottole >= 3); CHECK(z.croci[0].bombe == 0); CHECK_FALSE(z.croci[0].mezzo);
    colpisci(z, villa + V3{0, 0, 3}, -1, 3);
    CHECK(z.croci.size() == 1);                                     // di nessuno: una scheggia, un colpo da terra
    const std::size_t prima = z.impatti.size();
    colpisci(z, villa + V3{0, 0, 3}, 9, 2);
    CHECK(z.croci.size() == 2);
    CHECK(std::any_of(z.impatti.begin() + static_cast<std::ptrdiff_t>(std::min(prima, z.impatti.size())), z.impatti.end(), [](const Impatto& i) { return i.su == Impatto::Su::pietra; }));
}

TEST_CASE("sanità: l'ambulanza segue la colonna, non è un bersaglio, e chi la crivella lo trova scritto") {
    for (int spara : {0, 1}) {
        CAPTURE(spara);
        int aereo = 0;
        while (aereo_nostro(aereo) || !adatto(Compito::colonna, aereo)) ++aereo;
        Sortita s(Ordine::scrivi(Compito::colonna, aereo, 0, 0, false, 3));
        auto z = s.apri();
        const auto a = std::find_if(z->mezzi.begin(), z->mezzi.end(), [](const Mezzo& m) { return m.scheda().sanita(); });
        REQUIRE(a != z->mezzi.end());
        CHECK(a->puo_andare());
        const auto i = static_cast<std::size_t>(a - z->mezzi.begin());
        if (spara) for (int k = 0; k < 6; ++k) colpisci(*z, z->mezzi[i].pos + z->mezzi[i].q.ruota({-1.5, 0, 0.8}), z->corpi[0].numero, 1);
        s.passo(*z, 1 / 60.0);
        const Esito e = s.esito(*z);
        CHECK(e.croce == (spara == 1));
        CHECK(std::any_of(e.righe.begin(), e.righe.end(), [](const std::string& x) { return x.find("Croce Rossa") != std::string::npos; }) == (spara == 1));
    }
    Volata v;
    v.compiuto = v.rientrato = true;
    const double prima = v.punti();
    v.croce = true;
    CHECK(v.punti() < 0); CHECK(prima > 0);
}
