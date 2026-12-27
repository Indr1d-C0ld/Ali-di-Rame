#include "leve_sdl.hpp"

#include <SDL3/SDL.h>

#include <algorithm>

namespace kots {

namespace {
double da_sdl(Sint16 v) { return v < 0 ? v / 32768.0 : v / 32767.0; }
const char* marca_di(SDL_GamepadType t) {
    switch (t) {
        case SDL_GAMEPAD_TYPE_XBOX360: case SDL_GAMEPAD_TYPE_XBOXONE: return "xbox";
        case SDL_GAMEPAD_TYPE_PS3: case SDL_GAMEPAD_TYPE_PS4: case SDL_GAMEPAD_TYPE_PS5: return "playstation";
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO: case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT: case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT: case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return "nintendo";
        default: return "";
    }
}
}  // namespace

LeveSdl::LeveSdl() {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");      // se la finestra non è davanti, le leve non comandano
    if (!SDL_InitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD)) SDL_Log("leve: %s", SDL_GetError());
}
LeveSdl::~LeveSdl() {
    for (auto& [id, a] : aperte_) {
        if (a.pad) SDL_CloseGamepad(a.pad);
        else if (a.leva) SDL_CloseJoystick(a.leva);
    }
    SDL_QuitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD);
}

std::vector<Periferica> LeveSdl::leggi() {
    int n = 0;
    SDL_JoystickID* ids = SDL_GetJoysticks(&n);
    std::vector<int> qui;
    for (int i = 0; ids && i < n; ++i) qui.push_back(static_cast<int>(ids[i]));
    SDL_free(ids);
    for (auto i = aperte_.begin(); i != aperte_.end();) {
        if (std::find(qui.begin(), qui.end(), i->first) != qui.end()) { ++i; continue; }
        if (i->second.pad) SDL_CloseGamepad(i->second.pad);
        else if (i->second.leva) SDL_CloseJoystick(i->second.leva);
        i = aperte_.erase(i);
    }
    std::vector<Periferica> r;
    for (const int id : qui) {
        const auto sid = static_cast<SDL_JoystickID>(id);
        auto [i, nuova] = aperte_.try_emplace(id);
        Aperta& a = i->second;
        if (nuova) {
            const SDL_JoystickType tipo = SDL_GetJoystickTypeForID(sid);       // barre e manette restano barre e manette, anche se SDL le sa leggere come gamepad
            if (SDL_IsGamepad(sid) && tipo != SDL_JOYSTICK_TYPE_FLIGHT_STICK && tipo != SDL_JOYSTICK_TYPE_THROTTLE) a.pad = SDL_OpenGamepad(sid);
            a.leva = a.pad ? SDL_GetGamepadJoystick(a.pad) : SDL_OpenJoystick(sid);
            if (const char* s = a.pad ? SDL_GetGamepadName(a.pad) : a.leva ? SDL_GetJoystickName(a.leva) : nullptr) a.p.nome = s;
            a.p.id = id, a.p.tipo = a.pad ? Periferica::Tipo::pad : Periferica::Tipo::leva;
            a.p.casa = SDL_GetJoystickVendorForID(sid), a.p.prodotto = SDL_GetJoystickProductForID(sid);
            if (a.pad) a.p.marca = marca_di(SDL_GetGamepadType(a.pad));
        }
        if (!a.leva) continue;
        if (a.pad) {
            a.p.assi.resize(SDL_GAMEPAD_AXIS_COUNT), a.p.tasti.resize(SDL_GAMEPAD_BUTTON_COUNT);
            for (int k = 0; k < SDL_GAMEPAD_AXIS_COUNT; ++k) a.p.assi[static_cast<std::size_t>(k)] = da_sdl(SDL_GetGamepadAxis(a.pad, static_cast<SDL_GamepadAxis>(k)));
            for (int k = 0; k < SDL_GAMEPAD_BUTTON_COUNT; ++k) a.p.tasti[static_cast<std::size_t>(k)] = SDL_GetGamepadButton(a.pad, static_cast<SDL_GamepadButton>(k));
        } else {
            a.p.assi.resize(static_cast<std::size_t>(std::max(0, SDL_GetNumJoystickAxes(a.leva)))), a.p.tasti.resize(static_cast<std::size_t>(std::max(0, SDL_GetNumJoystickButtons(a.leva))));
            a.p.cappelli.resize(static_cast<std::size_t>(std::max(0, SDL_GetNumJoystickHats(a.leva))));
            for (std::size_t k = 0; k < a.p.assi.size(); ++k) a.p.assi[k] = da_sdl(SDL_GetJoystickAxis(a.leva, static_cast<int>(k)));
            for (std::size_t k = 0; k < a.p.tasti.size(); ++k) a.p.tasti[k] = SDL_GetJoystickButton(a.leva, static_cast<int>(k));
            for (std::size_t k = 0; k < a.p.cappelli.size(); ++k) a.p.cappelli[k] = SDL_GetJoystickHat(a.leva, static_cast<int>(k));   // SDL: 1 su, 2 destra, 4 giù, 8 sinistra
        }
        r.push_back(a.p);
    }
    return r;
}

void LeveSdl::vibra(double b, double a, int ms) {
    const auto u = [](double x) { return static_cast<Uint16>(std::clamp(x, 0.0, 1.0) * 65535); };
    for (auto& [id, q] : aperte_) if (q.leva) SDL_RumbleJoystick(q.leva, u(b), u(a), static_cast<Uint32>(ms));
}

}  // namespace kots
