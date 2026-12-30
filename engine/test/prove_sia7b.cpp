// Il SIA 7B: le misure del rilievo austro-ungarico, le prestazioni della prova americana, gli attacchi delle ali che cedevano e non due aerei uguali, i reparti e il giorno in cui smettono di volarci.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/modello.hpp"
#include "nucleo/albo.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(const std::string& n = "sia7b", int carico = -1) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); s.appendi(carico); return s; }
double sale(Velivolo& v, double quota) { double b = -9; for (double u = 26; u < 48; u += 1) if (const auto e = v.equilibrio(u, quota, 1); e.trovato) b = std::max(b, e.salita); return b; }
double picco_ = 0;
bool perde_le_ali(std::uint64_t seme, double k, std::string* detto = nullptr) {      // k: volte la velocità massima; poi si tira tutto. picco_: i g più alti
    Scena z(seme);
    const Scheda s = leggi();
    picco_ = 0;
    z.metti(Velivolo::costruisci(s, seme), {0, 0, 2500}, 0, s.storia.vmax_kmh / 3.6 * k);
    for (int i = 0; i < 300 && z.corpi.size() == 1; ++i) z.corpi[0].comandi.beccheggio = std::min(1.0, i * 0.01), z.avanza(0.005), picco_ = std::max(picco_, z.corpi[0].carico);
    if (detto) for (const auto& e : z.cronaca.eventi) if (e.testo.find("si stacca") != std::string::npos) { *detto = e.testo; break; }
    return z.corpi.size() > 1;
}
}  // namespace

TEST_CASE("SIA 7B: superficie, peso, velocità, salita e tangenza vicino alle fonti") {
    const Scheda s = leggi();
    Velivolo v = Velivolo::costruisci(s, 3);
    double ali = 0;
    for (const auto& t : v.strisce) ali += t.piano < 2 ? t.area : 0;
    CHECK(ali == doctest::Approx(46.0).epsilon(0.03));
    CHECK(v.massa() == doctest::Approx(1568).epsilon(0.015));
    double k = 40;
    while (k < 75 && v.equilibrio(k, 0, 1).salita > 0) k += 0.25;
    CHECK(k * 3.6 == doctest::Approx(187).epsilon(0.03));
    double t = 0;
    std::size_t q = 0;
    for (double h = 0; q < s.storia.salita.size() && h < 5000; h += 250) {
        t += 250 / sale(v, h + 125);
        if (h + 250 >= s.storia.salita[q][0]) { CAPTURE(h); CAPTURE(t); CHECK(t == doctest::Approx(s.storia.salita[q][1]).epsilon(0.12)); ++q; }
    }
    CHECK(q == s.storia.salita.size());
    CHECK(sale(v, 5600) > 0.5);
    CHECK(sale(v, 6500) < 0.5);
}

TEST_CASE("SIA 7B: l'ala alta sta più indietro di quella bassa, e gli alettoni stanno solo sopra") {
    const Scheda s = leggi();
    CHECK(s.superiore.x_attacco < s.inferiore.x_attacco);
    CHECK(s.superiore.diedro == 0);
    CHECK(s.superiore.alettoni);
    CHECK_FALSE(s.inferiore.alettoni);
}

TEST_CASE("SIA 7B: la benzina è in tre posti, e quello grosso sta sotto chi pilota") {
    const Velivolo v = Velivolo::costruisci(leggi(), 3);
    REQUIRE(v.serbatoi.size() == 3);
    double kg = 0;
    for (const auto& b : v.serbatoi) kg += b.kg;
    CHECK(kg == doctest::Approx(295 * 0.72).epsilon(0.03));
    const V3 sotto = v.parti[S(v.serbatoi[0].parte)].cg, seduto = v.parti[S(v.trova("seggiolino"))].cg;
    CHECK(std::abs(sotto.x - seduto.x) < 0.25);
    CHECK(sotto.z < seduto.z - 0.25);
}

