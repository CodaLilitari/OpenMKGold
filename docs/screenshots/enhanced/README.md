# OpenMKGold gameplay captures

For v1.2.0, see [Classic and Enhanced side by side](../comparison/README.md) and [Original, Refined and HD Pack](../comparison/README.md#original-vs-refined-picture). The older frames below document when each feature was introduced.

The 640 × 480 frames came from local OpenMKGold development builds using the US V1.006 disc. The original robot and lobby captures document [33444c8](https://github.com/CodaLilitari/OpenMKGold/commit/33444c816bc10bc68779c892a2829dc7fccab490). Each gameplay PNG shows the whole game frame. Click a frame to see it at its original size.

## Mirror matches

These [costumes](../../costumes.md) are in the development build after v1.1.8. The Windows x64 player built from the US V1.006 disc with port revision `a13e4d34` had SHA-256 `ca8f86eb8c0011db06c47bc8be40b806016e00ae0d66e9fd712e9ec575cac6d8`. The [offline player](../../agent.md) captured each complete 640 × 480 game frame at scale 1. The numbers below are frame numbers in each session.

For the shared portrait and versus screens, P2 joined Arcade at the mode menu. For the charcoal and dark purple fights, P2 joined at character selection. Both players picked Smoke at the left end of row five. Neither flipped for charcoal and both flipped once for dark purple. For the other pairs, P1 alone flipped once on Cyber Sub-Zero, both used [Hidden](../../local-robots.md#human-smoke) for Human Smoke, and only P2 flipped twice on Raiden. The two single-player shots show Smoke climbing after two and three flips respectively.

| Charcoal and silver · 3,967 | Dark purple and violet · 4,077 |
| --- | --- |
| ![Charcoal Smoke faces silver Smoke on the versus screen](mirror-gray-vs.png) | ![Dark purple Smoke faces violet Smoke on the versus screen](mirror-purple-vs.png) |
| Both picked charcoal · 6,099 | Both picked dark purple · 6,209 |
| ![P1 wears charcoal and P2 wears silver after choosing the same gray Smoke](mirror-gray.png) | ![P1 wears dark purple and P2 wears violet after choosing the same purple Smoke](mirror-purple.png) |
| One portrait, two players · 3,970 | Cyber Sub-Zero · 4,127 |
| ![Red 1 and green 2 on opposite sides of the Smoke portrait](mirror-select.png) | ![P1 picked ice blue and P2 picked blue](mirror-ice.png) |
| Human Smoke · 4,707 | Raiden, first and third outfits · 4,732 |
| ![Black gloves and leggings for P1 and silver for P2](mirror-human.png) | ![P1 keeps the original Raiden and P2 keeps the third outfit with gold armbands](mirror-raiden.png) |
| Silver Smoke on the ladder · 4,945 | Violet Smoke on the ladder · 5,055 |
| ![Silver Smoke approaches Tanya on the arcade ladder](mirror-silver-ladder.png) | ![Violet Smoke approaches Tanya on the arcade ladder](mirror-violet-ladder.png) |

### Online mirror matches

The same Windows build ran on both sides of [direct and local relay matches](../../online.md#development-build-connection-checks). Both installations had a local [Skull import](../../arenas.md#import-the-skull-from-mk4-pc). The images show P1’s full game frame at scale 1, render request 4,155 in each session. The direct pair chose charcoal, and the relay pair both flipped once. The latency reading in the corner belongs to the player who took the screenshot.

| Direct · charcoal and silver | Relay · dark purple and violet |
| --- | --- |
| ![Smoke in the two gray shades on The Skull](mirror-online-gray.png) | ![Smoke in the two purple shades on The Skull](mirror-online-purple.png) |

## Meat

These frames show the [offline costume shortcut](../../meat.md) in a development build after v1.1.4. The Windows x64 player used for all seven frames had SHA-256 `b3e4b21d0609bc28516bfec862f5a7790f92d3d45899407d5b6e26d4045711e6`. The [offline driver](../../agent.md) captured full 640 × 480 game frames at scale 1. Frame numbers are local to each session.

| Scorpion after three flips · 3,802 | Arcade ladder · 4,727 |
| --- | --- |
| ![Meat appears on the selected portrait](meat-select.png) | ![Meat climbs the tower beside Tanya](meat-ladder.png) |
| Cyrax after two flips vs. Baraka · 4,106 | Scorpion's spear vs. Tanya · 5,168 |
| ![Meat faces Baraka](meat-versus.png) | ![Meat uses Scorpion's spear](meat-spear.png) |
| Only P1 has flipped Cyrax twice · 3,939 | Both players have flipped Cyrax twice · 4,379 |
| ![P1 badge on the shared Cyrax tile](meat-shared.png) | ![Both players use Meat](meat-mirror.png) |

Smoke and Cyber Sub-Zero both selected Meat after two flips each. With Cyborg Oil on, the spear hit produced red blood at frame 4,648.

![Meat on Smoke spears Meat on Cyber Sub-Zero](meat-robots.png)

## Online Meat and cyborg blood

These [v1.1.5 tests](../../online.md#meat-and-cyborg-blood) used two connected Windows x64 players with SHA-256 `8479956d714539051d191ffcb9b845365267ca576d66583156d1fb08a946b72d`. The players ran with `--scale 1`, scripted controller inputs and `--shot`. The full frames below are identified by render request within each run. P1 or P2 and the measured ping appear at the top right.

| Direct, both players selecting Meat · P2 3,270 | Same match, Cyrax and Sektor moves · P2 4,120 |
| --- | --- |
| ![Meat on the first and fifth rows](net-meat-select.png) | ![Two Meat fighters with Cyrax and Sektor labels](net-meat-duel.png) |
| Relay, shared Blood option · P2 2,540 | Same match, Meat on Baraka · P1 4,580 |
| ![The guest sees Cyborg Red](net-blood-options.png) | ![Cyrax faces Meat in the relay match](net-meat-versus.png) |
| Direct, Cyborg Oil · P1 4,070 | Relay, Cyborg Red · P1 5,270 |
| ![Cyrax takes the spear hit and bleeds black oil](net-blood-oil.png) | ![Cyrax bleeds red after the same hit](net-blood-red.png) |

## Online play in v1.1.2

| Create Lobby | Direct Join |
| --- | --- |
| ![Direct host at port 7845 with rollback 8](host.png) | ![Guest entering an example LAN address with rollback 8](join.png) |

These are whole 640 × 480 game windows from the Linux x64 build used for [the v1.1.2 rollback checks](../../online.md#rollback-in-v112), SHA-256 `5ab2428d011200c4b17e7c41c73abeabe7f71a8059aa213ec18a3b15f1462647`. On an isolated display, `KR_OPEN_ONLINE_MENU=2` opened Online Kombat. Keyboard input selected the roles and entered an example LAN address. Both kept the default of eight frames of rollback.

## Online play in v1.1.1

| Player 1 picks the mode | Player 2 joins with Start |
| --- | --- |
| ![1 on 1 Kombat selected](online-mode.png) | ![Both players on the online character select screen](online-select.png) |

These two frames show [loopback play](../../online.md#measured-verification-on-mortal-kombat-gold) with rollback disabled in the [v1.1.1 Linux x64 package](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.1.1) and US V1.006 (player SHA-256 `b853fd9c08282a54e02e56a2c096b6b11798ec5c7622573cc4a005ecf606de4e`). The game captured the direct host at render request 1,940 and the relay guest at request 2,770. The PPM files were converted to PNG.

## Launcher update setting

[First launch](../../play.md#one-time-setup) and [update controls](../../updates.md#check-for-updates) in the Windows x64 launcher built locally for v1.1.3. Both views show the new Python picker, prerequisite check and log button with the [original flared capitals](../../../launcher/setup_font.h).

| Default setup | Update checks enabled |
| --- | --- |
| [![One-time setup with update checks off](../setup-gui.png)](../setup-gui.png) | [![Automatic checks on with confirmation before installation](../setup-updates.png)](../setup-updates.png) |

The launcher's `--setup-shot` option captured these 960 by 600 frames in the Windows native preview. The first shows a fresh installation before disc selection. The second shows a verified disc with Refined picture, HD Sound and automatic checks enabled. Both PPM captures were converted to PNG and checked pixel for pixel.


## Smoke and Options in v1.1.1

These are whole frames from a Windows x64 player built locally with the v1.1.1 changes (SHA-256 `ca141af0a8d5d7b1c0c2e1b2c4c5adf7ce0fda6fe531ab3cf456373c51e6eb83`). The [offline MCP driver](../../agent.md) supplied the inputs. Frame numbers are local to each run.

On Smoke, P1 held Start, tapped Low Punch and released both. Watch the bottom-left cell as the portrait turns. The top-left Cyrax portrait stays in its original orientation.

| Charcoal · 3,742 | Flip · 3,782 | Purple · 3,870 |
| --- | --- | --- |
| ![Charcoal Smoke](smoke-gray.png) | ![Yin-yang on Smoke's cell](smoke-flip.png) | ![Purple Smoke](smoke-alt.png) |

In Options, P1 moved up five rows from Exit and pressed Right twice. [Cyborg blood settings](../../local-robots.md#cyborg-blood) explain the scope of each choice.

| Oil · 3,329 | Red · 3,386 | Disabled · 3,443 |
| --- | --- | --- |
| ![Cyborg Oil](options-oil.png) | ![Cyborg Red](options-red.png) | ![Blood Disabled](options-off.png) |

## Hidden Human Smoke

For the v1.1.1 selection capture, P1 chose Hidden, tapped Up, Right, Right, then held Run for 11 frames and both Block and Run for 12. The remaining Human Smoke images came from an earlier Windows player (SHA-256 `89efd2f4e5cd9535650539a0c36b9b5fe6da11c7de91cdc9d6743356fedfa2c2`). P2 picked purple Smoke for the battle and spear captures. A separate run used regular Sub-Zero to check both faces side by side. The ladder capture comes from single-player arcade.

| Locked portrait · 5,873 | Versus Sub-Zero · 6,172 |
| --- | --- |
| ![Human Smoke in the lower left cell](human-select.png) | ![Gray masked ninja beside blue Sub-Zero](human-versus.png) |
| Vapor · 6,522 | Spear · 6,751 |
| ![Both forms of Smoke in combat](human-smoke.png) | ![Human Smoke throws Scorpion's spear](human-spear.png) |

[Human Smoke on the arcade ladder · 4,872](ladder-human.png)

## Local versus

The v1.1.1 selection frame shows P1 on Cyber Sub-Zero and P2 on Smoke. P2 then used Start and Low Punch to flip to purple. The original versus and combat frames below show the same pairing and a separate match between both Smoke outfits.

| Character select · frame 5,700 | Versus · frame 6,076 |
| --- | --- |
| ![Fifth row with Smoke, Goro, Noob Saibot, Sektor and Cyber Sub-Zero](roster.png) | ![Blue Cyber Sub-Zero faces purple Smoke on the versus screen](versus.png) |
| Combat · frame 6,336 | Smoke mirror match · frame 6,076 |
| ![Frost and vapor during combat](robot-fight.png) | ![Smoke in charcoal facing Smoke in purple](smoke-versus.png) |

## Arcade ladder

P1 confirmed charcoal Smoke directly in one arcade run and purple Smoke after the flip in another. Both use the v1.1.1 build above. The Cyber Sub-Zero capture is from the earlier Windows build. See the [fighter guide](../../local-robots.md) for the selection inputs.

| Cyber Sub-Zero · 4,630 | Charcoal Smoke · 4,534 | Purple Smoke · 4,662 |
| --- | --- | --- |
| ![Cyber Sub-Zero on the tower](ladder-cyber.png) | ![Charcoal Smoke on the tower](ladder-charcoal.png) | ![Purple Smoke on the tower](ladder-purple.png) |

## Online Kombat

The Linux player ran under Xvfb in WSL. A local test server supplied twelve sample rooms and scripted chat messages. The loopback address shown in the images is for testing on one machine. See [online play](../../online.md) to configure your own server.

![Online Kombat entry page](online.png)

| Find Lobby | Lobby Chat |
| --- | --- |
| ![Six demo rooms with connection mode, code, delay, rollback and player count](lobbies.png) | ![Demo lobby conversation with the Say field selected](chat.png) |

## Arcade effects

[Arcade effects](../../arcade-effects.md), 640 × 480 at `--scale 1`, from a Linux x64 build of the v1.1.7 code (player SHA-256 `27802902a9ecbbe1c9fedd97efe699ab6cf8e52332deea2bf74216103be2a8fb`). Whole frames taken with `--shot`, driven by scripted controller input in The Prison (Kode `303-303`). To reach these moments quickly, the runs start from save states with a few words of memory set: Explosive Kombat (bit 4 of `0x8C316268`, as Kode `050-050` sets it), Player 2's health nearly gone (`0x8C31624C`), and for Raiden one round already won (`0x8C31626C`). The two frames without the effects are from the same build with the Options switch off. Numbers count frames from the start of the scripted fight.

| Effects on | Effects off |
| --- | --- |
| ![White flash, organs and the winner in the air](arcade-flash.png) | ![The same frame without the effects](arcade-off.png) |
| Explosive knockout · 121 | The same · 121 |
| ![Blood across the lens](arcade-lens.png) | ![The same frame without the effects](arcade-off-lens.png) |
| Blood on the lens · 164 | The same · 164 |

| Raiden's victory pose · 514 | Steam in The Prison · 35 |
| --- | --- |
| ![Raiden lit, the arena dark](arcade-raiden.png) | ![Steam from the floor](arcade-steam.png) |
| Ice clone · 60 | Options |
| ![Light on the clone's shoulder](arcade-clone.png) | ![The Arcade Effects row](arcade-options.png) |

The clip in the [main README](../../../README.md#arcade-effects) is 20.4 seconds long, 540 × 1,216 at 60 frames a second, SHA-256 `aa0b0b1148be5ad8f1a952ff48147218c0198cb463bf61b6eb3c8a25eda56673`. It is attached on GitHub and not stored in this repository. Its Gold panels are from the build above at `--scale 2 --msaa 4`, with the switch off and on. The arcade panel is MK4 version 3.0 in MAME 0.264, given the same fighters, arena and moves. MAME does not emulate the board's lighting of models, so compare the effects and not how the fighters are lit.

## Kombat Zones

[Stage selector and fights](../../arenas.md) from the enhanced Windows player after v1.1.5. The online captures are 640×480 with two local processes, rollback 8 and delay 2. The direct game shows P1 selecting The Ladder at render 3180 and P2 fighting there at 3800. Dry Wind is P2's direct view at 3800. Red rain is P1's view at 3800 after P2 picked the stage through the relay. The Skull is an offline Practice capture at render 3200, 1708×960, widescreen and 4× MSAA, using locally imported MK4 PC data.

## Online extra fighters and optional stage

The [online fighter guide](../../online.md#extra-fighters) and [stage availability guide](../../arenas.md#online-availability) use in-game captures from the Windows x64 development build after v1.1.5, executable SHA-256 `dd3e7f5e53177c462def6fcb2c8c5c97ffb67b1755a39df34b3adb48ff271db0`. Two local clients used 640×480, delay 2, rollback 8 and injected latency (`KR_NET_LAG=40:10`).

- Direct, both imports verified, P1 view. Render 2920 shows Skull Ready, 3320 shows both outer portraits selected, and 3915 shows Smoke and Cyber Sub-Zero fighting on The Skull. P2 ran muted while P1 used SDL dummy audio.
- Local relay, only P2 has the import, P2 view. Render 2920 shows Skull Off, 3570 shows the Human Smoke and purple Smoke versus art, and 3915 shows both fighters on The Ladder. Both players used SDL dummy audio.

In each run, the two players agreed on all 5,405 finalized gameplay records and all 32 sampled images outside the P1/P2 latency indicator. The audio state is local and was excluded from the mixed-audio comparison. The hits on Human Smoke had the oil flag clear. Hits on the three mechanical outfits had the oil flag set.

The earlier [spear](net-smoke-spear.png) and [freeze](net-cyber-freeze.png) captures came from a third direct run on The Ladder with neither player importing The Skull. P1's renders 3980 and 4180 show the two special moves. With the same build, latency settings and SDL dummy audio on both sides, all 5,550 finalized records and 32 sampled images matched outside the latency indicator.

## Smoke and Cyber Sub-Zero special moves

The [move guide](../../local-robots.md#special-moves) shows full 640 × 480 frames from Windows x64 development player SHA-256 `38a1405fce294c92e606a2261eb6f9fbdf0a0993f6d9b8191fbd5cb05ee90ad9` with Gold US V1.006.

- `cloak-vanish.png` shows Reptile and gray cyborg Smoke at local frame 6,400. `cloak-return.png` shows Human Smoke and purple cyborg Smoke at frame 6,756 of a second match. Both players pressed Block and High Kick together for 12 frames, released for 136 and repeated the chord. The offline driver captured every frame at 640 × 480.
- `harpoon-flight.png` and `harpoon-pull.png` show charcoal Smoke at frames 6,311 and 6,323 of a local two-player run. The [offline driver](../../agent.md) advanced one frame per capture, starting after frame 6,280. P1 used Back, Back, Low Punch.
- `sektor-missile.png` and `cyrax-net.png` show the split chest armor at frames 6,279 and 6,496 of a separate local two-player run. Starting after frame 6,250, P2 fired a straight missile with Forward, Forward, Low Punch. P1 answered with Back, Back, Low Kick for the net.
- `human-hand-spear.png` and `purple-harpoon.png` show the two Smoke forms firing on The Ladder at P1 render requests 3,980 and 4,522 in a local relay match. Only P2 had the optional stage. P2 ran muted. Both clients logged suppression of the spear speech cue.
- `freeze-bomb.png` and `ice-uppercut.png` show a frozen opponent and the follow-up teleport on The Skull, at P1 requests 4,090 and 4,230 in a direct loopback match. Both clients had the optional stage and used SDL dummy audio.

Each online run used two frames of input delay, eight frames of rollback and simulated latency (`KR_NET_LAG=40:10`). In each, the peers matched on 5,700 finalized game states and 32 captures outside the ping indicator. The relay comparison excluded local audio state. These are same-machine tests.

For historical comparison, the [older hand throw](net-smoke-spear.png) and [regular ice blast](net-cyber-freeze.png) document the earlier online build described above.

## Chest launcher fatalities

Both images show local two-player matches in the enhanced Windows development build with a US V1.006 disc. The offline driver captured the game at 640 × 480 after each frame. A test-only build enabled Gold’s one-button fatalities, set P1 one round from winning and lowered P2’s health. P1 scored the knockout with Low Kick and triggered the finisher with Low Punch. The game ran the original finisher scripts with the same torso renderer as the playable preview.

- `sektor-compactor.png` shows orange Sektor against Baraka at frame 6,598, with the compactor extending from his chest.
- `cyrax-barrage.png` shows unmasked Cyrax against Sektor at frame 6,648, midway through the barrage.

The test executable had SHA-256 `8b0e2659d3b12f2ff41013fec7b388a7b650a3db8d47bfdc43db667363e4ed2e`. The playable preview omits the test shortcuts. Separate P2 runs checked red Sektor and masked Cyrax. In the latter, an interrupt during the torso draw previously left 16 requests without a scene. Replaying the same inputs with the fix drew all 5,888 requests.

For the playable Windows build (`be663389e7fedd21497b1db0a074a069e1af56f476331e1cf4fe37eda6cc8814`), the [special move tests](#smoke-and-cyber-sub-zero-special-moves) were repeated over direct and relay loopback. Each pair matched on 5,700 finalized game states and 32 images outside the ping indicator. The relay test excluded local audio. These runs checked special moves online. The fatality captures above were offline.

### Shared air throw

These captures come from two Windows clients running the v1.1.6 candidate with eight frames of rollback. P1 jumped at input frame 4,800. P2 faced left, tapped Down at 4,802, held Left from 4,805, added Block at 4,807 and tapped Low Punch at 4,820.

- [Purple Smoke catching Human Smoke](air-throw-smoke.png) shows the relay match on The Ladder at render 4,002. Only the guest had The Skull installed, so it stayed off the menu.
- [Cyber Sub-Zero slamming Smoke](air-throw-cyber.png) shows the direct match on The Skull at render 4,008. Both clients had matching arena data.

For each connection, 5,700 finalized gameplay states matched and all 32 captures matched outside the ping indicator. The relay comparison excluded local audio. Both sessions used the same executable with SHA-256 `f4e59044e668a40e8637b8d1847a8a0c4ebd0a5dc7fe4b0fb56d55940cb12958`.
