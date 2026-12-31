// Il campo di volo: messa in moto a mano, tacchi, decollo e rientro in automatico, urti contro hangar e in volo

#include <filesystem>
#include <doctest.h>

#include "nucleo/avieri.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(const char* n) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"); }
int campo_di(const Scena& z, const char* nome) {
    for (std::size_t i = 0; i < z.basi.size(); ++i)
        if (z.basi[i].campo->nome == nome) return static_cast<int>(i);
    return -1;
}

// Messa in moto con gli avieri, decollo, un giro e atterraggio, tutto in automatico. Dice dove si è fermato
struct Giro { bool gira = false, vola = false, fermo = false; double corsa = 0, u = 0, v = 0, t = 0; V3 fine; int persi = 0; };
Giro giro(const char* chi, const char* casa, const Meteo& m) {
    Scena z(5);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(m);
    const int k = campo_di(z, casa);
    REQUIRE(k >= 0);
    const Base& b = z.basi[S(k)];
    z.metti(Velivolo::costruisci(leggi(chi), 3), {}, 0, 0);
    auto& v = z.corpi[0];
    const int interi = v.pezzi_attivi();
    posa_a_terra(v, b.partenza(), b.prua()), v.spegni_e_raffredda();
    Avieri av;
    av.schiera(z, 0, k, 77);
    Automatico p;
    Giro g;
    using F = Avieri::Fase;
    int stato = 0;
    V3 p0;
    while (z.t < 420 && !g.fermo) {
        av.passo(z, 1 / 60.0);
        z.avanza(1 / 60.0, [&](Scena&) {
            if (stato == 0) {
                v.comandi.beccheggio = 1;
                if (av.fase == F::pronti && av.da > 0.5) av.contatto();
                if (av.fase == F::gira) g.gira = true, v.comandi.manetta = av.da < 3 ? 0.35 : 0.6;
                if (av.fase == F::gira && av.da > 6 && v.motore.calore > (v.motore.rotativo ? 0.07 : 0.10)) av.via_i_tacchi();
                if (av.fase == F::via_tacchi && av.da > 2.2) stato = 1, p0 = v.pos;
            } else if (stato == 1) {
                v.comandi = p.decolla(v, b.prua(), b.quota);
                if (g.corsa == 0 && !v.a_terra && v.pos.z > b.quota + 3) g.corsa = norma(v.pos - p0);
                if (p.in_volo(v, b.quota)) stato = 2, g.vola = true;
            } else v.comandi = p.rientra(v, b);
        });
        g.fermo = stato == 2 && p.tratto() == 3 && v.a_terra && norma(v.vel) < 0.5;
    }
    g.u = b.u(v.pos), g.v = b.v(v.pos), g.t = z.t, g.fine = v.pos, g.persi = interi - v.pezzi_attivi();
    return g;
}
void va_e_torna(const char* chi, const char* casa, const Meteo& m, double lunga = 330) {
    const Giro g = giro(chi, casa, m);
    CAPTURE(g.t);
    CAPTURE(g.corsa);
    CAPTURE(g.u);
    CAPTURE(g.v);
    CHECK(g.gira);
    CHECK(g.vola);
    CHECK((g.corsa > 60 && g.corsa < lunga));
    CHECK(g.fermo);
    CHECK(g.persi == 0);
    CHECK((std::abs(g.u) < 400 && std::abs(g.v) < 130));   // dentro il campo, lontano dalle tende
}
}  // namespace

