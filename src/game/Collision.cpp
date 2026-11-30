#include "game/Collision.hpp"

#include <algorithm>
#include <cmath>

#include "game/Obstacle.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

glm::vec2 rotate2D(const glm::vec2& v, float angle) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

bool circleIntersectsBar(const glm::vec2& localCenter, float radius,
                         float inner, float outer, float halfWidth) {
    const float nearestX = std::clamp(localCenter.x, inner, outer);
    const float nearestY = std::clamp(localCenter.y, -halfWidth, halfWidth);
    const float dx = localCenter.x - nearestX;
    const float dy = localCenter.y - nearestY;
    return dx * dx + dy * dy <= radius * radius;
}

bool verticalOverlap(float prevY, float currY, float radius, float slabY, float slabThickness) {
    const float half = slabThickness * 0.5f;
    const float highest = std::max(prevY, currY) + radius;
    const float lowest = std::min(prevY, currY) - radius;
    return highest >= slabY - half && lowest <= slabY + half;
}

bool layerIntersects(const RotorLayer& layer, const glm::vec2& position, float radius) {
    const glm::vec2 relative = position - layer.hub;

    if (glm::dot(relative, relative) <= utils::square(layer.hubRadius + radius)) return true;

    for (const RotorArm& arm : layer.arms) {
        const float phi = layer.angle + arm.angleOffset;
        const glm::vec2 local = rotate2D(relative, -phi);
        if (circleIntersectsBar(local, radius, arm.innerRadius, arm.outerRadius, arm.halfWidth)) {
            return true;
        }
    }
    return false;
}

}  // namespace overloaded::game
