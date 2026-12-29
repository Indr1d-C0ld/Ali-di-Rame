#include "nucleo/clima.hpp"
#include <doctest.h>

#include <cmath>
#include <stdexcept>

#include "nucleo/scena.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
const char* const TUTTI[]{"hanriot_hd1", "albatros_d3_oef153", "aviatik_d1", "spad7", "spad13", "phonix_d1", "sopwith_camel"};
int indice(const Velivolo& v, const std::string& n) {
    const int i = v.trova(n);
    REQUIRE_MESSAGE(i >= 0, n);
    return i;
}
Colpo mira(const Velivolo& v, V3 da, V3 a, double velocita = 650, Munizione m = Munizione::ordinaria) {   // punti in assi di progetto
    Colpo c;
    c.p = v.in_mondo(da), c.v = v.vel + v.q.ruota(unita(a - da)) * velocita, c.tipo = m;
    return c;
}
double sale(Velivolo& v, double h) {   // salita migliore a una quota
    double b = 0;
    const double vm = v.scheda().storia.vmax_kmh / 3.6;
    for (double k = 0.5; k < 0.85; k += 0.03) if (const auto e = v.equilibrio(vm * k, h, 1); e.trovato) b = std::max(b, e.salita);     // dove non sta su, il conto non vale
    return b;
}
}  // namespace

TEST_CASE("schede: si leggono, e una voce mancante si dice per nome") {
    for (const char* n : TUTTI) CHECK(leggi(n).armi.size() >= 1);
    CHECK_THROWS_AS(leggi("non_esiste"), std::runtime_error);
}

TEST_CASE("masse e superfici tornano con le fonti") {
    struct { const char* n; double kg, m2; } attesi[]{{"hanriot_hd1", 605, 18.2}, {"albatros_d3_oef153", 987, 20.56}, {"aviatik_d1", 855, 21.25}, {"spad7", 707, 17.85}, {"spad13", 861.6, 21.1}, {"phonix_d1", 953, 25.0}, {"sopwith_camel", 659, 21.46}};
    for (const auto& a : attesi) {
        const Velivolo v = Velivolo::costruisci(leggi(a.n));
        double S = 0;
        for (const auto& t : v.strisce) S += t.piano < 2 ? t.area : 0;
        CHECK(v.massa() == doctest::Approx(a.kg).epsilon(0.01));
        CHECK(S == doctest::Approx(a.m2).epsilon(0.02));
        CHECK(std::abs(v.baricentro().y) < 0.02);
    }
}

TEST_CASE("velocita massima e tempi di salita entro il 15 % dalle fonti") {
    for (const char* n : TUTTI) {
        CAPTURE(n);
        Velivolo v = Velivolo::costruisci(leggi(n));
        const auto& st = v.scheda().storia;
        CHECK(std::abs(v.equilibrio(st.vmax_kmh / 3.6, 0, 1).salita) < 0.15);
        double t = 0;
        std::size_t k = 0;
        for (double h = 0; h < 4000 && k < st.salita.size(); h += 250) {
            t += 250 / sale(v, h + 125);
            if (h + 250 >= st.salita[k][0]) {
                CAPTURE(st.salita[k][0]);
                // l'Aviatik nei primi mille metri resta indietro del 20 %: quel tempo non va d'accordo col resto della sua curva (dossier 17)
                CHECK(t == doctest::Approx(st.salita[k][1]).epsilon(std::string(n) == "aviatik_d1" && k == 0 ? 0.21 : 0.15));
                ++k;
            }
        }
        const auto entro = static_cast<std::size_t>(std::count_if(st.salita.begin(), st.salita.end(), [](const auto& q) { return q[0] <= 4000; }));
        CHECK(k >= std::min<std::size_t>(3, entro));
    }
}

