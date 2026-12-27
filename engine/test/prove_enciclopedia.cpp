// L'enciclopedia: tutte le voci si leggono, tutte le figure si aprono, tutti i rimandi portano da qualche parte, e i numeri sono quelli che fanno volare gli aerei

#include <doctest.h>

#include <filesystem>
#include <fstream>
#include <set>

#include "enciclopedia.hpp"
#include "nucleo/scena.hpp"

using namespace kots;

namespace {
const std::string DI_SERIE = KOTS_DATI "/enciclopedia";
std::vector<char32_t> lettere(const std::string& s) {
    std::vector<char32_t> r;
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        char32_t v = n == 1 ? c : c & (0xFF >> (n + 1));
        for (int k = 1; k < n && i + static_cast<std::size_t>(k) < s.size(); ++k) v = (v << 6) | (static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0x3F);
        r.push_back(v), i += static_cast<std::size_t>(n);
    }
    return r;
}
}  // namespace

TEST_CASE("enciclopedia: le voci si leggono tutte, coprono i capitoli e i rimandi arrivano") {
    const auto b = Biblioteca::carica({DI_SERIE});
    for (const auto& e : b.errori) MESSAGE(e);
    CHECK(b.errori.empty());
    CHECK(b.voci.size() >= 70);
    std::set<std::string> cap;
    for (const auto& v : b.voci) {
        cap.insert(v.capitolo);
        INFO(v.id);
        CHECK(!v.viste.empty());
        CHECK(!v.sezioni.empty());
        CHECK(!v.fonti.empty());
        for (const auto& r : v.vedi) { INFO("rimanda a ", r); CHECK(b.trova(r) >= 0); }
    }
    CHECK(cap.size() == capitoli().size());
    // ogni aereo e ogni mezzo che si può incontrare ha la sua voce, coi numeri del suo foglio
    std::set<std::string> schede;
    for (const auto& v : b.voci) schede.insert(v.scheda);
    for (const char* dove : {"aerei", "mezzi"})
        for (const auto& f : std::filesystem::directory_iterator(std::string(KOTS_DATI "/") + dove)) {
            const std::string s = std::string(dove) + "/" + f.path().stem().string();
            INFO(s);
            CHECK(schede.contains(s));
        }
}

TEST_CASE("enciclopedia: ogni lettera scritta c'e nel carattere che la stampa") {
    const auto b = Biblioteca::carica({DI_SERIE});
    const std::string c = KOTS_DATI "/stile/caratteri/";
    const Carattere testo = Carattere::carica(c + "gost_b10.fnt"), medio = Carattere::carica(c + "gost_a14.fnt"), piccolo = Carattere::carica(c + "gost_b7.fnt");
    std::set<std::string> manca;
    auto guarda = [&](const Carattere& k, const std::string& s, const std::string& dove) { for (const char32_t u : lettere(s)) if (u > 32 && !k.ha(u)) manca.insert(dove + " U+" + std::to_string(static_cast<unsigned>(u)) + " in: " + s.substr(0, 60)); };
    for (const auto& v : b.voci) {
        guarda(testo, v.titolo, v.id), guarda(piccolo, v.occhiello, v.id);
        for (const auto& d : v.dati) guarda(piccolo, d.nome, v.id), guarda(piccolo, d.valore, v.id);
        for (const auto& f : v.viste) { guarda(piccolo, f.testo, v.id), guarda(testo, f.testo, v.id); if (f.tipo == "foto") guarda(piccolo, f.come, v.id); }
        for (const auto& s : v.sezioni) { guarda(medio, s.titolo, v.id); for (const auto& p : s.testo) guarda(testo, p, v.id); }
        for (const auto& f : v.fonti) guarda(piccolo, f, v.id);
    }
    for (const auto& m : manca) MESSAGE(m);
    CHECK(manca.empty());
}

TEST_CASE("enciclopedia: ogni figura si apre, si muove e si disegna") {
    Enciclopedia e({DI_SERIE});
    Tela t;
    std::set<std::string> fatte;       // la stessa figura in due voci si prova una volta sola
    for (std::size_t i = 0; i < e.biblioteca().voci.size(); ++i) {
        const Voce v = e.biblioteca().voci[i];
        for (std::size_t k = 0; k < v.viste.size(); ++k) {
            if (!fatte.insert(v.viste[k].tipo + "|" + v.viste[k].che + "|" + v.viste[k].come).second) continue;
            INFO(v.id, " figura ", k + 1, ": ", v.viste[k].tipo, " ", v.viste[k].che, " ", v.viste[k].come);
            REQUIRE(e.apri(v.id, static_cast<int>(k)));
            CHECK(e.guasto().empty());
            if (!e.guasto().empty()) MESSAGE(e.guasto());
            for (int q = 0; q < 6; ++q) e.avanza(1 / 60.0);
            e.disegna(t);
        }
    }
    CHECK(fatte.size() > 90);
}

