// I piloti degli altri: le figure, la scelta, la pattuglia, i segni, che cosa si fa di chi è vinto e come finiscono gli atterraggi di fortuna

#include <algorithm>
#include <cmath>
#include <doctest.h>
#include <future>

#include "grafica/cabina.hpp"
#include "grafica/figura.hpp"
#include "grafica/pittore.hpp"
#include "nucleo/avversario.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/sortita.hpp"

using namespace kots;

namespace {
Scheda leggi(const std::string& n) { return Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"); }

struct Duello_ { bool a = false, b = false; };
Duello_ duello(const char* aereo, double prima, double seconda, int seme) {
    Scena s(static_cast<std::uint64_t>(seme * 97 + 5));
    const double g = seme * 2.399;
    s.metti(Velivolo::costruisci(leggi(aereo), static_cast<std::uint64_t>(3 + seme)), {0, 0, 1800}, g, 46);
    s.metti(Velivolo::costruisci(leggi(aereo), static_cast<std::uint64_t>(50 + seme)), {900 * std::cos(g), 900 * std::sin(g), 1800}, g + PI, 46);
    Avversario x[2];
    x[0].bravura = prima, x[1].bravura = seconda;
    auto fuori = [&](std::size_t i) { return !s.corpi[i].comandabile() || s.corpi[i].a_terra || (x[i].fa >= Avversario::Fa::rientra && x[i].fa <= Avversario::Fa::inerte); };
    while (s.t < 200 && !fuori(0) && !fuori(1)) {
        for (std::size_t i = 0; i < 2; ++i) s.corpi[i].comandi = x[i].comanda(s.corpi[i], s.corpi[1 - i], s);
        s.passo();
    }
    return {fuori(0), fuori(1)};
}

// Uno dietro all'altro, e l'altro ha il motore fermo: quanti giri di mitragliatrice partono ancora, dopo che ha avuto il tempo di accorgersene?
int spara_ancora(double accanito, double rancore, int seme, Sentenza* s_) {
    Scena s(static_cast<std::uint64_t>(seme + 700));
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), static_cast<std::uint64_t>(seme)), {0, 0, 1500}, 0, 45);
    s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), static_cast<std::uint64_t>(seme + 9)), {150, 0, 1490}, 0, 42);
    s.corpi[1].motore.grippato = true, s.corpi[1].motore.giri = 0;
    Avversario x;
    x.bravura = 0.7, x.accanimento = accanito, x.rancore = rancore;
    Automatico p;
    int fuoco = 0;
    while (s.t < 12 && s.corpi[1].comandabile()) {
        s.corpi[0].comandi = x.comanda(s.corpi[0], s.corpi[1], s);
        s.corpi[1].comandi = p.plana(s.corpi[1], s, nullptr);
        fuoco += s.t > 2.5 && s.corpi[0].comandi.fuoco;
        s.passo();
    }
    int m = 0;
    for (int i = 1; i < 4; ++i) if (x.sentenze[static_cast<std::size_t>(i)]) m = i;
    if (s_) *s_ = static_cast<Sentenza>(m);
    return fuoco;
}
}  // namespace

TEST_CASE("piloti: le figure riescono a chi le sa, e l'aereo resta intero") {
    for (const char* a : {"hanriot_hd1", "sopwith_camel", "albatros_d3_oef153"})
        for (int f = 1; f < FIGURE; ++f) {
            CAPTURE(a);
            CAPTURE(f);
            Scena s(4);
            s.metti(Velivolo::costruisci(leggi(a), 5), {0, 0, 2500}, 0, 48);
            auto& v = s.corpi[0];
            Manovra m;
            m.comincia(static_cast<Acrobazia>(f), v, 1, 1.0, 0.5);
            const int pezzi = v.pezzi_attivi();
            while (m.in_corso() && s.t < 40) v.comandi = m.passo(v, 2000, PASSO), s.passo();
            CHECK(m.fine == Manovra::Fine::riuscita);
            CHECK(v.pezzi_attivi() == pezzi);
        }
}

TEST_CASE("piloti: chi non le sa fare, o e troppo basso, non ci prova") {
    Scena s(4);
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 5), {0, 0, 2500}, 0, 64);
    s.passo();
    Avversario novellino, asso;
    novellino.bravura = 0.2, asso.bravura = 0.95;
    using M = Avversario::Mossa;
    CHECK(novellino.puo(M::virata, s.corpi[0], 2500));
    CHECK_FALSE(novellino.puo(M::looping, s.corpi[0], 2500));
    CHECK(asso.puo(M::looping, s.corpi[0], 2500));
    CHECK_FALSE(asso.puo(M::vite, s.corpi[0], 120));
}