TEST_CASE("SIA 7B: chi strappa in fondo a una picchiata resta senza ali, tutte dalla fusoliera; in volo piano no") {
    CHECK_FALSE(perde_le_ali(3, 0.75));
    std::string detto;
    CHECK(perde_le_ali(3, 1.35, &detto));
    CAPTURE(detto);
    CHECK(detto.find("interna") != std::string::npos);
    CHECK(detto.find("cedono gli attacchi alla fusoliera") != std::string::npos);
}

TEST_CASE("SIA 7B: un aereo non è uguale al vicino, e il Pomilio sì") {
    double meno = 99, piu = 0, meno_p = 99, piu_p = 0;
    for (std::uint64_t k = 1; k <= 24; ++k) {
        const double a = Velivolo::costruisci(leggi(), k).parti[S(Velivolo::costruisci(leggi(), k).trova("ala superiore sinistra interna"))].giunto.m;
        const Velivolo p = Velivolo::costruisci(leggi("pomilio_pe"), k);
        const double b = p.parti[S(p.trova("ala superiore sinistra interna"))].giunto.m;
        meno = k == 1 ? a : std::min(meno, a), piu = std::max(piu, a), meno_p = k == 1 ? b : std::min(meno_p, b), piu_p = std::max(piu_p, b);
    }
    CHECK(piu / meno > 1.18);
    CHECK(piu_p / meno_p < 1.13);
    CHECK(piu / meno < 1.45);
}

TEST_CASE("SIA 7B: il modello è intero, i due uomini ci stanno, e le bombe ci sono solo a chi le chiede") {
    const Velivolo v = Velivolo::costruisci(leggi(), 3);
    CHECK(Modello::costruisci(v).t.size() > 5000);
    int uomini = 0;
    for (const auto& p : v.parti) if (p.tipo == Tipo::corpo && p.membro == Membro::testa) ++uomini;
    CHECK(uomini >= 2);
    CHECK(leggi().bombe.quante == 0);
    CHECK(leggi("sia7b", 0).bombe.quante == 4);
}

TEST_CASE("SIA 7B: alla 36ª dalla fine di novembre 1917, e dopo il 24 giugno 1918 non vola più") {
    CHECK(std::string(file_di(20)) == "sia7b");
    CHECK(aereo_biposto(20));
    CHECK(aereo_nostro(20));
    CHECK_FALSE(in_servizio(20, giorno_di(1917, 11, 20)));
    CHECK(in_servizio(20, giorno_di(1918, 1, 15)));
    CHECK(in_servizio(20, giorno_di(1918, 6, 24)));
    CHECK_FALSE(in_servizio(20, giorno_di(1918, 6, 25)));
    CHECK(Ordine::scrivi(Compito::fotografie, 20, 0, 1, true, 5, giorno_di(1918, 9, 1), 10).giorno <= giorno_di(1918, 6, 24));
}

TEST_CASE("SIA 7B: le squadriglie che lo ebbero, e i giorni in cui restò a terra") {
    const Schieramento& s = Schieramento::piave();
    auto tipo = [&](const char* rep, int g) { return s.tipi[S(s.reparti[S(s.reparto(rep))].tipo(g))].sigla; };
    for (const char* r : {"22a", "36a", "38a"}) {
        CAPTURE(r);
        CHECK(tipo(r, giorno_di(1918, 3, 1)) == "sia7b");
        CHECK(tipo(r, giorno_di(1918, 6, 23)) == "sia7b");
        CHECK(tipo(r, giorno_di(1918, 6, 24)) == "pomilio_pe");
    }
    const Reparto& q = s.reparti[S(s.reparto("28a"))];
    CHECK_FALSE(q.fermo(giorno_di(1918, 4, 2)));
    CHECK(q.fermo(giorno_di(1918, 4, 3)));
    CHECK(q.fermo(giorno_di(1918, 5, 10)));
    CHECK_FALSE(q.fermo(giorno_di(1918, 5, 11)));
    CHECK(q.fermo(giorno_di(1918, 6, 24)));
    CHECK_FALSE(q.fermo(giorno_di(1918, 7, 5)));
}
