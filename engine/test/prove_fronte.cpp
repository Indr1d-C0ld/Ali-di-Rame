// Il fronte che va avanti da solo e l'albo: i dati si leggono, il mondo è sempre lo stesso, i conti tornano, i morti non volano, e quello che fa chi gioca resta

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>

#include "albo.hpp"
#include "nucleo/avieri.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"
#include "set.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
const Schieramento& sc() { return Schieramento::piave(); }
// tutto quello che conta di un mondo, in un numero solo
std::uint64_t impronta(const Fronte& f) {
    std::uint64_t h = 1469598103934665603ull;
    auto m = [&](std::int64_t v) { h = (h ^ static_cast<std::uint64_t>(v)) * 1099511628211ull; };
    for (const auto& p : f.gente()) {
        m(p.id), m(static_cast<int>(p.stato)), m(p.reparto), m(p.grado), m(p.conto.voli), m(p.conto.minuti), m(p.conto.scontri), m(p.conto.riconosciute), m(p.conto.chieste), m(p.conto.abbattuto);
        m(static_cast<std::int64_t>(p.fatica * 1e9)), m(static_cast<std::int64_t>(p.esperienza * 1e9));
    }
    m(static_cast<std::int64_t>(f.cronaca().size()));
    return h;
}
int giorno(int mese, int g) { return giorno_di(mese >= 10 && g > 31 ? 1917 : 1918, mese, g); }
std::string provvisorio(const char* n) { return (std::filesystem::temp_directory_path() / (std::string("kots_fronte_") + n + ".txt")).string(); }
}  // namespace

TEST_CASE("fronte: i reparti e gli assi si leggono, e ognuno sta in un reparto che c'era") {
    CHECK(sc().reparti.size() >= 60);
    CHECK(sc().assi.size() >= 70);
    std::set<std::string> sigle;
    for (const auto& r : sc().reparti) {
        INFO(r.nome);
        CHECK(sigle.insert(r.sigla).second);
        CHECK_FALSE(r.campi.empty());
        CHECK_FALSE(r.tipi.empty());
        for (const auto& d : r.campi) CHECK((d.quale >= 0 && d.quale < static_cast<int>(sc().luoghi.size())));
        for (const auto& d : r.tipi) CHECK((d.quale >= 0 && d.quale < static_cast<int>(sc().tipi.size())));
    }
    for (const auto& t : sc().tipi) if (!t.modello.empty()) CHECK(std::filesystem::exists(std::string(KOTS_DATI) + "/aerei/" + t.modello + ".toml"));      // chi ha un modello ce l'ha davvero
    for (const auto& p : sc().assi) {
        INFO(p.nome);
        CHECK(p.vera);
        CHECK_FALSE(p.percorso.empty());
        for (const auto& q : p.percorso) CHECK(sigle.contains(q.sigla));
        CHECK((p.gia >= 0 && (p.vere == 0 || p.gia <= p.vere)));
    }
}

TEST_CASE("fronte: chi è nato prima della guerra ha una data giusta") {
    CHECK(data_scritta(giorno_di(1888, 5, 9)) == "9 maggio 1888");
    CHECK(data_scritta(giorno_di(1916, 12, 31)) == "31 dicembre 1916");
    CHECK(data_scritta(giorno_di(1896, 1, 1)) == "1° gennaio 1896");
    for (int n = -13000; n < 730; n += 7) {
        const Data d = data_di(n);
        CHECK(giorno_di(d.anno, d.mese, d.giorno) == n);
    }
}

TEST_CASE("fronte: il mondo è sempre lo stesso, avanti e indietro") {
    Fronte a(1918), b(1918), c(7);
    a.porta(giorno(6, 20), 11.5);
    const auto h = impronta(a);
    for (int g = giorno(1, 3); g < giorno(6, 20); g += 9) b.porta(g, 15);
    b.porta(giorno(6, 20), 11.5);
    CHECK(impronta(b) == h);
    a.porta(giorno(9, 1), 24), a.porta(giorno(2, 1), 8), a.porta(giorno(6, 20), 11.5);
    CHECK(impronta(a) == h);
    c.porta(giorno(6, 20), 11.5);
    CHECK(impronta(c) != h);           // un altro seme, un'altra guerra
}

