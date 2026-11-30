#include "game/Collision.hpp"

#include <algorithm>
#include <cmath>

#include "game/Obstacle.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

glm::vec2 rotate2D(const glm::vec2 &v, float angle) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

bool circleIntersectsBar(const glm::vec2 &localCenter, float radius, float inner, float outer,
                         float halfWidth) {
    const float nearestX = std::clamp(localCenter.x, inner, outer);
    const float nearestY = std::clamp(localCenter.y, -halfWidth, halfWidth);
    const float dx = localCenter.x - nearestX;
    const float dy = localCenter.y - nearestY;
    return dx * dx + dy * dy <= radius * radius;
}

namespace {

float segmentDistanceSquared(const glm::vec2 &point, const glm::vec2 &a, const glm::vec2 &b) {
    const glm::vec2 edge = b - a;
    const float lengthSquared = glm::dot(edge, edge);
    if (lengthSquared <= 1e-6f) return glm::dot(point - a, point - a);
    const float t = std::clamp(glm::dot(point - a, edge) / lengthSquared, 0.0f, 1.0f);
    const glm::vec2 nearest = a + edge * t;
    return glm::dot(point - nearest, point - nearest);
}

} // namespace

bool circleIntersectsWedge(const glm::vec2 &localCenter, float radius, float innerRadius,
                           float outerRadius, float innerHalfWidth, float outerHalfWidth) {
    // Convex quad, narrow at the hub (inner) and wide at the tip (outer).
    const glm::vec2 corners[4] = {{innerRadius, -innerHalfWidth},
                                  {outerRadius, -outerHalfWidth},
                                  {outerRadius, outerHalfWidth},
                                  {innerRadius, innerHalfWidth}};

    // A centre inside the quad is always a hit.
    float sign = 0.0f;
    bool inside = true;
    for (int i = 0; i < 4; ++i) {
        const glm::vec2 edge = corners[(i + 1) % 4] - corners[i];
        const glm::vec2 toPoint = localCenter - corners[i];
        const float cross = edge.x * toPoint.y - edge.y * toPoint.x;
        if (sign == 0.0f) {
            sign = cross;
        } else if (cross * sign < 0.0f) {
            inside = false;
            break;
        }
    }
    if (inside) return true;

    const float radiusSquared = radius * radius;
    for (int i = 0; i < 4; ++i) {
        if (segmentDistanceSquared(localCenter, corners[i], corners[(i + 1) % 4]) <=
            radiusSquared) {
            return true;
        }
    }
    return false;
}

bool verticalOverlap(float prevY, float currY, float radius, float slabY, float slabThickness) {
    const float half = slabThickness * 0.5f;
    const float highest = std::max(prevY, currY) + radius;
    const float lowest = std::min(prevY, currY) - radius;
    return highest >= slabY - half && lowest <= slabY + half;
}

bool layerIntersects(const RotorLayer &layer, const glm::vec2 &position, float radius) {
    const glm::vec2 relative = position - layer.hub;

    if (layer.hubRadius > 0.0f &&
        glm::dot(relative, relative) <= utils::square(layer.hubRadius + radius)) {
        return true;
    }

    for (const RotorArm &arm : layer.arms) {
        const float phi = layer.angle + arm.angleOffset;
        // The arm offset turns with the layer, then the test runs in the
        // blade's own rotated frame.
        const glm::vec2 armCenter = rotate2D(arm.offset, layer.angle);
        const glm::vec2 local = rotate2D(relative - armCenter, -phi);
        const bool hit =
            arm.wedge ? circleIntersectsWedge(local, radius, arm.innerRadius, arm.outerRadius,
                                              arm.innerHalfWidth, arm.halfWidth)
                      : circleIntersectsBar(local, radius, arm.innerRadius, arm.outerRadius,
                                            arm.halfWidth);
        if (hit) return true;
    }
    return false;
}

} // namespace overloaded::game
