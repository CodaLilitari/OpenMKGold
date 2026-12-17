# Controls

OpenMKGold ships with a fighting-game bindings table in [`play/controls.txt`](../play/controls.txt) and a 2-player local versus overlay in [`play/controls-2p.txt`](../play/controls-2p.txt).

## MK Gold Dreamcast Layout (US V1.006)

Verified directly from MK Gold's **Configure Controller 1** menu and the game's Maple polling routine (`0x8C05F9B0` calling `pdGetPeripheral` at `0x8C044306` once per frame with no input-ring delay):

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

## Local 2-Player Versus

Pass both files to `kr_play`:

```sh
kr_play ... --bindings play/controls.txt --bindings play/controls-2p.txt
```

Keyboard controls Player 1 (Port A) and the first gamepad controls Player 2 (Port B). Press Player 2's **Start** on the character select screen to join a Versus match. For two gamepads, uncomment `pads = A B` in `play/controls-2p.txt`.

## Native Shinobi 1.43 Controller Library (`native/mkg_pad.c`)

`native/pad-us-v1.006.csv` and `native/mkg_pad.c` replace all five Shinobi 1.43 peripheral functions (`pdInitPeripheral` `0x8C043DE0`, `pdExecPeripheralServer` `0x8C0441D6`, `pdGetPeripheral` `0x8C044306`, `pdExitPeripheral` `0x8C044330`, `pdVibMxIsReady` `0x8C0444D4`) directly on `kr_maple_port_read`. Combined with native `gdFs` and native `bu*`, MK Gold runs with **0 GD-ROM drive calls, 0 Maple storage frames, and 0 Maple controller DMA frames**, while keeping all 24 `PDS_PERIPHERAL` slots in guest RAM so save states, dirty-page rewind, and 2P online rollback work identically.

## Validating Custom Bindings

Check any modified bindings file without rebuilding `kr_play`:

```sh
python3 -B katana-recomp/tools/bindings.py play/controls.txt
python3 -B katana-recomp/tools/bindings.py play/controls.txt play/controls-2p.txt
```
