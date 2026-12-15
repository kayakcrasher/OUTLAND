#include "outland/game/vehicles/VehicleAudio.hpp"
#include <algorithm>
#include <cmath>
#include <raymath.h>
namespace outland::game::vehicles {
VehicleAudio *VehicleAudio::live_ = nullptr;

// On the audio thread: the next block of a voice's engine, rendered from what the game last set.
void VehicleAudio::render(int index, void *buffer, unsigned int frames) {
    auto *out = static_cast<short *>(buffer);
    VehicleAudio *self = live_;
    if (!self) { std::fill(out, out + frames, short{0}); return; }
    auto &voice = self->voices_[static_cast<std::size_t>(index)];
    const std::lock_guard<std::mutex> hold(voice.lock);
    voice.synth.render(out, static_cast<int>(frames));
}

void VehicleAudio::initialize() {
    if (initialized_ || !IsAudioDeviceReady())
        return;
    initialized_ = true;
    const auto path = [](const char *name) {
        const std::string local = "assets/verda/vehicles/ggbot/audio/" + std::string(name);
        const std::string packaged = std::string(GetApplicationDirectory()) + local;
        return FileExists(packaged.c_str()) ? packaged : local;
    };
    const char *files[]{"Car_Engine_Start_Up.ogg", "Car_Engine_Turning_Off.ogg", "Car_Horn.ogg",
                        "Car_Door_Open.ogg",       "Car_Door_Close.ogg",         "Car_Parking_Brake.ogg"};
    for (std::size_t i = 0; i < sounds_.size(); ++i) {
        const auto source = path(files[i]);
        if (FileExists(source.c_str())) {
            sounds_[i] = LoadSound(source.c_str());
            if (sounds_[i].stream.buffer)
                SetSoundVolume(sounds_[i], .5F);
        }
    }
    // The engine recordings (mono, at the streams' rate).
    for (const char *name : {"four_0", "four_1", "four_2", "four_3", "v8_idle", "v8_lope", "v8_high", "diesel_idle", "diesel_high"}) {
        const std::string local = "assets/audio/engines/" + std::string(name) + ".wav";
        const std::string packaged = std::string(GetApplicationDirectory()) + local;
        const auto source = FileExists(packaged.c_str()) ? packaged : local;
        if (!FileExists(source.c_str()))
            continue;
        Wave wave = LoadWave(source.c_str());
        if (wave.data && wave.frameCount > 0) {
            WaveFormat(&wave, sample_rate, 32, 1);
            float *samples = LoadWaveSamples(wave);
            EngineLoop loop;
            loop.hz = engine_loop_hz(name);
            loop.pcm.assign(samples, samples + wave.frameCount);
            UnloadWaveSamples(samples);
            loop.prepare();
            loops_.emplace(name, std::move(loop));
        }
        UnloadWave(wave);
    }
    // The engines: one stream each, filled by the audio callback.
    live_ = this;
    SetAudioStreamBufferSizeDefault(chunk);
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        auto &voice = voices_[i];
        voice.stream = LoadAudioStream(sample_rate, 16, 1);
        if (voice.stream.buffer)
            SetAudioStreamCallback(voice.stream, i == 0 ? +[](void *b, unsigned int f) { render(0, b, f); }
                                                         : +[](void *b, unsigned int f) { render(1, b, f); });
    }
    SetAudioStreamBufferSizeDefault(0);
}
void VehicleAudio::play(std::size_t i) {
    if (sounds_[i].stream.buffer && !IsSoundPlaying(sounds_[i]))
        PlaySound(sounds_[i]);
}
void VehicleAudio::silence(Voice &voice) {
    if (!voice.playing || voice.stopping > 0)
        return;
    // The engine dies away (its level and the road's glide down), and the stream stops after.
    {
        const std::lock_guard<std::mutex> hold(voice.lock);
        EngineSynth::Params quiet;
        quiet.running = false;
        quiet.volume = 0;
        voice.synth.set(quiet);
    }
    voice.stopping = fade_out;
}
void VehicleAudio::halt(Voice &voice) {
    if (voice.playing && voice.stream.buffer)
        StopAudioStream(voice.stream);
    voice.playing = false;
    voice.stopping = 0;
}
void VehicleAudio::tick(Voice &voice, float dt) {
    if (voice.stopping <= 0)
        return;
    voice.stopping -= dt;
    if (voice.stopping <= 0)
        halt(voice);
}
void VehicleAudio::stop() {
    for (auto &voice : voices_)
        silence(voice);
    for (auto sound : sounds_)
        if (sound.stream.buffer)
            StopSound(sound);
    door_timer_ = 0;
}
VehicleAudio::~VehicleAudio() {
    for (auto &voice : voices_)
        halt(voice);
    for (auto sound : sounds_)
        if (sound.stream.buffer)
            StopSound(sound);
    for (auto &voice : voices_)
        if (voice.stream.buffer)
            UnloadAudioStream(voice.stream);
    if (live_ == this)
        live_ = nullptr;
    for (auto sound : sounds_)
        if (sound.stream.buffer)
            UnloadSound(sound);
}
bool VehicleAudio::tune(Voice &voice, const world::WorldAsset &a) {
    const int engine = a.vehicle.mods[1], exhaust = a.vehicle.mods[7];
    const auto key = a.vehicle.definition + ' ' + std::to_string(engine) + ' ' + std::to_string(exhaust);
    if (voice.vehicle == a.id && voice.profile == key)
        return false;
    const bool same = voice.vehicle == a.id;
    voice.vehicle = a.id;
    voice.profile = key;
    std::vector<const EngineLoop *> loops;
    for (const auto name : engine_loops(a.vehicle.definition, engine, exhaust)) {
        const auto found = loops_.find(name);
        loops.push_back(found == loops_.end() ? nullptr : &found->second);
    }
    // All of them or none: a gap in the revs would be worse than the synthesised engine.
    if (std::find(loops.begin(), loops.end(), nullptr) != loops.end())
        loops.clear();
    const std::lock_guard<std::mutex> hold(voice.lock);
    voice.synth.set_profile(engine_profile(a.vehicle.definition, engine, exhaust));
    voice.synth.set_loops(loops);
    return !same;
}
void VehicleAudio::feed(Voice &voice, const EngineSynth::Params &params, float level) {
    if (!voice.stream.buffer)
        return;
    // What the engine is doing; the callback renders it (its level glides there, never stepping).
    EngineSynth::Params p = params;
    p.volume = std::clamp(level, 0.0F, 1.0F);
    {
        const std::lock_guard<std::mutex> hold(voice.lock);
        if (!voice.playing)
            voice.synth.quiet();
        voice.synth.set(p);
    }
    voice.stopping = 0;   // (back on before its fade finished: it carries on)
    if (!voice.playing) {
        SetAudioStreamVolume(voice.stream, 1);
        PlayAudioStream(voice.stream);
        voice.playing = true;
    }
}
void VehicleAudio::update(const VehicleSystem &system, const world::VerdaRegion &region, float dt,
                          bool paused, float volume, const Vector3 *listener) {
    initialize();
    if (!initialized_)
        return;
    volume = std::clamp(volume, 0.0F, 1.0F);
    if (volume != volume_) {
        volume_ = volume;
        for (auto sound : sounds_)
            if (sound.stream.buffer)
                SetSoundVolume(sound, .5F * volume_);
    }
    for (auto &voice : voices_)
        tick(voice, dt);
    if (paused) {
        stop();
        return;
    }
    const auto *v = system.driver();
    const auto *a = v ? system.asset(region, v->id) : nullptr;
    const auto *d = a ? system.definition(*a) : nullptr;
    const bool running = a && d && a->vehicle.engine > 0 && !a->vehicle.destroyed;
    if (system.events().started)
        play(0);
    if (system.events().stopped)
        play(1);
    if (system.events().door) {
        play(3);
        door_timer_ = .35F;
    }
    if (door_timer_ > 0) {
        door_timer_ -= dt;
        if (door_timer_ <= 0)
            play(4);
    }
    // The player's engine: the gearbox follows the road speed and the throttle; the synth the revs.
    auto &mine = voices_[0];
    if (running) {
        const bool fresh = tune(mine, *a);
        const auto &input = system.driver_input();
        const float top = std::max(1.0F, d->top_speed * a->vehicle.top);
        const float speed = v->speed / top;
        // Gas is the pedal pushing the way it is going (or pulling away); the other way is the brake.
        const float gas = std::abs(v->speed) < .5F || (input.throttle > 0) == (v->speed > 0) ? std::abs(input.throttle) : 0.0F;
        // (Getting into something already rolling: it is in the gear it would be in, not first.)
        if (fresh)
            mine.box.match(std::abs(speed), gas, mine.synth.profile());
        const float rpm = mine.box.update(dt, std::abs(speed), gas, mine.synth.profile());
        EngineSynth::Params p;
        p.running = true;
        p.rpm = rpm;
        p.load = input.boost ? 1.0F : gas;
        p.speed = v->speed;
        p.limiter = gas > .5F && rpm >= mine.synth.profile().redline * .985F;
        // The pedal the other way is the brake (a rig's engine brake bites harder with it).
        p.brake = gas <= 0 && std::abs(v->speed) > .5F && input.throttle != 0 ? std::abs(input.throttle) : input.brake ? 1.0F : 0.0F;
        // Tyres: sliding sideways (harder the further it slides), the handbrake's locked wheels (louder
        // the faster), stamping on the brake from speed, wheelspin pulling away in something big or
        // on the boost.
        const float moving = std::abs(v->speed);
        float squeal = std::clamp((std::abs(v->slip) - 1.0F) / 3.5F, 0.0F, 1.0F);
        if (input.brake && moving > 3) squeal = std::max(squeal, std::min(.85F, .3F + moving / 25));
        if (p.brake > .8F && moving > 12) squeal = std::max(squeal, std::min(.4F, (moving - 12) / 30));
        if (gas > .95F && std::abs(speed) < .06F && moving > .3F && (mine.synth.profile().cylinders >= 8 || input.boost)) squeal = std::max(squeal, .5F);
        p.squeal = squeal;
        p.surface = v->rough;
        feed(mine, p, .65F * volume_);
        if (system.events().horn)
            play(2);
        if (system.events().parking && !parking_)
            play(5);
        parking_ = system.events().parking;
    } else {
        silence(mine);
        if (!mine.playing) mine.vehicle.clear();
        parking_ = false;
    }
    // The nearest other vehicle on the move, within earshot. The one already heard keeps the voice
    // until another is clearly nearer: two cars side by side would otherwise trade it back and
    // forth, the engine note jumping between them every few frames.
    auto &passing = voices_[1];
    const Vector3 ears = listener ? *listener : a ? a->position : Vector3{};
    const VehicleRuntime *near = nullptr, *held = nullptr;
    const world::WorldAsset *near_asset = nullptr, *held_asset = nullptr;
    float best = hearing, held_distance = hearing;
    if (listener || a)
        for (const auto &other : system.vehicles()) {
            if (v && other.id == v->id) continue;
            if (std::abs(other.speed) < .5F && !system.autopiloted(other.id)) continue;
            const auto *oa = system.asset(region, other.id);
            if (!oa || !oa->vehicle.enabled || oa->vehicle.destroyed || oa->vehicle.engine <= 0) continue;
            const float distance = Vector3Distance(oa->position, ears);
            if (distance < best) { best = distance; near = &other; near_asset = oa; }
            if (passing.playing && oa->id == passing.vehicle && distance < hearing) { held = &other; held_asset = oa; held_distance = distance; }
        }
    if (held && near != held && best > held_distance * passing_switch - passing_margin) {
        near = held;
        near_asset = held_asset;
        best = held_distance;
    }
    const auto *nd = near_asset ? system.definition(*near_asset) : nullptr;
    if (near && nd) {
        const bool fresh = tune(passing, *near_asset);
        const auto *input = system.autopilot(near->id);
        const float gas = input ? std::clamp(input->throttle, 0.0F, 1.0F) : .3F;
        // (Its top speed with its own engine fitted, as the player's: tuned, it revs lower at the same speed.)
        const float share = std::abs(near->speed) / std::max(1.0F, nd->top_speed * near_asset->vehicle.top);
        if (fresh)
            passing.box.match(share, gas, passing.synth.profile());
        const float rpm = passing.box.update(dt, share, gas, passing.synth.profile());
        EngineSynth::Params p;
        p.running = true;
        p.rpm = rpm;
        p.load = gas;
        p.speed = near->speed;
        p.brake = input && input->throttle < 0 ? std::min(1.0F, -input->throttle) : 0.0F;
        p.squeal = std::clamp((std::abs(near->slip) - 1.5F) / 3.0F, 0.0F, 1.0F);
        const float fade = 1 - best / hearing;
        feed(passing, p, .55F * fade * fade * volume_);
    } else {
        silence(passing);
        if (!passing.playing) passing.vehicle.clear();
    }
}
} // namespace outland::game::vehicles
