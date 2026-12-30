<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# Licensing

R5's own files are MIT (`LICENSE`). Each app also has parts, or only a name, from somebody else, under that person's licence. This page has the report about each app. The rules, and the questions a report answers, are in `r5os:docs/LICENSING.md`.

A path that starts with `r5os:` is a file in https://github.com/r5-operating-system/r5os. The reports were written there. They moved here on 26 Dec 2026 from commit `cba8ccedddb45f246ac524721250b25913291e60`, word for word, with only the paths changed.

## Reports

### Postan, report of 29 Dec 2026

1. **Project and source.** R5's own program, `postan` in this repository.
2. **Licence.** MIT. The words of Mastodon's website, which it reads from files, are AGPL-3.0-or-later: see "The words of Mastodon".
3. **Copyright holders.** R5 Operating System Contributors (2026). Haiku, Inc. (2006-2011) for some of the icons.
4. **What R5 uses.** Icons of Haiku, unchanged (MIT). No code or picture of Mastodon or of another client.
5. **Combination.** The program and the words are separate works side by side in one package. The words are not compiled in and not in a catalog.
6. **Dependencies.** libbe, libroot, libtracker, libtranslation, libbnetapi, libnetwork, `libr5ui.so`, `libr5icons.so`, `libr5online.so`, `libr5security.so`, and Haiku's static `libnetservices.a`, `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `postan`: the program and a build script.
8. **Patents, trademarks.** "Mastodon" is a trademark of Mastodon gGmbH. The package text says that Postan is not made by Mastodon.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it), the text of the AGPL (in the package), and the credits in About.

### ClipUp, report of 26 Dec 2026

1. **Project and source.** ClipUp 2.0.3, https://github.com/HaikuArchives/ClipUp, commit `3194969712796b4298c1ad4a88ef19a0c40b41f9`.
2. **Licence.** MIT, by HaikuPorts' recipe. The repository has no licence file. R5's programs, icon and translations: MIT.
3. **Copyright holders.** Werner Freytag (2001-2008). R5 Operating System Contributors (2026).
4. **What R5 uses.** The name and the signature. No code, text or picture of ClipUp is in the package.
5. **Combination.** Everything is MIT. No conflict.
6. **Dependencies.** libbe, libroot, `libr5ui.so`, `libr5icons.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `clipup`: R5's own programs and a build script.
8. **Patents, trademarks.** None known. The name ClipUp is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it) and the credit in About.

### Randomizer, report of 26 Dec 2026

1. **Project and source.** Randomizer 1.2.2, https://github.com/HaikuArchives/Randomizer, archive sha256 `e913e443ab4f1256ecf3c188ce7bc734c906b68749a2616b5ecaf92bd61d3a72` (the hash of HaikuPorts' recipe).
2. **Licence.** MIT (`LICENSE` in the archive). R5's program and translations: MIT.
3. **Copyright holders.** Sergey S. Kazenyuk (2005-2009), Humdinger and Janus (2018-2020), HaikuArchives Team (2021). R5 Operating System Contributors (2026).
4. **What R5 uses.** The name, the signature and the icon, which the build script takes from the archive. No code of the archive is in the package.
5. **Combination.** Everything is MIT. No conflict.
6. **Dependencies.** libbe, libroot, `libr5ui.so`, `libr5icons.so`, `libr5security.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `randomizer`: R5's own program and a build script. The archive is fetched by sha256, not stored in git.
8. **Patents, trademarks.** None known. The name Randomizer is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it) and the credit in About.

### PecoBeat, report of 26 Dec 2026

1. **Project and source.** PecoBeat 1.0, https://github.com/HaikuArchives/PecoBeat, commit `48b8cad73ede4669c54b7a3a9c6703863d529637`.
2. **Licence.** MIT: the README says "Released under the terms of the MIT license with permission from Werner Freytag". An older text in the repository says that all graphics, "especially the icon", need the author's consent, so its pictures, icon, manual and example songs are not used. R5's program, icon, drums and translations: MIT. The icons for Open and Save: MIT, from Haiku's `src/apps/showimage/ToolBarIcons.cpp`.
3. **Copyright holders.** Werner Freytag (2001-2008). The Haiku Project (2011), artwork by Michele Frau and Stephan Aßmus. R5 Operating System Contributors (2026).
4. **What R5 uses.** The name, the signature, the type of the song file and the names of its fields, so that old songs open. The names of the drums are those of General MIDI, in our own words. The drums are calculated; no recording is in the package.
5. **Combination.** Everything is MIT. No conflict.
6. **Dependencies.** libbe, libroot, `libr5ui.so`, `libr5icons.so`, `libr5storage.so`, `libmedia.so`, `libtracker.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `pecobeat`: R5's own program and a build script, which takes the two icons from the Haiku source.
8. **Patents, trademarks.** None known. The name PecoBeat is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it) and the credit in About.

### R5 ToDo, report of 26 Dec 2026

1. **Project and source.** R5's own program. The idea comes from HaikuToDo, https://github.com/AdrianArroyoCalle/haiku-todo, commit `2b8f6ea07e7034f4fe9564e6419587dad9f00217`.
2. **Licence.** R5 ToDo: MIT. HaikuToDo: MIT (`LICENSE` in its repository).
3. **Copyright holders.** R5 Operating System Contributors (2026). For HaikuToDo: Adrián Arroyo Calle (2014-2015).
4. **What R5 uses.** The place and the names of the attributes of the files of HaikuToDo, so that its tasks can be read. No code, text or picture of it is in the package.
5. **Combination.** Everything is MIT. No conflict.
6. **Dependencies.** libbe, libroot, `libr5ui.so`, `libr5icons.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `todo`: R5's own programs and a build script. `DateTimeView` comes from Sendan (`r5os:distro/apps/sendan`, MIT).
8. **Patents, trademarks.** None known. The program has a name and a signature of its own, so HaikuToDo can stay installed beside it. About names HaikuToDo.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it) and the credit in About.

