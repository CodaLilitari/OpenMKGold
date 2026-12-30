# Mortal Kombat 4 on Dreamcast, October 1998

**This early build plays with compatibility fixes.** Its Practice menu can load Goro, Kitana and Noob Saibot. All 18 fighter choices and all ten ordinary Practice stages reached play. Several rooms retain finer textures than Gold. Scorpion has the same head shape as in Gold and arcade revision 3.0.

These are preservation findings. OpenMKGold still uses the player's [US Gold disc](disc-notes.md). The [costume recipes](prototype-costumes.md) need no extra media. The research player, prototype, game files, generated code and private captures stay outside the project.

## Which build

[SEGA Dreamcast Info’s report](https://www.sega-dreamcast-info.com/en/unreleased-mortal-kombat-4-dreamcast-reverse-engineering) credits VincentNL and Ermaccer. Their texture extraction, early character comparison and observation that face data was incomplete gave us useful things to test. The figures below come from re-reading the local files and tracing the player.

| Reference | Identification |
|---|---|
| Set 4 | Archive SHA-256 `ef5a9cad6f4e4c956419d62dc5731dbf5d23e65813d0af87e7abb8b9ab7d73ea`. The file record for `MK4S4FL.elf` is dated 13 October 1998. ELF SHA-256 `4f142d836e3bc062aacb2e5fcf7358d79777556b6c4495af1dddd6d47fe66b15`. Set 4 addresses below are virtual addresses in this ELF. |
| Gold | US V1.006, `1ST_READ.BIN` loaded at `0x8C010000`, SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The [July 1999 Gold prototype](prototype-costumes.md#dreamcast) is a later build than Set 4. |
| Arcade | MK4 revisions 1.0, 2.1 and 3.0. Checked 23 distinct chip identities against [MAME’s Midway definitions](https://github.com/mamedev/mame/blob/master/src/mame/williams/midzeus.cpp#L1444-L1499). Arcade locations are word addresses. Offsets within unpacked blocks are bytes. See also [Midway Zeus](https://wiki.mamedev.org/index.php?title=Midway_Zeus) and [arcade effects](arcade-effects.md). |
| PC | MK4 Windows `FILESYS.DAT`, SHA-256 `5c35fe36267039f5fc3aec4f52a8160f62e62f6dc289704174ff62f59c976d4f`, using the named GEO members. The reference to The Skull below concerns the existing PC import. |

### What survived from the source

The archive has 923 files, including an SH-4 executable with [DWARF debug records](https://dwarfstd.org/doc/dwarf_1_1_0.pdf). Its source names cover **88 C++ and nine assembly units**. The audit found 4,487 function ranges, 4,484 with line rows, 8,952 named global records and 417 indexed structures. The line table supplies 56,703 C++ and 36,553 assembly rows. These names and line numbers are a map back to the program. The archive contains no corresponding original C++ or assembly source tree.

One useful example is Set 4 `0x8C06C134` in `Mkfatal4.cpp`, lines 199–222. Its symbol says `noob_saibot_fatality`. Slot 7 in the 15 second-finisher entries corresponds to **Reiko** at Gold `0x8C0D3920`. The two routines refer to victim and camera processes. Each camera refers to a second path that agrees for 64 bytes and occurs once per image. A surviving name alone can point to the wrong character.

## Boot and controls tested

Set 4 has an ELF and loose files. A local Windows x64 player translated the SH-4 program with the toolkit at `5dbfd6d920cdb5fbf10b416d5b3d037839db53b4`. It mapped the original load segments and read 112 GEO files and four AP files. All 116 payloads compared byte for byte against their archive entries. The program reached Set 4 `0x8C0100E8` (entry), `0x8C0C5640` (main) and `0x8C0300EC` (GameInit). A host window provides input and draws from the program’s submitted polygons. This test does not establish an unmodified boot on Dreamcast hardware or original frame rate.

| What ran | What the test checked |
|---|---|
| 11 mixed Practice matches, 16,554 draws | All 18 IDs reached loading, all ten ordinary rooms loaded with no stage override, and each fight called a damage routine. |
| 18 same-fighter matches, 26,298 draws | Both players’ IDs matched the requested fighter in every case. Goro, Kitana and Noob used the same base file on both sides. |
| Keyboard and virtual gamepad, 1,310 draws | The raw command data matched the scripted run at draws 210, 876, 1,098, 1,220 and 1,309. All five SDL readbacks matched the pixels sent. |
| Arcade, 8,140 recorded draws | Jax vs Fujin in the Well, two knockouts, buy-in, tower, then Jax vs computer-controlled Tanya in Elder Gods. |
| Attract mode, 5,900 recorded draws | No input. Kai vs Liu Kang in the Well, then the Quan Chi vs Fujin matchup. |

The tests used the guest input path at Set 4 `0x8C075D44`. Arrival at Set 4 `0x8C09BACC` or `0x8C0A72C0` marked a damage call. Practice restores the health bars. These tests cover a silent local research build. Saves, real controllers, console timing, a complete Arcade ladder and all finishers remain unverified.

### Which behavior came from the player

- **Startup.** Account for the low-memory code copies, a delay slot at Set 4 `0x8C010012` and the 17 entries at Set 4 `0x8CE5CE20`. Move the heap start past the initialized data. Restart the AP1 read at offset zero after the AP0 header. Supply missing camera fields at Set 4 `0x8C046BD6`.
- **Game loop.** Restore address bits in packed callbacks, labels, animation and effect records. Keep the animation clear below Set 4 `0x8CE25500`. Reuse space otherwise occupied by duplicate texture pages. Preserve batches across the 200-primitive buffer limit. Provide frame events at Set 4 `0x8C117F64` and read the draw submissions at Set 4 `0x8C11A8C4`.
- **Models.** On the way to loading, Set 4 `0x8C0A523E` can select a second-player alternate layout with the regular model. This shifts Reptile’s head pieces, puts Fujin’s ponytail on his arm and opens Liu Kang’s knee. Match both layouts to the files at Set 4 `0x8C0A530E` and retain the second outfit in a same-costume mirror. A global forced zero would break that case.
- **Lighting.** The neutral packed color `0x7FFF` reaches some draw calls with blue at 15/31. Check Set 4 `0x8C0306D4`, `0x8C03087C` and `0x8C030A82`. Correcting only this case preserves intentional color. Independently, the second vertex at Set 4 `0x8C054792` reads a normal component at byte 60 instead of 36. Changing that read altered lighting while leaving the submitted positions, UVs and alpha unchanged. HUD ordering is a separate display choice.

### Hidden fighters are in the menu data

From the main menu go down four places to Practice. Move up six rows from Begin Practice to Player 1, right five from Kai to Kitana, down once and right seven from Reptile to Noob. Go down five rows and confirm. The run opened `KI_GEO.GEO` and `NNS_GEO.GEO`. Goro is immediately after Johnny Cage. No slot injection is required for these choices.

The Arcade grid shows 15 fighters. The Practice table at Set 4 `0x8C10F778` contains **18** records of 32 bytes. Weapon data starts at Set 4 `0x8C10F9B8`. In the original rightward path, Set 4 `0x8C0BBB2E` and `0x8C0BBB46` compare against 23. Past Noob the labels become blank, Novice, Beginner, Warrior and Master. The leftward path wraps to 14 at Set 4 `0x8C0BBB04` and `0x8C0BBB1C`. The local player wraps within 0–17 in both directions. The route above stays within the original valid range.

Baraka, Mileena, Kung Lao and Cyrax appear in the Set 4 name area beginning at `0x8C0C99AC`. Eurocom 1–3 follow at Set 4 `0x8C0C99E4`, `0x8C0C99F4` and `0x8C0C9A04`. None of those names adds a fighter to this Practice table. I found no matching Belokk name or verified body in this set. Assigning Belokk to a placeholder remains conjecture.

## Scorpion, one point at a time

The [early comparison](https://www.sega-dreamcast-info.com/en/unreleased-mortal-kombat-4-dreamcast-reverse-engineering) suggested a large prototype advantage in vertex count. **The count depends on what is counted.** A triangle strip stores some points many times and can introduce zero-area triangles to connect runs. The following measures use the regular `SC_GEO` head, part 2, in local coordinates. The last column drops zero-area triangles. It keeps repeated faces.

| Head | Stored vertices | Distinct XYZ | Distinct XYZ with normal | Stored triangles | Nonzero triangles |
|---|---:|---:|---:|---:|---:|
| MK4 Windows | 114 | 46 | 46 | 112 | 88 |
| Set 4 | 437 | 175 | 208 | 339 | 337 |
| Gold | 470 | 175 | 208 | 434 | 338 |

The [Scorpion head graphic](https://www.sega-dreamcast-info.com/en/unreleased-mortal-kombat-4-dreamcast-reverse-engineering) labels the distinct counts 46 on PC, 175 in Gold and 347 in the prototype. The first two reproduce. The authors mention a manual extraction with incomplete face data. The cause of the 347 figure is unknown.

Here is an independent check with no mesh importer. The Set 4 `SC_GEO.GEO` SHA-256 is `e5ab4b2af991cd6a6bac7647297e4d69f73e3b8a2221269eef2ee7938f6a73b1`. Read the part 2 record at file byte `0x2C` as little-endian `HHiii`. Each of the last three fields is relative to its own address.

1. The 49 strips begin at file byte `0xFB6C`. Read pairs of unsigned 16-bit words up to the double `0xFFFF` terminator. Each strip needs two vertices in addition to its triangle count. That gives 339 + 2 × 49 = **437 stored entries**.
2. The vertex span starts at file byte `0xFC34` and ends before `0x1252C`. Its 10,488 bytes hold exactly 437 records, each with six single-precision floats.
3. Count the first three floats of each record as one local XYZ. Seven positions occur once, 85 twice, 72 three times and 11 four times. The total is **175 distinct positions**. Including the normal raises that number to 208. Part 23 repeats the same set of 175 positions.

All 175 positions match exactly between the Dreamcast versions. Counting distinct positions separately for each of the 16 parts gives **2,262 in both**, with 5,171 stored vertices in Set 4 and 5,714 in Gold. Across 34 paired base and alternate models, 31 have identical multisets of positions after de-duplicating within each part, including all 15 default grid models. The exceptions are `NS_A_GEO`, `NNS_A_GE` and `KI_GEO`. This comparison does not require the same material, normal direction, UVs, strip order or face connectivity.

For revision 3.0, follow `0xA2A8A8 (arcade)` to `0xA39C65 (arcade)`. The head record is at `0xA39C8D (arcade)`. Read model block 67 from byte `0x92B0` up to `0xC320` exclusive. Multiply each Dreamcast coordinate by 2,048 and round. The arcade head agrees on all 175 positions. Repeating this per part matches all 2,262.

- The arcade head commands describe 92 three-corner faces and 123 four-corner faces. Fitting both possible splits of each quad to the two Dreamcast meshes gives 69 diagonal changes, accounting for 138 triangles per side. The versions share 199 unordered triangle triples. This procedure does not identify the hardware’s diagonal choice.
- Under the mask, zero-based arcade records 203 and 207 have the same four corners **in the same winding**, with the start shifted by two corners. Set 4 triangles 25 and 26 repeat a point. Gold triangle 99 accounts for the one remaining difference under the mask. A face count alone cannot establish a visible hole.
- Check the yellow mask separately. The one-based material slot 10 at `0xA39913 (arcade)` uses a 64 × 54 image in block 66 at byte `0xB600` with a palette in block 65 at byte `0xA00`. Set 4 uses 32 × 27 at (128, 162) and Gold uses 48 × 40 at (432, 138). The mask in Gold has more texels than the Set 4 version. None of that changes the head shape.

### The other 14 fighters and the alternate costumes

The comparison extends to the entire grid. **All 15 regular and 15 alternate Set 4 bodies agree with the positions in arcade 2.1 and 3.0 at arcade precision.** The two arcade revisions also give identical ordered polygon coordinates for the paired draws of each of the 30 outfits.

Read the first two draw-list pointers from each eight-word row at `0xA2A0FD (arcade)` for 2.1 or `0xA2A8A8 (arcade)` for 3.0. Compare each placed part of the corresponding Set 4 GEO with the first matching part tag. Follow the length and continuation of every linked packet. Reading blindly to the next mesh address would include unrelated geometry after the last foot on Shinnok and Quan Chi. This test covers the first placement of each part, excluding extra animation samples. It says nothing about the accessibility of the outfits in an arcade cabinet.

| Set 4 selection | Placed parts | Distinct positions per part, summed | After rounding to arcade grid | Arcade positions | Equal after rounding | Half-step ties |
|---|---:|---:|---:|---:|---:|---:|
| First outfits | 243 | 37,031 | 37,022 | 37,022 | 37,020 | 2 |
| Alternates | 239 | 36,935 | 36,926 | 36,926 | 36,924 | 2 |

In each set, nine pairs on the heads of Liu Kang, Fujin, Shinnok, Reptile and Jarek collapse to nine single points at arcade precision. In both outfits the only rounding exceptions are one point on each of Johnny Cage’s lower legs. At `0xA3BD95 (arcade)` and `0xA3BDB5 (arcade)` in 3.0, Y is 131. The same Set 4 points give 131.5 after scaling. Rounding to nearest with ties to even gives 132. Both are exactly half a grid step from the original. This comparison concerns positions, independent of how faces are split or textured.

**Arcade 1.0 differs.** Read the 13 six-word rows starting at `0xA29417 (arcade)`. Match by part order because some early tags differ. Seven first outfits agree throughout, including Scorpion and Noob. Fourteen of 210 paired parts differ.

| Fighter | Changed part in the first outfit | Evidence on the arcade grid |
|---|---|---|
| Sonya | Ponytail and both hands | 23 of 118 tail positions agree. Each earlier hand has 127 positions, compared with 159 in Set 4. |
| Fujin | Both hands | 125 positions per hand in 1.0 and 159 in Set 4. |
| Shinnok | Pelvis and torso | 146 of 219 positions agree on the pelvis and 280 of 441 on the torso. |
| Quan Chi | Forearms and both hands | 78 of 106 positions agree on each forearm. Each hand has 159 positions in both versions, with none in common. |
| Tanya | Both hands | 127 positions per hand in 1.0 and 159 in Set 4. |
| Jarek | Pelvis | 168 of 249 positions agree. |

The earlier hands on Sonya, Fujin and Tanya also share no positions with the corresponding Set 4 hands. On Quan Chi the greatest distance between two points on each hand drops from 331.76 to 317.40 arcade units. Squared distances are 110,065 and 100,741. A change of orientation or origin alone would preserve that distance.

Only six 1.0 rows point to a distinct second outfit. Three agree throughout. Sonya and Quan Chi show the same changes as their first outfits. Kai’s list includes an extra 61-point piece at `0xA32A37 (arcade)`. All 61 positions match part 10 of regular Kai in Set 4, labeled `_me_shirt_o1` at Set 4 `0x8CE7FA10`. His Set 4 alternate lacks that separate piece.
### Did Gold simplify the fighters?

I could not reproduce the [reported 30–80% increase](https://www.sega-dreamcast-info.com/en/unreleased-mortal-kombat-4-dreamcast-reverse-engineering) in Set 4 character vertices, whether counting strip entries or distinct local positions. **All 15 first outfits match point for point with US Gold before rounding.** The two games store the same points in different orders and repeat them different numbers of times. No individual model among these 34 has 30% more positions or strip vertices in Set 4.

| Bodies | Stored vertices, Set 4 / Gold | Distinct positions, Set 4 / Gold | Common positions | Nonzero triangles, Set 4 / Gold | Same triangles | Opposite diagonals | Remaining triangles, Set 4 / Gold |
|---|---:|---:|---:|---:|---:|---:|---:|
| 15 first outfits | 84,894 / 94,336 | 37,031 / 37,031 | 37,031 | 69,976 / 69,977 | 41,339 | 14,301 | 35 / 36 |
| 15 alternate outfits | 84,793 / 94,101 | 36,935 / 36,883 | 36,664 | 69,899 / 69,812 | 41,089 | 14,128 | 554 / 467 |
| Goro, Kitana and both Noob files | 19,471 / 25,615 | 8,438 / 10,045 | 5,841 | 16,105 / 19,195 | 6,627 | 2,270 | 4,938 / 8,028 |

Use the placement tables in the executables. Pair parts by their high 12-bit tag, ignoring animation samples outside the placed layout. Compare exact local XYZ separately for each part. For faces, remove zero-area triangles and match the three corners in any order, retaining repeated faces. Then take disjoint pairs of remaining triangles on each side with the same four corners and opposite diagonals. The test takes matches in sorted order, so it gives a lower bound. Each diagonal change accounts for **two triangles per game**. A different split can change the surface if the four corners do not lie on a plane.

Three files have different position sets.

- **Reiko’s alternate** (`NS_A_GEO`) differs on the torso and both forearms and hands. Each torso has 485 positions, of which 294 agree. Each Gold hand retains all 127 earlier positions and adds nine. The other 13 parts, including the head, match.
- **Kitana** (`KI_GEO`) uses a 16-part Tanya layout in October. The placement names begin with `_k_Ta_`. Gold has 15 parts and none of its 1,875 positions match at the same tags. See [the open hands](#stored-referenced-and-playable-are-different-checks).
- **Noob’s alternate** (`NNS_A_GE`) has 367 positions in October and 2,333 in Gold, with only four in common. The lower-detail October file matches the PC skull at the PC coordinate scale. Availability in the menu is a separate question.

### One page or two per fighter?

The [published report](https://www.sega-dreamcast-info.com/en/unreleased-mortal-kombat-4-dreamcast-reverse-engineering) was right about the general increase over PC. All 34 PC body files decode to **one** 256 × 256 page each. Each decoded page matches an RGB555 image in the PC pack. Of the same 34 files on Set 4, **31** have two pages. Both Scorpion costumes (`SC_GEO` and `SC_A_GEO`) and `KI_GEO` still have one. To check, read the little-endian size at GEO file offset `+0x04`, add four and read the page count there. Walk the records and decode each page before trusting that count.

For the sound comparison, see [the arcade Elder Gods and Wind World cues](arcade-music.md).

## Stage texture detail

The prototype’s GEO files contain both model data and RLE texture pages. I decoded 347 pages and checked all of them against the Dreamcast texture pack associated with the [original study](https://www.sega-dreamcast-info.com/en/unreleased-mortal-kombat-4-dreamcast-reverse-engineering). Retail Gold packs textures separately in IMG files. Comparing total GEO sizes would mix these effects together.

**Wind World and Elder Gods show the strongest gains in this test.** Match an unordered triangle by all three local positions, require one occurrence on each side and at least four square texels of UV area in each version. Divide the two UV areas and take the square root. Count a difference only when the denser version exceeds the other by more than 20% per axis on average. Texture coordinates measure allocated resolution. Lighting, repetition and screen coverage still matter.

| Room files | Comparable triangles | Denser in Set 4 | Within threshold | Denser in Gold |
|---|---:|---:|---:|---:|
| Goro’s Lair, `LAIR_GEO` | 864 | 60 | 804 | 0 |
| The Well, `WELL_GEO` | 830 | 402 | 424 | 4 |
| Elder Gods, `ELDER_GE` | 6,832 | 6,229 | 603 | 0 |
| The Tomb, `TOMB_GEO` | 1,373 | 474 | 899 | 0 |
| Wind World, `WIND_GEO` | 657 | 562 | 95 | 0 |
| Reptile’s Lair, `SNAKE_GE` | 2,210 | 788 | 1,422 | 0 |
| Shaolin Temple, `SHAOLIN_` | 542 | 0 | 542 | 0 |
| Living Forest, `FOREST_G` | 512 | 2 | 510 | 0 |
| The Prison, `PRISON_G` | 647 | 88 | 559 | 0 |
| Ice Pit, `ICE_PIT_` | 0 | — | — | — |
| **Total** | **14,467** | **8,605** | **5,858** | **4** |

Elder Gods supplies 6,229 of the 8,605 wins. Weighting all stages equally would produce a different answer. Ice Pit has zero exact triangle correspondences. Gold has 29 modeled pieces there against seven in Set 4. The Ladder is a separate comparison with only 42 suitable pairs in `LADDER_G`, all denser in Set 4. Repeated faces at identical local coordinates eliminate most of the candidates.

### Did detail actually survive?

Check the pixels on the Lair floor. Revision 3.0 descriptor `0xA3533C (arcade)` uses block 96 at byte `0x73200`. The corresponding 256 × 256 square is on Set 4 `LAIR_GEO.GEO` page 11, counting from one. In Gold it occupies just 64 × 64 pixels in `LAIR_GEO.IMG` page 1 at (160, 411). Matching parts 15 and 21 gives 18 of 18 positions and scaled UVs in each. **58,055 of 65,536 pixels** agree exactly between the arcade and Set 4 tiles. Compared with the arcade tile, the edge correlation is 0.985 for Set 4 and at best 0.403 for Gold resized using nearest, linear, cubic or Lanczos4 filtering.

In revisions 2.1 and 3.0, 21 arcade descriptors map to 20 distinct 256 × 256 pictures in five stages. Two Well descriptors share one picture. Gold gives six Lair squares 128 × 128 and the seventh 64 × 64. The five Well, one Wind and three Prison squares use 128 × 128. The four Shaolin squares retain 256 × 256. These cases show what survives in the originals. A recipe based only on the retail Gold disc cannot promise to recover discarded source pixels.

## What the portraits and alternate files tell us

**Roster and ladder.** In Set 4 each of the 15 grid fighters has a 128 × 128 face. Every pixel agrees between the corresponding tiles in `SELECT_G.GEO` and `LADDER_G.GEO`. Gold’s UVs cover 60 × 60 regions on each screen. Identify the corners from the models before comparing. This accounts for the sharper faces on the prototype.

**Versus.** Compare the first page of each of the 15 individual Set 4 versus pictures through its last occupied column with the same region in Gold. Leave the separate shadow out. All visible outlines agree. Of 363,481 active Set 4 pixels, 345,103 agree in RGB555. All 18,378 remaining differences are `0x0001` becoming `0x8000`. The prototype keeps one blue step above transparent zero, while the retail format can mark pure black opaque. There is no extra portrait detail in those differences. Keeping the [original pose for simple recolors](prototype-costumes.md#how-the-portraits-work) preserves it.

**The art disc.** The MK4 artwork disc from Cut Into Fourteen Pieces and CVLT OF OSIRIS has raw BIN SHA-1 `b6a534bba3640b6c566132a0d078c8f6c5caa1bd`. Its 15 standing TIFFs and `SELPAGE4.BMP` give useful independent references. The closest match for every select-sheet face on both Gold atlases was the same fighter, using 58 × 58 interior crops and testing both orientations. Kai scored better flipped. Pose and crop differences matter. These images have not been added to Gold.

### Stored, referenced and playable are different checks

- **Ladder placeholders.** At Set 4 `0x8C0DA908` the final two of 18 pairs reuse Goro and Johnny Cage for slots 16 and 17. The separate `_ns_ladr` record at Set 4 `0x8CE6F0E0` points at another face. The five lists at Set 4 `0x8C109B60` account for 168 entries, none using slot 17. At Gold `0x8C324908` the 23 pointers include Kitana and Noob in slots 16 and 17.
- **Noob vs Reiko.** Arcade revision 1.0 zero-based tower slot 7 is Noob. Its model block 20 matches all 2,311 distinct model positions of Set 4 `NNS_GEO`. In 2.1 and 3.0 the corresponding slot is Reiko. Model block 79 matches all 2,581 positions of Set 4 `NS_GEO`. Here the count combines coincident positions across parts. This differs from the per-part Scorpion count.
- **Noob’s skull.** For Set 4 `NNS_A_GE.GEO`, truncate the coordinates multiplied by 256 toward zero. All 367 distinct part-local positions match the PC alternate. Of 634 position triples, 412 match without regard to order. The Noob mirror test opened `NNS_GEO.GEO` on both sides. Seeing the alternate file on disk does not establish a menu route to it.
- **Kitana’s tower picture.** In the 1.0 table at `0xA00EFF (arcade)`, zero-based slots 13 and 14 share `0xA3000F (arcade)` and resolve through `0xA2FAC7 (arcade)` to Kitana. Check block 61 at byte `0x104800` and palette block 60 at byte `0x5700`. The later two revisions resolve those slots to Jax and Johnny Cage. The portrait alone cannot prove she was selectable in 1.0.
- **The open hands.** Revision 3.0 has a fourth group of Tanya draw records at `0xA3BA67 (arcade)`, referenced at `0xA00F89 (arcade)` outside the regular outfit pointers. The open hands at `0xA3BA99 (arcade)` and `0xA3BACF (arcade)` in model block 88 match Set 4 `KI_GEO` parts 4 and 9. Each matches all 159 positions and 314 triangles. The clenched hands match `TA_GEO` instead. Fourteen of the 16 body parts agree between the Set 4 pair. This is stronger evidence for the Kitana connection than a change of color alone.

## Why The Skull has no floor

Set 4 `0x8C100940` includes room 10, beyond the Practice background wrap at Set 4 `0x8C0BBC12`. The player can request it at room load. It shares the Tomb startup at Set 4 `0x8C03E7D0`. The scenery, torches and eyes draw. At draws 1,098, 1,187 and 1,309 no submitted polygon covers a pixel center on row 470. In Goro’s Lair all 640 centers on that row are covered with the same inputs.

A cracked-stone tile is still present. In Set 4 `SKULL_GE.GEO` read the third decompressed 256 × 256 page, starting at (130, 0), size 96 × 96. The file has 31 pieces with 518 triangle records, 55 on that page. None of their UV bounding boxes touches the square. The corresponding Windows page has a 90 × 90 square at (62, 0). The current OpenMKGold PC import provides a host floor.

A parallel Hidden Palace investigation found the missing geometry on US Nintendo 64. We independently checked the following against that file and the Set 4 tile with the team's decoder.

- US .z64 SHA-256 `ea908a1f790340dc34f1056c4799f7d0984048d90344607f2910d96abf036478`. The file table at `Mortal Kombat 4 (USA).z64+0x40810` identifies asset 94 at `Mortal Kombat 4 (USA).z64+0xEAE200`. The [EDL](https://dsll32.github.io/nviewer/wiki/compression/edl.html) data decodes to SHA-256 `05c263af1fa804aec6b785b20695320c49c2cac85b366086d2e47c68594f7bd4`.
- In the decoded block, part 31 has 100 vertices at byte `0x3054`. They form a 10 × 10 lattice, all at height zero. From byte `0x343C` through `0x392A`, 136 triangles include 26 repeated-index connectors. The other 110 cover 55 cells in rows of 3, 5, 7, 7, 7, 7, 7, 7 and 5. Palette 21 and texture 28 supply a 48 × 48 tile.
- Sampling every second Set 4 pixel from the top left gives a channel-mean correlation of 0.99708 with the N64 tile. The other three sampling offsets are below 0.94. That strongly identifies the picture. The N64 grid is evidence from another platform. It cannot tell us the exact floor placement intended for Dreamcast.

The collaborating investigation also reports a separate 12 × 12 grid in both the April PlayStation preview and the US final. Its Windows CD room test observed the floor routine at `MK4.EXE 0x004BAD10 (PC)` once for each of ten controls, and zero times for The Skull. Fifteen scenery records reached `MK4.EXE 0x004BAA60 (PC)`. That test covered the room path only. We have kept those observations separate from the Set 4 run and left its visible gap intact.
