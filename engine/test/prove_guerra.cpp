// La guerra a terra: le batterie sparano su quello che i loro hanno visto, con le granate che hanno.
#include <algorithm>
#include <map>
#include <doctest.h>

#include "nucleo/bollettino.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/classifica.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

TEST_CASE("guerra a terra: a parità di seme e di giorni è sempre la stessa") {
    Fronte a(1918), b(1918);
    a.porta(giorno_di(1918, 3, 20), 12), b.porta(giorno_di(1918, 2, 1), 9), b.porta(giorno_di(1918, 3, 20), 12);
    REQUIRE(a.terra().v.size() == b.terra().v.size());
    REQUIRE(a.tiri().size() == b.tiri().size());
    double d = 0;
    for (std::size_t i = 0; i < a.terra().v.size(); ++i) d += std::abs(a.terra().v[i].scorta - b.terra().v[i].scorta) + norma(a.terra().v[i].p - b.terra().v[i].p);
    CHECK(d == 0);
}

TEST_CASE("guerra a terra: le scorte non vanno mai sotto zero, e la battaglia le consuma") {
    Fronte f(1918);
    double prima = 0, dopo = 0;
    auto media = [&] { double s = 0; int n = 0; for (const auto& b : f.terra().v) if (!b.deposito && !b.nostra && !b.finta) s += b.scorta, ++n; return s / std::max(1, n); };
    for (int g = giorno_di(1918, 6, 10); g <= giorno_di(1918, 6, 24); ++g) {
        f.porta(g, 12);
        for (const auto& b : f.terra().v) { CAPTURE(b.scorta); CAPTURE(b.fuori); CAPTURE(b.quanti); CAPTURE(b.deposito); REQUIRE((b.scorta >= 0 && b.fuori >= 0 && b.fuori <= b.quanti + 1e-9)); }
        if (g == giorno_di(1918, 6, 14)) prima = media();
        if (g == giorno_di(1918, 6, 22)) dopo = media();
    }
    CHECK(dopo < 0.7 * prima);
}

TEST_CASE("guerra a terra: gli ordini di fuoco stanno in ordine, a tiro, e partono da chi può sparare") {
    Fronte f(1918);
    f.porta(giorno_di(1918, 5, 10), 12);
    REQUIRE(f.tiri().size() > 20);
    double ora = -1;
    for (const auto& o : f.tiri()) {
        CHECK(o.ora >= ora);
        ora = o.ora;
        CHECK((o.pezzi > 0 && o.colpi > 0 && o.minuti > 0));
        CHECK(std::hypot(o.su.x - o.da.x, o.su.y - o.da.y) < 14500);
        CHECK(Teatro::piave().nostra(o.da.x, o.da.y) == o.nostra);
    }
}

TEST_CASE("guerra a terra: un deposito bruciato da chi vola affama le sue batterie") {
    const int g = giorno_di(1918, 6, 14);         // la vigilia: con le batterie piene e il fronte tranquillo tre notti senza carri si sentono appena
    Fronte a(1918), b(1918);
    a.porta(g, 12), b.porta(g, 12);
    // il deposito nemico che ne nutre di più
    const Postazione* d = nullptr;
    int quante = 0;
    for (const auto& x : a.terra().v) {
        if (!x.deposito || x.nostra || x.al < g + 12) continue;
        int n = 0;
        for (const auto& y : a.terra().v) n += !y.deposito && !y.finta && y.da == x.chi;
        if (n > quante) quante = n, d = &x;
    }
    REQUIRE(d);
    const auto chi = d->chi;
    const V3 p = d->p;
    Intervento i;
    i.giorno = g, i.ora = 12;
    i.voci.push_back({Cenno::Che::colpita, VOI_ALLEATI, -1, 100, p, 20});
    b.registra("", i);
    REQUIRE(b.terra().v.size() == a.terra().v.size());
    std::vector<std::int64_t> sue;                         // le sue batterie, per nome: senza il loro deposito possono trovarne un altro
    for (const auto& y : a.terra().v) if (!y.deposito && !y.finta && y.da == chi) sue.push_back(y.chi);
    const auto scorte = [&](const Fronte& f) { double s = 0; for (const auto& y : f.terra().v) if (std::find(sue.begin(), sue.end(), y.chi) != sue.end()) s += y.scorta; return s; };
    b.porta(g + 1, 12), a.porta(g + 1, 12);
    a.porta(g + 4, 12), b.porta(g + 4, 12);
    MESSAGE("batterie servite: ", quante, ", granate ", scorte(a), " contro ", scorte(b));
    CHECK(scorte(b) < 0.8 * scorte(a));
}

