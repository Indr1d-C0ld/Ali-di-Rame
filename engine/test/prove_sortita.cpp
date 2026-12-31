// La sortita: gli ordini, i luoghi, i bersagli, la campagna in rilievo, e missioni intere fatte dall'automatico

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

#include "nucleo/campagna.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/retrovie.hpp"
#include "nucleo/sortita.hpp"
#include "../app/ordini.hpp"
#include "../app/volo.hpp"

using namespace kots;

namespace {
std::size_t S(int i) { return static_cast<std::size_t>(i); }
Scheda leggi(const std::string& n) { return Scheda::carica(KOTS_DATI "/aerei/" + n + ".toml"); }
const Teatro& te() { return Teatro::piave(); }

struct Finita { Esito e; Missione m; double t = 0; std::size_t eventi = 0; V3 dove; };
Finita vola(Compito c, int aereo, int avversari, std::uint64_t seme, double al_massimo = 2000, bool da_terra = false) {
    Sortita s(Ordine::scrivi(c, aereo, 0, avversari, da_terra, seme));
    auto z = s.apri();
    while (z->t < al_massimo && !s.finita(*z)) {
        z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q), s.comanda(q); });
        s.passo(*z, 1 / 60.0);
        s.dice.clear();
    }
    return {s.esito(*z), s.scheda(*z), z->t, z->cronaca.eventi.size(), z->corpi[0].pos};
}
// la prima pianta che piace, nei quadri attorno a un punto
template <class F>
bool cerca(V3 c, int raggio, const F& f) {
    for (int j = -raggio; j <= raggio; ++j)
        for (int i = -raggio; i <= raggio; ++i)
            if (f(Campagna::genera(Campagna::quadro(c.x) + i, Campagna::quadro(c.y) + j))) return true;
    return false;
}
}  // namespace

TEST_CASE("ordini: ogni aereo ha i suoi compiti, e ogni ordine sta in piedi") {
    int quanti = 0;
    for (int a = 0; a < AEREI_IN_VOLO; ++a)
        for (int c = 0; c < COMPITI; ++c) {
            const Compito k = static_cast<Compito>(c);
            if (!adatto(k, a)) continue;
            for (std::uint64_t s = 1; s <= 4; ++s, ++quanti) {
                CAPTURE(a);
                CAPTURE(c);
                CAPTURE(s);
                const Ordine o = Ordine::scrivi(k, a, 0, 2, true, s), p = Ordine::scrivi(k, a, 0, 2, true, s);
                CHECK_FALSE(o.casa.empty());
                CHECK_FALSE(o.luogo.empty());
                CHECK_FALSE(o.data.empty());
                CHECK(o.testo.size() >= 2);
                REQUIRE_FALSE(o.tappe.empty());
                CHECK(o.lavoro < static_cast<int>(o.tappe.size()));
                CHECK((o.meta.x > te().ovest && o.meta.x < te().est && o.meta.y > te().sud && o.meta.y < te().nord));
                CHECK(o.testo == p.testo);
                CHECK(norma(o.meta - p.meta) == 0);
                const bool casa_loro = k == Compito::pallone || k == Compito::colonna || k == Compito::campo || k == Compito::fotografie || k == Compito::artiglieria || (k >= Compito::agente && k != Compito::sommergibile);      // un sommergibile sta in mare, davanti a casa di chi lo cerca
                if (casa_loro) CHECK(te().nostra(o.meta.x, o.meta.y) != aereo_nostro(a));   // il bersaglio è di là
            }
        }
    CHECK(quanti >= 64);
    CHECK_FALSE(adatto(Compito::fotografie, 0));
    CHECK_FALSE(adatto(Compito::pallone, 2));
}

