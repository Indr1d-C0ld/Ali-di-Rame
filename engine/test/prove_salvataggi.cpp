// I file di chi gioca: quello che c'era non si perde, nemmeno quando la scrittura va storta o il foglio non si legge
#include <doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <type_traits>

#include "../app/carriera.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/clima.hpp"
#include "nucleo/fronte.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/registro.hpp"
#include "nucleo/scena.hpp"
#include "nucleo/scrittura.hpp"

using namespace kots;
namespace fs = std::filesystem;

namespace {
fs::path cartella(const char* n) {
    const fs::path d = fs::temp_directory_path() / (std::string("rame_salva_") + n);
    fs::remove_all(d), fs::create_directories(d);
    return d;
}
std::string tutto(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(i), {}};
}
void metti(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary) << s; }
Carriera::Anagrafe chi() {
    Carriera::Anagrafe a;
    a.nome = "Pia Rossi", a.dove = "Vercelli", a.prima = "sarta", a.ufficiale = true, a.reparto = Schieramento::piave().reparto("78a"), a.giorno = giorno_di(1918, 3, 20), a.seme = 77;
    return a;
}
}  // namespace

TEST_CASE("salvataggi: un file si scrive intero o resta quello di prima") {
    const fs::path d = cartella("intero"), f = d / "cose.txt";
    CHECK(scrivi_intero(f.string(), [](std::ofstream& o) { o << "uno\n"; }));
    CHECK(tutto(f) == "uno\n");
    CHECK(scrivi_intero(f.string(), [](std::ofstream& o) { o << "due\n"; }));
    CHECK(tutto(f) == "due\n");
    CHECK_FALSE(scrivi_intero(f.string(), [](std::ofstream& o) { o << "tre", o.setstate(std::ios::badbit); }));       // il disco si riempie a metà
    CHECK(tutto(f) == "due\n");
    CHECK_FALSE(scrivi_intero((d / "non_c_e" / "cose.txt").string(), [](std::ofstream& o) { o << "x"; }));
    CHECK(std::distance(fs::directory_iterator(d), fs::directory_iterator()) == 1);       // e accanto non resta niente
    fs::remove_all(d);
}

TEST_CASE("salvataggi: dopo una riga rimasta a metà si va a capo") {
    const fs::path d = cartella("coda"), f = d / "diario.txt";
    in_coda(f.string()) << "uno\n";
    in_coda(f.string()) << "due\n";
    CHECK(tutto(f) == "uno\ndue\n");
    metti(f, "uno\ndu");
    in_coda(f.string()) << "tre\n";
    CHECK(tutto(f) == "uno\ndu\ntre\n");
    // e in una carriera: si perde la riga rotta, non quella dopo
    const std::string c = (d / "1.txt").string();
    REQUIRE(Carriera::crea(c, chi()));
    std::ofstream(c, std::ios::binary | std::ios::app) << "VOLO 1 2";
    auto k = Carriera::leggi(c);
    REQUIRE(k);
    k->dipingi("stella:rosso:bianco:-:-");
    CHECK(k->al_sicuro());
    CHECK(tutto(c).find("VOLO 1 2\n") != std::string::npos);
    fs::remove_all(d);
}

TEST_CASE("salvataggi: una carriera che non si legge non passa per un foglio bianco, e nessuno ci scrive sopra") {
    const fs::path d = cartella("carriera"), uno = d / "carriera" / "1.txt";
    fs::create_directories(d / "carriera");
    REQUIRE(Carriera::crea(uno.string(), chi()));
    CHECK(Carriera::riassunto(uno.string()).c_e);
    const std::string buono = tutto(uno);
    auto con = [&](const std::string& da, const std::string& a) { std::string s = buono; const auto k = s.find(da, s.find("CARRIERA")); REQUIRE(k != std::string::npos); return s.replace(k, da.size(), a); };
    const std::string casi[]{con(" 78a ", " 999z "), con("CARRIERA 1 ", "CARRIERA 2 "), "un'altra cosa\n"};
    const char* perche[]{"999z", "più nuova", "non è scritto"};
    for (int i = 0; i < 3; ++i) {
        CAPTURE(i);
        const std::string& s = casi[i];
        metti(uno, s);
        const auto r = Carriera::riassunto(uno.string());
        CHECK_FALSE(r.c_e);
        CHECK(r.guasto);
        CHECK(r.perche.find(perche[i]) != std::string::npos);
        CHECK(r.nome == (i < 2 ? "Pia Rossi" : ""));
        CHECK_FALSE(Carriera::leggi(uno.string()));
        CHECK_FALSE(Carriera::crea(uno.string(), chi()));
        // dalla scrivania: Invio spiega, Canc due volte archivia
        Obiettivi ob = Obiettivi::leggi("");
        Tela t;
        using T = Scrivania::Tasto;
        Scrivania v(ob, d.string() + "/");
        v.disegna(t), v.premi(T::apri), v.disegna(t);
        CHECK_FALSE(v.scrive());
        CHECK_FALSE(v.comincia(chi(), 0));
        CHECK_FALSE(v.carriera());
        CHECK(tutto(uno) == s);
        v.premi(T::cancella);
        CHECK(tutto(uno) == s);
        v.premi(T::cancella);
        CHECK_FALSE(fs::exists(uno));
        CHECK(tutto(d / "carriera" / ("archivio_" + std::to_string(i + 1) + ".txt")) == s);
        v.premi(T::apri);
        CHECK(v.scrive());                         // adesso è bianco davvero
    }
    CHECK_FALSE(Carriera::riassunto((d / "nessuno.txt").string()).guasto);
    metti(uno, "");
    CHECK_FALSE(Carriera::riassunto(uno.string()).guasto);       // un file vuoto non ha niente da perdere
    CHECK(Carriera::crea(uno.string(), chi()));
    fs::remove_all(d);
}

