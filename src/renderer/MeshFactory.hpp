#pragma once

#include "renderer/Mesh.hpp"

namespace overloaded::renderer::meshFactory {

// Unit cube centered on the origin, edges length 1.
Mesh createCube();

// Tapered blade prism. x and y span -0.5..0.5, the z half width runs from
// 0.5 * innerScale at x = -0.5 to 0.5 at x = +0.5.
Mesh createWedgeBlade(float innerScale);

// Cylinder around the y axis, radius 0.5, height 1, with caps.
Mesh createCylinder(int sides);

// Inward facing prism around the y axis. Per face uv.x runs 0..1 across the face
// and uv.y holds the face index, which the tunnel shader uses for voxel columns.
Mesh createTube(float radius, float height, int sides);

} // namespace overloaded::renderer::meshFactory
