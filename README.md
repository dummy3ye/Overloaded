# Overloaded

![Overloaded Cover Art](docs/coverArt.png)

**Overloaded** is a minimalist, first-person endless-fall arcade game written in **C++20** with **OpenGL 3.3 Core** and **GLSL**. You drop straight down an endless, pitch-black cylindrical voxel shaft while dodging spinning neon rotors—diving to build speed, braking to thread tight gaps, and surviving as rotor density and velocity escalate.

Linux-first, with Windows and macOS building from the same CMake project and no platform-specific game code.

---

## Gameplay & Physics

- **Escalating Freefall**: Base fall speed ramps from `16 m/s` up to `62 m/s` as difficulty scales toward `3,500 m` of depth.
- **Vertical & Lateral Control**: Steer across the `8 m`-radius shaft (`W A S D` / arrow keys), tilt and turn the camera with the mouse, **Dive** (`Space`, `1.45×` fall speed) for momentum, or engage the **Air Brake** (`Shift` or `Ctrl`, `0.60×` fall speed) to buy reaction time.
- **Tightening Gauntlet**: Vertical spacing between rotor tiers shrinks from `34 m` near the top down to `15 m` at peak difficulty, with swept vertical sphere-vs-box collision so high-speed drops never tunnel through `0.45 m` blades.

## Rotor Families & Customization

From the **Customize** screen (complete with a framed 3D live preview), you can toggle any combination of three rotor families, filter down to individual variants or `ALL (MIXED)`, and switch between six color themes:

- **Default Rotors**: Propeller, Short Fan, Offset Pair, Double Counter
- **Wedge Rotors**: 2-Blade Heavy Wedge, 3-Blade Turbine, 4-Blade Cross Wedge, 6-Blade Razor Turbine, Asymmetric Offset
- **Grid / Gate Rotors**: 2×2 Cross Grid, 3×3 Lattice, Off-Center Lattice, Single-Window Bulkhead, Dual-Lane Gate, Gate + Rotor Combo
- **Color Themes**: Classic Neon (8-color palette), Cyberpunk, Synthwave, Acid Lime, Electric Blue, and Monochrome

## Visuals, Audio & Tech Stack

- **HDR Render Pipeline** (`OpenGL 3.3 Core` + `GLSL`):
  1. `RGBA16F` scene pass: a 32-sided black voxel-gridded shaft (`tunnelVoxel.*`) illuminated dynamically by the 12 nearest spinning rotors, plus rim-lit, hazard-striped blades (`blade.*`).
  2. Half-resolution bright pass and 5-iteration separable Gaussian bloom (`bloomBright.frag`, `bloomBlur.frag`).
  3. Post-processing composite (`composite.frag`) with bloom, chromatic aberration, radial speed lines, vignette, death flash, ACES tonemapping, and gamma correction.
  4. HUD and menus rendered with SDF **Chakra Petch** typography, seven-segment depth/speed readouts, and glitch-animated titles on the Home and Play screens.
- **100% Procedural Audio**: Powered by `miniaudio` with zero external sound files—synthesizes speed-reactive wind rush and a low impact thump on death.
- **Screens & Persistence**: Home, Play Menu, Customize, Settings, Playing, Paused, and Game Over. Mouse sensitivity, master volume, camera motion scale (roll, FOV punch, speed lines), fullscreen, VSync, and rotor preferences are saved to `~/.local/share/Overloaded/settings.ini` on Linux and restored on launch.

---

## Controls

| Input                    | Action                       |
|--------------------------|------------------------------|
| `W` `A` `S` `D` / Arrows | Steer in the air             |
| Mouse                    | Turn and tilt the view       |
| `Space` (held)           | Dive, fall faster            |
| `Shift` or `Ctrl` (held) | Air brake, fall slower       |
| `R` / `Enter` / `Space`  | Restart after dying          |
| `F11`                    | Toggle fullscreen            |
| `Esc`                    | Back / pause / quit          |

During a run, the HUD shows your depth in meters (with your best run underneath) at the top left and a speed gauge along the right edge.

---

## Building & Running

GLFW, GLM, and `miniaudio` are fetched automatically by CMake at configure time if system installs are not found, so the first configure requires internet access.

### Linux

You need a C++20 compiler, CMake 3.24+, `git`, and the X11/Wayland and ALSA development packages used by GLFW and `miniaudio`:

