#pragma once
// La sintesi: dai pascal ai campioni. Motori, fili, vento, fuoco si calcolano; gli spari partono da riprese vere (Banca), quando ci sono.
// ricevi() la chiama il gioco, suona() la scheda audio, da un altro filo d'esecuzione. Con gli stessi quadri rende sempre gli stessi campioni.

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include "suono/banca.hpp"
#include "suono/quadro.hpp"

namespace kots {

inline constexpr int CAMPIONI = 48000;       // al secondo, stereo

// Come suona un colpo: un'onda di pressione, i modi di ciò che vibra, un soffio, una coda; e le schegge che ricadono
struct Ricetta {
    float onda = 0, durata = 0.001f;
    bool a_n = false;                        // onda a N della palla supersonica
    struct Modo { float f = 0, dura = 0.02f, a = 0; };   // dura: s per scendere a 1/e
    std::array<Modo, 6> modi{};
    float soffio = 0, sale = 0.0003f, scende = 0.01f, basso = 200, alto = 8000;
    float coda = 0, coda_dura = 0.5f, coda_alto = 200;
    int grani = 0;                           // ripetizioni sparse, sempre più deboli
    float ogni = 0.03f, calano = 0.8f;
    float totale() const;                    // s, oltre i quali tace
};
Ricetta ricetta(const Impulso& i);

// Una ripresa messa sopra la ricetta. `vecchia`: quanto resta di ciò che si calcola
struct Strato { const Ripresa* presa = nullptr; float passo = 1, forte = 1, cupo = 20000, tardi = 0; };
inline constexpr std::size_t STRATI = 5;
struct Impasto { std::array<Strato, STRATI> strati{}; float vecchia = 1; };
Impasto impasto(const Impulso& i, const Banca* b);

class Sintesi {
public:
    Sintesi();
    ~Sintesi();
    Sintesi(const Sintesi&) = delete;
    Sintesi& operator=(const Sintesi&) = delete;

    void ricevi(QuadroSonoro q);
    void suona(float* sd, int n);            // n coppie sinistra, destra
    void volume(double v) { volume_ = static_cast<float>(v); }
    double volume() const { return static_cast<double>(volume_.load()); }

    void famiglie(const std::array<float, FAMIGLIE>& g) { for (std::size_t i = 0; i < FAMIGLIE; ++i) famiglie_[i] = g[i]; }
    void ritmo(double r) { ritmo_ = static_cast<float>(r); }      // la velocità di gioco: a quanti secondi del gioco ne corrisponde uno vero

    // Per le prove: i pascal prima dell'orecchio, senza compressione
    void nudo(bool si) { nudo_ = si; }
    std::size_t voci() const;

private:
    struct Dentro;
    std::unique_ptr<Dentro> d_;
    std::shared_ptr<const Banca> banca_ = banca();      // finché suona, i campioni non spariscono
    std::mutex porta_;
    std::vector<QuadroSonoro> arrivati_;
    std::atomic<float> volume_{1.0f};
    std::array<std::atomic<float>, FAMIGLIE> famiglie_{1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
    std::atomic<float> ritmo_{1.0f};
    std::atomic<bool> nudo_{false};
};

}  // namespace kots
