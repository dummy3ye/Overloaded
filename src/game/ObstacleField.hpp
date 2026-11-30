#pragma once

#include <cstdint>
#include <deque>

#include <glm/glm.hpp>

#include "game/Obstacle.hpp"
#include "game/RotorCatalog.hpp"
#include "utils/Random.hpp"

namespace overloaded::game {

// Owns every live obstacle. Spawns ahead (below) the player, culls behind (above).
class ObstacleField {
  public:
    explicit ObstacleField(std::uint32_t seed);

    void reset(std::uint32_t seed);
    void update(float dt, float playerY, float difficulty);
    bool collides(float prevY, float currY, const glm::vec2 &position, float radius) const;

    void setPreferences(const RotorPreferences &preferences) {
        preferences_ = preferences;
    }
    const RotorPreferences &preferences() const {
        return preferences_;
    }

    // Ordered from highest to lowest y.
    const std::deque<Obstacle> &obstacles() const {
        return obstacles_;
    }

  private:
    utils::Random rng_;
    RotorPreferences preferences_;
    std::deque<Obstacle> obstacles_;
    float nextSpawnY_ = 0.0f;
};

} // namespace overloaded::game
