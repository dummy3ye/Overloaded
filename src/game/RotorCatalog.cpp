#include "game/RotorCatalog.hpp"
#include "game/generated/Palette.hpp"

#include <algorithm>
#include <array>

namespace overloaded::game {

namespace {

const char *const defaultNames[defaultVariantCount] = {
    "ALL (MIXED)", "PROPELLER", "SHORT FAN", "OFFSET PAIR", "DOUBLE COUNTER",
};

const char *const wedgeNames[wedgeVariantCount] = {
    "ALL (MIXED)",         "2-BLADE HEAVY WEDGE",   "3-BLADE TURBINE",
    "4-BLADE CROSS WEDGE", "6-BLADE RAZOR TURBINE", "ASYMMETRIC OFFSET",
};

const char *const gridNames[gridVariantCount] = {
    "ALL (MIXED)",        "2X2 CROSS GRID",         "3X3 LATTICE",
    "OFF-CENTER LATTICE", "SINGLE-WINDOW BULKHEAD", "DUAL-LANE GATE",
    "GATE + ROTOR COMBO",
};

const char *const familyNames[] = {"DEFAULT ROTORS", "WEDGE ROTORS", "GRID / GATE ROTORS"};

const char *const themeNames[paletteThemeCount] = {
    "CLASSIC NEON", "CYBERPUNK", "SYNTHWAVE", "ACID LIME", "ELECTRIC BLUE", "MONOCHROME",
};

// Color palettes for themes (POD float arrays to prevent static initialization issues)
constexpr float cyberpunkColors[][3] = {
    {1.0000f, 0.1647f, 0.6157f}, // Hot Pink
    {0.0000f, 0.8980f, 1.0000f}, // Cyan
    {0.6078f, 0.1882f, 1.0000f}, // Violet
};

constexpr float synthwaveColors[][3] = {
    {0.6078f, 0.1882f, 1.0000f}, // Violet
    {1.0000f, 0.1647f, 0.6157f}, // Hot Pink
    {1.0000f, 0.4784f, 0.0000f}, // Orange
    {1.0000f, 0.9020f, 0.0000f}, // Yellow
};

constexpr float acidColors[][3] = {
    {0.4902f, 1.0000f, 0.1020f}, // Lime
    {1.0000f, 0.9020f, 0.0000f}, // Yellow
    {0.0000f, 0.8980f, 1.0000f}, // Cyan
};

constexpr float electricColors[][3] = {
    {0.1843f, 0.3569f, 1.0000f}, // Electric Blue
    {0.0000f, 0.8980f, 1.0000f}, // Cyan
    {0.7500f, 0.9200f, 1.0000f}, // Ice White
};

constexpr float monochromeColors[][3] = {
    {0.9500f, 0.9700f, 1.0000f}, // Pure Cool White
    {0.6500f, 0.7200f, 0.8500f}, // Ice Silver
    {0.3500f, 0.4200f, 0.5500f}, // Cool Slate
};

glm::vec3 makeVec(const float arr[3]) {
    return glm::vec3(arr[0], arr[1], arr[2]);
}

} // namespace

void RotorPreferences::clamp() {
    defaultVariant = std::clamp(defaultVariant, 0, defaultVariantCount - 1);
    wedgeVariant = std::clamp(wedgeVariant, 0, wedgeVariantCount - 1);
    gridVariant = std::clamp(gridVariant, 0, gridVariantCount - 1);
    theme =
        static_cast<PaletteTheme>(std::clamp(static_cast<int>(theme), 0, paletteThemeCount - 1));
}

bool RotorPreferences::toggleFamily(RotorFamily family) {
    bool *enabled = nullptr;
    bool anotherEnabled = false;
    switch (family) {
    case RotorFamily::Default:
        enabled = &defaultEnabled;
        anotherEnabled = wedgeEnabled || gridEnabled;
        break;
    case RotorFamily::Wedge:
        enabled = &wedgeEnabled;
        anotherEnabled = defaultEnabled || gridEnabled;
        break;
    case RotorFamily::Grid:
        enabled = &gridEnabled;
        anotherEnabled = defaultEnabled || wedgeEnabled;
        break;
    }

    if (enabled == nullptr || (*enabled && !anotherEnabled)) return false;
    *enabled = !*enabled;
    return true;
}

void RotorPreferences::cycleVariant(RotorFamily family, int direction) {
    if (direction == 0) return;
    clamp();

    const auto next = [direction](int variant, int count) {
        const int step = ((direction % count) + count) % count;
        return (variant + step) % count;
    };
    switch (family) {
    case RotorFamily::Default:
        defaultVariant = next(defaultVariant, defaultVariantCount);
        break;
    case RotorFamily::Wedge:
        wedgeVariant = next(wedgeVariant, wedgeVariantCount);
        break;
    case RotorFamily::Grid:
        gridVariant = next(gridVariant, gridVariantCount);
        break;
    }
}

void RotorPreferences::cycleTheme(int direction) {
    if (direction == 0) return;
    clamp();
    const int step = ((direction % paletteThemeCount) + paletteThemeCount) % paletteThemeCount;
    theme = static_cast<PaletteTheme>((static_cast<int>(theme) + step) % paletteThemeCount);
}

void RotorPreferences::resetToDefaults() {
    defaultEnabled = true;
    wedgeEnabled = false;
    gridEnabled = false;
    defaultVariant = 0;
    wedgeVariant = 0;
    gridVariant = 0;
    theme = PaletteTheme::Classic;
}

const char *familyName(RotorFamily family) {
    return familyNames[static_cast<int>(family)];
}

const char *defaultVariantName(int variant) {
    return defaultNames[std::clamp(variant, 0, defaultVariantCount - 1)];
}

const char *wedgeVariantName(int variant) {
    return wedgeNames[std::clamp(variant, 0, wedgeVariantCount - 1)];
}

const char *gridVariantName(int variant) {
    return gridNames[std::clamp(variant, 0, gridVariantCount - 1)];
}

const char *paletteThemeName(PaletteTheme theme) {
    return themeNames[std::clamp(static_cast<int>(theme), 0, paletteThemeCount - 1)];
}

int themeColorCount(PaletteTheme theme) {
    switch (theme) {
    case PaletteTheme::Cyberpunk:
        return static_cast<int>(sizeof(cyberpunkColors) / sizeof(cyberpunkColors[0]));
    case PaletteTheme::Synthwave:
        return static_cast<int>(sizeof(synthwaveColors) / sizeof(synthwaveColors[0]));
    case PaletteTheme::Acid:
        return static_cast<int>(sizeof(acidColors) / sizeof(acidColors[0]));
    case PaletteTheme::Electric:
        return static_cast<int>(sizeof(electricColors) / sizeof(electricColors[0]));
    case PaletteTheme::Monochrome:
        return static_cast<int>(sizeof(monochromeColors) / sizeof(monochromeColors[0]));
    case PaletteTheme::Classic:
    default:
        return static_cast<int>(palette::neon.size());
    }
}

glm::vec3 themeSampleColor(PaletteTheme theme, int index) {
    const int count = themeColorCount(theme);
    const int safeIndex = ((index % count) + count) % count;
    switch (theme) {
    case PaletteTheme::Cyberpunk:
        return makeVec(cyberpunkColors[safeIndex]);
    case PaletteTheme::Synthwave:
        return makeVec(synthwaveColors[safeIndex]);
    case PaletteTheme::Acid:
        return makeVec(acidColors[safeIndex]);
    case PaletteTheme::Electric:
        return makeVec(electricColors[safeIndex]);
    case PaletteTheme::Monochrome:
        return makeVec(monochromeColors[safeIndex]);
    case PaletteTheme::Classic:
    default: {
        const auto &color = palette::neon[static_cast<std::size_t>(safeIndex)];
        return glm::vec3(color[0], color[1], color[2]);
    }
    }
}

} // namespace overloaded::game
