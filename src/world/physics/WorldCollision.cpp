#ifdef OUTLAND_STREETSCAPE
#include "outland/game/streetscape/Street.hpp"
#endif
#include "outland/world/physics/WorldCollision.hpp"
#ifdef OUTLAND_BANKA
#include "outland/game/banka/Bank.hpp"
#endif
#include "outland/world/Policio.hpp"
#ifdef OUTLAND_COAST
#include "outland/world/insulo/Insulo.hpp"
#endif
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/Highways.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <vector>
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/physics/MeshCollision.hpp"

namespace outland::world::physics {
namespace { bool doors_shut = false; }   // set while the player's movement is resolved

bool WorldCollision::circle_hits_box(
    const float player_x,
    const float player_z,
    const float player_radius,
    const float box_x,
    const float box_z,
    const float half_width,
    const float half_depth
) {
    const float nearest_x =
        std::clamp(
            player_x,
            box_x - half_width,
            box_x + half_width
        );

    const float nearest_z =
        std::clamp(
            player_z,
            box_z - half_depth,
            box_z + half_depth
        );

    const float dx =
        player_x - nearest_x;

    const float dz =
        player_z - nearest_z;

    return
        dx * dx +
        dz * dz <
        player_radius *
        player_radius;
}

bool WorldCollision::blocked(
    const Vector3 position,
    const VerdaRegion& region,
    const float player_radius,
    const std::string_view ignore_asset
) {
    return blocked_impl(position, region, player_radius, ignore_asset, nullptr);
}

bool WorldCollision::vehicle_blocked(
    const Vector3 position,
    const VerdaRegion& region,
    const float radius,
    const std::string_view ignore_asset,
    const bool flying
) {
    return blocked_impl(position, region, radius, ignore_asset, nullptr, true, false, flying);
}
bool WorldCollision::boat_blocked(
    const Vector3 position,
    const VerdaRegion& region,
    const float radius,
    const std::string_view ignore_asset
) {
    return blocked_impl(position, region, radius, ignore_asset, nullptr, true, true);
}

// La Levita's deck, bents and stations (world::north): the streets run on under them.
// So do the harbour's cranes (their portals straddle the quay) and the port's gate (its gantry over
// the terminal road): legs and posts stop you, the way between them is open.
bool WorldCollision::elevated(const WorldAsset& asset) {
    return asset.model_path.find("city/north/l_") != std::string::npos || asset.model_path.ends_with("civic/harbour_crane.glb") ||
           asset.model_path.ends_with("civic/port_gantry.glb");
}

bool WorldCollision::light_prop(const WorldAsset& asset) {
    if (!asset.vehicle.definition.empty() || asset.model_path.empty()) return false;
    const std::string& path = asset.model_path;
    for (const char* sturdy : {"Bollard", "Barrier", "Barricade", "Traffic lights", "lamppost", "bus_stop"})
        if (path.find(sturdy) != std::string::npos) return false;
    for (const char* light : {"Fence", "fence", "TrashCan", "Trash", "Litter/", "Cones", "Pallet", "Barrel", "busstop_bench", "Pipes/"})
        if (path.find(light) != std::string::npos) return true;
    return asset.size.y < 1.2F && std::max(asset.size.x, asset.size.z) < 1.5F;
}

bool WorldCollision::body_blocked(
    const Vector3 position,
    const float feet_y,
    const VerdaRegion& region,
    const float player_radius,
    const std::string_view ignore_asset
) {
    return blocked_impl(position, region, player_radius, ignore_asset, &feet_y);
}

namespace {
// Body volume above step height: anything lower than 0.5 m is stepped onto, not walked into.
// Against real geometry the torso is 0.32 m: a 1 m doorway or a stair between side rails fits.
bool mesh_body_blocked(const CollisionMesh& mesh, Vector3 local, float local_feet, float radius) {
    radius = std::min(radius, .32F);
    for (const float height : {0.85F, 1.3F, 1.7F})
        if (mesh.sphere_blocked({local.x, local_feet + height, local.z}, radius)) return true;
    return false;
}
}

namespace {
// Spatial index of the world's static assets (16 m cells; each asset is listed in every cell its
// reach overlaps), so a collision query looks at the few assets near it instead of all ~1,700.
// Vehicles move every frame and are checked separately. Rebuilt when the asset count changes or
// on invalidate_index() (Creator edits).
struct AssetIndex {
    static constexpr float cell = 16, margin = 3.5F;
    const VerdaRegion* region{nullptr};
    std::size_t signature{0};
    unsigned generation{0};
    std::unordered_map<std::int64_t, std::vector<const WorldAsset*>> cells;
    std::vector<const WorldAsset*> moving;
    static std::int64_t key(int x, int z) { return (static_cast<std::int64_t>(x) << 32) ^ static_cast<std::uint32_t>(z); }
};
unsigned index_generation = 1;
std::size_t signature_of(const VerdaRegion& region) {
    std::size_t signature = region.settlements().size();
    for (const auto& town : region.settlements()) {
        signature = signature * 1000003 + town.assets.size();
        // The vectors' storage: assets added (or a vector reallocated) is a new index.
        signature = signature * 31 + reinterpret_cast<std::uintptr_t>(town.assets.data());
    }
    return signature;
}
AssetIndex& asset_index(const VerdaRegion& region) {
    static AssetIndex index;
    const auto signature = signature_of(region);
    if (index.region == &region && index.signature == signature && index.generation == index_generation) return index;
    index.region = &region; index.signature = signature; index.generation = index_generation;
    index.cells.clear(); index.moving.clear();
    for (const auto& town : region.settlements()) for (const auto& asset : town.assets) {
        if (!asset.vehicle.definition.empty()) {index.moving.push_back(&asset); continue;}
        const float reach = asset.size.x + asset.size.z + AssetIndex::margin;
        const int x0 = static_cast<int>(std::floor((asset.position.x - reach) / AssetIndex::cell));
        const int x1 = static_cast<int>(std::floor((asset.position.x + reach) / AssetIndex::cell));
        const int z0 = static_cast<int>(std::floor((asset.position.z - reach) / AssetIndex::cell));
        const int z1 = static_cast<int>(std::floor((asset.position.z + reach) / AssetIndex::cell));
        for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) index.cells[AssetIndex::key(x, z)].push_back(&asset);
    }
    return index;
}
template <class F> bool any_asset_near(const VerdaRegion& region, float x, float z, F&& test) {
    const auto& index = asset_index(region);
    const auto found = index.cells.find(AssetIndex::key(static_cast<int>(std::floor(x / AssetIndex::cell)), static_cast<int>(std::floor(z / AssetIndex::cell))));
    if (found != index.cells.end()) for (const auto* asset : found->second) if (test(*asset)) return true;
    for (const auto* asset : index.moving) if (test(*asset)) return true;
    return false;
}
}