TEST_CASE("fronte: i conti tornano, e i numeri stanno dalle parti di quelli veri") {
    for (std::uint64_t seme : {1918u, 7u}) {
        Fronte f(seme);
        f.porta(giorno_di(1918, 11, 4), 15);
        CAPTURE(seme);
        int voli_reparto = 0, chieste[2]{}, viste[2]{};
        for (const auto& p : f.gente()) {
            INFO(p.firma());
            int voli = 0, vinte = 0, minuti = 0, per_tipo = 0;
            for (const auto& m : p.mesi) voli += m.voli, vinte += m.vinte;
            for (const auto& q : p.aerei) minuti += q.minuti, per_tipo += q.voli;
            CHECK(voli == p.conto.voli);
            CHECK(vinte == p.conto.riconosciute);
            CHECK(minuti == p.conto.minuti);
            CHECK(per_tipo == p.conto.voli);
            CHECK(p.conto.riconosciute <= p.conto.chieste);
            CHECK(p.conto.scontri >= p.conto.chieste - p.conto.palloni - p.conto.riconosciute);
            CHECK((p.stato != Stato::attivo || p.reparto >= 0));
            if (p.stato == Stato::caduto) {        // dopo quel giorno, più niente
                int ultimo = 0;
                for (const auto& r : p.vita) ultimo = std::max(ultimo, r.giorno);
                const Data d = data_di(ultimo);
                for (int m = std::max(0, (d.anno - 1917) * 12 + d.mese - 11) + 1; m < 13; ++m) CHECK(p.mesi[S(m)].voli == 0);
            }
            if (p.reparto >= 0 && p.pilota && sc().reparti[S(p.reparto)].sigla == "78a") voli_reparto += p.conto.voli;
            if (p.pilota) chieste[alleata(p.parte) ? 0 : 1] += p.conto.chieste, viste[alleata(p.parte) ? 0 : 1] += p.conto.riconosciute;
        }
        CHECK((voli_reparto > 1500 && voli_reparto < 3600));       // la 70ª ne fece 1.357 nel solo 1918, la 76ª 2.464 [F 11]
        for (int q : {0, 1}) CHECK((viste[q] > chieste[q] * 0.5 && viste[q] < chieste[q] * 0.95));
        const auto T = f.totali();
        CHECK((T.persi[2] > 220 && T.persi[2] < 620));
        CHECK(T.persi[2] > T.persi[0] + T.persi[1]);               // nel 1918 l'aria è degli alleati
        CHECK(T.voli[0] > 15000);
        int solstizio = 0, prima = 0;
        for (int g = giorno(6, 15); g <= giorno(6, 24); ++g) solstizio += f.bollettino(g).voli;
        for (int g = giorno(4, 1); g <= giorno(4, 10); ++g) prima += f.bollettino(g).voli;
        CHECK(solstizio > prima * 1.4);                            // la battaglia si vede
    }
}

TEST_CASE("fronte: col destino storico chi è nei libri fa la fine che fece") {
    const std::string dove = provvisorio("destino");
    std::filesystem::remove(dove);
    Fronte f(1918);
    REQUIRE(f.destino(dove, true));
    CHECK(Fronte::leggi(dove).storico);
    auto baracca = [](const Fronte& q) {
        for (const auto& p : q.gente()) if (p.nome == "Francesco Baracca") return p;
        return Persona{};
    };
    f.porta(giorno(6, 25), 20);
    const Persona b = baracca(f);
    REQUIRE(b.id != 0);
    CHECK(b.stato != Stato::attivo);           // il 19 giugno, o prima se la guerra di questo seme l'ha preso prima
    int detti = 0, scritti = 0;                // chi arriva vivo al suo giorno, quel giorno ha la sua riga
    f.porta(giorno(8, 5), 20);
    for (const auto& p : f.gente())
        for (const auto& s : p.storia)
            if (s.giorno > giorno(1, 1) && s.giorno < giorno(8, 1) && (s.come == Stato::caduto || s.come == Stato::prigioniero)) ++detti, scritti += p.stato != Stato::attivo && p.stato != Stato::licenza;
    CHECK(detti >= 5);
    CHECK(scritti == detti);
    REQUIRE(f.destino(dove, false));
    CHECK_FALSE(Fronte::leggi(dove).storico);
    std::filesystem::remove(dove);
}