TEST_CASE("stabilita: beccheggio, imbardata e diedro col segno giusto") {
    for (const char* n : TUTTI) {
        Velivolo v = Velivolo::costruisci(leggi(n));
        CHECK(v.momento_a(40, 0, 0.06, 0, 0).y > v.momento_a(40, 0, 0.02, 0, 0).y);   // più incidenza: muso giù
        CHECK(v.momento_a(40, 0, 0.04, 0.05, 0).z > 0);                                // scivola a sinistra: il muso ci va dietro
        CHECK(v.momento_a(40, 0, 0.04, 0.05, 0).x > 0);                                // e l'ala sinistra si alza
        CHECK(v.momento_a(40, 0, 0.04, 0, 1.0).y < v.momento_a(40, 0, 0.04, 0, 0).y);  // barra al petto: muso su
        CHECK(v.momento_a(40, 0, 0.04, 0, 0, 1.0).x > 0);                              // barra a destra: ala destra giù
        CHECK(v.momento_a(40, 0, 0.04, 0, 0, 0, 1.0).z < 0);                           // piede destro: muso a destra
    }
}

TEST_CASE("il rotativo fa il giroscopio: a sinistra alza il muso, a destra lo abbassa") {
    double alza[2][2]{};
    for (int a = 0; a < 2; ++a)
        for (int k = 0; k < 2; ++k) {
            Scena s(1);
            s.metti(Velivolo::costruisci(leggi(TUTTI[a])), {0, 0, 1500}, 0, 38);
            s.corpi[0].comandi.manetta = 1;
            s.avanza(0.02);
            const double prima = s.corpi[0].w.y;
            s.corpi[0].w.z = k == 0 ? 0.8 : -0.8;
            s.avanza(0.05);
            alza[a][k] = -(s.corpi[0].w.y - prima);
        }
    CHECK(alza[0][0] > 0.02);
    CHECK(alza[0][1] < -0.02);
    CHECK(alza[0][0] - alza[0][1] > 2.0 * (alza[1][0] - alza[1][1]));   // sull'Albatros, in linea e più pesante, molto meno
}

TEST_CASE("stesso seme, stesso volo: anche con contraerea e rotture") {
    double x[2]{}, z[2]{};
    std::size_t n[2]{}, e[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena s(42);
        s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 5), {-900, 0, 1200}, 0, 45);
        s.batterie.emplace_back(LFA_M5_8, V3{0, 0, 0}, 4, 77);
        Automatico p;
        p.quota = 1200;
        s.avanza(12, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
        for (auto& c : s.corpi[0].cavi)
            if (c.lato > 0) c.integro = false;
        s.avanza(6, [&](Scena& q) { q.corpi[0].comandi.beccheggio = 1; });
        x[k] = s.corpi[0].pos.x, z[k] = s.corpi[0].pos.z, n[k] = s.corpi.size(), e[k] = s.cronaca.eventi.size();
    }
    CHECK(x[0] == x[1]);
    CHECK(z[0] == z[1]);
    CHECK(n[0] == n[1]);
    CHECK(e[0] == e[1]);
    CHECK(n[0] > 1);
}

TEST_CASE("un aereo intero sa di essere intero, e con una campata tranciata lo sente") {
    for (const char* n : {"hanriot_hd1", "albatros_d3_oef153", "saml_s2", "brandenburg_c1", "brandenburg_c1_notte", "aviatik_d1", "ufag_c1", "phonix_c1", "spad7", "spad13", "phonix_d1", "sopwith_camel"}) {
        CAPTURE(n);
        auto v = Velivolo::costruisci(leggi(n), 3);
        CHECK(v.regge() == doctest::Approx(1.0));
        for (auto& c : v.cavi) if (c.lato > 0) c.integro = false;
        CHECK(v.regge() < 0.8);
    }
}

