# Norda Kvartalo and La Levita

Verda City's north side, built like a Chicago neighbourhood on downtown's grid. The world kit's
`north_quarter()` (`src/dev/VerdaWorldKit.cpp`) builds it into `maps/verda_world.map`. Its layout,
and the timetable of the trains, are in `world::north` (`include/outland/world/NorthQuarter.hpp`).
The models are written by `tools/generate_city_kit.py` (the "Norda Kvartalo" section) into
`assets/verda/city/north/`.

## The streets
- Downtown's avenues (x = ±87, ±171) carry on north past the grid's edge to two new 16 m streets at
  z = −252 and z = −336. Both cross the highway at grade.
- That makes two more rows of 68 m blocks, centred on z = −210 and z = −294.
  - The first row's two blocks beside the highway are left to the police station, the hospital and
    a radio station.
  - The other six blocks are the neighbourhood.
- Every block has an **alley** down its middle (6 m, east–west, at street level between the two
  sidewalk halves: `ground/alley_block_68.glb`). Behind the houses: wooden back porches, yards,
  trees and bins.
- The terrain is levelled under all of it (`layout::downtown_north_edge`).

## The buildings
Each block's two street fronts are built up in a row, the fronts on the lot line 4 m back from the
kerb. A row is one of five patterns:
- **Greystone three-flats** (7.8 m wide):
  - a flat on each of three floors over a raised garden level;
  - a limestone front (grey or buff) with a three-sided bay, and a stoop up to the door;
  - a deep pressed-metal cornice;
  - common-brick sides and back, with Chicago's stacked wooden back porches and a closed stair
    tower.
- **Brick walk-ups** (16 m, four storeys):
  - six windows a floor with stone sills and lintels, a band at each floor, a bracketed cornice;
  - a black steel fire escape across the front, with its drop ladder;
  - a timber water tank on a steel stand on the roof.
- **Walk-up variants:**
  - Some have a **corner store** on the ground floor, under a green sign: NUTRAĴOJ, BAKEJO,
    GAZETOJ · KAFO, or FRUKTOJ KAJ LEGOMOJ.
  - Some have a **mural** over the end wall facing the avenue. The *verda* mural shows green hills
    under a big sun, the sea and the green star. The *geometrio* mural is bold bands and circles.
- **Corner taverns** (two storeys):
  - neon in the windows and a blade sign out over the pavement;
  - a name board over the door: ĈE LA ANGULO, LA VENTO, TAVERNO STELO, LA RUĜA LAMPO, or LA LASTA
    TRAJNO.

Cars and the odd Verda Fulmo are parked at the kerbs.

**Every building can be entered** (`walk_in()` in the generator):
- a front door and a back door;
- a floor on every storey;
- switchback stairs up the +X wall, 0.2 m risers and 0.28 m treads, so you can climb to the top
  floor;
- a three-flat's door is up its stoop, its back door out onto the first floor's porch.

**Who uses them:**
- **Flats are homes:** Verda City's people live in them (the city's population grows by two for
  each new home).
- **In and out by the door:** each building's place marker stands 2.6 m inside, in line with its doorway. Island life makes a 3 m place round it and puts its door 2 m in front, on the threshold. Residents walk out through the doorway, never pressed against the front wall beside it.
- **Corner stores are shops**, with flats over them.
- **Taverns are pubs**, with the bar, stools and tables inside and a flat upstairs.

They are on the world kit's list of enterable buildings, so each gets a loot spot on its ground
floor.

## La Levita, the elevated railway
The line is a **loop round the whole city**, about **2.43 km** (`world::north::pieces`, `north::length()`).

**The route** (clockwise from the west side):
1. Up the west suburbs' street at x = −330, on **wide bents** whose posts stand on the verges
   either side, so the street stays open under it. **Okcidenta Parko** stands in the middle of
   the west suburbs' blocks; **Sudokcidenta** near the south end of the street.
2. Round a curve onto Norda Kvartalo's second-row alley (z = −294) and east over it, crossing the
   avenues and the highway on long spans: **Okcidento**, **Centro** and **Oriento** stations.
3. Round again and south down the east suburbs' street at x = 330: **Orienta Verda** and
   **Sudorienta**.
4. Round the south-east curve and west along z = 300, south of the suburbs and over the south
   highway: **Suda Oriento** and **Suda Okcidento**.
5. Round the last curve back onto the west street.

**How it's built:**
- **Deck:** 20 m pieces down the straights (`north/l_deck.glb`), 4.4 m pieces round the four
  curves (`north/l_deck_4.glb`).
