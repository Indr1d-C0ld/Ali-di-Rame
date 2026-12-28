#pragma once
// La banca dei campioni: riprese vere di spari, di colpi, di rotture e d'acqua. Sta in data/suoni/, le mod ne aggiungono e ne sostituiscono.
// Si carica una volta, prima di accendere l'altoparlante. Se non c'è, Sintesi calcola tutto come faceva prima.

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "suono/quadro.hpp"

namespace kots {

struct Ripresa { std::vector<float> x; float passo = 1; };      // picco a 1; passo: campioni del file per campione nostro

struct Timbrica {                                             // una voce di armi.toml
    std::string id;
    std::vector<std::string> nomi;
    std::vector<const Ripresa*> vicino, largo;
    float intonazione = 1, varia = 0.03f, cupo = 16000, corpo = 0.3f, forte = 1;
};

class Banca {
public:
    static std::shared_ptr<const Banca> leggi(const std::vector<std::string>& cartelle, std::vector<std::string>* guasti = nullptr);      // da quella che conta meno
    static Ripresa wav(const std::string& dove);                // std::runtime_error se non si può leggere
    bool vuota() const { return prese_.empty(); }
    std::size_t quante() const { return prese_.size(); }
    std::vector<const Ripresa*> gruppo(const std::string& inizio) const;
    int arma(const std::string& nome) const;                  // 1…; 0: nessuna voce
    const Timbrica* timbrica(int arma) const { return arma > 0 && arma <= static_cast<int>(armi_.size()) ? &armi_[static_cast<std::size_t>(arma - 1)] : nullptr; }
    const std::vector<const Ripresa*>& boato() const { return boato_; }
    const std::vector<const Ripresa*>& materia(Pasta m) const { return materie_[static_cast<std::size_t>(m)]; }

    // le altre riprese, per che cosa succede: `strappo_`, `schianto_`, `lamiera_`, `tonfo_`, `terra_`, `goccia_`, `acqua_`, `rametto_`
    enum class Fatto : std::uint8_t { strappo, schianto, lamiera, tonfo, terra, goccia, acqua, rametto };
    static constexpr std::array<const char*, 8> FATTI{"strappo_", "schianto_", "lamiera_", "tonfo_", "terra_", "goccia_", "acqua_", "rametto_"};
    const std::vector<const Ripresa*>& fatto(Fatto f) const { return fatti_[static_cast<std::size_t>(f)]; }

private:
    std::map<std::string, Ripresa> prese_;                      // per nome di file: l'indirizzo non cambia
    std::vector<Timbrica> armi_;
    std::vector<const Ripresa*> boato_;
    std::array<std::vector<const Ripresa*>, 3> materie_;
    std::array<std::vector<const Ripresa*>, FATTI.size()> fatti_;
};

const std::shared_ptr<const Banca>& banca();                  // quella in uso; può mancare
void banca(std::shared_ptr<const Banca> b);

}  // namespace kots