### FilWip, report of 25 Dec 2026

The owner chose R5 versions for apps that keep their files in a fixed home folder. FilWip is one of the first four.

1. **Project and source.** FilWip 2.0.0, https://github.com/HaikuArchives/FilWip, commit `5ea70cdb5113033e889ff031f4eb0cbbed6679d7`, archive sha256 `c17ae5b6c471ba9e4968acc9e70e38ad0123c79309d346977ed2ab9a3101b645` (the hash of HaikuPorts' recipe). Package text from that recipe, haikuports commit `ae9548de5093d36d6f795ef276b6209b4d213ae3` (MIT).
2. **Licence.** "Somebody Public License" (SPL), `License.txt` in the archive. It is not a standard licence, it has no SPDX name, and it is **not a free-software licence**: money may not be asked for the program without an agreement with the author. The text defines the software as "BeConverter", another program of the same author; the source files of FilWip have a header with the same terms.
3. **What it allows.** Changed versions, when we say that it is a changed version and not the author's, and that the author is not responsible (section 2.2.1). About, the package text and `SOURCE.txt` say that. Copying for free, with the licence and with the documentation intact (section 3): both are in the package.
4. **What it forbids.** Selling it, or putting it on a medium that is sold, without an agreement with the author (2.2.2, 3.1.1). Bundling it in a free distribution without the author's permission (3.1.2). **So it must not go into the image or an installer.** It can only be a package that a person downloads by itself, for free.
5. **Copyright holders.** Ramshankar (2002-2003), and the people of HaikuArchives who are named in About. R5 Operating System Contributors (2026).
6. **What R5 uses.** The name, the icon and the manual. The program is written again and has no code of FilWip in it; those files are MIT. We still treat the package as a changed version under the SPL, because that is the careful reading.
7. **Dependencies.** libbe, libroot, `libr5ui.so`, `libr5icons.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
8. **Integration.** `filwip`: R5's own program and a build script. The archive is fetched by sha256, not stored in git.
9. **Patents, trademarks.** None known. The name FilWip is kept.
10. **What a binary release must ship.** The SPL text, the manual of 2.0.0 unchanged, the credit in About and the statement that it is changed. No source offer.
11. **Lawyer.** Not a legal review. Two weak points: whether a package repository counts as "bundling" (3.1.2), and that the licence text names another program. Asking the author would settle both; nobody has been contacted. A clean way out is another name and an icon of our own, because the program itself is MIT.

### PhotoGrabber, report of 25 Dec 2026

1. **Project and source.** PhotoGrabber 2.3.4, https://github.com/HaikuArchives/PhotoGrabber, commit `7d4ed31194dd2983ea2404f1333373a91cbec27c`, archive sha256 `fc80d5d61aa7b2dca79a1c0c547976667a186b255e7aa9fccd612026349b1a3f` (the hash of HaikuPorts' recipe).
2. **Licence.** The recipe says MIT, and so do the files of the core. Not everything in the archive is: `interface/IconView.*` is GPL-3.0-or-later, `plugins/msac` is GPL-2.0-or-later, and `plugins/bdcpPTP` comes from libptp2 and libgphoto2 without saying so. R5 uses none of it. R5's program and translations: MIT.
3. **Copyright holders.** Jan-Rixt Van Hoye (2004-2010). Haiku, Inc. for the icon. R5 Operating System Contributors (2026).
4. **What R5 uses.** The name and the signature. No code, text or picture of the archive is in the package. `Ptp.cpp` is written from the protocol itself (PIMA 15740, ISO 15740: the containers, the operation codes and the datasets). The icon is the one of Haiku's CodyCam, which the build script takes from the Haiku source.
5. **Combination.** Everything is MIT. No conflict.
6. **Dependencies.** libbe, libroot, libdevice, libtranslation, `libr5ui.so`, `libr5icons.so`, `libr5storage.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library. libexif and libiconv are no longer needed.
7. **Integration.** `photograbber`: R5's own program and a build script.
8. **Patents, trademarks.** None known. The name PhotoGrabber is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it) and the credit in About.

### A-Book, report of 25 Dec 2026

1. **Project and source.** A-Book 1.1, https://github.com/HaikuArchives/A-Book, commit `b52be13bbf3f236fd10c5053b8ecf11c8211ce7e`, archive sha256 `fa2ee3f6a7fe08f8a67c3d9ce0574e54def68d0bbc7e9950c4826bd50f4dd46a` (the hash of HaikuPorts' recipe).
2. **Licence.** The MIT text is at the top of the source files; there is no separate licence file. R5's programs and translations: MIT.
3. **Copyright holders.** Maurice Michalski (2002). Haiku, Inc. for the icon. R5 Operating System Contributors (2026).
4. **What R5 uses.** The name, the signature and the names of the fields in the two files, so that appointments stay. No code, text or picture of the archive is in the package. The icon is the one of Haiku's Clock, which the build script takes from the Haiku source.
5. **Combination.** Everything is MIT. No conflict.
6. **Dependencies.** libbe, libroot, `libr5ui.so`, `libr5icons.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `abook`: R5's own programs and a build script.
8. **Patents, trademarks.** None known. The name A-Book is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it) and the credit in About.

### Mr. Peeps, report of 25 Dec 2026

1. **Project and source.** Mr. Peeps! 1.2, https://github.com/HaikuArchives/MrPeeps, commit `7b136f1d5b6bc2ba4bf90d379d9376d39f37fc4e`, archive sha256 `001e1bf4ee04bb7e7e40945ae8da37f6692d3188b2bf08f52f987f90ed4641d6` (the hash of HaikuPorts' recipe).
2. **Licence.** `LICENSE` in the archive is the MIT text. `PersonIcons.h` there is under the Be Sample Code License; R5 does not use it. R5's program and translations: MIT.
3. **Copyright holders.** DarkWyrm (Jon Yoder, 2003). Haiku, Inc. (2005-2012) for the icon. R5 Operating System Contributors (2026).
4. **What R5 uses.** The name and the names of the attributes, many of which are those of Haiku's People. No code, text or picture of the archive is in the package. The icon is the one of Haiku's People, which the build script takes from the Haiku source.
5. **Combination.** Everything is MIT. No conflict.
6. **Dependencies.** libbe, libroot, libtracker, libtranslation, `libr5ui.so`, `libr5icons.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `mrpeeps`: R5's own program and a build script.
8. **Patents, trademarks.** None known. The name Mr. Peeps is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT text (Haiku has it, the package names it) and the credit in About.