TEST_CASE("fiume: la passerella sta sull'acqua, coi capi all'asciutto") {
    for (int a : {2, 3})
        for (std::uint64_t s = 1; s <= 5; ++s) {
            CAPTURE(a);
            CAPTURE(s);
            Sortita q(Ordine::scrivi(Compito::ponte, a, 0, 0, false, s));
            const auto z = q.apri();
            REQUIRE(z->ponti.size() == 1);
            const Ponte& p = z->ponti[0];
            int bagnate = 0;
            for (std::size_t i = 0; i < p.c.size(); ++i) {
                const V3 c = p.centro(static_cast<int>(i));
                bagnate += te().terreno(c.x, c.y) == Terreno::acqua;
            }
            CHECK(bagnate > 0.7 * static_cast<double>(p.c.size()));
            for (const V3 c : {p.a - p.asse() * 9, p.b + p.asse() * 9}) CHECK(te().terreno(c.x, c.y) != Terreno::acqua);
        }
}

TEST_CASE("fiume: vista, carta e ruote usano lo stesso letto") {
    int acqua = 0, asciutto = 0;
    for (int i = 0; i < 4000; ++i) {
        const double x = 2000 + 11.0 * (i % 700), y = -9000 + 41.0 * (i / 9);
        const auto q = te().qui(x, y);
        if (q.fiume > 400) continue;
        const bool bagna = Teatro::riva(q, x, y) < 0 && Teatro::canale(q) < 1;
        (bagna ? acqua : asciutto)++;
        if (bagna) CHECK(te().terreno(x, y) == Terreno::acqua);
    }
    CHECK(acqua > 10);
    CHECK(asciutto > 10);
}

TEST_CASE("campagna: un quadro e sempre lo stesso, e nulla cresce in strada, in acqua o sui campi di volo") {
    const V3 posti[]{te().da_geo(45.6714, 11.9269), te().da_geo(45.6400, 12.0300), te().da_geo(45.7400, 12.2300), te().da_geo(45.8080, 12.0900)};
    std::size_t piante = 0, case_ = 0;
    for (const V3 c : posti)
        for (int j = -3; j <= 3; ++j)
            for (int i = -3; i <= 3; ++i) {
                const int qi = Campagna::quadro(c.x) + i, qj = Campagna::quadro(c.y) + j;
                const Quadro a = Campagna::genera(qi, qj), b = Campagna::genera(qi, qj);
                REQUIRE(a.piante.size() == b.piante.size());
                REQUIRE(a.case_.size() == b.case_.size());
                piante += a.piante.size(), case_ += a.case_.size();
                for (std::size_t k = 0; k < a.piante.size(); ++k) {
                    const auto& p = a.piante[k];
                    CHECK(norma(p.p - b.piante[k].p) == 0);
                    const auto q = te().qui(p.p.x, p.p.y);
                    CHECK(te().terreno(p.p.x, p.p.y) != Terreno::acqua);
                    if (p.tipo != Verde::siepe && p.tipo != Verde::vite) CHECK(q.strada > 2.0);
                }
                for (const auto& h : a.case_) CHECK(te().terreno(h.pos.x, h.pos.y) != Terreno::acqua);
            }
    CHECK(piante > 1500);
    CHECK(case_ > 60);
    for (const auto& f : te().campi) {
        if (f.x < te().ovest || f.x > te().est || f.y < te().sud || f.y > te().nord) continue;   // oltre il bordo della carta
        for (double r : {0.0, 150.0, 400.0})
            for (int k = 0; k < 8; ++k) {
                const Quadro a = Campagna::genera(Campagna::quadro(f.x + r * std::cos(k * 0.785)), Campagna::quadro(f.y + r * std::sin(k * 0.785)));
                for (const auto& p : a.piante)
                    if (const double d = std::hypot(p.p.x - f.x, p.p.y - f.y); d < 320) CHECK((d > 220 && p.h < 9.5));
                for (const auto& h : a.case_) CHECK(std::hypot(h.pos.x - f.x, h.pos.y - f.y) > 600);
            }
    }
}

