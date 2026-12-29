// La carriera: chi gioca è una persona dell'albo, e quello che è successo resta scritto. E la pattuglia: chi sta al suo posto, chi vede gli ordini.
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>

#include "../app/carriera.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/obiettivi.hpp"

using namespace kots;
using C = Cenno::Che;

namespace {
std::string foglio(const char* n) { return (std::filesystem::temp_directory_path() / (std::string("rame_carriera_") + n + ".txt")).string(); }
Carriera::Anagrafe chi(Bandiera p, const char* sigla, bool uff, int g = giorno_di(1918, 3, 20)) {
    Carriera::Anagrafe a;
    a.nome = "Prova Prova", a.dove = "Vercelli", a.prima = "bersaglieri", a.parte = p, a.ufficiale = uff, a.reparto = Schieramento::piave().reparto(sigla), a.giorno = g, a.seme = 77;
    return a;
}
// Un volo raccontato, senza volarlo
std::vector<Lettera> vola(Carriera& c, int vinte = 0, bool compiuto = true, std::vector<Cenno> altro = {}) {
    Volata v;
    v.giorno = c.giorno(), v.ora = c.ora() + 0.5, v.minuti = 70, v.compito = 0, v.aereo = std::max(0, c.aereo()), v.reparto = c.voi().reparto, v.incarico = static_cast<int>(c.incarico()), v.posto = 1, v.altri = 2;
    v.compiuto = compiuto, v.rientrato = true, v.stretto = 0.9, v.titolo = "Caccia", v.luogo = "il Montello", v.con = "Rossi", v.km = 120, v.quota = 2400, v.sparati = 90, v.a_segno = 9;
    Intervento i;
    i.giorno = v.giorno, i.ora = v.ora, i.voci = {{C::volo, c.id(), v.reparto, 70, {}, 0}};
    for (int k = 0; k < vinte; ++k) i.voci.push_back({C::abbatte, c.id(), -1, 1, {9000, 3000, 0}, 30});
    for (auto& q : altro) i.voci.push_back(q);
    return c.segna(v, i, 1.2);
}
bool uguali(const Carriera& a, const Carriera& b) {
    const Persona &p = a.voi(), &q = b.voi();
    return p.grado == q.grado && p.stato == q.stato && p.reparto == q.reparto && p.medaglie == q.medaglie && p.incarico == q.incarico && p.vittorie() == q.vittorie() && p.conto.voli == q.conto.voli && p.vita.size() == q.vita.size() && a.giorno() == b.giorno() && std::abs(a.ora() - b.ora()) < 0.002 && std::abs(a.punti() - b.punti()) < 0.05 &&
           a.posta().size() == b.posta().size() && a.libretto().size() == b.libretto().size() && a.fine() == b.fine() && a.segno() == b.segno() && a.aperte().size() == b.aperte().size();
}
}  // namespace

