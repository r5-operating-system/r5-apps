<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# The words of Mastodon

Postan calls things what Mastodon's own website calls them, in every language that Mastodon has. The files `*.words` hold those texts.

They are Mastodon's, under AGPL-3.0-or-later (`LICENSES/AGPL-3.0-or-later.txt`), and stay files of their own. Do not copy a text from them into the code or into `locales/` of an app: those are MIT. `docs/LICENSING.md`, "The words of Mastodon", has the report.

`postan/generate-words.py` writes them from the source of Mastodon 5.0.4. Do not edit them by hand. A better translation goes to Mastodon.

A line is a name, a tab and the text. `%name%` is a value. In `{0, plural, ...}`, `#` is the number, as `BStringFormat` reads it. A text that a language does not have is not in its file; Postan then shows the English one.
