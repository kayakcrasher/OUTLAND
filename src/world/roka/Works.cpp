#include "outland/world/roka/Works.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace outland::world::roka {
namespace {
constexpr float block = .15F;   // the paved blocks' tops above the pad
constexpr float yard = .06F;    // the works yard's concrete
constexpr Piece placed[]{
    // The ironworks: north and south of the works road, inside the old chain-link fence.
    {"works_apron", -167, -58.5F, -.5F, 0, {73, .56F, 101}},
    {"works_apron", -167, 58.5F, -.5F, 0, {73, .56F, 101}},
    {"steelworks", -155.5F, -85, yard, 180, {47, 18.1F, 28}},
    {"blast_furnace", -191.2F, -84, yard, 180, {23, 32.533F, 26}},
    {"smokestack", -164, -103.5F, yard, 0, {5.6F, 42, 5.6F}},
    {"smokestack", -146, -103.5F, yard, 0, {5.6F, 42, 5.6F}},
    {"ore_siding", -198.5F, -40, yard, 0, {4, 3.35F, 40}},
    {"machine_works", -157, 84, yard, 0, {50, 9.7F, 27.2F}},
    {"smokestack", -141, 103.5F, yard, 0, {5.6F, 42, 5.6F}},
    {"stock_crane", -193.5F, 84, yard, 0, {18, 13.2F, 28}},
    {"works_gate", gate_x, 0, 0, 90, {40, 9.748F, 1.9F}},
    // The goods yards: the first thing the highway from the capital comes to.
    {"warehouse", 74, -84, block, 180, {44.16F, 11.56F, 26.8F}},
    {"dock_steps", 61.4F, -69.8F, block, 180, {2.5F, 1.908F, 1.605F}},
    {"dock_steps", 86.6F, -69.8F, block, 180, {2.5F, 1.908F, 1.605F}},
    {"dock_steps", 74, -98.2F, block, 0, {2.5F, 1.908F, 1.605F}},
    {"water_tower", 104.5F, -88, block, 0, {10, 26, 10}},
    {"stock_crane", 95, 65, block, 0, {18, 13.2F, 28}},
    // Placo de la Laboristoj, and the worker flats' yards.
    {"workers_monument", 0, 0, block, 0, {10.4F, 9.344F, 10.4F}},
    {"courtyard", -80, -94, block, 0, {5, 2.2F, 11}},
    {"courtyard", -80, -66, block, 180, {5, 2.2F, 11}},
    {"courtyard", -80, 66, block, 0, {5, 2.2F, 11}},
    {"courtyard", -80, 94, block, 180, {5, 2.2F, 11}},
};
constexpr Workplace works[]{
    {"roka_works_steel", "ŜTALEJO", "ENIRO NUR POR LABORISTOJ", -145.2F, -75.2F, .3F, 180},
    {"roka_works_machines", "MAŜINFABRIKO", "ENIRO NUR POR LABORISTOJ", -146.85F, 74.2F, .3F, 0},
    {"roka_works_goods", "MAGAZENO", "ŜARĜEJO · KAMIONOJ", 74, -76.4F, 1.35F, 180},
};
struct Loot { const char* table; float x, z, up; };
constexpr Loot loot[]{
    {"weapons", -171.6F, -79, 4.4F},   // the steelworks' control gallery
    {"general", -166, -90, .3F}, {"medical", -143, -79, .3F},
    {"general", -174, 93, .3F}, {"weapons", -138.4F, 91, .3F}, {"general", -161, 82, .3F},
    {"general", 66, -88, 1.4F}, {"medical", 82, -88, 1.4F}, {"general", 90, -78, 1.4F},
};
// The furnace and stacks stand turned about, so these are world offsets, not model ones.
constexpr Vent stacks[]{{-164, 42.1F, -103.5F, 1.5F}, {-146, 42.1F, -103.5F, 1.5F}, {-141, 42.1F, 103.5F, 1.2F}};
constexpr Vent fires[]{
    {-192.2F, 27.2F, -83, 2.4F}, {-192.2F, 1.1F, -78.8F, 1.4F},   // the furnace's throat and its tap hole
    {-158.7F, 2, -90.6F, 3}, {-149.9F, 2, -90.6F, 3}, {-141.1F, 2, -90.6F, 3},   // the three hearths, seen through the windows
    {-155.5F, 17.2F, -85, 5},   // the heat out of the roof's monitor
};

struct Box { float x, z, hx, hz, c, s; };
Box footprint(float x, float z, Vector3 size, float yaw) {
    return {x, z, size.x * .5F, size.z * .5F, std::cos(yaw * DEG2RAD), std::sin(yaw * DEG2RAD)};
}
bool overlap(const Box& a, const Box& b) {
    const float dx = b.x - a.x, dz = b.z - a.z;
    for (const Box* q : {&a, &b})
        for (const Vector2 axis : {Vector2{q->c, -q->s}, Vector2{q->s, q->c}}) {
            const auto reach = [&](const Box& k) {
                return k.hx * std::abs(k.c * axis.x - k.s * axis.y) + k.hz * std::abs(k.s * axis.x + k.c * axis.y);
            };
            if (std::abs(dx * axis.x + dz * axis.y) >= reach(a) + reach(b) - .01F) return false;
        }
    return true;
}
bool ground_piece(std::string_view model) { return model == "works_apron"; }
// What the kit scattered about the yards by hash: moved out of the way of a building.
bool clutter(const WorldAsset& a) {
    return a.id.starts_with("creator_industrial_barrel_") || a.id.starts_with("creator_industrial_pallet_") ||
           a.id.starts_with("creator_urban_pipes_pipe_");
}
// Pavings and the square's own plinth are built on.
bool surface(const WorldAsset& a) {
    return a.model_path.find("/city/ground/") != std::string::npos;
}
bool nearby(const Vector3 p) { return std::abs(p.x - centre_x) < 240 && std::abs(p.z - centre_z) < 240; }
}

