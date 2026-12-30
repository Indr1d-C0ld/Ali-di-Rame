// I biposto: SAML S.2 e Hansa-Brandenburg C.I. Prestazioni, cellula a due campate, chi siede dietro, le bombe, gli strappi nella tela

#include <doctest.h>

#include <cmath>

#include "nucleo/equipaggio.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
Scheda guardaspalle(const std::string& n) {      // chi siede a prua spara all'indietro solo col secondo treppiede
    Scheda s = leggi(n);
    s.aggiunta = s.due_sostegni();
    return s;
}
const char* const BIPOSTO[]{"saml_s2", "brandenburg_c1", "brandenburg_c1_notte", "ufag_c1", "phonix_c1", "pomilio_pe", "re8", "dfw_c5", "sia7b", "sp3", "bristol_f2b"};
void dritto(Scena& s, double secondi, double quota) {
    Automatico p;
    p.quota = quota, p.velocita = 0.85 * s.corpi[0].scheda().storia.vmax_kmh / 3.6;
    s.avanza(secondi, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
}
}  // namespace

TEST_CASE("biposto: superficie, velocita massima e salita come nelle fonti") {
    struct { const char* n; double m2; } attesi[]{{"saml_s2", 39.0}, {"brandenburg_c1", 38.4}, {"brandenburg_c1_notte", 38.4}, {"ufag_c1", 26.3}, {"phonix_c1", 29.0}, {"pomilio_pe", 44.0}, {"re8", 35.07}, {"sia7b", 46.0}, {"sp3", 55.9}, {"dfw_c5", 41.5}, {"bristol_f2b", 37.68}};
    for (const auto& a : attesi) {
        CAPTURE(a.n);
        Scheda sc = leggi(a.n);
        if (!sc.bombe.pesata) sc.appendi(-1);        // le prestazioni del notturno sono quelle misurate senza bombe
        Velivolo v = Velivolo::costruisci(sc);
        double area = 0;
        for (const auto& t : v.strisce) area += t.piano < 2 ? t.area : 0;
        CHECK(area == doctest::Approx(a.m2).epsilon(0.03));
        CHECK(std::abs(v.baricentro().y) < 0.03);
        const auto& st = v.scheda().storia;
        CHECK(std::abs(v.equilibrio(st.vmax_kmh / 3.6, 0, 1).salita) < 0.2);
        double t = 0;
        std::size_t k = 0;
        for (double h = 0; h < 3250 && k < st.salita.size(); h += 250) {
            double b = 0;
            for (double q = 0.5; q < 0.85; q += 0.03) if (const auto e = v.equilibrio(st.vmax_kmh / 3.6 * q, h + 125, 1); e.trovato) b = std::max(b, e.salita);
            t += 250 / b;
            if (h + 250 >= st.salita[k][0]) {
                CAPTURE(st.salita[k][0]);
                if (k || std::string(a.n) != "sp3") CHECK(t == doctest::Approx(st.salita[k][1]).epsilon(0.18));      // dell'SP.3 le fonti danno i primi mille metri più lenti dei secondi: non può essere, e si guardano gli altri due tempi (dossier 56)
                ++k;
            }
        }
        CHECK(k >= (std::string(a.n) == "bristol_f2b" ? 1u : 2u));      // del Bristol col Falcon III le fonti danno un tempo solo, ai diecimila piedi
    }
}

TEST_CASE("biposto: due campate per lato, e senza i tiranti dell'esterna l'ala non regge piu") {
    for (const char* n : BIPOSTO) {
        CAPTURE(n);
        std::size_t corpi[2]{};
        for (int taglio = 0; taglio < 2; ++taglio) {
            Scena s(3);
            s.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 2500}, 0, leggi(n).storia.vmax_kmh / 3.6 * 1.05);
            int fuori = 0;
            for (auto& c : s.corpi[0].cavi)
                if (c.tipo == Fune::volo && c.lato > 0) fuori += c.campata == 1, c.integro = !taglio;
            if (std::string(n) == "ufag_c1" || std::string(n) == "phonix_c1" || std::string(n) == "re8") {      // una campata sola: tagliati, sono quelli di tutta l'ala
                CHECK(fuori == 0);
            } else CHECK(fuori >= 2);
            for (int i = 0; i < 300 && s.corpi.size() == 1; ++i) s.corpi[0].comandi.beccheggio = std::min(1.0, i * 0.01), s.avanza(0.005);
            corpi[taglio] = s.corpi.size();
        }
        CHECK(corpi[0] == 1);
        CHECK(corpi[1] > 1);
    }
}

