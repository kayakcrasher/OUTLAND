#include "outland/world/highlands/Highlands.hpp"
#include "outland/world/TreeKinds.hpp"
#include "outland/world/highlands/Tracks.hpp"
#ifdef OUTLAND_FORA_HAVENO
#include "outland/world/fora_haveno/Town.hpp"
#endif
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

namespace outland::world::highlands {
namespace {

const std::string country = "assets/verda/city/country/", seaside = "assets/verda/city/beach/", nature = "assets/verda/city/nature/",
                  camping = "assets/verda/survival/runtime/", trailers = "assets/verda/residential/trailers/";

std::uint32_t hash(std::uint32_t v) {
    v ^= v >> 16; v *= 0x7feb352d; v ^= v >> 15; v *= 0x846ca68b; return v ^ (v >> 16);
}
float unit(std::uint32_t r) { return static_cast<float>(r % 10000) / 10000.0F; }
float land(float x, float z) { return terrain::TerrainHeight::sample(x, z); }
float yaw_toward(Vector3 d) { return std::atan2(d.x, d.z) * RAD2DEG; }   // a model's +z along d

// The roads' samples thinned to pieces within `tolerance` of the curve.
std::vector<Vector3> thin(const std::vector<Vector3>& points, float tolerance, float longest) {
    std::vector<Vector3> out{points.front()};
    const std::function<void(std::size_t, std::size_t)> split = [&](std::size_t a, std::size_t b) {
        const Vector3 p = points[a], q = points[b];
        const float dx = q.x - p.x, dz = q.z - p.z, l = std::max(1e-4F, std::hypot(dx, dz));
        float worst = 0;
        std::size_t at = (a + b) / 2;
        for (std::size_t i = a + 1; i < b; ++i)
            if (const float d = std::abs((points[i].x - p.x) * dz - (points[i].z - p.z) * dx) / l; d > worst) {worst = d; if (d > tolerance) at = i;}
        if (b > a + 1 && (worst > tolerance || l > longest)) {split(a, at); split(at, b);}
        else out.push_back(q);
    };
    split(0, points.size() - 1);
    for (auto& p : out) p.y = 0;
    return out;
}

// What stands where, by cell, so that nothing is put in the road or in anything else.
class Taken {
public:
    void add(float x, float z, float reach) { cells_[key(x, z)].push_back({x, reach, z}); }
    [[nodiscard]] bool clear(float x, float z, float margin) const {
#ifdef OUTLAND_FORA_HAVENO
        if (fora_haveno::near(x, z, margin + 3)) return false;
#endif
        if (near(x, z, margin) || (x > -2000 && backroads::near(x, z, margin))) return false;
        for (const float ox : {-cell, 0.0F, cell}) for (const float oz : {-cell, 0.0F, cell})
            if (const auto found = cells_.find(key(x + ox, z + oz)); found != cells_.end())
                for (const auto& t : found->second) if (std::hypot(t.x - x, t.z - z) < t.y + margin) return false;
        return true;
    }
private:
    static constexpr float cell = 24;
    static std::uint64_t key(float x, float z) {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(static_cast<int>(std::floor(x / cell)))) << 32) |
               static_cast<std::uint32_t>(static_cast<int>(std::floor(z / cell)));
    }
    std::unordered_map<std::uint64_t, std::vector<Vector3>> cells_;
};

