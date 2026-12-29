// Il suono: le formule contro i numeri pubblicati, la regia contro la fisica, la sintesi contro lo spettro. Nessuno qui ascolta: si misura

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <doctest.h>
#include <set>

#include "../app/volo.hpp"
#include "suono/aria.hpp"
#include "suono/ascolto.hpp"
#include "suono/sintesi.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
constexpr double DT = 1 / 60.0;
Velivolo aereo(const char* n) { return Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + n + ".toml"), 3); }
Orecchio in_cabina(const Velivolo& v) {
    Orecchio o;
    for (const auto& p : v.parti)
        if (p.membro == Membro::testa) o.pos = v.in_mondo(p.cg);
    o.vel = v.vel, o.q = v.q, o.a_bordo = v.numero;
    return o;
}
Orecchio fermo_a(V3 p) {
    Orecchio o;
    o.pos = p;
    return o;
}
// Mono, in pascal nudi, senza il primo mezzo secondo
std::vector<double> suona(const QuadroSonoro& come, double durata) {
    Sintesi s;
    s.nudo(true);
    QuadroSonoro q = come;
    std::vector<float> x(1600);
    std::vector<double> y;
    for (int k = 0; k < static_cast<int>((durata + 0.5) * 60); ++k) {
        q.t = k * DT, s.ricevi(q), s.suona(x.data(), 800);
        if (k >= 30)
            for (std::size_t i = 0; i < 800; ++i) y.push_back(0.5 * static_cast<double>(x[2 * i] + x[2 * i + 1]));
    }
    return y;
}
double riga(const std::vector<double>& x, double f) {   // Pa efficaci attorno a f, finestra di Hann (Goertzel)
    const double w = 2 * PI * f / CAMPIONI, c = 2 * std::cos(w);
    double a = 0, b = 0, n = static_cast<double>(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
        const double y = x[i] * (0.5 - 0.5 * std::cos(2 * PI * static_cast<double>(i) / n)) + c * a - b;
        b = a, a = y;
    }
    return std::sqrt(std::max(0.0, a * a + b * b - c * a * b)) * 2 * std::sqrt(2.0) / n;
}
double ottava(const std::vector<double>& x, double f) { // dB rispetto al totale, due filtri di banda in fila
    const double w = 2 * PI * f / CAMPIONI, al = std::sin(w) / (2 * 1.414), a0 = 1 + al, b0 = al / a0, a1 = -2 * std::cos(w) / a0, a2 = (1 - al) / a0;
    double z[2][4]{}, e = 0, tutto = 0;
    for (std::size_t i = 0; i < x.size(); ++i) {
        double v = x[i];
        tutto += v * v;
        for (auto& q : z) {
            const double y = b0 * (v - q[1]) - a1 * q[2] - a2 * q[3];
            q[1] = q[0], q[0] = v, q[3] = q[2], q[2] = y, v = y;
        }
        e += v * v;
    }
    return 10 * std::log10(e / tutto);
}
VoceMotore motore(VoceMotore::Specie s, int cilindri, double giri_min) {
    VoceMotore m;
    m.specie = s, m.cilindri = cilindri, m.giri = m.nominali = static_cast<float>(giri_min * 2 * PI / 60), m.forza = 1, m.scarico = 10, m.canna.fill(1);
    return m;
}
int quanti(const std::vector<Impulso>& v, Specie s) { return static_cast<int>(std::count_if(v.begin(), v.end(), [&](const Impulso& i) { return i.specie == s; })); }
}  // namespace

