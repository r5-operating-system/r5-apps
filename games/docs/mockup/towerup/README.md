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

# Phase 3: people and playing (version 1.4)

This is the whole of the third phase. Every person, story and picture is our own. The pictures are first drawings, and prices and numbers are proposals. Nothing of this is in the game yet.

| Picture | Shows | Window |
|---|---|---|
| `p3-new-tower` | a new tower: its name, place and kind of game | 1280 by 800, R5 |
| `p3-places` | the coast and the mountains | sketch |
| `p3-pages` | People, a known guest, the reviews of a restaurant, the character of the tower | R5 |
| `p3-page-modern` | a page with its tab, in the other theme | 980 by 600, R5 Modern dark |
| `p3-statistics` | the overview, with the icons of the icon designer | 1280 by 800, R5 |
| `p3-statistics-rooms` | the page Rooms, with what guests say most | 980 by 600, R5 Modern dark |
| `p3-assignments` | three assignments, and one that is done | 1280 by 800, R5 |
| `p3-celebration` | the evening the tower gets its title | 1280 by 800, R5 |
| `p3-special-days` | spring market, summer party, harvest dinner, evening of lights | sketch |
| `p3-surprises` | a rainbow, a shooting star, a ghost, a VIP by helicopter | sketch |
| `p3-keyboard` | building with the keyboard, in high contrast | 980 by 600 |
| `p3-explanation` | the second of six steps for a first tower | 1280 by 800, R5 |

| No. | Part | There already | New | Pictures and sounds | In the save file |
|---|---|---|---|---|---|
| C3 | Find someone | following a person, names of your own | a page with a search field | none | nothing |
| C4 | Money and people over time | the balance of two seasons | a screen with five tabs | 7 icons, ready | figures of each season |
| C14 | Celebration | the title, a message | lights on the roof and guests on the street for one evening | beams of light, drawn; a tune | that it was held |
| C15 | Kind of game | start money, fire and bomb | Normal, Relaxed, Free building | none | the kind |
| C18 | Special days | the winter day with the sleigh | four days, one each season, with more visitors | 4 pictures; music that is there | nothing |
| C21 | Another place | street, city behind the tower, seasons | the coast and the mountains | 2 views, 2 streets, by day, evening and season | the place |
| N14 | Explanation | help text | six short steps that point at the button | none | how far you are |
| N15 | Assignments | wishes | three at a time, with a reward | none | which, and how far |
| N16 | Character | stars | one of four, chosen at the third star | none | the choice |
| N17 | Known guests | visitors, names, wishes | three guests with a story of three steps | 3 people | who, and which step |
| N18 | Reviews | the mood and why it changed | stars and a reason for rooms with visitors | none | the last reviews |
| N19 | Surprises | weather, treasure | rainbow, shooting star, ghost | drawn from what is there | nothing |
| N20 | VIP by helicopter | VIP, helipad, helicopter | the VIP lands when there is a helipad | the helicopter | nothing |
| N22 | Keyboard, contrast | keys for the cards | place a room with the arrows; high contrast | none | nothing |

## What another place changes

| Place | Different |
|---|---|
| City | as it is now |
| Coast | many visitors in summer and few in winter; wet ground, so basements go down to -5 |
| Mountains | winter lasts two seasons, with more hotel guests and a higher gas bill; no metro, more by tram |

The rules are small. Most of the work is the drawing: the views and the streets for four seasons, by day and in the evening. It is about a third of this phase, and it can go into a later version without changing the rest.

## To settle in the code

- One new number for the saved tower, `TowerUp5 `. Towers of 1.0 to 1.3 keep opening. They stand in the city, play the normal game and have no assignments until the player turns them on. A test opens one of each version.
- A tower that was saved before has no figures of earlier seasons, so its charts start in the season in which it is opened.
- The explanation is made last, so that it fits the finished game.
- Size: about 30 pictures, 2 to 4 MB as an estimate: from 38 to about 41 MB.

## Chosen for phase 3 (owner, 27 Dec 2026)

- The coast and the mountains both come in 1.4.
- The player chooses the character of the tower, once, at the third star.
- Assignments, known guests, reviews, surprises and the VIP by helicopter as in the pictures, the ghost too.
- The new tower, statistics, celebration, special days, keyboard, high contrast and explanation as in the pictures.
- The statistics are a real window with the yellow tab of R5, which holds the name of the tower.
- The page at the right and the New tower screen get the yellow tab too, with their name in it. The box in the tab closes them, so there is no cross in the panel any more.

## TowerUp 1.5: rooms in their own style, two places, settings

Drafts at 60 % of the size.

- `p4-offices.webp`: ten offices, from a typing pool to a trading floor
- `p4-fast-food.webp`: four chains of our own
- `p4-restaurants.webp`, `p4-pubs.webp`, `p4-homes.webp`, `p4-hotel-rooms.webp`
- `p4-places.webp`: an island with a volcano and a city in the desert
- `p4-settings.webp`: the settings, light under R5 and dark under R5 Modern
- `p4-currency.webp`: the list of currencies, and one of your own

A calmer screen:

- `p5-before.webp`: the screen of 1.4
- `p5-calm.webp`, `p5-building.webp`, `p5-page.webp`: direction A, at rest, while building and with a page open
- `p5-one-bar.webp`: direction B

## Chosen for 1.5 (owner, 27 Dec 2026)

- All drafted rooms, and the shops too. A new room gets a style by surprise, and the player can change it.
- The island and the desert both come, with assignments of their own.
- Amounts are converted at a fixed rate. For an own currency the player says what one euro is.
- Direction A: one bar at the top and one at the bottom. The map is always there, at half its size. Each row of rooms has one label, and messages go away by themselves.
- Texts are short and direct. Guests talk in their own words.

## The bar of 1.5 (owner, 27 Dec 2026)

One bar at the bottom replaces the two bars. The owner chose it from eleven drawings, in four rounds:

- The bar is as wide as the window. The figures are at the left, the groups of things to build in the middle, then the views, the news and the menu, and the map at the right.
- The yellow tab on the bar has the name of the tower.
- The speed is not in the bar. It is a button at the top left that opens a menu.
- The groups have no names in the bar. The name is above the cards.

`p6-bar.webp` shows the bar, `p6-bar-building.webp` the cards and the open menu, and `p6-bar-modern-dark.webp` R5 Modern in the dark with a long name.
