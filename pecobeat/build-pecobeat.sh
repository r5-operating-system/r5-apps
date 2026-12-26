#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Build PecoBeat for R5: the program in src/, with Haiku's own icons for Open
# and Save (haiku:src/apps/showimage/ToolBarIcons.cpp).
# What is different and why: README.md beside this script. Licences:
# docs/LICENSING.md, "PecoBeat".
#
# Run in WSL with R5OS set (scripts/r5os.sh), after a Haiku build that has R5's
# libraries (it links the built ones).
# Output: packages/x86_64/pecobeat-<ver>-<rev>-x86_64.hpkg. Publishing follows
# r5os:distro/packages/README.md and needs the owner's OK.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=pecobeat/pecobeat.ref
. <(tr -d '\r' < "$HERE/pecobeat.ref")
NAME=pecobeat
FOLDER=PecoBeat
VER=$PECOBEAT_VERSION.r5.1
REV=1
# shellcheck source=scripts/build-app.sh
. "$HERE/../scripts/build-app.sh"

app_start
ICONS="$HAIKU/src/apps/showimage/ToolBarIcons.cpp"
{
	sed -n '1,/\*\//p' "$ICONS"
	echo '#include <SupportDefs.h>'
	for icon in kDocumentOpen kDocumentSave; do
		sed -n "/^static const uint8 $icon\[\]/,/^};/p" "$ICONS"
	done
} | tr -d '\r' > "$WORK/src/HaikuIcons.h"
[[ "$(grep -c '^};' "$WORK/src/HaikuIcons.h")" == 2 ]] \
	|| { echo "ERROR: Haiku's icons for Open and Save are not in $ICONS" >&2; exit 1; }
app_compile
app_program PecoBeat PecoBeat x-vnd.pecora-pecobeat . "-lmedia -ltracker -lr5storage" \
	PecoBeatApp BeatWindow BeatViews Beat DrumSynth Drums SongFile
ln -s ../../../../apps/PecoBeat/PecoBeat \
	"$STAGE/data/deskbar/menu/Applications/PecoBeat"
app_check libmedia.so libtracker.so libr5storage.so

app_package "PecoBeat by Werner Freytag, enhanced for R5 Operating System. The program, the
drums and the icon are made again for R5 (MIT). The name, the idea and the
song file are those of PecoBeat (MIT), version $PECOBEAT_VERSION: $PECOBEAT_URL
The icons for Open and Save are Haiku's (MIT), by Michele Frau and Stephan Aßmus.
R5's program and the build script: pecobeat in
https://github.com/r5-operating-system/r5-apps" <<TEXT
summary			"A drum computer, enhanced for R5"
description		"PecoBeat makes rhythms. Tap the pads, press Play, and:
- Choose from 47 drums, which PecoBeat makes itself
- Make up to 12 patterns, and put them in order for a song
- Open the songs that you made with PecoBeat before

This version is enhanced for R5 Operating System."
copyrights {
	"2001-2008 Werner Freytag"
	"2011 The Haiku Project"
	"2026 R5 Operating System Contributors"
}
urls {
	"https://github.com/HaikuArchives/PecoBeat"
}
provides {
	pecobeat = $VER
	app:PecoBeat = $VER
}
TEXT