TEST_CASE("aria: l'assorbimento e quello della ISO 9613-1, il freddo rallenta il suono") {
    const double f[]{250, 500, 1000, 2000, 4000, 8000}, umida[]{1.04, 1.92, 3.66, 9.7, 32.8, 117}, secca[]{2.29, 7.52, 21.6, 42.3, 57.3, 69.4};
    for (int i = 0; i < 6; ++i) {
        CAPTURE(f[i]);
        CHECK(1000 * assorbe(f[i], 10, 0.70) == doctest::Approx(umida[i]).epsilon(0.05));
        if (i < 5) CHECK(1000 * assorbe(f[i], 10, 0.10) == doctest::Approx(secca[i]).epsilon(0.05));
    }
    CHECK(velocita_suono(15) == doctest::Approx(340.3).epsilon(0.001));
    CHECK(velocita_suono(-10) < 326);
    CHECK(taglio_aria(3000, 10, 0.7) < taglio_aria(300, 10, 0.7));      // il tuono lontano è solo basso
}

TEST_CASE("elica: la formula di Gutin sta entro 5 dB dalle misure NACA") {
    const double giri = 0.75 * 340 / (0.5 * 47 * 0.0254), misure[]{100.5, 95.5, 94, 86, 86, 80};
    for (int k = 0; k < 6; ++k) {
        CAPTURE(k);
        CHECK(std::abs(decibel(gutin(2 * k + 2, 225 * 4.448, 65 * 745.7, 0.5 * 47 * 0.0254, giri, 340, 30 * 0.3048, 0)) - misure[k]) < 5);
    }
}

TEST_CASE("tiranti: la nota sale col vento, uno tranciato manca al coro") {
    const Eolico a = eolico(30, 0.005, 2, 2.5, 1.225, 340), b = eolico(60, 0.005, 2, 2.5, 1.225, 340);
    CHECK(a.f == doctest::Approx(1200).epsilon(0.03));
    CHECK(decibel(b.p) - decibel(a.p) == doctest::Approx(18).epsilon(0.1));
    Scena z(3);
    z.metti(aereo("hanriot_hd1"), {0, 0, 1200}, 0, 45);
    Automatico p;
    p.quota = 1200;
    Ascolto x;
    auto passo = [&] { z.avanza(DT, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); }); };
    passo();
    const auto prima = x.segui(z, in_cabina(z.corpi[0]), DT).fili;
    REQUIRE(prima.size() >= 8);
    auto& c = *std::find_if(z.corpi[0].cavi.begin(), z.corpi[0].cavi.end(), [](const Cavo& f) { return f.tipo == Fune::atterraggio && f.integro; });
    c.integro = false;
    const auto& dopo = x.segui(z, in_cabina(z.corpi[0]), DT);
    CHECK(dopo.fili.size() < prima.size());
    CHECK(quanti(dopo.impulsi, Specie::fune) == 1);
    std::vector<double> note;
    for (const auto& f : prima) note.push_back(static_cast<double>(f.f));
    std::sort(note.begin(), note.end());
    CHECK(note.back() / note.front() > 1.05);                           // un coro, non una nota sola
}

TEST_CASE("motori: ogni cilindro scoppia al suo turno, e quello morto zoppica") {
    struct { VoceMotore::Specie s; int n; double giri; } casi[]{{VoceMotore::Specie::rotativo, 9, 1200}, {VoceMotore::Specie::linea, 6, 1400}, {VoceMotore::Specie::camion, 4, 1200}};
    const double tabella[]{9, 3, 7, 15, 19};                            // TM 5-805-4, tabella C-19: scarico senza marmitta, 63–1000 Hz
    for (const auto& c : casi) {
        CAPTURE(c.n);
        QuadroSonoro q;
        q.motori.push_back(motore(c.s, c.n, c.giri));
        const auto sano = suona(q, 4);
        const double giro = c.giri / 60, scoppi = 0.5 * c.n * giro;
        CHECK(riga(sano, scoppi) > 4 * riga(sano, scoppi + 0.37 * giro));
        q.motori[0].canna[2] = 0;
        const auto zoppo = suona(q, 4);
        CHECK(riga(zoppo, 0.5 * giro) > 3 * riga(sano, 0.5 * giro));     // una botta mancata ogni due giri
        if (c.s == VoceMotore::Specie::camion) continue;                 // questo la marmitta ce l'ha
        for (int k = 0; k < 5; ++k) {
            CAPTURE(k);
            CHECK(std::abs(ottava(sano, 62.5 * std::pow(2, k)) + tabella[k]) < 5);
        }
    }
}