TEST_CASE("carriera: ci si presenta, si vola, e il file riletto racconta la stessa vita") {
    const std::string f = foglio("vita");
    std::filesystem::remove(f);
    auto c = Carriera::crea(f, chi(Bandiera::italiana, "78a", true));
    REQUIRE(c);
    CHECK(c->voi().nome == "Prova Prova");
    CHECK(c->voi().titolo() == "aspirante");
    CHECK(c->incarico() == Incarico::gregario);
    CHECK(c->posta().size() == 1);
    CHECK(c->fronte().capo(c->voi().reparto)->id != c->id());        // l'ultimo arrivato non comanda
    int promozioni = 0, medaglie = 0, incarichi = 0;
    for (int k = 0; k < 40 && c->fine() == Carriera::Fine::no; ++k) {
        if (c->in_servizio()) for (const auto& l : vola(*c, k % 4 == 1)) medaglie += l.che == Lettera::Che::medaglia, incarichi += l.che == Lettera::Che::incarico, promozioni += l.che == Lettera::Che::promozione;
        for (const auto& l : c->riposa(3)) medaglie += l.che == Lettera::Che::medaglia, incarichi += l.che == Lettera::Che::incarico, promozioni += l.che == Lettera::Che::promozione;
        for (const auto* p : c->aperte()) { c->rispondi(p->numero, true); break; }
    }
    CHECK(promozioni >= 2);
    CHECK(medaglie >= 3);
    CHECK(incarichi >= 2);
    CHECK(c->voi().grado >= 8);
    CHECK(c->incarico() >= Incarico::capopattuglia);
    CHECK(c->voi().vittorie() >= 5);
    c->dipingi("stella:rosso:bianco:-:-");
    const auto d = Carriera::leggi(f);
    REQUIRE(d);
    CHECK(c->voi().vita.size() == d->voi().vita.size());
    CHECK(c->ora() == doctest::Approx(d->ora()).epsilon(0.001));
    CHECK(c->punti() == doctest::Approx(d->punti()));
    CHECK(c->aperte().size() == d->aperte().size());
    CHECK(c->posta().size() == d->posta().size());
    CHECK(c->voi().stato == d->voi().stato);
    CHECK(c->voi().conto.voli == d->voi().conto.voli);
    CHECK(c->voi().grado == d->voi().grado);
    CHECK(uguali(*c, *d));
    CHECK(d->conti().voli == static_cast<int>(c->libretto().size()));
    CHECK(d->conti().riconosciute == c->voi().vittorie());
    // un file rovinato in mezzo non ferma il resto
    std::ofstream(f, std::ios::app) << "VOLO non è un volo\nPOSTA 3\nORA pippo\nPROPOSTA\nzz 1 2 3\n";
    const auto e = Carriera::leggi(f);
    REQUIRE(e);
    CHECK(uguali(*c, *e));
    std::filesystem::remove(f);
    CHECK(!Carriera::leggi(f));
}

TEST_CASE("carriera: appena aperta e subito chiusa, si riapre allo stesso reparto") {
    const std::string f = (std::filesystem::temp_directory_path() / "carriera_appena_nata.txt").string();
    for (const char* sigla : {"70a", "78a"}) {
        std::filesystem::remove(f);
        const auto c = Carriera::crea(f, chi(Bandiera::italiana, sigla, true, giorno_di(1918, 3, 1)));
        const auto d = Carriera::leggi(f);
        REQUIRE(d);
        CHECK(d->reparto().sigla == sigla);
        CHECK(d->voi().stato == c->voi().stato);
        CHECK(d->in_servizio());
        CHECK(d->ora() == doctest::Approx(c->ora()));
        std::filesystem::remove(f);
    }
}

TEST_CASE("carriera: fra truppa e ufficiali c'è un muro, e ognuno ha le medaglie della sua parte") {
    for (const auto& [p, sigla, tetto] : {std::tuple{Bandiera::italiana, "78a", 5}, std::tuple{Bandiera::austriaca, "51J", 4}}) {
        auto c = Carriera::crea("", chi(p, sigla, false, giorno_di(1917, 12, 1)));
        for (int k = 0; k < 90 && c->fine() == Carriera::Fine::no; ++k) {
            if (c->in_servizio()) vola(*c, k % 3 == 0);
            c->riposa(3);
        }
        CAPTURE(c->voi().titolo());
        CHECK(c->voi().grado == tetto);
        CHECK(c->incarico() == Incarico::capopattuglia);             // una Kette la guidava anche un Offiziersstellvertreter; una squadriglia no
        CHECK(c->voi().medaglie.size() > 20);
        if (p == Bandiera::austriaca) CHECK(c->assegno() == doctest::Approx(52.5));      // le tre medaglie al valore con l'assegno
    }
    auto b = Carriera::crea("", chi(Bandiera::britannica, "28", false));
    CHECK(b->voi().titolo() == "2nd Lieutenant");
    CHECK(b->aereo() == 10);
}

