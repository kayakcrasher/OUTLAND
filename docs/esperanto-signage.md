# Esperanto signage and the Verda flag

Verda is an Esperanto-speaking island (see [verda-lore.md](verda-lore.md)), so everything written in the world is now in Esperanto. The signs and flags are built from the map and island life, so they appear in every mode and follow Creator edits.

## What's on the island

**Shopfronts**: a board over the door of every working building. Each town gets different names, nearest the centre first.

| Kind of building | Sign |
|---|---|
| Shop | One of 12 trades: VENDEJO, BAKEJO, LIBREJO, APOTEKO, HORLOĜISTO and others, with the owner below: "ĈE NOVAK" |
| Pub | A name, e.g. LA VERDA STELO, LA FORGESITA INSULO, LA KOSMONAŬTO, with "DRINKEJO" below |
| Church | PREĜEJO, "DE SANKTA ..." |
| Police | POLICO, on navy |
| Clinic | KLINIKO, "URĜA HELPO" |
| Offices | The first is REGISTARA PALACO in the capital and URBODOMO elsewhere; the rest are POŜTOFICEJO, BANKO DE VERDA, RADIO VERDA, INSTITUTO 47 and others |
| Garage | GARAĜO / AŬTOMEKANIKEJO, "BENZINO · OLEO · RADOJ" |
| Works | FABRIKO N-RO 7, KONSERVFABRIKO, SEGEJO and others, "ENIRO NUR POR LABORISTOJ" |
| A harbour's fish market and tackle shop | FIŜMERKATO, FIŜKAPTILOJ, with the owner below. (A quay beside a fish market is HAVENO, not FIŜMERKATO.) |
| Fora Haveno's family trade and lighthouse | RIPAREJO DE BOATOJ, TRENŜIPO, both "ĈE" the family; LUMTURO "ENIRO LIBERA" |
| Docks | HAVENO, FIŜMERKATO, HAVENOFICEJO, "NE FUMU" |
| Fields | KOLĤOZO «VERDA ESPERO», on a post |

**Town entries:**
- Where each road enters a town there's a green "BONVENON AL / ROKA / RESPUBLIKO VERDA" sign on the incoming driver's right. The capital's says "ĈEFURBO DE VERDA" instead.
- Verda City's welcome signs stand at the city's real edge, out past the suburbs, the industrial quarter and the ballpark, on each highway in (about 440 m out to the north, 360 m south, 650 m east and 700 m west). They used to stand 230 m from the centre, well inside the grown city.
- "ĜIS REVIDO!" is on the back.

**Neighbourhoods:** where a street crosses into one of Verda City's neighbourhoods, a blue board on the incoming driver's right names it, with "VERDA URBO" below:

| Board | Neighbourhood |
|---|---|
| URBOCENTRO | Downtown: the grid and the south row |
| NORDA KVARTALO | The north side's two rows of Chicago blocks |
| ĜARDENKVARTALO | The garden quarter, both pockets, and the east blocks |
| OKCIDENTA VERDA | The west suburbs |
| ORIENTA VERDA | The east suburbs |
| INDUSTRIA KVARTALO | The industrial quarter round Verda Transporto |

Where the corner is built up to the kerb, the board stands across the road or just before the line instead.

**Distance signs:**
- On each way out of town, a sign lists the towns that road is the best way to, with road distances, e.g. "Porto Luma  1,6 km".
- Distances are measured on the road graph and use the Esperanto decimal comma.

**The ring road** (see `docs/highways.md`): green exit boards, "ELIRO 2 / PORTO LUMA / VERDA URBO / 1 km"
and "ELIRO 2 »" at the slip road, "RINGVOJO" boards with the next exits and their distances, and blue
services boards and a red pole sign for the bar and grills, "LA RINGO / TRINKEJO · KRADROSTEJO".

**Street names** on every downtown traffic signal: two blades, one for each crossing street. They include ZAMENHOF-STRATO, AVENUO DE LA PACO, KOSMONAŬTA AVENUO, BULVARDO VERDA STELO and STRATO DE LA EKSPERIMENTO.

**Bus stops**: "BUSHALTEJO / LINIO n". Shelters carry the sign on the roof, benches on a post.

**The flag** (green and white stripes, white hoist triangle, green star) flies:
- on a pole on every town square, with a tall one on the capital's courthouse square;
- the square carries the plaque "PLACO DE LA RESPUBLIKO / FONDITA 1946";
- from a staff beside the sign on police stations and town halls;
- from the roofs of the tallest towers.

All flags ripple in the wind.

**Names:**
- Residents are Slavic and Anglo, with Esperantised first names: Petro Novak, Johano Walker, Ludmila Kovač.
- The HUD line naming the nearest resident uses the sign font, so ŭ, č and ć show correctly.
- The home screen now greets you with "BONVENON AL VERDA".

## How it works

