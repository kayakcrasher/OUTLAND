# GPU skinning: handoff

Branch: `claude/nice-ritchie-n34y3v` (alias `nice-ritchie`). **Not on main.** It sits on the same
branch as the held Renderer split, so it goes to main with it, or on its own on the maintainer's
word. **Off by default** (CMake option `OUTLAND_GPU_SKINNING`, OFF) until it has been tried on real
GPUs.

## Status

- **Implemented and tested** on desktop GL 3.3 (Mesa llvmpipe under Xvfb).
- **Not tried** on a laptop GPU, Android (GLES 3), the web build (WebGL 2) or Windows. The GLES
  shader variant is written (the bone matrices reach GLES transposed; see below), but it has never
  run.

## What it does

Every character body is posed every frame: by the procedural gait (`SkeletalGait`) or by a clip
(`AnimationController`). raylib's `UpdateModelAnimation` then skins every vertex on the CPU and
re-uploads the positions and normals, for every draw.

With GPU skinning:
- **The vertex shader skins.** Each character mesh gets two more vertex buffers, its bone indices
  and weights, on its VAO, at the attribute slots raylib reserves for them (7 and 8).
- **The materials switch shaders.** Materials still on raylib's default shader get the skinned
  shader: raylib's default shader (characters are unlit) with the skinning in front of it.
- **Posing gets cheaper.** It computes only the bone matrices, with raylib's own math, and
  `DrawModelEx` uploads them as a uniform.

raylib's own GPU skinning (`SUPPORT_GPU_SKINNING`) is off in its default build and in the system
raylib Linux links, so nothing here depends on it.

**A body stays on the CPU path**, exactly as before, when any of these holds:
- the option is off;
- the shader did not compile;
- the driver has no VAOs;
- the rig has more bones than the shader holds;
- a material already has a shader of its own.

The shader holds 128 bone matrices where the driver has the uniforms for them, else 64. One slot
is kept as identity, for meshes without bone data. All the game's PSX characters (33 to 65 bones)
fit; the two hazmat rigs (131 and 183 bones) stay on the CPU.

**The car-seat fit** (`fit_seated_model`) reads posed vertices on the CPU. For an attached body
sitting in a cabin, `skin_on_cpu` fills those vertices without uploading anything.

## Switching it on

- **Build:** `-DOUTLAND_GPU_SKINNING=ON` makes it the default.
- **At start, in any build:** the environment variable `OUTLAND_GPU_SKINNING=1` turns it on, and
  `=0` turns it off. Use this to compare on a device without rebuilding.
- **The log** says `OUTLAND GPU skinning: on (up to 127 bones a rig)` the first time a body is
  attached, or that the shader did not compile.

## Results (this container: llvmpipe, 4 cores)

- **Skinning alone, per body draw:** raylib's CPU skinning took 49.9 µs; the bone matrices alone
  took 4.3 µs. This is the CPU time a laptop gets back, about 46 µs per visible body per frame
  (about 1.8 ms with 40 bodies).
- **Pose and submit, per body:** about 0.17 ms on both paths here. The procedural gait (about
  120 µs a body) dominates, and llvmpipe does the GPU's vertex work on the CPU, so this container
  can't show the gain end to end. **The gait is the bigger CPU cost now**, and the next candidate.
- **The Royale benchmark doesn't measure this.** Its measured window is the helicopter drop, where
  no bodies are drawn through `CharacterRenderer`. Explore runs were within this host's noise.

## Tests

`outland_gpu_skinning_tests` (`tests/integration/assets/test_gpu_skinning.cpp`) needs a window:
- It is **skipped** (return code 77) with no display. Run it with `DISPLAY` set (Xvfb works).
- On the real gait (the renderer's skin space and metres), for 8 game characters, in walk, run and
  idle, it checks:
  - the same bone matrices as raylib's;
  - `skin_on_cpu` gives raylib's vertices;
  - **the pictures drawn by the GPU match the CPU's**, from the front and the side;
  - a walking body differs from its bind pose (the shader really skins);
  - attach and detach hand the shader back.
- It also prints the timings above.

Full suite: 202 of 202 (DEV, RelWithDebInfo, with a display). The tests that stub raylib (the
animation, gait and character-renderer tests) link only `GpuSkinning.cpp`, which has no GL in it,
and stay on the CPU path.

## Files

- New: `include/outland/characters/GpuSkinning.hpp`.
- New: `src/characters/GpuSkinning.cpp`, the registry and posing, with no GL.
- New: `src/characters/GpuSkinningGL.cpp`, the shader and the buffers, registered by
  `install()`.
- New: `src/characters/GpuSkinningState.hpp`.
- New: `tests/integration/assets/test_gpu_skinning.cpp`.
- Changed: `AnimationController.cpp` and `SkeletalGait.cpp`: `UpdateModelAnimation` becomes
  `gpu_skinning::pose_model`.
- Changed: `CharacterRenderer.cpp`: attach on draw, the release hook, and the seat fit.
- Changed: `ModelCache.hpp`/`.cpp`: an optional release hook.
- Changed: `Renderer.cpp` (`initialize` and `shutdown`, outside `run()`): `install()` and
  `shutdown()`.
- Changed: `CMakeLists.txt`: the option, the new sources and the test.

## Next

1. **Try it on a laptop and a phone:** `OUTLAND_GPU_SKINNING=1`, then walk through a busy town.
   Bodies should look exactly as before, and the log should say `on`. On the web and Android this
   is the first run of the GLES variant.
2. **If it holds, turn the option on by default.**
3. **Then look at `SkeletalGait::sample`**, now the larger per-body cost.
