<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# TowerUp

TowerUp is a game about a city tower and the people in it, seen from the side. You build freely, and the tower gets stars for what it becomes. The name, the drawings, the people and the sounds are R5's own.

## The parts

| Class | What it does |
|---|---|
| `World` | the rules: rooms, lifts, money, time, goals. It has no picture and no Haiku header. `WorldPlay.cpp` has the part about assignments, known guests, reviews and feasts, `WorldWork.cpp` remodeling and what is found under the ground, `WorldPets.cpp` the dogs and cats |
| `People` | names, days and moods |
| `Shelf` | reads the pictures when they are needed, and forgets the ones that were not used for a while |
| `Scene` | turns the world and a view into a list of pictures to draw |
| `Canvas` | draws that list with the processor, on several threads |
| `VulkanPainter` | draws the same list with Vulkan |
| `TowerView` | the view in the window; its own thread runs the time and draws |
| `TowerWindow`, `Panel` | the window and the glass panels over it |
| `DemoTower` | builds the tower behind the start screen |
| `Atmosphere` | decides what there is to hear at a place |
| `Mixer`, `Speaker` | mix the music and the sounds, and give them to the Media Kit |
| `BuildPalette`, `InfoPanel`, `MapView`, `PhotoView` | what is in the panels |
| `NewTowerView`, `StatsView`, `StatsParts` | a new tower, and the statistics with their charts and tables |
| `SettingsView`, `SettingRows` | the settings, and their switches, sliders and menus |
| `Preferences` | what was chosen there, with the currencies and their rates |
| `PageViews`, `PlayPanels` | the rows and cards on a page; the keys, the tour and the celebration |
| `PlayTexts` | the words for sites, assignments, guests and reviews |
| `Photo` | draws a picture of the tower to keep |

`World`, `Preferences`, `Shelf`, `Scene`, `Photo`, `Canvas`, `VulkanPainter`, `DemoTower`, `Atmosphere` and `Mixer` are plain C++17, so `tests/` runs them on the build computer.

`TowerView` holds one lock while the time runs and the list is made, and draws without it. Whoever locks more than one thing does it in this order: the game's window, a panel, the world.

## A new tower

A tower has a name, a site and a kind of game, and keeps them.

| Site | What is different |
|---|---|
| City | many travelers |
| Coast | more visitors in summer, fewer in winter. Not deeper than basement 5 |
| Mountains | long winters and no metro. A tram stop brings more visitors |

| Game | What is different |
|---|---|
| Normal | starts with €2,000,000 |
| Relaxed | starts with €10,000,000, without fires and threats |
| Free building | money never runs out |

Assignments and the tour are switches. The window remembers them for the next tower.

`TheSite()` chooses the skyline and the streets in `Shelf` and `Scene`. Towers from before version 1.4 stand in the city, in the normal game and without assignments. "Start with assignments" on the page of the assignments turns them on.

## Building

- The ground is 220 meters wide. A tower goes up to floor 163 and down to basement 10. Above floor 40 it must become narrower, and building becomes more expensive.
- Nothing floats: a room needs a floor under it. A lobby lies on the ground and on every 15th floor.
- Undo takes back what was built or demolished last, for one day of the game. A row that was dragged is one step. The money of building comes back, and so do the people of a demolished room. Undo is not there for a room that was on fire, and a treasure is found only once. `World::Undo()` works back through a list of changes that is not saved, and puts everything as it was when one of them is impossible by now. `Redo()` goes the other way, until something new is built.
- A room can move to another place for a tenth of its price (`World::Move()`). It keeps its id, so its people, its name, its figures and what it earned go along.
- Builders need time for a room: two hours of the game for a small one, and up to half a day for a cinema or a metro station (`World::BuildTicks()`). `Room::ready` is the tick at which they leave. Until then the room is closed: nobody lives, works or comes there, it earns and costs nothing, and it does not count for a star or an assignment (`Room::IsReady()`, `CountReady()`). It can be moved, demolished and undone as usual, and when it comes back the builders have as much to do as when it went. Floors, lobbies, elevators, stairs, escalators, ramps, parking, passages, sky bridges, the tram stop and art are there at once.
- There can be more than one tower, with sky bridges between them.
- On a roof: gardens, solar panels, the crown (from floor 60) and a helipad (from floor 100). A garden, the crown and the helipad have steps to the floor below them.

