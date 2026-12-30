// I corpi: che cosa fa una pallottola a un uomo o a un cavallo, come si perde sangue, che cosa fa chi resta in piedi

#include "grafica/pittore.hpp"
#include <doctest.h>

#include <algorithm>
#include <cmath>

#include "nucleo/anatomia.hpp"
#include "nucleo/bestia.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/raggi.hpp"
#include "nucleo/sangue.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
AssiMembro dritto(Membro m) { AssiMembro a; a.c = {0, 0, 1}, a.semi = sagoma(m); return a; }
Palla palla(V3 da, V3 verso, double v = 600) { Palla b; b.p = da, b.dir = unita(verso), b.v = v, b.massa = 0.0105, b.calibro = 0.0077; return b; }
Pilota sano() { Pilota u; u.presente = true; return u; }
Pilota ferito(double l_s) {
    Pilota u = sano();
    u.emorragia = l_s;
    Lesione l;
    l.membro = Membro::coscia, l.flusso = static_cast<float>(l_s);
    u.annota(l);
    return u;
}
struct Plotoni {                       // fanteria in marcia su un rettifilo lontano dal fronte
    Scena z{11};
    Plotoni() {
        const auto& te = Teatro::piave();
        z.ambienta(te), z.tempo_che_fa(Meteo::sereno());
        for (const auto& s : te.strade)
            for (std::size_t i = 0; i + 1 < s.n.size(); ++i) {
                const V3 a{s.n[i].x, s.n[i].y, 0}, b{s.n[i + 1].x, s.n[i + 1].y, 0};
                if (norma(b - a) < 700 || std::abs(te.dal_fronte(a.x, a.y)) < 4000) continue;
                Convoglio c;
                c.via = {a, b}, c.nostra = false, c.fanti = true, c.vel = 1.25, c.carri = 6, c.parte = z.ora() - 300 / c.vel / 3600;
                z.guerra({}, {c}), z.avanza(0.05);
                return;
            }
    }
    Retrovia& r() { return z.retrovie.back(); }
    void gira(double s) { for (double t = 0; t < s; t += 1 / 30.0) z.avanza(1 / 30.0); }
};
}  // namespace

TEST_CASE("corpi: gli organi stanno dentro il membro che li contiene, e hanno tutti un nome") {
    CHECK(organi().size() > 40);
    CHECK(organi().size() <= 64);      // `presi` è una maschera
    for (const auto& g : organi()) {
        INFO(g.nome);
        const V3 s = sagoma(g.membro);
        CHECK(std::string(g.nome).size() > 2);
        CHECK(std::abs(g.c.x) < 1.1 * s.x);
        CHECK(std::abs(g.c.y) < 1.1 * s.y);
        CHECK(std::abs(g.c.z) < 1.1 * s.z);
        CHECK(g.flusso >= 0);
    }
}

TEST_CASE("corpi: conta dove passa il colpo, e una pallottola non stacca un arto") {
    Casuale c(3);
    int morti_testa = 0, morti_gamba = 0, persi = 0;
    for (int i = 0; i < 200; ++i) {
        Pilota a = sano(), b = sano();
        const AssiMembro t = dritto(Membro::testa), g = dritto(Membro::gamba);
        Palla p = palla(t.c + V3{-1, c.uniforme(-0.04, 0.04), c.uniforme(-0.05, 0.05)}, {1, 0, 0}), q = palla(g.c + V3{-1, c.uniforme(-0.03, 0.03), c.uniforme(-0.1, 0.1)}, {1, 0, 0});
        morti_testa += trafiggi(a, Membro::testa, 0, t, p, c).fine != nullptr;
        morti_gamba += trafiggi(b, Membro::gamba, 1, g, q, c).fine != nullptr;
        persi += b.persi != 0;
        CHECK(p.v <= 600);
        CHECK(a.lesioni.size() <= 1);
    }
    CHECK(morti_testa > 120);
    CHECK(morti_gamba == 0);
    CHECK(persi == 0);
}

TEST_CASE("corpi: lo stesso colpo con lo stesso caso fa la stessa ferita") {
    for (std::uint64_t s = 1; s < 30; ++s) {
        Pilota a = sano(), b = sano();
        Casuale x(s), y(s);
        const AssiMembro t = dritto(Membro::torace);
        Palla p = palla(t.c + V3{-1, 0.05, 0.02}, {1, 0.03, 0}), q = p;
        trafiggi(a, Membro::torace, 0, t, p, x), trafiggi(b, Membro::torace, 0, t, q, y);
        CHECK(p.v == q.v);
        CHECK(a.emorragia == b.emorragia);
        CHECK(a.polmone == b.polmone);
    }
}

