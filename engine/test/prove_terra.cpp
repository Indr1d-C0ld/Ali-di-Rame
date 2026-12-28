#include <doctest.h>

#include <algorithm>
#include <set>

#include "../app/volo.hpp"
#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
const char* const MEZZI[]{"fiat_18bl", "autocannone_75_27_ck", "cannone_8cm_m5_8", "fiat_15ter_sanita"};
Mezzo leggi(const std::string& n, std::uint64_t seme = 3, bool munizioni = false) { return Mezzo::costruisci(SchedaMezzo::carica(KOTS_DATI "/mezzi/" + n + ".toml"), seme, munizioni); }
int persi(const Mezzo& m) {
    int n = 0;
    for (const auto& p : m.pezzi) n += p.resto >= 0;
    return n;
}
void raffica(Scena& z, int colpi, V3 centro, std::uint64_t seme) {
    Casuale c(seme);
    for (int i = 0; i < colpi; ++i) {
        const V3 a = centro + V3{c.uniforme(-3.2, 2.2), c.uniforme(-0.9, 0.9), c.uniforme(-0.9, 1.1)}, da = a + V3{-60, 25, 45};
        Traccia t;
        t.c.p = da, t.c.v = unita(a - da) * 640, t.vita = 1;
        z.colpi.push_back(t), z.avanza(0.05);
    }
}
double impronta(const Scena& z) {
    double s = 0;
    for (const auto& m : z.mezzi) {
        s += m.pos.x * 3 + m.pos.z * 7 + m.benzina + m.art.az * 11 + m.art.sparati;
        for (const auto& p : m.pezzi) s += p.sano + p.bruciato * 2 + p.pelle;
    }
    for (const auto& u : z.uomini) s += u.pos.x + u.pos.y * 2 + u.corpo.sangue + u.posa.s[TESTA].z * 5;
    return s;
}
}  // namespace

TEST_CASE("mezzi: ognuno coi suoi componenti, le sue masse e i suoi posti") {
    std::set<std::size_t> quanti;
    std::set<int> pesi;
    for (const char* n : MEZZI) {
        const Mezzo m = leggi(n);
        CAPTURE(n);
        CHECK(m.pezzi.size() > 25);
        CHECK(m.massa() > 500);
        double somma = 0;
        for (const auto& p : m.pezzi) {
            if (p.moto != Moto::terra) somma += p.massa;   // sacchi e casse stanno per terra, non sul pezzo
            CHECK(p.massa > 0);
        }
        CHECK(m.massa() >= somma);   // più benzina, acqua, munizioni
        quanti.insert(m.pezzi.size()), pesi.insert(static_cast<int>(m.massa()));
        CHECK_NOTHROW(ModelloMezzo::costruisci(m));   // ogni componente che si disegna esiste davvero
    }
    CHECK(quanti.size() == std::size(MEZZI));
    CHECK(pesi.size() == std::size(MEZZI));
}

TEST_CASE("il 18 BL va a 25 km/h, si ferma, e con una ruota in meno piega da quel lato e la truppa scende") {
    Scena z(4);
    z.equipaggia(z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0));
    auto& m = z.mezzi[0];
    m.velocita_voluta = 25 / 3.6, m.meta = {4000, 0, 0}, m.ha_meta = true;
    z.avanza(45);
    CHECK(norma(m.vel) * 3.6 == doctest::Approx(25).epsilon(0.08));
    const double rollio = assetto_di(m.q).rollio, x = m.pos.x;
    m.stacca(m.trova(Organo::ruota, 1, 0), {}, z.amb);
    z.avanza(8);
    CHECK(norma(m.vel) < 0.1);
    CHECK(m.pos.x - x < 40);
    CHECK(std::abs(assetto_di(m.q).rollio - rollio) > 1.5 * GRADI);
    int truppa = 0;
    for (const auto& p : m.posti) truppa += p.ruolo == Ruolo::truppa && p.uomo >= 0;
    CHECK(truppa == 0);
}

