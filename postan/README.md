<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# Postan

A Mastodon client for R5 Operating System. The design, with pictures, is in r5os: `docs/design/mastodon-mockup`.

| File | What it is |
|---|---|
| `src/PostanApp.cpp` | the program: starts, opens the window, About |
| `src/MainWindow.cpp` | the window: the places, the timeline, the side, the menus, looking for new posts |
| `src/PostList.cpp` | draws the posts, the people and the notifications |
| `src/ComposeView.cpp`, `src/ComposeWindow.cpp` | writing: a window, and the bar under a conversation |
| `src/SignInWindow.cpp`, `src/ReportWindow.cpp`, `src/PostanSettings.cpp` | the other windows |
| `src/Client.cpp` | what Postan asks a server |
| `src/Net.cpp` | one call to a server, with its limits |
| `src/Model.cpp`, `src/PostText.cpp`, `src/Checks.cpp` | read an answer: posts, people, text; every size, count and depth has a limit |
| `src/Pictures.cpp` | fetches and scales pictures |
| `src/Courier.cpp` | threads for what waits; the answer comes back to the window |
| `src/Words.cpp` | reads the words of Mastodon from `words/` |
| `words/` | the words of Mastodon's website in 93 languages, with their own licence |
| `locales/` | the translations of Postan's own texts |
| `tests/` | `test-model.sh` reads made-up answers; `test-net.sh` talks to `fake_server.py` and `demo_server.py` on this computer |
| `tests/demo_server.py` | a made-up server to look at Postan in QEMU, without an account; it says what to do |
| `build-postan.sh` | builds the package, in WSL, after a Haiku build |

`../common` has the parts that it shares with other apps.

## How it works

- You sign in at your own server, in your browser. The account goes in Online accounts, the token in the key store. The token goes to that server only, also when an answer sends Postan somewhere else.
- A post is sent with a key of its own, so that a second try does not place it twice. What you wrote stays until the server has it.
- With an open connection new posts come at once. A server that sends that connection to another address gets asked once a minute instead, because the token does not go there.
- Links open in the browser, and only `http` and `https` ones. Pictures open there too; video and sound open in MediaPlayer.

## Not in this version

Making polls, scheduled posts, changing lists, accepting a follow request, custom emoji as pictures, and text from right to left.

## Licence

The program is MIT (`../LICENSE`). The files in `words/` are AGPL-3.0-or-later and are read while Postan runs. The full reports are in `docs/LICENSING.md`, "Postan" and "The words of Mastodon".