### Pogger, report of 25 Dec 2026

1. **Project and source.** Pogger 0.0.1, https://github.com/JadedCtrl/Pogger, commit `eddbc45d987abe6524715a25ed56e09e8c349300`, archive sha256 `529079372b9e8363161682831bc350dacbd984d52399ec34b88168e55a93a580` (the hash of HaikuPorts' recipe). Package text after that recipe, haikuports commit `ae9548de5093d36d6f795ef276b6209b4d213ae3` (MIT).
2. **Licence.** The source files say "Distributed under the terms of the MIT license" and the README says MIT. R5's programs and translations: MIT. `HtmlToText.cpp`, from Haiku Mail by way of Sendan: Open Tracker License. pugixml: MIT.
3. **Copyright holders.** Jaidyn Levesque (2020-2022). Be Incorporated (1991-2001) for the HTML reader. Arseny Kapoulkine (2006-2025) for pugixml. R5 Operating System Contributors (2026).
4. **What R5 uses.** The name and three icons, which the build script takes from `img/icons` in the archive. The README there says that the icons of the file types are Haiku's (MIT) and that the program icon is made of two of those. The programs are written again and have no code of Pogger in them. The signatures, the file types and the names of the attributes are the same, so that feeds and articles keep working.
5. **Combination.** Everything is MIT or the Open Tracker License, which is the MIT text with a line about the name of Be. No conflict.
6. **Dependencies.** libbe, libroot, libtracker, libbnetapi, libnetwork, `libr5ui.so`, `libr5icons.so`, and Haiku's static `libnetservices.a`, `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `pogger`: R5's own programs and a build script. The archive is fetched by sha256, not stored in git.
8. **Patents, trademarks.** None known. The name Pogger is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT text and the Open Tracker License (Haiku has both, the package names them), the licence of pugixml (in the package) and the credit in About. The archive goes next to the package.

### LibreSprite, report of 25 Dec 2026

The owner chose R5 versions for apps that keep their files in a fixed home folder. LibreSprite is one of them.

1. **Project and source.** LibreSprite 1.1-dev, https://github.com/LibreSprite/LibreSprite, commit `c99d3666b17ff731824e3eccc79cf3ec48564ad5`, and six libraries that belong in its source. All archives with sha256 are in `libresprite/libresprite.ref`; they are those of HaikuPorts' recipe, haikuports commit `ae9548de5093d36d6f795ef276b6209b4d213ae3` (MIT).
2. **Licence.** GPL-2.0-only: the file headers say "version 2 as published by the Free Software Foundation", without "or later". Some parts of it (`base`, `clip`, `she`, `net`) are MIT.
3. **Copyright holders.** David Capello and the Aseprite contributors (2001-2016), the LibreSprite contributors (since 2016). R5 Operating System Contributors (2026).
4. **What R5 changes.** `patches/r5.patch` is GPL-2.0-only, because it changes GPL files. The new files `haiku_support.cpp` and `clip_haiku.cpp` are MIT.
5. **Left out: the skin "Neutral Dark".** Its folder has the text of the GPL version 3. We do not combine GPL-2.0-only with GPL-3.0, so the package has LibreSprite's classic skin instead. HaikuPorts' package does have it.
6. **Libraries in the source.** simpleini (MIT), duktape (MIT), clip, observable, undo and flic (MIT, David Capello), modp_b64 (BSD-3-Clause), qoi (MIT).
7. **Libraries it links.** libarchive (BSD), curl (curl), FreeType (FTL or GPL-2.0), giflib (MIT), libjpeg-turbo (IJG, BSD), pixman (MIT), libpng, SDL2 and SDL2_image (Zlib), tinyxml2 (Zlib), zlib. They are packages of their own.
8. **Open point.** curl uses OpenSSL 3 (Apache-2.0), which the FSF calls incompatible with GPL version 2. The program does not link OpenSSL itself, and HaikuPorts ships the same combination. Only scripts that fetch something from the internet use curl. Building without curl settles it, and takes that away.
9. **Patents, trademarks.** Aseprite is a trademark of Igara Studio. The program and the package are called LibreSprite; Aseprite is only named as a file format and in the credits.
10. **What a binary release must ship.** The GPL version 2 (Haiku has the text, the package names it), the credits in About and `CONTRIBUTORS.md`. Source: the seven archives next to the package, with `libresprite` of the same commit. `SOURCE.txt` in the package lists them.
11. **Lawyer.** Not a legal review. Point 8 is the one to ask about.

### TakeNotes, report of 25 Dec 2026

The owner chose R5 versions for apps that keep their files in a fixed home folder. TakeNotes is the fifth.

