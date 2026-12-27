#pragma once
// La cartella di chi gioca si chiamava «kots», come il gioco prima di avere un nome: la prima volta si copia tutto nella nuova. La vecchia resta dov'è.
#include <filesystem>
#include <string>
#include <system_error>

namespace kots {

inline constexpr const char* CARTELLA = "ali-di-rame";
inline constexpr const char* CARTELLA_DI_PRIMA = "kots";

// Quante cose ha portato. Se nella nuova c'è già qualcosa non tocca niente
inline int eredita(const std::filesystem::path& vecchia, const std::filesystem::path& nuova) {
    namespace fs = std::filesystem;
    std::error_code e;
    if (!fs::is_directory(vecchia, e) || fs::is_empty(vecchia, e) || e) return 0;
    fs::create_directories(nuova, e);
    if (!fs::is_empty(nuova, e) || e) return 0;
    // prima in una cartella accanto, poi il nome giusto: se manca la corrente a metà, la volta dopo si ricomincia da capo
    const fs::path meta = nuova.parent_path() / (nuova.filename().string() + ".in-arrivo");
    fs::remove_all(meta, e), e.clear();
    fs::copy(vecchia, meta, fs::copy_options::recursive, e);
    if (e) return 0;
    int n = 0;
    for ([[maybe_unused]] const auto& q : fs::directory_iterator(meta, e)) ++n;
    fs::remove(nuova, e), e.clear();
    fs::rename(meta, nuova, e);
    return e ? 0 : n;
}

}  // namespace kots
