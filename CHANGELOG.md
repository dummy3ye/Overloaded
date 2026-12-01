# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.1.1] - 2026-12-01

### Added
- Customize menu overhaul with `ALL` variant mix, color palette themes, framed 3D preview, and discrete toggle/arrow controls.
- Cyberpunk glitch and ambient animations on Home (`OVERLOADED`) and Play Menu (`PLAY`) titles with multi-intensity bursts, glyph corruption, chromatic split shadows, slice lines, block displacement, and ambient scanline drift.
- `Renderer::measureText` for accurate centered indicator layout.

### Changed
- Rebalanced the Gate + Rotor obstacle combo into an eye-of-the-storm ring turbine.
- Updated Home and Play Menu options to Title Case (`Play`, `Settings`, `Quit` and `Start Run`, `Customize`, `Back`) with stationary labels and animated `>` / `<` chevron indicators.
- Removed unnecessary accent bars from the Home screen and bottom control hints from the Customize menu.

### Fixed
- Fixed left/right held-key repeat timing in Customize and Settings menus with an initial repeat delay (`0.38s`) followed by consistent `0.12s` repeat intervals.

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

[Unreleased]: https://github.com/dummy3ye/Overloaded/compare/v0.1.1...HEAD
[0.1.1]: https://github.com/dummy3ye/Overloaded/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/dummy3ye/Overloaded/releases/tag/v0.1.0
