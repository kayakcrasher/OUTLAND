# Boats and the water

Status: **step 2 (boats, water physics) built**. Step 1 (shore fishing) is in `docs/fishing.md`.
Step 3 (the fishing career) is planned in `docs/road-to-playable.md`.

The names below ("the boatyard", "Rowing boat", "Motor dinghy", "Fishing trawler") are plain
English placeholders. They need the player's sign-off, or Verdan names.

![The motor dinghy alongside the Suda quay, and the trawler leaving](pics/boats-first-look.jpg)

## Playing it
1. **Buy a boat.** Go to **the boatyard** on the Suda Haveno quay. It's a spot at the quay's edge,
   at x 164, a little west of the Fiŝmerkato. There's no desk model yet: the prompt
   "E - Buy a boat (the boatyard)" shows when you're there.

   | Boat | Price | What it's like |
   |---|---|---|
   | Rowing boat | 1,500 kr | Oars: slow (about 9 km/h) and quiet. Never runs dry. |
   | Motor dinghy | 6,500 kr | An outboard: about 34 km/h, quick and nimble across the harbour. |
   | Fishing trawler | 28,000 kr | A working boat: about 22 km/h, slow to turn, room on deck. |

   The boat is delivered to the free berth off the quay closest to the desk. There are six berths;
   when they're all full, take one of your boats out first.
2. **Board from the quay.** Stand at the edge above her and press **USE**. If a boat is moored
   right below the desk, USE boards her; step back from the edge to use the desk.
3. **Drive it like a car.** **W** is throttle, **S** is astern, **A/D** steer. A boat turns slowly at
   a standstill and better with way on.
4. **Get off with USE.** You step onto the quay or a jetty if one is close beside her. Otherwise
   you go over the side into the water.
5. **Fuel.** Motor boats use fuel 2.5 times faster than a car. Stop within 40 m of the boatyard and
   the yard fills the tank (at the car price). The rowing boat needs none.
6. **Aground?** In the shallows the hull grinds, slows down and stops. Back off with **S**. If she's
   stuck, **R** gives a tow into deeper water, like a car's recovery.

Your boats are saved with your cars and count toward the same limit of 12. They come back at the
berth or the spot where you left them.

## Swimming
The sea isn't a floor any more. Walk off a quay or a beach into deep water and you swim,
chest-deep at the surface ("Swimming - SPACE at a quay or a ladder to climb out").
- You swim at half walking speed. You can't jump, vault, fire a weapon or fish.
- To climb out, face a quay, a jetty or a ladder and press **SPACE/JUMP**. Any floor within 1.9 m
  ahead of you, up to 4.6 m above the water, is climbed onto. Swimming into a low quay or a beach also
  walks you out.
- Swimmers and boats can go out to 450 m past the shoreline (`WorldCollision::sea_reach`). Cars
  still can't drive into the sea.

## How it works (for the code)
- **`game::boats`** (`include/outland/game/boats/Boat.hpp`, `src/game/boats/Boat.cpp`) is the
  physics, with no raylib world. It handles:
  - a `Hull` (length, beam, draft, thrust, top speed, turn, steerage, squat);
  - a `Boat` state (speed, slip, turn rate, heave, pitch, roll, grinding, wake);
  - `step()`.

  The water is a probe at 7 points round the hull, giving depth and solid.
  - A wall or a pile makes her **struck**: she bounces off at -15% speed.
  - Water shallower than the draft makes her **grind**: drag up to 5×, only 0.6× astern so she can
    back off.
  - The swell is three sines. It drives heave, pitch and roll, plus squat at speed and a lean in
    turns.

  Tests are in `tests/unit/boats/test_boats.cpp`: open water, coasting, the trawler against the
  dinghy, steerage, beach grounding and backing off, quay and pile walls, NaN safety.
- **`VehicleSystem`** drives the boats among the other vehicles:
  - Any manifest row whose id starts `boat_` is a boat, and the wheel-radius column is its draft.
    `water_at()` probes sea depth from the terrain, plus `WorldCollision::boat_blocked` for quays,
    piles and other vehicles.
  - `spawn`, `fits` and `place` keep boats at sea level, on water deep enough for them.
  - Boats near the player never sleep.
  - `nearest()`, `enter()` and `exit()` know about boarding from above and stepping ashore.
- **Models** come from `tools/generate_boat_models.py` (homemade, vertex coloured), written to
  `assets/verda/vehicles/runtime/boat_*.glb`. Run it with `--check` in ctest
  (`outland_generated_boats`).
- **Wake**: `VehicleRenderer::draw_wakes()` draws a V of foam from the stern, the churn behind the
  screw and a bow wave.
- **Sound**: `EngineSynth` has profiles for the dinghy (a buzzy 2-cylinder outboard) and the trawler
  (a 6-cylinder diesel). The rowing boat is silent.
- The boatyard's spot and berths are in `world::layout` (`suda_boatyard`, `suda_berths`).

Dev hook: `OUTLAND_DEV_BOAT=boat_dinghy` (or `boat_rowing`, `boat_trawler`). Once the game is
up, it puts that boat at the first free berth with you at the helm.

## Not done yet
- The oars don't move, and the rower faces forward.
- The driver doesn't pitch and roll with the hull. The boat does, the seat doesn't.
- The only boatyard is at Suda Haveno, and it has no desk model or sign.
- No ladders are modelled yet: you climb out at any quay face low enough.
- Bots don't use boats, and nobody else is on the water yet.
- No damage from waves or weather; no sinking.
- Next is step 3: the fishing career (trawler nets, grounds offshore, the catch to the Freŝa
  supermarkets).