TEST_CASE("guerra a terra: colonne sulle strade della propria parte, di notte più che di giorno") {
    Fronte f(1918);
    const Teatro& te = Teatro::piave();
    int buio = 0, luce = 0, treni = 0, carri = 0;
    for (int g = giorno_di(1918, 5, 8); g < giorno_di(1918, 5, 14); ++g) {
        f.porta(g, 12);
        const auto v = guerra::convogli(f.terra(), g, f.seme()), w = guerra::convogli(f.terra(), g, f.seme());
        REQUIRE(v.size() == w.size());
        for (std::size_t k = 0; k < v.size(); ++k) {
            const auto& c = v[k];
            REQUIRE(c.via.size() >= 2);
            CHECK((c.parte == w[k].parte && c.carri >= (c.sella == Sella::moto ? 1 : 3)));      // un portaordini va da solo
            for (const V3 q : c.via) REQUIRE(te.nostra(q.x, q.y) == c.nostra);
            if (c.treno) { ++treni; continue; }
            ++carri;
            for (std::size_t j = 0; j + 1 < c.via.size(); ++j) REQUIRE(std::hypot(c.via[j + 1].x - c.via[j].x, c.via[j + 1].y - c.via[j].y) < 420);
            (c.parte < alba_di(g) || c.parte > tramonto_di(g) ? buio : luce) += 1;
        }
    }
    MESSAGE("colonne ", carri, ", treni ", treni, "; partite al buio ", buio, ", di giorno ", luce);
    CHECK((carri > 10 && treni > 10));
    CHECK(buio > 3 * luce);
}

TEST_CASE("guerra a terra: una colonna cammina, e un carro a pezzi la ferma") {
    Scena z(7);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno()), z.orologio = {giorno_di(1918, 5, 10), 10, true};
    Convoglio c;
    const auto& s = Teatro::piave().strade[0];
    c.via = {{s.n[0].x, s.n[0].y, 0}, {s.n[0].x + 2000, s.n[0].y, 0}}, c.nostra = true, c.carri = 5, c.parte = z.ora() - 0.1;
    z.guerra({}, {c});
    REQUIRE(z.retrovie.size() == 1);
    for (int i = 0; i < 60; ++i) z.avanza(1 / 60.0);
    auto& r = z.retrovie[0];
    REQUIRE(r.montata);
    REQUIRE(r.cose.size() == 5);
    const V3 testa = r.cose[0].pos, coda = r.cose[4].pos;
    for (int i = 0; i < 60 * 20; ++i) z.avanza(1 / 60.0);
    CHECK(norma(r.cose[0].pos - testa) == doctest::Approx(25).epsilon(0.05));
    CHECK(norma(r.cose[4].pos - coda) == doctest::Approx(25).epsilon(0.05));
    r.cose[2].rotta = 0.9;
    const V3 rotto = r.cose[2].pos;
    for (int i = 0; i < 60 * 60; ++i) z.avanza(1 / 60.0);
    CHECK(norma(r.cose[2].pos - rotto) < 0.2);
    CHECK(norma(r.cose[0].pos - testa) > 90);              // chi sta davanti va avanti
    CHECK(norma(r.cose[4].pos - rotto) > 12);              // chi sta dietro si accoda, e non ci passa attraverso
    CHECK(norma(r.cose[4].pos - rotto) < 30);
}

