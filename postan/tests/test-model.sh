#!/bin/sh
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Host test of what Postan reads from a server, with the real BJson. R5OS is
# a checkout of r5os, HAIKU the Haiku tree of the last build (read only).
#
#   postan/tests/test-model.sh
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
root=${R5OS:?set R5OS to a checkout of r5os}
haiku=${HAIKU:-$HOME/r5os/haiku}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for file in "$here"/src/Checks.* "$here"/src/PostText.* "$here"/src/Model.* \
	"$here/tests/model_test.cpp"; do
	tr -d '\r' < "$file" > "$out/$(basename "$file")"
done
# shellcheck source=/dev/null
. "$root/scripts/net-host/build.sh"
net_host_build "$out/model_test" "$out"/*.cpp
timeout 120 "$out/model_test"
