#include "piattaforma/altoparlante.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>

namespace kots {

namespace {
void SDLCALL riempi(void* chi, SDL_AudioStream* flusso, int servono, int) {
    std::array<float, 1024> pezzo{};
    auto& s = *static_cast<Sintesi*>(chi);
    for (int coppie = servono / static_cast<int>(2 * sizeof(float)); coppie > 0;) {
        const int n = std::min(coppie, static_cast<int>(pezzo.size() / 2));
        s.suona(pezzo.data(), n), coppie -= n;
        if (!SDL_PutAudioStreamData(flusso, pezzo.data(), n * static_cast<int>(2 * sizeof(float)))) return;
    }
}
}  // namespace

Altoparlante::Altoparlante() {
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("niente suono: %s", SDL_GetError());
        return;
    }
    const SDL_AudioSpec come{SDL_AUDIO_F32, 2, CAMPIONI};
    flusso_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &come, riempi, &sintesi_);
    if (!flusso_) {
        SDL_Log("niente suono: %s", SDL_GetError());
        return;
    }
    volume(volume_), SDL_ResumeAudioStreamDevice(flusso_);
}

Altoparlante::~Altoparlante() {
    if (flusso_) SDL_DestroyAudioStream(flusso_);   // aspetta che il filo di SDL abbia finito con la sintesi
}

void Altoparlante::volume(double v) { volume_ = std::clamp(v, 0.0, 1.0), sintesi_.volume(muto_ || zitto_ ? 0.0 : volume_ * volume_); }

}  // namespace kots
