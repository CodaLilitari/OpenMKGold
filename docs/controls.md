# Controls

The default [controls](../play/controls.txt) let you use a keyboard or an SDL3 gamepad. After [graphical setup](play.md#one-time-setup), the active files are in `game/` inside the unpacked folder. In the separate [Python launcher](../tools/gold_launcher.py), choose **Offline controls** for solo play or local Versus. For Host and Join, each computer sends one local player's input. The launcher keeps the keyboard and gamepad together on that player's port.

**Playing from two PCs?** See [how to host or join](../README.md#play-online). At character select, Player 2 presses **Start** (`Enter`) for the second cursor. The extra local bindings are for two people sharing a PC.

## Keyboard layouts

If the key just left of `1` is labeled `^`, use `key:^` or `key:Caret` in your controls file. For example, `a = key:J key:Space key:^ pad:south` adds that key to Low Punch and Select. The bindings display calls it `key:Grave`. Shift+6 is a separate input.

The three names refer to physical scancode 53. Repeating them on the same line still gives one binding. To check the active profile, open the installed `game` folder and run `.\OpenMKGold-game.exe --print-bindings` in PowerShell or `./OpenMKGold-game --print-bindings` on Linux or macOS. If you see an unknown key error on an older build, use `key:Grave` or update Katana and rebuild the game. [Issue #2](https://github.com/CodaLilitari/OpenMKGold/issues/2) tracks the original request.

## MK Gold Dreamcast Layout (US V1.006)

The reference is MK Gold's **Configure Controller 1** menu and the Maple polling routine in US V1.006 `1ST_READ.BIN` (SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`). The routine at `0x8C05F9B0` calls `pdGetPeripheral` at `0x8C044306` once per frame.

| Dreamcast Input | MK Gold Action | Keyboard (`play/controls.txt`) | Gamepad / Fight Stick |
| --- | --- | --- | --- |
| D-Pad / Analog Stick | Move, Jump, Crouch, Menus | `W A S D` or Arrow keys | D-Pad or Left Stick |
| **X** | **High Punch (HP)** | `U` | West (`X` / Square) |
| **Y** | **High Kick (HK)** | `I` | North (`Y` / Triangle) |
| **A** | **Low Punch (LP)** / Select | `J` or `Space` | South (`A` / Cross) |
| **B** | **Low Kick (LK)** / Back | `K` | East (`B` / Circle) |
| **L** (Left Trigger) | **Block** | `L`, `Left Shift`, or `Q` | `LT` / `L2` or `LB` / `L1` |
| **R** (Right Trigger) | **Run** | `O`, `Left Ctrl`, or `E` | `RT` / `R2` or `RB` / `R1` |
| **Start** | Start / Pause / 2P Join | `Enter` | Start / Menu |
| Fast Forward | Runtime speed-up | `Tab` (hold) | — |

Window hotkeys reserved by `kr_play`: `Esc` quit, `F5` save state, `F9` load state, `F11` fullscreen, `F12` screenshot.

For [stage select](arenas.md) in enhanced play, hold **Start** and tap **Left** or **Right** when both players have joined. Release Start before selecting your fighter. In Practice use Left or Right on **Kombat Zone** without Start.

To [change costumes](costumes.md), hold **Start** and tap **Low Punch** on the fighter. Use `Enter` + `J` on the keyboard or Start/Menu + South on a gamepad. Release both and wait for the portrait to finish flipping. Repeat to browse. Press Low Punch alone to confirm. [Dark purple Smoke](local-robots.md#smokes-costumes) takes one flip. The development build adds silver on the second flip and violet on the third.

With **Online & Extra Fighters** enabled, go to **Options → Blood** and press Left or Right to choose [cyborg oil, red blood or blood disabled](local-robots.md#cyborg-blood). Online, Player 1 sets this for both sides after connecting and before starting Arcade. **Options → Arcade Effects** works the same way and turns the [arcade effects](arcade-effects.md) off or on.

To play as [Meat](meat.md) locally or online with **Online & Extra Fighters** enabled, use the same flip on any fighter. Keep flipping past the normal outfits until the red skull appears. Confirm with Low Punch alone. One more flip returns to the default costume.

For [Human Smoke](local-robots.md#human-smoke) in local or online enhanced play, select Hidden and release Select. Tap Up, Right, Right to reach Smoke. Press **Block + Run** together (`Q` + `E`, `L` + `O`, or both shoulder buttons).

Inside [Online Kombat](online.md), navigate with arrows, Enter and Escape or the D-pad, left stick and south/east buttons. Return the stick to center between steps. Typing goes to the highlighted text field. In Lobby Chat you can use Left and Right for preset messages. The menu consumes Tab, F5 and Escape while open.

Gamepad directions refer to physical button positions. A PlayStation controller uses Cross for Select, Circle for Back, Square for High Punch and Triangle for High Kick. On an Xbox controller the same positions are A, B, X and Y. The left stick has a 20% dead zone. A fight stick can use the same bindings if SDL3 recognizes it as a gamepad.

## Local 2-Player Versus

Choose one local profile. Player 2 presses **Start** on the character select screen to join.

| Offline controls | Player 1 (port A) | Player 2 (port B) |
| --- | --- | --- |
| 1P keyboard or pad | Keyboard and all gamepads | Inactive |
| [2P keyboard + pad](../play/controls-2p.txt) | Keyboard | All gamepads |
| [2P two gamepads](../play/controls-2pads.txt) | First gamepad and keyboard | Second gamepad |

Connect the pads in player order. The keyboard always controls one player. For the two-gamepad profile, extra pads after the second share port B. The port rules are in [Katana's input code](../katana-recomp/runtime/play/kr_input.c).

The installed player loads `controls.txt` through `options.txt`. To add a routing profile for local Versus, run one of these commands **inside the `game` folder**.

| Players | Windows PowerShell | Linux or macOS |
| --- | --- | --- |
| Keyboard and one pad | `.\OpenMKGold-game.exe --bindings controls-2p.txt` | `./OpenMKGold-game --bindings controls-2p.txt` |
| Two pads | `.\OpenMKGold-game.exe --bindings controls-2pads.txt` | `./OpenMKGold-game --bindings controls-2pads.txt` |

When running a development build without `options.txt`, pass `--bindings play/controls.txt` first, followed by either `--bindings play/controls-2p.txt` or `--bindings play/controls-2pads.txt`. This keeps the shoulder buttons, extra keyboard bindings and stick dead zone in both profiles.

## Native Shinobi 1.43 Controller Library (`native/mkg_pad.c`)

`native/pad-us-v1.006.csv` and `native/mkg_pad.c` replace all five Shinobi 1.43 peripheral functions (`pdInitPeripheral` `0x8C043DE0`, `pdExecPeripheralServer` `0x8C0441D6`, `pdGetPeripheral` `0x8C044306`, `pdExitPeripheral` `0x8C044330`, `pdVibMxIsReady` `0x8C0444D4`) directly on `kr_maple_port_read`. Combined with native `gdFs` and native `bu*`, MK Gold runs with **0 GD-ROM drive calls, 0 Maple storage frames, and 0 Maple controller DMA frames**, while keeping all 24 `PDS_PERIPHERAL` slots in guest RAM so save states, dirty-page rewind, and 2P online rollback work identically.

## Validating Custom Bindings

Check any modified bindings file without rebuilding `kr_play`:

```sh
python3 -B katana-recomp/tools/bindings.py play/controls.txt
python3 -B katana-recomp/tools/bindings.py play/controls.txt play/controls-2p.txt
python3 -B katana-recomp/tools/bindings.py play/controls.txt play/controls-2pads.txt
```
