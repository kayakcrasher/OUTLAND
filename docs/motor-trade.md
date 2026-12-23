# The motor trade: Marnafto, Meĥanikejo, Aŭtovendejo Verda

Explore. Verda runs on its own oil, its own garages and one car lot.

Code: `game::autos` (`Autos.hpp`: parts, paint, tuning, repairs, pump prices, the lot's stock,
bought cars; `AutoMenu.hpp`: the counter's menu), `world::motor` (`MotorTrade.hpp`: where the
pumps, bays and desk are in each building), `dev::build_verda_towns` (`motor_trade()`), the
models in `tools/generate_city_kit.py` (`gas_station()`, `mechanic_shop()`, `car_lot()`,
`oil_rig()`). Tests: `outland_autos_tests`, `outland_world_kit_tests`, `outland_road_audit_tests`.

## Marnafto (filling stations)
Marnafto is the island's oil company. Its rigs, **Platformoj Marnafto**, stand out at sea off
the north-east, east and south coasts; it refines on the coast and sells at its own stations.
Its colours are deep blue and orange, and its logo is an orange drop over a white rig on the
sea line. The slogan reads *Nafto el niaj propraj platformoj* ("oil from our own platforms").

- **Seven stations:** two in Verda City (one by Verda Transporto's yard on the truckers' road,
  one out east on the Porto Luma road; both clear of downtown and the stadium ground), one each in
  Espera, Porto Luma, Suda Haveno and Roka, and one off the ring road.
- **The station:** a forecourt, a canopy on four columns over two pump islands (two pumps each),
  a kiosk shop at the back (enterable; it sells what a general store does) and a price pylon
  with the logo. Cars drive under the canopy; they meet the pumps and columns, not a box.
- **Filling up:** pull up beside a pump and stop. The attendant comes over: *Fill up* costs 2 kr
  a litre for a 60 litre tank (a full tank from empty is 120 kr), or whatever your cash buys.
- **The tank:** a car runs about 25 km on a full tank in Explore (a tuned engine drinks more).
  Empty, it won't pull. The compass shows the nearest station within 500 m, or from anywhere on the
  island once the tank is under 30%.