1. **Project and source.** TakeNotes 1.5, https://github.com/HaikuArchives/TakeNotes, commit `4955f6636a40caab6cb461e5d2d714a6343b012a`, archive sha256 `19e74148c479e86b8ebcb18e5a900a79d2b014e54c114d2383a254114f609b4b` (the hash of HaikuPorts' recipe, which calls it 1.0.1~git). Package text after that recipe, haikuports commit `ae9548de5093d36d6f795ef276b6209b4d213ae3` (MIT).
2. **Licence.** The headers of the source files say "Distribuited under the terms of the GPL v2 license", the README says "GPL v2", without "or later". We read that as `GPL-2.0-only`. R5's program and translations: MIT.
3. **Copyright holders.** Ilio Catallo, Stefano Celentano, Eleonora Ciceri (2009), Florian Thaler. The icons are by Meanwhile. R5 Operating System Contributors (2026).
4. **What R5 uses.** The name and the two icons, which the build script takes from `source/TakeNotes.rdef` in the archive. The program is written again and has no code of TakeNotes in it. The names of the attributes, of the file type and of the class of the desktop replicant are the same, so that old notes keep working.
5. **Combination.** The icons are data in the resources of an MIT program. We still treat the package as a whole as GPL-2.0, because that is the careful reading. Everything it links is MIT, so there is no conflict, and nothing in it is GPL-3.0.
6. **Dependencies.** libbe, libroot, libtracker, `libr5ui.so`, `libr5icons.so`, `libr5storage.so`, and Haiku's static `liblocalestub.a` and `libshared.a` (MIT). The script stops at any other library.
7. **Integration.** `takenotes`: R5's own program and a build script. The archive is fetched by sha256, not stored in git. The calendar comes from `r5os:distro/apps/sendan` (MIT).
8. **Patents, trademarks.** None known. The name TakeNotes is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The GPL version 2 (Haiku has the text, the package names it) and the credit in About. Source: the archive has to be offered next to the package, together with `takenotes` of the same commit. `SOURCE.txt` in the package says where both are.
### Seven small games, report of 26 Dec 2026

The owner chose seven games for R5's store: Snake, Rockfall, Peggy, HexVexed, Nonogram, Flood and Untangle.

1. **Projects and sources.** Simon Tatham's Portable Puzzle Collection, https://git.tartarus.org/simon/puzzles.git, commit `8291b0109dbc5d67042dea5b280dbb9905466bc1`. Peggy 0.7.5, https://codeberg.org/andimachovec/Peggy, commit `1be59ef6002ca1201bf2e1f962c669157a7616d2`. HexVexed 1.8, https://github.com/HaikuArchives/HexVexed, commit `de0ccc04fdc622d46a400c08a8c22c327c5f2dff`. smooth-snake, https://github.com/tsoding/smooth-snake, commit `c3cf4a23ce173684fd75d9903befc233fa286b5b`. asteroids, https://github.com/tsotchke/asteroids, commit `a84fa1602f905914f03351c032b99c1f19b337aa`.
2. **Licence.** MIT for all five. Peggy has no licence file; the header of each of its source files says MIT. R5's programs, translations and new icons: MIT.
3. **Copyright holders.** Simon Tatham and the others named in his `LICENCE` (2004-2024), Andi Machovec (2021), HaikuArchives (2007-2018), Alexey Kutepov (2022), Tsotchke (2024), R5 Operating System Contributors (2026).
4. **What R5 uses.** From the puzzle collection: the code that makes the puzzles, compiled in unchanged. From Peggy and HexVexed: name, signature, rules and icon. From smooth-snake and asteroids: the idea and some measures. The programs are written again.
5. **Dependencies.** libbe, libgame, libroot, `libr5ui.so`, `libr5icons.so`, `libr5game.so`, and Haiku's static `liblocalestub.a` (MIT). Vulkan is opened at run time. The script stops at any other library.
6. **Integration.** `games`: R5's programs and one build script. The puzzle collection is fetched by its commit. The two icons are in git, under the licence they came with.
7. **Names.** "Flood", "Untangle" and "Nonogram" are plain words for the puzzle. "Rockfall" was chosen because Asteroids is a trademark of Atari; the program and the package text do not use that name, except in About for the project it comes from, which is called that. One web search found no other game named Rockfall on Steam. That is not a trademark search.
8. **What a binary release must ship.** The MIT text of each source, in `data/licenses`, and the credit in About. No source offer; the archive of the puzzle collection is made beside the packages anyway.
9. **Lawyer.** Not a legal review.

### BeBattle, report of 29 Dec 2026

The owner chose BeBattle, a BeOS game of 1999, for a new version in R5's store.

1. **Project and source.** BeBattle 2.1, https://github.com/HaikuArchives/BeBattle, commit `2dc7fba2265971a963ec0d6c72cc5d5e896a41ba`.
2. **Licence.** No SPDX name (`LicenseRef-BeBattle`). `Readme.txt` of the source code says: "You can do what you want with this code", with the wish for credit when a part is used, and an optional donation. R5's program, drawings, sounds, icon and translations: MIT.
3. **Copyright holders.** Jonathan Villemure (1999-2000), R5 Operating System Contributors (2026).
4. **What R5 uses.** Name, signature and rules: the kinds of actions with their reach, rest and damage. The program is written again. The pictures and sounds of BeBattle are not used, because the text speaks only of code: R5's five fighters are other characters, drawn by the program (`BattlePictures.cpp`), and `make-sounds.py` calculates the sounds.
5. **Dependencies.** As the seven small games. The script stops at any other library.
6. **Integration.** `games/bebattle`: R5's program. Nothing is fetched at build time.
7. **Names.** The owner keeps the name. About and the package text say who made the first one, when, and that this is a new version.
8. **What a binary release must ship.** `Readme.txt` with the licence, in `data/licenses`, and the credit in About. No source offer.
9. **Lawyer.** Not a legal review.

### Abombniball, report of 29 Dec 2026

The owner chose Abombniball, a game of 2001 that was also made for BeOS, for a new version in R5's store.

1. **Project and source.** Abombniball 0.2b, from the archive that the owner gave. Its `README` says that it was made after a game of the same name on the cover disk of ST Format.
2. **Licence.** The program, levels and pictures: GPL-2.0-or-later (`LICENSE`). Its `README` says that the licence of the four tunes is not known. R5's program, levels, drawings, sounds, icon and translations: MIT.
3. **Copyright holders.** Martin Donlon (2001), for the original. R5 Operating System Contributors (2026), for this one.
4. **What R5 uses.** The name and the idea. The rules were written from the part "Playing" of the `README`. Before that, for the choice of the games, the start of `main.c` and the lines about bombs of `game.c` were read; nothing was copied from them. `make-levels.py` makes 24 levels of R5's own, `AbombPictures.cpp` draws the pictures and `make-sounds.py` calculates the sounds.
5. **Dependencies.** As the seven small games. The script stops at any other library.
6. **Integration.** `games/abombniball`: R5's program. Nothing is fetched at build time.
7. **Names.** The owner keeps the name. About and the package text say who made the first one, when, and that this is a new version. Trademark registers were not searched.
8. **What a binary release must ship.** Nothing of the original is in it, so no text of the GPL and no source offer. The credit in About.
9. **Lawyer.** Not a legal review.