namespace {
// A lamp's or a signal's post: where its foot stands and how thick it is. The model is drawn
// centred on its bounds, and a street light's bounds take in the arm reaching over the road, so
// the post stands well off the asset's position (0.7 m for street_light.glb): found once per
// model from the collision mesh's triangles near the ground.
bool post_model(const WorldAsset& asset) {
    return asset.model_path.find("lamppost") != std::string::npos || asset.model_path.find("street_light") != std::string::npos ||
           asset.model_path.find("traffic_light") != std::string::npos || asset.model_path.find("street-lamp") != std::string::npos;
}
struct Post { float x{0}, z{0}, radius{.3F}; };
Post post_of(const WorldAsset& asset) {
    static std::unordered_map<std::string, Post> posts;
    auto found = posts.find(asset.model_path);
    if (found == posts.end()) {
        Post post;
        if (const auto* mesh = MeshCollisionLibrary::get(asset.model_path)) {
            float x0 = 1e9F, x1 = -1e9F, z0 = 1e9F, z1 = -1e9F;
            for (const auto& t : mesh->triangles) {
                if (std::max({t.a.y, t.b.y, t.c.y}) > mesh->min.y + 1.2F) continue;
                for (const Vector3& v : {t.a, t.b, t.c}) {x0 = std::min(x0, v.x); x1 = std::max(x1, v.x); z0 = std::min(z0, v.z); z1 = std::max(z1, v.z);}
            }
            if (x1 >= x0) post = {(x0 + x1) * .5F, (z0 + z1) * .5F, std::clamp(std::max(x1 - x0, z1 - z0) * .5F, .15F, .5F)};
        }
        found = posts.emplace(asset.model_path, post).first;
    }
    // Into the world: the model's local frame turned by the asset's yaw.
    const float yaw = asset.rotation_y * DEG2RAD, c = std::cos(yaw), s = std::sin(yaw);
    const Post& local = found->second;
    return {asset.position.x + local.x * c + local.z * s, asset.position.z - local.x * s + local.z * c, local.radius};
}
}

void WorldCollision::invalidate_index() { ++index_generation; }

namespace {
// The drawn roof of a house, shop or warehouse (VerdanArchitecture::draw_roof, roof_vertices)
// `local_x` metres to the side of its ridge.
float roof_height(const Building& building, const float local_x) {
    const float eaves = terrain::TerrainHeight::sample(building.position.x, building.position.z) + .44F + building.size.y;
    return eaves + building.size.x * .22F * std::max(0.0F, 1 - std::abs(local_x) / (building.size.x * .5F + .35F));
}
}

bool WorldCollision::at_sea(const Vector3 position, const VerdaRegion& region) {
    return region.coastal_layout() && std::hypot(position.x, position.z) > 1950 &&
           terrain::TerrainHeight::sample(position.x, position.z) <= layout::sea_level;
}

