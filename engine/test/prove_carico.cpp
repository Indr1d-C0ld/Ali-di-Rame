// Quello che si carica prima di partire è peso vero: cambia la salita, la corsa, il baricentro e l'autonomia, e non si va oltre quello che entra.
#include <doctest.h>

#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda scheda_di(int aereo, int giorno) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + file_di(aereo) + ".toml").al(giorno); }
Prestazioni con(int aereo, const Allestimento& a, int bombe = SENZA_BOMBE) {
    Scheda s = scheda_di(aereo, giorno_di(1918, 6, 20));
    s.appendi(bombe);
    Velivolo v = Velivolo::costruisci(s, 3);
    allestisci(v, corretto(a, s, giorno_di(1918, 6, 20)));
    return prestazioni(std::move(v));
}
}  // namespace

TEST_CASE("carico: di regola non cambia niente, per nessun aereo") {
    for (int a = 0; a < AEREI_IN_VOLO; ++a) {
        const Scheda s = scheda_di(a, giorno_di(1918, 6, 20));
        CAPTURE(s.nome);
        const Velivolo x = Velivolo::costruisci(s, 3);
        Velivolo y = Velivolo::costruisci(s, 3);
        Allestimento q;
        q.benzina = benzina_di_regola(s);
        CHECK(corretto(q, s, 500).di_regola());
        allestisci(y, corretto(q, s, 500));
        CHECK(y.massa() == doctest::Approx(x.massa()));
        q.benzina = 100, q.miscela = Allestimento::Nastro::ordinarie;            // passando per i conti, il pieno è il pieno
        allestisci(y, q);
        CHECK(y.benzina() == doctest::Approx(capienza(s)).epsilon(0.01));
    }
}

TEST_CASE("carico: meno peso, si sale meglio, si stacca prima, si resta in aria di meno") {
    for (int a : {0, 1, 2, 8, 10}) {
        CAPTURE(a);
        Allestimento leggero, grosso;
        leggero.benzina = 40, leggero.nastri = 50, grosso.benzina = 100, grosso.pilota = 95;
        const Prestazioni l = con(a, leggero), r = con(a, {}), g = con(a, grosso);
        CHECK(l.peso < r.peso - 15);
        CHECK(g.peso > r.peso + 10);
        CHECK(l.salita > r.salita);
        CHECK(r.salita > g.salita);
        CHECK(l.minuti_2000 < r.minuti_2000);
        CHECK(l.tangenza > r.tangenza);
        CHECK(l.corsa < r.corsa);
        CHECK(l.autonomia < r.autonomia);
        CHECK(l.g > r.g);
        CHECK(r.a_vuoto == doctest::Approx(l.a_vuoto).epsilon(0.01));
        CHECK(r.tangenza > 3000);
        CHECK(r.corsa > 30);
        CHECK(r.corsa < 350);
    }
}

TEST_CASE("carico: le bombe pesano, e i limiti tengono") {
    const Prestazioni scarico = con(3, {}), carico = con(3, {}, 0);
    CHECK(carico.bombe > 20);
    CHECK(carico.salita < scarico.salita);
    CHECK(carico.vmax < scarico.vmax);
    const Scheda s = scheda_di(0, giorno_di(1917, 5, 1));
    Allestimento a;
    a.benzina = 5, a.nastri = 900, a.dietro = 140, a.pilota = 300, a.miscela = Allestimento::Nastro::incendiarie;
    const Allestimento c = corretto(a, s, giorno_di(1917, 5, 1));
    CHECK(c.benzina == BENZINA_MINIMA);
    CHECK(c.nastri == 100);
    CHECK(c.dietro == 100);                                          // non c'è nessuno, dietro
    CHECK(c.pilota == PILOTA_MASSIMO);
    CHECK(c.miscela == Allestimento::Nastro::regola);                // non ancora
}

TEST_CASE("carico: in volo i nastri si vuotano, e pesano meno; in missione si parte con quello che si è scelto") {
    Ordine o = Ordine::scrivi(Compito::caccia, 0, 0, 0, true, 5);
    o.allestimento.benzina = 50, o.allestimento.nastri = 50, o.allestimento.miscela = Allestimento::Nastro::perforanti;
    Sortita s(o);
    const auto z = s.apri();
    const auto& v = z->corpi[0];
    CHECK(v.armi[0].colpi == 200);
    CHECK(v.armi[0].cartucce.front() == Munizione::perforante);
    CHECK(v.benzina() == doctest::Approx(0.5 * capienza(v.scheda())).epsilon(0.02));
    z->avanza(3);
    CHECK(v.a_terra);
    CHECK(v.pezzi_attivi() == static_cast<int>(v.parti.size()));     // non si è rotto niente posandolo
    Velivolo w = Velivolo::costruisci(scheda_di(0, 500), 3);
    const double prima = w.massa();
    w.armi[0].colpi = 0, w.pesa_nastri(), w.ricalcola_masse(false);
    CHECK(prima - w.massa() == doctest::Approx(0.78 * w.scheda().masse.munizioni).epsilon(0.02));
}
