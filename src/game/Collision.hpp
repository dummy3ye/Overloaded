#pragma once

#include <glm/glm.hpp>

namespace overloaded::game {

struct RotorLayer;

// Rotates a 2D vector (x, z plane) counter clockwise by angle radians.
glm::vec2 rotate2D(const glm::vec2 &v, float angle);

// Circle against an axis aligned bar in the bar's local space.
// The bar spans [inner, outer] along x and [-halfWidth, halfWidth] along y.
bool circleIntersectsBar(const glm::vec2 &localCenter, float radius, float inner, float outer,
                         float halfWidth);

// Circle against a tapered bar: the half width runs from innerHalfWidth at
// innerRadius to outerHalfWidth at outerRadius, giving the straight-edged wedge.
bool circleIntersectsWedge(const glm::vec2 &localCenter, float radius, float innerRadius,
                           float outerRadius, float innerHalfWidth, float outerHalfWidth);

// Swept vertical test: did a sphere that moved from prevY to currY touch the slab?
bool verticalOverlap(float prevY, float currY, float radius, float slabY, float slabThickness);

// Horizontal test of a player circle against every part of one rotor layer.
bool layerIntersects(const RotorLayer &layer, const glm::vec2 &position, float radius);

} // namespace overloaded::game
