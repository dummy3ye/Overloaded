#pragma once

namespace overloaded::game {

enum class RotorFamily { Default, Wedge, Grid };

// Enabled rotor families and their selected variants.
struct RotorPreferences {
    bool defaultEnabled = true;
    bool wedgeEnabled = false;
    bool gridEnabled = false;
    int defaultVariant = 0;
    int wedgeVariant = 0;
    int gridVariant = 0;

    bool anyEnabled() const {
        return defaultEnabled || wedgeEnabled || gridEnabled;
    }
    void clamp();
    bool toggleFamily(RotorFamily family);
    void cycleVariant(RotorFamily family, int direction);
};

inline constexpr int defaultVariantCount = 4;
inline constexpr int wedgeVariantCount = 5;
inline constexpr int gridVariantCount = 6;

const char *familyName(RotorFamily family);
const char *defaultVariantName(int variant);
const char *wedgeVariantName(int variant);
const char *gridVariantName(int variant);

} // namespace overloaded::game