TEST_CASE("guerra a terra: una bomba nelle piazzole resta scritta, e il giorno dopo quella batteria spara meno") {
    const int g = giorno_di(1918, 5, 10);
    Fronte f(1918);
    f.porta(g, 10);
    const auto retro = f.retrovie(g);
    // un ordine di bombardamento che tocchi a una batteria
    for (std::uint64_t seme = 1; seme < 60; ++seme) {
        const Ordine o = Ordine::scrivi(Compito::bombardamento, 2, 0, 0, false, seme, g, 10, CARICO_DEL_COMANDO, nullptr, &retro);
        const Postazione* b = guerra::vicino(f.terra(), (o.meta + o.meta_b) * 0.5, 5, false, false);
        if (!b) continue;
        const auto chi = b->chi;
        Sortita s(o);
        s.fronte = &f;
        auto z = s.apri();
        Retrovia* r = nullptr;
        for (auto& x : z->retrovie) if (x.chi == chi) r = &x;
        REQUIRE(r);
        if (!r->montata) r->monta(Teatro::piave(), z->campagna), r->gia = r->fuori();
        auto conta = [&] { int n = 0; for (const auto& v : s.racconta(*z).voci) n += v.che == Cenno::Che::colpita; return n; };
        CHECK(conta() == 0);
        int k = 0;
        for (auto& c : r->cose) if (c.tipo == Arredo::piazzola && k++ < 3) c.rotta = 1;
        CHECK(conta() == 0);                               // l'hanno rotta altri: non è opera di chi gioca
        z->colpiti_da_te.push_back(r->cose[0].pos);
        for (const auto& c : r->cose) if (c.tipo == Arredo::piazzola) z->colpiti_da_te.push_back(c.pos);
        REQUIRE(conta() == 1);
        Intervento i = s.racconta(*z);
        const double prima = f.terra().trova(chi)->in_piedi();
        f.registra("", i), f.porta(g, 14);
        CHECK(f.terra().trova(chi)->in_piedi() < prima - 1.5);
        return;
    }
    FAIL("nessun ordine contro una batteria");
}

TEST_CASE("comandi: ogni mattina ogni settore ha il suo, dalle due parti, e sceglie solo fra quello che sa") {
    Fronte f(1918), h(1918);
    const auto n = Schieramento::piave().settori.size();
    std::array<int, MIRE> scelte{};
    int cambi = 0, giorni = 0;
    std::vector<Disegno> era;
    for (int g = giorno_di(1918, 2, 1); g < giorno_di(1918, 7, 10); g += 1) {
        f.porta(g, 6);
        const auto& v = f.terra().comandi;
        REQUIRE(v.size() == 2 * n);
        ++giorni;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const auto& d = v[i];
            ++scelte[static_cast<std::size_t>(d.che)];
            CHECK(!d.perche.empty());
            CHECK(d.dal <= g);
            CHECK((d.visto >= 0 && d.visto <= 1.0001 && d.granate >= 0 && d.granate <= 1.0001));
            for (const auto& [chi, deposito] : {std::pair{d.batteria, false}, std::pair{d.deposito, true}}) {
                if (!chi) continue;
                const Postazione* p = f.terra().trova(chi);        // un bersaglio è nemico, è segnato sulla carta, e sta davanti a lui
                REQUIRE(p);
                CHECK((p->nostra != d.alleati && p->nota >= 0.5 && p->deposito == deposito && p->settore == d.settore));
            }
            if (!era.empty()) cambi += era[i].che != d.che;
        }
        era = v;
    }
    int usate = 0;
    for (int k : scelte) usate += k > 0;
    MESSAGE("intenzioni usate ", usate, ", cambi al giorno ", cambi / static_cast<double>(giorni));
    CHECK(usate >= 6);
    CHECK(cambi < 4 * giorni);                             // un comando non cambia idea ogni mattina
    CHECK(cambi > giorni / 3);
    h.porta(giorno_di(1918, 5, 3), 6), f.porta(giorno_di(1918, 5, 3), 20);
    for (std::size_t i = 0; i < 2 * n; ++i) CHECK((h.terra().comandi[i].che == f.terra().comandi[i].che && h.terra().comandi[i].batteria == f.terra().comandi[i].batteria));
}

TEST_CASE("comandi: un deposito portato a casa sulle lastre diventa un bersaglio, e qualcuno ci va") {
    int presi = 0, voluti = 0, prove = 0, colpiti = 0;
    for (int seme : {1918, 7, 42, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14}) {
        const int g = giorno_di(1918, 5, 4);
        Fronte a(static_cast<std::uint64_t>(seme));
        a.porta(g, 10);
        const auto terra = a.terra();
        for (int s = 0; s < 5; ++s) {
            const Postazione* d = nullptr;                 // uno che gli alleati non conoscono, davanti a un comando che non ne conosce
            for (const auto& x : terra.v) if (x.deposito && !x.nostra && x.settore == s && x.nota < 0.1 && x.al > g + 12) { d = &x; break; }
            if (!d || comandi::di(terra.comandi, true, s)->depositi > 0) continue;
            ++prove;
            Fronte b(static_cast<std::uint64_t>(seme));
            Intervento i;
            i.giorno = g, i.ora = 10;
            i.voci.push_back({Cenno::Che::scoperta, VOI_ALLEATI, -1, 0.95, d->p, 60});
            b.porta(g, 10), b.registra("", i), b.porta(g + 1, 6);
            const Disegno* c = b.vuole(true, sulla_linea(comandi::metro_di(d->p), -8000));
            REQUIRE(c);
            CHECK(c->depositi >= 1);
            CHECK((c->deposito == d->chi || c->depositi > 1));        // se è l'unico che conosce, vuole quello; se ne conosce altri può preferirne uno che serve più cannoni
            voluti += c->deposito == d->chi;
            bool preso = false;
            for (int k = 1; k < 9; ++k) {
                b.porta(g + k, 24);
                for (const auto& u : b.oggi()) preso |= !u.annullata && norma(u.meta - V3{d->p.x, d->p.y, 0}) < 5;
            }
            presi += preso;
            for (const auto& n : b.cronaca()) colpiti += n.testo.find("vostre lastre") != std::string::npos;
        }
    }
    MESSAGE("depositi portati a casa ", prove, ", voluti il giorno dopo ", voluti, ", attaccati in otto giorni ", presi, ", saltati ", colpiti);
    REQUIRE(prove >= 5);
    CHECK(voluti >= 1);
    CHECK(presi >= 1);
}

