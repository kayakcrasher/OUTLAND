# Callouts and prison

Crimes in progress for the Policio to answer, an easier arrest, and what happens to the player who gets busted.

## Callouts (police)

An officer on the **Gang Task Force** gets **ROBBERY** and **DRIVE-BY** calls, about two times in three instead of the next job. (Before the task force, the calls are routine ones - domestic disputes, drunk drivers, pharmacy robberies: see [careers](careers.md#routine-calls-then-the-gang-task-force).) Officers may use lethal force: a suspect shot dead counts as stopped.

- **The call:** the radio gives the place (a shop or pub for a robbery, a house for a drive-by), the town, the gang and its shirts, and the getaway car: colour, model and plate ("2 Feraj Hundoj (rust-red shirts), a racing red pickup, plate VRD-472K").
- **The scene:** two of the nearest crew wait by the car (never the boss, never Verda City's casino crew). The compass and the job marker follow them. The car carries a red **SUSPECT VEHICLE · plate** label, and the men **SUSPECT**.
- **The chase:** when an officer comes within 110 m they get in the car and drive for their hideout.
  - Stay on their bumper (16 m) in a police car **with the lights on** (L) for 6 s and they pull over.
  - A wrecked or stuck car stops them too.
  - If they make it home the call is lost. If nobody comes in 7 minutes they slip away.
- **The stop:** out of the car, each man decides when an officer is within 20 m.
  - **Hands up** (most of them; nearly all after a pull-over): he stands with his hands up. USE within 3.4 m cuffs him.
  - **Runs:** he heads away on foot. Catch him (3.5 m) or wound him (under 70 health) and he gives up.
  - Shoot at them and the gang shoots back, as always.
- **Bringing them in:** cuffed, he walks behind you. Get in a police car with him close by and he climbs into the back. The call is done when both are in the car, or down. The prison's gate books them in.
- **The first call** comes with a partner, **Officer Novak**, who appears at your side and talks you through it: the shirts, the plate, the lights, hands up and USE, walk him to the car, the prison. His tips follow what's happening.
- **Pay:** 650 kronoj for a robbery, 600 for a drive-by, +10 respect (more pay with rank), then 120 kronoj and +2 respect a prisoner at the gate.

## The warden's tour

An officer's first drop-off begins with a tour. Within 200 m of the gate with prisoners in the back, **Warden Brana** shows you round. The camera glides from one view to the next: the compound, the gate, intake, the yard, the laundry and mess hall, and the cell block. Her five lines cover:

- how drop-offs work (drive up to the gate and stop);
- the pay;
- the cells and the SHU.

USE skips a line. After the tour the guards take the prisoners.

## Busted (the player)

You're arrested at one star when an officer reaches you and you're calm. You're also arrested at any level when you're on foot with **no gun in hand** and an officer is within 9 m (cycle weapons to UNARMED to give up).

1. **The ride:** "BUSTED", then black: "In the back of a Policio car - to Ŝtata Malliberejo".
2. **Booking:** a card with your **mugshot** in front of the height chart, holding a board with your **prison number**. The number is yours for good and is saved with the career. The card also shows your affiliation, the charge, the sentence and your notoriety. USE takes you to your cell, and the sentence starts. Sentences run **6 minutes** of real time (3 island hours), +4 with a record, and for a gang member +4.8 s per point of notoriety, up to 20 minutes (`Career::sentence_*`). A hit and run adds 90 s, and the SHU adds +30 s for a fight or a shank, or +60 s for a failed escape.
3. **Inside:** your cell is on the cell block's back row. The first time, a guard tells you how it works.
   - **Sleep it off:** USE at the bunk, any time, however long the sentence. The screen goes dark and you wake up at the gate, released.
   - **Do the time awake:** walk the block and the yard until your number's up. Guns stay holstered inside. Leave the walls and you're put back.
4. **The snitch (gang members):** a cellmate passes on the gang's word. A law breaker in the yard talked to the Policio, and he's marked **SNITCH** (and on the compass).
   - You have a shank: USE beside him (he stops when you come close).
   - **Put in work:** +8 respect with the gang. It also adds a record and some notoriety.
   - Then the guards drag you to the **SHU**: a solitary cell behind a steel door, with +30 s on the sentence. There's nothing to do there but lie down on the bunk and sleep out your time.
5. **Out:** whoever you know is waiting at the gate.
   - **Ron** (the campaign, anyone he has met who is not in a gang) comes every time: his truck by the gate, a few words ("There's soup"), and he drives you home. His lines differ the first time and after.
   - **Dario** comes for La Verda Mano's own. He arrives in the Green Hand's GT (the one on the island, from outside the bar) and drives you to the bar in Verda City. The GT goes back to its spot.
   - **Any other gang** sends a driver in its colours with a sedan, who drops you at the gang's base. That car is parked at the kerb out front.
   - USE hears them out a line at a time, within 4.5 m. Walk more than 120 m off and they leave without you.
   - A gang member collected from prison hears from Ron too (campaign): the ultimatum, "you leave that gang, or you leave my house", on the phone and the next time you see him. This used to come with his one prison pickup.
   - Code: `Story::pickup_lines`, `ultimatum_lines`, `dario_pickup_lines`, `crew_pickup_lines`; the Renderer's `GatePickup`; `CampaignState::dario_picked_up` (saved, `dario=1`).

## The compound

Ŝtata Malliberejo was rebuilt as a full compound: 95 x 99 m, flat ground, centre (1290, 1290), turned 45°. `tools/generate_city_kit.py` `state_prison()` builds it from the `PRISON_*` constants, which mirror `world::prison` in `include/outland/world/StatePrison.hpp`. The game code reads the header, so any change to the layout has to be made in both places. In the compound's own frame, x runs across and z runs from the gate (−) to the back (+).

**Status:** the buildings stand and can be walked in. The inmates and guards keep a daily routine, and there are workouts, yard fights, contraband and two ways out (below).

- **Outside:** a chain-link outer fence with open gate leaves, a guard booth beside the road, and the intake point at the gate, where officers drop prisoners off. The access road from La Ringa ends there.
- **Wall and towers:** a 6.5 m perimeter wall and four corner towers with searchlights and ladders. The gatehouse is a drive-through.
- **Front strip:** an admin block (two storeys), an infirmary with a red cross, an intake canopy, and an inner fence with a booth between the front and the yard.
- **Yard:** a running track, a basketball court with hoops, a weights pit (benches, a squat rack, pull-up bars, dumbbells), bleachers, picnic tables and floodlights. In the back corner are a drain grate and, outside the wall, its culvert outlet. These are marked as an escape route for later.
- **Laundry (west):** walk-in, with washers, a hamper and a truck bay by the wall.
- **Mess hall (east):** walk-in, with a serving counter and six tables.
- **Cell block (back):** a day room with steel tables, a TV, phones, the guard's desk and stairs. It has **sixteen cells** along the back wall, each with an open barred front, a bunk, a toilet and a shelf; the player's is cell 6. Walled off at the east end is the SHU: a red band, and two solitary cells behind shut steel doors.

## The prison's day

`game::law::PrisonYard` runs the day by the island clock (`phase_at()`). While you're doing time, the HUD shows what's on ("NOW: Yard time").

| Time | Phase | Where the inmates are |
|---|---|---|
| 22:00-06:30 | Lights out | in their own cells |
| 06:30-07:00, 21:30-22:00 | Count | at their cell doors, facing out |
| 07:00-08:00, 12:00-13:00, 17:00-18:00 | Breakfast, lunch, dinner | the mess hall: through the serving counter, then a seat at the tables |
| 08:00-12:00, 13:00-17:00 | Yard | gangs at the bleachers; the rest at the weights, the picnic tables or walking |
| 18:00-21:30 | Free time | half in the day room (the tables, the TV, the phones), half in the yard |

- Each inmate has a cell (two to a cell when the house is full), never the player's cell 6.
- They walk between places through the doors: their cell's doorway, the cell block's yard door and the mess hall's door. When the bell goes they walk briskly; one stopped by the player (the snitch) waits first.
- Guards: the towers, the gate and the block's desk stay at their posts. One guard walks the yard all day. The other, the rover, follows the inmates: the yard, the mess hall at meals, and the cell fronts at count, free time and lights out.
- Kept light (background actors): at each bell an inmate walks to one spot for the phase and stays there until the next bell: his reps at a bench, a seat at a table, a place on the bleachers. Only the dealer and the snitch move about mid-phase, and only the two in a fight and the guard who comes for them act.
- Not yet: the guards don't make the player keep the schedule.
- Test: `tests/unit/law/test_prison_day.cpp` runs a whole day: everyone is in place for each phase, nobody walks through a wall, and the background inmates hold their spots mid-phase.

## Yard life: workouts and fights

**Workouts.** The weights pit has six stations: three benches and the squat rack (a press), and two pull-up bars.

- Stand at one and USE for a set of 10 reps (about 16 s). You're held on the spot, and USE again racks it early, with no gain.
- A finished set builds **STRENGTH** (0-100, saved with the career): +2.5 at first, less near the top, never under +0.3.
- Five sets an island day; after that, "your arms are done for today".
- Strength makes your punches harder (×1 at 0, ×2 at 100) and takes up to 40% off the punches you take.
- Inmates work out too. About a third of the yard take a station for the phase, unless you're on it.

**Fights.**

- Inside you're always unarmed, and FIRE throws a punch (a right, every 0.55 s).
- Hit an inmate and he fights back: fists up, he closes in and swings (about 2 in 3 land, 6-12 damage before strength).
- An inmate goes down after about 100 damage. He stays down for 25 s, then gets up and goes back to his day.
- Putting one down counts as a yard win (saved; +2 respect for a gang member).
- When you're down to a quarter of your health, he stops: "You're beaten".
- Walk into another room and he lets you go.
- About every 4-8 minutes of yard or free time, two inmates go at it. The other side's man is picked first: gang against non-gang.
- No crowd: the rest of the yard carries on.
- **The guards:** the nearest guard on his feet (the yard guard or the rover) runs over, through the doors.
  - In an inmate fight he takes the one he reaches to the SHU: marched to the block door, then 150 s in the SHU's second cell. If one was knocked out, he goes for the one standing.
  - If you threw the first punch, he comes for you: the SHU and +30 s on your sentence.
  - He gives up after 35 s, or if you leave the walls.
- Poses: `characters::BodyPlay` Guard, Punch, Press, PullUp (Cheer is unused now); the knocked-out lie as `downed`.
- Dev: `OUTLAND_DEV_JAIL=x,z` puts you at that spot in the prison's frame once the guard's talk is done, and starts a yard fight 4 s later.

## Contraband

`game::law::Contraband` (`include/outland/game/law/Contraband.hpp`).

- **Cigarettes are the money inside.** They're saved with the career and kept between stays. Your first stay starts with 4 (what was in your pockets), and every man you put down gives you his 3.
- **The dealer** is a gang inmate, marked DEALER on the compass while you're inside. He's never the snitch, and he never starts yard fights. Walk up and he stops. **R** shows his next deal, and **USE** buys it:

| Deal | Price | |
|---|---|---|
| A pack of cigarettes (5) | 250 kr | "money on your books", through his cousin outside |
| Painkillers | 3 cigarettes | +40 health, taken on the spot |
| A shank | 6 cigarettes | your punches hurt 2.5x; contraband |
| A file | 10 cigarettes | for the drain's grate (escapes, planned); contraband |

- **Your cell's shelf:** USE there to stash the shank and file, or take them back.
- **Shakedowns:** every 50-110 s while you're inside (not in the SHU), the nearest guard on his feet walks over ("SHAKEDOWN" on the HUD).
  - When he reaches you: "Hands on the wall". Contraband on you is confiscated, and it's the SHU (+30 s).
  - Three times in ten they toss your cell too, and a stash there means the same.
  - Clean: "Move along".
- Out the gate, everything but the cigarettes stays behind.
- Saved: `career 12` adds the cigarettes (`career 11` added strength, the day's sets and yard wins).

## Escapes

Constants in `game::law::escape` (Contraband.hpp); the places in `world::prison` (`drain`, `culvert_exit`, `laundry_hamper`, `truck_drop`).

- **Down the drain:** at the grate in the yard's back corner, with a **file** from the dealer.
  - USE and you crouch over it, working the bolts for 12 s (USE again leaves it).
  - If any guard comes within 11 m meanwhile, you're seen. The yard's rover passes the drain on his beat, so watch his timing. A shakedown arriving catches you too.
  - Seen: the file's taken, the SHU, +60 s.
  - Done: a fade ("down through the grate, along the culvert, under the wall") and you crawl out past the back fence.
- **In the laundry:** at the dirty-laundry carts in the laundry, only while the truck calls (08:00-17:00).
  - USE and you're under the sheets. The screen dims; USE climbs out.
  - After 7 s the cart is on the truck at the gate, and 35% of the time the guard prods the laundry: found, the SHU, +60 s.
  - Otherwise the truck takes you out and you roll off down the road past the gate.
- **Out:** the sentence is over, and the career has you **escaped**: on file, +8 notoriety, +5 respect for a gang member. You're at **3 stars** wanted (more if you already were), "every patrol is looking for you". Contraband stays behind; cigarettes don't.
- If the sentence runs out mid-attempt, you're simply released.

### Not yet

- Guard keys, a weak spot in the fence, and the guards making the player keep the schedule.

## A week inside (NPCs)

- Anyone the Policio books in does **one game week** (7 island days) in Ŝtata Malliberejo. That covers a hit-and-run driver pulled over by the police and a Krimulo an officer brings to the gate. They stand in the yard with the other inmates, and a resident is off the street while inside.
- Within the first two days, inmates who aren't in a gang face a choice. Most (60%) **join one of the five gangs** for protection; they change into its colours in the yard.
- The rest get **shanked** in the yard: taken to the hospital, treated, and let out from there (not back to prison).
- Gangsters booked in are with their gang already. When the week is up, everyone left walks out of the prison gate back into their life.
- The news reports a named resident's choices: "PRISON: … joined … inside", "… shanked in the yard", "… walked out of the gate".
- Terms aren't saved: a new session starts with the yard's usual inmates.
- Code: `game::law::JailTerms`, `LifeSimulation::imprison` / `set_free`, `PrisonYard::recruit`.

## Gang shirts

Every gang wears its colours so officers can tell them apart; see [gangs](gangs.md).

## Code

- `game::mafia::Mafio`: `stage_heist`, `heists()`, `HeistStage` (Waiting, Fleeing, Stopped, Over), `surrendered`, `hold`/`held` (hands up or cuffed: asleep where the game puts him), `settle`.
- `game::career::Callouts`:
  - `dispatch` picks the scene, the crew and the car, and puts out the call;
  - `update` follows the heist, moves the cuffed, boards them and counts the suspects;
  - `to_cuff` / `cuff`;
  - the partner's lesson.
- `game::career::Career`:
  - `JobKind::Callout`, `callout`, `due_call`, `suspect_down`, `callout_failed`, `track`;
  - prison: `prison_toured`, `inmate_number`, `inside_told`, `shanked_snitch`;
  - career save version 6.
- `game::law::Justice`: `JusticeFrame::player_armed` / `player_driving` and `JusticeConfig::surrender_radius`.
- `game::law::PrisonYard`: `mark_snitch`, `pause`, `remove`, and the guard at the block's desk.
- `characters::BodyPose::hands_up` / `cuffed`.
- `ai::BotDrivers::halt` (a pull-over).
- `game::vehicles::VehicleSystem::remove` (the getaway car is towed once out of sight).
- Renderer: the booking state (the fade, the mugshot render texture, the card), the cell and SHU, the bunk and the shank, the tour camera, and the labels.

## Dev and tests

- `OUTLAND_DEV_CAREER=police:serving OUTLAND_DEV_HEIST=1` (dev builds) skips the chase. The officer lands at the scene, the getaway car is gone, and you're put next to a suspect with his hands up. Once he's cuffed you're put in the car, taken to the prison road for the tour, then to the gate.
- `OUTLAND_DEV_JAIL=1` busts you a few seconds in. Add `OUTLAND_DEV_SHANK=1` to be put beside the snitch once the guard's done talking.
- `tests/integration/law/test_callouts.cpp` covers:
  - the call (two suspects, the plate on the radio, the partner);
  - waiting, the chase and the pull-over;
  - hands up or a run, then caught;
  - cuffing, walking with the officer, boarding, the call done, booking;
  - the snitch;
  - the new save fields.
- `tests/integration/law/test_justice.cpp`: wanted for murder, unarmed, busted.
