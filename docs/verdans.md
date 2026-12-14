# The Verdans

The Verdans are the island's own people: a hand-written cast. Each one has a name, a trade, a town, a temper and their own things to say. Each wears a body from the PSX character pack (`assets/verda/characters/psx`) in clothes of their own. Everyone else on the island is generated (`game::life::build_island`). The Verdans live among them, keep the same hours and are drawn the same way, but you can tell them apart by their clothes and by what they say.

## Meeting them

- Walk up to a Verdan and look at them. The prompt names them: **E - Talk to Marta - you haven't met**. The line above it says who they are and what they're doing ("Marta Kovač, publican - at work (the pub in Verda)").
- **The first talk** is their introduction.
- **After that**, each talk opens with a greeting in their temper and then one of their own lines, in turn. At night it's "Late, isn't it?". A gruff one at work tells you to be quick.
- **Frightened** (shots nearby), they won't chat. Each temper says so in its own way.
- **On the fourth talk** they call you a friend. Some hand over a gift of kronoj (the `gift` column). After that the prompt and the name line say **friend**.
- **They remember you:** each profile keeps how often you've talked to each Verdan, next to the career save (`<profile>.career.verdans`).
- E talks to the person you are **facing**, not just whoever is nearest, so you can pick one out of a crowd.

## The cast

| Who | Town | Trade | Temper |
|---|---|---|---|
| Marta Kovač | Verda | publican | warm |
| Tomaso Hribar | Porto Luma | dockworker | gruff |
| Ilona Novak | Verda | clerk at the records office | chatty |
| Pavlo Zelenko | Espera | potato farmer | shy |
| Lidia Marek | Suda Haveno | shopkeeper | proud |
| Jozefo Bartoš | Roka | mechanic | wry |
| Agata Horvat | Verda | doctor | warm |
| Father Stefano Lazar | Verda | pastor | warm |
| Nadja Kralj | Porto Luma | out of work (was a crane driver) | wry |
| Vilhelmo Rus | Pinejo | retired teacher | chatty |
| Roza Babić | Sablovalo | goat farmer | gruff |
| Damjan Petek | Verda | cannery shift lead | proud |
| Mirela Vuk | Suda Haveno | post office clerk | shy |
| Emil Kos | Ranĉo Verdaj Kampoj | rancher | wry |

## How they get a home

`game::life::seat_verdans` (called through `LifeSimulation::seat_cast` after the island is built) gives each Verdan a resident of their town:

- It prefers someone in the Verdan's own trade.
- It never picks a police officer or a Krimulo.
- It never picks the same resident twice.

The Verdan takes over that resident's home, workplace, haunts and days, and replaces their name and body. The choice is fixed by the Verdan's id, so the same map always seats them in the same homes. A Verdan whose town has nobody free is left out; the log line `OUTLAND Verdans: n of m at home` says how many found a place. On the published map all fourteen do, thirteen of them in their own trade. Roza ends up "out of work" because Sablovalo has no farm job, which suits her: the goats are her own.

## Making your own

The roster is `assets/verda/characters/verdans.tsv`, one Verdan per row, tab-separated:

| Column | What |
|---|---|
| `id` | a short unique key (`marta`); it names the outfit and the save entry |
| `first`, `family` | their name |
| `body` | a civilian body id from `character_manifest.tsv` (`character_07`, `character_female_09`, ...). The `female` bodies are women |
| `tint` | the colour of their clothes, `#rrggbb`; `-` keeps the body's own |
| `town` | a settlement id from the map (`capital_verda`, `port_luma`, `south_haven`, `west_roka`, `village_espera`, `hamlet_pinejo`, `ranch_kampoj`, ...) |
| `occupation` | `mechanic`, `dockworker`, `factory`, `shopkeeper`, `publican`, `pastor`, `doctor`, `clerk`, `farmer`, `retired` or `unemployed` |
| `temper` | `warm`, `gruff`, `chatty`, `shy`, `proud` or `wry` |
| `gift` | kronoj they give you when you become friends (0 for none) |
| `intro` | what they say the first time |
| `lines` | the rest, separated by `|`, said in turn |

After adding or changing a row, run `python3 tools/generate_verdan_outfits.py` to make the clothes (`assets/verda/characters/outfits/verdan_<id>.png`). The script recolours the cloth of the body's own texture to the tint, keeping its light and shade. Skin, hair and the dark parts (shoes, belts) stay as they are. `outland_generated_verdan_outfits` fails if a texture is stale, and `outland_verdans_tests` checks that every row has a real PSX body, an outfit on disk and a home on the published map.
