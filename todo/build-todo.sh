#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
#
# Build R5 ToDo: the program and its Deskbar part in src/, with the calendar of
# Sendan (r5os:distro/apps/sendan/DateTimeView.cpp).
# What it does and why: README.md beside this script. Licences:
# docs/LICENSING.md, "R5 ToDo".
#
# Run in WSL with R5OS set (scripts/r5os.sh), after a Haiku build that has R5's
# libraries (it links the built ones).
# Output: packages/x86_64/r5todo-<ver>-<rev>-x86_64.hpkg. Publishing follows
# r5os:distro/packages/README.md and needs the owner's OK.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=todo/todo.ref
. <(tr -d '\r' < "$HERE/todo.ref")
NAME=r5todo
FOLDER="R5 ToDo"
VER=$TODO_VERSION
REV=1
# shellcheck source=scripts/build-app.sh
. "$HERE/../scripts/build-app.sh"

app_start
app_copy "$WORK/src" "$R5OS"/distro/apps/sendan/DateTimeView.{cpp,h}
app_compile Store Tasks
app_program "R5 ToDo" ToDo x-vnd.R5-ToDo app "" \
	ToDoApp ToDoWindow SideWindows DateTimeView
app_program todo_deskbar ToDoDeskbar x-vnd.R5-ToDo-deskbar deskbar "" \
	ToDoDeskbar
app_exports todo_deskbar ToDoDeskbarItem
ln -s "../../../../apps/R5 ToDo/R5 ToDo" \
	"$STAGE/data/deskbar/menu/Applications/R5 ToDo"
app_check

app_package "R5 ToDo is made for R5 Operating System (MIT). The idea is that of HaikuToDo by
Adrián Arroyo Calle (MIT), whose tasks it takes over: $HAIKUTODO_URL
The program and the build script: todo in
https://github.com/r5-operating-system/r5-apps" <<TEXT
summary			"What you have to do, today first"
description		"R5 ToDo shows what you have to do today first. You can:
- Give a task a day, a time and a note
- Hear it on time, from the Deskbar
- Make lists with a color
- Search in everything

The tasks of HaikuToDo are taken over the first time."
copyrights {
	"2026 R5 Operating System Contributors"
}
urls {
	"https://github.com/r5-operating-system/r5-apps"
}
provides {
	r5todo = $VER
	"app:R5_ToDo" = $VER
}
TEXT
