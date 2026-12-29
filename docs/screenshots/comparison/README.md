# Classic vs Enhanced

These captures use the **v1.3.0 native Windows player**. Each row shows the same moment from two runs. Only the game mode changed. Both runs used the same US V1.006 disc, controllers, resolution, widescreen setting and anti-aliasing. Select a picture to inspect it at full size.

In [One-Time Disc Setup](../../play.md#choose-how-to-play), pick **Play Native Classic Port** for the left column or **Play Native Enhanced Port** for the right. Both can use [custom texture packs](../../play.md#texture-packs) separately. The Classic and Enhanced pairs use the standard disc textures.

## Character select

| Classic | Enhanced |
| --- | --- |
| [![Four rows of five portraits. Cyrax and Baraka are highlighted.](roster-classic.png)](roster-classic.png) | [![The fifth row adds Smoke, Goro, Noob Saibot, Sektor and Cyber Sub-Zero. Pick a Kombat Zone below the grid.](roster-enhanced.png)](roster-enhanced.png) |
| Four rows of five portraits. Cyrax and Baraka are highlighted. | The fifth row adds Smoke, Goro, Noob Saibot, Sektor and Cyber Sub-Zero. Pick a Kombat Zone below the grid. |

## Cyrax fires his net

| Classic | Enhanced |
| --- | --- |
| [![The green net emerges through a closed chest plate.](launcher-classic.png)](launcher-classic.png) | [![The armor separates to reveal the round launcher behind the net.](launcher-enhanced.png)](launcher-enhanced.png) |
| The green net emerges through a closed chest plate. | The armor separates to reveal the round launcher behind the net. |

## Scorpion catches Cyrax

| Classic | Enhanced |
| --- | --- |
| [![Scorpion’s spear draws red blood from Cyrax.](oil-classic.png)](oil-classic.png) | [![The same hit sprays black oil. Options → Blood also lets you restore red.](oil-enhanced.png)](oil-enhanced.png) |
| Scorpion’s spear draws red blood from Cyrax. | The same hit sprays black oil. Options → Blood also lets you restore red. |

## The Prison

| Classic | Enhanced |
| --- | --- |
| [![The center grate stays clear beneath the fan.](prison-classic.png)](prison-classic.png) | [![Steam rises between the fighters. This is one of the restored Arcade Effects.](prison-enhanced.png)](prison-enhanced.png) |
| The center grate stays clear beneath the fan. | Steam rises between the fighters. This is one of the restored Arcade Effects. |

## Main menu

| Classic | Enhanced |
| --- | --- |
| [![Six local choices, with Practice just below Tournament.](menu-classic.png)](menu-classic.png) | [![Online sits between Tournament and Practice.](menu-enhanced.png)](menu-enhanced.png) |
| Six local choices, with Practice just below Tournament. | Online sits between Tournament and Practice. |

## Options

| Classic | Enhanced |
| --- | --- |
| [![The highlighted Blood row is an on/off switch. Jump Pack appears above it.](options-classic.png)](options-classic.png) | [![Blood offers cyborg oil, red or no blood. The row above switches Arcade Effects on or off.](options-enhanced.png)](options-enhanced.png) |
| The highlighted Blood row is an on/off switch. Jump Pack appears above it. | Blood offers cyborg oil, red or no blood. The row above switches Arcade Effects on or off. |

## Original vs Refined picture

These four pairs show **Native Enhanced** on both sides. In [Setup](../../play.md#picture-and-sound), change **Picture** and press the same Play button. Open each image at full size to see the differences at 1708 × 960.

| Original | Refined |
| --- | --- |
| [![Roster with the original portraits and five rows](roster-original.png)](roster-original.png) | [![The same portraits with Refined picture](roster-refined.png)](roster-refined.png) |
| [![Cyrax launches a net at Baraka with the original picture](launcher-original.png)](launcher-original.png) | [![The same net and armor with Refined picture](launcher-refined.png)](launcher-refined.png) |
| [![Square steps in the steam above the floor grate](prison-original.png)](prison-original.png) | [![Smoother mist across the fan, the grate and Baraka](prison-refined.png)](prison-refined.png) |
| [![Main menu with original lettering](menu-original.png)](menu-original.png) | [![Smoother diagonals in the menu letters](menu-refined.png)](menu-refined.png) |

The [renderer](../../../katana-recomp/runtime/play/kr_gl.c) blends adjacent pixels within the relevant part of a texture, so a nearby letter or sprite cannot bleed into the edge. It also smooths partially covered letters with MSAA and adjusts local contrast at the final size. Changing Picture leaves the roster and rules alone.

## Original vs HD Pack

Both columns run Native Enhanced at 1708 × 960. Choose **Build HD Packs** in [One-Time Disc Setup](../../hd-packs.md) to make the right column from your own disc. Look at the portrait edges, the open armor around Cyrax’s launcher, the fan blades and the dragon emblems. Open each image at full size. To isolate the change from the 2× texture sheets, compare the right column here with **Refined** above.

| Original | HD Pack |
| --- | --- |
| [![Roster with the original portraits and five rows](roster-original.png)](roster-original.png) | [![The same portraits with the HD Pack](roster-hd.png)](roster-hd.png) |
| [![Cyrax launches a net at Baraka with the original picture](launcher-original.png)](launcher-original.png) | [![The same net and armor with the HD Pack](launcher-hd.png)](launcher-hd.png) |
| [![Cyrax and Baraka in The Prison with the standard textures](prison-original.png)](prison-original.png) | [![The same frame with Refined picture and the locally built texture sheets](prison-hd.png)](prison-hd.png) |
| [![Main menu with the standard textures](menu-original.png)](menu-original.png) | [![Main menu with the locally built HD Pack](menu-hd.png)](menu-hd.png) |

## HD Cinematics

![Raiden in the rain. The disc picture, Portable and RTX Hybrid use the same crop and instant.](cinematics.png)

To compare on your own disc, open **OpenMKGold-Setup → Build HD Packs → HD Cinematics** and choose **Preview Intro**. Around 32 seconds in, hold **Space** or the bottom face button for the disc picture. Release to see HD again. The [movie guide](../../cinematics.md) explains the two recipes and how to save your selection.

All three panels use the Windows native player’s in-game preview at tick 1,911 (31.85 s). They show the same 460 × 552 crop at (170, 128) of the 1280 × 960 captures. Only the labels and dividers were added. The sizes at the top refer to the video streams. Each run used `--no-config --scale 2 --msaa 0 --shot 1911=intro.ppm` with a different output filename. The disc view used `--preview-intro hybrid` with `MKG_P1=1880:4,1930:0` to hold the comparison button. The other two used `--preview-intro portable` and `--preview-intro hybrid` with the button released.

## Capture notes

The [native player](../../../engine/player.c) wrote whole frames with `--shot`. Each full-frame gameplay PNG preserves the RGB values of the matching PPM. The intro comparison uses the crops described above. All effects come from the player. Each run started offline with a fresh memory card. No saves were edited and no external image filters were used. Only the HD Pack column uses replacement textures.

- **Build** · Windows x64, [OpenMKGold v1.3.0](https://github.com/CodaLilitari/OpenMKGold/tree/v1.3.0), native revision `5d8ad9d2bb8c9e8d`. The local player used for these captures had SHA-256 `20ce32771d11a451bd24d70ed84a4074786a1c3094d1d87984b8268dd415bbe1`.
- **Display** · `--wide --scale 1 --msaa 4` (854 × 480). Original, Refined and HD Pack use `--enhanced --wide --scale 2 --msaa 4` at 1708 × 960. Use the Net script for renders 1129, 2339 and 2976 and the Steam script for render 3110. Add `--refined` on the second pass. For the HD Pack column, add `--textures game/hd-v1/textures --wait-for-textures` to the Refined pass. Use the full path if running outside the installation folder. Menu art stays centered in its original proportions.
- **Timing** · Controller scripts use input ticks. The capture numbers below count completed renders, which start later. Use the same numbers in each mode.

The HD captures used the [disc recipe](../../../recipes/hd-v1.json). The 977 output files matched the [reference pack](../../hd-packs.md) byte for byte. Repeated captures of the same combat frame can differ slightly at individual pixels. Compare the frames at full size.

| Scene | Render | How to reach it |
| --- | ---: | --- |
| Main menu | 1129 | Press Start on the title screen. |
| Options | 1813 | Highlight Options, enter, then move up five rows from Exit to Blood. |
| Character select | 2339 | Choose Arcade, join with P2 Start and select 1 on 1. Leave the cursors at their starting positions. |
| Net | 2976 | Lock in Cyrax and Baraka. P1 uses Back, Back, Low Kick. |
| Spear | 3100 | P2 moves down twice to Scorpion. Lock in both fighters. P2 uses Back, Back, Low Punch. |
| Steam | 3110 | Select Cyrax and Baraka. Enter `303-303` on the versus screen to fight in The Prison. |

<details>
<summary>Exact input scripts and capture command</summary>

Use a fresh working folder and separate output names for each run. Set `MKG_P1` and `MKG_P2` to the scripts below. Each entry is a decimal tick followed by a hexadecimal controller mask. For the menu and roster, use the Net script and its earlier render numbers.

**Cyrax fires his net**

```text
MKG_P1=2200:8,2212:0,2550:4,2562:0,3160:4,3172:0,3760:4,3772:0,4355:40,4362:0,4368:40,4375:0,4381:2,4388:0
MKG_P2=3000:8,3012:0,3760:4,3772:0
```

**Scorpion catches Cyrax**

```text
MKG_P1=2200:8,2212:0,2550:4,2562:0,3160:4,3172:0,3860:4,3872:0
MKG_P2=3000:8,3012:0,3760:20,3772:0,3810:20,3822:0,3860:4,3872:0,4455:80,4462:0,4468:80,4475:0,4481:4,4488:0
```

**The Prison**

```text
MKG_P1=2200:8,2212:0,2550:4,2562:0,3160:4,3172:0,3760:4,3772:0,3910:6,3918:0,3932:6,3940:0,3954:6,3962:0
MKG_P2=3000:8,3012:0,3760:4,3772:0,3910:6,3918:0,3932:6,3940:0,3954:6,3962:0
```

**Options**

```text
MKG_P1=2200:8,2212:0,2550:10,2562:0,2620:4,2632:0,2950:10,2962:0,3010:10,3022:0,3070:10,3082:0,3130:10,3142:0,3190:10,3202:0,3250:10,3262:0
MKG_P2=0:0
```


With the Net script set in the environment, run the installed native player from a terminal. Pass your own image path as `DISC.chd`. For the other scenes change both the scripts and render numbers.

```text
OpenMKGold-game.exe DISC.chd --no-config --classic --wide --scale 1 --msaa 4 --hidden --unthrottled --mute --no-vsync --memory classic-card --frames 4700 --shot 1129=menu-classic.ppm --shot 2339=roster-classic.ppm --shot 2976=launcher-classic.ppm
OpenMKGold-game.exe DISC.chd --no-config --enhanced --wide --scale 1 --msaa 4 --hidden --unthrottled --mute --no-vsync --memory enhanced-card --frames 4700 --shot 1129=menu-enhanced.ppm --shot 2339=roster-enhanced.ppm --shot 2976=launcher-enhanced.ppm
```

</details>

[Back to enhancements](../../../README.md#whats-been-enhanced-vs-retail) · [Fighter changes](../../local-robots.md) · [Arcade effects](../../arcade-effects.md)
