<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->

# ClipUp, Randomizer, PecoBeat and R5 ToDo: mockup (26 Dec 2026)

`four-apps.html` shows the four apps for R5 in two layouts each. The bar at the top picks the app, the theme, light or dark, and glass or no GPU. The background picture is `r5os:distro/artwork/r5-wallpaper.jpg`.

## Which class draws what

| Part | Class |
|---|---|
| Toolbar, side column, bottom bar | `BChromeView` on glass, with `BToolButton` and `BTextField` |
| List of clips, list of tasks, lists at the side | `BSourceListView` with rows of the app's own |
| Password | `BCard`, `BSlider`, `BCheckBox`, `BAccentButton` |
| Pads of PecoBeat, squares of the patterns and the song | `PadView` and `StripView`; no kit has a grid of buttons that you paint over |
| Speed | `BSlider` |
| Open and Save in PecoBeat | `BToolButton` with the icons of Haiku's ShowImage |
| Day and time of a task | `DateTimeView` of Sendan (`r5os:distro/apps/sendan`) |
| Color of a list | `BColorDots` |
| On time | `BNotification` |
| Small windows | `SideWindow` (`common/src/AppParts.h`) |
| About | `BAboutPanel` with `SetVersionNote()` |

## What the owner chose (26 Dec 2026)

- ClipUp: layout B, a list on glass. After log out only the pinned clips are kept.
- Randomizer: layout B, one card. A password never comes in the list of ClipUp.
- PecoBeat: layout B, one window with large pads, with Haiku's own icons for Open and Save. The drums are the app's own.
- HaikuToDo: layout B, what is due today first. The name is R5 ToDo.

## What is different from the picture

ClipUp and R5 ToDo have the button with three dots for their menu, as R5's other apps. R5 has no gear or switch among its symbols and controls, so "Tell me on time" is a check box.