## Rooms

| Kind | What it does |
|---|---|
| Homes in three sizes | sold once, or let for a rent each season (`Room::rented`). People alone, couples, families, friends or seniors live in them. Unhappy people leave, and a buyer gets the money back |
| Offices | rent every season. People come in the morning and go out for lunch |
| Hotel rooms: single, double, suite | paid for each night. Must be cleaned |
| Fast food, coffee bar, restaurant, pub | money from the visitors of that day |
| Shops | rent, and visitors from the city |
| Cinema | many visitors at once. You choose a new film or a grand film |
| Party hall | two parties a day, from 13:00 to 17:00 and from 19:00 |
| Housekeeping | cleans the hotel rooms, by service lift. Without it there is vermin |
| Security, medical center | a larger tower needs them |
| Recycling center | a larger tower needs them. One is enough for 1,500 people |
| Parking and ramp | below the street. Visitors come by car, stay in the tower and drive away again |
| Parking garage | the same on floors 1 to 9, with a ramp on each of them |
| Tram stop and metro station | bring visitors |
| Station hall | on top of the metro station. With a longer platform and a second track the station brings more travelers |
| Shopping passage | travelers walk through it and visit the shops on that floor more |
| Museum, aquarium, spa | tickets, below the street |
| Theater | plays or concerts, chosen on its page. A new one costs money and brings more visitors. A concert is heard further away |
| Disco | open at night, and very loud |
| Library | free. Homes up to 10 floors away are happier |
| Art gallery | tickets, and quiet |
| Conference center | open on workdays. Some visitors stay in the hotel |
| Shared office | paid for each day, by other people every day |
| Panorama bar | on a roof. Earns 2 percent more for each floor below it |
| Observatory | on a roof. Open in the evening when the sky is clear |
| Wind turbine | on a roof. Makes the same power in every season |
| Art | in a lobby: a statue, a fountain, a tree with a bench or a mobile. Each kind makes everyone a little happier, once |
| Archive | offices pay for it, 6 for each |
| Wine cellar | restaurants and pubs earn a fifth more, 4 for each |
| Storage units | the people of 8 condos are happier |
| Machine room | saves gas and power, and keeps 12 elevators in good condition |

Homes, offices and hotel rooms have a class (`Room::fine`): luxury costs money once, and needs three stars. Shops, places to eat and tickets have four prices (`has_price()`), and fewer people come when it is expensive.

A shop or a place to eat with few customers earns little and never leaves. The bars on its page and a message in the news say so.

Visitors leave when a place closes (`World::OpensAt()` says when it opens again).

Most kinds have several interiors, up to 14 for a shop. A new room gets one of them, and the arrows in the panel of the room choose another.

## Remodeling

"Remodel" on the page of a room shows every style as a picture and three kinds of work (`WorkKind`): paint for an hour, another style for three hours, luxury for six. `World::WorkCost()` and `WorkTicks()` have the prices and the times. The room is closed and its people go out (`_SendHome()`), and when the builders are done they come back. Fresh paint and a new style please people for a season (`IsFresh()`). A luxury room that gets one of the usual styles is a standard room again.

"All rooms like this one" makes a `Plan`: paid at once, then one floor at a time from the lowest. "Stop after this floor" gives back the money for the rooms that still had to come, and so does a room that is demolished or burns in the meantime. `RoomsFor()` says which rooms take part. It leaves out those that look like that already.

## Underground

Three of four things are hidden under every tower: an old station, a bank vault, a bathhouse and a cave (`is_find()`). Which ones, and how deep, follows from the number the tower began with and not from its row of chances, so nothing else changes by it (`World::_HideFinds()`). There is no station on a site without a metro. The builders break through when enough has been dug below the depth of the next one, and it lies beside the place where they dug. `Room::look` is 0 as it was found and 1 when it is open for visitors. The gold of the vault can be sold instead; then the vault is empty floor. A tower from an older version gets its three too.

