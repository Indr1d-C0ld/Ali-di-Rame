// Proiettili, schegge, armi e legno contro i numeri del dossier 07.
#include <doctest.h>

#include <algorithm>
#include <cmath>

#include "nucleo/scena.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
// Quanto va ancora una pallottola dopo x metri in piano, partita da una certa quota
double resta(double k, double v0, double x, double quota) {
    Scena s(1);
    s.tempo_che_fa(Meteo::sereno());
    Traccia t;
    t.c.p = {0, 0, quota}, t.c.v = {v0, 0, 0}, t.c.k = k, t.vita = 5, t.tiratore = -1;
    s.colpi.push_back(t);
    while (!s.colpi.empty() && s.colpi[0].c.p.x < x) s.avanza(1.0 / 480);
    return s.colpi.empty() ? 0.0 : norma(s.colpi[0].c.v);
}
const Arma& prima(const Velivolo& v) { return v.armi.front(); }
}  // namespace

TEST_CASE("balistica: ogni calibro rallenta a modo suo, e in quota di meno") {   // dossier 07, §1.2, calcolo coi coefficienti d'epoca
    const Velivolo h = Velivolo::costruisci(leggi("hanriot_hd1")), a = Velivolo::costruisci(leggi("albatros_d3_oef153")), m = Velivolo::costruisci(leggi("saml_s2"));
    CHECK(resta(prima(h).k, 744, 300, 40) == doctest::Approx(571).epsilon(0.03));
    CHECK(resta(prima(h).k, 744, 600, 40) == doctest::Approx(428).epsilon(0.05));
    CHECK(resta(prima(h).k, 744, 600, 3000) == doctest::Approx(500).epsilon(0.05));
    CHECK(resta(prima(a).k, 620, 300, 40) == doctest::Approx(414).epsilon(0.05));
    CHECK(resta(prima(a).k, 620, 600, 40) == doctest::Approx(304).epsilon(0.08));
    CHECK(resta(prima(m).k, 645, 300, 40) == doctest::Approx(415).epsilon(0.05));
}

TEST_CASE("balistica: una scheggia l'aria la ferma in poche decine di metri") {
    CHECK(resta(frena_scheggia(0.0045), 600, 30, 100) == doctest::Approx(361).epsilon(0.12));
    CHECK(resta(frena_scheggia(0.0045), 600, 60, 100) < 270);
    CHECK(resta(frena_scheggia(0.020), 600, 60, 100) > resta(frena_scheggia(0.0045), 600, 60, 100) + 60);
}

TEST_CASE("bomba: di dieci chili ferisce quasi sempre a cinque metri, di rado a trenta") {
    int feriti[3]{};
    const double dove[3]{5, 11, 30};
    for (std::uint64_t k = 0; k < 6; ++k) {
        Scena s(300 + k);
        s.tempo_che_fa(Meteo::sereno());
        for (int g = 0; g < 3; ++g)
            for (int i = 0; i < 8; ++i) {
                const double f = 2 * PI * (i + 0.33 * g) / 8;
                s.metti_uomo(Uomo(Divisa::fante_it, 40 + k * 100 + static_cast<std::uint64_t>(g * 10 + i)), {dove[g] * std::cos(f), dove[g] * std::sin(f), 0}, 0);
            }
        s.granata({0, 0, 0.1}, 1.8, 7.8);
        s.avanza(1.0);
        for (std::size_t j = 0; j < s.uomini.size(); ++j) feriti[j / 8] += !s.uomini[j].macchie.empty() || !s.uomini[j].corpo.vivo;
    }
    CHECK(feriti[0] >= 42);            // su 48
    CHECK(feriti[1] > 14);             // la tavola del 1944 dà il cinquanta per cento a undici metri per una bomba migliore [R39]
    CHECK(feriti[1] < 44);
    CHECK(feriti[2] < 14);
    CHECK(feriti[2] < feriti[1]);
}