TEST_CASE("campagna: le case stanno dove la terra le dipinge, e ogni paese ha il suo campanile") {
    int paesi = 0, torri = 0;
    for (const auto& p : te().paesi) {
        const Borgo b(p);
        int buone = 0, tutte = 0;
        for (int v = -2; v <= 2; ++v)
            for (int u = -2; u <= 2; ++u)
                for (int l = 0; l < 10; ++l) {
                    Cosa c;
                    if (!b.casa(b.iu + u, b.iv + v, l, c)) continue;
                    const auto d = b.dove(c.pos.x, c.pos.y);
                    ++tutte, buone += d.che == Borgo::Che::casa || d.che == Borgo::Che::rudere;
                }
        CAPTURE(p.nome);
        if (tutte > 10) {
            CHECK(buone == tutte);
            ++paesi;
        }
        Cosa t;
        torri += b.casa(b.iu, b.iv, 11, t) && t.tipo == Arredo::campanile && t.semi.z > 6;
    }
    CHECK(paesi > 20);
    CHECK(torri > paesi * 0.8);
}

TEST_CASE("campagna: dove si schiera qualcosa la terra e sgombra, il resto resta") {
    Campagna c;
    const V3 a = te().da_geo(45.6400, 12.0300), b = a + V3{300, 40, 0};
    std::size_t prima = 0, dopo = 0;
    auto conta = [&](std::size_t& n, bool vicino) {
        for (int i = Campagna::quadro(a.x) - 1; i <= Campagna::quadro(b.x) + 1; ++i)
            for (int j = Campagna::quadro(a.y) - 1; j <= Campagna::quadro(b.y) + 1; ++j)
                for (const auto& p : c.in(i, j).piante) {
                    const double k = std::clamp(punto(p.p - a, b - a) / punto(b - a, b - a), 0.0, 1.0);
                    const V3 r = p.p - (a + (b - a) * k);
                    if (vicino) CHECK(std::hypot(r.x, r.y) > 9.9);
                    ++n;
                }
    };
    conta(prima, false), c.sgombra(a, b, 10), conta(dopo, true);
    CHECK(dopo < prima);
    CHECK(dopo > prima / 2);
}

TEST_CASE("urti: un pioppo spezza l'ala, un muro ferma le pallottole, una bomba fa una rovina") {
    // un pioppo lungo una strada maestra
    Pianta pioppo;
    REQUIRE(cerca(te().da_geo(45.6800, 11.9500), 12, [&](const Quadro& q) {
        for (const auto& p : q.piante)
            if (p.tipo == Verde::pioppo && p.h > 12) return pioppo = p, true;
        return false;
    }));
    Scena s(3);
    s.ambienta(te());
    const double alto = pioppo.p.z + 0.5 * pioppo.h;
    s.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), {pioppo.p.x - 60, pioppo.p.y - 2.6, alto}, 0, 45);
    const int interi = s.corpi[0].pezzi_attivi();
    Automatico p;
    p.quota = alto, p.velocita = 45;
    s.avanza(1.6, [&](Scena& q) { q.corpi[0].comandi = p.comanda(q.corpi[0]); });
    CHECK(s.corpi[0].pezzi_attivi() < interi);
    CHECK((s.cronaca.contiene("pioppo") || s.cronaca.contiene("alberi")));

    // una casa in mezzo a un paese
    Cosa casa;
    const Borgo b(te().paesi[0]);
    bool trovata = false;
    for (int l = 0; l < 10 && !trovata; ++l)
        for (int u = -2; u <= 2 && !trovata; ++u) trovata = b.casa(b.iu + u, b.iv + 1, l, casa) && casa.tipo == Arredo::casa;
    REQUIRE(trovata);
    Scena z(4);
    z.ambienta(te());
    const V3 dentro = casa.pos + V3{0, 0, 1.4};
    z.campagna.in(Campagna::quadro(casa.pos.x), Campagna::quadro(casa.pos.y));
    z.metti(Velivolo::costruisci(leggi("hanriot_hd1"), 3), dentro + V3{0, 0, 60}, 0, 42);   // vicino a chi vola la campagna è pronta
    Traccia t;
    const V3 d = casa.fianco();
    t.c.p = dentro - d * (casa.raggio() + 3), t.c.v = d * 700.0, t.vita = 2, t.tiratore = 50;
    z.colpi.push_back(t);
    z.avanza(0.05);
    bool oltre = false;
    for (const auto& k : z.colpi) oltre |= k.tiratore == 50 && punto(k.c.p - dentro, d) > 0;
    CHECK_FALSE(oltre);
    z.corpi[0].pos.z += 400;
    z.granata(casa.pos + casa.asse() * (casa.semi.x + 1.0), 6);
    z.avanza(0.1);
    CHECK(z.cronaca.contiene("una casa crolla sotto le bombe"));
}

