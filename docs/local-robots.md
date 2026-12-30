# Smoke and Cyber Sub-Zero

In enhanced local and online play, the fifth row reads **Smoke · Goro · Noob Saibot · Sektor · Cyber Sub-Zero** from left to right. All twenty original portraits stay available. Both players can pick the same robot. Classic mode uses the original grid. A build with `--fighter-module FILE.c` substitutes the single external fighter for the two built-in robots locally. Its online grid keeps the middle three slots and requires another module build.

| Fifth row in local play | Versus screen |
| --- | --- |
| ![Two selectors on the new outer cells](screenshots/enhanced/roster.png) | ![Blue Cyber Sub-Zero faces purple Smoke](screenshots/enhanced/versus.png) |

## Smoke's costumes

Highlight **Smoke** on the far left of the fifth row. From charcoal, flip once for dark purple. Use the same input for every subsequent turn.

| Input | Keyboard | Gamepad |
| --- | --- | --- |
| Hold Start and tap Low Punch | Hold Enter and tap J | Hold Start/Menu and tap South (A or Cross) |
| After each flip | Release both and wait for the turn to finish | Release both and wait for the turn to finish |
| Confirm the outfit | Press J or Space | Press South |

The order is **charcoal → dark purple → silver → violet → [Meat](meat.md) → charcoal**. Both players can turn a shared portrait at once. With matching picks, P2 swaps between charcoal and silver or between dark purple and violet. With different picks, each player keeps their selection. See the [costume guide](costumes.md) for every fighter.

In v1.1.5 through v1.1.8 the second flip goes straight from dark purple to Meat. All cyborg Smoke portraits face the opposite way from Cyrax on the roster and arcade ladder.