The metro station, the longer platform and the second track are three kinds of room with one picture: `kMetro`, `kPlatform` and `kTrack` (`is_station()`). The page of the station builds the last two with `World::ExtendStation()`, which finds the place itself and goes through the ground where nothing is built. Platforms beside each other get one train, as long as they are. `World::HallPlace()` is the one place where a hall fits.

`Flow` counts who came by metro and by car, for each hour of the day. `World::TakenSpaces()` says which parking spaces have a car, so the picture and the page show the same.

Archives, wine cellars, storage units and machine rooms serve a number of others: `World::ServedBy()` for one of them, `Demand()` for what there is. When there are too few, everyone gets a part.

## Lifts, stairs and escalators

- A lift goes up to 30 floors. An express lift stops at lobbies and below the street. A service lift is for the people who clean and guard.
- A shaft has up to eight cars. For each shaft you choose the floors where it stops, how many cars work in each part of the day, on workdays and in the weekend, and where a free car waits.
- Drag the top or the bottom of a shaft to make it longer or shorter. Shorter gives no money back, and the floors stay. Who was in it or waited looks for another way.
- When a stop goes or a shaft gets shorter, the game first counts the rooms that nobody could reach any more (`World::CutOff()`), and asks when there are any.
- A room that cannot be reached has a sign, and its page says so. Housekeeping, security and recycling have no visitors, so the service elevator is enough for them. `World::IsReached()` decides this for the sign, the page and `CutOff()`; a new kind of room where only staff work goes into `World::OnlyStaff()`.
- The page of a lift shows how many people are in each car; a click lists them, with the floor where they get out.
- For each part of the day a free car can look for people who go up first, or down first (`World::SetFirst()`): up in the morning, for example, and down in the evening.
- The button with the clock colors each floor by how long people wait there for a lift: green, yellow or red (`wait_color()`).
- A lift without maintenance for a year can stop. A mechanic comes within a few hours, or at once for money. There is never more than one at a time, and none when there are enough machine rooms.
- Stairs and escalators go one floor up. People take whatever is quickest: a long queue makes them look for something else.
- Each end of a stair and each stop of a lift is a place of its own in the search for the way (`World::_MakeWays()`), with the walk between two of them. Without that people went up and down the same escalator for ever. Someone who is still not there after more than 40 parts of a trip gives up.

## People

Offices, hotel rooms, shops and places to eat or go out can have a name too. The news and the pages of the people use it.

Everyone has a name, a home or a job, a day and a mood. You can click someone, give them another name and follow them. The mood comes from waiting, noise next door, the rent, vermin and what is near. The button with the smiling face colors the rooms by mood, the one with the coin and the paper by rent. A hotel room that waits for housekeeping is blue. The map has the same colors (`overlay_color()`).

Some homes have a dog or a cat (`Pet`). It lives with one of the residents and has a name that you can change. Dogs are walked in the evening, and in the morning too when their owner is free; cats stay at home. The household is a bit happier with it. A pet has a number from the same row as people and rooms, so clicking, following and the news use the same calls for both.

## Time, money and seasons

- A day has a morning, lunch, afternoon, evening and night. Two workdays and a weekend day are a season, and four seasons a year.
- Rent has four steps for each room. The page of the tower has the balance of this season and the one before beside each other, and how many hotel rooms wait for housekeeping.
- Energy is paid every day. Winter costs more gas, summer more power. Solar panels give most in summer, and what is left is sold.
- Trees, streets and the weather follow the season.

## Goals and events

- Stars at 80, 250, 700, 1500 and 2400 people, each with something the tower needs. A VIP sleeps in a suite before the fourth star, and wants a restaurant, short waits and a good room. The message says what was wrong. The last title is a real Tower.
- People who live in the tower sometimes have a wish. A wish that comes true brings money.
- At the third star the player gives the tower a character, once: a residential tower, a business tower, a hotel tower or a nightlife tower (`World::Choose()`). Each one helps its own guests.
- There are three assignments at a time (`World::Tasks()`). Each pays, or gives a free elevator car. One a day can be changed for another.
- Ada, Bas and Nora are known guests, each with a story of three steps (`StoryOf()`). A step is done when they find the place that they are looking for.
- Guests write a review of a room when they leave, with the reason: the wait, the noise, the price, the crowd. A room keeps its rating and how often it heard each reason (`MostSaid()`).
- Four days a year are special: the spring market, the summer party in the roof garden, the harvest dinner in the lobby and the evening of the lights.
- Some rainy afternoons have a rainbow, some clear nights a shooting star, and on some nights a ghost walks along a floor. A VIP comes by helicopter when there is a helipad.
- When the building becomes a true Tower there is a party that evening, with beams of light on the roof (`Celebrates()`).
- A fire asks for the fire brigade, once, or your patience, a threat for money or security. There can be something old in the ground.

