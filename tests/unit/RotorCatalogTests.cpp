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

OV_TEST(factoryBuildsEveryWedgeVariant) {
    overloaded::utils::Random rng(12);
    const int expectedArms[wedgeVariantCount] = {2, 3, 4, 6, 3};
    for (int variant = 0; variant < wedgeVariantCount; ++variant) {
        const Obstacle obstacle =
            ObstacleFactory::createFamily(RotorFamily::Wedge, rng, -10.0f, 0.2f, variant);
        OV_CHECK(obstacle.layers.size() == 1);
        OV_CHECK(obstacle.layers.front().arms.size() ==
                 static_cast<std::size_t>(expectedArms[variant]));
        for (const RotorArm &arm : obstacle.layers.front().arms)
            OV_CHECK(arm.wedge);
    }
}

OV_TEST(factoryBuildsEveryDefaultVariant) {
    overloaded::utils::Random rng(14);
    const std::size_t expectedLayers[defaultVariantCount] = {1, 1, 2, 2};
    for (int variant = 0; variant < defaultVariantCount; ++variant) {
        const Obstacle obstacle =
            ObstacleFactory::createFamily(RotorFamily::Default, rng, -10.0f, 0.2f, variant);
        OV_CHECK(obstacle.layers.size() == expectedLayers[variant]);
    }
}

OV_TEST(factoryBuildsEveryGridVariant) {
    overloaded::utils::Random rng(13);
    const std::size_t expectedLayers[gridVariantCount] = {1, 1, 1, 1, 1, 2};
    const std::size_t expectedGateArms[gridVariantCount] = {2, 4, 4, 4, 5, 4};
    for (int variant = 0; variant < gridVariantCount; ++variant) {
        const Obstacle obstacle =
            ObstacleFactory::createFamily(RotorFamily::Grid, rng, -10.0f, 0.2f, variant);
        OV_CHECK(obstacle.layers.size() == expectedLayers[variant]);
        OV_CHECK(obstacle.layers.front().arms.size() == expectedGateArms[variant]);
    }
}

OV_TEST(factoryUsesTheSelectedEnabledFamilyVariant) {
    RotorPreferences preferences;
    preferences.defaultEnabled = false;
    preferences.wedgeEnabled = true;
    preferences.wedgeVariant = 3;
    overloaded::utils::Random rng(15);

    const Obstacle obstacle = ObstacleFactory::create(rng, -10.0f, 0.2f, preferences);
    OV_CHECK(obstacle.layers.size() == 1);
    OV_CHECK(obstacle.layers.front().arms.size() == 6);
    for (const RotorArm &arm : obstacle.layers.front().arms)
        OV_CHECK(arm.wedge);
}

OV_TEST(singleWindowGateDoesNotBlockItsOpenCenter) {
    overloaded::utils::Random rng(16);
    const Obstacle obstacle =
        ObstacleFactory::createFamily(RotorFamily::Grid, rng, -10.0f, 0.2f, 3);
    OV_CHECK(obstacle.layers.size() == 1);
    OV_CHECK(!layerIntersects(obstacle.layers.front(), {0.0f, 0.0f}, 0.3f));
    OV_CHECK(layerIntersects(obstacle.layers.front(), {-2.0f, 0.0f}, 0.3f));
}