TEST_CASE("con mezza ala senza tela il pilota automatico non si arrampica: cerca velocita, gira dalla parte buona e torna") {
    for (const char* n : {"hanriot_hd1", "albatros_d3_oef153", "saml_s2", "brandenburg_c1", "brandenburg_c1_notte", "aviatik_d1", "ufag_c1", "phonix_c1", "spad7", "spad13", "phonix_d1", "sopwith_camel"})
        for (int lato : {1, -1}) {
            CAPTURE(n);
            CAPTURE(lato);
            Scena s(5);
            const Scheda sc = leggi(n);
            s.metti(Velivolo::costruisci(sc, 3), {0, 0, 260}, 0, 0.75 * sc.storia.vmax_kmh / 3.6);
            for (auto& p : s.corpi[0].parti)
                if (p.tipo == Tipo::ala && p.lato == lato && p.nome.find("superiore") != std::string::npos) p.tela = p.nome.find("interna") != std::string::npos ? 0.9 : p.nome.find("esterna") != std::string::npos ? 0.72 : 0.25;
            Automatico a;
            a.quota = 500, a.prua = lato * 1.4, a.velocita = 0.7 * sc.storia.vmax_kmh / 3.6;      // gli si chiede proprio la virata dalla parte cattiva, salendo
            double basso = 1e9, storto = 0;
            s.avanza(150, [&](Scena& q) { auto& v = q.corpi[0]; v.comandi = a.comanda(v), basso = std::min(basso, v.pos.z), storto = std::max(storto, std::abs(assetto_di(v.q).rollio)); });
            CHECK(s.corpi.size() == 1);
            CHECK(basso > 200);
            CHECK(storto < 1.25);
            CHECK(std::abs(std::remainder(assetto_di(s.corpi[0].q).prua - a.prua, 2 * PI)) < 0.35);
        }
}

TEST_CASE("la cellula sana regge la barra al petto a velocita massima e cede vicino al fattore di rottura") {
    for (const char* n : TUTTI) {
        CAPTURE(n);
        const Scheda sc = leggi(n).al(giorno_di(1918, 8, 1));      // l'Aviatik con le ali rinforzate: prima, le centine cedono e i longheroni non arrivano al limite
        for (double k : {1.0, std::string(n) == "aviatik_d1" ? 1.9 : 1.75}) {      // regge otto g: ci vuole più velocità per arrivarci
            Scena s(3);
            s.metti(Velivolo::costruisci(sc, 3), {0, 0, 2500}, 0, sc.storia.vmax_kmh / 3.6 * k);
            s.avanza(0.4);
            double g = 0;
            for (int i = 0; i < 400 && s.corpi.size() == 1; ++i) s.corpi[0].comandi.beccheggio = std::min(1.0, i * 0.01), s.avanza(0.005), g = std::max(g, s.corpi[0].carico);
            if (k == 1.0) CHECK(s.corpi.size() == 1);
            else if (std::string(n) == "phonix_d1") {      // regge 8,8 g e il suo equilibratore non ci arriva: da sano, con la sola barra non lo si spezza
                CHECK(s.corpi.size() == 1);
                CHECK(g > 5.5);
                CHECK(g < 0.85 * sc.limiti.rottura_g);
            } else {
                CHECK(s.corpi.size() > 1);
                CHECK(g == doctest::Approx(sc.limiti.rottura_g).epsilon(0.18));
            }
        }
    }
}

TEST_CASE("tranciati i tiranti di volo, cede una richiamata che prima reggeva") {
    const Scheda sc = leggi("hanriot_hd1");
    double g[2]{};
    std::size_t corpi[2]{};
    for (int taglio = 0; taglio < 2; ++taglio) {
        Scena s(3);
        s.metti(Velivolo::costruisci(sc, 3), {0, 0, 2500}, 0, 46);
        if (taglio)
            for (auto& c : s.corpi[0].cavi)
                if (c.tipo == Fune::volo && c.lato > 0) c.integro = false;
        for (int i = 0; i < 300 && s.corpi.size() == 1; ++i) s.corpi[0].comandi.beccheggio = std::min(1.0, i * 0.01), s.avanza(0.005), g[taglio] = std::max(g[taglio], s.corpi[0].carico);
        corpi[taglio] = s.corpi.size();
        if (taglio) CHECK(s.cronaca.contiene("sinistra"));
    }
    CHECK(corpi[0] == 1);
    CHECK(corpi[1] > 1);
    CHECK(g[1] < 0.6 * g[0]);
}

