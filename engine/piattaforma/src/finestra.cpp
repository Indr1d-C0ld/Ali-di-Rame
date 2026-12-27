#include "piattaforma/finestra.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"

namespace kots {

namespace {
[[noreturn]] void errore_sdl(const char* cosa) { throw std::runtime_error(std::string(cosa) + ": " + SDL_GetError()); }
}  // namespace

Finestra::Finestra(const std::string& titolo, int scala) : argb_(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) errore_sdl("SDL_Init");
    if (scala <= 0) {
        scala = 1;
        SDL_Rect r{};
        if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &r)) scala = std::max(1, std::min(r.w / LARGHEZZA_TELA, r.h / ALTEZZA_TELA));
    }
    finestra_ = SDL_CreateWindow(titolo.c_str(), LARGHEZZA_TELA * scala, ALTEZZA_TELA * scala, SDL_WINDOW_RESIZABLE);
    if (!finestra_) errore_sdl("SDL_CreateWindow");
    renderer_ = SDL_CreateRenderer(finestra_, nullptr);
    if (!renderer_) errore_sdl("SDL_CreateRenderer");
    SDL_SetRenderVSync(renderer_, 1);
    trama_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGHEZZA_TELA, ALTEZZA_TELA);
    if (!trama_) errore_sdl("SDL_CreateTexture");
    SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST);
}

Finestra::~Finestra() {
    if (grande_) SDL_DestroyTexture(grande_);
    if (trama_) SDL_DestroyTexture(trama_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (finestra_) SDL_DestroyWindow(finestra_);
    SDL_Quit();
}

void Finestra::presenta(const Tela& t, const Tavolozza& p) {
    std::uint32_t lut[256];
    for (int i = 0; i < 256; ++i) {
        const auto c = regola_colore(p.rgb(i), come_);
        lut[i] = 0xff000000u | (static_cast<std::uint32_t>(c[0]) << 16) | (static_cast<std::uint32_t>(c[1]) << 8) | static_cast<std::uint32_t>(c[2]);
    }
    const std::uint8_t* s = t.dati();
    for (std::size_t i = 0; i < argb_.size(); ++i) argb_[i] = lut[s[i]];
    SDL_UpdateTexture(trama_, nullptr, argb_.data(), LARGHEZZA_TELA * 4);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    const Riquadro q = dove();
    const SDL_FRect qui{q.x, q.y, q.w, q.h};
    const float su = std::max(q.w / LARGHEZZA_TELA, q.h / ALTEZZA_TELA);
    const int volte = std::clamp(static_cast<int>(std::ceil(su - 0.001f)), 1, 8);
    const bool esatta = std::abs(q.w / LARGHEZZA_TELA - std::round(q.w / LARGHEZZA_TELA)) < 0.002f && std::abs(q.h / ALTEZZA_TELA - std::round(q.h / ALTEZZA_TELA)) < 0.002f;
    if (come_.netti || esatta) SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST), SDL_RenderTexture(renderer_, trama_, nullptr, &qui);
    else {                         // prima a un multiplo intero, coi punti netti; poi alla misura giusta, sfumando solo l'orlo di ognuno
        if (!grande_ || volte_ != volte) {
            if (grande_) SDL_DestroyTexture(grande_);
            grande_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, LARGHEZZA_TELA * volte, ALTEZZA_TELA * volte), volte_ = volte;
            if (grande_) SDL_SetTextureScaleMode(grande_, SDL_SCALEMODE_LINEAR);
        }
        SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST);
        if (grande_ && SDL_SetRenderTarget(renderer_, grande_)) {
            SDL_RenderTexture(renderer_, trama_, nullptr, nullptr);
            SDL_SetRenderTarget(renderer_, nullptr);
            SDL_RenderTexture(renderer_, grande_, nullptr, &qui);
        } else SDL_RenderTexture(renderer_, trama_, nullptr, &qui);      // una scheda che non sa farlo: punti netti
    }
    SDL_RenderPresent(renderer_);
}

Finestra::Riquadro Finestra::dove() const {
    int w = LARGHEZZA_TELA, h = ALTEZZA_TELA;
    SDL_GetCurrentRenderOutputSize(renderer_, &w, &h);
    const auto q = riquadro(w, h, come_.modo);
    return {q[0], q[1], q[2], q[3]};
}
void Finestra::aspetto(const Aspetto& a) {
    if (a.intero != come_.intero) SDL_SetWindowFullscreen(finestra_, a.intero);
    if (a.sincrono != come_.sincrono) SDL_SetRenderVSync(renderer_, a.sincrono ? 1 : 0);
    come_ = a;
}
double Finestra::forma() const {
    int w = LARGHEZZA_TELA, h = ALTEZZA_TELA;
    SDL_GetCurrentRenderOutputSize(renderer_, &w, &h);
    return static_cast<double>(w) / std::max(1, h);
}
bool Finestra::davanti() const { return (SDL_GetWindowFlags(finestra_) & SDL_WINDOW_INPUT_FOCUS) != 0; }
bool Finestra::sulla_tela(float fx, float fy, float& x, float& y) const {
    const float d = SDL_GetWindowPixelDensity(finestra_);
    const Riquadro q = dove();
    x = (fx * d - q.x) * LARGHEZZA_TELA / q.w, y = (fy * d - q.y) * ALTEZZA_TELA / q.h;
    return x >= 0 && y >= 0 && x < static_cast<float>(LARGHEZZA_TELA) && y < static_cast<float>(ALTEZZA_TELA);
}
void Finestra::topo_preso(bool si) {
    if (si != preso_) preso_ = si, SDL_SetWindowRelativeMouseMode(finestra_, si);
}
void Finestra::scrive(bool si) {
    if (si != SDL_TextInputActive(finestra_)) si ? SDL_StartTextInput(finestra_) : SDL_StopTextInput(finestra_);
}
double Finestra::secondi() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

}  // namespace kots
