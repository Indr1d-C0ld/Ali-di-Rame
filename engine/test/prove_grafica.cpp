#include <array>
#include <map>
#include <doctest.h>

#include <algorithm>
#include <cstring>
#include <set>
#include <tuple>

#include "../app/volo.hpp"
#include "grafica/corpo_cabina.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
const char* const TUTTI[]{"hanriot_hd1", "albatros_d3_oef153", "aviatik_d1", "ufag_c1", "phonix_c1", "spad7", "spad13", "phonix_d1", "sopwith_camel"};
const V3 LUCE{0.35, -0.70, 0.62};
struct Foto {
    Tela t;
    Tavolozza pal = Tavolozza::piave();
    Pittore p{t, pal};
    void scatta(const Velivolo& v, const Modello& m, V3 da) {
        t.riempi(0);
        p.comincia(Occhio::guarda(v.pos + da, v.pos), LUCE), p.aereo(v, m);
    }
    int coperti() {
        int n = 0;
        for (int y = 0; y < ALTEZZA_TELA; ++y)
            for (int x = 0; x < LARGHEZZA_TELA; ++x) n += p.prof(x, y) < 1e8f;
        return n;
    }
};
}  // namespace

TEST_CASE("tavolozza: le rampe non si accavallano, vanno dal buio alla luce e stanno in 256 colori") {
    using namespace rampa;
    const Rampa r[]{SISTEMA, TELA, OLIVA, TERRA, OCRA, COMPENSATO, METALLO, ROSSO, BIANCO, VERDE, NERO, CUOIO, PELLE, LEGNO, FUOCO, FUMO, CIELO, PRATO, CAMPO, MONTE, ACQUA, GRIGIOVERDE, GRIGIOAZZURRO, NUBE, VAMPA};
    const Tavolozza p = Tavolozza::piave();
    std::set<int> usati;
    for (const auto& a : r)
        for (int k = 0; k < a.gradini; ++k) {
            CHECK(a.base + k < 256);
            CHECK(usati.insert(a.base + k).second);
            if (k > 0 && a.base != SISTEMA.base) {
                auto luce = [&](int i) { const auto c = p.rgb(i); return 0.30 * c[0] + 0.59 * c[1] + 0.11 * c[2]; };
                CHECK_MESSAGE(luce(a.base + k) > luce(a.base + k - 1), "rampa ", int(a.base), " gradino ", k);
            }
        }
    CHECK(usati.size() == 256);
}

TEST_CASE("modello: ogni pezzo che si vede ha una forma, e la forma sta dove sta il pezzo") {
    for (const char* n : TUTTI) {
        const Velivolo v = Velivolo::costruisci(leggi(n), 3);
        const Modello m = Modello::costruisci(v);
        std::vector<int> quanti(v.parti.size(), 0);
        std::vector<V3> lo(v.parti.size(), {1e9, 1e9, 1e9}), hi(v.parti.size(), {-1e9, -1e9, -1e9});
        for (const auto& t : m.t) {
            REQUIRE(t.parte >= 0);
            const auto i = static_cast<std::size_t>(t.parte);
            ++quanti[i];
            for (int k : t.v) {
                const V3 p = m.v[static_cast<std::size_t>(k)].p;
                lo[i] = {std::min(lo[i].x, p.x), std::min(lo[i].y, p.y), std::min(lo[i].z, p.z)}, hi[i] = {std::max(hi[i].x, p.x), std::max(hi[i].y, p.y), std::max(hi[i].z, p.z)};
            }
        }
        for (std::size_t i = 0; i < v.parti.size(); ++i) {
            const auto& p = v.parti[i];
            if (p.interna && p.tipo != Tipo::corpo) continue;
            if (p.nome == "rastrelliera delle bombe" && v.scheda().bombe.quante == 0) continue;      // sul caccia si monta solo quando serve
            CHECK_MESSAGE(quanti[i] > 0, n, ": senza forma: ", p.nome);
            if (!quanti[i]) continue;
            const double r = norma(p.semi) + 0.45;
            const V3 c = (lo[i] + hi[i]) * 0.5;
            CHECK_MESSAGE(norma(c - p.cg) < r, n, ": fuori posto: ", p.nome, " di ", norma(c - p.cg), " m");
        }
    }
}

