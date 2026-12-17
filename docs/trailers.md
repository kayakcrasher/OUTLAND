# Trailers and boat ramps

Status: **built** (Explore). Haul your boat (or a car) behind a pickup on a trailer of your own,
and put her in or take her out of the sea at a boat ramp in each coastal town. The islanders
tow their boats about too.

Verdan (Esperanto) names, as players see them. The descriptions and prompts under them stay in
English:

| In the game | Meaning |
|---|---|
| **Verda Rimorko** | the trailer ("Verda trailer") |
| **Lanĉejo** (Lanĉejo Suda Haveno, …) | a boat ramp ("launching place"); **LANĈEJO** on the map |

## The trailer
- A tandem-axle trailer with a steel deck, two carpeted bunks for a boat's keel, a winch post, and
  ramps stowed at the back for a car. It's 8.5 m long, coupler to tail.
- **3,500 kr at the Boatfarejo** (the Suda Haveno Boatejo's kiosk), alone or with a boat. You can
  have up to 4.
- It carries **one boat** (a rowing boat or a dinghy; the trawler is too big and stays in a slip)
  **or one car** up to 6.4 m long (anything but a big rig or a bus).
- **Towing it:** a pickup, a van, a flatbed, an estate, a sedan or a side-by-side has a tow ball.
  - Back up so the ball is at the trailer's coupler, lined up with it, stop, and press **HITCH**
    (J, or the round button on a touch screen). It follows behind, and folds no more than 80°.
  - **Stopped, press HITCH again to drop it.** It stands on its jack where you left it.
  - The HUD says what HITCH will do: HITCH THE TRAILER, DROP THE TRAILER, DRIVE UP ONTO THE
    TRAILER, LAUNCH THE BOAT or WINCH ONTO THE TRAILER.
- **A car onto it:** drive one of your cars up to the trailer's back (hitched or dropped), facing
  onto it, stop, and press HITCH. It's strapped down and you step off beside the trailer.
- **A car off it:** on foot beside the trailer, USE. It rolls off the back onto the ground (if
  there's room).
- What rides on a trailer is held on its deck. It isn't solid to its own tow. You can't get in it
  while it's strapped down.

## Buying a boat: in the water, or on a trailer
At the Boatfarejo, pick a rowing boat or a dinghy and you're asked how you'd like her:
- **In a slip here** (the boat's price): kept on the water, as before (`docs/storage.md`).
- **On a new Verda Rimorko** (the boat's price + 3,500 kr): she's left on her trailer just above
  the top of the nearest boat ramp (Lanĉejo Suda Haveno), the coupler toward the road. Back a
  pickup up to it and hitch it, then back her straight down the slipway.

The trawler only comes in a slip. **Verda Rimorko** is also its own row in the list (a trailer
alone, left in the same place).

## The boat ramps (Lanĉejoj)
A concrete slipway from the road down into the sea, 7 m wide, with a wooden jetty along one side
to walk down to the boat. A sign stands by the top.

| Ramp | Where | Road |
|---|---|---|
| **Lanĉejo Suda Haveno** | the shore just west of the quay | yes |
| **Lanĉejo Porto Luma** | the shore south of the fishers' quay | yes |
| **Lanĉejo Espera Strando** | down the beach west of the pier (a long, gentle one) | yes |
| **Lanĉejo Roka** | the shore under the town, down the hill | yes: **Vojo al Lanĉejo**, a 7 m gravel road off the trailer park's track, winding down the hill (10% most of the way, 17% at the steepest bend) |

Verda City is inland, so it has no ramp. Its new thing is the garage (`docs/garage.md`).

- **Launching:** back the trailer down the slipway (the trailer on the concrete), stop, and press
  HITCH. Your boat slides off into the water at the foot, her bow up the slipway. Drive up, walk
  down the jetty and USE to board her.
- **Winching her back on:** leave your empty trailer on the slipway. Bring the boat to the water
  off the foot, stop, and press HITCH. She's winched up onto the trailer and you step off beside
  it. Only your own boat goes on your trailer.
![Lanĉejo Suda Haveno: the dinghy at the foot, then winched up onto her Verda Rimorko](pics/ramp-winch.jpg)

- Driving on the slipway: vehicles ride its concrete (`VehicleSystem::bind_surface`), down into
  the water as far as you dare.

## The islanders' boat haulers
Four pickups, each towing a boat (two dinghies and two rowing boats) on a trailer. They drive the
roads between the ramps and pull up at each ramp's top for a while:
- Suda Haveno ↔ Porto Luma
- Espera Strando → Verda City → Suda Haveno
- Porto Luma ↔ Espera Strando
- Roka ↔ Verda City (down Vojo al Lanĉejo)

They drive like the big rigs (`game::freight`). Stopped, the cab door opens, so a pickup can be
taken, and its trailer comes along. Seen pulling up, the screen says "A pickup pulls up at
Lanĉejo … with a boat on its trailer".

## Saves
- A trailer is one more line among the economy save's car lines:
  `trailer cx cy cz ax ay az [definition x y z]` (its coupler and tandem, then what rides on it
  and where).
- On load, the car or boat of that kind standing at that point goes back on the trailer. A trailer
  left on one of your cars' ball is hitched again.
- Older builds skip these lines.
- The economy save now takes up to 40 car lines: 12 out, 20 stored, the trailers, and room.
- **Fixed on the way:** the save loader refused more than 16 car lines, though storage allows 32.
  A player with 17 or more cars and boats couldn't load their save. It now takes 40.

## How it works (for the code)
- `include/outland/game/towing/Towing.hpp` (`game::towing`):
  - the trailer's geometry, `trail` (the tandem following the ball, 80° at most) and `pose`;
  - `cargo_place`, the save line, and the `Towing` class: hitch or drop, load, unload, launch at a
    ramp, the trailer on a ramp.
- `VehicleSystem::carry` holds a vehicle exactly on a deck: kinematic, tilted, and its asset's
  collision off. `WorldCollision` and `vehicle_hit` skip a vehicle asset whose collision is off.
  `spawn_carried` makes one from the save without looking for room or water.
- `include/outland/world/BoatRamps.hpp` (`world::boat_ramps`):
  - the four ramps: where each stands, its length and drop, and whether a road reaches it;
  - its surface, `on` and `near`, the launch point off its foot, and `at` / `off_foot`.

  The numbers match `tools/generate_city_kit.py` `boat_ramp(length, drop)`. The slipways were laid
  along the ground's own slope and raised just clear of it (the test checks the ground never
  stands over the concrete).
- Models:
  - the trailer: `tools/generate_ranch_models.py` `trailer_tow` (`vehicles/runtime/trailer_tow.glb`);
  - the ramps: `civic/boat_ramp_<town>.glb`, placed by `VerdaWorldKit` `boat_ramps()` and mirrored
    into `maps/verda_world.map`.
- The haulers: `game::freight::Freight::add_haulers`.
  - `Rig::hauler` and `Rig::cargo` carry the boat, and their trailers hang on a ball
    (`Hitch::ball`).
  - The Renderer draws each boat on its trailer's bunks.
  - Their pickups are made at the start and taken away by `stop()`.
- Renderer, in the motor trade section:
  - the HITCH actions (`tow_action` and `tow_pressed` for the touch button);
  - the Boatfarejo's `MotorScreen::Delivery`, `sell_trailer` and `new_trailer`;
  - unloading on foot, and the save and load of trailers.
- Dev:
  - `OUTLAND_DEV_TRAILER=boat_dinghy` (or `empty`), with `OUTLAND_DEV_DRIVE=truck` and
    `OUTLAND_DEV_OWN=1`: a trailer hitched behind, a boat of your own on it.
  - `OUTLAND_DEV_BOAT_AT` now works while driving, and with `OUTLAND_DEV_OWN=1` the boat is yours.
- Tests:
  - `tests/unit/towing/test_towing.cpp`: the trail round a circle and a hairpin, the pose, the
    cargo's place, what fits, who tows, and the save line;
  - `tests/integration/world/test_garage_ramps.cpp`: the ramps.

## Not done yet
- The name **Vojo al Lanĉejo** awaits the player's sign-off.
- The trailer has no lights that work, and no brakes of its own.
- A boat can only come off at a ramp. Dropping her on dry land isn't allowed (she'd sit in the
  ground).
- The trawler has no trailer (too big for a pickup's). A big-rig boat transporter could come later.
- The haulers never actually launch their boats; they pull up and wait at the ramp's top.
- No coast guard yet (`docs/storage.md`).
