// Il gioco ha cambiato nome: i salvataggi lo seguono, e quelli scritti prima si leggono ancora
#include <doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "nucleo/fronte.hpp"
#include "nucleo/segni.hpp"
#include "salvataggi.hpp"
#include "volo.hpp"

using namespace kots;
namespace fs = std::filesystem;

namespace {
std::string leggi_tutto(const fs::path& p) { std::ifstream f(p); return {std::istreambuf_iterator<char>(f), {}}; }
}  // namespace

TEST_CASE("nome: il gioco si chiama Ali di Rame, e i salvataggi di prima passano nella cartella nuova una volta sola") {
    CHECK(std::string(TITOLO) == "Ali di Rame");
    const fs::path q = fs::temp_directory_path() / "rame_prova_nome", v = q / CARTELLA_DI_PRIMA, n = q / CARTELLA;
    fs::remove_all(q);
    CHECK(eredita(v, n) == 0);                       // chi comincia oggi non ha niente da portare
    CHECK(!fs::exists(n));
    fs::create_directories(v / "leve"), fs::create_directories(n);
    CHECK(eredita(v / "leve", n) == 0);              // vuota
    std::ofstream(v / "segni.txt") << "uno", std::ofstream(v / "leve" / "mia.toml") << "due";
    CHECK(eredita(v, n) == 2);
    CHECK(leggi_tutto(n / "segni.txt") == "uno");
    CHECK(leggi_tutto(n / "leve" / "mia.toml") == "due");
    CHECK(fs::exists(v / "segni.txt"));              // la vecchia resta
    std::ofstream(n / "segni.txt") << "tre";
    CHECK(eredita(v, n) == 0);                       // la seconda volta non copre il gioco di oggi
    CHECK(leggi_tutto(n / "segni.txt") == "tre");
    fs::remove_all(q);
}

TEST_CASE("nome: i segni e il diario del fronte scritti col nome di prima si leggono ancora") {
    const fs::path q = fs::temp_directory_path() / "rame_prova_diario";
    fs::remove_all(q), fs::create_directories(q);
    const std::string s = (q / "segni.txt").string(), f = (q / "fronte.txt").string();
    Orma o;
    o.che = Orma::Che::buca, o.p = {10, 20, 0}, o.giorno = 500, o.ora = 9, o.r = 1;
    REQUIRE(Orme::aggiungi(s, {o}));
    std::string t = leggi_tutto(s);
    REQUIRE(t.rfind("ALI DI RAME SEGNI 1\n", 0) == 0);
    std::ofstream(s) << "KOTS" << t.substr(11);
    CHECK(Orme::leggi(s).tutti.size() == 1);
    std::ofstream(s) << "ALTRO" << t.substr(11);
    CHECK(Orme::leggi(s).tutti.empty());
    std::ofstream(f) << "KOTS FRONTE 1\nSEME 4242\n";
    CHECK(Fronte::leggi(f).seme() == 4242);
    std::ofstream(f) << "ALI DI RAME FRONTE 1\nSEME 4242\n";
    CHECK(Fronte::leggi(f).seme() == 4242);
    fs::remove_all(q);
}
