#pragma once

// Minimal hand written OpenGL 3.3 core loader. It declares only what the game
// uses, so there is no generator step and no extra dependency. Function
// pointers are loaded through glfwGetProcAddress after the context exists.

#include <cstddef>

#if defined(_WIN32)
#define OV_GLAPI __stdcall
#else
#define OV_GLAPI
#endif

using GLenum = unsigned int;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLint = int;
using GLsizei = int;
using GLuint = unsigned int;
using GLfloat = float;
using GLchar = char;
using GLubyte = unsigned char;
using GLsizeiptr = std::ptrdiff_t;
using GLintptr = std::ptrdiff_t;

inline constexpr GLenum GL_FALSE = 0;
inline constexpr GLenum GL_TRUE = 1;
inline constexpr GLenum GL_NO_ERROR = 0;
inline constexpr GLenum GL_ONE = 1;
inline constexpr GLenum GL_TRIANGLES = 0x0004;
inline constexpr GLenum GL_LESS = 0x0201;
inline constexpr GLenum GL_LEQUAL = 0x0203;
inline constexpr GLenum GL_SRC_ALPHA = 0x0302;
inline constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
inline constexpr GLenum GL_CULL_FACE = 0x0B44;
inline constexpr GLenum GL_DEPTH_TEST = 0x0B71;
inline constexpr GLenum GL_BLEND = 0x0BE2;
inline constexpr GLenum GL_TEXTURE_2D = 0x0DE1;
inline constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
inline constexpr GLenum GL_UNSIGNED_INT = 0x1405;
inline constexpr GLenum GL_FLOAT = 0x1406;
inline constexpr GLenum GL_RED = 0x1903;
inline constexpr GLenum GL_R8 = 0x8229;
inline constexpr GLenum GL_UNPACK_ALIGNMENT = 0x0CF5;
inline constexpr GLenum GL_RENDERER = 0x1F01;
inline constexpr GLenum GL_VERSION = 0x1F02;
inline constexpr GLenum GL_RGBA = 0x1908;
inline constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
inline constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
inline constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
inline constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
inline constexpr GLenum GL_LINEAR = 0x2601;
inline constexpr GLenum GL_NEAREST = 0x2600;
inline constexpr GLenum GL_CLAMP_TO_EDGE = 0x812F;
inline constexpr GLenum GL_DEPTH_COMPONENT24 = 0x81A6;
inline constexpr GLenum GL_TEXTURE0 = 0x84C0;
inline constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
inline constexpr GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893;
inline constexpr GLenum GL_STATIC_DRAW = 0x88E4;
inline constexpr GLenum GL_DYNAMIC_DRAW = 0x88E8;
inline constexpr GLenum GL_RGBA16F = 0x881A;
inline constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
inline constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
inline constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
inline constexpr GLenum GL_LINK_STATUS = 0x8B82;
inline constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84;
inline constexpr GLenum GL_FRAMEBUFFER_COMPLETE = 0x8CD5;
inline constexpr GLenum GL_COLOR_ATTACHMENT0 = 0x8CE0;
inline constexpr GLenum GL_DEPTH_ATTACHMENT = 0x8D00;
inline constexpr GLenum GL_FRAMEBUFFER = 0x8D40;
inline constexpr GLenum GL_RENDERBUFFER = 0x8D41;
inline constexpr GLbitfield GL_DEPTH_BUFFER_BIT = 0x00000100;
inline constexpr GLbitfield GL_COLOR_BUFFER_BIT = 0x00004000;

