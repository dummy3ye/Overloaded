#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "renderer/GlFunctions.hpp"

namespace overloaded::renderer {

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 uv{0.0f};
};

// Indexed triangle mesh with the layout: location 0 position, 1 normal, 2 uv.
class Mesh {
  public:
    Mesh() = default;
    Mesh(const std::vector<Vertex> &vertices, const std::vector<std::uint32_t> &indices);
    ~Mesh();

    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    Mesh(Mesh &&other) noexcept;
    Mesh &operator=(Mesh &&other) noexcept;

    void draw() const;

  private:
    void release();

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};

} // namespace overloaded::renderer