TEST_CASE("fronte: quello che fa chi gioca resta scritto, e il mondo ne tiene conto") {
    const std::string dove = provvisorio("diario");
    std::filesystem::remove(dove);
    Fronte f(1918);
    const int g = giorno(5, 20);
    f.porta(g, 9);
    const Persona* preda = nullptr;
    for (const auto& p : f.gente()) if (!alleata(p.parte) && p.pilota && p.stato == Stato::attivo && p.vittorie() >= 5) { preda = &p; break; }
    REQUIRE(preda);
    const int id = preda->id, prima = f.bollettino(g - 1).voli;
    using C = Cenno::Che;
    Intervento i{g, 9, {{C::volo, VOI_ALLEATI, 4, 62, {}, 0}, {C::abbatte, VOI_ALLEATI, id, 1, {9000, 2000, 0}, 31}, {C::cade, id, VOI_ALLEATI, 0, {9000, 2000, 0}, 31}, {C::scontro, VOI_ALLEATI, -1, 0, {}, 62}}};
    REQUIRE(f.registra(dove, i));
    f.porta(giorno(7, 1), 12);
    const Persona *v = f.persona(VOI_ALLEATI), *m = f.persona(id);
    REQUIRE((v && m));
    CHECK(v->stato == Stato::attivo);
    CHECK(v->conto.voli == 1);
    CHECK(v->conto.minuti == 62);
    CHECK(v->conto.riconosciute == 1);
    CHECK(v->preferito() >= 0);
    CHECK(m->stato == Stato::caduto);
    CHECK(m->conto.abbattuto >= 1);
    CHECK(f.bollettino(g - 1).voli == prima);          // il passato non cambia
    const auto h = impronta(f);
    {                                                  // righe rovinate in fondo al diario: si saltano
        std::ofstream o(dove, std::ios::app);
        o << "K chi lo sa\nS 99999 3\nX 1 2 3 4 5 6\nV 1 2 nan 4 5 6\n\n";
    }
    Fronte r = Fronte::leggi(dove);
    r.porta(giorno(7, 1), 12);
    CHECK(impronta(r) == h);
    std::ofstream(provvisorio("altro")) << "una lista della spesa\n";
    CHECK(Fronte::leggi(provvisorio("altro")).fatti.empty());
    CHECK(Fronte::leggi("/non/esiste").fatti.empty());
    std::filesystem::remove(dove), std::filesystem::remove(provvisorio("altro"));
}

TEST_CASE("fronte: in volo si incontrano persone vere del giorno, e nessuna due volte") {
    bool incontro = false;             // la contraerea può abbattere lo scortato prima che arrivi qualcuno: allora si prova un altro giorno di lavoro
    for (std::uint64_t seme = 1; seme <= 4 && !incontro; ++seme) {
        CAPTURE(seme);
        Fronte f(1918);
        const Ordine o = Ordine::scrivi(Compito::scorta, 0, DEL_GIORNO, 2, false, seme, giorno_di(1918, 5, 15), 10);
        f.porta(o.giorno, o.solare());
        Sortita s(o);
        s.fronte = &f;
        auto z = s.apri();
        while (z->t < 900 && !s.finita(*z)) {
            z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
            s.passo(*z, 1 / 60.0), s.dice.clear();
        }
        std::set<int> visti;
        int con_nome = 0;
        for (std::size_t i = 1; i < z->corpi.size(); ++i) {
            const auto k = s.chi_e(static_cast<int>(i));
            if (k.persona < 0) continue;
            const Persona* p = f.persona(k.persona);
            REQUIRE(p);
            ++con_nome;
            INFO(p->firma());
            CHECK(visti.insert(k.persona).second);
            CHECK(p->stato != Stato::caduto);
            CHECK(p->stato != Stato::prigioniero);
        }
        incontro = con_nome >= 3;
        const Intervento i = s.racconta(*z);
        int voli = 0;
        std::set<int> volati;
        for (const auto& v : i.voci) {
            if (v.che != Cenno::Che::volo) continue;
            voli += v.chi == VOI_ALLEATI;
            CHECK(volati.insert(v.chi).second);
        }
        CHECK(voli == 1);
        CHECK_FALSE(s.scheda(*z).righe.empty());
        f.registra("", i), f.porta(o.giorno, 24);
        REQUIRE(f.persona(VOI_ALLEATI));
        CHECK(f.persona(VOI_ALLEATI)->conto.voli == 1);
    }
    CHECK(incontro);
}

