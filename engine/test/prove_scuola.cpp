// La scuola: ogni lezione si deve poter passare, coi comandi di tutti; e chi non fa niente non passa.
#include <doctest.h>

#include <filesystem>
#include <fstream>

#include "grafica/pittore.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/scuola.hpp"
#include "scuola.hpp"
#include "titolo.hpp"
#include "volo.hpp"

using namespace kots;
using Tema = Lezione::Tema;

namespace {
Lezione vola(Tema t, int aereo, bool istruttore, double al_piu = 1200) {
    const Ordine o = Lezione::ordine(t, aereo);
    Sortita s(o);
    auto z = s.apri(nullptr);
    Lezione l(t, o);
    for (int i = 0; i < al_piu * 60 && !l.finita(); ++i) {
        z->avanza(1 / 60.0, [&](Scena& q) { if (istruttore) q.corpi[0].comandi = l.mostra(q, s.avieri); s.comanda(q); });
        s.passo(*z, 1 / 60.0), l.passo(*z, s.avieri, 1 / 60.0);
        if (l.quale() < l.prove()) CHECK(!l.prova().testo.empty());
    }
    return l;
}
}  // namespace

TEST_CASE("scuola: l'istruttore passa tutte le lezioni, con un caccia per parte") {
    for (const int aereo : {0, 1})
        for (int i = 0; i < Lezione::QUANTE; ++i) {
            const auto t = static_cast<Tema>(i);
            if (aereo && t == Tema::brevetto) continue;
            CAPTURE(aereo);
            CAPTURE(Lezione::pagina(t).nome);
            const Lezione l = vola(t, aereo, true);
            CAPTURE(l.perche());
            CHECK(l.finita());
            CHECK(l.voto() >= Lezione::SUFFICIENTE);
        }
}

TEST_CASE("scuola: anche un biposto, un trimotore e uno svelto hanno le loro lezioni") {
    for (const auto& [t, a] : {std::pair{Tema::virate, 4}, std::pair{Tema::atterraggio, 4}, std::pair{Tema::rullaggio, 16}, std::pair{Tema::tiro, 2}, std::pair{Tema::stallo, 15}, std::pair{Tema::spento, 17}}) {
        CAPTURE(a);
        CAPTURE(Lezione::pagina(t).nome);
        const Lezione l = vola(t, a, true);
        CAPTURE(l.perche());
        CHECK(l.voto() >= Lezione::SUFFICIENTE);
    }
    for (const Tema t : {Tema::decollo, Tema::virate, Tema::atterraggio, Tema::spento, Tema::stallo, Tema::acrobazia, Tema::formazione, Tema::tiro, Tema::brevetto}) {      // il Macchi M.5, che parte dall'acqua
        CAPTURE(Lezione::pagina(t).nome);
        const Lezione l = vola(t, 27, true);
        CAPTURE(l.perche());
        CAPTURE(l.voto());
        CHECK(l.voto() >= Lezione::SUFFICIENTE);
    }
    CHECK(!Lezione::si_fa(Tema::rullaggio, 27));
    CHECK(!Lezione::si_fa(Tema::acrobazia, 4));
    CHECK(!Lezione::si_fa(Tema::stallo, 4));
}

TEST_CASE("scuola: chi non tocca niente non passa, e la pagella dice perché") {
    const Lezione l = vola(Tema::atterraggio, 0, false, 400);
    CHECK(l.finita());
    CHECK(l.voto() == 0);
    CHECK(!l.perche().empty());
}

TEST_CASE("scuola: il voto è solo di chi vola") {
    Volo v(0);
    v.lezione(Tema::virate, 0);
    REQUIRE(v.lezione() != nullptr);
    CHECK(!v.finita());
    v.automatico();
    for (int i = 0; i < 60 * 400 && !v.finita(); ++i) v.avanza(1 / 60.0, {});
    CHECK(v.finita());
    CHECK(v.lezione()->mostrata());
    CHECK(!v.lezione()->riuscita());
    LibroDiScuola l("");
    l.tornati(*v.lezione());
    CHECK(l.in_pagella());
    CHECK(l.pagelle().migliore(Tema::virate) == 0);
    v.da_capo();                                 // si rifà la stessa, da zero
    REQUIRE(v.lezione() != nullptr);
    CHECK(!v.finita());
    CHECK(!v.lezione()->mostrata());
    v.sortita(Ordine::scrivi(Compito::caccia, 0, 0, 0, false, 3));
    CHECK(v.lezione() == nullptr);
}

