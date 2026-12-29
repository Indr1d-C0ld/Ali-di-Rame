// Il serbatoio nel fuoco, lo schianto graduato, la terra che si ara. I conti stanno nel dossier 53.
#include <doctest.h>

#include "nucleo/registro.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
Scheda leggi(const char* n) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"); }
bool detto(const Scena& s, const char* inizio) {
    for (const auto& e : s.cronaca.eventi) if (e.testo.starts_with(inizio)) return true;
    return false;
}
}  // namespace

TEST_CASE("serbatoi: d'estate il vapore e troppo ricco per scoppiare, d'inverno in quota no") {
    const double mare = 101.3, alto = 70;
    CHECK(infiammabile(tensione_vapore(25) / mare) == 0);
    CHECK(infiammabile(tensione_vapore(5) / mare) == 0);
    CHECK(infiammabile(tensione_vapore(-18) / alto) > 0.3);
    CHECK(infiammabile(0.005) == 0);
    CHECK(tensione_vapore(37.8) == doctest::Approx(48).epsilon(0.01));
}

TEST_CASE("serbatoi: chiuso scoppia, gia bucato si apre e versa") {
    int chiusi = 0, bucati = 0;
    for (int k = 0; k < 2; ++k)
        for (int g = 0; g < 12; ++g) {
            Scena s(static_cast<std::uint64_t>(70 + g));
            auto v = Velivolo::costruisci(leggi("albatros_d3_oef153"), 3);
            auto& t = v.serbatoi[0];
            t.kg *= 0.5, t.cotto = 1e9, t.gradi = 90;
            if (k) for (int i = 0; i < 6; ++i) t.buchi.push_back({0.9, 6.4e-5});
            v.incendia(t.parte, 0.9);
            const double kg = t.kg;
            s.metti(std::move(v), {0, 0, 2000}, 0, 44);
            s.avanza(0.2);
            const auto& c = s.corpi[0];
            CHECK(c.serbatoi[0].aperto);
            CHECK(c.vampata > 0.3);
            CHECK(c.vampata < 0.5 * kg);
            (k ? bucati : chiusi) += c.scoppi;
        }
    CHECK(chiusi >= 9);
    CHECK(bucati == 0);
}

TEST_CASE("serbatoi: pieno resiste al fuoco piu a lungo che quasi vuoto") {
    double regge[2]{};
    for (int k = 0; k < 2; ++k)
        for (int g = 0; g < 6; ++g) {
            Scena s(static_cast<std::uint64_t>(20 + g));
            auto v = Velivolo::costruisci(leggi("hanriot_hd1"), 3);
            v.serbatoi[0].kg *= k ? 0.15 : 1.0;
            s.metti(std::move(v), {0, 0, 0}, 0, 0);
            auto& c = s.corpi[0];
            c.spegni_e_raffredda(), c.fermo = true, c.serbatoi[0].regge = 1;
            c.incendia(c.serbatoi[0].parte, 1.0);
            while (s.t < 90 && !c.serbatoi[0].aperto) s.avanza(0.25);
            regge[k] += s.t / 6;
        }
    CAPTURE(regge[0]);
    CAPTURE(regge[1]);
    CHECK(regge[1] < 14);
    CHECK(regge[0] > 2 * regge[1]);
}

TEST_CASE("schianto: piu forte e l'urto, peggio va; e in mezzo c'e chi si salva e chi no") {
    int morti[3]{}, fuochi = 0;
    const double vel[3] = {20, 30, 45};
    for (int k = 0; k < 3; ++k)
        for (int g = 0; g < 16; ++g) {
            Scena s(static_cast<std::uint64_t>(50 + g));
            s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), static_cast<std::uint64_t>(3 + g)), {0, 0, 7}, 0, vel[k], -0.44);
            s.corpi[0].comandi.manetta = 0.3;
            s.avanza(4);
            morti[k] += !s.pilota_di(1).vivo;
            bool arde = detto(s, "la benzina prende fuoco sul") || detto(s, "la benzina versata");
            for (const auto& c : s.corpi) arde |= c.covata >= 0;
            fuochi += k == 2 && arde;
        }
    CAPTURE(morti[0]);
    CAPTURE(morti[1]);
    CAPTURE(morti[2]);
    CAPTURE(fuochi);
    CHECK(morti[0] < morti[1]);
    CHECK(morti[1] < 16);
    CHECK(morti[2] >= 14);
    CHECK(fuochi >= 3);            // non sempre, e non mai
    CHECK(fuochi <= 13);
}

TEST_CASE("schianto: il motore si pianta, non corre per i campi") {
    for (int g = 0; g < 6; ++g) {
        Scena s(static_cast<std::uint64_t>(50 + g));
        s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), static_cast<std::uint64_t>(3 + g)), {0, 0, 7}, 0, 45, -1.05);
        s.avanza(6);
        for (const auto& c : s.corpi)
            if (const auto& m = c.parti[static_cast<std::size_t>(c.id.motore)]; m.attiva) {
                const V3 p = c.in_mondo(m.cg);
                CHECK(std::hypot(p.x, p.y) < 25);
                CHECK(p.z < 0.4);
            }
    }
}

TEST_CASE("registro: l'avversario che scoppia in volo resta scritto come tale") {
    Scena s(9);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2000}, 0, 44);
    auto v = Velivolo::costruisci(leggi("albatros_d3_oef153"), 4);
    auto& t = v.serbatoi[0];
    t.kg *= 0.5, t.cotto = 1e9, t.gradi = 90;
    v.incendia(t.parte, 0.9);
    s.metti(std::move(v), {150, 0, 2000}, 0, 44);
    Registro r;
    r.apri(s);
    while (s.t < 60) s.avanza(0.05), r.segui(s);
    r.chiudi(s);
    REQUIRE(s.corpi[1].scoppi >= 1);       // il secondo serbatoio può scoppiare dopo, fra i rottami
    int volte = 0;
    for (const auto& m : r.momenti) volte += m.titolo == "Scoppia in aria";
    CHECK(volte == 1);
    CHECK(r.somma.esito_suo == "esploso in volo");
}