TEST_CASE("pallone: le ordinarie fanno buchi, le incendiarie lo bruciano, e l'osservatore si salva col paracadute") {
    int accesi[2]{};
    for (int inc = 0; inc < 2; ++inc)
        for (std::uint64_t k = 1; k <= 6; ++k) {
            Scena s(k);
            s.metti_pallone(Pallone::alza_a(Pallone::Tipo::drachen, false, {0, 0, 0}, 700, k));
            s.avanza(1);
            auto& p = s.palloni[0];
            for (int i = 0; i < 90 && p.vivo(); ++i) {
                Traccia t;
                const V3 m = p.mondo({0.15 * (i % 11) - 0.8, 0, 0.1 * (i % 7)});
                t.c.p = m + V3{0, -40, 0}, t.c.v = {0, 700, 0}, t.vita = 1, t.tiratore = 1, t.c.tipo = inc ? Munizione::incendiaria : Munizione::ordinaria;
                s.colpi.push_back(t), s.avanza(0.11);
            }
            CHECK(p.fori > 0);
            accesi[inc] += p.fuoco > 0 || p.bruciato > 0;
            if (!p.vivo() && k == 1) {
                s.avanza(150);
                CHECK(p.giu);
                CHECK(p.dove == Pallone::Uomo_::a_terra);
            }
        }
    CHECK(accesi[0] == 0);
    CHECK(accesi[1] >= 5);
}

TEST_CASE("ponte: una bomba porta via le campate che tocca, le altre restano") {
    Scena s(2);
    s.metti_ponte(Ponte::getta({-60, 0, 0}, {60, 0, 0}, false));
    const int campate = static_cast<int>(s.ponti[0].c.size());
    s.granata({1, 0.5, 0}, 5);
    s.avanza(0.2);
    CHECK(s.ponti[0].rotte() >= 1);
    CHECK(s.ponti[0].rotte() < campate / 2);
    CHECK(s.cronaca.contiene("il ponte è interrotto"));
    CHECK(s.ponti[0].sopra({-50, 0, 1}));
    const int prima = s.ponti[0].rotte();
    s.granata({0, 40, 0}, 5);
    s.avanza(0.2);
    CHECK(s.ponti[0].rotte() == prima);                   // in acqua a quaranta metri: solo spruzzi
}

TEST_CASE("missione: il SAML torna con le sue lastre, e il rapporto lo racconta") {
    const Finita f = vola(Compito::fotografie, 2, 0, 1);
    CHECK(f.e.compiuto);
    CHECK(f.e.rientrato);
    CHECK_FALSE(f.e.perso);
    CHECK(f.e.titolo == "MISSIONE COMPIUTA");
    CHECK(f.m.lastre.size() >= S(Sortita::BASTANO));
    for (const auto& l : f.m.lastre) CHECK(l.buona());                   // l'osservatore scatta solo quando viene bene
    CHECK(f.m.compiuta);
    CHECK(f.m.tappe.size() >= 2);
}

TEST_CASE("missione: il Brandenburg spezza la passerella, due volte allo stesso modo") {
    const Finita a = vola(Compito::ponte, 3, 0, 2), b = vola(Compito::ponte, 3, 0, 2);
    CHECK(a.e.compiuto);
    CHECK(a.m.righe.size() >= 1);
    CHECK(a.t == b.t);
    CHECK(a.eventi == b.eventi);
    CHECK(norma(a.dove - b.dove) == 0);
}

