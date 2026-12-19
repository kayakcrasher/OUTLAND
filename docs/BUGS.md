# OUTLAND Bug Log

Bugs reported by the player during playtesting. Other Claude sessions: read this
before working on a fix, and when you fix one, move it to **Fixed** with the
commit hash.

## Format

```
### BUG-### — Short title
- **Reported:** YYYY-MM-DD
- **Version:** game version / build if known
- **Platform:** PC / Android / LAN etc.
- **Area:** system or location (e.g. vehicles, Battle Royale, harbour)
- **Severity:** crash / blocker / major / minor / cosmetic
- **What happens:** player's description
- **Expected:** what should happen
- **Repro steps:** if known
- **Notes:** suspected files, related docs, screenshots
- **Status:** open / in progress / fixed (commit)
```

> **Which code the build runs:** the playtest build includes boats, marinas and the Suda Haveno
> harbour, which are **not on `main` yet**. They live on branch `claude/nifty-bell-8bcuw9` (built on
> `claude/charming-sagan-7n7ess`). File and line references below point at that branch.

## Open

### BUG-001 — Moored fishing boats look crude and unfinished
- **Reported:** 2026-12-16
- **Version:** current Android build
- **Platform:** Android
- **Area:** Suda Haveno harbour (and every trawler/rowing boat prop), boat models
- **Severity:** major (visual quality)
- **What happens:** Player: "Boats need a lot of work." From the screenshot (quay by the lighthouse):
  - Each hull is one flat box: no shaped bow, no taper, no sheer line, no keel. It reads as a slab, not a boat.
  - The masts, outrigger poles and gantry legs are bare thin boxes that look like posts sticking out of
    the water, not connected to the boat. No rigging, booms or crossbars tie them together.
  - The wheelhouse is a plain white cube with a flat red lid on top.
  - The boats are static: they don't bob or sway on the water.
  - The rowing boat is a single white box.
- **Expected:** Recognisable small trawlers and a rowing boat: a shaped hull (pointed bow, rounded or
  transom stern, sheer), a proper wheelhouse, rigging and booms connecting the outriggers, and ideally
  a gentle bob on the water.
- **Repro steps:** Go down to Suda Haveno's quay (the lighthouse) and look at the moored boats.
- **Notes:**
  - Location is actually **Suda Haveno's harbour** (Kajo de Suda, the lighthouse on the breakwater).
  - All trawlers share one builder: `fishing_boat()` in `tools/generate_city_kit.py`. Suda Haveno places
    them as `suda/trawler_{blue,green,yellow}.glb` (`trawler()`), and the fishers' jetty bakes three into
    `civic/fishers_jetty.glb` (`fishers_jetty()`). Fixing `fishing_boat()` fixes all of them; then
    regenerate the city kit.
  - Rowing boats: `rowing_boats()` (`suda/rowing_boats.glb`) and the single box in `fishers_jetty()`.
  - The aluminium boat in `boat_trailer()` may need the same treatment.
  - Placement: `suda_harbour()` in `src/dev/VerdaWorldKit.cpp`. Bobbing would need the boats drawn as
    moving props, not static kit pieces.
  - The rideable boats on nifty-bell ("restyled boats", commit 44c2981) are separate from these
    moored props. Check them too.
- **Status:** open


### BUG-002 — Net-drying racks on Suda Haveno quay look like random green boards
- **Reported:** 2026-12-17
- **Version:** current Android build
- **Platform:** Android
- **Area:** Suda Haveno harbour, the quay (Kajo de Suda), east end in front of the Kajstrato terraces
- **Severity:** minor (visual / reads as junk)
- **What happens:** Player: "wtf is this? It's not even useful in any way." Down the middle of the
  quay stands a line of wooden frames holding flat, solid dark-green and brown panels, with green and
  brown blocks on the ground between them. They read as chalkboards or fences in the way, not as nets.
- **Expected:** Clearly fishing nets hung to dry (draped, see-through mesh, floats, sagging), or move
  them out of the walkway, or replace them with something that reads at a glance. It's also worth
  giving them a purpose (e.g. part of a fishing activity), since the player called them useless.
- **Repro steps:** Suda Haveno → down the ramp to the quay → walk east along the quay.
- **Notes:**
  - It's the "net racks at the east end" loop in `fishing_quay()`, `tools/generate_city_kit.py` on
    nifty-bell (~line 6670): 4 racks, each two timber frames with a `net`/`net_brown` panel drawn as an
    opaque flat box, plus "a net in a heap" (the blocks). Baked into `suda/fishing_quay.glb`.
  - The nets need a mesh/alpha texture (or a draped shape with floats) instead of `flat()` colour.
  - They sit right on the walkway in front of the terraces' shopfronts; consider pushing them to the
    quay edge or into a corner.
- **Status:** open

### BUG-003 — Suda Haveno harbour ramp road cuts diagonally across the grass, ignoring the town grid
- **Reported:** 2026-12-17
- **Version:** current Android build
- **Platform:** Android
- **Area:** Suda Haveno, the road from the town's south street down to the harbour quay
- **Severity:** major (layout looks wrong)
- **What happens:** Player: "WHY? Why not just use the grid to make the road down. This looks goofy!"
  The ramp road leaves the south street at an odd point between avenues and runs off at a long
  south-west diagonal across open grass. It lines up with nothing in the town's street grid and has
  no kerbs, pavement, lamps or verge.
- **Expected:** The road down to the harbour follows the grid. Carry one of the town's north-south
  avenues straight on south from the south street down the slope (switchbacks or a stepped
  descent if it's too steep), meeting the quay lane at a square T-junction. Give it the same
  street dressing as the town's streets (pavement, lamps).
- **Repro steps:** Suda Haveno → south edge street → look south/south-west toward the sea.
  Screenshot at roughly 164 m E, 1933 m S (Marĉfluo), during the Ambush street job.
- **Notes:**
  - Layout: `include/outland/world/VerdaLayout.hpp` (~line 139 on nifty-bell):
    `suda_ramp_top{220, 0, 1920}` → `suda_ramp_foot{70, 0, 2110}`: 150 m west over 190 m south.
  - Town centre is (300, 1800), avenues at x = 300 ± 40 and ± 120 (180, 260, 340, 420); x = 220
    sits between avenues 180 and 260.
  - Road built in `suda_harbour()`, `src/dev/VerdaWorldKit.cpp`: the two `town->roads.push_back`
    calls (ramp, then the quay lane from the foot). The terrain cut for the ramp follows the same
    constants in `src/world/terrain/TerrainHeight.cpp`. Move both together.
  - Watch the Kajstrato terraces: `cx = 120 + 26k` (k=0..5, ~24 m wide each, so x ≈ 108–262) along the
    back of the quay. An avenue coming straight down at x = 260 runs into the last terrace. x ≈ 275–290,
    or x = 340 turning west onto the quay lane, would stay clear. Or shift the terraces.
  - The quay is ~32 m below the town (pad 35 m up, quay sea_level + 3). Over ~170 m that's a ~19%
    straight grade, so a grid-aligned dog-leg or switchback may be needed.
- **Status:** open

## Fixed

_None yet._
