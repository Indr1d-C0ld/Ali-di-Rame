// Il mestiere dell'osservatore: le lastre valgono per quello che hanno davanti, l'ufficio ci legge solo ciò che si può leggere, le retrovie stanno al loro posto,
// una catasta di munizioni salta, e la missione si fa anche con la macchina in mano.

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <set>

#include "grafica/cielo.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/segni.hpp"
#include "nucleo/sortita.hpp"
#include "rapporto.hpp"
#include "set.hpp"
#include "volo.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
const Teatro& te() { return Teatro::piave(); }
Lastra lastra(V3 p, double prua = 0, double focale = 0.25) {
    Lastra l;
    l.p = p, l.prua = prua, l.asse = Quat::asse({0, 0, 1}, prua), l.focale = focale;
    return l;
}
Retrovia batteria(V3 p, bool coperta, bool finta) {
    Retrovia r;
    r.p = p, r.nostra = false, r.coperta = coperta, r.finta = finta;
    return r;
}
bool tavolo_uguale(const Tela& a, const Tela& b) {      // solo il cartone delle lastre: il resto del rapporto si muove
    for (int y = 20; y < 420; ++y) if (!std::equal(a.riga(y) + 20, a.riga(y) + 630, b.riga(y) + 20)) return false;
    return true;
}
bool uguali(const Tela& a, const Tela& b) {
    if (a.larghezza() != b.larghezza() || a.altezza() != b.altezza()) return false;
    return std::equal(a.dati(), a.dati() + a.larghezza() * a.altezza(), b.dati());
}
}  // namespace

TEST_CASE("retrovie: stanno al loro posto per settimane, ognuna dalla sua parte, fuori dall'acqua e dai campi di volo") {
    const int g = giorno_di(1918, 6, 21);
    const auto a = retrovie_del(te(), g), b = retrovie_del(te(), g), domani = retrovie_del(te(), g + 1), dopo = retrovie_del(te(), g + 45);
    REQUIRE(a.size() == b.size());
    CHECK(a.size() > 400);
    std::set<std::pair<long, long>> c, d;
    int nostre = 0, sbagliate = 0, bagnate = 0, sui_campi = 0, diverse = 0;
    std::array<int, RETRO> tipi{};
    for (std::size_t i = 0; i < a.size(); ++i) {
        const auto& r = a[i];
        diverse += norma(r.p - b[i].p) > 0 || r.seme != b[i].seme;
        nostre += r.nostra, sbagliate += te().nostra(r.p.x, r.p.y) != r.nostra, bagnate += r.tipo != Retro::treno && te().terreno(r.p.x, r.p.y) == Terreno::acqua, ++tipi[static_cast<std::size_t>(r.tipo)];
        for (const auto& k : te().campi) sui_campi += std::hypot(k.x - r.p.x, k.y - r.p.y) < 350;
        c.insert({std::lround(r.p.x), std::lround(r.p.y)});
    }
    CHECK(diverse == 0);
    CHECK(nostre > 100);
    CHECK(nostre < static_cast<int>(a.size()) - 100);
    CHECK(sbagliate == 0);
    CHECK(bagnate == 0);
    CHECK(sui_campi == 0);
    for (std::size_t k = 0; k < RETRO; ++k) CHECK((tipi[k] > 0) == (k != static_cast<std::size_t>(Retro::convoglio)));      // i convogli non stanno al loro posto: li mette la guerra del giorno
    int restano = 0, dopo_ = 0;
    for (const auto& r : domani) restano += c.contains({std::lround(r.p.x), std::lround(r.p.y)});
    for (const auto& r : dopo) dopo_ += c.contains({std::lround(r.p.x), std::lround(r.p.y)});
    CHECK(restano > 0.85 * static_cast<double>(domani.size()));
    CHECK(dopo_ < 0.35 * static_cast<double>(dopo.size()));
}

