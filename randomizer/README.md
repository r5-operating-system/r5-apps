<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# Randomizer for R5

Randomizer by Sergey S. Kazenyuk, Humdinger, Janus and HaikuArchives, enhanced for R5 Operating System. The program is written again; the name, the idea and the icon come from Randomizer 1.2.2.

| File | What it is |
|---|---|
| `randomizer.ref` | the source archive with its sha256 (for the icon), and the HaikuPorts package that this one takes the place of |
| `src/Password.cpp` | makes a password and says how strong it is; plain C++ |
| `src/RandomizerApp.cpp` | the window and the program |
| `tests/run.sh` | tests `Password.cpp` on the build computer |
| `locales/` | the translations |
| `build-randomizer.sh` | builds the package, in WSL, after a Haiku build |

`../common` has the parts that it shares with other apps.

## What is different

- The numbers come from the kernel's random source, through R5's Security Kit (`BSecurityKit::BRandom`). Randomizer 1.2.2 used `rand()`, started with the time, which someone else can calculate again.
- The password is made when the window opens and after every change. How strong it is stands below it.
- It is shown in groups of four, which reads better. The gaps are not in what you copy.
- A copied password has a mark that says it is a secret. ClipUp and other programs that know the mark do not keep it.
- "Custom characters" and a separate choice for small letters are gone. Small letters are always in it.

## Licence

R5's files in this folder are MIT (`../LICENSE`). The icon is from Randomizer, MIT. The full report is in `docs/LICENSING.md`, "Randomizer".