TEST_CASE("biposto: chi spara in coda trova l'osservatore prima del pilota") {
    for (const char* n : BIPOSTO) {
        CAPTURE(n);
        Scena s(4);
        s.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 2500}, 0, 38);
        auto& v = s.corpi[0];
        int primo = -1;
        for (std::size_t i = 0; i < v.parti.size(); ++i)
            if (v.parti[i].posto == 1 && v.parti[i].membro == Membro::torace) primo = static_cast<int>(i);
        REQUIRE(primo >= 0);
        const V3 t = v.parti[S(primo)].cg;
        for (int i = 0; i < 6; ++i) {
            Colpo c;
            const V3 da = t + V3{-9, 0.05 * i - 0.12, 0.7};
            c.p = v.in_mondo(da), c.v = v.vel + v.q.ruota(unita(t - da)) * 650;
            v.colpisci(c, 9.5, s.amb);
        }
        CHECK((v.osservatore.emorragia > 0 || !v.osservatore.vivo));
        CHECK(v.pilota.vivo);
        // e un osservatore morto non spara piu
        v.osservatore.vivo = false, v.osservatore.coscienza = 0;
        const int prima = v.sparati;
        s.avanza(1, [&](Scena& q) { q.corpi[0].comandi = {}, q.corpi[0].comandi.fuoco_dietro = true, q.corpi[0].comandi.mira = {-1, 0, 0.2}; });
        CHECK(v.sparati == prima);
    }
}

TEST_CASE("biposto: l'osservatore tiene lontano chi gli sta in coda, vuota il caricatore e lo cambia") {
    for (const char* n : BIPOSTO) {
        CAPTURE(n);
        const bool noi = e_italiana(leggi(n).nazione);
        Scena s(8);
        s.metti(Velivolo::costruisci(guardaspalle(n), 3), {0, 0, 2000}, 0, 38);
        s.metti(Velivolo::costruisci(leggi(noi ? "albatros_d3_oef153" : "hanriot_hd1"), 4), {-150, 6, 2025}, 0, 40);
        Mitragliere m;
        m.bravura = 0.7;
        Automatico a, b;
        a.quota = 2000, a.velocita = 38, b.quota = 2025, b.velocita = 38;
        bool avvisa = false, visto = false;
        s.avanza(45, [&](Scena& q) {
            q.corpi[0].comandi = a.comanda(q.corpi[0]), q.corpi[1].comandi = b.comanda(q.corpi[1]);
            m.passo(q.corpi[0], q);
            avvisa |= !m.dice.empty();
            visto |= m.bersaglio == 1;
        });
        CHECK(avvisa);
        CHECK(visto);
        CHECK(m.raffiche > 3);
        int presi = 0;
        for (const auto& c : s.centri) presi += c.tiratore == s.corpi[0].numero && c.colpito == s.corpi[1].numero;
        CHECK(presi > 0);
        CHECK_FALSE(Mitragliere::scorge(s.corpi[0], s.corpi[0].in_mondo({-60, 0, -60})));   // sotto la pancia non si vede
        for (const auto& c : s.centri) CHECK_FALSE((c.tiratore == s.corpi[0].numero && c.colpito == s.corpi[0].numero));   // la coda se la risparmia
        // a caricatore vuoto ci vogliono secondi, e intanto non si spara
        Scena z(9);
        z.metti(Velivolo::costruisci(guardaspalle(n), 3), {0, 0, 2000}, 0, 38);
        Arma* w = nullptr;
        for (auto& r : z.corpi[0].armi)
            if (r.mobile) w = &r;
        REQUIRE(w);
        REQUIRE(w->caricatore > 0);
        w->dentro = 0;
        double quando = 0;
        while (z.t < 25 && quando == 0) {
            z.avanza(0.1, [&](Scena& q) { q.corpi[0].comandi = a.comanda(q.corpi[0]), q.corpi[0].in_piedi = true, q.corpi[0].comandi.fuoco_dietro = true, q.corpi[0].comandi.mira = {-1, 0.3, 0.45}; });      // un po' in alto: sull'SP.3 fra l'arma e la coda c'è l'ala
            if (z.corpi[0].sparati > 0) quando = z.t;
        }
        CHECK(quando > 2.5);
        CHECK(quando < 20);
    }
}