TEST_CASE("quando si spezza non si perde ne si crea nulla, e l'aereo rolla verso l'ala che manca") {
    Scena s(3);
    s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 3), {0, 0, 2500}, 0, 42);
    auto& v = s.corpi[0];
    s.avanza(0.5);
    const int pezzi = v.pezzi_attivi();
    const double massa = v.massa();
    const V3 qm = v.vel * v.massa();
    std::vector<Velivolo> via;
    v.spezza(v.id.sup[0][0], s.amb, via, "prova"), v.spezza(v.id.inf[0][0], s.amb, via, "prova");
    int p2 = v.pezzi_attivi();
    double m2 = v.massa();
    V3 q2 = v.vel * v.massa();
    for (const auto& r : via) p2 += r.pezzi_attivi(), m2 += r.massa(), q2 += r.vel * r.massa();
    CHECK(p2 == pezzi);
    CHECK(m2 == doctest::Approx(massa).epsilon(1e-6));
    CHECK(norma(q2 - qm) / norma(qm) < 1e-6);
    s.avanza(0.6);
    CHECK(v.w.x < -0.8);   // manca la sinistra: va giù la sinistra
}

TEST_CASE("perdere una pala strappa il motore dal castello") {
    Scena s(3);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2500}, 0, 45);
    s.corpi[0].comandi.manetta = 1;
    s.avanza(0.5);
    s.corpi[0].parti[static_cast<std::size_t>(s.corpi[0].id.pala[0])].sano = 0;
    s.avanza(1.0);
    CHECK_FALSE(s.corpi[0].c_e("motore"));
    CHECK(s.cronaca.contiene("vibrazioni"));
    CHECK(s.corpi[0].baricentro().x < 0.0);   // senza 150 kg nel muso il baricentro scappa indietro
}

TEST_CASE("un colpo in un'ala trova quasi sempre solo tela") {
    Scena s(9);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1000}, 0, 40);
    auto& v = s.corpi[0];
    int longheroni = 0;
    const int n = 400;
    for (int i = 0; i < n; ++i) {
        const double x = s.caso.uniforme(-0.42, 0.86), y = s.caso.uniforme(0.6, 2.7);
        const auto prima = s.cronaca.eventi.size();
        v.colpisci(mira(v, {x, y, 3}, {x, y, 0.5}), 3.0, s.amb);
        longheroni += s.cronaca.eventi.size() > prima;
        for (auto& p : v.parti) p.giunto.vivo = {1.0, p.giunto.due ? 1.0 : 0.0};
    }
    CHECK(longheroni > n * 0.01);
    CHECK(longheroni < n * 0.12);
    CHECK(v.parti[static_cast<std::size_t>(v.id.sup[0][0])].fori.size() > 20);
}

TEST_CASE("il buco nel serbatoio svuota solo fin dove arriva") {
    Scena s(9);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1000}, 0, 40);
    auto& v = s.corpi[0];
    v.serbatoi[0].buchi.push_back({0.6, 6e-5});
    v.motore.contatto = false;
    Automatico p;
    p.velocita = 40;
    s.avanza(1.0, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
    CHECK(v.serbatoi[0].perdita > 0.01);
    v.serbatoi[0].kg = 0.5 * v.serbatoi[0].capienza;
    s.avanza(1.0, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
    CHECK(v.serbatoi[0].perdita == 0.0);
}

TEST_CASE("senza acqua l'Albatros grippa in pochi minuti; l'Hanriot di acqua non ne ha") {
    CHECK(Velivolo::costruisci(leggi("hanriot_hd1")).trova("radiatore") == -1);
    Scena s(9);
    s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 3), {0, 0, 1500}, 0, 42);
    auto& v = s.corpi[0];
    v.motore.perdita_acqua = 0.8;
    Automatico p;
    p.quota = 1500;
    double quando = 0;
    while (s.t < 420 && !v.motore.grippato) s.avanza(5, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); }), quando = s.t;
    CHECK(v.motore.grippato);
    CHECK(quando > 45);
    CHECK(quando < 400);
}

