# Freŝa: the supermarkets

> Status: **implemented** (first pass). The chain's name, Freŝa ("fresh"), is new and still
> needs sign-off as lore.

**Freŝa** is Verda's supermarket chain. There is one store in each of the island's three biggest
cities, chosen by size on the map:

| Store | City | Where |
|---|---|---|
| Freŝa Verda | Verda City | a downtown lot, facing the street |
| Freŝa Roka | Roka | a lot in the town |
| Freŝa Porto Luma | Porto Luma | a lot near the harbour town |

The nearest one shows on the compass as **FREŜA** (green) from up to 700 m away.

## The building

All three stores use the same city-kit model, `civic/supermarket.glb`, made by
`tools/generate_city_kit.py` (`supermarket()`). It is about 30 × 22 m and 6 m tall:

- A forecourt with a trolley shelter, and glass sliding doors at the front left.
- A sign band reading **FREŜA**, with *SUPERBAZARO · FRUKTOJ · PANO · LAKTAĴOJ* under it
  ("supermarket · fruit · bread · dairy"), and a big green apple on the roof.
- Inside, you can walk in: produce stands, a bakery counter, four aisles, a wall of fridges and
  three checkouts. A stockroom sits behind the back wall.
- On the right side is a **loading bay**: a roll-up shutter over a raised dock, where the
  trucks unload.

The kit places each store on a clear lot facing the street (`VerdaWorldKit`, `supermarkets()`),
with a Shop place at its door. The layout numbers (door, dock, where a rig stops) are in
`include/outland/world/Supermarkets.hpp`, and `world::supermarkets::find()` finds the stores again
on the loaded map.

## Shopping

Each store is a **grocery** shop in the economy (`assets/verda/economy/offers.tsv`, the
`grocery_` lines). It sells water, milk, soda, tinned food, ready meals, bandages, batteries, a
lantern, cups and a casserole dish. Two new items came with it: `milk` (a drink) and
`ready_meal` (food).

## Trucks: stocking the shelves

Verda Transporto now hauls for Freŝa. A **SUPERMARKET** load is groceries from the depot, or now
and then a container of fruit, coffee or bananas straight off the ship at the cargo terminal. The
drop is the store's loading bay. See [trucking](trucking.md).

When the load is unloaded, that store's shelves are full again: what was sold out is back in
stock.
