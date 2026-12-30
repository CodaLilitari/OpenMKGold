# Drive an offline OpenMKGold session

The [MCP server](../tools/mkg_mcp.py) uses Python 3.10 or newer and the standard library. Configure the client to start it over stdio. Supply absolute paths for the server, compiled player and your own supported US disc. After [graphical setup](play.md#one-time-setup), point `--game` at `game/OpenMKGold-game.exe` on Windows or `game/OpenMKGold-game` on Linux or macOS. The top-level launcher is for setup, updates and regular play.

```json
{
  "mcpServers": {
    "openmkgold": {
      "command": "python",
      "args": ["-B", "/path/to/OpenMKGold/tools/mkg_mcp.py",
               "--game", "/path/to/OpenMKGold/game/OpenMKGold-game",
               "--disc", "/path/to/game.chd"]
    }
  }
}
```

On Windows you can use the included interpreter. Use an absolute path such as `D:/Games/OpenMKGold/python/python.exe` for `command`, and begin `args` with `"-I", "-B"`. Adjust the example paths for your folder and include the `.exe` suffix on the player. For a source build, use `OpenMKGold-native` from your external build directory.

The server starts one hidden player on request. The player needs a working OpenGL display. Linux automation can run the server under `xvfb-run -a`. Each session uses a temporary working directory, two virtual controller ports, muted sound and no memory card. The driver skips normal options and physical input. It never attaches to an existing game. Online play and lobby access are disabled. Game screenshots go back to the calling client, so use a trusted client and keep captures private.

| Tool | Example arguments | Result |
| --- | --- | --- |
| `start` | `{"preset":"menu"}` | Omit the preset for frame 1. Use `title` for frame 2,200 or `menu` for frame 2,550 on either engine. |
| `state` | `{}` | Reports the virtual frame, number of render requests and available game observations. |
| `step` | `{"frames":12,"p1":["right","hp"],"p2":["block"]}` | Holds each player's buttons for the requested number of frames. Omitted buttons are released. |
| `screenshot` | `{}` | Returns the latest game frame as a PNG and reads state without advancing. |
| `stop` | `{}` | Closes the child player and removes the temporary files. Closing the client pipe also ends the session. |

To reach Smoke from a fresh `menu` preset, pass this sequence to `step` and check the result with `screenshot`.

```json
{"sequence":[
  {"frames":12,"p1":["select"]},{"frames":438},
  {"frames":12,"p1":["select"]},{"frames":630},
  {"frames":12,"p1":["up"]},{"frames":38},
  {"frames":12,"p1":["up"]},{"frames":38}
]}
```

The expected P1 `row5` value is 5. To choose purple Smoke, hold Start, tap A, release both, wait for the flip and confirm with A. Send this to `step`.

```json
{"sequence":[
  {"frames":6,"p1":["start"]},{"frames":12,"p1":["start","a"]},
  {"frames":12,"p1":["start"]},{"frames":98},
  {"frames":12,"p1":["a"]},{"frames":130}
]}
```

Check for `"robot":"smoke_purple"`. The fighting ID stays 0. Other values are `smoke`, `smoke_human`, `cyber_sub_zero` and `null`. Version 1.2.0 also reports `smoke_silver` and `smoke_violet`. In a mirror, check after **both** players confirm to see the resolved color. The `costume` field is Gold’s raw counter. It can change during loading and does not uniquely identify the outfit. Row 5 uses internal slot numbers 1 through 5 for Goro, Noob Saibot, Sektor, Cyber Sub-Zero and Smoke respectively. Value 0 means no added cell. The `game` object is empty before the menu registers its observer. Cursor fields are meaningful while `select_visible` is true.

In development builds after v1.3.0 each side also reports `prototype` (empty for regular outfits) and `prototype_loaded`. On Cyrax, flip twice from the starting portrait. During selection expect `"prototype":"lime"`. Confirm and enter the fight to check `"prototype_loaded":true`. The raw `costume` value still indexes the four retail columns. On Kitana the corresponding value is `"prototype":"mk4"` with `fighter_id` 16. [Replay the picker and team checks](costumes.md#how-to-verify-the-count).

For [Meat](meat.md), start on charcoal Smoke. Repeat the first four holds of the purple Smoke sequence **four times in v1.2.0 or later** or **twice in v1.1.6 through v1.1.8**. Send the final two holds once to confirm. Each player reports `meat` as true during the preview, after confirmation or when the original Group reward is active. A `costume` of 0 can accompany Meat. Check `meat` independently of `robot` and `fighter_id`.

For [Human Smoke](local-robots.md#human-smoke), start from P1's initial cursor on Cyrax before the two Up presses. Tap Right three times, Up, Select, Up, Right, Right. Use 12 frames down and 38 frames released per tap. In v1.2.0 and later, insert one portrait flip here for the silver gloves and leggings. Confirm with `{"frames":12,"p1":["block","run"]}`. Expect `"robot":"smoke_human"`, `"fighter_id":0` and the previous `cyborg_blood` setting. Both human outfits have the same robot value.

Each step accepts up to 128 holds and 7,200 total frames. Keep long runs in smaller calls on slower machines. A call that exceeds 120 seconds stops the child. The tools accept only named inputs and frame counts. There is no network listener, raw memory interface or tool for choosing an executable or file destination.

Run `python -B -m unittest discover -s tests -p test_mkg_mcp.py` for the disc-free transport tests. The [controls](../play/controls.txt) document the original Dreamcast button assignments.

## Checking a portrait

Run `state` after confirmation and check the selected player's `robot` field. The `fighter_id` field still reports the underlying game fighter. For example, the purple outfit reports `smoke_purple` and fighter ID `0`. Capture the tower with `screenshot` after the camera moves in. Compare the moving player tile with the [arcade examples](local-robots.md#arcade-ladder).

The [gallery](screenshots/enhanced/README.md) records the frames for the demonstrated input sequences. Frame numbers can change with timing or a different menu route.

## Kombat Zone state

Since v1.1.6, the enhanced player exposes `game.arena`. During two-player fighter select, `choice` is the shared name or `Auto`. An empty choice means the bar is inactive. In a fight, `stage_id` is the retail zero-based index and `weather` is `rain`, `red`, or `dry` for Wind World (index 4), otherwise empty. The Ladder is index 13. On development builds Drowned Line and Cinder Row use the same index. During selection check `choice` for the room name. During a fight, the index alone cannot identify the room. See the [two-room test](native.md#compare-x86-64-and-arm64). For a Red Rain test, have P2 join, then send two separate 12-frame `["start", "right"]` presses with 24 released frames after each. Confirm both fighters with Low Punch. Expect `"stage_id":4` and `"weather":"red"` in combat.