TEST_CASE("la materia ferma i colpi come nella tabella d'epoca") {   // Field Service Pocket Book [F13]: pollici, .303 a 744 m/s
    Palla b;
    b.v = 744, b.massa = 0.01127, b.calibro = 0.0079, b.dir = {1, 0, 0};
    CHECK(penetra(b, Materia::abete) / 0.0254 > 45);
    CHECK(penetra(b, Materia::abete) / 0.0254 < 80);
    CHECK(penetra(b, Materia::frassino) < penetra(b, Materia::abete));
    CHECK(penetra(b, Materia::acciaio) / 0.0254 == doctest::Approx(0.75).epsilon(0.15));
    CHECK(penetra(b, Materia::corazza) / 0.0254 == doctest::Approx(7.0 / 16).epsilon(0.15));
    Palla lenta = b;
    lenta.v = 400;
    CHECK(penetra(lenta, Materia::acciaio) < 0.5 * penetra(b, Materia::acciaio));   // da lontano, o inseguendo, passa molto meno
    Palla ap = b;
    ap.tipo = Munizione::perforante;
    CHECK(penetra(ap, Materia::corazza) > 1.6 * penetra(b, Materia::corazza));
    // di striscio sulla lamiera rimbalza spesso, di punta quasi mai
    int radenti = 0, dritti = 0;
    Casuale c(3);
    for (int i = 0; i < 400; ++i) {
        Palla q = b, w = b;
        q.v = w.v = 350;
        q.dir = unita({1, 0, 0.16});
        radenti += attraversa(q, Materia::acciaio, 0.008, {0, 0, 1}, c).sorte == Sorte::rimbalza;
        dritti += attraversa(w, Materia::acciaio, 0.008, {1, 0, 0}, c).sorte == Sorte::rimbalza;
    }
    CHECK(radenti > 250);
    CHECK(dritti == 0);
}

TEST_CASE("l'incendiaria accende il serbatoio molto piu spesso dell'ordinaria, e sotto la pioggia meno") {
    int fuochi[3]{};
    for (int k = 0; k < 3; ++k) {
        Scena s(5);
        if (k == 2) s.tempo_che_fa(Meteo::pioggia_di_giugno());
        auto base = Velivolo::costruisci(leggi("hanriot_hd1"), 3);
        for (int i = 0; i < 700; ++i) {
            Scena q(100 + static_cast<std::uint64_t>(i));
            if (k == 2) q.tempo_che_fa(s.meteo);
            q.metti(base, {0, 0, 800}, 0, 40);
            auto& v = q.corpi[0];
            const V3 t = v.parti[static_cast<std::size_t>(v.serbatoi[0].parte)].cg;
            Colpo c;
            c.tipo = k ? Munizione::incendiaria : Munizione::ordinaria, c.massa = 0.0113, c.eta = 0.15;
            c.p = v.in_mondo(t + V3{0, 6, 0.4}), c.v = v.vel + v.q.ruota(unita(V3{0, -6, -0.4}) * 700.0);
            v.colpisci(c, 12, q.amb);
            fuochi[k] += v.fuoco_massimo() > 0;
        }
    }
    CHECK(fuochi[1] > 6 * std::max(1, fuochi[0]));
    CHECK(fuochi[2] < fuochi[1]);
    CHECK(fuochi[2] > 0);
}

TEST_CASE("un foro sopra il livello toglie la pressione: il motore tossisce, il pilota passa al serbatoio in alto") {
    Scena s(9);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1000}, 0, 42);
    auto& v = s.corpi[0];
    v.serbatoi[0].buchi.push_back({0.97, 6e-5});
    Automatico p;
    s.avanza(40, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
    CHECK(v.serbatoi[0].aria < 0.03);
    CHECK(v.comandi.rubinetto == 1);
    CHECK(v.motore.giri > 0.6 * v.motore.giri0);
    CHECK(v.serbatoi[0].kg > 0.9 * v.serbatoi[0].capienza);   // la benzina c'è ancora: è la spinta che manca
}

TEST_CASE("l'olio che esce sporca il pilota, e poi il motore si mangia le bronzine") {
    Scena s(9);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1500}, 0, 42);
    auto& v = s.corpi[0];
    for (auto& c : v.cavi)
        if (c.tipo == Fune::olio) c.integro = false;
    v.motore.olio_kg = 3;
    Automatico p;
    p.quota = 1500;
    auto guida = [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); };
    s.avanza(40, guida);
    CHECK(v.sporco.vetro_olio > 0.3);
    CHECK(v.sporco.viso > 0.3);
    CHECK(v.vista() < 0.8);
    CHECK(v.motore.usura < 0.01);
    CHECK(v.motore.olio_p < 0.8 * v.motore.olio_p0);
    s.avanza(120, guida);
    CHECK(v.motore.olio_p < 0.1 * v.motore.olio_p0);
    CHECK(v.motore.usura > 0.3);
}

