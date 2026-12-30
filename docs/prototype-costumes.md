# Prototype costumes

**Development build after v1.3.0 · Native Enhanced and Enhanced Recomp**

You only need your usual US Gold disc. Start at the **top left** of Select Your Fighter for **lime Cyrax**, or move two spaces right to **Kitana** for the unfinished MK4 look. Hold **Start**, tap **Low Punch**, release both and let the portrait finish turning. **Do that twice** for either fighter, then press **Low Punch alone**. On the default keyboard that’s Enter + J, Enter + J, then J.

| Select Your Fighter | Versus |
| --- | --- |
| ![Lime Cyrax on the left and unmasked Kitana in the middle of row one](screenshots/enhanced/prototype-select.png) | ![Lime Cyrax against MK4 Kitana](screenshots/enhanced/prototype-vs.png) |

Kitana wears a black version of Tanya’s Gold outfit on Tanya’s higher-detail body. The game still loads Kitana’s name, moves, fans and finishers. You can even fight Tanya in the same match. On the ladder the chosen look follows the climbing fighter.

## Flip counts

Count from the original portrait. The [57 retail outfits](costumes.md#retail-fighters) come first in their usual order. Each row below then adds one or two choices before [Meat](meat.md). The names here describe what you’ll see. The game shows the portrait as you turn it.

| Fighter | 2 flips | 3 flips | 4 flips | Flips to Meat |
| --- | --- | --- | --- | ---: |
| Cyrax | Lime | — | — | 3 |
| Kitana | MK4 | — | — | 3 |
| Sonya | Retail | Camo | Crimson | 5 |
| Jax | Retail | Steel | — | 4 |
| Liu Kang | Retail | Black headband | — | 4 |
| Johnny Cage | Retail | Blue gi | — | 4 |
| Sub-Zero | Retail | Steel | Frost | 5 |
| Reiko | Legion | Ember | — | 4 |
| Jarek | Leather | Red armor | — | 4 |
| Raiden | Retail | Blue armor | Red armor | 5 |
| Tanya | Retail | Leopard | Pearl | 5 |
| Scorpion | Retail | Ribs | Silver skull | 5 |
| Kai | Retail | Ink | — | 4 |
| Reptile | Retail | Scales | White hood | 5 |
| Shinnok | Silver | Black and red | — | 4 |
| Fujin | Bronze | Black and gold | — | 4 |
| Quan Chi | Ivory | Gold | — | 4 |
| Noob Saibot | Retail | Violet armor | Red armor | 5 |

- **Mirror matches.** When both players choose the same prototype look on the same fighter, P1 keeps it. P2 wears the other prototype look for that fighter, or the regular outfit if there’s only one. Different picks stay different.
- **2 on 2.** Choose your first fighter as above. On the second fighter’s original grid tile, the first flip goes directly to the first extra look. Cycle past any extras to return to the team’s usual shared costume setting.
- **Online.** Both players need the same development build and Enhanced mode. The new choices change the rules fingerprint. A v1.3.0 player needs to upgrade before joining.
- **Other modes.** The Classic modes keep their original wardrobes. External fighter modules use their own rules.

| Kitana on the Novice ladder | Tanya and Kai in a fight |
| --- | --- |
| ![Kitana’s unmasked portrait next to Shinnok on the arcade ladder](screenshots/enhanced/prototype-ladder.png) | ![Tanya’s leopard suit and Kai’s tattooed torso in the arena](screenshots/enhanced/prototype-fight.png) |

## How the portraits work

You can see the costume turn over on **Select Your Fighter**, on the climbing fighter’s **arcade ladder** tile, and in the **versus** picture. Each of the 34 alternate retail outfits and 30 prototype looks has a portrait. If two players share a tile, each side previews its own choice.

**A color swap keeps Gold’s original versus pose.** The game reads the artwork from your disc and [changes the costume colors](../native/mkg_versus_palette.h) before drawing either player. The original silhouette, hand positions, shadows and placement stay intact. For example, red Quan Chi keeps his wrist stud and belt while his chest lights turn green. Kung Lao’s hat and hair are the same in both colors.

| Quan Chi · teal and red | Kung Lao · red and yellow |
| --- | --- |
| ![Original Quan Chi pose on both sides, with only the suit and chest inlays recolored](screenshots/enhanced/retail-quan.png) | ![Kung Lao in two colors with his hair below the hat brim](screenshots/enhanced/retail-kunglao.png) |

Gold’s stock cards already show red Sonya and Liu Kang with a blue headband. Those alternates use the cards unchanged. The first outfits use the same poses with Sonya’s olive top and white trim or Liu Kang’s red tank top and headband. Goro and Noob Saibot get their own cards in place of Gold’s shared Shinnok and Reiko pictures.

On the grid and ladder, the game uses the original close-up when it shows the color change. When the crop hides the difference, it [poses the dressed model](../native/mkg_prototype_art.h) to show more of the outfit. For designs with new panels, armor or a different silhouette, the built-in versus picture uses a [refitted Gold pose](../native/mkg_prototype_vs.h) or a render of the fighter.

### Optional versus art experiment

We also tested a **local HD art study** for the more extensive costume changes. It stays outside the repository and Setup. Your Gold disc is all you need for the built-in art. Both players can see the correct costumes even when only one uses the optional art.

| Built-in disc recipe | Local HD preview |
| --- | --- |
| ![Lime Cyrax and MK4 Kitana with built-in portraits](screenshots/enhanced/prototype-vs.png) | ![Same lime Cyrax with illustrated MK4 Kitana](screenshots/enhanced/prototype-vs-illustrated.png) |
| ![Quan Chi in Ivory and Gold using the dressed models](screenshots/enhanced/prototype-quan.png) | ![Studio renders of Quan Chi with the new collars, chest plates and wrist poses](screenshots/enhanced/prototype-quan-studio.png) |

The study leaves the **22 original-art cards** alone, including lime Cyrax. For 40 other looks we used Gold’s artwork and a render of the costume as references for AI illustrations. Six more use 3D studio renders, including both armored Quan Chi outfits. The pack also supplies 44 higher-resolution faces for the grid and ladder. We used no original cinematic models.

[See the comparisons and verification notes](screenshots/enhanced/README.md#versus-art-comparison), including the checks for [online play](online.md).

## Where the looks came from

These **30 choices across 18 fighters** are interpretations made with the models and textures on the player’s Gold disc. Surface detail, proportions, seams and lighting differ between platforms. Some older designs also ended up on a different fighter. Scorpion’s silver skull and Reptile’s white hood use Noob Saibot’s existing Gold bodies. The count describes selectable costumes, including those two reassignments.

### Dreamcast

We compared 107 matching fighter files, including model and image data, from the [27 July 1999 Gold prototype](https://hiddenpalace.org/Mortal_Kombat_Gold_%28Jul_27%2C_1999_prototype%29) and the US V1.006 retail disc. The regular masked Cyrax texture (`CY_GEO.IMG`) is identical in both. The prototype alternate (`CY_A_GEO.IMG`) has the lime armor. The recipe changes the yellow armor on the **masked retail** Cyrax, preserving the metallic head, dark joints and shadows. Other differences included tiny image revisions, alpha changes and a largely blank Kung Lao page. We didn’t count every changed file as a cut costume.

[The October 1998 MK4 Dreamcast build](mk4-reference.md) is a different prototype. Its Practice menu can load Kitana and Noob Saibot. Its Kitana model shares 14 of 16 parts with Tanya and has open hands. We also found the matching hands in [arcade revision 3.0](mk4-reference.md#stored-referenced-and-playable-are-different-checks). Those files serve as references only. The costume above still uses your retail Gold disc.

### PlayStation and PC

The reference for the other looks was the [2 April 1998 PlayStation MK4 prototype](https://hiddenpalace.org/Mortal_Kombat_4_%28Apr_2%2C_1998_prototype%29). We decoded the fighter texture pages and their palettes using each mesh’s texture coordinates and palette references. We compared the base, A, E and G variants where present against the Gold pages. The disc volume date and track hash identify this build even when an archive is labeled June.

**MK4 Kitana is still in the PC files.** The PC archive contains `ki_geo.geo`, including the dark outfit and unmasked face. Its presence alone doesn’t imply a selectable PC roster slot. The recipe adapts the black collar, bodice and trim to Gold’s Tanya model. It doesn’t load any PC files.

| Reference | Identifier | Digest |
| --- | --- | --- |
| Gold US V1.006 | `1ST_READ.BIN` | SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a` |
| Both Gold builds | `CY_GEO.IMG` | SHA-256 `622f8c727086fdc047374fad54f183fcf451dfaa298b9ca887c41053d3a26bf4` |
| July Gold | `CY_A_GEO.IMG`, LBA 210016, 262208 bytes | SHA-256 `0fbdeb308fd40378a697ae1790296c66227018c83b285e1207b43b27f6d4abb4` |
| April MK4 | PlayStation image, ISO creation date `1998040209061217` | SHA-1 `6b6079cb115e80e047d60b9bf7f99526e0c68f79` |
| PC MK4 | `FILESYS.DAT` | SHA-256 `5c35fe36267039f5fc3aec4f52a8160f62e62f6dc289704174ff62f59c976d4f` |
| PC MK4 | `ki_geo.geo`, offset 4618786, 61971 bytes | SHA-256 `0f292227abc6664708af7f31f71f74b3bab4e6a477a4e4f2264f5267653cabd7` |

The [outfit table](../native/mkg_prototype.h) links each selection to a Gold model. The [paint routines](../native/mkg_prototype_paint.h) work on the original color pages in memory. The [model loader](../native/mkg_prototype_model.h) keeps the appearance separate from the fighting ID. [Portraits](../native/mkg_prototype_art.h) use the local disc, too. No prototype, PC game, extra pack or second setup step is needed.

See [verification commands](costumes.md#how-to-verify-the-count) and [capture notes](screenshots/enhanced/README.md#prototype-costumes).