### 4 Wins, report of 30 Dec 2026

The owner chose 4 Wins, a game for BeOS of 1999, for a new version in R5's store.

1. **Project and source.** 4 Wins, from the archive that the owner gave.
2. **Licence.** The original: none found in any of its texts, so nothing of it may be used. R5's program, drawings, sounds, icon and translations: MIT.
3. **Copyright holders.** Michael Pfeiffer (1999), for the original. R5 Operating System Contributors (2026), for this one.
4. **What R5 uses.** The name and the idea, four in a row on a board of 7 by 6. The rules are common knowledge. For the choice of the games, the start of its file with the computer's player (40 lines, with the maker and the year) and its menus were read. The player of R5 is an alpha-beta search, written without that file.
5. **Dependencies.** As the seven small games. The script stops at any other library.
6. **Integration.** `games/fourwins`: R5's program. Nothing is fetched at build time.
7. **Names.** The owner keeps the name. About and the package text say who made the first one, when, and that this is a new version. Trademark registers were not searched.
8. **What a binary release must ship.** Nothing of the original is in it. The credit in About.
9. **Lawyer.** Not a legal review.

### Atomic Tanks, report of 30 Dec 2026

The owner chose Atomic Tanks, a game for BeOS of 2000, for a new version in R5's store.

1. **Project and source.** AtomicTanks 0.1, from the archive that the owner gave.
2. **Licence.** The original: none found in `README.txt` or `tanks.c`, so nothing of it may be used. R5's program, drawings, sounds, icon and translations: MIT.
3. **Copyright holders.** Steve Condie (2000-2001), with pictures by Trevor Paulsen and Ricky Galati, for the original. R5 Operating System Contributors (2026), for this one.
4. **What R5 uses.** The name, the idea (tanks on hills that fire by turns, and a shop between the rounds) and the names of the weapons and shields. Read for that: `README.txt`, the texts on the screen, the tables of weapons and the bar at the top; the pictures were looked at. Not read: the parts of `tanks.c` with the flight of a shot, the ground and the damage. R5's prices, sizes, damage and flight are numbers of our own.
5. **Dependencies.** As the seven small games. The script stops at any other library.
6. **Integration.** `games/atomictanks`: R5's program. Nothing is fetched at build time.
7. **Names.** The owner keeps the name. About and the package text say who made the first one, when, and that this is a new version. There is another game with this name, Atomic Tanks by Thomas Hudson (GPL-2.0-or-later); nothing of it was used or read. Trademark registers were not searched.
8. **What a binary release must ship.** Nothing of the original is in it. The credit in About.
9. **Lawyer.** Not a legal review.

### TowerUp, report of 26 Dec 2026

The owner asked for a game about a city tower, with work of our own.

1. **Project and sources.** R5's own game. For the people in the pictures: MakeHuman, https://github.com/makehumancommunity/makehuman, commit `a8bc2d54ff0ac92e78ff71431b1023eda42bf482`: the base mesh, the skeleton with its weights, and 30 body shapes. The icon "People" is made from the one of Haiku's People; the other icons are R5's own. The two pieces of music were written for this game. No code comes from another game.
2. **Licence.** The program, the scripts, the pictures, the sounds and the program icon: MIT. MakeHuman's files: CC0-1.0, by `LICENSE.ASSETS.md` of that project, read there; the code of MakeHuman is AGPL and is not used. Haiku's icon: MIT.
3. **Copyright holders.** R5 Operating System Contributors (2026). Haiku, Inc. for the people in the icon "People".
4. **Tools.** The pictures are rendered with Blender 4.5 (GPL). Blender's licence does not cover what someone makes with it, and nothing of Blender is in the package. The letters in the pictures, those of the name too, were drawn with the font that Blender has built in; the pictures show the letters, and the font is not in the package. The scripts call Blender's Python interface; they are not in the package either.
5. **Dependencies.** libbe, libgame, libmedia, libroot, libtranslation, libtracker (the save panel), `libr5ui.so`, `libr5icons.so`, `libr5game.so`, `libr5storage.so`, and Haiku's static `liblocalestub.a` (MIT). Vulkan is opened at run time. The script stops at any other library.
6. **Integration.** `games/towerup`, built by `games/build-game.sh`. The pictures are in git as WebP. MakeHuman's files are not; `games/towerup/art/README.md` says where they come from.
7. **Names and likeness.** TowerUp belongs to the genre of tower building games. The rules of a genre are free to use; its best known games are not named in the program or in the package text, and no picture, sound, text or name was taken from them. The people do not show anyone who exists. No trademark search was done for the name TowerUp.
8. **What a binary release must ship.** The MIT text, which Haiku has. No source offer.
9. **Lawyer.** Not a legal review.

### Lights Off, report of 25 Dec 2026

The owner chose R5 versions for apps that keep their files in a fixed home folder. Lights Off is the fourth.