TEST_CASE("retrovie: chi si monta due volte è uguale, e dice quante cose ci sono davvero") {
    const auto v = retrovie_del(te(), giorno_di(1918, 6, 21));
    Campagna c1, c2;
    std::array<int, RETRO> fatti{};
    for (const auto& q : v) {
        if (fatti[static_cast<std::size_t>(q.tipo)]++ >= 6) continue;
        Retrovia a = q, b = q;
        a.monta(te(), c1), b.monta(te(), c2);
        REQUIRE(a.cose.size() == b.cose.size());
        REQUIRE(!a.cose.empty());
        for (std::size_t i = 0; i < a.cose.size(); ++i) REQUIRE(norma(a.cose[i].pos - b.cose[i].pos) == 0);
        const auto n = static_cast<int>(std::count_if(a.cose.begin(), a.cose.end(), [&](const Cosa& k) {
            switch (a.tipo) {
                case Retro::batteria: return k.tipo == Arredo::piazzola || k.tipo == Arredo::fossa;
                case Retro::accampamento: return k.tipo == Arredo::conica || k.tipo == Arredo::tendina;
                case Retro::deposito: return k.tipo == Arredo::mucchio;
                case Retro::parco: return k.tipo == Arredo::carro;
                case Retro::ospedale: return k.tipo == Arredo::corsia;
                default: return k.tipo == Arredo::vagone;
            }
        }));
        CHECK(a.quanti == std::max(1, n));
    }
}

TEST_CASE("lastra: quota e focale dicono quanto terreno prende, le nubi e l'assetto quanto se ne legge") {
    const Lastra l = lastra({1000, 2000, 2200}, 0.6);
    CHECK(l.scala() == doctest::Approx(8800));
    const V3 av{std::cos(0.6), std::sin(0.6), 0}, si{-av.y, av.x, 0}, giu{1000, 2000, 0};
    CHECK(l.prende(giu + av * 560));             // 13 cm a 1:8800 sono 1144 m, metà di qua e metà di là
    CHECK_FALSE(l.prende(giu + av * 585));
    CHECK(l.prende(giu + si * 780));             // e 18 cm sono 1584
    CHECK_FALSE(l.prende(giu + si * 805));
    const auto a = l.impronta();
    CHECK(norma(a[0] - a[1]) == doctest::Approx(1584).epsilon(0.01));
    CHECK(norma(a[1] - a[2]) == doctest::Approx(1144).epsilon(0.01));
    CHECK(l.buona());
    Lastra n = l;
    n.nubi.set(S(n.riquadro(giu + av * 300 + si * 300)));
    CHECK_FALSE(n.vede(giu + av * 300 + si * 300));
    CHECK(n.vede(giu - av * 300 - si * 300));
    CHECK(n.buona());                            // una nuvoletta non la butta via
    n.nubi.set();
    CHECK_FALSE(n.buona());
    CHECK(n.difetto() == "velata");
    Lastra s = l;
    s.asse = s.asse * Quat::asse({1, 0, 0}, 22 * GRADI);
    CHECK_FALSE(s.buona());
    CHECK(s.difetto() == "storta");
    // la stampa guarda proprio lì: il centro della lastra è sotto l'aereo, l'avanti è in alto
    const Occhio o = occhio_di(l, 432);
    double x = 0, y = 0, z = 0;
    REQUIRE(o.proietta(giu, x, y, z));
    CHECK(x == doctest::Approx(216).epsilon(0.001));
    CHECK(y == doctest::Approx(156).epsilon(0.001));
    REQUIRE(o.proietta(giu + av * 500, x, y, z));
    CHECK(y < 30);
    REQUIRE(o.proietta(giu + si * 700, x, y, z));
    CHECK(x < 30);
}

TEST_CASE("lastra: la macchina vuole l'ala in piano, il tempo della leva e il diaframma giusto") {
    Velivolo v = Velivolo::costruisci(leggi("saml_s2"), 3);
    v.pos = {0, 0, 2000}, v.vel = {38, 0, 0};
    const Meteo m = Meteo::sereno();
    MacchinaAerea q = MacchinaAerea::di(true);
    q.diaframma = std::clamp(static_cast<int>(std::lround(MacchinaAerea::luce(m, 2000))), 0, 5);
    Lastra a, b;
    REQUIRE(q.scatta(a, v, m, 0, 0));
    CHECK(a.buona());
    CHECK(q.restano() == 23);
    CHECK_FALSE(q.scatta(b, v, m, 0.1, 0));      // la lastra nuova non è ancora scesa
    for (int i = 0; i < 300; ++i) q.passo(0.01, v, 1);
    CHECK(q.pronta());
    v.w = {0.5, 0, 0};                           // rolla a trenta gradi al secondo: l'immagine corre
    REQUIRE(q.scatta(b, v, m, 3, 0));
    CHECK(b.mosso > 3 * a.mosso);
    CHECK_FALSE(b.buona());
    CHECK(b.difetto() == "mossa");
    v.w = {}, v.q = Quat::asse({1, 0, 0}, 0.7);  // di fianco la lastra non scende per il suo peso
    for (int i = 0; i < 400; ++i) q.passo(0.01, v, 1);
    CHECK(q.incastrata);
    CHECK_FALSE(q.pronta());
    v.q = {};
    for (int i = 0; i < 400; ++i) q.passo(0.01, v, 1);
    CHECK(q.pronta());
    q.diaframma = 0;
    REQUIRE(q.scatta(b, v, m, 12, 0));
    CHECK(b.posa > 1);                           // tutto aperto col sole di maggio: bruciata
}

