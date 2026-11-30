#pragma once

namespace overloaded::utils {

enum class LogLevel { Info, Warn, Error };

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 2, 3)))
#endif
void logMessage(LogLevel level, const char *format, ...);

} // namespace overloaded::utils

#define OV_LOG_INFO(...)                                                                           \
    ::overloaded::utils::logMessage(::overloaded::utils::LogLevel::Info, __VA_ARGS__)
#define OV_LOG_WARN(...)                                                                           \
    ::overloaded::utils::logMessage(::overloaded::utils::LogLevel::Warn, __VA_ARGS__)
#define OV_LOG_ERROR(...)                                                                          \
    ::overloaded::utils::logMessage(::overloaded::utils::LogLevel::Error, __VA_ARGS__)