TEST_CASE("comandi: chi conosce le batterie nemiche il 15 giugno comincia prima di loro") {
    const int g = giorno_di(1918, 6, 14);
    Fronte a(1918), b(1918);
    a.porta(g, 18), b.porta(g, 18);
    Intervento i;
    i.giorno = g, i.ora = 17;
    int s = 0, meno = 1 << 20;                             // il settore dove se ne sa di meno
    for (const auto& d : a.terra().comandi) if (d.alleati && d.batterie < meno) meno = d.batterie, s = d.settore;
    for (const auto& x : a.terra().v) if (!x.deposito && !x.nostra && !x.finta && x.settore == s) i.voci.push_back({Cenno::Che::scoperta, VOI_ALLEATI, -1, 0.95, x.p, 60});
    REQUIRE(i.voci.size() > 6);
    b.registra("", i), a.porta(g + 1, 12), b.porta(g + 1, 12);
    const auto prima = [&](const Fronte& f) { int n = 0; for (const auto& o : f.tiri()) n += o.nostra && o.che == Fuoco::controbatteria && o.ora > 2 && o.ora < 3 && f.terra().trova(o.chi)->settore == s; return n; };
    MESSAGE("batterie che tirano prima delle tre: ", prima(a), " senza lastre, ", prima(b), " con le lastre");
    CHECK(prima(b) > prima(a) + 3);
}

TEST_CASE("comandi: l'ordine di volo va dove vuole il comando, tre volte su cinque, e dice perché") {
    const int g = giorno_di(1918, 5, 22);
    Fronte f(1918);
    f.porta(g, 8);
    const auto retro = f.retrovie(g);
    const Disegno* d = nullptr;
    for (const auto& x : f.terra().comandi) if (x.alleati && x.batteria && x.deposito && Schieramento::piave().settori[static_cast<std::size_t>(x.settore)].nome == "montello") d = &x;
    REQUIRE(d);
    for (Compito c : {Compito::fotografie, Compito::artiglieria, Compito::bombardamento}) {
        int voluti = 0;
        for (std::uint64_t seme = 1; seme <= 40; ++seme) {
            const Ordine o = Ordine::scrivi(c, 2, 0, 0, false, seme, g, 9, CARICO_DEL_COMANDO, nullptr, &retro, d);
            const Ordine q = Ordine::scrivi(c, 2, 0, 0, false, seme, g, 9, CARICO_DEL_COMANDO, nullptr, &retro);
            CHECK(!q.voluto);
            CHECK(o.voluto == !o.perche.empty());
            voluti += o.voluto;
            if (!o.voluto) CHECK(norma(o.meta - q.meta) < 1);
            else if (c != Compito::fotografie) CHECK(norma((o.meta + o.meta_b) * 0.5 - (c == Compito::artiglieria ? d->batteria_p : d->deposito_p)) < 5);
        }
        CHECK(voluti > 14);
        CHECK(voluti < 34);
    }
}