TEST_CASE("lastre: sotto le reti si legge solo in rilievo, e senza rilievo una batteria finta sembra vera") {
    const std::vector<Lastra> una{lastra({0, 0, 2200})}, due{lastra({0, 0, 2200}), lastra({450, 0, 2200})}, alte{lastra({0, 0, 7000}), lastra({1300, 0, 7000})};
    const std::vector<Retrovia> r{batteria({200, 100, 0}, false, false), batteria({100, -200, 0}, true, false), batteria({50, 300, 0}, false, true), batteria({9000, 0, 0}, false, false)};
    const auto a = leggi_lastre(una, r, true), b = leggi_lastre(due, r, true);
    REQUIRE(a.size() == 2);                      // la coperta non si vede, la lontana non c'è
    CHECK_FALSE(a[1].finta);                     // … e nella finta ci si casca
    CHECK(elenco(a) == "due batterie");
    REQUIRE(b.size() == 3);
    CHECK(b[2].finta);
    CHECK(elenco(b) == "due batterie, una batteria finta");
    CHECK(leggi_lastre(alte, r, true).empty());  // da settemila metri con venticinque centimetri di focale una piazzola è un granello
    CHECK(leggi_lastre(due, r, false).empty());  // le proprie non si segnano
    std::vector<Lastra> nube = due;
    for (auto& l : nube) l.nubi.set(S(l.riquadro({200, 100, 0})));
    CHECK(leggi_lastre(nube, r, true).size() == 2);
}

TEST_CASE("deposito: una bomba sulla catasta la fa saltare, resta la buca e chi sta vicino ne soffre") {
    Scena z(5);
    z.ambienta(te()), z.dal_calendario(giorno_di(1918, 6, 21), 9.5), z.popola(giorno_di(1918, 6, 21));
    Retrovia* r = nullptr;
    for (auto& q : z.retrovie) if (!r && q.tipo == Retro::deposito) q.monta(te(), z.campagna), r = q.quanti >= 4 ? &q : nullptr;
    REQUIRE(r != nullptr);
    z.metti(Velivolo::costruisci(leggi("saml_s2"), 3), r->p + V3{0, -2500, 1500}, 0, 38);
    const auto c = std::find_if(r->cose.begin(), r->cose.end(), [](const Cosa& k) { return k.tipo == Arredo::mucchio; });
    REQUIRE(c != r->cose.end());
    const V3 qui = c->pos;
    const auto tele0 = z.segni.size();
    z.avanza(0.1);
    z.granata(qui + V3{0.5, 0.5, 0.6}, 5.5, 6.0);
    z.avanza(3);
    CHECK(c->bruciato > 0.9);
    CHECK(c->rotta > 0.9);
    const auto grande = std::find_if(z.botti.begin(), z.botti.end(), [](const Botto& b) { return b.kg > 50; });
    REQUIRE(grande != z.botti.end());
    CHECK(norma(grande->p - qui) < 5);
    CHECK(z.segni.size() > tele0);
    CHECK(std::any_of(z.cronaca.eventi.begin(), z.cronaca.eventi.end(), [](const Evento& e) { return e.testo.find("munizioni") != std::string::npos; }));
    int offese = 0;
    for (const auto& k : r->cose) offese += &k != &*c && k.rotta > 0.04;
    CHECK(offese >= 1);
    // chi torna nel pomeriggio ritrova il posto vuoto della catasta
    Orme o;
    o.tutti = raccogli(z);
    Scena dopo(6);
    dopo.ambienta(te()), dopo.dal_calendario(giorno_di(1918, 6, 21), 16), dopo.popola(giorno_di(1918, 6, 21));
    dopo.metti(Velivolo::costruisci(leggi("saml_s2"), 3), r->p + V3{0, -2500, 1500}, 0, 38), o.stendi(dopo);
    int ritrovate = 0;
    for (const auto& q : dopo.retrovie) for (const auto& k : q.cose) ritrovate += k.tipo == Arredo::mucchio && k.bruciato > 0.9 && norma(k.pos - qui) < 0.5;
    CHECK(ritrovate == 1);
}