1. **Project and source.** Lights Off 1.1, https://github.com/HaikuArchives/LightsOff, archive `v1.1.tar.gz`, sha256 `868f3d84562d51350338a708db7466d1ac40e883ccae237b3a383a411e8365e6` (the hash of HaikuPorts' recipe). The icon: commit `e50c0bcc9b1334068e0290da9174f1aaaa0bdb63` of the same project. Package text from HaikuPorts' recipe, commit `ae9548de5093d36d6f795ef276b6209b4d213ae3` (MIT).
2. **Licence.** MIT, by its `LICENSE`. R5's program and translations: MIT.
3. **Copyright holders.** DarkWyrm (2005), Owen Pan (2018), Humdinger (icon, 2018), R5 Operating System Contributors (2026).
4. **What R5 uses.** The name, the 1050 puzzles, the three sounds, the icon and the names of the settings. The program is written again.
5. **Dependencies.** libbe, libgame, libroot, `libr5ui.so`, `libr5icons.so`, `libr5game.so`, and Haiku's static `liblocalestub.a` (MIT). Vulkan is opened at run time. The script stops at any other library.
6. **Integration.** `lightsoff`: R5's own program and a build script. The archive is fetched by sha256 for the sounds. The puzzles and the icon are in git, under the licence they came with.
7. **Origin of the puzzles, uncertain.** The manual of 1.1 says that all puzzles come from the original handheld game, Lights Out! by Tiger Electronics, and from its manual. DarkWyrm published them under MIT in 2005; whether he could is not known. One puzzle is no more than which of 25 lights are on. A collection and its order can have protection of its own in some countries.
8. **Origin of the sounds, uncertain.** `click.wav`, `fanfare.wav` and `altwin.wav` name no maker. Two of them carry the mark of the editor GoldWave. They have been in the project under MIT from the start.
9. **The owner's choice, 25 Dec 2026.** Keep the puzzles and the sounds, and replace only the 36 puzzles that were in a pack twice. If somebody objects, both can be replaced without changing the program: `Puzzles::random_puzzle()` makes puzzles of any number of moves, and the sounds are three files.
10. **Trademarks.** Lights Out! is a trademark of Tiger Electronics. R5 uses the name Lights Off and does not mention the other in the program or the package text.
11. **What a binary release must ship.** The MIT text of Lights Off, in `data/licenses`, and the credit in About. No source offer.
12. **Lawyer.** Not a legal review.

### BeMines, report of 25 Dec 2026

The owner chose R5 versions for apps that keep their files in a fixed home folder. BeMines is the second.

1. **Project and source.** BeMines 1.2.1, https://github.com/HaikuArchives/BeMines, archive `v1.2.1.tar.gz`, sha256 `d89059281f7c6ee3f7d710b366bcc01c11daaef779b4e1c0954982de41babe42` (the hash of HaikuPorts' recipe). Package text from that recipe, haikuports commit `ae9548de5093d36d6f795ef276b6209b4d213ae3` (MIT).
2. **Licence.** BeMines: MIT, by its `LICENSE`. The three sounds in `themes/Default`: CC-BY-3.0. They were added in upstream commit `ceff5344`, which names the pages they come from: `click.ogg` is "Click2" by Sebastian (soundbible.com/1705-Click2.html), `lose.ogg` is "Blast" by Mike Koenig (soundbible.com/538-Blast.html), `win.ogg` is "Ta Da" by Mike Koenig (soundbible.com/1003-Ta-Da.html). HaikuPorts' recipe names only MIT. R5's program and translations: MIT.
3. **Copyright holders.** DarkWyrm (original author), The HaikuArchives Team, and the people named in About. Justin Stressman drew the default pictures and the icon. Sebastian and Mike Koenig (sounds). R5 Operating System Contributors (2026).
4. **Dependencies.** libbe, libgame, libtranslation, libroot, `libr5ui.so`, `libr5icons.so`, `libr5game.so`, and Haiku's static `liblocalestub.a` (MIT). The script stops at any other library.
5. **Integration.** `bemines`: R5's own program and a build script. The archive is fetched by sha256, not stored in git. Taken from it: four picture sets, the sounds, the icon and the translations. The help texts and the names of the achievements are in R5's source, under the MIT licence they came with.
6. **Left out.** The picture set Gnome. Its origin is not known, and GNOME's own pictures are often GPL or CC-BY-SA.
7. **Compatibility.** The sounds are separate files, read at run time. MIT and CC-BY-3.0 combine without a question when the makers are named.
8. **Patents, trademarks.** None known. The name BeMines is kept. About says who made it and that R5 enhanced it.
9. **What a binary release must ship.** The MIT notice, the text of CC-BY-3.0 and the names of the sound makers. The texts are in the package under `data/licenses`, the names in About and in the package's description of copyrights. No source offer.
10. **Lawyer.** Not needed as far as this report can tell; this is not a legal review. The weak point is that the origin of the pictures in Be, Classic and Gray is only covered by the repository's MIT licence.

### BeShare, report of 25 Dec 2026

The owner chose R5 versions for apps that keep their files in a fixed home folder, and BeShare as the first, on 25 Dec 2026.

1. **Project and source.** BeShare 3.04 by Jeremy Friesner, `BeShare_3.04.zip` from HaikuPorts' mirror and http://web.ncf.ca/au829/BeOS/, sha256 `37b9e590d2f3f5ce1395fdb6a31e8849ce0d286a79a53908476ea70f942987a2` (the hash of HaikuPorts' recipe). Compiler flags and package text from that recipe, haikuports commit `ae9548de5093d36d6f795ef276b6209b4d213ae3` (MIT).
2. **Licence.** BeShare's own files: public domain according to HaikuPorts' recipe. The archive itself has no licence text for them, and neither has https://github.com/HaikuArchives/BeShare. `md5.cpp` and `md5.h` say public domain. MUSCLE (`source/muscle`): BSD-3-Clause, `source/muscle/LICENSE.txt`. zlib 1.2.3 (`source/muscle/zlib/zlib`): Zlib. R5's changes and new files: MIT. HaikuPorts' recipe does not name the licences of MUSCLE and zlib.
3. **Copyright holders.** Jeremy Friesner (1999-2012); extensions by Pete Goodeve, BBJimmy, Vitaliy Mikitchenko, AGMS and others, named in About. Level Control Systems (MUSCLE, 2000-2005). Jean-loup Gailly and Mark Adler (zlib, 1995-2005). R5 Operating System Contributors (2026).
4. **Dependencies.** libbe, libnetwork, libtranslation, libroot, `libr5ui.so`, `libr5icons.so`, and Haiku's static `libcolumnlistview.a` and `libshared.a` (MIT). The script stops at any other library.
5. **Integration.** `beshare`: a build script, one patch and R5's own files. The archive is fetched by sha256, not stored in git. Santa's Gift Bag (`libsanta`) is removed before the build, so its licence no longer applies. Not compiled in: the folders of MUSCLE with other licences (`delphi`, `csharp`, `java`, `regex/regex`).
6. **Compatibility.** Public domain, BSD-3-Clause, Zlib and MIT combine without a question.
7. **Patents, trademarks.** None known. The name BeShare is kept: it is the same program, on the same servers. About says who made it and that R5 enhanced it.
8. **What a binary release must ship.** The texts of MUSCLE and zlib and the MIT notice; they are in the package under `data/licenses`. No source offer. The script puts the archive beside the package anyway.
9. **Lawyer.** Not needed as far as this report can tell; this is not a legal review. The weak point is that "public domain" for BeShare's own files rests on HaikuPorts' recipe.