float WorldCollision::rooftop(const Vector3 position, const float from, const VerdaRegion& region) {
    constexpr float none = std::numeric_limits<float>::quiet_NaN();
    const float land = terrain::TerrainHeight::sample(position.x, position.z);
    if (!(from > land + 1.5F)) return none;
    if (float deck = 0; highways::deck(position.x, position.z, deck) && from > deck - 2) return none;
    float roof = land;
    for (const Settlement& settlement : region.settlements()) for (const Building& building : settlement.buildings) {
        const float dx = position.x - building.position.x, dz = position.z - building.position.z;
        const float reach = building.size.x + building.size.z;
        if (std::abs(dx) > reach || std::abs(dz) > reach) continue;
        const float angle = building.rotation_y * DEG2RAD;
        const float x = dx * std::cos(angle) - dz * std::sin(angle), z = dx * std::sin(angle) + dz * std::cos(angle);
        if (std::abs(x) > building.size.x * .5F + .35F || std::abs(z) > building.size.z * .5F + .35F) continue;
        if (const float y = roof_height(building, x); y <= from + .5F) roof = std::max(roof, y);
    }
    any_asset_near(region, position.x, position.z, [&](const WorldAsset& asset) {
        // (Something a car could stand on: not a tree's leaves, a crop or a bench.)
        if (asset.model_path.empty() || !asset.collision || !asset.vehicle.definition.empty() || asset.type == AssetType::Tree ||
            std::min(asset.size.x, asset.size.z) < 3 || asset.model_path.starts_with("assets/crops/") ||
            asset.model_path.find("tree") != std::string::npos || asset.model_path.find("Tree") != std::string::npos) return false;
        const float dx = position.x - asset.position.x, dz = position.z - asset.position.z, reach = asset.size.x + asset.size.z;
        if (std::abs(dx) > reach || std::abs(dz) > reach) return false;
        const auto* mesh = MeshCollisionLibrary::get(asset.model_path);
        const float yaw = asset.rotation_y * DEG2RAD;
        float floor = 0;
        if (mesh && mesh->floor_below(dx * std::cos(yaw) - dz * std::sin(yaw), dx * std::sin(yaw) + dz * std::cos(yaw), from + .5F - asset.position.y, floor))
            roof = std::max(roof, floor + asset.position.y);
        return false;
    });
    return roof > land + .3F ? roof : none;
}

bool WorldCollision::vehicle_footprint_blocked(
    const Vector3 centre,
    const float yaw,
    const float half_width,
    const float half_length,
    const VerdaRegion& region,
    const std::string_view ignore_asset
) {
    const float angle = yaw * DEG2RAD, c = std::cos(angle), s = std::sin(angle);
    const auto slim = [&](const WorldAsset& asset) -> bool {
        if (asset.id == ignore_asset || !asset.collision || !asset.vehicle.definition.empty()) return false;
#ifdef OUTLAND_REPAIRS
        if (asset.size.y>0 && centre.y>asset.position.y+asset.size.y+.05F) return false;
#endif
#ifdef OUTLAND_AIRTIME
        if (asset.size.y>0 && (centre.y>asset.position.y+asset.size.y+.05F || centre.y+1.6F<asset.position.y-.3F)) return false;   // over it, or under it
#endif
        float radius = 0, x = asset.position.x, z = asset.position.z;
        if (asset.model_path.empty()) radius = asset.type == AssetType::Tree ? .55F : .75F;
        else if (post_model(asset)) {const Post post = post_of(asset); x = post.x; z = post.z; radius = post.radius;}
        else if (!light_prop(asset) && asset.size.y >= .35F && std::max(asset.size.x, asset.size.z) < 1.6F)
            radius = std::max(asset.size.x, asset.size.z) * .5F;
        else return false;
        const float dx = x - centre.x, dz = z - centre.z;
        return circle_hits_box(dx * c - dz * s, dx * s + dz * c, radius, 0, 0, half_width, half_length);
    };
    // Every index cell the footprint reaches (a rig is longer than a cell is wide).
    const auto& index = asset_index(region);
    const float reach = std::hypot(half_width, half_length);
    const int x0 = static_cast<int>(std::floor((centre.x - reach) / AssetIndex::cell)), x1 = static_cast<int>(std::floor((centre.x + reach) / AssetIndex::cell));
    const int z0 = static_cast<int>(std::floor((centre.z - reach) / AssetIndex::cell)), z1 = static_cast<int>(std::floor((centre.z + reach) / AssetIndex::cell));
    for (int x = x0; x <= x1; ++x)
        for (int z = z0; z <= z1; ++z)
            if (const auto found = index.cells.find(AssetIndex::key(x, z)); found != index.cells.end())
                for (const auto* asset : found->second)
                    if (slim(*asset)) return true;
    return false;
}

