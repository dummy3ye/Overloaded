#pragma once

#include <glm/glm.hpp>

namespace overloaded::renderer {

// First person camera that looks (almost) straight down the shaft.
// tilt is the angle away from straight down, yaw turns around the shaft axis.
class Camera {
  public:
    void update(const glm::vec3 &position, float yaw, float tilt, float roll, float fovDegrees,
                float aspect);

    const glm::vec3 &position() const {
        return position_;
    }
    const glm::mat4 &view() const {
        return view_;
    }
    const glm::mat4 &projection() const {
        return projection_;
    }

  private:
    glm::vec3 position_{0.0f};
    glm::mat4 view_{1.0f};
    glm::mat4 projection_{1.0f};
};

} // namespace overloaded::renderer
