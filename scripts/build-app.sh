#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Sourced by the build script of an app. The steps that are the same for every
# app that is written for R5: compile, link, translate, check and package.
# clipup, pecobeat, randomizer and todo use it.
#
# The script of the app sets, before it sources this file:
#   HERE     the folder of the app
#   NAME     the name of the package
#   FOLDER   the folder in /boot/system/apps
#   VER, REV the version of the package
#   LICENSES the licences of the package, when it has more than "MIT"
# and calls app_start, app_compile, app_program, app_check and app_package.
set -euo pipefail

# shellcheck source=scripts/r5os.sh
. "$HERE/../scripts/r5os.sh"
HAIKU=${HAIKU:-$HOME/r5os/haiku}
SRCROOT=${SRCROOT:-$HOME/r5os/$NAME-build}
OUT_DIR=${OUT_DIR:-$R5APPS/packages/x86_64}
# The first R5 build whose libr5ui has BAboutPanel::SetVersionNote().
HAIKU_REQUIRES=${HAIKU_REQUIRES:-'haiku >= r1~beta6_r5_10121'}

GEN="$HAIKU/generated.x86_64"
CROSS="$GEN/cross-tools-x86_64"
CXX="$CROSS/bin/x86_64-unknown-haiku-g++"
AR="$CROSS/bin/x86_64-unknown-haiku-ar"
STRIP="$CROSS/bin/x86_64-unknown-haiku-strip"
READELF="$CROSS/bin/x86_64-unknown-haiku-readelf"
TOOLS="$GEN/objects/linux/x86_64/release/tools"
PKG="$TOOLS/package/package"
RC="$TOOLS/rc/rc"
XRES="$TOOLS/xres"
MIMESET="$TOOLS/mimeset"
COLLECT="$TOOLS/locale/collectcatkeys"
LINK="$TOOLS/locale/linkcatkeys"
MIMEDB="$GEN/objects/common/data/mime_db/mime_db"
REL="$GEN/objects/haiku/x86_64/release"
export LD_LIBRARY_PATH="$GEN/objects/linux/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

WORK="$SRCROOT/work"
STAGE="$SRCROOT/pkg"
BIN="$STAGE/apps/$FOLDER"
OUT="$OUT_DIR/$NAME-$VER-$REV-x86_64.hpkg"

# app_copy <folder> <files>: without the line ends of Windows
app_copy() {
	local target="$1" file
	shift
	for file in "$@"; do
		tr -d '\r' < "$file" > "$target/$(basename "$file")"
	done
}