bool WorldCollision::blocked_impl(
    const Vector3 position,
    const VerdaRegion& region,
    const float player_radius,
    const std::string_view ignore_asset,
    const float* feet_y,
    const bool vehicle,
    const bool boat,
    [[maybe_unused]] const bool flying,
    const bool assets
) {
#ifdef OUTLAND_AIRTIME
    // The height the body takes up: nothing wholly over or under it is in its way.
    const float low = feet_y ? *feet_y : position.y, high = low + (vehicle ? 1.6F : 1.9F);
#endif
    // The sea off the shore: cars stay out of it; swimmers and boats go out as far as the
    // island's waters run (sea_reach past the shoreline). Creator flight remains independent.
    if(region.coastal_layout() && std::hypot(position.x,position.z)>1950 &&
       terrain::TerrainHeight::sample(position.x,position.z)<=layout::sea_level
#ifdef OUTLAND_AIRTIME
       && !(vehicle && !boat && flying && position.y>layout::sea_level+splash)   // (a car in the air over the water)
#endif
#ifdef OUTLAND_COAST
       && !insulo::on_bridge(position.x,position.y,position.z)   // (Marŝtono's bridge, high over the water)
#endif
       ) {
#ifdef OUTLAND_REPAIRS
        if(vehicle && !boat && !(std::abs(position.x)<=10.01F && std::abs(position.z+2626.08F)<100.1F &&
            position.y>=layout::beach_top+.55F && WorldCollision::ground_height(position,layout::beach_top+.6F,region,.05F)>=layout::beach_top+.55F)) return true;
#else
        if(vehicle && !boat) return true;
#endif
        if(std::hypot(position.x,position.z)>layout::shore_radius(position.x,position.z)+sea_reach) return true;
    }
    // A highway's median barrier stops cars (people climb over it).
    if(vehicle && highways::network(region).barrier_hit(position,player_radius)) return true;
    // The walls under the ring's bridges stop everyone.
    if(!vehicle && highways::network(region).wall_hit({position.x,feet_y ? *feet_y : position.y,position.z},player_radius)) return true;

    for (
        const Settlement& settlement :
        region.settlements()
    ) {
        // ----------------------------------------------------
        // BUILDINGS
        // ----------------------------------------------------

        for (
            const Building& building :
            settlement.buildings
        ) {
            if(std::abs(position.x-building.position.x)>building.size.x+building.size.z+player_radius || std::abs(position.z-building.position.z)>building.size.x+building.size.z+player_radius)continue;
            const float angle = building.rotation_y * DEG2RAD;
            const float dx = position.x - building.position.x;
            const float dz = position.z - building.position.z;
            // Match the rendered house's local coordinates for any yaw.
            const float local_x = dx * std::cos(angle) - dz * std::sin(angle);
            const float local_z = dx * std::sin(angle) + dz * std::cos(angle);
#ifdef OUTLAND_AIRTIME
            // Over the roof (the walls below have no height of their own).
            if ((vehicle || feet_y) && low > roof_height(building, local_x) - .3F) continue;
#endif
            // OUTLAND buildings are playable spaces.
            // Match the modular shell rendered by VerdanArchitecture:
            // back wall, two side walls, and two front wall sections
            // separated by a real doorway.

            constexpr float wall_thickness = 0.24F;
            constexpr float doorway_width = 1.45F;

            const float half_width =
                building.size.x * 0.5F;

            const float half_depth =
                building.size.z * 0.5F;

            const float half_wall =
                wall_thickness * 0.5F;

            const float front_section_width =
                (building.size.x - doorway_width) * 0.5F;

            const float front_section_half =
                front_section_width * 0.5F;

            // Back wall.
            if (
                circle_hits_box(
                    local_x,
                    local_z,
                    player_radius,
                    0.0F,
                    half_depth,
                    half_width,
                    half_wall
                )
            ) {
                return true;
            }

            // Left wall.
            if (
                circle_hits_box(
                    local_x,
                    local_z,
                    player_radius,
                    -half_width,
                    0.0F,
                    half_wall,
                    half_depth
                )
            ) {
                return true;
            }

            // Right wall.
            if (
                circle_hits_box(
                    local_x,
                    local_z,
                    player_radius,
                    half_width,
                    0.0F,
                    half_wall,
                    half_depth
                )
            ) {
                return true;
            }

            // ------------------------------------------------
            // FRONT WALL / WINDOW SILLS
            // ------------------------------------------------
            //
            // The visual shell contains two real windows.
            // At walking height their sills remain physical
            // obstacles. The vault system will deliberately
            // allow the player to cross these zones.

            constexpr float window_width = 1.25F;

            const float window_x =
                building.size.x * 0.29F;

            const float left_window_left =
                -window_x - window_width * 0.5F;

            const float left_window_right =
                -window_x + window_width * 0.5F;

            const float right_window_left =
                window_x - window_width * 0.5F;

            const float right_window_right =
                window_x + window_width * 0.5F;

            auto front_wall_hit =
                [&](float x_min, float x_max) {

                    if (x_max <= x_min) {
                        return false;
                    }

                    return circle_hits_box(
                        local_x,
                        local_z,
                        player_radius,
                        (x_min + x_max) * 0.5F,
                        -half_depth,
                        (x_max - x_min) * 0.5F,
                        half_wall
                    );
                };

            // Far left wall.
            if (
                front_wall_hit(
                    -half_width,
                    left_window_left
                )
            ) {
                return true;
            }

            // Left window sill.
            if (
                front_wall_hit(
                    left_window_left,
                    left_window_right
                )
            ) {
                return true;
            }

            // Wall between left window and doorway.
            if (
                front_wall_hit(
                    left_window_right,
                    -doorway_width * 0.5F
                )
            ) {
                return true;
            }

            // The doorway: open, unless the player meets a shut door.
            if (doors_shut && building.door < .6F && front_wall_hit(-doorway_width * 0.5F, doorway_width * 0.5F)) {
                return true;
            }

            // Wall between doorway and right window.
            if (
                front_wall_hit(
                    doorway_width * 0.5F,
                    right_window_left
                )
            ) {
                return true;
            }

            // Right window sill.
            if (
                front_wall_hit(
                    right_window_left,
                    right_window_right
                )
            ) {
                return true;
            }

            // Far right wall.
            if (
                front_wall_hit(
                    right_window_right,
                    half_width
                )
            ) {
                return true;
            }
        }

    }

    // ----------------------------------------------------
    // WORLD ASSETS (only those near: spatial index)
    // ----------------------------------------------------
    if(!assets) return false;
    // Up on a ring bridge's deck, nothing standing on the ground beneath it is in the way.
    float deck_y=0;
    const bool on_deck=vehicle && highways::deck(position.x,position.z,deck_y) && position.y>deck_y-1.5F;
    const auto check = [&](const WorldAsset& asset) -> bool {
            if(asset.id==ignore_asset)return false;
            if(on_deck && asset.vehicle.definition.empty())return false;
            if(vehicle && light_prop(asset))return false;
#ifdef OUTLAND_AIRTIME
            // Trees, posts, props and cars are only as tall as they are, and stand where they
            // stand: a car under a bridge is not in the way of one on it, nor the other way about.
            // (Someone on foot who drops onto a car would sink into it: only well clear counts.)
            float under=0;
#ifdef OUTLAND_BANKA
            if(asset.model_path==game::banka::bank) under=game::banka::depth;   // (its vault is below its foot)
#endif
            if((vehicle || feet_y) && asset.size.y>0 &&
               (low>asset.position.y+asset.size.y+(!vehicle && !asset.vehicle.definition.empty() ? 2.0F : .05F) || high<asset.position.y-under-.3F)) return false;
#endif
#ifdef OUTLAND_REPAIRS
            // Bound the otherwise infinitely tall post, prop and parked-car tests.
            if (vehicle && asset.size.y>0 && position.y>asset.position.y+asset.size.y+.05F &&
                (asset.model_path.empty() || post_model(asset) || !asset.vehicle.definition.empty())) return false;
#endif
            // Paving, lots and pads (a few centimetres high) are driven over, not into.
            if(vehicle && asset.vehicle.definition.empty() && asset.size.y<.35F)return false;
            // Buildings you drive into (a filling station's canopy, a workshop's bays, the car lot, the
            // truck depot's shed, the parking garage's decks and ramps):
            // a car meets their real shape - columns, pumps, walls - not their bounding box.
            // So do the big ones (a ballpark and its car park, a town square, the prison yard): their
            // box would be a wall round open ground.
            const bool drive_in=asset.model_path.ends_with("civic/gas_station.glb") ||
               asset.model_path.ends_with("civic/mechanic_shop.glb") || asset.model_path.ends_with("civic/car_lot.glb") ||
               asset.model_path.ends_with("civic/truck_depot.glb") || asset.model_path.ends_with("civic/parking_garage.glb") ||
               elevated(asset);
            // Lamps and signals: a car hits the post, not the box round the arms reaching over the road.
            if(vehicle && asset.collision && post_model(asset)) {
                const Post post=post_of(asset);
                const float dx=position.x-post.x,dz=position.z-post.z,reach=player_radius+post.radius;
                return dx*dx+dz*dz<reach*reach;
            }
            // Everything else with a model: a car meets its real shape at bumper and roof height,
            // never its bounding box - a porch, a carport, an awning, a barn's open bay or a tree's
            // canopy would be an invisible wall round open ground.
            if(vehicle && asset.collision && asset.vehicle.definition.empty() && !asset.model_path.empty() &&
               (drive_in || std::max(asset.size.x,asset.size.z)>=large_model || MeshCollisionLibrary::get(asset.model_path))) {
                const float far=asset.size.x+asset.size.z+player_radius;
                if(std::abs(position.x-asset.position.x)>far || std::abs(position.z-asset.position.z)>far) return false;
                const auto* mesh=MeshCollisionLibrary::get(asset.model_path);
                if(!mesh && drive_in) return false;
                if(!mesh) {
                    const float dx=position.x-asset.position.x,dz=position.z-asset.position.z,yaw=asset.rotation_y*DEG2RAD;
                    return circle_hits_box(dx*std::cos(yaw)-dz*std::sin(yaw),dx*std::sin(yaw)+dz*std::cos(yaw),player_radius,0,0,asset.size.x*.5F,asset.size.z*.5F);
                }
                const float dx=position.x-asset.position.x,dz=position.z-asset.position.z,yaw=asset.rotation_y*DEG2RAD;
                const Vector3 local{dx*std::cos(yaw)-dz*std::sin(yaw),0,dx*std::sin(yaw)+dz*std::cos(yaw)};
                const float base=position.y-asset.position.y;
                // (From a low planter or a wall's foot at the bumper to the eaves at the roof; each probe
                // clear of the lowest 0.25 m, so a kerb or a paved edge is driven over, as a real one is.)
                const float probe=std::max(.15F,player_radius);
                for(const float height:{.35F,.75F,1.2F,1.6F})
                    if(mesh->sphere_blocked({local.x,base+std::max(height,.25F+probe),local.z},probe))return true;
                return false;
            }
            if(!asset.vehicle.definition.empty() || (!asset.model_path.empty() && asset.collision)) {
                if(!asset.vehicle.definition.empty() && (!asset.vehicle.enabled || !asset.collision))return false;   // (riding a trailer)
                const float dx=position.x-asset.position.x,dz=position.z-asset.position.z;
                const float reach=asset.size.x+asset.size.z+player_radius;if(std::abs(dx)>reach||std::abs(dz)>reach)return false;
                const float yaw=asset.rotation_y*DEG2RAD;
#ifdef OUTLAND_STREETSCAPE
                if(feet_y && *feet_y>=asset.position.y-.5F && *feet_y<asset.position.y+.9F &&
                   game::streetscape::seating(asset.model_path,asset.position,asset.rotation_y) &&
                   game::streetscape::touches_seat(dx*std::cos(yaw)-dz*std::sin(yaw),
                       dx*std::sin(yaw)+dz*std::cos(yaw),player_radius)) return true;
#endif
                // Walkers use the asset's real shape: doorways, windows and hollow interiors.
                if(feet_y && asset.vehicle.definition.empty())if(const auto* mesh=MeshCollisionLibrary::get(asset.model_path)) {
                    if(mesh_body_blocked(*mesh,{dx*std::cos(yaw)-dz*std::sin(yaw),0,dx*std::sin(yaw)+dz*std::cos(yaw)},*feet_y-asset.position.y,player_radius))return true;
                    return false;
                }
                if(circle_hits_box(dx*std::cos(yaw)-dz*std::sin(yaw),dx*std::sin(yaw)+dz*std::cos(yaw),player_radius,0,0,asset.size.x*.5F,asset.size.z*.5F))return true;
                return false;
            }
            if (!asset.collision) {
                return false;
            }

            float radius = 0.75F;

            if (
                asset.type ==
                AssetType::Tree
            ) {
                radius = 0.55F;
            }

            const float dx =
                position.x -
                asset.position.x;

            const float dz =
                position.z -
                asset.position.z;

            const float combined_radius =
                player_radius +
                radius;

            if (
                dx * dx +
                dz * dz <
                combined_radius *
                combined_radius
            ) {
                return true;
            }
        return false;
    };
    return any_asset_near(region, position.x, position.z, [&](const WorldAsset& asset) {return check(asset);});
}

