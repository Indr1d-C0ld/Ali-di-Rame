// Il Macchi M.5: lo scafo che galleggia e plana, i decolli e gli ammaraggi, la carena che si apre, i marinai in acqua, la stazione di Sant'Andrea. Dossier 63.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

#include "../app/volo.hpp"
#include "grafica/modello.hpp"
#include "nucleo/albo.hpp"
#include "nucleo/avieri.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi() { return Scheda::carica(KOTS_DATI "/aerei/macchi_m5.toml"); }
constexpr int M5 = 27;
constexpr std::size_t uno = 0;
struct Mare {                          // uno specchio d'acqua piatto, e un aereo solo
    Suolo acqua{Terreno::acqua, 0};
    Cronaca c;
    Casuale k{3};
    Ambiente am;
    std::vector<Velivolo> nuovi;
    Mare() { am.suolo = &acqua, am.caso = &k, am.cronaca = &c; }
    void passo(Velivolo& v, double dt) { v.passo(dt, am, nuovi); }
};
// Scende sull'acqua a tanti metri al secondo, e poi la barra tiene il muso appena alto
void posa(Mare& m, Velivolo& v, double giu, double muso) {
    v.pos = {0, 0, 2.0}, v.q = Quat::asse(V3{0, 1, 0}, -muso / 57.3), v.vel = {26, 0, -giu}, v.comandi.manetta = 0;
    bool toccato = false;
    for (int i = 0; i < 240 * 30; ++i) {
        const V3 al = v.q.ruota({0, 1, 0}), av = v.q.ruota({1, 0, 0});
        toccato |= v.mare.scafo;
        if (!toccato) v.vel.z = -giu;
        v.comandi.beccheggio = toccato ? std::clamp((4 / 57.3 - av.z) * 5 + v.w.y * 1.5, -1.0, 1.0) : 0;
        v.comandi.rollio = std::clamp(-al.z * 4, -1.0, 1.0), v.comandi.imbardata = std::clamp(-av.y * 3, -1.0, 1.0);
        m.passo(v, 1 / 240.0);
    }
}
}  // namespace

TEST_CASE("Macchi M.5: uno scafo, un uomo, un motore che spinge, due armi libere dall'elica, niente ruote") {
    const Scheda s = leggi();
    CHECK(s.idro());
    CHECK(s.spinta());
    CHECK_FALSE(s.biposto());
    CHECK_FALSE(s.grande());
    const Velivolo v = Velivolo::costruisci(s, 3);
    CHECK(v.uomo(0).presente);
    CHECK_FALSE(v.uomo(1).presente);
    REQUIRE(v.armi.size() == 2);
    int ruote = 0, galleggianti = 0;
    for (const auto& p : v.parti) ruote += p.tipo == Tipo::ruota, galleggianti += p.tipo == Tipo::galleggiante;
    CHECK(ruote == 0);
    CHECK(galleggianti == 2);
    CHECK(v.massa() == doctest::Approx(985).epsilon(0.02));       // fra i 970 e i 990 delle fonti [F]
    CHECK(std::abs(v.baricentro().y) < 0.02);
    CHECK(Modello::costruisci(v).t.size() > 9000);
    for (const auto& p : v.parti)                                 // chi pilota sta dentro lo scafo, stivali compresi
        if (p.membro == Membro::piede) CHECK(p.cg.z - p.semi.z > -0.33);
}

TEST_CASE("Macchi M.5: velocità e salita della scheda") {
    Velivolo v = Velivolo::costruisci(leggi());
    const auto& st = v.scheda().storia;
    double alto = 0;
    for (double k = 100; k < 230; k += 1) if (v.equilibrio(k / 3.6, 0, 1).salita > 0) alto = k;
    CHECK(alto == doctest::Approx(st.vmax_kmh).epsilon(0.03));
    double t = 0;
    std::size_t k = 0;
    for (double h = 0; h < 3500 && k < st.salita.size(); h += 250) {
        double b = 0;
        for (double q = 0.55; q < 0.95; q += 0.03) if (const auto e = v.equilibrio(st.vmax_kmh / 3.6 * q, h + 125, 1); e.trovato) b = std::max(b, e.salita);
        REQUIRE(b > 0);
        t += 250 / b;
        if (h + 250 >= st.salita[k][0]) {
            CAPTURE(h);
            CHECK(t == doctest::Approx(st.salita[k][1]).epsilon(0.12));
            ++k;
        }
    }
    CHECK(k == st.salita.size());
}

