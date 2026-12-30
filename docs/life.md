# Via vivo: the life you build

The campaign is about coming home and building a life on Verda. The chapters give the story its
shape. The **life ledger** shows what the player has made of it: the pillars of their life, how
far they've gone on every career, and the pay that comes in each morning.

Code: `game::campaign::Life` (`include/outland/game/campaign/Life.hpp`,
`src/game/campaign/Life.cpp`). It reads the same snapshot as the chapters (`campaign::Progress`,
filled by `chapter_progress` in `Renderer.cpp`), so nothing is counted twice. Test:
`outland_life_ledger_tests`.

Status: implemented and unit-tested (`outland_life_ledger_tests`, `outland_phone_tests`). The
bag's panels and payday (with the Sunday line) have been checked in the running game. What
residents say about you is covered by the unit tests only.

## The five pillars

Each pillar runs from 0 to 100. The bag's QUESTS shows them under **YOUR LIFE**, with what each is
made of.

| Pillar | Made of |
|---|---|
| **WORK** (Laboro) | The best ladder you stand on: a gang, the Policio, the brotherhood, Picolando, Verda Transporto or La Fiŝkompanio. Starting a ladder is worth 20, and every grade up adds 20 (Verda Transporto's and La Fiŝkompanio's four grades top out at 80). |
| **HOME** (Hejmo) | A borrowed roof (the skipper's house in Fora Haveno, or the room at Ron's) is 10, and none is 0. A home of your own is 40, and every other one adds 15, up to 70. On top of that comes what they cost, up to 30 more. |
| **WHEELS** (Radoj) | With no car, the km driven (up to 20). A car of your own is 40, and every other one adds 15, up to 80. The miles add up to 20 more. |
| **SAVINGS** (Ŝparaĵoj) | Kronoj in hand: a quarter of the way for every tenfold. 100 kr is 0, 1,000 kr is 25, 100,000 kr is 75 and a million is 100. |
| **NAME** (Nomo) | Street races won (6 each, up to 30) and good turns on the street (5 each, up to 30). On top comes the respect on your road, or your notoriety if that is higher (up to 40). |

## Life stages

The average of the five pillars is the life score. It sets the stage of life:

| Stage | Score |
|---|---|
| Washed ashore | 0 |
| Finding your feet | 10 |
| Making a living | 25 |
| Settled | 40 |
| Somebody on Verda | 60 |
| A pillar of Verda | 80 |

The first time you reach a stage, the phone rings and Ron has a word, if you
have met him. The best stage you
have reached is saved, so spending your savings doesn't make him say it again.

## Career milestones

Every career has milestones. Each one pays a bonus once, from whoever is pleased with you. The
toast at the top shows it (**PICOLANDO: Make Rapidulo +500 kr**). In the bag, each career you've
started has a line with your standing, the milestones met and the next one. Careers you haven't
started are listed under **OTHER ROADS**, with where to begin.

| Career | Milestones (bonus, kr) |
|---|---|
| **Picolando** | first delivery (100); Liveranto (250), Rapidulo (500), Ĉefliveranto (1,000), Stelo de Picolando (2,000); 10 hot in a row (750); 10 party orders (1,000) |
| **Verda Transporto** | first load (150); Ŝoforo (400), Sperta ŝoforo (1,600), Ĉefŝoforo (3,600); 100 loads (5,000) |
| **La Fiŝkompanio** | first trip landed (150); Fiŝisto (400), Sperta fiŝisto (1,600), Ĉeffiŝisto (3,600); 50 trips (5,000) |
| **La Frateco** | join (500); a rig of your own (500); a raise won on strike (750); Ŝosea Lupo (2,500); every raise the union can win (2,000) |
| **Policio de Verda** | join (300); Patrolano (750); the Gang Task Force (1,500); 25 prisoners booked (2,500); a Ŝosea Patrolo outpost (2,000); Komisaro (6,000) |
| **La Mafio** | join a gang (300); earn your bones (500); Kapo (1,500); hold a town (2,000); Estro (6,000); rule Verda (10,000) |
| **The street** | a street race won (500); 10 races won (3,000); 10 good turns on the street (1,500) |

A milestone, once met, stays met. Rank milestones count only on the road you're on when you reach
them.

## Payday

Every island morning at 07:00, the day's pay goes into your wallet. If you sleep through to
morning, you wake up to it. The screen shows **PAYDAY +… kr** and what it was for. The bag shows
what tomorrow's will be.

| From | Pay a day |
|---|---|
| **The Policio** | a wage by rank: 300 / 450 / 650 / 900 / 1,200 kr. A Gang Task Force officer gets 150 kr more. |
| **A gang** | the family's cut: 140 kr for every town the gang holds, +25% a rank. No turf, no cut. |
| **La Frateco** | the brotherhood's retainer by rank: 100 / 175 / 250 / 350 / 500 kr |
| **Rent** | Every home you bought, except the dearest (the one you live in), is let out. Each pays 2% of what it cost every day. |

Picolando, Verda Transporto and La Fiŝkompanio pay by the job, so they add nothing to payday.

**The day in review.** Payday also says what you did since the last one: *Yesterday: 6
deliveries, 2 loads hauled, 1,840 kr earned and 14 km driven.* It's shown even on a day with no
pay. On Sunday mornings the line ends with the island's saying: *if it can wait until Monday, it
will wait until Monday.* Loading a save
doesn't pay out: the first morning after you load does.

## The island knows you

People talk about the life you're building (`campaign::remark`).
- **Residents you stop to talk to** say something about what you're known for about half the
  time. This includes the badge or your gang's colours (and, if you're notorious, fear), the
  Picolando driver, a rig on the highway, the brotherhood, the ring-road races and your good turns
  on the street. It also covers the houses you own, the money, the cars, and how far you've come
  (a newcomer is "the one the towboat brought in").
- **The named Verdans** fit it in every third talk, after their usual greeting.
- **Ron phones** about the work, once each, if you have met him:
  - when you make Rapidulo at Picolando;
  - when Tomaso Rado at the depot puts in a good word (Sperta ŝoforo, unless you're a brother);
  - when you join the brotherhood;
  - when you join the Gang Task Force;
  - when you own two homes.

## Picolando on the HUD

The order panel at the top right shows your grade, and **STREAK xN** while a hot streak runs. A
party order is marked at the pick-up.

## The QUESTS panel scrolls

The bag's QUESTS panel now clips what doesn't fit instead of dropping it. When there's more, the
panel says *more below - scroll* and shows a scroll bar. Scroll with the mouse wheel or **Page Up**
/ **Page Down**, or drag a finger on the panel (`game::inventory::LootUI`).

Other fixes to the panel:
- Status lines wrap like the rest of the note, instead of running off the edge.
- On a wide screen, the panel stops above the bag's PREV / NEXT buttons, so NEXT no longer
  covers it.
- It's written in the signs' font (`SignRenderer::font`), so Esperanto letters (Ĉefliveranto,
  Ŝosea Lupo, Vestaĵejo) show properly. raylib's default font printed them as `?`.

## Saving

The life ledger saves with the chapters' goals in the slot (`goals=`), as `life_…` ids: the
milestones met, `life_stage1` to `life_stage5` for the stages reached, and `life_ledger` once the
ledger has run on the slot.

**Older slots** (no `life_ledger`) catch up quietly. On the first check, everything the player has
already done is marked as met, without paying a bonus or phoning, so an old save doesn't land a
lump sum. The toast says *YOUR LIFE: N milestones already behind you - see the bag*. From then on,
new milestones pay as usual.