## Drawing

Every picture was made beforehand in Blender (`towerup/art`), by day and in the evening, in two sizes. The game mixes the two by the hour, and reads the large size when you come close. A portrait is the head and the shoulders of the standing picture; `portrait_frame()` looks for the head, because not everyone is as tall.

A room that is being built shows its walls, then a scaffold with builders on it, and in the last part the room itself behind them (`Scene::_AddWorks()`). They hammer, weld, carry and look at the ceiling, in work clothes with a vest and a helmet. When the floors of the room were laid with it, its walls come up from the floor. A crane stands on the roof as long as something is built near the top, and brings beams, plates and glass. On dry days two window cleaners hang in a cradle at the side of a high tower, and a third one comes down on a rope at the other side. A room that is remodeled keeps its old interior until the builders get there: bare walls and then the new one move from the left to the right (`_AddRemodeling()`). Where a pet is at home follows from its number and the hour, and is not saved. All of it follows from the time of the game, so it stands still in a pause and goes faster with the speed.

With Vulkan and a real graphics card the card draws. Without one the processor draws the same list; that is also what happens when Vulkan stops working. "Graphics card" in the settings turns the card off; off and on again tries a card that stopped. `tests/towerup_picture.cpp` compares the two.

Nothing is drawn while the list of images is the same as the one on the screen, or while the window is minimized or on another workspace. The time goes on there. Sizes in pixels follow the scale of the screen (`Scene::SetScale()`), and the view is saved as it is at a scale of 1. The painter makes its images again when the window or the scale changed, never because a size that it was given differs by a pixel.

## A picture of the tower

"Picture of the tower" in the menu More shows the whole tower or what is in view, by day or in the evening, with the name and the year below it if you want. `Photo` draws it with the processor, 2272 by 1200 pixels, whatever size the window has. It reads the pictures of the rooms without the thread of the game, so the time goes on. The file is a PNG, and the panel proposes the folder for pictures of the person.

## The statistics

"Statistics" (F) has five pages: overview, money, people, elevators and rooms. `World::History()` keeps a `Past` for every season, and `SoFar()` is the one that goes on. A chart shows the value under the pointer. "Worth a look" is the list of what needs the player most, and each line goes there.

`StatsView` copies what it shows while the world is locked, about once in half a second.

## The window

The tower fills the window. Each panel is a window of its own without a border, so the compositor blurs the tower behind it. Without a compositor it is a plain panel. One bar at the bottom, as wide as the window, has the figures at the left, the groups of things to build in the middle, then the views, the news and the menu, and the map at the right. A group shows its cards above the bar, with its name over them. Each figure has an icon and a second line, and the icon of the weather changes with it. The figures stand in two columns, both rows as wide as the widest text (`_FitFigures()`), and the drawing of an icon is put in the middle without its shadow (`centered_picture()`). In a narrow window (`_FitBar()`) the parts come closer together, then the icons beside the figures go, the map becomes narrower and the texts shorter. When that is not enough, the map goes until there is room again. An amount of money is the last to be cut off. From 1500 units the icons to build with are 40 instead of 24, in one row with their names (`_ArrangeBuild()`), if everything fits with the whole texts and the map. They are in the middle of the bar, with the figures and the map close to them (`_StartFromMiddle()`). Below 1460 they are small again. The tab on the bar says "Tower" and opens the page of the tower, which has its name. The theme draws it: it is the tab of a window of which nothing else shows (`Panel::BecomeTab()`, `set_window_tab_button()` of libr5ui). An R5 without that call shows the tab that the game draws (`NameTab`). The speed is a button of its own at the top left, with a menu. The icons are in `GameIcons.rdef`, drawn on the axes of the Haiku icons.

