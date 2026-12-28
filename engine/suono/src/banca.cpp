#include "suono/banca.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <toml.hpp>

#include "suono/sintesi.hpp"

namespace kots {

namespace {
std::shared_ptr<const Banca> una;
constexpr std::size_t LUNGO = 10 * 48000;     // dieci secondi per ripresa bastano a chiunque
std::uint32_t intero(const char* p, int n) {
    std::uint32_t r = 0;
    for (int i = 0; i < n; ++i) r |= static_cast<std::uint32_t>(static_cast<unsigned char>(p[i])) << (8 * i);
    return r;
}
}  // namespace

const std::shared_ptr<const Banca>& banca() { return una; }
void banca(std::shared_ptr<const Banca> b) { una = std::move(b); }

Ripresa Banca::wav(const std::string& dove) {
    std::ifstream f(dove, std::ios::binary);
    char capo[12];
    if (!f.read(capo, 12) || std::memcmp(capo, "RIFF", 4) != 0 || std::memcmp(capo + 8, "WAVE", 4) != 0) throw std::runtime_error("non è un file WAV");
    std::uint32_t canali = 0, al_secondo = 0, bit = 0, tipo = 0;
    for (char pezzo[8]; f.read(pezzo, 8);) {
        const std::uint32_t n = intero(pezzo + 4, 4);
        if (std::memcmp(pezzo, "fmt ", 4) == 0) {
            char q[16];
            if (n < 16 || !f.read(q, 16)) break;
            tipo = intero(q, 2), canali = intero(q + 2, 2), al_secondo = intero(q + 4, 4), bit = intero(q + 14, 2), f.seekg(n - 16 + (n & 1), std::ios::cur);
        } else if (std::memcmp(pezzo, "data", 4) == 0) {
            if ((tipo != 1 && tipo != 0xFFFE) || bit != 16 || canali < 1 || canali > 2 || al_secondo < 8000 || al_secondo > 192000) throw std::runtime_error("serve un WAV PCM a 16 bit, a uno o due canali");
            std::vector<char> b(std::min<std::size_t>(n, LUNGO * canali * 2));
            f.read(b.data(), static_cast<std::streamsize>(b.size()));
            const std::size_t quanti = static_cast<std::size_t>(f.gcount()) / (2 * canali);
            Ripresa p;
            p.passo = static_cast<float>(al_secondo) / CAMPIONI, p.x.resize(quanti);
            float cima = 0;
            for (std::size_t i = 0; i < quanti; ++i) {
                float s = 0;
                for (std::uint32_t c = 0; c < canali; ++c) s += static_cast<float>(static_cast<std::int16_t>(intero(&b[2 * (i * canali + c)], 2)));
                p.x[i] = s, cima = std::max(cima, std::abs(s));
            }
            if (cima <= 0) throw std::runtime_error("è muto");
            for (auto& s : p.x) s /= cima;
            return p;
        } else f.seekg(static_cast<std::streamoff>(n) + (n & 1), std::ios::cur);
    }
    throw std::runtime_error("il file WAV è incompleto");
}

std::vector<const Ripresa*> Banca::gruppo(const std::string& inizio) const {
    std::vector<const Ripresa*> r;
    for (const auto& [n, p] : prese_)
        if (n.starts_with(inizio)) r.push_back(&p);
    return r;
}

int Banca::arma(const std::string& nome) const {
    int r = 0;
    std::size_t lungo = 0;                     // vince il nome più preciso; a pari, l'ultima arrivata, che è quella di una mod
    for (std::size_t i = 0; i < armi_.size(); ++i)
        for (const auto& n : armi_[i].nomi)
            if (n.size() >= lungo && nome.find(n) != std::string::npos) lungo = n.size(), r = static_cast<int>(i) + 1;
    return r;
}

std::shared_ptr<const Banca> Banca::leggi(const std::vector<std::string>& cartelle, std::vector<std::string>* guasti) {
    namespace fs = std::filesystem;
    auto b = std::make_shared<Banca>();
    std::vector<std::pair<std::string, toml::table>> voci;       // id e scheda, nell'ordine in cui compaiono
    auto male = [&](const std::string& che, const std::string& x) { if (guasti) guasti->push_back(che + ": " + x); };
    for (const auto& c : cartelle) {
        std::error_code e;
        std::vector<fs::path> file;
        for (const auto& f : fs::directory_iterator(c, e)) if (f.is_regular_file(e) && f.path().extension() == ".wav") file.push_back(f.path());
        std::sort(file.begin(), file.end());
        for (const auto& f : file) try { b->prese_[f.stem().string()] = wav(f.string()); } catch (const std::exception& x) { male(f.string(), x.what()); }
        if (!fs::is_regular_file(c + "/armi.toml", e)) continue;
        try {
            const toml::table t = toml::parse_file(c + "/armi.toml");
            if (const auto* a = t["arma"].as_table())
                for (const auto& [id, v] : *a) {
                    const auto* q = v.as_table();
                    if (!q) continue;
                    const auto i = std::find_if(voci.begin(), voci.end(), [&, chi = std::string(id.str())](const auto& w) { return w.first == chi; });
                    if (i == voci.end()) voci.emplace_back(std::string(id.str()), *q);
                    else for (const auto& [k, w] : *q) i->second.insert_or_assign(k, w);
                }
        } catch (const toml::parse_error& x) { male(c + "/armi.toml", std::string(x.description())); }
    }
    for (const auto& [id, s] : voci) {
        Timbrica t;
        t.id = id;
        auto nomi = [&](const char* k) { std::vector<std::string> r; if (const auto* a = s[k].as_array()) for (const auto& v : *a) if (const auto q = v.value<std::string>()) r.push_back(*q); return r; };
        auto numero = [&](const char* k, float se, float da, float a) { const double v = s[k].value_or(static_cast<double>(se)); return std::isfinite(v) ? std::clamp(static_cast<float>(v), da, a) : se; };
        t.nomi = nomi("nomi");
        for (const auto& n : nomi("vicino")) for (const auto* p : b->gruppo(n)) t.vicino.push_back(p);
        for (const auto& n : nomi("largo")) for (const auto* p : b->gruppo(n)) t.largo.push_back(p);
        t.intonazione = numero("intonazione", 1, 0.25f, 4), t.varia = numero("varia", 0.03f, 0, 0.5f), t.cupo = numero("cupo", 16000, 200, 20000), t.corpo = numero("corpo", 0.3f, 0, 1), t.forte = numero("forte", 1, 0, 3);
        if (t.vicino.empty()) t.vicino = t.largo;
        if (t.largo.empty()) t.largo = t.vicino;
        if (t.vicino.empty()) male("arma." + id, "nessuna ripresa con quei nomi");
        else b->armi_.push_back(std::move(t));
    }
    b->boato_ = b->gruppo("boato_"), b->materie_ = {b->gruppo("tela_"), b->gruppo("legno_"), b->gruppo("metallo_")};
    for (std::size_t k = 0; k < FATTI.size(); ++k) b->fatti_[k] = b->gruppo(FATTI[k]);
    return b;
}

}  // namespace kots