std::span<const Piece> pieces() { return placed; }
std::span<const Workplace> workplaces() { return works; }
std::span<const Vent> chimneys() { return stacks; }
std::span<const Vent> glows() { return fires; }
float pad() { return terrain::TerrainHeight::sample(centre_x, centre_z); }

bool installed(const VerdaRegion& region) {
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) if (a.id.starts_with("roka_works_")) return true;
    return false;
}

bool install(VerdaRegion& region) {
    if (!region.coastal_layout() || installed(region)) return false;
    auto& towns = region.runtime_settlements();
    Settlement* city = nullptr;
    int yards = 0;
    bool square = false;
    for (auto& town : towns) {
        if (town.id == "west_roka" && std::abs(town.center.x - centre_x) < .1F && std::abs(town.center.z - centre_z) < .1F) city = &town;
        for (const auto& a : town.assets) {
            const float x = a.position.x - centre_x, z = a.position.z - centre_z;
            if (std::abs(x) < .1F && std::abs(z) < .1F && a.model_path.ends_with("/courthouse_square_68.glb")) square = true;
            if (std::abs(x - 80) < .1F && std::abs(std::abs(z) - 80) < .1F && a.model_path.ends_with("/parking_lot_68.glb")) ++yards;
        }
    }
    if (!city || !square || yards != 2) return false;

    // All or nothing: a builder's own piece in the way leaves their city as they made it.
    const auto hits = [](const WorldAsset& a, bool tall_only) {
        const Box other = footprint(a.position.x - centre_x, a.position.z - centre_z, a.size, a.rotation_y);
        for (const auto& p : placed) {
            if (tall_only && ground_piece(p.model)) continue;
            if (overlap(footprint(p.x, p.z, p.size, p.yaw), other)) return true;
        }
        return false;
    };
    for (const auto& town : towns) {
        for (const auto& a : town.assets)
            if (nearby(a.position) && !clutter(a) && !surface(a) && a.vehicle.definition.empty() && hits(a, true)) return false;
        for (const auto& b : town.buildings)
            if (nearby(b.position)) {
                WorldAsset plot;
                plot.position = b.position; plot.size = b.size; plot.rotation_y = b.rotation_y;
                if (hits(plot, true)) return false;
            }
    }

    const float ground = pad();
    for (auto& town : towns) std::erase_if(town.assets, [&](const WorldAsset& a) { return nearby(a.position) && clutter(a) && hits(a, true); });
    int number = 0;
    for (const auto& p : placed) {
        WorldAsset a;
        a.id = "roka_works_" + std::string(p.model) + "_" + std::to_string(++number);
        a.type = AssetType::Wall;   // drawn as far as a building is
        a.model_path = "assets/roka/" + std::string(p.model) + ".glb";
        a.position = a.vehicle.home = {centre_x + p.x, ground + p.up, centre_z + p.z};
        a.rotation_y = a.vehicle.home_yaw = p.yaw;
        a.size = p.size;
        // The yard's slab shows 6 cm: a car drives over it (WorldCollision goes by the height).
        if (ground_piece(p.model)) a.size.y = .06F;
        city->assets.push_back(std::move(a));
    }
    for (const auto& w : works) {
        GameplayMarker m;
        m.id = std::string(w.id);
        m.type = GameplayMarkerType::BuildingPurpose;
        m.purpose = BuildingPurpose::Industrial;
        m.position = {centre_x + w.x, ground + w.up, centre_z + w.z};
        m.size = {1.2F, 2.2F, 1.2F};
        m.rotation_y = w.yaw;
        city->gameplay_markers.push_back(std::move(m));
    }
    number = 0;
    for (const auto& l : loot) {
        GameplayMarker m;
        m.id = std::string("loot_spawn_") + l.table + "_roka_works_" + std::to_string(++number);
        m.type = GameplayMarkerType::LootSpawn;
        m.position = {centre_x + l.x, ground + l.up, centre_z + l.z};
        city->gameplay_markers.push_back(std::move(m));
    }
    physics::WorldCollision::invalidate_index();
    return true;
}
}