Vector3 WorldCollision::resolve_player_movement(
    const Vector3 current_position,
    const Vector3 desired_position,
    const VerdaRegion& region,
    const float player_radius
) {
    Vector3 resolved =
        current_position;

    /*
     * Resolve X and Z independently.
     *
     * This allows the player to slide along
     * walls instead of sticking to them.
     */

    Vector3 test_x =
        resolved;

    test_x.x =
        desired_position.x;

    if (
        !blocked(
            test_x,
            region,
            player_radius
        )
    ) {
        resolved.x =
            desired_position.x;
    }

    Vector3 test_z =
        resolved;

    test_z.z =
        desired_position.z;

    if (
        !blocked(
            test_z,
            region,
            player_radius
        )
    ) {
        resolved.z =
            desired_position.z;
    }

    return resolved;
}


Vector3 WorldCollision::resolve_player_body(
    const Vector3 current_position,
    const Vector3 desired_position,
    const float feet_y,
    const VerdaRegion& region,
    const float player_radius
) {
    doors_shut = true;
    const Vector3 resolved = resolve_body_movement(current_position, desired_position, feet_y, region, player_radius);
    doors_shut = false;
    return resolved;
}

Vector3 WorldCollision::door_point(const Building& building) {
    const float angle = building.rotation_y * DEG2RAD, local_z = -building.size.z * .5F;
    return {building.position.x + local_z * std::sin(angle), building.position.y, building.position.z + local_z * std::cos(angle)};
}

