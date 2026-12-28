#include <doctest.h>

#include <bit>

#include "nucleo/crateri.hpp"
#include "nucleo/guerra.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/segni.hpp"
#include "nucleo/teatro.hpp"

using namespace kots;

TEST_CASE("crateri: le misure del manuale del 1918") {
    // granata da 15 cm con ritardo nell'argilla: circa 4 m di larghezza e 1,8 di profondità; qui il seme varia di qualche decimo
    double largo = 0, fondo = 0;
    for (int i = 0; i < 200; ++i) {
        const Cratere c = cratere({i * 13.7, i * 7.1, 0}, raggio_buca(5.5) * 1.35, Letto::terra, Spoletta::ritardo);
        largo += 2 * c.r / 200, fondo += c.fondo / 200;
    }
    CHECK(largo == doctest::Approx(4.0).epsilon(0.15));
    CHECK(fondo == doctest::Approx(1.83).epsilon(0.15));
}

TEST_CASE("crateri: la forma è continua, la conca sotto e l'orlo sopra") {
    for (int i = 0; i < 60; ++i) {
        const Cratere c = cratere({i * 3.3, -i * 5.9, 0}, 0.6 + 0.04 * i, static_cast<Letto>(i % 6), static_cast<Spoletta>(i % 3), 0.11 * i, i % 5 / 4.0);
        CHECK(c.altezza(c.distanza(c.p.x, c.p.y), c.p.x, c.p.y) == doctest::Approx(-c.fondo));
        double prima = 0, sopra = 0, salto = 0;
        for (int k = 0; k < 4000; ++k) {
            const double a = 0.0005 * k * c.portata(), x = c.p.x + a * std::cos(i * 0.7), y = c.p.y + a * std::sin(i * 0.7), h = c.altezza(c.distanza(x, y), x, y);
            if (k) salto = std::max(salto, std::abs(h - prima));
            prima = h, sopra = std::max(sopra, h);
        }
        CHECK(salto < 0.02 * c.r);
        CHECK(sopra > 0.2 * c.orlo);
        CHECK(prima == doctest::Approx(0).epsilon(0.01));
        const double g = c.r;                                   // girandoci intorno, nessun gradino
        double giro = 0, vecchia = c.altezza(c.distanza(c.p.x + g, c.p.y), c.p.x + g, c.p.y);
        for (int k = 1; k <= 2000; ++k) {
            const double t = 2 * PI * k / 2000, x = c.p.x + g * std::cos(t), y = c.p.y + g * std::sin(t), h = c.altezza(c.distanza(x, y), x, y);
            giro = std::max(giro, std::abs(h - vecchia)), vecchia = h;
        }
        CHECK(giro < 0.03 * c.r);
    }
}

TEST_CASE("crateri: la stessa buca oggi e domani, e invecchiando si colma") {
    const Cratere a = cratere({120, 44, 0}, 1.5, Letto::prato), b = cratere({120, 44, 0}, 1.5, Letto::prato);
    CHECK(a.seme == b.seme);
    CHECK(a.fondo == b.fondo);
    Cratere v = a;
    invecchia(v, 0.2);
    CHECK(v.fondo < a.fondo);
    CHECK(v.orlo < a.orlo);
    CHECK(cratere({120, 44, 0}, 1.5, Letto::roccia).fondo < a.fondo);
}

TEST_CASE("crateri: la griglia trova tutte le buche, e chi arriva dopo scava in quelle di prima") {
    Crateri z;
    Casuale k(3);
    std::vector<Cratere> v;
    for (int i = 0; i < 300; ++i) v.push_back(cratere({k.uniforme(-90, 90), k.uniforme(-90, 90), 0}, k.uniforme(0.5, 3), Letto::terra)), z.metti(v.back());
    for (int i = 0; i < 3000; ++i) {
        const double x = k.uniforme(-100, 100), y = k.uniforme(-100, 100);
        double h = 0;
        for (const auto& c : v) h = sovrapponi(h, c, c.distanza(x, y), x, y);
        CHECK(z.quota(x, y) == doctest::Approx(h));
    }
}

TEST_CASE("crateri: una bomba scava davvero il suolo sotto i piedi") {
    Scena s(5, Terreno::prato);
    CHECK(s.terra(30.0, 0.0) == 0);
    s.granata({30, 0, 0}, 12);
    s.avanza(0.1);
    REQUIRE(s.crateri.quanti() == 1);
    CHECK(s.terra(30.0, 0.0) < -0.8);
    CHECK(s.amb.suolo->in(30, 0).quota == doctest::Approx(s.terra(30.0, 0.0)));
}