TEST_CASE("scoppi: si vedono prima e si sentono dopo, d'inverno ancora piu tardi") {
    double arriva[2]{};
    for (int k = 0; k < 2; ++k) {
        Scena z(3);
        z.tempo_che_fa(k ? Meteo::inverno() : Meteo::afa());
        Ascolto x;
        const Orecchio o = fermo_a({0, 0, 1000});
        x.segui(z, o, DT);
        z.botti.push_back({z.t, {1000, 0, 1000}, 0.45, 7, false, {}});
        for (int i = 0; i < 240; ++i) {
            z.avanza(DT);
            for (const auto& q : x.segui(z, o, DT).impulsi)
                if (q.specie == Specie::scoppio) {
                    arriva[k] = q.t;
                    CHECK(decibel(static_cast<double>(q.p)) == doctest::Approx(decibel(scoppio_in_aria(1000, 0.45).picco)).epsilon(0.01));
                }
        }
        CHECK(arriva[k] == doctest::Approx(1000 / velocita_suono(z.meteo.gradi(1000))).epsilon(0.001));
    }
    CHECK(arriva[1] - arriva[0] > 0.1);
}

TEST_CASE("palla che passa: prima la frustata, poi lo sparo; quella lenta non schiocca") {
    for (const double v0 : {740.0, 300.0}) {
        CAPTURE(v0);
        Scena z(3);
        Ascolto x;
        const Orecchio o = fermo_a({300, 3, 1000});
        x.segui(z, o, DT);
        Traccia t;
        t.c.p = {0, 0, 1000}, t.c.v = {v0, 0, 0}, t.vita = 3, t.tiratore = -3;
        z.colpi.push_back(t), z.botti.push_back({z.t, {0, 0, 1000}, 0.003, 1, true, {1, 0, 0}});
        double frusta = -1, sparo = -1;
        int quante = 0;
        for (int i = 0; i < 120; ++i) {
            z.avanza(DT);
            for (const auto& q : x.segui(z, o, DT).impulsi) {
                if (q.specie == Specie::fronte_sonoro) frusta = q.t, ++quante;
                if (q.specie == Specie::bocca) sparo = q.t;
            }
        }
        CHECK(sparo == doctest::Approx(300 / velocita_suono(z.meteo.gradi(1000))).epsilon(0.005));
        CHECK(quante == (v0 > 400 ? 1 : 0));
        if (v0 < 400) continue;
        CHECK(frusta > 300 / v0);
        CHECK(frusta < sparo - 0.2);
    }
}

