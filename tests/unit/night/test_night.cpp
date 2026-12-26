// Lamps, headlights and far-off towns at night (docs/day-night-lighting.md; BUG-059, BUG-061).
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/night/Lights.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
using namespace outland::world;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) { if (!ok) {std::cerr << "FAILED: " << what << '\n'; ++failures;} }
}
int main() {
    VerdaRegion region(true);
    check(outland::creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    const auto lights = sky::collect_lights(region);
    check(lights.size() > 200, "the island has lamps");

    // The grid names, for any spot near a lamp, that lamp, at the place it stands.
    const auto lamp = *std::find_if(lights.begin(), lights.end(), [](const auto& l) { return sky::on_a_post(l); });
    night::LampGrid grid;
    check(grid.stale({0, 0, 0}), "nothing built yet");
    grid.build(lights, Vector3Add(lamp.ground, {31, 2, -17}));
    check(!grid.stale(Vector3Add(lamp.ground, {31, 2, -17})) && grid.stale(Vector3Add(lamp.ground, {131, 2, -17})), "built anew only when the camera has gone far");
    const auto named = [&](const night::LampGrid& g, Vector3 p, Vector3 bulb) {
        const int cx = static_cast<int>(std::floor((p.x - g.x0) / g.cell)), cz = static_cast<int>(std::floor((p.z - g.z0) / g.cell));
        Vector3 at{};
        for (int k = 0; k < g.layers; ++k) if (g.lamp(cx, cz, k, at) && Vector3Distance(at, bulb) < .12F) return true;
        return false;
    };
    check(named(grid, lamp.ground, lamp.bulb), "the ground under a lamp names it");
    check(!named(grid, Vector3Add(lamp.ground, {40, 0, 0}), lamp.bulb), "ground 40 m off doesn't");
    // Every cell's lamps come nearest first, with no gap; and moving the grid moves no lamp.
    int out_of_order = 0, gaps = 0, named_cells = 0;
    for (int cz = 0; cz < grid.cells; ++cz) for (int cx = 0; cx < grid.cells; ++cx) {
        float before = 0; bool ended = false;
        for (int k = 0; k < grid.layers; ++k) {
            Vector3 at{};
            if (!grid.lamp(cx, cz, k, at)) {ended = true; continue;}
            gaps += ended; ++named_cells;
            const float d = std::hypot(at.x - (grid.x0 + (static_cast<float>(cx) + .5F) * grid.cell), at.z - (grid.z0 + (static_cast<float>(cz) + .5F) * grid.cell));
            out_of_order += d < before - .01F; before = d;
        }
    }
    check(named_cells > 200 && out_of_order == 0 && gaps == 0, "cells name their lamps nearest first");
    night::LampGrid moved;
    moved.build(lights, Vector3Add(lamp.ground, {-60, 2, 44}));
    check(named(moved, lamp.ground, lamp.bulb), "the lamp stays put as the grid moves");

    // A lamp lights the ground under it, a wall facing it, less a wall facing away, nothing above it, nothing far off.
    const Vector3 bulb{0, 6, 0};
    const float ground = night::lamp_light(bulb, {0, 0, 0}, {0, 1, 0}), wall = night::lamp_light(bulb, {5, 2, 0}, {-1, 0, 0}), back = night::lamp_light(bulb, {5, 2, 0}, {1, 0, 0});
    check(ground > .6F && wall > .3F && back < wall * .75F, "ground and walls catch the light");
    check(night::lamp_light(bulb, {0, 9, 0}, {0, 1, 0}) == 0 && night::lamp_light(bulb, {20, 0, 0}, {0, 1, 0}) == 0, "not above the lamp, nor far off");
    float last = 9;
    for (float x = 0; x < 18; x += .5F) {const float l = night::lamp_light(bulb, {x, 0, 0}, {0, 1, 0}); check((l <= last + 1e-4F && last - l < .12F) || x == 0, "it fades softly outwards"); last = l;}

    // From far off: every lamp at its own place, small; a glow over the towns; windows on the buildings.
    const auto far = night::far_lights(region, lights);
    const auto posts = static_cast<std::size_t>(std::count_if(lights.begin(), lights.end(), [](const auto& l) { return l.kind == sky::LightKind::StreetLamp; }));
    std::size_t lamps = 0, windows = 0, glows = 0;
    for (const auto& f : far) {
        if (f.above >= 0) ++windows; else if (f.size > 100) ++glows; else ++lamps;
        check(f.size > 100 || f.size < 1, "a far light is no blob");
        check(std::isfinite(f.at.x + f.at.y + f.at.z) && f.above < 1, "a far light is somewhere");
    }
    std::cout << lamps << " lamps, " << windows << " windows, " << glows << " towns glow\n";
    check(lamps == posts && windows > 1000 && glows > 3 && far.size() <= 16000, "lamps, windows and towns seen from afar");
    check(night::windows_lit(12) == 0 && night::windows_lit(21) > .7F && night::windows_lit(3) < .15F && std::abs(night::windows_lit(0) - night::windows_lit(24)) < .001F, "people go to bed");

    // A car's lamps are on its ends, and follow it round and up a hill.
    const night::CarShape shape{4.4F, 1.8F, 1.5F, false};
    const auto level = night::car_lamps(shape, {10, 5, 20}, 90, 0, true);
    check(level.head[0].x > 12 && level.tail[0].x < 8 && std::abs(level.head[0].z - level.head[1].z) > 1 && level.braking, "head lamps ahead, tail lamps behind");
    check(level.head[0].y > 5.4F && level.head[0].y < 6, "at bumper height");
    const auto climbing = night::car_lamps(shape, {0, 0, 0}, 0, 10, false);
    check(climbing.forward.y > .1F && climbing.head[0].y > climbing.tail[0].y, "uphill they point up");
    const auto bike = night::car_lamps({2.1F, .8F, 1.2F, true}, {0, 0, 0}, 0, 0, false);
    check(Vector3Distance(bike.head[0], bike.head[1]) < .01F, "a motorcycle has one");
    if (failures == 0) std::cout << "night lights: all good\n";
    return failures ? 1 : 0;
}
