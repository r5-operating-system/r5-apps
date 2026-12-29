#!/bin/sh
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Host test of Postan's calls to a server, with the real BHttpRequest and
# BJson and a made-up server on 127.0.0.1. No server of anybody is contacted.
# R5OS is a checkout of r5os, HAIKU the Haiku tree of the last build (read
# only).
#
#   postan/tests/test-net.sh
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
root=${R5OS:?set R5OS to a checkout of r5os}
haiku=${HAIKU:-$HOME/r5os/haiku}
out=$(mktemp -d)
server=
demo=
trap '[ -z "$server" ] || kill "$server" "$demo"; rm -rf "$out"' EXIT
copy() { tr -d '\r' < "$1" > "$out/$(basename "$1")"; }
for name in Checks PostText Model Net Client; do
	copy "$here/src/$name.cpp"
	copy "$here/src/$name.h"
done
for file in "$here/tests/net_test.cpp" "$here/tests/fake_server.py" \
	"$here/tests/demo_server.py" \
	"$root/distro/online/OnlineAccounts.h" "$root/distro/security/SecureBuffer.cpp" \
	"$root/distro/security/Random.cpp" "$haiku/src/kits/shared/JsonTextWriter.cpp" \
	"$haiku/headers/private/interface/utf8_functions.h"; do
	copy "$file"
done
mkdir "$out/monocypher"
tr -d '\r' < "$root/distro/security/monocypher/monocypher.h" > "$out/monocypher/monocypher.h"
cp "$out/monocypher/monocypher.h" "$out/"
tr -d '\r' < "$root/distro/security/monocypher/monocypher.c" > "$out/monocypher.cpp"
# shellcheck source=/dev/null
. "$root/scripts/net-host/build.sh"
net_host_build "$out/net_test" "$out"/*.cpp

export NET_HOST_HOME="$out" NET_HOST_LOG="$out/log"
: > "$NET_HOST_LOG"
python3 -I "$out/fake_server.py" "$NET_HOST_LOG" > "$out/port" &
server=$!
python3 -I "$out/demo_server.py" --plain > "$out/demo_port" 2> "$out/demo_log" &
demo=$!
while [ ! -s "$out/port" ] || [ ! -s "$out/demo_port" ]; do sleep 0.1; done
timeout 60 "$out/net_test" "$(cat "$out/demo_port")" demo
timeout 120 "$out/net_test" "$(cat "$out/port")"
