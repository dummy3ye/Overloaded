#include "renderer/GlFunctions.hpp"

#include <stdexcept>
#include <string>

#define OV_GL_DEFINE(ret, name, params) ret(OV_GLAPI *name) params = nullptr;
OV_GL_FUNCTIONS(OV_GL_DEFINE)
#undef OV_GL_DEFINE

namespace overloaded::renderer::gl {

void loadFunctions(LoaderFunction loader) {
#define OV_GL_LOAD(ret, name, params)                                                              \
    name = reinterpret_cast<decltype(name)>(loader(#name));                                        \
    if (name == nullptr) throw std::runtime_error(std::string("Missing OpenGL function: ") + #name);
    OV_GL_FUNCTIONS(OV_GL_LOAD)
#undef OV_GL_LOAD
}

} // namespace overloaded::renderer::gl
