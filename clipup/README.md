<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# ClipUp for R5

ClipUp by Werner Freytag, enhanced for R5 Operating System. The programs are written again: no code or picture of ClipUp 2.0.3 is in them.

| File | What it is |
|---|---|
| `clipup.ref` | where ClipUp is, and the HaikuPorts package that this one takes the place of |
| `src/Clips.cpp` | the clips: order, search, how many are kept; plain C++ |
| `src/ClipUpApp.cpp` | watches the clipboard, and keeps the pinned clips in a file |
| `src/ClipWindow.cpp` | the list |
| `src/PasteTarget.cpp` | which window gets the clip |
| `src/Shortcut.cpp` | puts Option+Space in the shortcuts of the person, once |
| `src/ClipUpDeskbar.cpp` | the item in the Deskbar; it starts ClipUp after sign in |
| `tests/run.sh` | tests `Clips.cpp` on the build computer |
| `locales/` | the translations |
| `build-clipup.sh` | builds the package, in WSL, after a Haiku build |

`../common` has the parts that it shares with other apps.

## How it works

ClipUp 2.0.3 was an input device, two input filters and a menu that worked together in the input server. R5's is a program without a window, and an item in the Deskbar.

- Option+Space shows the list over what you are doing. It is an ordinary shortcut that you can change in Settings, Shortcuts.
- Enter or a click pastes: ClipUp puts the clip on the clipboard, goes back to the window you came from and sends it Command+V.
- The last 50 clips are kept, up to 64 MB, in memory only. After you log out only the pinned ones are still there, in `ClipUp/pinned` in the settings folder, which only you can read.
- What a program marks as a secret (`x-kde-passwordManagerHint` with the value `secret`, as password managers do) is not kept.
- "Stop ClipUp" in the menu also takes the item out of the Deskbar. Open ClipUp to have it back.

## Licence

R5's files in this folder are MIT (`../LICENSE`). ClipUp itself is MIT, by Werner Freytag. Nothing of it is in the package. The full report is in `docs/LICENSING.md`, "ClipUp".
