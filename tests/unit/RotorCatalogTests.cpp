#include "TestSupport.hpp"
#include "game/Collision.hpp"
#include "game/ObstacleFactory.hpp"

using namespace overloaded::game;

OV_TEST(rotorFamiliesCanBeMixedWithoutDisablingEveryFamily) {
    RotorPreferences preferences;
    OV_CHECK(!preferences.toggleFamily(RotorFamily::Default));
    OV_CHECK(preferences.toggleFamily(RotorFamily::Wedge));
    OV_CHECK(preferences.toggleFamily(RotorFamily::Grid));
    OV_CHECK(preferences.defaultEnabled);
    OV_CHECK(preferences.wedgeEnabled);
    OV_CHECK(preferences.gridEnabled);
    OV_CHECK(preferences.toggleFamily(RotorFamily::Default));
    OV_CHECK(!preferences.defaultEnabled);
    OV_CHECK(preferences.anyEnabled());
    OV_CHECK(preferences.toggleFamily(RotorFamily::Grid));
    OV_CHECK(!preferences.gridEnabled);
    OV_CHECK(!preferences.toggleFamily(RotorFamily::Wedge));
    OV_CHECK(preferences.anyEnabled());
}

OV_TEST(rotorVariantsCycleInBothDirections) {
    RotorPreferences preferences;
    preferences.cycleVariant(RotorFamily::Default, -1);
    preferences.cycleVariant(RotorFamily::Wedge, -1);
    preferences.cycleVariant(RotorFamily::Grid, 1);
    OV_CHECK(preferences.defaultVariant == defaultVariantCount - 1);
    OV_CHECK(preferences.wedgeVariant == wedgeVariantCount - 1);
    OV_CHECK(preferences.gridVariant == 1);
}

OV_TEST(rotorThemesCycleAndSampleColors) {
    RotorPreferences preferences;
    OV_CHECK(preferences.theme == PaletteTheme::Classic);
    preferences.cycleTheme(1);
    OV_CHECK(preferences.theme == PaletteTheme::Cyberpunk);
    preferences.cycleTheme(-1);
    OV_CHECK(preferences.theme == PaletteTheme::Classic);
    preferences.cycleTheme(-1);
    OV_CHECK(preferences.theme == static_cast<PaletteTheme>(paletteThemeCount - 1));

    for (int t = 0; t < paletteThemeCount; ++t) {
        const auto theme = static_cast<PaletteTheme>(t);
        OV_CHECK(themeColorCount(theme) > 0);
        const glm::vec3 color = themeSampleColor(theme, 0);
        OV_CHECK(color.r >= 0.0f && color.r <= 1.0f);
    }
}

OV_TEST(factoryBuildsEveryWedgeVariant) {
    overloaded::utils::Random rng(12);
    // Concrete wedge variants are indices 1..5
    const int expectedArms[] = {2, 3, 4, 6, 3};
    for (int variant = 1; variant < wedgeVariantCount; ++variant) {
        const Obstacle obstacle =
            ObstacleFactory::createFamily(RotorFamily::Wedge, rng, -10.0f, 0.2f, variant);
        OV_CHECK(obstacle.layers.size() == 1);
        OV_CHECK(obstacle.layers.front().arms.size() ==
                 static_cast<std::size_t>(expectedArms[variant - 1]));
        for (const RotorArm &arm : obstacle.layers.front().arms)
            OV_CHECK(arm.wedge);
    }

    // Variant 0 is ALL (MIXED), which creates a valid wedge obstacle
    const Obstacle allObstacle =
        ObstacleFactory::createFamily(RotorFamily::Wedge, rng, -10.0f, 0.2f, 0);
    OV_CHECK(allObstacle.layers.size() == 1);
    OV_CHECK(!allObstacle.layers.front().arms.empty());
}

OV_TEST(factoryBuildsEveryDefaultVariant) {
    overloaded::utils::Random rng(14);
    // Concrete default variants are indices 1..4
    const std::size_t expectedLayers[] = {1, 1, 2, 2};
    for (int variant = 1; variant < defaultVariantCount; ++variant) {
        const Obstacle obstacle =
            ObstacleFactory::createFamily(RotorFamily::Default, rng, -10.0f, 0.2f, variant);
        OV_CHECK(obstacle.layers.size() == expectedLayers[variant - 1]);
    }

    // Variant 0 is ALL (MIXED)
    const Obstacle allObstacle =
        ObstacleFactory::createFamily(RotorFamily::Default, rng, -10.0f, 0.2f, 0);
    OV_CHECK(!allObstacle.layers.empty());
}