TEST_CASE("passaggio: l'aereo che arriva suona piu acuto di quello che se ne va, e resta indietro del suo suono") {
    Scena z(3);
    z.metti(aereo("albatros_d3_oef153"), {-600, 40, 1000}, 0, 46);
    Automatico p;
    p.quota = 1000;
    Ascolto x;
    double prima = 0, dopo = 0, piu = 0, dove = 0;
    for (int i = 0; i < 26 * 60; ++i) {
        z.avanza(DT, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
        const auto& q = x.segui(z, fermo_a({0, 0, 1000}), DT);
        REQUIRE(q.motori.size() == 1);                                   // volava già: si sente subito
        const double k = static_cast<double>(q.motori[0].giri) / z.corpi[0].motore.giri;
        if (i == 60) prima = k;
        dopo = k;
        if (static_cast<double>(q.motori[0].scarico) > piu) piu = static_cast<double>(q.motori[0].scarico), dove = z.corpi[0].pos.x;
    }
    CHECK(prima > 1.10);
    CHECK(dopo < 0.92);
    CHECK(dove > 3);                                                     // il più forte arriva quando l'aereo è già oltre
}

TEST_CASE("mitragliatrice: la cadenza che si sente e quella dell'arma, e il pilota ha due orecchie") {
    Scena z(3);
    z.metti(aereo("hanriot_hd1"), {0, 0, 1200}, 0, 45);
    Automatico p;
    p.quota = 1200;
    Ascolto x;
    std::vector<double> spari, giri;
    int congegni = 0;
    for (int i = 0; i < 180; ++i) {
        z.avanza(DT, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]), q.corpi[0].comandi.fuoco = true; });
        for (const auto& q : x.segui(z, in_cabina(z.corpi[0]), DT).impulsi) {
            if (q.specie == Specie::bocca) spari.push_back(q.t), giri.push_back(60 / z.corpi[0].armi[0].ritmo);   // la detta il motore, col sincronizzatore
            congegni += q.specie == Specie::congegno;
        }
    }
    REQUIRE(spari.size() > 15);
    CHECK(congegni == static_cast<int>(spari.size()));
    for (std::size_t i = 1; i < spari.size(); ++i) CHECK(std::abs(spari[i] - spari[i - 1] - giri[i - 1]) < 0.004);   // non scatta ai quadri del disegno
    z.corpi.clear();
    Ascolto y;
    y.segui(z, fermo_a({0, 0, 500}), DT), z.botti.push_back({z.t, {0, 80, 500}, 0.003, 1, true, {}});   // a sinistra
    for (int i = 0; i < 30; ++i) {
        z.avanza(DT);
        for (const auto& q : y.segui(z, fermo_a({0, 0, 500}), DT).impulsi)
            if (q.specie == Specie::bocca) {
                CHECK(q.via.passa[0] > 1.5f * q.via.passa[1]);
                CHECK(q.via.scarto > 0.0004f);
            }
    }
}

TEST_CASE("colpi presi: ogni materiale ha la sua voce, e nessun colpo tace") {
    Scena z(7);
    z.metti(aereo("hanriot_hd1"), {0, 0, 1500}, 0, 45);
    Automatico p;
    p.quota = 1500;
    Ascolto x;
    std::set<Specie> sentite;
    int botte = 0, suoni = 0;
    double visto = -1;
    x.segui(z, in_cabina(z.corpi[0]), DT);
    for (int i = 0; i < 360; ++i) {
        auto& v = z.corpi[0];
        if (i % 6 == 0) {
            const V3 m = v.pos + v.q.ruota({z.caso.uniforme(-3, 1), z.caso.uniforme(-2.5, 2.5), z.caso.uniforme(-0.4, 1.0)}), da = m + v.q.ruota({-90, 12, 18});
            Traccia k;
            k.c.p = da, k.c.v = v.vel + unita(m - da) * 700, k.vita = 2, k.tiratore = -3;
            z.colpi.push_back(k);
        }
        z.avanza(DT, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
        for (const auto& b : z.corpi[0].botte) botte += b.t > visto && b.che != Botta::Che::sangue;
        if (!z.corpi[0].botte.empty()) visto = std::max(visto, z.corpi[0].botte.back().t);
        for (const auto& q : x.segui(z, in_cabina(z.corpi[0]), DT).impulsi)
            if (q.specie == Specie::tela || q.specie == Specie::legno || q.specie == Specie::metallo || q.specie == Specie::liquido || q.specie == Specie::corpo) sentite.insert(q.specie), ++suoni;
    }
    CHECK(botte > 15);
    CHECK(suoni >= botte);
    CHECK(sentite.contains(Specie::tela));
    CHECK(sentite.contains(Specie::legno));
    CHECK(sentite.contains(Specie::metallo));
}

TEST_CASE("guasti: contatto tolto resta il vento, le bronzine battono, la pala persa sbilancia l'elica, il fuoco ruggisce") {
    Scena z(3);
    z.metti(aereo("albatros_d3_oef153"), {0, 0, 1500}, 0, 45);
    Ascolto x;
    Automatico p;
    p.quota = 1500;
    bool spento = false;
    auto quadro = [&](int n) {
        for (int i = 0; i < n; ++i) z.avanza(DT, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]), q.corpi[0].comandi.contatto = !spento, q.corpi[0].comandi.manetta = 1; }), x.segui(z, in_cabina(z.corpi[0]), DT);
        return x.quadro();
    };
    auto soffio = [](const QuadroSonoro& q, Timbro t) {
        for (const auto& s : q.soffi)
            if (s.timbro == t) return static_cast<double>(s.p);
        return 0.0;
    };
    auto& v = z.corpi[0];
    const auto sano = quadro(60);
    CHECK(sano.motori[0].forza > 0.7f);
    CHECK(sano.motori[0].batte == 0);
    CHECK(soffio(sano, Timbro::vento) > 1);
    CHECK(soffio(sano, Timbro::fuoco) == 0);
    v.motore.usura = 0.6;
    CHECK(quadro(2).motori[0].batte > 0.3f);
    v.parti[S(v.id.pala[0])].sano = 0.3;
    const auto storta = quadro(1);
    CHECK(storta.motori[0].elica[0] > 0);                                // la prima armonica, che due pale uguali cancellano
    CHECK(sano.motori[0].elica[0] == doctest::Approx(0).epsilon(1e-6));
    spento = true;
    const auto muto = quadro(60);
    CHECK(muto.motori[0].forza == 0);
    CHECK(soffio(muto, Timbro::vento) > 1);
    CHECK(muto.fili.size() > 5);
    v.incendia(v.serbatoi[0].parte, 0.5);
    CHECK(soffio(quadro(10), Timbro::fuoco) > 0.5);
}

