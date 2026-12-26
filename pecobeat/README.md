<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# PecoBeat for R5

PecoBeat by Werner Freytag, enhanced for R5 Operating System. The program is written again: no code, picture or song of PecoBeat 1.0 is in it. The name, the idea and the song file come from PecoBeat.

| File | What it is |
|---|---|
| `pecobeat.ref` | where PecoBeat is, and the HaikuPorts package that this one takes the place of |
| `src/Beat.cpp` | a song: instruments, patterns and their order; plain C++ |
| `src/DrumSynth.cpp` | calculates the 47 drums and plays the song; plain C++ |
| `src/Drums.cpp` | the names of the drums |
| `src/SongFile.cpp` | reads and writes a song |
| `src/BeatViews.cpp` | the pads, and the squares of the patterns and the song |
| `src/BeatWindow.cpp`, `src/PecoBeatApp.cpp` | the window and the program |
| `tests/run.sh` | tests `Beat.cpp` and `DrumSynth.cpp` on the build computer |
| `locales/` | the translations |
| `build-pecobeat.sh` | builds the package, in WSL, after a Haiku build. It takes the icons for Open and Save from the Haiku source |

`../common` has the parts that it shares with other apps.

## What is different

- Everything is in one window. It was three.
- PecoBeat makes the sound itself. Version 1.0 needed a second program that plays MIDI, and a set of instruments. `kSounds` in `DrumSynth.cpp` says how each drum sounds.
- The time comes from the sound card, not from messages between threads, so the rhythm is even when the computer is busy.
- A pattern can have one to four bars; it always had four.
- You can undo what you change in the drums, the patterns and the song.

## The song file

A flattened `BMessage`, the same as in version 1.0: `speed`, `velocity`, `playlist` and twelve `part`s with a `row` for each instrument. New is `bars`, twelve numbers, which 1.0 does not read. A pattern without it has four bars.

A pad is four ticks of a pattern. A song of 1.0 can have a note between two pads. The pad before it lights up, and the note sounds at its own time, until you turn that pad off.

## Licence

R5's files in this folder are MIT (`../LICENSE`). PecoBeat itself is MIT, by Werner Freytag. The icons for Open and Save are Haiku's, MIT. The full report is in `docs/LICENSING.md`, "PecoBeat".