TEST_CASE("si vede ciò che c'è: un'ala staccata sparisce dall'aereo e compare nel rottame") {
    for (const char* n : TUTTI) {
        Scena z(3);
        z.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 1000}, 0, 42);
        auto& v = z.corpi[0];
        const Modello m = Modello::costruisci(v);
        Foto f;
        f.scatta(v, m, {-3, 0, 16});
        const int intero = f.coperti();
        std::vector<Velivolo> via;
        v.spezza(v.id.sup[1][0], z.amb, via, "prova");
        REQUIRE(via.size() == 1);
        f.scatta(v, m, {-3, 0, 16});
        const int monco = f.coperti();
        f.scatta(via[0], m, {-3, 0, 16});
        const int pezzo = f.coperti();
        CHECK(intero > 20000);
        CHECK(monco < intero * 0.93);
        CHECK(pezzo > intero * 0.10);
    }
}

TEST_CASE("i fori e gli strappi si vedono: la tela persa lascia passare lo sfondo") {
    Velivolo v = Velivolo::costruisci(leggi("hanriot_hd1"), 3);
    const Modello m = Modello::costruisci(v);
    Foto f;
    f.scatta(v, m, {-3, 0, 14});
    const int sana = f.coperti();
    for (int l : {0, 1})
        for (int k = 0; k < 3; ++k) v.parti[static_cast<std::size_t>(v.id.sup[static_cast<std::size_t>(l)][static_cast<std::size_t>(k)])].tela = 0.2, v.parti[static_cast<std::size_t>(v.id.inf[static_cast<std::size_t>(l)][static_cast<std::size_t>(k)])].tela = 0.2;
    f.scatta(v, m, {-3, 0, 14});
    CHECK(f.coperti() < sana * 0.85);
    CHECK(f.coperti() > sana * 0.25);   // restano longheroni, centine e brandelli
}

TEST_CASE("stesso stato, stesso quadro: il disegno a più fili non cambia un pixel") {
    Velivolo v = Velivolo::costruisci(leggi("albatros_d3_oef153"), 3);
    v.pos = {0, 0, 900};
    const Modello m = Modello::costruisci(v);
    Foto a, b;
    for (Foto* f : {&a, &b}) f->p.comincia(Occhio::guarda(v.pos + V3{7, -6, 2}, v.pos), LUCE), paesaggio(f->p, 0), f->p.aereo(v, m), f->p.contorni();
    CHECK(std::equal(a.t.dati(), a.t.dati() + LARGHEZZA_TELA * ALTEZZA_TELA, b.t.dati()));
}

TEST_CASE("scoppi procedurali: nessuno uguale a un altro, e lo stesso seme rifà lo stesso") {
    Fumi a(1), b(1), c(1);
    auto con = [](std::uint64_t seme) { return Scoppio{0, {0, 0, 900}, {200, 0, 50}, Proietto::granata, seme, Carica::tritolo, 0.45, 1, 1, false}; };
    a.scoppio(con(10), Meteo::sereno()), b.scoppio(con(10), Meteo::sereno()), c.scoppio(con(11), Meteo::sereno());
    for (Fumi* f : {&a, &b, &c}) for (int k = 0; k < 90; ++k) f->avanza(1 / 60.0, {3, 1, 0});
    const auto &x = a.nuvole[0], &y = b.nuvole[0], &z = c.nuvole[0];
    REQUIRE(x.lobi.size() == y.lobi.size());
    bool uguali = true, diverso = x.lobi.size() != z.lobi.size();
    for (std::size_t i = 0; i < x.lobi.size(); ++i) {
        uguali = uguali && norma(x.dove(x.lobi[i]) - y.dove(y.lobi[i])) == 0 && x.largo(x.lobi[i]) == y.largo(y.lobi[i]);
        if (i < z.lobi.size() && norma(x.dove(x.lobi[i]) - z.dove(z.lobi[i])) > 1e-6) diverso = true;
    }
    CHECK(uguali);
    CHECK(diverso);
}

