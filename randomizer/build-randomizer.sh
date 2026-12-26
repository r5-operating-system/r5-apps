#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Build Randomizer for R5: the program in src/, with the icon of Randomizer
# from its source archive.
# What is different and why: README.md beside this script. Licences:
# docs/LICENSING.md, "Randomizer".
#
# Run in WSL with R5OS set (scripts/r5os.sh), after a Haiku build that has R5's
# libraries (it links the built ones).
# Output: packages/x86_64/randomizer-<ver>-<rev>-x86_64.hpkg. Publishing
# follows r5os:distro/packages/README.md and needs the owner's OK.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=randomizer/randomizer.ref
. <(tr -d '\r' < "$HERE/randomizer.ref")
NAME=randomizer
FOLDER=Randomizer
VER=$RANDOMIZER_VERSION.r5.1
REV=1
# shellcheck source=scripts/build-app.sh
. "$HERE/../scripts/build-app.sh"

SIGNATURE=x-vnd.kazenyuk-randomizer
ARCHIVE="$SRCROOT/Randomizer-$RANDOMIZER_VERSION.tar.gz"

app_start
if ! echo "$RANDOMIZER_SHA256  $ARCHIVE" | sha256sum -c --status 2>/dev/null; then
	curl -fL --retry 3 -o "$ARCHIVE" "$RANDOMIZER_URL"
fi
echo "$RANDOMIZER_SHA256  $ARCHIVE" | sha256sum -c -
tar -xzOf "$ARCHIVE" --wildcards '*/src/Randomizer.rdef' | tr -d '\r' \
	| sed -n '/^resource vector_icon/,/^};/p' > "$WORK/src/Randomizer.icons.rdef"
(( $(grep -c '\$"' "$WORK/src/Randomizer.icons.rdef") > 5 )) \
	|| { echo "ERROR: the icon was not found" >&2; exit 1; }

app_compile
app_program Randomizer Randomizer "$SIGNATURE" . "-lr5security" \
	RandomizerApp Password
ln -s ../../../../apps/Randomizer/Randomizer \
	"$STAGE/data/deskbar/menu/Applications/Randomizer"
app_check libr5security.so

app_package "Randomizer by Sergey S. Kazenyuk, Humdinger, Janus and HaikuArchives, enhanced
for R5 Operating System. The program is written again for R5 (MIT). The name,
the idea and the icon are those of Randomizer (MIT).
Randomizer: $RANDOMIZER_URL
  sha256 $RANDOMIZER_SHA256
R5's program and the build script: randomizer in
https://github.com/r5-operating-system/r5-apps" <<TEXT
summary			"Makes passwords, enhanced for R5"
description		"Randomizer makes a password that nobody can guess. You can:
- Choose how long it is, and what is in it
- See how strong it is
- Copy it, without it staying in ClipUp

This version is enhanced for R5 Operating System."
copyrights {
	"2005-2009 Sergey S. Kazenyuk"
	"2018-2020 Humdinger, Janus"
	"2021 HaikuArchives Team"
	"2026 R5 Operating System Contributors"
}
urls {
	"https://github.com/HaikuArchives/Randomizer"
}
provides {
	randomizer = $VER
	app:Randomizer = $VER
}
TEXT
