# Kombat Zones

The expanded selector is available since v1.1.6. Choose **Play Native Enhanced Port** or **Play Enhanced Recomp** in setup. Both players need the same build for online play.

## Choose a stage

In **Arcade → 1 on 1 Kombat**, have Player 2 join with **Start**. Once both cursors appear, either player can hold **Start** and tap **Left** or **Right** on the fighter grid. On a keyboard, hold **Enter** and tap the arrow keys. Release Start before confirming a fighter. This leaves the existing Start + Low Punch costume flip available.

The **Kombat Zone** strip at the bottom shows the shared choice. You can change it while your fighter cursor is still active. The last change before both fighters lock in wins. A stage Kombat Kode entered on the versus screen still takes priority. Leave **Auto** selected for the game's usual stage choice. Single-player Arcade keeps its original stage rotation.

![The shared Kombat Zone strip during an online match](screenshots/enhanced/zones-select.png)

| From Auto | Arena |
| --- | --- |
| Left once | The Ladder |
| Right once | Wind World with ordinary rain |
| Right twice | Wind World with red rain |
| Right three times | Wind World without rain |
| Left twice with The Skull available | The Skull |
| Left twice without The Skull, three times with it | Drowned Line |
| Left three times without The Skull, four times with it | Cinder Row |

In **Practice**, highlight **Kombat Zone** and use Left or Right without Start. **Red Rain** and **Wind Dry** follow **Wind**. Moving right from **Soul** cycles through **Cinder Row**, **Drowned Line**, **The Ladder** and, if imported, **The Skull**. Choose **Begin Practice**. The VMU saves a standard arena number, so reselect special variants after restarting the game.

| The Ladder | Wind World with red rain | Wind World without rain |
| --- | --- | --- |
| ![Moonlit mountain arena](screenshots/enhanced/zones-ladder.png) | ![Red rain and splashes](screenshots/enhanced/zones-red.png) | ![Dry Wind World](screenshots/enhanced/zones-dry.png) |

## From Drowned Line to Cinder Row

**Available in both Enhanced modes.** These two original arenas use your Gold disc. You can play them locally, online or in Practice. Each player can choose whether to build the [HD pack](hd-packs.md). Neither arena needs The Skull, another game or a prototype.

| Drowned Line | Cinder Row |
| --- | --- |
| ![Cyrax and Baraka at the flooded station clock](screenshots/enhanced/drowned-line.png) | ![Cyrax recovers on the roof under an eclipse](screenshots/enhanced/cinder-row.png) |

1. Choose **Drowned Line**. From the default **Church** in Practice, move to **Kombat Zone** and tap Right four times.
2. Get close, hold Down and press **High Punch**. Either fighter can open the way. A miss, a block or a finishing blow leaves the floor intact.
3. Follow the opponent through the ceiling. Once they land, your fighter jumps through the other opening automatically. No second input is needed. The match continues on the roof, including the next round.

The station music fades with the punch. Listen for a second, heavier impact when the fighter hits the ceiling. The deck splits, stones roll past and the first chunks clatter onto the roof before the fighter lands. Then the other fighter jumps through the hatch and Cinder Row's theme comes up. Adjust the music and effects separately in Options. The full sequence works with both original and HD sound.

Choose **Cinder Row** directly to start upstairs. There is only one level change per match. **Auto** and the original arena Kodes retain the usual rotation.

