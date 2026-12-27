// Quel che la guerra lascia per terra: nasce, si scrive, si ritrova dov'era, e col tempo qualcuno o qualcosa lo cancella.
#include <doctest.h>

#include <cstdio>
#include <filesystem>
#include <fstream>

#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Orma orma(Orma::Che che, V3 p, int giorno, double ora, double r = 1.5) {
    Orma s;
    s.che = che, s.p = p, s.giorno = giorno, s.ora = ora, s.r = r;
    return s;
}
int quante(const std::vector<Orma>& v, Orma::Che c) { return static_cast<int>(std::count_if(v.begin(), v.end(), [&](const Orma& s) { return s.che == c; })); }
std::string foglio(const char* n) { return (std::filesystem::temp_directory_path() / n).string(); }
}  // namespace

TEST_CASE("i segni: quanto dura ogni cosa, e dove") {
    const Teatro& te = Teatro::piave();
    const int g = giorno_di(1918, 5, 6);
    const V3 campo{te.campi[0].x, te.campi[0].y, 0};
    V3 prato{}, trincea{}, greto{};
    for (int i = -200; i < 200 && (norma(prato) < 1 || norma(trincea) < 1 || norma(greto) < 1); ++i)
        for (int j = -200; j < 200; ++j) {
            const V3 p{campo.x + i * 137.0, campo.y + j * 137.0, 0};
            if (p.x < te.ovest || p.x > te.est || p.y < te.sud || p.y > te.nord) continue;
            const auto q = te.qui(p.x, p.y);
            const double l = std::abs(te.dal_fronte(p.x, p.y));
            if (norma(prato) < 1 && l > 6000 && q.strada > 80 && q.fiume > 200 && std::hypot(p.x - campo.x, p.y - campo.y) > 900 && te.terreno(p.x, p.y) != Terreno::acqua && q.campo < 0) prato = p;
            if (norma(trincea) < 1 && l < 300 && q.strada > 80 && q.fiume > 30) trincea = p;
            if (norma(greto) < 1 && q.fiume < -20) greto = p;
        }
    REQUIRE(norma(prato) > 1);
    REQUIRE(norma(trincea) > 1);
    REQUIRE(norma(greto) > 1);
    auto a = [&](Orma::Che c, V3 p, int giorni, double ore = 0) { return resta(orma(c, p, g, 9), g + giorni, 9 + ore); };
    using C = Orma::Che;
    CHECK(a(C::buca, prato, 0) == 0);                          // non è ancora successo
    CHECK(a(C::buca, prato, -3) == 0);
    CHECK(a(C::buca, prato, 0, 1) > 0.95);
    CHECK(a(C::buca, campo, 0, 1) > 0.5);                      // sul campo d'aviazione si riempie in giornata
    CHECK(a(C::buca, campo, 2) == 0);
    CHECK(a(C::buca, prato, 60) > 0.4);                        // nei campi resta fino all'aratura
    CHECK(a(C::buca, prato, 190) == 0);
    CHECK(a(C::buca, trincea, 170) > 0.5);                     // in linea non la riempie nessuno
    CHECK(resta(orma(C::buca, greto, giorno_di(1918, 6, 9), 9), giorno_di(1918, 6, 12), 9) > 0.9);
    CHECK(resta(orma(C::buca, greto, giorno_di(1918, 6, 15), 9), giorno_di(1918, 6, 22), 9) == 0);         // la piena del Solstizio
    CHECK(a(C::relitto, campo, 2) == 0);
    CHECK(a(C::relitto, prato, 1) > 0);
    CHECK(a(C::relitto, prato, 6) == 0);
    CHECK(a(C::relitto, trincea, 12) > 0);
    CHECK(a(C::casa, prato, 170) == 1);
    CHECK(a(C::albero, prato, 170) == 1);
    CHECK(a(C::rogo, prato, 5) > 0.7);
    CHECK(a(C::rogo, prato, 80) == 0);
    CHECK(resta(orma(C::rogo, prato, giorno_di(1917, 12, 20), 9), giorno_di(1918, 1, 25), 9) > 0.9);        // d'inverno l'erba non cresce
    Orma h = orma(C::arredo, campo, g, 9, 1);
    h.n = static_cast<int>(Arredo::hangar);
    CHECK(resta(h, g + 4, 9) > 0);
    CHECK(resta(h, g + 14, 9) == 0);
    h.n = static_cast<int>(Arredo::fusto);
    CHECK(resta(h, g + 2, 9) == 0);
    CHECK(a(C::campata, trincea, 0, 8) == 1);                  // di giorno, sotto il tiro, non ci lavora nessuno
    CHECK(a(C::campata, trincea, 4) == 0);
}

