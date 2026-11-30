#include "core/Settings.hpp"

#include <algorithm>
#include <cctype>
#include <exception>
#include <sstream>

#include "utils/FileUtils.hpp"

namespace overloaded::core {

namespace {

std::string trim(const std::string &value) {
    const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
    const auto begin = std::find_if_not(value.begin(), value.end(), isSpace);
    const auto end = std::find_if_not(value.rbegin(), value.rend(), isSpace).base();
    return begin < end ? std::string(begin, end) : std::string();
}

bool parseBool(const std::string &value, bool fallback) {
    if (value == "1" || value == "true" || value == "on") return true;
    if (value == "0" || value == "false" || value == "off") return false;
    return fallback;
}

} // namespace

Settings Settings::parse(const std::string &text) {
    Settings result;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        const auto separator = line.find('=');
        if (separator == std::string::npos) continue;
        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));
        try {
            if (key == "mouseSensitivity") {
                result.mouseSensitivity = std::stof(value);
            } else if (key == "volume") {
                result.volume = std::stof(value);
            } else if (key == "cameraMotion") {
                result.cameraMotion = std::stof(value);
            } else if (key == "fullscreen") {
                result.fullscreen = parseBool(value, result.fullscreen);
            } else if (key == "vsync") {
                result.vsync = parseBool(value, result.vsync);
            } else if (key == "defaultRotors") {
                result.rotors.defaultEnabled = parseBool(value, result.rotors.defaultEnabled);
            } else if (key == "wedgeRotors") {
                result.rotors.wedgeEnabled = parseBool(value, result.rotors.wedgeEnabled);
            } else if (key == "gridRotors") {
                result.rotors.gridEnabled = parseBool(value, result.rotors.gridEnabled);
            } else if (key == "defaultRotorVariant") {
                result.rotors.defaultVariant = std::stoi(value);
            } else if (key == "wedgeRotorVariant") {
                result.rotors.wedgeVariant = std::stoi(value);
            } else if (key == "gridRotorVariant") {
                result.rotors.gridVariant = std::stoi(value);
            } else if (key == "rotorTheme" || key == "paletteTheme") {
                result.rotors.theme = static_cast<game::PaletteTheme>(std::stoi(value));
            }
        } catch (const std::exception &) {
            // A malformed value keeps the default for that key.
        }
    }
    result.clamp();
    return result;
}

std::string Settings::serialize() const {
    std::ostringstream out;
    out << "# Overloaded settings. Delete this file to restore the defaults.\n";
    out << "mouseSensitivity=" << mouseSensitivity << "\n";
    out << "volume=" << volume << "\n";
    out << "cameraMotion=" << cameraMotion << "\n";
    out << "fullscreen=" << (fullscreen ? 1 : 0) << "\n";
    out << "vsync=" << (vsync ? 1 : 0) << "\n";
    out << "defaultRotors=" << (rotors.defaultEnabled ? 1 : 0) << "\n";
    out << "wedgeRotors=" << (rotors.wedgeEnabled ? 1 : 0) << "\n";
    out << "gridRotors=" << (rotors.gridEnabled ? 1 : 0) << "\n";
    out << "defaultRotorVariant=" << rotors.defaultVariant << "\n";
    out << "wedgeRotorVariant=" << rotors.wedgeVariant << "\n";
    out << "gridRotorVariant=" << rotors.gridVariant << "\n";
    out << "rotorTheme=" << static_cast<int>(rotors.theme) << "\n";
    return out.str();
}

bool Settings::load(const std::filesystem::path &path) {
    const auto text = utils::readTextFile(path);
    if (!text) return false;
    *this = parse(*text);
    return true;
}

bool Settings::save(const std::filesystem::path &path) const {
    return utils::writeTextFile(path, serialize());
}

void Settings::clamp() {
    mouseSensitivity = std::clamp(mouseSensitivity, 0.25f, 3.0f);
    volume = std::clamp(volume, 0.0f, 1.0f);
    cameraMotion = std::clamp(cameraMotion, 0.0f, 1.0f);
    rotors.clamp();
    if (!rotors.anyEnabled()) rotors.defaultEnabled = true;
}

} // namespace overloaded::core
