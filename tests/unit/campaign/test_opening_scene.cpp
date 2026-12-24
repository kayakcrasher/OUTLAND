// The opening scene's works: shots in order, an even camera, fades at both ends, and an end.
#include "outland/game/campaign/Campaign.hpp"
#include "outland/game/campaign/OpeningScene.hpp"
#include <cmath>
#include <iostream>
using namespace outland::game::campaign;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
}

int main() {
    ShotScene scene({{{0, 0, 0}, {0, 0, 1}, {10, 0, 0}, {10, 0, 1}, 4, "one", 45}, {{50, 5, 0}, {0, 0, 0}, {50, 5, 0}, {0, 0, 0}, 3, "two", 30}}, 21.0F);
    Camera3D camera{};
    camera.fovy = 70;
    scene.camera(camera);
    check(camera.position.x == 0 && camera.fovy == 45 && scene.black() == 1 && scene.hour() == 21.0F, "opens in the dark, at the first shot's start");
    float seconds = 0, last = 0;
    bool forward = true, steady = true;
    while (scene.shot() == 0 && scene.update(1 / 30.0F)) {
        seconds += 1 / 30.0F;
        if (scene.shot() > 0) break;
        scene.camera(camera);
        forward &= camera.position.x >= last;
        steady &= camera.position.x - last < .2F;
        last = camera.position.x;
    }
    check(forward && steady && std::abs(last - 10) < .1F && std::abs(seconds - 4) < .1F, "a smooth move, in its time");
    scene.camera(camera);
    check(scene.shot() == 1 && camera.position.x == 50 && camera.fovy == 30 && scene.black() == 0, "then a cut, in full light");
    while (scene.update(1 / 30.0F)) seconds += 1 / 30.0F;
    check(std::abs(seconds - 7) < .15F && scene.black() == 1, "over after both, in the dark");
    check(!scene.update(1), "and it stays over");
    scene.camera(camera);
    check(camera.position.x == 50, "with the camera still somewhere");

    ShotScene slow({{{}, {0, 0, 1}, {}, {0, 0, 1}, 1, "", 45}});
    check(slow.update(30) && slow.shot() == 0, "a long frame skips nothing");
    check(!ShotScene({}).update(.1F), "no shots: over at once");

#ifndef OUTLAND_INTRO_SCENE
    check(!opening_scene(), "no scene in this build: the opening as it was");
#endif
    SceneSetting setting;
    setting.ashore = {100, 5, 100};
    const auto trial = trial_scene(setting);
    check(trial && trial->update(.1F), "the trial scene plays");

    // The story picks up from the scene's black, without the words it covers.
    Story story;
    story.start(Stage::Arrival);
    story.after_scene();
    check(story.fade() == 1 && std::string(story.caption()).empty(), "still dark, nothing written");
    story.update(.1F);
    check(story.fade() < 1, "and coming round already");
    for (int i = 0; i < 40; ++i) story.update(.1F);
    check(story.fade() == 0 && story.stage() == Stage::Arrival && !story.objective().empty(), "awake on the quay");
    story.start(Stage::Arrival);
    check(!std::string(story.caption()).empty(), "with no scene, the words are back");

    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << "opening scene ok\n";
    return 0;
}
