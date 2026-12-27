#pragma once
// I dati del gioco e le mod. Una mod è una cartella con dentro mod.toml e gli stessi file di data/: anche solo le righe che cambiano.
// Chi legge un file di dati passa da qui: sotto c'è quello di serie, sopra le mod accese, in ordine; l'ultima ha ragione.

#include <string>
#include <vector>

namespace kots {

struct Mod {
    std::string id, dove;                      // il nome della cartella, e il suo percorso
    std::string nome, autore, versione, testo; // da mod.toml
    bool accesa = false;
    std::vector<std::string> file;             // «aerei/spad7.toml»: ciò che tocca, in ordine
    std::vector<std::string> guasti;           // perché non si può accendere
};

namespace dati {

const std::string& serie();                    // la cartella di serie, senza sbarra in fondo
std::string relativo(const std::string& percorso);          // «aerei/spad7.toml», o vuoto se non è un file di serie

void accendi(std::vector<std::string> cartelle);            // da quella che conta meno a quella che conta di più
const std::vector<std::string>& accese();

std::string strada(const std::string& percorso);            // per i file che si prendono interi: caratteri, fotografie
std::vector<std::string> strati(const std::string& percorso);        // tutte le mod che hanno quel file
bool ritoccato(const std::string& percorso, const std::string& sezione, const std::string& chiave);     // quel numero viene da una mod

std::vector<Mod> cerca(const std::string& cartella);        // tutte, in ordine di nome; guasti: solo quello che si vede senza provarle
void prova(Mod& m, const std::vector<std::string>& sotto = {});      // carica davvero ogni file che tocca, sopra quelle già accese; riempie guasti
std::string copia(const std::string& file, const std::string& mod);  // un file di serie dentro una mod, da cambiare; rende il percorso, vuoto se non riesce
std::string nuova(const std::string& cartella);             // una mod d'esempio che funziona già; rende la sua cartella

struct Elenco {                                             // quali accendere, e in che ordine: un file nella cartella delle mod
    std::vector<std::string> ordine;                        // gli id, dalla meno alla più importante
    static Elenco leggi(const std::string& dove);
    bool salva(const std::string& dove) const;
};

}  // namespace dati
}  // namespace kots