TEST_CASE("i segni: si scrivono in coda, si rileggono uguali, e una riga guasta non ferma le altre") {
    const std::string f = foglio("kots_prove_segni.txt");
    std::filesystem::remove(f);
    CHECK(Orme::leggi(f).tutti.empty());
    std::vector<Orma> v{orma(Orma::Che::buca, {1234.5, -99.25, 0}, 500, 9.5, 1.25), orma(Orma::Che::relitto, {10, 20, 1.5}, 501, 12)};
    v[1].assetto = Quat::assetto(1.0, 0.2, 0.3), v[1].nome = "hanriot_hd1", v[1].pezzi = "9..123";
    REQUIRE(Orme::aggiungi(f, {v[0]}));
    std::ofstream(f, std::ios::app) << "questa riga non vuol dire niente\n1 2\n0 5 nan 1 2 3 4 5 6\n";
    REQUIRE(Orme::aggiungi(f, {v[1]}));
    const Orme k = Orme::leggi(f);
    REQUIRE(k.tutti.size() == 2);
    CHECK(k.tutti[0].p.x == doctest::Approx(1234.5));
    CHECK(k.tutti[0].ora == doctest::Approx(9.5));
    CHECK(k.tutti[0].r == doctest::Approx(1.25));
    CHECK(k.tutti[1].nome == "hanriot_hd1");
    CHECK(k.tutti[1].pezzi == "9..123");
    CHECK(norma(k.tutti[1].assetto.ruota({1, 0, 0}) - v[1].assetto.ruota({1, 0, 0})) < 1e-3);
    std::filesystem::remove(f);
}