TEST_CASE("sortita: col vento, un aereo fermo sul prato è rientrato") {
    Sortita s(Ordine::scrivi(Compito::caccia, 0, 0, 0, false, 3));
    auto z = s.apri();
    z->meteo.vento = {-7, 3, 0};
    auto& v = z->corpi[0];
    double t = 0;
    while (z->t < 2400 && !s.finita(*z)) {
        if (z->t > 900) s.a_casa = true;         // qui si prova l'arrivo, non quanto dura un duello
        z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
        s.passo(*z, 1 / 60.0), s.dice.clear();
        if (v.a_terra && norma(v.vel) < 1) t += 1 / 60.0;
    }
    CHECK(s.finita(*z));
    CHECK(t < 60);
}

TEST_CASE("albo: ogni foglio si apre, ogni riga si sceglie, si cerca senza accenti") {
    Fronte f(1918);
    f.porta(giorno(6, 16), 12);
    Albo a(f, "");
    Tela t;
    using T = Albo::Tasto;
    CHECK(a.righe() > 900);
    for (int k = 0; k < Albo::FOGLI; ++k, a.premi(T::foglio)) {
        CHECK(a.foglio() == k);
        a.premi(T::fine), a.disegna(t), a.premi(T::capo), a.disegna(t), a.premi(T::pagina_giu), a.disegna(t);
    }
    CHECK(a.foglio() == Albo::piloti);
    const int tutti = a.righe();
    int somma = 0;
    for (int k = 0; k < BANDIERE; ++k) a.premi(T::parte), somma += a.righe();
    CHECK(somma == tutti);
    a.premi(T::parte);
    CHECK(a.righe() == tutti);
    a.premi(T::stato), a.premi(T::stato), a.premi(T::stato);       // gli assi
    CHECK((a.righe() > 5 && a.righe() < 80));
    a.premi(T::stato);
    for (const char* c : {"b", "a", "r", "a", "c", "c", "h", "i", "n", "i"}) a.scrivi(c);
    REQUIRE(a.righe() >= 1);
    CHECK(f.persona(a.persona())->nome == "Flavio Torello Baracchini");
    CHECK(a.premi(T::esci));           // prima si cancella la ricerca, poi si chiude
    CHECK(a.righe() == tutti);
    CHECK_FALSE(a.premi(T::esci));
    const Persona* strano = nullptr;   // uno con le lettere di casa sua
    for (const auto& p : f.gente()) if (p.stato != Stato::atteso && p.nome.find("š") != std::string::npos) { strano = &p; break; }
    REQUIRE(strano);
    a.mostra(strano->id);
    CHECK(a.persona() == strano->id);
    a.avanza(0.3), a.disegna(t);       // e la fotografia
    a.premi(T::apri);
    CHECK(a.foglio() == Albo::reparti);
}

