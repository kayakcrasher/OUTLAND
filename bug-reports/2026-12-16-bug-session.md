# Bug session — 2026-12-16

Collected as backlog, then "go" given. Status per item below.

## 1) Sign clutter — [FIXED]
Pics: `pics/01-sign-clutter-road.jpg`, `pics/01-map-context.jpg`
Location: ring highway just west of the Ranĉo Montaro junction (Espera–Verda road), heading E/NE.

Seen in the shot:
- Two green gantry/roadside signs on the left overlap each other (one in front of the other, same spot).
- The second green sign's text reads as garbled ("GIS REVIDO!").
- White distance sign on the right ("Bovbazaro de Porto ... 1.3 km / Verda 2.3 km") sits close to the same stretch, so three signs land in one view.
- More signs further up near the junction add to the pile.

## 2) Traffic pile-up at La Ringa — interchange dip — [FIXED]
Pics: `pics/02-la-ringa-ramp-dip.jpg`, `pics/02-la-ringa-highway-backup.jpg`, `pics/02-la-ringa-lot-queue-a.jpg`, `pics/02-la-ringa-lot-queue-b.jpg`
Location: La Ringa truck stop off the highway (Training Arena, around TUE 17:50–18:12).

Seen in the shots:
- The interchange ramp makes a bad dip down into the La Ringa lot. The ramp looks sunk below the surrounding ground, with the guardrail posts following it down.
- AI traffic jams solid: a long line of red sedans plus blue cars and trucks, from the parking lot up the ramp and out onto the highway.
- The queue spills back onto the highway main lanes (a row of red cars stopped in the far lanes).
- Queued cars sit diagonally across the parking stall lines, not in a lane.
- Likely cause to check later: cars can't get over the dip/onto the ramp, or have no exit path from the lot, so they stack.

Side note (not a bug, later task): redo the La Ringa building ("La Frateco de Kamionistoj" / "La Ringo").

## 3) Grass in road — [FIXED]
Pics: `pics/03-grass-in-road.jpg`, `pics/03-map-context.jpg`
Location: Ranĉo Montaro junction (ring highway × Espera–Verda road), heading SW (~214°), MON 09:57.

Seen in the shots:
- Grass shows through the dark asphalt access road where it meets the raised highway: a green patch sits in the road surface at the joint with the embankment.
- The access road also looks like a flat dark plane laid on the grass, with no shoulder or blend into the highway edge.
- Related: `pics/02-la-ringa-highway-backup.jpg` shows a grass island poking through the La Ringa ramp loop too. Probably the same ground-over-road problem.

## 4) Police car + bus stopped in live lane, cop on foot — [FIXED]
Pics: `pics/04-police-bus-stop.jpg`, `pics/04-map-context.jpg`
Location: Espera–Verda road, near Bovbazaro de Porto Luma, player heading S (~185°), MON. A HOSPITAL tag shows on the HUD.

Seen in the shot:
- Police car stopped dead in the oncoming travel lane, with no shoulder used.
- Bus stopped right behind it, nose touching or clipping the police car's rear, with zero gap.
- Officer on foot standing on the embankment edge next to them.
- It reads like a traffic stop done backwards: the cop car sits in front of the bus it "pulled over", both block the lane, and nothing tells the player what's happening.
- To check later: is this a police pull-over of an NPC (stop logic + parking spot), a crash the bus caused, or a cop chasing the player who got out?

## 5) South Verda City ends short — add a few blocks — [FIXED]

