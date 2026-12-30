#include "outland/game/airtime/Flight.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/VerdaLayout.hpp"
#ifdef OUTLAND_COAST
#include "outland/world/insulo/Insulo.hpp"
#endif
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <raymath.h>
#include <set>
#include <unordered_map>
namespace outland::game::vehicles {
namespace {
float distance(Vector3 a, Vector3 b) { return Vector3DistanceSqr(a, b); }
float scale_of(const world::WorldAsset &a, const VehicleDefinition &d) {
    return a.size.x / d.width;
}
bool finite(Vector3 p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); }
Vector3 local_point(Vector3 point, Vector3 origin, float yaw, float scale) {
    return Vector3Scale(
        Vector3RotateByAxisAngle(Vector3Subtract(point, origin), {0, 1, 0}, -yaw * DEG2RAD),
        1 / scale);
}
bool box(Vector3 a, Vector3 b, Vector3 lo, Vector3 hi, float &result) {
    float near = 0, far = 1;
    const auto delta = Vector3Subtract(b, a);
    const float start[]{a.x, a.y, a.z}, dir[]{delta.x, delta.y, delta.z}, min[]{lo.x, lo.y, lo.z},
        max[]{hi.x, hi.y, hi.z};
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(dir[axis]) < .00001F) {
            if (start[axis] < min[axis] || start[axis] > max[axis])
                return false;
        } else {
            float x = (min[axis] - start[axis]) / dir[axis],
                  y = (max[axis] - start[axis]) / dir[axis];
            if (x > y)
                std::swap(x, y);
            near = std::max(near, x);
            far = std::min(far, y);
            if (near > far)
                return false;
        }
    }
    result = near;
    return true;
}
} // namespace
Vector3 VehicleSystem::world_point(Vector3 local, Vector3 origin, float yaw, float scale) {
    return Vector3Add(
        origin, Vector3RotateByAxisAngle(Vector3Scale(local, scale), {0, 1, 0}, yaw * DEG2RAD));
}
boats::Hull VehicleSystem::hull_of(const VehicleDefinition &d, float scale) {
    boats::Hull h;
    h.length = d.length * scale;
    h.beam = d.width * scale;
    h.draft = d.draft() * scale;
    h.thrust = d.acceleration;
    h.reverse = d.reverse;
    h.top_speed = d.top_speed;
    h.turn = d.steer;
    // A small boat swings round standing still (oars, an outboard's thrust); a trawler hardly.
    h.steerage = std::clamp(2.0F / std::max(1.0F, h.length), .08F, .5F);
    h.squat = d.top_speed > 7 ? 4.0F : 1.0F;   // a fast one lifts her bow
    return h;
}
float VehicleSystem::rest_height(const VehicleDefinition &d, Vector3 p, float from) const {
    return d.boat() ? world::layout::sea_level : ground(p, from);
}
boats::Water VehicleSystem::water_at(const world::VerdaRegion &r, float x, float z, std::string_view self) const {
    boats::Water w;
    const float sea = world::layout::sea_level;
    w.depth = sea - world::terrain::TerrainHeight::sample(x, z);
    // (A quay, the breakwater, a jetty's piles, a moored trawler - at the waterline.)
    w.solid = world::physics::WorldCollision::boat_blocked({x, sea - .3F, z}, r, .25F, self);
    if (!w.solid)
        for (const auto &o : vehicles_) {
            if (o.id == self) continue;
            const auto *oa = asset(r, o.id);
            const auto *od = oa ? definition(*oa) : nullptr;
            if (!oa || !od || !oa->vehicle.enabled || std::abs(oa->position.x - x) > 16 || std::abs(oa->position.z - z) > 16) continue;
            const float os = scale_of(*oa, *od);
            const auto q = Vector3RotateByAxisAngle({x - oa->position.x, 0, z - oa->position.z}, {0, 1, 0}, -oa->rotation_y * DEG2RAD);
            if (std::abs(q.x) < od->width * os * .5F && std::abs(q.z) < od->length * os * .5F && std::abs(oa->position.y - sea) < 3) {
                w.solid = true;
                break;
            }
        }
    return w;
}
bool VehicleSystem::afloat(const world::VerdaRegion &r, Vector3 p, float yaw, const VehicleDefinition &d, float scale,
                           std::string_view ignore) const {
    const float draft = d.draft() * scale;
    for (const float x : {-d.width * .5F, 0.0F, d.width * .5F})
        for (const float z : {-d.length * .5F, 0.0F, d.length * .5F}) {
            const auto q = world_point({x, 0, z}, p, yaw, scale);
            const auto w = water_at(r, q.x, q.z, ignore);
            if (w.solid || w.depth < draft) return false;
        }
    return true;
}
bool VehicleSystem::update_boat(VehicleRuntime &v, world::WorldAsset &a, const VehicleDefinition &d, float scale,
                                const VehicleInput &controls, bool driving, float dt, const world::VerdaRegion &r) {
    auto &b = boats_[v.id];
    if (b.position.x != a.position.x || b.position.z != a.position.z || b.yaw != a.rotation_y) {
        // (Placed, or first seen: take up her pose.)
        if (std::hypot(b.position.x - a.position.x, b.position.z - a.position.z) > .5F || std::abs(std::remainder(b.yaw - a.rotation_y, 360.0F)) > 1)
            b = boats::Boat{};
        b.position = a.position;
        b.yaw = a.rotation_y;
    }
    b.speed = v.speed;
    float throttle = std::clamp(controls.throttle, -1.0F, 1.0F);
    if (!std::isfinite(throttle)) throttle = 0;
    if (!d.rowed() && a.vehicle.fuel <= 0) throttle = 0;
    if (a.vehicle.destroyed) throttle = 0;
    const float steer = std::isfinite(controls.steer) ? std::clamp(controls.steer, -1.0F, 1.0F) : 0.0F;
    const auto hull = hull_of(d, scale);
    const auto step = boats::step(b, hull, throttle * std::clamp(a.vehicle.engine / 100, .3F, 1.0F) * a.vehicle.power, steer, dt,
                                  world::layout::sea_level, sea_time_, [&](float x, float z) { return water_at(r, x, z, v.id); }, controls.brake);
    if (step.hit != boats::Hit::None) {
        events_.collision = true;
        if (driving) {
            events_.crash = std::max(events_.crash, step.impact);
            if (step.hit == boats::Hit::Struck)
                a.vehicle.health = std::max(0.0F, a.vehicle.health - std::min(25.0F, std::max(0.0F, step.impact - 3) * 3) * a.vehicle.armour);
        }
    }
    a.position = b.position;
    a.rotation_y = b.yaw;
    v.position = a.position;
    v.yaw = a.rotation_y;
    v.speed = b.speed;
    v.slip = b.slip;
    v.steering = steer * d.steer;
    v.pitch = b.pitch;
    v.roll = b.roll;
    v.climb = 0;
    v.airborne = false;
    v.rough = 0;
    v.boosting = false;
    if (fuel_hook_ && driving && !d.rowed()) {
        const float used = fuel_hook_(a.id, std::abs(v.speed) * dt * 2.5F);   // (thirstier than a car per metre)
        if (std::isfinite(used) && used > 0) a.vehicle.fuel = std::max(0.0F, a.vehicle.fuel - used);
    }
    if (a.vehicle.health <= 0) {
        a.vehicle.destroyed = true;
        a.vehicle.engine = 0;
    }
    return true;
}
void VehicleSystem::index_assets(world::VerdaRegion &region) const {
    assets_.clear();
    asset_layout_.clear();
    for (auto &s : region.runtime_settlements()) {
        asset_layout_.emplace_back(static_cast<const void *>(s.assets.data()), s.assets.size());
        for (auto &a : s.assets)
            if (!a.vehicle.definition.empty())
                assets_.emplace(a.id, &a);
    }
}
bool VehicleSystem::index_current(const world::VerdaRegion &region) const {
    const auto &sites = region.settlements();
    if (sites.size() != asset_layout_.size()) return false;
    for (std::size_t k = 0; k < sites.size(); ++k)
        if (sites[k].assets.data() != asset_layout_[k].first || sites[k].assets.size() != asset_layout_[k].second) return false;
    return true;
}
// A cached asset still where the index found it: inside one of the lists as they are now, and
// still the one asked for (an erase and an add can leave a list the same size, its entries moved).
static bool still_there(const world::VerdaRegion &region, const world::WorldAsset *a, std::string_view id) {
    for (const auto &s : region.settlements())
        if (!s.assets.empty() && a >= s.assets.data() && a < s.assets.data() + s.assets.size()) return a->id == id;
    return false;
}
world::WorldAsset *VehicleSystem::asset(world::VerdaRegion &r, std::string_view id) const {
    if (owner_ == &r && !index_current(r)) index_assets(r);
    if (owner_ == &r) {
        auto found = assets_.find(std::string(id));
        if (found != assets_.end() && !still_there(r, found->second, id)) {
            index_assets(r);
            found = assets_.find(std::string(id));
        }
        return found == assets_.end() ? nullptr : found->second;
    }
    for (auto &s : r.runtime_settlements())
        for (auto &a : s.assets)
            if (a.id == id)
                return &a;
    return nullptr;
}
const world::WorldAsset *VehicleSystem::asset(const world::VerdaRegion &r,
                                              std::string_view id) const {
    if (owner_ == &r && !index_current(r)) index_assets(*owner_);
    if (owner_ == &r) {
        auto found = assets_.find(std::string(id));
        if (found != assets_.end() && !still_there(r, found->second, id)) {
            index_assets(*owner_);
            found = assets_.find(std::string(id));
        }
        return found == assets_.end() ? nullptr : found->second;
    }
    for (const auto &s : r.settlements())
        for (const auto &a : s.assets)
            if (a.id == id)
                return &a;
    return nullptr;
}
const VehicleRuntime *VehicleSystem::driver() const {
    for (const auto &v : vehicles_)
        if (v.id == driver_id_)
            return &v;
    return nullptr;
}
bool VehicleSystem::spawn(world::VerdaRegion &region, Vector3 near, float yaw,
                          std::string_view id) {
    const auto *d = registry_.find(id);
    if (!d || !finite(near) || !std::isfinite(yaw) || region.settlements().empty() ||
        vehicles_.size() >= max_vehicles)
        return false;
    for (float offset : {4.0F, 6.0F, 8.0F})
        for (float side : {1.0F, -1.0F}) {
            Vector3 p = world_point({side * offset, 0, 2}, near, yaw);
            p.y = rest_height(*d, p, near.y);
            if (d->boat() ? !afloat(region, p, yaw, *d, d->world_scale()) : blocked(region, p, yaw, *d, d->world_scale()))
                continue;
            world::WorldAsset a;
            do {
                a.id = "creator_vehicle_" + std::to_string(++spawn_counter_);
            } while (asset(region, a.id));
            a.model_path = d->body;
            a.position = p;
            a.rotation_y = yaw;
            a.size = Vector3Scale({d->width, d->height, d->length}, d->world_scale());
            a.vehicle.definition = d->id;
            a.vehicle.home = p;
            a.vehicle.home_yaw = yaw;
            a.vehicle.fuel = d->fuel;
            auto &sites = region.runtime_settlements();
            auto closest =
                std::min_element(sites.begin(), sites.end(), [&](const auto &x, const auto &y) {
                    return distance(x.center, p) < distance(y.center, p);
                });
            last_spawned_ = a.id;
            closest->assets.push_back(a);
            reconcile(region);
            return true;
        }
    return false;
}
bool VehicleSystem::remove(world::VerdaRegion &region, std::string_view id) {
    if (!id.starts_with("creator_vehicle_") || (driver() && driver()->id == id)) return false;
    bool gone = false;
    for (auto &s : region.runtime_settlements()) {
        const auto before = s.assets.size();
        std::erase_if(s.assets, [&](const auto &a) { return a.id == id; });
        gone |= s.assets.size() != before;
    }
    autopilot_.erase(std::string(id));
    kinematic_.erase(std::string(id));
    if (gone) reconcile(region);
    return gone;
}
int VehicleSystem::find(std::string_view id) const {
    for (std::size_t i = 0; i < vehicles_.size(); ++i)
        if (vehicles_[i].id == id)
            return static_cast<int>(i);
    return -1;
}
bool VehicleSystem::place(world::VerdaRegion &region, std::string_view id, Vector3 position,
                          float yaw) {
    if (id == driver_id_ || !finite(position) || !std::isfinite(yaw))
        return false;
    auto *a = asset(region, id);
    const int index = find(id);
    if (!a || index < 0)
        return false;
    // (Placed on a ring bridge heading along the ring: on its deck, not the roundabout beneath.)
    const Vector3 heading{std::sin(yaw * DEG2RAD), 0, std::cos(yaw * DEG2RAD)};
    float deck = 0;
    const auto *placed = definition(*a);
    position.y = placed && placed->boat() ? world::layout::sea_level
               : world::highways::deck(position.x, position.z, deck, &heading) ? deck : ground(position, position.y);
    boats_.erase(std::string(id));
    a->position = position;
    a->rotation_y = std::remainder(yaw, 360.0F);
    auto &v = vehicles_[static_cast<std::size_t>(index)];
    v.position = a->position;
    v.yaw = a->rotation_y;
    v.speed = v.steering = v.slip = 0;
    v.escape = 0;
    return true;
}
bool VehicleSystem::glide(world::VerdaRegion &region, std::string_view id, Vector3 position, float yaw,
                          float speed, float steering, float dt) {
    if (id == driver_id_ || !finite(position) || !std::isfinite(yaw) || !std::isfinite(speed))
        return false;
    auto *a = asset(region, id);
    const int index = find(id);
    if (!a || index < 0 || a->vehicle.destroyed)
        return false;
    const auto *d = definition(*a);
    if (!d)
        return false;
    kinematic_.insert(std::string(id));
    const float scale = scale_of(*a, *d);
    const Vector3 heading{std::sin(yaw * DEG2RAD), 0, std::cos(yaw * DEG2RAD)};
    float deck = 0;
#ifdef OUTLAND_COAST
    const bool bridge = world::insulo::on_bridge(position.x, position.y, position.z);   // (Marŝtono's: not down on the seabed)
#else
    constexpr bool bridge = false;
#endif
    position.y = bridge ? position.y
               : world::highways::deck(position.x, position.z, deck, &heading) ? deck : world::terrain::TerrainHeight::sample(position.x, position.z);
    a->position = position;
    a->rotation_y = std::remainder(yaw, 360.0F);
    auto &v = vehicles_[static_cast<std::size_t>(index)];
    v.position = a->position;
    v.yaw = a->rotation_y;
    v.speed = speed;
    v.steering = std::clamp(steering, -d->steer, d->steer);
    v.slip = 0;
    v.sleeping = false;
    if (std::isfinite(dt) && dt > 0 && d->wheel_radius > 0)
        v.wheel_angle = std::fmod(v.wheel_angle + speed * dt / (d->wheel_radius * scale) * RAD2DEG, 360.0F);
    const auto height = [&](Vector3 p) { return ground(p, a->position.y); };
    const auto front = world_point({0, 0, d->front_z}, a->position, v.yaw, scale),
               rear = world_point({0, 0, d->rear_z}, a->position, v.yaw, scale),
               left = world_point({-d->track * .5F, 0, 0}, a->position, v.yaw, scale),
               right = world_point({d->track * .5F, 0, 0}, a->position, v.yaw, scale);
    v.pitch = std::atan2(height(front) - height(rear), (d->front_z - d->rear_z) * scale) * RAD2DEG;
    // (A two-wheeler stands upright: its lean is the rider's, drawn from its steering.)
    v.roll = d->two_wheeled() ? 0.0F : std::atan2(height(right) - height(left), d->track * scale) * RAD2DEG;
    return true;
}
bool VehicleSystem::carry(world::VerdaRegion &region, std::string_view id, Vector3 position, float yaw, float pitch) {
    if (id == driver_id_ || !finite(position) || !std::isfinite(yaw) || !std::isfinite(pitch))
        return false;
    auto *a = asset(region, id);
    const int index = find(id);
    if (!a || index < 0)
        return false;
    kinematic_.insert(std::string(id));
    boats_.erase(std::string(id));
    a->collision = false;
    a->position = position;
    a->rotation_y = std::remainder(yaw, 360.0F);
    auto &v = vehicles_[static_cast<std::size_t>(index)];
    v.position = a->position;
    v.yaw = a->rotation_y;
    v.speed = v.steering = v.slip = 0;
    v.pitch = pitch;
    v.roll = 0;
    v.sleeping = false;
    return true;
}
bool VehicleSystem::spawn_carried(world::VerdaRegion &region, Vector3 at, float yaw, std::string_view id) {
    const auto *d = registry_.find(id);
    if (!d || !finite(at) || !std::isfinite(yaw) || region.settlements().empty() || vehicles_.size() >= max_vehicles)
        return false;
    world::WorldAsset a;
    do {
        a.id = "creator_vehicle_" + std::to_string(++spawn_counter_);
    } while (asset(region, a.id));
    a.model_path = d->body;
    a.position = at;
    a.rotation_y = yaw;
    a.size = Vector3Scale({d->width, d->height, d->length}, d->world_scale());
    a.collision = false;
    a.vehicle.definition = d->id;
    a.vehicle.home = at;
    a.vehicle.home_yaw = yaw;
    a.vehicle.fuel = d->fuel;
    auto &sites = region.runtime_settlements();
    auto closest = std::min_element(sites.begin(), sites.end(), [&](const auto &x, const auto &y) {
        return distance(x.center, at) < distance(y.center, at);
    });
    last_spawned_ = a.id;
    closest->assets.push_back(a);
    reconcile(region);
    return true;
}
std::vector<world::WorldAsset> VehicleSystem::checkpoint(const world::VerdaRegion& region) const {
    std::vector<world::WorldAsset> saved;
    for(const auto& town:region.settlements()) for(const auto& a:town.assets)
        if(!a.vehicle.definition.empty()) saved.push_back(a);
    return saved;
}
void VehicleSystem::restore_checkpoint(world::VerdaRegion& region,const std::vector<world::WorldAsset>& saved) {
    leave_session();
    for(auto& town:region.runtime_settlements()) for(auto& a:town.assets) if(!a.vehicle.definition.empty()) {
        const auto at=std::find_if(saved.begin(),saved.end(),[&](const auto& original){return original.id==a.id;});
        if(at!=saved.end()) a=*at;
    }
    vehicles_.clear();reconcile(region);
}
void VehicleSystem::restore_fleet(world::VerdaRegion& region,const std::vector<world::WorldAsset>& original) {
    std::set<std::string> known;
    for(const auto& a:original) known.insert(a.id);
    for(auto& town:region.runtime_settlements())
        std::erase_if(town.assets,[&](const world::WorldAsset& a) {
            if(a.vehicle.definition.empty() || !a.id.starts_with("creator_vehicle_") || known.contains(a.id)) return false;
            autopilot_.erase(a.id);kinematic_.erase(a.id);boats_.erase(a.id);
            return true;
        });
    restore_checkpoint(region,original);
}
void VehicleSystem::reset_match_fleet(world::VerdaRegion& region) {
    leave_session();
    for(auto& town:region.runtime_settlements()) for(auto& a:town.assets) if(!a.vehicle.definition.empty() && !parts_donor(a.vehicle.marker)) {
        a.position=a.vehicle.home;a.position.y=ground(a.position,a.vehicle.home.y);
        a.rotation_y=a.vehicle.home_yaw;a.vehicle.health=a.vehicle.engine=100;a.vehicle.fuel=1;
        a.vehicle.tires.fill(100);a.vehicle.destroyed=false;
    }
    vehicles_.clear();reconcile(region);
}

