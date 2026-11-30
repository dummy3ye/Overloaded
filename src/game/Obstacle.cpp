#include "game/Obstacle.hpp"

#include "game/Collision.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

void Obstacle::update(float dt) {
    for (RotorLayer& layer : layers) {
        layer.angle = utils::wrapAngle(layer.angle + layer.angularSpeed * dt);
    }
}

bool Obstacle::intersects(float prevY, float currY, const glm::vec2& position, float radius) const {
    for (const RotorLayer& layer : layers) {
        if (!verticalOverlap(prevY, currY, radius, y + layer.yOffset, layer.thickness)) continue;
        if (layerIntersects(layer, position, radius)) return true;
    }
    return false;
}

}  // namespace overloaded::game