- **Bents:** one every 16 m or so (`north/l_bent.glb`, wide ones `north/l_bent_wide.glb`). A bent
  goes up only where both its posts stand clear of every street the line runs over or crosses.
- **The ground:** where the line crosses open country, north and south, the ground under it is
  levelled (`north::corridor_outside`).
- **Under the line:** street lights, lamps, signals and trees are cleared from under the deck and
  round every station's stairs (`clear_under_line` in the world kit).
- **Stations:** nine (`north/l_station.glb`).
  - Each has side platforms under canopies with benches, and stairs down from each. A stair climbs to a
    landing beside its platform; the platform's railing opens onto the landing and is closed everywhere
    else, along the stair too. The landing is railed round. The walkway is the platform's outer lane,
    past the benches and the canopy posts.
  - A board over each platform names the station: "LA LEVITA · ĈIRKAŬ LA URBO" (round the city).
- **Under it:** cars and people pass freely, because collision meets its real shape
  (`WorldCollision::elevated`).

**The trains:**
- Four two-car trains (`north/l_car.glb`): two go round clockwise on one track, two
  anticlockwise on the other (`north::train(k, t)`).
- They stop at every station: 14 m/s top speed, 1.1 m/s², 14 s at each stop. A round takes about
  seven minutes (413 s).
- On each track the second train runs half a round behind the first; the anticlockwise pair is
  set a quarter round off the clockwise pair, so a train comes by about every three and a half
  minutes each way.
- Each car is drawn on its own stretch of the line (`north::car`), so the trains bend round the
  curves; positions wrap round the loop (`north::wrap`).

## Riding La Levita
Code: `game::transit::levita` (`Levita.hpp`), wired into the renderer; residents in
`LifeSimulation` (`Trip::Train`). Test: `outland_levita_tests`.

**The player:**
- Climb a station's stair to a platform. The prompt says when the next train comes that way
  ("the next clockwise train in 40 s"). Track 0's trains (clockwise) call at the platform on the
  right of the way the line runs, track 1's (anticlockwise) at the other.
- When a train stands at your platform: **E / USE - Board La Levita** (3 kr). You stand in the car
  at the place nearest where you stood, level with the platform, and are carried round with it.
  You can look about freely; you can't shoot from the train.
- A line at the foot of the screen says which way the train goes and the next station (or the one
  it stands at).
- **E / USE** at a station gets you off onto the platform beside your car, clear of the benches.
  Between stations it tells you the next stop.

**Residents** (island life):
- On a trip of 600 m or more across Verda City that they don't drive, a resident takes the train
  when there is a station within about 420 m of each end and the walks to and from the stations
  are shorter than three quarters of the trip.
- They walk to the stair of their station's platform (the way round that is shorter), wait on the
  platform for one to four minutes, ride (the time the trains take, with their stops), then walk on
  from the far station's stair. Re-planned while waiting or aboard, they ride on and walk from the
  far station to wherever their day goes next.
- A resident who walks to the station as a body goes up the stair and leaves the world; the
  renderer draws who waits on each platform and who rides each train (`train_riders()`), along with
  the city's other passengers: a platform fills up the longer since its last train, and empties
  when one calls. A platform's crowd is seeded from when a train last called
  (`levita::last_called()`, a fixed 2 s grid), so it holds still between trains; each resident keeps
  their own spot, clear of the benches.
- Each platform's name board sits on its back railing, short of the stair, with the name on both faces
  (read from across the tracks, from the trains and from the street).

## Tests
`outland_north_quarter_tests` checks:
- the line is one closed loop passing all four sides of the city;
- the timetable: each car keeps to its track, the trains stay on the line, never outrun it or
  jump (across the wrap too), and stand at all nine stations; a round takes 5 to 15 minutes;
- the map:
  - the new streets;
  - the three-flats, walk-ups, taverns and murals;
  - the deck the whole length of the line, and nine stations;
  - the avenues, highway, alleys, suburb streets and their cross streets open to cars and walkers
    under it;
  - at every station, both platforms: up the stair from the street, across the landing and along the platform, and no stepping off its side onto the stair.

`outland_levita_tests` checks the rides: a train calls at every platform within a round; boarding from the step-off point at every station and both tracks; the car's floor level with the platform; a ride from Centro to Oriento that moves smoothly, won't let you off between stations, and puts you on Oriento's platform where a body can stand; and a working day in which residents wait, ride and walk on from the far station.

`outland_world_kit_tests` walks into every building through its front door and up its stairs. The
road audits (`outland_road_audit_tests`, `outland_road_conflict_tests`) know the line spans the
streets.