TEST_CASE("crateri: la linea ne è piena, il campo di volo no, e dove ci si accampa si colmano") {
    const Teatro& te = Teatro::piave();
    int vicino = 0, lontano = 0, in_campo = 0;
    V3 una;
    for (int i = -60; i < 60; ++i)
        for (int j = -60; j < 60; ++j) {
            const double x = i * 260 + 40, y = j * 260 - 2600, f = std::abs(te.dal_fronte(x, y));
            const Cratere* b[9];
            const int n = buche_di_linea(x, y, b);
            if (f < 500) vicino += n;
            if (f > 4000) lontano += n;
            if (n) una = b[0]->p;
            for (int k = 0; k < n; ++k) CHECK(b[k]->portata() < 2 * PASSO_LINEA);
        }
    for (const auto& c : te.campi) for (int i = -10; i <= 10; ++i) in_campo += in_buca_di_linea(c.x + 25 * i, c.y);
    CHECK(vicino > 50);
    CHECK(lontano == 0);
    CHECK(in_campo == 0);
    Crateri z;
    CHECK(z.quota(una.x, una.y) == 0);
    z.linea = true;
    CHECK(z.quota(una.x, una.y) < -0.1);
    z.spiana(una, una, 4);
    CHECK(z.quota(una.x, una.y) > -0.05);
}

TEST_CASE("crateri: la rosa di un pezzo è lunga nel verso del tiro") {
    Casuale k(9);
    double lungo = 0, lato = 0;
    for (int i = 0; i < 4000; ++i) {
        const V3 q = sparsa({}, V3{0.6, 0.8, -0.3}, 50, k);
        const double u = 0.6 * q.x + 0.8 * q.y, v = -0.8 * q.x + 0.6 * q.y;
        lungo += u * u, lato += v * v;
    }
    CHECK(std::sqrt(lungo / lato) == doctest::Approx(1.45 / 0.55).epsilon(0.08));
}

TEST_CASE("crateri: una colonna gira attorno alla buca nella strada, e nessun carro ci finisce dentro") {
    const auto& te = Teatro::piave();
    Scena z(11);
    z.ambienta(te), z.tempo_che_fa(Meteo::sereno());
    bool messa = false;
    for (const auto& s : te.strade) {
        for (std::size_t i = 0; i + 1 < s.n.size() && !messa; ++i) {
            const V3 a{s.n[i].x, s.n[i].y, 0}, b{s.n[i + 1].x, s.n[i + 1].y, 0};
            if (norma(b - a) < 700 || std::abs(te.dal_fronte(a.x, a.y)) < 4000) continue;
            Convoglio c;
            c.via = {a, b}, c.nostra = false, c.vel = 1.25, c.carri = 6, c.parte = z.ora() - 300 / c.vel / 3600;
            z.guerra({}, {c}), z.avanza(0.05), messa = true;
        }
        if (messa) break;
    }
    REQUIRE(messa);
    auto& r = z.retrovie.back();
    REQUIRE(r.montata);
    const V3 u = r.cose[0].asse(), qui = r.cose[0].pos + u * 40.0;
    z.cicatrizza(buca(qui, 2.0), 1);
    REQUIRE(z.crateri.quanti() == 1);
    const Cratere c = z.crateri.tutti()[0];
    double vicino = 1e9;
    for (int k = 0; k < 260; ++k) {
        z.avanza(0.5);
        for (const auto& q : r.cose) vicino = std::min(vicino, c.distanza(q.pos.x, q.pos.y));
    }
    CHECK(vicino > 1.05);                                   // mai col centro del carro nella conca
    CHECK(punto(r.cose[0].pos - qui, u) > 40);              // ed è passato
    CHECK(punto(r.cose[5].pos - qui, u) > 8);
    CHECK(std::abs(punto(r.cose[0].pos - qui, V3{-u.y, u.x, 0})) < 0.5);      // tornato sulla sua via
}

