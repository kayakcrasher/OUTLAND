#include "outland/game/rigsound/Diesel.hpp"
#include "outland/game/vehicles/EngineSynth.hpp"
#include <cassert>
#include <cmath>
#include <vector>

int main() {
    using namespace outland::game;
    using namespace vehicles;
    const auto rig = engine_profile("semi");
    assert(rig.tractor && rig.cylinders == 6 && rig.gears == 10);
    assert(engine_profile("semi", 8, 1).tractor);
    for (auto id : {"truck", "flatbed", "van", "bus", "boat_trawler", "sedan"})
        assert(!engine_profile(id).tractor);
    Gearbox box;
    box.reset(rig);
    int gear = 1;
    for (int frame = 0; frame < 1500; ++frame) {
        const float rpm = box.update(1.F/60, std::min(1.F, frame/1200.F), 1, rig);
        assert(rpm >= rig.idle && rpm <= rig.redline*1.01F);
        if (gear != box.gear()) {
            assert(box.gear() == gear+1 && box.shifting());
            assert(rigsound::fueling(1, box.shifting()) < .2F);
            gear = box.gear();
        }
    }
    assert(gear == 10 && box.rpm() < 1800 && box.rpm() > 1600);
    assert(rigsound::fueling(.7F, box.shifting()) == .7F);
    box.match(.4F, 0, rig);
    assert(box.rpm() > 900 && box.rpm() < 1500);
    EngineSynth synth;
    synth.set_profile(rig);
    EngineLoop loop;
    loop.hz = 40;
    for (int i = 0; i < 22050; ++i)
        loop.pcm.push_back(.1F*std::sin(i*6.2831853F*loop.hz/22050));
    loop.prepare();
    synth.set_loops({&loop});
    std::vector<float> samples(22050);
    const auto drive = [&](float rpm, float brake, float speed) {
        synth.set({true, rpm, 0, speed, 0, 1, false, brake});
        synth.render(samples.data(), static_cast<int>(samples.size()));
        float peak = 0;
        for (float x : samples) {
            assert(std::isfinite(x) && std::abs(x) <= 1);
            peak = std::max(peak, std::abs(x));
        }
        assert(peak > .01F);
    };
    drive(1500, 0, 19);
    assert(synth.jake() < .01F);
    drive(1500, 1, 17);
    assert(synth.jake() > .9F);
    drive(790, 1, 5);
    assert(synth.jake() < .01F);
    drive(600, 1, 0);
    assert(synth.sighs() == 1);
}