## Clean room

### Clean room: Red Rocks

Red Rocks (`redrocks`, MIT) plays the first Commander Keen episode with the person's own files. Version 1.0 was not written clean room. It was removed, and version 1.1.0 was written again on 25 and 26 Dec 2026, clean room, after the owner chose that.

- A reader wrote a document with facts only: the layout of the files and what the game does. It is not in this repository. Later it answered eight questions of the author in a second document of the same kind.
- The author (Claude) had that document, the owner's choices about the windows (`redrocks/docs/RED-ROCKS.md`) and R5's own MIT code. The author did not open version 1.0, a disassembled or decompiled program, the source of a Commander Keen game or of a remake, or the game's files. The first commit of the new version removes the old one unread.
- A fact that was missing was not looked up. The author's own choices are listed in `redrocks/docs/RED-ROCKS.md`.

The repository, the package and the tests have no file of the game and nothing made from one. The tests make their own files. The program needs no entry in `THIRD_PARTY_NOTICES.md`, because it has no code or data from someone else.

### The words of Mastodon, report of 29 Dec 2026

1. **Project and source.** Mastodon 5.0.4 (18 Dec 2026), https://github.com/mastodon/mastodon, tag `v5.0.4`, the folder `app/javascript/mastodon/locales`.
2. **Licence.** AGPL-3.0-or-later (`LICENSE` and the licence note in the README of Mastodon). The script that converts the files is R5's: MIT.
3. **Copyright holders.** Eugen Rochko and the contributors and translators of Mastodon (2016-2026).
4. **What R5 uses.** 155 of the 1465 texts of the website, in 93 languages: the names of buttons, places and messages. The names of the values in them are written another way. No code, picture or logo of Mastodon.
5. **Combination.** The files are data that Postan opens while it runs, one for each language. They are not compiled in, not in R5's catalogs, and Postan's own code stays MIT. The package holds both side by side, each under its own licence. Without the files Postan has no labels, so the package always has them.
6. **Dependencies.** None.
7. **Integration.** `postan/words/*.words`, written by `postan/generate-words.py`.
8. **Patents, trademarks.** "Mastodon" and its logo are trademarks of Mastodon gGmbH. The name and the icon of the app do not use them. Saying that Postan works with Mastodon is allowed by its trademark policy.
9. **What a binary release must ship.** The text of the AGPL, the credit, and the files in the form in which they are changed. The `.words` files are that form themselves; each names its origin. Next to the package: the link to this repository with the script, and to Mastodon's tag.

## Inventory

