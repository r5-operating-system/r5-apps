<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# Apps for R5

Apps and games made or enhanced for [R5 Operating System](https://github.com/r5-operating-system/r5os). In R5 you install them from Appsolutely, the app store. Programs that come with R5 itself are in the r5os repository.

| App | What it does | Folder | Licence of the package |
|---|---|---|---|
| 4 Wins | Be the first with four in a row | `games/fourwins` | MIT |
| A-Book | Your appointments, month by month, with reminders | `abook` | MIT |
| Abombniball | Defuse the bombs before the floor is gone | `games/abombniball` | MIT |
| Atomic Tanks | Shoot the other tanks off the hills | `games/atomictanks` | MIT |
| BeBattle | A board battle between five kinds of fighters | `games/bebattle` | MIT; the first BeBattle: do what you want, with credit |
| BeMines | Find the mines without stepping on one | `bemines` | MIT; the sounds are CC-BY-3.0 |
| BeShare | Share files and chat | `beshare` | Public domain according to HaikuPorts, BSD-3-Clause, Zlib and MIT |
| ClipUp | Find what you copied before | `clipup` | MIT |
| FilWip | Clean up what programs leave behind | `filwip` | Somebody Public License, not a free licence |
| Flood | Give the whole field one color | `games/flood` | MIT |
| HexVexed | Lay the tiles so that the numbers match | `games/hexvexed` | MIT |
| LibreSprite | Draw pixel art and small animations | `libresprite` | GPL-2.0-only |
| Lights Off | Turn off all the lights | `lightsoff` | MIT |
| Mr. Peeps! | A card for everyone you know | `mrpeeps` | MIT |
| Nonogram | Find the full squares with the numbers | `games/nonogram` | MIT |
| PecoBeat | Make rhythms with drums | `pecobeat` | MIT |
| Peggy | Find the hidden row of colors | `games/peggy` | MIT |
| PhotoGrabber | Copy your photos, day by day | `photograbber` | MIT |
| Pogger | Read the news of websites with a feed | `pogger` | MIT and Open Tracker License |
| Postan | Read and write on Mastodon | `postan` | MIT; the words are AGPL-3.0-or-later |
| R5 ToDo | What you have to do, today first | `todo` | MIT |
| Randomizer | Make passwords that nobody can guess | `randomizer` | MIT |
| Red Rocks | Play the first Commander Keen episode with your own files | `redrocks` | MIT |
| Rockfall | Break the rocks before they hit your ship | `games/rockfall` | MIT |
| Snake | Eat the eggs, and do not bite yourself | `games/snake` | MIT |
| TakeNotes | Sticky notes that save themselves | `takenotes` | GPL-2.0-only |
| TowerUp | Build a city tower and see how people live in it | `games/towerup` | MIT |
| Untangle | Move the points until no lines cross | `games/untangle` | MIT |

Most of these apps were first made by other people for BeOS and Haiku. The README in each folder says who made it, what we changed and why.

Apps that share code are together in one folder, with that code in `common/` and one build script. `games/` is such a group. Lights Off has its own folder and uses `games/common` too. Apps that share less have a folder of their own and use `common/` and `scripts/build-app.sh`; `common/README.md` says how.

## Licences

`LICENSE` (MIT) covers the files R5 wrote. It does not cover everything in here: each app has its own licence, described in its folder. `THIRD_PARTY_NOTICES.md` names what comes from other people, `docs/LICENSING.md` has the reports, and `LICENSES/` has the texts that more than one app can need.

## Build an app

You build in Linux, or in WSL on Windows. You need:

- a checkout of r5os, because the apps use its headers and some of its source files;
- a Haiku tree that R5 was built in, by default `~/r5os/haiku` (`HAIKU` names another one). The README of r5os says how to make one;
- for LibreSprite, Lights Off and the games in `games/`, also what R5's Mesa build leaves behind.

```sh
R5OS=~/src/r5os abook/build-abook.sh
R5OS=~/src/r5os games/build-game.sh snake
```

The package comes in `packages/x86_64`. `tests/run.sh` in the folder of an app tests its rules on your own computer; that needs no Haiku tree.

In our documentation, a path that starts with `r5os:` is a file in the r5os repository.

## Releases

The packages are still GitHub Releases of r5os, and Appsolutely gets them from there.

## Help

See [CONTRIBUTING.md](CONTRIBUTING.md).