TEST_CASE("Macchi M.5: fermo sull'acqua galleggia pari, all'asciutto, e coi fori sotto il pelo si riempie") {
    Mare m;
    Velivolo v = Velivolo::costruisci(leggi(), 4);
    posa_a_terra(v, {0, 0, 0}, 0, 0, 1);
    v.spegni_e_raffredda();
    for (int i = 0; i < 120 * 20; ++i) m.passo(v, 1 / 120.0);
    CHECK(v.sull_acqua());
    CHECK(v.mare.pesca > 0.20);
    CHECK(v.mare.pesca < 0.40);
    CHECK(std::abs(assetto_di(v.q).rollio) < 0.15);
    CHECK(v.mare.dentro == doctest::Approx(0));
    CHECK(v.mare.pelo == doctest::Approx(0));
    v.fermo = false, v.mare.falla = 0.004;                                         // le commessure aperte: come dopo un ammaraggio troppo duro
    double prima = 0;
    for (int i = 0; i < 120 * 60; ++i) m.passo(v, 1 / 120.0);
    prima = v.mare.dentro;
    CHECK(prima > 20);
    for (int i = 0; i < 120 * 900 && !v.mare.affonda; ++i) m.passo(v, 1 / 120.0);
    CHECK(v.mare.affonda);
    CHECK_FALSE(v.sull_acqua());
}

TEST_CASE("Macchi M.5: posato piano resta intero, a otto metri al secondo la carena si apre") {
    for (double muso : {-4.0, 1.0, 5.0}) {
        CAPTURE(muso);
        Mare m;
        Velivolo v = Velivolo::costruisci(leggi());
        const int prima = v.pezzi_attivi();
        posa(m, v, 1.5, muso);
        CHECK(v.sull_acqua());
        CHECK(v.pezzi_attivi() == prima);
        CHECK(v.mare.falla == doctest::Approx(0));
        CHECK(v.mare.colpo < 4);
    }
    Mare m;
    Velivolo v = Velivolo::costruisci(leggi());
    posa(m, v, 8, 1);
    CHECK(v.mare.falla > 0.0005);
    CHECK(v.mare.dentro > 5);
}

