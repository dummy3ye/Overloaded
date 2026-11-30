# Architecture

Dependencies only point downward:

    core (Application)
      |-- platform (GLFW window, input)
      |-- renderer (GL, shaders, pipeline)  --> game (types only)
      |-- audio (miniaudio)
      `-- game (pure logic)
            `-- utils

* `game/` knows nothing about OpenGL, GLFW or audio. It is what the unit tests link against.
* `renderer/` receives a `RenderScene` each frame and never reads game state directly.
* `Application` is the only place that connects input, the game session, audio and rendering.

## World convention

The player falls toward negative y. Rotors lie in the x/z plane. A rotor angle `a`
points along `(cos a, sin a)` in (x, z). The renderer applies `-a` around +y because
glm rotates the other way. `game/Collision.cpp` and `renderer/Renderer.cpp` must keep
this convention in sync.

## Collision

Each rotor layer is a hub circle plus bars. The player is a sphere. Vertical overlap is
swept between the previous and current y so a 60+ m/s fall cannot tunnel through a thin
rotor. The horizontal test rotates the player into each bar's local frame and does
circle against box.

## Render pipeline

1. Scene pass into an RGBA16F target: black voxel shaft (`tunnelVoxel.*`) lit only by the
   nearest rotors' colors, then the blades (`blade.*`) with rim glow and hazard stripes.
2. Bright pass and a 5 iteration separable blur at half resolution.
3. Composite (`composite.frag`): bloom, chromatic aberration, radial speed lines,
   vignette, death flash, ACES tonemap, gamma.
4. HUD: batched rectangles, seven segment digits.

The OpenGL functions are loaded by a small hand written loader in `renderer/GlFunctions.*`.
To use another GL function, add one line to the `OV_GL_FUNCTIONS` list.