TEST_CASE("campo: l'Hanriot mette in moto, decolla da S. Luca e ci torna intero") { va_e_torna("hanriot_hd1", "S. Luca", Meteo::sereno()); }
TEST_CASE("campo: l'Albatros mette in moto, decolla da Ghirano e ci torna intero") { va_e_torna("albatros_d3_oef153", "Ghirano", Meteo::sereno()); }
TEST_CASE("campo: l'Aviatik mette in moto, decolla da S. Fior e ci torna intero") { va_e_torna("aviatik_d1", "S. Fior", Meteo::sereno()); }
TEST_CASE("campo: l'UFAG mette in moto, decolla da Gajarine e ci torna intero") { va_e_torna("ufag_c1", "Gajarine", Meteo::sereno(), 410); }      // con dodici bombe, 49 kg per metro quadro
TEST_CASE("campo: lo SPAD mette in moto, decolla da Marcon e ci torna intero") { va_e_torna("spad7", "Marcon", Meteo::sereno(), 360); }
TEST_CASE("campo: lo SPAD XIII mette in moto, decolla da Quinto e ci torna intero") { va_e_torna("spad13", "Quinto di Treviso", Meteo::sereno(), 380); }
TEST_CASE("campo: il Phönix C.I mette in moto, decolla da Godega e ci torna intero") { va_e_torna("phonix_c1", "Godega", Meteo::sereno(), 420); }
TEST_CASE("campo: il Phönix mette in moto, decolla da S. Pietro in Campo e ci torna intero") { va_e_torna("phonix_d1", "S. Pietro in Campo", Meteo::sereno(), 360); }
TEST_CASE("campo: il Camel mette in moto, decolla da Grossa e ci torna intero") { va_e_torna("sopwith_camel", "Grossa", Meteo::sereno()); }
TEST_CASE("campo: il SIA 7B mette in moto, decolla da Istrana e ci torna intero") { va_e_torna("sia7b", "Istrana", Meteo::sereno(), 420); }
TEST_CASE("campo: l'SP.3 mette in moto, decolla da S. Pietro in Gu e ci torna intero") { va_e_torna("sp3", "S. Pietro in Gu", Meteo::sereno(), 420); }
TEST_CASE("campo: il Nieuport 27 mette in moto, decolla da S. Luca e ci torna intero") { va_e_torna("nieuport27", "S. Luca", Meteo::sereno(), 420); }
TEST_CASE("campo: il Bristol mette in moto, decolla da Villaverla e ci torna intero") { va_e_torna("bristol_f2b", "Villaverla", Meteo::sereno(), 420); }
TEST_CASE("campo: l'AEG mette in moto, decolla dalla Comina e ci torna intero") { va_e_torna("aeg_g4", "La Comina", Meteo::sereno(), 460); }
TEST_CASE("campo: il Gotha mette in moto, decolla dalla Comina e ci torna intero") { va_e_torna("gotha_g4", "La Comina", Meteo::sereno(), 520); }      // quasi quattro tonnellate con le bombe: a tre metri ci arriva tardi
TEST_CASE("campo: il Voisin mette in moto, decolla da Marcon e ci torna intero") { va_e_torna("voisin_sit", "Marcon", Meteo::sereno(), 420); }
TEST_CASE("campo: il Pomilio mette in moto, decolla da Marcon e ci torna intero") { va_e_torna("pomilio_pe", "Marcon", Meteo::sereno(), 420); }
TEST_CASE("campo: l'R.E.8 mette in moto, decolla da Istrana e ci torna intero") { va_e_torna("re8", "Istrana", Meteo::sereno(), 420); }
TEST_CASE("campo: l'Albatros D.V mette in moto, decolla da S. Fior e ci torna intero") { va_e_torna("albatros_d5", "S. Fior", Meteo::sereno(), 380); }
TEST_CASE("campo: il DFW mette in moto, decolla da Motta di Livenza e ci torna intero") { va_e_torna("dfw_c5", "Motta di Livenza", Meteo::sereno(), 420); }
TEST_CASE("campo: lo SVA 5 mette in moto, decolla da S. Pelagio e ci torna intero") { va_e_torna("sva5", "S. Pelagio", Meteo::sereno(), 420); }
TEST_CASE("campo: ogni aereo, da freddo, prende al primo lancio o ai successivi, e nessun motorista finisce nell'elica") {
    int quanti = 0;
    for (const auto& f : std::filesystem::directory_iterator(KOTS_DATI "/aerei")) {
        const std::string id = f.path().stem().string();
        CAPTURE(id);
        Scena z(9);
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        const int k = campo_di(z, "Istrana");
        z.metti(Velivolo::costruisci(leggi(id.c_str()), 3), {}, 0, 0);
        auto& v = z.corpi[0];
        posa_a_terra(v, z.basi[S(k)].partenza(), z.basi[S(k)].prua()), v.spegni_e_raffredda();
        Avieri av;
        av.schiera(z, 0, k, 77);
        while (z.t < 90 && av.fase != Avieri::Fase::gira) {
            av.passo(z, 1 / 60.0);
            z.avanza(1 / 60.0, [&](Scena&) { if (av.fase == Avieri::Fase::pronti && av.da > 0.5) av.contatto(); });
        }
        CHECK(av.fase == Avieri::Fase::gira);
        for (int i : av.chi) CHECK(z.uomini[S(i)].abile());
        ++quanti;
    }
    CHECK(quanti >= 17);
}
TEST_CASE("campo: con la tramontana di traverso l'Hanriot torna a Istrana") { va_e_torna("hanriot_hd1", "Istrana", Meteo::tramontana()); }

