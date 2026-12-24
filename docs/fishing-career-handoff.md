# Handoff: the fishing career (step 3 of fishing and boats)

Status: **spec, not built.** Steps 1 (shore fishing, `docs/fishing.md`) and 2 (boats, `docs/boats.md`)
are on `main`. This is step 3, from `docs/road-to-playable.md`, with the decisions the maintainer
has made since. Anything marked **to confirm** still needs an answer.

## Decisions (from the maintainer)

1. **Two ways to fish.**
   - **Independent:** you own your boat. You fish, keep the catch in her hold, and sell it at the
     **Fiŝmerkato** (the fish market). This path uses systems that already exist.
   - **Employed:** you work for a small fishing company. You don't need a boat of your own.
2. **Company boats are the company's.** The company owns its boats and lends one to each
   employee to go out in. The loan works the way the first mission's pickup does (`loan_at`).
3. **Pay is a share of the catch.** The company sells the load and pays the crew a share.
4. **Owning a boat and working for a company can both happen.** An owner who also works for a
   company is paid more or gets a wage (**to confirm: which, or both**).
5. **Shipyards in Suda Haveno and in Porto Luma.** An employed fisher drops the load at the
   company's shipyard, and the company sells it there. Independent fishers still sell at the
   Fiŝmerkato.

## What is already built (do not redo)

- The rod, bait, the cool box, the fight minigame and the bite odds (`docs/fishing.md`).
- Species and their weights and prices (`game::fishing::Species`, `SpeciesInfo`).
- The boat **fish hold** (`fishing::Hold`) and the per-boat holds saved in `waterfront::Fishery`.
- Selling at the Fiŝmerkato and the Boatejo kiosk. Catches in a boat's hold are sold from its slip
  there (`docs/fishing.md`, "Selling the catch").
- The three boats and their prices (`docs/boats.md`).
- The deep sea, more than 400 m from land, where the big game bites.

## What to build

### 1. The company (employer)
- A small fishing company in each port: **Suda Haveno** and **Porto Luma**. Each has a boss
  and a shipyard.
- A company owns a fleet of boats. Its boats are listed as the company's, not the player's, and
  come back to the yard when a trip ends.
- Names, and the Esperanto signage, follow `docs/esperanto-signage.md`.

### 2. Signing on
- Sign on with the company's boss at its yard. The same pattern as Verda Transporto's depot
  (`docs/careers.md`, `game::career::Career`).
- Being employed doesn't need a boat, and it doesn't stop you buying one.

### 3. A trip
- Take a company boat out (the loan), go to the fishing grounds, and work the nets (see 5).
- Come back to the yard before the weather turns. **To confirm: the game may have no weather
  system yet. If it doesn't, the first version uses a timed return instead.**
- Unload the hold at the company's shipyard. The company sells the catch and pays the share.

### 4. Pay
- **Share of the catch:** a percentage of the sale price, per trip.
- **Owners who also work for a company:** more pay or a wage (**to confirm**).
- The wage and the share need numbers. Put them in one table, not in code.

### 5. Nets
- New mechanic. A net is set on the grounds and hauled later.
- **To confirm: a timed haul like the trucking loads, or a minigame like the fish fight.**
- Fish caught in a net go into the boat's hold, which is already counted in crates
  (`fishing::Hold`).

### 6. Shipyards
- A **shipyard** is a drop-off building with a quay and a crane or a ramp. It's not a market,
  so it keeps no prices of its own. The company sells the load.
- Two shipyards: **Suda Haveno** and **Porto Luma**.

### 7. The Freŝa haul (later)
- The catch feeds the island: a truck haul from Suda Haveno to the Freŝa supermarkets, using
  the trucking system (`docs/trucking.md`). This connects fishing to trucking.

### 8. Hooks
- The career state (trips, respect, record) saves beside the other careers, in the slot's
  `.career` file pattern (`docs/careers.md`).
- Life ledger and chapter 4's "60 honest jobs" count fishing trips (`docs/campaign.md`).

## Ports and lighthouses (map work)

The maintainer wants more ports and lighthouses around Verda. This is map work, not career work,
but the career needs some of it:

- **Ports:** at least one more working port, so boats have somewhere to go besides Suda Haveno and
  Porto Luma. Check `docs/coast.md` and the Lumkabo fishing village on the cape before placing it.
- **Lighthouses:** navigation marks at headlands and the open-sea approaches. They have no
  gameplay effect yet; they give the sea a sense of place and let the map show where the grounds are.
- Coordinate with the coast owners on the board before touching `TerrainHeight.cpp`.

## Assets (Codex and Claude)

Boats, fish and gear are being expanded by Codex and Claude. Before anyone models a new asset, post
it on the team board so two agents don't model the same boat. The assets this spec needs:

- Company boats (one or two hulls per company, in company colours).
- A net on a reel, and a net buoy.
- A shipyard: quay, crane or ramp, and the company's sign.
- Lighthouses (one per headland).

## Later: jet skis and water NPCs (not in this spec)

Jet skis are a new vehicle class. Water NPCs (boat-using residents, company crews, recreational
riders) need routes, moorings and collision with boats and the shore. These depend on the boats
and the fishing career being stable first. They get their own spec.

## Tests

- Signing on, the loan, and the return: a trip starts and ends at the company's yard.
- Pay: the share of a sale, and the owner-who-works-for-a-company case.
- The hold: nets fill the company boat's hold, and a full hold stops the haul.
- Selling: the company sells at its own yard; independents sell at the Fiŝmerkato.
- Saves: the career and the loaned boat come back after a reload, and a loan does not become
  the player's boat.

## Open questions (to confirm)

1. Owner who also works for a company: more pay, or a wage, or both?
2. Nets: timed haul or minigame?
3. Weather: is there a weather system to hook into, or do we use a timed return first?
4. The pay share: what percentage, and is it fixed or per species?
