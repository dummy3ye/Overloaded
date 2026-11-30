#include "game/ObstacleField.hpp"

#include "game/Difficulty.hpp"
#include "game/GameConfig.hpp"
#include "game/ObstacleFactory.hpp"

namespace overloaded::game {

ObstacleField::ObstacleField(std::uint32_t seed) : rng_(seed) {
    reset(seed);
}

void ObstacleField::reset(std::uint32_t seed) {
    rng_.seed(seed);
    obstacles_.clear();
    nextSpawnY_ = -config::firstObstacleDepth;
}

void ObstacleField::update(float dt, float playerY, float difficulty) {
    for (Obstacle &obstacle : obstacles_)
        obstacle.update(dt);

    while (nextSpawnY_ > playerY - config::spawnAhead) {
        obstacles_.push_back(ObstacleFactory::create(rng_, nextSpawnY_, difficulty, preferences_));
        nextSpawnY_ -= obstacleSpacing(difficulty) + rng_.range(-4.0f, 6.0f);
    }

    while (!obstacles_.empty() && obstacles_.front().y > playerY + config::despawnBehind) {
        obstacles_.pop_front();
    }
}

bool ObstacleField::collides(float prevY, float currY, const glm::vec2 &position,
                             float radius) const {
    for (const Obstacle &obstacle : obstacles_) {
        if (obstacle.intersects(prevY, currY, position, radius)) return true;
    }
    return false;
}

} // namespace overloaded::game
