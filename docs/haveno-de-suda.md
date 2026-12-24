# Haveno de Suda — Suda Haveno's harbour

Suda Haveno ("South Harbour") had no harbour. The town stands on its pad 35 m above the sea, and
the slope below it went straight down to open water. Only the smugglers' gravel track went down
there. The harbour now sits at the bottom of that slope: a stone quay at the waterline, reached
by a ramp road from the town's south street. Along the quay are a row of shops and flats facing
the sea, a fish market, moored trawlers, and a breakwater with a lighthouse at its tip.

*Status: built (Dec 2026). Names approved (Dec 2026): Haveno de Suda, Kajo de Suda, Kajstrato, Fiŝmerkato, Suda Lumturo, Ondrompilo.*

Code:
- the layout: `layout::suda_*` in `include/outland/world/VerdaLayout.hpp`;
- the ground: the quay, berth and ramp shaping in `TerrainHeight::land`
  (`src/world/terrain/TerrainHeight.cpp`);
- the pieces: `suda_harbour()` in `src/dev/VerdaWorldKit.cpp`, run after the Domaro, so the
  older pieces keep their ids;
- the models: the "Haveno de Suda" section of `tools/generate_city_kit.py`, written to
  `assets/verda/city/suda/`. They are all generated (homemade), with no downloaded assets.

## The ground
- **The quay** is level ground at sea level + 3 m (−29). It runs x 60–300 and z 2092–2138. Its
  edge blends into the slope behind it over 20 m.
- **The berth** is dredged to sea level − 7 m for 30 m out from the quay face, so the boats float
  clear of the bottom.
- **The ramp** runs from the south street at (220, 1920), on the town pad, south-west down
  the slope to the quay's west end at (70, 2110). It is 242 m long at an even grade of about 14.5%,
  close to Porto Luma's ramps. The ground blends into it over 22 m either side.
- Grass doesn't grow on the quay (`layout::on_suda_quay`).
- The smugglers' track (x = 340) and their jetty are unchanged, out on the open shore east of the
  harbour.

## Roads
- The ramp road: 9 m of asphalt, from the south street down to the quay.
- The quay lane: 8 m of asphalt along z = 2110, from the foot of the ramp to the east end of the quay.

## What's there
| Piece | Model | Where |
|---|---|---|
| **Kajo de Suda**, the quay | `suda/fishing_quay.glb` | The whole quay, 240 × 46 m. Granite setts; a granite coping with bollards and mooring rings; a 12 m quay wall into the water with timber fenders and iron ladders; a low fieldstone wall along the back. Net racks at the east end, lobster pots and fish boxes, and benches facing the sea. |
| **Kajstrato** (Quay Street) | `suda/harbour_row_a/b/c.glb` and Market Street (`assets/arcade/`) | Six plots of 24 m along the back of the quay, x 108–262, facing the sea across the lane. Five are terraces of four houses with a shop or a flat behind each front: painted fascias with pale lettering, big windows, glazed doors and some striped awnings; upstairs sash windows, window boxes, some wrought-iron balconies and a dormer; slate roofs with chimney stacks on the party walls; pastel colours (ochre, sea blue, cream, rose, sage, white, apricot and slate blue). The third plot (x 160–184) is three Market Street shops, enterable, with a clerk at the counter: **Panejo** the bakery, **Librejo** and **Riparejo** the repair shop. |
| **The harbour pub** | in `harbour_row_b` | The third house of each B terrace has a black fascia, a hanging sign and barrels by the door. |
| **Fiŝmerkato**, the fish market | `suda/fish_market.glb` | On the quay front at (175, 2126). An open hall on green cast-iron columns under a zinc roof, with a glazed lantern along the ridge and the fish roundel on each gable. Inside are twelve stalls of crushed ice with the catch laid out, price boards, scales and hanging lamps, plus fish boxes stacked at the ends. |
| **Trawlers** | `suda/trawler_blue/green/yellow.glb` | Five trawlers along the quay face, bows to the east. |
| **Rowing boats** | `suda/rowing_boats.glb` | One pair at the west end of the quay and one under the breakwater. |
| **The breakwater** (Ondrompilo) | `suda/breakwater.glb` | An L of dressed stone from the quay's west end, 95 m out to sea, then 60 m east to a square head. It has a parapet on the sea side with rough stones heaped against it, plus bollards, lamps and ladders on the harbour side. You can walk out on it. |
| **Suda Lumturo**, the lighthouse | `suda/lighthouse.glb` | The town's landmark, on the breakwater head at (119, 2229). A 25 m tapering tower in red and white bands on a granite plinth, with a gallery and railing, a lit lantern, a red cap and a gilt ball. Its door faces back along the breakwater. |

Street lights line the quay edge.

## Island life
Kajstrato is a mix, not a row of one shop (BUG-018, 2026-12-22):
- **The first terrace** (by the ramp): the **Chandlery** (rods, bait, cool boxes) and a **general store**, with
  two flats.
- **The second terrace:** the harbour **pub** in its third house; the rest are flats.
- **The third plot:** Market Street. **Panejo** sells food and drink, **Librejo** everyday things, and
  **Riparejo** hardware (`game::economy`, by the shop's model). Each has a clerk behind the counter
  (`game::counters`).
- **The last three terraces:** flats, and the second pub in the fifth (its fascia shows one).

The fish market is a shop, and the boats' berth is a dock. Island life fills them with shopkeepers,
residents, drinkers and fishers: 16 flats, up from 12.

Next (asked of Codex on the team board): Market Street shop fronts for a chandlery, a tavern, a café
and a fishmonger, so the first two terraces can become enterable shops too.

The old market hall up in the town's harbour yard (`county_town`, block (80, 80)) is now the
**Akvario de Suda Haveno**, the aquarium (`docs/aquarium.md`). The fish market is the new one on
the water.

West along the shore road from the quay is **Domo ĉe la Maro**, Verda City's old two-storey suburb house in sea-blue with dark trim, for
sale (45,000 kr) with its own garage, **Garaĝo ĉe la Maro** (`docs/garage.md`).