TEST_CASE("banco di volo: ogni danno da tastiera agisce, su tutti e due gli aerei, senza guasti") {
    for (int aereo : {0, 1})
        for (int d = 0; d < 9; ++d) {
            Volo v(aereo);
            v.automatico();
            Tasti t;
            v.avanza(1 / 60.0, t);
            const std::size_t prima = v.scena().cronaca.eventi.size();
            v.danno(static_cast<Danno>(d));
            for (int k = 0; k < 60; ++k) v.avanza(1 / 60.0, t);
            CHECK_MESSAGE(v.scena().cronaca.eventi.size() > prima, "aereo ", aereo, " danno ", d);
            CHECK(std::isfinite(norma(v.mio().pos)));
            CHECK(std::isfinite(norma(v.mio().w)));
        }
}

// Le giunzioni: nessun pezzo dell'aereo può restare per aria. Si semina ogni pezzo di punti fitti e si guarda chi tocca chi.
TEST_CASE("ogni pezzo dei caccia è attaccato agli altri") {
    for (const char* nome : {"hanriot_hd1", "albatros_d3_oef153", "aviatik_d1", "ufag_c1", "phonix_c1", "spad7", "spad13", "phonix_d1", "sopwith_camel"}) {
        const Velivolo v = Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI) + "/aerei/" + nome + ".toml"));
        const Modello m = Modello::costruisci(v);
        constexpr double TOLL = 0.025;
        std::map<std::array<int, 3>, std::vector<std::pair<int, V3>>> celle;
        auto cella = [&](V3 p) { return std::array<int, 3>{static_cast<int>(std::floor(p.x / TOLL)), static_cast<int>(std::floor(p.y / TOLL)), static_cast<int>(std::floor(p.z / TOLL))}; };
        std::vector<char> c_e(v.parti.size(), 0);
        for (const auto& t : m.t) {
            const auto& p = v.parti[static_cast<std::size_t>(t.parte)];
            if (t.scheletro || p.tipo == Tipo::corpo) continue;   // il pilota ha il suo modello
            c_e[static_cast<std::size_t>(t.parte)] = 1;
            const V3 A = m.v[static_cast<std::size_t>(t.v[0])].p, B = m.v[static_cast<std::size_t>(t.v[1])].p, C = m.v[static_cast<std::size_t>(t.v[2])].p;
            const int nu = static_cast<int>(norma(B - A) / 0.016) + 1, nv = static_cast<int>(norma(C - A) / 0.016) + 1;
            for (int i = 0; i <= nu; ++i)
                for (int j = 0; j <= nv; ++j) {
                    const double a = static_cast<double>(i) / nu, b = static_cast<double>(j) / nv;
                    if (a + b > 1.0001) continue;
                    const V3 P = A + (B - A) * a + (C - A) * b;
                    auto& q = celle[cella(P)];
                    if (std::none_of(q.begin(), q.end(), [&](const auto& z) { return z.first == t.parte; })) q.emplace_back(t.parte, P);
                }
        }
        // chi tocca chi, e su quale tratto di lunghezza
        std::map<std::pair<int, int>, std::pair<double, double>> tocca;
        for (const auto& [dove, chi] : celle)
            for (int k = 0; k < 27; ++k) {
                const auto vicino = celle.find({dove[0] + k % 3 - 1, dove[1] + k / 3 % 3 - 1, dove[2] + k / 9 - 1});
                if (vicino == celle.end()) continue;
                for (const auto& [i, p] : chi)
                    for (const auto& [j, q] : vicino->second)
                        if (i != j && norma(p - q) < TOLL) {
                            auto [e, nuovo] = tocca.try_emplace({i, j}, p.x, p.x);
                            e->second.first = std::min(e->second.first, p.x), e->second.second = std::max(e->second.second, p.x);
                        }
            }
        // non basta stare nello stesso groviglio: ogni pezzo deve toccare quelli a cui è avvitato davvero
        auto fra = [&](int i, auto&& giusto) {
            int n = 0;
            for (const auto& [c, x] : tocca) n += c.first == i && giusto(v.parti[static_cast<std::size_t>(c.second)]);
            return n;
        };
        auto fus = [](const Parte& q) { return q.tipo == Tipo::fusoliera || q.tipo == Tipo::cofano; };
        for (std::size_t k = 0; k < v.parti.size(); ++k) {
            const auto& p = v.parti[k];
            const int i = static_cast<int>(k);
            if (!c_e[k] || p.genitore < 0) continue;
            INFO(nome << ": " << p.nome);
            const Parte& padre = v.parti[static_cast<std::size_t>(p.genitore)];
            if (p.tipo == Tipo::montante) {
                CHECK(fra(i, [&](const Parte& q) { return q.tipo == Tipo::ala && q.piano > 0 && q.lato == p.lato; }) >= 1);
                CHECK(fra(i, [&](const Parte& q) { return q.tipo == Tipo::ala && q.piano < 0 && q.lato == p.lato; }) >= 1);
            } else if (p.tipo == Tipo::cabana) {
                CHECK(fra(i, fus) >= 1);
                CHECK(fra(i, [&](const Parte& q) { return q.tipo == Tipo::ala && q.piano > 0; }) >= 1);
            } else if (p.tipo == Tipo::ala && p.tratto == -1) CHECK(fra(i, [](const Parte& q) { return q.tipo == Tipo::cabana; }) + fra(i, [](const Parte& q) { return q.tipo == Tipo::ala; }) >= 4);
            else if (p.tipo == Tipo::gamba) {
                CHECK(fra(i, fus) >= 1);
                CHECK(fra(i, [](const Parte& q) { return q.tipo == Tipo::asse; }) == 1);
            } else if (p.tipo == Tipo::asse) CHECK(fra(i, [](const Parte& q) { return q.tipo == Tipo::gamba; }) == 2);
            else if (p.tipo == Tipo::cofano) CHECK(fra(i, fus) >= 1);
            else if (p.tipo == Tipo::munizioni && v.scheda().bombe_sotto_ali) CHECK(fra(i, [](const Parte& q) { return q.tipo == Tipo::ala && q.piano < 0; }) >= 2);      // sei bombe per ala
            else if (padre.tipo == Tipo::fusoliera) CHECK(fra(i, fus) >= 1);
            else CHECK(fra(i, [&](const Parte& q) { return &q == &padre; }) == 1);
            if (p.tipo == Tipo::ala && p.piano < 0 && p.tratto == 0) {   // la radice aderisce al fianco lungo tutta la corda, non in un punto
                double da = 1e9, a = -1e9;   // il fianco è di due tronchi: conta il tratto intero
                for (const auto& [c, x] : tocca)
                    if (c.first == i && fus(v.parti[static_cast<std::size_t>(c.second)])) da = std::min(da, x.first), a = std::max(a, x.second);
                const auto& b = v.scheda().inferiore;
                const double scavo = b.svaso > 0 ? 0.36 * (1 - std::pow(b.semicentro / b.svaso, 2.0)) : 0.0;      // dove il bordo d'uscita è scavato la corda è meno
                CHECK(a - da > 0.85 * (1 - scavo) * b.corda);
            }
        }
        // e i capi dei tiranti cadono su un pezzo dell'aereo, non nel vuoto
        for (const auto& c : v.cavi)
            if (c.tipo == Fune::volo || c.tipo == Fune::atterraggio)
                for (const V3 p : {c.punti.front(), c.punti.back()}) {
                    double d = 1e9;
                    for (const auto& t : m.t)
                        if (!t.scheletro)
                            for (int k : t.v) d = std::min(d, norma(m.v[static_cast<std::size_t>(k)].p - p));
                    INFO(nome << ": " << c.nome);
                    CHECK(d < 0.12);
                }
    }
}

