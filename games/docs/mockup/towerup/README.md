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

# Phase 1: under the ground and transport (version 1.2)

The ideas come in three phases. This is the whole of the first one. The new rooms are sketches, and the prices are proposals.

| Picture | Shows |
|---|---|
| `p1-together` | everything of this phase in one tower |
| `p1-pages` | the pages of the station, the garage, the recycling center and an elevator that stands still |
| `p1-underground` | the new button Underground and its cards |
| `p1-elevator-stopped` | an elevator that stands still, in the smallest window |

| Part | There already | New | Pictures and sounds | In the save file |
|---|---|---|---|---|
| Large station | metro, elevators, escalators | platform of 60 meters, second track, hall | hall; sound of a gate | length and tracks |
| Shopping passage | shops can stand under the ground | a passage between the hall and the shops, which brings the travelers past them | passage in a few styles | the room |
| Museum, aquarium | visitors, as for the movie theater | two rooms of two floors with tickets | one picture each; quiet sounds | the rooms |
| Spa | visitors, satisfaction | a room for residents, hotel guests and visitors | spa; water | the room |
| Archive, wine cellar, storage units, machine room | cards and pages | four rooms with an effect of their own | four pictures | the rooms |
| Parking that people use | parking spaces, the ramp | visitors come by car, count on the page | none | cars of the day |
| Garage above the street | parking spaces, the ramp | an open space on floors 1 to 9 | garage space | the room |
| Recycling with a limit | recycling center | how full it is, and a warning in time | none | trash of the day |
| Where people wait | see `a1` | see `a1` | icon | nothing |
| Up or down first | see `a1` | see `a1` | none | one choice for each part of the day |
| Elevators that stop | message with two buttons, as for a fire | condition, a mechanic | a dark cabin; a short sound | condition of each elevator |

## Chosen for phase 1 (owner, 27 Dec 2026)

- An elevator only stops when it had no maintenance for about a year of the game, and never two at a time. With enough machine rooms it does not happen. A new tower therefore has none in its first year.
- The cards for under the ground get a button of their own, Underground.
- Both the museum and the aquarium.
- The station, the passage, the spa, the garage and the recycling center as in the pictures.

## To settle in the code

- The bar gets an eighth button. In the smallest window it no longer fits beside the map, so the map moves up. No picture shows this yet.
- The machine room now does two things: it lowers the cost of gas and power, and it keeps elevators in good condition. How many elevators one room can handle is not decided.
- All towers of earlier versions have to keep opening. The metro station in them stays as it is, with one platform and one track.
- Size: ten sketch rooms, by day and in both sizes, take 0.54 MB. With more styles and the pictures for the evening, 1 to 2 MB is an estimate, so the package would go from 28 to about 30 MB.
