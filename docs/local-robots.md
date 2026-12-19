# Smoke and Cyber Sub-Zero

In enhanced offline play the fifth row reads **Smoke · Goro · Noob Saibot · Sektor · Cyber Sub-Zero** from left to right. All twenty original portraits stay available. Both players can pick the same robot. The middle three slots stay available online. Classic mode uses the original grid. A build with `--fighter-module FILE.c` substitutes the single external fighter for the two built-in robots.

| Fifth row in local play | Versus screen |
| --- | --- |
| ![Two selectors on the new outer cells](screenshots/enhanced/roster.png) | ![Blue Cyber Sub-Zero faces purple Smoke](screenshots/enhanced/versus.png) |

| At character select | Keyboard with the supplied profile | Gamepad |
| --- | --- | --- |
| Pick charcoal Smoke or Cyber Sub-Zero | J or Space | South |
| Pick purple Smoke | Press Q or L on Smoke | Press left shoulder or left trigger on Smoke |
| Switch cyborg blood between oil and red | Tap E or O while browsing | Tap right shoulder or right trigger while browsing |

Block can confirm a selection by itself. Use a full trigger pull for purple. The blood choice affects both sides for the current session. Oil is the default for hit effects on Cyrax, Sektor and the two new fighters. The original Blood Off option still controls whether the game creates those effects. Stage decorations and authored cinematics keep their original colors.

## Arcade ladder

The player tile follows the locked outfit. The tower still shows the regular portraits for CPU Scorpion and Sub-Zero. The three captures below use the same point in the climb so you can compare the helmets against the same background.

| Cyber Sub-Zero | Smoke | Smoke with Block |
| --- | --- | --- |
| ![Blue cyber helmet](screenshots/enhanced/ladder-cyber.png) | ![Charcoal helmet](screenshots/enhanced/ladder-charcoal.png) | ![Dark purple helmet](screenshots/enhanced/ladder-purple.png) |

## In a match

| Both Smoke outfits | Frost, smoke and fight labels |
| --- | --- |
| ![Charcoal Smoke and purple Smoke selected together](screenshots/enhanced/smoke-versus.png) | ![Cyber Sub-Zero and purple Smoke in an arena with updated health bar labels](screenshots/enhanced/robot-fight.png) |

See the [capture notes](screenshots/enhanced/README.md) for the build, input method and frame numbers.

## What the mod changes

The target is the US V1.006 release with `1ST_READ.BIN` SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. The [hook table](../native/enhancements-us-v1.006.csv) selects the native handlers at build time.

* [Character selection](../native/mkg_roster.c) records the chosen variant for each player. The original game still sees Scorpion for Smoke and Sub-Zero for Cyber Sub-Zero. This keeps their move lists, input timing and fatality routines. Some authored scenes may still show the original fighter. Neither variant has a new ending.
* [Arcade ladder](../native/mkg_cyber_ladder.h) uses the same disc portraits as character select, including the purple Smoke alternate. On the US disc, the texture upload at `0x8C0618DC` supplies `LADDER_G.IMG` on page 12 with key `0x42`. The mod fills three unused areas and stores private sprites after `LADDER_G.GEO` in the same allocation. Only the climbing player at `0x8C0EAAC0` receives a replacement. Opponents at `0x8C0EB060` keep their original portraits. The [roster tests](../tests/test_roster.c) exercise both paths with synthetic data.
* [Model and palette handling](../native/mkg_cyber.h) selects Sektor geometry and tints disc textures on upload. [Fight labels](../native/mkg_cyber_hud.h) use the game font and a separate winner caption.
* [Particle handling](../native/mkg_cyber_effects.h) distinguishes the victim of each tagged hit. Smoke uses the game's joint emitter with rising, spreading gray vapor. Cyber Sub-Zero keeps Sub-Zero's frost.
* [Audio](../native/mkg_cyber_voice.h) routes combat sounds and selection and win calls through the host mixer. The [sample cuts](../native/mkg_robot_speech.h) build the two names from recordings on the player's disc, so joins can be audible. In a fresh process a save made in the middle of a callout may lose the tail of that line.

The modified player needs the matching Katana runtime with the mixer callback and offline observer. Run `bash tests/test_roster.sh` and `python3 -B -m unittest discover tests` to exercise the selector and the offline driver. A complete match requires the player's own disc.