TEST_CASE("traguardo: la bomba cade dove il filo dice, da mille a tremila metri") {
    for (const double q : {1000.0, 2000.0, 3000.0}) {
        CAPTURE(q);
        Scena z(5);
        z.tempo_che_fa(Meteo::sereno());
        z.metti(Velivolo::costruisci(leggi("brandenburg_c1"), 3), {0, 0, q}, 0, 36);
        Automatico p;
        p.quota = q, p.velocita = 36;
        z.avanza(3, [&](Scena& s) { s.corpi[0].comandi = p.comanda(s.corpi[0]); });
        const V3 da = z.corpi[0].pos, vel = z.corpi[0].vel;
        z.avanza(0.5, [&](Scena& s) { s.corpi[0].comandi = p.comanda(s.corpi[0]), s.corpi[0].comandi.bombe = true; });
        const std::size_t b0 = z.botti.size();
        for (int i = 0; i < 40 && z.botti.size() == b0; ++i) z.avanza(1, [&](Scena& s) { s.corpi[0].comandi = p.comanda(s.corpi[0]); });
        REQUIRE(z.botti.size() > b0);
        const V3 giu = z.botti[b0].p;
        const double detto = da.z * std::tan(Sortita::angolo_di_caduta(da.z, std::hypot(vel.x, vel.y)));
        CHECK(std::hypot(giu.x - da.x, giu.y - da.y) == doctest::Approx(detto).epsilon(0.06));
    }
}

TEST_CASE("osservatore: con la macchina in mano si copre la striscia, e dal registro si rileggono le stesse lastre") {
    Volo v;
    v.sortita(Ordine::scrivi(Compito::fotografie, 2, 0, 0, false, 5, giorno_di(1918, 6, 21), 10));
    v.cambia_posto(), v.china();
    REQUIRE(v.chinato());
    bool prima = false;
    for (int i = 0; i < 60 * 900; ++i) {
        const auto& io = v.mio();
        const auto* s = v.missione();
        const auto& m = s->macchina;
        const V3 a0 = s->ordine.meta, d = s->ordine.meta_b - a0, u = unita(d), r = io.pos - a0;
        const double lungo = punto(r, u), storto = std::hypot(r.x - u.x * lungo, r.y - u.y * lungo);
        if (lungo > norma(d) + 200 && !s->lastre.empty()) break;
        const bool sopra = lungo > -200 && lungo < norma(d) + 100 && storto < 420;
        const V3 vs = io.q.inversa(V3{io.vel.x, io.vel.y, 0});
        const int g = std::clamp(static_cast<int>(std::lround(MacchinaAerea::luce(v.scena().meteo, io.pos.z))), 0, 5);
        Tasti t;
        if (sopra) t.rollio = std::clamp((m.deriva - std::atan2(vs.y, vs.x)) * 20, -1.0, 1.0);
        if (g != m.diaframma && i % 20 < 10) t.beccheggio = g > m.diaframma ? -1 : 1;
        t.fuoco = sopra && m.pronta() && m.da_scatto > m.intervallo(io.pos.z, std::hypot(io.vel.x, io.vel.y), 0.6) && !prima;
        prima = t.fuoco;
        v.avanza(1 / 60.0, t);
        if (s->coperta() > 0.98) break;
    }
    const Sortita& s = *v.missione();
    CHECK(s.lastre.size() >= 5);
    CHECK(s.coperta() > 0.8);
    CHECK(s.coperta(2) > 0.5);
    const auto rap = v.rapporto();
    const auto file = std::filesystem::temp_directory_path() / "kots_osservatore.kreg";
    REQUIRE(rap->registro().salva(file.string()));
    const Registro letto = Registro::leggi(file.string());
    std::filesystem::remove(file);
    const auto &a = rap->registro().missione, &b = letto.missione;
    REQUIRE(a.lastre.size() == b.lastre.size());
    CHECK(b.nostra);
    for (std::size_t i = 0; i < a.lastre.size(); ++i) CHECK(a.lastre[i].nubi == b.lastre[i].nubi);
    // il tavolo: lo stesso dal volo e dal disco, e la lente non lascia segni
    Rapporto disco(letto, {}, Tavolozza::piave());
    Tela uno, due, tre;
    for (Rapporto* q : {rap.get(), &disco}) q->premi(Rapporto::Tasto::lastre);
    rap->disegna(uno), disco.disegna(due);
    int diversi = 0;
    for (int y = 40; y < 340; ++y) for (int x = 32; x < 440; ++x) diversi += uno.at(x, y) != due.at(x, y);
    CHECK(diversi < 408 * 300 / 50);             // le cose già colpite in volo possono cambiare, il resto no
    rap->premi(Rapporto::Tasto::vicino), rap->disegna(tre);
    CHECK_FALSE(tavolo_uguale(uno, tre));
    rap->premi(Rapporto::Tasto::lontano), rap->disegna(tre);
    CHECK(tavolo_uguale(uno, tre));
    rap->premi(Rapporto::Tasto::lastre);
    for (int i = 0; i < 600; ++i) rap->avanza(1 / 60.0);
    rap->disegna(tre);
    CHECK_FALSE(tavolo_uguale(uno, tre));
}

