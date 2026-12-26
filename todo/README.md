<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# R5 ToDo

What you have to do, with today first. The program is R5's own. The idea is that of [HaikuToDo](https://github.com/AdrianArroyoCalle/haiku-todo) by Adrián Arroyo Calle, whose tasks it takes over.

| File | What it is |
|---|---|
| `todo.ref` | the version, and the commit of HaikuToDo whose files it can read |
| `src/Tasks.cpp` | where a task is shown, in which order, and when it is told; plain C++ |
| `src/Store.cpp` | the file with the tasks, and the tasks of HaikuToDo |
| `src/ToDoWindow.cpp`, `src/ToDoApp.cpp` | the window and the program |
| `src/SideWindows.cpp` | the windows for another day, and for a list |
| `src/ToDoDeskbar.cpp` | the item in the Deskbar that looks at the clock |
| `tests/run.sh` | tests `Tasks.cpp` on the build computer |
| `locales/` | the translations |
| `build-todo.sh` | builds the package, in WSL, after a Haiku build. It uses `DateTimeView` of Sendan (`r5os:distro/apps/sendan`) |

`../common` has the parts that it shares with other apps.

## The tasks

They are in `R5 ToDo/tasks` in the settings folder: a flattened `BMessage` with a message for each list and each task. It is saved a second after a change, and when the window closes. A file that cannot be read is kept as `tasks.damaged`.

When that file is not there yet, the tasks and categories of HaikuToDo are read from `HaikuToDo` in the settings folder. Those files stay as they are. The tasks that HaikuToDo kept with Google or in a database are not read.

## On time

R5 ToDo does not have to stay open. When a task waits for its time, a small item is in the Deskbar. It looks at the clock four times a minute, and starts R5 ToDo with `--tell` when a task is due. R5 ToDo sends the notification and quits, unless its window is open. A task with a day and no time is told at 9 in the morning. What came due while the computer was off is told after the next start.

## Licence

The files in this folder are MIT (`../LICENSE`). HaikuToDo is MIT too; nothing of it is in the package. The full report is in `docs/LICENSING.md`, "R5 ToDo".