// Places copies of models the map already has, at the size it has them.
class Builder {
public:
    Builder(VerdaRegion& region, Settlement& town, Report& report) : town_(town), report_(report) {
        for (const auto& s : region.settlements()) for (const auto& a : s.assets) if (!a.model_path.empty()) models_.try_emplace(a.model_path, a);
        town_.assets.reserve(town_.assets.size() + 4000);
    }
    // At `at`, on the land there unless `level` is given; its design origin there, as the map's kit does it.
    bool put(const std::string& path, Vector3 at, float yaw, bool level = false) {
        const auto found = models_.find(path);
        if (found == models_.end()) return false;
        WorldAsset a = found->second;
        const float y = level ? at.y : land(at.x, at.z);
        a.id = "highlands_" + std::to_string(++number_);
        a.position = {at.x, y, at.z};
        if (path.find("/city/") != std::string::npos)
            if (const auto* mesh = physics::MeshCollisionLibrary::get(path)) {
                const float cx = (mesh->source_min.x + mesh->source_max.x) * .5F, cz = (mesh->source_min.z + mesh->source_max.z) * .5F, r = yaw * DEG2RAD;
                a.position.x += cx * std::cos(r) + cz * std::sin(r);
                a.position.z += -cx * std::sin(r) + cz * std::cos(r);
                a.position.y += mesh->source_min.y;
            }
        a.rotation_y = yaw;
        a.vehicle.home = a.position;
        a.vehicle.home_yaw = yaw;
        taken.add(at.x, at.z, std::max(a.size.x, a.size.z) * .5F);
        town_.assets.push_back(std::move(a));
        return true;
    }
    void prop(const std::string& path, Vector3 at, float yaw) { report_.props += put(path, at, yaw); }
    void tree(float x, float z, TreeKind kind, float height) {
        WorldAsset a;
        a.id = "highlands_" + std::to_string(++number_);
        a.type = AssetType::Tree;
        a.position = a.vehicle.home = {x, land(x, z), z};
        a.size = tree_size(kind, height);
        a.collision = true;
        taken.add(x, z, 1.5F);
        town_.assets.push_back(std::move(a));
        ++report_.trees;
    }
    void home(Vector3 inside, float yaw) {
        GameplayMarker m;
        m.id = "highlands_home_" + std::to_string(++report_.homes);
        m.type = GameplayMarkerType::BuildingPurpose;
        m.purpose = BuildingPurpose::Home;
        m.position = inside;
        m.size = {1.2F, 2.2F, 1.2F};
        m.rotation_y = yaw;
        town_.gameplay_markers.push_back(std::move(m));
        town_.survivors += 2;
    }
    void car(const char* kind, Vector3 at, float yaw) {
        GameplayMarker m;
        m.id = std::string("vehicle_spawn_") + kind + "_highlands_" + std::to_string(++report_.cars);
        m.type = GameplayMarkerType::VehicleSpawn;
        m.position = {at.x, land(at.x, at.z), at.z};
        m.size = {2, 1.6F, 4.4F};
        m.rotation_y = yaw;
        town_.gameplay_markers.push_back(std::move(m));
    }
    void loot(const char* table, Vector3 at) {
        GameplayMarker m;
        m.id = std::string("loot_spawn_") + table + "_highlands_" + std::to_string(++loot_);
        m.type = GameplayMarkerType::LootSpawn;
        m.position = {at.x, land(at.x, at.z) + .1F, at.z};
        town_.gameplay_markers.push_back(std::move(m));
    }
    Taken taken;
private:
    Settlement& town_;
    Report& report_;
    std::unordered_map<std::string, WorldAsset> models_;
    int number_{0}, loot_{0};
};

Vector3 inside(Vector3 at, float yaw, float x, float up, float z) {
    const float a = yaw * DEG2RAD;
    return {at.x + x * std::cos(a) + z * std::sin(a), at.y + up, at.z - x * std::sin(a) + z * std::cos(a)};
}

