#include "utils/FileUtils.hpp"

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace overloaded::utils {

std::optional<std::string> readTextFile(const fs::path &path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return std::nullopt;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool writeTextFile(const fs::path &path, const std::string &contents) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << contents;
    return static_cast<bool>(file);
}

std::optional<std::vector<std::uint8_t>> readBinaryFile(const fs::path &path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return std::nullopt;
    const std::streamoff size = file.tellg();
    if (size < 0) return std::nullopt;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    if (!bytes.empty() && !file.read(reinterpret_cast<char *>(bytes.data()),
                                     static_cast<std::streamsize>(bytes.size()))) {
        return std::nullopt;
    }
    return bytes;
}

fs::path executableDirectory() {
#if defined(_WIN32)
    std::vector<wchar_t> buffer(32768);
    const DWORD length =
        GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0) return fs::current_path();
    return fs::path(std::wstring(buffer.data(), length)).parent_path();
#elif defined(__APPLE__)
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buffer(size + 1, '\0');
    if (_NSGetExecutablePath(buffer.data(), &size) != 0) return fs::current_path();
    std::error_code ec;
    const fs::path resolved = fs::weakly_canonical(fs::path(buffer.data()), ec);
    return (ec ? fs::path(buffer.data()) : resolved).parent_path();
#else
    std::vector<char> buffer(4096, '\0');
    const ssize_t length = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
    if (length <= 0) return fs::current_path();
    return fs::path(std::string(buffer.data(), static_cast<std::size_t>(length))).parent_path();
#endif
}

fs::path resolveAssetPath(const std::string &relativePath) {
    std::vector<fs::path> candidates;

    if (const char *env = std::getenv("OVERLOADED_ASSET_DIR")) {
        candidates.push_back(fs::path(env) / relativePath);
    }
    candidates.push_back(executableDirectory() / "assets" / relativePath);
    candidates.push_back(fs::current_path() / "assets" / relativePath);
#ifdef OVERLOADED_SOURCE_ASSET_DIR
    candidates.push_back(fs::path(OVERLOADED_SOURCE_ASSET_DIR) / relativePath);
#endif

    for (const auto &candidate : candidates) {
        std::error_code ec;
        if (fs::exists(candidate, ec)) return candidate;
    }
    return candidates.front();
}

fs::path userDataDirectory() {
    fs::path base;
#if defined(_WIN32)
    if (const char *appData = std::getenv("APPDATA")) base = appData;
#elif defined(__APPLE__)
    if (const char *home = std::getenv("HOME"))
        base = fs::path(home) / "Library" / "Application Support";
#else
    if (const char *xdg = std::getenv("XDG_DATA_HOME")) {
        base = xdg;
    } else if (const char *home = std::getenv("HOME")) {
        base = fs::path(home) / ".local" / "share";
    }
#endif
    if (base.empty()) base = fs::current_path();

    const fs::path directory = base / "Overloaded";
    std::error_code ec;
    fs::create_directories(directory, ec);
    return directory;
}

} // namespace overloaded::utils