TEST_CASE("bombardamento: il bersaglio è una cosa che quel giorno sta davvero dietro la linea, e cambia da un ordine all'altro") {
    std::array<int, 5> tipi{};
    int notti = 0;
    for (int a : {2, 3})
        for (std::uint64_t s = 1; s <= 12; ++s) {
            CAPTURE(a);
            CAPTURE(s);
            const Ordine o = Ordine::scrivi(Compito::bombardamento, a, DEL_GIORNO, 1, false, s);
            const V3 mezzo = (o.meta + o.meta_b) * 0.5;
            const Retrovia* r = nullptr;
            const auto tutte = retrovie_del(te(), o.giorno);
            for (const auto& q : tutte) if (norma(q.p - mezzo) < 3) r = &q;
            REQUIRE(r != nullptr);
            CHECK_FALSE(r->finta);
            CHECK(r->nostra != aereo_nostro(a));
            ++tipi[static_cast<std::size_t>(r->tipo)], notti += o.al_buio();
        }
    CHECK(std::count_if(tipi.begin(), tipi.end(), [](int n) { return n > 0; }) >= 4);
    CHECK(notti >= 8);
    CHECK(notti <= 16);
    CHECK_FALSE(adatto(Compito::bombardamento, 0));
}

TEST_CASE("bombardamento: una passata dell'automatico, e il conto di quel che è andato in pezzi") {
    const Finita a = vola(Compito::bombardamento, 2, 0, 1), b = vola(Compito::bombardamento, 2, 0, 1);
    CHECK(a.e.compiuto);
    REQUIRE_FALSE(a.m.righe.empty());
    CHECK(a.m.righe.front().find("Fuori uso") != std::string::npos);
    CHECK(a.eventi == b.eventi);
    CHECK(norma(a.dove - b.dove) == 0);
}

TEST_CASE("senza motore: ci si sceglie un campo, ci si arriva in asse e con le ali pari") {
    const std::pair<const char*, const char*> chi[]{{"hanriot_hd1", "Istrana"}, {"saml_s2", "Istrana"}, {"sia7b", "Istrana"}, {"sp3", "S. Pietro in Gu"}, {"nieuport27", "S. Luca"}, {"bristol_f2b", "Villaverla"}, {"albatros_d3_oef153", "Ghirano"}, {"brandenburg_c1", "Ghirano"}, {"brandenburg_c1_notte", "La Comina"}, {"aviatik_d1", "S. Fior"}, {"ufag_c1", "Gajarine"}, {"phonix_c1", "Godega"}, {"spad7", "Marcon"}, {"spad13", "Quinto di Treviso"}, {"phonix_d1", "S. Pietro in Campo"}, {"sopwith_camel", "Grossa"}, {"pomilio_pe", "Marcon"}, {"re8", "Istrana"}, {"sva5", "S. Pelagio"}, {"albatros_d5", "S. Fior"}, {"dfw_c5", "Motta di Livenza"}};
    int quante = 0, storte = 0, lunghe = 0;        // su settantadue planate, sei finiscono storte (tre su trentasei) o con un'ala negli alberi: l'autopilota smaltisce quota fino all'ultimo
    for (const auto& c : chi)
        for (int k = 0; k < 3; ++k) {
            const std::string aereo = c.first, casa = c.second;
            CAPTURE(aereo);
            CAPTURE(k);
            Scena z(1);
            z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
            const Base* b = nullptr;
            for (const auto& q : z.basi) if (q.campo->nome == casa) b = &q;
            REQUIRE(b != nullptr);
            const double g = 1.1 + 2.1 * k;
            z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + aereo + ".toml"), 1), {b->campo->x + 4200 * std::cos(g), b->campo->y + 4200 * std::sin(g), 520 + std::max(b->quota, quota_vera(b->campo->x + 4200 * std::cos(g), b->campo->y + 4200 * std::sin(g)))}, g + 2, 36);
            auto& v = z.corpi[0];
            v.motore.grippato = true, v.motore.giri = 0;
            Automatico au;
            double piega = 9, vz = -99;
            while (z.t < 420 && !(v.a_terra && v.velocita < 0.5)) {
                if (!v.a_terra && piega > 8) vz = v.vel.z;
                z.avanza(1 / 60.0, [&](Scena& x) { v.comandi = au.plana(v, x, b); });
                if (v.a_terra && piega > 8) piega = std::abs(assetto_di(v.q).rollio);
            }
            const auto& f = au.campo_scelto();
            CHECK(v.velocita < 0.5);
            CHECK(v.pilota.vivo);
            CHECK(f.finale);
            CHECK(f.voto > -20);
            CHECK(std::abs(punto(v.pos - f.p, V3{-f.av.y, f.av.x, 0})) < 160);
            const double oltre = std::abs(punto(v.pos - f.p, f.av));
            CHECK(oltre < 700);
            lunghe += oltre > 520;                                    // in valle il campo pende, e in discesa si corre di più
            if (piega >= 0.4 || vz <= -3.6) MESSAGE("storta: ", aereo, " ", k, " piega ", piega, " scende ", vz);
            ++quante, storte += piega >= 0.4 || vz <= -3.6;
        }
    CAPTURE(quante);
    CHECK(lunghe <= 1);              // l'Albatros D.V plana più di quanto il pilota creda: una volta su tre finisce sessanta metri oltre il prato
    CHECK(storte <= 5);              // una su dodici, com'era sulla pianura piatta: con quarantacinque planate se ne aspettano fra due e sei
}

