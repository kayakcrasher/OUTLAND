#include "outland/world/lone_farm/Farm.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace outland::world::lone_farm {
namespace {
constexpr float west = -21, east = 27, front = -14, back = 27;   // the yard
struct Piece { const char* file; float x, z, turn; };
constexpr Piece pieces[]{
    {"farmhouse", 0, 0, 0}, {"stable", 19.4F, 14.3F, 6},
    {"hedge", -.84F, -5.34F, 0}, {"hedge", 7.57F, -5.34F, 0},
    {"postbox", -4.22F, -10.58F, 0}, {"picnic_table", 11.97F, -4.4F, 0},
    {"hand_pump", 9, 9, 0}, {"bales", 11.2F, 11.5F, 90}, {"bales", 11.2F, 14.2F, 96}, {"trough", -6, 13.2F, 0},
    // The paddock behind the house: 24 by 16 m, its gate toward the back door.
    {"fence", -18, 10, 0}, {"fence", -14, 10, 0}, {"fence", -10, 10, 0}, {"fence", -6, 10, 0}, {"gate", -2, 10, 0}, {"fence", 2, 10, 0},
    {"fence", -18, 26, 180}, {"fence", -14, 26, 180}, {"fence", -10, 26, 180}, {"fence", -6, 26, 180}, {"fence", -2, 26, 180}, {"fence", 2, 26, 180},
    {"fence", -20, 12, 90}, {"fence", -20, 16, 90}, {"fence", -20, 20, 90}, {"fence", -20, 24, 90},
    {"fence", 4, 12, -90}, {"fence", 4, 16, -90}, {"fence", 4, 20, -90}, {"fence", 4, 24, -90},
};
const Model& model(std::string_view file) {
    return *std::find_if(models.begin(), models.end(), [&](const Model& m) { return file == m.file; });
}
// Into the yard's own axes.
Vector2 local(float x, float z) {
    const float a = yaw * DEG2RAD, dx = x - site.x, dz = z - site.z;
    return {dx * std::cos(a) - dz * std::sin(a), dx * std::sin(a) + dz * std::cos(a)};
}
}

Vector3 yard(float x, float z) {
    const float a = yaw * DEG2RAD;
    Vector3 p{site.x + x * std::cos(a) + z * std::sin(a), 0, site.z - x * std::sin(a) + z * std::cos(a)};
    p.y = terrain::TerrainHeight::sample(p.x, p.z);
    return p;
}

int install(VerdaRegion& region) {
    if (!region.coastal_layout()) return 0;
    auto& towns = region.runtime_settlements();
    const auto roka = std::find_if(towns.begin(), towns.end(), [](const Settlement& s) { return s.id == "west_roka"; });
    if (roka == towns.end()) return 0;
    for (const auto& town : towns) {
        for (const auto& a : town.assets) {
            if (a.id.starts_with("lone_farm_placed_")) return 0;
            const Vector2 p = local(a.position.x, a.position.z);
            const float r = std::hypot(a.size.x, a.size.z) * .5F;
            if (p.x > west - r && p.x < east + r && p.y > front - r && p.y < back + r) return 0;
        }
        for (const auto& b : town.buildings) {
            const Vector2 p = local(b.position.x, b.position.z);
            const float r = std::hypot(b.size.x, b.size.z) * .5F;
            if (p.x > west - r && p.x < east + r && p.y > front - r && p.y < back + r) return 0;
        }
    }
    int placed = 0;
    roka->assets.reserve(roka->assets.size() + std::size(pieces));
    for (const auto& piece : pieces) {
        const Model& m = model(piece.file);
        WorldAsset a;
        a.id = "lone_farm_placed_" + std::to_string(++placed);
        a.model_path = path(m);
        a.position = yard(piece.x, piece.z);
        // A building stands on the highest ground under it: no grass through its floor.
        if (m.kind == creator::CreatorAssetCategory::Building)
            for (const float u : {-.5F, 0.0F, .5F}) for (const float v : {-.5F, 0.0F, .5F})
                a.position.y = std::max(a.position.y, yard(piece.x + u * m.size.x, piece.z + v * m.size.z).y);
        a.size = m.size;
        a.rotation_y = yaw + piece.turn;
        a.collision = true;
        a.vehicle.home = a.position;
        a.vehicle.home_yaw = a.rotation_y;
        if (placed == 1) {
            GameplayMarker home;   // the front room: someone lives here
            home.id = "lone_farm_home";
            home.type = GameplayMarkerType::BuildingPurpose;
            home.purpose = BuildingPurpose::Home;
            home.position = yard(3.34F, -2);
            home.position.y = a.position.y + .48F;
            home.size = {1.2F, 2.2F, 1.2F};
            home.rotation_y = yaw;
            roka->gameplay_markers.push_back(std::move(home));
            roka->survivors += 2;
        }
        roka->assets.push_back(std::move(a));
    }
    // A truck in the carport, and the track out to the highway.
    GameplayMarker truck;
    truck.id = "vehicle_spawn_truck_lone_farm";
    truck.type = GameplayMarkerType::VehicleSpawn;
    truck.position = yard(-9.2F, -.45F);
    truck.size = {2, 1.6F, 4.4F};
    truck.rotation_y = yaw + 180;
    roka->gameplay_markers.push_back(std::move(truck));
    roka->roads.push_back({yard(-7.6F, -45), yard(-7.6F, -4.6F), 5, RoadType::Dirt});
    physics::WorldCollision::invalidate_index();
    return placed;
}
}