void settle(Builder& b) {
    int trailer = 0;
    for (const auto& site : sites()) {
        const auto at = [&](float right, float forward) { return site.at(right, forward); };
        const float yaw = yaw_toward(site.front);
        switch (site.kind) {
            case Place::Beach: {
                // Where the track runs out on the sand: a fire, a picnic table, a
                // tent up by the trees, two loungers at the water, and nobody else.
                b.prop(camping + "bonfire.glb", at(8, 9), 0);
                b.prop(seaside + "picnic_table.glb", at(-4, 5), yaw + 12);
                b.prop(camping + "Shelter_tent.glb", at(16, 1), yaw + 20);
                b.prop(seaside + "lounger_green.glb", at(20, 18), yaw - 4);
                b.prop(seaside + "lounger_blue.glb", at(22.4F, 18.4F), yaw + 5);
                b.prop(country + "woodpile.glb", at(-11, -1), yaw + 90);
                b.car("truck", at(-6, -5), yaw + 70);
                b.loot("medical", at(13, 6));
                break;
            }
            case Place::Camp:
                b.prop(camping + "Shelter_tent.glb", at(-7, -2), yaw + 15);
                b.prop(camping + "Shelter_tent.glb", at(6.5F, -3), yaw - 20);
                b.prop(camping + "bonfire.glb", at(0, 4), 0);
                b.prop(seaside + "picnic_table.glb", at(-5, 7), yaw + 80);
                b.prop(country + "woodpile.glb", at(9, 3), yaw + 90);
                b.prop(country + "outhouse.glb", at(11, -9), yaw + 180);
                b.car("truck", at(-11, -7), yaw + 30);
                b.loot("camp", at(-7, 3));
                b.loot("medical", at(7, 1));
                break;
            case Place::Lookout:
            case Place::Summit:
                for (const float r : {-3.5F, 3.5F}) b.prop(seaside + "coin_viewer.glb", at(r, site.flat - 2), yaw + 180);
                for (const float r : {-8.0F, 7.0F}) b.prop(seaside + "picnic_table.glb", at(r, 4), yaw);
                b.car("hatchback", at(site.kind == Place::Summit ? -8.0F : 8.0F, -5), yaw + 90);
                b.loot(site.kind == Place::Summit ? "weapons" : "general", at(2, 6));
                break;
            case Place::Cabin: {
                const float back = yaw + 180;   // (a house's front is its -z)
                const Vector3 centre = at(0, -2);
                if (b.put(country + "log_cabin_dark.glb", centre, back)) b.home(inside(centre, back, 0, .4F, -1.7F), back);
                b.car("truck", at(-7, 3), yaw + 180);
                b.prop(country + "woodpile.glb", at(6.4F, -3), yaw + 90);
                b.prop(country + "outhouse.glb", at(-6, -8), yaw);
                b.prop(country + "generator.glb", at(5.6F, -7), yaw);
                b.prop(country + "mailbox.glb", at(6, site.flat - 1), yaw + 180);
                b.prop(country + "deer_stand.glb", at(-20, -24), yaw + 30);
                b.loot("camp", at(6, 2));
                break;
            }
            case Place::Trailer: {
                // Its long side to the road; its door and porch, on its own -x side, to it too.
                const Vector3 centre = at(0, -2);
                const float along = yaw_toward({site.front.z, 0, -site.front.x});
                if (b.put(trailers + (trailer++ % 2 ? "trailer_04.glb" : "trailer_01.glb"), centre, along)) b.home(inside(centre, along, .25F, .85F, .56F), 90 + along);
                b.car(trailer % 2 ? "truck" : "hatchback", at(-7, 5), yaw + 95);
                b.prop(country + "woodpile.glb", at(6, -8), yaw + 90);
                b.prop(country + "outhouse.glb", at(-6, -9), yaw);
                b.prop(country + "mailbox.glb", at(6, site.flat - 1), yaw + 180);
                b.loot("general", at(7, 3));
                break;
            }
        }
    }
}

// Stands of trees with clearings between: a coarse field, by 90 m patch.
float stand(float x, float z) {
    const float fx = x / 90, fz = z / 90;
    const int ix = static_cast<int>(std::floor(fx)), iz = static_cast<int>(std::floor(fz));
    const float tx = fx - static_cast<float>(ix), tz = fz - static_cast<float>(iz);
    const auto corner = [&](int a, int c) { return unit(hash(static_cast<std::uint32_t>(a * 7919 + c * 104729 + 4242))); };
    const float top = corner(ix, iz) + (corner(ix + 1, iz) - corner(ix, iz)) * tx;
    return top + (corner(ix, iz + 1) + (corner(ix + 1, iz + 1) - corner(ix, iz + 1)) * tx - top) * tz;
}

