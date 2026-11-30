#include "game/Obstacle.hpp"

#include <cmath>

#include "game/Collision.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::game {

void Obstacle::update(float dt) {
    for (RotorLayer &layer : layers) {
        layer.motionTime += dt;

        float speed = layer.angularSpeed;
        const float phase = utils::twoPi * layer.spinFrequency * layer.motionTime;
        switch (layer.spinMode) {
        case SpinMode::Constant:
            break;
        case SpinMode::Alternating:
            // A cosine reversal eases through zero so the direction change reads clearly.
            speed *= std::cos(phase);
            break;
        case SpinMode::Pulse:
            speed *= 1.0f - layer.spinVariation * 0.5f * (1.0f - std::cos(phase));
            break;
        }
        layer.angle = utils::wrapAngle(layer.angle + speed * dt);

        if (layer.slideAmplitude.x != 0.0f || layer.slideAmplitude.y != 0.0f) {
            const float t = layer.slideSpeed * layer.motionTime + layer.slidePhase;
            layer.hub = layer.baseHub + layer.slideAmplitude * std::sin(t);
        } else {
            layer.hub = layer.baseHub;
        }
    }
}

bool Obstacle::intersects(float prevY, float currY, const glm::vec2 &position, float radius) const {
    for (const RotorLayer &layer : layers) {
        if (!verticalOverlap(prevY, currY, radius, y + layer.yOffset, layer.thickness)) continue;
        if (layerIntersects(layer, position, radius)) return true;
    }
    return false;
}

} // namespace overloaded::game
