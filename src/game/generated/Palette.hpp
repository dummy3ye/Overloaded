// GENERATED FILE, DO NOT EDIT. Source: tools/generatePalette.py
#pragma once

#include <array>
#include <cstddef>

namespace overloaded::game::palette {

inline constexpr std::size_t neonCount = 8;

// Order: hotPink, cyan, lime, orange, violet, yellow, electricBlue, red
inline constexpr std::array<std::array<float, 3>, 8> neon = {{
    {{1.0000f, 0.1647f, 0.6157f}},  // hotPink #ff2a9d
    {{0.0000f, 0.8980f, 1.0000f}},  // cyan #00e5ff
    {{0.4902f, 1.0000f, 0.1020f}},  // lime #7dff1a
    {{1.0000f, 0.4784f, 0.0000f}},  // orange #ff7a00
    {{0.6078f, 0.1882f, 1.0000f}},  // violet #9b30ff
    {{1.0000f, 0.9020f, 0.0000f}},  // yellow #ffe600
    {{0.1843f, 0.3569f, 1.0000f}},  // electricBlue #2f5bff
    {{1.0000f, 0.1490f, 0.2510f}},  // red #ff2640
}};

}  // namespace overloaded::game::palette
