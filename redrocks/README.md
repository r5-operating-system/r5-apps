<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# Red Rocks

Red Rocks plays the first Commander Keen episode for people who have the game. You need your own copy, version 1.34.

It is a new program, written for R5 from facts only. It has no pictures, levels, sounds or texts of the game, and none may be added here. That includes tests and screenshots: the tests make their own files.

- How it works, how it was written and which choices are our own: `docs/RED-ROCKS.md`.
- `build-redrocks.sh` builds the package, in WSL, after a Haiku build.
- `tests/run.sh` tests the engine on the build computer.
- `generate-redrocks-icon.py` writes the icon into `RedRocks.rdef`.

## Licence

Everything in this folder is R5's own and MIT (`../LICENSE`). How it was kept separate from the original is in `docs/LICENSING.md` at the top of this repository, "Clean room: Red Rocks".
