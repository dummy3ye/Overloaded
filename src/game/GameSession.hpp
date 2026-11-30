#pragma once

#include <cstdint>

#include "game/ObstacleField.hpp"
#include "game/Player.hpp"

namespace overloaded::game {

// One run of the game. Pure logic: no window, no rendering, no audio.
class GameSession {
  public:
    enum class State { Playing, Dead };

    explicit GameSession(std::uint32_t seed);

    void restart();
    void update(float dt, const PlayerInput &input, bool restartRequested);

    State state() const {
        return state_;
    }
    const Player &player() const {
        return player_;
    }
    const ObstacleField &field() const {
        return field_;
    }
    ObstacleField &field() {
        return field_;
    }

    // Applies the family mix before a run starts.
    void setRotorPreferences(const RotorPreferences &preferences) {
        field_.setPreferences(preferences);
    }

    float depth() const {
        return -player_.position().y;
    }
    float bestDepth() const {
        return bestDepth_;
    }
    void setBestDepth(float value) {
        bestDepth_ = value;
    }
    bool isNewBest() const {
        return newBest_;
    }

    float difficulty() const;
    float speed01() const;
    float flash() const {
        return flash_;
    }
    float timeSinceDeath() const {
        return deathTimer_;
    }

    // Returns true exactly once after the player dies.
    bool consumeDeathEvent();

  private:
    void die();

    std::uint32_t seed_;
    std::uint32_t runCounter_ = 0;
    State state_ = State::Playing;
    Player player_;
    ObstacleField field_;
    float bestDepth_ = 0.0f;
    bool newBest_ = false;
    bool deathEvent_ = false;
    float deathTimer_ = 0.0f;
    float flash_ = 0.0f;
};

} // namespace overloaded::game
