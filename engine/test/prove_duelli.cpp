// I duelli: gli scontri veri si aprono da ogni posto, ognuno combatte a modo suo, il fronte non se ne accorge, il libro si ricorda

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>

#include "nucleo/avversario.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"
#include "nucleo/teatro.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
const Persona& asso(const std::string& n) {
    for (const auto& p : Schieramento::piave().assi) if (p.nome == n) return p;
    throw std::runtime_error("non c'è " + n);
}
// c'era: o è l'aereo che il comando dà a chi gioca, o qualche reparto lo aveva già
bool volava(int aereo, int giorno) {
    if (arrivo_di(aereo) <= giorno) return true;
    const auto& sc = Schieramento::piave();
    for (const auto& r : sc.reparti) for (double dado : {0.01, 0.99}) if (const int t = r.tipo(giorno, dado); t >= 0 && sc.tipi[S(t)].modello.starts_with(file_di(aereo))) return true;
    return false;
}
struct Modo { double spara = 0, sopra = 0; int n = 0; };       // a che distanza spara, in media; quanto sta più in alto
Modo combatte(Maniera m) {
    Modo q;
    int visto = 0;
    for (std::uint64_t seme = 1; seme <= 4; ++seme) {
        Scena z(seme);
        const Scheda s = Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), b = Scheda::carica(KOTS_DATI "/aerei/brandenburg_c1.toml");
        z.metti(Velivolo::costruisci(b, seme), {0, 0, 2000}, 0, 42), z.metti(Velivolo::costruisci(s, seme + 9), {-900, 100, 2150}, 0, 48);
        Automatico p;
        p.quota = 2000, p.velocita = 40, p.prua = 0;
        Avversario a;
        a.bravura = 0.7, a.maniera.alto = m.alto, a.maniera.vicino = m.vicino, a.maniera.sole = m.sole;
        z.avanza(110, [&](Scena& x) {
            x.corpi[0].comandi = p.comanda(x.corpi[0]);
            x.corpi[1].comandi = a.comanda(x.corpi[1], x.corpi[0], x);
            const V3 d = x.corpi[1].pos - x.corpi[0].pos;
            q.sopra += d.z, ++visto;
            if (x.corpi[1].comandi.fuoco) q.spara += norma(d), ++q.n;
        });
    }
    if (q.n) q.spara /= q.n;
    q.sopra /= visto;
    return q;
}
}  // namespace

TEST_CASE("duelli: i dati si leggono, e ogni scontro è completo e dichiara le sue stime") {
    const auto& D = Duelli::tutti();
    CHECK(D.v.size() == 14);
    CHECK(D.manca.empty());
    std::set<std::string> id;
    for (const auto& d : D.v) {
        CAPTURE(d.id);
        CHECK(id.insert(d.id).second);
        CHECK(!d.racconto.empty()); CHECK(!d.fine.empty()); CHECK(!d.stima.empty());
        CHECK(d.punto.x > Teatro::piave().ovest); CHECK(d.punto.x < Teatro::piave().est); CHECK(d.punto.y > Teatro::piave().sud); CHECK(d.punto.y < Teatro::piave().nord);
        int noi = 0, loro = 0, si = 0, mete = 0;
        for (const auto& c : d.chi) {
            (aereo_nostro(c.aereo) ? noi : loro)++, si += c.si_vola, mete += c.meta;
            CHECK(volava(c.aereo, d.giorno));       // nessuno vola un aereo che non c'era ancora
            CHECK(c.di < static_cast<int>(d.chi.size()));
        }
        CHECK(noi > 0); CHECK(si > 0);
        if (d.palloni.empty()) { CHECK(loro > 0); CHECK(mete > 0); }
    }
    for (std::size_t i = 1; i < D.v.size(); ++i) CHECK(D.v[i - 1].giorno <= D.v[i].giorno);
}

TEST_CASE("duelli: ogni posto si apre, tutti in aria, e nessun altro ci si mette in mezzo") {
    for (const auto& d : Duelli::tutti().v)
        for (int l = 0; l < static_cast<int>(d.chi.size()); ++l) {
            if (!d.chi[S(l)].si_vola) continue;
            CAPTURE(d.id); CAPTURE(l);
            const Ordine o = d.ordine(l, 3);
            CHECK(o.aereo == d.chi[S(l)].aereo); CHECK(o.giorno == d.giorno);
            Sortita s(o);
            auto z = s.apri();
            for (int i = 0; i < 60; ++i) z->avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = s.da_solo(x), s.comanda(x); }), s.passo(*z, 1 / 60.0);
            CHECK(z->corpi.size() == d.chi.size());
            CHECK(!s.finita(*z));
            for (int i = 0; i < static_cast<int>(d.chi.size()); ++i) CHECK(s.sorte_di(*z, i) == 0);
            CHECK(s.partita(*z).esito == 0);
            for (const auto& q : s.esito(*z).righe) CHECK(q.find("Allora") == std::string::npos);        // com'era andata si legge solo a duello finito
        }
}