// The wilds, as on Sovaĝa Monto: rock faces on the steepest slopes, boulders, then oaks low and
// pines high.
void plant(Builder& b, Report& report) {
    // The new land only (what the map planted stops at the old shore), and what its slope is.
    const auto ours = [](float x, float z) {
        const float bearing = bearing_of(x, z);
        return reach(bearing) > 0 && std::hypot(x, z) - layout::shore_radius(x, z) > -90;
    };
    const auto slope = [](float x, float z) {
        const float gx = (land(x + 3, z) - land(x - 3, z)) / 6, gz = (land(x, z + 3) - land(x, z - 3)) / 6;
        return Vector3{gx, std::hypot(gx, gz), gz};
    };
    // Cheap first: is there any land here at all?
    const auto dry = [&](float x, float z) { return ours(x, z) && raised(x, z, layout::sea_level - 8) > layout::sea_level + 1; };
    std::vector<Vector2> faces;
    for (float z = box_z0; z <= box_z1; z += 40) for (float x = box_x0; x <= box_x1; x += 40) {
        const auto r = hash(static_cast<std::uint32_t>(static_cast<int>(x) * 31 + static_cast<int>(z) * 977 + 61));
        const float px = x + (unit(r) - .5F) * 22, pz = z + (unit(r >> 8) - .5F) * 22;
        if (!dry(px, pz) || massif(px, pz) < 25) continue;
        const Vector3 g = slope(px, pz);
        if (g.y < .6F || !b.taken.clear(px, pz, 16)) continue;
        if (std::any_of(faces.begin(), faces.end(), [&](Vector2 q) { return std::hypot(q.x - px, q.y - pz) < 46; })) continue;
        const Vector3 down{-g.x / g.y, 0, -g.z / g.y};
        const int which = static_cast<int>(r % 3);
        const float width = which == 0 ? 16.0F : which == 1 ? 22.0F : 12.0F, depth = which == 0 ? 6.0F : which == 1 ? 7.0F : 5.0F;
        // Set down to the lowest land under it.
        float foot = land(px, pz);
        for (const float out : {-depth * .5F - 2, 0.0F, depth * .5F + 2}) for (const float side : {-.48F, 0.0F, .48F})
            foot = std::min(foot, land(px + down.x * out - down.z * width * side, pz + down.z * out + down.x * width * side));
        if (b.put(nature + (which == 0 ? "cliff_face_a.glb" : which == 1 ? "cliff_face_b.glb" : "cliff_ledge.glb"), {px, foot - 1.2F, pz}, yaw_toward(down) + 180, true)) {
            faces.push_back({px, pz});
            ++report.rocks;
        }
    }
    for (float z = box_z0; z <= box_z1; z += 30) for (float x = box_x0; x <= box_x1; x += 30) {
        const auto r = hash(static_cast<std::uint32_t>(static_cast<int>(x) * 191 + static_cast<int>(z) * 389 + 5));
        const float px = x + (unit(r >> 9) - .5F) * 24, pz = z + (unit(r >> 17) - .5F) * 24;
        // More of them along the rocky shore; none on the beach itself.
        const float in = inland(px, pz), off = std::hypot(px - beach.x, pz - beach.y);
        const bool shore = in > 0 && in < 45 && off > beach_half + 20;
        if (unit(r) > (shore ? .4F : .11F) || !dry(px, pz) || off < beach_half || slope(px, pz).y > .9F || !b.taken.clear(px, pz, 5)) continue;
        float low = land(px, pz);
        for (const float dx : {-2.0F, 2.0F}) for (const float dz : {-2.0F, 2.0F}) low = std::min(low, land(px + dx, pz + dz));
        report.rocks += b.put(nature + ((r & 64) ? "boulder_a.glb" : "boulder_b.glb"), {px, low - .2F, pz}, static_cast<float>(r % 360), true);
    }
    // The two ends of the beach.
    for (const float side : {-1.0F, 1.0F}) for (int i = 0; i < 4; ++i) {
        const float x = beach.x + side * (beach_half + 6 + static_cast<float>(i) * 5), z = beach.y - 26 + static_cast<float>(i) * 9;
        if (b.taken.clear(x, z, 3)) report.rocks += b.put(nature + (i % 2 ? "boulder_a.glb" : "boulder_b.glb"), {x, land(x, z) - .3F, z}, static_cast<float>(i) * 77 + side * 20, true);
    }
    for (float z = box_z0; z <= box_z1; z += 15) for (float x = box_x0; x <= box_x1; x += 15) {
        const auto r = hash(static_cast<std::uint32_t>(static_cast<int>(x) * 73 + static_cast<int>(z) * 1543 + 17));
        const float px = x + (unit(r) - .5F) * 12, pz = z + (unit(r >> 7) - .5F) * 12;
        if (!dry(px, pz)) continue;
        const float h = land(px, pz), steep = slope(px, pz).y, dense = stand(px, pz);
        if (h < layout::sea_level + 7 || steep > 1.4F) continue;
        float chance = dense > .55F ? .62F : dense > .35F ? .3F : .05F;
        if (h > 165) chance *= .4F;             // thinning toward the tops
        if (inland(px, pz) < 70) chance *= .5F;   // and in the wind off the sea
        if (steep > 1) chance *= .55F;
        if (unit(r >> 11) > chance || !b.taken.clear(px, pz, 3.5F)) continue;
        if (steep > 1 || unit(r >> 15) < std::clamp((h + 10) / 120, .25F, .95F)) b.tree(px, pz, TreeKind::Pine, 10 + 8 * unit(r >> 3));
        else {
            const float o = unit(r >> 5);
            const TreeKind kind = o < .45F ? TreeKind::Oak : o < .75F ? TreeKind::SpreadingOak : TreeKind::TallOak;
            b.tree(px, pz, kind, (kind == TreeKind::TallOak ? 11.0F : kind == TreeKind::SpreadingOak ? 7.5F : 9.0F) + 2.5F * unit(r >> 9));
        }
    }
}

} // namespace

