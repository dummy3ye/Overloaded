#pragma once

#include <string>
#include <unordered_map>

#include <glm/glm.hpp>

#include "renderer/GlFunctions.hpp"

namespace overloaded::renderer {

class Shader {
  public:
    Shader() = default;
    // Paths are relative to the assets folder, for example "shaders/blade.vert".
    Shader(const std::string &vertexPath, const std::string &fragmentPath);
    ~Shader();

    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;
    Shader(Shader &&other) noexcept;
    Shader &operator=(Shader &&other) noexcept;

    void use() const;

    void setInt(const char *name, int value) const;
    void setFloat(const char *name, float value) const;
    void setVec2(const char *name, const glm::vec2 &value) const;
    void setVec3(const char *name, const glm::vec3 &value) const;
    void setVec4(const char *name, const glm::vec4 &value) const;
    void setMat3(const char *name, const glm::mat3 &value) const;
    void setMat4(const char *name, const glm::mat4 &value) const;
    void setVec4Array(const char *name, const glm::vec4 *values, int count) const;

  private:
    GLint location(const char *name) const;

    GLuint program_ = 0;
    mutable std::unordered_map<std::string, GLint> locations_;
};

} // namespace overloaded::renderer