TEST_CASE("duelli: chi spara da vicino spara da vicino, chi aspetta in quota sta più in alto") {
    const Modo uno = combatte(Maniera{}), vicino = combatte(Maniera{0, 1, -1}), alto = combatte(Maniera{1, 0, -1});
    CAPTURE(uno.spara); CAPTURE(vicino.spara); CAPTURE(uno.sopra); CAPTURE(alto.sopra);
    REQUIRE(uno.n > 0); REQUIRE(vicino.n > 0);
    CHECK(vicino.spara < 0.85 * uno.spara);
    CHECK(alto.sopra > uno.sopra + 10);
}

TEST_CASE("duelli: chi torna a casa toglie il dito dal grilletto") {
    Scena z(3);
    z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/albatros_d3_oef153.toml"), 3), {0, 0, 2000}, 0, 42);
    z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), 12), {-900, 100, 2150}, 0, 48);
    Automatico p;
    p.quota = 2000, p.velocita = 40;
    Avversario a;
    a.bravura = 0.9;
    int lontano = 0, vicino = 0;
    z.avanza(110, [&](Scena& x) {
        x.corpi[0].comandi = p.comanda(x.corpi[0]), x.corpi[1].comandi = a.comanda(x.corpi[1], x.corpi[0], x);
        if (x.corpi[1].comandi.fuoco) ++(norma(x.corpi[1].pos - x.corpi[0].pos) > 450 ? lontano : vicino);
    });
    CHECK(vicino > 0);
    CHECK(lontano == 0);
}

TEST_CASE("duelli: le maniere scritte sono di chi dicono le fonti") {
    CHECK(asso("Silvio Scaroni").maniera.vicino > 0.8); CHECK(asso("Flavio Torello Baracchini").maniera.vicino > 0.8);
    CHECK(asso("Francesco Baracca").maniera.alto > 0.6); CHECK(asso("Francesco Baracca").maniera.vicino < 0.5);
}

TEST_CASE("duelli: un pilota si sfida solo quando c'era, e il segno sta solo sul suo aereo") {
    int quanti = 0;
    for (const auto& p : Schieramento::piave().assi)
        for (const auto& o : occasioni_di(p)) {
            ++quanti;
            CAPTURE(p.nome);
            CHECK(o.da <= o.a); CHECK(volava(o.aereo, o.da));
            CHECK((o.aereo == 22 && p.pittura == "mir") == pittura_di(p, o.aereo).empty());       // il 27 di Cerutti è già dipinto così di suo
        }
    CHECK(quanti > 40);
    CHECK(pittura_di(asso("Francesco Baracca"), 8) == "cavallino");
    CHECK(pittura_di(asso("Francesco Baracca"), 0) == "senza");       // sull'Hanriot non risulta
    CHECK(pittura_di(asso("Godwin Brumowski"), 1) == "brumowski");
}

TEST_CASE("duelli: la sfida libera mette in aria chi si è chiesto, dove si è chiesto") {
    Sfida f;
    for (std::size_t i = 0; i < Schieramento::piave().assi.size(); ++i) if (Schieramento::piave().assi[i].nome == "Silvio Scaroni") f.asso = static_cast<int>(i);
    f.aereo = 1, f.giorno = giorno_di(1918, 3, 1), f.quota = 3000, f.suoi = 2;
    for (int c = 0; c < Sfida::COME; ++c) {
        f.come = static_cast<Sfida::Come>(c);
        const Duello d = f.duello();
        REQUIRE(d.chi.size() == 6);
        Sortita s(d.ordine(0, 2));
        auto z = s.apri();
        const double io = z->corpi[S(s.corpo_di(0))].pos.z;
        double lui = 0;
        for (int i = 0; i < 6; ++i) if (d.chi[S(i)].asso == f.asso) lui = z->corpi[S(s.corpo_di(i))].pos.z;
        CAPTURE(c);
        if (f.come == Sfida::io_sopra) CHECK(io > lui + 200);
        else if (f.come == Sfida::lui_sopra) CHECK(lui > io + 200);
        else CHECK(std::abs(io - lui) < 200);
    }
}

TEST_CASE("duelli: il libro si scrive, si rilegge e fa i conti") {
    const auto f = std::filesystem::temp_directory_path() / "kots_duelli_prova.txt";
    std::filesystem::remove(f);
    {
        LibroDuelli l = LibroDuelli::leggi(f.string());
        CHECK(l.fatte.empty());
        CHECK(l.aggiungi({"graser", 1, 1, 90, 1})); CHECK(l.aggiungi({"graser", 0, 2, 40, 0})); CHECK(l.aggiungi({"sfida:Godwin Brumowski", 0, 1, 130, 1}));
    }
    const LibroDuelli l = LibroDuelli::leggi(f.string());
    REQUIRE(l.fatte.size() == 3);
    CHECK(l.fatte[2].id == "sfida:Godwin Brumowski");         // il nome ha uno spazio
    const auto s = l.somma("graser");
    CHECK(s.volte == 2); CHECK(s.vinti == 1); CHECK(s.persi == 1); CHECK(s.svelto == 90);
    CHECK(l.somma("graser", 0).volte == 1);
    std::filesystem::remove(f);
}