TEST_CASE("enciclopedia: i numeri vengono dai fogli, con la loro provenienza") {
    const auto r = righe_di_scheda("aerei/hanriot_hd1");
    auto cerca = [&](const std::string& n) { for (const auto& d : r) if (d.nome == n) return d; return Dato{}; };
    CHECK(cerca("Velocità massima").valore.find("184") != std::string::npos);
    CHECK(cerca("Velocità massima").segno == 'F');
    const auto v = Velivolo::costruisci(Scheda::carica(KOTS_DATI "/aerei/hanriot_hd1.toml"), 1);
    CHECK(std::abs(std::atof(cerca("Peso al decollo").valore.c_str()) - v.massa()) < 1.0);
    CHECK_THROWS(righe_di_scheda("aerei/non_esiste"));
}

TEST_CASE("enciclopedia: una cartella in piu aggiunge e sostituisce, e una voce rotta non ferma il libro") {
    static int k = 0;
    const auto d = std::filesystem::temp_directory_path() / ("kots_voci_" + std::to_string(reinterpret_cast<std::uintptr_t>(&k) % 1000003));
    std::filesystem::remove_all(d), std::filesystem::create_directories(d);
    std::ofstream(d / "vite.toml") << "titolo = \"La vite, riscritta\"\ncapitolo = \"Volo e danni\"\nviste = [{ tipo = \"grafico\", che = \"salita\", testo = \"x\" }]\n[[sezioni]]\ntitolo = \"\"\ntesto = \"Ciao\"\n";
    std::ofstream(d / "nuova.toml") << "titolo = \"Voce nuova\"\ncapitolo = \"Storia\"\n[[sezioni]]\ntitolo = \"\"\ntesto = \"Ciao\"\n";
    std::ofstream(d / "rotta.toml") << "titolo = \n";
    const auto prima = Biblioteca::carica({DI_SERIE}), b = Biblioteca::carica({DI_SERIE, d.string()});
    CHECK(b.voci.size() == prima.voci.size() + 1);
    REQUIRE(b.trova("vite") >= 0);
    CHECK(b.voci[static_cast<std::size_t>(b.trova("vite"))].titolo == "La vite, riscritta");
    CHECK(b.errori.size() == 1);
    std::filesystem::remove_all(d);
}

TEST_CASE("enciclopedia: ogni fotografia d'archivio c'e, dice di chi e, e sta nei crediti") {
    const auto b = Biblioteca::carica({DI_SERIE});
    std::ifstream q(DI_SERIE + "/foto/CREDITI.md");
    const std::string crediti((std::istreambuf_iterator<char>(q)), std::istreambuf_iterator<char>());
    std::set<std::string> usate, in_cartella;
    for (const auto& v : b.voci)
        for (const auto& f : v.viste) {
            if (f.tipo != "foto") continue;
            const std::string nome = f.che.substr(0, f.che.find(' '));
            INFO(v.id, ": ", nome);
            CHECK(std::filesystem::exists(DI_SERIE + "/foto/" + nome));
            CHECK(crediti.find("`" + nome + "`") != std::string::npos);
            CHECK((f.come.find("pubblico dominio") != std::string::npos || f.come.find("CC BY") != std::string::npos));
            CHECK_FALSE(f.testo.empty());
            usate.insert(nome);
        }
    for (const auto& f : std::filesystem::directory_iterator(DI_SERIE + "/foto")) if (f.path().extension() == ".bmp") in_cartella.insert(f.path().filename().string());
    CHECK(usate == in_cartella);
    // si ingrandisce, si avvicina e si sposta senza uscire dal foglio, e tornando indietro è come prima
    Figurina f{"foto", "colonna_18bl.bmp 0.9", "credito", "", {}};
    Veduta v(f, {DI_SERIE});
    const Tavolozza pal = Tavolozza::piave();
    Tela prima(960, 540), dopo(960, 540), piccola(416, 234);
    v.disegna(prima, pal), v.disegna(piccola, pal);
    v.zoom(3), v.disegna(dopo, pal), v.sposta(-5, 5), v.disegna(dopo, pal), v.sposta(5, -5), v.disegna(dopo, pal);
    int diversi = 0;
    for (int y = 0; y < 540; ++y) for (int x = 0; x < 960; ++x) diversi += prima.at(x, y) != dopo.at(x, y);
    CHECK(diversi > 100000);
    v.zoom(0.01), v.sposta(0.5, 0.5), v.disegna(dopo, pal);
    v.sposta(-9, -9), v.disegna(dopo, pal);
}