TEST_CASE("carriera: ferite, prigionia, morte, e il destino che si è scelto") {
    for (const bool clemente : {true, false}) {
        auto a = chi(Bandiera::italiana, "78a", true);
        a.clemente = clemente;
        auto c = Carriera::crea("", a);
        vola(*c, 0, false, {{C::ferito, c->id(), -1, 20, {5000, 2000, 0}, 40}});
        CHECK(c->voi().stato == Stato::ferito);
        CHECK(c->ordini().empty());
        CHECK(c->niente().find("ospedale") != std::string::npos);
        const int g = c->giorno();
        while (!c->in_servizio()) c->riposa(30);
        CHECK(c->giorno() >= g + 19);
        CHECK(c->giorno() <= g + 21);
        vola(*c, 0, false, {{C::cade, c->id(), -1, 0, {15000, 6000, 0}, 40}});
        if (clemente) CHECK(c->voi().stato == Stato::ferito);
        else {
            CHECK(c->fine() == Carriera::Fine::caduto);
            CHECK(!c->epilogo().righe.empty());
            const int fermo = c->giorno();
            CHECK(c->riposa(10).empty());
            CHECK(c->giorno() == fermo);
        }
    }
}

TEST_CASE("carriera: gli ordini del giorno crescono con l'incarico, e il campo c'è sempre") {
    int visti = 0;
    std::set<int> compiti;
    for (const auto& [p, sigla] : {std::pair{Bandiera::italiana, "78a"}, std::pair{Bandiera::italiana, "91a"}, std::pair{Bandiera::italiana, "115a"}, std::pair{Bandiera::austriaca, "41J"}, std::pair{Bandiera::austriaca, "4D"}, std::pair{Bandiera::britannica, "66"}, std::pair{Bandiera::italiana, "7C"}}) {
        auto c = Carriera::crea("", chi(p, sigla, true));
        CAPTURE(std::string(sigla));
        for (int k = 0; k < 14; ++k) {
            const auto fogli = c->ordini();
            CHECK(fogli.size() <= 1);
            CHECK(fogli.empty() == !c->niente().empty());
            for (const auto& q : fogli) {
                ++visti, compiti.insert(static_cast<int>(q.o.compito));
                CHECK(q.o.giorno == c->giorno());
                CHECK(q.o.aereo == c->aereo());
                CHECK(q.o.solare() > c->ora() - 0.01);
                CHECK(adatto(q.o.compito, q.o.aereo));
                CHECK(std::any_of(Teatro::piave().campi.begin(), Teatro::piave().campi.end(), [&](const auto& x) { return x.nome == q.o.casa && x.nostro == alleata(p); }));
                CHECK(!q.o.testo.empty());
                if (!aereo_biposto(c->aereo()) && q.o.pattuglia.altri) CHECK(q.o.pattuglia.posto == Pattuglia::Posto::gregario);
                for (int id : q.o.pattuglia.chi) CHECK(c->fronte().persona(id)->reparto == c->voi().reparto);
            }
            c->domani();
        }
    }
    CHECK(visti > 50);
    CHECK(compiti.size() >= 6);
    for (Bandiera p : {Bandiera::italiana, Bandiera::britannica, Bandiera::austriaca}) CHECK(Carriera::reparti_aperti(p, giorno_di(1918, 6, 15)).size() >= (p == Bandiera::britannica ? 2u : 8u));
}

TEST_CASE("carriera: si arriva in fondo alla guerra, e l'elenco del 1919 non regala niente") {
    auto c = Carriera::crea("", chi(Bandiera::italiana, "70a", true, giorno_di(1918, 9, 1)));
    for (int k = 0; k < 6; ++k) vola(*c, 1), c->riposa(2);
    while (c->fine() == Carriera::Fine::no) c->riposa(30);
    CHECK(c->fine() == Carriera::Fine::pace);
    const auto e = c->epilogo();
    CHECK(e.riconosciute == 6);
    CHECK(e.confermate <= 6);
    CHECK(!e.righe.empty());
}

