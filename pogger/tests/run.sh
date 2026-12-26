#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# What Pogger reads in a feed (FeedParser.cpp), on the build computer, with
# AddressSanitizer and UBSan. The text of an article comes from Sendan's
# HtmlToText.cpp; its test is in r5os:distro/apps/sendan/tests.
# Run in WSL with R5OS set (scripts/r5os.sh). The last line is
# "feed_parser_test: ok" when all passed.
set -eu
# Before the cd: R5OS may be a relative path.
# shellcheck source=scripts/r5os.sh
. "$(dirname "$0")/../../scripts/r5os.sh"
cd "$(dirname "$0")/.."
out="$(mktemp)"
trap 'rm -f "$out"' EXIT
g++ -std=c++17 -fsanitize=address,undefined -fno-sanitize-recover=all \
	-fno-omit-frame-pointer -g -O1 -Wall -Wextra -I src \
	-I "$R5OS/distro/third_party/pugixml" tests/feed_parser_test.cpp -o "$out"
"$out"
