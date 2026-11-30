#include <cmath>
#include <string>

#include "TestSupport.hpp"
#include "core/Settings.hpp"

using namespace overloaded::core;

namespace {

bool nearly(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

} // namespace

OV_TEST(settingsDefaultToSaneValues) {
    const Settings settings;
    OV_CHECK(nearly(settings.mouseSensitivity, 1.0f));
    OV_CHECK(nearly(settings.volume, 0.8f));
    OV_CHECK(nearly(settings.cameraMotion, 1.0f));
    OV_CHECK(!settings.fullscreen);
    OV_CHECK(settings.vsync);
}

OV_TEST(settingsRoundTripThroughText) {
    Settings original;
    original.mouseSensitivity = 1.25f;
    original.volume = 0.4f;
    original.cameraMotion = 0.65f;
    original.fullscreen = true;
    original.vsync = false;
    original.rotors.defaultEnabled = false;
    original.rotors.wedgeEnabled = true;
    original.rotors.gridEnabled = true;
    original.rotors.defaultVariant = 3;
    original.rotors.wedgeVariant = 4;
    original.rotors.gridVariant = 5;
    original.rotors.theme = overloaded::game::PaletteTheme::Cyberpunk;

    const Settings restored = Settings::parse(original.serialize());
    OV_CHECK(nearly(restored.mouseSensitivity, original.mouseSensitivity));
    OV_CHECK(nearly(restored.volume, original.volume));
    OV_CHECK(nearly(restored.cameraMotion, original.cameraMotion));
    OV_CHECK(restored.fullscreen == original.fullscreen);
    OV_CHECK(restored.vsync == original.vsync);
    OV_CHECK(restored.rotors.defaultEnabled == original.rotors.defaultEnabled);
    OV_CHECK(restored.rotors.wedgeEnabled == original.rotors.wedgeEnabled);
    OV_CHECK(restored.rotors.gridEnabled == original.rotors.gridEnabled);
    OV_CHECK(restored.rotors.defaultVariant == original.rotors.defaultVariant);
    OV_CHECK(restored.rotors.wedgeVariant == original.rotors.wedgeVariant);
    OV_CHECK(restored.rotors.gridVariant == original.rotors.gridVariant);
    OV_CHECK(restored.rotors.theme == original.rotors.theme);
}

OV_TEST(settingsIgnoreUnknownAndMalformedLines) {
    const Settings settings = Settings::parse("# comment\n"
                                              "not a pair\n"
                                              "volume=louder\n"
                                              "sprintSpeed=9\n"
                                              "vsync=off\n"
                                              "  cameraMotion = 0.5  \n");

    OV_CHECK(nearly(settings.volume, 0.8f));       // malformed value keeps the default
    OV_CHECK(nearly(settings.cameraMotion, 0.5f)); // trimmed key and value
    OV_CHECK(!settings.vsync);
    OV_CHECK(nearly(settings.mouseSensitivity, 1.0f));
}

OV_TEST(settingsClampOutOfRangeValues) {
    const Settings settings = Settings::parse("mouseSensitivity=99\n"
                                              "volume=-3\n"
                                              "cameraMotion=7\n");

    OV_CHECK(nearly(settings.mouseSensitivity, 3.0f));
    OV_CHECK(nearly(settings.volume, 0.0f));
    OV_CHECK(nearly(settings.cameraMotion, 1.0f));
}

OV_TEST(settingsClampRotorVariantsAndKeepOneFamilyEnabled) {
    const Settings settings = Settings::parse("defaultRotors=off\n"
                                              "wedgeRotors=off\n"
                                              "gridRotors=off\n"
                                              "defaultRotorVariant=99\n"
                                              "wedgeRotorVariant=-4\n"
                                              "gridRotorVariant=99\n");

    OV_CHECK(settings.rotors.defaultEnabled);
    OV_CHECK(settings.rotors.anyEnabled());
    OV_CHECK(settings.rotors.defaultVariant == overloaded::game::defaultVariantCount - 1);
    OV_CHECK(settings.rotors.wedgeVariant == 0);
    OV_CHECK(settings.rotors.gridVariant == overloaded::game::gridVariantCount - 1);
}