| Component | In this git tree? | License as documented | Notes |
|---|---|---|---|
| The words of Mastodon 5.0.4 | `postan/words`, data files, for the package of Postan | AGPL-3.0-or-later (Eugen Rochko and the contributors and translators of Mastodon). Report above, "The words of Mastodon" | Files of their own, never pasted into MIT code or a catalog. Not in the image |
| ClipUp 2.0.3 (name) | R5's programs and build script in `clipup`. Package `clipup-2.0.3.r5.1-1` | MIT (Werner Freytag; R5's programs). Report above, "ClipUp" | An app that a person installs, in place of HaikuPorts' clipup-2.0.3-3 |
| Randomizer 1.2.2 (name, icon) | R5's program and build script in `randomizer`; the archive is fetched by sha256, not stored in git. Package `randomizer-1.2.2.r5.1-1` | MIT (Sergey S. Kazenyuk, Humdinger, Janus, HaikuArchives Team; R5's program). Report above, "Randomizer" | An app that a person installs, in place of HaikuPorts' randomizer-1.2.2-1 |
| PecoBeat 1.0 (name, song file) | R5's program and build script in `pecobeat`. Package `pecobeat-1.0.r5.1-1` | MIT (Werner Freytag; two icons from Haiku; R5's program). Report above, "PecoBeat" | An app that a person installs, in place of HaikuPorts' pecobeat-1.0-2 |
| Postan 1.0 | R5's program and build script in `postan`. Package `postan-1.0-1` | MIT (R5's program; icons from Haiku) and AGPL-3.0-or-later for the words. Reports above, "Postan" and "The words of Mastodon" | An app that a person installs |
| R5 ToDo 1.0 | R5's programs and build script in `todo`. Package `r5todo-1.0-1` | MIT (R5's programs). Report above, "R5 ToDo" | An app that a person installs. It reads the tasks of HaikuToDo |
| PhotoGrabber 2.3.4 (name) | R5's program and build script in `photograbber`. Package `photograbber-2.3.4.r5.1-1`, a GitHub Release | MIT (Jan-Rixt Van Hoye; icon from Haiku; R5's program). Report above, "PhotoGrabber" | An app that a person installs, in place of HaikuPorts' photograbber-2.3.4-2 |
| A-Book 1.1 (name) | R5's programs and build script in `abook`. Package `a_book-1.1.r5.1-1`, a GitHub Release | MIT (Maurice Michalski; icon from Haiku; R5's programs). Report above, "A-Book" | An app that a person installs, in place of HaikuPorts' a_book-1.1-5 |
| Mr. Peeps! 1.2 (name) | R5's program and build script in `mrpeeps`. Package `mrpeeps-1.2.r5.1-1`, a GitHub Release | MIT (DarkWyrm; icon from Haiku; R5's program). Report above, "Mr. Peeps" | An app that a person installs, in place of HaikuPorts' mrpeeps-1.2-4 |
| Pogger 0.0.1 (name, icons) | R5's programs and build script in `pogger`; the archive is fetched by sha256, not stored in git. Package `pogger-0.0.1.r5.1-1`, a GitHub Release | MIT (Jaidyn Levesque; icons from Haiku), Open Tracker License for the HTML reader, MIT for pugixml and R5's programs. Report above, "Pogger" | An app that a person installs, in place of HaikuPorts' pogger-0.0.1~git-3 |
| LibreSprite 1.1-dev | R5's patch, two files and build script in `libresprite`; seven archives, fetched by sha256, not stored in git. Package `libresprite-1.1.r5.1-1`, a GitHub Release | GPL-2.0-only (David Capello, Aseprite and LibreSprite contributors), MIT for R5's new files. Report above, "LibreSprite" | An app that a person installs, in place of HaikuPorts' libresprite-1.1~git-7. Offer the seven archives next to the package. Open point: OpenSSL through curl |
| TakeNotes 1.5 (name, icons) | R5's program and build script in `takenotes`; the archive is fetched by sha256, not stored in git. Package `takenotes-1.5.0.r5.1-1`, a GitHub Release | GPL-2.0-only for the icons (Meanwhile, for Ilio Catallo, Stefano Celentano and Eleonora Ciceri), MIT for R5's program. Report above, "TakeNotes" | An app that a person installs, in place of HaikuPorts' takenotes-1.0.1~git-2. Offer the source archive next to the package |
| TowerUp | R5's program, pictures and build script in `games`. One package, a GitHub Release | MIT. The people in the pictures are made from MakeHuman's shapes (CC0-1.0), one icon is made from Haiku's (MIT). Report above, "TowerUp" | A game that a person installs. Not in the image |
| Abombniball 0.2b (name, idea) | R5's program, levels, drawings, sounds and build script in `games`. Package `abombniball-1.0-1` | MIT. The original is GPL-2.0-or-later, and nothing of it is used. Report above, "Abombniball" | A game that a person installs. Not in the image |
| Atomic Tanks 0.1 (name, idea, names of the weapons) | R5's program, drawings, sounds and build script in `games`. Package `atomictanks-1.0-1` | MIT. No licence was found for the original, and nothing else of it is used. Report above, "Atomic Tanks" | A game that a person installs. Not in the image |
| 4 Wins (name, idea) | R5's program, drawings, sounds and build script in `games`. Package `fourwins-1.0-1` | MIT. No licence was found for the original, and nothing of it is used. Report above, "4 Wins" | A game that a person installs. Not in the image |
| BeBattle 2.1 (name, rules) | R5's program, drawings, sounds and build script in `games`. Package `bebattle-2.1.r5.1-1` | "You can do what you want with this code", with credit (Jonathan Villemure), and MIT for R5's parts. Report above, "BeBattle" | A game that a person installs. Not in the image |
| Seven small games (Snake, Rockfall, Peggy, HexVexed, Nonogram, Flood, Untangle) | R5's programs and build script in `games`; two icons are in git, Simon Tatham's puzzle collection is fetched by its commit. Seven packages, a GitHub Release | MIT (Simon Tatham and others, Andi Machovec, HaikuArchives, Alexey Kutepov, Tsotchke) and MIT for R5's parts. Report above, "Seven small games" | Games that a person installs. Peggy and HexVexed take the place of HaikuPorts' peggy-0.7.5-2 and hexvexed-1.8-1. Not in the image |
| Lights Off 1.1 (puzzles, sounds, icon) | R5's program and build script in `lightsoff`; the puzzles and the icon are in git, the archive with the sounds is fetched by sha256. Package `lightsoff-1.1.r5.1-1`, a GitHub Release | MIT (DarkWyrm, Owen Pan, Humdinger) and MIT for R5's parts. Report above, "Lights Off" | A game that a person installs, in place of HaikuPorts' lightsoff-1.1-1. Not in the image |
| FilWip 2.0.0 (name, icon, manual) | R5's program and build script in `filwip`; the archive is fetched by sha256, not stored in git. Package `filwip-2.0.0.r5.1-2`, a GitHub Release asset | "Somebody Public License" (Ramshankar), not a free-software licence: free of charge only, and not bundled without permission. MIT for R5's program. Report above, "FilWip" | An app that a person installs, in place of HaikuPorts' filwip-2.0.0-3. **Must not go into the image** |
| BeMines 1.2.1 (pictures, sounds, icon, translations) | R5's program and build script in `bemines`; the archive is fetched by sha256, not stored in git. Package `bemines-1.2.1.r5.1-2`, a GitHub Release asset | MIT (DarkWyrm, The HaikuArchives Team), CC-BY-3.0 (three sounds, Sebastian and Mike Koenig), and MIT for R5's parts. Report above, "BeMines" | A game that a person installs, in place of HaikuPorts' bemines-1.2.1-1. Not in the image |
| BeShare 3.04 (with MUSCLE and zlib) | recipe, patch and new files in `beshare`; the archive is fetched by sha256, not stored in git. Package `beshare-3.04.r5.1-3`, a GitHub Release asset | Public domain (Jeremy Friesner, by HaikuPorts' recipe), BSD-3-Clause (MUSCLE, Level Control Systems), Zlib, and MIT for R5's parts. Report above, "BeShare" | An app that a person installs, in place of HaikuPorts' beshare-3.04-3. Not in the image |
