# Smoke and Cyber Sub-Zero

In enhanced offline play the fifth row reads **Smoke · Goro · Noob Saibot · Sektor · Cyber Sub-Zero** from left to right. All twenty original portraits stay available. Both players can pick the same robot. The middle three slots stay available online. Classic mode uses the original grid. A build with `--fighter-module FILE.c` substitutes the single external fighter for the two built-in robots.

| Fifth row in local play | Versus screen |
| --- | --- |
| ![Two selectors on the new outer cells](screenshots/enhanced/roster.png) | ![Blue Cyber Sub-Zero faces purple Smoke](screenshots/enhanced/versus.png) |

## Smoke's costumes

Highlight **Smoke** on the far left of the fifth row. The charcoal outfit is selected by default. To change it, use the usual alternate-costume input.

| Input | Keyboard | Gamepad |
| --- | --- | --- |
| Hold Start and tap Low Punch | Hold Enter and tap J | Hold Start/Menu and tap South (A or Cross) |
| Release both and let the portrait finish turning | Wait for purple Smoke | Wait for purple Smoke |
| Confirm the outfit | Press J or Space | Press South |

Starting in v1.1.5, Smoke cycles through **charcoal → purple → [Meat](meat.md) → charcoal**. Each player can choose a different outfit. Both cyborg portraits face the opposite way from Cyrax on the roster and the arcade ladder.

| Charcoal | During the flip | Purple |
| --- | --- | --- |
| ![Charcoal Smoke](screenshots/enhanced/smoke-gray.png) | ![Yin-yang on Smoke's cell](screenshots/enhanced/smoke-flip.png) | ![Purple Smoke](screenshots/enhanced/smoke-alt.png) |

## Cyborg blood

With **Online & Extra Fighters** enabled, open **Options**, highlight **Blood** and press **Left** or **Right**. Only the fighter taking the hit determines the blood color.

- **Blood On  Cyborg Oil** is the default. Cyrax, Sektor, both outfits of cyborg Smoke and Cyber Sub-Zero bleed black oil. Human Smoke bleeds red. [Meat](meat.md) also bleeds red, even when you choose him on a cyborg's portrait. All other fighters keep their normal effects.
- **Blood On  Cyborg Red** restores red blood for the cyborgs.
- **Blood Disabled** turns off blood for everyone.

In an [online match](online.md#meat-and-cyborg-blood), Player 1 chooses the setting after connecting and before starting Arcade. Both players see it. Cyrax and Sektor are the two online cyborgs. Smoke and Cyber Sub-Zero are local extras.

The game keeps the oil or red choice for the current session. VMU saves keep the original blood on/off setting. Stage decorations and cinematics retain their original colors.

| Oil | Red | Disabled |
| --- | --- | --- |
| ![Cyborg oil highlighted](screenshots/enhanced/options-oil.png) | ![Cyborg red highlighted](screenshots/enhanced/options-red.png) | ![Blood disabled](screenshots/enhanced/options-off.png) |

## Human Smoke

1. In enhanced offline play, select **Hidden** on the bottom bar and release Select.
2. Tap **Up, Right, Right** to reach cyborg Smoke at the far left of row five.
3. Press **Block + Run** together. Use **Q + E** or **L + O** on the default keyboard profile, both shoulder buttons, or both triggers. The combination confirms the fighter by itself. If the timing is tricky, hold Run first and press Block while still holding Run.

The portrait changes to a gray masked ninja when the choice locks. Each player can use the trick independently.

Human Smoke has the same smoke trail, moves and fatalities as cyborg Smoke. His combat voice comes from Scorpion and he bleeds red even when cyborgs bleed oil. The announcer and fight labels still call him Smoke.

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

## In a match

| Both Smoke outfits | Frost, smoke and fight labels |
| --- | --- |
| ![Charcoal Smoke and purple Smoke selected together](screenshots/enhanced/smoke-versus.png) | ![Cyber Sub-Zero and purple Smoke in an arena with updated health bar labels](screenshots/enhanced/robot-fight.png) |

See the [capture notes](screenshots/enhanced/README.md) for the build, input method and frame numbers.

## What the mod changes

The target is the US V1.006 release with `1ST_READ.BIN` SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The [hook table](../native/enhancements-us-v1.006.csv) selects the native handlers at build time.

* [Character selection](../native/mkg_roster.c) records the chosen variant for each player. The original game still sees Scorpion for Smoke and Sub-Zero for Cyber Sub-Zero. This keeps their move lists, input timing and fatality routines. Some authored scenes may still show the original fighter. Neither variant has a new ending.
* [Costume selection](../native/mkg_roster.c) follows the original flip task at `0x8C155B40` and the low bit of each player's costume counter at `0x8C315474 + 4 * player` (P1 is zero). The back of the tile uses the disc's yin-yang image referenced by `SELECT_G.GEO+0x1B60`. The shared 58 by 58 portrait reader reverses the horizontal sample order for both cyborg Smoke outfits.
* [Options](../native/mkg_roster.c) extends the existing Blood row via the input callback at `0x8C15CA00` and label refresh at `0x8C15CCA0`. The saved setting at `0x8C3369A5` stays binary. The [particle hook](../native/mkg_cyber_effects.h) checks the victim's fighter ID and the confirmed variant for that player. The [roster tests](../tests/test_roster.c) check each side independently.
* [Arcade ladder](../native/mkg_cyber_ladder.h) uses the same disc portraits as character select, including the purple Smoke alternate. On the US disc, the texture upload at `0x8C0618DC` supplies `LADDER_G.IMG` on page 12 with key `0x42`. The mod fills three unused areas and stores private sprites after `LADDER_G.GEO` in the same allocation. Only the climbing player at `0x8C0EAAC0` receives a replacement. Opponents at `0x8C0EB060` keep their original portraits. The [roster tests](../tests/test_roster.c) exercise both paths with synthetic data.
* The US Sektor checks at `0x8C15512A` and `0x8C15556A` read each player's Hidden flag and the active-low Block and Run bits. The enhanced selector checks those inputs on Smoke before applying its temporary cursor flags.
* [Model and palette handling](../native/mkg_cyber.h) uses Sektor for the robots and masked Sub-Zero for Human Smoke. On the human's tagged pages only, the game maps blue cloth to gray and repairs the scar above and below the eye using clean skin from the same image. The two masked costumes in the appearance row at `0x8C32C7B8` keep separate model data in a mirror match. Human Smoke has his own masked ladder portrait. [Fight labels](../native/mkg_cyber_hud.h) use the game font and a separate winner caption.
* [Particle handling](../native/mkg_cyber_effects.h) distinguishes the victim of each tagged hit. Smoke uses the game's joint emitter with rising, spreading gray vapor. Cyber Sub-Zero keeps Sub-Zero's frost.
* [Audio](../native/mkg_cyber_voice.h) routes combat sounds and selection and win calls through the host mixer. The [sample cuts](../native/mkg_robot_speech.h) build the two names from recordings on the player's disc, so joins can be audible. In a fresh process a save made in the middle of a callout may lose the tail of that line.

The modified player needs the matching Katana runtime with the mixer callback and offline observer. Run `bash tests/test_roster.sh` and `python3 -B -m unittest discover tests` to exercise the selector and the offline driver. A complete match requires the player's own disc.
