# OpenMKGold gameplay captures

The 640 × 480 frames came from local OpenMKGold development builds using the US V1.006 disc. The original robot and lobby captures document [33444c8](https://github.com/CodaLilitari/OpenMKGold/commit/33444c816bc10bc68779c892a2829dc7fccab490). Each gameplay PNG shows the whole game frame. Click a frame to see it at its original size.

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

The launcher's `--setup-shot` option captured both 960 by 600 frames before disc selection. Update checks were off in the first capture. The second used the saved `auto-update.txt` preference beside the launcher. Both PPM captures were converted to PNG and checked pixel for pixel.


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
