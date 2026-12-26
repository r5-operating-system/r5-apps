#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Checks the shell scripts of this repository, without a Haiku tree:
#   - bash can read them;
#   - only scripts/r5os.sh sets R5OS and R5APPS. Another script that uses one
#     of the names for something else would look in the wrong folder;
#   - every file that a script names as "$R5APPS/<path>" is there.
set -euo pipefail
cd "$(dirname "$0")/.."
failed=0

while IFS= read -r script; do
	bash -n "$script" || failed=1
	if [[ "$script" != scripts/r5os.sh && "$script" != scripts/check-scripts.sh ]]; then
		# An assignment, or a loop, read, declare or unset of the name; not a comment
		if grep -nE '^[^#]*(\b(R5OS|R5APPS)(\+?=|\[)|\b(for|read|mapfile|unset|declare|local|export|readonly)\b[^;|]*[[:space:]](R5OS|R5APPS)\b)' "$script"; then
			echo "ERROR: $script sets R5OS or R5APPS; only scripts/r5os.sh does that" >&2
			failed=1
		fi
	fi
	while IFS= read -r path; do
		[[ "$path" == packages/x86_64 || -e "$path" ]] || {
			echo "ERROR: $script needs $path, which is not in this repository" >&2
			failed=1
		}
	done < <(grep -v '^[[:space:]]*#' "$script" | grep -oE '\$R5APPS/[A-Za-z0-9_./-]+' | cut -d/ -f2-)
done < <(git ls-files '*.sh')

(( failed == 0 )) || exit 1
echo "check-scripts: ok"