# app_start: checks the tools, and copies the sources.
app_start() {
	local file
	for file in "$CXX" "$AR" "$STRIP" "$READELF" "$PKG" "$RC" "$XRES" \
			"$MIMESET" "$COLLECT" "$LINK" \
			"$REL/preferences/r5ui/libr5ui.so" \
			"$REL/preferences/r5icons/libr5icons.so" \
			"$REL/kits/locale/liblocalestub.a" "$REL/kits/shared/libshared.a"; do
		[[ -e "$file" ]] || { echo "ERROR: missing $file (build the Haiku tree first)" >&2; exit 1; }
	done
	mkdir -p "$SRCROOT" "$OUT_DIR"
	rm -rf "$WORK" "$STAGE"
	mkdir -p "$WORK/src" "$WORK/r5" "$WORK/obj" "$BIN" \
		"$STAGE/data/deskbar/menu/Applications" \
		"$STAGE/documentation/packages/$NAME"
	app_copy "$WORK/src" "$R5APPS"/common/src/* "$HERE"/src/*
	# Copies of the public headers, so that no path of this computer is in the
	# program.
	app_copy "$WORK/r5" "$R5OS"/distro/ui/*.h "$R5OS"/distro/icons/*.h \
		"$R5OS"/distro/security/*.h "$R5OS"/distro/storage/*.h \
		"$R5OS"/distro/online/OnlineAccounts.h
}

# app_compile <shared sources>: every source; those that more than one program
# of the app uses go in a library, from which the linker takes what it needs.
app_compile() {
	CXXFLAGS=(--sysroot="$CROSS/sysroot" -std=c++17 -O2 -Wall -Wextra -Werror
		-Wno-multichar -Wno-unused-parameter
		-DAPP_VERSION="\"$VER\"" -I"$WORK/src" -I"$WORK/r5"
		-I"$HAIKU/headers/private/app"
		-I"$HAIKU/headers/private/interface" -I"$HAIKU/headers/private/shared"
		-I"$HAIKU/headers/private/netservices"
		-ffile-prefix-map="$WORK/=" -ffile-prefix-map="$HAIKU/=")
	export CXX WORK
	printf '%s\n' "$WORK"/src/*.cpp \
		| xargs -P "$(nproc)" -I{} bash -c \
			'"$CXX" "${@:2}" -c -o "$WORK/obj/$(basename "$1" .cpp).o" "$1"' _ {} "${CXXFLAGS[@]}"
	APP_SHARED=(AppParts TrayItem "$@")
	local objects=("${APP_SHARED[@]/#/$WORK/obj/}")
	"$AR" rcs "$WORK/obj/libparts.a" "${objects[@]/%/.o}"
	LIBDIRS=()
	local dir
	for dir in preferences/r5ui preferences/r5icons preferences/r5security libs/r5storage \
			libs/r5online kits/media kits/tracker kits/interface kits/locale kits/shared \
			kits/translation kits/network kits/network/libnetapi/ssl \
			kits/network/libnetservices kits \
			system/libroot; do
		LIBDIRS+=(-L"$REL/$dir" -Wl,-rpath-link,"$REL/$dir")
	done
}

# app_program <file> <rdef> <signature> <locales> <libraries> <sources>
# <locales> is a folder in locales/ of the app, or . for that folder itself.
# _APP_: Deskbar and Tracker load a program as an add-on, as with every program
# that Haiku builds.
app_program() {
	local file="$1" rdef="$2" signature="$3" locales="$4" libs="$5"
	shift 5
	local objects=("${@/#/$WORK/obj/}") sources=("${@/#/$WORK/src/}") keys language name
	# shellcheck disable=SC2086
	"$CXX" --sysroot="$CROSS/sysroot" -Wl,--no-undefined -Wl,-soname=_APP_ \
		-Wl,--as-needed "${LIBDIRS[@]}" -o "$BIN/$file" "${objects[@]/%/.o}" \
		"$WORK/obj/libparts.a" $libs -lr5ui -lr5icons -llocalestub -lshared -lbe
	"$STRIP" "$BIN/$file"
	"$RC" -o "$WORK/$file.rsrc" "$WORK/src/$rdef.rdef" "$WORK/src"/*.icons.rdef
	"$XRES" -o "$BIN/$file" "$WORK/$file.rsrc"
	"$MIMESET" --mimedb "$MIMEDB" -f "$BIN/$file"

	# The texts of the parts that every app has are translated in common/.
	mkdir -p "$WORK/tsv/$file" "$WORK/no-locales" \
		"$STAGE/data/locale/catalogs/$signature"
	for name in "${APP_SHARED[@]}"; do
		if [[ "$name" != TrayItem ]]; then sources+=("$WORK/src/$name"); fi
	done
	for keys in "$HERE/locales/$locales"/*.tsv; do
		name="$(basename "$keys")"
		cat "$keys" "$R5APPS/common/locales/$name" > "$WORK/tsv/$file/$name"
	done
	# -P: collectcatkeys does not read past the line marks of a preprocessor
	"$CXX" "${CXXFLAGS[@]}" -DB_COLLECTING_CATKEYS -E -P \
		"${sources[@]/%/.cpp}" > "$WORK/$file.pre"
	"$COLLECT" -s "$signature" -w -o "$WORK/$file.en.catkeys" "$WORK/$file.pre"
	python3 -I "$R5APPS/scripts/make-catalogs.py" "$WORK/$file.en.catkeys" \
		"$WORK/no-locales" "$WORK/tsv/$file" "$WORK/catkeys/$file"
	for keys in "$WORK/catkeys/$file"/*.catkeys; do
		language="$(basename "$keys" .catkeys)"
		"$LINK" "$keys" -l "$language" -s "$signature" \
			-o "$STAGE/data/locale/catalogs/$signature/$language.catalog"
	done
}

# app_check <libraries>: what may not be in a program. The libraries are those
# besides libbe, libroot, libr5ui and libr5icons.
app_check() {
	local file lib needed
	for file in "$BIN"/*; do
		if grep -qaF -e /boot/home -e "$HOME/" -e "$WORK" "$file"; then
			echo "ERROR: a fixed home folder or a path of the build computer is in $file" >&2
			exit 1
		fi
		needed="$("$READELF" -d "$file" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p')"
		for lib in $needed; do
			case " libbe.so libroot.so libr5ui.so libr5icons.so $* " in
				*" $lib "*) ;;
				*) [[ "$lib" == libstdc++.so.* || "$lib" == libgcc_s.so.* ]] \
					|| { echo "ERROR: unexpected library $lib in $file" >&2; exit 1; } ;;
			esac
		done
	done
}

# app_exports <file> <class>: what Deskbar looks up in the program.
app_exports() {
	local symbols name
	symbols="$("$READELF" --dyn-syms -W "$BIN/$1")"
	for name in instantiate_deskbar_item "_ZN${#2}${2}11InstantiateEP8BMessage"; do
		grep -q " GLOBAL .* $name\$" <<< "$symbols" \
			|| { echo "ERROR: $name is not exported by $1" >&2; exit 1; }
	done
}

# app_package <source text>: the text for SOURCE.txt; the package information,
# without the lines that are the same for every app, comes from standard input.
app_package() {
	printf '%s\n' "$1" > "$STAGE/documentation/packages/$NAME/SOURCE.txt"
	{
		cat <<TEXT
name			$NAME
version			$VER-$REV
architecture		x86_64
packager		"R5 Operating System Contributors"
vendor			"R5 Operating System"
licenses {
$(printf '\t"%s"\n' "${LICENSES[@]:-MIT}")
}
requires {
	$HAIKU_REQUIRES
}
TEXT
		cat
	} > "$STAGE/.PackageInfo"
	rm -f "$OUT"
	"$PKG" create -C "$STAGE" "$OUT"
	"$PKG" list "$OUT"
	echo "created $OUT"
	sha256sum "$OUT"
}
