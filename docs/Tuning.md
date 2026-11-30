# Tuning

| What                         | Where                                           |
|------------------------------|-------------------------------------------------|
| Fall speeds, dive, brake     | `src/game/GameConfig.hpp`                        |
| How fast difficulty ramps    | `config::difficultyDepth`                        |
| Rotor spacing                | `config::spacingEasy` / `spacingHard`            |
| Rotor types and weights      | `src/game/ObstacleFactory.cpp`                   |
| Rotor colors                 | `tools/generatePalette.py`, then run it          |
| Shaft wall glow strength     | `lit * 0.55` and `attenuation` in `tunnelVoxel.frag` |
| Voxel size                   | `voxelCellSize` in `src/renderer/Renderer.cpp`   |
| Bloom amount                 | `* 0.9` and the bright pass threshold            |
| Speed line density           | `sectors` and `step(0.78, h)` in `composite.frag`|
| Mouse sensitivity            | `mouseSensitivity` in `src/core/Application.cpp` |

Set `OVERLOADED_ASSET_DIR` to a folder containing `shaders/` to iterate on GLSL
without rebuilding.
