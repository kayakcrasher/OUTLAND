// game::towing (docs/trailers.md): the trailer trails its ball, never jack-knifes past its limit,
// sits level on level ground, carries a boat on its bunks and a car on its deck, takes only what
// fits, and its save line round-trips (old saves' car lines are not trailers).
#include "outland/game/towing/Towing.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace outland::game::towing;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
bool near(float a, float b, float e = .02F) { return std::abs(a - b) < e; }
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
}

int main() {
    // Lined up behind a tow heading +z.
    Trailer t;
    trail(t, {0, ball_height, 0}, {0, 0, 1});
    check(near(flat(t.coupler, t.axles), coupler_to_axles), "the tandem is coupler_to_axles behind the coupler");
    check(near(t.axles.x, 0) && t.axles.z < 0, "the tandem trails behind the tow");
    auto p = pose(t);
    check(near(p.yaw, 0) && near(p.pitch, 0), "level ground: level, lined up");
    check(near(p.centre.z, -coupler), "the centre is `coupler` behind the ball");
    // Driven round a circle: the tandem follows, the length held, never folded past max_fold.
    float yaw = 0;
    Vector3 at{0, 0, 0};
    for (int i = 0; i < 2000; ++i) {
        yaw += .02F;
        const Vector3 forward{std::sin(yaw), 0, std::cos(yaw)};
        at = {at.x + forward.x * .1F, 0, at.z + forward.z * .1F};
        trail(t, {at.x - forward.x * 3, ball_height, at.z - forward.z * 3}, forward);
        check(near(flat(t.coupler, t.axles), coupler_to_axles, .05F), "length held round a bend");
        const auto q = pose(t);
        const float fold = std::abs(std::remainder(q.yaw - yaw * RAD2DEG, 360.0F));
        check(fold <= max_fold + .5F, "never jack-knifed past max_fold");
    }
    // A sharp turn on the spot: clamped at max_fold.
    trail(t, t.coupler, {std::sin(yaw + 3.0F), 0, std::cos(yaw + 3.0F)});
    check(std::abs(std::remainder(pose(t).yaw - (yaw + 3.0F) * RAD2DEG, 360.0F)) <= max_fold + .5F, "a hairpin folds it only so far");
    // Cargo: a boat over the bunks, a car on the deck; both between the deck's ends.
    Trailer flat_t;
    trail(flat_t, {0, ball_height, 0}, {0, 0, 1});
    Vector3 c{};
    float cy = 0, cp = 0;
    cargo_place(flat_t, true, .6F, c, cy, cp);
    check(near(c.y, bunks + .6F), "a boat rides lift metres over the bunks");
    const float centre_z = pose(flat_t).centre.z;
    check(c.z < centre_z + deck_front && c.z > centre_z + deck_back, "the boat is over the deck");
    cargo_place(flat_t, false, 0, c, cy, cp);
    check(near(c.y, deck), "a car's wheels on the deck");
    check(flat(behind(flat_t, 1), pose(flat_t).centre) > -deck_back, "behind() is past the back");
    // What fits.
    check(fits(true, 4.2F, 1.84F) && fits(true, 4.8F, 1.9F), "a rowing boat and a dinghy fit");
    check(!fits(true, 12.5F, 4.38F), "a trawler doesn't");
    check(fits(false, 5.51F, 1.95F) && !fits(false, 12.28F, 2.55F), "a pickup fits, a bus doesn't");
    check(can_tow("truck") && can_tow("van") && !can_tow("semi") && !can_tow("motorcycle") && !can_tow("boat_dinghy"), "who has a ball");
    // The save line.
    Trailer s;
    trail(s, {10.5F, 1.25F, -20}, {1, 0, 0});
    const auto line = serialise(s, "boat_dinghy", {3, 4, 5});
    check(is_trailer_line(line), "a trailer line says so");
    Trailer back;
    std::string def;
    Vector3 where{};
    check(parse(line, back, def, where), "it parses: " + line);
    check(def == "boat_dinghy" && near(where.x, 3) && near(where.z, 5), "its cargo comes back");
    check(near(back.coupler.x, 10.5F) && near(back.axles.y, s.axles.y), "its place comes back");
    check(parse(serialise(s, "", {}), back, def, where) && def.empty(), "an empty trailer parses");
    check(!parse("trailer 1 2 3", back, def, where), "too short");
    check(!parse("trailer 0 0 0 0 0 0", back, def, where), "a trailer of no length");
    check(!parse("trailer 0 .5 0 0 0 -5.6 boat dinghy 1 2 3", back, def, where), "junk after the cargo");
    check(!is_trailer_line("truck 1 2 3 0 1"), "a car line is no trailer");
    std::cout << "towing ok\n";
    return 0;
}
