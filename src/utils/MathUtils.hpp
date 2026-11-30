#pragma once

#include <algorithm>
#include <cmath>

namespace overloaded::utils {

inline constexpr float pi = 3.14159265358979323846f;
inline constexpr float twoPi = 2.0f * pi;

inline float saturate(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}

inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

inline float smoothstep(float edge0, float edge1, float x) {
    const float t = saturate((x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}

// Moves current toward target by at most maxDelta.
inline float approach(float current, float target, float maxDelta) {
    if (current < target) return std::min(current + maxDelta, target);
    return std::max(current - maxDelta, target);
}

inline float wrapAngle(float radians) {
    float a = std::fmod(radians, twoPi);
    if (a < 0.0f) a += twoPi;
    return a;
}

inline float square(float v) {
    return v * v;
}

} // namespace overloaded::utils
