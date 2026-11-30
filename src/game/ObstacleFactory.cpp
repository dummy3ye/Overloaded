#include "game/ObstacleFactory.hpp"

#include <cmath>

#include "game/GameConfig.hpp"
#include "game/generated/Palette.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

namespace {

glm::vec3 paletteColor(int index) {
    const auto& c = palette::neon[static_cast<std::size_t>(index) % palette::neon.size()];
    return {c[0], c[1], c[2]};
}

RotorLayer makeRotor(utils::Random& rng, const glm::vec2& hub, int armCount, float outer,
                     float halfWidth, float angularSpeed, const glm::vec3& colorA,
                     const glm::vec3& colorB, float yOffset) {
    RotorLayer layer;
    layer.yOffset = yOffset;
    layer.thickness = config::rotorThickness;
    layer.hub = hub;
    layer.hubRadius = 0.9f;
    layer.angle = rng.range(0.0f, utils::twoPi);
    layer.angularSpeed = angularSpeed;
    layer.hubColor = colorA;
    for (int i = 0; i < armCount; ++i) {
        RotorArm arm;
        arm.angleOffset = utils::twoPi * static_cast<float>(i) / static_cast<float>(armCount);
        arm.innerRadius = 0.0f;
        arm.outerRadius = outer;
        arm.halfWidth = halfWidth;
        arm.color = (i % 2 == 0) ? colorA : colorB;
        layer.arms.push_back(arm);
    }
    return layer;
}

}  // namespace

RotorKind ObstacleFactory::pickKind(utils::Random& rng, float difficulty) {
    const float wPropeller = 4.0f;
    const float wShortFan = 3.0f;
    const float wOffset = 2.0f;
    const float wDouble = 3.5f * utils::smoothstep(0.15f, 0.6f, difficulty);
    const float total = wPropeller + wShortFan + wOffset + wDouble;

    float roll = rng.range(0.0f, total);
    if ((roll -= wPropeller) < 0.0f) return RotorKind::Propeller;
    if ((roll -= wShortFan) < 0.0f) return RotorKind::ShortFan;
    if ((roll -= wOffset) < 0.0f) return RotorKind::OffsetPair;
    return RotorKind::DoubleCounter;
}

Obstacle ObstacleFactory::create(utils::Random& rng, float y, float difficulty) {
    return createOfKind(pickKind(rng, difficulty), rng, y, difficulty);
}

Obstacle ObstacleFactory::createOfKind(RotorKind kind, utils::Random& rng, float y, float difficulty) {
    const float R = config::tunnelRadius;
    const int paletteSize = static_cast<int>(palette::neon.size());

    const glm::vec3 primary = paletteColor(rng.rangeInt(0, paletteSize - 1));
    const glm::vec3 secondary = rng.chance(0.5f) ? paletteColor(rng.rangeInt(0, paletteSize - 1)) : primary;
    const float direction = rng.sign();
    const float baseSpeed = utils::lerp(0.9f, 2.6f, difficulty) * rng.range(0.8f, 1.15f);

    Obstacle obstacle;
    obstacle.y = y;

    switch (kind) {
        case RotorKind::Propeller: {
            const int arms = rng.rangeInt(2, 3 + static_cast<int>(difficulty * 2.0f));
            obstacle.layers.push_back(makeRotor(rng, {0.0f, 0.0f}, arms, R * 0.98f,
                                                rng.range(0.35f, 0.55f), direction * baseSpeed,
                                                primary, secondary, 0.0f));
            break;
        }
        case RotorKind::ShortFan: {
            const int arms = rng.rangeInt(3, 6);
            const float outer = R * utils::lerp(0.55f, 0.72f, difficulty);
            obstacle.layers.push_back(makeRotor(rng, {0.0f, 0.0f}, arms, outer,
                                                rng.range(0.4f, 0.7f), direction * baseSpeed * 1.2f,
                                                primary, secondary, 0.0f));
            break;
        }
        case RotorKind::OffsetPair: {
            const float heading = rng.range(0.0f, utils::twoPi);
            const float offset = rng.range(3.0f, 3.6f);
            const glm::vec2 hubA = offset * glm::vec2(std::cos(heading), std::sin(heading));
            const int arms = rng.rangeInt(2, 3);
            const float outer = rng.range(3.0f, 3.6f);
            const float width = rng.range(0.4f, 0.6f);
            obstacle.layers.push_back(makeRotor(rng, hubA, arms, outer, width,
                                                direction * baseSpeed * 1.1f, primary, secondary, 0.0f));
            obstacle.layers.push_back(makeRotor(rng, -hubA, arms, outer, width,
                                                -direction * baseSpeed * 1.1f, secondary, primary, 0.0f));
            break;
        }
        case RotorKind::DoubleCounter: {
            const int arms = rng.rangeInt(2, 3);
            obstacle.layers.push_back(makeRotor(rng, {0.0f, 0.0f}, arms, R * 0.98f, 0.4f,
                                                direction * baseSpeed, primary, primary, 0.0f));
            obstacle.layers.push_back(makeRotor(rng, {0.0f, 0.0f}, arms, R * 0.98f, 0.4f,
                                                -direction * baseSpeed, secondary, secondary, -2.6f));
            break;
        }
    }
    return obstacle;
}

}  // namespace overloaded::game
