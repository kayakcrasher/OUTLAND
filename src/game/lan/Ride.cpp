#include "outland/game/lan/Ride.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace outland::game::lan {
namespace {
// The point in the vehicle's own frame, at its manifest's size.
Vector3 local(Vector3 p, Vector3 at, float yaw, float scale) {
    const float a = yaw * DEG2RAD, dx = p.x - at.x, dz = p.z - at.z, k = scale > 0 ? 1 / scale : 1;
    return {(dx * std::cos(a) - dz * std::sin(a)) * k, (p.y - at.y) * k, (dx * std::sin(a) + dz * std::cos(a)) * k};
}
}

Seats passenger_seats(const vehicles::VehicleDefinition& type) {
    Seats out;
    const auto add = [&](float x, float y, float z, bool open = false) {
        if (out.count < static_cast<int>(out.at.size())) out.at[static_cast<std::size_t>(out.count++)] = {{x, y, z}, open};
    };
    const Vector3 s = type.seat;
    const std::string_view id = type.id;
    if (type.two_wheeled()) {add(0, s.y + .10F, s.z - .42F, true); return out;}   // the pillion
    if (type.rowed()) {add(0, s.y, s.z + 1.1F, true); add(0, s.y, s.z - 1.0F, true); return out;}   // the other thwarts
    if (type.boat()) {
        // Beside the helm; then along the open boat's sides.
        add(-std::max(.3F, std::abs(s.x)), s.y, s.z, true);
        if (type.length < 8) {add(.42F, s.y, s.z + 1.25F, true); add(-.42F, s.y, s.z + 1.25F, true);}
        return out;
    }
    add(-s.x, s.y, s.z);
    if (id == "bus") {
        for (const float back : {1.6F, 2.5F, 3.4F}) {add(-s.x, s.y, s.z - back); add(s.x, s.y, s.z - back);}   // (six in all)
        return out;
    }
    if (id == "truck") {add(-.45F, 1.12F, -1.25F, true); add(.45F, 1.12F, -1.25F, true); return out;}   // the pickup's bed
    if (id == "van" || id == "ambulance") {add(-s.x, s.y, s.z - 1.2F); add(s.x, s.y, s.z - 1.2F); return out;}
    // Two seats: the big rigs, the side-by-side, the sports cars and the pizza van.
    if (id == "semi" || id == "flatbed" || id == "sxs" || id == "green_hand_gt" || id == "muscle" || id == "pizza") return out;
    // The back seat.
    add(-s.x, s.y, s.z - .82F); add(s.x, s.y, s.z - .82F);
    return out;
}

int free_seat(int count, std::uint32_t taken) {
    for (int i = 0; i < count; ++i) if (!(taken & (1U << i))) return i;
    return -1;
}

int keep_seat(int mine, int count, std::uint32_t senior, std::uint32_t taken) {
    if (mine >= 0 && mine < count && !(senior & (1U << mine))) return mine;
    return free_seat(count, taken | senior);
}

float gap(const vehicles::VehicleDefinition& type, float scale, Vector3 at, float yaw, Vector3 feet) {
    const Vector3 p = local(feet, at, yaw, scale);
    const float dx = std::max(0.0F, std::abs(p.x) - type.width * .5F), dz = std::max(0.0F, std::abs(p.z) - type.length * .5F);
    return std::hypot(dx, dz) * scale;
}

int struck_seat(const vehicles::VehicleDefinition& type, float scale, Vector3 at, float yaw, Vector3 hit, std::uint32_t taken) {
    const Vector3 p = local(hit, at, yaw, scale);
    const auto far = [&](Vector3 seat) { return std::hypot(p.x - seat.x, p.z - seat.z); };
    const Seats seats = passenger_seats(type);
    int who = -1;
    float best = far(type.seat);
    for (int i = 0; i < seats.count; ++i)
        if (taken & (1U << i)) if (const float d = far(seats.at[static_cast<std::size_t>(i)].at); d < best) {best = d; who = i;}
    return who;
}

}
