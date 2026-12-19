# Street events

Street events are small surprises that come up as a Policio officer roams Verda (Explore, off
duty). Only players on the cop road get them; truckers, gangsters and civilians are not interrupted
by them (James's call, December 2026). Chapter 3's "Lend a hand on the street 3 times" goal is a
cop's goal for the same reason; everyone else gets "Do 25 jobs" in its place. They
are handled by `game::street::StreetEvents`, and tested by `outland_street_events_tests`.

The first comes about 80 s into a session. After that, a new one comes up 2–5 minutes after the
last began, 110–520 m from the player, at one of the island's shops, pubs or houses (the same scenes
the Policio's calls use).

When one comes up, a horn sounds and the news strip names it. A card under the money shows what
it is, where and how far, and a yellow mark on the compass points at it, following the thief's car
or the mugger on the run. If the player never comes within 140 m, it passes by on its own after
five minutes. Once the player is in it, walking more than 420 m away ends it.

None come up while the player is on duty, in prison or being booked, in an endgame fight, or
during the campaign's opening story.

| Event | What happens | Pays |
| --- | --- | --- |
| **MUGGING** | A man robbing someone outside a shop or house. Close in and he runs (catch him, or wound him) or pulls his gun. Stopped either way, the victim pays. | 220–420 kr |
| **CAR THIEF** | A car stolen from the kerb, driving off by road. Ram it or shoot it until it's badly damaged and he bails out, then stop him. If he reaches his goal far off, he's away. | 380–580 kr |
| **STRANDED DRIVER** | A car at the kerb with a flat, its driver beside it. Walk up and **USE** (*Change his wheel*), then stay close for 4 s. He pays and drives on. One in four is a **setup**: halfway through, he and two friends from the house pull guns. Beat all three for twice the pay. Shoot an honest driver and he runs, with no reward. | 140–240 kr (setup: double) |
| **AMBUSH** | Only at the wheel: three gunmen waiting by a scene up the road ahead. Within 95 m (or shot at) they open fire. Put them down for the cash on them, or drive through and get away. | 420 kr |
| **CASH VAN** | An armoured van crashed outside a shop, four money bags on the pavement. Walk over a bag to grab it. It's **robbery**, a two-star crime if anyone sees, and the two guards fight for the money once the first bag goes. | 260 kr a bag |

## Fair play

- **Self-defence:** while an event's bad guys are fighting, the player's shots are self-defence,
  not a crime. The cash van is the exception: taking the money is a crime.
- **Hostility:** the bad guys fight the player only. The gangs and everyone else leave them be.
- **Who they are:** the three bodies are ordinary men (Easy bots: two pistols and an SMG),
  hidden between events and put away once the player is 90 m off. Leftover cars are towed once
  they're out of sight, except a recovered stolen car, which stays for whoever wants it.

## Campaign

Every event seen through counts toward chapter 3's goal *Lend a hand on the street 3 times*.
The count is saved with the slot (`street=` in the `.campaign` file).

## Dev

`OUTLAND_DEV_STREET=mugging|thief|stranded|ambush|van` brings that event about 5 s in.
