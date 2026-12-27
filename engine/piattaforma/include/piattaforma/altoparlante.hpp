#pragma once
// La scheda audio, con SDL3. Il suono lo calcola Sintesi dentro il filo di SDL: se il disegno rallenta, il motore non balbetta.
// Se il computer non ha uscita audio il gioco va avanti muto.

#include "suono/sintesi.hpp"

struct SDL_AudioStream;

namespace kots {

class Altoparlante {
public:
    Altoparlante();
    ~Altoparlante();
    Altoparlante(const Altoparlante&) = delete;
    Altoparlante& operator=(const Altoparlante&) = delete;
    bool acceso() const { return flusso_ != nullptr; }
    void ricevi(const QuadroSonoro& q) { if (flusso_) sintesi_.ricevi(q); }
    void volume(double v);                   // 0–1
    double volume() const { return volume_; }
    void muto() { muto_ = !muto_, volume(volume_); }
    bool e_muto() const { return muto_; }
    void famiglie(const std::array<float, FAMIGLIE>& g) { sintesi_.famiglie(g); }
    void ritmo(double r) { sintesi_.ritmo(r); }
    void zitto(bool si) { if (si != zitto_) zitto_ = si, volume(volume_); }      // perché si guarda un'altra finestra: il volume scelto resta quello

private:
    Sintesi sintesi_;
    SDL_AudioStream* flusso_ = nullptr;
    double volume_ = 0.8;
    bool muto_ = false, zitto_ = false;
};

}  // namespace kots
