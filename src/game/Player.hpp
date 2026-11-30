#pragma once

#include <glm/glm.hpp>

namespace overloaded::game {

struct PlayerInput {
    glm::vec2 move{0.0f}; // x: strafe right, y: forward (relative to view yaw)
    glm::vec2 look{0.0f}; // radians this frame: x yaw, y tilt away from straight down
    bool dive = false;
    bool brake = false;
};

class Player {
  public:
    Player() {
        reset();
    }

    void reset();
    void update(float dt, const PlayerInput &input, float targetFallSpeed);

    const glm::vec3 &position() const {
        return position_;
    }
    glm::vec2 lateralPosition() const {
        return {position_.x, position_.z};
    }
    const glm::vec2 &lateralVelocity() const {
        return lateralVelocity_;
    }
    float previousY() const {
        return previousY_;
    }
    float fallSpeed() const {
        return fallSpeed_;
    }
    float yaw() const {
        return yaw_;
    }
    float tilt() const {
        return tilt_;
    }

  private:
    glm::vec3 position_{0.0f};
    glm::vec2 lateralVelocity_{0.0f};
    float previousY_ = 0.0f;
    float fallSpeed_ = 0.0f;
    float yaw_ = 0.0f;
    float tilt_ = 0.0f;
};

} // namespace overloaded::game
