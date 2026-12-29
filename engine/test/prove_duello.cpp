// L'avversario, lo schianto, il teatro, il registro di volo e il rapporto

#include <algorithm>
#include <cstdio>
#include <doctest.h>
#include <filesystem>
#include <fstream>

#include "../app/rapporto.hpp"
#include "../app/volo.hpp"
#include "nucleo/avversario.hpp"
#include "nucleo/registro.hpp"

using namespace kots;

namespace {
Scheda leggi(const char* n) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"); }

// Un bersaglio che ondeggia in quota: chi lo insegue deve chiudere, mirare e colpire, senza rompersi e senza cadere in vite
void caccia(const char* chi, const char* preda) {
    int presi = 0;
    for (const int seme : {2, 3}) {
        CAPTURE(seme);
        Scena s(static_cast<std::uint64_t>(2000 + seme));
        const double g = seme * 2.399;
        s.metti(Velivolo::costruisci(leggi(chi), static_cast<std::uint64_t>(3 + seme)), {0, 0, 1300}, g, 44);
        s.metti(Velivolo::costruisci(leggi(preda), static_cast<std::uint64_t>(50 + seme)), {500 * std::cos(g * 1.7), 500 * std::sin(g * 1.7), 1250}, g + 2.0 + seme, 42);
        Avversario x;
        x.bravura = 0.6;
        Automatico p;
        p.quota = 1250;
        while (s.t < 100 && s.centri.size() < 4) {
            p.prua = g + 0.9 * std::sin(s.t * 0.12);
            s.corpi[0].comandi = x.comanda(s.corpi[0], s.corpi[1], s), s.corpi[1].comandi = p.comanda(s.corpi[1]);
            s.passo();
        }
        presi += s.centri.size() >= 4;
        CHECK(s.corpi[0].comandabile());
        CHECK(s.corpi[0].pezzi_attivi() == Velivolo::costruisci(leggi(chi)).pezzi_attivi());
        CHECK(x.viti == 0);
    }
    CHECK(presi >= 1);
}
}  // namespace

TEST_CASE("avversario: l'Hanriot raggiunge un bersaglio che ondeggia e lo colpisce, tutto intero") { caccia("hanriot_hd1", "albatros_d3_oef153"); }
TEST_CASE("avversario: l'Albatros raggiunge un bersaglio che ondeggia e lo colpisce, tutto intero") { caccia("albatros_d3_oef153", "hanriot_hd1"); }
TEST_CASE("avversario: l'Aviatik raggiunge un bersaglio che ondeggia e lo colpisce, tutto intero") { caccia("aviatik_d1", "hanriot_hd1"); }
TEST_CASE("avversario: lo SPAD raggiunge un bersaglio che ondeggia e lo colpisce, tutto intero") { caccia("spad7", "albatros_d3_oef153"); }
TEST_CASE("avversario: lo SPAD XIII raggiunge un bersaglio che ondeggia e lo colpisce, tutto intero") { caccia("spad13", "albatros_d3_oef153"); }
TEST_CASE("avversario: il Phönix raggiunge un bersaglio che ondeggia e lo colpisce, tutto intero") { caccia("phonix_d1", "hanriot_hd1"); }
TEST_CASE("avversario: il Camel raggiunge un bersaglio che ondeggia e lo colpisce, tutto intero") { caccia("sopwith_camel", "albatros_d3_oef153"); }

TEST_CASE("avversario: chi non vede piu l'altro non lo insegue, chi e senza colpi torna a casa") {
    Scena s(5);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1300}, 0, 44);
    s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 4), {9000, 0, 1300}, 0, 44);
    Avversario x;
    s.avanza(2, [&](Scena& z) { z.corpi[0].comandi = x.comanda(z.corpi[0], z.corpi[1], z); });
    CHECK_FALSE(x.vede);
    CHECK(x.fa == Avversario::Fa::cerca);
    for (auto& a : s.corpi[0].armi) a.colpi = 0;
    s.avanza(1, [&](Scena& z) { z.corpi[0].comandi = x.comanda(z.corpi[0], z.corpi[1], z); });
    CHECK(x.fa == Avversario::Fa::rientra);
}

TEST_CASE("schianto: la terra assorbe l'urto, i rottami non rimbalzano in cielo e resta una buca") {
    for (const char* n : {"hanriot_hd1", "albatros_d3_oef153"}) {
        CAPTURE(n);
        Scena s(11);
        s.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 220}, 0.4, 85, -1.45);
        s.avanza(4);
        CHECK(s.corpi.size() > 10);
        double su = 0, alto = 0, profondo = 0;
        for (int k = 0; k < 40; ++k) {
            s.avanza(0.1);
            for (const auto& c : s.corpi) su = std::max(su, c.vel.z), alto = std::max(alto, c.pos.z), profondo = std::min(profondo, c.pos.z);
        }
        CHECK(su < 25);            // prima della correzione: 170 m/s
        CHECK(alto < 40);
        CHECK(profondo > -9);
        double fermi = 0;
        for (const auto& c : s.corpi) {
            fermi += norma(c.vel) < 1.0;
            CHECK(c.pos.z > -1.2);
        }
        CHECK(fermi > 0.8 * static_cast<double>(s.corpi.size()));
        REQUIRE_FALSE(s.buche.empty());
        CHECK(s.buche[0].r() > 1.0);
        CHECK(s.buche[0].r() < 4.0);
    }
}

