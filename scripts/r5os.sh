#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Sourced by the build and test scripts of the apps. They use headers and
# source files of R5 itself, which are not copied into this repository.
#
# Set R5OS to a checkout of https://github.com/r5-operating-system/r5os:
#
#   R5OS=~/src/r5os abook/build-abook.sh
#
# After this, R5OS is that folder and R5APPS the folder of this repository.
# Both are read-only: a script that sets one of them stops.
# In the documentation, r5os:<path> is a file in that checkout.
R5APPS="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ -z "${R5OS:-}" ]]; then
	echo "ERROR: set R5OS to a checkout of https://github.com/r5-operating-system/r5os" >&2
	exit 1
fi
if [[ ! -d "$R5OS" ]]; then
	echo "ERROR: R5OS is $R5OS, and there is no such folder" >&2
	exit 1
fi
R5OS="$(cd "$R5OS" && pwd)"
for r5os_path in distro/apps/doubles distro/apps/sendan distro/game/lib distro/icons \
		distro/storage distro/third_party/pugixml distro/ui scripts/r5-packages.sh; do
	[[ -e "$R5OS/$r5os_path" ]] || {
		echo "ERROR: $R5OS/$r5os_path is missing; R5OS has to be a checkout of r5os that has distro and scripts" >&2
		exit 1
	}
done
unset r5os_path
readonly R5OS R5APPS