TEST_CASE("piloti: l'esperto batte il novellino, sullo stesso aereo") {
    std::vector<std::future<Duello_>> f;
    for (int i = 1; i <= 32; ++i) f.push_back(std::async(std::launch::async, duello, "sopwith_camel", i % 2 ? 0.88 : 0.25, i % 2 ? 0.25 : 0.88, i));
    int bravo = 0, scarso = 0, i = 0;
    for (auto& q : f) {
        const auto d = q.get();
        const bool primo = ++i % 2;
        if (d.a == d.b) continue;
        ++((d.b == primo) ? bravo : scarso);
    }
    CAPTURE(bravo);
    CAPTURE(scarso);
    CHECK(bravo > scarso);
}

TEST_CASE("piloti: chi e vinto non e trattato da tutti allo stesso modo") {
    int mite = 0, feroce = 0, finiti = 0, vendicati = 0;
    for (int i = 1; i <= 12; ++i) {
        Sentenza s = Sentenza::nessuna;
        mite += spara_ancora(0.02, 0, i, &s);
        CHECK(s != Sentenza::finisce);
        feroce += spara_ancora(0.95, 0, i, &s), finiti += s == Sentenza::finisce;
        spara_ancora(0.35, 1.0, i, &s), vendicati += s == Sentenza::finisce;       // uno qualunque, che ha appena visto cadere un compagno
    }
    CHECK(mite == 0);
    CHECK(feroce > 100);
    CHECK(finiti >= 9);
    CHECK(vendicati >= 5);
}

TEST_CASE("piloti: chi non arriva a casa scende finche puo scegliere dove, chi sta bene no") {
    auto prova = [](double lontano, double sangue, double esce, double cuore) {
        Scena s(3);
        s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 5), {0, 0, 900}, 0, 45);
        auto& v = s.corpi[0];
        v.pilota.sangue = sangue, v.pilota.emorragia = esce;
        Ripiego r;
        r.casa_m = lontano;
        return r.pensa(v, s, esce > 0 ? 1.0 : 0.1, cuore, 0.5);
    };
    CHECK_FALSE(prova(-2000, 5.0, 0, 0.5));
    CHECK(prova(-2000, 4.0, 0.006, 0.5));            // sui suoi campi
    CHECK(prova(15000, 3.9, 0.012, 0.3));            // di là, senza speranza: prigioniero, ma vivo
    CHECK_FALSE(prova(1500, 4.6, 0.004, 0.8));       // la linea è lì: ci prova
}

TEST_CASE("piloti: un atterraggio di fortuna puo finire bene e puo finire male, anche per gli altri") {
    auto uno = [](int k) {
        Scena z(static_cast<std::uint64_t>(k * 13 + 1));
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        const auto& b = z.basi[static_cast<std::size_t>(k) % z.basi.size()];
        const double g = k * 2.399, d = 2500 + 900 * (k % 7), x = b.campo->x + d * std::cos(g), y = b.campo->y + d * std::sin(g);
        z.metti(Velivolo::costruisci(leggi("hanriot_hd1"), static_cast<std::uint64_t>(1 + k)), {x, y, z.terra({x, y, 0}) + 330}, g + 1, 40);
        z.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 900), {x + 4e4, y, 3000}, 0, 40);
        auto& v = z.corpi[0];
        v.motore.grippato = true, v.motore.giri = 0, v.pilota.sangue = 3.9, v.pilota.emorragia = 0.004, v.pilota.braccio[1] = 0.45;
        Avversario p;
        p.bravura = 0.2;
        const int pezzi = v.pezzi_attivi();
        while (z.t < 200 && !(v.a_terra && v.velocita < 0.4) && !v.rottame) z.avanza(1 / 60.0, [&](Scena& s) { s.corpi[0].comandi = p.comanda(s.corpi[0], s.corpi[1], s), s.corpi[1].comandi = {}; });
        return !z.pilota_di(v.numero).vivo ? 2 : pezzi - v.pezzi_attivi() > 2 ? 1 : 0;
    };
    std::vector<std::future<int>> f;
    for (int k = 1; k <= 24; ++k) f.push_back(std::async(std::launch::async, uno, k));
    int c[3]{};
    for (auto& q : f) ++c[q.get()];
    CAPTURE(c[0]);
    CAPTURE(c[1]);
    CAPTURE(c[2]);
    CHECK(c[0] >= 4);
    CHECK(c[1] >= 1);
    CHECK(c[2] >= 1);
}