TEST_CASE("crateri: sul campo bombardato la T si sposta dove il prato è sano, e chi rulla trova le toppe") {
    Scena z(5);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
    z.basi.push_back(Base::apri(Teatro::piave().campi.front()));
    Base& b = z.basi.back();
    b.verso = 1, b.traverso = false;
    const V3 prima = b.t();
    for (double u : {-120.0, -60.0, 0.0, 50.0}) z.cicatrizza(buca(b.mondo(u, -38), 1.8), 1);
    CHECK(std::abs(b.sposta) > 5);
    CHECK(norma(b.t() - prima) == doctest::Approx(std::abs(b.sposta)).epsilon(0.01));
    int nella = 0;
    for (const auto& c : z.crateri.tutti()) nella += std::abs(b.v(c.p) - (-38 + b.sposta)) < c.r + 2;
    CHECK(nella == 0);
    // il giorno dopo, sulla striscia, non resta conca
    Scena y(5);
    y.ambienta(Teatro::piave()), y.basi.push_back(Base::apri(Teatro::piave().campi.front()));
    y.cicatrizza(buca(y.basi.back().mondo(-60, -38), 1.8), 0.7);
    CHECK(y.crateri.quanti() == 0);
}

TEST_CASE("crateri: un binario saltato si ripara in due giorni, una buca in un prato resta") {
    const auto& te = Teatro::piave();
    V3 ferro;
    bool c_e = false;
    for (const auto& f : te.ferrovie)
        for (std::size_t i = 0; i + 1 < f.n.size() && !c_e; ++i) {
            const V3 m{(f.n[i].x + f.n[i + 1].x) / 2, (f.n[i].y + f.n[i + 1].y) / 2, 0};
            const auto q = te.qui(m.x, m.y);
            if (std::abs(te.dal_fronte(m.x, m.y)) > 3000 && q.fiume > 200 && q.strada > 60) ferro = m, c_e = true;
        }
    REQUIRE(c_e);
    Orma s = buca(ferro, 1.5);
    s.giorno = 100, s.ora = 10;
    CHECK(resta(s, 100, 14) > 0);
    CHECK(resta(s, 102, 14) == 0);
}

TEST_CASE("crateri: l'albero abbattuto lascia il troncone e la chioma a terra, una volta sola") {
    Scena z(9);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
    V3 a;
    bool c_e = false;
    for (int j = 0; j < 40 && !c_e; ++j)
        for (int i = 0; i < 40 && !c_e; ++i)
            for (const auto& p : z.campagna.in(Campagna::quadro(2000) + i, Campagna::quadro(-9000) + j).piante)
                if ((p.tipo == Verde::gelso || p.tipo == Verde::pioppo) && p.h > 5) { a = p.p, c_e = true; break; }
    REQUIRE(c_e);
    z.granata(a + V3{0.8, 0, 0}, 5.5), z.avanza(0.05);
    int ceppi = 0, a_terra = 0;
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i)
            for (const auto& p : z.campagna.in(Campagna::quadro(a.x) + i, Campagna::quadro(a.y) + j).piante) {
                if (p.tipo == Verde::tronco && norma(p.p - a) < 0.1) ++ceppi;
                if (p.tipo == Verde::abbattuta && std::hypot(p.p.x - a.x - std::cos(p.verso) * (p.r + 0.3), p.p.y - a.y - std::sin(p.verso) * (p.r + 0.3)) < 0.1) ++a_terra;
            }
    CHECK(ceppi == 1);
    CHECK(a_terra == 1);
}

TEST_CASE("crateri: chi è in una buca vecchia si salva più spesso") {
    int fuori = 0, dentro = 0;
    for (int giro = 0; giro < 2; ++giro)
        for (int k = 0; k < 40; ++k) {
            Scena z(100 + k);
            z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
            Convoglio c;
            const V3 a{2000, -9000, 0};
            c.via = {a, a + V3{900, 0, 0}}, c.nostra = false, c.vel = 1.2, c.carri = 1, c.fanti = true, c.parte = z.ora() - 200 / 1.2 / 3600;
            z.guerra({}, {c}), z.avanza(0.05);
            REQUIRE(!z.retrovie.empty());
            REQUIRE(!z.retrovie.back().cose.empty());
            auto& f = z.retrovie.back().cose[0];
            REQUIRE(f.tipo == Arredo::plotone);
            if (giro) z.cicatrizza(buca(f.pos, 4.5), 1);
            z.granata(f.pos + f.fianco() * 13.0, 5.5), z.avanza(0.05);
            (giro ? dentro : fuori) += std::popcount(static_cast<unsigned>(f.caduti));
        }
    CAPTURE(fuori); CAPTURE(dentro);
    CHECK(fuori > 20);
    CHECK(dentro < 0.6 * fuori);
}