TEST_CASE("la celerita di tiro dipende da chi e rimasto al pezzo; senza mirino si spara peggio") {
    for (const char* n : {"autocannone_75_27_ck", "cannone_8cm_m5_8"}) {
        CAPTURE(n);
        int colpi[2]{};
        for (int caso : {0, 1}) {
            Scena z(4);
            z.equipaggia(z.metti_mezzo(leggi(n), {0, 0, 0}, 0));
            z.avanza(1);
            for (int i = 0; i < 4 * caso; ++i) z.uomini[z.uomini.size() - 1 - static_cast<std::size_t>(i)].cadi({});
            auto& m = z.mezzi[0];
            CHECK(m.trova(Organo::mirino) >= 0);
            m.punta(unita(V3{-0.6, 0.6, 0.9}));
            for (int i = 0; i < 40 * 480; ++i) {
                z.passo();
                V3 b, d;
                m.spara(z.amb, z.botti, b, d);
            }
            colpi[caso] = m.art.sparati;
        }
        CHECK(colpi[0] >= 5);
        CHECK(colpi[1] < colpi[0] * 0.75);
    }
}

TEST_CASE("il pezzo insegue un bersaglio che si sposta e intanto spara; uno troppo svelto no") {
    for (const char* n : {"autocannone_75_27_ck", "cannone_8cm_m5_8"})
        for (double corre : {0.10, 0.60}) {   // rad/s di brandeggio
            CAPTURE(n);
            CAPTURE(corre);
            Scena z(4);
            z.equipaggia(z.metti_mezzo(leggi(n), {0, 0, 0}, 0));
            auto& m = z.mezzi[0];
            int in_mira = 0, passi = 0;
            z.avanza(25, [&](Scena& s) {
                m.punta({std::cos(corre * s.t), std::sin(corre * s.t), 0.9});
                if (s.t > 12) ++passi, in_mira += std::abs(std::remainder(m.art.az_v - m.art.az, 2 * PI)) < 0.012;
                V3 b, d;
                m.spara(s.amb, s.botti, b, d);
            });
            if (corre < 0.3) {
                CHECK(in_mira > 0.95 * passi);
                CHECK(m.art.sparati >= 3);
            } else CHECK(in_mira < 0.05 * passi);   // più svelto del brandeggio: la canna lo incrocia, non lo segue
        }
}

TEST_CASE("una raffica sul camion carico ferisce uomini diversi e tocca parti diverse; un colpo non conta due volte lo stesso uomo") {
    Scena z(9);
    z.equipaggia(z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0));
    raffica(z, 50, {0, 0, 1.4}, 5);
    int colpiti = 0;
    std::size_t fori = 0;
    for (const auto& u : z.uomini) colpiti += !u.macchie.empty();
    for (const auto& p : z.mezzi[0].pezzi) fori += p.fori.size();
    CHECK(colpiti >= 2);
    CHECK(fori > 20);

    Uomo u(Divisa::fante_it, 7);
    Scena s(2);
    s.metti_uomo(u, {0, 0, 0}, 0), s.avanza(0.2);
    const V3 p = s.uomini[0].posa.s[PETTO] + V3{0, 0, -0.10};
    Traccia t;
    t.c.p = p + V3{0, -20.6, 0}, t.c.v = {0, 600, 0}, t.vita = 1;
    s.colpi.push_back(t), s.avanza(0.3);
    int torace = 0;
    for (const auto& l : s.uomini[0].corpo.lesioni) torace += l.membro == Membro::torace;      // le macchie possono essere due: entra ed esce
    CHECK(torace == 1);
}

TEST_CASE("granata: piu e vicina, piu stacca") {
    int via[3]{}, i = 0;
    for (double d : {9.0, 3.0, 0.5}) {
        Scena z(9);
        z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0);
        z.avanza(0.3), z.granata({-1, 0.9 + d, 0.2}, 5.0), z.avanza(4);
        via[i++] = persi(z.mezzi[0]);
        for (const auto& r : z.mezzi[0].resti) CHECK(std::isfinite(norma(r.pos)));
    }
    CHECK(via[0] < via[1]);
    CHECK(via[1] < via[2]);
}