TEST_CASE("campo: ogni campo ha hangar, tende, manica a vento e una striscia libera") {
    Scena z(1);
    z.ambienta(Teatro::piave());
    CHECK(z.basi.size() >= 10);
    for (const auto& b : z.basi) {
        CAPTURE(b.campo->nome);
        int hangar = 0, tende = 0, maniche = 0;
        for (const auto& c : b.cose) {
            hangar += c.tipo == Arredo::hangar, tende += c.tipo == Arredo::tenda, maniche += c.tipo == Arredo::manica;
            CHECK((std::abs(b.v(c.pos)) > 95 || std::abs(b.u(c.pos)) > 330));   // niente dove si corre
        }
        CHECK(hangar >= 2);
        if (!b.campo->acqua) CHECK(tende >= 3);              // all'isola gli equipaggi stanno in baracca
        CHECK(maniche == 1);
    }
}

TEST_CASE("campo: i tacchi tengono il motore al massimo, senza tacchi si va via") {
    for (const char* chi : {"hanriot_hd1", "albatros_d3_oef153"})
        for (const bool tacchi : {true, false}) {
            CAPTURE(chi);
            CAPTURE(tacchi);
            Scena z(2);
            z.metti(Velivolo::costruisci(leggi(chi), 3), {}, 0, 0);
            auto& v = z.corpi[0];
            posa_a_terra(v, {0, 0, 0}, 0.4), v.motore.giri = v.motore.giri0 * 0.5, v.tacchi = tacchi;
            const V3 p0 = v.pos;
            z.avanza(5, [&](Scena&) { v.comandi = {}, v.comandi.manetta = 1, v.comandi.beccheggio = 1; });
            const double via = std::hypot(v.pos.x - p0.x, v.pos.y - p0.y);
            if (tacchi) CHECK(via < 0.35);
            else CHECK(via > 8);
        }
}

TEST_CASE("campo: l'elica lanciata a mano prende solo col contatto, e dopo qualche tentativo prende sempre") {
    for (const char* chi : {"hanriot_hd1", "albatros_d3_oef153"}) {
        CAPTURE(chi);
        int presi = 0, tentativi = 0;
        for (int seme = 1; seme <= 6; ++seme) {
            Scena z(static_cast<std::uint64_t>(seme));
            z.metti(Velivolo::costruisci(leggi(chi), 3), {}, 0, 0);
            auto& v = z.corpi[0];
            posa_a_terra(v, {0, 0, 0}, 0), v.spegni_e_raffredda(), v.tacchi = true;
            CHECK_FALSE(v.lancia_elica(z.amb));       // senza contatto fa un mezzo giro e si ferma
            z.avanza(2);
            CHECK(v.motore.giri < 2);
            v.comandi.contatto = true;
            for (int k = 0; k < 8 && v.motore.giri < 0.2 * v.motore.giri0; ++k) ++tentativi, v.lancia_elica(z.amb), z.avanza(2.5);
            presi += v.motore.giri > 0.2 * v.motore.giri0;
        }
        CHECK(presi == 6);
        CHECK((tentativi >= 6 && tentativi <= 24));
    }
}

TEST_CASE("campo: due scatole si toccano se nessun asse le separa") {
    Scatola a{{0, 0, 0}, {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}, {1, 1, 1}}, b = a;
    Contatto c;
    b.c = {1.9, 0, 0};
    REQUIRE(si_toccano(a, b, c));
    CHECK(c.fondo == doctest::Approx(0.1));
    CHECK(std::abs(c.n.x) == doctest::Approx(1));
    b.c = {2.1, 0, 0};
    CHECK_FALSE(si_toccano(a, b, c));
    const double k = std::sqrt(0.5);
    b.a = {{{k, k, 0}, {-k, k, 0}, {0, 0, 1}}}, b.c = {2.3, 0, 0};     // girata di 45 gradi sporge di più
    CHECK(si_toccano(a, b, c));
    b.c = {2.45, 0, 0};
    CHECK_FALSE(si_toccano(a, b, c));
}

TEST_CASE("campo: contro un hangar si rompono l'aereo e l'hangar") {
    Scena z(4);
    z.ambienta(Teatro::piave());
    Base& b = z.basi[S(campo_di(z, "S. Luca"))];
    int h = -1;
    for (std::size_t i = 0; i < b.cose.size(); ++i)
        if (b.cose[i].tipo == Arredo::hangar && h < 0) h = static_cast<int>(i);
    REQUIRE(h >= 0);
    const Cosa c = b.cose[S(h)];
    z.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {}, 0, 0);
    const int prima = z.corpi[0].pezzi_attivi();
    const V3 da = c.pos - c.fianco() * (c.semi.y + 24);                       // dal lato libero, contro la parete di tela: dall'altro c'è il secondo hangar
    posa_a_terra(z.corpi[0], da, std::atan2(c.fianco().y, c.fianco().x));
    z.corpi[0].vel = c.fianco() * 24;
    z.avanza(0.5, [&](Scena&) { z.corpi[0].comandi = {}, z.corpi[0].comandi.contatto = false; });
    REQUIRE_FALSE(z.cronaca.contiene("hangar"));                              // corre ancora sull'erba
    z.avanza(4, [&](Scena&) { z.corpi[0].comandi = {}, z.corpi[0].comandi.contatto = false; });
    CHECK(b.cose[S(h)].rotta > 0.02);
    CHECK(z.corpi[0].pezzi_attivi() < prima);
    CHECK(z.cronaca.contiene("hangar"));
}

