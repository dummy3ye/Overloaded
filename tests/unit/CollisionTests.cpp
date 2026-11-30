#include "TestSupport.hpp"
#include "game/Collision.hpp"
#include "game/Obstacle.hpp"

using namespace overloaded::game;

OV_TEST(circleHitsAndMissesBar) {
    OV_CHECK(circleIntersectsBar({3.0f, 0.0f}, 0.3f, 0.0f, 6.0f, 0.5f));
    OV_CHECK(circleIntersectsBar({3.0f, 0.7f}, 0.3f, 0.0f, 6.0f, 0.5f));
    OV_CHECK(!circleIntersectsBar({3.0f, 1.2f}, 0.3f, 0.0f, 6.0f, 0.5f));
    OV_CHECK(!circleIntersectsBar({7.0f, 0.0f}, 0.3f, 0.0f, 6.0f, 0.5f));
}

OV_TEST(verticalSweepCatchesFastFall) {
    // A 1.2 m step passes straight through a 0.45 m slab, the sweep must still catch it.
    OV_CHECK(verticalOverlap(0.6f, -0.6f, 0.3f, 0.0f, 0.45f));
    OV_CHECK(!verticalOverlap(5.0f, 3.8f, 0.3f, 0.0f, 0.45f));
}

static RotorLayer singleArmLayer(float angle) {
    RotorLayer layer;
    layer.angle = angle;
    layer.hubRadius = 0.5f;
    RotorArm arm;
    arm.outerRadius = 6.0f;
    arm.halfWidth = 0.4f;
    layer.arms.push_back(arm);
    return layer;
}

OV_TEST(armRotationMovesTheHitbox) {
    // Arm along +x: a player at (4, 0) is hit, a player at (0, 4) is not.
    RotorLayer layer = singleArmLayer(0.0f);
    OV_CHECK(layerIntersects(layer, {4.0f, 0.0f}, 0.3f));
    OV_CHECK(!layerIntersects(layer, {0.0f, 4.0f}, 0.3f));

    // Rotated a quarter turn the arm points along +z, swapping the results.
    layer.angle = 1.57079632679f;
    OV_CHECK(!layerIntersects(layer, {4.0f, 0.0f}, 0.3f));
    OV_CHECK(layerIntersects(layer, {0.0f, 4.0f}, 0.3f));
}

OV_TEST(hubBlocksTheCenter) {
    RotorLayer layer = singleArmLayer(0.0f);
    layer.arms.clear();
    OV_CHECK(layerIntersects(layer, {0.2f, 0.2f}, 0.3f));
    OV_CHECK(!layerIntersects(layer, {2.0f, 2.0f}, 0.3f));
}

OV_TEST(obstacleIgnoresPlayersOutsideItsSlab) {
    Obstacle obstacle;
    obstacle.y = -50.0f;
    obstacle.layers.push_back(singleArmLayer(0.0f));
    OV_CHECK(!obstacle.intersects(-10.0f, -11.0f, {4.0f, 0.0f}, 0.3f));
    OV_CHECK(obstacle.intersects(-49.5f, -50.5f, {4.0f, 0.0f}, 0.3f));
}