TEST_CASE("rientro: con mezza ala senza tela si arriva veloci, si tiene la coda alta e ci si ferma interi") {
    const std::pair<const char*, const char*> chi[]{{"hanriot_hd1", "Istrana"}, {"saml_s2", "Istrana"}, {"sia7b", "Istrana"}, {"sp3", "S. Pietro in Gu"}, {"nieuport27", "S. Luca"}, {"bristol_f2b", "Villaverla"}, {"albatros_d3_oef153", "Ghirano"}, {"brandenburg_c1", "Ghirano"}, {"brandenburg_c1_notte", "La Comina"}, {"aviatik_d1", "S. Fior"}, {"ufag_c1", "Gajarine"}, {"phonix_c1", "Godega"}, {"spad7", "Marcon"}, {"spad13", "Quinto di Treviso"}, {"phonix_d1", "S. Pietro in Campo"}, {"sopwith_camel", "Grossa"}, {"pomilio_pe", "Marcon"}, {"re8", "Istrana"}, {"sva5", "S. Pelagio"}, {"albatros_d5", "S. Fior"}, {"dfw_c5", "Motta di Livenza"}};
    for (const auto& c : chi)
        for (const int lato : {1, -1}) {
            const std::string aereo = c.first, casa = c.second;
            CAPTURE(aereo);
            CAPTURE(lato);
            Scena z(1);
            z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
            const Base* b = nullptr;
            for (const auto& q : z.basi) if (q.campo->nome == casa) b = &q;
            REQUIRE(b != nullptr);
            const V3 p = b->mondo(-690, 520);
            z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + aereo + ".toml"), 1), {p.x, p.y, z.terra(p.x, p.y) + 197}, b->prua() + PI, 40);
            auto& v = z.corpi[0];
            for (auto& q : v.parti)
                if (q.tipo == Tipo::ala && q.lato == lato && q.nome.find("superiore") != std::string::npos) q.tela = q.nome.find("interna") != std::string::npos ? 0.9 : q.nome.find("esterna") != std::string::npos ? 0.72 : 0.25;
            const int interi = v.pezzi_attivi();
            Automatico au;
            while (z.t < 300 && !(v.a_terra && v.velocita < 0.5)) z.avanza(1 / 60.0, [&](Scena&) { v.comandi = au.rientra(v, *b); });
            CHECK(v.a_terra);
            CHECK(v.velocita < 1);
            CHECK(interi - v.pezzi_attivi() <= 1);
        }
}

