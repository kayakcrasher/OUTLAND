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

### The new cast, in their own bodies *(awaiting sign-off)*

Seven more Verdans: the island's Anglo-Slavic mix in their names, with a first name from one side and a surname from the other. They are the first to wear bodies made for them (below). Their names, trades and lines are drafts: **new lore, awaiting the owner's sign-off**.

| Who | Town | Trade | Temper | Body |
|---|---|---|---|---|
| Bogdan Ashby | Verda | baker, the bakery under the clock | warm | `verdan_01`: stout, a tweed flat cap, a moustache, a floury apron |
| Radomir Cole | Porto Luma | fisherman (dockworker) | gruff | `verdan_02`: a full beard, a knitted cap, a yellow oilskin coat |
| Jakub Thornton | Espera | sheep and barley farmer | wry | `verdan_03`: lean, a straw hat, a waistcoat, a short beard |
| Edmund Kowalczyk | Roka | notary (clerk) | proud | `verdan_04`: spectacles, a grey moustache, a brown jacket, a long coat |
| Vera "Babka" Lisowska | Suda Haveno | retired | chatty | `verdan_female_01`: a flowered headscarf, a cardigan, a long dark skirt |
| Magda Fairweather | Verda | the green stall at the market (shopkeeper) | warm | `verdan_female_02`: a kerchief, a long green skirt, a yellow apron |
| Halina Brook | Espera Strando | the beach post office (clerk) | shy | `verdan_female_03`: a felt hat, a fitted navy jacket, a calf-length skirt |

### The Verdans' own bodies

`tools/generate_verdan_bodies.py` makes them (`assets/verda/characters/verdan/`, source `verdan_bodies` in the character manifest). Each one starts from a body in the PSX pack and keeps that body's rig exactly: the same 33-joint skeleton, inverse bind matrices and clip, so it walks as the pack's bodies do and nothing is retargeted. What is new:

- **Shape.** A belly, a heavier seat, a bust or a slighter build, pushed out from the trunk only, so knees and elbows still bend at their joints.
- **Clothes.** Low-poly garments built by the script: flat caps, knitted caps, straw and felt hats, headscarves and kerchiefs, beards and moustaches, spectacles, aprons, skirts and a coat's long skirts. Each garment vertex takes the skin weights of the nearest body vertex it belongs with (the head, or the trunk below the chest), so a hat moves with the head and a skirt with the hips and legs.
- **Paint.** A 1024 × 512 atlas. The left half is the base body's atlas recoloured part by part (shirt, sleeves, trousers, shoes, hair), with each part found from the bones that carry its triangles and the shirt and trousers split at the belt by height. The right half has a swatch for each garment in its weave: tweed, knit, straw, linen with flour on it, flowered cotton, oilskin, felt.

They are civilians, so the island's crowds wear them too. To add a body, add an entry to `BODIES` in the script and run it. Its `--check` mode is a test (`outland_generated_verdan_bodies`). The outfit tool hands these bodies' painted clothes over unchanged, so their `tint` column is only a note.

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
