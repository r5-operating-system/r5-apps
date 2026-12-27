<!-- SPDX-License-Identifier: MIT -->
<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->

# Mockups for TowerUp after 1.1 (27 Dec 2026)

The pictures are at real size. The tower in them is drawn by the game itself, the panels are drawn over it. All numbers are examples. The archive, wine cellar, storage units, machine room and station hall are first sketches.

| Picture | Shows | Window |
|---|---|---|
| `a1` | floors colored by waiting time, the map with the same colors, the arrows on the page of an elevator | 1280 by 800, R5 |
| `a2`, `a3` | the page People | 980 by 600, the smallest, R5 Modern, light and dark |
| `b1` | metro lines at different depths, ground down to -20 | sketch, not chosen |
| `b2` | one large station: a platform of 60 meters, two tracks, more exits | sketch |
| `b3` | four new rooms for the basement | sketch |
| `d1`, `d2` | the statistics screen: the overview, and the page Elevators in the smallest window | R5 light, R5 Modern dark |

## What it uses

| Part | There already | New |
|---|---|---|
| Waiting | the buttons at the top right, the message line, the map | a third button, the color of a floor |
| People | the panel at the right, following someone | a page with a search field |
| Up first, down first | the page of an elevator | a row of arrows below the parts of the day |
| Station | the metro station, elevators, escalators | a longer platform, a second track, the hall |
| Basement rooms | the cards of Services | four kinds of rooms |
| Statistics | the figures on the page of the tower | a screen with five tabs, and figures kept for each season |

## Chosen (owner, 27 Dec 2026)

- Waiting, People and the arrows as in `a1` to `a3`.
- Metro: one large station. The ground stays as deep as it is, down to -10.
- Basement: all four rooms. An archive earns rent from offices, a wine cellar helps restaurants and pubs, storage units make residents happier, and a machine room lowers the cost of gas and power.
- Statistics: five tabs, Overview, Money, People, Elevators and Rooms. The page of the tower stays short and gets a button that opens this screen. People and profit each have a chart of their own, because they have different scales.
- The bar at the bottom keeps room at both ends and beside every name, in the smallest window too: 22 pixels from the edge to the first and last name. The game goes down to 13 pixels in a narrow window and then cuts the names off, so the code has to change with this.
- The icons come from R5's icon set. The button for waiting shows the calendar here until its own icon is ready.

A tower that was saved before has no figures of earlier seasons, so its charts start in the season in which it is opened.
