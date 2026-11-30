#pragma once

#include <cstdint>
#include <glm/vec3.hpp>

namespace overloaded::game {

enum class RotorFamily : std::uint8_t { Default, Wedge, Grid };

enum class PaletteTheme : std::uint8_t {
    Classic = 0, // Full neon rainbow
    Cyberpunk,   // Hot Pink & Cyan
    Synthwave,   // Violet, Hot Pink & Orange
    Acid,        // Lime, Yellow & Orange
    Electric,    // Electric Blue & Cyan
    Monochrome,  // Pure White & Cool Ice
    Count
};

inline constexpr int paletteThemeCount = static_cast<int>(PaletteTheme::Count);

// Enabled rotor families, variants (0 = ALL/MIXED, 1..N = specific), and theme.
struct RotorPreferences {
    bool defaultEnabled = true;
    bool wedgeEnabled = false;
    bool gridEnabled = false;
    int defaultVariant = 0; // 0 = ALL (MIXED)
    int wedgeVariant = 0;   // 0 = ALL (MIXED)
    int gridVariant = 0;    // 0 = ALL (MIXED)
    PaletteTheme theme = PaletteTheme::Classic;

    bool anyEnabled() const {
        return defaultEnabled || wedgeEnabled || gridEnabled;
    }
    void clamp();
    bool toggleFamily(RotorFamily family);
    void cycleVariant(RotorFamily family, int direction);
    void cycleTheme(int direction);
    void resetToDefaults();
};

inline constexpr int defaultVariantCount = 5; // 0 = ALL, 1..4 = concrete variants
inline constexpr int wedgeVariantCount = 6;   // 0 = ALL, 1..5 = concrete variants
inline constexpr int gridVariantCount = 7;    // 0 = ALL, 1..6 = concrete variants

const char *familyName(RotorFamily family);
const char *defaultVariantName(int variant);
const char *wedgeVariantName(int variant);
const char *gridVariantName(int variant);
const char *paletteThemeName(PaletteTheme theme);

glm::vec3 themeSampleColor(PaletteTheme theme, int index);
int themeColorCount(PaletteTheme theme);

} // namespace overloaded::game
