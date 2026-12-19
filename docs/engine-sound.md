# Engine sound

The engines are real recordings (`assets/audio/engines`): a few seamless loops for each kind of
engine, from idle up the revs, played back by `game::vehicles::EngineSynth` pitched to the revs
and crossfaded from loop to loop as they climb. Everything riding on top (the turbo, the
supercharger, pops, the jake brake, the air brakes, the intake roar, the road and the tyres) is
synthesised, and so is the whole engine if the recordings are missing.

## Playback

The engines play from an audio callback (`VehicleAudio`): the sound device asks for each block
of samples as it needs it (1,024 at a time, about 46 ms), and the synth renders it then from
whatever the game last told it. A slow or stalled frame (scenery loading, a busy moment on a
phone) never starves it, so there are no dropouts or crackle. Inside each block the revs, the
throttle and the volume glide (in 1.5 ms steps, over a few tens of milliseconds) rather than
stepping once a frame, so the pitch sweeps smoothly through the gears and a passing car fades
smoothly in and out. Changing which car's engine you hear carries on from the last sample (no
click), and an engine stopping (getting out, pausing) fades over about 0.2 s instead of being cut.

## The recordings

| Engine | Loops | Vehicles |
|---|---|---|
| Four | `four_0` (idle) … `four_3` (racing car) | hatchback, wagon, sedan, side-by-side, the GT and anything with the racing engine |
| V8 | `v8_idle` or `v8_lope` (a lumpy cam: the muscle car, the big block), then `v8_high` | pickup truck, police cars, muscle car, any car with the big block or the supercharger |
| Diesel | `diesel_idle`, `diesel_high` | van, ambulance, flatbed, semi, bus |

- **Pitch.** The lowest loop plays at the engine's idle firing rate (held within 0.7 to 1.3 of its
  own: a big rig plays it slower and deeper, a V10 quicker), and from there the pitch climbs in
  step with the revs: a four at 6,000 rpm fires 200 times a second, and that is the note you hear.
  The recordings were made low in the revs (the four's top loop fires 76 times a second, about
  2,300 rpm). So above a loop's own rate it is not sped up: that raised its whole tone with it, a
  chipmunk's engine. Instead it is replayed a firing at a time (`EngineSynth`'s grains). Each
  recorded firing gets a smooth window two firings wide, read only a little faster (the 0.3 power
  of the step up, so it brightens a touch as the revs climb, as an engine does). The firings are
  started at the engine's own rate, on one clock for every loop, so two loops handing over fire
  together. Overlapping firings add up (or cancel) differently at different revs, so each loop's
  replayed level is held to the recording's own. Below its rate a loop simply plays slower.
  Before (until this change) the pitch rose only to the 0.75 power of the revs, and the loops were
  sped up as much as 2.8 times (4.3 for a V8): a four at the redline droned below 150 Hz, three
  quarters of the note it should be.
- **One loop at a time.** One loop leads at a time: the nearest
  to the pitch, held a little past the midpoint to the next (so revs hovering there don't flip
  it), handing over in 0.12 s (equal power). Two loops held together at one pitch drift in and
  out of step with each other (no recording is exactly at its rate, and their lengths differ),
  and the sum swells and hollows several times a second: it sounded choppy.
- **Louder with the revs.** The loops are levelled flat, so before the engine was as loud idling
  as at the redline. Now it rises about 6 dB from idle to the redline pulling (less off the
  throttle).
- **Load.** On the throttle it's louder and brighter; off it, duller and quieter, quieter still on
  the overrun. Sport exhausts and straight pipes let more of the top through.
