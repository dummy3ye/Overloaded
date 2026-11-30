#include "game/RotorCatalog.hpp"

#include <algorithm>

namespace overloaded::game {

namespace {

const char *const defaultNames[defaultVariantCount] = {
    "PROPELLER",
    "SHORT FAN",
    "OFFSET PAIR",
    "DOUBLE COUNTER",
};

const char *const wedgeNames[wedgeVariantCount] = {
    "2-BLADE HEAVY WEDGE",   "3-BLADE TURBINE",   "4-BLADE CROSS WEDGE",
    "6-BLADE RAZOR TURBINE", "ASYMMETRIC OFFSET",
};

const char *const gridNames[gridVariantCount] = {
    "2X2 CROSS GRID",         "3X3 LATTICE",    "OFF-CENTER LATTICE",
    "SINGLE-WINDOW BULKHEAD", "DUAL-LANE GATE", "GATE + ROTOR COMBO",
};

const char *const familyNames[] = {"DEFAULT ROTORS", "WEDGE ROTORS", "GRID / GATE ROTORS"};

} // namespace

void RotorPreferences::clamp() {
    defaultVariant = std::clamp(defaultVariant, 0, defaultVariantCount - 1);
    wedgeVariant = std::clamp(wedgeVariant, 0, wedgeVariantCount - 1);
    gridVariant = std::clamp(gridVariant, 0, gridVariantCount - 1);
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

} // namespace overloaded::game