Fixed with Kvartalo Verdana, the Verdan quarter: the empty pockets inside La Levita's south
curves are levelled, and Strato Arkada (downtown's south street, z = 252, carried out each side)
is lined with two new Verdan models from the city kit: Arkada Bloko, the arcaded housing block
(4 storeys, arcade, terraces, green roof, belvederes) and Insula Domo, the island house (loggia
of arches, star tiles, green shutters, belvedere). 4 blocks and 18 houses, all enterable homes
with loot. Screenshot: pics/05-verdan-quarter.png.

Pic: `pics/05-verda-south-edge.jpg`
Location: south edge of Verda City (Green Core), where the south road leaves for Suda Haveno.

Requested:
- Add a few more city blocks on the south side to "top it off". The grid currently stops ragged at the bottom, well short of the Green Core boundary, so the city doesn't fill its own zone.
- New blocks should line up with the existing street grid and the south road ("match the train" — read as *terrain/zone edge*; confirm if a train line was meant).

Side observations from the same pic (map labels, possibly fold into #1 clutter):
- "CAR THIEF" / "UNCLE DARIO" mission tags stack on top of another hidden label (yellow "...LE]" peeks out behind).
- "Ranĉo Suno" and a "...vigilo" label print over each other east of the city.
- Zone names (ZONO Ferarbaro / Iron Forest, Green Core) run under the city grid and icons.

## 6) Sand patch painted over Suda Haveno promenade and road — [FIXED]
Build: fresh Android test build (branch claude/charming-sagan-7n7ess, 9dabbb0)
Pics: `pics/06-suda-haveno-sand-on-promenade.jpg`, `pics/06-map-context.jpg`
Location: Suda Haveno waterfront (new harbour), heading E (~107°), MON 11:32.

Seen in the shot:
- A flat beach-sand shape lies on top of the cobblestone promenade and spills onto the asphalt road: sand where there should be paving. Same family as #3 (ground showing through road surfaces).
- Phone run (fresh phone save, 250 kr). Not lost progress.

Map side notes (same as #1/#5 label clutter): "UNCLE DARIO" tag covers the "Ranĉo ..." label; the Verda label is garbled under icons; Ferarbaro/Verdkerno zone names overlap the city.

## 7) Map labels overlap — [FIXED] (confirmed by user)
Pics: `pics/01-map-context.jpg`, `pics/03-map-context.jpg`, `pics/04-map-context.jpg`, `pics/05-verda-south-edge.jpg`, `pics/06-map-context.jpg`
Seen on both laptop and Android, full map and zoomed map. Collected from the side notes under #1, #5, #6:
- Mission tags ("CAR THIEF", "UNCLE DARIO") sit on top of place names and each other; a hidden yellow tag peeks out behind them.
- "Verda" city label is garbled under the city icons and the yellow "...LE]" tag.
- "EXPORT" tag covers "Ranĉo Pinaro" / Verda west labels.
- East of Verda: "Ranĉo Suno" and "...vigilo" print over each other; "Porto Luma" label runs into its town grid.
- Zone names (ZONO Ferarbaro / Iron Forest, Verdkerno / Green Core, Marĉfluo) run under city grids, roads and icons.
- Wanted: labels that push apart, hide or shrink instead of stacking, with mission tags taking priority over minor place names.

## 8) Smugglers' dock is cut off from Suda Haveno — make it a normal dock — [FIXED]

Fixed: the lone jetty and its dirt track off the beach are gone. Fiŝista Kajo, the fishers' jetty
(the same working dock Porto Luma has: trawlers alongside, fish boxes, nets, a fish stall), now
runs off the east end of the new harbour quay, its deck level with the quay, so the harbour lane
leads straight onto it: one waterfront. Smugglers still land there after dark (the contraband
run picks it up as before). Screenshot: pics/08-fishers-jetty.png.
Build: phone run, fresh test build
Pics: `pics/08-smugglers-dock.jpg`, map: `pics/06-map-context.jpg` (player arrow at the dock, SW of Suda Haveno)
Location: the beach west of the Suda Haveno harbour, heading SE (~157°), MON 11:53.

Today: a lone dirt track runs over the grass and down the beach to a small timber pier, separate from the town and the new harbour quay right next to it.

Wanted:
- Connect it to this part of town: a proper paved road/promenade link to the Suda Haveno harbour streets instead of the dirt track.
- Make it a normal working dock (boats, cargo, bollards, lights, people) that happens to have some smugglers on it, not a hidden "smugglers' dock".
- Look into expanding it, e.g. joining it up with the harbour quay into one waterfront. Ties into the v0.5 fishing/boats plan.

Side notes from the same shot:
- The green roadside sign reads "GIS REVIDO!" again (same garbled text as #1, so it's the sign itself, not one spot).
- Ambush mission text shows twice at once: the yellow mission panel top-left AND a full-width banner over the middle of the screen, covering the car.

## 9) Mission text shown twice, banner covers the car — [FIXED]
Build: phone run, fresh test build
Pic: `pics/08-smugglers-dock.jpg`
Seen: when the STREET · AMBUSH job started, the same text appeared in two places at once:
- the yellow mission panel top-left ("STREET · AMBUSH · 230 m / Gunmen waiting on the road ahead...")
- a full-width banner across the middle of the screen ("AMBUSH: Gunmen waiting on the road ahead...") sitting right over the player's car.
Wanted: show it once. Keep the panel; make the banner short (just "AMBUSH"), brief, and placed where it doesn't cover the car or touch controls.

## 10) HIGH PRIORITY: car sinks and gets wedged at the edge of a paved lot — [FIXED]
Build: phone run, fresh test build (includes the "stuck recovery" fix, still happened)
Pics: `pics/10-car-stuck-in-lot-edge-a.jpg` (12:32), `pics/10-car-stuck-in-lot-edge-b.jpg` (12:34), `pics/10-map-context.jpg`
Location: by Ranĉo Kanoj, where the south road meets the ring road (map arrow), heading NW (~327–334°), MON 12:32–12:34. Next to a big paved parking lot beside the road.

Seen in the shots:
- The player's pickup sits at 0 km/h, tilted ~20°, with one side sunk below the grass line where the dark paved access area meets the terrain.
- Two minutes later it's still wedged, now at a steeper angle: it rocks but can't drive out.
- The paved area is a flat slab laid over sloping ground, so its edge leaves a step/seam that the wheels drop into. Same family as #2 (La Ringa dip) and #3/#6 (ground vs road surface mismatch).
- Stuck recovery didn't kick in (or doesn't cover this case).

Wanted: paved pads and lots blend into the terrain (no step or hole at the edge), the car can't fall into the seam, and if it does, recovery gets it out.

Side note: banner "La Ora Ankro are driving on Montaj Lupoj in Espera" sits over the bottom-middle of the screen, close to the speedometer (gang news, fine as content).

### #10 follow-up (user + read-only code look, no changes made)
- User: the car **can't reverse** out, but it **can drive forward**. It just looks very goofy sitting sunk and tilted. Lower severity than "stuck", but the reverse failure is its own problem.
- Likely the lot is a **highway freight yard** (`src/dev/VerdaWorldKit.cpp` ~2940–2990, branch charming-sagan): each town gets one beside its highway. The 68 m `parking_lot_68.glb` is placed at the terrain height sampled at **its centre only** (`TerrainHeight::sample(centre)`), so on sloping ground one edge floats and the other is buried. That leaves the step the car falls into.
- Same pattern to inspect when we go (17 `parking_lot_68` placements): freight yards (one per town), the Verda Transporto depot lots (sampled at one point, -560/-54), the Suda Haveno quay lot, town parking blocks, and the La Ringo rest areas (these use a levelled pad, so probably fine; compare them).
- Fix direction: give every roadside lot a levelled pad like the rest areas (`rest_area_flat`/`rest_area_blend`), or a concrete skirt/bank to the land, and check the drive-in aprons (`HighwayNetwork::drive_ins`) the same way.

### Idea: a facility for each roadside lot (design later)
User asked to look into designing a facility to go with these spots, so a bare lot isn't just a slab by the road. Options to weigh:
- Freight yard office + weighbridge + loading dock (ties into trucking jobs).
- Small truck stop: diesel island, snack kiosk, toilets, a few rig bays (lighter cousin of La Ringo).
- Town-specific: fish/cold store near Suda Haveno (fishing in v0.5), timber yard near Ferarbaro, farm co-op near the ranches.

## 11) Freight rig drives through the player's car; can't rob or steal it — [FIXED]
Build: phone run, test build
Pic: `pics/11-semi-truck-no-rob.jpg` (MON 13:13, on a mugging callout, east of Verda)

Seen: the player parked in front of a Verda Transporto semi to stop it. The rig drove straight through the car. The player couldn't rob it or get into the cab.

Cause (code):
- `Freight::update`: a rig held up for 20 s by a stopped car started "edging round" it for 10 s by ignoring stopped cars. A rig follows its line and can't steer, so edging round meant driving through, the player's own car included.
- A running rig is moved kinematically (`VehicleSystem::glide`), and `VehicleSystem::nearest` skips kinematic vehicles, so USE never found the cab.

Fix:
- A rig never drives through the player's car, nor any car within 120 m of the player. It stops behind it and waits. It still edges past a stalled car out of sight.
- A rig stopped on its run (held up, or at a stop) can be boarded (`VehicleSystem::set_boardable`). USE pulls the trucker out: "the rig and its load are yours". It counts as assault and car theft.
