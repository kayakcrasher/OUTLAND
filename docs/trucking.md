# Trucking: Verda Transporto and the cargo terminal

Verda has a working port and a trucking company. Ships call at **Kargohaveno de Porto Luma**, the
cargo terminal below Porto Luma, and **Verda Transporto** runs the island's freight from its depot
in Verda City's industrial quarter. Its own drivers are on the road all day, and anyone who isn't
a serving police officer can sign on and drive loads for pay (Explore).

Code: `world/VerdaLayout.hpp` (`cargo_*`, `fish_z`, `quay_*`, `freight_*`), `TerrainHeight` (the
ramps, the quay and the berth), `dev::build_verda_towns` (`cargo_terminal()`, `freight_depot()`), `game::freight::Freight`
(the AI rigs), `game::freight::Trucking` (the player's loads), `game::ranch::Ranches::ship_cattle`
(the cattle quay). Models: `tools/generate_city_kit.py` (`civic/cargo_ship.glb`,
`harbour_crane.glb`, `quay_apron.glb`, `container_stack.glb`, `cattle_gangway.glb`,
`truck_depot.glb`). Tests: `outland_trucking_tests`, `outland_ranch_tests`, `outland_world_kit_tests`.

## The truckers' roads
- **Wider routes.** The trucking company's main routes are 14 m wide: the yard road from
  Verda Transporto's depot along z = -84 into downtown, the link from it up to the boulevard
  where the Roka highway leaves, and the terminal road into the cargo terminal. The terminal road
  narrows to 13 m between the ramp's walls. The homes on the z = -84 road stand 3 m further back.
- **Freight yards.** Espera, Porto Luma, Suda Haveno and Roka each have one of Verda
  Transporto's yards just off the highway, before it narrows into town, at fixed spots
  (`world::layout::freight_yards`). The terrain levels a 48 m pad under each one, and the yard is
  paved: a 16 m road leads in from the highway (with a median opening) to a 14 m loop round a
  concrete apron: drive in, go round, stop
  to unload, and head back out the way you came. Containers stand beyond the loop.
  Deliveries to those towns are dropped there, not in the town's streets
  (`dev::freight_yards`, marker `freight_yard_<town>`).
  Their driveways, and the depot's: [driveways.md](driveways.md).
- **Verda City's avenue.** The east-west boulevard (z = 0) that carries the Roka and Porto Luma
  highways into town stays 16 m wide right through the west and east suburbs, instead of
  narrowing to a 10 m suburban street. Its lamps, benches, trees and parked cars stand back with
  the kerb.
- **Cattle pickups.** At each ranch the cattle truck loads on the farm's own dirt loop behind the
  pasture, not on the highway (see [vakeroj](vakeroj.md)).
- **The camera.** Driving a rig (or a bus) the camera looks from over the cab, a little ahead of
  its middle. With a trailer hitched it rides further back and higher, over the trailer, so the
  road ahead stays in view (`VehicleRenderer::set_trailer`).

## The cargo terminal
Porto Luma stands 38 m above the sea, so the terminal is down at the shore:
- **The terminal road** runs straight east from the town's east street (x 1876, z -470), across
  the quay road and on down the ramp: a rig turns once, off the town street, not a dog-leg along
  the quay road.
- **The ramp** runs straight east from the quay road (x 1950, z -470), 230 m at an even 15% grade,
  down to the quay. The land is cut and filled to it.
- **The quay** is a 60 x 112 m concrete apron 4 m above the water. Its seaward face is a quay wall
  with rubber fenders, bollards and a yellow safety line. A lane runs the length of it.
- **The berth**: the water along the quay face is dredged deep, and **Stella Maris** lies
  alongside. She is a 96 m feeder container ship: red bottom, dark blue hull, four bays of
  containers on deck, the white house aft with the bridge, and a funnel in Verda green.
- **Two ship-to-shore cranes** (red and white) stand on rails at the quay edge, their booms out
  over the ship. Stacks of 40 ft containers wait on the quay either side of the ramp's mouth.
- **The cattle quay** (Brutkajo de Porto Luma) is at the north end: a pen behind a loading chute
  on the lane, and a cattle gangway up the ship's side. Ranchers' cattle are shipped from here;
  see [vakeroj.md](vakeroj.md).

### Two docks, one loop
The cargo end is where the island gets its supplies. The same quay runs on south, level, to the
**fishers' quay** (Fiŝista Kajo), which is the locals' end:
- **The fishers' jetty** stands off the quay face at z = -360. Its deck is solid and level with
  the quay, so you can walk or drive straight on. Two trawlers lie alongside and a third at its end, with a
  rowing boat, fish boxes, nets, lobster pots and a fish stall at the land end
  (`civic/fishers_jetty.glb`). The smugglers land here too, after dark (see [gangs.md](gangs.md)).
- **A paved parking area** behind the jetty, for the locals. The level ground of the quay reaches
  12 m further inland at this end, so the whole lot lies flat.
- **A pavement with a kerb** runs down the quay's landward edge, along both the cargo apron and the
  fishers' lot, where the quay meets the bank. It breaks only where the two ramps come down. The
  container stacks beside the terminal ramp stand fully on the apron. *Status: built (Dec 2026).*
- **The fishers' ramp** climbs from the quay at z = -360 back up to the quay road, on the street
  that runs into the town at Porto Luma's z + 40.
- **The lane** runs the whole length of the quay and joins the two ramps.

So the docks are a loop: down the terminal ramp, along the quay under the cranes, past the fishers'
jetty and up the fishers' ramp, or the other way round. A rig never has to turn round on the quay.
The quay road between the two ramps is 14 m wide, like the other trucking routes.

## Diesel for the rigs
A big rig runs about **100 km on a tank**; a car runs about 25. Marnafto runs **diesel lanes**
(DIZELO) for the rigs where truckers already go:
- in Verda Transporto's yard, on the yard road's north side west of the office;
- on Porto Luma's quay, beside the lane on the fishers' quay;
- in each of the four freight yards, inside the loop on its far side.

Each lane is a long pump island with two tall diesel pumps under a **high canopy** (6.2 m up),
standing 2.5 m clear of the road. Pull up on the road beside the island (within 12 m) and stop.
The tank **fills by itself** in about 8 seconds,
with no menu and no attendant. A line shows how full it is:
- In one of the company's rigs while you drive for Verda Transporto, it goes **on the company's
  account** and costs nothing.
- Otherwise it costs **300 kr** for a full tank, charged as it fills. It stops when your cash runs
  out.

At a rig's wheel the compass shows the nearest diesel lane within 900 m, or from anywhere once the
tank is under 35%. The Marnafto filling stations still serve rigs too, through the attendant's
menu at the car pumps. Code: `game::freight::Diesel`, the city kit's `civic/diesel_island.glb`,
and `layout::depot_diesel` / `quay_diesel`.

## Verda Transporto
The depot is in Verda City's **industrial quarter** (Industria Kvartalo), on level ground west of
Okcidenta Verda and south of the Roka highway. The suburb street on z = -84 runs on into its yard.
- **The depot**: a steel-clad truck shed with roller doors and the two-storey office across its
  front, signed **VERDA TRANSPORTO**. Dispatchers work in the office (island life). Sheds,
  pallets, drums and a container stack stand around it.
- **The truck park**, across the yard road, is where the company's rigs stand nose to the road:
  - three box-trailer rigs for hire (`vehicle_spawn_semi_depot_1..3`);
  - one stock-trailer rig for cattle (`vehicle_spawn_semi_depot_cattle_1`);
  - the company's own drivers' three rigs (`vehicle_spawn_semi_haul_1..3`).

  No resident owns any of these rigs, or any other semi on the island
  (`LifePopulation::assign_cars` skips them), so driving one off is not car theft. Before, a
  resident living near the depot could be handed a rig for hire as their own car, and taking it
  brought the police after you.
- **The boss**, Tomaso Rado, stands outside the office door. His name tag reads "Verda Transporto".

### The company's drivers (more trucks on the road)
On top of the supply rig and the cattle rig (see [vakeroj.md](vakeroj.md)):
- **The container shuttle** runs between the depot and the cranes at the cargo terminal.
- **A second supply rig** runs the bus loop's towns, starting halfway round from the first.
- **The Roka run** goes from the terminal to Roka, the industrial town, and back to the depot.

They drive like the other rigs: kinematically along the roads, slowing for towns and corners. At
the terminal "the crane swings a container onto the rig".

## The depot

The shed at Verda Transporto is a drive-in garage: two roll-up doors on the yard side, an inspection pit, a gantry and benches inside. Drop the trailer outside first (J): a rig with its trailer on is stopped at the doors. Stop a vehicle in one of the two bays for the service menu (see [careers](careers.md#the-outlaw-truckers-la-frateco-de-kamionistoj)): repairs, fuel, engine (diesels for a rig, see [engines and tanks](#engines-and-tanks)), long-range tanks, armour plating, a roof gun, paint and a bumper.

## Engines and tanks

The workshops (Meĥanikejo) and the depot's service bays fit engines. A car gets petrol engines and a big rig gets diesels. The menu lists only the ones that fit, cheapest first.

| Engine | For | Does | Price |
|---|---|---|---|
| Tuned engine | cars | +30% power | 2 500 |
| Turbocharged | cars | +45% power, +8% top speed | 4 200 |
| V8 big block | cars | +65% power, +15% top speed, climbs 1° steeper | 7 000 |
| Supercharged V8 | cars | +95% power, +22% top speed, climbs 2° steeper | 13 000 |
| Racing engine | cars | +130% power, +30% top speed, climbs 2° steeper | 26 000 |
| Big-bore diesel | rigs | +40% pull, +8% top speed, climbs 2° steeper | 5 000 |
| Twin-turbo diesel | rigs | +80% pull, +15% top speed, climbs 4° steeper | 11 000 |
| Road-train diesel | rigs | +130% pull, +22% top speed, climbs 6° steeper | 22 000 |

A bigger diesel drinks a little more: up to about a third more per km for the road-train diesel.

At the depot a rig can also have its fuel tanks changed:

| Tanks | Range on a fill | Price |
|---|---|---|
| Factory tanks | about 100 km | - |
| Long-range tanks | about 170 km | 3 500 |
| Road-train tanks | about 260 km | 8 000 |

Bigger tanks take longer to fill at a diesel lane and cost more for a full fill: 300 kr for each factory tank's worth. Brothers pay 30% less for the fit-out.

Code: `game::autos::engines` / `engine_choices` / `tanks` (`Autos.hpp`), `Diesel::fill`'s `tanks`. The tanks are the 7th saved mod (vehicle save version 4); older saves load with factory tanks, and the first three engines keep their saved numbers.

## Driving: slopes, steps and the rough

- **Slopes are not walls.** Gravity pulls along the grade: a vehicle slows uphill and runs on downhill. On ground steeper than it can climb, its driven wheels spin and it slides back. The climb limit is the definition's `max_slope`, plus bigger tyres and a bigger engine. A rig and a bus climb 22°, a car 28°, a pickup 32°, the side-by-side 38°. Stopped with no throttle on ground it can stand on, the brakes hold it.
- **Only something solid, or a sheer step, stops a vehicle.** A sheer step is a rise of more than 0.45 m at the leading bumper in one move, like a wall's foot or a quay's edge. Kerbs and banks are driven over.
- **Every model meets a car with its real shape**, at bumper, waist and roof height, never its bounding box. A box round a porch, a carport, an awning, a barn's open bay or a diesel canopy was an invisible wall round open ground. Only small props under 1.6 m across (bins, hydrants, bollards) still count as their footprint, and lamps and signals as their post.
- **A glancing touch is a scrape, not a crash.** If a lamp post, a wall's corner or a planter is within a hand's width of the car's side, the car is pushed off sideways and loses a little speed, with no damage. Only something square in its path stops it (nothing clear within 0.4 m either side).
- **The rough.** Off the roads and paved pads (`VehicleSystem::bind_offroad`), the player's vehicle loses top speed and pull, by how far it is built for it. The side-by-side loses nothing, a pickup about 9%, a road car about 15% and a big rig about 23%. All-terrain tyres win back 10% and monster tyres 24%. It eases in over the 6 m past a road's verge.
- **The ground under the roads:**
  - Where a highway's roadbed runs below or above a town pad, a 10 m bank past the shoulder eases between them (`highways::pad_bank`). There's no cliff at the shoulder, and the pad stays level beyond the bank.
  - The ballparks' level pads reach 80 m with a 70 m blend, so the access roads climb evenly to the gate.
- `outland_road_audit_tests` also drives a big rig down every lane. `outland_vehicle_tests` checks that slopes are gravity, not walls, and that a quay's edge still stops a vehicle.

## Crashes

- A heavy vehicle that hits a lighter one shoves it out of the way. The push depends on the masses (length × width × height), so a rig sends a car flying and barely slows down; a car bounces off a rig.
- Both take damage when the player is driving.
- Pedestrians can be run over and hurt (see [witnesses and police](witnesses-police.md#hit-and-run)).

## The truckers' brotherhood

Verda Transporto's drivers aren't alone: La Frateco de Kamionistoj, the outlaw truckers' brotherhood, has its home at La Ringo, the bar and grill on the ring road's west side (Ivo Kovač is at the door), a man at the yard's diesel lane and a trucker in every town. Members drive the same loads for the union rate, strike at the gate for raises and run contraband. [The strike](careers.md#the-strike) is explained step by step there. See [careers](careers.md#the-outlaw-truckers-la-frateco-de-kamionistoj).

## Driving for Verda Transporto
Talk to the boss (**USE** next to him). The first time, he offers work; **USE again** to sign
on. A serving officer is turned away ("hand in your badge first"). Gang members and civilians are
both welcome. He gives out **one load at a time**:

| Load | Pickup | Drop |
|---|---|---|
| IMPORT | a container off the ship at the cargo terminal | a town (Verda City, Espera, Porto Luma, Suda Haveno, Roka) |
| EXPORT | goods at the depot | the cargo terminal, for the ship |
| DELIVERY | goods at the depot | a town |
| CATTLE HAUL | a ranch's cattle at its chute | the cattle quay, to be shipped |
| SUPERMARKET | groceries at the depot, or a container of fruit, coffee or bananas off the ship | a [Freŝa supermarket](supermarkets.md)'s loading bay (Verda City, Roka, Porto Luma); its shelves are restocked |

1. Take a rig: a **box-trailer rig**, or the **stock-trailer rig** for cattle. The ones for hire
   stand in the truck park, but any of the island's big rigs will do, since they all wear the
   company's colours. That includes the company drivers' rigs beside them (`semi_haul`), the
   supply rig (`semi_freight`) and the cattle rig (`semi_cattle`). Taking one off its run ends
   the run. The wrong trailer, a car or on foot loads nothing; a line on screen says why.
   The trailer follows the road surface under its kingpin and axles (bridge decks included), not
   the bare terrain. Before, on a bridge the trailer was drawn on the ground under the deck, so it
   seemed to vanish.
   The trailer is also never tipped steeper than the steepest road (12°). Before, a rig cutting a
   corner on a ring bridge swung its tandem out over the edge, and the trailer was drawn hanging
   down towards the ground below.
   **Stuck?** If a rig (or any vehicle) is going nowhere with the pedal down for 4 seconds, for
   example off a bridge, in a ditch or wedged on a bank, the screen says *STUCK? R - BACK ON THE
   ROAD*. RELOAD (R) puts it on the nearest road, in its lane, facing the way it was going, with
   the trailer hitched up behind it again.
   The camera pulls back over a trailer only while it is hitched. A dropped trailer used to drag
   the camera further and further back as the rig drove away from it.
2. Drive to the pickup (a green column of light, and a mark on the compass). Pull up within 16 m
   and **stop**. Loading takes a few seconds. For cattle, the family drives a few head into the
   corral when the job is given out, and they go up the chute when you stop. If none are there
   yet, wait.
3. Drive to the drop and stop to unload. Cattle come off into the pen at the cattle quay and go
   aboard the ship, and the ranch is paid for them.
4. **Dispatch pays you on the spot** over the radio and sends the next load straight away. You
   don't drive back to the boss between loads. The pay for the run from where you are to the
   next pickup counts half, as from the yard.

**Pay** is by the trip: 180 kr, plus 120 kr a kilometre of the run, plus 60 kr a head for cattle,
at your grade's rate. Then how you drove it counts:

- **On time.** Every load is due at the drop: the straight-line distance plus a fifth for the
  roads, at 10 m/s, plus 75 s, counted from loading. On time pays **20% more**. Late loses pay
  the later it is, up to 40%.
- **The cargo's condition.** Every knock the rig takes after loading is a knock to the load (its
  health lost, in points). **Fragile** loads count double: wine, electronics, furniture, olive
  oil and cattle. The pay is cut by up to half, in line with the cargo's condition.
- **Clean runs.** A load on time at 95% or better adds to the streak: +5% each, up to +25%. A
  late or knocked-about load breaks it.

Dispatch reads it all out: "Dispatch: 1,480 kr - on time, cargo 100%, 4 clean in a row. Next:
..." The panel at the top right shows the load. On the road it has a line with **DUE m:ss** (or
**LATE**), **CARGO %** and the distance, turning amber near the time and red once late. Otherwise
it shows the pay, the grade and the streak. A rush load has an orange edge.

### Grades

Verda Transporto promotes its drivers by the loads they deliver:

| Grade | Loads | Rate |
|---|---|---|
| Provŝoforo | 0 | the company rate |
| Ŝoforo | 5 | +10% |
| Sperta ŝoforo | 12 | +20%, and **rush loads** |
| Ĉefŝoforo | 25 | +30% |

A rush load (about three in ten for a Sperta ŝoforo and above, never cattle) is due in 70% of
the usual time and pays half again. The boss tells you your grade and how many loads to the next.
A brother's union rate goes on top of all this.

**USE** twice on the boss with a load in hand gives it up, and USE once more gets a new one.
Signing on, the trips, the total earned, the streak and **the load in hand**, with its clock and
condition, are saved beside the career (`<profile>.career.trucking`). A reload picks up where you
were. Cattle not yet loaded are called to the corral again.

## Verda Transporto's way in
- **The gantry.** Where the yard road reaches the depot (x -487) it passes under a gantry (the
  harbour gate's model) that reads VERDA TRANSPORTO / DEPOTO · KAMIONOJ · DIESELO to a driver
  coming in, and BONAN VOJON, KAMIONISTO to one leaving. Its posts stand just off the 14 m road
  and are not solid.
- **The turning bay.** The yard road used to dead-end at x -638, and a rig had no room to turn.
  It now ends in a 44 m-wide asphalt bay (x -650 to -626), where a rig and trailer can turn round
  and head back out.