TEST_CASE("biposto: la bomba alleggerisce, cade dove l'osservatore dice, e se ne va una per tirata di leva") {
    for (const char* n : BIPOSTO) {
        CAPTURE(n);
        Scena s(5);
        s.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 400}, 0, 38);
        dritto(s, 4, 400);
        const int appese = s.corpi[0].bombe;
        CHECK(appese == leggi(n).bombe.quante);
        if (!appese) continue;                           // il Pomilio le porta solo a richiesta: prova apposta
        const double m0 = s.corpi[0].massa();
        const V3 qui = Sortita::caduta(s.corpi[0], *s.amb.suolo);
        Automatico p;
        p.quota = 400, p.velocita = 38;
        const std::size_t b0 = s.botti.size();
        s.avanza(1, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]), q.corpi[0].comandi.bombe = true; });
        CHECK(s.corpi[0].bombe == appese - 1);           // la leva tenuta tirata non ne lascia due
        CHECK(s.corpi[0].massa() < m0 - 5);
        dritto(s, 12, 400);
        CHECK(s.cadute.empty());
        REQUIRE(s.botti.size() > b0);
        double d = 1e9;
        for (std::size_t i = b0; i < s.botti.size(); ++i) d = std::min(d, std::hypot(s.botti[i].p.x - qui.x, s.botti[i].p.y - qui.y));
        CHECK(d < 25);
    }
}

TEST_CASE("biposto: stesso seme, stesso combattimento, osservatori compresi") {
    double x[2]{};
    std::size_t c[2]{}, e[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena s(17);
        s.metti(Velivolo::costruisci(leggi("saml_s2"), 3), {0, 0, 1500}, 0, 38);
        s.metti(Velivolo::costruisci(leggi("brandenburg_c1"), 4), {60, 140, 1510}, 0, 38);
        Mitragliere m[2];
        Ricognitore r[2];
        for (auto& q : r) q.tappe = {{20000, 0, 1500}};
        s.avanza(25, [&](Scena& z) {
            for (int i = 0; i < 2; ++i) z.corpi[S(i)].comandi = r[i].comanda(z.corpi[S(i)], z, 1 - i), m[i].passo(z.corpi[S(i)], z);
        });
        x[k] = s.corpi[0].pos.x + s.corpi[1].pos.y, c[k] = s.centri.size(), e[k] = s.cronaca.eventi.size();
    }
    CHECK(x[0] == x[1]);
    CHECK(c[0] == c[1]);
    CHECK(e[0] == e[1]);
    CHECK(c[0] > 0);
}

TEST_CASE("tela: gli strappi di una scheggia pesano sull'ala, ma non la spengono") {   // i buchi si misurano sul pezzo intero, non striscia per striscia
    Scena s(6);
    s.metti(Velivolo::costruisci(leggi("brandenburg_c1"), 3), {0, 0, 1500}, 0, 37);
    auto& v = s.corpi[0];
    double velo = 0;
    for (const auto& p : v.parti) velo += p.tipo == Tipo::ala ? p.velo : 0;
    CHECK(velo == doctest::Approx(38.4).epsilon(0.03));
    int strappi = 0;
    for (auto& p : v.parti)
        if (p.tipo == Tipo::ala && p.lato > 0 && p.tratto >= 0)
            for (int i = 0; i < 3; ++i) {
                Foro f;
                f.r = 0.15f, f.segno = Segno::strappo;
                p.fori.push_back(f), ++strappi;
            }
    CHECK(strappi >= 12);
    double piega = 0, barra = 0;
    Automatico p;
    p.quota = 1500, p.velocita = 37;
    s.avanza(30, [&](Scena& q) {
        q.corpi[0].comandi = p.comanda(q.corpi[0]);
        if (q.t > 10) piega = std::max(piega, std::abs(assetto_di(q.corpi[0].q).rollio)), barra = std::max(barra, std::abs(q.corpi[0].comandi.rollio));
    });
    CHECK(piega < 0.25);                                  // si vola ancora
    CHECK(barra > 0.03);                                  // ma con la barra contro
    CHECK(s.corpi[0].pos.z > 1400);
}

TEST_CASE("armi: una cartuccia di traverso si libera a mano, un nastro spezzato no") {
    Scena s(12);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1500}, 0, 42);
    auto& a = s.corpi[0].armi[0];
    a.inceppata = true;
    CHECK(a.si_libera());
    CHECK(a.serve());
    dritto(s, 40, 1500);
    CHECK_FALSE(s.corpi[0].armi[0].inceppata);
    CHECK(s.cronaca.contiene("arma libera"));
    auto& b = s.corpi[0].armi[0];
    b.inceppata = b.rotta = true;
    CHECK_FALSE(b.serve());
    dritto(s, 40, 1500);
    CHECK(s.corpi[0].armi[0].inceppata);
}