Vector3 WorldCollision::resolve_body_movement(
    const Vector3 current_position,
    const Vector3 desired_position,
    const float feet_y,
    const VerdaRegion& region,
    const float player_radius
) {
    Vector3 resolved = current_position;
    Vector3 test_x = resolved; test_x.x = desired_position.x;
    if (!body_blocked(test_x, feet_y, region, player_radius)) resolved.x = desired_position.x;
    Vector3 test_z = resolved; test_z.z = desired_position.z;
    if (!body_blocked(test_z, feet_y, region, player_radius)) resolved.z = desired_position.z;
    return resolved;
}

float WorldCollision::paving(const Vector3 position, const float from, const VerdaRegion& region, const float step) {
    float top = std::numeric_limits<float>::quiet_NaN();
    const float land = terrain::TerrainHeight::sample(position.x, position.z);
    any_asset_near(region, position.x, position.z, [&](const WorldAsset& asset) {
        if (asset.model_path.empty() || !asset.vehicle.definition.empty() || asset.type == AssetType::Tree || asset.type == AssetType::House) return false;
        if (std::min(asset.size.x, asset.size.z) < 2.4F) return false;   // (not posts, walls, benches)
        const float dx = position.x - asset.position.x, dz = position.z - asset.position.z;
        const float reach = asset.size.x + asset.size.z;
        if (std::abs(dx) > reach || std::abs(dz) > reach) return false;
        const auto* mesh = MeshCollisionLibrary::get(asset.model_path);
        if (!mesh) return false;
        const float yaw = asset.rotation_y * DEG2RAD;
        float floor = 0;
        // (Up to the wheels' step, or to the paving's own limit over the land, whichever is higher: a car set down
        // on the land under a quay's apron belongs on top of it, and a real step it can't climb stops it as a wall.)
        const float reach_up = std::max(from + step, land + 1.2F);
        if (mesh->floor_below(dx * std::cos(yaw) - dz * std::sin(yaw), dx * std::sin(yaw) + dz * std::cos(yaw),
                reach_up - asset.position.y, floor)) {
            // Paving lies on the land: its top within 1.2 m of it (a quay's apron, a square, a kerb), however deep the
            // model reaches (a quay's sea wall goes down to the berth).
            const float y = floor + asset.position.y;
            if (y <= land + 1.2F && !(y <= top)) top = y;
        }
        return false;
    });
    return top;
}