TEST_CASE("sangue: dal corpo esce quello che è versato, più piano quando la pressione cala, e il laccio lo ferma") {
    Pilota u = ferito(0.012);
    const double prima = u.sangue;
    double giu1 = 0, t = 0;
    for (; t < 60; t += 0.1) dissangua(u, 0.1, 1);
    giu1 = prima - u.sangue;
    CHECK(giu1 > 0.2);
    CHECK(static_cast<double>(u.lesioni[0].versati) == doctest::Approx(giu1).epsilon(0.01));
    CHECK(pressione(u) < 1);
    CHECK(stadio(u) >= 0);
    REQUIRE(lega(u, 0));
    const double legato = u.sangue;
    for (int i = 0; i < 600; ++i) dissangua(u, 0.1, 1);
    CHECK(legato - u.sangue < 0.25 * giu1);
    Pilota w = ferito(0.05);
    bool muore = false;
    for (t = 0; t < 1200 && !muore; t += 0.1) muore = dissangua(w, 0.1, 1) == Esito_f::muore;
    CHECK(muore);
    CHECK(t > 30);
    CHECK(prima - w.sangue > 0.35 * prima);
}

TEST_CASE("sangue: sulla fiancata ci va solo quello che esce sopra il bordo dell'abitacolo") {
    auto vola = [](Membro m, int lato) {
        Scena z(5);
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml")), {2000, 2000, 900}, 0, 45);
        auto& v = z.corpi[0];
        v.pilota.emorragia = 0.004;
        Lesione l;
        l.membro = m, l.lato = lato, l.flusso = 0.004f;
        v.pilota.annota(l);
        for (int i = 0; i < 300; ++i) z.avanza(1 / 60.0);
        return std::pair{v.pilota.colato, v.pilota.nel_vento};
    };
    const auto testa = vola(Membro::testa, 0), coscia = vola(Membro::coscia, 1);
    CHECK(testa.first > 0.005);
    CHECK(testa.second > 0.8);
    CHECK(coscia.first == 0);
}

TEST_CASE("bestie: una gamba spezzata la mette a terra, il cuore la uccide, e tutto si ripete uguale") {
    int prese = 0, giu = 0;
    for (std::uint64_t s = 1; s < 60; ++s) {
        Bestia a, b;
        Casuale x(s), y(s);
        Palla p = palla({0.48 + 0.0012 * static_cast<double>(s), -3, 0.45 + 0.01 * static_cast<double>(s % 20)}, {0, 1, 0}), q = p;
        std::string ca, cb;
        const bool presa = trafiggi(a, p, x, ca);
        CHECK(presa == trafiggi(b, q, y, cb));
        CHECK(ca == cb);
        CHECK(a.emorragia == b.emorragia);
        if (!presa) continue;
        ++prese;
        for (int i = 0; i < 100; ++i) vive(a, 0.1);
        CHECK(a.sangue <= a.pieno);
        if (a.rotta()) { ++giu; CHECK(a.giu); }
    }
    CHECK(prese > 3);
    CHECK(giu > 10);                 // chi prende lo stinco in pieno
}

TEST_CASE("plotoni: chi è colpito esce dalla fila, chi è sano lo aiuta e poi si rimette in marcia") {
    Plotoni p;
    auto& z = p.z;
    REQUIRE(p.r().cose.size() > 2);
    z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml")), p.r().cose[0].pos + V3{300, 200, 1500}, 0, 45);
    z.corpi[0].numero = 1, z.raggi.osserva = 1;
    p.gira(1);
    Casuale k(5);
    for (int i = 0; i < 40; ++i) {
        const Cosa& o = p.r().cose[1];
        const V3 u = o.asse(), m = o.fianco(), b = o.mondo({}) + u * k.uniforme(-2.6, 2.6) + m * k.uniforme(-0.9, 0.9) + V3{0, 0, k.uniforme(0.2, 1.5)}, d = unita(u + m * 0.1 - V3{0, 0, 0.35});
        Traccia t;
        t.c.p = b - d * 25, t.c.v = d * 640, t.c.massa = 0.0105, t.c.calibro = 0.0077, t.c.k = 1e-3, t.vita = 0.5, t.tiratore = 1;
        z.colpi.push_back(t), p.gira(0.07);
    }
    const auto feriti = std::count_if(z.uomini.begin(), z.uomini.end(), [](const Uomo& u) { return !u.corpo.lesioni.empty(); });
    CHECK(feriti > 0);
    CHECK(!z.raggi.lastre.empty());
    CHECK(z.raggi.lastre.back().che == Radiografia::Che::uomo);
    CHECK(z.raggi.lastre.size() <= 60);
    const V3 dove = p.r().cose[1].pos;
    p.gira(150);
    CHECK(norma(p.r().cose[1].pos - dove) > 20);           // la colonna è ripartita
    CHECK(z.barelle.size() <= 4);
    for (const auto& u : z.uomini) {
        CHECK(std::isfinite(u.pos.x + u.pos.y + u.pos.z));
        CHECK(u.corpo.sangue >= 0);
    }
}