```sh
# Debian / Ubuntu
sudo apt install build-essential cmake git libgl1-mesa-dev xorg-dev libasound2-dev

# Fedora
sudo dnf install gcc-c++ cmake git mesa-libGL-devel libXrandr-devel libXinerama-devel \
    libXcursor-devel libXi-devel libXext-devel alsa-lib-devel

scripts/buildLinux.sh
scripts/runLinux.sh
```

If you use [Task](https://taskfile.dev/), `Taskfile.yml` provides `task configure`, `task build`, `task run`, `task test`, `task format`, `task format-fix`, and `task palette`.

### Windows & macOS

Same CMake project: `scripts/buildWindows.bat` (Visual Studio 2022 or MinGW) and `scripts/buildMacos.sh`. Platform-specific code is limited to `src/utils/FileUtils.cpp` and the forward-compatible context hint in `src/platform/Window.cpp`.

#### Visual Studio

Open the repository folder directly in Visual Studio 2022 (16.8 or newer). It detects `CMakePresets.json`; choose the **windows-vs** preset and CMake configures and builds the solution targeting x64 Release with audio and tests enabled.

From a command prompt:

```bat
scripts\buildWindows.bat --vs
```

This configures with the Visual Studio generator and opens `build/Overloaded.sln`.

### CMake Options & Tests

```sh
-DOVERLOADED_ENABLE_AUDIO=OFF        # build without audio
-DOVERLOADED_BUILD_TESTS=OFF         # skip the unit tests
-DOVERLOADED_WARNINGS_AS_ERRORS=ON   # strict warnings
-DOVERLOADED_ENABLE_CLANG_TIDY=ON    # run clang-tidy during compilation
```

Run the unit tests with:

```sh
ctest --test-dir build --output-on-failure
```

---

## Architecture & Project Layout

Dependencies only point downward:

```text
core (Application)
  |-- platform (GLFW window, input)
  |-- renderer (GL, shaders, pipeline)  --> game (types only)
  |-- audio (miniaudio)
  `-- game (pure logic)
        `-- utils
```

- `game/` knows nothing about OpenGL, GLFW, or audio — it is what the unit tests link against.
- `renderer/` receives a `RenderScene` each frame and never reads game state directly.
- `Application` connects input, the game session, audio, and rendering.

See [docs/Architecture.md](docs/Architecture.md) and [docs/Tuning.md](docs/Tuning.md) for the world convention, swept collision, render pipeline, and tuning points.

```text
Overloaded/
  CMakeLists.txt          Top-level build
  Taskfile.yml            Task runner shortcuts
  cmake/                  CompilerWarnings, Platform, Dependencies modules
  assets/
    shaders/              GLSL: tunnel, blades, bloom, composite, HUD
    fonts/                Chakra Petch Regular & Bold (SIL OFL)
  src/
    main.cpp
    core/                 Application, main loop, backdrop, screen flow, settings
    game/                 Pure game logic: player, rotors, spawning, collision
    game/generated/       Palette.hpp (generated by tools/generatePalette.py)
    platform/             GLFW window and input
    renderer/             GL loader, shaders, meshes, framebuffers, HUD, pipeline, SDF fonts
    audio/                Procedural wind and death thump (miniaudio)
    utils/                Logging, math, RNG, file and asset paths
  vendor/                 Vendored stb_truetype header
  tests/                  Unit tests for game logic (ctest)
  tools/                  Python helpers: palette generator, source packager
  scripts/                Build, run, and format helpers per platform
  docs/                   Architecture.md, Tuning.md, coverArt.png, backgroundArt.png
```

**Naming**: No kebab-case anywhere — folders and files are `camelCase` or `PascalCase`.

---

## Contributing

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Formatting can be checked with `bash scripts/checkFormat.sh` (or fixed with `task format-fix`). Enable `clang-tidy` during configuration with `-DOVERLOADED_ENABLE_CLANG_TIDY=ON`.

Keep changes focused, add regression tests for changed behavior, and avoid editing vendored files under `vendor/` unless updating the upstream copy. See [CONTRIBUTING.md](CONTRIBUTING.md) for the full guide, including pre-commit hooks and development environments (`flake.nix` / Dev Container).

## License

- **Code**: [MIT License](LICENSE)
- **Fonts**: Chakra Petch Regular and Chakra Petch Bold (`assets/fonts/`) are licensed under the [SIL Open Font License](assets/fonts/OFL.txt).
