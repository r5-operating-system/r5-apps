<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# Games for R5's store

Each game is a package of its own. The programs are written for R5 (MIT). Abombniball, Atomic Tanks, BeBattle, 4 Wins and the seven small ones share one window; TowerUp is a large game with a window of its own.

| Game | Package | What comes from elsewhere |
|---|---|---|
| 4 Wins | `fourwins-1.0-1` | R5's own, after the game of 1999 by Michael Pfeiffer; nothing of that game is in it |
| Abombniball | `abombniball-1.0-1` | R5's own, after the game of 2001 by Martin Donlon; nothing of that game is in it |
| Atomic Tanks | `atomictanks-1.0-1` | R5's own, after the game of 2000 by Steve Condie; nothing of that game is in it |
| BeBattle | `bebattle-2.1.r5.1-1` | name, signature and rules: [BeBattle](https://github.com/HaikuArchives/BeBattle) by Jonathan Villemure, 1999, with a licence of his own |
| Snake | `snake-1.0-1` | the idea, the open edges and the speed: [smooth-snake](https://github.com/tsoding/smooth-snake) by Alexey Kutepov, MIT |
| Rockfall | `rockfall-1.0-1` | the idea and how the ship moves: [asteroids](https://github.com/tsotchke/asteroids) by Tsotchke, MIT |
| Peggy | `peggy-0.7.5.r5.1-1` | name, signature, rules and icon: [Peggy](https://codeberg.org/andimachovec/Peggy) by Andi Machovec, MIT |
| HexVexed | `hexvexed-1.8.r5.1-1` | name, signature, rules and icon: [HexVexed](https://github.com/HaikuArchives/HexVexed) by Scott McCreary and others, MIT |
| Nonogram, Flood, Untangle | `nonogram-1.0-1`, `flood-1.0-1`, `untangle-1.0-1` | the code that makes the puzzles, compiled in unchanged: [Simon Tatham's Portable Puzzle Collection](https://www.chiark.greenend.org.uk/~sgtatham/puzzles/), MIT |
| TowerUp | `towerup-1.8-1` | the shapes of the people: [MakeHuman](https://github.com/makehumancommunity/makehuman), CC0. The icon "People": from Haiku, MIT |

`games.ref` has the exact commits.

| Folder or file | What it is |
|---|---|
| `common/` | the window, the field, the card at the end, About, Help and drawing. Lights Off uses the card, the numbers at the top and the Help window too |
| `<game>/` | the rules (`*Game`, `RockWorld`), the field that draws them (`*Field`), the window, the icon and the translations |
| `<game>/LICENSE` | the licence text of the game it comes from; it goes into the package |
| `towerup/` | TowerUp: the rules, the drawing, the window, the pictures and, in `art/`, the scripts that make them. `docs/TOWERUP.md` describes it |
| `tests/run.sh` | tests the rules of all games on the build computer |
| `build-game.sh <game>` or `all` | builds the packages, in WSL, after a Haiku build and a Mesa build (for the Vulkan headers) |

The renderer, the clock, the controller, the best results and the settings file are the code that R5's own games share (`r5os:distro/apps/doubles`). `../scripts/make-catalogs.py` puts the translations together. `games/generate-game-icons.py` writes the icons of the ten games that have a new one. `<game>/make-sounds.py` calculates the sounds of Abombniball, Atomic Tanks, BeBattle, 4 Wins and TowerUp. `abombniball/make-levels.py` makes the levels of Abombniball, each around a way that works.

## A new game

1. Derive the field from `GameField`, or from `ActionField` when it plays by itself, and the window from `GameWindow`. Keep the rules in a class without Haiku headers, so that `tests/` can check them.
2. Add the game to the list in `build-game.sh` and to the tests.
3. A new text needs a line in `nl.tsv`, `de.tsv` and `fr.tsv`. The build prints how many texts stay English. A line for a text that is no longer there stops the build.

## Licence

R5's own files in this folder are MIT (`../LICENSE`). What comes from the makers in the table above is MIT too, except for BeBattle: its licence lets everyone do what they want with it and asks for credit. The `LICENSE` in the folder of a game is the text of the game it comes from; the build takes the one of the puzzle collection from its source. The full report is in `docs/LICENSING.md`, "Seven small games", "TowerUp", "BeBattle", "Abombniball", "4 Wins" and "Atomic Tanks".
