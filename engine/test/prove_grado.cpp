// I gradi di difficoltà: che cosa cambiano, e soprattutto che cosa no.
#include <doctest.h>

#include <filesystem>

#include "impostazioni.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"
#include "volo.hpp"

using namespace kots;

TEST_CASE("gradi: quattro pronti, la guerra vera è quella di serie, e chi li mescola lo sa") {
    CHECK(Regole{}.quale() == 2);
    CHECK(!Regole{}.agevolate());
    CHECK(Regole::grado(0).agevolate());
    CHECK(Regole::grado(1).agevolate());
    CHECK(!Regole::grado(3).agevolate());
    for (int i = 0; i < Regole::GRADI; ++i) CHECK(Regole::grado(i).quale() == i);
    for (int i = 1; i < Regole::GRADI; ++i) CHECK(Regole::grado(i).nemici > Regole::grado(i - 1).nemici);
    Regole r = Regole::grado(1);
    r.inceppa = false;
    CHECK(r.quale() == Regole::GRADI);
}

TEST_CASE("gradi: dalle impostazioni il grado muove tutte le sue voci, e le voci dicono il grado") {
    auto a = Impostazioni::leggi("");
    CHECK(a.regole() == Regole{});
    for (int i = 0; i < Regole::GRADI; ++i) {
        a.metti("gioco.grado", i);
        CHECK(a.regole() == Regole::grado(i));
        CHECK(a["gioco.grado"] == i);
    }
    a.metti("gioco.grado", 0), a.metti("gioco.inceppa", 1);
    CHECK(a["gioco.grado"] == Regole::GRADI);
}

TEST_CASE("gradi: senza chi spara, l'aria è la stessa per tutti") {
    V3 dove[2];
    for (int k = 0; k < 2; ++k) {
        Volo v(0);
        Preferenze p;
        p.regole = Regole::grado(k ? 3 : 2);
        v.preferisce(p), v.ricomincia(0);
        Tasti t;
        for (int i = 0; i < 60 * 12; ++i) t.rollio = i > 120 && i < 200 ? 0.4 : 0, t.beccheggio = i > 260 && i < 340 ? 0.5 : 0, v.avanza(1 / 60.0, t);
        dove[k] = v.mio().pos;
    }
    CHECK(norma(dove[0] - dove[1]) < 1e-9);
}

TEST_CASE("gradi: contraerea e nidi di là sono meno precisi per l'allievo, i nostri no") {
    double loro[3]{}, nostri[3]{};
    for (int k = 0; k < 3; ++k) {
        Ordine o = Ordine::scrivi(Compito::colonna, 0, 0, 0, false, 3, giorno_di(1918, 6, 16), 10);
        o.regole = Regole::grado(k == 0 ? 0 : k + 1);
        Sortita s(o);
        auto z = s.apri(nullptr);
        for (int i = 0; i < 60; ++i) z->avanza(1 / 60.0, [&](Scena& q) { s.comanda(q); }), s.passo(*z, 1 / 60.0);
        for (const auto& n : z->nidi) (n.nostro ? nostri : loro)[k] = std::max((n.nostro ? nostri : loro)[k], n.imprecisa);
    }
    CHECK(loro[0] > loro[1]);
    CHECK(loro[1] == doctest::Approx(1));
    CHECK(loro[2] < loro[1]);
    if (nostri[1] > 0) CHECK(nostri[0] == nostri[1]);
}

TEST_CASE("gradi: con l'istruttore alla barra non si stalla, da soli sì") {
    for (const bool aiutato : {false, true}) {
        Volo v(0);
        Preferenze p;
        p.regole.mano = aiutato ? Regole::Mano::istruttore : Regole::Mano::nessuna;
        v.preferisce(p), v.ricomincia(0);
        Tasti t;
        t.beccheggio = 1, t.manetta = -1;
        double alfa = 0;
        for (int i = 0; i < 60 * 14; ++i) v.avanza(1 / 60.0, t), alfa = std::max(alfa, v.mio().alfa);
        CAPTURE(aiutato);
        CAPTURE(alfa);
        CHECK((alfa > 0.35) == !aiutato);
    }
}

TEST_CASE("gradi: ci sono armi che non si inceppano e nastri che non finiscono, se lo si chiede") {
    Scena z(3);
    Velivolo v = Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/hanriot_hd1.toml")), 1);
    v.mai_inceppa = v.nastri_senza_fine = true;
    const int k = z.metti(std::move(v), {0, 0, 1500}, 0, 45);
    int prima = 0;
    for (const auto& a : z.corpi[static_cast<std::size_t>(k)].armi) prima += a.colpi;
    Automatico p;
    p.quota = 1500;
    for (int i = 0; i < 60 * 60; ++i) z.avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]), q.corpi[0].comandi.fuoco = true; });
    int dopo = 0;
    for (const auto& a : z.corpi[0].armi) {
        dopo += a.colpi;
        CHECK(!a.inceppata);
    }
    CHECK(dopo > prima * 0.8);                   // dieci secondi di fuoco l'avrebbero vuotato
}