TEST_CASE("pattuglia: ogni formazione ha i suoi posti, e nessuno sta addosso a un altro") {
    for (int s = 0; s < SCHIERE; ++s)
        for (int i = 0; i < 6; ++i)
            for (int j = i + 1; j < 6; ++j) CHECK(norma(posto_in(static_cast<Schiera>(s), i) - posto_in(static_cast<Schiera>(s), j)) > 45);
}

TEST_CASE("pattuglia: col capo davanti si resta al proprio posto, e chi comanda è visto da chi è vicino") {
    const int g = giorno_di(1918, 6, 18);
    Provenienza p{"S. Luca", "78ª Squadriglia", Schieramento::piave().reparto("78a")};
    for (const auto posto : {Pattuglia::Posto::gregario, Pattuglia::Posto::capo}) {
        Fronte fr(1918);
        Ordine o = Ordine::scrivi(Compito::caccia, 0, DEL_GIORNO, 0, false, 5, g, 9, CARICO_DEL_COMANDO, &p);
        o.pattuglia.posto = posto, o.pattuglia.altri = 3;
        fr.porta(g, o.solare());
        Sortita s(o);
        s.fronte = &fr;
        auto z = s.apri();
        REQUIRE(s.compagni(*z).size() == 3);
        CHECK((s.capo_pattuglia() >= 0) == (posto == Pattuglia::Posto::gregario));
        double vicini = 0, tutti = 0;
        for (double t = 0; t < 75; t += 1 / 60.0) {
            z->avanza(1 / 60.0, [&](Scena& q) { q.corpi[0].comandi = s.da_solo(q); s.comanda(q); });
            s.passo(*z, 1 / 60.0);
            for (const auto& k : s.compagni(*z)) tutti += 1, vicini += norma(z->corpi[static_cast<std::size_t>(k.corpo)].pos - z->corpi[0].pos) < 330;
        }
        CAPTURE(static_cast<int>(posto));
        CHECK(vicini / tutti > 0.8);
        if (posto == Pattuglia::Posto::gregario) {
            CHECK(s.condotta().stretto() > 0.8);
            CHECK(s.segnala(*z, Segnale::attaccate).find("comanda chi sta davanti") != std::string::npos);
            s.segnala(*z, Segnale::nemici);
            CHECK(s.condotta().falsi == 1);              // non c'era nessuno
        } else {
            const std::string r = s.segnala(*z, Segnale::seguitemi, Schiera::scala_destra);
            CAPTURE(r);
            CHECK(s.schiera() == Schiera::scala_destra);
            for (int volte = 0; volte < 5; ++volte) z->t += 2, s.segnala(*z, Segnale::seguitemi, Schiera::scala_destra);
            for (const auto& k : s.compagni(*z)) CHECK(k.ordine == Segnale::seguitemi);       // qualcuno può non guardare la prima volta; a insistere vedono tutti
        }
    }
}

