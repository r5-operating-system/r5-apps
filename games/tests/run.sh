#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# The rules of the games on the build computer, with AddressSanitizer and
# UBSan. Run in WSL. The last lines are "games_test: ok" and
# "towerup_test: ok" when all passed, after "towerup_sound_test: ok".
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
FLAGS=(-std=c++17 -fsanitize=address,undefined -fno-sanitize-recover=all
	-fno-omit-frame-pointer -g -O1 -Wall -Wextra)
g++ "${FLAGS[@]}" -I common tests/games_test.cpp -o "$out/games" &
games=$!
g++ "${FLAGS[@]}" tests/towerup_test.cpp towerup/{DemoTower,People,Preferences,World,WorldPets,WorldPlay,WorldWork}.cpp \
	-o "$out/towerup" &
towerup=$!
g++ "${FLAGS[@]}" tests/towerup_sound_test.cpp \
	towerup/{Atmosphere,Canvas,Chase,DemoTower,Mixer,People,Scene,Shelf,World,WorldPets,WorldPlay,WorldWork}.cpp \
	-lpthread -o "$out/sound"
wait "$games"
wait "$towerup"
# From the top of the repository, as host-tests.py of r5os runs them
cd ..
"$out/sound"
"$out/games"
# its parts beside each other
parts=()
for part in works remodel finds pets building height life trips keeping random undo staff shorter names cars station cellar lifts rooms income moving debt steps customers older vip dangers damaged play stories title settings grip chosen; do
	"$out/towerup" "$part" > "$out/$part.txt" &
	parts+=("$!")
done
for id in "${parts[@]}"; do
	wait "$id" || { cat "$out"/*.txt; exit 1; }
done
echo "towerup_test: ok"
