# Storage: the marinas and the valet

Status: **built** (Explore). A place to keep your boats in each harbour town, and storage for
your cars at Parkumejo Centra, with a valet who brings a car to you anywhere.

Verdan (Esperanto) names, as players see them. Titles and names are in Esperanto; the
descriptions and prompts under them stay in English:

| In the game | Meaning |
|---|---|
| **Boatejo** (Boatejo Suda Haveno, Boatejo Porto Luma, Boatejo Espera Strando) | the marina |
| **Havenestro** | the harbourmaster in the kiosk |
| **Boatfarejo** | the boatyard (boats for sale, at the Suda Haveno Boatejo) |
| **La Parkisto** | the valet at Parkumejo Centra (PARKISTO on the map) |
| **VOKU MIAN AŬTON** | "call my car", the pause-menu button |

The rest of this page says "marina", "harbourmaster" and "valet" for short.

## How many you can own
- **Out in the world: up to 12** cars and boats together. Each one is where you left it.
- **In storage: up to 20 more.** Stored cars and boats aren't on the map, so nothing can happen to
  them.
- Buying a car or a boat needs room out in the world. With 12 out already, put one away first.
- **Your garages** (Garaĝo Okcidenta, and Garaĝo ĉe la Maro with its house: `docs/garage.md`):
  what you park inside one doesn't count toward the 12 out.
- **One car at each home you own:** every home has a one-car spot. For a house that's the kerb or
  drive out front (Domo ĉe la Maro: the drive before its own garage door); for a flat, the kerb
  outside. Leave one of **your own** cars there, stopped, and it's kept at home: it doesn't count
  toward the 12 out ("Kept at home: …"). One car a home: a second one of yours there counts as out
  as usual. Only your own cars: a stolen car left there is just a car in the street.
- **On a trailer** (`docs/trailers.md`): keep a boat on her Verda Rimorko on land, or in a slip on
  the water. Your choice when you buy her.

