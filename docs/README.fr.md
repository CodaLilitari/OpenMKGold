# OpenMKGold — Guide de jeu

**[Jeu en ligne](#jouer-à-deux-en-ligne)** · [English](../README.md) · [Dernière version](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Installation](play.md) · [Commandes](controls.md) · [Mises à jour](updates.md)

> [!IMPORTANT]
> **Téléchargez OpenMKGold uniquement dans la rubrique « Assets » des [versions officielles](https://github.com/CodaLilitari/OpenMKGold/releases).** Ne désactivez jamais votre antivirus. N’exécutez pas de commandes ou de scripts envoyés sans que vous les ayez demandés. Pour signaler un commentaire trompeur à GitHub, ouvrez le menu **…** du commentaire.
>
> [Un souci à l’installation ?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Décrivez le problème et l’étape où il survient. Précisez votre système, la version d’OpenMKGold, le nom du fichier téléchargé et, si vous les connaissez, les versions de Python et du compilateur. En cas d’alerte antivirus, indiquez le nom de la menace détectée. Copiez uniquement la première ligne d’erreur en masquant vos données personnelles. Ne joignez jamais l’image du disque, les fichiers du jeu ni le journal complet.

Jouez à **Mortal Kombat Gold** avec votre propre image CHD ou GDI du disque Dreamcast **US V1.006** (Rev 1, `T-9701N`). Aucun BIOS Dreamcast n’est nécessaire.

## Télécharger et installer le jeu

**Première installation sous Windows ? Choisissez le ZIP complet.** Il contient Python et le compilateur Clang de LLVM-MinGW. Vous n’avez rien à installer séparément. Le ZIP allégé inclut aussi Python et s’adresse aux personnes qui disposent déjà de GCC MinGW-w64 64 bits.

Toutes les archives v1.1.8 contiennent le lanceur, SDL3 et Katana. Il vous faut **OpenGL 3.3**. Sous Linux et macOS, installez **Python 3.10 ou plus récent**.

| Téléchargement | Outils à installer | Lanceur |
| --- | --- | --- |
| **[Windows x64 · ZIP complet (recommandé)](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64-full.zip)** | Python et Clang inclus | `OpenMKGold.exe` |
| [Windows x64 · ZIP allégé](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64.zip) | GCC MinGW-w64 64 bits, avec `gcc` dans le `PATH` | `OpenMKGold.exe` |
| [Linux x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-linux-x64.tar.gz) | glibc 2.35 ou plus récente (Ubuntu 22.04, par exemple), `python3` et GCC ou Clang accessible avec `cc` | `./OpenMKGold` |
| [Mac avec puce Apple](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-macos-arm64.tar.gz) | `python3` et Clang fourni avec les outils en ligne de commande de Xcode | `./OpenMKGold` |

1. Décompressez toute l’archive dans un nouveau dossier accessible en écriture, en dehors de tout dépôt Git. Laissez les dossiers fournis à côté du lanceur, notamment `sdl3`, `python` sous Windows et `toolchain` dans le ZIP complet.
2. Ouvrez le lanceur. Il recherche automatiquement Python. Sous Windows, il utilise en priorité la version fournie. Si elle manque, il essaie `py -3` et les installations inscrites dans le registre. Au besoin, cliquez sur **Browse for Python** et choisissez `python.exe`. Les raccourcis `.lnk` ne conviennent pas.
3. **Check Tools** vérifie Python et le compilateur sans le disque. Cliquez ensuite sur **Browse Disc Image** et choisissez le fichier `.chd` ou `.gdi`. Pour un GDI, conservez les pistes à leur emplacement d’origine.
4. Réglez l’affichage. Laissez **Online & Extra Fighters** activé pour accéder au jeu en ligne et aux combattants supplémentaires en ligne et hors ligne.
5. Cliquez sur **Extract Assets & Complete One-Time Setup**. Laissez la fenêtre ouverte quelques minutes pendant la compilation. Le jeu démarre ensuite automatiquement.

En cas de problème, **Open Setup Log** ouvre le journal local `game/setup.log`. Ne partagez que la première ligne d’erreur après avoir masqué vos données personnelles.

[![Fenêtre de configuration initiale d’OpenMKGold](screenshots/setup-gui.png)](play.md)

Pour rejouer, ouvrez le même lanceur. Gardez l’image du disque au même endroit.

## Quelles améliorations par rapport à la version Dreamcast ?

Activez **Online & Extra Fighters** pour jouer en ligne et accéder à la sélection étendue. Les 20 portraits d’origine restent à leur place. La cinquième rangée réunit **Smoke, Goro, Noob Saibot, Sektor et Cyber Sub-Zero**. Vous pouvez aussi choisir [Human Smoke](local-robots.md#human-smoke) et donner l’apparence de Meat à chaque combattant. Désactivez cette option pour retrouver le menu, la grille et les animations d’origine en mode classique.

## Effets de la borne d’arcade

La borne de Mortal Kombat 4 affichait des effets que Gold a perdus en passant sur Dreamcast. Sept d’entre eux sont de retour : l’éclair des explosions, les organes, le vainqueur projeté par le souffle, le sang sur l’objectif, la foudre de Raiden, la vapeur de The Prison et les reflets du clone de glace de Sub-Zero. Presque tout se trouvait encore sur le disque, inutilisé.

**Ils sont activés par défaut** avec **Online & Extra Fighters**. Pour les couper, ouvrez **Options → Arcade Effects**. [En savoir plus, en anglais](arcade-effects.md)

> [!WARNING]
> Cette vidéo contient des lumières clignotantes. Le jeu aussi, tant que les effets sont activés.

https://github.com/user-attachments/assets/9621a128-35a0-4ddc-ba06-ee6400353bcc

De haut en bas : la borne d’arcade, Gold sans les effets, puis Gold avec les effets.

## Quoi de neuf dans la v1.1.8 ?

- **Linux** — Le lanceur s’ouvre désormais sous Ubuntu 22.04 et versions ultérieures, ainsi que sur les autres systèmes dotés de glibc 2.35 ou plus récente. Jusqu’à la v1.1.7, il ne démarrait que sur des systèmes très récents.
- **Le jeu ne change pas.** Sous Windows ou sur Mac, vous pouvez garder la v1.1.7. Les deux versions peuvent jouer ensemble en ligne.

### Nouveautés de la v1.1.7

- **[Effets de la borne d’arcade](#effets-de-la-borne-darcade)** — Sept effets sont de retour, activés par défaut. Pour voir une explosion dans un duel à deux joueurs, appuyez chacun cinq fois sur **Block** à l’écran de versus (Kombat Kode `050-050`), puis gagnez une manche.
- **Les couper** — Ouvrez **Options → Arcade Effects** et utilisez les flèches gauche et droite. Faites-le si des images clignotantes présentent un risque pour vous ou pour quelqu’un qui regarde.
- **En ligne** — Le joueur 1 les active ou les coupe pour les deux joueurs après la connexion. Si l’un de vous a encore la v1.1.6, vous pouvez jouer ensemble, mais sans ces effets.

### Nouveautés de la v1.1.6

- **En ligne**, les 25 portraits sont désormais disponibles. Chaque joueur peut choisir la tenue violette de Smoke ou sa forme humaine.
- **[Arènes](arenas.md)** — Choisissez le lieu du duel en local, en ligne ou en mode **Practice**. Le jeu vérifie que les deux joueurs disposent de **The Skull** avant de proposer cette arène en ligne.
- **[Coups spéciaux](local-robots.md#special-moves)** — Les deux formes de Smoke peuvent devenir invisibles. Cyber Sub-Zero lance une bombe givrante et partage avec Smoke cyborg un uppercut par téléportation. Les quatre cyborgs partagent la projection aérienne de Cyrax. Appuyez sur bas, puis avant + garde, puis donnez un coup de poing bas au moment de rejoindre votre adversaire en l’air.
- **[Animations](local-robots.md#chest-launchers)** — Le plastron de Smoke s’ouvre pour tirer un harpon à trois pointes. Human Smoke lance son arme à la main. Les plastrons de Cyber Sub-Zero, Cyrax et Sektor s’ouvrent aussi, y compris lors du bombardement final de Cyrax et du déploiement du compacteur de Sektor.

## Jouer à deux en ligne

**Utilisez la v1.1.8 ou la v1.1.7 sur les deux ordinateurs** et laissez **Rollback** sur `8`. Ouvrez **Online**, juste sous **Tournament**. Les flèches haut et bas déplacent le curseur, gauche et droite changent la valeur. **Suppr** efface le champ sélectionné. Validez avec **Entrée**.

### Connexion directe

1. **Le joueur 1 (hôte)** communique son adresse en privé. Sur le même réseau, utilisez son IPv4 locale. Sous Windows, la commande `ipconfig` l’affiche sous la carte réseau active. Par Internet, utilisez son IPv4 publique. Si le port UDP `7845` de l’hôte est inaccessible, essayez un relais.
2. **Joueur 1** — Ouvrez **Create Lobby**. Réglez **Connection** sur **Direct**, **Port** sur `7845`, **Input Delay** sur `2` et **Rollback** sur `8`. Choisissez **Host Match** et attendez.
3. **Joueur 2** — Ouvrez **Direct Join** et réglez **Connection** sur **Direct**. Dans **Host**, effacez le contenu et saisissez l’IPv4 de l’hôte suivie de `:7845`, par exemple `192.168.1.23:7845`. Réglez **Rollback** sur `8` et choisissez **Join Match**.

| Le joueur 1 héberge la partie | Le joueur 2 rejoint la partie |
| --- | --- |
| ![Hôte sur le port 7845](screenshots/enhanced/host.png) | ![Exemple d’adresse locale](screenshots/enhanced/join.png) |

**Le jeu redémarre à la connexion.** Si vous souhaitez modifier l’affichage du sang, faites-le après la connexion, avant de lancer **Arcade**. Une fois les deux joueurs au menu principal, le joueur 1 ouvre **Options → Blood** et choisit avec les flèches gauche et droite entre **Cyborg Oil** (huile, par défaut), **Cyborg Red** (sang rouge) et **Blood Disabled** (sans sang). Ce choix vaut pour les deux joueurs pendant cette session.

Le joueur 1 revient au menu principal et choisit **Arcade → 1 on 1 Kombat** avec `J` ou le bouton du bas de la manette. À [l’écran de sélection des personnages](screenshots/enhanced/zones-select.png), **le joueur 2 appuie sur Start** ou **Entrée**. Une fois les deux curseurs visibles, chacun choisit son personnage.

### Trouver une partie ou passer par un relais

- **Find Lobby** — Sur le même réseau, le joueur 2 ouvre la liste avant que l’hôte choisisse **Host Match**. Sélectionnez le salon et appuyez sur **Entrée**. Si la liste reste vide, utilisez **Direct Join**.
- **Relay** — Dans **Server**, indiquez tous les deux l’IPv4 du [serveur relais](online.md#run-a-lobby-server) suivie de `:7847`. La valeur initiale `127.0.0.1` désigne votre propre machine. L’hôte ouvre **Create Lobby** et le joueur 2 ouvre **Direct Join**. Choisissez **Relay** dans **Connection**, le même **Room Code** à quatre chiffres (par exemple `5632`) et **Rollback** à `8`. L’hôte choisit **Host Match**, puis le joueur 2 choisit **Join Match**.
- **Lobby Chat** — Tous les visiteurs du serveur peuvent lire vos messages. N’y publiez aucune information personnelle.

**Pour héberger un relais**, ouvrez un terminal dans le dossier du jeu qui contient `tools`. Lancez `python -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` (utilisez `python3` sous Linux ou macOS). Si Windows ne reconnaît pas `python`, remplacez ce mot par le chemin du fichier `python.exe` fourni. Laissez le serveur tourner. Les deux joueurs doivent pouvoir atteindre le port UDP `7847` et saisir dans **Server** l’IPv4 réelle du serveur suivie de `:7847`.

## Choisir une arène

Dans **Arcade → 1 on 1 Kombat**, dès que les deux curseurs apparaissent, chaque joueur peut maintenir **Start** et appuyer sur **Gauche** ou **Droite**. Depuis **Auto**, appuyez une fois à gauche pour **The Ladder**. À droite, un appui sélectionne **Wind World**, deux activent la pluie rouge et trois suppriment la pluie. Relâchez **Start** avant de valider votre personnage. Dans **Practice**, utilisez les flèches sur **Kombat Zone** sans maintenir **Start**.

Pour jouer en ligne dans [The Skull](arenas.md#import-the-skull-from-mk4-pc), chaque joueur doit importer l’arène depuis son exemplaire de MK4 sur PC et relancer le jeu. Si **Skull Ready** apparaît, maintenez **Start** et appuyez deux fois à gauche depuis **Auto**. Avec **Skull Off**, les autres arènes restent disponibles.

## Choisir Human Smoke et Meat

Pour choisir **Human Smoke**, sélectionnez **Hidden**, relâchez le bouton et appuyez sur Haut, Droite, Droite. Sur le portrait de Smoke, appuyez simultanément sur **Block + Run** (`Q + E`).

Avec **Online & Extra Fighters** activé, vous pouvez choisir **Meat** sur chacun des 25 portraits, en ligne et hors ligne, sans gagner 20 combats en mode **Group**.

1. Placez le curseur sur le portrait du combattant de votre choix.
2. Maintenez **Start** et appuyez brièvement sur **Low Punch** (`Entrée` + `J` au clavier ou **Start/Menu** + le bouton du bas de la manette). Relâchez les deux touches et attendez que le portrait ait fini de tourner.
3. Répétez l’opération jusqu’à voir **Meat**, après les tenues habituelles. Dans la version **v1.1.8**, le premier tour sur Smoke affiche sa tenue violette et le deuxième fait apparaître Meat. Validez avec **Low Punch**. Un tour de plus vous ramène à la tenue par défaut.

**Dans la version en développement**, les deux joueurs peuvent faire tourner le même portrait en même temps et choisir parmi les [57 tenues d’origine](costumes.md#retail-fighters). Smoke passe du gris anthracite au violet foncé, puis au gris argenté et au violet clair. Meat apparaît au quatrième tour. Si les deux joueurs choisissent la même couleur, le joueur 2 obtient l’autre nuance de gris ou de violet. Si leurs choix diffèrent, chacun garde sa couleur. En ligne, utilisez la même version de développement sur les deux ordinateurs.

Pour le bleu glacier, faites tourner le portrait de Cyber Sub-Zero une fois. Pour obtenir les gants et les jambières argentés de Human Smoke, passez par **Hidden** et faites tourner le portrait de Smoke une fois avant d’appuyer sur **Block + Run**.

Vous gardez les coups du combattant choisi et son nom reste affiché pendant le combat. En mode classique, Meat se débloque toujours en mode **Group**.

Si le sang est activé, celui de Meat reste rouge, même avec **Cyborg Oil**.

## Commandes, sauvegardes et mises à jour

Utilisez les flèches ou le stick gauche pour vous déplacer, **J** ou **Espace** pour valider et **K** pour revenir en arrière. Personnalisez les [commandes](controls.md) dans `game/controls.txt`. Les sauvegardes VMU se trouvent dans `game/saves/`. Elles sont désactivées en ligne.

**Vous passez de la v1.1.3 au ZIP complet sous Windows ?** La mise à jour intégrée à la v1.1.3 télécharge le ZIP allégé. Sauvegardez votre partie dans le jeu et fermez-le. Téléchargez le ZIP complet, décompressez-le dans un nouveau dossier et terminez l’installation. Une fois le jeu fermé, copiez vos sauvegardes VMU de `game/saves/` dans le dossier correspondant de la nouvelle installation. Conservez l’ancienne installation et ses sauvegardes rapides.

À partir de la v1.1.4, les mises à jour conservent la variante installée. La recherche automatique est désactivée par défaut. Pour [rechercher une mise à jour](updates.md), exécutez `.\OpenMKGold.exe --check-updates` sous Windows ou `./OpenMKGold --check-updates` sous Linux ou macOS depuis le dossier du jeu. Choisissez **Install and play**.
