// Il Brandenburg della notte: i carichi, le incendiarie, la fiamma allo scarico, le luci sotto l'ala, gli ordini al buio e chi gli dà la caccia

#include <doctest.h>

#include <algorithm>
#include <cmath>

#include "grafica/notte.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
Velivolo con(const std::string& n, int carico) { Scheda s = leggi(n); return s.appendi(carico), Velivolo::costruisci(s, 3); }
double rastrelliera(const Velivolo& v) { return v.parti[S(v.trova("rastrelliera delle bombe"))].massa; }
const char* const CON_BOMBE[]{"saml_s2", "brandenburg_c1", "caproni_ca3", "aeg_g4", "gotha_g4", "brandenburg_c1_notte", "ufag_c1", "phonix_c1"};
}  // namespace

TEST_CASE("carichi: ogni aereo ha i suoi, pesano quel che dicono, frenano, e si vuotano dal fondo") {
    for (const char* n : CON_BOMBE) {
        const Scheda s = leggi(n);
        CAPTURE(n);
        REQUIRE(s.carichi.size() >= 3);
        const Velivolo vuoto = con(n, -1);
        CHECK(vuoto.bombe == 0);
        for (int k = 0; k < static_cast<int>(s.carichi.size()); ++k) {
            CAPTURE(k);
            const auto& c = s.carichi[S(k)];
            Velivolo v = con(n, k);
            CHECK_FALSE(c.nome.empty());
            CHECK(v.bombe == c.quante());
            CHECK(v.massa() - vuoto.massa() == doctest::Approx(c.peso(c.quante())).epsilon(0.02));
            CHECK(rastrelliera(v) == doctest::Approx(c.peso(c.quante()) + 2));
            CHECK(v.parti[S(v.trova("rastrelliera delle bombe"))].cda.x > vuoto.parti[S(vuoto.trova("rastrelliera delle bombe"))].cda.x);
            Scena z(4);
            z.metti(std::move(v), {0, 0, 900}, 0, 0.8 * s.storia.vmax_kmh / 3.6);
            double prima = z.corpi[0].massa();
            while (z.corpi[0].bombe > 0) {
                auto& q = z.corpi[0];
                const auto& b = q.scheda().bomba(q.bombe - 1);
                const std::size_t in_aria = z.cadute.size();
                z.avanza(1 / 60.0, [](Scena& x) { x.corpi[0].comandi.bombe = !x.corpi[0].comandi.bombe; });
                if (z.cadute.size() == in_aria) continue;
                CHECK(z.cadute.back().kg == doctest::Approx(b.kg));
                CHECK(z.cadute.back().che == b.che);
                CHECK(prima - z.corpi[0].massa() == doctest::Approx(b.kg).epsilon(0.05));
                prima = z.corpi[0].massa();
            }
            CHECK(rastrelliera(z.corpi[0]) == doctest::Approx(2.0));
        }
    }
}

TEST_CASE("carichi: le staffe reggono una richiamata col carico più pesante") {
    for (const char* n : CON_BOMBE) {
        const Scheda s = leggi(n);
        for (int k = 0; k < static_cast<int>(s.carichi.size()); ++k) {
            CAPTURE(n);
            CAPTURE(k);
            Scena z(4);
            z.metti(con(n, k), {0, 0, 1500}, 0, 0.95 * s.storia.vmax_kmh / 3.6);
            double g = 0;
            z.avanza(2.5, [&](Scena& x) { x.corpi[0].comandi.beccheggio = 0.45, x.corpi[0].comandi.manetta = 1, g = std::max(g, x.corpi[0].carico); });
            CHECK(g > 1.8);
            CHECK(z.corpi[0].c_e("rastrelliera delle bombe"));
        }
    }
}

TEST_CASE("notturno: carico è lento, vuoto torna quello delle prove") {
    Velivolo v = con("brandenburg_c1_notte", -1), c = con("brandenburg_c1_notte", 0);
    auto sale = [](Velivolo& q) { double b = -9; for (double k = 0.5; k < 0.9; k += 0.03) if (const auto e = q.equilibrio(160 / 3.6 * k, 0, 1); e.trovato) b = std::max(b, e.salita); return b; };
    CHECK(sale(v) > 1.2 * sale(c));
    CHECK(sale(c) > 2.4);              // col carico pieno deve comunque staccarsi e passare la linea
}