#define OV_GL_FUNCTIONS(X)                                                                         \
    X(void, glClear, (GLbitfield mask))                                                            \
    X(void, glClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a))                            \
    X(void, glViewport, (GLint x, GLint y, GLsizei w, GLsizei h))                                  \
    X(void, glEnable, (GLenum cap))                                                                \
    X(void, glDisable, (GLenum cap))                                                               \
    X(void, glBlendFunc, (GLenum sfactor, GLenum dfactor))                                         \
    X(void, glDepthFunc, (GLenum func))                                                            \
    X(void, glDepthMask, (GLboolean flag))                                                         \
    X(GLenum, glGetError, (void))                                                                  \
    X(const GLubyte *, glGetString, (GLenum name))                                                 \
    X(void, glDrawArrays, (GLenum mode, GLint first, GLsizei count))                               \
    X(void, glDrawElements, (GLenum mode, GLsizei count, GLenum type, const void *indices))        \
    X(void, glGenVertexArrays, (GLsizei n, GLuint * arrays))                                       \
    X(void, glBindVertexArray, (GLuint array))                                                     \
    X(void, glDeleteVertexArrays, (GLsizei n, const GLuint *arrays))                               \
    X(void, glGenBuffers, (GLsizei n, GLuint * buffers))                                           \
    X(void, glBindBuffer, (GLenum target, GLuint buffer))                                          \
    X(void, glBufferData, (GLenum target, GLsizeiptr size, const void *data, GLenum usage))        \
    X(void, glDeleteBuffers, (GLsizei n, const GLuint *buffers))                                   \
    X(void, glEnableVertexAttribArray, (GLuint index))                                             \
    X(void, glVertexAttribPointer,                                                                 \
      (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride,                \
       const void *pointer))                                                                       \
    X(GLuint, glCreateShader, (GLenum type))                                                       \
    X(void, glShaderSource,                                                                        \
      (GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length))            \
    X(void, glCompileShader, (GLuint shader))                                                      \
    X(void, glGetShaderiv, (GLuint shader, GLenum pname, GLint * params))                          \
    X(void, glGetShaderInfoLog,                                                                    \
      (GLuint shader, GLsizei bufSize, GLsizei * length, GLchar * infoLog))                        \
    X(void, glDeleteShader, (GLuint shader))                                                       \
    X(GLuint, glCreateProgram, (void))                                                             \
    X(void, glAttachShader, (GLuint program, GLuint shader))                                       \
    X(void, glLinkProgram, (GLuint program))                                                       \
    X(void, glGetProgramiv, (GLuint program, GLenum pname, GLint * params))                        \
    X(void, glGetProgramInfoLog,                                                                   \
      (GLuint program, GLsizei bufSize, GLsizei * length, GLchar * infoLog))                       \
    X(void, glDeleteProgram, (GLuint program))                                                     \
    X(void, glUseProgram, (GLuint program))                                                        \
    X(GLint, glGetUniformLocation, (GLuint program, const GLchar *name))                           \
    X(void, glUniform1i, (GLint location, GLint v0))                                               \
    X(void, glUniform1f, (GLint location, GLfloat v0))                                             \
    X(void, glUniform2f, (GLint location, GLfloat v0, GLfloat v1))                                 \
    X(void, glUniform3f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2))                     \
    X(void, glUniform4f, (GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3))         \
    X(void, glUniform4fv, (GLint location, GLsizei count, const GLfloat *value))                   \
    X(void, glUniformMatrix3fv,                                                                    \
      (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value))                  \
    X(void, glUniformMatrix4fv,                                                                    \
      (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value))                  \
    X(void, glGenTextures, (GLsizei n, GLuint * textures))                                         \
    X(void, glBindTexture, (GLenum target, GLuint texture))                                        \
    X(void, glActiveTexture, (GLenum texture))                                                     \
    X(void, glTexImage2D,                                                                          \
      (GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height,            \
       GLint border, GLenum format, GLenum type, const void *pixels))                              \
    X(void, glTexParameteri, (GLenum target, GLenum pname, GLint param))                           \
    X(void, glPixelStorei, (GLenum pname, GLint param))                                            \
    X(void, glDeleteTextures, (GLsizei n, const GLuint *textures))                                 \
    X(void, glGenFramebuffers, (GLsizei n, GLuint * framebuffers))                                 \
    X(void, glBindFramebuffer, (GLenum target, GLuint framebuffer))                                \
    X(void, glFramebufferTexture2D,                                                                \
      (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level))           \
    X(GLenum, glCheckFramebufferStatus, (GLenum target))                                           \
    X(void, glDeleteFramebuffers, (GLsizei n, const GLuint *framebuffers))                         \
    X(void, glGenRenderbuffers, (GLsizei n, GLuint * renderbuffers))                               \
    X(void, glBindRenderbuffer, (GLenum target, GLuint renderbuffer))                              \
    X(void, glRenderbufferStorage,                                                                 \
      (GLenum target, GLenum internalformat, GLsizei width, GLsizei height))                       \
    X(void, glFramebufferRenderbuffer,                                                             \
      (GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer))          \
    X(void, glDeleteRenderbuffers, (GLsizei n, const GLuint *renderbuffers))

#define OV_GL_DECLARE(ret, name, params) extern ret(OV_GLAPI *name) params;
OV_GL_FUNCTIONS(OV_GL_DECLARE)
#undef OV_GL_DECLARE

namespace overloaded::renderer::gl {

using LoaderFunction = void *(*)(const char *name);

// Throws std::runtime_error naming the first missing function.
void loadFunctions(LoaderFunction loader);

} // namespace overloaded::renderer::gl
