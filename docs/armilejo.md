# Armilejo: the gun shops

**Armilejo** ("armoury") is Verda's gun shop chain. There is one shop in each of the five main
cities: Verda City, Espera, Porto Luma, Suda Haveno and Roka. The nearest one shows on the
compass as ARMILEJO.

## The shops

Every Armilejo is built to the same loud, flag-waving design, so you know the chain on sight
in any city. Each shop is a one-storey building from the city kit (`civic/gun_shop.glb`):

- Green and white striped walls and a deep green front scattered with white stars.
- A Verdan flag painted the height of each side wall, and another across the back.
- Green and white bunting under the gold sign band, striped banners between the windows, a gold
  star over the door, and gold stars along the parapet.
- The sign reads **ARMILEJO** with the chain's slogan, *POR DIO, PATRUJO KAJ KALIBRO!* ("for
  God, fatherland and calibre!").
- Three flagpoles on the roof, one of them 12.6 m tall, each flying a Verdan flag.
- **Armo**, the chain's mascot, stands on the roof. He is a cute armadillo about 4.5 m tall, with
  big shiny eyes, pink cheeks, a green bandana and a gold star on his chest. He holds an AK at
  the hip and a Verdan flag high in his other paw.
- Inside: a long counter with a glass case, shelves of ammunition, and a stand of vests.
- **The gun wall:** behind the counter, under a great flag, is a green board with brass rails.
  One of every gun in the game hangs on it, in three rows of six, with the handguns three abreast.
  These are the real in-game models (`CombatRenderer::draw_gun`, drawn by the renderer at fixed
  spots on the shop's back wall). Each display window has a stand with a gun on show: the light
  machine gun in one, the sniper rifle in the other. Armo plushes stand along the counter next to a pile
  of Armo shirts.

### The clerk

Every shop has a clerk behind the counter, a PSX-style character in the chain's green uniform
(`assets/verda/characters/outfits/armilejo_clerk.png`, made by
`tools/generate_verdan_outfits.py`). Come close on foot and they greet you with one of ten
patriotic lines, such as *"Bonvenon, patrioto! Every gun in here is Verdan-made, Verdan-tested and Verdan-proud!"* A clerk greets you again
at most every 90 seconds.

The world kit (`gun_shops` in `src/dev/VerdaWorldKit.cpp`) places the shops by a paved street
near each city's centre.

## What they sell

Walk up to the door, or go in and up to the counter, and press USE to trade. Each shop stands
on a paved lot with a kerb (`ground/lot_gun_shop.glb`). Armilejo sells every gun in the
game, ammunition for each, grenades and armour. Prices are in kronoj (buy / sell back):

| Item | Buy | Sell |
| --- | --- | --- |
| V9 pistol | 180 | 70 |
| VD2 double barrel | 380 | 150 |
| VS12 shotgun | 520 | 210 |
| VK45 SMG | 650 | 260 |
| Hunting rifle | 700 | 280 |
| VA12 auto shotgun | 900 | 360 |
| VP7 sniper rifle | 1400 | 560 |
| VR7 rocket launcher | 3000 | 1200 |
| 9mm / .45 / 12-gauge / rifle / 7.62 rounds | 2 / 3 / 4 / 4 / 8 each | |
| Rockets | 150 | 60 |
| Frag grenade | 60 | 25 |
| Light vest / plate carrier | 300 / 750 | 120 / 300 |

### Armo merchandise

Armilejo also sells the guns' attachments, the sights: a red dot (60 kr), a 2x scope (90 kr) and a 4x scope (150 kr). (Until 2026-12-22 only the general stores had them.)

Armilejo also sells its mascot's merchandise. Only Armilejo sells it, not the general stores or
Vestaĵejo Verda:

| Item | Buy | Sell |
| --- | --- | --- |
| Armo plush | 45 | 15 |
| Armo shirt | 150 | - |

- **Armo plush:** a soft-toy Armo (0.45 m) with his AK and flag. It goes in your bag like any
  item, so you can carry it, drop it or sell it back. The model is
  `assets/verda/city/props/armo_plush.glb`, drawn by the same code as the rooftop Armo
  (`mascot_armadillo` in `tools/generate_city_kit.py`).
- **Armo shirt:** a Verdan green shirt with Armo's face on the chest and a Verdan flag across the
  back (`armo_shirt.png`, made by `tools/generate_gang_outfits.py`). It doesn't go in your bag:
  you put it on as soon as you buy it, and it stays in your wardrobe (`look_armo_shirt`). After
  that, you can change into it or out of it at Vestaĵejo Verda, which doesn't sell it.

Stock is limited and restocks over time (`assets/verda/economy/offers.tsv`, kind `guns`).

## Starting out

A new campaign or Explore game starts with only the **V9 pistol**, 60 rounds of 9mm, a little
food and water, and a bandage. Anything bigger comes from Armilejo, or from what you find.
