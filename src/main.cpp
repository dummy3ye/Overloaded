#include <exception>

#include "core/Application.hpp"
#include "utils/Logger.hpp"

int main() {
    try {
        overloaded::core::Application app;
        return app.run();
    } catch (const std::exception &error) {
        OV_LOG_ERROR("Fatal: %s", error.what());
        return 1;
    }
}