TEST_CASE("raggi X: i colpi degli altri non fanno lastre") {
    Plotoni p;
    p.z.raggi.osserva = 1;
    const V3 q = p.r().cose[1].mondo({});
    for (int i = 0; i < 20; ++i) {
        Traccia t;
        t.c.p = q + V3{-20, 0.1 * i - 1, 8}, t.c.v = unita(q + V3{0, 0, 0.9} - t.c.p) * 640, t.c.massa = 0.0105, t.c.calibro = 0.0077, t.vita = 0.5, t.tiratore = 7;
        p.z.colpi.push_back(t), p.gira(0.07);
    }
    CHECK(p.z.raggi.lastre.empty());
}

TEST_CASE("colpi in acqua e nel fango: si riconosce dove cadono, e schegge e schizzi cambiano") {
    using C = Bagnato::Che;
    // l'acqua e il fango si tengono le schegge; l'asciutto no
    const Bagnato asciutto{C::asciutto, 0, 0, 1e9, 0}, fango{C::fango, 0, 0.9, 1e9, 0}, basso{C::acqua, 0.15, 0.2, 1e9, 0}, fondo{C::acqua, 2.0, 0.2, 1e9, 0};
    CHECK(asciutto.soffoca(1, false) == 0);
    CHECK(fango.soffoca(1, true) > fango.soffoca(1, false));
    CHECK(fondo.soffoca(1, false) > basso.soffoca(1, false));
    CHECK(fondo.soffoca(1, true) < 1);
    Scena z(3);
    z.ambienta(Teatro::piave());
    const int g = giorno_di(1918, 6, 21);
    z.orologio = {g, 10, true}, z.tempo_che_fa(Clima::piave().alle(g, 10));
    V3 fiume{}, campo{};
    for (int i = -260; i < 260; ++i)
        for (int j = -260; j < 260; ++j) {
            const V3 p{i * 30.0, j * 30.0, 0};
            const auto t = z.amb.suolo->in(p.x, p.y).tipo;
            if (t == Terreno::acqua) fiume = p;
            if (t == Terreno::arato && Teatro::piave().qui(p.x, p.y).fiume > 600) campo = p;
        }
    CHECK(z.bagnato(fiume.x, fiume.y).che == C::acqua);
    CHECK(z.bagnato(fiume.x, fiume.y).fondo > 0.1);
    z.meteo.fango = 0;
    CHECK(z.bagnato(campo.x, campo.y).che == C::asciutto);
    z.meteo.fango = 0.9;
    CHECK(z.bagnato(campo.x, campo.y).che == C::fango);
    z.meteo.t0 = -5;
    CHECK(z.bagnato(campo.x, campo.y).che == C::asciutto);          // gelata, la terra è dura
    // il disegno: polvere solo sull'asciutto, spuma solo nell'acqua, cerchi sull'acqua
    auto conta = [](const Bagnato& su, Terreno t, Fumo che) {
        Fumi f(1);
        Botto b;
        b.kg = 1, b.seme = 9, b.su = su;
        f.botto(b, t);
        return std::count_if(f.s.begin(), f.s.end(), [&](const Sbuffo& s) { return s.tipo == che; });
    };
    CHECK(conta(asciutto, Terreno::arato, Fumo::polvere) > 0);
    CHECK(conta(fango, Terreno::arato, Fumo::polvere) == 0);
    CHECK(conta(fango, Terreno::arato, Fumo::melma) > 50);
    CHECK(conta(fondo, Terreno::acqua, Fumo::spuma) > 50);
    CHECK(conta(asciutto, Terreno::arato, Fumo::spuma) == 0);
    Fumi f(1);
    Impatto i;
    i.su = Impatto::Su::acqua, i.v = {300, 0, -300}, i.sotto = fondo;
    f.impatto(i, z.meteo);
    CHECK(f.specchi.size() == 1);
    f.avanza(10, {}, nullptr);
    CHECK(f.specchi.empty());
}

TEST_CASE("ferite: nel diario la gravità conta anche il sangue, non solo l'urto") {
    Pilota u;
    CHECK(std::string(gravita(60, u)) == "ferita leggera");
    u.annota({Membro::torace, 1, {}, {}, 0.004f, 60.0f, 0, Munizione::ordinaria, false, false, 0, 0.05f});
    CHECK(std::string(gravita(60, u)) == "ferita grave");
}
