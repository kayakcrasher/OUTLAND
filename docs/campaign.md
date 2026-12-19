# The campaign

The campaign is the game mode that used to be called EXPLORE. You play one man's life on Verda.
The career, trucking, homes, shops and gang wars all happen here.

Code: `game::campaign` (`include/outland/game/campaign/Campaign.hpp`): the story and the slot file.
`game::HomeScreen` has the slot screen and `game::inventory::LootSave` has the slot paths. The
`Renderer` places Uncle Ron and the player, shows the lines and saves the game. Test:
`outland_campaign_tests`.

## The story so far
The player comes home to Verda after years abroad in Eastern Europe. He was born and raised in
Verda City, and several of his family are in **La Verda Mano**, the Green Hand.

1. **The quay at Porto Luma.** A new game starts at the foot of the ship's brow on the cargo
   terminal's quay: the player has just come down from **Stella Maris**. The way to Uncle Ron runs
   through **Alvenejo**, the arrival hall ("BONVENON AL VERDA" over its way out), and over the
   zebra across the quay lane to the waiting area (ATENDEJO), where **Uncle Ron** waits by his red
   pickup in the pick-up bay ("Find Uncle Ron on the quay"; his name shows over his head, and the
   compass points to him). Stella Maris stays alongside until the player starts talking to him;
   then she casts off and sails, and Ron watches her go ("She's in every Monday morning... miss
   her and you wait a week"). See [the harbour](harbour.md). Ron is a working-class *Esperantisto*, proud his nephew is
   home: "You still remember Esperanto? Ahaha!" His talk on the quay is a short tour of the island
   and a quick tutorial: the port and Verda Transporto, the towns, the ranchers, the Policio, the
   map and USE.
2. **The drive home.** "Get in Uncle Ron's truck": USE beside the truck (or Ron). The screen fades
   ("Uncle Ron drives you home to Verda City...") and comes back at his house in **Okcidenta
   Verda**, the west side of Verda City. His truck is on the drive.
3. **Uncle Ron's house.** He talks straight. His brother **Dario** is a big man in the Green Hand,
   and the player's cousins run with him. Ron doesn't approve, and it saddens him, but he won't
   tell his nephew how to live. Then he gives him the house: *Bonvenon hejmen.* It becomes the
   player's home ("Uncle Ron's house"). It comes furnished, the player can sleep in its bed, and he
   wakes up there after a hospital stay.
4. **From there the game is the player's.** Ron stays at home. USE beside him for a word or two.

### Uncle Ron and the road you take
Ron keeps an eye on what the player makes of themselves. The first time the player takes a road,
he phones ("Come home...") and has his say the next time they USE beside him at home:

- **Trucker** (hired by Verda Transporto): he is happy. Honest work, good money, and he wants
  to hear about every run.
- **Cop** (sworn in at a Policio station): he is over the moon. He always wanted someone in the
  family on the right side of the law.
- **Gang** (joined Dario's Green Hand): he is very disappointed. He doesn't shout; he says he
  expected better.

Between talks, his idle lines follow the player's current road too. Walk (or drive) away while
he is talking and the talk ends; his words don't follow the player around the island.

**Prison.** The first time the player is released from prison, Ron is waiting at the gate with
his truck. USE beside him to hear him out, then he drives the player home (the screen fades). Walk
off and leave him waiting (150 m) and he goes home alone. That
happens **once**: after any later sentence, nobody is at the gate.

**The ultimatum.** If the player was still in the gang when Ron picked them up, he gives them an
ultimatum: leave the gang within 20 minutes of play, or move out. Leaving in time ends it (he
phones to say thank you). If the player is still in the gang when time runs out, he wants them
out of his house. Uncle Ron's house is no longer the player's home: they can't sleep there or wake
up there. If the player later leaves the gang, Ron phones and takes them back, and the house is
theirs again.

This state is saved in the slot: what Ron has already reacted to, the prison pickup, the
ultimatum and the time left on it, and whether he showed the player the door.

**Uncle Dario** (Ron's brother) is the head of the Green Hand. He is the boss at La Verda Mano's
bar in downtown Verda City, and his name shows over his head. Talk to him to join the family
business ("The Green Hand looks after its own - family first"). Join and he gives you the keys to
a **flat just down from the bar**: your hideout. It is a Main Street building near the bar, it
comes furnished, it counts as one of your homes (sleep there, wake there), and it shows on the
map.

The dialogue, the menus and the settings are in **English**. Verda itself is in Esperanto: its
signs, shops and places.

USE (or tapping the USE button) shows the next line. If the game is quit during a talk, the talk
starts again when the slot is next loaded.

## The chapters

Once Ron has handed over the house, the island is the player's, and the **chapters** give that
freedom a shape (`game::campaign::Chapters`; test `outland_chapters_tests`). Each is a few goals
across what Verda offers. Meet them all and the chapter closes: a banner, money in hand, and a word
from the family on the phone. A goal once met stays met (spending the money or losing a rank later
takes nothing back), and goals met early count when their chapter comes round.

| Chapter | Goals | Reward |
| --- | --- | --- |
| 1 · **Bonvenon hejmen** (Welcome home) | do 3 jobs (pizzas, loads or career jobs); earn 1,000 kr; buy something to wear; drive 10 km | 1,500 kr, and Uncle Ron |
| 2 · **La vivo** (Making a living) | choose a road (the truckers, the Policio or the Green Hand); earn its second rank; buy a car; have 10,000 kr in hand | 5,000 kr, and Dario |
| 3 · **Nomo sur Verda** (A name on Verda) | win a street race; lend a hand on the street 3 times ([street events](street-events.md)); buy a home of your own (Ron's house and Dario's flat don't count); earn the third rank; earn 50,000 kr in all | 15,000 kr, and Uncle Ron |
| 4 · **La fino de la vojo** (The end of the road) | the player's own road, to its end: **trucker** - a rig from the brotherhood, 25 loads, Reĝo de la Vojo; **cop** - the Gang Task Force, a Ŝosea Patrolo outpost, Leŭtenanto; **gang** - hold 3 towns, rule Verda, drive out the occupiers | 50,000 kr: THE END OF THE ROAD |

On screen the chapter stays out of the way: when a slot loads or a new chapter opens, one small
line at the top right names the next goal for a few seconds, then fades. **P** opens the whole
chapter (every goal, with how far along each is) for eight seconds; P again closes it. A goal met
shows as **GOAL MET** at the top. The bag's QUESTS list every goal still to meet with a hint on where to start.
The goals met and chapters closed save with the slot (`goals=`).

Dev: `OUTLAND_DEV_CHAPTERS=N` starts with the chapters before N closed; `N+` with N's goals met as
well, so it closes at once (the banner).

## The life you build

Alongside the chapters, the **life ledger** keeps score of the life itself: five pillars (work,
home, wheels, savings, name), a stage of life from *Just off the boat* to *A pillar of Verda*,
milestones on every career that each pay a bonus once, and a payday every island morning (wages,
the gang's cut, the brotherhood's retainer, rent). The bag's QUESTS show it all under **YOUR LIFE**.
See [life](life.md).

## Save slots
CAMPAIGN on the home screen opens **three save slots**:
- A used slot shows where the player was, how long they have played and when it was saved. Tap
  it to **continue**.
- An empty slot starts a **new game** on the quay.
- **ERASE** (tap twice) clears a slot: its inventory, career, trucking, territory, builds and
  story.

The files are under `profiles/`. Slot 1 is `explore.loot` (as before slots existed, so older
saves carry on in slot 1, with the story behind them). Slots 2 and 3 are `explore_2.loot` and
`explore_3.loot`. Each slot has its own `.career`, `.career.trucking`, `.territory`,
`.campaign` and `.builds` files.

## Phone calls

In free play Uncle Ron and Uncle Dario ring now and then (the first call after about four
minutes, then one an hour of real play at most). The phone rings, USE answers and moves the call on, and most
calls end with a waypoint on the map. Each topic is said once and saved with the slot (`calls=`).
In order of priority:
- **Ron, what people say:** the island is gossiping about something the player did.
- **Dario, the badge:** the player joined the Policio.
- **Ron, a feast tomorrow:** come to the Orthodox church.
- **Dario, Sunday chapel** (Sunday morning, not a cop): waypoint to the Baptist chapel.
- **Ron, Sunday** (Saturday evening or Sunday morning): church with him.
- **Dario, the race** (after winning a street race): come to La Verda Mano's bar.
- **Ron, the race** (owns a car, never raced, evening): Fulmo's meet on the ring road.
- **Dario, family** (joined La Verda Mano): chapel on Sunday.
- **Ron, soup** (after half an hour): come by the house.

The calls wait while the player is racing, paused or in a menu. Street races and wins are saved
too (`races=raced,won`). Code: `game::campaign::Phone`; tests `tests/unit/campaign/test_phone.cpp`.
Dev: `OUTLAND_DEV_PHONE=1` rings within five seconds.

## Saving
- **Autosave:** every two minutes of free play, and at every step of the story. "Autosaved" shows
  at the bottom right. The career, territory and trucking also save themselves whenever they
  change.
- **KONSERVI LUDON** (SAVE GAME) in the pause menu saves now.
- Quitting to the menu saves too.
- A continued game puts the player back where they were saved: on foot at that spot, or at the
  car's spot if they were driving.

## Dev
- `OUTLAND_DEV_SLOT=N`: CAMPAIGN goes straight into slot N.
- `OUTLAND_DEV_STORY=port|home|skip`: start on the quay, at Uncle Ron's, or with the story done.
