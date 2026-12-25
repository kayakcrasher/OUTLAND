#include "outland/game/vehicles/Interior.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::vehicles::interior {
namespace {
// The colours: a charcoal cabin, the seats in dark cloth, the wheel and binnacle near black.
constexpr Color seat_cloth{52, 54, 60, 255}, seat_edge{38, 39, 44, 255}, dash{44, 45, 48, 255},
    dash_top{30, 31, 33, 255}, wheel{22, 22, 24, 255}, door_card{70, 68, 66, 255}, armrest{48, 47, 46, 255},
    carpet{34, 35, 38, 255}, console{40, 41, 44, 255}, gauge{70, 120, 105, 255}, screen{24, 40, 52, 255};

Part box(Vector3 centre, Vector3 size, Color colour, float pitch = 0, float roll = 0, float yaw = 0) {
    Matrix m = MatrixScale(size.x, size.y, size.z);
    m = MatrixMultiply(m, MatrixRotateZ(roll * DEG2RAD));
    m = MatrixMultiply(m, MatrixRotateX(pitch * DEG2RAD));
    m = MatrixMultiply(m, MatrixRotateY(yaw * DEG2RAD));
    m = MatrixMultiply(m, MatrixTranslate(centre.x, centre.y, centre.z));
    return {m, colour};
}
}  // namespace

bool fitted(const VehicleDefinition& type) { return !type.boat() && !type.two_wheeled(); }

Fit measure(const VehicleDefinition& type, const Cabin& cab, const Probe& probe) {
    const Vector3 seat = type.seat;
    Fit fit;
    // A seated driver's hips are about .37 m under the seat point (draw_driver puts their feet .82 m
    // under it): the cushion's top, but never lower than a hand's breadth over the floor.
    fit.cushion = std::max(seat.y - .37F, cab.floor + .22F);
    const float out = seat.x >= 0 ? 1.0F : -1.0F;
    const auto reach = [&](Vector3 from, Vector3 direction, float fallback) {
        const float d = probe ? probe(from, direction) : -1.0F;
        return d > 0 ? d : fallback;
    };
    // The doors: their inner faces at elbow height, out past the driver.
    const float elbow = fit.cushion + .18F;
    const float door = reach({seat.x, elbow, seat.z}, {out, 0, 0}, type.width * .5F - std::abs(seat.x) - .08F);
    fit.half_width = std::clamp(std::abs(seat.x) + door - .01F, std::abs(seat.x) + .24F, type.width * .5F - .04F);
    // Sides: the wall is there at the window sill too (a side-by-side's sides are open above the elbow).
    const float sill = probe ? probe({seat.x, fit.cushion + .34F, seat.z}, {out, 0, 0}) : -1.0F;
    fit.doors = sill > 0 && sill < type.width * .5F - std::abs(seat.x) + .05F;
    // The dashboard: ahead of the driver, a hand's breadth over the knees, reaching the windscreen. These
    // shells are hollow under the windscreen (a ray there runs out through the nose) and some have a sill
    // across the cab, so the windscreen is the first wall 55 cm to 1.6 m ahead, looking from the dash's
    // top upwards.
    fit.dash_top = std::min(fit.cushion + .36F, cab.roof - .45F);
    float ahead = .95F;
    for (float h = fit.dash_top; h < std::min(fit.dash_top + .8F, cab.roof - .05F); h += .02F)
        if (const float d = probe ? probe({seat.x, h, seat.z}, {0, 0, 1}) : -1.0F; d >= .55F && d <= 1.6F) {
            ahead = d;
            break;
        }
    fit.dash_front = seat.z + ahead - .01F;
    // Its face stays a forearm's length from the seat point, so the driver's knees and hands fit.
    fit.dash_back = std::max(seat.z + .55F, fit.dash_front - .42F);
    fit.passenger = std::abs(seat.x) >= .25F && type.id != "bus";
    return fit;
}