TEST_CASE("linea: fuori dalle due battaglie è il fiume, e tutto misura come prima") {
    Fronte f(1918);
    f.porta(giorno_di(1918, 5, 20), 10);
    CHECK(!f.linea().mossa());
    const Teatro& te = Teatro::piave();
    for (const auto& p : te.paesi) CHECK(f.linea().dal(p.x, p.y) == te.dal_fronte(p.x, p.y));
    Linea l;
    l.avanti.fill(2000);
    for (const auto& p : te.paesi) CHECK(l.dal(p.x, p.y) == doctest::Approx(te.dal_fronte(p.x, p.y) + 2000).epsilon(0.001));
    CHECK(l.tracciato(te.ovest, te.sud, te.est, te.nord, 1000).size() > 60);
    for (const auto& [a, b] : l.tracciato(te.ovest, te.sud, te.est, te.nord, 1000)) {
        CHECK(std::abs(l.dal(a.x, a.y)) < 2000);
        const V3 v = b - a, m = (a + b) * 0.5;             // a sinistra gli alleati
        if (norma(v) > 300) CHECK(l.nostra(m.x - v.y / norma(v) * 900, m.y + v.x / norma(v) * 900));
    }
}

TEST_CASE("linea: a destino chiuso va com'è andata, giorno per giorno") {
    Fronte f(7);
    f.storico = true;
    const auto di = [&](const char* nome) { for (const auto& p : Teatro::piave().paesi) if (p.nome.starts_with(nome)) return f.linea().nostra(p.x, p.y); FAIL(nome); return false; };
    f.porta(giorno_di(1918, 6, 15), 12);
    CHECK(!di("Nervesa"));                                 // presa il primo giorno
    f.porta(giorno_di(1918, 6, 18), 12);
    CHECK((!di("Fossalta") && !di("Zenson") && di("Spresiano") && di("Monastier")));
    CHECK(linea::chilometri(f.linea(), false) > 70);
    f.porta(giorno_di(1918, 6, 22), 12);
    CHECK(di("Nervesa"));                                  // il Montello è sgombrato la sera del ventuno
    f.porta(giorno_di(1918, 6, 24), 12);
    CHECK(!f.linea().mossa());
    f.porta(giorno_di(1918, 10, 28), 12);
    CHECK((di("Cimadolmo") && !di("Susegana") && !di("Vittorio")));
    f.porta(giorno_di(1918, 10, 30), 12);
    CHECK(di("Vittorio"));
    CHECK(di("Conegliano"));
    CHECK(!di("Sacile"));
    CHECK(!di("Feltre"));
    f.porta(giorno_di(1918, 11, 2), 12);
    CHECK((di("Sacile") && di("Feltre") && di("Portogruaro")));
    int prese = 0;
    for (const auto& n : f.cronaca()) prese += n.che == Notizia::Che::linea;
    CHECK(prese > 25);
}

TEST_CASE("linea: nessuno resta dalla parte sbagliata, né cannoni né aerei né palloni") {
    for (bool storico : {true, false}) {
        Fronte f(42);
        f.storico = storico;
        int presi[2]{};
        for (int g : {giorno_di(1918, 6, 15), giorno_di(1918, 6, 16), giorno_di(1918, 6, 17), giorno_di(1918, 6, 18), giorno_di(1918, 6, 20), giorno_di(1918, 6, 22), giorno_di(1918, 10, 28), giorno_di(1918, 10, 29), giorno_di(1918, 10, 30), giorno_di(1918, 10, 31), giorno_di(1918, 11, 2), giorno_di(1918, 11, 4)}) {
            f.porta(g, 12);
            const Linea& l = f.linea();
            for (int p : {0, 1}) presi[p] += f.terra().conti.at(g).presi[p];
            for (const auto& b : f.terra().v) CHECK(l.nostra(b.p.x, b.p.y) == b.nostra);
            for (const auto& r : f.retrovie(g)) if (!r.finta) CHECK(l.nostra(r.p.x, r.p.y) == r.nostra);
            for (const auto& o : f.tiri()) if (o.su.x != 0 && o.che != Fuoco::ponti && o.che != Fuoco::controbatteria) CHECK(l.nostra(o.su.x, o.su.y) != o.nostra);
            for (std::size_t i = 0; i < Schieramento::piave().reparti.size(); ++i) {
                const Reparto& r = Schieramento::piave().reparti[i];
                if (!r.c_e(g)) continue;
                if (const int c = f.campo(static_cast<int>(i)); c >= 0) { const V3 p = Schieramento::piave().luoghi[static_cast<std::size_t>(c)].p; CHECK(l.nostra(p.x, p.y) == alleata(r.parte)); }
                else for (const auto& u : f.oggi()) CHECK((u.annullata || u.reparto != static_cast<int>(i)));
            }
            for (int i = 0; i < 16; ++i) if (f.pallone_su(i)) { const V3 p = posto_pallone(i); CHECK(l.nostra(p.x, p.y) == (i < 8)); }
        }
        MESSAGE(std::string(storico ? "storico" : "aperto"), ": pezzi presi agli alleati ", presi[0], ", agli austro-ungarici ", presi[1]);
        CHECK(presi[1] > 150);
    }
}