The page at the right, the statistics and "New tower" have the tab of the theme with their name in it. The player can move them, and the box in the tab closes them (`Panel` with a message to `close`). The statistics, "New tower", the settings and the celebration are there alone: `TowerWindow::_SetFront()` hides the other panels as long as they are open.

"High contrast" in the settings makes the panels black, with white text and lines and yellow for what is chosen. Every color in a panel comes from the calls in `Panel.h`, such as `panel_text_color()`, so a new view must use those too.

The tour has six steps (`World::GuideStep()`). `CheckGuide()` goes on when the tower has what a step asks for, and `TheGuideSpot()` finds a place where it can be done.

The panels follow the theme: their corners are those of the theme (`theme_corner_radius()`), so square under R5 and round under R5 Modern, and their colors are light or dark with it. The bar lies along the bottom of the window, so its lower corners follow the frame of the window and not the panels (`FrameCorners.cpp`): `get_window_frame_radii()` gives the arc and `set_window_corner_radii()` sets it. The game looks both calls up when it runs, because an older R5 does not have them. There the bar stays square, as it does without a border in full screen.

The signs in the tower come from the same file: a wish, a room that nobody can reach, and someone who is angry. People who stand close together share one sign.

The least size is 980 by 600 with a font of 12, and less on a screen without room for that. The cards of a group then scroll sideways, with an arrow at each end, the parts of the bar come closer together, the map gets narrower, and then the icons beside the figures go (`TowerWindow::_FitFigures()`).

A page begins below a message with buttons when the two would meet, and it gets wider for its scroll bar (`InfoPanel::SetBarRoom()`), so the bar never lies over a number. Another page begins at the top. A figure gets wider when its text needs that (`TowerWindow::_WidenFigure()`), so an amount of money is never cut off.

A `BScrollView` does not tell the layouts around it about a second explicit size: `BView::InvalidateLayout()` stops at a view that nobody measured since the first. `Panel::Renew()` makes the layouts of a panel measure again.

`Panel::WantedSize()` counts the size of a panel itself. `BLayout::PreferredSize()` gives the sum of the smallest sizes as soon as there is more than one view in a group, because `SimpleLayouter::AddConstraints()` does not use the preferred ones. To see the sizes, start the game in Terminal with `TOWERUP_PANELS=1`: it writes a line for each panel when they change, with `CUT` when a panel got less than it wanted while there was room. At the start it also makes every kind of page with a font of 12 to 21 points and writes `TOO WIDE` for what needs more than the width of the panel and `CUT` for a value that does not fit on its line. This is for one language: start it again in another one.

## The settings

"Settings" (Command+comma, in the menu More and on the start screen) has four pages: game, sound, display and controls. A choice counts at once; "Defaults" puts the open page back. `Preferences` holds everything as numbers, with a table that says how each is saved, what it may be and on which page it is. Any thread asks `current_preferences()`. `TowerWindow::_UsePreferences()` compares them with the ones before and changes what is different.

- The game counts in euros. `money_text()` is the only place that turns them into another currency, at a fixed rate, so saved towers and prices stay the same. With "Own" the player gives a sign, its place and what one euro is.
- `World::Temperature()` follows from the place, the season, the hour and the weather. Nothing in the rules depends on it.
- "Pause at a fire" stops the time at a fire or a threat until something is chosen. "Pause in the background" and "Silent in the background" look at the active program, not at the window, because every panel is a window.
- "Less motion" goes straight to a place, without rain, moving clouds or a view that rolls on. Lightning is off until someone wants it: one soft flash, never two within four seconds.
- "Show what rooms earn" shows the amount over a room where someone paid. Those labels are pictures that the view draws when the scene asks for them (`Scene::WantsAmount()`).

## The start screen

The game opens with a tower of its own in the evening. People live in it, and the view goes slowly up and down along it. The letters of the name are buildings with lit windows (`title` in `art/rooms.py`). The panel below them continues with the last tower, starts a new one or opens another. "Start screen" in the menu More comes back to it, after saving the tower.

`make_demo_tower()` builds that tower by the usual rules and lets a few days pass. It takes about a second, on the thread that reads the pictures.

## Music and sound

Nothing is recorded: `make-sounds.py` calculates every sound while the package is built.