std::vector<Part> parts(const VehicleDefinition& type, const Cabin& cab, const Fit& fit) {
    std::vector<Part> out;
    out.reserve(40);
    const Vector3 seat = type.seat;
    const float c = fit.cushion, floor = cab.floor, w = fit.half_width;
    const float head_room = cab.roof - .06F;
    const float back_z = seat.z - .26F;
    const float rear = seat.z - .5F;

    // Carpet over the shell's floor, door to door, from behind the seats to the bulkhead.
    out.push_back(box({0, floor + .012F, (rear + fit.dash_front) * .5F}, {w * 2 - .02F, .024F, fit.dash_front - rear}, carpet));

    // The front seats: a pedestal, the cushion with its bolsters, the back leaning 12 degrees, a headrest.
    const auto front_seat = [&](float x) {
        const float pedestal = c - .1F - floor;
        if (pedestal > .03F) out.push_back(box({x, floor + pedestal * .5F, seat.z - .02F}, {.36F, pedestal, .4F}, seat_edge));
        out.push_back(box({x, c - .05F, seat.z - .01F}, {.46F, .1F, .5F}, seat_cloth));
        for (const float side : {-1.0F, 1.0F})
            out.push_back(box({x + side * .2F, c - .02F, seat.z - .01F}, {.07F, .12F, .48F}, seat_edge));
        const float back = std::clamp(head_room - c - .2F, .3F, .6F);
        out.push_back(box({x, c + back * .5F, back_z}, {.46F, back, .1F}, seat_cloth, -12));
        for (const float side : {-1.0F, 1.0F})
            out.push_back(box({x + side * .2F, c + back * .45F, back_z + .03F}, {.07F, back * .9F, .1F}, seat_edge, -12));
        const float head = std::min(c + back + .11F, head_room - .08F);
        if (head > c + back) out.push_back(box({x, head, back_z - .07F}, {.26F, .15F, .08F}, seat_edge, -12));
    };
    front_seat(seat.x);
    if (fit.passenger) front_seat(-seat.x);

    // The dashboard: a sloped top and a face, door to door, and the instrument binnacle before the driver.
    const float depth = fit.dash_front - fit.dash_back, low = fit.dash_top - .26F;
    out.push_back(box({0, (low + fit.dash_top) * .5F, (fit.dash_back + fit.dash_front) * .5F}, {w * 2 - .02F, fit.dash_top - low, depth}, dash));
    out.push_back(box({0, fit.dash_top + .015F, fit.dash_back + depth * .55F}, {w * 2 - .04F, .03F, depth * .8F}, dash_top, -8));
    // The footwell's bulkhead, floor to dash: the shells are hollow under the windscreen, and from the
    // driver's seat the nose's insides would show under the dash.
    out.push_back(box({0, (floor + low) * .5F, fit.dash_front - .04F}, {w * 2 - .02F, low - floor, .08F}, carpet));
    const float hood = std::min(.14F, depth - .02F);   // the binnacle, within the dash's depth
    out.push_back(box({seat.x, fit.dash_top + .05F, fit.dash_back + hood * .5F + .01F}, {.34F, .09F, hood}, wheel));
    out.push_back(box({seat.x, fit.dash_top + .03F, fit.dash_back + .015F}, {.26F, .06F, .01F}, gauge));
    // The middle of the dash: a small screen; below it, in a car, the console between the seats.
    out.push_back(box({0, fit.dash_top - .09F, fit.dash_back - .005F}, {.2F, .11F, .01F}, screen));
    if (fit.passenger && std::abs(seat.x) >= .3F) {
        const float top = c + .04F;
        out.push_back(box({0, (floor + top) * .5F, (back_z + .1F + fit.dash_back) * .5F}, {.2F, top - floor, fit.dash_back - back_z - .1F}, console));
        out.push_back(box({0, top + .04F, seat.z + .22F}, {.04F, .08F, .04F}, wheel));   // the gear lever
    }

    // The steering wheel: a rim of 12 pieces round its hub, facing the driver, its top leaning away
    // towards the dash (a bus's lies nearly flat), on a column down into the dash.
    const bool bus = type.id == "bus";
    const float tilt = bus ? 60.0F : 24.0F, radius = bus ? .23F : .18F;
    const Vector3 hub{seat.x, fit.dash_top - .02F, fit.dash_back - .1F};
    const Matrix plane = MatrixMultiply(MatrixRotateX(tilt * DEG2RAD), MatrixTranslate(hub.x, hub.y, hub.z));
    for (int i = 0; i < 12; ++i) {
        const float a = static_cast<float>(i) * 30 * DEG2RAD;
        Matrix m = MatrixScale(2 * radius * std::sin(15 * DEG2RAD) + .01F, .035F, .035F);
        m = MatrixMultiply(m, MatrixRotateZ(a + PI / 2));
        m = MatrixMultiply(m, MatrixTranslate(radius * std::cos(a), radius * std::sin(a), 0));
        out.push_back({MatrixMultiply(m, plane), wheel});
    }
    out.push_back({MatrixMultiply(MatrixScale(.07F, .07F, .04F), plane), wheel});
    for (const float a : {0.0F, 180.0F, 270.0F})   // three spokes
        out.push_back({MatrixMultiply(MatrixMultiply(MatrixScale(radius, .025F, .02F),
                           MatrixMultiply(MatrixTranslate(radius * .5F, 0, 0), MatrixRotateZ(a * DEG2RAD))), plane), wheel});
    const float column = std::max(.06F, fit.dash_back + .05F - hub.z);
    out.push_back({MatrixMultiply(MatrixScale(.05F, .05F, column), MatrixMultiply(MatrixTranslate(0, 0, column * .5F + .02F), plane)), wheel});

    // The door cards, either side: a panel from the floor to the waist, an armrest along it.
    const float door_top = std::min(c + .34F, fit.dash_top), door_from = rear + .05F, door_to = fit.dash_back + .05F;
    if (fit.doors) for (const float side : {-1.0F, 1.0F}) {
        const float x = side * (w - .02F);
        out.push_back(box({x, (floor + .05F + door_top) * .5F, (door_from + door_to) * .5F}, {.03F, door_top - floor - .05F, door_to - door_from}, door_card));
        out.push_back(box({x - side * .045F, c + .17F, seat.z + .05F}, {.07F, .05F, .45F}, armrest));
    }
    return out;
}

Probe body_probe(const VehicleDefinition& type) {
    const auto* mesh = world::physics::MeshCollisionLibrary::get(type.body);
    if (!mesh) return {};
    const float length = mesh->source_max.z - mesh->source_min.z;
    if (!(length > .0001F)) return {};
    // VehicleRenderer scales the centred body to the type's length and lifts it by body_offset.
    const float scale = type.length / length, lift = type.body_offset;
    return [mesh, scale, lift](Vector3 origin, Vector3 direction) {
        constexpr float reach = 3.0F;
        const Vector3 from{origin.x / scale, (origin.y - lift) / scale, origin.z / scale};
        const Vector3 to = Vector3Add(from, Vector3Scale(direction, reach / scale));
        float fraction = 1;
        Vector3 normal{};
        return mesh->segment(from, to, fraction, normal) ? fraction * reach : -1.0F;
    };
}

}  // namespace outland::game::vehicles::interior
