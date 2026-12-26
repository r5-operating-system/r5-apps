#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Build ClipUp for R5: the program and its Deskbar part in src/.
# What is different and why: README.md beside this script. Licences:
# docs/LICENSING.md, "ClipUp".
#
# Run in WSL with R5OS set (scripts/r5os.sh), after a Haiku build that has R5's
# libraries (it links the built ones).
# Output: packages/x86_64/clipup-<ver>-<rev>-x86_64.hpkg. Publishing follows
# r5os:distro/packages/README.md and needs the owner's OK.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=clipup/clipup.ref
. <(tr -d '\r' < "$HERE/clipup.ref")
NAME=clipup
FOLDER=ClipUp
VER=$CLIPUP_VERSION.r5.1
REV=1
# shellcheck source=scripts/build-app.sh
. "$HERE/../scripts/build-app.sh"

app_start
app_copy "$WORK/r5" \
	"$R5OS/distro/rest/src/add-ons/input_server/filters/shortcut_catcher/R5DefaultShortcuts.h"
app_compile
app_program ClipUp ClipUp x-vnd.pecora-clipup2 app "" \
	ClipUpApp ClipWindow Clips PasteTarget Shortcut
app_program clipup_deskbar ClipUpDeskbar x-vnd.pecora-clipup2-deskbar deskbar \
	"" ClipUpDeskbar
app_exports clipup_deskbar ClipUpDeskbarItem
ln -s ../../../../apps/ClipUp/ClipUp \
	"$STAGE/data/deskbar/menu/Applications/ClipUp"
app_check

app_package "ClipUp by Werner Freytag, enhanced for R5 Operating System. The programs and the
icon are made again for R5 (MIT). The name and the idea are those of ClipUp
(MIT), version $CLIPUP_VERSION: $CLIPUP_URL
R5's programs and the build script: clipup in
https://github.com/r5-operating-system/r5-apps" <<TEXT
summary			"Remembers what you copied, enhanced for R5"
description		"ClipUp keeps what you copied before. Press Option and Space, and:
- Paste an earlier text, link, picture or file
- Search in what you copied
- Pin what you need often

What is not pinned is gone after you log out. A password from Randomizer is
never in the list.

This version is enhanced for R5 Operating System."
copyrights {
	"2001-2008 Werner Freytag"
	"2026 R5 Operating System Contributors"
}
urls {
	"https://github.com/HaikuArchives/ClipUp"
}
provides {
	clipup = $VER
	app:ClipUp = $VER
}
TEXT