TEST_CASE("orecchie: uno scoppio vicino assorda e fa fischiare, poi passa; chi sviene non sente") {
    Scena z(3);
    Ascolto x;
    const Orecchio o = fermo_a({0, 0, 800});
    x.segui(z, o, DT), z.botti.push_back({z.t, {6, 0, 800}, 0.45, 5, false, {}});
    float picco = 0, fischio = 0;
    for (int i = 0; i < 60; ++i) z.avanza(DT), x.segui(z, o, DT), picco = std::max(picco, x.quadro().sordo), fischio = std::max(fischio, x.quadro().fischia);
    CHECK(picco > 0.5f);
    CHECK(fischio > 0.5f);
    for (int i = 0; i < 12 * 60; ++i) z.avanza(DT), x.segui(z, o, DT);
    CHECK(x.quadro().sordo == 0);
    CHECK(x.quadro().fischia < 0.05f);
}

TEST_CASE("sintesi: silenzio se non c'e nulla, mai tagliata, sempre uguale, piu svelta del tempo") {
    std::vector<float> x(1600);
    Sintesi vuota;
    for (int k = 0; k < 60; ++k) {
        QuadroSonoro q;
        q.t = k * DT, vuota.ricevi(q), vuota.suona(x.data(), 800);
        CHECK(std::all_of(x.begin(), x.end(), [](float v) { return std::abs(v) < 1e-5f; }));
    }
    std::vector<float> giri[2];
    const std::clock_t t0 = std::clock();
    for (auto& g : giri) {                                               // un duello vero, con il fuoco a bordo e una granata addosso
        Volo v;
        v.avversario(2), v.automatico(), v.guarda(2);
        Sintesi s;
        bool buono = true;
        float forte = 0;
        for (int k = 0; k < 6 * 60; ++k) {
            if (k == 120) v.danno(Danno::fuoco);
            if (k == 200) v.danno(Danno::ala);
            v.avanza(DT, {}), s.ricevi(v.suono()), s.suona(x.data(), 800);
            for (float w : x) buono = buono && std::isfinite(w) && std::abs(w) <= 0.981f, forte = std::max(forte, std::abs(w));
            g.insert(g.end(), x.begin(), x.end());
        }
        CHECK(buono);
        CHECK(forte > 0.1f);
        CHECK(s.voci() > 5);
    }
    CHECK(giri[0] == giri[1]);
    const double processore = static_cast<double>(std::clock() - t0) / CLOCKS_PER_SEC;
    MESSAGE("12 s di duello, fisica e suono: " << processore << " s di processore");
    if (!std::getenv("ALI_LENTO")) CHECK(processore < 12);       // coi controlli di memoria accesi il tempo non dice niente
}