TEST_CASE("il fuoco passa dal serbatoio al resto, brucia il telone, e gli uomini saltano giu") {
    Scena z(6);
    z.equipaggia(z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0));
    auto& m = z.mezzi[0];
    z.avanza(0.5), m.incendia(m.trova(Organo::serbatoio), 0.6), z.avanza(40);
    int bruciati = 0, a_bordo = 0;
    for (const auto& p : m.pezzi) bruciati += p.bruciato > 0.02;
    for (const auto& p : m.posti) a_bordo += p.uomo >= 0;
    CHECK(bruciati >= 4);
    CHECK(a_bordo == 0);
}

TEST_CASE("dal camion si salta uno dopo l'altro, non tutti insieme") {
    Scena z(6);
    z.equipaggia(z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0));
    z.avanza(6);   // seduti a lungo: il conto deve partire dall'allarme
    for (auto& u : z.uomini) u.allarme = 8;
    int insieme = 0, prima = 16;
    for (int k = 0; k < 8 * 60; ++k) {
        z.avanza(1 / 60.0);
        int a_bordo = 0;
        for (const auto& p : z.mezzi[0].posti) a_bordo += p.uomo >= 0;
        insieme = std::max(insieme, prima - a_bordo), prima = a_bordo;
    }
    CHECK(prima == 2);   // restano i due in cabina
    CHECK(insieme <= 2);
}

TEST_CASE("la colonna si butta a terra solo per gli aerei nemici") {
    for (int nemico : {0, 1}) {
        Scena z(3);
        z.schiera(Divisa::fante_au, 10, {0, 0, 0}, {400, 0, 0}, 5);
        z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + (nemico ? "hanriot_hd1" : "albatros_d3_oef153") + ".toml"), 3), {-240, 0, 60}, 0, 45);
        Automatico pil;
        pil.quota = 60;
        z.avanza(4, [&](Scena& s) { s.corpi[0].comandi = pil.comanda(s.corpi[0]); });
        int giu = 0;
        for (const auto& u : z.uomini) giu += u.fare == Fare::a_terra || u.fare == Fare::spara || u.riparato;
        CAPTURE(nemico);
        if (nemico) CHECK(giu >= 7);
        else CHECK(giu == 0);
    }
}

TEST_CASE("chi e ferito alle gambe non marcia, e un compagno lo soccorre") {
    Scena z(3);
    z.schiera(Divisa::fante_it, 6, {0, 0, 0}, {400, 0, 0}, 5);
    z.avanza(1);
    auto& u = z.uomini[2];
    Traccia t;
    const V3 g = (u.posa.s[ANCA] + u.posa.s[GINOCCHIO]) * 0.5;
    t.c.p = g + V3{0, 9, 0}, t.c.v = {0, -640, 0}, t.vita = 1;
    z.colpi.push_back(t), z.avanza(0.1);
    CHECK(!z.uomini[2].macchie.empty());
    CHECK(z.uomini[2].corpo.emorragia > 0);
    const double x = z.uomini[2].pos.x;
    bool aiuto = false;
    for (int i = 0; i < 40 && !aiuto; ++i) {
        z.avanza(0.5);
        for (const auto& o : z.uomini) aiuto |= o.soccorso == 2;
    }
    CHECK(aiuto);
    CHECK(z.uomini[2].pos.x - x < 6);
}

TEST_CASE("una batteria di pezzi veri spara coi suoi serventi") {
    Scena z(8);
    const int k = z.metti_mezzo(leggi("cannone_8cm_m5_8"), {0, 0, 0}, 0);
    z.equipaggia(k);
    z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), 3), {-1600, 300, 900}, 0, 45);
    Batteria b(z.mezzi[0].art.dati, {0, 0, 0}, 1, 5);
    b.mezzi = {k}, b.bersaglio = 0;
    z.batterie.push_back(std::move(b));
    Automatico pil;
    pil.quota = 900;
    z.avanza(35, [&](Scena& s) { s.corpi[0].comandi = pil.comanda(s.corpi[0]); });
    CHECK(z.batterie[0].sparati >= 2);
    CHECK(z.batterie[0].sparati == z.mezzi[0].art.sparati);
    CHECK(!z.batterie[0].scoppi.empty());
}

