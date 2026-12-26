// The start-up screen's timing and the flight behind the menu (docs/title.md). No window needed.
#include "outland/game/HomeScreen.hpp"
#include "outland/game/title/Flight.hpp"
#include "outland/game/title/Splash.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace outland::game;

namespace {
void splash() {
    using title::Splash;
    Splash s;
    assert(!s.active() && !s.covers());
    s.start();
    assert(s.active() && s.covers() && s.white() == 1 && s.ink() == 0);   // white from the first frame
    float time = 0;
    // It stays its least time however fast the game loads, and never flickers on the way.
    float ink = 0;
    while (s.white() >= 1) {s.advance(.016F, true); time += .016F; assert(s.ink() >= ink); ink = s.ink(); assert(time < 5);}
    assert(time >= Splash::fade_in + Splash::least && time < Splash::fade_in + Splash::least + .1F);
    while (s.covers()) {s.advance(.016F, true); time += .016F; assert(time < 5);}
    assert(s.active() && s.black() > .99F);      // the menu comes up out of black
    while (s.active()) {s.advance(.016F, true); time += .016F; assert(time < 6);}
    assert(s.black() == 0 && s.white() == 0);
    // A menu that isn't ready is waited for, but not for ever.
    s.start();
    for (int i = 0; i < 60 * 6; ++i) s.advance(1 / 60.0F, false);
    assert(s.covers() && s.white() == 1);
    for (int i = 0; i < 60 * 5; ++i) s.advance(1 / 60.0F, false);
    assert(!s.active());
    // The long frame of loading counts as seen; no frame skips the fade.
    s.start();
    for (int i = 0; i < 40; ++i) s.advance(1 / 60.0F, false);
    s.advance(20, true);
    assert(s.covers() && s.white() == 1);
    s.advance(20, true);
    assert(s.covers());
    s.start(); s.advance(NAN, true); assert(s.covers());
}

void flight() {
    using title::Flight;
    const auto& shots = Flight::shots();
    assert(shots.size() >= 3);
    for (const auto& shot : shots) {
        assert(shot.seconds > 4 * Flight::fade && shot.hour >= 0 && shot.hour < 24);
        const float speed = Vector3Distance(shot.eye_from, shot.eye_to) / shot.seconds;
        assert(speed > 1 && speed < 14);           // a drift
        for (int i = 0; i <= 50; ++i) {
            const auto eye = Vector3Lerp(shot.eye_from, shot.eye_to, static_cast<float>(i) / 50);
            assert(eye.y > outland::world::terrain::TerrainHeight::sample(eye.x, eye.z) + 12);
        }
    }
    Flight f;
    assert(f.waiting() && f.cover() == 1);
    for (int i = 0; i < 60; ++i) f.advance(1 / 60.0F, false);
    assert(f.waiting());                           // nothing shows before it is there
    f.advance(1 / 60.0F, true);
    assert(!f.waiting());
    // All the way round: the cuts are in the dark, the camera never jumps in the light.
    std::vector<int> seen(shots.size());
    Camera3D last{}, now{};
    f.aim(last);
    for (int i = 0; i < 60 * 80; ++i) {
        const float before = f.cover();
        f.advance(1 / 60.0F, true);
        f.aim(now);
        ++seen[static_cast<std::size_t>(f.index())];
        if (Vector3Distance(now.position, last.position) > 1) assert(before > .98F && f.cover() > .98F);
        last = now;
    }
    for (const int frames : seen) assert(frames > 60);
    // A place that never finishes loading does not leave the menu dark.
    f.rewind();
    for (int i = 0; i < 60 * 9; ++i) f.advance(1 / 60.0F, false);
    assert(!f.waiting());
}

void menu() {
    // Every button on the screen and none over another, from a phone on its side to a wide desktop.
    for (const auto size : {Vector2{300, 600}, Vector2{590, 1280}, Vector2{1280, 400}, Vector2{844, 390}, Vector2{1280, 720}, Vector2{1024, 768}, Vector2{2400, 1080}}) {
        const int w = static_cast<int>(size.x), h = static_cast<int>(size.y);
        const auto check = [&](const std::vector<Rectangle>& all) {
            for (std::size_t i = 0; i < all.size(); ++i) {
                const auto& r = all[i];
                assert(r.x >= 0 && r.y >= 0 && r.x + r.width <= size.x && r.y + r.height <= size.y);
                for (std::size_t k = i + 1; k < all.size(); ++k) assert(!CheckCollisionRecs(r, all[k]));
            }
        };
        check({HomeScreen::mode_button(0, w, h), HomeScreen::mode_button(1, w, h), HomeScreen::mode_button(2, w, h), HomeScreen::mode_button(3, w, h),
               HomeScreen::difficulty_button(w, h), HomeScreen::settings_button(w, h)});
        std::vector<Rectangle> slots{HomeScreen::back_button(w, h), HomeScreen::settings_button(w, h)};
        for (int i = 0; i < HomeScreen::slot_count; ++i) {slots.push_back(HomeScreen::slot_button(i, w, h)); slots.push_back(HomeScreen::erase_button(i, w, h));}
        check(slots);
    }
}
}

int main() {
    splash();
    flight();
    menu();
    std::puts("title: ok");
}