bool VehicleSystem::reconcile(world::VerdaRegion &region) {
    bool changed = false;
    std::size_t placed_count = 0;
    for (const auto &s : region.settlements())
        for (const auto &a : s.assets)
            if (!a.vehicle.definition.empty())
                ++placed_count;
    for (auto &s : region.runtime_settlements()) {
        std::set<std::string> markers;
        for (const auto &m : s.gameplay_markers)
            if (m.type == world::GameplayMarkerType::VehicleSpawn) {
                markers.insert(m.id);
                const std::string id = "vehicle_marker_" + s.id + "_" + m.id;
                auto found = std::find_if(s.assets.begin(), s.assets.end(),
                                          [&](const auto &a) { return a.id == id; });
                if (found == s.assets.end() && m.enabled && placed_count < max_vehicles) {
                    const VehicleDefinition *d = registry_.find("hatchback");
                    for (const auto &definition : registry_.definitions())
                        if (m.id.find("vehicle_spawn_" + definition.id + "_") != std::string::npos)
                            d = &definition;
                    // Variety: about two in five of the island's everyday hatchbacks are the
                    // Sedano, the family saloon (fixed by the marker, so a car stays what it is).
                    if (d && d->id == "hatchback") {
                        std::uint64_t h = 1469598103934665603ULL;
                        for (const char c : m.id) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
                        h ^= h >> 29;
                        if (h % 5 < 2)
                            if (const auto *sedan = registry_.find("sedan")) d = sedan;
                    }
                    if (!d)
                        continue;
                    world::WorldAsset a;
                    a.id = id;
                    a.model_path = d->body;
                    a.position = m.position;
                    a.position.y = rest_height(*d, m.position, m.position.y);
                    a.rotation_y = m.rotation_y;
                    // Vehicles spawn at their real size (the manifest's metres). Marker sizes are
                    // only a parking footprint hint: most are 2 m wide, which used to shrink every
                    // parked car to two-thirds scale - toy cars next to full-size people.
                    const float scale = d->world_scale();
                    a.size = {d->width * scale, d->height * scale, d->length * scale};
                    a.vehicle.definition = d->id;
                    a.vehicle.marker = m.id;
                    a.vehicle.home = m.position;
                    a.vehicle.home_yaw = m.rotation_y;
                    if (parts_donor(m.id)) {
                        // A parts donor: no engine, no fuel, wheels taken for the car that runs.
                        a.vehicle.engine = 0; a.vehicle.fuel = 0; a.vehicle.health = 55;
                        const auto h = std::hash<std::string>{}(m.id);
                        for (std::size_t i = 0; i < a.vehicle.tires.size(); ++i) a.vehicle.tires[i] = (h >> i) % 3 == 0 ? 100 : 0;
                        a.vehicle.tires[h % 4] = 0;
                    }
                    s.assets.push_back(a);
                    ++placed_count;
                    changed = true;
                } else if (found != s.assets.end()) {
                    if (distance(found->vehicle.home, m.position) > .001F ||
                        found->vehicle.home_yaw != m.rotation_y) {
                        found->position = m.position;
                        found->position.y = ground(m.position, m.position.y);
                        found->rotation_y = m.rotation_y;
                        found->vehicle.home = m.position;
                        found->vehicle.home_yaw = m.rotation_y;
                        changed = true;
                    }
                    if (found->vehicle.enabled != m.enabled) {
                        found->vehicle.enabled = m.enabled;
                        changed = true;
                    }
                }
            }
        const auto before = s.assets.size();
        // (Only cars a map marker put there go with their marker. A car spawned at runtime also
        // carries a marker - "owned_..." for one the player bought, "getaway_..." / "routine_..." /
        // "street_..." for a scene's - which names no map marker and must not take it away.)
        std::erase_if(s.assets, [&](const auto &a) {
            return a.id.starts_with("vehicle_marker_") && !a.vehicle.marker.empty() &&
                   !markers.contains(a.vehicle.marker);
        });
        changed |= before != s.assets.size();
    }
    std::unordered_map<std::string, VehicleRuntime> previous;
    for (const auto &v : vehicles_)
        previous.emplace(v.id, v);
    owner_ = &region;
    index_assets(region);
    vehicles_.clear();
    for (const auto &s : region.settlements())
        for (const auto &a : s.assets)
            if (!a.vehicle.definition.empty() && registry_.find(a.vehicle.definition) &&
                vehicles_.size() < max_vehicles) {
                auto it = previous.find(a.id);
                VehicleRuntime v = it == previous.end() ? VehicleRuntime{} : it->second;
                v.id = a.id;
                if (distance(v.position, a.position) > .001F || v.yaw != a.rotation_y) {
                    v.speed = 0;
                    v.slip = 0;
                    v.position = a.position;
                    v.yaw = a.rotation_y;
                }
                vehicles_.push_back(v);
            }
    if (!driver_id_.empty() && !driver()) {
        driver_id_.clear();
        events_.stopped = true;
    }
    return changed;
}
int VehicleSystem::nearest(const world::VerdaRegion &r, Vector3 p, float radius) const {
    int result = -1;
    float best = radius * radius;
    for (std::size_t i = 0; i < vehicles_.size(); ++i) {
        const auto *a = asset(r, vehicles_[i].id);
        if (!a || !a->vehicle.enabled || a->vehicle.destroyed || parts_donor(a->vehicle.marker) || (for_sale(a->vehicle.marker) && !showroom_open_) ||
            (kinematic_.contains(vehicles_[i].id) && !boardable_.contains(vehicles_[i].id)))
            continue;
        // (Not a car on another level of a parking garage, above or below: within reach of its doors.)
        // (A boat lies under the quay's edge: stepped down into from up to a ladder's height.)
        if (const auto *t = definition(*a); t && t->boat() ? (p.y - a->position.y > 4.5F || a->position.y - p.y > 2.2F)
                                                           : std::abs(p.y - a->position.y) > 2.2F) continue;
        // Distance to the car body: standing at a door or bumper counts, not only near its centre.
        float d = distance(p, a->position);
        if (const auto *def = definition(*a)) {
            const float scale = scale_of(*a, *def);
            const auto local = Vector3RotateByAxisAngle(Vector3Subtract(p, a->position), {0, 1, 0}, -a->rotation_y * DEG2RAD);
            const float dx = std::max(0.0F, std::abs(local.x) - def->width * scale * .5F),
                        dz = std::max(0.0F, std::abs(local.z) - def->length * scale * .5F);
            d = dx * dx + dz * dz;
        }
        // (A boat is reached from the quay's edge, over the gap to her side.)
        if (const auto *t = definition(*a); t && t->boat()) d = std::max(0.0F, std::sqrt(d) - 1.6F), d *= d;
        if (d < best) {
            best = d;
            result = static_cast<int>(i);
        }
    }
    return result;
}
bool VehicleSystem::enter(world::VerdaRegion &r, int index, Vector3 p) {
    if (driver() || index < 0 || static_cast<std::size_t>(index) >= vehicles_.size())
        return false;
    auto *a = asset(r, vehicles_[index].id);
    const auto *boarded = a ? definition(*a) : nullptr;
    // (A trawler is boarded anywhere along her side: her middle can be well off.)
    const float reach = boarded && boarded->boat() ? boarded->length * .5F * scale_of(*a, *boarded) + 4.5F : 7.0F;
    if (!a || !a->vehicle.enabled || a->vehicle.destroyed || a->vehicle.engine <= 0 ||
        distance(p, a->position) > reach * reach) // nearest() already measures to the body
        return false;
    // Test the approach against the same world collision used by pedestrians, up to the body:
    // whatever is under the car itself does not stand between the player and the door. (The
    // walker's test - real shapes over step height - not the flat footprint test: a parking lot's
    // 68 m pad is a footprint too, and from it a rig parked there could never be reached.)
    const auto *def = definition(*a);
    const float half_w = def ? def->width * scale_of(*a, *def) * .5F : 0,
                half_l = def ? def->length * scale_of(*a, *def) * .5F : 0;
    for (int step = 1; step < 8; ++step) {
        auto point = Vector3Lerp(p, a->position, step / 8.0F);
        const auto local = Vector3RotateByAxisAngle(Vector3Subtract(point, a->position), {0, 1, 0}, -a->rotation_y * DEG2RAD);
        if (std::abs(local.x) < half_w && std::abs(local.z) < half_l)
            break;
        if (world::physics::WorldCollision::body_blocked(point, p.y, r, .15F, a->id))
            return false;
    }
    driver_id_ = a->id;
    events_.started = events_.door = true;
    return true;
}
Vector3 VehicleSystem::seat(const world::VerdaRegion &r) const {
    const auto *v = driver();
    if (!v)
        return {};
    const auto *a = asset(r, v->id);
    const auto *d = a ? definition(*a) : nullptr;
    return d ? world_point(d->seat, a->position, a->rotation_y, scale_of(*a, *d)) : v->position;
}
bool VehicleSystem::landing(const world::VerdaRegion &r, Vector3 &out) const {
    // A quay, a jetty, the breakwater or a beach within a stride of the driven boat's side (or her
    // bow or stern) and no higher than a ladder's climb.
    const auto *v = driver();
    const auto *a = v ? asset(r, v->id) : nullptr;
    const auto *d = a ? definition(*a) : nullptr;
    if (!d || !d->boat()) return false;
    const float scale = scale_of(*a, *d), sea = world::layout::sea_level;
    const float hw = d->width * .5F, hl = d->length * .5F;
    std::vector<Vector3> spots;
    for (const float out : {.6F, 1.2F, 1.9F, 2.6F, 3.3F}) {
        for (const float along : {0.0F, -.3F, .3F, -.6F, .6F})
            for (const float side : {1.0F, -1.0F}) spots.push_back({side * (hw + out / scale), 0, along * hl});
        spots.push_back({0, 0, hl + out / scale});
        spots.push_back({0, 0, -hl - out / scale});
    }
    for (const auto &local : spots) {
        auto p = world_point(local, a->position, a->rotation_y, scale);
        const float top = a->position.y + 4.8F;
        const float floor = world::physics::WorldCollision::ground_height({p.x, top, p.z}, top, r, .5F);
        if (!std::isfinite(floor) || floor < sea + .2F || floor - a->position.y > 4.8F) continue;
        p.y = floor;
        if (world::physics::WorldCollision::body_blocked(p, p.y, r, .45F)) continue;
        out = p;
        return true;
    }
    return false;
}
bool VehicleSystem::exit(world::VerdaRegion &r, Vector3 &destination, bool forced) {
    const auto *v = driver();
    if (!v)
        return false;
    const auto *a = asset(r, v->id);
    const auto *d = a ? definition(*a) : nullptr;
    if (!a || !d)
        return false;
    if (!forced && std::abs(v->speed) > 1.5F)
        return false;
    if (d->boat()) {
        // Ashore if she lies alongside something (landing); else over the side into the sea (the
        // player swims).
        const float scale = scale_of(*a, *d), sea = world::layout::sea_level;
        const float hw = d->width * .5F;
        if (Vector3 p{}; landing(r, p)) {
            destination = p;
            driver_id_.clear();
            vehicles_[static_cast<std::size_t>(find(v->id))].speed = 0;
            events_.stopped = events_.door = true;
            return true;
        }
        // Over the side.
        auto p = world_point({hw + .9F / scale, 0, 0}, a->position, a->rotation_y, scale);
        p.y = std::max(world::terrain::TerrainHeight::sample(p.x, p.z), sea - swim_depth);
        destination = p;
        driver_id_.clear();
        events_.stopped = events_.door = true;
        return true;
    }
    if (!beside(r, *a, *d, destination)) return false;
    for (auto &runtime : vehicles_)
        if (runtime.id == driver_id_)
            runtime.speed = 0;
    driver_id_.clear();
    events_.stopped = events_.door = true;
    return true;
}
// Somewhere to stand by its doors, or behind it.
bool VehicleSystem::beside(const world::VerdaRegion &r, const world::WorldAsset &a, const VehicleDefinition &d, Vector3 &spot) const {
    for (float radius : {1.0F, 1.5F, 2.0F})
        for (Vector3 local :
             {d.exit, {-d.exit.x, 0, d.exit.z}, {0, 0, -d.length * .5F - 1.2F}}) {
            auto p = world_point(Vector3Scale(local, radius), a.position, a.rotation_y, scale_of(a, d));
            p.y = ground(p, a.position.y);
            // (Height-aware: getting out on a parking deck isn't blocked by the deck above.)
            if (world::physics::WorldCollision::body_blocked(p, p.y, r, .45F))
                continue;
            spot = p;
            return true;
        }
    return false;
}
bool VehicleSystem::step_clear(world::VerdaRegion &r, Vector3 &feet) const {
    for (const auto &v : vehicles_) {
        const auto *a = asset(r, v.id);
        const auto *d = a ? definition(*a) : nullptr;
        if (!d || d->boat() || std::abs(feet.y - a->position.y) > 3) continue;
        const float scale = scale_of(*a, *d);
        const auto local = Vector3RotateByAxisAngle(Vector3Subtract(feet, a->position), {0, 1, 0}, -a->rotation_y * DEG2RAD);
        if (std::abs(local.x) < d->width * scale * .5F && std::abs(local.z) < d->length * scale * .5F) return beside(r, *a, *d, feet);
    }
    return false;
}
float VehicleSystem::ground(Vector3 p, float from) const {
    if (surface_) {
        const float y = surface_(p, from);
        if (std::isfinite(y)) return y;
    }
    // A ring bridge's deck, for anything up on it (not the roundabout beneath).
    float deck = 0;
    if (world::highways::deck(p.x, p.z, deck) && from > deck - 2) return deck;
    return world::terrain::TerrainHeight::sample(p.x, p.z);
}
bool VehicleSystem::blocked(const world::VerdaRegion &r, Vector3 p, float yaw,
                            const VehicleDefinition &d, float scale,
                            std::string_view ignore) const {
    if (solid(r, p, yaw, d, scale, ignore)) return true;
    float heights[3][3]{};
    int row = 0;
    for (float x : {-d.width * .5F, 0.0F, d.width * .5F}) {
        int column = 0;
        for (float z : {-d.length * .5F, 0.0F, d.length * .5F})
            heights[row][column++] = ground(world_point({x, 0, z}, p, yaw, scale), p.y);
        ++row;
    }
    const float front = (heights[0][2] + heights[2][2]) * .5F,
                rear = (heights[0][0] + heights[2][0]) * .5F;
    const float pitch = (front - rear) / (d.length * scale),
                roll = (heights[2][1] - heights[0][1]) / (d.width * scale);
    return std::atan(std::hypot(pitch, roll)) * RAD2DEG > d.max_slope;
}
bool VehicleSystem::fits(const world::VerdaRegion &r, Vector3 p, float yaw,
                         std::string_view id) const {
    const auto *d = registry_.find(id);
    if (!d || !finite(p) || !std::isfinite(yaw)) return false;
    p.y = rest_height(*d, p, p.y);
    if (d->boat() ? !afloat(r, p, yaw, *d, d->world_scale()) : blocked(r, p, yaw, *d, d->world_scale())) return false;
    // The world's colliders leave vehicles out (they meet each other as bodies), so another
    // car standing there is checked here: two rectangles on the ground, with a hand's gap.
    const auto corners = [](Vector3 c, float a, float hw, float hl) {
        const float s = std::sin(a * DEG2RAD), k = std::cos(a * DEG2RAD);
        std::array<Vector2, 4> out{};
        int i = 0;
        for (float x : {-hw, hw})
            for (float z : {-hl, hl}) out[static_cast<std::size_t>(i++)] = {c.x + x * k + z * s, c.z - x * s + z * k};
        return out;
    };
    const float gap = .3F;
    const auto mine = corners(p, yaw, d->width * .5F * d->world_scale() + gap, d->length * .5F * d->world_scale() + gap);
    for (const auto &v : vehicles_) {
        const auto *a = asset(r, v.id);
        const auto *o = a ? registry_.find(a->vehicle.definition) : nullptr;
        if (!o || std::hypot(v.position.x - p.x, v.position.z - p.z) > (d->length + o->length) * 2) continue;
        const auto theirs = corners(v.position, a->rotation_y, o->width * .5F * o->world_scale(), o->length * .5F * o->world_scale());
        bool apart = false;
        for (const auto *box : {&mine, &theirs})
            for (int e = 0; e < 2 && !apart; ++e) {
                const Vector2 from = (*box)[0], to = (*box)[e == 0 ? 1 : 2];
                const Vector2 axis{-(to.y - from.y), to.x - from.x};
                float lo[2]{1e9F, 1e9F}, hi[2]{-1e9F, -1e9F};
                int which = 0;
                for (const auto *set : {&mine, &theirs}) {
                    for (const auto &q : *set) {
                        const float t = q.x * axis.x + q.y * axis.y;
                        lo[which] = std::min(lo[which], t);
                        hi[which] = std::max(hi[which], t);
                    }
                    ++which;
                }
                apart = hi[0] < lo[1] || hi[1] < lo[0];
            }
        if (!apart) return false;
    }
    return true;
}
float VehicleSystem::offroad_pace(const VehicleDefinition &d, float wheel) {
    // What it was built to climb says what it was built for: a side-by-side (38 deg) loses
    // nothing, a pickup a little, a road car more, a big rig most. Bigger tyres win some back.
    return std::clamp(.45F + d.max_slope * .0145F + (wheel - 1) * .4F, .7F, 1.0F);
}
bool VehicleSystem::solid(const world::VerdaRegion &r, Vector3 p, float yaw,
                          const VehicleDefinition &d, float scale,
                          std::string_view ignore, bool flying) const {
    // The existing central inspection structure is solid to a vehicle footprint.
    // Its conservative broad phase runs only near the capital's origin.
    if (training_structure_ && std::abs(p.x) < 2 + d.length * scale && std::abs(p.z) < 2 + d.length * scale) {
        const float yaw_r = -yaw * DEG2RAD;
        const auto origin =
            Vector3RotateByAxisAngle(Vector3Scale(Vector3Negate(p), 1 / scale), {0, 1, 0}, yaw_r);
        if (std::abs(origin.x) < d.width * .5F + 2 / scale &&
            std::abs(origin.z) < d.length * .5F + 2 / scale)
            return true;
    }
    for (float x : {-d.width * .5F, 0.0F, d.width * .5F})
        for (float z : {-d.length * .5F, 0.0F, d.length * .5F}) {
            auto point = world_point({x, 0, z}, p, yaw, scale);
            // At the car's own height when it's above the ground there (flying off an embankment,
            // cresting a hill), so it can clear a wall's top or a guardrail rather than meet an
            // invisible one standing on the ground below it.
            point.y = std::max(ground(point, p.y), p.y);
            if (world::physics::WorldCollision::vehicle_blocked(point, r, .2F, ignore, flying))
                return true;
        }
    return world::physics::WorldCollision::vehicle_footprint_blocked(p, yaw, d.width * .5F * scale, d.length * .5F * scale, r, ignore);
}