TEST_CASE("scarichi: di notte la fiamma tradisce, il tagliafiamma no; di giorno non conta") {
    auto lontano = [](const char* n, double gas) {
        Scena z(2);
        z.dal_calendario(giorno_di(1918, 7, 9), 23.5, Meteo::sereno());        // quasi luna nuova
        const Scheda s = leggi(n);
        z.metti(Velivolo::costruisci(s, 3), {0, 0, 900}, 0, 0.8 * s.storia.vmax_kmh / 3.6);
        z.avanza(3, [&](Scena& x) { x.corpi[0].comandi.manetta = gas; });
        return std::pair{z.chiaro(z.corpi[0], 900), z.corpi[0].bagliore()};
    };
    const auto giorno = lontano("brandenburg_c1", 1), notte = lontano("brandenburg_c1_notte", 1), piano = lontano("brandenburg_c1", 0.1);
    CHECK(giorno.second > 0.5);
    CHECK(notte.second < 0.2 * giorno.second);
    CHECK(piano.second < 0.6 * giorno.second);
    CHECK(giorno.first > 1.3 * notte.first);
    for (const char* n : {"hanriot_hd1", "albatros_d3_oef153", "saml_s2", "brandenburg_c1", "caproni_ca3", "brandenburg_c1_notte", "aviatik_d1", "ufag_c1", "phonix_c1", "spad7", "spad13", "phonix_d1", "sopwith_camel", "pomilio_pe", "sia7b", "sp3", "nieuport27", "re8", "bristol_f2b", "albatros_d5", "dfw_c5", "aeg_g4", "gotha_g4", "voisin_sit"}) {
        CAPTURE(n);
        const Velivolo v = Velivolo::costruisci(leggi(n), 3);
        const auto b = scarichi_di(v);
        CHECK(b.size() == (v.scheda().bimotore() ? 2u : v.quanti_motori() > 1 ? 18u : v.scheda().motore.rotativo ? 3u : std::string(n) == "ufag_c1" || std::string(n) == "phonix_c1" || std::string(n) == "phonix_d1" || std::string(n) == "pomilio_pe" || std::string(n) == "sia7b" || std::string(n) == "sp3" || std::string(n) == "sva5" ? 6u : v.scheda().fusoliera.stile == "spad" || v.scheda().fusoliera.stile == "re8" || v.scheda().fusoliera.stile == "bristol" ? 2u : 1u));
        for (const auto& q : b) {
            CHECK(norma(q.p - v.sede_n(q.motore).dove) < 2.4);        // i tubi dello SPAD passano l'abitacolo
            CHECK(norma(q.d) == doctest::Approx(1.0));
        }
    }
}

TEST_CASE("luci d'atterraggio: stanno sotto l'ala, se ne vanno con lei, e accese si vedono da lontano") {
    Scena z(2);
    z.dal_calendario(giorno_di(1918, 7, 9), 23.5, Meteo::sereno());
    z.metti(con("brandenburg_c1_notte", -1), {0, 0, 600}, 0, 36);
    auto& v = z.corpi[0];
    REQUIRE(v.ala_faretto[0] >= 0);
    REQUIRE(v.ala_faretto[1] >= 0);
    CHECK(v.parti[S(v.ala_faretto[0])].lato > 0);
    CHECK(v.parti[S(v.ala_faretto[1])].lato < 0);
    CHECK(v.parti[S(v.ala_faretto[0])].piano < 0);
    z.avanza(0.5, [](Scena&) {});
    const double spente = z.chiaro(z.corpi[0], 600);
    CHECK(z.corpi[0].in_luce <= 0);
    z.corpi[0].faretti = true;
    std::vector<Lampada> l;
    luci_di_bordo(l, z.corpi[0], z.t);
    CHECK(std::count_if(l.begin(), l.end(), [](const Lampada& q) { return q.cono > 0; }) == 2);
    z.avanza(0.5, [](Scena&) {});
    CHECK(z.corpi[0].in_luce > 0);
    CHECK(z.chiaro(z.corpi[0], 600) > spente);
    z.corpi[0].parti[S(z.corpi[0].ala_faretto[0])].attiva = false;
    CHECK_FALSE(z.corpi[0].acceso_faretto(0));
    CHECK(z.corpi[0].acceso_faretto(1));
}

TEST_CASE("incendiarie: poco scoppio e molto fuoco. Una tenda accanto brucia, sull'acqua non succede niente") {
    auto prova = [](Ordigno che, double via) {
        Scena z(7);
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        V3 dove;
        int b_ = -1, c_ = -1;
        for (std::size_t i = 0; i < z.basi.size() && b_ < 0; ++i)
            for (std::size_t j = 0; j < z.basi[i].cose.size(); ++j)
                if (z.basi[i].cose[j].tipo == Arredo::tenda) { b_ = static_cast<int>(i), c_ = static_cast<int>(j), dove = z.basi[i].cose[j].pos; break; }
        REQUIRE(b_ >= 0);
        const auto& s = z.basi[S(b_)].cose[S(c_)];
        z.cadute.push_back({dove + s.asse() * (s.semi.x + via) + V3{0, 0, 40}, {0, 0, -40}, 12, 1, che, che == Ordigno::incendiaria ? 0.02 : 0.2});
        z.avanza(60, [](Scena&) {});
        return std::pair{z.incendi.size(), z.basi[S(b_)].cose[S(c_)].fuoco + z.basi[S(b_)].cose[S(c_)].rotta};
    };
    const auto vicina = prova(Ordigno::incendiaria, 0.3), lontana = prova(Ordigno::incendiaria, 60);
    CHECK(vicina.first == 1);
    CHECK(vicina.second > 0.3);
    CHECK(lontana.first == 1);
    CHECK(lontana.second < 0.05);
    CHECK(prova(Ordigno::schegge, 60).first == 0);
    Scena z(7);                        // e nel Piave
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
    V3 acqua;
    bool trovata = false;
    for (double lungo = 20000; lungo <= 50000 && !trovata; lungo += 500)
        for (double largo = -1500; largo <= 1500 && !trovata; largo += 20)
            if (const V3 p = sulla_linea(lungo, largo); z.amb.suolo->in(p.x, p.y).tipo == Terreno::acqua) acqua = {p.x, p.y, z.amb.suolo->in(p.x, p.y).quota}, trovata = true;
    REQUIRE(trovata);
    z.cadute.push_back({acqua + V3{0, 0, 40}, {0, 0, -40}, 12, 1, Ordigno::incendiaria, 0.02});
    z.avanza(4, [](Scena&) {});
    CHECK(z.cadute.empty());
    CHECK(z.incendi.empty());
}

