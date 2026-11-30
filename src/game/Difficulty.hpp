#pragma once

#include <cmath>

#include "game/GameConfig.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

// 0 at the top of the shaft, 1 at config::difficultyDepth meters and below.
inline float difficultyForDepth(float depthMeters) {
    return utils::saturate(depthMeters / config::difficultyDepth);
}

inline float targetFallSpeed(float depthMeters) {
    const float d = std::pow(difficultyForDepth(depthMeters), 0.8f);
    return utils::lerp(config::startFallSpeed, config::maxFallSpeed, d);
}

inline float obstacleSpacing(float difficulty) {
    return utils::lerp(config::spacingEasy, config::spacingHard, difficulty);
}

}  // namespace overloaded::game