TEST_CASE("linea: a destino aperto la testa di ponte dipende da chi le toglie il pane e da chi le toglie i cannoni davanti") {
    // Un seme solo non dice niente: basta un aereo più lento di 8 km/h per spostarlo del trenta per cento. Su venticinque, coi cannoni zittiti la testa di ponte
    // cresce in ventuno, del sei per cento in media [M]: qui se ne guardano dodici. Le passerelle pesano molto di più, e ne bastano quattro.
    double somma[3]{}, quattro = 0;
    int cresce = 0;
    for (int seme = 1; seme <= 12; ++seme) {
        double di[3]{};
        for (int caso = 0; caso < 3; ++caso) {
            if (caso == 1 && seme > 4) continue;
            Fronte f(static_cast<std::uint64_t>(seme));
            for (int d = 14; d <= 25; ++d) {
                const int g = giorno_di(1918, 6, d);
                f.porta(g, 5), di[caso] += linea::chilometri(f.linea(), false);
                Intervento i;
                i.giorno = g, i.ora = 5;
                if (caso == 1) for (std::size_t j = 0; j < passaggi().size(); ++j) if (i.voci.size() < 2 && guerra::su(f.terra(), static_cast<int>(j), g, 5)) i.voci.push_back({Cenno::Che::spezzata, VOI_ALLEATI, -1, 14, passaggi()[j].p, 10});
                if (caso == 2) for (const auto& b : f.terra().v) if (i.voci.size() < 40 && b.nostra && !b.deposito && !b.finta && b.in_piedi() > 1 && b.settore <= 2 && b.linea < 7000) i.voci.push_back({Cenno::Che::colpita, VOI_IMPERIALI, -1, 100, b.p, 10});
                if (caso) f.registra("", i);
            }
            somma[caso] += di[caso];
        }
        if (seme <= 4) quattro += di[0];
        cresce += di[2] > di[0];
    }
    MESSAGE("km² per giorno: ", quattro, " senza nessuno e ", somma[1], " con le passerelle spezzate, in quattro semi; ", somma[0], " e ", somma[2], " con i cannoni italiani zittiti, in dodici; cresce in ", cresce);
    CHECK(somma[1] < quattro * 0.95);
    CHECK(somma[2] > somma[0] * 1.03);
    CHECK(cresce >= 8);
}

TEST_CASE("linea: gli ordini di volo la seguono") {
    Fronte f(1918);
    f.storico = true;
    for (int g : {giorno_di(1918, 6, 18), giorno_di(1918, 10, 29), giorno_di(1918, 10, 30), giorno_di(1918, 10, 31), giorno_di(1918, 11, 1)}) {
        f.porta(g, 9);
        const auto retro = f.retrovie(g);
        const Linea& l = f.linea();
        for (int a : {0, 1, 2, 3}) for (Compito c : {Compito::fotografie, Compito::bombardamento, Compito::artiglieria, Compito::campo, Compito::volantini, Compito::colonna, Compito::agente, Compito::segnali})
            for (std::uint64_t seme = 1; seme <= 12; ++seme) {
                const Ordine o = Ordine::scrivi(c, a, 0, 0, false, seme, g, 9, CARICO_DEL_COMANDO, nullptr, &retro, nullptr, &l);
                if (o.compito != c) continue;                  // quell'aereo quel lavoro non lo fa
                const V3 m = (o.meta + o.meta_b) * 0.5;
                INFO("compito ", static_cast<int>(c), " aereo ", a, " seme ", seme, " giorno ", data_scritta(g), " ", o.luogo);
                CHECK(l.nostra(m.x, m.y) != aereo_nostro(a));
                CHECK(o.giorno == g);
                CHECK((m.x > Teatro::piave().ovest && m.x < Teatro::piave().est && m.y > Teatro::piave().sud && m.y < Teatro::piave().nord));
                CHECK(norma(m) > 1);
            }
    }
}

// ---------------------------------------------------------------- la classifica unica e i bollettini

