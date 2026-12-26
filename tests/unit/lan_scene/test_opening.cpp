// The film a LAN game opens on: its shots, its cuts, skipping it. No window.
#include "outland/game/lan/Opening.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <cmath>
#include <cstdlib>
#include <iostream>

using outland::game::lan::Opening;
using outland::world::terrain::TerrainHeight;

namespace {
void check(bool condition, const char* message) {
    if (!condition) {std::cerr << "FAIL: " << message << '\n'; std::exit(1);}
}
}

int main() {
    TerrainHeight::set_coastal_layout(true);
    constexpr float dt = 1.0F / 30;
    Opening film;
    check(!film.active() && film.cover() == 0 && !film.filming(), "off until started");
    film.advance(dt, true); film.skip();
    check(!film.active(), "and stays off");

    // All of it: black while the land comes in, five shots, the lettering in the last, back to the player.
    film.start();
    for (int i = 0; i < 60; ++i) film.advance(dt, false);
    check(film.filming() && film.cover() == 1 && film.shot() == 0 && film.time() == 0, "black until the land is there");
    float played = 0, lettering = 0, last_cover = 1;
    int cuts = 0, shot = 0;
    Camera3D camera{}, before{};
    bool rolling = false;
    while (film.active() && played < 120) {
        film.advance(dt, true);
        played += dt;
        check(std::isfinite(film.cover()) && film.cover() >= 0 && film.cover() <= 1, "a cover between none and black");
        if (film.active() && film.shot() != shot) {
            check(last_cover > .9F, "a cut is made in the black");
            shot = film.shot(); ++cuts; rolling = false;
        }
        last_cover = film.cover();
        if (film.letters() > 0) {lettering += dt; check(film.shot() == 4, "the lettering is over the sea");}
        if (!film.filming()) continue;
        film.aim(camera);
        const float land = std::max(TerrainHeight::sample(camera.position.x, camera.position.z), outland::world::layout::sea_level);
        check(camera.position.y > land + 12, "the drone clears the land and the sea");
        if (rolling) check(Vector3Distance(camera.position, before.position) < 65 * dt, "at a drone's pace");
        before = camera; rolling = film.time() > 0;
    }
    check(!film.active() && cuts == 4, "four cuts, then the game");
    check(played > Opening::length() && played < Opening::length() + 4, "about as long as its shots");
    check(lettering > 5, "time to read it");

    // Land that never comes doesn't hold the player for ever.
    film.start();
    for (played = 0; film.active() && played < 200; played += dt) film.advance(dt, false);
    check(!film.active() && played < Opening::length() + (Opening::shots().size() + 1) * Opening::patience + 2, "a slow phone still gets there");

    // Skipped: to black within a moment, then the game, from any point of it.
    for (const float at : {0.0F, .3F, 5.0F, 8.4F, 20.0F, 31.0F}) {
        film.seek(at);
        const float was = film.cover();
        film.skip();
        check(!film.skippable() && std::abs(film.cover() - was) < .01F, "no jump in the light");
        film.skip();
        for (played = 0; film.active() && played < 10; played += dt) film.advance(dt, true);
        check(!film.active() && played < 1.6F, "skipping takes about a second");
    }
    // A long frame (the one after loading) is not a jump.
    film.start(); film.advance(4, true); film.advance(4, true);
    check(film.shot() == 0 && film.time() < .2F, "a long frame counts as a short one");
    std::cout << "[PASS] LAN opening: " << Opening::length() << " s\n";
}
