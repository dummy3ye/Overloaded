#include "game/ObstacleFactory.hpp"

#include <algorithm>
#include <cmath>

#include "game/GameConfig.hpp"
#include "game/generated/Palette.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

namespace {

glm::vec3 paletteColor(int index) {
    const auto &c = palette::neon[static_cast<std::size_t>(index) % palette::neon.size()];
    return {c[0], c[1], c[2]};
}

RotorArm makeArm(float angleOffset, float inner, float outer, float halfWidth,
                 const glm::vec3 &color) {
    RotorArm arm;
    arm.angleOffset = angleOffset;
    arm.innerRadius = inner;
    arm.outerRadius = outer;
    arm.halfWidth = halfWidth;
    arm.innerHalfWidth = halfWidth;
    arm.color = color;
    return arm;
}

RotorArm makeWedgeArm(float angleOffset, float inner, float outer, float halfWidth,
                      const glm::vec3 &color) {
    RotorArm arm = makeArm(angleOffset, inner, outer, halfWidth, color);
    arm.wedge = true;
    arm.innerHalfWidth = halfWidth * config::wedgeTaper;
    return arm;
}

RotorArm makePanel(float angleOffset, float inner, float outer, float halfWidth,
                   const glm::vec2 &offset, const glm::vec3 &color) {
    RotorArm arm = makeArm(angleOffset, inner, outer, halfWidth, color);
    arm.offset = offset;
    return arm;
}

RotorLayer makeRotor(const glm::vec2 &hub, float yOffset) {
    RotorLayer layer;
    layer.yOffset = yOffset;
    layer.thickness = config::rotorThickness;
    layer.hub = hub;
    layer.baseHub = hub;
    layer.hubRadius = 0.85f;
    return layer;
}

RotorLayer makeGate(float thickness, const glm::vec3 &color) {
    RotorLayer layer;
    layer.thickness = thickness;
    layer.hub = {0.0f, 0.0f};
    layer.baseHub = {0.0f, 0.0f};
    layer.hubRadius = 0.0f; // gates have no centre disc, only their bars
    layer.hubColor = color;
    layer.angularSpeed = 0.0f;
    return layer;
}

void applySpin(RotorLayer &layer, utils::Random &rng, float difficulty, float direction,
               float baseSpeed) {
    layer.angularSpeed = direction * baseSpeed;
    if (difficulty > 0.30f && rng.chance(0.16f)) {
        layer.spinMode = SpinMode::Pulse;
        layer.spinVariation = rng.range(0.35f, 0.65f);
        layer.spinFrequency = rng.range(0.35f, 0.75f);
    } else if (difficulty > 0.45f && rng.chance(0.12f)) {
        layer.spinMode = SpinMode::Alternating;
        layer.spinFrequency = rng.range(0.12f, 0.26f);
    }
}

void addWedgeRing(RotorLayer &layer, int armCount, float outer, float halfWidth,
                  const glm::vec3 &colorA, const glm::vec3 &colorB) {
    for (int i = 0; i < armCount; ++i) {
        const float angle = utils::twoPi * static_cast<float>(i) / static_cast<float>(armCount);
        layer.arms.push_back(
            makeWedgeArm(angle, 0.0f, outer, halfWidth, (i % 2 == 0) ? colorA : colorB));
    }
}

// The rolling key is only used for colour and phase decisions, so a preview and
// a live run stay visually stable while the player changes settings.
RotorLayer makeBulkhead(utils::Random &rng, const glm::vec3 &colorA, const glm::vec3 &colorB,
                        float windowHalfX, float windowHalfZ, float slideAmplitude,
                        float slideSpeed) {
    const float R = config::tunnelRadius;
    const float reach = R + std::abs(slideAmplitude) + 0.8f;
    RotorLayer layer = makeGate(config::rotorThickness * 1.25f, colorA);

    // Left and right panels run the full height, so a horizontal slide can never
    // open a sliver beside the window.
    layer.arms.push_back(makePanel(0.0f, -reach, -windowHalfX, reach, {0.0f, 0.0f}, colorA));
    layer.arms.push_back(makePanel(0.0f, windowHalfX, reach, reach, {0.0f, 0.0f}, colorB));

    // Top and bottom panels fill the window band.
    const float centre = (windowHalfZ + reach) * 0.5f;
    const float half = (reach - windowHalfZ) * 0.5f;
    layer.arms.push_back(makePanel(0.0f, -windowHalfX, windowHalfX, half, {0.0f, centre}, colorB));
    layer.arms.push_back(makePanel(0.0f, -windowHalfX, windowHalfX, half, {0.0f, -centre}, colorA));

    layer.slideAmplitude = {slideAmplitude, 0.0f};
    layer.slideSpeed = slideSpeed;
    layer.slidePhase = rng.range(0.0f, utils::twoPi);
    return layer;
}

RotorLayer makeCrossGrid(const glm::vec3 &colorA, const glm::vec3 &colorB) {
    const float R = config::tunnelRadius * 0.995f;
    RotorLayer layer = makeGate(config::rotorThickness, colorA);
    layer.arms.push_back(makePanel(0.0f, -R, R, 0.30f, {0.0f, 0.0f}, colorA));
    layer.arms.push_back(makePanel(utils::pi * 0.5f, -R, R, 0.30f, {0.0f, 0.0f}, colorB));
    return layer;
}

RotorLayer makeLattice(const glm::vec3 &colorA, const glm::vec3 &colorB, float firstOffset,
                       float secondOffset) {
    const float R = config::tunnelRadius * 0.995f;
    RotorLayer layer = makeGate(config::rotorThickness, colorA);
    layer.arms.push_back(makePanel(utils::pi * 0.5f, -R, R, 0.24f, {firstOffset, 0.0f}, colorA));
    layer.arms.push_back(makePanel(utils::pi * 0.5f, -R, R, 0.24f, {secondOffset, 0.0f}, colorB));
    layer.arms.push_back(makePanel(0.0f, -R, R, 0.24f, {0.0f, firstOffset}, colorB));
    layer.arms.push_back(makePanel(0.0f, -R, R, 0.24f, {0.0f, secondOffset}, colorA));
    return layer;
}

Obstacle createWedgeFamily(utils::Random &rng, float y, float difficulty, int variant,
                           const glm::vec3 &primary, const glm::vec3 &secondary, float direction,
                           float baseSpeed) {
    const float R = config::tunnelRadius;
    Obstacle obstacle;
    obstacle.y = y;

    RotorLayer layer = makeRotor({0.0f, 0.0f}, 0.0f);
    layer.angle = rng.range(0.0f, utils::twoPi);
    layer.hubColor = primary;

    switch (variant) {
    case 0: // 2-blade wedge
        addWedgeRing(layer, 2, R * 0.98f, 0.98f, primary, secondary);
        break;
    case 1: // 3-blade turbine
        addWedgeRing(layer, 3, R * 0.97f, 0.74f, primary, secondary);
        break;
    case 2: // 4-blade cross
        addWedgeRing(layer, 4, R * 0.96f, 0.56f, primary, secondary);
        break;
    case 3: // 6-blade turbine
        addWedgeRing(layer, 6, R * 0.95f, 0.30f, primary, secondary);
        break;
    default: { // asymmetric
        const float angles[3] = {0.0f, 2.15f, 3.75f};
        const float widths[3] = {1.05f, 0.62f, 0.38f};
        const float outers[3] = {R * 0.98f, R * 0.94f, R * 0.90f};
        for (int i = 0; i < 3; ++i) {
            layer.arms.push_back(makeWedgeArm(angles[i], 0.0f, outers[i], widths[i],
                                              (i % 2 == 0) ? primary : secondary));
        }
        break;
    }
    }

    applySpin(layer, rng, difficulty, direction, baseSpeed);
    obstacle.layers.push_back(layer);
    return obstacle;
}

Obstacle createGridFamily(utils::Random &rng, float y, float difficulty, int variant,
                          const glm::vec3 &primary, const glm::vec3 &secondary, float direction,
                          float baseSpeed) {
    const float R = config::tunnelRadius;
    Obstacle obstacle;
    obstacle.y = y;

    switch (variant) {
    case 0: { // 2x2 cross
        RotorLayer layer = makeCrossGrid(primary, secondary);
        // A slow spin keeps the four quadrants moving without changing their shape.
        if (rng.chance(0.45f)) {
            layer.angularSpeed = direction * rng.range(0.18f, 0.42f);
            layer.angle = rng.range(0.0f, utils::twoPi);
        }
        obstacle.layers.push_back(layer);
        break;
    }
    case 1: { // 3x3 lattice
        RotorLayer layer = makeLattice(primary, secondary, -R * 0.34f, R * 0.34f);
        if (rng.chance(0.30f)) {
            layer.angularSpeed = direction * rng.range(0.10f, 0.24f);
            layer.angle = rng.range(0.0f, utils::twoPi);
        }
        obstacle.layers.push_back(layer);
        break;
    }
    case 2: { // asymmetric lattice
        RotorLayer layer = makeLattice(primary, secondary, -R * 0.46f, R * 0.12f);
        obstacle.layers.push_back(layer);
        break;
    }
    case 3: { // single window
        const float amplitude = rng.chance(0.6f) ? rng.range(0.9f, 1.6f) : 0.0f;
        RotorLayer layer =
            makeBulkhead(rng, primary, secondary, 1.65f, 2.20f, amplitude, rng.range(0.24f, 0.42f));
        obstacle.layers.push_back(layer);
        break;
    }
    case 4: { // dual lane
        const float reach = R * 0.995f;
        const float windowZ = 1.95f;
        const float windowInner = 1.25f;
        const float windowOuter = 3.85f;
        RotorLayer layer = makeGate(config::rotorThickness * 1.25f, primary);

        const float centre = (windowZ + reach) * 0.5f;
        const float half = (reach - windowZ) * 0.5f;
        layer.arms.push_back(makePanel(0.0f, -reach, reach, half, {0.0f, centre}, primary));
        layer.arms.push_back(makePanel(0.0f, -reach, reach, half, {0.0f, -centre}, secondary));
        layer.arms.push_back(
            makePanel(0.0f, -windowInner, windowInner, windowZ, {0.0f, 0.0f}, secondary));
        layer.arms.push_back(makePanel(0.0f, -reach, -windowOuter, windowZ, {0.0f, 0.0f}, primary));
        layer.arms.push_back(makePanel(0.0f, windowOuter, reach, windowZ, {0.0f, 0.0f}, secondary));
        obstacle.layers.push_back(layer);
        break;
    }
    default: { // gate and rotor combo (eye of the storm)
        const float windowHalfX = 1.90f;
        const float windowHalfZ = 2.20f;
        RotorLayer gate =
            makeBulkhead(rng, primary, secondary, windowHalfX, windowHalfZ, 0.0f, 0.0f);
        obstacle.layers.push_back(gate);

        // Hollow ring turbine: inner radius matches the bulkhead window so
        // diving cleanly through the center puts the player safely inside the
        // "eye" of the spinning perimeter blades without getting caught in the hub.
        RotorLayer rotor = makeRotor({0.0f, 0.0f}, -3.40f);
        rotor.hubRadius = 0.0f;
        rotor.angle = rng.range(0.0f, utils::twoPi);
        rotor.hubColor = secondary;

        const float innerR = 2.05f;
        const int arms = rng.rangeInt(3, 4);
        for (int i = 0; i < arms; ++i) {
            const float angle = utils::twoPi * static_cast<float>(i) / static_cast<float>(arms);
            rotor.arms.push_back(
                makeArm(angle, innerR, R * 0.98f, 0.38f, (i % 2 == 0) ? primary : secondary));
        }
        applySpin(rotor, rng, difficulty, direction, baseSpeed * 0.95f);
        obstacle.layers.push_back(rotor);
        break;
    }
    }
    return obstacle;
}

} // namespace