TEST_CASE("piloti: il segno si vede, e la mano sinistra torna sul gas") {
    auto v = Velivolo::costruisci(leggi("hanriot_hd1"), 5);
    v.tempo = 10;
    const auto mano = [&] { return aviatore(v, {1, 0, 0}, 0, 0).posa; };
    const auto ferma = mano();
    v.cenno = {Gesto::saluto, 8.7, 3.0, {1, 0, 0}};
    CHECK(v.cenno.in_corso(v.tempo));
    const auto alta = mano();
    double diverso = 0;
    static_assert(std::is_trivially_copyable_v<std::decay_t<decltype(ferma)>>);
    const auto *a = reinterpret_cast<const unsigned char*>(&ferma), *b = reinterpret_cast<const unsigned char*>(&alta);
    for (std::size_t i = 0; i < sizeof ferma; ++i) diverso += a[i] != b[i];
    CHECK(diverso > 0);
    v.tempo = 20;
    CHECK_FALSE(v.cenno.in_corso(v.tempo));
    for (int g = 1; g <= static_cast<int>(Gesto::resa); ++g) CHECK(std::string(nome_di(static_cast<Gesto>(g))).size() > 4);
}

TEST_CASE("pattuglia: chi comanda da l'attacco, e qualcuno resta a coprire") {
    Sortita::Tattica t;
    int segni = 0;
    for (int seme : {4, 7, 10}) {
        Ordine o = Ordine::scrivi(Compito::caccia, 0, 0, 2, false, static_cast<std::uint64_t>(seme), giorno_di(1918, 6, 18), 9, CARICO_DEL_COMANDO);
        o.pattuglia.posto = Pattuglia::Posto::gregario, o.pattuglia.altri = 4;
        Fronte fr(1918);
        fr.porta(giorno_di(1918, 6, 18), o.solare());
        Sortita s(o);
        s.fronte = &fr;
        auto z = s.apri();
        while (z->t < 420 && !s.finita(*z)) {
            z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
            s.passo(*z, 1 / 60.0), s.fatti.clear();
            for (const auto& c : z->corpi) segni += !c.lontano && c.cenno.in_corso(c.tempo);
        }
        const auto& q = s.tattica();
        t.attacchi += q.attacchi, t.coperture += q.coperture, t.soccorsi += q.soccorsi;
    }
    CHECK(t.attacchi >= 1);
    CHECK(t.attacchi + t.coperture + t.soccorsi >= 2);
    CHECK(segni > 0);
}

// Fra la mano che lascia il gas e quella che ci torna, in ogni istante: il polso non passa quello che un polso fa, il gomito non si chiude né si rovescia, le braccia non si allungano
TEST_CASE("piloti: le braccia si piegano come braccia, in ogni segno e per tutto il movimento") {
    const Tavolozza pal = Tavolozza::piave();
    for (const char* a : {"hanriot_hd1", "albatros_d3_oef153", "spad13", "sopwith_camel"})
        for (int g = 2; g <= static_cast<int>(Gesto::resa); ++g) {
            const Scheda s = leggi(a);
            Velivolo v = Velivolo::costruisci(s, 5);
            v.pos = {0, 0, 900}, v.comandi.manetta = 0.8;
            Cabina c(s);
            Tela t;
            Pittore p(t, pal);
            Occhio o;
            o.pos = v.in_mondo({s.fusoliera.x_abitacolo, 0, 0.8}), o.f = 520, o.cy = 208;
            p.comincia(o, unita(V3{0.45, 0.55, 0.62}));
            Mani m;
            double polso = 0, indietro = 0, avanti = 0, chiuso = 9, fuori = 9, sporge = -9;
            for (V3 dove : {V3{1, 0.4, 0.3}, V3{0.2, 1, 0.1}, V3{0.6, -1, 0.8}, V3{-1, 0.2, -0.4}}) {
                v.tempo += 3, v.cenno = {static_cast<Gesto>(g), v.tempo + 1, 3, unita(dove)};
                for (int i = 0; i < 100; ++i) {
                    v.tempo += 0.05, c.tavola(p, v, m, 0, 0);
                    if (!v.cenno.in_corso(v.tempo)) continue;
                    const auto& q = c.corpo().angoli(0);
                    polso = std::max(polso, q.polso), indietro = std::max(indietro, q.palmo), avanti = std::min(avanti, q.palmo), chiuso = std::min(chiuso, q.gomito);
                    const auto u = aviatore(v, {1, 0, 0}, 0, 0).posa.s;
                    const V3 S_ = u[SPALLA], G = u[GOMITO], P = u[POLSO];
                    for (V3 q_ : {G, P, (G + P) * 0.5}) if (q_.z < S_.z - 0.06) sporge = std::max(sporge, std::abs(q_.y) - s.fusoliera.semilarghezza);     // sotto il bordo si sta dentro
                    fuori = std::min(fuori, std::acos(std::clamp(punto(unita(S_ - G), unita(P - G)), -1.0, 1.0)));
                }
            }
            CAPTURE(a);
            CAPTURE(nome_di(static_cast<Gesto>(g)));
            CAPTURE(indietro);
            CAPTURE(avanti);
            CHECK(polso < 1.25);               // 70°
            CHECK(chiuso > 0.55);              // fra braccio e avambraccio almeno 32°
            CHECK(fuori > 0.55);
            CHECK(sporge < -0.05);
        }
}