TEST_CASE("obiettivi: si contano, si annunciano una volta sola, e il libro riletto è lo stesso") {
    std::set<std::string> chiavi, nomi;
    for (const auto& o : Obiettivi::tutti()) {
        CAPTURE(std::string(o.chiave));
        CHECK(chiavi.insert(o.chiave).second);
        CHECK(nomi.insert(o.nome).second);
        CHECK(o.quanto > 0);
        CHECK(o.gruppo < static_cast<int>(Obiettivi::gruppi().size()));
    }
    CHECK(chiavi.size() >= 75);
    const std::string f = foglio("obiettivi");
    std::filesystem::remove(f);
    Obiettivi o = Obiettivi::leggi(f);
    Volata v;
    v.giorno = giorno_di(1918, 6, 18), v.ora = 9, v.minuti = 70, v.compito = 0, v.aereo = 0, v.compiuto = v.rientrato = true, v.chieste = 2, v.riconosciute = 1, v.sparati = 100, v.a_segno = 25, v.km = 130, v.carico = 4;
    o.comincia(), o.chiudi(v);
    auto ha = [](const Obiettivi& q, const char* k) { for (int i = 0; i < static_cast<int>(q.tutti().size()); ++i) if (std::string(k) == q.tutti()[static_cast<std::size_t>(i)].chiave) return q.preso(i); return false; };
    CHECK(ha(o, "primo_volo")); CHECK(ha(o, "vittoria_1")); CHECK(ha(o, "a0")); CHECK(ha(o, "mira")); CHECK(!ha(o, "vittoria_5")); CHECK(!ha(o, "notte_1"));
    const std::size_t n = o.nuovi.size();
    CHECK(n == static_cast<std::size_t>(o.quanti()));
    o.comincia(), o.chiudi(v);
    CHECK(o.conto("vinte") == 4);
    CHECK(o.conto("serie") == 2);
    v.compiuto = false, o.comincia(), o.chiudi(v);
    CHECK(o.conto("serie") == 2);
    CHECK(o.conto("serie_ora") == 0);
    auto c = Carriera::crea("", chi(Bandiera::italiana, "78a", true));
    o.carriera(*c), o.carriera(*c);
    CHECK(o.conto("carriere") == 1);
    CHECK(o.nuovi.size() == static_cast<std::size_t>(o.quanti()));
    const Obiettivi q = Obiettivi::leggi(f);
    CHECK(q.quanti() == o.quanti());
    CHECK(q.nuovi.empty());
    for (const auto& x : Obiettivi::tutti()) CHECK(q.conto(x.conta) == doctest::Approx(o.conto(x.conta)));
    std::filesystem::remove(f);
}

TEST_CASE("carriera: la scrivania si usa coi tasti, dal modulo bianco al foglio firmato, e ogni pagina si disegna") {
    const auto dir = std::filesystem::temp_directory_path() / "rame_scrivania";
    std::filesystem::remove_all(dir), std::filesystem::create_directories(dir / "carriera");
    Obiettivi ob = Obiettivi::leggi("");
    Tela t;
    using T = Scrivania::Tasto;
    {
        Scrivania s(ob, dir.string() + "/");
        s.premi(T::apri);
        REQUIRE(s.scrive());
        for (int i = 0; i < 30; ++i) s.premi(T::cancella);
        for (const char* l : {"p", "i", "a", " ", "ò"}) s.scrivi(l);
        for (int i = 0; i < 7; ++i) s.disegna(t), s.premi(T::giu);
        s.premi(T::apri);          // Invio firma da qualunque riga, come dice il foglio
        REQUIRE(s.carriera());
        CHECK(s.carriera()->voi().nome == "Pia ò");
        for (int f = 0; f < Scrivania::FOGLI; ++f) s.vai(static_cast<Scrivania::Foglio>(f)), s.avanza(0.2), s.avanza(0.2), s.disegna(t);
        s.vai(Scrivania::oggi);
        CHECK(s.premi(T::apri) == Scrivania::Fa::vola);
        CHECK(s.ordine().reparto_n == s.carriera()->voi().reparto);
        s.vai(Scrivania::aereo);
        s.premi(T::dopo), s.premi(T::apri);
        CHECK(s.carriera()->segno().empty());          // un novellino non dipinge niente
    }
    Scrivania s(ob, dir.string() + "/");
    s.premi(T::cancella);
    CHECK(std::filesystem::exists(dir / "carriera/1.txt"));       // la prima volta chiede
    s.premi(T::cancella);
    CHECK_FALSE(std::filesystem::exists(dir / "carriera/1.txt"));
    CHECK(std::filesystem::exists(dir / "carriera/archivio_1.txt"));
    std::filesystem::remove_all(dir);
}

TEST_CASE("carriera: il comandante si scrive l'ordine, e il lavoro sta davanti al campo") {
    auto c = Carriera::crea("", chi(Bandiera::italiana, "78a", true));
    REQUIRE(c);
    for (Compito k : {Compito::caccia, Compito::scorta}) {
        const auto q = c->foglio(k, 10.0, 1, 42);
        CHECK(q.o.compito == k);
        CHECK(q.o.reparto_n == c->voi().reparto);
        CHECK(std::abs(q.o.solare() - 10.0) < 1.5);
    }
}

