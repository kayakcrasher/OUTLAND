# Highways

Verda's towns are joined by proper divided highways (`world/Highways.hpp`). The ring road circles
the island at 1,500 m. Two highways cross the island and run right through Verda City as its main
avenues:

| Highway | From | To |
|---|---|---|
| north–south | Espera's south edge street at its x = 40 street (40, −1680), easing across to x = 0 north of the ring's roundabout (BUG-014), then straight down x = 0 through downtown | Suda Haveno's north edge street (300, 1680) |
| east–west | Porto Luma's grid (1624, −440) | Roka's grid (−1624, 410), straight through Verda City on z = 0 |

## Through Verda City: the east–west boulevard

The east–west highway is Verda City's main avenue from one side of the city to the other: from the
east suburbs' edge, across downtown (crossing the north–south boulevard at the city's centre), to the
west suburbs' edge. Just outside each edge it curves away to Porto Luma and Roka.

- **Width.** In the city it is 16 m, the avenue it replaced (`boulevard_width`): two lanes each way
  with a planted median, and pavements instead of gravel verges. It widens to the full 18.8 m over
  the 60 m after it leaves the city.
- **The median.** Planted, like the north–south boulevard: a kerb, a lawn and hedges, with plane trees
  and double street lamps between the crossings downtown. Every street crosses it with an opening in
  the median.
- **The stadium.** Verda City's ballpark ground moved south to (606, 76), clear of the curve east
  out of the city.

## Through downtown: the boulevard

Downtown, the north–south highway is Verda City's main avenue: a planted boulevard. Every
downtown street crosses it at grade with signals; the highway opens its median and lays a plain
apron at each crossing.

- **The median:** instead of Jersey barriers, a stone kerb and a lawn with clipped hedges and red
  and yellow flower beds. Plane trees and double street lamps stand down it between the crossings,
  with more trees on the verges. Collision is the same as the barrier, so cars can't cross it.
- **The gateways:** a steel sign gantry spans the highway at each end of the grid
  (`civic/highway_gantry.glb`).
  - A car arriving from either direction reads a green board: BONVENON AL VERDA / CENTRO.
  - A car leaving reads the next town: ESPERA 1,5 km to the north, SUDA HAVENO 1,6 km to the south.
- **Parliament** faces the boulevard from the open block south of the grid, its lawn and steps
  toward the highway.

## The ring's interchanges: the autobahn never stops

The ring road is Verda's autobahn: it never stops, like a giant roundabout itself. Where the two
highways cross it (four times) there is an interchange (`highways::interchanges()`), numbered
clockwise from the north: **1 Espera, 2 Porto Luma, 3 Suda Haveno, 4 Roka**.

- **The bridge.** The ring rides over the crossing on a 100 m bridge (`deck_half` 50), 7.5 m up
  (`overpass_rise`): a concrete deck under the roadway, parapets along both edges, an abutment
  at each end holding back the embankment, and two piers on the island below. The ring climbs to
  it and down again at 7%.
- **The roundabout.** Under the bridge, at the crossing highway's level, a roundabout 40 m across
  its lane (`roundabout_radius`, an 8 m lane), anticlockwise on the map: traffic keeps right and
  turns right into it and out of it. Inside the lane, a 4 m cobbled truck apron (`island_apron`),
  then the island: a low, mountable kerb round the land's own grass - a car cutting the corner or a rig's trailer
  rolls over them instead of hitting a wall. The bridge's two piers on the island (`pier_along`, 20 m
  either side of the crossing) are solid. The crossing highway runs
  into it from both sides, narrowing over its last 50 m to the entry and exit lanes.
