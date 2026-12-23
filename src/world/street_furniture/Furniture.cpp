#include "outland/world/street_furniture/Furniture.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace outland::world::street_furniture {
namespace {
constexpr std::string_view folder = "assets/street-furniture/";
constexpr float post = .677F;        // the lamp's post, behind the model's centre
constexpr float stop_depth = 1.36F, alt_depth = 1.96F;   // the transit kit's two shelters
constexpr float roadside = 9;        // how far off a road's edge something still faces it
constexpr float port_reach = 450;    // how far a harbour town's blue enamel goes

enum class Kind { None, StreetLight, TallPost, Shelter, WoodenShelter, Sign };
Kind old_kind(std::string_view path) {
    if (path.ends_with("Traffic lights/street_light.glb") || path.ends_with("Traffic lights/street_light_clean.glb")) return Kind::StreetLight;
    if (path.ends_with("transit/lamppost.glb") || path.ends_with("transit/lamppost_01.glb")) return Kind::TallPost;
    if (path.ends_with("transit/bus_stop.glb") || path.ends_with("transit/bus_stop_alt.glb")) return Kind::Shelter;
    if (path.ends_with("Bus stops/busstop_clean_bench.glb")) return Kind::WoodenShelter;
    if (path.find("transit/bus_stop_sign") != std::string_view::npos) return Kind::Sign;
    return Kind::None;
}

// Porto Luma and Suda Haveno have the port set, everywhere else the town set.
bool port(const VerdaRegion& region, Vector3 at) {
    const Settlement* nearest = nullptr;
    float best = port_reach;
    for (const auto& town : region.settlements())
        if (const float d = std::hypot(town.center.x - at.x, town.center.z - at.z); d < best) {best = d; nearest = &town;}
    return nearest && (nearest->id == "port_luma" || nearest->id == "south_haven");
}

// The yaw that turns a model's +x to the nearest road, or `otherwise` away from any.
float to_road(const VerdaRegion& region, Vector3 at, float otherwise) {
    float best = roadside, yaw = otherwise;
    for (const auto& town : region.settlements()) for (const auto& road : town.roads) {
        const float dx = road.end.x - road.start.x, dz = road.end.z - road.start.z, l2 = dx * dx + dz * dz;
        const float t = l2 < 1e-6F ? 0 : std::clamp(((at.x - road.start.x) * dx + (at.z - road.start.z) * dz) / l2, 0.0F, 1.0F);
        const float x = road.start.x + dx * t - at.x, z = road.start.z + dz * t - at.z, away = std::hypot(x, z);
        if (away < .01F || away - road.width * .5F >= best) continue;
        best = away - road.width * .5F;
        yaw = std::atan2(-z, x) * RAD2DEG;
    }
    return yaw;
}

// A turned rectangle on the ground.
struct Footprint { Vector2 at, front; float deep, wide; };
Footprint footprint(const WorldAsset& a) {
    const float yaw = a.rotation_y * DEG2RAD;
    Footprint f{{a.position.x, a.position.z}, {std::cos(yaw), -std::sin(yaw)}, a.size.x * .5F, a.size.z * .5F};
    if (a.type == AssetType::Tree) f.deep = f.wide = .3F;
    else if (lamp(a.model_path) || old_kind(a.model_path) == Kind::StreetLight) {   // (the post; its arm is overhead)
        f.at = {f.at.x - f.front.x * post, f.at.y - f.front.y * post};
        f.deep = f.wide = .36F;
    }
    return f;
}
bool overlap(const Footprint& a, const Footprint& b) {
    const Vector2 sides[]{a.front, {-a.front.y, a.front.x}, b.front, {-b.front.y, b.front.x}};
    for (const Vector2 n : sides) {
        const auto along = [&](Vector2 v) { return std::abs(n.x * v.x + n.y * v.y); };
        if (along({b.at.x - a.at.x, b.at.y - a.at.y}) >= along(sides[0]) * a.deep + along(sides[1]) * a.wide + along(sides[2]) * b.deep + along(sides[3]) * b.wide) return false;
    }
    return true;
}

// Slides a shelter along the pavement, no further than it must, off any lamp, tree, sign or other
// shelter its new footprint would take in.
void settle(WorldAsset& asset, Vector2 front, const VerdaRegion& region) {
    constexpr float step = .25F, furthest = 5, room = .15F;
    auto mine = footprint(asset);
    mine.deep += room; mine.wide += room;
    std::vector<Footprint> near;
    for (const auto& town : region.settlements()) for (const auto& other : town.assets) {
        if (&other == &asset || !other.collision || !other.vehicle.definition.empty() || other.size.y < .5F || other.size.x * other.size.z > 12) continue;
        if (std::hypot(other.position.x - mine.at.x, other.position.z - mine.at.y) < 14) near.push_back(footprint(other));
    }
    const Vector2 centre = mine.at;
    for (int k = 0; k * step * .5F <= furthest; ++k) {
        const float slide = static_cast<float>((k + 1) / 2) * step * (k % 2 ? 1.0F : -1.0F);
        mine.at = {centre.x - front.y * slide, centre.y + front.x * slide};
        if (std::any_of(near.begin(), near.end(), [&](const Footprint& f) { return overlap(mine, f); })) continue;
        asset.position.x = mine.at.x;
        asset.position.z = mine.at.y;
        return;
    }
}
}