int VehicleSystem::vehicle_hit(const world::VerdaRegion &r, Vector3 p, float yaw, const VehicleDefinition &d, float scale,
                               std::string_view self) const {
    for (std::size_t o = 0; o < vehicles_.size(); ++o) {
        if (vehicles_[o].id == self) continue;
        const auto *oa = asset(r, vehicles_[o].id);
        const auto *od = oa ? definition(*oa) : nullptr;
        if (!oa || !od || !oa->vehicle.enabled || !oa->collision || distance(oa->position, p) > 22 * 22) continue;
        const float os = scale_of(*oa, *od);
#ifdef OUTLAND_AIRTIME
        // One over the other - on a bridge and under it, or jumping it - they don't meet.
        if (p.y > oa->position.y + od->height * os || p.y + d.height * scale < oa->position.y) continue;
#endif
        for (const float x : {-d.width * .5F, 0.0F, d.width * .5F})
            for (const float z : {-d.length * .5F, 0.0F, d.length * .5F}) {
                const Vector3 q = local_point(world_point({x, 0, z}, p, yaw, scale), oa->position, oa->rotation_y, os);
                if (std::abs(q.x) < od->width * .5F + .25F && std::abs(q.z) < od->length * .5F + .25F) return static_cast<int>(o);
            }
    }
    return -1;
}

