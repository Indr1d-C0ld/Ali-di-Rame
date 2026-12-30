// L'SP.3: due travi e un motore solo che spinge, l'osservatore davanti a chi pilota, l'angolo cieco dietro, il secondo treppiede che si sceglie, il motore alle spalle, i reparti e i giorni.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/modello.hpp"
#include "nucleo/allestimento.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(int carico = -1, bool treppiede = false) { Scheda s = Scheda::carica(KOTS_DATI "/aerei/sp3.toml"); s.appendi(carico), s.treppiede = treppiede; return s; }
double giro_dell_arma(bool treppiede, double secondi) {        // chi osserva mira dritto all'indietro, un po' in alto: dove arriva la canna, in valore assoluto
    Scena z(4);
    z.metti(Velivolo::costruisci(leggi(-1, treppiede), 4), {0, 0, 2000}, 0, 33);
    Automatico p;
    p.quota = 2000, p.velocita = 33;
    z.avanza(secondi, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]), q.corpi[0].comandi.mira = unita(V3{-1, 0, 0.35}), q.corpi[0].in_piedi = true; });
    return std::abs(z.corpi[0].armi.at(0).giro);
}
}  // namespace

TEST_CASE("SP.3: un motore solo che spinge, due travi, e chi osserva sta davanti") {
    const Scheda s = leggi();
    CHECK(s.doppia());
    CHECK(s.spinta());
    CHECK_FALSE(s.grande());
    CHECK(s.a_prua());
    CHECK(s.biposto());
    const Velivolo v = Velivolo::costruisci(leggi(0), 3);        // con le quattro bombe
    CHECK(v.massa() == doctest::Approx(1683).epsilon(0.01));
    double testa[2]{-9, -9};
    for (const auto& p : v.parti) if (p.tipo == Tipo::corpo && p.membro == Membro::testa) testa[S(std::clamp(p.posto, 0, 1))] = p.cg.x;
    CHECK(testa[1] > testa[0] + 0.8);
    CHECK(v.parti[S(v.trova("motore"))].cg.x < testa[0] - 0.5);
    CHECK(Modello::costruisci(v).t.size() > 5000);
}

TEST_CASE("SP.3: una raffica da dietro trova il motore prima degli uomini") {
    const Velivolo v = Velivolo::costruisci(leggi(), 3);
    const auto& m = v.parti[S(v.trova("motore"))];
    for (const auto& p : v.parti)
        if (p.tipo == Tipo::corpo && p.membro == Membro::torace) { CHECK(m.cg.x < p.cg.x); CHECK(std::abs(p.cg.y - m.cg.y) < 0.2); }
}

TEST_CASE("SP.3: con un treppiede solo la canna non va all'indietro; col secondo, dopo averla portata, sì") {
    CHECK(giro_dell_arma(false, 8) < 2.10);
    CHECK(giro_dell_arma(true, 1.5) < 2.60);           // ancora in braccio
    CHECK(giro_dell_arma(true, 8) > 2.90);
    Velivolo senza = Velivolo::costruisci(leggi(), 3), con = Velivolo::costruisci(leggi(-1, true), 3);
    CHECK(con.massa() - senza.massa() == doctest::Approx(4).epsilon(0.05));
    CHECK(Mitragliere::scorge(con, con.pos + V3{-200, 0, 60}, 1));
    CHECK_FALSE(Mitragliere::scorge(senza, senza.pos + V3{-200, 0, 60}, 1));
    CHECK_FALSE(Mitragliere::scorge(con, con.pos + V3{-200, 0, -40}, 1));       // sotto la coda non lo vede nessuno
    CHECK(Mitragliere::scorge(senza, senza.pos + V3{200, 80, -40}, 1));
}

TEST_CASE("SP.3: anche dal secondo treppiede, sotto i venti gradi circa l'ala alta ferma il tiro all'indietro") {
    auto sparati = [](double su) {
        Scena z(9);
        z.metti(Velivolo::costruisci(leggi(-1, true), 3), {0, 0, 2000}, 0, 34);
        Automatico p;
        p.quota = 2000, p.velocita = 34;
        z.avanza(10, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]), q.corpi[0].in_piedi = true, q.corpi[0].comandi.fuoco_dietro = true, q.corpi[0].comandi.mira = unita(V3{-1, 0, su}); });
        return z.corpi[0].sparati;
    };
    CHECK(sparati(0.15) == 0);
    CHECK(sparati(0.55) > 10);
}

TEST_CASE("SP.3: chi arriva da dietro lo prende indifeso, chi gli passa davanti no") {
    auto raffiche = [](double x, double y) {
        Scena z(8);
        z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 2000}, 0, 34);
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/albatros_d3_oef153.toml"), 4), {x, y, 2025}, 0, 40);
        Mitragliere m;
        m.bravura = 0.7;
        Automatico a, b;
        a.quota = 2000, a.velocita = 34, b.quota = 2025, b.velocita = 34;
        z.avanza(20, [&](Scena& q) { q.corpi[0].comandi = a.comanda(q.corpi[0]), q.corpi[1].comandi = b.comanda(q.corpi[1]), m.passo(q.corpi[0], q); });
        return m.raffiche;
    };
    CHECK(raffiche(-150, 6) == 0);
    CHECK(raffiche(120, 40) > 1);
}

