// The towboat's rescue (docs/towboat.md): she finds a way in through deep water, comes alongside,
// takes them and their boat, and every harbour has ground to stand on and room for every boat.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/towboat/Towboat.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/fora_haveno/ForaHaveno.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include "outland/world/highlands/Highlands.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <cstdio>
#include <string>

using namespace outland;
using game::towboat::Stage;
using game::towboat::Towboat;

namespace {
int failed = 0, most_asked = 0;
void check(bool ok, const std::string& what, float a = 0, float b = 0) { if (!ok) {std::printf("FAILED: %s (%.2f, %.2f)\n", what.c_str(), a, b); ++failed;} }
constexpr float sea = world::layout::sea_level, dt = 1.0F / 60;

// Called from `who`, all the way: alongside, aboard, under way, arrived.
void rescue(Vector3 who, const game::boats::Probe& water, float half_length, const std::string& where) {
    Towboat boat;
    int asked = 0;
    check(boat.call(who, [&](float x, float z) {++asked; return water(x, z);}), where + ": no way in", who.x, who.z);
    most_asked = std::max(most_asked, asked);
    if (!boat.out()) return;
    check(!boat.call(who, water), where + ": called twice");
    float time = 0;
    bool came = false, aground = false;
    const auto deep = [&] { for (const float along : {-6.0F, 0.0F, 6.0F}) {const auto p = boat.point({0, 0, along}); const auto w = water(p.x, p.z); if (!aground && (w.solid || w.depth < 1.7F)) {aground = true; std::printf("%s: aground at %.0f %.0f (%.1f m, %s), called from %.0f %.0f\n", where.c_str(), p.x, p.z, w.depth, w.solid ? "solid" : "bottom", who.x, who.z);}} };
    for (; time < 90 && !came; time += dt) {came = boat.update(dt, who, sea, time); deep();}
    check(came, where + ": she never came", boat.position().x, boat.position().z);
    check(boat.gap(who) > 2 && boat.in_reach(who, true), where + ": how near she lies", boat.gap(who));
    check(!aground, where + ": over land on her way in");
    boat.board(half_length, who, 40);
    check(boat.aboard() && !boat.arrived(), where + ": aboard");
    float furthest = 0;
    for (float t = 0; t < 40 && !boat.arrived(); t += dt, time += dt) {
        boat.update(dt, who, sea, time);
        deep();
        if (half_length > 0) furthest = std::max(furthest, std::hypot(boat.tow().x - boat.position().x, boat.tow().z - boat.position().z));
        check(std::isfinite(boat.deck().x) && boat.deck().y > sea + .3F && boat.deck().y < sea + 2, where + ": her deck", boat.deck().y - sea);
    }
    check(boat.arrived() && !aground, where + ": the way out");
    if (half_length > 0) check(furthest < 60 && std::hypot(boat.tow().x - who.x, boat.tow().z - who.z) > 8, where + ": the tow", furthest);
    boat.moor();
    check(!boat.out(), where + ": home");
}
}

