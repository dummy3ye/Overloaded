#include "game/GameSession.hpp"

#include <algorithm>

#include "game/Difficulty.hpp"
#include "game/GameConfig.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

GameSession::GameSession(std::uint32_t seed) : seed_(seed), field_(seed) {
    restart();
}

void GameSession::restart() {
    ++runCounter_;
    state_ = State::Playing;
    player_.reset();
    field_.reset(seed_ + runCounter_ * 7919u);
    newBest_ = false;
    deathEvent_ = false;
    deathTimer_ = 0.0f;
    flash_ = 0.0f;
    field_.update(0.0f, 0.0f, 0.0f); // pre spawn the first obstacles
}

float GameSession::difficulty() const {
    return difficultyForDepth(depth());
}

float GameSession::speed01() const {
    return utils::saturate((player_.fallSpeed() - 10.0f) / 60.0f);
}

bool GameSession::consumeDeathEvent() {
    const bool event = deathEvent_;
    deathEvent_ = false;
    return event;
}

void GameSession::die() {
    state_ = State::Dead;
    deathEvent_ = true;
    deathTimer_ = 0.0f;
    flash_ = 1.0f;
    if (depth() > bestDepth_) {
        bestDepth_ = depth();
        newBest_ = true;
    }
}

void GameSession::update(float dt, const PlayerInput &input, bool restartRequested) {
    if (state_ == State::Playing) {
        player_.update(dt, input, targetFallSpeed(depth()));
        field_.update(dt, player_.position().y, difficulty());
        if (field_.collides(player_.previousY(), player_.position().y, player_.lateralPosition(),
                            config::playerRadius)) {
            die();
        }
        return;
    }

    // Dead: world keeps turning in slow motion, the player is frozen.
    deathTimer_ += dt;
    field_.update(dt * 0.15f, player_.position().y, difficulty());
    flash_ = std::max(0.0f, 1.0f - deathTimer_ * 1.6f);
    if (restartRequested && deathTimer_ > 0.6f) restart();
}

} // namespace overloaded::game
