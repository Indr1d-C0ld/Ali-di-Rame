#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "nucleo/astri.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

TEST_CASE("astri: la luna segue il calendario vero, eclissi comprese") {
    // le eclissi sono i chiodi: a quell'ora sole e luna stanno in fila [ore di Greenwich, più una]
    CHECK(giuliano(giorno_di(1918, 1, 1), 1) == doctest::Approx(2421594.5));
    const Luna totale = luna_alle(giorno_di(1917, 12, 28), 10.8), solare = luna_alle(giorno_di(1918, 6, 8), 23.1), parziale = luna_alle(giorno_di(1918, 6, 24), 11.6);
    CHECK(std::abs(totale.eta - PI) < 1.2 * GRADI);           // eclisse totale di luna
    CHECK(totale.piena > 0.999);
    CHECK(std::abs(std::remainder(solare.eta, 2 * PI)) < 1.2 * GRADI);        // eclisse totale di sole, vista in America
    CHECK(solare.piena < 0.001);
    CHECK(std::abs(parziale.eta - PI) < 1.2 * GRADI);
    // la notte del 31 maggio De Carlo volò ad Aviano con la luna: calante, ma alta dopo mezzanotte
    CHECK(luna_alle(giorno_di(1918, 5, 31), 23).piena > 0.35);
    CHECK(std::string(fase_della_luna(luna_alle(giorno_di(1918, 6, 24), 12).eta)) == "luna piena");
    // la luna piena sorge quando il sole tramonta
    const Veglia v = veglia_della_luna(giorno_di(1918, 6, 24));
    CHECK(std::abs(v.sorge - tramonto_di(giorno_di(1918, 6, 24))) < 1.0);
    CHECK(luna_a_parole(giorno_di(1918, 6, 24)).find("luna piena, sorge") == 0);
}

TEST_CASE("astri: il cielo gira attorno alla polare, e la nova d'Aquila c'è solo quando c'era") {
    const int g = giorno_di(1918, 6, 15);
    const V3 polare = precessa(2.530, 89.26, -82), a = in_cielo(polare.x, polare.y, siderale(g, 0)), b = in_cielo(polare.x, polare.y, siderale(g, 6));
    CHECK(punto(a, b) > std::cos(2.6 * GRADI));
    CHECK(std::abs(std::asin(a.z) / GRADI - 45.75) < 1.3);
    // il sole visto dalle stelle: a mezzogiorno del solstizio culmina il punto a sei ore d'ascensione retta
    const V3 s = in_cielo(6, 23.45, siderale(giorno_di(1918, 6, 22), 12.2)), vero = sole_alle(giorno_di(1918, 6, 22), 12.2);
    CHECK(punto(s, vero) > std::cos(1.0 * GRADI));
    CHECK(nova_dell_aquila(giorno_di(1918, 6, 1), 23) > 6);
    CHECK(nova_dell_aquila(giorno_di(1918, 6, 9), 22) < 0);
    CHECK(nova_dell_aquila(giorno_di(1918, 6, 22), 22) > 2);
    CHECK(nova_dell_aquila(giorno_di(1918, 10, 1), 22) > 4);
    // Venere e Giove sono i più luminosi, e stanno vicino all'eclittica
    for (const auto& p : pianeti_alle(g, 22)) {
        CHECK(p.mag < 3);
        CHECK(p.mag > -5);
        CHECK(std::abs(norma(p.verso) - 1) < 1e-9);
    }
}

namespace {
// Una notte chiara, un aereo che passa a 1500 m sopra un proiettore: quanto a lungo resta nella luce
double nella_luce(const char* chi, bool nostro, bool vira, double quota = 1500) {
    Scena z(7);
    z.dal_calendario(giorno_di(1918, 6, 24), 23, Meteo::sereno()), z.bersaglio = -1;
    z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + chi + ".toml"), 3), {-3600, 200, quota}, 0, 40);
    Faro f;
    f.nostro = nostro, f.seme = 5;
    z.fari.push_back(f);
    Automatico p;
    p.quota = quota, p.prua = 0;
    double luce = 0, scappa = -1;
    z.avanza(170, [&](Scena& s) {
        auto& v = s.corpi[0];
        if (v.in_luce > 0) luce += 1 / 60.0, scappa = s.t + 12;
        p.tieni_rollio = vira && s.t < scappa, p.rollio = static_cast<int>(s.t / 9) % 2 ? 0.95 : -0.95;     // virate strette, ora di qua ora di là
        if (p.tieni_rollio) p.quota = 700, p.scesa = 25;
        v.comandi = p.comanda(v);
    });
    return luce;
}
}  // namespace

