#include "core/Backdrop.hpp"

namespace overloaded::core {

namespace {

constexpr float descentSpeed = 16.0f;   // meters per second, slow enough to read
constexpr float yawSpeed = 0.05f;       // radians per second
constexpr float previewDifficulty = 0.2f;

}  // namespace

Backdrop::Backdrop(std::uint32_t seed) : field_(seed) {
    field_.reset(seed);
    field_.update(0.0f, 0.0f, previewDifficulty);
}

void Backdrop::update(float dt) {
    distance_ += descentSpeed * dt;
    yaw_ += yawSpeed * dt;
    field_.update(dt, -distance_, previewDifficulty);
}

}  // namespace overloaded::core
