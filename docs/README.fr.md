# OpenMKGold — Guide de jeu

**[Jeu en ligne](#jouer-à-deux-en-ligne)** · [English](../README.md) · [Dernière version](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Installation](play.md) · [Commandes](controls.md) · [Mises à jour](updates.md)

Jouez à **Mortal Kombat Gold** avec votre propre image CHD ou GDI du disque Dreamcast **US V1.006** (Rev 1, `T-9701N`). Aucun BIOS Dreamcast n’est nécessaire.

## Télécharger et installer le jeu

Les archives v1.1.2 ci-dessous contiennent le lanceur, SDL3 et Katana. Il vous faut **Python 3.10 ou plus récent**, une carte graphique compatible **OpenGL 3.3** et le compilateur indiqué pour votre système.

| Téléchargement | Outils à installer | Lanceur |
| --- | --- | --- |
| [Windows x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.2/openmkgold-v1.1.2-windows-x64.zip) | MinGW-w64 GCC 64 bits, avec `python` et `gcc` dans le `PATH` | `OpenMKGold.exe` |
| [Linux x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.2/openmkgold-v1.1.2-linux-x64.tar.gz) | `python3` et GCC ou Clang accessible avec `cc` | `./OpenMKGold` |
| [Mac avec puce Apple](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.2/openmkgold-v1.1.2-macos-arm64.tar.gz) | `python3` et Clang fourni avec les outils en ligne de commande de Xcode | `./OpenMKGold` |

1. Décompressez toute l’archive dans un nouveau dossier accessible en écriture, en dehors de tout dépôt Git. Laissez le dossier `sdl3` à côté du lanceur.
2. Ouvrez le lanceur. Cliquez sur **Browse Disc Image (.CHD / .GDI)** ou déposez le fichier dans la fenêtre. Pour un GDI, conservez les pistes à leur emplacement d’origine.
3. Réglez l’affichage. Laissez **Online & Extra Fighters** activé pour accéder au jeu en ligne et aux combattants supplémentaires hors ligne.
4. Cliquez sur **Extract Assets & Complete One-Time Setup**. Laissez la fenêtre ouverte quelques minutes pendant la compilation. Le jeu démarre ensuite automatiquement.

[![Fenêtre de configuration initiale d’OpenMKGold](screenshots/setup-gui.png)](play.md)

Pour rejouer, ouvrez le même lanceur. Gardez l’image du disque au même endroit.

## Jouer à deux en ligne

**Utilisez tous les deux la v1.1.2.** Laissez **Rollback** sur `8`. Cette version corrige le plantage qui pouvait survenir à l’arrivée au menu. Pour la mise à jour, utilisez le lanceur ou décompressez le jeu dans un nouveau dossier. Gardez les sauvegardes rapides avec leur version d’origine.

Utilisez la même version du jeu. Ouvrez **Online**, juste sous **Tournament**. Les flèches haut et bas déplacent le curseur, gauche et droite changent la valeur. **Suppr** efface le champ sélectionné. Validez avec **Entrée**.

### Connexion directe

1. **Le joueur 1 (hôte)** communique son adresse en privé. Sur le même réseau, utilisez son IPv4 locale. Sous Windows, la commande `ipconfig` l’affiche sous la carte réseau active. Par Internet, utilisez son IPv4 publique. Si le port UDP `7845` de l’hôte est inaccessible, essayez un relais.
2. **Joueur 1** — Ouvrez **Create Lobby**. Réglez **Connection** sur **Direct**, **Port** sur `7845`, **Input Delay** sur `2` et **Rollback** sur `8`. Choisissez **Host Match** et attendez.
3. **Joueur 2** — Ouvrez **Direct Join** et réglez **Connection** sur **Direct**. Dans **Host**, effacez le contenu et saisissez l’IPv4 de l’hôte suivie de `:7845`, par exemple `192.168.1.23:7845`. Réglez **Rollback** sur `8` et choisissez **Join Match**.

| Le joueur 1 héberge la partie | Le joueur 2 rejoint la partie |
| --- | --- |
| ![Hôte sur le port 7845](screenshots/enhanced/host.png) | ![Exemple d’adresse locale](screenshots/enhanced/join.png) |

**Une fois la connexion établie**, le jeu redémarre. Le joueur 1 choisit **Arcade → 1 on 1 Kombat** avec `J` ou le bouton du bas de la manette. À [l’écran de sélection des personnages](screenshots/enhanced/online-select.png), **le joueur 2 appuie sur Start** ou **Entrée**. Une fois les deux curseurs visibles, chacun choisit son personnage.

### Trouver une partie ou passer par un relais

- **Find Lobby** — Sur le même réseau, le joueur 2 ouvre la liste avant que l’hôte choisisse **Host Match**. Sélectionnez le salon et appuyez sur **Entrée**. Si la liste reste vide, utilisez **Direct Join**.
- **Relay** — Dans **Server**, indiquez tous les deux l’IPv4 du [serveur relais](online.md#run-a-lobby-server) suivie de `:7847`. La valeur initiale `127.0.0.1` désigne votre propre machine. L’hôte ouvre **Create Lobby** et le joueur 2 ouvre **Direct Join**. Choisissez **Relay** dans **Connection**, le même **Room Code** à quatre chiffres (par exemple `5632`) et **Rollback** à `8`. L’hôte choisit **Host Match**, puis le joueur 2 choisit **Join Match**.
- **Lobby Chat** — Tous les visiteurs du serveur peuvent lire vos messages. N’y publiez aucune information personnelle.

**Pour héberger un relais**, ouvrez un terminal dans le dossier du jeu qui contient `tools`. Lancez `python -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` (utilisez `python3` sous Linux ou macOS). Laissez le serveur tourner. Les deux joueurs doivent pouvoir atteindre le port UDP `7847` et saisir dans **Server** l’IPv4 réelle du serveur suivie de `:7847`.

## Commandes, sauvegardes et mises à jour

Utilisez les flèches ou le stick gauche pour vous déplacer, **J** ou **Espace** pour valider et **K** pour revenir en arrière. Personnalisez les [commandes](controls.md) dans `game/controls.txt`. Les sauvegardes VMU se trouvent dans `game/saves/`. Elles sont désactivées en ligne.

La recherche automatique de mises à jour est désactivée par défaut. Pour lancer une [vérification](updates.md), exécutez `.\OpenMKGold.exe --check-updates` sous Windows ou `./OpenMKGold --check-updates` sous Linux ou macOS depuis le dossier décompressé. Après la mise à jour, utilisez le lanceur du nouveau dossier.