TEST_CASE("officina: le macchine si consumano, si riparano, si cambiano, e il file le ricorda") {
    const auto dir = std::filesystem::temp_directory_path() / "rame_officina";
    std::filesystem::remove_all(dir), std::filesystem::create_directories(dir);
    const std::string file = (dir / "1.txt").string();
    auto c = Carriera::crea(file, chi(Bandiera::italiana, "78a", true));
    REQUIRE(c);
    REQUIRE(c->officina().macchine.size() >= 5);
    const int mia = c->macchina();
    REQUIRE(mia > 0);
    CHECK(c->officina().numero(mia)->di == c->id());
    c->riposa(10);
    // ognuna ha un numero solo, e nessuno ne ha due
    std::set<int> numeri, padroni;
    int ore = 0;
    for (const auto& m : c->officina().macchine) {
        CHECK(numeri.insert(m.numero).second);
        if (m.di >= 0) CHECK(padroni.insert(m.di).second);
        ore += m.minuti;
        CHECK(m.guaio.empty() == (m.pronta <= c->giorno()));
    }
    CHECK(ore > 0);
    const auto riletta = Carriera::leggi(file);
    REQUIRE(riletta);
    CHECK(riletta->officina().macchine == c->officina().macchine);
    CHECK(riletta->macchina() == c->macchina());
    // una sortita andata male: la propria va in officina, e se ne prende una di scorta o si resta a terra
    const int prima_ = c->officina().sua(c->id())->numero;
    Volata v;
    v.giorno = c->giorno(), v.ora = 10, v.minuti = 60, v.aereo = c->aereo(), v.reparto = c->voi().reparto, v.compiuto = v.rientrato = true, v.subiti = 30, v.pezzi = 1;
    Intervento i;
    i.giorno = c->giorno(), i.ora = 10, i.voci = {{Cenno::Che::volo, c->id(), v.reparto, 60, {}, 60}};
    c->segna(v, i, 1);
    const Macchina* m = c->officina().numero(prima_);
    REQUIRE(m);
    CHECK(m->pronta > c->giorno());
    CHECK(c->macchina() != prima_);
    CHECK_FALSE(c->prendi_macchina(prima_).empty());
    CHECK(c->officina().numero(prima_)->di == c->id());
    CHECK(c->revisiona(prima_) == "È già in officina.");
    // e persa del tutto ne arriva un'altra, con un altro numero
    if (const int n = c->macchina()) {
        v.perso = true, v.rientrato = false, c->segna(v, i, 1);
        CHECK(c->officina().numero(n) == nullptr);
    }
    std::filesystem::remove_all(dir);
}

TEST_CASE("consegna: chi non comanda non ordina, e un reparto a terra non vola") {
    const int g = giorno_di(1918, 3, 1);
    Fronte a(7), b(7);
    int rep = -1;
    for (int k : Carriera::reparti_aperti(Bandiera::italiana, g)) if (Schieramento::piave().reparti[static_cast<std::size_t>(k)].lavoro == Mestiere::caccia) rep = k;
    REQUIRE(rep >= 0);
    a.porta(g), b.porta(g);
    b.registra("", {g, 12, {{Cenno::Che::consegna, a.gente()[0].id, rep, static_cast<double>(static_cast<int>(Consegna::fermi)), {}, 0}}});
    int voli_a = 0, voli_b = 0;
    for (int d = 1; d <= 12; ++d) {
        a.porta(g + d), b.porta(g + d);
        for (const auto& u : a.oggi()) voli_a += u.reparto == rep;
        for (const auto& u : b.oggi()) voli_b += u.reparto == rep;
    }
    CHECK(b.consegna(rep) == Consegna::fermi);
    CHECK(voli_a > 0);
    CHECK(voli_b == 0);
    auto c = Carriera::crea("", chi(Bandiera::italiana, "78a", true));
    REQUIRE(c);
    c->consegna(Consegna::spingere);
    CHECK(c->consegna() == Consegna::ordinaria);
}