OV_TEST(factoryBuildsEveryGridVariant) {
    overloaded::utils::Random rng(13);
    // Concrete grid variants are indices 1..6
    const std::size_t expectedLayers[] = {1, 1, 1, 1, 1, 2};
    const std::size_t expectedGateArms[] = {2, 4, 4, 4, 5, 4};
    for (int variant = 1; variant < gridVariantCount; ++variant) {
        const Obstacle obstacle =
            ObstacleFactory::createFamily(RotorFamily::Grid, rng, -10.0f, 0.2f, variant);
        OV_CHECK(obstacle.layers.size() == expectedLayers[variant - 1]);
        OV_CHECK(obstacle.layers.front().arms.size() == expectedGateArms[variant - 1]);
    }

    // Variant 0 is ALL (MIXED)
    const Obstacle allObstacle =
        ObstacleFactory::createFamily(RotorFamily::Grid, rng, -10.0f, 0.2f, 0);
    OV_CHECK(!allObstacle.layers.empty());
}

OV_TEST(factoryUsesTheSelectedEnabledFamilyVariant) {
    RotorPreferences preferences;
    preferences.defaultEnabled = false;
    preferences.wedgeEnabled = true;
    preferences.wedgeVariant = 4; // 6-blade razor turbine (concrete variant 4, sub-index 3)
    overloaded::utils::Random rng(15);

    const Obstacle obstacle = ObstacleFactory::create(rng, -10.0f, 0.2f, preferences);
    OV_CHECK(obstacle.layers.size() == 1);
    OV_CHECK(obstacle.layers.front().arms.size() == 6);
    for (const RotorArm &arm : obstacle.layers.front().arms)
        OV_CHECK(arm.wedge);
}

OV_TEST(singleWindowGateDoesNotBlockItsOpenCenter) {
    overloaded::utils::Random rng(16);
    // Single window bulkhead is concrete variant 4
    const Obstacle obstacle =
        ObstacleFactory::createFamily(RotorFamily::Grid, rng, -10.0f, 0.2f, 4);
    OV_CHECK(obstacle.layers.size() == 1);
    OV_CHECK(!layerIntersects(obstacle.layers.front(), {0.0f, 0.0f}, 0.3f));
    OV_CHECK(layerIntersects(obstacle.layers.front(), {-2.0f, 0.0f}, 0.3f));
}

OV_TEST(gateAndRotorComboAllowsCenterPassage) {
    overloaded::utils::Random rng(17);
    // Gate + Rotor Combo is concrete variant 6
    const Obstacle obstacle =
        ObstacleFactory::createFamily(RotorFamily::Grid, rng, -10.0f, 0.2f, 6);
    OV_CHECK(obstacle.layers.size() == 2);
    // Neither the bulkhead nor the perimeter ring rotor blocks the central eye (0, 0)
    for (const RotorLayer &layer : obstacle.layers) {
        OV_CHECK(!layerIntersects(layer, {0.0f, 0.0f}, 0.30f));
    }
}

OV_TEST(preferencesResetToDefaultsWorks) {
    RotorPreferences prefs;
    prefs.defaultEnabled = false;
    prefs.wedgeEnabled = true;
    prefs.gridEnabled = true;
    prefs.defaultVariant = 2;
    prefs.wedgeVariant = 3;
    prefs.theme = PaletteTheme::Cyberpunk;

    prefs.resetToDefaults();
    OV_CHECK(prefs.defaultEnabled);
    OV_CHECK(!prefs.wedgeEnabled);
    OV_CHECK(!prefs.gridEnabled);
    OV_CHECK(prefs.defaultVariant == 0); // 0 = ALL (MIXED)
    OV_CHECK(prefs.wedgeVariant == 0);
    OV_CHECK(prefs.gridVariant == 0);
    OV_CHECK(prefs.theme == PaletteTheme::Classic);
}