TEST_CASE("schianto: il contatto tolto prima dell'urto salva piu spesso dal fuoco") {
    int fuochi[2]{};
    for (int k = 0; k < 2; ++k)
        for (int g = 0; g < 32; ++g) {
            Scena s(static_cast<std::uint64_t>(300 + g));
            s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 45}, 0, 45, -1.0);
            s.avanza(2.6, [&](Scena& z) { z.corpi[0].comandi.contatto = k == 0, z.corpi[0].comandi.manetta = k == 0 ? 0.8 : 0.0; });
            bool brucia = false;
            for (const auto& c : s.corpi) brucia |= c.fuoco_massimo() > 0.1;
            fuochi[k] += brucia;
        }
    CAPTURE(fuochi[0]);
    CAPTURE(fuochi[1]);
    CHECK(fuochi[0] > fuochi[1]);
    CHECK(fuochi[0] >= 5);
}

TEST_CASE("schianto: la vampata e grande quanto la benzina che c'era, senza benzina non c'e") {
    auto cade = [](double pieno) {
        Scena s(5);
        auto v = Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), 3);
        for (auto& t : v.serbatoi) t.kg *= pieno;
        v.incendia(v.id.sup[0][1], 0.6);             // arriva gia in fiamme: dove c'e benzina, divampa
        s.metti(std::move(v), {0, 0, 200}, 0.4, 70, -1.3);
        s.avanza(4);
        double kg = 0;
        for (const auto& c : s.corpi) kg += c.vampata;
        return kg;
    };
    const double niente = cade(0), poca = cade(0.3), tanta = cade(1);
    CHECK(niente == 0);
    CHECK(poca > 2);
    CHECK(tanta > 2.2 * poca);
}

TEST_CASE("teatro: fiumi, mare, paesi e fronte stanno dove devono") {
    const Teatro& te = Teatro::piave();
    const V3 treviso = te.da_geo(45.666, 12.245), venezia = te.da_geo(45.437, 12.335), conegliano = te.da_geo(45.887, 12.297), mare = te.da_geo(45.42, 12.75);
    CHECK(te.nostra(treviso.x, treviso.y));
    CHECK(te.nostra(venezia.x, venezia.y));
    CHECK_FALSE(te.nostra(conegliano.x, conegliano.y));
    CHECK(te.dal_fronte(treviso.x, treviso.y) > 8000);
    CHECK(te.terreno(mare.x, mare.y) == Terreno::acqua);
    CHECK(te.dove(treviso.x, treviso.y).find("Treviso") != std::string::npos);
    double la = 0, lo = 0;
    te.in_geo(treviso, la, lo);
    CHECK(la == doctest::Approx(45.666).epsilon(1e-6));
    CHECK(lo == doctest::Approx(12.245).epsilon(1e-6));
    // da Treviso a Conegliano si attraversa il Piave una volta, e il fronte cambia segno lì
    int bagnati = 0, cambi = 0;
    bool prima = false, nostra = true;
    for (int i = 0; i <= 2000; ++i) {
        const V3 p = treviso + (conegliano - treviso) * (i / 2000.0);
        const auto q = te.qui(p.x, p.y);
        const bool a = q.fiume < 0 && q.largo > 100, n = te.nostra(p.x, p.y);
        bagnati += a && !prima, cambi += n != nostra, prima = a, nostra = n;
    }
    CHECK(bagnati == 1);
    CHECK(cambi == 1);
    for (const auto& c : te.campi) {
        CAPTURE(c.nome);
        CHECK(te.nostra(c.x, c.y) == c.nostro);
    }
}

