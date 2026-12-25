// The cab interiors (BUG-013): every car, van, lorry and the bus gets a dashboard, a steering wheel,
// front seats and door cards fitted inside its own body, measured from the body (no window, no GPU).
#include "outland/game/vehicles/Interior.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raymath.h>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
using namespace outland::game::vehicles;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::cerr << "FAIL: " << what << '\n'; ++failures; }
}
}
int main() {
    outland::world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    VehicleRegistry registry;
    std::string error;
    check(registry.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), "the vehicle manifest: " + error);
    int cabs = 0;
    for (const auto& type : registry.definitions()) {
        const std::string id = type.id;
        if (!interior::fitted(type)) {
            check(type.boat() || type.two_wheeled(), id + ": only boats and two-wheelers go without");
            continue;
        }
        ++cabs;
        const auto probe = interior::body_probe(type);
        check(static_cast<bool>(probe), id + ": its body has a mesh to measure");
        const auto cab = cabin(type);
        const auto fit = interior::measure(type, cab, probe);
        const auto parts = interior::parts(type, cab, fit);
        const Vector3 seat = type.seat;
        // The measurements: the dash ahead of the driver with room for knees, the doors outside the seat.
        check(fit.dash_back >= seat.z + .5F && fit.dash_front > fit.dash_back, id + ": the dash ahead of the driver");
        check(fit.half_width > std::abs(seat.x) + .2F && fit.half_width < type.width * .5F, id + ": the doors outside the seats, inside the body");
        check(fit.cushion > cab.floor + .15F && fit.dash_top < cab.roof - .3F, id + ": seats over the floor, the dash under the roof");
        // The dashboard reaches the windscreen: just over the dash, the body is within 5 cm of its front,
        // and the dash stays inside the body's nose.
        float gap = 1e9F;
        for (float h = fit.dash_top; h < fit.dash_top + .8F && h < cab.roof; h += .01F)
            if (const float d = probe ? probe({seat.x, h, fit.dash_back}, {0, 0, 1}) : -1; d > 0) gap = std::min(gap, std::abs(fit.dash_back + d - fit.dash_front));
        check(gap < .05F, id + ": the dash meets the windscreen (" + std::to_string(gap) + " m)");
        check(fit.dash_front < type.length * .5F && fit.dash_front - fit.dash_back >= .08F, id + ": a dash inside the nose");
        check(fit.doors == (id != "sxs"), id + ": door cards, except in the open side-by-side");
        // Every part stays inside the body's box, under the roof and over the floor, and the kit is cheap.
        Vector3 lo{1e9F, 1e9F, 1e9F}, hi{-1e9F, -1e9F, -1e9F};
        for (const auto& part : parts)
            for (const float x : {-.5F, .5F}) for (const float y : {-.5F, .5F}) for (const float z : {-.5F, .5F}) {
                const auto p = Vector3Transform({x, y, z}, part.transform);
                lo = Vector3Min(lo, p); hi = Vector3Max(hi, p);
            }
        check(lo.x > -type.width * .5F && hi.x < type.width * .5F, id + ": the kit within the body's width");
        check(lo.y >= cab.floor - .01F && hi.y <= cab.roof, id + ": between the floor and the roof (" + std::to_string(lo.y) + ".." + std::to_string(hi.y) + ")");
        check(hi.z <= fit.dash_front + .01F && lo.z > type.rear_z * 1.2F - 1.0F, id + ": nothing past the dash");
        check(parts.size() * 12 <= 600, id + ": at most 600 triangles (" + std::to_string(parts.size() * 12) + ")");
        check(fit.passenger == (id != "bus"), id + ": a passenger seat, except the bus");
    }
    check(cabs >= 14, "cab interiors for the road vehicles: " + std::to_string(cabs));
    if (failures) return 1;
    std::cout << cabs << " cab interiors fitted\n";
    return 0;
}
