#pragma once

namespace overloaded::game::config {

// Shaft
inline constexpr float tunnelRadius = 8.0f;

// Player
inline constexpr float playerRadius = 0.30f;
inline constexpr float lateralMaxSpeed = 11.0f;
inline constexpr float lateralAcceleration = 70.0f;
inline constexpr float lateralDrag = 5.0f;
inline constexpr float maxTilt = 1.2f; // radians away from straight down

// Falling
inline constexpr float startFallSpeed = 16.0f;
inline constexpr float maxFallSpeed = 62.0f;
inline constexpr float diveMultiplier = 1.45f;
inline constexpr float brakeMultiplier = 0.60f;
inline constexpr float fallAcceleration = 28.0f;
inline constexpr float fallDeceleration = 40.0f;

// Difficulty ramps from 0 to 1 over this many meters of depth
inline constexpr float difficultyDepth = 3500.0f;

// Spawning
inline constexpr float firstObstacleDepth = 70.0f;
inline constexpr float spawnAhead = 170.0f;
inline constexpr float despawnBehind = 25.0f;
inline constexpr float spacingEasy = 34.0f;
inline constexpr float spacingHard = 15.0f;

// Rotors
inline constexpr float rotorThickness = 0.45f;
// Wedge blades flare from this fraction of their tip width at the hub.
inline constexpr float wedgeTaper = 0.18f;

} // namespace overloaded::game::config