float WorldCollision::ground_height(
    const Vector3 position,
    const float feet_y,
    const VerdaRegion& region,
    const float step
) {
    float ground = terrain::TerrainHeight::sample(position.x, position.z);
#ifdef OUTLAND_BANKA
    float cellar=-1e9F;
#endif
    // Under the Policio's headquarters the land is dug out for the basement: its floors hold you
    // (below), down to the range; the land's surface there is under the ground floor's slab.
    if (policio::in_cellar(position.x, position.z)) ground = policio::cellar_floor() - .5F;
    // A ring bridge's deck, for someone up on it.
    if (float deck = 0; highways::deck(position.x, position.z, deck) && feet_y + step >= deck - .3F) ground = std::max(ground, deck);
    // The drawn houses, shops and warehouses (VerdanArchitecture::draw_house) stand on a 0.44 m
    // foundation whose top is their floor: stand on it, not on the land under it (feet sunk into
    // the floor read as wading in a pool).
    constexpr float foundation = .44F, foundation_margin = .125F;
    for (const Settlement& settlement : region.settlements()) for (const Building& building : settlement.buildings) {
        const float dx = position.x - building.position.x, dz = position.z - building.position.z;
        const float reach = building.size.x + building.size.z;
        if (std::abs(dx) > reach || std::abs(dz) > reach) continue;
        const float angle = building.rotation_y * DEG2RAD;
        const float local_x = dx * std::cos(angle) - dz * std::sin(angle), local_z = dx * std::sin(angle) + dz * std::cos(angle);
        if (std::abs(local_x) > building.size.x * .5F + foundation_margin || std::abs(local_z) > building.size.z * .5F + foundation_margin) continue;
        const float top = terrain::TerrainHeight::sample(building.position.x, building.position.z) + foundation;
        if (feet_y + step >= top) ground = std::max(ground, top);
#ifdef OUTLAND_AIRTIME
        // Come down on the roof, it holds you.
        if (const float roof = roof_height(building, local_x); feet_y + step >= roof) ground = std::max(ground, roof);
#endif
    }
    any_asset_near(region, position.x, position.z, [&](const WorldAsset& asset) {
        // Anything model-backed can be stood on (road pieces, floor slabs), whatever its blocker flag.
        // (But not a field's leaves: people wade through a crop.)
        if (asset.model_path.empty() || !asset.vehicle.definition.empty() || asset.model_path.starts_with("assets/crops/")) return false;
        const float dx = position.x - asset.position.x, dz = position.z - asset.position.z;
        const float reach = asset.size.x + asset.size.z + 2;
        if (std::abs(dx) > reach || std::abs(dz) > reach) return false;
        const auto* mesh = MeshCollisionLibrary::get(asset.model_path);
        if (!mesh) return false;
        const float yaw = asset.rotation_y * DEG2RAD;
        float floor = 0;
        if (mesh->floor_below(dx * std::cos(yaw) - dz * std::sin(yaw), dx * std::sin(yaw) + dz * std::cos(yaw),
                feet_y + step - asset.position.y, floor)) {
#ifdef OUTLAND_BANKA
            // The vault is sealed below the plaza. Never pull a street-level player down.
            if(feet_y<asset.position.y-1 && floor<0 && asset.model_path==game::banka::bank)
                cellar=asset.position.y+floor;
#endif
            ground = std::max(ground, floor + asset.position.y);
        }
        return false;
    });
#ifdef OUTLAND_BANKA
    if(cellar>-1e8F) return cellar;
#endif
    return ground;
}

float WorldCollision::landing_height(const Vector3 position, const float feet_before, const float feet_now, const VerdaRegion& region) {
    return ground_height(position, std::max(feet_before, feet_now), region, .25F);
}

namespace {
// Something standing at chest height here (1.3 to 1.7 m over the feet): a model's own shape, and all
// of anything without one, or of a car, that is as tall as that.
bool chest_blocked(Vector3 at, float feet_y, const VerdaRegion& region) {
    constexpr float chest = 1.5F, radius = .22F;
    return any_asset_near(region, at.x, at.z, [&](const WorldAsset& asset) {
        const bool vehicle = !asset.vehicle.definition.empty();
        if (!asset.collision || (vehicle && !asset.vehicle.enabled)) return false;
        const float dx = at.x - asset.position.x, dz = at.z - asset.position.z, reach = asset.size.x + asset.size.z + radius;
        if (std::abs(dx) > reach || std::abs(dz) > reach) return false;
        const float yaw = asset.rotation_y * DEG2RAD;
        const float x = dx * std::cos(yaw) - dz * std::sin(yaw), z = dx * std::sin(yaw) + dz * std::cos(yaw);
        const float y = feet_y + chest - asset.position.y;
        const auto* mesh = vehicle || asset.model_path.empty() ? nullptr : MeshCollisionLibrary::get(asset.model_path);
        if (mesh) return mesh->sphere_blocked({x, y, z}, radius);
        return y > -radius && y - radius < asset.size.y &&
               std::hypot(std::max(0.0F, std::abs(x) - asset.size.x * .5F), std::max(0.0F, std::abs(z) - asset.size.z * .5F)) < radius;
    });
}
}