- **Big rigs** go four times as far on a tank and have their own drive-up diesel lanes; see
  [trucking.md](trucking.md#diesel-for-the-rigs).

## Meĥanikejo (workshops)
A modular workshop with two drive-in bays, lifts, benches and tyre stacks, and an office on one
side. There is one in Verda City (beside the car lot) and one each in Espera, Porto Luma, Suda
Haveno and Roka. Drive into a bay and stop: the mechanic asks what you want. You can leave at any
time (LEAVE / ESC), or go through the list:

| Job | Choices | Price |
|---|---|---|
| Paint | factory colour, or Verda green, racing red, sea blue, midnight black, pearl white, sunflower yellow, rig orange, gunmetal grey, plum purple, sky teal, the five ball clubs' colours (1,200 kr); and the paint shop's specials: lime zest, hot pink, copper, sand beige, forest green, cherry red, ice silver, sunset orange | 1,200 - 2,000 kr |
| Livery | none; racing stripes (two, nose to tail); side stripe; Verda stripes (green-white-green, the flag's colours); checker band (down each side); race number (a roundel and a number on each door) | 900 - 1,800 kr |
| Engine | factory; tuned (+30% power); V8 big block (+65% power, +15% top speed) | 2,500 / 7,000 kr |
| Tyres | low-profile (small, sits low, grips); factory; all-terrain (bigger, a lift, climbs 6° steeper); monster (huge, a big lift, climbs 14° steeper) | 800 / 1,500 / 4,000 kr |
| Suspension | factory; lowered (5 cm, +6% grip, 2° less slope); slammed (10 cm, +10% grip, 5° less); lifted (12 cm higher, 4° more slope, -4% grip) | 1,300 / 2,600 / 1,800 kr |
| Brakes | factory; sport (bite 25% harder); race (50% harder) | 1,500 / 3,800 kr |
| Front bumper | factory; steel push bar (crashes do 35% less damage); bull bar (60% less) | 900 / 1,600 kr |
| Exhaust | factory; sport (a deeper note, +4% power); straight pipes (loud, pops and bangs on the overrun, +8% power) | 1,100 / 2,400 kr |
| Spoiler | none; ducktail (+5% grip); race wing (+12% grip, -3% top speed) | 700 / 1,800 kr |
| Window tint | clear; smoked; limo (nobody can see who is inside) | 400 / 900 kr |
| Rims | factory; chrome; black; gold (a hub of that colour on each wheel) | 1,200 / 900 / 2,200 kr |
| Underglow | none; green, blue, pink or amber light under the sills | 1,500 kr |
| Horn | factory; two-tone; air horn (a rig's three notes); the Verda tune (five notes up and back); bulb horn | 300 - 1,200 kr |
| Repair | body, engine and tyres back to new | 6 kr a point of damage |

- The workshop's heading shows the car's **figures** out of ten - pull, speed, grip, stops,
  toughness - from its type's own numbers and what is fitted (`autos::stats`); they change as
  parts go on.
- **Paint** recolours the body's own paint and leaves the glass, chrome and lamps alone. The
  body's paint is the colour that covers the most of its surface (by area: a detailed trim with
  many small faces used to win on vertex count, and a Sedano's paint went on its trim).
- **Liveries** are drawn over the body, following its shape: the first time a body needs one,
  rays cast at the model find the height of its top along five lines nose to tail and how far
  out its sides are at the waist (`VehicleRenderer::profile`). Stripes and bands are inked in
  white on a dark car and near-black on a light one (`autos::livery_ink`); the Verda stripes are
  always green and white. A car's race number (1-99) comes from its id, so it keeps it.
- **Suspension** sets the body lower or higher over the wheels (the wheels stay where they are);
  **brakes** multiply the car's braking, footbrake and handbrake both.
- **Horns** other than the factory one are synthesised (`vehicles::horn_wave`); press H.
- **Tyres** change the wheels' size and lift (or drop) the body with them.
- **Bumpers** are drawn on the car's nose; **spoilers** on its boot, in its paint (black on a
  factory finish); **underglow** as a pool of light on the road and a strip under each sill.
- **Exhausts** and **engines** change the engine's sound too (see `docs/engine-sound.md`).
- With **limo tint** the driver and passengers are not drawn: nobody sees in.
- The work is saved with the car (`OUTLAND_VEHICLES 6`; a bought car's save line has 16 mods).
  Older saves load with no livery and the factory suspension, brakes and horn; new paints and
  parts go on the end of their tables so saved indices keep their meaning.

## Aŭtovendejo Verda (the car lot)
The car lot is in Verda City, west of downtown: a paved lot with bunting, two rows of bays, a sign
and a glass sales office. One of each car it sells is on show, with its price over it (nobody can
drive those off). To buy, walk up to the salesman's desk and press USE for the list, or walk up to
a car on show and press USE to buy that one ("E - Buy the Verda Fulmo (7500 kr)"). The new car
waits at the lot's exit; if a car is already waiting there, at the next clear spot down the
lot's side or along its street front (`world::motor::car_lot_deliveries`, all clear of the two
display rows). A spot counts as clear only if no other vehicle stands on it
(`VehicleSystem::fits`, which adds a car-against-car footprint test to the world's colliders).
With every spot taken the salesman says to come back in a minute, and nothing is charged.

In **Battle Royale** there is no salesman: the cars on show are anyone's, and USE gets in like any
other car.

| Car | Price |
|---|---|
| Verda Popolo (hatchback) | 6,000 kr |
| Verda Fulmo (motorcycle) | 7,500 kr |
| Vakero side-by-side | 8,500 kr |
| Verda Familio (estate) | 9,500 kr |
| Verda Sedano | 11,000 kr |
| Verda Furgono (box van) | 12,500 kr |
| Verda pickup | 14,000 kr |
| Verda Platformo (flatbed) | 16,500 kr |
| Verda Tempesto (muscle car) | 24,000 kr |
| Verda Mano GT | 45,000 kr |

The first five stand on the front row and the rest behind them.

### The Verda Fulmo
A roadster motorcycle (`tools/generate_motorcycle.py`: a green tank with a cream stripe, an
air-cooled twin with finned cylinders, twin chrome pipes, spoked wheels). It is quick off the mark,
light and short-geared, with a two-cylinder engine note. It leans into its turns, more the faster
it goes and the harder it turns, and the rider sits astride, hands on the bars. It carries one
passenger (a crew partner first). Parked Fulmos stand at the kerb in West Verda, on a few East Verda
drives and along Norda Kvartalo's streets.

The Familio, Furgono, Platformo and Tempesto are built by `tools/generate_civilian_vehicles.py`
(rows in `assets/verda/vehicles/vehicle_manifest.tsv`). They also park in the towns' streets and
driveways among the hatchbacks, Roka's yards keep flatbeds, and the police calls' getaway cars
can be any of them.

The car waits at the lot's exit, nose to the street. It is yours: it comes back where you left
it next time you play, with whatever the mechanic fitted and the fuel in its tank. You can own
up to 12 cars.

A bought car is marked `owned_<id>` so island life leaves it alone. Marker reconciliation
(`VehicleSystem::reconcile`) only removes cars that a map marker placed (`vehicle_marker_...`)
once their marker is gone from the map; cars spawned at runtime (bought cars, the trucker's own
rig, scene getaway cars) keep their runtime markers. (Before this, reconciliation deleted every
bought car within half a second of delivery.)
