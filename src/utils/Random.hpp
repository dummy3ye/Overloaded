#pragma once

#include <cstdint>
#include <random>

namespace overloaded::utils {

// Small deterministic RNG wrapper, so runs can be reproduced from a seed.
class Random {
  public:
    explicit Random(std::uint32_t seed = 0x9E3779B9u) : engine_(seed) {}

    void seed(std::uint32_t value) {
        engine_.seed(value);
    }

    float range(float lo, float hi) {
        return std::uniform_real_distribution<float>(lo, hi)(engine_);
    }

    // Inclusive on both ends.
    int rangeInt(int lo, int hi) {
        return std::uniform_int_distribution<int>(lo, hi)(engine_);
    }

    bool chance(float probability) {
        return range(0.0f, 1.0f) < probability;
    }

    float sign() {
        return chance(0.5f) ? 1.0f : -1.0f;
    }

  private:
    std::mt19937 engine_;
};

} // namespace overloaded::utils
