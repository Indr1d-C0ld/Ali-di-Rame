#pragma once
// Le periferiche lette da SDL3: leve, pedaliere e pad, anche attaccate a gioco avviato.

#include <map>
#include <vector>

#include "leve.hpp"

struct SDL_Joystick;
struct SDL_Gamepad;

namespace kots {

class LeveSdl {
public:
    LeveSdl();                     // se SDL non dà le leve si vola con la tastiera
    ~LeveSdl();
    LeveSdl(const LeveSdl&) = delete;
    LeveSdl& operator=(const LeveSdl&) = delete;
    std::vector<Periferica> leggi();
    void vibra(double basso, double alto, int ms);   // solo chi sa farlo

private:
    struct Aperta { SDL_Joystick* leva = nullptr; SDL_Gamepad* pad = nullptr; Periferica p; };
    std::map<int, Aperta> aperte_;
};

}  // namespace kots