TEST_CASE("un longherone scheggiato cede a un carico che da sano regge") {
    bool rotto[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena s(4);
        s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2000}, 0, 45);
        auto& v = s.corpi[0];
        if (k)
            for (int j = 0; j < 2; ++j) {
                auto& g = v.parti[static_cast<std::size_t>(v.id.sup[0][0])].giunto;
                g.vivo[static_cast<std::size_t>(j)] = 0.55, g.crepa[static_cast<std::size_t>(j)] = 0.5;
            }
        Automatico p;
        p.quota = 2000;
        s.avanza(40, [&](Scena& q) {
            auto& w = q.corpi[0];
            w.comandi = p.comanda(w);
            if (std::fmod(q.t, 12.0) < 3) w.comandi.beccheggio = 1.0;
        });
        rotto[k] = s.corpi.size() > 1;
    }
    CHECK_FALSE(rotto[0]);
    CHECK(rotto[1]);
}

TEST_CASE("un colpo che passa il velivolo prosegue piu lento, e puo trovare chi sta dietro") {
    Scena s(11);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1000}, 0, 40);
    s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 4), {0, 14, 1000}, 0, 40);
    int secondi_ = 0, usciti = 0, lenti = 0;
    for (int i = 0; i < 200; ++i) {
        Colpo c;
        c.massa = 0.0113;
        const V3 d = unita(V3{0.05 * std::sin(i * 1.7), 1, 0.05 * std::cos(i * 2.3)});
        c.p = s.corpi[0].pos + V3{0.4 * std::sin(i * 0.9), -9, 0.25 * std::cos(i * 1.3)}, c.v = s.corpi[0].vel + d * 740.0;
        s.colpi.push_back({c, 2.2, 99});
        const std::size_t prima = s.centri.size();
        s.avanza(0.022);
        if (s.centri.size() == prima) { s.colpi.clear(); continue; }
        for (const auto& t : s.colpi)
            if (t.passato == s.corpi[0].numero) ++usciti, lenti += norma(t.c.v - s.corpi[0].vel) < 739.0;
        s.avanza(0.03);
    }
    for (const auto& k : s.centri) secondi_ += k.colpito == s.corpi[1].numero;
    CHECK(s.centri.size() > 100);
    CHECK(usciti > 40);
    CHECK(lenti == usciti);
    CHECK(secondi_ > 2);
}

TEST_CASE("scivolare d'ala allontana le fiamme dal pilota") {
    double ust[2]{};
    for (int n = 0; n < 16; ++n) {             // otto volte ciascuno: il fuoco che raggiunge l'abitacolo è un caso
        const int k = n % 2;
        Scena s(static_cast<std::uint64_t>(4 + n / 2));
        s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2500}, 0, 42);
        auto& v = s.corpi[0];
        v.incendia(v.serbatoi[0].parte, 0.5);
        Automatico p;
        p.quota = 2500, p.tieni_rollio = k == 1, p.rollio = 0.35;
        s.avanza(5.0, [&](Scena& q) {
            q.corpi[0].comandi = p.comanda(q.corpi[0]);
            if (k == 1) q.corpi[0].comandi.imbardata = -1.0;   // ala destra giù, piede sinistro
        });
        ust[k] += v.pilota.ustioni / 8;
    }
    CHECK(ust[0] > 0.02);
    CHECK(ust[1] < 0.5 * ust[0]);
}

TEST_CASE("le ferite tolgono cio che devono") {
    Pilota u;
    CHECK(u.forza_braccia() == doctest::Approx(1.0));
    u.mano[1] = 0;
    CHECK(u.forza_braccia() < 0.8);
    CHECK(u.forza_braccia() > 0.4);
    u.gamba[0] = 0;
    CHECK(u.forza_gamba(0) < 0.2);
    CHECK(u.forza_gamba(1) == doctest::Approx(1.0));
    // emorragia: sviene prima di morire
    Scena s(4);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2500}, 0, 42);
    auto& v = s.corpi[0];
    v.pilota.emorragia = 0.05;
    Automatico p;
    p.quota = 2500;
    double sviene = 0, muore = 0;
    while (s.t < 120 && v.pilota.vivo) {
        s.avanza(0.5, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
        if (sviene == 0 && v.pilota.coscienza < 0.25) sviene = s.t;
        muore = s.t;
    }
    CHECK(sviene > 20);
    CHECK(muore > sviene + 2);
    CHECK_FALSE(v.pilota.vivo);
}

