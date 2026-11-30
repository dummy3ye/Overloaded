# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.0] - 2026-12-01

### Added
- Core endless fall gameplay with procedural neon rotor spawning and speed dynamics (dive and air brake).
- OpenGL 3.3 Core renderer with shaders for tunnel, blades, bloom, HUD, and SDF text.
- UI screen flow: Home, Customize (rotor families and variants), Settings, Playing, Paused, and Game Over.
- Settings persistence to local storage (`settings.ini`).
- Procedural audio engine using `miniaudio` for wind noise and death impact.
- Custom rotor families, variants, and color palette generator tool.
- Unit test suite for game logic and collision detection using `ctest`.
- Multiplatform build support:
  - Linux build and run scripts.
  - Windows build scripts and Visual Studio 2022 `CMakePresets.json`.
  - macOS build script.
- Development tooling: Clang-format, Clang-tidy integration, Nix flake, Dev Container, and GitHub Actions CI.