TEST_CASE("ascolto: chi sente non cambia la fisica, chi cambia posto non sente due volte") {
    V3 fine[2];
    for (int k = 0; k < 2; ++k) {
        Scena z(5);
        z.metti(aereo("hanriot_hd1"), {0, 0, 900}, 0, 45), z.metti(aereo("albatros_d3_oef153"), {300, 60, 900}, 0, 45);
        Ascolto x;
        for (int i = 0; i < 180; ++i) {
            z.avanza(DT, [](Scena& q) { q.corpi[0].comandi.fuoco = true; });
            if (k) x.segui(z, in_cabina(z.corpi[0]), DT);
        }
        fine[k] = z.corpi[1].pos;
    }
    CHECK(fine[0].x == fine[1].x);
    CHECK(fine[0].z == fine[1].z);
    Scena z(3);
    Ascolto x;
    x.segui(z, fermo_a({0, 0, 500}), DT), z.botti.push_back({z.t, {900, 0, 500}, 0.45, 5, false, {}});
    int scoppi = 0;
    for (int i = 0; i < 240; ++i) {                                      // a metà strada si salta in là, dove l'onda è già passata
        z.avanza(DT);
        const auto& q = x.segui(z, fermo_a({i < 90 ? 0.0 : 800.0, 0, 500}), DT);
        scoppi += quanti(q.impulsi, Specie::scoppio);
    }
    CHECK(scoppi == 0);
    CHECK(x.in_viaggio() == 0);
}

TEST_CASE("volo e rapporto: si sente da dove si guarda; al tavolo carta, timbro e matita, niente motori") {
    Volo v;
    v.avversario(1), v.automatico();
    auto passi = [&](int n) { for (int i = 0; i < n; ++i) v.avanza(DT, {}); };
    v.guarda(2), passi(30);
    CHECK(v.orecchio().a_bordo == v.mio().numero);
    CHECK(norma(v.orecchio().pos - v.mio().pos) < 2.5);
    const float dentro = v.suono().motori[0].scarico;
    v.guarda(1), passi(60);
    CHECK(v.orecchio().a_bordo == 0);
    CHECK(norma(v.orecchio().pos - v.mio().pos) > 5);
    CHECK(v.suono().motori[0].scarico < dentro);
    v.danno(Danno::tiranti), passi(120);
    const auto r = v.rapporto();
    std::set<Specie> sentite;
    bool matita = false;
    auto senti = [&](int n) {
        for (int i = 0; i < n; ++i) {
            r->avanza(DT);
            CHECK(r->suono().motori.empty());
            for (const auto& q : r->suono().impulsi) sentite.insert(q.specie);
            for (const auto& q : r->suono().soffi) matita = matita || q.timbro == Timbro::matita;
        }
    };
    senti(10);
    CHECK(matita);
    r->premi(Rapporto::Tasto::avanti), senti(30);
    CHECK(sentite.contains(Specie::tasto));
    CHECK(sentite.contains(Specie::carta));
    CHECK(sentite.contains(Specie::timbro));
}

TEST_CASE("vista del bersaglio: noi restiamo nel quadro, grandi uguale, a ogni distanza") {
    Volo v;
    v.guarda(3);
    for (const double d : {60.0, 150.0, 330.0, 520.0, 900.0}) {
        CAPTURE(d);
        auto& z = const_cast<Scena&>(v.scena());
        z.corpi[1].pos = z.corpi[0].pos + V3{0.8 * d, 0.55 * d, 0.24 * d};
        const auto s = v.sguardo(true);
        const Occhio o = Occhio::guarda(s.da, s.a);
        const V3 noi = o.q.inversa(z.corpi[0].pos - s.da);
        const double f = o.f * s.lente / noi.x;
        CHECK(std::abs(noi.y * f) < 400);
        CHECK(std::abs(noi.z * f) < 250);
        CHECK(f > 25);                                                   // punti per metro: l'aereo, largo otto metri e mezzo, si vede bene
    }
}

