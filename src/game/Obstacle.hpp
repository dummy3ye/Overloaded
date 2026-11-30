#pragma once

#include <vector>

#include <glm/glm.hpp>

namespace overloaded::game {

// One blade of a rotor. Extends from innerRadius to outerRadius along a
// direction that rotates with the layer. angleOffset is relative to the layer.
struct RotorArm {
    float angleOffset = 0.0f;
    float innerRadius = 0.0f;
    float outerRadius = 6.0f;
    float halfWidth = 0.45f;
    glm::vec3 color{1.0f};
};

// A flat spinning disc of blades in the x/z plane at a fixed height.
// Angles use the convention x = cos(a), z = sin(a).
struct RotorLayer {
    float yOffset = 0.0f;  // relative to Obstacle::y
    float thickness = 0.45f;
    glm::vec2 hub{0.0f};  // x, z
    float hubRadius = 0.9f;
    float angle = 0.0f;
    float angularSpeed = 1.0f;  // radians per second
    glm::vec3 hubColor{1.0f};
    std::vector<RotorArm> arms;
};

class Obstacle {
public:
    float y = 0.0f;  // world height of the obstacle, the player falls toward negative y
    std::vector<RotorLayer> layers;

    void update(float dt);

    // True if a sphere moving from prevY to currY with the given x/z position hits any layer.
    bool intersects(float prevY, float currY, const glm::vec2& position, float radius) const;
};

}  // namespace overloaded::game