TEST_CASE("classifica: i posti tornano coi conti, a pari numero pari posto") {
    Fronte f(1918);
    f.porta(giorno_di(1918, 6, 6), 10);
    for (int g = 0; g < static_cast<int>(Gara::QUANTE); ++g) for (int parte : {-1, 0, 1, 2}) for (bool solo : {false, true}) {
        const auto v = classifica::di(f, static_cast<Gara>(g), parte, solo);
        for (std::size_t i = 0; i < v.size(); ++i) {
            const Piazza& z = v[i];
            CHECK(z.quanto == classifica::valore(*z.chi, static_cast<Gara>(g)));
            CHECK((z.quanto > 0 && z.settimana >= 0 && z.settimana <= z.quanto));
            if (i) CHECK((v[i - 1].quanto == z.quanto ? v[i - 1].posto == z.posto : v[i - 1].quanto > z.quanto && z.posto == static_cast<int>(i) + 1));
            if (parte >= 0) CHECK(static_cast<int>(z.chi->parte) == parte);
            if (solo) CHECK((z.chi->stato == Stato::attivo || z.chi->stato == Stato::licenza || z.chi->stato == Stato::ferito));
        }
    }
    for (const auto& p : f.gente()) if (p.stato != Stato::atteso) CHECK((classifica::vittorie_al(p, f.giorno()) == p.vittorie() && std::is_sorted(p.vinti.begin(), p.vinti.end())));
}

TEST_CASE("classifica: il posto di sette giorni fa è quello che si vedeva sette giorni fa") {
    Fronte f(42), prima(42);
    f.porta(giorno_di(1918, 6, 20), 12), prima.porta(giorno_di(1918, 6, 13), 0);
    const auto adesso = classifica::di(f), allora = classifica::di(prima);
    int mossi = 0;
    for (const auto& z : adesso) {
        const Piazza* q = classifica::di_chi(allora, z.chi->id);
        CHECK(z.prima == (q ? q->posto : 0));
        CHECK(z.settimana == z.quanto - (q ? q->quanto : 0));
        mossi += z.prima && z.prima != z.posto;
    }
    CHECK(mossi > 10);                                     // in una settimana di battaglia l'elenco si muove
}

TEST_CASE("classifica: chi è caduto resta fermo, e chi vola è davvero in aria") {
    Fronte f(7);
    f.porta(giorno_di(1918, 5, 1), 12);
    std::map<int, int> fermi;
    for (const auto& p : f.gente()) if (p.stato == Stato::caduto) fermi[p.id] = p.vittorie();
    CHECK(fermi.size() > 20);
    f.porta(giorno_di(1918, 8, 1), 9.5);
    for (const auto& [id, n] : fermi) CHECK(f.persona(id)->vittorie() == n);
    int su = 0;                                            // in un momento solo possono essere pochi: da 0 a 40, in media 14. Se ne guardano otto
    for (int g = 0; g < 2; ++g) for (double ora : {9.5, 10.5, 11.5, 16.5}) {
        f.porta(giorno_di(1918, 8, 1) + g, ora);
        for (const auto& z : classifica::di(f, Gara::voli)) {
            if (!z.vola) continue;
            ++su;
            CHECK(!f.libero(z.chi->id, f.ora(), f.ora()));
        }
    }
    CHECK(su > 30);
}

TEST_CASE("classifica: chi gioca sale, passa gli altri, e il fronte lo scrive") {
    Fronte f(1918);
    const int g = giorno_di(1918, 3, 1);
    f.porta(g, 24);
    const int tanti = 40;                                  // più di chiunque
    for (int i = 0; i < tanti; ++i) {
        Intervento x;
        x.giorno = g + i / 4, x.ora = 10 + i % 4, x.voci = {{Cenno::Che::volo, VOI_ALLEATI, 0, 60, {}, 0}, {Cenno::Che::abbatte, VOI_ALLEATI, -1, 1, {}, 20}};
        f.registra("", x);
    }
    f.porta(g + 11, 12);
    const auto v = classifica::di(f);
    REQUIRE(!v.empty());
    CHECK((v[0].chi->id == VOI_ALLEATI && v[0].posto == 1 && v[0].quanto == tanti));
    int dieci = 0, testa = 0;
    std::string detto;
    for (const auto& n : f.cronaca()) {
        if (n.che != Notizia::Che::classifica || n.chi != VOI_ALLEATI) continue;
        dieci += n.testo.find("primi dieci") != std::string::npos, testa += n.testo.find("solo in testa") != std::string::npos;
        CHECK(n.nostro);
        detto += std::to_string(n.giorno - g) + ": " + n.testo + "\n";
    }
    INFO(detto);
    CHECK((dieci >= 1 && dieci <= 3 && testa >= 1 && testa <= 3));   // chi è appena entrato può essere ripassato, e rientrare
}