- **Layout** is plain data, testable without a window: `game::culture::build_signage(region, island)` in `src/game/culture/Signage.cpp`.
  - **Shopfronts** come from island life's places, so they use the same purposes as residents (authored in the Creator or designated).
    - Procedural houses: the sign sits on the front wall above the 2.35 m doorway.
    - Model buildings: the facade is found by marching from outside the door toward the interior at sign height until something solid is hit.
  - **Town radius** is the furthest workplace door plus 18 m (at most 230 m). Entry signs go where roads cross that circle.
  - **Verda City's limit** is instead a rounded box round the whole city (`city_limit` in `Signage.cpp`). The ranches and hamlets around it stay outside. Crossings are found by walking each road in 3 m steps and halving down to a few centimetres, so any limit shape works.
  - **Neighbourhoods** are boxes from the capital's centre (`neighbourhood_at`, first match wins). A board goes up where a two-way street at least 7 m wide crosses from one into another.
  - **Onward distances** use a shortest-path search over the road network that never goes back through the town.
  - **Street names** are assigned per straight road line. Each signal picks the two nearest lines that cross.
  - **Flagpole spots** around a square are searched outward until one is clear of buildings, props and roads.
- **Words** live in `src/game/culture/Esperanto.cpp` (`place_sign`, `street_name`, `format_distance`, `upper`). Add trades, pub names or streets to the lists there.
- **Drawing** is `game::culture::SignRenderer`:
  - boards and posts first;
  - then all lettering in one batch from the font atlas, as 3D quads, mipmapped so distant text doesn't shimmer;
  - then the flags as a waving 12×4 cloth grid with the generated flag texture.
  
  Signs are drawn within 120 m, their text within 75 m, and flags within 500 m. They darken at night with the rest of the world.
- **Baked:** signs never move, so they are recorded once into static meshes, a street's worth (one 80 m square, up to 48 signs) to a chunk, the boards and the lettering apart. Each chunk's boards draw within 120 m of the camera and its lettering within 75 m, as above.
- **No flicker:** the lettering stands 2.5 cm off its board, and the darker frame sits inside the board's 8 cm thickness, 2 cm clear of either face. These are gaps the depth buffer can still tell apart at 120 m. Earlier the lettering sat 6 mm off the board, with the frame 3 mm behind its back, and the baked signs were drawn at every distance. Distant signs shimmered: the lettering showed through the board and the frame through the back.
- **Font:** `assets/fonts/DejaVuSans-Bold.ttf`, unmodified, under the license in `assets/fonts/LICENSE-DejaVu.txt`. It's loaded with ASCII, Latin-1 and Latin Extended-A, which covers ĉ ĝ ĥ ĵ ŝ ŭ and Slavic č ć ž š. Without the file the game falls back to raylib's font.
- **Rebuilds:** the Renderer rebuilds signs when a mode starts and after Creator edits (when the builder closes). In Explore it uses the running life simulation's island, so a shop's sign names its actual shopkeeper.

## Tests

`outland_signage_tests` (`tests/integration/culture/test_signage.cpp`) covers:
- **Text:**
  - UTF-8 decoding and uppercase, including ĉ → Ĉ and ž → Ž;
  - every sign line and every resident's name printable in the sign font;
  - distances in Esperanto style.
- **The flag:** stripes, triangle and star in the right places.
- **Placement on the published map:**
  - a shopfront for every workplace, at least 90% of them flush on their wall;
  - POLICO, PREĜEJO, KLINIKO and REGISTARA PALACO downtown;
  - an entry sign for every town, beside the road and never on it;
  - the capital's exits pointing on to all four other towns;
  - two different street names at every downtown signal;
  - a sign at every bus stop;
  - a clear flagpole on every town square, plus police, town hall and tower flags.
- **Determinism.**

The published map gets 110 signs and 12 flags, built in about 50 ms.

## The Apelacio
The backcountry flies its own flag: the old Appeal to Heaven pine-tree flag in Esperanto - a green
pine on white under the motto "APELACIO AL LA ĈIELO" (`apelacio_image`, the motto drawn with the
sign font). Sovaĝejo's trailer park flies it from a 5 m pole beside every trailer, and Sovaĝejo's
town flag is one; Ruldomaro has two. `FlagPole::design` picks the cloth.

Up Sovaĝa Monto's road it flies beside every trailer, at the pullouts and in Supra Sovaĝejo, and on tall poles at both ends of the road, the fork, the lookout and the mountain's summit ([sovaga-monto.md](sovaga-monto.md)).

## On-screen text: the X-system

Status: **built**.

The signs use their own font, which has every Esperanto letter. The HUD, menus and prompts use
raylib's built-in font, which has no ĉ, ĝ, ĥ, ĵ, ŝ or ŭ; it drew "?" in their place ("Fre?a").
That text now spells those letters in the X-system: ĉ → cx, ĝ → gx, ĥ → hx, ĵ → jx, ŝ → sx,
ŭ → ux. So "Freŝa" reads "Fresxa".

- **Capitals:** a capital X inside an all-caps word ("FISXMERKATO"), and a small x otherwise
  ("Cxe la Maro").
- **Other fonts:** text drawn in any other font (the signs' font) keeps the real letters.
- **Code:** `include/outland/ui/HudText.hpp`. Every file that draws HUD text includes it last; it
  routes raylib's `DrawText`, `DrawTextEx`, `MeasureText` and `MeasureTextEx` through
  `ui::x_system`. Measuring goes through it too, so boxes fit the drawn text. Tests:
  `tests/unit/culture/test_hud_text.cpp`.
