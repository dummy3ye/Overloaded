#pragma once

#include <filesystem>
#include <string>

#include "game/RotorCatalog.hpp"

namespace overloaded::core {

// Player facing options, persisted as key=value text in the user data folder.
// Kept free of GL and window types so it can be unit tested.
struct Settings {
    // Multiplier on the base 0.0022 radians per pixel, 0.25 .. 3.
    float mouseSensitivity = 1.0f;
    // Master gain, 0 .. 1.
    float volume = 0.8f;
    // Scales the camera roll, the FOV punch and the speed lines, 0 .. 1.
    float cameraMotion = 1.0f;
    bool fullscreen = false;
    bool vsync = true;
    game::RotorPreferences rotors;

    static Settings parse(const std::string &text);
    std::string serialize() const;

    bool load(const std::filesystem::path &path);
    bool save(const std::filesystem::path &path) const;

    // Keeps every value inside the range the UI offers.
    void clamp();
};

} // namespace overloaded::core
