# Garaĝo Okcidenta: your own garage

Status: **built** (Explore). A big private garage for sale in Verda City, **100,000 kr**.

Verdan (Esperanto) names, as players see them. The descriptions and prompts under them stay in
English:

| In the game | Meaning |
|---|---|
| **Garaĝo Okcidenta** | "the west garage": the garage's name (needs the player's sign-off) |
| **GARAĜO 100 000 kr** / **VIA GARAĜO** | its map mark, for sale / once it's yours |

## Where
- On the empty block west of downtown: between the streets at z −168 and z −84, west of
  Okcidenta (x −252, z −128). The door faces the street to the south, with a concrete apron down
  to the kerb.
- The two litter bins that stood on the kerb where the apron meets it were taken off the map.

## What it is
- A steel-clad shed, 26 × 34 m outside, 9 m to the eaves. Inside it's about 25 × 33 m.
- **Big enough for the biggest thing on the island's roads:** a big rig and its 16 m trailer, nose
  to tail. Or a pickup with a boat on its trailer, plus a car or two beside it.
- One roller doorway, 12 m wide and 6.6 m high.
- Inside: painted bays, lamps under the trusses, a workbench and tool wall, shelving, a tyre rack
  and a fuel bowser.
- **The keypad** is on a post beside the door. USE there:
  - While it's for sale: **Buy Garaĝo Okcidenta** for 100,000 kr.
  - Once it's yours: a list of what's parked inside.

## Owning it
- **The door opens for you alone.** It rolls up as you come up the apron (on foot or driving), and
  stays up while anything stands in the doorway. It comes down when you leave. While it's down
  it's solid, so nobody else gets in.
- **What you park inside doesn't count toward the 12 out in the world** (`docs/storage.md`). Park
  as many as fit; they stay where you left them, saved like any parked car.
- **Repaired and filled up, free:** a car or boat of yours that's stopped inside is fixed and its
  tank filled every couple of seconds. ("Garaĝo Okcidenta: repaired and filled up" shows if
  you're at the wheel.)
- It's saved as a property (`garage_okcidenta` in the economy save's properties). It doesn't
  count as a home in the chapters' "homes bought".

![Driving up to Garaĝo Okcidenta with a dinghy on the trailer; the door rolls up](pics/garage-drive-in.jpg)

## How it works (for the code)
- `include/outland/world/HomeGarage.hpp` (`world::home_garage`): where it stands, its size,
  `inside`, `out_front` (where the door rises), the door and keypad points, and the price.
- Models: `tools/generate_city_kit.py` `home_garage()` and `home_garage_door()`
  (`civic/home_garage.glb`, `civic/home_garage_door.glb`). They're placed by `VerdaWorldKit`
  `home_garage()`, and their lines are mirrored into `maps/verda_world.map`.
- The door is its own asset on the map:
  - The world draw cache skips it. The Renderer draws it rolled up as far as it is (`home_door`).
  - Its `collision` is switched off when it's fully up (then `WorldCollision::invalidate_index`).
- Renderer, in the motor trade section:
  - `MotorScreen::HomeGarage` is the keypad.
  - `owned_out()` is the 12-out count that leaves out what's inside.
  - Also there: the door and the free service.
- Dev: `OUTLAND_DEV_HOME=1` makes it yours.
- Tests: `tests/integration/world/test_garage_ramps.cpp`. It checks:
  - it's on the map with its door, and nothing else stands on its plot;
  - a rig and its trailer fit nose to tail;
  - the doorway takes a rig;
  - the door blocks while down and the doorway is clear once it's up;
  - a rig and a pickup fit on the floor.

## Not done yet
- No sign text on the board over the door (a blank green board, like the kiosks).
- Only one garage, only in Verda City.
- Nobody else ever goes in; there's no break-in.