TEST_CASE("rientro: aerei sani posano piano, e l'ultima raffica di una nube non li accompagna fino a terra") {
    const std::pair<const char*, const char*> chi[]{{"hanriot_hd1", "S. Luca"}, {"saml_s2", "S. Luca"}, {"sia7b", "Istrana"}, {"sp3", "S. Pietro in Gu"}, {"nieuport27", "S. Luca"}, {"bristol_f2b", "Villaverla"}, {"albatros_d3_oef153", "Ghirano"}, {"brandenburg_c1", "Motta di Livenza"}, {"brandenburg_c1_notte", "La Comina"}, {"aviatik_d1", "S. Fior"}, {"ufag_c1", "Gajarine"}, {"phonix_c1", "Godega"}, {"spad7", "Marcon"}, {"spad13", "Quinto di Treviso"}, {"phonix_d1", "S. Pietro in Campo"}, {"sopwith_camel", "Grossa"}, {"pomilio_pe", "Marcon"}, {"re8", "Istrana"}, {"sva5", "S. Pelagio"}, {"albatros_d5", "S. Fior"}, {"dfw_c5", "Motta di Livenza"}};
    for (const auto& c : chi) {
        const std::string aereo = c.first, casa = c.second;
        CAPTURE(aereo);
        Scena z(1);
        z.ambienta(Teatro::piave()), z.tempo_che_fa(Meteo::sereno());
        const Base* b = nullptr;
        for (const auto& q : z.basi) if (q.campo->nome == casa) b = &q;
        REQUIRE(b != nullptr);
        const V3 p = b->mondo(-690, 520);
        z.metti(Velivolo::costruisci(Scheda::carica(std::string(KOTS_DATI "/aerei/") + aereo + ".toml"), 1), {p.x, p.y, z.terra(p.x, p.y) + 195}, b->prua() + PI, 40);
        auto& v = z.corpi[0];
        v.raffica.u = {-0.9, -2.0, -3.2};                 // com'era uscendo da un cumulo
        const int interi = v.pezzi_attivi();
        Automatico au;
        double scende = 0, tocca = -1;
        while (z.t < 320 && !(v.a_terra && v.velocita < 0.5)) {
            z.avanza(1 / 60.0, [&](Scena&) { v.comandi = au.rientra(v, *b); });
            if (tocca < 0 && v.a_terra) tocca = scende;
            scende = -v.vel.z;
        }
        CHECK(norma(v.raffica.u) < 0.01);
        CHECK(tocca >= 0);
        CHECK(tocca < 1.6);
        CHECK(v.pezzi_attivi() == interi);
    }
}

TEST_CASE("missione: il volo salvato si rilegge con l'ordine, le tappe e l'esito") {
    Volo v(2);
    v.sortita(Ordine::scrivi(Compito::fotografie, 2, 0, 0, false, 1));
    v.automatico();
    Tasti t;
    for (int i = 0; i < 8 * 60; ++i) v.avanza(1 / 60.0, t);
    const auto r = v.rapporto();
    const Registro& g = r->registro();
    REQUIRE(g.missione.c_e());
    const std::string f = (std::filesystem::temp_directory_path() / ("kots_sortita_" + std::to_string(std::hash<const void*>{}(&g)) + ".volo")).string();
    REQUIRE(g.salva(f));
    const Registro l = Registro::leggi(f);
    std::filesystem::remove(f);
    CHECK(l.missione.titolo == g.missione.titolo);
    CHECK(l.missione.reparto == g.missione.reparto);
    CHECK(l.missione.ordine == g.missione.ordine);
    REQUIRE(l.missione.tappe.size() == g.missione.tappe.size());
    for (std::size_t i = 0; i < l.missione.tappe.size(); ++i) CHECK(l.missione.tappe[i].nome == g.missione.tappe[i].nome);
    CHECK(norma(l.missione.casa - g.missione.casa) < 0.01);
}

