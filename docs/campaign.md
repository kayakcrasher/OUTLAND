# The campaign

The campaign is the game mode that used to be called EXPLORE. You play one life on Verda, and whose
life it is, is up to you. The careers, homes, shops and gang wars all happen here.

Code: `game::campaign` (`include/outland/game/campaign/Campaign.hpp`): the story and the slot file.
`game::campaign::ArrivalUI` is the character screen, `game::HomeScreen` the slot screen and
`game::inventory::LootSave` has the slot paths. The `Renderer` places the people of the opening and
the player, shows the lines and saves the game. Tests: `outland_campaign_tests`,
`outland_arrival_tests`.

## The opening
Verda was there before the player and gets on without them. Nobody on it is their family, and no
career is laid out for them.

1. **Who are you? (KIU VI ESTAS?)** An empty slot opens the character screen: a **name** (step through
   the first and family names Verdans go by, or type one; SURPRISE ME picks for you) and a **look**
   (40 of them, men and women, every one a civilian: the figure turns beside the list). Mouse, touch,
   keys (arrows, Enter, Escape) or a controller. The look becomes the player's own clothes at the
   tailor's, free to change back into.
2. **Washed ashore at [Fora Haveno](fora-haveno.md).** The player's ship was lost off Verda. The town's
   [towboat](towboat.md) found them and they remember nothing, not even the name they have just been
   given. A new game comes round slowly from the dark, on the quay, with the towboat behind her
   **skipper** (*Ŝipestro*; nobody has given the skipper a name). USE to talk. The skipper has worked
   one thing out: the player speaks Esperanto, so they are **a Verdan who was on the way home**.
   All of this is told by [the opening film](rescue-handoff.md) (Codex's): the towboat in the storm, the
   harbour at first light, the skipper's first two lines. It plays before KIU VI ESTAS?, because the
   skipper asks the name. Without it (`OUTLAND_RESCUE` off) the skipper says them on the quay.
3. **A room and a pickup.** The skipper offers a house that stands empty up the hill (`fora_lodging`:
   furnished, with a bed to sleep in, a home to wake up in) and a **pickup on loan**, parked beside it.
   Taking the offer marks it on the map. Neither is a debt.
4. **From there the game is the player's.** They can also just walk away (60 m): no house, no pickup,
   nothing owed, and the offer still stands if they come back to the quay.

Built without `OUTLAND_FORA_HAVENO`, the same opening plays on Porto Luma's quay, with the pickup but
no house (the words still name Fora Haveno: it is a build for testing, not one to release).

### The first mission
Once the house is taken, the skipper has a favour to ask: *La longa vojo*, six boxes of fish to the shop in Fajrejo.
It can be turned down or left for later. See [long-road.md](long-road.md).

### Ron and Dario
**Ron** and **Dario** are brothers, and are who they always were: Ron a working-class *Esperantisto* in
**Okcidenta Verda**, no friend of the gangs and sad about his brother; Dario the head of **La Verda
Mano**, the Green Hand. They are not the player's uncles, and neither is on the player's way. The
player meets them by going to them, or never.

- **Ron** is at home from the first day, on his front path with his truck on the drive. The first time
  the player says hello he is glad of the company, tells them about his brother, and offers his
  **spare room** ("E - Take the room"). Take it and his house is one of the player's homes. Until the
  player has met him he doesn't phone, has nothing to say about their work and isn't at any prison gate.
- **Dario** stands in La Verda Mano's bar in downtown Verda City, his name over his head. He phones
  strangers only about a race they won; the rest is for those who join him.

### Ron and the road you take
Once they know each other, Ron keeps an eye on what the player makes of themselves. The first time
the player takes a road, he phones ("Come home...") and has his say the next time they USE beside him at home:

- **Trucker** (hired by Verda Transporto): he is happy. Honest work, good money, and he wants
  to hear about every run.
- **Cop** (sworn in at a Policio station): he is over the moon. He always wanted somebody he knows
  on the right side of the law.
- **Gang** (joined Dario's Green Hand): he is very disappointed. He doesn't shout; he says he
  expected better.

Between talks, his idle lines follow the player's current road too. Walk (or drive) away while
he is talking and the talk ends; his words don't follow the player around the island.

**Prison.** Ron waits at the prison gate with his truck for anybody he has met who isn't in a gang.
USE beside him to hear him out, then he drives the player home. Somebody who has met nobody walks out
alone. See [callouts and prison](callouts-and-prison.md).

**The ultimatum.** (For a player who has his room.) A gang member out of prison hears it from Ron:
leave the gang within 20 minutes of play, or move out. Leaving in time ends it (he
phones to say thank you). If the player is still in the gang when time runs out, he wants them
out of his house. Ron's house is no longer the player's home: they can't sleep there or wake
up there. If the player later leaves the gang, Ron phones and takes them back, and the house is
theirs again.

This state is saved in the slot: what Ron has already reacted to, the prison pickup, the
ultimatum and the time left on it, and whether he showed the player the door.

**Dario**, the head of the Green Hand, is the boss at La Verda Mano's
bar in downtown Verda City, and his name shows over his head. Talk to him to join
("The Green Hand looks after its own"). Join and he gives you the keys to
a **flat just down from the bar**: your hideout. It is a Main Street building near the bar, it
comes furnished, it counts as one of your homes (sleep there, wake there), and it shows on the
map.

The dialogue, the menus and the settings are in **English**. Verda itself is in Esperanto: its
signs, shops and places.

USE (or tapping the USE button) shows the next line. If the game is quit during a talk, the talk
starts again when the slot is next loaded.

## The chapters

Once the player is on their feet, the island is the player's, and the **chapters** give that
freedom a shape (`game::campaign::Chapters`; test `outland_chapters_tests`). Each is a few goals
across what Verda offers. Meet them all and the chapter closes: a banner, money in hand, and a word
on the phone from whoever knows the player: Ron if they have met, Dario for the Green Hand, a gang's own
crew, or the skipper for the lodger in Fora Haveno. (Nobody, for somebody who has met nobody.) A goal once met stays met (spending the money or losing a rank later
takes nothing back), and goals met early count when their chapter comes round.

| Chapter | Goals | Reward |
| --- | --- | --- |
| 1 · **Bonvenon hejmen** (Welcome home) | do 3 jobs (pizzas, loads or career jobs); earn 1,000 kr; buy something to wear; drive 10 km | 1,500 kr |
| 2 · **La vivo** (Making a living) | find your own road (a badge, a gang, the brotherhood, or a grade at Picolando, Verda Transporto or La Fiŝkompanio); move up a rank or a grade; buy a car; have 10,000 kr in hand | 5,000 kr |
| 3 · **Nomo sur Verda** (A name on Verda) | win a street race; lend a hand on the street 3 times ([street events](street-events.md)); buy a home of your own (a borrowed one and Dario's flat don't count); move up once more; earn 50,000 kr in all | 15,000 kr |
| 4 · **La fino de la vojo** (The end of the road) | the player's own road, to its end: **trucker** - a rig from the brotherhood, 25 loads, Reĝo de la Vojo; **cop** - the Gang Task Force, a Ŝosea Patrolo outpost, Leŭtenanto; **gang** - hold 3 towns, rule Verda, drive out the occupiers; **nobody's colours** - 60 jobs of any honest kind, two homes of your own, 150,000 kr earned | 50,000 kr: THE END OF THE ROAD |

On screen the chapter stays out of the way: when a slot loads or a new chapter opens, one small
line at the top right names the next goal for a few seconds, then fades. **P** opens the whole
chapter (every goal, with how far along each is) for eight seconds; P again closes it. A goal met
shows as **GOAL MET** at the top. The bag's QUESTS list every goal still to meet with a hint on where to start.
The goals met and chapters closed save with the slot (`goals=`).

Dev: `OUTLAND_DEV_CHAPTERS=N` starts with the chapters before N closed; `N+` with N's goals met as
well, so it closes at once (the banner).

## The life you build

Alongside the chapters, the **life ledger** keeps score of the life itself: five pillars (work,
home, wheels, savings, name), a stage of life from *Washed ashore* to *A pillar of Verda*,
milestones on every career that each pay a bonus once, and a payday every island morning (wages,
the gang's cut, the brotherhood's retainer, rent). The bag's QUESTS show it all under **YOUR LIFE**.
See [life](life.md).

## Save slots
CAMPAIGN on the home screen opens **three save slots**:
- A used slot shows the player's name, where they were, how long they have played and when it was saved. Tap
  it to **continue**.
- An empty slot starts a **new game**: the character screen, then the quay at Fora Haveno.
- **ERASE** (tap twice) clears a slot: its inventory, career, trucking, territory, builds and
  story.

The files are under `profiles/`. Slot 1 is `explore.loot` (as before slots existed, so older
saves carry on in slot 1, with the story behind them). Slots 2 and 3 are `explore_2.loot` and
`explore_3.loot`. Each slot has its own `.career`, `.career.trucking`, `.territory`,
`.campaign` and `.builds` files.

In `.campaign`: `name=`, `look=` (a wardrobe look's id), `loan_car=` (the pickup's id) and `room=` three
digits (Ron's room taken, Ron met, the skipper's house taken). **Older saves carry on:** a slot past the
old opening (Ron on Porto Luma's quay) keeps Ron's house and knows him; one still in the middle of it
starts at the new one. A slot with no name is shown by its place, and the player isn't called anything.

## Phone calls

In free play Ron (once the player has met him) and Dario ring now and then (the first call after about four
minutes, then one an hour of real play at most). The phone rings, USE answers and moves the call on, and most
calls end with a waypoint on the map. Each topic is said once and saved with the slot (`calls=`).
In order of priority:
- **Ron, what people say:** the island is gossiping about something the player did.
- **Dario, the badge:** the player joined the Policio.
- **Ron, a feast tomorrow:** come to the Orthodox church.
- **Dario, Sunday chapel** (Sunday morning, La Verda Mano's own): waypoint to the Baptist chapel.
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
- `OUTLAND_DEV_STORY=port|home|skip`: start on the quay, at Ron's, or with the story done.