TEST_CASE("albo: col mouse si clicca dappertutto, e in volo il destino non si tocca") {
    Fronte f(1918);
    f.porta(giorno(6, 16), 12);
    Albo a(f, "");
    Tela t;
    for (const bool scrivania : {false, true}) {
        a.si_sceglie = scrivania;
        bool cambiato = false;
        std::set<int> visti;
        for (int g = 0; g < Albo::FOGLI; ++g)
            for (int y = 5; y < 540; y += 13)
                for (int x = 7; x < 960; x += 31) {
                    if (a.foglio() != g) a.vai(static_cast<Albo::Foglio>(g));
                    if (x == 7) a.rotella(x * (y % 3), y, y % 2 ? 1 : -1), a.disegna(t);
                    const bool prima = f.storico;
                    a.clicca(x, y);
                    cambiato |= f.storico != prima, visti.insert(a.persona());
                    if (f.storico) f.destino("", false), a.apri();
                    if (a.persona() >= 0) REQUIRE(f.persona(a.persona()));
                }
        CHECK(cambiato == scrivania);
        CHECK(visti.size() > 20);
    }
}

TEST_CASE("albo: i caratteri hanno tutte le lettere di tutti i nomi") {
    Fronte f(1918);
    f.porta(giorno_di(1918, 11, 4), 15);
    std::set<std::string> mancano;
    for (const char* n : {"macchina", "gost_b7", "gost_b10", "gost_a14"}) {
        const Carattere c = Carattere::carica(std::string(KOTS_DATI) + "/stile/caratteri/" + n + ".fnt");
        auto guarda = [&](const std::string& s) { for (char32_t q : decodifica_utf8(s)) if (q != U' ' && !c.ha(q)) mancano.insert(std::string(n) + " U+" + std::to_string(static_cast<unsigned>(q)) + " in «" + s + "»"); };
        for (const auto& p : f.gente()) {
            guarda(p.nome);
            if (std::string(n) != "gost_b7") continue;
            guarda(p.dove), guarda(p.prima), guarda(p.lingua), guarda(p.insegna), guarda(p.nota), guarda(p.medaglie);
            for (const auto& r : p.vita) guarda(r.testo);
            for (const auto& r : p.storia) guarda(r.testo);
        }
        for (const auto& q : f.cronaca()) guarda(q.testo);
        for (const auto& r : sc().reparti) guarda(r.nome);
        for (const auto& r : sc().tipi) guarda(r.nome);
        for (const auto& r : sc().luoghi) guarda(r.nome);
    }
    int k = 0;
    for (const auto& s : mancano) if (k++ < 12) MESSAGE(s);
    CHECK(mancano.empty());
}

TEST_CASE("ombre: quella dell'aereo sta per terra, non addosso a chi gli sta davanti") {
    const Tavolozza pal = Tavolozza::piave();
    auto ritrae = [&](bool con_ombra) {
        Set s(3, Terreno::prato);
        const V3 O{0, -2600, 0};
        s.z.tempo_che_fa(Meteo::sereno());
        Uomo u(Divisa::pilota_it, 7);
        u.elmetto = false, s.z.metti_uomo(u, O, 0), s.gira(0.1);
        Tela t(150, 180);
        Pittore p(t, pal);
        const V3 c = O + V3{0, 0, 1.3};
        Occhio o = Occhio::guarda(c + V3{1.7, 0, 0.03}, c, 390);
        o.cx = 75, o.cy = 90;
        s.foto(p, o, unita(V3{0.55, 0.75, 0.55}));
        if (con_ombra) {
            Velivolo v = Velivolo::costruisci(leggi("hanriot_hd1"), 5);
            posa_a_terra(v, O + V3{-5, 1, 0}, 0.2);
            p.ombra_a_terra(v, Modello::costruisci(v), 0);
        }
        return t;
    };
    const Tela a = ritrae(false), b = ritrae(true);
    int addosso = 0, per_terra = 0;
    for (int y = 100; y < 180; ++y) for (int x = 0; x < 150; ++x) if (a.at(x, y) != b.at(x, y)) ++(x > 40 && x < 110 ? addosso : per_terra);
    CHECK(addosso == 0);
    CHECK(per_terra > 30);
}
