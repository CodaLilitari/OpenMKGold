# Controls

The default [controls](../play/controls.txt) support keyboards and SDL3 gamepads. After [graphical setup](play.md#one-time-setup), the active profiles are in the unpacked folder under `game/`. For online Host and Join each computer sends one local player's input. Both keyboard and gamepad can control that local player.

**Playing from two PCs?** See [how to host or join](../README.md#play-online). At character select, Player 2 presses **Start** (`Enter`) for the second cursor. The extra local bindings are for two people sharing a PC.

## Keyboard layouts

If the key just left of `1` is labeled `^`, use `key:^` or `key:Caret` in your controls file. For example, `a = key:J key:Space key:^ pad:south` adds that key to Low Punch and Select. The bindings display calls it `key:Grave`. Shift+6 is a separate input.

The three names refer to physical scancode 53. Repeating them on the same line still gives one binding. To check the active profile, open the installed `game` folder and run `.\OpenMKGold-game.exe --print-bindings` in PowerShell or `./OpenMKGold-game --print-bindings` on Linux or macOS. If you see an unknown key error on an older build, use `key:Grave` or [update OpenMKGold](updates.md). [Issue #2](https://github.com/CodaLilitari/OpenMKGold/issues/2) tracks the original request.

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

The [native player](../engine/player.c) reserves these hotkeys. `Esc` quit, `F5` save state, `F9` load state, `F11` fullscreen, `F12` screenshot.

For [stage select](arenas.md) in enhanced play, hold **Start** and tap **Left** or **Right** when both players have joined. Release Start before selecting your fighter. In Practice use Left or Right on **Kombat Zone** without Start.

To [change costumes](costumes.md), hold **Start** and tap **Low Punch** on the fighter. Use `Enter` + `J` on the keyboard or Start/Menu + South on a gamepad. Release both and wait for the portrait to finish flipping. Repeat to browse. Press Low Punch alone to confirm. [Dark purple Smoke](local-robots.md#smokes-costumes) takes one flip. Flip twice for silver or three times for violet.

In the [development build after v1.3.0](prototype-costumes.md#flip-counts), keep turning past the retail outfits to find the extra choices before Meat. Two flips select lime Cyrax or MK4 Kitana.

In either Enhanced mode, go to **Options → Blood** and press Left or Right to choose [cyborg oil, red blood or blood disabled](local-robots.md#cyborg-blood). Online, Player 1 sets this for both sides after connecting and before starting Arcade. **Options → Arcade Effects** works the same way and turns the [arcade effects](arcade-effects.md) off or on.

To play as [Meat](meat.md) locally or online in either Enhanced mode, use the same flip on any fighter. Keep flipping past the normal outfits until the red skull appears. Confirm with Low Punch alone. One more flip returns to the default costume.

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

Connect the pads in player order. The keyboard always controls one player. For the two-gamepad profile, extra pads after the second share port B. The port rules are in [the shared input code](../katana-recomp/runtime/play/kr_input.c).

The installed player loads `controls.txt` through `options.txt`. To add a routing profile for local Versus, run one of these commands **inside the `game` folder**.

| Players | Windows PowerShell | Linux or macOS |
| --- | --- | --- |
| Keyboard and one pad | `.\OpenMKGold-game.exe --bindings controls-2p.txt` | `./OpenMKGold-game --bindings controls-2p.txt` |
| Two pads | `.\OpenMKGold-game.exe --bindings controls-2pads.txt` | `./OpenMKGold-game --bindings controls-2pads.txt` |

When running a development build without `options.txt`, pass `--bindings play/controls.txt` first, followed by either `--bindings play/controls-2p.txt` or `--bindings play/controls-2pads.txt`. This keeps the shoulder buttons, extra keyboard bindings and stick dead zone in both profiles.

## How the player reads input

[controls.c](../engine/controls.c) reads SDL3 keyboard and gamepad input. [platform.c](../engine/platform.c) maintains the four controller reports and handles rumble requests. The player polls the devices at each game tick. A rollback uses the saved buttons and does not poll the devices again.

The previous comparison build used the [Shinobi peripheral replacement](../native/mkg_pad.c). Its device traffic measurements apply to that build.

## Validating Custom Bindings

You can use the prebuilt native player to check a profile without starting a match or installing developer tools. From the installed `game` folder, run one command below. Each prints the effective bindings without loading `options.txt` or changing any files. On Windows, replace `./OpenMKGold-game` with `.\OpenMKGold-game.exe` in PowerShell.

```sh
./OpenMKGold-game --no-config --bindings controls.txt --print-bindings
./OpenMKGold-game --no-config --bindings controls.txt --bindings controls-2p.txt --print-bindings
./OpenMKGold-game --no-config --bindings controls.txt --bindings controls-2pads.txt --print-bindings
```