bool lamp(std::string_view path) { return path.starts_with(folder) && path.find("street-lamp") != std::string_view::npos; }

bool shelter(std::string_view path) {
    const Kind kind = old_kind(path);
    return kind == Kind::Shelter || kind == Kind::WoodenShelter || (path.starts_with(folder) && path.find("bus-shelter") != std::string_view::npos);
}

bool line_stop(const WorldAsset& asset) {
    if (old_kind(asset.model_path) == Kind::Shelter) return true;
    return old_kind(asset.model_path) == Kind::None && shelter(asset.model_path) && !asset.id.starts_with("creator_urban_bus_stops_");
}

bool dress(WorldAsset& asset, const VerdaRegion& region) {
    const Kind kind = old_kind(asset.model_path);
    if (kind == Kind::None) return false;
    const char* model = "bus-stop-sign";
    Vector3 size{.42F, 3.0F, .72F};
    if (kind == Kind::StreetLight || kind == Kind::TallPost) {
        model = "street-lamp";
        size = {2.06F, 6.608F, .706F};
        if (kind == Kind::TallPost) {
            // A post in the middle of its model: the new one stands on the same spot.
            asset.rotation_y = to_road(region, asset.position, asset.rotation_y - 90);
            const float yaw = asset.rotation_y * DEG2RAD;
            asset.position.x += std::cos(yaw) * post;
            asset.position.z -= std::sin(yaw) * post;
        }
    } else if (kind != Kind::Sign) {
        model = "bus-shelter";
        size = {2.3085F, 3.2F, 4.261F};
        // The transit kit's shelters are open to +z, the wooden one and the new ones to +x.
        asset.rotation_y = to_road(region, asset.position, asset.rotation_y - (kind == Kind::Shelter ? 90.0F : 0.0F));
        const float yaw = asset.rotation_y * DEG2RAD;
        const Vector2 front{std::cos(yaw), -std::sin(yaw)};
        if (kind == Kind::Shelter) {
            // Deeper than the old ones: its back stays where theirs was, off the shopfront behind.
            const float out = (size.x - (asset.model_path.ends_with("bus_stop_alt.glb") ? alt_depth : stop_depth)) * .5F;
            asset.position.x += front.x * out;
            asset.position.z += front.y * out;
        }
        asset.size = size;
        settle(asset, front, region);
    }
    asset.model_path = std::string(folder) + model + (port(region, asset.position) ? "-port.glb" : "-town.glb");
    asset.size = size;
    asset.vehicle.home = asset.position;
    asset.vehicle.home_yaw = asset.rotation_y;
    return true;
}

Swapped install(VerdaRegion& region) {
    Swapped swapped;
    // The shelters fit in round the lamps and signs, and the wooden ones round Linio 1's.
    for (const int pass : {0, 1, 2}) for (auto& town : region.runtime_settlements()) for (auto& asset : town.assets) {
        const Kind kind = old_kind(asset.model_path);
        if (pass != (kind == Kind::Shelter ? 1 : kind == Kind::WoodenShelter ? 2 : 0) || !dress(asset, region)) continue;
        if (lamp(asset.model_path)) ++swapped.lamps;
        else if (shelter(asset.model_path)) ++swapped.shelters;
        else ++swapped.signs;
    }
    if (swapped.lamps + swapped.shelters + swapped.signs > 0) physics::WorldCollision::invalidate_index();
    return swapped;
}

}