TEST_CASE("i segni: la sortita dopo trova quello che ha lasciato la prima") {
    const int g = giorno_di(1918, 7, 9);
    auto ordine = [&](int giorno, double ora) { return Ordine::scrivi(Compito::campo, 0, 0, 0, false, 4, giorno, ora); };
    Orme guerra;
    V3 dove_casa{}, dove_hangar{}, dove_relitto{};
    int pezzi = 0;
    {
        Sortita s(ordine(g, 9));
        const auto z = s.apri(&guerra);
        CHECK(z->antichi.empty());
        // una casa, un hangar, un aereo in fila, una buca nel prato
        const Quadro* q = nullptr;
        for (int k = 0; !q && k < 900; ++k)
            if (const Quadro& c = z->campagna.in(Campagna::quadro(s.ordine.meta.x) + k % 30 - 15, Campagna::quadro(s.ordine.meta.y) + k / 30 - 15); !c.case_.empty() && c.case_[0].tipo == Arredo::casa) q = &c;
        REQUIRE(q);
        dove_casa = q->case_[0].pos;
        z->granata(dove_casa + V3{0, 0, 0.3}, 30);
        Base* b = nullptr;
        for (auto& k : z->basi) if (norma(V3{k.campo->x, k.campo->y, 0} - V3{s.ordine.meta.x, s.ordine.meta.y, 0}) < 700) b = &k;
        REQUIRE(b);
        for (const auto& c : b->cose) if (c.tipo == Arredo::hangar) dove_hangar = c.pos;
        REQUIRE(norma(dove_hangar) > 1);
        z->granata(dove_hangar + V3{0, 0, 0.3}, 20);
        z->granata(z->corpi[2].pos + V3{0.5, 0.5, -0.8}, 2);
        z->granata(s.ordine.meta + V3{900, 40, 0.1}, 5.5);
        for (int i = 0; i < 40; ++i) z->avanza(0.1);
        dove_relitto = z->corpi[2].pos, pezzi = z->corpi[2].pezzi_attivi();
        CHECK(q->case_[0].tipo == Arredo::rudere);
        const auto nuove = raccogli(*z);
        CHECK(quante(nuove, Orma::Che::casa) >= 1);
        CHECK(quante(nuove, Orma::Che::arredo) >= 1);
        CHECK(quante(nuove, Orma::Che::buca) >= 3);
        CHECK(quante(nuove, Orma::Che::relitto) >= 1);
        // il giro per il file non cambia niente
        const std::string f = foglio("kots_prove_segni_2.txt");
        std::filesystem::remove(f);
        REQUIRE(Orme::aggiungi(f, nuove));
        guerra = Orme::leggi(f);
        CHECK(guerra.tutti.size() == nuove.size());
        std::filesystem::remove(f);
    }
    auto rudere = [&](Scena& z) {
        bool si = false;
        z.campagna.ritocca(dove_casa, [&](Quadro& q) { for (const Cosa& c : q.case_) si |= norma(c.pos - dove_casa) < 0.5 && c.tipo == Arredo::rudere; });
        return si;
    };
    auto hangar = [&](Scena& z) { for (const auto& b : z.basi) for (const auto& c : b.cose) if (norma(c.pos - dove_hangar) < 0.5) return c.rotta; return -1.0; };
    {   // per il replay: la casa cade quando è caduta, non prima
        const auto casa = std::find_if(guerra.tutti.begin(), guerra.tutti.end(), [](const Orma& q) { return q.che == Orma::Che::casa; });
        REQUIRE(casa != guerra.tutti.end());
        Campagna c;
        int crolli = 0;
        ritocca(c, *casa, [&](const Cosa&) { ++crolli; });
        CHECK(crolli == 1);
        ritocca(c, *casa, [&](const Cosa&) { ++crolli; });
        CHECK(crolli == 1);
    }
    {   // la stessa mattina, più presto: non è ancora successo niente
        Sortita s(ordine(g, 7));
        const auto z = s.apri(&guerra);
        CHECK_FALSE(rudere(*z));
        CHECK(hangar(*z) == 0);
        CHECK(z->cicatrici.empty());
    }
    {   // tre ore dopo, da un'altra parte dello stesso cielo
        Sortita s(Ordine::scrivi(Compito::caccia, 0, 0, 0, false, 9, g, 12));
        const auto z = s.apri(&guerra);
        CHECK(rudere(*z));
        CHECK(hangar(*z) > 0.3);
        CHECK(z->cicatrici.size() >= 3);
        REQUIRE(!z->antichi.empty());
        double d = 1e9;
        int suoi = 0;
        for (int k : z->antichi) {
            const auto& v = z->corpi[static_cast<std::size_t>(k)];
            if (norma(v.pos - dove_relitto) < d) d = norma(v.pos - dove_relitto), suoi = v.pezzi_attivi();
            CHECK_FALSE(v.comandabile());
        }
        CHECK(d < 0.6);
        CHECK(suoi == pezzi);
        const V3 prima = z->corpi[static_cast<std::size_t>(z->antichi[0])].pos;
        for (int i = 0; i < 30; ++i) z->avanza(0.1);
        CHECK(norma(z->corpi[static_cast<std::size_t>(z->antichi[0])].pos - prima) < 0.02);       // sta fermo dov'è
        for (const auto& n : raccogli(*z)) CHECK((n.che != Orma::Che::relitto && n.che != Orma::Che::arredo));   // e non si conta due volte
    }
    {   // due settimane dopo: la casa no, il resto è a posto
        Sortita s(ordine(g + 15, 9));
        const auto z = s.apri(&guerra);
        CHECK(rudere(*z));
        CHECK(hangar(*z) == 0);
        CHECK(z->antichi.empty());
    }
}

TEST_CASE("i segni: la passerella rotta stamattina e' rotta anche oggi pomeriggio, e non vale due volte") {
    const int g = giorno_di(1918, 6, 18);
    Orme guerra;
    {
        Sortita s(Ordine::scrivi(Compito::ponte, 2, 0, 0, false, 6, g, 9));
        const auto z = s.apri(&guerra);
        z->granata(z->ponti[0].centro(5) + V3{0.4, 0, 0.1}, 6);
        z->avanza(0.5);
        REQUIRE(z->ponti[0].rotte() >= 1);
        guerra.tutti = raccogli(*z);
        CHECK(quante(guerra.tutti, Orma::Che::campata) == z->ponti[0].rotte());
        CHECK(quante(guerra.tutti, Orma::Che::buca) == 0);      // nell'acqua non restano buche
    }
    Sortita s(Ordine::scrivi(Compito::ponte, 2, 0, 0, false, 6, g, 15));
    const auto z = s.apri(&guerra);
    CHECK(z->ponti[0].rotte() >= 1);
    CHECK(quante(raccogli(*z), Orma::Che::campata) == 0);
    Sortita t(Ordine::scrivi(Compito::ponte, 2, 0, 0, false, 6, g + 5, 9));
    CHECK(t.apri(&guerra)->ponti[0].rotte() == 0);
}
