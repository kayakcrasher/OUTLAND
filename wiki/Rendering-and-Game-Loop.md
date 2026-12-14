# Rendering and Game Loop

OUTLAND uses raylib for its interactive
graphics runtime.

## Runtime Ownership

The main interactive loop is implemented
in Renderer::run().

Despite its name, Renderer.cpp coordinates
much more than graphics.

It connects input, gameplay, world simulation,
menus, audio, persistence and rendering.

Game.cpp separately provides basic game
initialization, running state and timekeeping.

Game::update() advances GameTime, but the
main entry point delegates interactive
execution to Renderer::run().

## Renderer Initialization

Renderer::initialize() performs:

- Window configuration
- Graphics window creation
- Shading initialization
- Frame pacing configuration

Native builds target 60 FPS.

Web builds delegate frame pacing to the
browser through requestAnimationFrame.

Multisampling is disabled by default.
OUTLAND_MSAA=1 enables four-sample MSAA.

## Frame Lifecycle

Each interactive frame begins with:

1. Platform frame initialization.
2. Processing platform save requests.
3. Preparing asset and character caches.
4. Starting performance measurements.
5. Preparing pointer input.
6. Calculating simulation delta time.
7. Updating input configuration.

The runtime then processes the active
game mode and relevant gameplay systems.

Rendering follows simulation and frame
preparation.

## Simulation Timing

The interactive loop limits simulation
delta time to 0.05 seconds.

When the pause menu is open outside a
LAN match, delta time is reduced to
0.00001 seconds.

GameTime separately records elapsed
time and prevents negative deltas.

## Rendering Pipeline

The scene uses an offscreen render target
when supported by the graphics driver.

The rendering pipeline includes:

- Sky and environmental shading
- Camera preparation
- Terrain
- Foliage
- World geometry
- Characters and other scene objects
- Screen presentation
- HUD and interface elements

## Dynamic Resolution

RenderScale adjusts scene resolution
using frame timing information.

The scene render target is recreated
when its required dimensions change.

World-space geometry is retained rather
than rebuilt for each resolution change.

If the driver cannot create a valid
scene framebuffer, OUTLAND falls back
to direct screen rendering.

This fallback disables scene resolution
scaling and the offscreen FXAA path.

## Input Integration

The runtime supports keyboard and mouse
as well as touchscreen controls.

Touch controls can be selected through
settings or detected automatically.

InputSystem, PointerEvents and TouchHUD
participate in the interactive runtime.

## Performance Monitoring

FrameTimings records rendering and
simulation performance.

The runtime also tracks scene model
and mesh counts.

These measurements support optimization
on desktop, mobile and web platforms.

## Shutdown

Renderer::shutdown() clears the world
asset model cache, shuts down shading,
closes the graphics window and resets
the initialized state.

## Architectural Considerations

Renderer.cpp is a major integration point.

Future contributors should inspect
existing subsystem interfaces before
adding additional runtime responsibilities.

Prefer independently testable gameplay
modules over embedding new game rules
directly in the renderer.

This is a development principle, not a
claim that all existing systems have
already been separated.

## Source References

- [Renderer.cpp](https://github.com/kayakcrasher/OUTLAND/blob/main/src/engine/render/Renderer.cpp)
- [Renderer.hpp](https://github.com/kayakcrasher/OUTLAND/blob/main/include/outland/engine/render/Renderer.hpp)
- [Game.cpp](https://github.com/kayakcrasher/OUTLAND/blob/main/src/engine/core/Game.cpp)
- [GameTime.cpp](https://github.com/kayakcrasher/OUTLAND/blob/main/src/engine/core/GameTime.cpp)
- [Engine Architecture](Engine-Architecture)