Report install(VerdaRegion& region) {
    Report report;
    if (!terrain::TerrainHeight::coastal_layout()) return report;
    auto& towns = region.runtime_settlements();
    const auto town = std::find_if(towns.begin(), towns.end(), [](const Settlement& s) { return s.id == "ferarbaro_sovagejo"; });
    if (town == towns.end()) return report;
    for (const auto& s : towns) if (std::any_of(s.assets.begin(), s.assets.end(), [](const WorldAsset& a) { return a.id.starts_with("highlands_"); })) return report;
    // The map's own trees along the old shore: back on the land where it rose, and out of the roads.
    for (auto& s : towns) {
        std::erase_if(s.assets, [](const WorldAsset& a) { return a.type == AssetType::Tree && a.model_path.empty() && near(a.position.x, a.position.z, 1.5F); });
        for (auto& a : s.assets) {
            if (a.type != AssetType::Tree || !a.model_path.empty() || !in_box(a.position.x, a.position.z)) continue;
            const float out = std::hypot(a.position.x, a.position.z) - layout::shore_radius(a.position.x, a.position.z);
            if (out < -185 && !near(a.position.x, a.position.z, Plan::widest)) continue;
            const float y = land(a.position.x, a.position.z);
            if (std::abs(y - a.position.y) < .05F) continue;
            a.position.y = a.vehicle.home.y = y;
            ++report.reseated;
        }
    }
    for (const auto& track : tracks()) {
        const auto line = thin(track.points, .15F, 20);
        for (std::size_t i = 0; i + 1 < line.size(); ++i) town->roads.push_back({line[i], line[i + 1], track_width, RoadType::Dirt});
        report.roads += static_cast<int>(line.size()) - 1;
    }
    Builder b(region, *town, report);
    for (const auto& s : towns) for (const auto& a : s.assets)
        if (in_box(a.position.x, a.position.z)) b.taken.add(a.position.x, a.position.z, std::max(a.size.x, a.size.z) * .5F);
    settle(b);
    plant(b, report);
    physics::WorldCollision::invalidate_index();
    return report;
}

} // namespace outland::world::highlands