TEST_CASE("salvataggi: se la carriera non si può scrivere, lo si sa") {
    const fs::path d = cartella("chiusa"), f = d / "1.txt";
    auto c = Carriera::crea(f.string(), chi());
    REQUIRE(c);
    CHECK(c->al_sicuro());
    fs::remove(f), fs::create_directories(f);      // al posto del file, una cartella: non ci si scrive
    c->riposa(1);
    CHECK_FALSE(c->al_sicuro());
    fs::remove_all(d);
}

TEST_CASE("salvataggi: un registro che promette più campioni di quanti ne ha si rifiuta subito") {
    const fs::path d = cartella("registro"), f = d / "volo.volo";
    Registro r;
    r.campioni.resize(5);
    REQUIRE(r.salva(f.string()));
    CHECK(Registro::leggi(f.string()).campioni.size() == 5);
    std::string s = tutto(f);
    const std::size_t dove = s.size() - 4 - 5 * sizeof(Campione) - 4;          // in fondo i momenti, che non ci sono; prima i campioni; prima ancora quanti sono
    REQUIRE(static_cast<unsigned char>(s[dove]) == 5);
    s[dove + 2] = 0x10, metti(f, s);               // più di un milione
    CHECK_THROWS_WITH_AS(Registro::leggi(f.string()), "registro troncato", std::runtime_error);
    fs::remove_all(d);
}

TEST_CASE("meteo: due ore tenute insieme restano quelle, anche se la scorta si svuota") {
    static_assert(!std::is_reference_v<decltype(cielo_di(0, 0.0))>);
    const int g = giorno_di(1918, 3, 1);
    const auto a = cielo_di(g, 9), b = cielo_di(g, 9);
    for (int k = 1; k < 500; ++k) cielo_di(g + k / 24, k % 24);
    CHECK(a.visibile == b.visibile);
    CHECK(cielo_di(g, 9).visibile == a.visibile);
}

TEST_CASE("aerei: nessun pezzo ha misure a rovescio, e una scheda che ne fa uno si rifiuta") {
    for (const auto& f : fs::directory_iterator(KOTS_DATI "/aerei")) {
        CAPTURE(f.path().stem().string());
        const Velivolo v = Velivolo::costruisci(Scheda::carica(f.path().string()), 3);
        for (const auto& p : v.parti) {
            CAPTURE(p.nome);
            CHECK((p.semi.x >= 0 && p.semi.y >= 0 && p.semi.z >= 0));
        }
    }
    Scheda s = Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml");
    s.fusoliera.semilarghezza = -0.3;
    CHECK_THROWS_AS(Velivolo::costruisci(s, 3), std::runtime_error);
}

TEST_CASE("fuoco: impianti, fiamme e corpi vanno a trenta passi al secondo, non a ventinove") {
    Scena z(5);
    z.metti(Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), 3), {0, 0, 0}, 0, 0);
    Velivolo& v = z.corpi[0];
    v.spegni_e_raffredda(), v.fermo = true;
    Parte& s = v.parti[static_cast<std::size_t>(v.serbatoi[0].parte)];
    s.fuoco = 1;
    z.avanza(8);
    REQUIRE(v.fermo);
    CHECK(s.fuoco == doctest::Approx(1));
    CHECK(s.bruciato == doctest::Approx(0.045 * 8).epsilon(0.008));       // un serbatoio in pieno fuoco se ne va del 4,5 per cento al secondo: prima erano il 4,36
}
