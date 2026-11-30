#include "renderer/Shader.hpp"

#include <stdexcept>
#include <utility>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

#include "utils/FileUtils.hpp"
#include "utils/Logger.hpp"

namespace overloaded::renderer {

namespace {

GLuint compileStage(GLenum type, const std::string &relativePath) {
    const auto path = utils::resolveAssetPath(relativePath);
    const auto source = utils::readTextFile(path);
    if (!source) throw std::runtime_error("Cannot read shader file: " + path.string());

    const GLuint shader = glCreateShader(type);
    const GLchar *text = source->c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<GLchar> log(static_cast<std::size_t>(length > 1 ? length : 1), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile failed (" + relativePath + "):\n" + log.data());
    }
    return shader;
}

} // namespace

Shader::Shader(const std::string &vertexPath, const std::string &fragmentPath) {
    const GLuint vertex = compileStage(GL_VERTEX_SHADER, vertexPath);
    GLuint fragment = 0;
    try {
        fragment = compileStage(GL_FRAGMENT_SHADER, fragmentPath);
    } catch (...) {
        glDeleteShader(vertex);
        throw;
    }

    program_ = glCreateProgram();
    glAttachShader(program_, vertex);
    glAttachShader(program_, fragment);
    glLinkProgram(program_);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint ok = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
        std::vector<GLchar> log(static_cast<std::size_t>(length > 1 ? length : 1), '\0');
        glGetProgramInfoLog(program_, length, nullptr, log.data());
        glDeleteProgram(program_);
        program_ = 0;
        throw std::runtime_error("Shader link failed (" + vertexPath + " + " + fragmentPath +
                                 "):\n" + log.data());
    }
}

Shader::~Shader() {
    if (program_ != 0) glDeleteProgram(program_);
}

Shader::Shader(Shader &&other) noexcept
    : program_(std::exchange(other.program_, 0)), locations_(std::move(other.locations_)) {}

Shader &Shader::operator=(Shader &&other) noexcept {
    if (this != &other) {
        if (program_ != 0) glDeleteProgram(program_);
        program_ = std::exchange(other.program_, 0);
        locations_ = std::move(other.locations_);
    }
    return *this;
}

void Shader::use() const {
    glUseProgram(program_);
}

GLint Shader::location(const char *name) const {
    const auto it = locations_.find(name);
    if (it != locations_.end()) return it->second;
    const GLint loc = glGetUniformLocation(program_, name);
    locations_.emplace(name, loc);
    return loc;
}

void Shader::setInt(const char *name, int value) const {
    glUniform1i(location(name), value);
}
void Shader::setFloat(const char *name, float value) const {
    glUniform1f(location(name), value);
}
void Shader::setVec2(const char *name, const glm::vec2 &v) const {
    glUniform2f(location(name), v.x, v.y);
}
void Shader::setVec3(const char *name, const glm::vec3 &v) const {
    glUniform3f(location(name), v.x, v.y, v.z);
}
void Shader::setVec4(const char *name, const glm::vec4 &v) const {
    glUniform4f(location(name), v.x, v.y, v.z, v.w);
}

void Shader::setMat3(const char *name, const glm::mat3 &m) const {
    glUniformMatrix3fv(location(name), 1, GL_FALSE, glm::value_ptr(m));
}

void Shader::setMat4(const char *name, const glm::mat4 &m) const {
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(m));
}

void Shader::setVec4Array(const char *name, const glm::vec4 *values, int count) const {
    if (count > 0) glUniform4fv(location(name), count, glm::value_ptr(values[0]));
}

} // namespace overloaded::renderer
