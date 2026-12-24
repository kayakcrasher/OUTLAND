# Armo

**Armo** is the mascot of **Armilejo**,
Verda's national gun shop chain.

He is a cute armadillo who carries an AK
at the hip and a Verdan flag held high in
his other paw.

*Armo* is Esperanto for "weapon". The
armadillo's armoured shell makes him a
fitting face for the chain whose name,
*Armilejo*, means "armoury".

## Appearance

Armo is drawn in the same chunky style
everywhere he appears:

- a banded tan and brown shell
- a pale belly
- big, shiny eyes and pink cheeks
- tall, pointed ears
- a green bandana
- a gold star on his chest
- an AK at the hip
- a Verdan flag in his raised paw

## Armilejo

Armilejo has a shop in each of Verda's
major cities: [[Verda City|Verda-City]],
[[Espera]], [[Porto Luma|Porto-Luma]],
[[Suda Haveno|Suda-Haveno]] and [[Roka]].

Every shop is built to the same design,
so the chain is known on sight:

- green and white striped walls
- Verdan flags on every side
- gold stars and flag bunting
- three flagpoles on the roof
- Armo himself, about 4.5 m tall,
  standing on the roof facing the street

The chain's slogan appears on every sign:

> **POR DIO, PATRUJO KAJ KALIBRO!**
>
> For God, fatherland and calibre!

Inside, a wall behind the counter holds
one of every gun the chain sells. Clerks
in green uniforms greet customers with
patriotic welcomes.

## Merchandise

Armilejo sells Armo merchandise, and
only Armilejo sells it:

| Item | Price |
|---|---|
| Armo plush | 45 kr |
| Armo shirt | 150 kr |

The plush is a soft-toy Armo, AK and
flag included.

The shirt is Verdan green, with Armo's
face on the chest and the Verdan flag
across the back.

## In OUTLAND

Status: **Implemented**, and **Verified**
where noted. Source commit: `7a50f1c`.

- Rooftop mascot and shop model:
  `mascot_armadillo` and `gun_shop` in
  `tools/generate_city_kit.py`, which
  generates
  `assets/verda/city/civic/gun_shop.glb`.
- Plush: item `armo_plush`, model
  `assets/verda/city/props/armo_plush.glb`
  (`armo_plush` in the same generator).
- Shirt: texture
  `assets/verda/characters/outfits/armo_shirt.png`
  (`armo_shirt` in
  `tools/generate_gang_outfits.py`), and
  wardrobe look `look_armo_shirt` in
  `src/game/wardrobe/Wardrobe.cpp`.
  Buying it at Armilejo puts it on and
  adds it to the wardrobe
  (`src/engine/render/Renderer.cpp`).
- Prices and stock:
  `assets/verda/economy/offers.tsv`
  (`guns_armo_plush`, `guns_armo_shirt`).
- Clerks, greetings and the gun wall:
  `src/engine/render/Renderer.cpp`.
- Sign and slogan:
  `src/game/culture/Signage.cpp`.
- **Verified** by tests:
  `outland_clothing_and_furniture_tests`
  (the shirt is sold only at Armilejo and
  goes on when bought),
  `outland_economy_tests` (Armilejo stocks
  the plush and the shirt), and
  `outland_loot_asset_validation` (the item
  models exist and are sized).
- Repository documentation:
  `docs/armilejo.md`.

## Related articles

- [[Verdan Culture|Verdan-Culture]]
- [[Republic of Verda|Verda]]
- [[Canon Register|Canon-Register]]

## The company

Armo represents [[Armilejo]],
the family-owned enterprise led by
[[Viktoro Verdastelo|Viktoro-Verdastelo]].