- **Rev limiter.** Held at the redline it cuts out every third turn of the crank.
- **No fizz, no clicks.** Each loop also keeps a copy with the top filtered off, blended in as the
  loop plays faster (sped up, a recording's top folds back down as a harsh fizz); the throttle
  eases the level and tone up and down instead of stepping (opening up in 60 ms, dying back in
  100, so a tapped key swells and eases rather than switching the sound on and off); a new engine
  fades in over 20 ms.
- `tools/make_engine_loops.py` cuts the loops from the source recordings: it holds each stretch
  to a steady pitch, trims it to a whole number of firings, crossfades the seam (straight, not at
  equal power: the two sides are lined up, so at equal power the seam swelled 3 dB, a throb each
  time round the loop), evens out swells slower than a quarter second, closes the last few
  milliseconds onto the start, and levels it.
  The loops are 16-bit WAV (Vorbis trimmed the ends and clicked at the seam). The sources and
  their licences are in `assets/audio/engines/CREDITS.md`.

## The synthesis

Without the recordings, and for the effects on top, the synth follows what the engine is doing
exactly.

## How it sounds

- **The firings.** A four-stroke fires each cylinder once every two turns of the crank. The note's
  pitch is the firing rate: a four at 3,000 rpm fires 100 times a second, a V8 200.
- **The exhaust, modelled the way it works.** Each firing blows a smooth pulse of hot gas into the
  exhaust, as wide as the valve's blowdown (about a sixth of a turn of the crank), so the pulses
  narrow and the note brightens as the revs climb. The pulses run down the pipe, which rings at
  its own lengths: the header's reflection, and the tailpipe's open end sending the wave back
  inverted (each vehicle has its own pipe: 1.4 m on the side-by-side, 5 m up a rig's stacks).
  Then the muffler takes the edge off: a stock one a lot, a sport exhaust less, straight pipes
  hardly at all. What you hear from the tailpipe is the change in the flow, so idling is soft and
  deep and pulling hard is loud and sharp. Every firing is a little different from the last.
- **The intake** roars under load, breathing with the firings; the old version's constant hiss is
  gone (it carried half the sound above 2 kHz; now the weight is in the note).
- **Lope.** A cross-plane V8 fires its banks unevenly; the muscle car and the trucks burble.
- **Diesels clatter and knock**, loudest idling; **turbos** whistle as they spool and blow off when you lift; the
  **supercharged V8** whines.
- **Straight pipes** (and the racing engine) crackle and bang on the overrun.
- **The rev limiter** cuts firings when you hold it at the redline.
- **The big rigs' engine brake.** The semi and the flatbed have a compression-release brake: off
  the gas at speed it barks, each firing a hard sharp blast out of the stacks (louder than pulling,
  harder still on the brake pedal). The semi, the flatbed and the bus **sigh** as their air brakes
  set when they come to a stop.
- **The road** (`EngineSynth::road`):
  - **Tyre roar**: the tread slapping the tarmac (a band in the high hundreds of hertz, rising a
    little with speed) over the carcass's low drone and the body on its springs. It climbs faster
    than the speed (about 35 dB from 20 to 100 km/h) and wanders a few dB as the surface changes
    (patched, worn, new) instead of hissing on as one flat noise.
  - **Joints and patches** in the tarmac every 9 to 35 m, each felt twice: a low knock from the
    front wheels, then the back 2.6 m later.
  - **Wind**: little in town, a rush on the highway, gusting.
  - **Off the tarmac** (`Params::surface`, from how far off the road the player's wheels are,
    `VehicleRuntime::rough`): a lower, louder drone, and stones and grit flicked up by the tyres,
    a crackle thickening with speed.
  - **Tyre squeal** is a note, not a hiss: two tyres singing a little apart (1,120 Hz on a small
    car, 960 on a V8's wide rubber, 720 on a big rig's), each wavering and chattering as the rubber
    grips and lets go, over the scrub of the rubber. It swells in over about 30 ms and dies away
    over 80. On dirt there is no song, only the spray. It comes from sliding sideways (the further,
    the louder), the handbrake's locked wheels (louder the faster), stamping on the brake from
    over 40 km/h, and wheelspin pulling away in something big or on the boost.

## The gearbox

An automatic turns road speed and throttle into revs. It shifts up as the revs climb (later the
harder you push) and down as they fall; the revs dip through each change. Pulling away, the
converter slips, so the revs rise before the wheels catch up. The side-by-side has a belt (CVT):
its revs ride the throttle.

It shifts on the pedal held, not every blip of it: the throttle it goes by rises in about a third
of a second and falls back in nearly one, and after a change it stays in the gear for 0.9 s unless
the revs run into the limiter or fall below idle. It only changes up into a gear it would stay in.
(Before, a tapped key or a fluttering trigger sent it hunting up and down four times a second.)
An engine first heard already moving (getting into a rolling car, a car passing) starts in the gear
it would be in (`Gearbox::match`), not revving up from first.

## Each vehicle

| Vehicle | Engine | Gears |
|---|---|---|
| Hatchback, Familio | small four | 5 |
| Sedano | six | 5 |
| Tempesto | V8, a big lope | 4 |
| Mano GT | V10, revs to 8,500 | 6 |
| Pickup | V8 | 4 |
| Police cars | V8 | 5 |
| Ambulance | V8 diesel, turbo | 5 |
| Furgono | four-cylinder diesel, turbo | 5 |
| Platformo | six-cylinder diesel, turbo | 5 |
| Side-by-side | twin, belt drive | CVT |
| Big rig, bus | six-cylinder diesel, big turbo | 10, 6 |

The workshop changes it (`game::autos`): a tune sharpens it and revs higher; the big block and
the supercharger make it a V8; the turbo whistles; the racing engine revs 1,600 rpm further and
pops; bigger diesels pull deeper and spool harder. The sport exhaust is louder and deeper, straight
pipes louder still.

## In the game

`VehicleAudio` keeps two engine streams (22,050 Hz mono, fed 1,536 frames at a time): the
player's vehicle, and the nearest other vehicle on the move within 40 m (fading with distance;
its driver's throttle comes from its autopilot, its revs from its speed against its own top speed
with its fitted engine, as the player's are). The car already heard keeps that voice until
another is clearly nearer (under 70% of its distance, less 3 m), so two cars side by side don't
trade it back and forth with the note jumping between them. The recorded starter, ignition off, horn, doors
and parking brake still play over them. Tests: `tests/unit/vehicles/test_engine_synth.cpp`
(firing rates, loudness, the parts, the gearbox, no gear hunting, a steady level between loops, a
loop replayed at three times its rate sounding three times as high) and
`tests/integration/vehicles/test_vehicle_audio.cpp` (the streams).
