# Fora Haveno (Far Harbour)

A six-block harbour town at the far end of the north-west highlands, asked for by the maintainer on
2026-12-23: a proper harbour and lighthouse, our own assets only, reached only by dirt road, the town
itself paved.

Status: **implemented**, behind `OUTLAND_FORA_HAVENO` (ON; needs `OUTLAND_HIGHLANDS`).

## What is there

- **The way in**: *Haveno vojo*, 220 m of dirt off the *Okcidenta Kabo* track (which leaves *Kabovojo*).
  It is the only road to the town. A board at the turning says FORA HAVENO; another stands at the
  town's edge. From the capital it is about 6 km.
- **Six blocks** on two levels, three streets by four, paved, with pavements and our port lamps. The
  quay street is 3 m over the sea, the upper town 2.6 m above it.
- **The harbour**: a 196 m granite quay with bollards, ladders, a water stair, a hand crane and net
  racks; three trawlers and two pairs of rowing boats; the fish market; a timber jetty; water 5 to 7 m
  deep; a mole that runs 84 m out and 71 m across the mouth.
- **The water stair**: down to a timber landing stage, where a rowing boat lies that anyone may take.
  From its head another stage runs level across to the towboat's bow, with steps down onto her deck.
- **The lighthouse** at the mole's head, 28 m tall. Its door is open: 97 steps wind up to the watch
  room, whose door opens on the railed gallery. After dark two beams turn over the sea (a flash every
  eight seconds, seen from 3 km). By day its outline shows from about 1 km.
- **The family trade**: one family, six people in two neighbouring homes, runs the tackle shop on the
  quay street, the boat repair shed at the quay's west end (a boat on the cradle; walk in from the sea
  or the street side; it trades as a boat repair shop) and the towboat moored beside it. Nobody else
  works there. All three carry their name.
- **The lighthouse keepers**: a family of four in a cottage on its own yard off the mole. Three share
  the light: evening watch 16:00 to midnight, night watch to 07:00, upkeep by day. The fourth is retired.
- **The square**: an anchor, benches and flowers, and steps up to the Baptist chapel.
- **Four terraces** on the quay street (four shops, a pub, flats), a general store, a mechanic, and
  fifteen houses up the hill. About 80 people live there.
- **Where a new game starts** ([the campaign](campaign.md)): the player comes round on the quay, saved
  by the towboat. Her **skipper** stands by her berth day and night, and lends them the cream farmhouse
  in the first row up the hill, which nobody lives in (`fora_lodging`: one furnished room, a pickup
  beside it). The skipper is one more figure, not a resident, and has no name yet.

## Assets

Made for the town by `tools/fora_haveno_models.py` (standard library only; every texture is drawn in
code; run with `--check` to compare), in `assets/fora-haveno/`: `harbour_apron`, `mole`,
`fora_lighthouse`, `placo_apron`, `front_apron`, `harbour_row_d`,
`boat_shed`, `towboat`, `keepers_house`.

Everything else comes from OUTLAND's own generators: `assets/verda/city/`, `assets/street-furniture/`
and `assets/sidewalks/`. The unit test fails if a model from any other folder is used. The people and
the parked cars are the game's shared ones; the characters are still downloaded models.

## Files

- `include/outland/world/fora_haveno/Town.hpp`: the plan, the streets and the ground under them
- `src/world/fora_haveno/ForaHaveno.cpp`: puts everything in place when the map loads
- `src/world/fora_haveno/Light.cpp`: the lamp, its beams and the far outline
- `src/game/fora_haveno/Families.cpp`: the two families, their work and the keepers' watches; the empty house's listing
- `tests/unit/fora_haveno/test_fora_haveno.cpp`

## Shared files changed

- `CMakeLists.txt`: one block. The option is defined for every target, because the highlands' list of
  roads is a header that all of them must see alike.
- `highlands/Tracks.hpp`, `Courses.inc`: Haveno vojo, the seventh road
- `Highlands.cpp`: no trees or rocks where the town stands
- `TerrainHeight.cpp`, `TerrainWorld.cpp`, `TerrainChunk.cpp`: the town's ground, drawn finely, green
- `LifePopulation.cpp`: the town's homes belong to the town, not to Sovaĝejo; its people are shared out
  evenly, one to three to a home
- `Economy.cpp`: each harbour has its own chandlery (there was one for the island, the westernmost)
- `Signage.cpp`: the board at the turning. In both harbours the fish market is signed FIŜMERKATO, on its
  beam on either side, and the tackle shop FIŜKAPTILOJ (this part is not behind the option)
- `Renderer.cpp`: installs the town and draws its light; moors the rowing boat; no contraband comes ashore
  at its jetty, and no gang robberies or drive-bys are called in there
- `Mafio.cpp`: no gang has a crew in the town, so it is nobody's turf
- `LifeTypes`: the lighthouse as a place; lighthouse keeper, boat mechanic, towboat hand as work
- `LifeSimulation.cpp`, `NavGrid.cpp`: people stand and find their way on top of the quay and mole
  (they were put on the sea bed under them)

`maps/` is not touched.

## Names

*Fora Haveno* is the maintainer's "Far Harbor" in Esperanto, like *Suda Haveno*. *Haveno vojo* is a
working name. The town's own page is
`wiki/Fora-Haveno.md`. The two families' names are left open there, so the game draws them as it does
everyone's; none is fixed.

## Test

```sh
cmake -S . -B build/dev -DOUTLAND_DEV_TOOLS=ON
cmake --build build/dev -j2 --target outland_fora_haveno_tests
ctest --test-dir build/dev -R fora_haveno --output-on-failure
```

To start there: `OUTLAND_DEV_SPAWN="-2627.7,-2534.7,25" OUTLAND_DEV_STORY=skip` with a dev-tools build.

## Known limitations

- The terraces, like Suda Haveno's, are fronts only: shops trade at the door.
- Not tried on a phone.
- The towboat comes out only for players in trouble at sea (docs/towboat.md); nobody is seen aboard her.
- The mole's and quay's models are drawn from up to about 320 m, like everything else; further off
  only the lighthouse's and the mole's outlines show.