![The harbourmaster at the Suda Haveno kiosk's hatch](pics/marina-harbourmaster.jpg)

## The marinas
A floating pontoon in each harbour town. Each has:
- a gangway down from the quay;
- the harbourmaster's kiosk and a fuel pump on its head. The harbourmaster stands inside at the
  open hatch, says a word as you come down the gangway, and runs the desk;
- a spine with fingers either side, and a numbered slip between each pair of fingers.

| Marina | Where | Slips | Takes |
|---|---|---|---|
| **Suda Haveno** | Off the quay, east of the Fiŝmerkato. The boatyard is in its kiosk. | 8 | All three boats |
| **Porto Luma** | Off the fishers' quay, between the cargo berth and the fishers' jetty | 6 | All three boats |
| **Espera Strando** | Off the beach pier's east side, down a gangway from the pier | 6 small | Rowing boat, dinghy (too shallow for the trawler) |

- **Your slot:** any of your boats lying in a slip is saved there, like a parked car. A motor boat
  stopped in a slip gets her tank filled at the car price.
- **At the kiosk** (USE at its window):
  - **Store** (the row reads "Store: Motorboato"): a boat of yours lying in this marina's slips is lifted out and kept in
    the shed.
  - **Launch** ("Launch: Fiŝŝipo"): any of your stored boats, whichever marina she was stored at, is put in
    a free slip *here* that takes her. Buy a trawler in Suda, store her, then launch her at
    Porto Luma.
  - **Buy a boat** (Suda Haveno only): the boatyard. The new boat is delivered to a free slip.
  - **Sell your catch:** the fish in the holds of your boats lying in this marina's slips, at
    the Fiŝmerkato's prices (`docs/fishing.md`).
- Walk out along a finger beside your boat and USE to board her.
- **Other people's boats** lie in about a third of the slips: trawlers where they fit, dinghies
  and rowing boats. Board one and it's yours to drive off, but it's **theft** (a wanted level, like
  stealing a parked car). They're not saved; new ones are moored each time you load. You can't
  store a stolen boat at the kiosk (only your own).
- Nothing stands on the gangway, the head's walk to the window or the spine: the test walks a
  body down all three.

## The valet at Parkumejo Centra
- **The yellow bay:** the hatched bay just inside the garage's entrance, on the ground floor.
  Drive one of your cars into it, stop, and USE. The valet takes it up to the decks: stored, off
  the street.
- **The booth:** USE at the valet's counter, beside the bay. Pick a stored car and it's brought
  round to the yellow bay, free. If a car is standing in the bay, move it first.
- **VOKU MIAN AŬTON** (call my car): a button in the pause menu, shown while the valet has a car of yours.
  - Pick a car and pay **150 kr**.
  - The valet drives it to the nearest road beside you. It takes 12–60 seconds, more the further
    you are from the garage.
  - If there's no room on the road yet, he tries again every few seconds.

Boats can't be called. They're launched at a marina.

## Saves
- A stored car or boat is a car line with one more word, `@garage` or `@marina_suda` (etc.).
  Older lines still load, as cars out in the world.
- If a car or boat can't be put back where it was left (say a marina now stands over its berth),
  it isn't lost. It goes into storage: boats at the nearest marina, cars with the valet. A message
  says so.
- The economy save takes up to 40 car lines (12 out, 20 stored, plus trailers).

## How it works (for the code)
- `include/outland/world/Marina.hpp` (`world::marina`) holds the three marinas:
  - where each one is, and its gangway and slip measurements;
  - where a boat lies in each slip (`berth`, `berth_yaw`) and which slip a point is in (`slip_at`);
  - the kiosk's desk.

  Models come from `tools/generate_city_kit.py` `marina()` (`civic/marina_<town>.glb`). Keep the
  numbers in step with the header. They're placed by `VerdaWorldKit` `marinas()`, and their lines
  are mirrored into `maps/verda_world.map`. The beach pier (`strando_pier`) has a gap in its east
  railing for the Strando gangway.
- `include/outland/world/ParkingGarage.hpp` holds the valet's bay and booth (`valet_*`,
  `in_valet_bay`, `at_valet`). The bay markings and the booth are in the garage model
  (`GARAGE_VALET_*`).
- `game::autos::OwnedCar::stored` holds the storage place. `out_in_world` and `in_storage` count
  them, and `max_owned` and `max_stored` are the limits.
- Homes' one-car spots: `game::economy::Listing::parking` (set in `plan_homes`) and `parked_at`.
  The Renderer's `owned_out()` leaves out the first of the player's own cars in each owned home's
  spot (`kept_at_home`). `tests/integration/interiors/test_homes_for_sale.cpp` checks every spot is
  out front, clear of the building.
- `game::PauseMenu::set_call` and `Result::Call` are the VOKU MIAN AŬTON button.
- The marina kiosk, valet and call menus (`MotorScreen::Marina`, `Valet`, `Call`), and the
  load-time fallback into storage, are in `Renderer.cpp`'s motor trade section.
- Tests:
  - `tests/integration/world/test_marinas.cpp`: every slip takes its boats and is deep enough;
    floats stop hulls; a walker's body is clear down the gangway, across to the window and along
    the spine; the kiosk has a floor for the harbourmaster.
  - `test_parking_garage.cpp`: the valet's bay and booth.
  - `test_autos.cpp`: stored save lines.

## Not done yet
- Your stored cars aren't shown parked on the garage's decks.
- The valet is a booth, not a person, and nobody is seen driving your called car over: it just
  appears on the road beside you.
- No slip rent; storage is free.
- A home's one-car spot has no painted bay or map mark: it's the kerb or drive out front.
- The kiosks have no text signs (blank boards).
- No coast guard yet. Stealing a boat brings the ordinary police wanted level; nobody chases you
  on the water. A coast guard (a patrol boat, a station) is the planned answer.