TEST_CASE("sincronizzatore: l'arma va col motore, e fuori dalla sua fascia di giri fora l'elica") {
    auto spara = [](double giri_minuto, int& colpi) {
        Scena s(5);
        s.tempo_che_fa(Meteo::sereno());
        s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 3), {0, 0, 500}, 0, 45);
        auto& v = s.corpi[0];
        const double sana = v.parti[static_cast<std::size_t>(v.id.pala[0])].sano + v.parti[static_cast<std::size_t>(v.id.pala[1])].sano;
        const int prima_ = v.armi[0].colpi;
        for (int i = 0; i < 480 * 12; ++i) {
            v.motore.giri = giri_minuto * 2 * PI / 60, v.comandi.fuoco = true;
            for (auto& m : v.armi) m.inceppata = false, m.calore = 0;
            v.spara(PASSO, s.amb);
        }
        colpi = prima_ - v.armi[0].colpi;
        return sana - v.parti[static_cast<std::size_t>(v.id.pala[0])].sano - v.parti[static_cast<std::size_t>(v.id.pala[1])].sano;
    };
    int a_1400 = 0, a_1580 = 0, a_1900 = 0;
    CHECK(spara(1400, a_1400) == 0);
    CHECK(spara(1580, a_1580) == 0);
    CHECK(spara(1900, a_1900) > 0);
    CHECK(a_1400 == doctest::Approx(70).epsilon(0.05));       // dodici secondi a 350 il minuto
    CHECK(a_1580 > a_1400 + 5);
}

TEST_CASE("freddo: la Schwarzlose rallenta e si ferma dove la Vickers spara ancora") {
    auto dura = [](const char* aereo, double gradi_a_terra) {   // colpi partiti prima di fermarsi, in media
        int n = 0;
        for (std::uint64_t k = 0; k < 12; ++k) {
            Scena s(40 + k);
            Meteo m = Meteo::sereno();
            m.t0 = gradi_a_terra;
            s.tempo_che_fa(m);
            s.metti(Velivolo::costruisci(leggi(aereo), 3), {0, 0, 3500}, 0, 45);
            auto& v = s.corpi[0];
            s.avanza(0.05);
            const int c = v.armi[0].colpi;
            for (int i = 0; i < 480 * 10 && !v.armi[0].inceppata; ++i) v.motore.giri = v.motore.giri0, v.comandi.fuoco = true, v.spara(PASSO, s.amb);
            n += c - v.armi[0].colpi;
        }
        return n / 12.0;
    };
    const double mite = dura("albatros_d3_oef153", 15), gelo = dura("albatros_d3_oef153", -2);   // −25 °C lassù
    CHECK(gelo < 0.55 * mite);
    CHECK(dura("hanriot_hd1", -2) > 1.5 * gelo);
}

TEST_CASE("legno: oltre il limite elastico l'ala resta svergolata, sotto torna com'era") {
    auto tira = [](double kv, double barra) {
        Scena s(7);
        s.tempo_che_fa(Meteo::sereno());
        const Scheda sc = leggi("albatros_d3_oef153");
        s.metti(Velivolo::costruisci(sc, 3), {0, 0, 2500}, 0, sc.storia.vmax_kmh / 3.6 * kv);
        auto& v = s.corpi[0];
        s.avanza(0.4);
        double g = 0;
        for (int k = 0; k < 40; ++k) v.comandi.beccheggio = barra, s.avanza(0.05), g = std::max(g, v.carico);
        double piu = 0;
        for (const auto& p : v.parti) if (p.tipo == Tipo::ala) piu = std::max(piu, std::abs(p.svergola));
        return std::pair{g, piu};
    };
    const auto dolce = tira(0.95, 0.35), dura = tira(1.4, 1.0);
    CAPTURE(dolce.first);
    CAPTURE(dura.first);
    CHECK(dolce.second == 0);
    CHECK(dura.first > dolce.first + 1);
    CHECK(dura.second > 0.0005);
}

TEST_CASE("longherone: lo stesso foro pesa agli attacchi e quasi niente dove il legno riposa") {
    auto colpisci = [](double lungo) {   // foro nella soletta del longherone anteriore, a questa distanza lungo la campata interna (0–1)
        double resta_ = 0;
        for (std::uint64_t k = 0; k < 8; ++k) {
            Scena s(60 + k);
            s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1000}, 0, 40);
            auto& v = s.corpi[0];
            const int i = v.trova("ala superiore sinistra interna");
            REQUIRE(i >= 0);
            const auto& p = v.parti[static_cast<std::size_t>(i)];
            const V3 qui = p.cg + p.ay * (p.semi.y * (2 * lungo - 1)) + p.ax * (p.semi.x * (1 - 2 * v.scheda().superiore.longheroni[0]));
            Colpo c;
            c.p = v.in_mondo(qui + p.az * 1.5), c.v = v.vel + v.q.ruota(p.az * -600.0), c.massa = 0.0158, c.calibro = 0.0082;
            v.colpisci(c, 3.5, s.amb);
            resta_ += p.giunto.vivo[0] / 8;
        }
        return resta_;
    };
    const double attacco = colpisci(0.98), riposo = colpisci(0.21);
    CHECK(attacco < riposo - 0.08);   // di quanto pesi un foro solo la fonte non lo dice: conta la differenza
    CHECK(riposo > 0.93);
}
