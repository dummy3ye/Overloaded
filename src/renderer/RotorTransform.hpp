#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "game/Obstacle.hpp"

namespace overloaded::renderer {

inline glm::mat4 rotorArmModelMatrix(const glm::vec3 &hubPosition, const game::RotorLayer &layer,
                                     const game::RotorArm &arm) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), hubPosition);
    model = glm::rotate(model, -layer.angle, glm::vec3(0.0f, 1.0f, 0.0f));
    // Keep the offset in the layer frame; only the blade follows angleOffset.
    model = glm::translate(model, glm::vec3(arm.offset.x, 0.0f, arm.offset.y));
    model = glm::rotate(model, -arm.angleOffset, glm::vec3(0.0f, 1.0f, 0.0f));
    model =
        glm::translate(model, glm::vec3((arm.innerRadius + arm.outerRadius) * 0.5f, 0.0f, 0.0f));
    return glm::scale(
        model, glm::vec3(arm.outerRadius - arm.innerRadius, layer.thickness, arm.halfWidth * 2.0f));
}

} // namespace overloaded::renderer
