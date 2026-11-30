#pragma once

#include <cstdint>
#include <deque>

#include "game/Obstacle.hpp"
#include "game/ObstacleField.hpp"

namespace overloaded::core {

// A slow, collision free descent used behind the menus. It reuses the real
// obstacle field, so the title screen shows genuine rotor layouts instead of
// a separate fake scene.
class Backdrop {
  public:
    explicit Backdrop(std::uint32_t seed);

    void update(float dt);

    float distance() const {
        return distance_;
    }
    float yaw() const {
        return yaw_;
    }
    const std::deque<game::Obstacle> &obstacles() const {
        return field_.obstacles();
    }

  private:
    game::ObstacleField field_;
    float distance_ = 0.0f;
    float yaw_ = 0.0f;
};

} // namespace overloaded::core
