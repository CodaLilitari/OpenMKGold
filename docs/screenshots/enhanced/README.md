# OpenMKGold gameplay captures

The 640 × 480 frames came from local OpenMKGold development builds using the US V1.006 disc. The original robot and lobby captures document [33444c8](https://github.com/CodaLilitari/OpenMKGold/commit/33444c816bc10bc68779c892a2829dc7fccab490). Each gameplay PNG shows the whole game frame. Click a frame to see it at its original size.

## Launcher update setting

The Linux v1.1.0 preview uses [original flared capitals](../../../launcher/setup_font.h) that work before any disc data is available. It shows **Auto Update Checks** off, its default setting. This 960 × 600 setup capture was taken with `OpenMKGold --setup-shot` under Xvfb before choosing a disc. See [install and update](../../updates.md).

![Setup with optional update checks disabled](../setup-gui.png)

## Hidden Human Smoke

The Windows player (SHA-256 `89efd2f4e5cd9535650539a0c36b9b5fe6da11c7de91cdc9d6743356fedfa2c2`) ran with the [offline MCP driver](../../agent.md). P1 selected Hidden, tapped Up, Right, Right and held Block + Run for 12 frames. P2 picked purple Smoke for the battle and spear captures. A separate run used regular Sub-Zero to check both faces side by side. The ladder capture comes from single-player arcade.

| Locked portrait · 5,862 | Versus Sub-Zero · 6,172 |
| --- | --- |
| ![Human Smoke in the lower left cell](human-select.png) | ![Gray masked ninja beside blue Sub-Zero](human-versus.png) |
| Vapor · 6,522 | Spear · 6,751 |
| ![Both forms of Smoke in combat](human-smoke.png) | ![Human Smoke throws Scorpion's spear](human-spear.png) |

[Human Smoke on the arcade ladder · 4,872](ladder-human.png)

## Local versus

The [offline MCP driver](../../agent.md) supplied two virtual controllers to the Windows player. Player 1 selected Cyber Sub-Zero. Player 2 used Block to confirm purple Smoke. A separate run paired both Smoke outfits.

| Character select · frame 5,722 | Versus · frame 6,076 |
| --- | --- |
| ![Fifth row with Smoke, Goro, Noob Saibot, Sektor and Cyber Sub-Zero](roster.png) | ![Blue Cyber Sub-Zero faces purple Smoke on the versus screen](versus.png) |
| Combat · frame 6,336 | Smoke mirror match · frame 6,076 |
| ![Frost and vapor during combat](robot-fight.png) | ![Smoke in charcoal facing Smoke in purple](smoke-versus.png) |

## Arcade ladder

Three Windows runs followed the same arcade menu sequence. Each frame was captured at virtual frame 4,630 after the camera reached the tower. Only the player tile differs. See the [fighter guide](../../local-robots.md) for the selection inputs.

| Cyber Sub-Zero | Charcoal Smoke | Purple Smoke |
| --- | --- | --- |
| ![Cyber Sub-Zero on the tower](ladder-cyber.png) | ![Charcoal Smoke on the tower](ladder-charcoal.png) | ![Purple Smoke on the tower](ladder-purple.png) |

## Online Kombat

The Linux player ran under Xvfb in WSL. A local test server supplied twelve sample rooms and scripted chat messages. The loopback address shown in the images is for testing on one machine. See [online play](../../online.md) to configure your own server.

![Online Kombat entry page](online.png)

| Find Lobby | Lobby Chat |
| --- | --- |
| ![Six demo rooms with connection mode, code, delay, rollback and player count](lobbies.png) | ![Demo lobby conversation with the Say field selected](chat.png) |
