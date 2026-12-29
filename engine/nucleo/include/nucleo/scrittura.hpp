#pragma once
// Come si scrivono i file di chi gioca, senza rischiare quello che c'era prima.
#include <filesystem>
#include <fstream>
#include <locale>
#include <string>
#include <system_error>

namespace kots {

// Tutto il file: prima accanto, poi al suo posto. Se va storto (disco pieno, cartella che non si lascia scrivere) resta quello di prima. Falso: non si è scritto
template <class F>
bool scrivi_intero(const std::string& percorso, const F& scrive) {
    const std::string prova = percorso + ".nuovo";
    std::error_code e, x;
    bool bene = false;
    {
        std::ofstream o(prova, std::ios::binary | std::ios::trunc);
        o.imbue(std::locale::classic());
        if (o) scrive(o), bene = static_cast<bool>(o.flush());
    }
    if (bene) std::filesystem::rename(prova, percorso, e);
    if (bene && !e) return true;
    std::filesystem::remove(prova, x);
    return false;
}

// In fondo a un diario. Se l'ultima riga era rimasta a metà si va a capo: si perde quella, non anche la prossima
inline std::ofstream in_coda(const std::string& percorso) {
    bool a_meta = false;
    if (std::ifstream i(percorso, std::ios::binary | std::ios::ate); i && i.tellg() > 0) {
        i.seekg(-1, std::ios::end);
        a_meta = i.get() != '\n';
    }
    std::ofstream o(percorso, std::ios::binary | std::ios::app);
    o.imbue(std::locale::classic());
    if (o && a_meta) o << '\n';
    return o;
}

// C'è, e non è vuoto
inline bool c_e_scritto(const std::string& percorso) {
    std::error_code e;
    const auto n = std::filesystem::file_size(percorso, e);
    return !e && n > 0;
}

}  // namespace kots