TEST_CASE("SP.3: il secondo treppiede si sceglie nel carico, e gli altri aerei non ce l'hanno") {
    Allestimento a;
    a.treppiede = true;
    CHECK(corretto(a, leggi(), giorno_di(1917, 12, 1)).treppiede);
    CHECK_FALSE(corretto(a, Scheda::carica(KOTS_DATI "/aerei/saml_s2.toml"), giorno_di(1917, 12, 1)).treppiede);
    Ordine o = Ordine::scrivi(Compito::fotografie, 21, 0, 0, false, 5, giorno_di(1917, 12, 1), 10);
    CHECK(Sortita(o).apri()->corpi[0].armi.at(0).perni.size() == 1);
    o.allestimento.treppiede = true;
    CHECK(Sortita(o).apri()->corpi[0].armi.at(0).perni.size() == 2);
}

TEST_CASE("SP.3: persa una trave se ne va mezza coda, perse tutte e due l'aereo cade") {
    double sceso[3]{};
    int persi[3]{};
    for (int rotte = 0; rotte < 3; ++rotte) {
        Scena z(6);
        z.metti(Velivolo::costruisci(leggi(), 6), {0, 0, 2000}, 0, 34);
        const int interi = z.corpi[0].pezzi_attivi();
        for (int k = 0; k < rotte; ++k) {
            auto& g = z.corpi[0].parti[S(z.corpi[0].trova(k ? "trave destra" : "trave sinistra"))].giunto;
            g.f = g.m = g.t = 1;
        }
        Automatico p;
        p.quota = 2000, p.velocita = 34;
        z.avanza(15, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
        sceso[rotte] = 2000 - z.corpi[0].pos.z, persi[rotte] = interi - z.corpi[0].pezzi_attivi();
    }
    CHECK(std::abs(sceso[0]) < 80);
    CHECK(persi[0] == 0);
    CHECK(persi[1] > 4);
    CHECK(sceso[2] > 200);
}

TEST_CASE("SP.3: in un atterraggio duro si rompe il carrello, non le ali") {
    auto cade = [](double vz) {
        Scena z(1);
        z.metti(Velivolo::costruisci(leggi(), 3), {0, 0, 0}, 0, 24);
        auto& v = z.corpi[0];
        v.pos.z = z.terra(0, 0) + v.sulle_ruote() + 0.12, v.q = Quat::asse({0, 1, 0}, -0.09), v.vel = {24, 0, -vz};
        Automatico p;
        const double suolo = z.terra(0, 0);
        z.avanza(1.0, [&](Scena& q) { q.corpi[0].comandi = p.atterra(q.corpi[0], suolo); });
        bool assi = true, ali = true;
        for (const auto& q : v.parti) (q.tipo == Tipo::asse ? assi : q.tipo == Tipo::ala ? ali : ali) &= q.tipo == Tipo::asse || q.tipo == Tipo::ala ? q.attiva : true;
        return std::pair{assi, ali};
    };
    CHECK(cade(2.5) == std::pair{true, true});
    CHECK_FALSE(cade(4.0).first);
    CHECK(cade(4.0).second);
}

TEST_CASE("SP.3: chi richiama sa che l'ala è molto calettata, e gli altri aerei seguono la regola comune") {
    CHECK(leggi().portanza_nulla() > 0.1);
    for (const char* n : {"caproni_ca3", "saml_s2", "hanriot_hd1"}) CHECK(Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml").portanza_nulla() == 0);
}

TEST_CASE("SP.3: alla 33ª dal novembre 1917 all'armistizio, e le altre lo cambiano") {
    CHECK(std::string(file_di(21)) == "sp3");
    CHECK(aereo_biposto(21));
    CHECK(aereo_nostro(21));
    CHECK_FALSE(aereo_grande(21));
    CHECK(std::string(reparto_di(21)) == "33a Squadriglia");
    CHECK(in_servizio(21, primo_giorno()));
    CHECK(in_servizio(21, armistizio()));
    const Schieramento& s = Schieramento::piave();
    auto tipo = [&](const char* rep, int g) { return s.tipi[S(s.reparti[S(s.reparto(rep))].tipo(g))].sigla; };
    CHECK(tipo("33a", giorno_di(1918, 10, 30)) == "sp3");
    CHECK(tipo("23a", giorno_di(1918, 1, 30)) == "sp3");
    CHECK(tipo("23a", giorno_di(1918, 3, 1)) == "pomilio_pe");
    CHECK(tipo("28a", giorno_di(1918, 1, 30)) == "sp3");
    CHECK(tipo("28a", giorno_di(1918, 2, 10)) == "sia7b");
}