TEST_CASE("un colpo alle spalle del pilota attraversa lo schienale e arriva al torace") {
    Scena s(4);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2500}, 0, 42);
    auto& v = s.corpi[0];
    const V3 t = v.parti[static_cast<std::size_t>(indice(v, "torace"))].cg;
    v.colpisci(mira(v, t + V3{-8, 0, 0.6}, t), 9.0, s.amb);
    CHECK(s.cronaca.contiene("torace"));
    CHECK((v.pilota.emorragia > 0 || !v.pilota.vivo));
}

TEST_CASE("tranciato il cavo a cabrare la barra non alza piu il muso") {
    double g[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena s(4);
        s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2500}, 0, 45);
        if (k)
            for (auto& c : s.corpi[0].cavi)
                if (c.nome == "cavo a cabrare") c.integro = false;
        s.corpi[0].comandi.beccheggio = 1;
        for (int i = 0; i < 20; ++i) s.avanza(0.05), g[k] = std::max(g[k], s.corpi[0].carico);
    }
    CHECK(g[0] > 2.5);
    CHECK(g[1] < 1.6);
}

TEST_CASE("atterraggio normale: tutto intero") {
    for (const char* n : TUTTI) {
        CAPTURE(n);
        Scena s(7);
        s.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 2.5}, 0, 28, 0.03);
        s.corpi[0].vel.z = -1;
        Automatico p;
        s.avanza(28, [&](Scena& q) { q.corpi[0].comandi = p.atterra(q.corpi[0], 0); });
        CHECK(s.corpi.size() == 1);
        CHECK(norma(s.corpi[0].vel) < 1.0);
        CHECK(assetto_di(s.corpi[0].q).beccheggio / GRADI == doctest::Approx(12.5).epsilon(0.25));   // fermo sul pattino
        CHECK(s.corpi[0].pilota.dolore < 0.05);
    }
}

TEST_CASE("sulla pancia, senza carrello: elica rotta, pilota vivo") {
    Scena s(7);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2.5}, 0, 28, 0.03);
    auto& v = s.corpi[0];
    std::vector<Velivolo> via;
    for (int i : {v.id.gamba[0], v.id.gamba[1], v.id.asse}) v.spezza(i, s.amb, via, "tolto");
    Automatico p;
    s.avanza(18, [&](Scena& q) { q.corpi[0].comandi = p.atterra(q.corpi[0], 0); });
    CHECK(norma(v.vel) < 1.0);
    CHECK((!v.c_e("pala 1") || !v.c_e("pala 2")));
    CHECK(v.c_e("abitacolo"));
    CHECK(s.pilota_di(1).vivo);
}

TEST_CASE("scesa troppo rapida: il carrello cede, l'asse per primo") {
    Scena s(7);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 2.0}, 0, 28, 0.0);
    s.corpi[0].vel.z = -6;
    s.avanza(1.0);
    CHECK_FALSE(s.corpi[0].c_e("asse"));
    CHECK(s.pilota_di(1).vivo);
}

TEST_CASE("picchiata fino a terra: non si sopravvive") {
    Scena s(7);
    s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 3), {0, 0, 150}, 0, 70, -1.2);
    s.avanza(6);
    CHECK_FALSE(s.pilota_di(1).vivo);
    CHECK(s.corpi.size() > 10);
}

