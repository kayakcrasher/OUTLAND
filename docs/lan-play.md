# LAN play

Friends on the same Wi-Fi play one match together: **HOME → LAN PLAY - SAME WI-FI**.
It works on desktop and Android. The browser build has no LAN: a web page cannot open UDP sockets, so the button is hidden there.

## Hosting and joining

- **HOST A GAME** opens a lobby. Your game announces itself on the network once a second.
- Everyone else sees it under **GAMES ON THIS NETWORK** and taps it to join. A lobby holds 8 people.
- In the lobby the host picks:
  - **MODE**: Battle Royale or Explore.
  - **SIDES**: everyone for themselves, **one squad** (every person on one side, against the bots), or **two teams** (even slots - the host's team, TEAM A - against odd, TEAM B). The lobby shows who is on which side, and the games list says it.
  - **BOTS** (Battle Royale only): easy, medium or hard. Explore has none, so the button isn't there (the maintainer, 2026-12-26): the island's own gangs, police and people are the company.
- The host then presses **START**. Everyone starts together with the same seed, so they get the same towns, loot, helicopter routes, bots and zone circles.
- Your name is `LUDANTO nn`. Set `OUTLAND_LAN_NAME` to choose your own.

## In the match

- **Other players:**
  - They appear as full bodies with their names overhead.
  - Their positions are smoothed between updates, which arrive 20 times a second.
  - When they drive, you see their car move.
  - You hear their gunfire where it happens.
- **Fighting each other:**
  - Your bullets and grenades hurt other players. The victim's game applies the damage and decides the death.
  - When someone dies, everyone reads it in the kill feed, and the killer gets the kill.
- **Battle Royale bots:**
  - The host runs all 99 bots and sends a snapshot of them (and every moving car) 10 times a second. The other games mirror it.
  - Shooting a bot from a joined game sends the hit to the host. The host decides whether it was a kill and tells the shooter.
  - Bots hunt and shoot every player, not just the host.
- **Shared loot:** taking from a pickup or dropping an item is sent to everyone. A fallen bot's kit gets the same ids in every game, so only one person can loot it.
- **Playing as a side** (one squad or two teams):
  - People on the same side can't hurt each other: bullets, grenades and rockets all spare them.
  - Teammates' names show green over their heads from any distance and through walls, with how far they are, and each is on the compass by name.
  - The HUD shows `SQUAD n` or `TEAM n`: how many of your side still stand.
  - Your side wins when no bots and nobody from another side is left. It doesn't matter who on your side is still up.
  - **Knocked down, not out:** while a teammate is still standing, a hit that would kill you knocks you down instead (`game::lan::SquadRevive`, with the down state in `game::Health`).
    - Down, you crawl on your knees at about a fifth of walking speed. You can't shoot, heal, throw or pick anything up, and you're thrown out of any car.
    - You bleed out over 40 seconds (the red bar). The zone still hurts you, and another hit finishes you. The bots leave you alone.
    - A teammate picks you up: they walk up and press **USE** (E, or the touch USE button) beside you, then stay within about 3 m for 5 seconds. Both of you see a green bar, and the bleeding stops while they work. You get up with 35 health. Pressing USE again, walking off, shooting or getting in a car stops it.
    - Downed teammates show orange on the compass as "NAME - DOWN", and the kill feed says who went down and who picked them up.
    - When nobody on your side is left standing, everyone down is out.
  - **Out, but your side fights on:** the camera follows a teammate ("YOU'RE OUT · YOUR SQUAD FIGHTS ON"). TAB or a tap watches the next one, and H goes home. If your side wins, you share it: "YOUR SIDE WINS".
- **Zone and winning:** the zone closes on the same schedule everywhere. The last one standing wins: no bots and no other players left. ALIVE counts bots plus people, and the HUD shows `LAN n`.
- **No pausing:** a LAN match never stops for one player's menu, bag or result screen.
- **When the host dies:** the host's game keeps running the bots and the zone for everyone still alive.
- **When the match ends:**
  - In Battle Royale, **RESTART** goes back to the lobby for the next match.
  - In Explore, **RESTART** puts you back into the same world as the others.
  - **HOME** leaves LAN play.

## How it works

The code is in `src/net` and `src/game/lan`.

- **Transport:** UDP. The host is slot 0, and every message travels through it. Clients send only to the host, and the host relays each message to everyone or to the one slot it is addressed to.
- **Ports:**
  - Discovery beacons go to port `47821` on the broadcast address. That port is shared (`SO_REUSEPORT`), so several games on one machine can listen.
  - Each game socket uses a port the system chooses.
- **Messages:** every message starts with a 12-byte header: `OLAN` magic, version (4: squad revive), type, sender slot, target slot and match id. The message types are `LanProtocol.hpp`. The beacon, roster and start carry the sides (`net::Sides`; `side_of`, `same_side`). Each player's state carries `StatusDowned`, the teammate they are picking up (`reviving`) and, when down, how far they have been picked up (`revive`). Every player keeps their own down state; nobody else decides it.
- **Timeouts:** a peer silent for 8 seconds is dropped, and the others see that player leave. If the host goes, everyone else carries on alone and their games start running their own bots.
- **Android:** the manifest asks for `INTERNET`, `ACCESS_NETWORK_STATE`, `ACCESS_WIFI_STATE` and `CHANGE_WIFI_MULTICAST_STATE`. `GameActivity` holds a Wi-Fi multicast lock while the game is open, because many phones otherwise drop broadcast packets.

## Limits (first version)

- Zombies, Explore residents, police and La Mafio run separately in each game. Only players, Battle Royale bots, loot and grenades are shared.
- The host has authority over bots, but players have authority over themselves. That is fine among friends, not a defence against cheating.
- Every player keeps their own saved bag and money in Explore.
- Only the host's own bot kills, and kills by joined players, reach the shared feed. Bot-versus-bot lines show only on the host.

## Testing

- `outland_lan_tests` checks the message format, then runs a host and two clients on loopback through discovery, the lobby, start, relayed play messages, a targeted hit, and leaving.
- Dev builds can drive the lobby unattended:
  - `OUTLAND_DEV_LAN=host` (or `host:explore`, `host:zombie`) hosts and starts once `OUTLAND_DEV_LAN_PLAYERS` (default 2) people are in.
  - `OUTLAND_DEV_LAN=join` joins the first game found.

## The shared island (`OUTLAND_LAN_ONLINE`, on by default since 2026-12-25)

Stage 1 of the maintainer's "GTA Online, but over LAN" (2026-12-25). With the option **off**, everything above is
unchanged. With it **on**, both sides need this version (protocol 5, or 6 with `OUTLAND_LAN_RIDE`: older games don't see it, nor it them), and:

**What players see**

- **Twelve people** instead of eight (the maintainer's cap for now). The lobby lists them in two columns.
- **A character for LAN play.** The first LAN PLAY asks who you are (name and look). They start with everything the
  campaign played last has (money, bag, clothes, career, stats, cars, buildings), copied once
  (`LootSave::begin_online`), and keep their own from then on: `profiles/online.loot` and the files beside it. The
  story (Ron, the skipper) stays in the campaign. LAN Explore never writes a campaign slot, and erasing one leaves the
  other alone. Everyone sees everyone in the look they picked or
  bought. (Before this, LAN Explore used the campaign slot last played.)
- **Everyone starts in a town of their own** (`game::lan::start_for`): the six main towns first, shuffled each game,
  then the villages and hamlets. `Starts.hpp` has the rules.
- **Join or come back at any time** in Explore. The games list says `- JOIN`. Latecomers get the island's hour, and
  what has been taken or put down so far. A LAN Battle Royale can't be joined halfway, but somebody whose Wi-Fi
  dropped gets back into theirs.
- **Nobody is dropped for loading slowly** (BUG-041). A dropped connection mends itself: same person, same place.
  Start the app again and you are back in the same start town.
- **The normal game:** careers, shops, fishing, the bank, Stela Turo and the driving dashboard work as they do alone.
- **Friends' cars** (BUG-042): everyone sees the car that is really being driven, in its colour, with its driver at
  the wheel and their name above. A parked car of the island is the same car in every game; a bought car or a boat gets
  a stand-in, which stays where it was left, can be driven, and is never saved. Rounds through the glass hit the
  driver, other rounds their car (tyres, engine). Being run over by a friend hurts.
- **Everyone is on the compass** (a blue mark) in Explore, whatever sides the host picks. How many are online stands in the bottom right corner.
- **One clock**, the host's. Sleeping moves the island's hour only for the host.
- Coming round after dying keeps the hour, and what others took stays taken.
- Loot lying about belongs to the running game, not to a save: things put down on the ground are gone when the game ends.

**How it works** (`src/net/LanOnline.cpp`, `src/net/SureLink.cpp`)

- **What must arrive, does:** hits, deaths, loot, grenades, the feed and changes of clothes are numbered, sent again
  until received, and handed over once and in order (`SureLink`). The start and the roster are repeated each second.
- **Positions travel in bundles:** the host sends each game one datagram with everybody in it, 20 times a second. With
  twelve people the host sends about 330 datagrams a second in real play, where one per position would be 2,600.
- **Patience:** a game says when it is loading. Silence is allowed for 120 s while loading, 45 s in the lobby and 15 s
  in play. A game that was itself away doesn't count that against the others. After 5 s without the host a client
  shows `WAITING FOR THE HOST` and keeps asking to be let back in, for 120 s.
- **Knowing people again:** the character file holds a random number (`KEY`), sent to the host only, that gets them
  their old slot. If two games turn up with one number (a copied save), the second is treated as somebody else.
- **Being found:** the host calls on every network it is on, not only the one the system prefers, so a laptop with a VPN
  is found by phones (BUG-043). Windows asks once whether the game may use the network: say yes, for private networks.
  A game of another version is listed greyed out, with the reason.
- **Loot so far** is `game::lan::SharedLoot`, kept by every game and told to latecomers by the host.

**Not done yet (stages 2 to 4)**

- Each game has its own traffic, residents, police and La Mafio, and a parked car nobody has driven can stand
  somewhere else in a friend's game, if `OUTLAND_LAN_PEOPLE` is switched off (it is on: `docs/lan-npcs.md`; they are the same for all).
  Zombies are each game's own. Trailers, sirens and a workshop's bolt-ons on a friend's car aren't shown.
- Taking a friend's parked car takes a copy: they still have theirs.
- Friends aren't on the big map yet.
- No giving money, no shared jobs.
- If the host leaves, everyone else carries on alone.
- No joining by typing an address, for a Wi-Fi that blocks broadcasts between devices.

**Tried for real** (the maintainer, 2026-12-26): works between a phone and a Windows PC; very good on the phone, flickering
on the PC (BUG-046).

## Riding together (`OUTLAND_LAN_RIDE`, asked for by the maintainer, 2026-12-26)

- Stand by a car another player is driving, once it stands or crawls: `USE - Ride with NAME`. **USE** again gets you out
  when it stands. When the driver gets out, so does everyone.
- Seats (`game::lan::passenger_seats`): family cars, vans and police cars take three passengers; a pickup one in the cab and two
  in the bed; a bus six; sports cars, big rigs, side-by-sides and the pizza van one; a motorcycle one behind the
  rider; boats one to three.
- Passengers see out over the car as its driver does, look about freely, and shoot out of the window (any gun). A round
  through the glass hits whoever sits nearest to it.
- Everyone sees everyone in their seats. The driver reads `NAME rides with you`.
- **How:** a passenger's `PlayerState` says whose car (`ride`, the driver's slot) and which `seat`. Each game keeps its own player
  in that seat of its copy of the car. Two people taking one seat at the same moment: the lower slot keeps it, the
  other moves over. Protocol 6, so everybody needs this version.
- **Limits:** passengers aren't hurt when the car crashes or blows up (they are put out beside it); no cab view for them;
  no taking the wheel from the passenger seat (get out and in again).
- `outland_lan_ride_tests`: seats, who gets which, whose window, and what the others see.

**Testing it**

- `outland_lan_cars_tests`: friends' cars, stand-ins and boats on the real map.
- `outland_lan_load_tests`: twelve games in real time, found through discovery.
- `outland_lan_online_tests`: twelve on a network that loses a fifth of all packets, slow loading, sleeping phones,
  joining late, coming back, copied saves, and the character's own files. `outland_lan_starts_tests`: the start towns.
- Dev builds: `OUTLAND_DEV_LAN=host:explore` and `join` work as above, `join` also into a running game.