TEST_CASE("piloti: chi ha esperienza arriva dal sole, chi non ne ha va dritto") {
    int appostati = 0, visti_dritti = 0, visti_dal_sole = 0;
    for (int i = 0; i < 8; ++i)
        for (const bool esperto : {false, true}) {
            Scena s(static_cast<std::uint64_t>(40 + i));
            s.ambienta(Teatro::piave());
            const int g = giorno_di(1918, 6, 21);
            s.orologio = {g, 8.5, true}, s.tempo_che_fa(Clima::piave().alle(g, 8.5));
            const double a = i * PI / 4;
            s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 5), {2400 * std::cos(a), 2400 * std::sin(a), 3500}, a + PI, 46);
            s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 9), {0, 0, 2800}, 0.4, 42);
            Avversario x;
            x.bravura = 0.8, x.maniera.sole = esperto ? 0.8 : 0.0;
            Automatico p;
            p.prua = 0.4, p.quota = 2800, p.velocita = 42;
            double abbaglia = 0;
            while (s.t < 110 && s.corpi[0].comandabile() && norma(s.corpi[0].pos - s.corpi[1].pos) > 320) {
                s.corpi[0].comandi = x.comanda(s.corpi[0], s.corpi[1], s), s.corpi[1].comandi = p.comanda(s.corpi[1]);
                if (norma(s.corpi[0].pos - s.corpi[1].pos) < 1500) abbaglia = std::max(abbaglia, s.meteo.abbaglio(unita(s.corpi[0].pos - s.corpi[1].pos)));
                s.passo();
            }
            if (esperto) appostati += x.agguati[1] > 0, visti_dal_sole += abbaglia > 0.5;
            else {
                CHECK(x.agguati[1] == 0);
                visti_dritti += abbaglia > 0.5;
            }
        }
    CAPTURE(appostati);
    CAPTURE(visti_dritti);
    CAPTURE(visti_dal_sole);
    CHECK(appostati >= 4);
    CHECK(visti_dal_sole >= visti_dritti + 3);
}

TEST_CASE("piloti: una nube a portata e un rifugio, per la caccia e per il ricognitore") {
    Scena s(4);
    s.ambienta(Teatro::piave());
    const int g = giorno_di(1918, 6, 21);
    s.orologio = {g, 14, true}, s.tempo_che_fa(Clima::piave().alle(g, 14));
    std::vector<Cumulo> q;
    s.meteo.presso({0, 0, 0}, 8000, q);
    int trovati = 0, dentro = 0;
    for (const auto& c : q) {
        if (c.r < 350 || c.sfatta > 0.2) continue;
        V3 dove;
        if (!s.meteo.rifugio(c.pos + V3{-900, 0, 0.4 * c.h}, {40, 0, 0}, 1500, dove)) continue;
        ++trovati, dentro += s.meteo.dentro_nube(dove);
    }
    CAPTURE(trovati);
    CAPTURE(dentro);
    CHECK(trovati > 5);
    CHECK(dentro >= 0.8 * trovati);
    // il ricognitore attaccato
    REQUIRE(!q.empty());
    const Cumulo c = *std::max_element(q.begin(), q.end(), [](const Cumulo& a, const Cumulo& b) { return a.h * (a.sfatta < 0.2) < b.h * (b.sfatta < 0.2); });
    s.metti(Velivolo::costruisci(leggi("sva5"), 5), c.pos + V3{-c.r - 700, 0, 0.35 * c.h}, 0, 48);
    s.metti(Velivolo::costruisci(leggi("albatros_d3_oef153"), 9), s.corpi[0].pos + V3{-250, 0, 20}, 0, 48);
    Ricognitore r;
    r.tappe = {s.corpi[0].pos + V3{0, 20000, 0}};
    Automatico p;
    p.prua = 0, p.quota = s.corpi[0].pos.z, p.velocita = 48;
    bool sparito = false;
    while (s.t < 60 && !sparito) {
        p.prua = std::atan2(s.corpi[0].pos.y - s.corpi[1].pos.y, s.corpi[0].pos.x - s.corpi[1].pos.x);
        s.corpi[0].comandi = r.comanda(s.corpi[0], s, 1), s.corpi[1].comandi = p.comanda(s.corpi[1]);
        s.passo();
        sparito = s.meteo.dentro_nube(s.corpi[0].pos) && s.meteo.velo(s.corpi[1].pos, s.corpi[0].pos) > 0.8;
    }
    CHECK(r.nelle_nubi > 0);
    CHECK(sparito);
}
