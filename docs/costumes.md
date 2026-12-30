# Choosing a costume

Choose either Enhanced button in [setup](play.md#choose-how-to-play). Either player can pick the alternate colors in solo play, local matches or [online](online.md#extra-fighters). Both online players need the same build. Classic mode and external fighter modules keep their usual controls.

**Using a v1.1.8 download?** Smoke has charcoal and dark purple in that release. The second flip selects [Meat](meat.md). [Upgrade to v1.3.1](updates.md) for the extra shades and shared portrait controls below.

## How to flip a portrait

1. Highlight your fighter. Hold **Start** and tap **Low Punch**.
2. Release both buttons. Wait for the portrait to finish turning before the next flip.
3. When you reach the outfit you want, press **Low Punch** alone. One flip past the last outfit shows Meat’s red skull. One more brings back the default.

| Default controls | Flip | Confirm |
| --- | --- | --- |
| Keyboard | Hold Enter, tap J | J or Space |
| Xbox layout | Hold Menu, tap A | A |
| PlayStation layout | Hold Options, tap Cross | Cross |

## New in development

The Enhanced modes after v1.3.0 add [30 prototype looks for 18 fighters](prototype-costumes.md#flip-counts) **between the retail outfits and Meat**. For lime Cyrax or MK4 Kitana, flip twice. To see Meat on either fighter, flip three times. In the v1.3.0 download the second flip still selects Meat.

Check the portrait before you confirm. In a shared tile, the two halves show each player’s outfit. The [versus screen and arcade ladder](prototype-costumes.md#how-the-portraits-work) follow the selection. Palette swaps keep Gold’s original versus artwork, including both fists and the outline of the hat in [Kung Lao’s mirror match](screenshots/enhanced/retail-kunglao.png).

## Smoke and Cyber Sub-Zero

Count from the default costume. The left and right ends of the fifth row are Smoke and Cyber Sub-Zero.

| Fighter | Start | 1 flip | 2 flips | 3 flips | 4 flips |
| --- | --- | --- | --- | --- | --- |
| Cyborg Smoke | Charcoal | Dark purple | Silver | Violet | Meat |
| Cyber Sub-Zero | Blue | Ice blue | Meat | Back to blue | Ice blue |

**Human Smoke** uses the [Hidden selection](local-robots.md#human-smoke). Select **Hidden**, release Select and tap **Up, Right, Right**. On Smoke, press **Block + Run** together for black gloves and leggings. For silver gloves and leggings, flip once and wait for the turn to finish before pressing **Block + Run**. The combination itself confirms the fighter.

## Mirror matches

Player 2 can choose any outfit. **Only a matching fighter and outfit trigger a color change.** For example, P2 keeps dark purple against charcoal Smoke or any other fighter. If both players choose dark purple Smoke, P1 keeps dark purple and P2 gets violet, even if P2 confirmed first. Choosing violet on both sides reverses the result.

| If both choose the same look | P2 swaps within this pair |
| --- | --- |
| Cyborg Smoke | Charcoal ↔ silver, dark purple ↔ violet |
| Cyber Sub-Zero | Blue ↔ ice blue |
| Human Smoke | Black ↔ silver gloves and leggings |

On a shared cyborg portrait, **1** marks the left half and **2** the right. Both players can flip during the same turn. The preview shows how matching colors will separate if you both confirm. If one player moves away, the other keeps the requested color.

| Charcoal and silver | Dark purple and violet |
| --- | --- |
| ![Charcoal Smoke faces silver Smoke on the versus screen](screenshots/enhanced/mirror-gray-vs.png) | ![Dark purple Smoke faces violet Smoke on the versus screen](screenshots/enhanced/mirror-purple-vs.png) |

## Retail fighters

The US V1.006 disc has **57 distinct outfits across 23 fighters**. You can choose every one directly. Repeated entries in the original four costume slots are skipped. The third outfit takes two flips even for fighters whose fourth slot holds that outfit.

| Fighters | Retail outfits per fighter | Flips to Meat in v1.3.0 |
| --- | ---: | ---: |
| Sonya, Jax, Liu Kang, Johnny Cage, Sub-Zero, Raiden, Tanya, Scorpion, Kai, Reptile, Noob Saibot | 3 | 3 |
| Cyrax, Mileena, Kitana, Kung Lao, Baraka, Reiko, Jarek, Shinnok, Fujin, Quan Chi, Goro, Sektor | 2 | 2 |

In **1 on 1**, two different outfits stay selected. For example, P1 can wear Raiden’s first outfit while P2 wears his third. If both players pick the same look, Gold uses its usual alternate for P2. **2 on 2** shares the retail costume setting across each team. The [extra partner choices](prototype-costumes.md#flip-counts) are independent. A clash involving either partner can change the second team’s setting. [Meat](meat.md) has one shared body for both players.

## How to verify the count

The reference is the US V1.006 `1ST_READ.BIN`, SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The [roster test](../tests/test_roster.c) reads the twenty grid IDs at `0x8C3371F8` and includes Goro, Noob Saibot and Sektor. It compares each fighter’s four 12-byte appearance records at `0x8C32C6F8` against the outfit indices at `0x8C32CE78`. The [flip code](../native/mkg_meat.h) follows the first occurrence of each appearance. The [match loader](../native/mkg_cyber.h) checks for actual duplicates before applying the original parity rule at `0x8C132956`.

To repeat the check with your own boot file, run this from the project root on Linux or WSL with a C compiler and the standard `timeout` command. The file is opened read-only.

```sh
MKG_ROSTER_TEST_BOOT="/path/to/1ST_READ.BIN" sh tests/test_roster.sh
```

The optional check walks the outfits on both sides and exercises all 16 combinations of the original costume slots per fighter under local and online rules.

On 26 December the [Windows build shown here](screenshots/enhanced/README.md#mirror-matches) passed the picker check and loaded all 57 looks in 34 matches. There was one extra reason to check the duplicates. Reiko, Jarek, Tanya, Kai and Johnny Cage can take a different branch when given raw slot 2. For each fighter, P1 followed the same route twice from Smoke with identical timing, carrying slot 0 in one run and slot 2 in the other. In all five pairs, the full versus frame and two in-fight frames matched byte for byte.

To test the **actual picker**, point [`tools/check_costumes.py`](../tools/check_costumes.py) at the [compiled player](agent.md) and your disc. It starts an offline match in a temporary folder, reads 286 selection states across all 25 portraits, then checks a dark purple mirror with P2 confirming first.

```sh
python3 -B tools/check_costumes.py /path/to/game/OpenMKGold-game "/path/to/disc.chd"
```

Use `OpenMKGold-game.exe` on Windows after graphical setup or `OpenMKGold.exe` inside the output directory of a standalone source build. Add `--fights` to load all 57 original outfits in 34 one-on-one matches. The test checks that each default mirror separates and that a deliberate third outfit survives the transition into the fight. The [capture notes](screenshots/enhanced/README.md#mirror-matches) show the colors on screen.

On 29 December 2026, Native Enhanced and Enhanced Recomp on Windows x64 each passed all 286 selection checks, 34 retail mirror matches, 30 prototype mirror matches and the team checks. The team checks verify the incoming partner and the next round. In that run the two players [reached round two at different times](port.md#team-partner-entry).

With a development player, add `--prototypes` for all 30 extra looks in fights and `--teams` to exercise partner entry and the next round. The online check requires a player with networking enabled. It runs both ends on the local machine.

```sh
python3 -B tools/check_costumes.py PLAYER DISC --fights --prototypes --teams
python3 -B tools/check_native_play.py PLAYER DISC --case costumes
```
