#pragma once

#include "game/Obstacle.hpp"
#include "utils/Random.hpp"

namespace overloaded::game {

enum class RotorKind {
    Propeller,       // full span blades, slip through the gaps
    ShortFan,        // short blades, hug the wall to get around
    OffsetPair,      // two counter rotating fans left and right of center
    DoubleCounter    // two full span propellers stacked, spinning opposite ways
};

class ObstacleFactory {
public:
    static Obstacle create(utils::Random& rng, float y, float difficulty);
    static Obstacle createOfKind(RotorKind kind, utils::Random& rng, float y, float difficulty);
    static RotorKind pickKind(utils::Random& rng, float difficulty);
};

}  // namespace overloaded::game
