<!-- SPDX-FileCopyrightText: 2026 R5 Operating System Contributors -->
<!-- SPDX-License-Identifier: MIT -->
# The pictures of TowerUp

The rooms and the people are made with Blender 4.5 from these scripts. The game reads the results from `../pictures`, so you need this only to change a picture or to add one.

| File | What it does |
|---|---|
| `rooms.py` | the rooms, lifts, streets, roofs and what is behind the tower. With `--places` it writes `../Places.h`: where people can stand and sit |
| `parts.py` | furniture, lamps, plants and walls |
| `works.py` | the scaffold, the walls of a room that is being built, the crane with its loads, and the cradle of the window cleaners |
| `figures.py`, `people.py` | the people, each as a sheet of 14 pictures. The four builders have 20, the two window cleaners 16 |
| `animals.py` | the dogs and cats, each as a sheet of 11 pictures: eight of a step, and then standing, sitting and lying |
| `pack.py` | makes the WebP files, large and a quarter of that size |

A meter is 128 pixels, and a floor is 432 pixels high. A room is named `<kind>-<look>-<day or evening>`. Outside there is a picture for each season: `<kind>-<look>-<season>-<day or evening>`, and spring is 0.

The other places have their own: `skyline-*` and `street-*` with `sea`, `alps`, `isle` or `desert` in the name stand in the place of the city's own.

`../pictures/places` has the five small pictures on the cards of a new tower. The game drew them itself: `tests/towerup_picture.cpp` with `city-card`, `coast-card`, `mountains-card`, `island-card` or `desert-card` as its last argument.

## The shapes of the people

`people.py` needs these files of MakeHuman, https://github.com/makehumancommunity/makehuman, commit `a8bc2d54ff0ac92e78ff71431b1023eda42bf482`. They are CC0 (`LICENSE.ASSETS.md` there). Put them in one folder and name it in `MAKEHUMAN`:

- `makehuman/data/3dobjs/base.obj`
- `makehuman/data/rigs/default.mhskel`
- `makehuman/data/rigs/default_weights.mhw`, as `weights.mhw`
- in `targets/`: from `makehuman/data/targets/macrodetails`, the files `<african, asian or caucasian>-<female or male>-<child, young or old>.target` and `universal-<female or male>-<child, young or old>-averagemuscle-<averageweight or maxweight>.target`

Clothes, hair and postures are made by `people.py`.

## Make them

```sh
blender -b --factory-startup -P rooms.py -- out day 20 0/1
blender -b --factory-startup -P rooms.py -- out evening 20 0/1
MAKEHUMAN=makehuman blender -b --factory-startup -P figures.py -- out/people 20 0/1
blender -b --factory-startup -P animals.py -- out/people 16
python3 pack.py out ../pictures
```

`20` is the number of samples. `0/1` is the part to make: `0/2` and `1/2` in two windows share the work. Names after that choose what to make, for example `shop pub`. A picture that is there already is not made again.

## Another look for a room

Add it to the function of the room in `rooms.py`, raise the number of looks in `ROOMS` here and in `kRoomTypes` in `../World.cpp`, write `Places.h` again, and make the pictures. Towers that were saved before keep the looks they have.