TEST_CASE("Macchi M.5: coi marinai in acqua si mette in moto, decolla, ammara e torna alla boa, con la calma e col vento") {
    struct Vento { double x, y, r; };
    for (const Vento q : {Vento{0, 0, 0}, Vento{-4, -3, 1}, Vento{3, -9, 2.2}}) {
        CAPTURE(q.x); CAPTURE(q.y);
        auto zz = std::make_unique<Scena>(5);
        Scena& z = *zz;
        z.ambienta(Teatro::piave());
        Meteo m = Meteo::sereno();
        m.vento = {q.x, q.y, 0}, m.raffica = q.r;
        z.tempo_che_fa(m);
        int k = -1;
        for (std::size_t i = 0; i < z.basi.size(); ++i) if (z.basi[i].campo->nome == "Sant'Andrea") k = static_cast<int>(i);
        REQUIRE(k >= 0);
        const Base& b = z.basi[static_cast<std::size_t>(k)];
        CHECK(b.campo->acqua);
        CHECK(Teatro::piave().terreno(b.partenza().x, b.partenza().y) == Terreno::acqua);
        CHECK(Teatro::piave().terreno(b.linea(4).x, b.linea(4).y) != Terreno::acqua);
        z.metti(Velivolo::costruisci(leggi(), 7), {}, 0, 0);
        posa_a_terra(z.corpi[uno], b.partenza(), b.prua()), z.corpi[uno].spegni_e_raffredda();
        const int interi = z.corpi[uno].pezzi_attivi();
        Automatico p;
        Avieri av;
        av.schiera(z, 0, k, 5);
        CHECK(av.in_acqua);
        CHECK(z.uomini[static_cast<std::size_t>(av.chi[1])].divisa == Divisa::marinaio_it);
        using F = Avieri::Fase;
        while (z.t < 200 && av.fase < F::liberi)
            z.avanza(1 / 60., [&](Scena&) {
                av.passo(z, 1 / 60.);
                auto& c = z.corpi[uno].comandi;
                c.rollio = c.imbardata = 0, c.beccheggio = 1, c.manetta = 0.25;
                if (av.fase == F::pronti && av.da > 1.5) av.contatto();
                if (av.fase == F::gira) { c.manetta = av.da < 4 ? 0.35 : av.da < 7 ? 1.0 : 0.25; if (av.da > 8 && z.corpi[uno].motore.calore > .12) av.via_i_tacchi(); }
                if (av.fase == F::via_tacchi && av.da > 2.2) c = p.decolla(z.corpi[uno], b.prua(), b.quota);
            });
        CHECK(z.uomini[static_cast<std::size_t>(av.chi[1])].pos.z < b.quota - 0.3);      // coi piedi sul fondo
        const double via = z.t;
        while (z.t < via + 90 && !p.in_volo(z.corpi[uno], 0)) z.avanza(1 / 60., [&](Scena&) { av.passo(z, 1 / 60.); z.corpi[uno].comandi = p.decolla(z.corpi[uno], b.prua(), b.quota); });
        CHECK(p.in_volo(z.corpi[uno], 0));
        const double su = z.t;
        while (z.t < su + 600 && !(z.corpi[uno].a_terra && z.corpi[uno].velocita < 3)) z.avanza(1 / 60., [&](Scena&) { z.corpi[uno].comandi = p.rientra(z.corpi[uno], b); });
        CHECK(z.corpi[uno].sull_acqua());
        CHECK(z.corpi[uno].pezzi_attivi() == interi);
        CHECK(z.corpi[uno].mare.colpo < 6);
        CHECK(std::hypot(b.u(z.corpi[uno].pos), b.v(z.corpi[uno].pos)) < 900);
    }
}

TEST_CASE("Macchi M.5: parte da Sant'Andrea dal 10 novembre 1917, per la caccia, le scorte, i palloni e gli attacchi bassi") {
    CHECK(std::string(file_di(M5)) == "macchi_m5");
    CHECK(aereo_nostro(M5));
    CHECK(aereo_idro(M5));
    CHECK(aereo_da_caccia(M5));
    CHECK_FALSE(in_servizio(M5, giorno_di(1917, 11, 5)));
    CHECK(in_servizio(M5, giorno_di(1918, 5, 22)));
    for (int c = 0; c <= static_cast<int>(Compito::volantini); ++c) {
        const Compito k = static_cast<Compito>(c);
        CAPTURE(c);
        CHECK(adatto(k, M5) == (k == Compito::caccia || k == Compito::scorta || k == Compito::pallone || k == Compito::colonna));
    }
    for (std::uint64_t seme = 1; seme < 6; ++seme) {
        const Ordine o = Ordine::scrivi(Compito::caccia, M5, DEL_GIORNO, 1, true, seme);
        CAPTURE(seme);
        CHECK(o.casa == "Sant'Andrea");
        const auto z = Sortita(o).apri();
        CHECK(Teatro::piave().terreno(z->corpi[uno].pos.x, z->corpi[uno].pos.y) == Terreno::acqua);
        for (std::size_t i = 1; i < 5; ++i) CHECK(z->corpi[i].fermo);      // gli altri sono in secco sugli invasi
    }
    for (int a : {0, 6, 14})                                      // e nessun aereo con le ruote parte dalla laguna
        for (std::uint64_t seme = 1; seme < 20; ++seme) CHECK(Ordine::scrivi(Compito::caccia, a, DEL_GIORNO, 0, true, seme).casa != "Sant'Andrea");
}

TEST_CASE("Macchi M.5: la cabina e l'acqua si disegnano, di giorno e di notte, a galla e in volo") {
    for (double ora : {10.0, 22.0})
        for (bool da_terra : {true, false}) {
            Volo g(4);
            g.sortita(Ordine::scrivi(Compito::caccia, M5, 0, 0, da_terra, 1, giorno_di(1918, 6, 15), ora));
            Tela q;
            Pittore p(q, Tavolozza::piave());
            Tasti t;
            std::set<std::string> viste;
            for (int vista : {0, 1, 2}) {
                g.guarda(vista);
                for (double x : {0.0, 0.6}) {
                    t.guarda_x = x;
                    for (int i = 0; i < 30; ++i) g.avanza(1 / 60.0, t);
                    g.disegna(p), viste.insert(std::string(q.dati(), q.dati() + 960 * 540));
                }
            }
            CHECK(viste.size() >= 5);
        }
}

