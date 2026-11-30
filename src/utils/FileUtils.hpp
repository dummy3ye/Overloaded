#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace overloaded::utils {

std::optional<std::string> readTextFile(const std::filesystem::path& path);
bool writeTextFile(const std::filesystem::path& path, const std::string& contents);

// Reads a whole file as bytes (fonts, and later textures). Empty on failure.
std::optional<std::vector<std::uint8_t>> readBinaryFile(const std::filesystem::path& path);

std::filesystem::path executableDirectory();

// Resolves "shaders/blade.frag" style paths. Search order:
// $OVERLOADED_ASSET_DIR, <exe>/assets, <cwd>/assets, the source tree assets.
std::filesystem::path resolveAssetPath(const std::string& relativePath);

// Per user writable folder (created on demand) for the best score file.
std::filesystem::path userDataDirectory();

}  // namespace overloaded::utils