TEST_CASE("notte: il proiettore tiene chi tira dritto, e perde chi si butta giù virando") {
    const double dritto = nella_luce("saml_s2", false, false), scarta = nella_luce("saml_s2", false, true), amico = nella_luce("saml_s2", true, false);
    CAPTURE(dritto);
    CAPTURE(scarta);
    CAPTURE(amico);
    CHECK(dritto > 100);
    CHECK(scarta < 0.65 * dritto);
    CHECK(amico < 8);                      // riconosciuto, si lascia andare
    CHECK(nella_luce("saml_s2", false, false, 4600) < 1);       // troppo in alto
}

TEST_CASE("notte: la contraerea spara a orecchio, male; con l'aereo nella luce, come di giorno") {
    auto errore = [](bool faro) {
        Scena z(11);
        z.dal_calendario(giorno_di(1918, 6, 8), 23, Meteo::sereno());     // luna nuova
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/saml_s2.toml"), 3), {-3000, 300, 1600}, 0, 40);
        z.batterie.emplace_back(LFA_M5_8, V3{0, 0, 0}, 4, 9), z.batterie[0].bersaglio = 0;
        Automatico p;
        p.quota = 1600;
        std::vector<double> d;
        std::size_t visti = 0;
        z.avanza(120, [&](Scena& s) {
            auto& v = s.corpi[0];
            if (faro) v.in_luce = 1;
            v.comandi = p.comanda(v);
            const auto& b = s.batterie[0].scoppi;
            for (; visti < b.size(); ++visti) d.push_back(norma(b[visti].p - v.pos));
        });
        std::sort(d.begin(), d.end());
        return std::pair<double, std::size_t>{d.empty() ? 1e9 : d[d.size() / 2], d.size()};
    };
    const auto buio = errore(false), chiaro = errore(true);
    CAPTURE(buio.first);
    CAPTURE(chiaro.first);
    CAPTURE(buio.second);
    CAPTURE(chiaro.second);
    CHECK(chiaro.second > 1.6 * static_cast<double>(buio.second));
    CHECK(buio.second > 0);
    CHECK(buio.first > 1.7 * chiaro.first);
}

TEST_CASE("notte: i fuochi si accendono per chi è fuori, e segnano la corsa") {
    Sortita s(Ordine::scrivi(Compito::ponte, 2, 0, 0, true, 3, giorno_di(1918, 6, 24), 23.5));
    const auto z = s.apri();
    REQUIRE(z->notte());
    CHECK_FALSE(z->fari.empty());
    const Base& b = z->basi[static_cast<std::size_t>(s.base)];
    CHECK_FALSE(b.accesi);                 // finché nessuno mette in moto, buio
    for (int i = 0; i < 40 * 60 && !b.accesi; ++i) z->avanza(1 / 60.0, [&](Scena& y) { s.comanda(y), y.corpi[0].comandi = s.da_solo(y); }), s.passo(*z, 1 / 60.0);
    CHECK(b.accesi);
    const auto f = b.fuochi();
    REQUIRE(f.size() == 8);
    const V3 corsa = unita(f[5] - f[0]);
    CHECK(punto(corsa, V3{std::cos(b.prua()), std::sin(b.prua()), 0}) > 0.999);
    // di giorno né fuochi né proiettori
    Sortita g(Ordine::scrivi(Compito::ponte, 2, 0, 0, false, 3, giorno_di(1918, 6, 24), 10));
    const auto y = g.apri();
    CHECK(y->fari.empty());
}
