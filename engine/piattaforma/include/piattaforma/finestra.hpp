#pragma once
// Finestra SDL3: presenta la tela 960×540 indicizzata attraverso la tavolozza, come vuole chi gioca. Ripresa da Prizrak, ridotta.

#include <cstdint>
#include <string>
#include <vector>

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

#include "aspetto.hpp"

namespace kots {

class Tela;
class Tavolozza;

class Finestra {
public:
    explicit Finestra(const std::string& titolo, int scala = 0);   // 0: la più grande che entra nello schermo. Lancia std::runtime_error
    ~Finestra();
    Finestra(const Finestra&) = delete;
    Finestra& operator=(const Finestra&) = delete;
    void presenta(const Tela& t, const Tavolozza& p);
    void aspetto(const Aspetto& a);
    const Aspetto& aspetto() const { return come_; }
    double forma() const;          // larghezza su altezza della finestra, adesso
    bool davanti() const;          // chi gioca guarda questa finestra
    bool sulla_tela(float fx, float fy, float& x, float& y) const;   // dal topo ai pixel della tela; falso: fuori
    void topo_preso(bool si);      // il topo sparisce e dà solo spostamenti: serve a chi mira
    void scrive(bool si);          // la tastiera dà lettere, con gli accenti e le maiuscole di chi scrive
    SDL_Window* finestra() const { return finestra_; }     // per i dialoghi del sistema
    static double secondi();

private:
    SDL_Window* finestra_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* trama_ = nullptr;
    SDL_Texture* grande_ = nullptr;      // la tela ingrandita a un multiplo intero, da rimpicciolire
    int volte_ = 0;
    Aspetto come_;
    struct Riquadro { float x = 0, y = 0, w = 0, h = 0; };
    Riquadro dove() const;         // in punti dello schermo
    std::vector<std::uint32_t> argb_;
    bool preso_ = false;
};

}  // namespace kots