TEST_CASE("campo: in volo due aerei che si urtano si fanno male tutti e due, sempre allo stesso modo") {
    V3 fine[2][2];
    for (int k = 0; k < 2; ++k) {
        Scena z(9);
        z.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {0, 0, 1000}, 0, 45);
        z.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 4), {60, 1.2, 1000.4}, PI, 45);
        const int a = z.corpi[0].pezzi_attivi(), b = z.corpi[1].pezzi_attivi();
        const V3 moto = z.corpi[0].vel * z.corpi[0].massa() + z.corpi[1].vel * z.corpi[1].massa();
        z.avanza(0.8);
        CHECK(z.corpi[0].pezzi_attivi() < a);
        CHECK(z.corpi[1].pezzi_attivi() < b);
        CHECK(z.cronaca.contiene("urt"));
        V3 dopo;
        for (const auto& c : z.corpi) dopo += c.vel * c.massa();
        CHECK(norma(V3{dopo.x - moto.x, dopo.y - moto.y, 0}) < 0.25 * 45 * 1500);   // la quantità di moto resta, a parte l'aria
        z.avanza(2);
        fine[k][0] = z.corpi[0].pos, fine[k][1] = z.corpi[1].pos;
    }
    CHECK(norma(fine[0][0] - fine[1][0]) == 0);
    CHECK(norma(fine[0][1] - fine[1][1]) == 0);
}

TEST_CASE("campo: nel fango la corsa s'allunga, ma si parte e si torna interi") {
    for (const auto& [chi, casa] : {std::pair{"hanriot_hd1", "S. Luca"}, std::pair{"albatros_d3_oef153", "Ghirano"}, std::pair{"aviatik_d1", "S. Fior"}, std::pair{"spad7", "Marcon"}, std::pair{"spad13", "Quinto di Treviso"}, std::pair{"phonix_d1", "S. Pietro in Campo"}, std::pair{"sopwith_camel", "Grossa"}}) {
        Meteo m = Meteo::sereno();
        const double asciutto = giro(chi, casa, m).corsa;
        m.fango = 1, m.t0 = 8;
        const Giro g = giro(chi, casa, m);
        const std::string aereo = chi;
        CAPTURE(aereo);
        CAPTURE(asciutto);
        CAPTURE(g.corsa);
        CHECK(g.corsa > asciutto * (aereo == "aviatik_d1" || aereo == "spad7" || aereo == "spad13" ? 1.0 : 1.03));      // si misura fino a tre metri di quota: metà della corsa è già in aria; i tre più potenti il fango lo sentono appena
        CHECK(g.corsa < 420);
        CHECK(g.fermo);
        CHECK(g.persi == 0);
    }
}

TEST_CASE("campo: chi ha aspettato sul prato e poi torna col motore grippato non resta appeso a mezz'aria") {
    Scena z(5);
    z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
    const Base& b = z.basi[S(campo_di(z, "S. Luca"))];
    z.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {}, 0, 0);
    auto& v = z.corpi[0];
    posa_a_terra(v, b.partenza(), b.prua());
    v.tacchi = true;
    for (int i = 0; i < 60 * 20; ++i) v.comandi.beccheggio = 1, v.comandi.manetta = 0.25, v.comandi.contatto = true, v.motore.giri = std::max(v.motore.giri, 30.0), z.avanza(1 / 60.0);        // venti secondi al minimo, coi tacchi
    REQUIRE(v.a_terra);
    REQUIRE(!v.fermo);
    v.pos.z += 40, v.vel = V3{std::cos(b.prua()), std::sin(b.prua()), 0} * 34 + V3{0, 0, -3};
    v.motore.giri = 0, v.motore.grippato = true, v.tacchi = false, v.comandi = {}, v.a_terra = false;
    bool appeso = false;
    for (int i = 0; i < 60 * 20 && !v.a_terra && !appeso; ++i) z.avanza(1 / 60.0), appeso = v.fermo && !v.a_terra;
    CHECK(!appeso);
    CHECK(v.a_terra);
}