// Chi prova la banca la rimette com'era: le altre prove misurano la fisica nuda
struct ConBanca {
    ConBanca() { banca(Banca::leggi({KOTS_DATI "/suoni"}, &guasti)); }
    ~ConBanca() { banca(nullptr); }
    std::vector<std::string> guasti;
};

TEST_CASE("banca: le riprese ci sono, ogni arma ha la sua voce, e un file rotto non ferma niente") {
    const ConBanca con;
    CHECK(con.guasti.empty());
    REQUIRE(banca());
    const Banca& b = *banca();
    CHECK(b.quante() >= 90);
    CHECK(b.boato().size() >= 6);
    for (auto m : {Pasta::tela, Pasta::legno, Pasta::metallo}) CHECK(b.materia(m).size() >= 6);
    for (std::size_t k = 0; k < Banca::FATTI.size(); ++k) CHECK(b.fatto(static_cast<Banca::Fatto>(k)).size() >= 4);
    auto id = [&](const char* n) { const auto* t = b.timbrica(b.arma(n)); return t ? t->id : std::string(); };
    CHECK(id("Vickers 7,7 sinistra") == "vickers");
    CHECK(id("Schwarzlose dell'osservatore") == "schwarzlose");
    CHECK(id("Fiat-Revelli di prua") == "fiat");
    CHECK(id("Lewis sull'ala") == "lewis");
    CHECK(id("LMG 08/15 destra") == "spandau");
    CHECK(id("un'arma mai vista") == "fucile");
    CHECK_THROWS(Banca::wav(KOTS_DATI "/suoni/armi.toml"));
    CHECK_THROWS(Banca::wav(KOTS_DATI "/suoni/non_esiste.wav"));
    CHECK(Banca::leggi({"/cartella/che/non/esiste"})->vuota());
}

TEST_CASE("banca: due colpi di fila non sono mai uguali, lo stesso colpo si") {
    const ConBanca con;
    auto suona = [](std::uint64_t seme) {
        Sintesi s;
        s.nudo(true);
        QuadroSonoro q;
        Impulso i;
        i.t = 0.02, i.specie = Specie::bocca, i.p = 50, i.seme = seme, i.arma = static_cast<std::uint8_t>(banca()->arma("Vickers"));
        q.impulsi.push_back(i), s.ricevi(q);
        std::vector<float> x(2 * 9600);
        s.suona(x.data(), 9600);
        return x;
    };
    const auto a = suona(11), b = suona(12), c = suona(11);
    CHECK(a == c);
    double cima = 0, scarto = 0, forza = 0;
    for (std::size_t i = 0; i < a.size(); ++i) cima = std::max(cima, static_cast<double>(std::abs(a[i]))), scarto += static_cast<double>((a[i] - b[i]) * (a[i] - b[i])), forza += static_cast<double>(a[i] * a[i]);
    CHECK(cima > 25);
    CHECK(cima < 100);          // il picco resta quello della fisica, dentro un fattore due
    CHECK(scarto > 0.2 * forza);
}

TEST_CASE("colpi a segno: li sente chi ha sparato, non gli altri") {
    auto quanti = [](int tiratore) {
        Scena z(7);
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), 3), {0, 0, 1500}, 0, 45);
        z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/brandenburg_c1.toml"), 5), {90, 0, 1500}, 0, 45);
        const int io = z.corpi[0].numero;
        Ascolto a;
        int n = 0;
        for (int k = 0; k < 60; ++k) {
            if (k < 12) {
                const V3 m = z.corpi[1].pos;
                Traccia c;
                c.c.p = m + V3{-30, 0.3 * (k % 5) - 0.6, 0.1}, c.c.v = z.corpi[1].vel + V3{700, 0, 0}, c.vita = 1, c.tiratore = tiratore ? tiratore : io;
                z.colpi.push_back(c);
            }
            z.avanza(1 / 60.0);
            Orecchio o;
            o.pos = z.corpi[0].pos, o.vel = z.corpi[0].vel, o.q = z.corpi[0].q, o.a_bordo = io;
            for (const auto& i : a.segui(z, o, 1 / 60.0).impulsi) n += i.specie == Specie::segno;
        }
        return n;
    };
    CHECK(quanti(0) > 3);
    CHECK(quanti(-3) == 0);
}

