#pragma once

#include "renderer/Mesh.hpp"

namespace overloaded::renderer::meshFactory {

// Unit cube centered on the origin, edges length 1.
Mesh createCube();

// Cylinder around the y axis, radius 0.5, height 1, with caps.
Mesh createCylinder(int sides);

// Inward facing prism around the y axis. Per face uv.x runs 0..1 across the face
// and uv.y holds the face index, which the tunnel shader uses for voxel columns.
Mesh createTube(float radius, float height, int sides);

}  // namespace overloaded::renderer::meshFactory