TEST_CASE("scuola: il registro si salva, e il brevetto si apre dopo le prime cinque") {
    const std::string f = (std::filesystem::temp_directory_path() / "ali-prove-scuola.txt").string();
    std::filesystem::remove(f);
    Pagelle p;
    for (const Tema t : {Tema::rullaggio, Tema::decollo, Tema::virate, Tema::atterraggio}) p.segna(t, 0, 25);
    CHECK(!p.aperta(Tema::brevetto));
    p.segna(Tema::spento, 1, 17);
    CHECK(!p.aperta(Tema::brevetto));
    p.segna(Tema::spento, 1, 21), p.segna(Tema::spento, 1, 19);
    CHECK(p.aperta(Tema::brevetto));
    auto o = Obiettivi::leggi("");
    o.scuola(p);
    CHECK(o.conto("lezioni") == 5);
    CHECK(o.conto("brevetto") == 0);
    CHECK(o.nuovi.size() == 1);
    o.scuola(p);                                 // guardarlo due volte non conta doppio
    CHECK(o.conto("lezioni") == 5);
    REQUIRE(p.salva(f));
    const Pagelle q = Pagelle::leggi(f);
    CHECK(q.di(Tema::spento, 1).voto == 21);
    CHECK(q.di(Tema::spento, 1).volte == 3);
    CHECK(q.aperta(Tema::brevetto));
    { std::ofstream(f) << "virate hanriot_hd1 999 2\nboh\nvirate dirigibile 20 1\n"; }
    CHECK(Pagelle::leggi(f).migliore(Tema::virate) <= 30);      // un file scritto male non regala niente
    std::filesystem::remove(f);
}

TEST_CASE("scuola e titolo: si sfogliano, si disegnano, e da ogni riga si va da qualche parte") {
    LibroDiScuola l("");
    using T = LibroDiScuola::Tasto;
    Tela t;
    for (int i = 0; i < Lezione::QUANTE; ++i) {
        l.avanza(0.3), l.disegna(t);
        for (int k = 0; k < 3; ++k) {
            l.premi(T::dopo);
            CHECK(Lezione::si_fa(l.tema(), l.aereo()));
        }
        l.premi(T::giu);
    }
    CHECK(l.tema() == Tema::rullaggio);
    CHECK(l.premi(T::apri) == LibroDiScuola::Fa::vola);
    l.premi(T::su);
    CHECK(l.tema() == Tema::brevetto);
    CHECK(l.premi(T::apri) == LibroDiScuola::Fa::niente);       // non ancora
    CHECK(l.premi(T::esci) == LibroDiScuola::Fa::chiudi);

    PaginaTitolo p("", 0);
    p.grado(2, Regole::nome(2));
    using P = PaginaTitolo::Tasto;
    std::vector<PaginaTitolo::Fa> viste;
    for (int i = 0; i < p.righe(); ++i) viste.push_back(p.premi(P::apri)), p.premi(P::giu);
    std::sort(viste.begin(), viste.end());
    CHECK(std::adjacent_find(viste.begin(), viste.end()) == viste.end());
    CHECK(p.premi(P::dopo) == PaginaTitolo::Fa::grado_piu);
    CHECK(p.alla_porta());
    CHECK(p.scelto() == PaginaTitolo::Fa::esci);
    CHECK(!p.alla_porta());
    for (int i = 0; i < 60; ++i) p.avanza(1 / 60.0);
    p.disegna(t);
    int scuri = 0;
    for (int x = 30; x < 700; ++x) scuri += t.at(x, 60) == rampa::TERRA.in(0);
    CHECK(scuri > 20);                                          // l'insegna c'è
}