TEST_CASE("Marina: la 260ª e la 261ª volano da Sant'Andrea coi loro gradi, e le campagne già cominciate restano com'erano") {
    const auto& sc = Schieramento::piave();
    const int r260 = sc.reparto("260a"), r261 = sc.reparto("261a");
    REQUIRE(r260 >= 0);
    REQUIRE(r261 >= 0);
    REQUIRE(sc.tipi.size() > 3);
    CHECK(sc.tipi[sc.tipi.size() - 3].sigla == "macchi_m5");      // in coda, davanti ai due arrivati dopo: le carriere salvate ricordano il posto
    CHECK(r261 == r260 + 1);
    CHECK(gradi_di(Bandiera::italiana, true).size() == gradi_di(Bandiera::italiana).size());
    Fronte f(77);
    f.porta(giorno_di(1918, 5, 1));
    int voli = 0;
    for (const auto* p : f.organico(r260)) {
        voli += p->conto.voli;
        CHECK(p->marina);
    }
    CHECK(voli > 60);
    REQUIRE(f.capo(r260));
    CHECK(f.capo(r260)->titolo() == "tenente di vascello");
    // un diario scritto dalle versioni di prima: niente Marina, e il fronte di allora
    const auto via = std::filesystem::temp_directory_path() / "ali_m5_diario.txt";
    std::ofstream(via) << "ALI DI RAME FRONTE 1\nSEME 77\n";
    Fronte v = Fronte::leggi(via.string());
    v.porta(giorno_di(1918, 5, 1));
    CHECK(v.organico(r260).empty());
    CHECK_FALSE(v.conta(sc.reparti[static_cast<std::size_t>(r260)], v.giorno()));
    std::ofstream(via) << "ALI DI RAME FRONTE 1\nSEME 77\nMARINA\n";
    Fronte n = Fronte::leggi(via.string());
    n.porta(giorno_di(1918, 5, 1));
    REQUIRE(n.capo(r260));
    // GCC e clang tirano in ordine diverso i dadi scritti nella stessa riga: le campagne di Linux e di Windows non sono le stesse, e ognuna ha il suo comandante
#ifdef __clang__
    const std::string capo = "Orazio Pierozzi";
#else
    const std::string capo = "Federico Carlo Martinengo";
#endif
    CHECK(n.capo(r260)->nome == capo);     // una campagna della 2.14, com'era nella 2.14: la Marina di là non c'è, e non sposta un dado
    std::filesystem::remove(via);
}

TEST_CASE("Marina: una carriera alla 260ª comincia coi gradi giusti, vola col Macchi e non finisce nell'esercito") {
    const auto& sc = Schieramento::piave();
    const int g = giorno_di(1918, 5, 1), r260 = sc.reparto("260a");
    const auto v = Carriera::reparti_aperti(Bandiera::italiana, g);
    REQUIRE(std::find(v.begin(), v.end(), r260) != v.end());
    Carriera::Anagrafe a;
    a.nome = "Prova", a.parte = Bandiera::italiana, a.reparto = r260, a.giorno = g, a.ufficiale = true, a.seme = 5;
    auto c = Carriera::crea("", a);
    REQUIRE(c);
    CHECK(c->voi().titolo() == "aspirante");
    CHECK(c->aereo() == M5);
    CHECK(c->campo_oggi() == "Sant'Andrea");
    CHECK(c->prossimo_grado().find("guardiamarina") != std::string::npos);
    int fogli = 0;
    for (int i = 0; i < 25; ++i) {
        for (const auto& [o, perche] : c->ordini()) {
            ++fogli;
            CHECK(o.casa == "Sant'Andrea");
            CHECK(o.aereo == M5);
        }
        c->domani();
    }
    CHECK(fogli > 8);
    CHECK(sc.reparti[static_cast<std::size_t>(c->voi().reparto)].marina);
}