int main() {
    // Open sea; a beach on one side; and a pond with no way in.
    const auto open = [](float, float) { return game::boats::Water{30, false}; };
    rescue({0, sea, 0}, open, 2, "open sea");
    rescue({0, sea, 0}, [](float x, float) { return game::boats::Water{x > 6 ? -1.0F : (6 - x) * .4F, false}; }, 0, "off a beach");
    {
        Towboat boat;
        check(!boat.call({0, sea, 0}, [](float x, float z) { return game::boats::Water{std::hypot(x, z) < 30 ? 5.0F : -2.0F, false}; }) && !boat.out(), "a way into a pond");
        check(!boat.call({NAN, 0, 0}, open), "called from nowhere");
        // She waits, but not for ever; and comes after a swimmer who drifts.
        check(boat.call({0, sea, 0}, open), "called");
        float time = 0;
        Vector3 who{0, sea, 0};
        while (time < 90 && !boat.update(dt, who, sea, time)) {time += dt; who.x += .8F * dt;}
        check(boat.stage() == Stage::Alongside && boat.in_reach(who, false), "alongside a swimmer", boat.gap(who));
        check(!boat.in_reach({who.x + 60, sea, who.z}, false), "a hand up from far off");
        for (float t = 0; t < game::towboat::patience + 2; t += dt) boat.update(dt, who, sea, time + t);
        check(boat.given_up(), "she waits for ever");
        boat.dismiss();
        check(boat.out() && !boat.aboard(), "sent home");
        for (float t = 0; t < 40; t += dt) boat.update(dt, who, sea, time + t);
        check(!boat.out(), "home again");
        using game::towboat::in_trouble;
        check(!in_trouble(false, 100, 100, .5F, false) && !in_trouble(false, 40, 100, 0, true), "a sound boat");
        check(in_trouble(true, 0, 0, .5F, false) && in_trouble(false, 60, 100, 0, false) && in_trouble(true, 0, 0, 0, true), "a wreck");
    }

    // The island itself: from the water off every coast, and the harbours.
    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, "maps/verda_world.map"), "the map");
    world::highlands::install(region);
    world::fora_haveno::install(region);
    game::vehicles::VehicleRegistry types;
    std::string error;
    check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), "the vehicles");
    game::vehicles::VehicleSystem vehicles(types);
    const auto water = [&](float x, float z) { return vehicles.water_at(region, x, z, ""); };
    int tried = 0;
    for (int k = 0; k < 24; ++k) for (const float off : {60.0F, 500.0F}) {
        const float a = static_cast<float>(k) * PI / 12;
        float r = 6000;   // in from the sea to the first shallows, and back out `off` metres
        while (r > 500 && water(std::sin(a) * r, std::cos(a) * r).depth > 3) r -= 10;
        const Vector3 who{std::sin(a) * (r + off), sea, std::cos(a) * (r + off)};
        if (water(who.x, who.z).solid) continue;   // (past the edge of the sea: nobody gets there)
        rescue(who, water, 2.1F, "off the coast at " + std::to_string(k * 15) + " degrees");
        ++tried;
    }
    check(tried >= 44, "every coast", static_cast<float>(tried));
    const auto all = game::towboat::harbours({});
    check(all.size() == 1 + world::marina::marinas.size(), "the harbours");
    for (const auto& h : all) {
        check(game::towboat::harbours(h.ashore).front().name == h.name, h.name + ": nearest to itself");
        const float floor = world::physics::WorldCollision::ground_height(h.ashore, h.ashore.y, region);
        check(std::abs(floor - h.ashore.y) < .3F && floor > sea + .2F, h.name + ": ground to stand on", floor - sea, h.ashore.y - sea);
        check(!world::physics::WorldCollision::body_blocked(h.ashore, floor, region, .4F), h.name + ": room to stand");
        for (const char* type : {"boat_rowing", "boat_dinghy", "boat_trawler"}) {
            const auto berths = h.berths(types.find(type)->length);
            std::size_t k = 0;
            while (k < berths.size() && !vehicles.fits(region, berths[k].at, berths[k].yaw, type)) ++k;
            check(k < berths.size(), h.name + ": no room for " + type);
            if (k < berths.size()) check(std::hypot(berths[k].at.x - h.ashore.x, berths[k].at.z - h.ashore.z) < 40, h.name + ": a long walk to " + type);
            if (k < berths.size()) std::printf("%s: %s in place %zu, %.0f m off\n", h.name.c_str(), type, k, std::hypot(berths[k].at.x - h.ashore.x, berths[k].at.z - h.ashore.z));
        }
    }
    std::printf("the most water sounded for one call: %d places\n", most_asked);
    check(most_asked < 12000, "a call sounds too much water", static_cast<float>(most_asked));
    if (failed) {std::printf("%d failed\n", failed); return 1;}
    std::puts("towboat tests passed");
}
