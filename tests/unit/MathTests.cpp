#include "TestSupport.hpp"
#include "game/Difficulty.hpp"
#include "utils/MathUtils.hpp"
#include "utils/Random.hpp"

using namespace overloaded;

OV_TEST(approachNeverOvershoots) {
    OV_CHECK(utils::approach(0.0f, 1.0f, 5.0f) == 1.0f);
    OV_CHECK(utils::approach(2.0f, 1.0f, 0.5f) == 1.5f);
}

OV_TEST(wrapAngleStaysInRange) {
    const float a = utils::wrapAngle(-0.5f);
    OV_CHECK(a >= 0.0f && a < utils::twoPi);
    OV_CHECK(utils::wrapAngle(utils::twoPi * 3.0f + 0.25f) < 0.3f);
}

OV_TEST(difficultyIsMonotonic) {
    float previous = -1.0f;
    for (float depth = 0.0f; depth < 6000.0f; depth += 100.0f) {
        const float d = game::difficultyForDepth(depth);
        OV_CHECK(d >= previous && d <= 1.0f);
        previous = d;
    }
    OV_CHECK(game::targetFallSpeed(0.0f) < game::targetFallSpeed(3000.0f));
}

OV_TEST(randomIsDeterministicPerSeed) {
    utils::Random a(42), b(42);
    for (int i = 0; i < 20; ++i)
        OV_CHECK(a.rangeInt(0, 1000) == b.rangeInt(0, 1000));
}