namespace {
struct InCabina {                      // il corpo da solo, su uno sfondo vuoto, col tempo che passa
    Velivolo v;
    Tela tela;
    Tavolozza pal = Tavolozza::piave();
    Pittore p{tela, pal};
    CorpoInCabina corpo;
    std::vector<std::uint8_t> niente = std::vector<std::uint8_t>(static_cast<std::size_t>(LARGHEZZA_TELA * ALTEZZA_TELA), 0);
    explicit InCabina(const char* nome) : v(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + nome + ".toml"), 3)), corpo(!e_italiana(v.scheda().nazione)) {
        p.comincia(Occhio::guarda({0, 0, 0}, {1, 0, 0}), {0.35, -0.70, 0.62});
    }
    void passa(double secondi, const Mani& m, int dy = 0, double passo = 1 / 30.0) {
        for (double t = 0; t < secondi - 1e-9; t += passo) v.tempo += passo, v.sporco.pulisce = std::max(0.0, v.sporco.pulisce - passo), corpo.disegna(p, v, m, 0, dy, 1, niente, 0, LARGHEZZA_TELA, ALTEZZA_TELA);
    }
};
}  // namespace

TEST_CASE("cabina: gli occhiali li pulisce la mano della manetta, che poi torna al suo posto") {
    for (const char* nome : {"hanriot_hd1", "albatros_d3_oef153", "aviatik_d1", "ufag_c1", "phonix_c1", "spad7", "spad13", "phonix_d1", "sopwith_camel"}) {
        CAPTURE(nome);
        InCabina c(nome);
        c.passa(1, {});
        const auto prima = c.corpo.macchia(2);
        c.v.sporco.pulisce = 1.3;
        c.passa(0.62, {});
        const auto su = c.corpo.macchia(2);
        CHECK(su.pixel > 25000);                                          // davanti agli occhi, grande
        CHECK(std::abs(su.x - CorpoInCabina::strofina(c.v.sporco.pulisce)) < 230);
        CHECK(su.y < 400);
        Tela altra;                                                       // chi dipinge il vetro dopo la rimette davanti
        const Tela vuota = altra;
        c.corpo.rimetti(altra);
        CHECK(std::memcmp(altra.riga(0), vuota.riga(0), static_cast<std::size_t>(LARGHEZZA_TELA * ALTEZZA_TELA)) != 0);
        c.passa(1.6, {});
        const auto dopo = c.corpo.macchia(2);
        CHECK(std::abs(dopo.pixel - prima.pixel) <= prima.pixel / 50 + 40);
        Tela terza;
        c.corpo.rimetti(terza);                                           // finito il gesto non resta niente da rimettere
        CHECK(std::memcmp(terza.riga(0), vuota.riga(0), static_cast<std::size_t>(LARGHEZZA_TELA * ALTEZZA_TELA)) == 0);
    }
}

