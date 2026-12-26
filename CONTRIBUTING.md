<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# Contributing

Bug reports, translations and fixes are welcome. A few things to know first:

- The rules of [r5os](https://github.com/r5-operating-system/r5os/blob/main/CONTRIBUTING.md) hold here too: how a change gets in, code style, licences, AI tools and the code of conduct.
- Open an issue before you start on something big, such as a new app or a new window.
- Keep a pull request to one app and one change. Its title says what people get: "Pogger - feeds with dates in the future open again".
- The body has a section "How this was tested".

## Translations

Each app has its translations in `locales/`, one `.tsv` file for each language: the English text, a tab, the translation. The build stops at a line for a text that the program does not have.

## Shared code

Code that more than one R5 program uses belongs in r5os, not in a copy here. The build scripts read it from there (`scripts/r5os.sh`).

Code that only apps in this repository share goes in the `common/` of a group, such as `games/common`. A group is one folder with `common/`, a folder for each app, one build script and one `.ref`. `games/README.md` says how to add a game.

## Licences

A new file is MIT and starts with an SPDX line. Something from somebody else keeps its own licence. Before you add it, tell us in an issue what it is, who made it and under which licence. No file of a game that Red Rocks plays may be added, and nothing made from one.

## Checks

GitHub runs the checks of r5os on every pull request, from the commit in `r5os.ref`. To run them yourself, from the folder of this repository, with r5os beside it:

```sh
scripts/check-scripts.sh
python3 ../r5os/scripts/quality/host-tests.py --apps
python3 ../r5os/scripts/check-pr-policy.py --apps origin/main HEAD
python3 ../r5os/scripts/quality/static-check.py --apps origin/main HEAD
```

A new host test gets an entry in `host-tests.json`. An include folder that starts with `r5os:` is in r5os.
