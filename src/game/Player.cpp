#include "game/Player.hpp"

#include <algorithm>
#include <cmath>

#include "game/GameConfig.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

void Player::reset() {
    position_ = {0.0f, 0.0f, 0.0f};
    previousY_ = 0.0f;
    lateralVelocity_ = {0.0f, 0.0f};
    fallSpeed_ = config::startFallSpeed;
    yaw_ = 0.0f;
    tilt_ = 0.0f;
}

void Player::update(float dt, const PlayerInput& input, float targetFallSpeed) {
    yaw_ += input.look.x;
    tilt_ = std::clamp(tilt_ + input.look.y, 0.0f, config::maxTilt);

    // Same basis the camera uses, so "forward" matches what the player sees.
    const glm::vec2 forward(std::sin(yaw_), -std::cos(yaw_));
    const glm::vec2 right(std::cos(yaw_), std::sin(yaw_));

    glm::vec2 wish = right * input.move.x + forward * input.move.y;
    if (glm::dot(wish, wish) > 1.0f) wish = glm::normalize(wish);

    lateralVelocity_ += wish * config::lateralAcceleration * dt;
    lateralVelocity_ *= std::exp(-config::lateralDrag * dt);

    const float speed = glm::length(lateralVelocity_);
    if (speed > config::lateralMaxSpeed) lateralVelocity_ *= config::lateralMaxSpeed / speed;

    glm::vec2 lateral = lateralPosition() + lateralVelocity_ * dt;

    // Slide along the shaft wall.
    const float limit = config::tunnelRadius - config::playerRadius;
    const float distance = glm::length(lateral);
    if (distance > limit) {
        const glm::vec2 normal = lateral / distance;
        lateral = normal * limit;
        const float outward = glm::dot(lateralVelocity_, normal);
        if (outward > 0.0f) lateralVelocity_ -= normal * outward;
    }
    position_.x = lateral.x;
    position_.z = lateral.y;

    float target = targetFallSpeed;
    if (input.dive) target *= config::diveMultiplier;
    if (input.brake) target *= config::brakeMultiplier;
    const float rate = (target > fallSpeed_) ? config::fallAcceleration : config::fallDeceleration;
    fallSpeed_ = utils::approach(fallSpeed_, target, rate * dt);

    previousY_ = position_.y;
    position_.y -= fallSpeed_ * dt;
}

}  // namespace overloaded::game