bool WorldCollision::mesh_vault_target(
    const Vector3 position,
    const float feet_y,
    Vector3 forward,
    const VerdaRegion& region,
    Vector3& landing_position
) {
    forward.y = 0;
    const float length = std::sqrt(forward.x * forward.x + forward.z * forward.z);
    if (length < .01F) return false;
    forward = {forward.x / length, 0, forward.z / length};
    // Only vault when something waist-high blocks the way but the chest-high gap is open.
    if (!body_blocked({position.x + forward.x * .6F, position.y, position.z + forward.z * .6F}, feet_y, region, .45F)) return false;
    for (float distance = 1.2F, checked = 0; distance <= 2.21F; distance += .25F) {
        // Over it, the way at chest height is clear of everything.
        for (; checked + .2F <= distance; checked += .2F) {
            const Vector3 at{position.x + forward.x * (checked + .2F), position.y, position.z + forward.z * (checked + .2F)};
            doors_shut = true;
            const bool walled = blocked_impl(at, region, .22F, {}, &feet_y, false, false, false, false);
            doors_shut = false;
            if (walled || chest_blocked(at, feet_y, region)) return false;
        }
        const Vector3 landing{position.x + forward.x * distance, position.y, position.z + forward.z * distance};
        if (!body_blocked(landing, feet_y, region, .45F)) {landing_position = landing; return true;}
    }
    return false;
}

bool WorldCollision::window_vault_target(
    Vector3 position,
    Vector3 forward,
    const VerdaRegion& region,
    Vector3& landing_position
) {
    constexpr float window_width = 1.25F;

    // How close the player must be to the window wall.
    constexpr float vault_reach = 1.35F;

    // Distance placed beyond the wall after vaulting.
    // Keep the player's body and first-person camera comfortably
        // clear of the wall after crossing the window opening.
        constexpr float landing_clearance = 1.65F;

    // Require the player to actually face toward the wall.
    constexpr float minimum_facing = 0.30F;

    for (const Settlement& settlement : region.settlements()) {
        for (const Building& building : settlement.buildings) {
            const float angle =
                building.rotation_y * DEG2RAD;

            const float cosine =
                std::cos(angle);

            const float sine =
                std::sin(angle);

            const float dx =
                position.x - building.position.x;

            const float dz =
                position.z - building.position.z;

            // World -> building-local coordinates.
            const float local_x =
                dx * cosine -
                dz * sine;

            const float local_z =
                dx * sine +
                dz * cosine;

            const float half_depth =
                building.size.z * 0.5F;

            // Windows currently live on the front wall.
            const float front_z =
                -half_depth;

            if (
                std::abs(local_z - front_z) >
                vault_reach
            ) {
                continue;
            }

            const float window_x =
                building.size.x * 0.29F;

            const float half_window =
                window_width * 0.5F;

            const bool at_left_window =
                std::abs(local_x + window_x) <=
                half_window;

            const bool at_right_window =
                std::abs(local_x - window_x) <=
                half_window;

            if (
                !at_left_window &&
                !at_right_window
            ) {
                continue;
            }

            // Transform facing direction into building-local space.
            const float local_forward_z =
                forward.x * sine +
                forward.z * cosine;

            // Determine whether we're outside or inside.
            const bool outside =
                local_z < front_z;

            // Outside player must face inward (+local Z).
            // Inside player must face outward (-local Z).
            const float required_direction =
                outside ? 1.0F : -1.0F;

            if (
                local_forward_z *
                required_direction <
                minimum_facing
            ) {
                continue;
            }

            // Preserve the player's X alignment with the window,
            // but move them safely to the opposite side.
            const float landing_local_x =
                local_x;

            // (Not from up on the roof.)
            const float feet = position.y - 1;
            if (feet > roof_height(building, local_x) - .3F) continue;
            // As far in as there is room to stand: nearer the window in a small room.
            for (const float clearance : {landing_clearance, 1.2F, .8F}) {
                const float landing_local_z = outside ? front_z + clearance : front_z - clearance;

                // Building-local -> world coordinates.
                const Vector3 landing{
                    building.position.x + landing_local_x * cosine + landing_local_z * sine,
                    position.y,
                    building.position.z - landing_local_x * sine + landing_local_z * cosine
                };
                if (body_blocked(landing, feet, region, .45F)) continue;
                landing_position = landing;
                return true;
            }
        }
    }

    return false;
}

// Lives here (not MeshCollision.cpp) so the mesh loader stays free of world dependencies.
void MeshCollisionLibrary::preload(const VerdaRegion& region) {
    for (const auto& settlement : region.settlements())
        for (const auto& asset : settlement.assets)
            if (asset.collision && asset.vehicle.definition.empty()) get(asset.model_path);
}
} // namespace outland::world::physics
