#pragma once

#include <vector>

#include <glm/glm.hpp>

namespace overloaded::game {

// One blade of a rotor. Extends from innerRadius to outerRadius along a
// direction that rotates with the layer. angleOffset is relative to the layer.
// offset moves the blade inside the layer, also rotating with the layer, which
// lets a single layer describe off-centre lattice bars and gate panels.
struct RotorArm {
    float angleOffset = 0.0f;
    glm::vec2 offset{0.0f}; // local x/z offset from the hub
    float innerRadius = 0.0f;
    float outerRadius = 6.0f;
    float halfWidth = 0.45f;      // half width at outerRadius
    float innerHalfWidth = 0.45f; // half width at innerRadius, used by wedges
    bool wedge = false;           // taper smoothly from innerHalfWidth to halfWidth
    glm::vec3 color{1.0f};
};

// How a layer's spin changes over time.
//   Constant    - fixed angularSpeed.
//   Alternating - smoothly reverses direction.
//   Pulse       - speeds up and slows down without reversing.
enum class SpinMode { Constant, Alternating, Pulse };

// A flat spinning disc of blades in the x/z plane at a fixed height.
// Angles use the convention x = cos(a), z = sin(a).
struct RotorLayer {
    float yOffset = 0.0f; // relative to Obstacle::y
    float thickness = 0.45f;
    glm::vec2 hub{0.0f};     // x, z - current, may be animated
    glm::vec2 baseHub{0.0f}; // x, z - rest position for the sliding motion
    float hubRadius = 0.9f;
    float angle = 0.0f;
    float angularSpeed = 1.0f; // radians per second at rest
    SpinMode spinMode = SpinMode::Constant;
    float spinVariation = 0.0f;     // 0..1, how much the spin modulates
    float spinFrequency = 1.0f;     // modulation cycles per second
    glm::vec2 slideAmplitude{0.0f}; // x, z travel of the sliding motion
    float slideSpeed = 0.0f;        // radians per second of the slide
    float slidePhase = 0.0f;
    float motionTime = 0.0f; // accumulated time for spin and slide modulation
    glm::vec3 hubColor{1.0f};
    std::vector<RotorArm> arms;
};

class Obstacle {
  public:
    float y = 0.0f; // world height of the obstacle, the player falls toward negative y
    std::vector<RotorLayer> layers;

    void update(float dt);

    // True if a sphere moving from prevY to currY with the given x/z position hits any layer.
    bool intersects(float prevY, float currY, const glm::vec2 &position, float radius) const;
};

} // namespace overloaded::game