TEST_CASE("registro: riconosce i fatti, li mette in ordine, si salva e si rilegge uguale") {
    Volo v(0);
    v.automatico();
    Tasti t;
    auto vola = [&](double s) { for (int i = 0; i < static_cast<int>(s * 60); ++i) v.avanza(1 / 60.0, t); };
    vola(3), v.danno(Danno::ruota), vola(3), v.danno(Danno::fuoco), vola(4);
    const auto r = v.rapporto();
    const Registro& g = r->registro();
    auto c_e = [&](Azione a) { return std::any_of(g.momenti.begin(), g.momenti.end(), [&](const Momento& m) { return m.azione == a; }); };
    CHECK(c_e(Azione::partenza));
    CHECK(c_e(Azione::pezzo));
    CHECK(c_e(Azione::incendio));
    CHECK(g.campioni.size() == doctest::Approx(100).epsilon(0.04));
    CHECK(g.somma.pezzi_persi >= 1);
    CHECK(g.somma.percorsi > 300);
    for (std::size_t i = 1; i < g.momenti.size(); ++i) CHECK(g.momenti[i].t >= g.momenti[i - 1].t - 0.7);
    CHECK(g.ora(g.da()) == "06:30:00");
    const Campione a = g.a(2.05), b = g.a(2.0), c = g.a(2.1);      // fra due campioni si passa dolcemente
    CHECK(static_cast<double>(a.x) == doctest::Approx(0.5 * static_cast<double>(b.x + c.x)).epsilon(0.001));
    CHECK(norma(g.a(5).pos() - g.a(4.9).pos()) < 8);

    const std::string f = (std::filesystem::temp_directory_path() / ("kots_prova_" + std::to_string(std::hash<const void*>{}(&g)) + ".volo")).string();
    REQUIRE(g.salva(f));
    const Registro l = Registro::leggi(f);
    CHECK(l.aereo == g.aereo);
    REQUIRE(l.campioni.size() == g.campioni.size());
    REQUIRE(l.momenti.size() == g.momenti.size());
    CHECK(l.campioni.back().x == g.campioni.back().x);
    CHECK(l.momenti.back().titolo == g.momenti.back().titolo);
    CHECK(l.somma.esito == g.somma.esito);
    std::filesystem::resize_file(f, std::filesystem::file_size(f) / 2);      // un file rotto si rifiuta, non manda in terra il gioco
    CHECK_THROWS_AS(Registro::leggi(f), std::runtime_error);
    { std::ofstream(f, std::ios::binary) << "non sono un registro"; }
    CHECK_THROWS_AS(Registro::leggi(f), std::runtime_error);
    std::filesystem::remove(f);
}

TEST_CASE("registro: un aereo che tocca terra col pilota morto e una caduta, mai un atterraggio") {
    Volo v(0);
    v.automatico();
    Tasti t;
    for (int i = 0; i < 60 * 60; ++i) {
        if (i == 180) v.danno(Danno::fuoco);
        v.avanza(1 / 60.0, t);
    }
    const auto r = v.rapporto();
    const auto& g = r->registro();
    const auto quanti = [&](Azione a) { return std::count_if(g.momenti.begin(), g.momenti.end(), [&](const Momento& m) { return m.azione == a; }); };
    INFO(g.somma.esito);
    REQUIRE(g.somma.esito.find("pilota morto") == 0);
    CHECK(quanti(Azione::atterraggio) == 0);
    CHECK(quanti(Azione::caduta) == 1);
}

TEST_CASE("rapporto: i riquadri non si coprono, i tasti portano ai momenti, il disegno e sempre lo stesso") {
    Volo v(1);
    v.automatico();
    Tasti t;
    for (int i = 0; i < 60 * 9; ++i) {
        if (i == 120) v.danno(Danno::ala);
        if (i == 240) v.danno(Danno::acqua);
        if (i == 360) v.danno(Danno::pilota);
        v.avanza(1 / 60.0, t);
    }
    auto r = v.rapporto();
    const auto& g = r->registro();
    REQUIRE(g.momenti.size() >= 4);
    CHECK(r->riquadri().size() == g.momenti.size());
    for (std::size_t i = 0; i < r->riquadri().size(); ++i)
        for (std::size_t j = 0; j < i; ++j) {
            const auto &a = r->riquadri()[i], &b = r->riquadri()[j];
            const int stacco = std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
            CHECK(stacco >= 23);
        }
    r->premi(Rapporto::Tasto::avanti);
    CHECK(r->scelto() == 0);
    r->premi(Rapporto::Tasto::avanti);
    CHECK(r->scelto() == 1);
    CHECK(r->t() == doctest::Approx(std::max(g.da(), g.momenti[1].t - 2)).epsilon(0.01));
    r->clicca(r->riquadri().back().x + 5, r->riquadri().back().y + 5);
    CHECK(r->scelto() == r->riquadri().back().k);
    Tela a, b;
    r->disegna(a);
    int diversi = 0;
    for (const auto tasto : {Rapporto::Tasto::foglio, Rapporto::Tasto::foglio, Rapporto::Tasto::foglio}) r->premi(tasto);
    r->disegna(b);
    for (int y = 0; y < ALTEZZA_TELA; ++y) diversi += !std::equal(a.riga(y), a.riga(y) + LARGHEZZA_TELA, b.riga(y));
    CHECK(diversi == 0);
    for (int k = 0; k < static_cast<int>(g.momenti.size()); ++k) {           // ogni cartolina ha un quadro, non una tinta sola
        const Tela& c = r->cartolina(k);
        bool usati[256]{};
        for (int y = 12; y < 130; ++y)
            for (int x = 12; x < 150; ++x) usati[c.at(x, y)] = true;
        CHECK(std::count(std::begin(usati), std::end(usati), true) > 25);
    }
    r->premi(Rapporto::Tasto::fine), r->premi(Rapporto::Tasto::lontano), r->disegna(b);
    r->premi(Rapporto::Tasto::pausa);          // in fondo: ricomincia
    CHECK(r->t() == doctest::Approx(g.da()));
}