RotorKind ObstacleFactory::pickKind(utils::Random &rng, float difficulty) {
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

Obstacle ObstacleFactory::create(utils::Random &rng, float y, float difficulty) {
    return create(rng, y, difficulty, RotorPreferences{});
}

Obstacle ObstacleFactory::create(utils::Random &rng, float y, float difficulty,
                                 const RotorPreferences &preferences) {
    RotorPreferences prefs = preferences;
    prefs.clamp();
    if (!prefs.anyEnabled()) prefs.defaultEnabled = true;

    const float wDefault = prefs.defaultEnabled ? 3.0f : 0.0f;
    const float wWedge = prefs.wedgeEnabled ? 2.6f : 0.0f;
    const float wGrid = prefs.gridEnabled ? 2.8f : 0.0f;
    const float total = wDefault + wWedge + wGrid;

    float roll = rng.range(0.0f, total);
    if ((roll -= wDefault) < 0.0f) {
        return createFamily(RotorFamily::Default, rng, y, difficulty, prefs.defaultVariant,
                            prefs.theme);
    }
    if ((roll -= wWedge) < 0.0f) {
        return createFamily(RotorFamily::Wedge, rng, y, difficulty, prefs.wedgeVariant,
                            prefs.theme);
    }
    return createFamily(RotorFamily::Grid, rng, y, difficulty, prefs.gridVariant, prefs.theme);
}

Obstacle ObstacleFactory::createFamily(RotorFamily family, utils::Random &rng, float y,
                                       float difficulty, int variant, PaletteTheme theme) {
    if (family == RotorFamily::Default) {
        const int v = std::clamp(variant, 0, defaultVariantCount - 1);
        if (v == 0) {
            return createOfKind(pickKind(rng, difficulty), rng, y, difficulty, theme);
        }
        switch (v) {
        case 1:
            return createOfKind(RotorKind::Propeller, rng, y, difficulty, theme);
        case 2:
            return createOfKind(RotorKind::ShortFan, rng, y, difficulty, theme);
        case 3:
            return createOfKind(RotorKind::OffsetPair, rng, y, difficulty, theme);
        default:
            return createOfKind(RotorKind::DoubleCounter, rng, y, difficulty, theme);
        }
    }

    const int colorCount = themeColorCount(theme);
    const glm::vec3 primary = themeSampleColor(theme, rng.rangeInt(0, colorCount - 1));
    const glm::vec3 secondary =
        rng.chance(0.5f) ? themeSampleColor(theme, rng.rangeInt(0, colorCount - 1)) : primary;
    const float direction = rng.sign();
    const float baseSpeed = utils::lerp(0.9f, 2.6f, difficulty) * rng.range(0.8f, 1.15f);

    if (family == RotorFamily::Wedge) {
        const int v = std::clamp(variant, 0, wedgeVariantCount - 1);
        const int wedgeSub = (v == 0) ? rng.rangeInt(0, wedgeVariantCount - 2) : (v - 1);
        return createWedgeFamily(rng, y, difficulty, wedgeSub, primary, secondary, direction,
                                 baseSpeed);
    }

    const int v = std::clamp(variant, 0, gridVariantCount - 1);
    const int gridSub = (v == 0) ? rng.rangeInt(0, gridVariantCount - 2) : (v - 1);
    return createGridFamily(rng, y, difficulty, gridSub, primary, secondary, direction, baseSpeed);
}

Obstacle ObstacleFactory::createOfKind(RotorKind kind, utils::Random &rng, float y,
                                       float difficulty, PaletteTheme theme) {
    const float R = config::tunnelRadius;
    const int colorCount = themeColorCount(theme);

    const glm::vec3 primary = themeSampleColor(theme, rng.rangeInt(0, colorCount - 1));
    const glm::vec3 secondary =
        rng.chance(0.5f) ? themeSampleColor(theme, rng.rangeInt(0, colorCount - 1)) : primary;
    const float direction = rng.sign();
    const float baseSpeed = utils::lerp(0.9f, 2.6f, difficulty) * rng.range(0.8f, 1.15f);

    Obstacle obstacle;
    obstacle.y = y;

    switch (kind) {
    case RotorKind::Propeller: {
        const int arms = rng.rangeInt(2, 3 + static_cast<int>(difficulty * 2.0f));
        RotorLayer layer = makeRotor({0.0f, 0.0f}, 0.0f);
        layer.angle = rng.range(0.0f, utils::twoPi);
        layer.hubColor = primary;
        for (int i = 0; i < arms; ++i) {
            const float angle = utils::twoPi * static_cast<float>(i) / static_cast<float>(arms);
            layer.arms.push_back(makeArm(angle, 0.0f, R * 0.98f, rng.range(0.35f, 0.55f),
                                         (i % 2 == 0) ? primary : secondary));
        }
        applySpin(layer, rng, difficulty, direction, baseSpeed);
        obstacle.layers.push_back(layer);
        break;
    }
    case RotorKind::ShortFan: {
        const int arms = rng.rangeInt(3, 6);
        RotorLayer layer = makeRotor({0.0f, 0.0f}, 0.0f);
        layer.angle = rng.range(0.0f, utils::twoPi);
        layer.hubColor = primary;
        const float outer = R * utils::lerp(0.55f, 0.72f, difficulty);
        for (int i = 0; i < arms; ++i) {
            const float angle = utils::twoPi * static_cast<float>(i) / static_cast<float>(arms);
            layer.arms.push_back(makeArm(angle, 0.0f, outer, rng.range(0.4f, 0.7f),
                                         (i % 2 == 0) ? primary : secondary));
        }
        applySpin(layer, rng, difficulty, direction, baseSpeed * 1.2f);
        obstacle.layers.push_back(layer);
        break;
    }
    case RotorKind::OffsetPair: {
        const float heading = rng.range(0.0f, utils::twoPi);
        const float offset = rng.range(3.0f, 3.6f);
        const glm::vec2 hubA = offset * glm::vec2(std::cos(heading), std::sin(heading));
        const int arms = rng.rangeInt(2, 3);
        const float outer = rng.range(3.0f, 3.6f);
        const float width = rng.range(0.4f, 0.6f);
        RotorLayer layerA = makeRotor(hubA, 0.0f);
        layerA.angle = rng.range(0.0f, utils::twoPi);
        layerA.hubColor = primary;
        for (int i = 0; i < arms; ++i) {
            const float angle = utils::twoPi * static_cast<float>(i) / static_cast<float>(arms);
            layerA.arms.push_back(
                makeArm(angle, 0.0f, outer, width, (i % 2 == 0) ? primary : secondary));
        }
        applySpin(layerA, rng, difficulty, direction, baseSpeed * 1.1f);
        obstacle.layers.push_back(layerA);

        RotorLayer layerB = makeRotor(-hubA, 0.0f);
        layerB.angle = rng.range(0.0f, utils::twoPi);
        layerB.hubColor = secondary;
        for (int i = 0; i < arms; ++i) {
            const float angle = utils::twoPi * static_cast<float>(i) / static_cast<float>(arms);
            layerB.arms.push_back(
                makeArm(angle, 0.0f, outer, width, (i % 2 == 0) ? secondary : primary));
        }
        applySpin(layerB, rng, difficulty, -direction, baseSpeed * 1.1f);
        obstacle.layers.push_back(layerB);
        break;
    }
    case RotorKind::DoubleCounter: {
        const int arms = rng.rangeInt(2, 3);
        RotorLayer layerA = makeRotor({0.0f, 0.0f}, 0.0f);
        layerA.angle = rng.range(0.0f, utils::twoPi);
        layerA.hubColor = primary;
        RotorLayer layerB = makeRotor({0.0f, 0.0f}, -2.6f);
        layerB.angle = rng.range(0.0f, utils::twoPi);
        layerB.hubColor = secondary;
        for (int i = 0; i < arms; ++i) {
            const float angle = utils::twoPi * static_cast<float>(i) / static_cast<float>(arms);
            layerA.arms.push_back(makeArm(angle, 0.0f, R * 0.98f, 0.4f, primary));
            layerB.arms.push_back(makeArm(angle, 0.0f, R * 0.98f, 0.4f, secondary));
        }
        applySpin(layerA, rng, difficulty, direction, baseSpeed);
        applySpin(layerB, rng, difficulty, -direction, baseSpeed);
        obstacle.layers.push_back(layerA);
        obstacle.layers.push_back(layerB);
        break;
    }
    }
    return obstacle;
}

} // namespace overloaded::game