| Charcoal | During the flip | Purple |
| --- | --- | --- |
| ![Charcoal Smoke](screenshots/enhanced/smoke-gray.png) | ![Yin-yang on Smoke's cell](screenshots/enhanced/smoke-flip.png) | ![Purple Smoke](screenshots/enhanced/smoke-alt.png) |

See the new [mirror pairs and arcade portraits](screenshots/enhanced/README.md#mirror-matches) for silver and violet.

## Cyber Sub-Zero’s costumes

Flip once on Cyber Sub-Zero at the far right of the fifth row for ice blue. The next flip shows Meat. Matching blue outfits give P2 the other blue, even if P2 locked in first.

## Cyborg blood

In either Enhanced mode, open **Options**, highlight **Blood** and press **Left** or **Right**. Only the fighter taking the hit determines the blood color.

- **Blood On  Cyborg Oil** is the default. Cyrax, Sektor, every color of cyborg Smoke and Cyber Sub-Zero bleed black oil. In the development build the mark on the floor after a knockdown uses the same setting as the spray. Landing dust keeps its original colour. Human Smoke bleeds red. [Meat](meat.md) also bleeds red, even when you choose him on a cyborg's portrait. All other fighters keep their normal effects.
- **Blood On  Cyborg Red** restores red blood for the cyborgs.
- **Blood Disabled** turns off blood for everyone.

In an [online match](online.md#meat-and-cyborg-blood), Player 1 chooses the setting after connecting and before starting Arcade. Both players see it. The same blood rules apply online and locally.

The game keeps the oil or red choice for the current session. VMU saves keep the original blood on/off setting. Stage decorations and cinematics retain their original colors.

In the development build, look under Cyrax’s feet after a knockdown. The same uppercut produces a pool of black oil, a red mark or a clean floor, depending on the setting.

| Oil | Red | Disabled |
| --- | --- | --- |
| ![Cyborg Oil in Options](screenshots/enhanced/landing-oil-menu.png) | ![Cyborg Red in Options](screenshots/enhanced/landing-red-menu.png) | ![Blood Disabled in Options](screenshots/enhanced/landing-off-menu.png) |
| ![Black oil after Cyrax lands](screenshots/enhanced/landing-oil.png) | ![Red blood after the same landing](screenshots/enhanced/landing-red.png) | ![No mark under Cyrax](screenshots/enhanced/landing-off.png) |

[How these frames were captured](screenshots/enhanced/README.md#cyraxs-landing-mark)

## Human Smoke

1. In enhanced play, select **Hidden** on the bottom bar and release Select.
2. Tap **Up, Right, Right** to reach cyborg Smoke at the far left of row five.
3. For the usual black gloves and leggings, leave the portrait as it is. Flip once now for silver gloves and leggings. Let the turn finish.
4. Press **Block + Run** together. Use **Q + E** or **L + O** on the default keyboard profile, both shoulder buttons, or both triggers. The combination confirms the fighter by itself. If the timing is tricky, hold Run first and press Block while still holding Run.

The portrait changes to a gray masked ninja when the choice locks. Each player can use the trick independently. Press the combination before the selection timer expires. If it expires while you are on cyborg Smoke, the game confirms the cyborg.

Human Smoke shares the gray trail, invisibility and fatalities with cyborg Smoke. He throws a spear by hand and keeps the human combat grunts. He bleeds red even when cyborgs bleed oil. The announcer and fight labels still call him Smoke.

| Human Smoke and Sub-Zero | Both forms of Smoke |
| --- | --- |
| ![Gray Human Smoke beside blue Sub-Zero, who retains his scar](screenshots/enhanced/human-versus.png) | ![Human Smoke and purple Smoke with rising gray vapor](screenshots/enhanced/human-smoke.png) |

## Arcade ladder

The player tile follows the locked outfit. The tower still shows the regular portraits for CPU Scorpion and Sub-Zero.

| Cyber Sub-Zero | Smoke | Purple Smoke |
| --- | --- | --- |
| ![Blue cyber helmet](screenshots/enhanced/ladder-cyber.png) | ![Charcoal helmet](screenshots/enhanced/ladder-charcoal.png) | ![Dark purple helmet](screenshots/enhanced/ladder-purple.png) |

| Human Smoke selected | Human Smoke climbing |
| --- | --- |
| ![The ninja appears in Smoke's usual cell after confirmation](screenshots/enhanced/human-select.png) | ![Gray masked portrait on the arcade ladder](screenshots/enhanced/ladder-human.png) |

## Special moves

Since v1.1.6, these moves work locally and online in either Enhanced mode. Both players need the same build. **Forward** means toward your opponent and **Back** means away. Tap the directions in order and press the attack with the last direction. Keyboard examples assume you are facing right. On the other side, swap the left and right arrows.

| Fighter | Move | Controller input | Default keyboard |
| --- | --- | --- | --- |
| Both forms of Smoke | Turn invisible or visible | Block + High Kick together | Q + I |
| Human Smoke | Hand spear | Back, Back, Low Punch | ← ← J |
| Cyborg Smoke, any color | Three-pronged chest harpoon | Back, Back, Low Punch | ← ← J |
| Cyrax, Sektor, cyborg Smoke and Cyber Sub-Zero | Air throw | Down, Forward + Block, then Low Punch | ↓ → + Q, then J |
| Cyborg Smoke and Cyber Sub-Zero | Teleport uppercut | Forward, Forward, Low Kick | → → K |
| Cyber Sub-Zero | Freeze bomb | Down, Back, Low Punch | ↓ ← J |
| Cyber Sub-Zero | Ice blast | Down, Forward, Low Punch | ↓ → J |

**Air throw.** When your opponent jumps, tap **Down**, then press **Forward + Block** to launch. Tap **Low Punch** as you reach them in the air. If you sail past them, try the punch a little earlier. The throw works in alternate outfits, including purple Smoke and unmasked Cyrax. Human Smoke keeps his hand spear and has no cyborg air throw.

| Purple Smoke catches Human Smoke on The Ladder | Cyber Sub-Zero slams Smoke on The Skull |
| --- | --- |
| ![Purple Smoke holds Human Smoke overhead during a relay match](screenshots/enhanced/air-throw-smoke.png) | ![Cyber Sub-Zero drives Smoke into the floor during a direct match](screenshots/enhanced/air-throw-cyber.png) |

**Smoke** disappears and returns in a full-height cloud of silver-gray mist. Existing puffs fade and the trail stops while hidden. Reptile keeps his green cloud. Both effects use smoother texture filtering in enhanced mode. Both spear attacks reel in a hit opponent without Scorpion’s shouted lines. The human version keeps the hand throw. The robot braces like Sektor and fires a three-pronged steel fork from his chest. The rope uncoils as the fork flies and pulls taut when it catches the opponent.

**Cyber Sub-Zero** trades the ice clone for a short-range, timed bomb. The blue bomb bounces and freezes a nearby opponent when it goes off. Try throwing it into an approaching opponent’s path, then use the teleport uppercut to shatter the ice. For an immediate ranged attack, keep using the ice blast. Regular Sub-Zero retains his clone and Cyrax retains his explosive grenades.

The [MK3 move list](https://www.mortalkombatwarehouse.com/mk3/smoke/moves/) informed the spear and uppercut inputs. This build uses Gold’s Block + High Kick for invisibility. The uppercut follows [Sektor’s Gold input](https://legacy.mortalkombatonline.com/content/games/mkg/sektor/). The freeze bomb borrows the short throw from [Cyrax](https://www.mortalkombatwarehouse.com/mkg/cyrax/) and keeps the clone input.

### Chest launchers

The upper plate lifts, the lower plate drops and a short metal launcher extends between them. The plates stay open while Smoke reels in his opponent. They close as the fighter recovers. Classic mode keeps Gold’s original animation.

| Fighter | Move | Controller input | Default keyboard |
| --- | --- | --- | --- |
| Cyrax | Net | Back, Back, Low Kick | ← ← K |
| Cyrax | Near bomb | Back, Back, High Kick | ← ← I |
| Cyrax | Far bomb | Forward, Forward, High Kick | → → I |
| Sektor | Straight missile | Forward, Forward, Low Punch | → → J |
| Sektor | Double missile | Back, Back, Forward, Low Punch | ← ← → J |
| Sektor | Homing missile | Forward, Down, Back, High Punch | → ↓ ← U |

Unmasked Cyrax and orange Sektor keep all the launcher animations above. Cyborg Smoke opens his armor for the harpoon in every color. Cyber Sub-Zero opens his for the freeze bomb.

**Fatalities** use the same armor as the selected costume. [Sektor](https://www.mortalkombatwarehouse.com/mkg/sektor/) keeps the plates apart while the compactor extends and retracts. [Cyrax](https://www.mortalkombatwarehouse.com/mkg/cyrax/) holds them open for the entire bomb barrage. The armor stays shut for Sektor’s forearm flamethrower, Cyrax’s wrist-activated self-destruct and moves fired from the hands.

| Orange Sektor deploys the compactor | Unmasked Cyrax fires the barrage |
| --- | --- |
| ![The compactor extends from Sektor’s open armor](screenshots/enhanced/sektor-compactor.png) | ![Cyrax keeps his chest open as the bombs scatter](screenshots/enhanced/cyrax-barrage.png) |

The separate plates follow the MK3 sprite sequences for [Smoke](https://www.mortalkombatwarehouse.com/mk3/smoke/sprites/), [Cyrax](https://www.mortalkombatwarehouse.com/mk3/cyrax/sprites/) and [Sektor](https://www.mortalkombatwarehouse.com/mk3/sektor/sprites/). The game draws them in 3D using the fighter’s own armor texture.

## In a match

| Reptile and cyborg Smoke disappear | Human and purple Smoke reappear |
| --- | --- |
| ![Reptile vanishes in green mist while cyborg Smoke turns silver-gray](screenshots/enhanced/cloak-vanish.png) | ![Both Smoke forms emerge from silver-gray clouds](screenshots/enhanced/cloak-return.png) |

| Harpoon in flight | Rope taut on impact |
| --- | --- |
| ![A gray three-pronged harpoon trails an uncoiling rope from Smoke’s chest](screenshots/enhanced/harpoon-flight.png) | ![The rope pulls tight after the fork catches Cyber Sub-Zero](screenshots/enhanced/harpoon-pull.png) |
| Human Smoke’s hand throw | Purple Smoke’s chest harpoon |
| ![Human Smoke throws his spear on The Ladder](screenshots/enhanced/human-hand-spear.png) | ![Purple Smoke fires back with the chest harpoon](screenshots/enhanced/purple-harpoon.png) |
| Freeze bomb | Teleport uppercut |
| ![The bomb bursts below a frozen Smoke](screenshots/enhanced/freeze-bomb.png) | ![Cyber Sub-Zero breaks the ice with an uppercut on The Skull](screenshots/enhanced/ice-uppercut.png) |

[Compare Cyrax’s launcher in Classic and Enhanced](screenshots/comparison/README.md#cyrax-fires-his-net) or [see the same spear hit with red blood and oil](screenshots/comparison/README.md#scorpion-catches-cyrax).

| Sektor’s missile | Cyrax’s net |
| --- | --- |
| ![Sektor fires from the open chest plates](screenshots/enhanced/sektor-missile.png) | ![Cyrax launches his green net through the open armor](screenshots/enhanced/cyrax-net.png) |

Both fighters work with just your Gold disc. The optional MK4 import only adds [The Skull](arenas.md#online-availability).

| Both Smoke outfits | Frost, smoke and fight labels |
| --- | --- |
| ![Charcoal Smoke and purple Smoke selected together](screenshots/enhanced/smoke-versus.png) | ![Cyber Sub-Zero and purple Smoke in an arena with updated health bar labels](screenshots/enhanced/robot-fight.png) |

See the [capture notes](screenshots/enhanced/README.md) for the build, input method and frame numbers.

## What the mod changes

The target is the US V1.006 release with `1ST_READ.BIN` SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The [hook table](../native/enhancements-us-v1.006.csv) selects the native handlers at build time.

* [Character selection](../native/mkg_roster.c) records the chosen variant for each player. The original game still sees Scorpion for Smoke and Sub-Zero for Cyber Sub-Zero. Their base move lists and fatalities are retained except for the special move changes above. Some authored scenes may still show the original fighter. Neither variant has a new ending.
* [Move input](../native/mkg_special.h) at `0x8C0E3480` builds per-player command lists at `0x8C00EEC0` through `0x8C00EFDF`. The Block list appends [Cyrax’s air throw](https://www.mortalkombatwarehouse.com/mkg/cyrax/) from `0x8C323950` after the original commands for [Sektor](https://www.mortalkombatwarehouse.com/mkg/sektor/), cyborg Smoke and Cyber Sub-Zero. Once the round has a winner the game uses the original Block list, preserving Sektor’s flamethrower input. Cyrax and Classic mode keep their original commands throughout. The low kick list prepends just Sektor’s uppercut from `0x8C323A0C`. [Invisibility](../native/mkg_invisibility.h) uses Reptile’s Block entry at `0x8C3227F0` on the two-button chord. [Particle handling](../native/mkg_cyber_effects.h) selects mist for Smoke’s flash and cloud, then suppresses newly emitted trail sprites while the fighter’s visibility bit is set.
* The mist frames in `SHARED_G` use a third of the cloud’s width, height and pivot offsets. The transition scales those four values together, keeps the flash centered and restores the shared sprite record after each draw. The header copy at `0x8C02AA40` enables bilinear filtering only for the marked Smoke and Reptile particles submitted from `0x8C169E1E` or `0x8C16A034`. The copy leaves the cached material, HUD, fighters and Classic mode alone.
* [Harpoon](../native/mkg_harpoon.h) uses the missile pose at `0x8C068F40` and moves the launch point from 0.75 units ahead to 0.20 at `0x8C147B36`. At the same range the robot can therefore hit about three ticks later than the hand throw. Both Smoke variants suppress cues 1090 and 1095 at the spear speech call. The [fork](../native/mkg_fork.h) and rope temporarily replace weapon geometry during the marked object’s draw at `0x8C167DA0`. The rope coils in flight and straightens on contact, as seen in the [MK3 arcade footage at 0:45](https://www.youtube.com/watch?v=WcUdW6CM7hs&t=45s) and [UMK3 at 0:38 and 0:42](https://www.youtube.com/watch?v=DkHB7mQ_NpE&t=38s). In Gold the coil length follows the distance to the chest, including at close range.
* [Chest animation](../native/mkg_launcher.h) follows the live fighter pose at `0x8C2F7208 + 132 × slot`. Smoke uses clip `0x14CDBD`. The other launchers use `0x156387` and recover with `0x15638A`. Sektor’s compactor and Cyrax’s barrage call the launcher at `0x8C0F293A` and `0x8C0F1942` respectively. Both hold phase 19 for an extended time. No independent timer needs to survive rollback.
* The part draw at `0x8C169220` matches torso part 1 to its fighter through the joint parents. Unmasked Cyrax’s torso starts 32 bytes earlier. Only this part draws from temporary storage. The hook defers event polling until it restores the mesh and weapon buffer so an interrupted strip reader cannot resume on overwritten data.
* [Freeze bomb](../native/mkg_freeze_bomb.h) substitutes Cyrax’s short throw for the command at `0x8C32355C` in Cyber Sub-Zero’s private list. At the timed detonation (`0x8C14E5F8`), the owner’s bomb keeps its blast radius and uses the ice projectile’s reaction and damage for that hit check. The original records are restored before returning.
* [Costume selection](../native/mkg_roster.c) follows the original flip task at `0x8C155B40` and each player's costume counter at `0x8C315474 + 4 * player` (P1 is zero). Cyborg Smoke uses the low bit for gray or purple and the next bit for shade. The selector records each request separately. When the handlers at `0x8C154A42` and `0x8C154CE2` find a turn in progress on the same tile, both players can share that animation. The back of the tile uses the disc's yin-yang image referenced by `SELECT_G.GEO+0x1B60`. The shared 58 by 58 portrait reader reverses the horizontal sample order for all four colors.
* [Options](../native/mkg_roster.c) extends the existing Blood row via the input callback at `0x8C15CA00` and label refresh at `0x8C15CCA0`. The saved setting at `0x8C3369A5` stays binary. The [particle hook](../native/mkg_cyber_effects.h) checks the victim's fighter ID and the confirmed variant for that player. The [roster tests](../tests/test_roster.c) check each side independently.
* For knockdowns, `0x8C122B00` passes the fallen fighter in AR6. The [mark hook](../native/mkg_cyber_effects.h) saves the owner at return address `0x8C093FF2` before object allocation replaces it. Only list `0x31B538`, type 604, gets the landing tint. The dust ring (610) is separate. The [two-player check](../tools/check_native_play.py) includes a clean uppercut by Baraka against Cyrax and checks that the mark belongs to Cyrax on both peers.
* [Arcade ladder](../native/mkg_cyber_ladder.h) uses the same disc portraits as character select, including the purple Smoke alternate. On the US disc, the texture upload at `0x8C0618DC` supplies `LADDER_G.IMG` on page 12 with key `0x42`. The mod fills three unused areas and stores private sprites after `LADDER_G.GEO` in the same allocation. Only the climbing player at `0x8C0EAAC0` receives a replacement. Opponents at `0x8C0EB060` keep their original portraits. The [roster tests](../tests/test_roster.c) exercise both paths with synthetic data.
* The US Sektor checks at `0x8C15512A` and `0x8C15556A` read each player's Hidden flag and the active-low Block and Run bits. The enhanced selector checks those inputs on Smoke before applying its temporary cursor flags.
* [Model and palette handling](../native/mkg_cyber.h) uses Sektor for the robots and masked Sub-Zero for Human Smoke. The human’s tagged pages map blue cloth to gray and repair the scar using clean skin from the same image. The two masked suits in the appearance row at `0x8C32C7B8` keep separate model data. In a Human Smoke mirror the second versus portrait uses the spare appearance record at `0x8C58929C` so loading it preserves P1’s shade. [Fight labels](../native/mkg_cyber_hud.h) use the game font and a separate winner caption.
* [Particle handling](../native/mkg_cyber_effects.h) distinguishes the victim of each tagged hit. Smoke uses the game's joint emitter with rising, spreading gray vapor. Cyber Sub-Zero keeps Sub-Zero's frost.
* [Audio](../native/mkg_cyber_voice.h) routes combat sounds and selection and win calls through the host mixer. The [sample cuts](../native/mkg_robot_speech.h) build the two names from recordings on the player's disc, so joins can be audible. In a fresh process a save made in the middle of a callout may lose the tail of that line.

The modified player needs the matching shared runtime with the mixer callback and offline observer. Run `bash tests/test_roster.sh` and `python3 -B -m unittest discover tests` to exercise the selector and the offline driver. A complete match requires the player's own disc.
