#pragma once
// A counter bumped whenever static world geometry is edited in place (Creator move/rotate, undo,
// load): every spatial index over the region's buildings and assets (WorldCollision's,
// CombatWorld's, the renderer's) rebuilds when it changes. Header-only so any library can read it.
namespace outland::world::physics {
inline unsigned& static_geometry_generation() {
    static unsigned generation = 1;
    return generation;
}
}