TEST_CASE("registro: partendo dal prato si segna il decollo, e nessun atterraggio prima di aver volato") {
    Volo v(0);
    v.sortita(Ordine::scrivi(Compito::caccia, 0, 0, 0, true, 3));
    v.automatico();
    Tasti t;
    double staccato = -1;
    for (int i = 0; i < 150 * 60 && (staccato < 0 || v.scena().t < staccato + 8); ++i) {
        v.avanza(1 / 60.0, t);
        if (staccato < 0 && !v.mio().a_terra && v.mio().pos.z > 8) staccato = v.scena().t;
    }
    REQUIRE(staccato > 0);
    const auto r = v.rapporto();
    const auto& m = r->registro().momenti;
    REQUIRE(m.size() >= 2);
    CHECK(m[0].titolo == "Sul prato");
    CHECK(std::count_if(m.begin(), m.end(), [](const Momento& q) { return q.titolo == "Decollo"; }) == 1);
    CHECK(std::none_of(m.begin(), m.end(), [](const Momento& q) { return q.azione == Azione::atterraggio; }));
}

TEST_CASE("ufficio: il foglio si batte da se, e ogni aereo mostra solo i suoi compiti") {
    Ordini u(3);
    Tela t;
    for (int a = 0; a < AEREI_IN_VOLO; ++a) {
        const Compito c = aereo_delle_spie(a) ? Compito::agente : adatto(Compito::sommergibile, a) ? Compito::sommergibile : aereo_grande(a) || aereo_notturno(a) ? Compito::bombardamento : aereo_biposto(a) || aereo_solitario(a) ? Compito::fotografie : Compito::caccia;
        u.imposta(a, c, 0, 1, true, 2);
        CHECK(u.ordine().aereo == a);
        u.scegli(Ordini::compito, 1);
        CHECK(adatto(u.ordine().compito, a));
        u.scegli(Ordini::compito, -1);
        CHECK(u.ordine().compito == c);
        u.disegna(t);
        const std::vector<std::uint8_t> prima(t.dati(), t.dati() + 960 * 540);
        for (int i = 0; i < 90; ++i) u.avanza(1 / 60.0);
        u.disegna(t);
        CHECK_FALSE(std::equal(prima.begin(), prima.end(), t.dati()));   // altre righe battute
    }
}

TEST_CASE("ufficio: l'ordine sta sempre sopra la firma del comandante, qualunque compito e tempo") {
    Ordini u(3);
    int peggio = 1000;
    std::string quale;
    for (int a = 0; a < AEREI_IN_VOLO; ++a)
        for (int c = 0; c < COMPITI; ++c) {
            if (!adatto(static_cast<Compito>(c), a)) continue;
            for (int g : {giorno_di(1917, 12, 26), giorno_di(1918, 6, 18), giorno_di(1918, 11, 1)}) for (std::uint64_t seme : {2, 7}) {
                u.imposta(a, static_cast<Compito>(c), DEL_GIORNO, 2, true, seme, g);
                if (u.spazio() < peggio) peggio = u.spazio(), quale = std::to_string(a) + " " + titolo_di(u.ordine()) + ", " + u.ordine().data;
            }
        }
    INFO("il più stretto: aereo ", quale);
    CHECK(peggio >= 0);
}

TEST_CASE("ordini: l'Aviatik parte da S. Fior con la Flik 74/J, e non prima del 23 gennaio 1918") {
    const Ordine o = Ordine::scrivi(Compito::caccia, 6, 0, 1, true, 5, giorno_di(1917, 12, 1), 10);
    CHECK(o.giorno >= giorno_di(1918, 1, 23));
    CHECK(std::string(casa_di(6)) == "S. Fior");
    CHECK_FALSE(aereo_nostro(6));
    CHECK_FALSE(aereo_biposto(6));
}
