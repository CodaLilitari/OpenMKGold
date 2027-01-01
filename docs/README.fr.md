# OpenMKGold — Guide de jeu · [v1.4.1](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1)

**[Jeu en ligne](#jouer-à-deux-en-ligne)** · [English](../README.md) · [Dernière version](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Installation](play.md) · [Commandes](controls.md) · [Mises à jour](updates.md)

> [!IMPORTANT]
> **Téléchargez OpenMKGold uniquement dans la rubrique « Assets » des [versions officielles](https://github.com/CodaLilitari/OpenMKGold/releases).** Ne désactivez jamais votre antivirus. N’exécutez pas de commandes ou de scripts envoyés sans que vous les ayez demandés. Pour signaler un commentaire trompeur à GitHub, ouvrez le menu **…** du commentaire.
>
> [Un souci à l’installation ?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Décrivez le problème et l’étape où il survient. Précisez votre système, la version d’OpenMKGold, le nom du fichier téléchargé. En cas d’alerte antivirus, indiquez le nom de la menace détectée. Copiez uniquement la première ligne d’erreur en masquant vos données personnelles. Ne joignez jamais l’image du disque, les fichiers du jeu ni le journal complet.

Chaque téléchargement propose deux versions de **Mortal Kombat Gold**. Le **portage natif en C** exécute directement le code d’OpenMKGold et lit uniquement les données du disque. L’autre version, **Recomp**, est créée sur votre ordinateur par recompilation statique du programme Dreamcast. Les deux proposent les règles d’origine et le mode Enhanced.

Utilisez votre propre image CHD ou GDI de l’édition américaine **US V1.006** (Rev 1, `T-9701N`). Le portage natif est prêt à jouer sans installer Python, compilateur ni BIOS.

## Télécharger et installer le jeu

1. Dans **Assets** sur la [page de téléchargement](https://github.com/CodaLilitari/OpenMKGold/releases/latest), choisissez `windows-x64.zip`, `linux-x64.tar.gz` ou `macos-arm64.tar.gz` pour un Mac avec puce Apple. Les quatre versions sont en 64 bits. Le petit ZIP suffit pour les deux modes natifs. Choisissez **Windows Full** pour compiler aussi les modes Recomp sans installer d’autres outils.
2. Extrayez toute l’archive dans un nouveau dossier accessible en écriture. Ouvrez **OpenMKGold.exe** sous Windows ou **OpenMKGold** sous Linux et macOS.
3. Dans **One-Time Disc Setup**, cliquez sur **Browse Disc Image** ou faites glisser le fichier `.chd` ou `.gdi` sur la fenêtre. Conservez toutes les pistes du GDI ensemble. **Verify Disc** vérifie le disque sans modifier vos réglages.
4. Réglez l’affichage et choisissez **Play Native Enhanced Port** pour enregistrer vos réglages et jouer avec les améliorations. **Play Native Classic Port** conserve les menus et les personnages d’origine. Ces deux modes fonctionnent sans compilateur.
5. Gardez l’image à son emplacement. **OpenMKGold** lance directement le dernier mode choisi. Ouvrez **OpenMKGold-Setup** pour changer de mode. En cas d’erreur, cliquez sur **Setup Log**.

**Packs HD facultatifs.** Sélectionnez votre disque, puis **Build HD Packs → Build Art and Sound**. Prévoyez 350 Mo. Le programme vérifie votre disque et crée 52 planches de textures en 4×, 113 en 2× et 812 enregistrements à 48 kHz. Aucune connexion ni aucun compilateur ne sont nécessaires. Réglez séparément **Picture → HD Pack** et **HD Sound → Disc Pack**. Appuyez sur **Play** pour enregistrer. **Refined** améliore les vidéos pendant la lecture sans en créer de copies. [Guide illustré](hd-packs.md)

**Vidéos HD facultatives.** Dans **Build HD Packs → HD Cinematics**, choisissez **Portable** puis **Preview Intro**. Maintenez la barre d’espace ou le bouton du bas de la manette pour voir la vidéo d’origine. Si vous avez besoin de FFmpeg, **Get FFmpeg** vous demande votre accord avant le téléchargement. Prévoyez 2 Go pour **Build All 46**. Pour revenir aux vidéos du disque, choisissez **Playback → Disc**. Appuyez sur **Play** pour enregistrer. [Guide vidéo en anglais](cinematics.md)

![Écran HD Cinematics avec la recette Portable](screenshots/setup-movies.png)

Dans **OpenMKGold-Setup**, **Picture → Refined** adoucit les contours du texte et des effets. **HD Sound → On (48 kHz)** améliore le rééchantillonnage des voix et des bruitages et envoie le mixage stéréo à 48 kHz. Ces options fonctionnent dans les quatre modes, sans téléchargement. Choisissez **Original** et **Off** pour rétablir les réglages par défaut. Cliquez sur un bouton **Play** pour enregistrer vos choix. Avec un [pack audio local](sound.md#local-sound-packs), choisissez **Local Pack** pour l’utiliser ou **Filter Only** pour écouter le filtre seul.

**Play Enhanced Recomp** propose les améliorations. **Play Original Recomp** garde les règles d’origine. Chaque mode Recomp est compilé sur votre ordinateur à partir de votre disque lors de sa première utilisation. Sous Windows, utilisez le paquet Full ou GCC MinGW-w64 pour x64. Sous Linux et macOS, installez Python 3.10 ou une version plus récente et un compilateur C. Les modes partagent les sauvegardes VMU. Chargez chaque sauvegarde rapide avec le mode et la version qui l’ont créée.

![Configuration initiale du jeu natif](screenshots/setup-gui.png)

Si vous voyez **Check Tools**, vous utilisez une [version antérieure](https://github.com/CodaLilitari/OpenMKGold/blob/v1.1.8/docs/README.fr.md) qui compile encore le jeu sur votre ordinateur.

## Quelles améliorations par rapport à la version Dreamcast ?

[Comparez les modes Classic et Enhanced sur six paires de captures d’écran](screenshots/comparison/README.md). Le mode Classic est à gauche et le mode Enhanced à droite. Les deux utilisent le même disque et les mêmes réglages vidéo.

Choisissez **Play Native Enhanced Port** ou **Play Enhanced Recomp** pour jouer en ligne et accéder à la sélection étendue. Les 20 portraits d’origine restent à leur place. La cinquième rangée réunit **Smoke, Goro, Noob Saibot, Sektor et Cyber Sub-Zero**. Vous pouvez aussi choisir [Human Smoke](local-robots.md#human-smoke) et donner l’apparence de Meat à chaque combattant. Désactivez cette option pour retrouver le menu, la grille et les animations d’origine en mode classique.

## Effets de la borne d’arcade

La borne de Mortal Kombat 4 affichait des effets que Gold a perdus en passant sur Dreamcast. Sept d’entre eux sont de retour : l’éclair des explosions, les organes, le vainqueur projeté par le souffle, le sang sur l’objectif, la foudre de Raiden, la vapeur de The Prison et les reflets du clone de glace de Sub-Zero. Presque tout se trouvait encore sur le disque, inutilisé.

**Ils sont activés par défaut** dans les deux modes améliorés. Pour les couper, ouvrez **Options → Arcade Effects**. [En savoir plus, en anglais](arcade-effects.md)

> [!WARNING]
> Cette vidéo contient des lumières clignotantes. Le jeu aussi, tant que les effets sont activés.

https://github.com/user-attachments/assets/9621a128-35a0-4ddc-ba06-ee6400353bcc

De haut en bas : la borne d’arcade, Gold sans les effets, puis Gold avec les effets.

## Quoi de neuf dans la v1.4.1 ?

**À [Drowned Line](arenas.md#from-drowned-line-to-cinder-row), le plafond cède dans un grand fracas.** La musique de la station s’estompe dès que l’uppercut touche sa cible. On entend le choc contre le plafond, puis les débris retombent sur le toit avant l’adversaire. Le thème de Cinder Row prend le relais et votre combattant saute par la trappe. Ces effets proviennent de votre disque de Gold et fonctionnent dans les deux modes Enhanced, avec le son d’origine ou HD.

**En ligne**, les deux joueurs doivent utiliser la v1.4.1 et le même mode Enhanced. Chacun peut choisir ses propres réglages d’image et de son.

### Nouveautés de la v1.4.0 également incluses

- **[Deux arènes reliées](arenas.md#from-drowned-line-to-cinder-row).** En Versus ou en Practice, choisissez Drowned Line. À courte distance, appuyez sur Bas + High Punch. Si votre uppercut touche l’adversaire sans le mettre K.-O., il traverse le plafond et le combat se poursuit sur le toit de Cinder Row.
- **[30 nouvelles tenues](prototype-costumes.md#flip-counts).** Votre disque de Gold suffit. Maintenez Start, appuyez brièvement sur Low Punch puis relâchez les deux boutons. Répétez une fois pour choisir Cyrax vert citron ou Kitana sans masque. Confirmez avec Low Punch seul.
- **Huile des cyborgs.** Avec Cyborg Oil, la flaque au sol après une chute est noire elle aussi. Le sang des humains reste rouge.

### Correctif de la v1.3.1

- **Le mode 2 on 2 fonctionne désormais** avec **Play Native Enhanced Port** et **Play Native Classic Port**. Depuis l’arrivée de ces modes (v1.2.0), le jeu s’arrêtait sur une erreur dès l’entrée du premier partenaire. Les deux modes Recomp n’ont jamais eu ce problème.

### Nouveautés de la v1.3.0

- **[HD Cinematics](cinematics.md)** permet de passer les 46 vidéos de votre disque en 960×720 tout en conservant le format 4:3, les 30 images par seconde et la bande sonore d’origine. Vous pouvez interrompre le traitement et le reprendre avec **Resume Build**.
- **Portable** utilise le processeur et FFmpeg. **RTX Hybrid** nécessite des outils NVIDIA et des modèles installés séparément. Les deux versions Windows incluent Python. Sous Linux et macOS, la création des vidéos nécessite Python 3.10 ou plus récent.
- **Recipe** détermine le traitement. Pour utiliser les vidéos en jeu, choisissez la même option sous **Playback**, revenez à l’écran principal et appuyez sur **Play**. Le jeu lit les vidéos manquantes sur le disque.
- Les quatre modes partagent les mêmes vidéos. [Comparez l’original aux deux traitements](screenshots/comparison/README.md#hd-cinematics).
- **Pour mettre le jeu à jour**, faites une copie de `game/saves`. Installez la nouvelle version dans un autre dossier. Le programme de mise à jour conserve les sauvegardes VMU. Les sauvegardes rapides exigent la version et le mode d’origine.

[![Les deux packs HD activés dans la configuration](screenshots/setup-ready-v2.png)](hd-packs.md)

### Nouveautés de la v1.1.8

- Le lanceur Linux fonctionne à nouveau sous Ubuntu 22.04 et les versions ultérieures.

### Nouveautés de la v1.1.7

- **[Effets de la borne d’arcade](#effets-de-la-borne-darcade)** — Sept effets sont de retour, activés par défaut. Pour voir une explosion dans un duel à deux joueurs, appuyez chacun cinq fois sur **Block** à l’écran de versus (Kombat Kode `050-050`), puis gagnez une manche.
- **Les couper** — Ouvrez **Options → Arcade Effects** et utilisez les flèches gauche et droite. Faites-le si des images clignotantes présentent un risque pour vous ou pour quelqu’un qui regarde.

### Nouveautés de la v1.1.6

- **En ligne**, les 25 portraits sont désormais disponibles. Chaque joueur peut choisir la tenue violette de Smoke ou sa forme humaine.
- **[Arènes](arenas.md)** — Choisissez le lieu du duel en local, en ligne ou en mode **Practice**. Le jeu vérifie que les deux joueurs disposent de **The Skull** avant de proposer cette arène en ligne.
- **[Coups spéciaux](local-robots.md#special-moves)** — Les deux formes de Smoke peuvent devenir invisibles. Cyber Sub-Zero lance une bombe givrante et partage avec Smoke cyborg un uppercut par téléportation. Les quatre cyborgs partagent la projection aérienne de Cyrax. Appuyez sur bas, puis avant + garde, puis donnez un coup de poing bas au moment de rejoindre votre adversaire en l’air.
- **[Animations](local-robots.md#chest-launchers)** — Le plastron de Smoke s’ouvre pour tirer un harpon à trois pointes. Human Smoke lance son arme à la main. Les plastrons de Cyber Sub-Zero, Cyrax et Sektor s’ouvrent aussi, y compris lors du bombardement final de Cyrax et du déploiement du compacteur de Sektor.

## Jouer à deux en ligne

**Utilisez la même version et le même mode sur les deux ordinateurs**. Nous conseillons **Play Native Enhanced Port**. Laissez **Rollback** sur `8`. Ouvrez **Online**, juste sous **Tournament**. Les flèches haut et bas déplacent le curseur, gauche et droite changent la valeur. **Suppr** efface le champ sélectionné. Validez avec **Entrée**.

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

Dans les deux modes améliorés, vous pouvez choisir **Meat** sur chacun des 25 portraits, en ligne et hors ligne, sans gagner 20 combats en mode **Group**.

1. Placez le curseur sur le portrait du combattant de votre choix.
2. Maintenez **Start** et appuyez brièvement sur **Low Punch** (`Entrée` + `J` au clavier ou **Start/Menu** + le bouton du bas de la manette). Relâchez les deux touches et attendez que le portrait ait fini de tourner.
3. Répétez l’opération jusqu’à voir **Meat**, puis confirmez avec **Low Punch**. Smoke propose quatre couleurs, gris anthracite, violet foncé, argent et violet clair. Si les deux joueurs choisissent la même teinte, le second reçoit la teinte associée.

**Depuis la v1.2.0**, les deux joueurs peuvent faire tourner le même portrait en même temps et choisir parmi les [57 tenues d’origine](costumes.md#retail-fighters). Smoke passe du gris anthracite au violet foncé, puis au gris argenté et au violet clair. Meat apparaît au quatrième tour. Si les deux joueurs choisissent la même couleur, le joueur 2 obtient l’autre nuance de gris ou de violet. Si leurs choix diffèrent, chacun garde sa couleur. En ligne, utilisez la même version et le même mode Enhanced sur les deux ordinateurs.

Les deux modes améliorés proposent [30 tenues inspirées des prototypes](prototype-costumes.md#flip-counts). Votre disque de Gold suffit. Faites tourner le portrait deux fois pour choisir Cyrax en vert citron ou Kitana en tenue MK4, puis confirmez avec **Low Punch**. Dans les deux cas, le troisième tour affiche Meat.

Le portrait de sélection, la tour d’arcade et l’[écran de duel](prototype-costumes.md#how-the-portraits-work) affichent la tenue choisie. Si seule la couleur change, le combattant garde sa pose d’origine. [Voir Quan Chi en rouge](screenshots/enhanced/retail-quan.png).

Pour le bleu glacier, faites tourner le portrait de Cyber Sub-Zero une fois. Pour obtenir les gants et les jambières argentés de Human Smoke, passez par **Hidden** et faites tourner le portrait de Smoke une fois avant d’appuyer sur **Block + Run**.

Vous gardez les coups du combattant choisi et son nom reste affiché pendant le combat. En mode classique, Meat se débloque toujours en mode **Group**.

Si le sang est activé, celui de Meat reste rouge, même avec **Cyborg Oil**.

## Commandes, sauvegardes et mises à jour

Utilisez les flèches ou le stick gauche pour vous déplacer, **J** ou **Espace** pour valider et **K** pour revenir en arrière. Personnalisez les [commandes](controls.md) dans `game/controls.txt`. Les sauvegardes VMU se trouvent dans `game/saves/`. Elles sont désactivées en ligne.

Ouvrez **OpenMKGold-Setup** et cliquez sur **Check for Updates** pour vérifier les mises à jour. **Updates** est désactivé par défaut. Si vous l’activez, le jeu vérifie les mises à jour au lancement, au maximum une fois par jour. **Later** reporte la mise à jour. **Install and play** crée un dossier distinct et y copie vos options, commandes et cartes VMU. Pour les parties suivantes, lancez le jeu depuis ce nouveau dossier.

Les deux versions Windows incluent Python pour les mises à jour. Sous Linux et macOS, cette fonction facultative nécessite Python 3.10 ou plus récent. Avant la mise à jour, faites une copie de `game/saves`. Les sauvegardes rapides restent liées à leur version du jeu. [Guide des mises à jour](updates.md).