TEST_CASE("stesso seme, stessa scena a terra") {
    double a[2]{};
    for (double& r : a) {
        Scena z(12);
        z.equipaggia(z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0));
        z.schiera(Divisa::fante_it, 8, {12, 0, 0}, {300, 0, 0}, 5);
        raffica(z, 20, {0, 0, 1.4}, 3), z.granata({6, 3, 0.2}, 5), z.avanza(5);
        r = impronta(z);
    }
    CHECK(a[0] == a[1]);
}

TEST_CASE("figure: ogni divisa, a ogni distanza, ha una forma finita e si vede; meno dettaglio, meno triangoli") {
    for (Divisa d : {Divisa::fante_it, Divisa::artigliere_it, Divisa::autiere_it, Divisa::pilota_it, Divisa::fante_au, Divisa::artigliere_au, Divisa::pilota_au}) {
        std::size_t prima = 1u << 30;
        for (int dett : {0, 1, 2}) {
            const Uomo u(d, 5);
            Figura f(u.centro());
            metti_uomo(f, u, dett);
            CHECK(f.t.size() < prima);
            prima = f.t.size();
            CHECK(f.can.size() == f.pos.size());
            for (const auto& v : f.pos) REQUIRE((std::isfinite(norma(v.p)) && std::isfinite(norma(v.n)) && norma(v.p) < 3));
            for (const auto& t : f.t)
                for (int i : t.v) REQUIRE((i >= 0 && static_cast<std::size_t>(i) < f.pos.size()));
        }
    }
}

TEST_CASE("la scena a terra si disegna uguale due volte, e un pezzo staccato cambia il disegno") {
    Scena z(5);
    z.equipaggia(z.metti_mezzo(leggi("fiat_18bl"), {0, 0, 0}, 0)), z.avanza(0.3);
    Tela t[3];
    const Tavolozza pal = Tavolozza::piave();
    for (int i = 0; i < 3; ++i) {
        if (i == 2) z.mezzi[0].stacca(z.mezzi[0].trova(Organo::ruota, -1, 0), {}, z.amb), z.avanza(0.3);
        Pittore p(t[i], pal);
        Parco q;
        p.comincia(Occhio::guarda({5, -7, 2.4}, {0, 0, 1}), {0.35, -0.70, 0.62});
        prepara_terra(p, z), paesaggio(p, 0), disegna_terra(p, z, q), p.contorni();
    }
    int diversi[2]{};
    for (int y = 0; y < ALTEZZA_TELA; ++y)
        for (int x = 0; x < LARGHEZZA_TELA; ++x) diversi[0] += *(t[0].riga(y) + x) != *(t[1].riga(y) + x), diversi[1] += *(t[0].riga(y) + x) != *(t[2].riga(y) + x);
    CHECK(diversi[0] == 0);
    CHECK(diversi[1] > 500);
}

namespace {
void vista_con_danni(int vista) {
    for (int aereo : {0, 1})
        for (int d = aereo; d < 9; d += 2) {   // metà dei tasti per aereo: insieme si provano tutti
            Volo v(aereo);
            v.campo(), v.guarda(vista);
            Tasti t;
            v.avanza(1 / 60.0, t);
            v.danno(static_cast<Danno>(d));
            for (int k = 0; k < 40; ++k) v.avanza(1 / 60.0, t);
            for (const auto& m : v.scena().mezzi) REQUIRE(std::isfinite(norma(m.pos)));
            for (const auto& u : v.scena().uomini) REQUIRE(std::isfinite(norma(u.posa.s[TESTA])));
            CHECK(v.a_terra());
        }
}
}  // namespace
TEST_CASE("banco di volo, vista del pezzo: ogni danno, senza guasti") { vista_con_danni(4); }
TEST_CASE("banco di volo, vista della nostra colonna: ogni danno, senza guasti") { vista_con_danni(5); }
TEST_CASE("banco di volo, vista della colonna nemica: ogni danno, senza guasti") { vista_con_danni(6); }