TEST_CASE("bollettini: ognuno dice il suo, e i numeri sono quelli del registro") {
    for (bool storico : {false, true}) {
        Fronte f(1918), h(1918);
        f.storico = h.storico = storico;
        const int fine = giorno_di(1918, 11, 1);
        f.porta(fine, 12), h.porta(giorno_di(1918, 6, 25), 12);
        CHECK(f.bollettino(fine).testo[0].empty());        // quello di oggi esce domani
        int nomi = 0, detti = 0, veri = 0;
        for (int g = giorno_di(1917, 11, 10); g < fine; ++g) {
            const auto& b = f.bollettino(g);
            if (g < h.giorno()) CHECK((b.testo[0] == h.bollettino(g).testo[0] && b.testo[1] == h.bollettino(g).testo[1]));       // e non cambia più
            for (int s : {0, 1}) {
                const std::string& x = b.testo[s];
                CHECK((!x.empty() && x.back() == '.' && x.find("  ") == std::string::npos && x.size() < 700));
                const int n = b.chieste[s] - b.palloni_di[s] + b.da_terra[s], persi = s ? b.imperiali_giu : b.alleati_giu;
                if (n > 1 && b.voli) CHECK(x.find(bollettino::in_lettere(n).substr(1) + " velivoli nemici") != std::string::npos);
                if (x.find("sono rientrati") != std::string::npos || x.find("tornati tutti") != std::string::npos) CHECK(persi == 0);
                detti += n, veri += s ? b.alleati_giu : b.imperiali_giu;
            }
            for (int id : b.nominati) {
                const Persona& p = *f.persona(id);
                ++nomi;
                CHECK((p.parte == Bandiera::austriaca && classifica::vittorie_al(p, g) >= bollettino::NOMINA && b.testo[1].find(p.cognome()) != std::string::npos));
                CHECK(b.testo[0].find(p.cognome()) == std::string::npos);
            }
        }
        CHECK(nomi > 3);
        CHECK(detti > veri);                               // si dichiara sempre più di quel che cade
    }
}

TEST_CASE("bollettini: la stessa ritirata, da una parte la vittoria e dall'altra la piena") {
    Fronte f(7);
    f.storico = true;
    f.porta(giorno_di(1918, 7, 1), 12);
    bool ripresa = false, piena = false;
    for (int g = giorno_di(1918, 6, 18); g < giorno_di(1918, 6, 26); ++g) ripresa |= f.bollettino(g).testo[0].find("tutta nostra") != std::string::npos, piena |= f.bollettino(g).testo[1].find("piena") != std::string::npos;
    CHECK((ripresa && piena));
    CHECK((bollettino::in_lettere(21) == "ventuno" && bollettino::in_lettere(28) == "ventotto" && bollettino::in_lettere(33) == "trentatré" && bollettino::in_lettere(3) == "tre"));
}

TEST_CASE("bollettini: in carriera arriva posta, e gli obiettivi se ne accorgono") {
    Carriera::Anagrafe a;
    a.nome = "Prova", a.parte = Bandiera::austriaca, a.giorno = giorno_di(1918, 2, 1), a.clemente = true;
    const auto& rr = Schieramento::piave().reparti;
    for (std::size_t i = 0; i < rr.size(); ++i) if (rr[i].parte == a.parte && rr[i].c_e(a.giorno) && rr[i].lavoro == Mestiere::caccia) { a.reparto = static_cast<int>(i); break; }
    auto c = Carriera::crea("", a);
    REQUIRE(c);
    for (int g = 0; g < 30; ++g) {
        Intervento x;
        x.giorno = c->giorno(), x.ora = 11, x.voci = {{Cenno::Che::volo, VOI_IMPERIALI, a.reparto, 60, {}, 0}, {Cenno::Che::abbatte, VOI_IMPERIALI, -1, 1, {}, 20}};
        if (g % 2 == 0) c->fronte().registra("", x);
        c->domani();
    }
    int nome = 0, bacheca = 0;
    for (const auto& l : c->posta()) nome += l.oggetto == "Il vostro nome nel bollettino", bacheca += l.oggetto == "La classifica in bacheca";
    CHECK((nome == 2 && bacheca >= 3 && bacheca <= 5));      // la decima e la quindicesima
    Obiettivi o;
    o.carriera(*c);
    CHECK((o.conto("dieci") == 1 && o.conto("primo") == 0 && o.conto("bollettino") == 1));
}