TEST_CASE("colpi e schianti: quando le riprese ci sono, di calcolato resta poco o niente") {
    const ConBanca con;
    for (const Specie s : {Specie::tela, Specie::legno, Specie::metallo, Specie::segno, Specie::schianto, Specie::strappo, Specie::tonfo, Specie::zolla, Specie::spruzzo, Specie::scricchiolio})
        for (const float g : {0.05f, 0.5f, 1.0f}) {
            CAPTURE(static_cast<int>(s));
            CAPTURE(g);
            Impulso i;
            i.specie = s, i.grande = g, i.p = 20, i.seme = 77, i.t = 0.02;
            const Impasto m = impasto(i, banca().get());
            CHECK(m.strati[0].presa);
            CHECK(m.vecchia <= 0.25f);
            Sintesi x;                      // suona, resta nella misura della fisica e poi finisce
            x.nudo(true);
            QuadroSonoro q;
            q.impulsi.push_back(i), x.ricevi(q);
            std::vector<float> y(2 * 4800);
            float cima = 0;
            for (int k = 0; k < 60; ++k) { x.suona(y.data(), 4800); for (float w : y) cima = std::max(cima, std::abs(w)); }
            CHECK(cima > 5);
            CHECK(cima < 60);
            CHECK(x.voci() == 0);
        }
}

TEST_CASE("colpi in acqua: schizzano, e il sangue sulla carlinga non fa rumore") {
    auto sente = [](bool acqua, bool bomba) {
        Scena z(7);
        Ascolto a;
        Orecchio o;
        o.pos = {0, 0, 1.7};
        a.segui(z, o, DT);
        const Bagnato su{acqua ? Bagnato::Che::acqua : Bagnato::Che::asciutto, acqua ? 2.0 : 0.0, 0, 1e9, 0};
        if (bomba) { Botto b; b.t = z.t, b.p = {30, 0, 0}, b.kg = 2, b.seme = 5, b.su = su; z.botti.push_back(b); }
        else { Impatto i; i.t = z.t, i.p = {20, 0, 0}, i.seme = 5, i.sotto = su; z.impatti.push_back(i); }
        std::set<Specie> r;
        for (int k = 0; k < 30; ++k) { z.t += DT; for (const auto& i : a.segui(z, o, DT).impulsi) r.insert(i.specie); }
        return r;
    };
    CHECK(sente(true, false).contains(Specie::spruzzo));
    CHECK_FALSE(sente(true, false).contains(Specie::zolla));
    CHECK(sente(false, false).contains(Specie::zolla));
    CHECK(sente(true, true).contains(Specie::spruzzo));
    CHECK(sente(true, true).contains(Specie::scoppio));
    CHECK_FALSE(sente(false, true).contains(Specie::spruzzo));
    Scena z(7);
    z.metti(aereo("hanriot_hd1"), {0, 0, 1500}, 0, 45);
    Ascolto a;
    a.segui(z, in_cabina(z.corpi[0]), DT);
    Botta b;
    b.t = z.t + 0.001, b.parte = z.corpi[0].id.abitacolo, b.che = Botta::Che::sangue;
    z.corpi[0].botte.push_back(b);
    z.t += DT;
    for (const auto& i : a.segui(z, in_cabina(z.corpi[0]), DT).impulsi) CHECK(i.specie != Specie::liquido);
}