bool VehicleSystem::update(float dt, VehicleInput input, world::VerdaRegion &r, Vector3 player,
                           bool paused) {
    if (!std::isfinite(dt) || dt <= 0)
        return false;
    dt = std::min(dt, .1F);
    bool changed = false;
    if (!paused) sea_time_ = std::fmod(sea_time_ + dt, 3600.0F);
    input_ = input;
    events_.horn = input.horn;
    events_.parking = input.parking;
    for (auto &v : vehicles_) {
        auto *a = asset(r, v.id);
        if (!a)
            continue;
        const bool driving = v.id == driver_id_;
        // A wreck left behind is towed home and repaired once the player has been well away from
        // it (and from its home) for a while, so a town never runs out of cars.
        if (a->vehicle.destroyed && !driving && !paused) {
            const bool unseen = distance(a->position, player) > tow_distance * tow_distance &&
                                distance(a->vehicle.home, player) > tow_distance * tow_distance;
            v.wrecked = unseen ? v.wrecked + dt : 0;
            if (v.wrecked >= tow_seconds) {
                a->position = a->vehicle.home;
                if (const auto *towed = definition(*a)) a->position.y = rest_height(*towed, a->position, a->vehicle.home.y);
                boats_.erase(v.id);
                a->rotation_y = a->vehicle.home_yaw;
                a->vehicle.health = a->vehicle.engine = 100;
                a->vehicle.tires.fill(100);
                a->vehicle.destroyed = false;
                v.position = a->position;
                v.yaw = a->rotation_y;
                v.speed = v.slip = 0;
                v.wrecked = 0;
                v.sleeping = true;
                changed = true;
                continue;
            }
        } else {
            v.wrecked = 0;
        }
        if (!driving && kinematic_.contains(v.id))
            continue; // moved by glide()
        const auto pilot = driving ? autopilot_.end() : autopilot_.find(v.id);
        const bool piloted = pilot != autopilot_.end();
        const auto *d = definition(*a);
        // (A boat near the player never sleeps: she rides the swell at her mooring.)
        const bool bobbing = d && d->boat() && !paused && distance(a->position, player) < 180 * 180;
        v.sleeping = !driving && !bobbing && (paused || (!piloted && (distance(a->position, player) > 180 * 180 ||
                                                          std::abs(v.speed) < .02F)));
        if (v.sleeping)
            continue;
        if (!d)
            continue;
        const float scale = scale_of(*a, *d);
        if (!std::isfinite(scale) || scale <= 0)
            continue;
        VehicleInput controls = paused || a->vehicle.destroyed ? VehicleInput{}
                                : driving                          ? input
                                : piloted                          ? pilot->second
                                                                   : VehicleInput{};
        if (!std::isfinite(controls.throttle))
            controls.throttle = 0;
        if (!std::isfinite(controls.steer))
            controls.steer = 0;
        if (paused || a->vehicle.destroyed)
            controls.brake = true;
        if (!driving && held_.contains(v.id)) {
            controls = VehicleInput{};
            if (std::abs(v.speed) > .4F) controls.throttle = v.speed > 0 ? -1.0F : 1.0F;
            else controls.parking = true;
        }
        if (d->boat()) {
            changed |= update_boat(v, *a, *d, scale, controls, driving, dt, r);
            continue;
        }
        const float tire =
            (*std::min_element(a->vehicle.tires.begin(), a->vehicle.tires.end())) / 100;
        const float performance =
            std::clamp(a->vehicle.engine / 100, .0F, 1.0F) * (.45F + .55F * tire);
        const float old_speed = v.speed;
        bool sunk = false;   // (it went into the sea this frame)
        const float old_y = a->position.y;   // (where it was, in the air or not: see airborne below)
        const float throttle = std::clamp(controls.throttle, -1.0F, 1.0F);
        const bool opposing = v.speed * throttle < -.2F;
        // Battle-royale handling: strong pull off the line that tapers toward top speed, a boost,
        // air drag, and a car whose momentum carries it sideways until the tyres bite.
        v.boosting = controls.boost && throttle > .1F && a->vehicle.fuel > 0;
        // Off the road the player's vehicle goes as it was built to (offroad_pace), easing in.
        const float rough = driving && offroad_ ? std::clamp(offroad_(a->position), 0.0F, 1.0F) : 0.0F;
        v.rough = rough;
        const float pace = 1 - rough * (1 - offroad_pace(*d, a->vehicle.wheel));
        // A mechanic's work (game::autos): a bigger engine pulls harder and runs faster.
        const float top = d->top_speed * performance * a->vehicle.top * pace * (v.boosting ? 1.12F : 1.0F);
        const float pull = std::max(.2F, 1 - .75F * (v.speed / std::max(1.0F, top)) * (v.speed / std::max(1.0F, top)));
        float acceleration = throttle * d->acceleration * performance * a->vehicle.power * (throttle > 0 ? pull : 1.0F) * (v.boosting ? 1.45F : 1.0F) *
                             (.5F + .5F * pace);
        if (a->vehicle.fuel <= 0)
            acceleration = 0;
        if (opposing)
            acceleration = throttle * d->brake * a->vehicle.brakes;   // (better brakes bite harder)
        // The grade under the wheels. Past what the vehicle can climb (bigger tyres climb more) the
        // driven wheels spin and it slides back; gravity slows it uphill and runs it on downhill.
        // Stopped (or crawling) with no throttle on ground it can stand on, the brakes hold it.
        {
            const float run = std::max(.5F, (d->front_z - d->rear_z) * scale);
            const float grade = std::atan2(ground(world_point({0, 0, d->front_z}, a->position, v.yaw, scale), a->position.y) -
                                           ground(world_point({0, 0, d->rear_z}, a->position, v.yaw, scale), a->position.y), run) * RAD2DEG;
            const float limit = d->max_slope + a->vehicle.slope;
            const float heading = std::abs(v.speed) > .1F ? v.speed : throttle;
            const float climbing = heading >= 0 ? grade : -grade;
            if (!opposing && climbing > limit) acceleration *= std::clamp(1 - (climbing - limit) / 6, 0.0F, 1.0F);
            // Nobody in it: it is parked. Knocked, it slides as on the flat; the hill doesn't take it away.
            const bool parked = !driving && !piloted;
            const bool hold = std::abs(throttle) < .05F && (parked || std::abs(v.speed) < 1.5F) && std::abs(grade) <= limit;
            if (!hold && std::isfinite(grade)) acceleration -= gravity * std::sin(grade * DEG2RAD);
        }
        float resistance = d->drag + v.speed * v.speed * .0011F + std::abs(v.speed) * .01F +
                                 (controls.brake ? d->brake * .6F * a->vehicle.brakes : 0) +
                                 (controls.parking ? d->brake * 1.8F : 0);
#ifdef OUTLAND_AIRTIME
        // Off the ground the wheels neither drive nor brake it and no hill pulls at it: it keeps
        // the speed it left with, but for the air.
        const bool aloft = v.airborne;
        if (aloft) {acceleration = 0;resistance = airtime::drag(v.speed);}
#endif
        v.speed += acceleration * dt;
        v.speed = std::copysign(std::max(0.0F, std::abs(v.speed) - resistance * dt), v.speed);
#ifdef OUTLAND_AIRTIME
        if (!aloft)
#endif
        v.speed = std::clamp(v.speed, -d->reverse * performance, top);
        // At a crawl the wheels turn further (parking, a car park's aisles, a yard): up to 40% more
        // lock below walking pace, none by 30 km/h.
        const float crawl = 1 + .4F * std::clamp(1 - std::abs(v.speed) / 8.0F, 0.0F, 1.0F);
        const float target =
            std::clamp(controls.steer, -1.0F, 1.0F) * d->steer * crawl / (1 + std::abs(v.speed) * .04F);
        v.steering += (target - v.steering) * std::min(1.0F, dt * 8);
        // The handbrake locks the rear wheels: the tail swings round.
        const float yaw_delta = v.speed / std::max(.5F, (d->front_z - d->rear_z) * scale) *
                                std::tan(v.steering * DEG2RAD) * RAD2DEG * dt * (controls.brake ? 1.6F : 1.0F)
#ifdef OUTLAND_AIRTIME
                                * (aloft ? airtime::air_steer : 1.0F)
#endif
                                ;
        float yaw = std::remainder(v.yaw + yaw_delta, 360.0F);
        // Turning leaves the old direction of travel behind as sideways slip; grip bleeds it off
        // (barely, with the handbrake on), which is a drift.
        v.slip -= v.speed * std::sin(yaw_delta * DEG2RAD);
        const float grip = (controls.brake ? 1.2F : 8.0F * (.5F + .5F * tire)) * a->vehicle.grip;
#ifdef OUTLAND_AIRTIME
        if (aloft) v.speed = v.speed * std::cos(yaw_delta * DEG2RAD) + v.slip * std::sin(yaw_delta * DEG2RAD);   // (turning the nose doesn't turn its path)
        else
#endif
        v.slip *= std::exp(-grip * dt);
        if (std::abs(v.slip) < .01F) v.slip = 0;
        const float travel = std::sqrt(v.speed * v.speed + v.slip * v.slip);
        const int steps =
            std::clamp(static_cast<int>(std::ceil(travel * dt / .4F)), 1, 12);
        // A car that already overlaps something (placed on a pole, or a world edit landed on it)
        // gets one body length to drive clear of it; otherwise every move would be refused.
        // Bigger tyres climb steeper ground (smaller ones a little less).
        VehicleDefinition tuned;
        const VehicleDefinition* shape = d;
        if (a->vehicle.slope != 0) { tuned = *d; tuned.max_slope += a->vehicle.slope; shape = &tuned; }
#ifdef OUTLAND_AIRTIME
        constexpr float fall = airtime::gravity;
        const float springs = airtime::springs(travel);
        // The player's car (not a rig or a bus), and fast enough to leave the ground.
        const bool light = driving && d->length * scale < 8, flying = light && (v.airborne || travel > jump_speed);
        if (!flying) v.gap = 0;
#else
        constexpr float fall = jump_gravity, springs = .1F;
        constexpr bool flying = false;
#endif
        if (v.escape <= 0 && std::abs(v.speed) > .001F && solid(r, a->position, a->rotation_y, *shape, scale, a->id, flying))
            v.escape = d->length * scale + .5F;
        // A sheer rise at the leading bumper (a wall's foot, a quay's edge) is met like a wall.
        const auto sheer = [&](Vector3 from, float from_yaw, Vector3 to) {
            const float end = v.speed >= 0 ? d->length * .5F : -d->length * .5F;
            for (const float x : {-d->width * .5F, 0.0F, d->width * .5F}) {
                const float before = ground(world_point({x, 0, end}, from, from_yaw, scale), from.y);
                const float after = ground(world_point({x, 0, end}, to, yaw, scale), from.y);
#ifdef OUTLAND_AIRTIME
                if (v.airborne && after <= to.y + .3F) continue;   // (coming down on rising ground is a landing)
#endif
#ifdef OUTLAND_REPAIRS
                if (v.airborne && after <= std::min(from.y,to.y)) continue;
#endif
                if (after - before > ledge) return true;
            }
            return false;
        };
        for (int step = 0; step < steps; ++step) {
            auto p = world_point({v.slip * dt / steps, 0, v.speed * dt / steps}, a->position, yaw);
            p.y = ground(p, a->position.y);
#ifdef OUTLAND_REPAIRS
            // Test contacts along the jump arc, before checking for a landing.
            const float elapsed=dt*(step+1)/steps;
            const float arc=old_y+v.gap+v.climb*elapsed-.5F*fall*elapsed*elapsed;
            const bool jumping=driving && d->length*scale<8 && (v.airborne || travel>jump_speed);
            if (jumping && arc>p.y+(v.airborne ? 0.F : springs) && arc-p.y<60) p.y=arc;
#endif
#ifdef OUTLAND_AIRTIME
            // Into the sea: off a cliff or a quay it goes in, the driver swims, and the car is
            // pulled out where it left the land. Driven down a beach it stops in the surf.
            const Vector3 nose{0, 0, v.speed >= 0 ? d->length * .5F : -d->length * .5F};
            const Vector3 leading = world_point(nose, p, yaw, scale);
            const auto wet = [&] {   // (any corner of it)
                for (const float x : {-d->width * .5F, 0.0F, d->width * .5F}) for (const float z : {-d->length * .5F, 0.0F, d->length * .5F})
                    if (world::physics::WorldCollision::at_sea(world_point({x, 0, z}, p, yaw, scale), r)) return true;
                return false;
            };
            if (light && p.y <= world::layout::sea_level + world::physics::WorldCollision::splash && wet() &&
                (v.airborne || world::terrain::TerrainHeight::sample(leading.x, leading.z) < [&] {   // (backing out of the surf is fine)
                    const Vector3 was = world_point(nose, a->position, a->rotation_y, scale);
                    return world::terrain::TerrainHeight::sample(was.x, was.z);
                }())) {
                v.speed = v.slip = 0;
                if ((v.airborne || a->position.y > world::layout::sea_level + 1.5F) && v.ashore) {
                    events_.sank = sunk = true;
                    events_.sank_at = {p.x, world::layout::sea_level, p.z};
                    a->position = v.dry_before;
                    a->rotation_y = v.dry_yaw_before;
                    a->vehicle.health = std::max(std::min(a->vehicle.health, 10.0F), a->vehicle.health - 20);
                    v.climb = 0;
                    v.airborne = false;
                    driver_id_.clear();
                }
                changed = true;
                break;
            }
#endif
            if (v.escape > 0) v.escape -= travel * dt / steps;
            else if (solid(r, p, yaw, *shape, scale, a->id, flying) || sheer(a->position, a->rotation_y, p) ||
                     (barrier_ && barrier_(v.id, a->position, p, yaw))) {
                // Another vehicle in the way: momentum goes into it. A heavy one (a rig, a bus)
                // shoves a car aside and barely slows; a car into a rig mostly stops. The one
                // struck is woken and slides off along the push.
                if (const int other = vehicle_hit(r, p, yaw, *d, scale, v.id); other >= 0 && travel > 1.5F) {
                    auto &o = vehicles_[static_cast<std::size_t>(other)];
                    auto *oa = asset(r, o.id);
                    const auto *od = oa ? definition(*oa) : nullptr;
                    if (oa && od && !kinematic_.contains(o.id)) {
                        const float mine = d->length * d->width * d->height, theirs = od->length * od->width * od->height;
                        const float share = mine / (mine + theirs);
                        const Vector3 forward = world_point({0, 0, 1}, {}, yaw), side = world_point({1, 0, 0}, {}, yaw);
                        const Vector3 velocity = Vector3Add(Vector3Scale(forward, v.speed), Vector3Scale(side, v.slip));
                        const Vector3 push = Vector3Scale(velocity, share * 1.35F);
                        const Vector3 o_forward = world_point({0, 0, 1}, {}, oa->rotation_y), o_side = world_point({1, 0, 0}, {}, oa->rotation_y);
                        o.speed += Vector3DotProduct(push, o_forward);
                        o.slip += Vector3DotProduct(push, o_side);
                        o.sleeping = false;
                        if (driving) oa->vehicle.health = std::max(0.0F, oa->vehicle.health - std::min(40.0F, travel * 2.2F * share));
                        if (driving) {
                            // The player's own car takes its share of the blow.
                            const float impact = travel * (1 - share) * 1.6F;
                            a->vehicle.health = std::max(0.0F, a->vehicle.health - std::min(25.0F, std::max(0.0F, impact - 9) * 1.2F) * a->vehicle.armour);
                            if (impact > 16 && occupant_damage_) occupant_damage_((impact - 16) * 2);
                            events_.crash = std::max(events_.crash, travel * (1 - share) + 2);
                        }
                        v.speed *= 1 - share * .35F - (1 - share) * .9F;
                        v.slip *= .5F;
                        events_.collision = true;
                        changed = true;
                        break;
                    }
                }
                // A glancing touch - a lamp post, a wall's corner or a kerbside planter within a hand's
                // width of the car's side - is a scrape, not a crash: the car is pushed off sideways
                // and loses a little speed, as a real one sliding along it would. Only something
                // square in its path (nothing clear within 0.4 m either side) stops it.
                if (travel > .5F && vehicle_hit(r, p, yaw, *d, scale, v.id) < 0) {
                    const Vector3 side = world_point({1, 0, 0}, {}, yaw);
                    bool scraped = false;
                    for (const float off : {.1F, -.1F, .22F, -.22F, .4F, -.4F}) {
                        Vector3 q = Vector3Add(p, Vector3Scale(side, off));
                        q.y = ground(q, a->position.y);
#ifdef OUTLAND_REPAIRS
                        if (jumping && arc>q.y+(v.airborne ? 0.F : springs) && arc-q.y<60) q.y=arc;
#endif
                        if (solid(r, q, yaw, *shape, scale, a->id, flying) || sheer(a->position, a->rotation_y, q) ||
                            (barrier_ && barrier_(v.id, a->position, q, yaw)))
                            continue;
                        p = q;
                        scraped = true;
                        break;
                    }
                    if (scraped) {
                        v.speed *= .94F;
                        v.slip *= .5F;
                        events_.collision = true;
                        if (driving) events_.crash = std::max(events_.crash, 1.5F);
                        a->position = p;
                        a->rotation_y = yaw;
                        changed = true;
                        continue;
                    }
                }
                // The player's crashes hurt the car in proportion to the impact - nudges and
                // parking bumps (under 32 km/h) do not, and no single crash takes more than a
                // quarter of it - and a really hard one (over 58 km/h) hurts the driver. Cars
                // driven by the island's people (traffic, buses, gangs, police) take no crash
                // damage: their bumps are steering, not accidents, and wrecked the city's cars.
                // The car rebounds a little rather than staying pinned against what it hit.
                const float impact = travel;
                if (driving) {
                    // (A push bar or a bull bar takes some of it.)
                    a->vehicle.health = std::max(0.0F, a->vehicle.health - std::min(25.0F, std::max(0.0F, impact - 9) * 1.2F) * a->vehicle.armour);
                    if (impact > 16 && occupant_damage_) occupant_damage_((impact - 16) * 2);
                }
                v.speed = -v.speed * .15F;
                v.slip = 0;
                events_.collision = true;
                if (driving) events_.crash = std::max(events_.crash, impact);
                changed = true;
                break;
            }
            a->position = p;
            a->rotation_y = yaw;
            changed |= std::abs(v.speed) > .001F;
        }
        // Jumps: the player's car carries the speed it was climbing at. Over a crest taken fast the
        // land falls away quicker than gravity can bring the car down after it, and it flies until
        // it meets the ground again (a hard landing jars the car and the driver).
        // (Not a rig or a bus: a trailer behind, and forty tonnes, stay on the road.)
        if (driving && d->length * scale < 8 && !sunk) {
#ifdef OUTLAND_REPAIRS
            if (v.airborne || std::abs(old_speed)>jump_speed || travel>jump_speed)
                a->position.y=ground(a->position,old_y);
#endif
            const float ground_y = a->position.y;   // the moves above laid it on the ground
            const float flying_y = old_y + v.gap + v.climb * dt - .5F * fall * dt * dt;
#ifdef OUTLAND_AIRTIME
            const bool lifts = v.airborne || airtime::lifts(v.climb, flying_y - ground_y);
#else
            constexpr bool lifts = true;
#endif
            if (std::isfinite(flying_y) && flying_y > ground_y + (v.airborne ? 0.0F : springs) && lifts &&
                (v.airborne || std::abs(v.speed) > jump_speed) && flying_y - ground_y < 60) {
                a->position.y = flying_y;
                v.climb -= fall * dt;
                v.airborne = true;
                v.gap = 0;
                changed = true;
            } else {
                const bool touching = v.airborne;
#ifdef OUTLAND_AIRTIME
                // How fast the ground itself falls (or climbs) under a car going this way.
                const float under = airtime::slope_rate(ground(world_point({0, 0, 1.5F}, a->position, v.yaw), a->position.y) -
                                                        ground(world_point({0, 0, -1.5F}, a->position, v.yaw), a->position.y), 3, v.speed);
#endif
                if (v.airborne) {
#ifdef OUTLAND_AIRTIME
                    const float impact = airtime::impact(v.climb, under);   // (a slope running away with it is a soft landing)
#else
                    const float impact = std::max(0.0F, -v.climb);
#endif
                    events_.landed = std::max(events_.landed, impact);
                    if (impact > 6) events_.crash = std::max(events_.crash, impact * .8F);
                    // A hard landing knocks the car about, never the driver: only a direct collision
                    // hurts the people inside (the maintainer, 2026-12-30).
                    if (impact > hard_landing)
                        a->vehicle.health = std::max(0.0F, a->vehicle.health - std::min(30.0F, (impact - hard_landing) * 2) * a->vehicle.armour);
                    v.airborne = false;
                }
                // The ground's own rise and fall under the wheels, smoothed (the land is drawn in
                // flat triangles: every edge would otherwise be a little ramp).
                const float follow = std::clamp((ground_y - old_y) / std::max(dt, 1e-3F), -25.0F, 25.0F);
#ifdef OUTLAND_AIRTIME
                // Over a crest the body carries on upward while the springs let the wheels down after
                // the road: how far it has got adds up from frame to frame, so a long smooth hill
                // throws the car as well as a sharp one, at any frame rate.
                if (touching) {v.climb = under;v.gap = 0;}
                else if (flying && flying_y > ground_y) {v.gap = flying_y - ground_y;v.climb -= fall * dt;}
                else {v.gap = 0;v.climb += (follow - v.climb) * std::min(1.0F, dt * 30);}
                if (ground_y > world::layout::sea_level + 1 && (!v.ashore || distance(v.dry, a->position) > 10 * 10)) {
                    v.dry_before = v.ashore ? v.dry : a->position;
                    v.dry_yaw_before = v.ashore ? v.dry_yaw : a->rotation_y;
                    v.dry = a->position;
                    v.dry_yaw = a->rotation_y;
                    v.ashore = true;
                }
#else
                (void)touching;
                v.climb += (follow - v.climb) * std::min(1.0F, dt * 30);
#endif
            }
        } else {
            v.climb = 0;
            v.airborne = false;
        }
        v.position = a->position;
        v.yaw = a->rotation_y;
        v.wheel_angle = std::remainder(
            v.wheel_angle + v.speed * dt / (d->wheel_radius * a->vehicle.wheel * scale) * RAD2DEG, 360.0F);
        const auto front = world_point({0, 0, d->front_z}, a->position, v.yaw, scale),
                   rear = world_point({0, 0, d->rear_z}, a->position, v.yaw, scale);
        const auto left = world_point({-d->track * .5F, 0, 0}, a->position, v.yaw, scale),
                   right = world_point({d->track * .5F, 0, 0}, a->position, v.yaw, scale);
        const auto height = [&](Vector3 p) { return ground(p, a->position.y); };
        v.pitch = v.airborne ?
            // In the air: nose along its flight, dipping as it falls.
            std::clamp(std::atan2(v.climb, std::max(1.0F, std::abs(v.speed))) * RAD2DEG * (v.speed >= 0 ? 1.0F : -1.0F), -25.0F, 20.0F) :
            std::atan2(height(front) - height(rear), (d->front_z - d->rear_z) * scale) * RAD2DEG +
            std::clamp((v.speed - old_speed) / dt * .15F, -3.0F, 3.0F);
        v.roll = d->two_wheeled() ? 0.0F :
                 std::atan2(height(right) - height(left), d->track * scale) * RAD2DEG +
                 std::clamp(v.speed * yaw_delta * .025F, -4.0F, 4.0F) * (1 + .5F * (1 - tire));
        if (fuel_hook_ && driving) {
            const float used = fuel_hook_(a->id, std::abs(v.speed) * dt);
            if (std::isfinite(used) && used > 0) {
                a->vehicle.fuel = std::max(0.0F, a->vehicle.fuel - used);
                changed = true;
            }
        }
        if (a->vehicle.health <= 0) {
            a->vehicle.destroyed = true;
            a->vehicle.engine = 0;
            changed = true;
        }
    }
    return changed;
}
combat::BulletHit VehicleSystem::trace(const world::VerdaRegion &r, Vector3 start, Vector3 end,
                                       bool occupants) const {
    combat::BulletHit best;
    const auto delta = Vector3Subtract(end, start);
    for (std::size_t i = 0; i < vehicles_.size(); ++i) {
        const auto *a = asset(r, vehicles_[i].id);
        const auto *d = a ? definition(*a) : nullptr;
        if (!a || !d || !a->vehicle.enabled || (!trace_ignore_.empty() && vehicles_[i].id == trace_ignore_))
            continue;
        if (distance(a->position, start) > 400 * 400 && distance(a->position, end) > 400 * 400)
            continue;
        const float scale = scale_of(*a, *d);
        const auto s = local_point(start, a->position, a->rotation_y, scale),
                   e = local_point(end, a->position, a->rotation_y, scale);
        auto record = [&](Vector3 lo, Vector3 hi, VehicleZone zone, float penetration = 0) {
            float t = 0;
            if (box(s, e, lo, hi, t) && t < best.fraction &&
                !(zone == VehicleZone::Window && t < .00001F)) {
                best = {zone == VehicleZone::Window     ? combat::HitKind::VehicleWindow
                        : zone == VehicleZone::Occupant ? combat::HitKind::VehicleOccupant
                                                        : combat::HitKind::Vehicle,
                        t,
                        Vector3Add(start, Vector3Scale(delta, t)),
                        {0, 1, 0},
                        static_cast<int>(i),
                        false,
                        static_cast<int>(zone),
                        penetration};
            }
        };
        const float w = d->width * .5F, l = d->length * .5F;
        record({-w, .3F, -l}, {w, .88F, l * .55F}, VehicleZone::Body);
        record({-w, .88F, -l}, {w, .9F, -l * .5F}, VehicleZone::Body);
        record({-w, .3F, l * .55F}, {w, .88F, l}, VehicleZone::Engine);
        record({-w, d->height - .15F, -l * .5F}, {w, d->height, l * .55F}, VehicleZone::Body);
        // Logical window shell, independent of opaque/fused visual window materials.
        for (float side : {-1.0F, 1.0F})
            record({side < 0 ? -w : w - .08F, .88F, -l * .5F},
                   {side < 0 ? -w + .08F : w, d->height - .15F, l * .55F}, VehicleZone::Window,
                   .7F);
        record({-w, .88F, l * .55F - .09F}, {w, d->height - .15F, l * .55F}, VehicleZone::Window,
               .7F);
        record({-w, .88F, -l * .5F}, {w, d->height - .15F, -l * .5F + .09F}, VehicleZone::Window,
               .7F);
        const auto anchors = d->anchors();
        for (std::size_t tire = 0; tire < 4; ++tire) {
            const auto c = anchors[tire];
            record(Vector3Subtract(c, {.15F, d->wheel_radius, d->wheel_radius}),
                   Vector3Add(c, {.15F, d->wheel_radius, d->wheel_radius}),
                   static_cast<VehicleZone>(static_cast<int>(VehicleZone::Tire0) + tire));
        }
        if (occupants && a->id == driver_id_)
            record(Vector3Subtract(d->seat, {.24F, .25F, .22F}),
                   Vector3Add(d->seat, {.24F, .4F, .22F}), VehicleZone::Occupant);
    }
    return best;
}
void VehicleSystem::damage(world::VerdaRegion &r, const combat::BulletHit &hit, float amount) {
    if (!std::isfinite(amount) || amount <= 0 || hit.target < 0 ||
        static_cast<std::size_t>(hit.target) >= vehicles_.size())
        return;
    auto *a = asset(r, vehicles_[hit.target].id);
    if (!a)
        return;
    const auto *d = definition(*a);
    if (!d)
        return;
    const auto zone = static_cast<VehicleZone>(hit.zone);
    // Armour plating (the depot's work): rounds do a half or a quarter of the damage; behind
    // fortress plating's glass the driver is safe.
    amount *= std::clamp(a->vehicle.plating, .05F, 1.0F);
    if (zone == VehicleZone::Occupant) {
        if (occupant_damage_ && a->vehicle.plating > .3F)
            occupant_damage_(amount);
        return;
    }
    if (zone == VehicleZone::Window)
        return;
    if (zone >= VehicleZone::Tire0 && zone <= VehicleZone::Tire3) {
        auto &tire =
            a->vehicle.tires[static_cast<int>(zone) - static_cast<int>(VehicleZone::Tire0)];
        tire = std::max(0.0F, tire - amount * 100 / d->tire_health);
    } else {
        // Most rounds go through sheet metal without stopping the car: a hatchback takes about
        // a dozen rifle hits, not four.
        a->vehicle.health = std::max(0.0F, a->vehicle.health - amount * 35 / d->health);
        if (zone == VehicleZone::Engine)
            a->vehicle.engine = std::max(0.0F, a->vehicle.engine - amount * 150 / d->engine_health);
    }
    if (a->vehicle.health <= 0) {
        a->vehicle.destroyed = true;
        a->vehicle.engine = 0;
    }
}
} // namespace outland::game::vehicles