// Ogni posizione della barra e della manetta, anche con la mano che pulisce gli occhiali. Sei prove, così girano in parallelo
static void attaccati(const char* nome, double r) {
    for (const double b : {-1.0, 0.0, 1.0})
        for (const double gas : {0.0, 1.0}) {
            CAPTURE(nome);
            CAPTURE(r);
            CAPTURE(b);
            CAPTURE(gas);
            InCabina c(nome);
            c.v.comandi.manetta = gas;
            for (const double pulisce : {0.0, 1.3}) {
                c.v.sporco.pulisce = pulisce;
                for (int k = 0; k < 5; ++k) {
                    c.passa(0.17, {r, b, 0, gas > 0.5 ? 0.3 : 0.0}, -330, 0.17);
                    CHECK(c.corpo.stacco(0) < 0.03);
                    CHECK(c.corpo.stacco(1) < 0.03);
                }
            }
        }
}
TEST_CASE("elica: davanti al mozzo non sporge niente del motore") {
    for (const char* n : {"hanriot_hd1", "saml_s2", "brandenburg_c1", "aviatik_d1", "ufag_c1", "phonix_c1", "spad7", "spad13", "phonix_d1", "sopwith_camel"}) {
        CAPTURE(n);
        const Velivolo v = Velivolo::costruisci(leggi(n), 3);
        const Modello m = Modello::costruisci(v);
        const double davanti = v.parti[static_cast<std::size_t>(v.id.mozzo)].cg.x + 0.06;
        int fuori = 0;
        for (const auto& t : m.t) if (t.parte == v.id.motore) for (int k : t.v) fuori += m.v[static_cast<std::size_t>(k)].p.x > davanti;
        CHECK(fuori == 0);
    }
}

TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Hanriot, barra a sinistra") { attaccati("hanriot_hd1", -1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Hanriot, barra al centro") { attaccati("hanriot_hd1", 0); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Hanriot, barra a destra") { attaccati("hanriot_hd1", 1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Albatros, barra a sinistra") { attaccati("albatros_d3_oef153", -1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Albatros, barra al centro") { attaccati("albatros_d3_oef153", 0); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Albatros, barra a destra") { attaccati("albatros_d3_oef153", 1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Aviatik, volantino al centro") { attaccati("aviatik_d1", 0); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Aviatik, volantino a destra") { attaccati("aviatik_d1", 1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: SPAD, barra a sinistra") { attaccati("spad7", -1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: SPAD XIII, barra a destra") { attaccati("spad13", 1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: SPAD, barra a destra") { attaccati("spad7", 1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Phönix, barra a sinistra") { attaccati("phonix_d1", -1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Camel, barra a destra") { attaccati("sopwith_camel", 1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Camel, barra a sinistra") { attaccati("sopwith_camel", -1); }
TEST_CASE("cabina: guanti, maniche e dita restano attaccati: Phönix, barra a destra") { attaccati("phonix_d1", 1); }

TEST_CASE("fiamme: larghe dove nascono, a punta sottovento; in volo verso la coda, a terra verso l'alto") {
    for (const auto& [v, tira, giu] : {std::tuple{V3{10, 0, 0}, V3{-30, 0, 0}, false}, std::tuple{V3{0, 0, 4}, V3{}, true}}) {      // chi vola verso destra; un fuoco a terra
        double base = 0, punta = 0, dalla_base = 0, dalla_punta = 0;
        for (std::uint32_t seme = 1; seme <= 24; ++seme) {
            Foto f;
            f.t.riempi(0), f.p.comincia(Occhio::guarda({0, -10, 900}, {0, 0, 900}), LUCE);
            Fumi fumi(1);
            fumi.s.push_back({{0, 0, 900}, v, 0.05, 0.5, 0.5, 0.6, 1.0, Fumo::fiamma, seme * 7919u, 0, tira});
            fumi.disegna(f.p);
            for (int y = 0; y < ALTEZZA_TELA; ++y)
                for (int x = 0; x < LARGHEZZA_TELA; ++x) {
                    if (!f.t.riga(y)[x]) continue;
                    const double lungo = giu ? ALTEZZA_TELA / 2.0 - y : LARGHEZZA_TELA / 2.0 - x, largo = std::abs(giu ? x - LARGHEZZA_TELA / 2.0 : y - ALTEZZA_TELA / 2.0);      // lungo: quanto sottovento
                    if (lungo > 0) punta = std::max(punta, lungo); else base = std::max(base, -lungo);
                    if (std::abs(lungo) < 12) dalla_base = std::max(dalla_base, largo);
                    if (lungo > 60) dalla_punta = std::max(dalla_punta, largo);
                }
        }
        CAPTURE(giu);
        CAPTURE(base);
        CAPTURE(punta);
        CHECK(punta > 1.8 * base);
        CHECK(dalla_punta < dalla_base);
    }
}
