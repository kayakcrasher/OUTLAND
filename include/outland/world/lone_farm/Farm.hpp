#pragma once
#include "outland/creator/CreatorAssetRegistry.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <array>
#include <string>
// The Lone Farm (docs/lone-farm-handoff.md): the pack's eleven models for the builder's menu, and
// one farm standing in the world, beside the ring highway north-east of Roka.
namespace outland::world::lone_farm {
enum class Shelf : unsigned char { Building, Nature, Prop };   // where the builder keeps it
struct Model { const char* file; const char* name; Shelf shelf; Vector3 size; };   // (size: x, y up, z)
inline constexpr std::array<Model, 11> models{{
    {"farmhouse", "Farmhouse with carport", Shelf::Building, {22.72F, 8.24F, 10.93F}},
    {"cottage", "Cottage", Shelf::Building, {11.54F, 8.24F, 10.93F}},
    {"stable", "Stable", Shelf::Building, {12.08F, 6.94F, 18.69F}},
    {"hedge", "Clipped hedge", Shelf::Nature, {4.607F, 1.145F, .959F}},
    {"bales", "Hay bales", Shelf::Prop, {2.02F, 1.006F, .72F}},
    {"hand_pump", "Hand pump", Shelf::Prop, {.8F, 1.504F, 1.085F}},
    {"trough", "Water trough", Shelf::Prop, {2.48F, .72F, 1.06F}},
    {"fence", "Paddock fence, 4 m", Shelf::Prop, {4, 1.46F, .225F}},
    {"gate", "Paddock gate, 4 m", Shelf::Prop, {4, 1.46F, .17F}},
    {"postbox", "Postbox", Shelf::Prop, {.32F, 1.86F, .63F}},
    {"picnic_table", "Picnic table", Shelf::Prop, {2.14F, .762F, 1.742F}},
}};
inline std::string path(const Model& m) { return std::string("assets/lone-farm/") + m.file + ".glb"; }
#ifdef OUTLAND_DEV_TOOLS   // (the release game has no builder, nor its registry)
inline void add(creator::CreatorAssetRegistry& registry) {
    const auto category = [](Shelf shelf) {
        return shelf == Shelf::Building ? creator::CreatorAssetCategory::Building : shelf == Shelf::Nature ? creator::CreatorAssetCategory::Nature : creator::CreatorAssetCategory::Prop;
    };
    for (const auto& m : models)
        (void)registry.add({.id = std::string("lone_farm_") + m.file, .name = std::string("Lone Farm - ") + m.name, .category = category(m.shelf),
            .model_path = path(m), .thumbnail_path = "", .footprint = {m.size.x, m.size.z, m.size.y},
            .placement = {}, .default_scale = 1, .tags = {"verda", "farm", "rural"}});
}
#endif
// Where it stands: the farmhouse's middle, its front (-z) to the highway.
inline constexpr Vector3 site{-1445, 0, -65.9F};
inline constexpr float yaw = 86.3F;
// A place in the yard (x across the front, z back from it), on the land there.
Vector3 yard(float x, float z);
// Puts the farm there once the map is loaded. How many pieces it put: none if anything of the
// map's stands in the yard (a player's own map), or if it is there already.
int install(VerdaRegion& region);
}
