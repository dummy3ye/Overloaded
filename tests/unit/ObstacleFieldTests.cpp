#include "TestSupport.hpp"
#include "game/GameConfig.hpp"
#include "game/ObstacleField.hpp"

using namespace overloaded::game;

OV_TEST(fieldSpawnsAheadOfThePlayer) {
    ObstacleField field(1234);
    field.update(0.0f, 0.0f, 0.0f);
    OV_CHECK(!field.obstacles().empty());
    OV_CHECK(field.obstacles().front().y <= -config::firstObstacleDepth + 0.01f);
    OV_CHECK(field.obstacles().back().y <= -config::spawnAhead * 0.5f);
}

OV_TEST(fieldKeepsObstaclesOrderedTopToBottom) {
    ObstacleField field(99);
    for (float y = 0.0f; y > -800.0f; y -= 5.0f)
        field.update(0.016f, y, 0.3f);
    float previous = 1.0e9f;
    for (const Obstacle &obstacle : field.obstacles()) {
        OV_CHECK(obstacle.y < previous);
        previous = obstacle.y;
    }
}

OV_TEST(fieldCullsObstaclesAbovePlayer) {
    ObstacleField field(7);
    field.update(0.0f, 0.0f, 0.0f);
    field.update(0.0f, -1000.0f, 0.5f);
    for (const Obstacle &obstacle : field.obstacles()) {
        OV_CHECK(obstacle.y <= -1000.0f + config::despawnBehind);
    }
}