TEST_CASE("nubi: la nube che copre la lastra è la stessa che si vede dipinta") {
    Meteo m = Meteo::sereno();
    m.cumuli = true, m.nubi = 0.45;
    const Tavolozza pal = Tavolozza::piave();
    std::vector<Cumulo> q;
    m.presso(te().da_geo(45.719, 12.472), 9000, q);
    REQUIRE(q.size() >= 6);
    int provate = 0;
    for (std::size_t i = 0; i < q.size() && provate < 6; ++i, ++provate) {
        CAPTURE(i);
        Velivolo v = Velivolo::costruisci(leggi("saml_s2"), 3);
        v.pos = q[i].pos + V3{q[i].r * 0.7, -q[i].r * 0.4, q[i].h + 420}, v.vel = {38, 0, 0};
        MacchinaAerea c = MacchinaAerea::di(true);
        Lastra l;
        REQUIRE(c.scatta(l, v, m, 0, 0));
        Tela con(216, 156), senza(216, 156);
        for (Tela* t : {&senza, &con}) {
            Pittore p(*t, pal);
            p.comincia(occhio_di(l, 216), luce_di(m)), metti_tempo(p, m), paesaggio(p, 0);
            if (t == &con) cumuli(p, m, 0);
        }
        std::array<int, 96> punti{};
        for (int y = 0; y < 156; ++y) for (int x = 0; x < 216; ++x) punti[S(std::min(7, y * 8 / 156) * 12 + x * 12 / 216)] += con.at(x, y) != senza.at(x, y);
        int coperti = 0, diversi = 0;
        for (std::size_t k = 0; k < 96; ++k) coperti += punti[k] > 175, diversi += (punti[k] > 175) != l.nubi[k];
        CHECK(coperti > 0);
        CHECK(diversi <= 14);                    // solo i riquadri dell'orlo
    }
}

TEST_CASE("terreno: cento segni lontani non cambiano quello che si ha davanti") {
    const Tavolozza pal = Tavolozza::piave();
    Tela a, b;
    const V3 qui{te().campi[0].x, te().campi[0].y, 0};
    std::vector<Chiazza> vicine;
    for (int i = 0; i < 9; ++i) vicine.push_back({i % 2 ? Chiazza::Tipo::cratere : Chiazza::Tipo::battuta, qui + V3{40.0 + 25 * i, 12.0 * (i % 4) - 18, 0}, qui + V3{40.0 + 25 * i + (i % 2 ? 0 : 30), 12.0 * (i % 4) - 18, 0}, 2.5 + 0.4 * i});
    for (int k = 0; k < 2; ++k) {
        Tela& t = k ? b : a;
        Pittore p(t, pal);
        p.comincia(Occhio::guarda(qui + V3{-60, -20, 70}, qui + V3{140, 0, 0}), {0.35, -0.7, 0.62});
        p.chiazze = vicine;
        if (k) for (int i = 0; i < 100; ++i) p.chiazze.push_back({Chiazza::Tipo::cratere, qui + V3{-900.0 - 37 * i, 400.0 - 9 * i, 0}, qui + V3{-900.0 - 37 * i, 400.0 - 9 * i, 0}, 6});
        paesaggio(p, 0);
    }
    CHECK(uguali(a, b));
}