- Two pieces of music: a slow one for the start screen and the evening, a faster one for the day.
- The city by day, crickets on warm nights, rain, wind high up, people talking, the metro and its gates, the water of a spa or a fountain, a concert, a disco, builders and the helicopter. The concert and the disco sound as through a wall, and the music of the game gives way to them. They go round, and `listen()` decides four times a second how loud each is: from far away you hear the city, from near the people.
- A lift that opens its doors in view gives a soft bell. Building, removing, money, news, a star, an elevator that stops and an alarm have a short sound (`Speaker::PlayOnce()`).

The settings have a slider for the music, the tower, the weather and the street, and one for everything. The files are read and the player is made in a thread of its own; without a media server it tries again every ten seconds, and the player stops when there is nothing to hear. A window that is minimized is silent, and a tower that is paused only has music. `Mixer` exists because `BFileGameSound` ignores the volume of a sound with one channel.

| Key | What it does |
|---|---|
| arrows, Page Up, Page Down | move the view; with a marked card, left and right mark another; with something to build, move that. With Shift eight at a time |
| + and - | zoom |
| 1 to 7 | open a group and mark its first card; again closes it |
| Enter | take the marked card, then build it where it is; a lobby or an elevator goes from one Enter to the next. Without a card the blue button of an event, and with Shift the other |
| Delete | demolish |
| Command+Z | undo; in the field of a name, of what was typed |
| Shift+Command+Z | redo |
| Space, comma, period | pause, slower, faster: 1, 2, 3, 5 or 10 times |
| Command+comma | the settings |
| N, S, R, W, F10 | news, satisfaction, rents, where people wait, the menu More |
| F, P, A | statistics, people, assignments |
| Tab | to the page at the right, and along it; Esc goes back |
| Esc | let go of the end of a lobby or an elevator, put away the tool, then the cards, then the page |

On the start screen up, down and Enter choose a button. The keys work in `TowerView::_TakeToolKey()`, which goes the same way as the mouse. The page, the statistics, "New tower" and the settings can have the keyboard: the others avoid the focus, and `TowerWindow::_TakeKey()` gives them their keys.

## Saving

A tower saves itself, in the settings folder of the person. Several towers can exist beside each other. The file of version 1.8 starts with `TowerUp8 `; it has the remodeling of each room, and at the end the pets, what is still hidden and the plans. That of 1.7 starts with `TowerUp7 `; it was the first with `ready` and `rises` for each room, and in an older file every room is finished. Those of version 1.5 and 1.6 start with `TowerUp6 `, of 1.4 with `TowerUp5 `, of 1.3 with `TowerUp4 `, of 1.2 with `TowerUp3 `, of 1.1 with `TowerUp2 ` and older ones with `TowerUp1 `. New versions must keep reading it:

- add a new `RoomKind` only at the end of the list, and raise the number: an older version does not open a kind that it does not know;
- never give a picture another number;
- raise the number in the first word when the fields change, and keep the code that reads the older ones. `Version()` of the reader and the writer says which one it is, and `Load()` compares an older file with what that version would have written.

Each time a tower is saved a copy goes to `TowerUp/copies/<name>`, named by its time in seconds. The settings say how often that is and how many stay. "Go back to" in the menu More opens one; the tower of that moment becomes a copy itself first.

A file that cannot be read stays as it is. `Load()` refuses numbers that cannot be: an unknown kind, two rooms in one place, the same id twice, or more or less than the whole file. It mends people who point at something that is gone. A guest or a VIP without a room goes outside; a resident or a worker without one is left out; and everyone is in one room, queue or car at most. Versions 1.0 and 1.0.1 could write such files, when a room was demolished while the game was paused or after its guest had checked out.

When `Load()` had to mend something, the window first keeps the file as it was in `TowerUp/repaired`, beside the folder `towers`, and says so. When that copy cannot be made, the repaired tower gets another name, so the old file is never overwritten.

`Save()` leaves out who is about to go, and the window reads what it is about to write before it replaces the last file.

A tower has the type `application/x-vnd.r5-towerup-tower`, so Tracker opens it with the game. One from another folder is copied to the folder of the towers first. When saving or renaming fails the game says why, and another tower opens only after the player chose to go on without saving.
