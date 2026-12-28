#pragma once
// La tastiera in volo: quale tasto fa che cosa. I tasti si contano per posto (codici USB), così un tasto resta dov'è su ogni tastiera; il nome lo dice il sistema. Senza SDL.
// Restano fissi quelli di servizio: Esc, Invio, F1, F2, F4, F10, F11, le cifre, più e meno.

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace kots {

enum class Comando {
    destra, sinistra, tira, spingi, piede_sinistro, piede_destro, piu_gas, meno_gas, fuoco, bomba, taglia,                     // si tengono
    guarda_sinistra, guarda_destra, dietro, sopra, strumenti,
    raddrizza, vista, posto, china, un_motore, motore, persiane_chiudi, persiane_apri, serbatoio, lampada, fari, paracadute,    // si premono
    ginocchio, gesti, automatico, rientro, svelto, lento, numeri, aiuto, da_capo, pausa, raggi,
    tempo, avversario, dal_campo, altro_aereo,
    QUANTI
};
inline constexpr int COMANDI = static_cast<int>(Comando::QUANTI);

class Tastiera {
public:
    struct Riga { const char *chiave, *nome, *spiega; int gruppo; int serie; char sigla; };     // sigla: come lo chiama il volo; 0 se si tiene
    static const Riga& riga(Comando c);
    static const std::vector<const char*>& gruppi();
    static bool di_servizio(int tasto);
    static std::string nome_di(int tasto);                    // «spazio», «Maiusc», «F5»; le lettere come sono sulla tastiera di chi gioca
    static std::function<std::string(int)> come_si_chiama;    // lo mette chi conosce il sistema; se no i nomi della tastiera italiana

    Tastiera() { ripristina(); }
    int tasto(Comando c) const { return t_[static_cast<std::size_t>(c)]; }
    std::string nome(Comando c) const { return nome_di(tasto(c)); }
    int di(int tasto) const;                                  // il comando di quel tasto, −1 se nessuno
    int assegna(Comando c, int tasto);                        // rende il comando a cui l'ha tolto, −1 se era libero, −2 se il tasto non si può dare
    void togli(Comando c) { t_[static_cast<std::size_t>(c)] = 0; }
    void ripristina();
    bool di_serie(Comando c) const { return tasto(c) == riga(c).serie; }
    bool operator==(const Tastiera&) const = default;

    static Tastiera& in_uso();                                // quella con cui si gioca adesso
    static std::string scrivi(std::string s);                 // «{vista}: vista» diventa «V: vista», coi tasti di adesso
private:
    std::array<int, static_cast<std::size_t>(COMANDI)> t_{};
};

}  // namespace kots
