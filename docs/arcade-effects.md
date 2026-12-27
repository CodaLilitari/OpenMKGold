# Arcade effects

Mortal Kombat 4 was an arcade game first, and some of what the cabinet showed never made it to Gold. These effects are back in OpenMKGold since v1.1.7, on by default in the normal enhanced mode. They need nothing but your Gold disc: almost all of it was still on there. [Watch the arcade and Gold side by side](../README.md#arcade-effects)

| Effect | What you see |
| --- | --- |
| Explosion flash | The whole scene blinks white, yellow and red behind the fire when a fighter blows up |
| Organs | Two bursts of them, along with the blood and limbs Gold already throws |
| Winner blown off his feet | The same blast knocks him flying instead of leaving him standing |
| Blood on the lens | Drops that hit the camera splatter across the picture, over the health bars |
| Raiden's lightning | The arena goes dark around him in his victory pose, then flares three times |
| Steam in The Prison | It drifts up from the floor in bursts |
| Glittering ice clone | Light keeps moving across Sub-Zero's clone for as long as it stands |

| On | Off |
| --- | --- |
| ![The room flashes white and the winner flies backwards](screenshots/enhanced/arcade-flash.png) | ![The same moment without the effects](screenshots/enhanced/arcade-off.png) |
| ![Blood across the lens hides part of the health bars](screenshots/enhanced/arcade-lens.png) | ![The same moment without the effects](screenshots/enhanced/arcade-off-lens.png) |

| Raiden in the dark | Steam in The Prison | The ice clone |
| --- | --- | --- |
| ![Raiden calls lightning down in a darkened Prison](screenshots/enhanced/arcade-raiden.png) | ![Steam rises around both fighters](screenshots/enhanced/arcade-steam.png) | ![Light on the shoulder of Sub-Zero's ice clone](screenshots/enhanced/arcade-clone.png) |

**To see an explosion**, enter the Kombat Kode `050-050`, Explosive Kombat, in a two-player match: both players press Block five times on the versus screen. Then win a round.

[Compare steam in The Prison in Classic and Enhanced](screenshots/comparison/README.md#the-prison). The shots show the same frame of a match entered with Kode `303-303`.

## Turning them off

> [!WARNING]
> The explosion flash runs through white, yellow and red in about a tenth of a second. Turn the effects off if flashing pictures can harm you or someone watching.

Open **Options**, highlight **Arcade Effects** and press Left or Right. It takes the place of **Jump Pack**, which had nothing to switch here: OpenMKGold does not drive a vibration pack.

![Arcade Effects in the Options menu](screenshots/enhanced/arcade-options.png)

- **Keeping your choice.** Gold saves this setting with its others under **Options → Memory Card → Save Configuration Data**. Like the others, it comes back only when you pick **Load Configuration Data**. The game does not load settings by itself when it starts. If you once saved them with Jump Pack off, loading them turns the effects off.
- **Blood Disabled** also turns off the organs and the blood on the lens.
- **Online**, Player 1 can change the setting for both players after connecting. If the other player's OpenMKGold is v1.1.6, the effects stay off for both and the row still says Jump Pack.
- **Native Classic** (or `--classic`) and **Original Recomp** leave the game as it was.

## Where they come from

We read the arcade program next to Gold's. Gold's game code turned out to be the arcade's, routine by routine and in the same order. That makes it easy to see what is missing: line the two up and look for a call that one of them does not make, or a routine that nothing calls.

- **Arcade addresses** are word addresses in the TMS320C32 program of version 3.0. All twelve chips match [MAME's](https://github.com/mamedev/mame/blob/master/src/mame/williams/midzeus.cpp) `mk4` set. The board's main ROM area, 16 MB laid out as the processor sees it, has SHA-256 `eafd46727e931630739d458474eadb3802997a5426fb7ab3e212c09efc5652fb`.
- **Gold's addresses** are in US V1.006's `1ST_READ.BIN`, SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`.

| Effect | On the arcade board | In Gold | What OpenMKGold does |
| --- | --- | --- | --- |
| Explosion flash | `0x11CD3`: seven colors, one a tick (white three times, yellow, white, red, white), at brightness FF, twice the normal 80 | `0x8C072540` runs, with the same colors (`0x8C30AF88`, arcade `0xA2C28D`). Its quad at `0x8C309B4C` is still data for the arcade's graphics chip, and the renderer skips it at `0x8C168A60` | Draws the quad |
| Raiden's lightning | `0x11CF3`: 14 steps of 4 ticks from white to gray, at the brightness the last flash left (70 if there was none), then FF and 70 in turns, 2 ticks each, three times | `0x8C072740`, the same way (`0x8C30AF08`, arcade `0xA2C26D`) | The same |
| Organs | The sequence at `0xA2C487` calls `0x1E5C1` and `0x1E5CD` right after the burst of blood | The sequence at `0x8C081AE0` does not. Both routines are there, `0x8C080120` and `0x8C0801E0`, and nothing calls them | Calls them there |
| Winner's fall | `0x10179` sends him to `0x101C0` unless both fighters are dead. It notes deaths in R4 and R5 and never clears them first | `0x8C08A400` does the same with its copies of R4 and R5, which hold 1 and 7 from earlier code. It sees two deaths and leaves him | Clears both first |
| Blood on the lens | A part closer than 1.0 is dropped (`0x142C4`) unless its flag 80 is set (`0x142B8`), as it is on blood | The same test. Then `0x8C168D60` refuses any corner closer than 1.0, and the polygon is dropped | Draws it, in front of the health bars |
| Prison steam | `0x1D590` starts tasks 80 (steam), 81 (fan) and 83 (spotlights) | `0x8C09A580` starts 81 and 83. The steam's task is there, at `0x8C09A960` | Starts it |
| Ice clone | `0x15641`: a light of strength 36 circles the clone, 1.5 radians and −0.05 a tick, for 75 ticks | `0x8C118EE0`: the strength starts at 1.0 and still loses 0.05, so the light is out after 20 ticks | Takes off a 36th of that |

Two of these rest on inference:

- **R4 and R5 are zero on the arcade.** We did not follow every path into `0x10179` (arcade). The winner is thrown in MAME whenever explosions are on, and the code only does that with zeros there.
- **36 on the arcade is about 1.0 in Gold.** The light circles 25 units out and 25 up, 35.4 from the clone. If the board's light fades with distance, 36 comes to about 1. MAME does not emulate the board's lighting of models, so we have nothing to compare the clone with on screen.

**The screen shake was never missing.** Fans often list it among Gold's losses. The table behind it is the same in both games (`0x1FD1A` on the arcade, `0x8C321CA4` in Gold), and the picture shakes in Gold as well.

We also looked for effects beyond these seven. Of the 90 arcade routines in the effects library, 76 pair up with one of Gold's, and the rest are small helpers or second entry points. Among the 151 routines in Gold that nothing refers to, the organs and the steam are the only lost effects we recognized. That search went by calls and shapes, so something could still be hiding in changed data.

## How it is built

The hooks are in [`native/mkg_arcade.h`](../native/mkg_arcade.h) and listed at the end of [the replacement table](../native/enhancements-us-v1.006.csv).

- **Work first.** An interrupt unwinds the C stack, and the recompiled routine it stopped is resumed without its hook. Anything a hook does after calling the original is then lost, now and then in most places and on every frame while Raiden's lightning runs. So each hook does its work first, or gives the original a return address that has a hook of its own. The unused organ and steam routines serve as those addresses.
- **Drawing order.** The arcade draws objects oldest first, so a flash falls on whatever is older than it: the room and the fighters, but not the fire. Raiden is put back in the list after his flash and keeps his own light. Gold draws newest first and sorts translucent polygons by depth. When a list holds a flash, we walk it from the other end, and the quad goes into the opaque list, which is drawn in order.
- **Depth.** Gold draws nothing in the arena nearer than 1.0, and its health bars at 2.4 to 3.0 (one over the distance). The flash sits at 1.0: over the arena, under the bars. Blood on the lens goes in front of everything.
- **Scratch memory.** `0x8C00EEB0`–`0x8C00EEBB`, and `0x8C00EE28`–`0x8C00EE3F` for the Options label. Gold's start-up fills this area with the letters SEGA (`0x8C16E76C`), so nothing there may be assumed to start at zero.
- **Online.** The effects start tasks and draw random numbers, so they are part of the game's state. Bit 1 (value 2) of the shared features says both copies have them.

### What was checked

- **Off means off.** With the switch off, and in classic mode, a 760-frame run with an explosive knockout matches v1.1.6 exactly: 32 pictures, all of memory and the rest of the saved state.
- **The project's own cases.** With the hooks built in, all seven pinned runs of [`tools/check_startup.py --native`](../tools/check_startup.py) still match.
- **Every arena.** An explosive knockout in 16 of the 17 zones (all but The Skull). Up to the knockout the picture is the same with the switch on and off, The Prison's steam aside.
- **Online.** Two players on one machine, `KR_NET_LAG=40:10`, rollback 8. A full match in The Prison with `050-050` and Raiden's pose ran 7,842 frames with 97 rollbacks on one side, and both players' fingerprints agreed at every frame. Two more matches paired this build with v1.1.6, each hosting once: 6,066 frames each, no difference, effects off. [The same with Windows players, and through a relay](online.md#connection-checks-for-v117)
- **On Windows.** The Full ZIP's own compiler built the game, and it ran under Wine 9. The explosive knockout gave the same 761 fingerprints as the Linux build with the effects on, with them off and in classic mode. The 74 pictures we compared were identical too.
- **Against the arcade.** The same knockout and the same pose in MAME, frame by frame. The flash's colors, the splatter's shapes and Raiden's three flares fall on the same frames in both.
- **[Unit tests](../tests/test_roster.c)** cover the hooks with an interrupt at each point. They fail for 31 of 31 faults put in on purpose.

### Known differences

- Fog, flames and light beams that belong to the arena keep their colors during a flash. On the arcade they are tinted with the rest. Gold draws them after everything solid.
- A second sequence fires the same flash (`0x8C082BE0`, arcade `0xA2C5BD`). It makes the same calls in both games. We have not found which finisher it belongs to, or seen it on screen here.
- Shadows have not been compared.
