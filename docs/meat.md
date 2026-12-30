# Play as Meat

In either Enhanced mode, choose Meat as a costume on any visible portrait. This option first appeared in **v1.1.5**. Since v1.1.6, all 25 choices work locally and [online](online.md#meat-and-cyborg-blood), including Smoke and Cyber Sub-Zero. If you have v1.1.4, use the [original Group unlock](#original-group-unlock) or [update](updates.md).

## Select the costume

1. Highlight the fighter whose moves you want. Stay on their portrait.
2. Hold **Start** and tap **Low Punch**. Release both buttons and let the portrait finish turning.
3. Repeat the flip until you see Meat's red skull. In [v1.3.0](costumes.md#retail-fighters), count **two flips on Cyrax**, **three on Scorpion** and **four on cyborg Smoke**. In the [development build](prototype-costumes.md#flip-counts), count **three on Cyrax**, **five on Scorpion** and **four on cyborg Smoke**. Smoke takes two flips in v1.1.5 through v1.1.8.
4. Press **Low Punch** by itself to confirm. One more flip instead takes you back to the default outfit. Moving to another portrait cancels the preview.

| Default controls | Flip once | Confirm |
| --- | --- | --- |
| Keyboard | Hold Enter and tap J | J or Space |
| Xbox-style pad | Hold Menu and tap A | A |
| PlayStation-style pad | Hold Options and tap Cross | Cross |

| Scorpion after three flips in an earlier release | Meat facing Baraka |
| --- | --- |
| ![Meat on Scorpion's character select tile](screenshots/enhanced/meat-select.png) | ![Meat in a guard stance facing Baraka](screenshots/enhanced/meat-versus.png) |

## Two players

Each player chooses separately. Online, use the same build on both computers. After Player 2 joins with Start, use the same costume controls as in a local match. Both players can flip a shared portrait together. In v1.1.8, take turns. When only one player has Meat selected, a small skull on the tile marks their choice. Look at the upper left for P1 or the lower right for P2.

| P1 previews Meat while P2 stays on Cyrax | Both players chose Meat on Cyrax |
| --- | --- |
| ![Red P1 skull in the upper left corner of Cyrax's tile](screenshots/enhanced/meat-shared.png) | ![Two Meat poses facing each other](screenshots/enhanced/meat-mirror.png) |

## In a fight

You keep the selected fighter's name and moves. For example, Meat on Scorpion can still throw the spear. With blood enabled, Meat bleeds red even when you pick a cyborg with **Cyborg Oil** on. [Human Smoke](local-robots.md#human-smoke) keeps his separate Hidden selection.

| Arcade ladder | Scorpion's spear |
| --- | --- |
| ![Meat's portrait on the ladder beside Tanya](screenshots/enhanced/meat-ladder.png) | ![Meat uses the spear with Scorpion's name on the HUD](screenshots/enhanced/meat-spear.png) |

## Original Group unlock

Choose **Group** and win 20 fights in a row. After the twentieth win, pick a fighter normally to use Meat. This route still works with the shortcut available. Classic mode and builds using an external fighter module keep their existing costume controls.

## How the portraits work

OpenMKGold reads the model and texture from your own US V1.006 disc. The [portrait renderer](../native/mkg_meat_art.h) poses the chest and skull together for the select and ladder portraits. The versus pose adds the arms and hands. Both poses are rendered in memory. The [gallery](screenshots/enhanced/README.md#meat) shows the results in the game.

The following observations refer to US V1.006 `1ST_READ.BIN`, SHA-256 `0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a`. Player indices start at zero.

- At `0x8C0896AC` through `0x8C08970A`, the game checks the Group win count at `0x8C3361A8` and grants the per-player flag at `0x8C3162D4 + 4 * player`. The body selection at `0x8C133AC6` uses that flag while retaining the fighter ID.
- The [costume selector](../native/mkg_meat.h) observes the flip task at `0x8C155B40` and keeps the counter at `0x8C315474 + 4 * player` within the four original columns. It skips repeated appearances in the table at `0x8C32CE78` and records the extra choice separately. It only clears a body flag it set itself.
- The part list at `0x8C58B3A4` points through `0x8C58A1D8` to the shared model. Parts 36 and 37 are the chest and head. Parts 38–43 make up both arms. See the [US file manifest](../data/disc-files-us.tsv) for the sectors, lengths and hashes of `SHARE3_G.GEO` and `SHARE3_G.IMG`.
