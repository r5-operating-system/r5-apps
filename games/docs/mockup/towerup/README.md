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

# Phase 2: rooms and building (version 1.3)

This is the whole of the second phase. Every room, picture and name is our own. The rooms are first drawings, and prices and numbers are proposals. Nothing of this is in the game yet.

| Picture | Shows | Window |
|---|---|---|
| `p2-together` | all new rooms in one tower | sketch |
| `p2-pages` | the pages of a shop, the medical center, a condo of the finer class and the theater | R5 |
| `p2-rented-homes` | condos for rent, and the buttons for undo and redo | 1280 by 800, R5 |
| `p2-cards` | the cards for going out and for the roof (in the game one row at a time) | 1280 by 800, R5 |
| `p2-moving` | moving a room | 980 by 600, the smallest, R5 Modern |
| `p2-lobby` | art in the lobby | R5 |
| `p2-photo` | a picture of the tower | 980 by 600, R5 Modern dark |

| No. | Part | There already | New | Pictures and sounds | In the save file |
|---|---|---|---|---|---|
| N4 | Theater | cinema with a program | a room of two floors with a play or a concert, chosen on its page | 2 pictures; soft music through the wall | the room, its program |
| N4 | Disco | pub, noise for the neighbors | open in the evening, loud | 2 pictures; a beat | the room |
| N5 | Library | mood of the people who live near | free, makes condos nearby happier | 2 pictures | the room |
| N5 | Art gallery (`kArtGallery`) | tickets, as in the museum | a quiet room with tickets | 2 pictures | the room |
| N6 | Conference center | visitors, hotel | guests on workdays, some of them stay in the hotel | 2 pictures | the room |
| N6 | Shared office | offices | different people each day, paid by the day | 2 pictures | the room |
| N7 | Observatory | roof garden, crown | on the roof, open on clear evenings | 1 picture, by day and in the evening | the room |
| N7 | Panorama bar | pub, roof | on the roof, earns more on a higher floor | 1 picture, by day and in the evening | the room |
| N7 | Wind turbine | solar panels | power in every season, more on a higher roof | mast, and blades that turn | the room |
| N9 | Move a room | placing a room, undo | the room goes with its people, for a tenth of its price | none | nothing |
| N10 | Finer class | styles of a room, rent, renovating | Normal and Luxury for condos, offices and hotel rooms | 14 pictures, by day and in the evening | the class of a room |
| N11 | Art in the lobby | styles of a lobby | four pieces, and people like a lobby with one more | 4 pictures; the fountain | the pieces |
| N12 | Prices | the four steps of a rent | the same four steps for shops, food and going out | none | the price |
| N13 | Undo, redo | one step, for one day | 50 steps back and forth, two buttons | 2 signs, drawn | nothing |
| C10 | Medical center with patients | the room | stressed people go there, room for four | none | who is there |
| C12 | Shops that do well or badly | customers per day | too few customers for three days: a warning | a sign | days with too few |
| C19 | Homes for rent | condos, rent of an office | the same condos for a rent each season | none | sold or rented |
| C20 | Picture of the tower | the drawing itself | save the tower as a picture, by day or in the evening | none | nothing |

## To settle in the code

- One new number for the saved tower, `TowerUp4 `. Towers of 1.0, 1.1 and 1.2 keep opening. In those a condo is sold, a room is of the normal class and a price is normal. A test opens one of each version.
- The new rooms go into the groups that are there, so the bar keeps its eight buttons.
- Moving is one step for undo. A room on fire, a station and an elevator cannot be moved.
- Size: ten kinds of rooms, the finer class and the art are about 45 pictures. The 23 of phase 1 made the package 2 MB larger, so 3 to 5 MB is an estimate: from 31 to about 35 MB.

## Chosen for phase 2 (owner, 27 Dec 2026)

- All nine rooms as in the pictures. The theater has a choice between a play and a concert on its page.
- Selling or renting a condo is a switch above the cards, not three more cards.
- A shop with too few customers only gets a warning. It stays and earns little. This replaces the line about leaving in the table and on the page of the shop.
- The finer class, prices, moving a room, undo and redo, art in the lobby and the picture of the tower as in the pictures.