- **Slip roads.** Four per interchange, one way (`RoadType::Ramp`): each carriageway's exit leaves
  the ring 172 m before the crossing (joined to the ring 16 m further back, in a long shallow line
  from its centre to the slow lane, so traffic following it never swings at the median), tapers
  off the outer lane, and runs beside the ring 22 m
  out, below its embankment (a retaining wall between them), into the roundabout; the entry runs
  back up beside it onto the ring 172 m beyond. Forward traffic (the way the ring's points run)
  is inside the ring, the other way outside.
- **Level ground.** The roundabout sits on a level pad at the crossing highway's height (raised
  where a town's levelled ground is close beyond, so the highway can reach it within the grade);
  the slip roads have roadbeds of their own, at the ring's height while they run beside its
  roadbed (so the two are one level where they meet - no step at the ring's verge), then down
  to the pad on a smooth vertical curve (easing out of the ring's grade, easing into the pad's
  level at its edge: no crease at either end). The roadbed's height anywhere is the slip road's
  height at the nearest point along it (not the end of the piece before, which held the land
  level to each joint for a road's width and climbed the slope in 40 cm steps). Beside a slip
  road's roadbed the land comes back in an even bank (2.5 across for 1 up or down, up to
  `slip_bank` 24 m wide), never a sheer cut or a drop at its edge.
- **Drawn smooth.** Each slip road piece is mitred to the pieces before and after it (square to
  the bend at every joint: no wedge of grass, no overlap), with white edge lines and a 1.5 m
  gravel shoulder each side on the level roadbed. Near the highways and interchanges the land is
  drawn on a 2 m grid (`TerrainWorld::kRoadResolution`, 64 cells to a 128 m chunk, within 45 m
  of a highway, a slip road, a roundabout or a rest area; elsewhere the usual 5 m), so the land's
  triangles follow the roadbed's edge instead of cutting up over the asphalt.
- **Solid concrete, no grass on it.** The bank between the climbing ring and each slip road is
  faced in concrete from the ring's verge to the slip road's shoulder, cast in 4 m panels with a
  coping along the top. Under each end of the bridge the embankment's end is slope-paved in
  concrete, and wing walls carry the abutment's face out to the slip roads. All of it follows the
  land as drawn (the highest corner of each 2 m cell: at the foot of a steep bank the drawn
  triangles stand well above the true height), so no grass shows through, and no grass tufts grow
  on it (`highways::paved_ground`). The concrete, kerbs and white lines are drawn untextured:
  raylib's `rlSetTexture(0)` keeps the last texture (the asphalt), which had made them dark brown,
  so `HighwayRender.cpp` sets the plain white texture instead (`plain_or`).
- **Recorded whole.** A bridge with its banks is about 92,000 vertices, more than one usual recording
  (`GeometryRecorder::capacity`, 65,536). rlgl empties a full batch and starts again without saying so,
  so all four bridges were once kept as their last third: no road, slab or parapets over half the
  roundabout. A marker at the start of each recording now shows that it happened, and the drawing is
  recorded again in a bigger batch (up to `most`). A drawing too big even for that is logged.
- **No grass where a car goes.** Where a slip road tapers into or out of the ring, the gore
  between its edge and the ring's verge is paved (`highways::gore_at`, while the gap is under
  `gore_gap`, 7 m), so the merge is one sheet of asphalt. Grass tufts keep off every carriageway,
  a highway's gravel verge, a slip road's shoulders, a gore, a roundabout's lane and its truck
  apron, and a drive-in's apron (`highways::paved_ground`, `Network::on_apron`).
- **One surface in a merge.** Past the gore, where a slip road's piece runs onto the ring itself
  (the merge and the diverge, the stretch traffic follows along the ring), the slip road's
  asphalt and edge lines stop at the ring's paved edge and its shoulder at the ring's verge
  (`ring_edge` in `HighwayRender.cpp`): the two roadbeds are triangulated differently over the
  levee, so drawn on top of each other they crossed and showed in blotches.
- **Solid from afar.** Road surfaces (roads, slip roads, gores, aprons) are drawn with a tiny
  depth bias that grows with distance, as the depth buffer's precision does
  (`render::shading_surface_begin`), so the land never flickers through the asphalt on a distant
  road or an interchange seen from above - on phones too, whose depth buffers are coarser.
  The scene's depth buffer is 24 bits on desktop too; see [roads over the land](road-surfaces.md)
  for how the land is kept under every road, the towns' streets and the tracks included.
- **Guardrails.** Wherever the land falls away more than 1.4 m beside a highway or a slip road
  (the embankments up to the ring's bridges, a slip road built up over a dip), a steel guardrail
  on wooden posts stands out on the verge (`Network::rails`; drawn with the road, and solid for
  vehicles like the median barrier). None on a bridge (it has parapets), across a junction, where
  another road joins or runs alongside (a slip road's taper off the ring), round a roundabout, or
  through a town.
- **On the deck.** Cars on the ring (and people on foot) ride the deck (`highways::deck`); cars
  on the roundabout beneath drive under it. Barriers and parapets count only at their own level,
  and nothing standing on the ground under a deck is in the way of a car up on it.
- **Moved for them.** Suda Haveno's ballpark moved to (50, 1655), clear of the slip roads; each
  ballpark's plot is kept free from the start of the world build.

Tests: `tests/integration/world/test_interchanges.cpp` (the layout, the deck and the pad, routes
through the roundabout the right way round and on and off the ring by the slip roads, one-way
roads only their way, and a car driving over each bridge both ways);
`tests/integration/world/test_route_drive.cpp` (a big rig driven along every slip road on and
off, straight across each roundabout both ways, and through La Ringo's lots, steering by the road
graph like traffic does: nowhere does it get stuck, drop off a ledge or fail to get through;
`OUTLAND_DRIVE_ALL=1` adds a car and the way from the capital to every town; `OUTLAND_DRIVE_LOG=1`
prints every bump, `OUTLAND_DRIVE_WHY=1` what it hit); `tests/integration/world/test_road_conflicts.cpp`
(nothing standing on a carriageway, no slip road, roundabout or divided highway crossed with no
junction, and nothing within 60 m of a road hanging over the land or sunk into it).

Street lamps along the roads stand only on level ground (not on the bank beside a slip road),
and the few rows of lamps placed by hand (Roka's truck yard, the trailer parks' lanes) stand on the
land, not at sea level under it. A freight yard's container rows go on its level ground.

## Pulling in: drive-ins and yards
Wherever a car or a rig pulls off a road, the way in is paved all the way:
- **Drive-ins.** Each filling station, workshop and the car lot gets a paved apron from its lot's
  front out to the road's edge in front of it (`Network::aprons`, drawn on the land as asphalt).
  Each stands on level ground (a filling station only where its site is level within half a
  metre), seated on the high side of its lot so its forecourt is never sunk into a slope, with a
  concrete skirt round the lot's edge down into the land.
- **The ring's filling station** stands off the ring's shoulder where the ground is level, its
  forecourt meeting the ring's verge.
- **La Ringo's car and truck parks** are paving 2 cm proud of their level pads; the land is drawn
  12 cm lower under them (`TerrainChunk`, drawing only: wheels and feet still run on the true
  ground) so it never flickers through the paving from across the car park.
- **The freight yards** are a road in from the highway and a loop round a paved yard; the depot's
  yard road runs into its truck park.

## Signs on the ring

Every interchange is signed both ways round (`game/culture/Signage`, `highway_signs`), with green
boards on the carriageway's right verge:
- **1 km before:** "ELIRO 2 / PORTO LUMA / VERDA URBO / 1 km".
- **At the slip road:** "ELIRO 2 » / PORTO LUMA / VERDA URBO", where the exit leaves the ring.
- **After the entry:** "RINGVOJO" with the next two exits that way round and how far, e.g.
  "3  SUDA HAVENO  2,1 km".
- **On the highway into the roundabout,** from either side: "RINGVOJO / ELIRO n" and the town the
  highway goes on to.

(The sign renderer now bakes its boards in chunks of 48, so no board is dropped when there are
many of them.)

## La Ringo: the ring's bar and grills

Two roadhouses stand beside the ring (`highways::rest_areas()`), each serving one carriageway:
**Okcidento** outside the ring at 207° (west-south-west, for the anticlockwise carriageway) and
**Oriento** inside it at 24° (east-north-east, for the clockwise one).

- **Off and on.** A one-way slip road leaves the ring, tapering off the slow lane, into a 10 m
  aisle along the car park; another slip road joins the ring again beyond it.
- **The car park** by the aisle, with a Marnafto diesel island for the rigs.
- **The truck park** behind it (`ground/truck_park.glb`): 84 × 32 m, an aisle along the car park
  and 18 drive-in bays for big rigs (4.6 m wide, 20 m deep: a tractor and its trailer), marked in
  yellow. Rigs stand in the bays, nose out: seven at Okcidento, three at Oriento.
- **The bar and grill** (`civic/la_ringo_okcidento.glb`, `civic/la_ringo_oriento.glb`, the same
  building in two colours) stands on the car park's upstream side, its door toward it. It is in
  the Verdan style ([verdan-style.md](verdan-style.md)): an entrance tower with the Ring on it and
  the red LA RINGO board, open windows, corner drums and green speed lines. Inside are the bar with
  nine stools, booths down the west wall, a pool table, a jukebox, the grill behind a half wall and
  the brotherhood's long table. In front is a paved forecourt with a sunburst of green tile, planters,
  benches, deco lamps and the steel Ring on its plinth. Off the east side, facing the rigs, is an
  open terrace with picnic tables. The life sim also counts it as a pub: two staff and twenty-odd
  regulars from the nearby hamlet (Pinejo, Vojrando).
- **Its people** (`game::life::Roadhouse`, a light scripted routine rather than full AI; it runs
  only while you are within 260 m). Two bartenders work behind the bar, two cooks at the grill and
  the fridge, and two waitresses at the pass. Diners walk in from the car park and sit at a stool, a
  booth, the long table or the terrace, and order. A cook grills up to three orders at once and puts
  them out on the pass. The waitresses carry plates to the tables and the terrace; the bartenders
  serve the stools. The food goes down as they eat, and after a few minutes they get up and walk back
  out. It is busiest at breakfast, lunch and supper and quiet in the small hours (`Roadhouse::busy`).
  The brotherhood's table and the terrace fill a little more often. Tested in `test_roadhouse`.
- **Level ground.** All of it stands on one level pad (`rest_area_flat`, 68 m round, easing back to
  the land over `rest_area_blend`).
- **Signs.** A blue services board 1 km before and another at the slip road: "LA RINGO /
  TRINKEJO · KRADROSTEJO / DIZELO · PARKEJO" (bar · grill / diesel · parking), and a tall red
  two-faced pole sign by the ring, "LA RINGO / TRINKEJO KAJ KRADROSTEJO".
- **The truckers' brotherhood's home.** La Ringo Okcidento is La Frateco de Kamionistoj's home
  (see [careers](careers.md#the-outlaw-truckers-la-frateco-de-kamionistoj)). Ivo Kovač is at the
  bar's door, brothers stand about it and among the rigs, and a board by the door reads "LA
  FRATECO / DE KAMIONISTOJ / NIA HEJMO · ĈIU ŜOFORO BONVENAS" (our home, every driver welcome).
  The map marks it.
- **In the kit.** Their ground is reserved at the start of the world build; the pieces are built
  last, so every older piece keeps its id. (The island holds up to 240 vehicles now, for the rigs.)

## Traffic signals that work

Every signalled crossing (`world/roads/Signals`): downtown Verda City's nine and the four in the
middle of each of the other towns, 25 in all. Each runs a real signal cycle,
50 s round:
- **Phases.** Green, then 3 s of amber, then 2 s of all-red so the junction clears before the
  other road goes. Never green both ways at once.
- **Priority.** On the boulevards the main road gets 26 s of green to the side street's 14 s;
  where the two boulevards cross, it's 20 s each.
- **Green wave.** The lights along each boulevard are offset, so a car at about 36 km/h meets one
  green after another.
- **Drivers obey them.** Island traffic stops with its front bumper on the line on red. On amber
  it stops only if there's room to stop at a comfortable rate; otherwise it goes on through. A
  car held at a light doesn't try to go round the queue.
- **You can see them.** Each pole's head lights its lamp, and a second head on the pole faces the
  cross street, so every approach has a light.

Tests: `tests/integration/world/test_signals.cpp`.

## Cross-section
From the centre line outwards on each side:

| | width | |
|---|---|---|
| median | 1.0 m | a painted double yellow line on the open road (through Verda City, the planted median); paved either side |
| two lanes | 2 × 3.5 m | `road4.png`: white edge lines, a dashed line between the lanes |
| hard shoulder | 1.4 m | plain asphalt (`road3.png`) |
| verge | 1.8 m | gravel |

**Open-road median (changed):** the open highway used to have a Jersey barrier down its whole
median, opened only at junctions and every 420 m. It boxed big rigs in for kilometres and caught
trailers on the ring's bridges, so it has gone. Out on the open road (the ring, its bridges and the
spokes) the median is now a painted double yellow line that a rig can turn across. Only through
Verda City does the planted median stay, with the same collision as before. The bridges keep their
parapets and the embankments keep their guardrails. The junction openings below still mark where
the planted median opens (and where the lines stop).

A highway road is 18.8 m wide (paved), `RoadType::Highway`. The textures and the barrier
(`Cones & Barriers/Concrete Barriers/Jersey_barrier.glb`) come from the city asset pack. They are
drawn by `engine/render/HighwayRender` and recorded into static meshes like the other roads.

## Curves and joins
- The ring is a true circle in 65 m pieces (2.5° apart).
- The spokes' corners are filleted into circular arcs of up to 240 m radius, sampled every 3°.
  Straights are split into pieces of at most 60 m.
- Consecutive pieces are mitred at their joins (`world/roads/HighwayNetwork`), so a curve is one
  seamless ribbon.

## Junctions
`HighwayNetwork` finds the junctions in the map's roads:
- **Highway crossings** (the two highways at Verda City's centre). A plain asphalt apron: no lane
  lines and no barrier for `paved_half / sin(angle) + 8` m either way along both roads. (Where
  they cross the ring there are interchanges instead, above.)
- **Into a roundabout** (an interchange's). The last 50 m narrows to 15 m, the barrier stops, and
  the last 12 m is plain asphalt.
- **Ends** (a spoke running into a town's streets). The last 150 m tapers smoothly from the full
  18.8 m down to 13.2 m, just wider than the town's 12 m street, so the highway blends into the
  street instead of stepping down. The barrier stops where the taper begins, and the last 45 m
  is plain asphalt with no lane lines.
- **Crossovers.** Out on the open road the median opens for 22 m every 420 m, so cars can turn
  across.
- **Side roads** (farm tracks, hamlet spurs, streets) that join or cross a highway (not slip
  roads, which join a carriageway). The median barrier opens for the side road's width plus 7 m either side, so traffic can turn across.

## Graded roadbed
The terrain is cut and filled to the highways (`highways::graded`, called from
`TerrainHeight::sample`).

**Profile.** Each line's road profile is built once from the natural land along it:
1. A ±110 m moving average of the land, with ground on building pads weighted 61×.
2. **Holds.** Where a building pad has levelled the land (towns, hamlets, ranches, the stockyard),
   the road sits at the pad's height. Each spoke's ends meet the town's land, level for 24 m: the
   ground 24 m on into the town's streets, not the end point itself (often still part way up the
   hill on the edge of the town's pad, which left a step of up to a metre down onto the streets).
3. **Grade limit.** No piece is steeper than 7%: neighbours that differ by more meet in the
   middle (a cutting or an embankment), and holds stay put.
3a. **The ring is a levee.** Verda's ring road doubles as its levee against the storm surges:
   its roadbed stands `highways::levee` (0.8 m, about 2½ ft) above the land's lie along it, so
   from the ground beside it the ring is plainly up on a bank. It eases down (over
   `levee_ease`, 90 m) to a building pad's level where it crosses one (La Ringo's rest areas), and
   the bridges keep their own heights; the grade limit runs again after it. The slip roads, the
   verges and everything placed beside the ring follow it (the world map is rebuilt to it).
4. **Crossings.** Where two highways cross, they share a 24 m level plateau. Its height is as
   close to halfway between the two profiles as both can reach within the grade. Then the grade
   limit runs again.

**Terrain.**
- Within 12.4 m of a centre line (the whole width plus the verge), the land is the road's height:
  level across.
- Over the next 28 m it eases back to the natural land.
- Beyond the roadbed, inside a building pad, the pad keeps its own ground past a bank by the
  shoulder three times as wide as the road is above or below it (at most 10 m), so there is never
  a step at the roadbed's edge.

`outland_highway_tests` checks that every highway stays under 12% grade (the network is built to
7%) and level across (under 4% tilt).

## One-way roads

Two road types are one way, start to end: `RoadType::Ramp` (a slip road onto or off a highway) and
`RoadType::Roundabout` (a piece of a roundabout's circulating lane). The road graph
(`world/roads/RoadGraph`) routes over (edge, end) states, so traffic:
- drives a one-way road only its way, in the middle of it;
- never turns back along the road it has just driven;
- joins and leaves a ramp only by turning right or going straight on (never left across a highway's
  median).

## Traffic and collision
- **Traffic.** Traffic drives on the right, in the outer (slow) lane, 6.25 m from the centre line
  (`RoadGraph::lane_of`); on Verda City's boulevard (a divided road narrower than a highway, cars
  parked at its kerb) 3.5 m out, between the median's kerb and the parked cars. A car pulling out
  of a kerbside space joins the road at its lane the way it is going, never first out to the
  road's middle (on the boulevard, that was the median). A route eases between lane offsets over 16 m either side of a corner, for
  example from a highway onto a street, so cars no longer jump sideways at a junction.
- **The median barrier.** It stops cars (`WorldCollision::vehicle_blocked`). People on foot climb
  over it (and over the guardrails). Its runs are indexed on a 32 m grid.
- **The walls under the bridges.** Under each ring bridge the two piers, the abutments at the
  deck's ends (holding back the embankment) and the retaining walls between the climbing ring and
  the slip roads are solid for cars and people alike (`Network::wall_hit`), each at its own level,
  so traffic up on the deck passes over them. Nobody drives or walks through them into the bank.
- **Testing.** `outland_highway_tests` drives the route between every pair of towns and checks
  that no point comes within a car's half-width of the barrier.

## What moved with it
- The ranch gates moved out to the new verge, 12.5 m from the centre line (`world/Ranches.hpp`).
  The stockyard gate moved too.
- The stadium ground moved to (606, 76), clear of the east-west highway's curve out of the city.
- Police stations take a lot only where their patrol cars have a clear run out. Verda City's
  station stands by the north highway again.
- Paul Acosta parks on the hard shoulder of the town-bound carriageway.
- Roadside zombie nests also form along highway pieces in the countryside, at least 500 m apart.
- Welcome signs also go where a highway passes through the edge of a town without ending in it
  (Vojrando).
- The map screen draws the highways in amber.
