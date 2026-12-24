# OUTLAND

**One island. One nation. A living world.**

OUTLAND is an independent, offline 3D
open-world sandbox built in C++.

Explore the Republic of Verda, an
Esperanto-speaking island nation with
its own history, culture, economy,
institutions and communities.

[Explore the Verda Encyclopedia](https://github.com/kayakcrasher/OUTLAND/wiki)

## Welcome to Verda

Founded in 1946 as a joint American-Soviet
experimental settlement following the
Second World War, Verda developed into
an independent society after its founding
powers abandoned the project.

Generations later, the island has developed
a national identity of its own.

Five regions, five major towns, rural
communities, competing interests and
a shared national language make Verda
a distinctive world to explore.

## A Living Island

OUTLAND aims to simulate a society,
not simply provide a backdrop for gameplay.

Its existing systems include:

- Residents with homes, jobs and daily schedules.
- A national economy with shops and employment.
- Trucking and commercial freight.
- Public transportation and civilian traffic.
- Police and emergency services.
- Property ownership and clothing.
- Street racing and organized crime.
- Radio stations.
- Day and night cycles.
- An autonomous national baseball league.

## La Verda Basballigo

Verda has its own simulated baseball league.

Five clubs compete through regular seasons
and championship games.

Results are generated through simulated
pitching, batting, fielding and base running,
rather than predetermined scores.

Residents attend games, travelling supporters
visit opposing towns, and sporting rivalries
develop over successive seasons.

Players can visit ballparks, sit in the
grandstands and watch games unfold.

[Read about the league](https://github.com/kayakcrasher/OUTLAND/wiki/La-Verda-Basballigo)

## The Republic of Verda

| Region | Principal town |
|---|---|
| Verdkerno | Verda City |
| Altverdo | Espera |
| Lumamaro | Porto Luma |
| Marĉfluo | Suda Haveno |
| Ferarbaro | Roka |

Beyond the major towns lie farms,
mountains, industrial areas, forests,
coastal communities and the rural
settlements of Sovaĝejo.

Esperanto is the national language.

## Gameplay

### Campaign

Return home to Verda and begin a new
life on the island.

Meet Uncle Ron at Porto Luma, find
employment, explore the country and
choose your own direction.

[Campaign documentation](docs/campaign.md)

### Battle Royale

Compete in a survival combat sandbox
set within the same island world.

### Creative Builder

Development tools allow creators to
place buildings, construct roads,
modify terrain and shape settlements.

[Creative Builder documentation](docs/creative-builder.md)

To edit the map on Windows, use the **OUTLAND-Dev-windows-x64** download (the game with the
builder on). F6 saves your changes as a small text file to send in:
[map edits](docs/map-edits.md).

### LAN Multiplayer

Play with friends over a local network.

[LAN documentation](docs/lan-play.md)

## Help Build Verda

[Read the contribution guidelines](CONTRIBUTING.md)

OUTLAND is an independent project
under active development.

We welcome people interested in helping
build its world and improve its systems.

You do not need to be an experienced
programmer to contribute.

Areas of interest include:

- C++ and game development.
- 3D modelling and animation.
- Worldbuilding and storytelling.
- Esperanto translation and dialogue.
- Architecture and map design.
- Original music and sound design.
- Sports and economic simulation.
- Testing and bug reporting.
- Documentation.

Small contributions matter.

Whether it is a building, a translation,
a bug fix or an improvement to the
simulation, there is room for people
to help shape Verda.

## Technology

- C++20
- raylib 6.x
- CMake
- Native Linux builds
- Native Android builds
- WebAssembly browser builds
- Shared cross-platform game core
- Automated unit and integration tests

## Building OUTLAND

Requires C++20 and raylib 6.x,
validated against raylib 6.0.0.

The previous raylib 5.5 model and
skeleton API is no longer supported.

Use a fresh build directory when
changing raylib versions.

```sh
cmake -S . -B build/dev-raylib6 -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/dev-raylib6 -j2
ctest --test-dir build/dev-raylib6 --output-on-failure
```

### Mobile and browser builds

Android and iPhone/Safari WebAssembly
builds share the same game core.

Build scripts:

- `tools/build_android.sh`
- `tools/build_web.sh`

Production builds exclude DEV tools.

[Multiplatform build documentation](docs/multiplatform-build.md)

## Development Documentation

| System | Documentation |
|---|---|
| Architecture | [Project structure](docs/architecture/PROJECT_STRUCTURE.md) |
| Game modes | [Modes roadmap](docs/outland-modes-roadmap.md) |
| Campaign | [Campaign](docs/campaign.md) |
| Careers | [Careers](docs/careers.md) |
| Trucking | [Freight and trucking](docs/trucking.md) |
| Population | [Verdan life](docs/verda-life-handoff.md) |
| Baseball | [League simulation](docs/baseball.md) |
| Transportation | [Bus line](docs/bus-line.md) |
| Radio | [Radio stations](docs/radio.md) |
| Clothing and property | [Clothing and furniture](docs/clothing-and-furniture.md) |
| Combat and factions | [Gang wars](docs/gangs.md) |
| Shops | [Armilejo](docs/armilejo.md) |
| Buildings | [Building systems](docs/buildings-battle-royale-handoff.md) |
| Vehicles and editor | [Vehicle and Creator handoff](docs/vehicles-creator-raylib6-handoff.md) |
| Multiplayer | [LAN play](docs/lan-play.md) |
| Platforms | [Multiplatform builds](docs/multiplatform-build.md) |
| Performance | [Engine benchmark and optimisation](docs/engine-performance.md) |

## Encyclopedia

The OUTLAND Wiki documents both
the fictional Republic of Verda
and the technology behind its simulation.

- National history
- Geography and settlements
- Culture and religion
- Sporting institutions
- Established world canon
- Technical architecture

[Visit the OUTLAND Wiki](https://github.com/kayakcrasher/OUTLAND/wiki)

## Development Status

OUTLAND is under active development.

Features, performance and platform
compatibility continue to evolve.

Bug reports, constructive feedback
and contributions are welcome.

---

**Bonvenon al Verda.**

*Welcome to Verda.*
