#pragma once
#include "outland/world/sky/DayNight.hpp"
#include <raylib.h>

// The world's light: the sun and the sky light shade every model by which way its faces point
// (the sun's side bright and warm, the side away lit only by the sky, undersides by the ground),
// and the air hazes everything into the horizon's colour with distance, so far hills and towns
// fade into the sky instead of standing flat against it. Both follow the time of day.
//
// Two shaders: one lit, for models with normals (terrain, buildings, props, vehicles); one that
// only hazes, for geometry without normals (anything drawn shape by shape, and the recorded road
// and building batches). Characters keep raylib's own shader (it does their skinning).
// OUTLAND_SHADING=0 turns it off; if the shaders don't compile, everything draws as before.
namespace outland::engine::render {

// Compile the shaders (after the window is open).
void shading_initialize();
void shading_shutdown();
[[nodiscard]] bool shading_enabled();
// Give a freshly loaded model the lit shader (or the haze one, if a mesh has no normals) and
// mipmapped, trilinear-filtered textures, so distant surfaces don't shimmer.
void shade_model(Model& model);
// Give a mesh with no vertex colours a white colour buffer (see WorldShading.cpp: some drivers
// read the missing attribute as transparent). shade_model does this for every mesh it shades.
void ensure_vertex_colours(Mesh& mesh);
// The haze-only shader for a material drawn without normals.
void shade_flat(Material& material);
// Once a frame, before the world is drawn: the sky now and where the eye is.
void shading_frame(const world::sky::SkyState& sky);
// Around the world pass: shapes drawn one by one get the haze too.
void shading_begin();
void shading_end();
// Road surfaces (the roads, slip roads, gores and aprons, laid a few centimetres over the land):
// the haze shader with a small depth bias that grows with distance, as the depth buffer's
// precision falls away, so the land never flickers through the asphalt far off. Between
// shading_surface_begin and _end (inside the world pass), and for recorded road batches.
void shading_surface_begin();
void shading_surface_end();
void shade_surface(Material& material);
// A render target's depth buffer at 24 bits. raylib asks the driver for an unsized depth buffer and
// some (laptop GPUs among them) give 16 bits: then the roads, laid 6-10 cm over the land, lose to it
// from ten metres off and grass shows through the asphalt. Desktop GL only (the phones' and the
// browser's GLES 3 targets are sized already); returns the bits the target ends up with (0: unknown).
int deepen_depth(RenderTexture2D& target);
// The finished scene onto the screen: an FXAA pass smooths the jagged edges (no multisampling -
// the world is drawn into a scaled render target), and a touch of sharpening offsets the stretch
// when the scene is drawn below the screen's resolution. Around the one DrawTexturePro of the scene.
// False (and nothing changes) when the shader isn't there; `on` false skips it (FAST graphics).
bool present_begin(Texture2D scene, int screen_width, int screen_height, bool on = true);
void present_end();

} // namespace outland::engine::render
