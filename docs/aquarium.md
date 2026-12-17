# Akvario de Suda Haveno and La Granda Forfluo

Status: **built** (Explore). An aquarium in Suda Haveno's upper town, run by the Horvat family. Its
tanks stand empty: the night the sea-water valve failed, every fish went down the pipe into the sea.
Find them round the island and bring them home.

Verdan (Esperanto) names, as players see them. The descriptions and prompts stay in English. The
lore and the names were asked for by the player; the names still need their sign-off (see
`wiki/Akvario-de-Suda-Haveno.md`, and `wiki/Canon-Register.md`, "Awaiting Approval").

| In the game | Meaning |
|---|---|
| **Akvario de Suda Haveno** (**AKVARIO** on the map) | the aquarium |
| **Granda Oceano**, **Haveno**, **Roka Bordo**, **Malferma Maro** | its four tanks: the great ocean, the harbour, the rocky shore, the open sea |
| **La Granda Forfluo** | "the great flush": the night the tanks drained |
| **Stefan, Ana and Nela Horvat** | the founder, his wife (the desk), their daughter (the fish) |
| **FIŜO: Tinuso** (on the map) | where a lost fish was seen |

## Where
- Suda Haveno's old harbour yard, the town block south-east of the square, on the sea side. That's
  where the old fish market hall stood. Fiŝmerkato moved down to the quay, and the empty hall
  became the aquarium. (The player said putting it in the old town was fine.)
- Its front faces the town's south edge street, with a plaza of setts down to the kerb. Domo ĉe la
  Maro, the house for sale, is across the street (`docs/garage.md`).

## The building
- 44 × 28 m, 7.5 m to the eaves.
- **Outside:** sea-blue render under a slate roof, a white plinth, and a raised front with the
  aquarium's roundel (a white fish over a wave). There's a glazed entrance under a canopy, a dark
  blue fascia with the name in pale letters, and big windows either side. Out back are the pump
  house and the sea-water pipe; the valve on it is the one that failed.
- **Inside it's dim**, with downlights and a lamp over each tank:
  - **Granda Oceano** across the back wall, a 32 m window, for the deep sea's big fish.
  - **Haveno** along the west wall and **Roka Bordo** along the east.
  - **Malferma Maro** in the middle of the hall, with glass all round.

  Each tank has sand, rocks and kelp, plus something on the bottom: a reef arch and an old boat's
  ribs in the big tank, a tyre, a lobster pot and a pile in the harbour's, an anchor in the open
  sea's. A plaque stands beside each.
- The ticket desk is right of the door, with a till and the gift shelf behind it. Benches face the
  big window.
- **It works like a real one:** fish swim in each tank, the small kinds in schools. The water is
  drawn over them, a little blue, and you can't walk into a tank: its glass is solid.

## The family
Three locals in everyday clothes, at their posts every day:
- **Ana Horvat** behind the desk. She greets you as you come in (once a visit), and the desk is
  where you talk to her (USE).
- **Stefan Horvat** by the big window.
- **Nela Horvat** by the harbour tank.

## La Granda Forfluo: the lost fish
**Talk to Ana at the desk** and she tells you what happened. From then on, your map shows where
each lost fish was seen: a FIŜO mark within 45 m of it in the harbours and off the rocks, 90 m out
at sea, and 160 m in the deep.

There are **22**, and a school counts as one:

| Tank | The lost fish | Where |
|---|---|---|
| Haveno | 2 schools of mackerel, 2 of herring, 3 of sardines, an eel | in the harbours, a few metres off something to stand on: Kajo de Suda (two), inside Suda Haveno's breakwater, the jetties at Lanĉejo Suda Haveno and Lanĉejo Roka, Porto Luma's fishers' quay and Boatejo Porto Luma's pontoons, the pier at Espera Strando |
| Roka Bordo | 2 sea bass, 2 bream, an octopus, a cod | round the stonework and the jetties: outside Suda Haveno's breakwater and round Suda Lumturo, the jetties at Lanĉejo Porto Luma and Lanĉejo Espera Strando, the pier at Espera Strando, the end of Boatejo Porto Luma's pontoons (Roka's own rocks are cliffs, too high to net from) |
| Malferma Maro | 2 barracuda, a monkfish | out on the open sea, 200 m or more off Suda Haveno, Porto Luma and Roka |
| Granda Oceano | a blue shark, 2 bluefin tuna, a swordfish, an ocean sunfish | far out in the deep: south, east, west, north past Espera Strando, and south-west |

- **Finding them:** within 160 m you see them circling just under the surface. Now and then one
  leaps clear, with rings on the water round them and the aquarium's yellow tag on one.
- **Netting them:** come up to one slowly and it's netted into your live well. Every harbour and
  shore fish is within reach of an edge you can stand on (the test checks it), so you can net it
  from the quay, pier, jetty or breakwater. Swimming or a boat barely moving works too.
  - The open sea's and the deep's are too big to net swimming: bring a boat (a rowing boat or
    dinghy from the Boatfarejo, `docs/boats.md`; a trailer helps, `docs/trailers.md`).
- **Bringing them home:** back at the desk, USE. Ana takes what's in the live well, and each goes
  back to swimming in its own tank. She thanks you with 300 kr for a small one, 900 for a big one
  and 2,500 for a deep-sea giant. Bringing the last one home pays a 10,000 kr bonus.
  - Ask her with nothing in the live well and she tells you how many are home, and where the
    nearest still-lost one was seen.
- **Saved** with the Explore wallet (the save's `AQUARIUM` line): whether she's told you, and each
  fish lost, in the live well or home.

## How it works (for the code)
- `include/outland/world/Aquarium.hpp` (`world::aquarium`) has the building:
  - where it stands, its size and its four tanks (`tanks`, in step with `generate_city_kit.py`
    `AQ_TANKS`);
  - `inside`, `in_tank`, `keep_out` (out of a tank, to its glass) and `water` (a tank's water as a
    world box);
  - the desk, and the family's posts.
- `include/outland/game/aquarium/Aquarium.hpp` (`game::aquarium`) has the rules:
  - the 22 lost fish (`lost`: species, tank, where, how you reach it, the family's hint);
  - `school`, the map circle (`seen_centre`, `seen_radius`), `net_reach`, `needs_boat` and
    `reward`;
  - `Hunt`: `start`, `net`, `deliver`, `home_in` (what to draw in a tank), `nearest_lost`, and the
    save line (`serialise` / `parse`: `v1 S 0c0h…`, one letter a fish).
- The model is `tools/generate_city_kit.py` `aquarium()` (`suda/aquarium.glb`). It has the
  tanks' frames, backdrops, sand, rocks and kelp; the game draws the water and the fish. It's placed
  by `VerdaWorldKit` `county_town` (Suda Haveno's harbour yard; it replaces the old hall, its
  pallets and its barrels), mirrored into `maps/verda_world.map`.
- Renderer:
  - the Horvats (`aquarium_family`), and Ana's greeting;
  - the keep-out from the tanks, the desk (in the motor trade section, beside the garages'
    keypads), and netting;
  - the tanks' fish and water and the lost fish (drawn after the garages' doors);
  - the map marks.
- `EconomyState::aquarium` holds the save line (`AQUARIUM` in `LootSave`).
- Dev: `OUTLAND_DEV_AQUARIUM="v1 S hhhh…"` starts from that save line, e.g. all 22 home to see
  the tanks full.
- Tests:
  - `tests/unit/aquarium/test_aquarium.cpp`: every tank and species, the circles, netting, carrying,
    bringing home, the pay and bonus, the save line, keep-out, and the desk;
  - `tests/integration/world/test_aquarium_map.cpp`: it's on the map with nothing else standing in
    it, and its tanks are clear of each other, the desk and the door. Every lost fish is in water
    deep enough, the deep's ≥ 400 m from land and the open sea's ≥ 120 m, the rest close in.

## Not done yet
- No sign lettering you can read; the fascia's letters are blocks, like Kajstrato's shops.
- No visitors (island life doesn't send anyone in), and no entry ticket. Children are free, as
  the lore has it; so is everyone, for now.
- The fish in the tanks don't dodge each other, and the big ones swim through the reef arch's
  rocks.
- The lost fish don't swim off or flee; they wait where they were seen.
- Nela doesn't feed the fish, and Stefan doesn't walk the hall.
