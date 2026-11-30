#include "renderer/Camera.hpp"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace overloaded::renderer {

void Camera::update(const glm::vec3& position, float yaw, float tilt, float roll,
                    float fovDegrees, float aspect) {
    position_ = position;

    const glm::vec3 forward(std::sin(yaw), 0.0f, -std::cos(yaw));
    const glm::vec3 down(0.0f, -1.0f, 0.0f);
    const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

    const glm::vec3 direction = forward * std::sin(tilt) + down * std::cos(tilt);
    glm::vec3 up = forward * std::cos(tilt) + worldUp * std::sin(tilt);
    up = glm::mat3(glm::rotate(glm::mat4(1.0f), roll, direction)) * up;

    view_ = glm::lookAt(position, position + direction, up);
    projection_ = glm::perspective(glm::radians(fovDegrees), aspect, 0.1f, 400.0f);
}

}  // namespace overloaded::renderer
