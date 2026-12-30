// I razzi Le Prieur e il moschetto dell'osservatore: quello che pesano, quello che sbagliano, quello che fanno quando va bene.
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

#include "grafica/modello.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
void in_volo(Scena& z, const std::string& n) {
    z.tempo_che_fa(Meteo::sereno());
    z.metti(Velivolo::costruisci(leggi(n), 3), {0, 0, 1500}, 0, 40);
}
void vola(Scena& z, double s, bool fuoco, V3 mira = {-1, 0, 0.2}) {
    Automatico p;
    p.quota = 1500, p.velocita = 38;
    z.avanza(s, [&](Scena& x) { auto& v = x.corpi[0]; v.comandi = p.comanda(v), v.in_piedi = true, v.comandi.mira = mira, v.comandi.fuoco_dietro = fuoco; });
}
void svuota(Velivolo& v) { for (auto& m : v.armi) if (m.mobile) m.colpi = m.dentro = 0; }
}  // namespace

TEST_CASE("razzi: li porta solo chi ha la prova, pesano, e i tubi vuoti restano appesi") {
    for (int a = 0; a < AEREI_IN_VOLO; ++a) { CAPTURE(a); CHECK((leggi(file_di(a)).razzi.quanti > 0) == (a == 8 || a == 14 || a == 22)); }
    Velivolo v = Velivolo::costruisci(leggi("spad7"), 3);
    const double nudo = v.massa();
    v.arma_razzi(99);
    CHECK(v.razzi == 6);
    CHECK(v.razzi_su() == 6);
    CHECK(v.massa() - nudo == doctest::Approx(6 * (0.6 + 0.95)).epsilon(0.02));
    v.disarma_razzi();
    CHECK(v.massa() == doctest::Approx(nudo));
    Allestimento q;
    q.razzi = 6;
    CHECK(corretto(q, leggi("spad7"), giorno_di(1918, 6, 20)).razzi == 6);
    CHECK(corretto(q, leggi("hanriot_hd1"), giorno_di(1918, 6, 20)).razzi == 0);
}

TEST_CASE("razzi: un contatto solo, ma partono sgranati, e nessuno due volte") {
    Scena z(3);
    in_volo(z, "spad7");
    z.corpi[0].arma_razzi(6);
    Automatico p;
    p.quota = 1500, p.velocita = 45;
    double primo = -1, ultimo = -1;
    int era = 0;
    for (int i = 0; i < 60 * 12; ++i) {
        z.avanza(1 / 60.0, [&](Scena& x) { x.corpi[0].comandi = p.comanda(x.corpi[0]), x.corpi[0].comandi.bombe = std::fmod(x.t, 3) > 1; });      // chi fa cilecca si ritenta
        if (const int n = z.corpi[0].razzi_tirati; n != era) { if (primo < 0) primo = z.t; ultimo = z.t, era = n; }
    }
    CHECK(era == 6);
    CHECK(z.corpi[0].razzi_su() == 0);
    CHECK(primo < 1.5);
    CHECK(ultimo - primo > 0.3);
    vola(z, 45, false);
    CHECK(z.razzi.empty());                        // arrivati a terra, non ci sono più
}

TEST_CASE("razzi: a cento metri ancora si mira, a trecento e' fortuna") {
    Casuale c(7);
    auto errore = [&](double quanto) {
        double s = 0;
        for (int i = 0; i < 300; ++i) {
            Razzo r = Razzo::parte({0, 0, 0}, {50, 0, 0}, {1, 0, 0}, 1, c);
            while (r.p.x < quanto && r.eta < 8) r.passo(1 / 240.0, {}, 1.1);
            s += r.p.y * r.p.y;
        }
        return std::sqrt(s / 300);
    };
    const double a = errore(100), b = errore(300);
    CHECK(a > 1.0); CHECK(a < 5.0);
    CHECK(b > 2.5 * a);
}

TEST_CASE("razzi: da vicino il pallone prende fuoco spesso, non sempre, e chi c'entra dentro si strina") {
    int accesi = 0;
    for (int s = 1; s <= 24; ++s) {
        Scena z(static_cast<std::uint64_t>(s));
        z.tempo_che_fa(Meteo::sereno());
        z.metti_pallone(Pallone::alza_a(Pallone::Tipo::drachen, false, {0, -2600, 0}, 700, 3));
        const V3 b = z.palloni[0].pos;
        z.razzi.push_back(Razzo::parte(b + V3{0, -70, 0}, {0, 50, 0}, {0, 1, 0}, 77, z.caso));
        z.avanza(3, [](Scena&) {});
        if (z.palloni[0].da_razzo) { ++accesi; CHECK(z.palloni[0].da_chi == 77); }
    }
    CAPTURE(accesi);
    CHECK(accesi >= 8);
    CHECK(accesi < 24);
    Scena z(3);
    in_volo(z, "spad7");
    Ambiente a;
    a.caso = &z.caso, a.cronaca = &z.cronaca;
    auto& v = z.corpi[0];
    auto strinati = [&] { std::size_t n = 0; for (const auto& p : v.parti) n += static_cast<std::size_t>(std::count_if(p.fori.begin(), p.fori.end(), [](const Foro& f) { return f.segno == Segno::bruciatura; })); return n; };
    const std::size_t prima = strinati();
    for (int i = 0; i < 60; ++i) v.nella_vampa(1, 1 / 60.0, a);
    CHECK(v.vampate == doctest::Approx(1));
    CHECK(strinati() > prima);
}

