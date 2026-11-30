#include "utils/Logger.hpp"

#include <cstdarg>
#include <cstdio>

namespace overloaded::utils {

void logMessage(LogLevel level, const char* format, ...) {
    const char* tag = "INFO ";
    if (level == LogLevel::Warn) tag = "WARN ";
    if (level == LogLevel::Error) tag = "ERROR";

    std::FILE* stream = (level == LogLevel::Info) ? stdout : stderr;
    std::fprintf(stream, "[overloaded %s] ", tag);

    va_list args;
    va_start(args, format);
    std::vfprintf(stream, format, args);
    va_end(args);

    std::fputc('\n', stream);
    std::fflush(stream);
}

}  // namespace overloaded::utils
