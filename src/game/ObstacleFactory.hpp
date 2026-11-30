#pragma once

#include "game/Obstacle.hpp"
#include "game/RotorCatalog.hpp"
#include "utils/Random.hpp"

namespace overloaded::game {

enum class RotorKind {
    Propeller,    // full span blades, slip through the gaps
    ShortFan,     // short blades, hug the wall to get around
    OffsetPair,   // two counter rotating fans left and right of center
    DoubleCounter // two full span propellers stacked, spinning opposite ways
};

class ObstacleFactory {
  public:
    // Spawns according to the player's enabled families.
    static Obstacle create(utils::Random &rng, float y, float difficulty,
                           const RotorPreferences &preferences);
    static Obstacle create(utils::Random &rng, float y, float difficulty);

    // Builds one family and variant (0 = ALL, 1..N = specific), used for spawning and previews.
    static Obstacle createFamily(RotorFamily family, utils::Random &rng, float y, float difficulty,
                                 int variant, PaletteTheme theme = PaletteTheme::Classic);

    static Obstacle createOfKind(RotorKind kind, utils::Random &rng, float y, float difficulty,
                                 PaletteTheme theme = PaletteTheme::Classic);
    static RotorKind pickKind(utils::Random &rng, float difficulty);
};

} // namespace overloaded::game
