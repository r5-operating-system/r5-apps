<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# What several apps share

ClipUp, PecoBeat, R5 ToDo and Randomizer are built from these files and `scripts/build-app.sh`. A new app can use them too.

| File | What it is |
|---|---|
| `src/AppParts.cpp` | sizes that follow the font, a file in the settings folder that is read and written in one step, glass, the picture of a button, a message to the person, and `SideWindow`, a small window in front of the app |
| `src/TrayItem.cpp` | an item in the Deskbar: a symbol in the color of the bar, a menu, and a clock |
| `locales/` | the translations of the texts in `AppParts.cpp` |
| `docs/mockup/` | the mockup of the four apps, and which class draws what |

What a program for R5 can use from R5 itself is in `r5os:docs/LIBR5.md`. Look there first.

## A build script

`scripts/build-app.sh` is read by the build script of the app, which first sets `HERE`, `NAME`, `FOLDER`, `VER` and `REV`. After that:

1. `app_start` checks the tools and copies the sources; `app_copy` adds a file from r5os.
2. `app_compile` compiles every file in `src/`. Name the sources that two programs of the app both use.
3. `app_program` links a program, and adds its icon, its resources and its translations. The icon is the one `*.icons.rdef` in `src/`.
4. `app_exports` checks what Deskbar needs from an item, and `app_check` which libraries the programs use.
5. `app_package` writes the package.

`randomizer/build-randomizer.sh` is the shortest example, `clipup/build-clipup.sh` has a Deskbar item.

`scripts/generate-app-icons.py` writes the icons of ClipUp, PecoBeat and R5 ToDo. Change the drawing there, not the `.rdef`. `--check` says whether they fit.
