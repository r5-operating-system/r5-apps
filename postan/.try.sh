#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Build Postan, a Mastodon client for R5: the program in src/ and the words of
# Mastodon in words/, which are files of their own with their own licence
# (AGPL-3.0-or-later). Licences: docs/LICENSING.md, "Postan" and "The words of
# Mastodon".
#
# Run in WSL with R5OS set (scripts/r5os.sh), after a Haiku build that has
# r5_online_get_server_token() in libr5online (it links the built libraries).
# Output: packages/x86_64/postan-<ver>-<rev>-x86_64.hpkg
# Publishing follows r5os:distro/packages/README.md and needs the owner's OK.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
NAME=postan
FOLDER=Postan
VER=1.0
REV=1
WORDS=${WORDS:-$HERE/words}
LICENSES=("MIT" "GNU Affero GPL v3 or later")
# The first R5 build whose libr5online has BServerSignInRequest.
HAIKU_REQUIRES='haiku >= r1~beta6_r5_10128'
# shellcheck source=scripts/build-app.sh
. "$HERE/../scripts/build-app.sh"

[[ -f "$WORDS/en.words" ]] \
	|| { echo "ERROR: the words of Mastodon are not in $WORDS" >&2; exit 1; }
grep -q '^BServerSignInRequest\|class BServerSignInRequest' "$R5OS/distro/online/OnlineAccounts.h" \
	|| { echo "ERROR: this r5os has no BServerSignInRequest yet" >&2; exit 1; }

app_start
app_compile
app_program Postan Postan x-vnd.R5-Postan . \
	"-L/home/nickr/r5os/postan/o -Wl,-rpath-link,/home/nickr/r5os/postan/o -lr5online -lr5security -lnetservices -lbnetapi -lnetwork -ltranslation -ltracker" \
	Checks Client ComposeView ComposeWindow Courier Icons MainWindow Model Net \
	Pictures PostList PostText PostanApp PostanSettings ReportWindow Settings \
	SignInWindow TextBlock WindowParts Words
ln -s ../../../../apps/Postan/Postan \
	"$STAGE/data/deskbar/menu/Applications/Postan"
app_check libr5online.so libr5security.so libbnetapi.so libnetwork.so \
	libtranslation.so libtracker.so

# After app_check: these are no programs.
mkdir -p "$BIN/words" "$STAGE/data/licenses"
app_copy "$BIN/words" "$WORDS"/*.words
app_copy "$STAGE/data/licenses" "/mnt/c/Users/nickr/Projects/r5-apps-postan-words/LICENSES/AGPL-3.0-or-later.txt"
mv "$STAGE/data/licenses/AGPL-3.0-or-later.txt" \
	"$STAGE/data/licenses/GNU Affero GPL v3 or later"

app_package "Postan, made for R5 Operating System. The program is R5's (MIT). Its icons are
Haiku's and R5's (MIT).

The files in apps/Postan/words have texts of the website of Mastodon 5.0.4, in
93 languages: AGPL-3.0-or-later, copyright 2016-2026 Eugen Rochko and the
contributors and translators of Mastodon. They are the form in which they are
changed. Their source: https://github.com/mastodon/mastodon, tag v5.0.4,
app/javascript/mastodon/locales

The program, the script that wrote the words, and the build script: postan in
https://github.com/r5-operating-system/r5-apps" <<TEXT
summary			"Read and write on Mastodon"
description		"Postan is a Mastodon client that looks like R5. You can:
- Read your timelines, lists and hashtags in one window
- Open a conversation or a person beside them
- Write, with pictures, and reply, boost and like
- Use more than one account
- Get a notification when somebody answers

You sign in at your own server, in your browser. Postan never sees your
password.

Postan is not made by Mastodon."
copyrights {
	"2026 R5 Operating System Contributors"
	"2006-2011 Haiku, Inc."
	"2016-2026 Eugen Rochko and the contributors and translators of Mastodon"
}
urls {
	"https://github.com/r5-operating-system/r5-apps"
}
provides {
	postan = $VER
	app:Postan = $VER
}
TEXT