The camera and order of the jumps take their cues from the [Subway uppercut in the MK series](https://www.youtube.com/watch?v=lb-c9O2TDDE&t=4s) and [Trilogy gameplay](https://www.youtube.com/watch?v=27dGfeGOOvg&t=81s). The station clock, passing train, flooded hall, eclipse and both decks are new work for OpenMKGold. The music plays from the local disc. Tracks 32 and 31 are outside Gold’s regular stage table. They may be used elsewhere in the game.

## Import The Skull from MK4 PC

This optional restoration uses the geometry, textures and flame frames from your own MK4 PC `FILESYS.DAT`. The supported US CD and GOG archives have the same contents. The model has no separate floor, so this version uses The Ladder's floor, stage rules and camera. No original Skull soundtrack or stage fatality has been established.

![The Skull in Practice with the restored PC fire](screenshots/enhanced/zones-skull.png)

1. Complete [one-time setup](play.md#one-time-setup) for Gold and close the game.
2. Open a terminal in your installed OpenMKGold folder. On Windows Full, run the following command with your own archive path.

   ```powershell
   .\python\python.exe -B .\tools\import_skull.py "C:\Games\Mortal Kombat 4\FILESYS.DAT"
   ```

   With a system Python 3.10 or newer, use `python -B tools/import_skull.py "/path/to/FILESYS.DAT"` or `python3`. For a separate source checkout, add `--game "/path/to/OpenMKGold/game"` to point at the installed folder containing `disc.txt`. Keep the installation outside Git.
3. Restart the enhanced player. Select **The Skull** in Practice or Versus. For online play, have the other player import their own copy and restart too.

The importer reads the two original games without changing them. It creates one local file, `game/skull.bin`. Do not share it. To disable the room, move this file outside the game directory and restart. An identical reimport is safe. A different existing file is never overwritten. The built-in updater preserves the local cache.

## Online availability

Direct and relay matches use the same check. When both cursors appear, look at the **Kombat Zone** bar.

- **Auto - Skull Ready** means both players have the supported import. Hold Start and tap Left twice from Auto to choose **The Skull**.
- **Auto - Skull Off** means at least one copy is missing or failed verification. Both players can keep playing. Left twice from Auto selects **Drowned Line**. In v1.3.x that input selects The Tomb.

| Both players have The Skull | Only the guest has The Skull |
| --- | --- |
| ![Online roster with Skull Ready](screenshots/enhanced/net-skull-ready.png) | ![Same roster with Skull Off](screenshots/enhanced/net-skull-off.png) |

Each player checks the length and SHA-256 of their own file before the match. Only an availability flag travels over the network. The result stays fixed for the session, including during rollback. If the room is unexpectedly missing, check each player's own `game/last-run.log`. Its `features` line adds up 1 for The Skull and, since v1.1.7, 2 for the [arcade effects](arcade-effects.md). `local` is this player's sum and `shared` is what both players have. An odd `local` beside an even `shared`, such as `local=03 shared=02`, means this player passed verification and the other one did not. If `local` is even, check your own installation. Move a damaged file aside before importing again.

## Implementation and verification

All Dreamcast addresses refer to US V1.006 `1ST_READ.BIN`, SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The [disc inventory](../data/disc-files-us.tsv) records the original files.

- [Drowned Line and Cinder Row](../native/mkg_crossing.h) use the page and ten mesh slots normally reserved for `NIGHTS_G` (key `0x92`) only while a custom zone is active. The upload checks for a 128 KiB window clear of the image. Nine zero-area triangles preserve the cloud object indices. The tenth mesh holds the rooms, train, spray, embers and falling masonry. Switching back to The Ladder invalidates the shared page. The [arena art builder](../tools/zone_art.py) packs [original artwork](../native/crossing.png) created with OpenAI ImageGen from text descriptions of the two scenes. It reads no game artwork. The standard page is 512×512 ARGB1555. The optional 2048×2048 PNG uses the same UVs.
- [Hit and camera hooks](../native/enhancements-us-v1.006.csv) use `0x8C0FDEC0` for the confirmed uppercut (action 265, new blow count, reaction 2 and health remaining), `0x8C066620` for framing and `0x8C16B5C0` for the shadow. The stage moves 11 units past the camera. The victim's ordinary knockdown at `0x8C098520` gets lower gravity and less horizontal velocity, extending the airtime to about 80 ticks. `0x8C1581A0` gives the attacker a neutral jump at tick 85, after the input history has updated. Controls resume at 123. The phase and scenery clock at `0x8C00EEA3` and `0x8C00EEAC` advance from pad sampling at `0x8C0E1020` and travel with rollback. They stand still on pause.
- The [match code](../port/match.c) reads the 14 stage cues from `0x8C316174`. The CD table at `0x8C2EBA2C` maps commands 78 and 75 to looping tracks 32 and 31. Both are outside the normal arena cue list. [The audio hook](../native/mkg_cyber_voice.h) redirects cue 97 only in these rooms. The track changes on the ceiling break and stays upstairs for later rounds. The audio comes from the player's own Gold disc. Reading the 14 cues in order gives track IDs `13, 16, 10, 4, 24, 7, 10, 22, 19, 22, 44, 47, 50, 50`. Command 75 has the pair `(31, 1)` at `0x8C2EBC84` and 78 has `(32, 1)` at `0x8C2EBC9C`. The second value selects looping.
- The [transition](../native/mkg_crossing.h) uses the confirmed hit as tick 1. At full music volume, track 32 fades over 15 ticks (a quarter second). The music slider at `0x8C3369A8` stays unchanged. Track 31 starts on tick 19 so its quiet opening runs under the fall. This timing is specific to Gold. All six effects come from the shared `FX.KAT` bank. On ticks 19, 20, 24 and 49, commands 545, 770, 785 and 775 play samples 73, 110, 113 and 111 for the impact, split, rolling stone and first pieces hitting the roof. On ticks 90 and 98, commands 530 and 420 play samples 70 and 52 for the jump and the hatch. The [comparison test](../tools/compare_players.py) checks those offsets against the music change even if rollback logs the same tick twice.
- [Arcade MK4 1.0 had different Elder Gods music](arcade-music.md). We followed the game’s sound commands in 1.0, 2.1 and 3.0. The 1.0 music has no close match in the Gold CD audio comparison.
- We also checked two [earlier MK4 builds](prototype-costumes.md#where-the-looks-came-from) for music. The April PlayStation disc (BIN SHA-1 `6b6079cb115e80e047d60b9bf7f99526e0c68f79`) has one MODE2/2352 data track. All 9,952 sectors have matching XA subheader copies. None sets the audio bit. The [October Dreamcast archive](mk4-reference.md#which-build) lists 347 GFX files, 347 BMP files, 112 BIN files, 112 GEO files, four ANIMDAT files and an ELF. There is no separate soundtrack in that listing. These checks leave open the possibility of sound inside other data.
- [The two-player check](../tools/check_native_play.py) accepts `PLAYER DISC --case crossing --lag 40:10 --guest-textures PATH_TO_HD_TEXTURES`. On Windows, the direct and relay runs agreed on all 6,000 confirmed states with delay 1 and rollback 8. The relay guest alone used HD textures. Each player logged both music cues and the oil mark on Cyrax's landing. See the [capture inputs](screenshots/enhanced/README.md#drowned-line-and-cinder-row).
- [Arena hooks](../native/mkg_arena.h) use the stage table at `0x8C31B828`. The 14th record loads `NIGHTS_G`. The task at `0x8C08BEC0` consumes a one-based request at `0x8C3161F4`. We apply the shared choice once when no arena Kode was entered. Goro's forced Lair preload is handled at return address `0x8C08CEBA`. The original Kodes remain available, including `363-363` for The Ladder, `020-020` for red rain and `060-060` to suppress rain on Wind.
- Wind init at `0x8C099600` uses bits `0x1000` and `0x0200` at `0x8C316268`, and the red latch at `0x8C31BBA8`. The Practice menu resets flags after preloading, so the hook sets weather at stage initialization. Left/right handlers at `0x8C15A120` and `0x8C15A140` keep the saved index at `0x8C3364B8` in 0–12. The menu draws through `0x8C15A1E0` with a temporary name pointer. The real index reaches the loader via `0x8C15A9DE`.
- [Roster state](../native/mkg_roster.c) holds the VS selector in a previously unused byte in the existing 236-byte rollback block. Game-owned pad state drives changes. The display uses the disc menu font and the Options backdrop. [Tests](../tests/test_roster.c) cover rollback, guest input, classic behavior, menu bounds, weather masks, Kode precedence and Goro.
- [OpenMK4](https://github.com/CodaLilitari/OpenMK4) provided the PC format lead. We independently checked the PC CD executable, SHA-256 `45791cdf120f825d422b51be96ce856395808dca43c5f983aed33541fa9140f5`. MK4.EXE `0x004F11C8` (PC) labels stage 10 Skull. MK4.EXE `0x004A3080` and `0x004A30A0` (PC) wrap the menu over 0–9. The scene at MK4.EXE `0x00503B44` (PC) and animation lists at MK4.EXE `0x00501180` and `0x0050119C` (PC) identify the alternate blocks. Six torch frames last five ticks each, and ten background fire frames last four ticks each.
- The [PC reader](../tools/skull_pc.py) checks the archive and `SKULL_GE.GEO` hashes before decoding. The [importer](../tools/import_skull.py) maps the PC mesh at 1/256 scale onto the floor object at `0x8C5767DC`. The [player](../native/mkg_skull.h) verifies the complete cache before applying it to the local page 13 load. It invalidates the shared page when switching between rooms.
- On Windows, two local player processes ran 5,290 frames per case with rollback 8, input delay 2 and injected latency (`KR_NET_LAG=40:10`). P1 selected The Ladder and dry Wind directly. P2 chose red rain through the local relay. Both peers' finalized frame logs matched in each case. These were loopback tests through combat, without a public server. See [capture notes](screenshots/enhanced/README.md#kombat-zones).