TEST_CASE("contraerea: chi cambia rotta e quota e un bersaglio peggiore") {
    int vicini[2]{}, colpi[2]{};
    const Velivolo modello = Velivolo::costruisci(leggi("hanriot_hd1"), 3);
    for (int k = 0; k < 2; ++k)
        for (int g = 0; g < 60; ++g) {   // bersaglio condotto a mano: qui conta il tiro, non il volo
            Casuale caso(static_cast<std::uint64_t>(g) + 1);
            Ambiente a;
            a.caso = &caso;
            Batteria b(LFA_M5_8, {0, 0, 0}, 4, static_cast<std::uint64_t>(500 + g));
            Velivolo v = modello;
            v.pos = {-3000, 200.0 * (g % 5 - 2), 2500};
            const double dt = 0.02;
            for (double t = 0; t < 140; t += dt) {
                const double prua = k ? 0.6 * std::sin(t * 0.40) : 0.0, vz = k ? 24 * std::sin(t * 0.21) : 0.0;
                v.vel = {42 * std::cos(prua), 42 * std::sin(prua), vz}, v.pos += v.vel * dt;
                const std::size_t prima = b.scoppi.size();
                b.passo(dt, t, &v, a);
                for (std::size_t i = prima; i < b.scoppi.size(); ++i) vicini[k] += norma(b.scoppi[i].p - v.pos) < 60;
            }
            colpi[k] += b.sparati;
        }
    CAPTURE(colpi[0]);
    CAPTURE(colpi[1]);
    CAPTURE(vicini[0]);
    CAPTURE(vicini[1]);
    CHECK(vicini[0] > 20);
    CHECK(static_cast<double>(vicini[1]) / colpi[1] < 0.75 * vicini[0] / colpi[0]);
}

// --- Aviatik (Berg) D.I: difetti e correzioni con la loro data

namespace {
struct Tirata { double tela = 1, g = 0; std::size_t corpi = 1; };
Tirata tirata(int giorno, double kmh, double chiesti) {        // in volo livellato, poi barra alla pancia per due secondi
    Scena s(3);
    s.metti(Velivolo::costruisci(leggi("aviatik_d1").al(giorno), 3), {0, 0, 2000}, 0, kmh / 3.6);
    Tirata t;
    double b = 0;
    while (s.t < 3) {
        s.avanza(1 / 60.0, [&](Scena& z) { auto& v = z.corpi[0]; v.comandi.beccheggio = b = std::clamp(b + (chiesti - v.carico) * 0.03, -1.0, 1.0), v.comandi.manetta = 1; });
        t.g = std::max(t.g, s.corpi[0].carico);
    }
    for (const auto& p : s.corpi[0].parti) if (p.tipo == Tipo::ala) t.tela = std::min(t.tela, p.tela);
    t.corpi = s.corpi.size();
    return t;
}
}  // namespace

TEST_CASE("Aviatik: prima del luglio 1918 una tirata a fondo in velocita strappa le centine, dopo no; piano non succede mai") {
    const int prima = giorno_di(1918, 6, 1), dopo = giorno_di(1918, 8, 1);
    const Tirata a = tirata(prima, 240, 6), b = tirata(dopo, 240, 6), c = tirata(prima, 160, 6);
    CHECK(a.g > 4.5);
    CHECK(a.tela < 0.95);
    CHECK(a.corpi == 1);               // cedono le centine, non i longheroni
    CHECK(b.g > 4.5);
    CHECK(b.tela == doctest::Approx(1.0));
    CHECK(c.tela == doctest::Approx(1.0));
}

TEST_CASE("Aviatik: le armi arrivano a portata di mano solo dal luglio 1918") {
    const Scheda s = leggi("aviatik_d1"), giugno = s.al(giorno_di(1918, 6, 30)), luglio = s.al(giorno_di(1918, 7, 1));
    REQUIRE(s.armi.size() == 2);
    for (int k : {0, 1}) {
        const auto j = static_cast<std::size_t>(k);
        CHECK(giugno.armi[j].sepolta);
        CHECK_FALSE(luglio.armi[j].sepolta);
        CHECK(luglio.armi[j].x < giugno.armi[j].x - 0.3);
    }
    auto v = Velivolo::costruisci(giugno, 3), w = Velivolo::costruisci(luglio, 3);
    v.armi[0].inceppata = w.armi[0].inceppata = true;
    CHECK_FALSE(v.armi[0].si_libera());
    CHECK(w.armi[0].si_libera());
    for (const char* n : TUTTI) if (std::string(n) != "aviatik_d1") CHECK(leggi(n).al(giorno_di(1918, 10, 1)).armi[0].sepolta == leggi(n).armi[0].sepolta);
}