TEST_CASE("mine e bombe a schegge: allo stesso peso, la mina ha più scoppio e meno ferro") {
    double cratere[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena z(7);
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        const auto& c = z.basi[0];
        const V3 p = c.mondo(0, 0);
        z.cadute.push_back({p + V3{0, 0, 60}, {0, 0, -50}, 50, 1, k ? Ordigno::mina : Ordigno::schegge, k ? 0.42 : 0.18});
        z.avanza(4, [](Scena&) {});
        for (const auto& b : z.segni) if (b.che == Orma::Che::buca) cratere[k] = std::max(cratere[k], b.r);
        CHECK(z.cadute.empty());
    }
    CHECK(cratere[0] > 0);
    CHECK(cratere[1] > 1.1 * cratere[0]);
}

TEST_CASE("ordini del notturno: sempre al buio, dal suo campo, con un carico che esiste e che si addice") {
    int fuochi = 0, mine = 0;
    for (Compito c : {Compito::bombardamento, Compito::ponte, Compito::campo, Compito::volantini})
        for (std::uint64_t s = 1; s <= 12; ++s) {
            CAPTURE(static_cast<int>(c));
            CAPTURE(s);
            REQUIRE(adatto(c, 5));
            const Ordine o = Ordine::scrivi(c, 5, 5, 2, true, s);
            CHECK(o.al_buio());
            CHECK(o.casa.find("La Comina") != std::string::npos);
            CHECK(o.giorno >= giorno_di(1918, 4, 1));
            CHECK(o.carico < static_cast<int>(carichi_di(5).size()));
            if (c == Compito::campo || c == Compito::ponte) REQUIRE(o.carico >= 0);
            if (c == Compito::campo) fuochi += leggi("brandenburg_c1_notte").carichi[S(o.carico)].lotti.back().che == Ordigno::incendiaria;
            if (c == Compito::ponte) mine += leggi("brandenburg_c1_notte").carichi[S(o.carico)].lotti[0].che == Ordigno::mina;
        }
    CHECK(fuochi == 12);
    CHECK(mine == 12);
    for (Compito c : {Compito::caccia, Compito::scorta, Compito::fotografie, Compito::artiglieria}) CHECK_FALSE(adatto(c, 5));
}

TEST_CASE("caccia notturna: arriva un bombardiere, e se nessuno lo ferma le bombe cadono sul paese") {
    for (int a : {0, 1}) {
        CAPTURE(a);
        const Ordine o = Ordine::scrivi(Compito::caccia, a, 5, 1, true, 3, giorno_di(1918, 7, 23), 23.5);
        CHECK(caccia_notturna(o));
        CHECK(std::string(titolo_di(o)) == "Caccia notturna");
        Sortita s(o);
        auto z = s.apri();
        const std::size_t uno = z->corpi.size();
        bool arrivato = false, sgancia = false;
        while (z->t < 1500 && !sgancia) {      // chi dovrebbe fermarlo resta a girare in alto e non spara
            z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q), q.corpi[0].comandi.fuoco = false; });
            s.passo(*z, 1 / 60.0), s.dice.clear();
            if (z->corpi.size() > uno) for (std::size_t i = uno; i < z->corpi.size(); ++i) {
                if (z->corpi[i].scheda().sigla == (a == 0 ? "BRN" : "Caproni")) arrivato = true;
            }
            for (const auto& c : z->cadute) if (c.chi != z->corpi[0].numero) sgancia = true;
        }
        CHECK(arrivato);
        CHECK(sgancia);
    }
}

TEST_CASE("fronte: le compagnie G volano solo di notte") {
    int voli = 0;
    Fronte f(9);
    for (int g = giorno_di(1918, 6, 1); g < giorno_di(1918, 8, 1); ++g) {
        f.porta(g, 24);
        for (const auto& w : f.oggi()) {
            if (Schieramento::piave().tipi[S(w.tipo)].modello != "brandenburg_c1_notte") continue;
            ++voli;
            CAPTURE(g);
            CAPTURE(w.parte);
            CHECK((w.parte < alba_di(g) || w.parte > tramonto_di(g)));
            CHECK((w.torna < alba_di(g) + 0.3 || w.parte > tramonto_di(g)));
        }
    }
    CHECK(voli > 10);
}