TEST_CASE("moschetto: tocca a lui quando la mitragliatrice tace, un colpo alla volta") {
    for (const char* n : {"saml_s2", "brandenburg_c1", "ufag_c1", "phonix_c1", "caproni_ca3"}) {
        CAPTURE(n);
        Scena z(3);
    in_volo(z, n);
        auto& v = z.corpi[0];
        REQUIRE(!v.moschetti.empty());
        const int posto = v.moschetti[0].posto;
        CHECK(v.moschetti[0].caricatore == (e_italiana(v.scheda().nazione) ? 6 : 5));
        vola(z, 2, false);
        CHECK(z.corpi[0].imbracciato(posto) == nullptr);           // con la mitragliatrice buona resta dov'è
        svuota(z.corpi[0]);
        vola(z, 3, false);
        REQUIRE(z.corpi[0].imbracciato(posto) != nullptr);
        CHECK(z.corpi[0].imbracciato(posto)->pronto());
    }
    Scena z(3);
    in_volo(z, "saml_s2");
    svuota(z.corpi[0]);
    vola(z, 3, false);
    const int prima = z.corpi[0].tirati_col_moschetto;
    vola(z, 10, true);
    const int tirati = z.corpi[0].tirati_col_moschetto - prima;
    CHECK(tirati >= 4);
    CHECK(tirati <= 7);
    vola(z, 90, true);
    CHECK(z.corpi[0].tirati_col_moschetto == 24);                  // finiscono anche quelle
}

TEST_CASE("moschetto: ci vogliono due braccia") {
    Scena z(3);
    in_volo(z, "brandenburg_c1");
    svuota(z.corpi[0]);
    z.corpi[0].osservatore.braccio[0] = 0.1;
    vola(z, 4, true);
    CHECK(z.corpi[0].imbracciato(1) == nullptr);
    CHECK(z.corpi[0].tirati_col_moschetto == 0);
}

TEST_CASE("moschetto: chi lo vuole lo prende, e intanto la mitragliatrice non spara") {
    Scena z(3);
    in_volo(z, "saml_s2");
    vola(z, 2, false);
    auto resta = [&] { int n = 0; for (const auto& m : z.corpi[0].armi) if (m.mobile) n += m.colpi; return n; };
    z.corpi[0].moschetto(1)->voluto = true;
    vola(z, 2, false);
    const int era = resta();
    vola(z, 5, true);
    CHECK(resta() == era);
    CHECK(z.corpi[0].tirati_col_moschetto >= 2);
    z.corpi[0].moschetto(1)->voluto = false;
    vola(z, 2, false), vola(z, 3, true);
    CHECK(resta() < era);
}

TEST_CASE("moschetto e razzi: gli obiettivi nuovi si contano") {
    int trovati = 0;
    for (const auto& o : Obiettivi::tutti()) { const std::string k = o.chiave; trovati += k == "razzo_1" || k == "vampa" || k == "moschetto"; }
    CHECK(trovati == 3);
    Ordine q = Ordine::scrivi(Compito::pallone, 8, 0, 0, false, 5, giorno_di(1918, 6, 20), 10);
    q.allestimento.razzi = 6;
    Sortita s(q);
    auto z = s.apri();
    CHECK(z->corpi[0].razzi_su() == 6);
    REQUIRE(!z->palloni.empty());
    auto& b = z->palloni[0];
    b.fuoco = 0.3, b.da_razzo = true, b.da_chi = z->corpi[0].numero, z->corpi[0].vampate = 0.5;
    Obiettivi o;
    o.comincia(), o.segui(s, *z), o.segui(s, *z);
    CHECK(o.conto("da_razzo") == 1);
    Volata v;
    v.giorno = giorno_di(1918, 6, 20), v.ora = 10, v.compito = static_cast<int>(Compito::pallone), v.aereo = 8, v.compiuto = v.rientrato = true, v.palloni = 1;
    o.chiudi(v);
    CHECK(o.conto("vampa") == 1);
    CHECK(o.conto("da_razzo") == 1);
}
