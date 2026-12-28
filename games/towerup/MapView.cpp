/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * All of the tower, small, and what the window shows of it.
 */


#include "MapView.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "TowerView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MapView"


static const int kLow = kLowestFloor - 2;


static uint32_t
kind_color(RoomKind kind)
{
	if (is_home(kind))
		return 0x5b9a68;
	if (is_hotel(kind))
		return 0x8a6bb0;
	if (is_food(kind) || kind == kPub)
		return 0xd8803c;
	switch (kind) {
		case kOffice:
		case kSharedOffice:
		case kConference:
			return 0x4f86c0;
		case kShop:
			return 0xd3a63a;
		case kCinema:
		case kPartyHall:
		case kMuseum:
		case kAquarium:
		case kSpa:
		case kTheater:
		case kDisco:
		case kLibrary:
		case kArtGallery:
		case kPanoramaBar:
		case kObservatory:
		case kOldStation:
		case kVault:
		case kBath:
		case kCave:
			return 0xb8505a;
		case kPassage:
		case kStationHall:
			return 0xe6d9bc;
		case kRoofGarden:
			return 0x74b04c;
		case kStairs:
		case kEscalator:
			return 0x6a6f78;
		default:
			return 0x8b929c;
	}
}


MapView::MapView(TowerView* tower)
	:
	BView("map", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fTower(tower),
	fBitmap(NULL),
	fSeen(),
	fSize(149, 65),
	fTop(30)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetToolTip(B_TRANSLATE("Click to jump there"));
}


MapView::~MapView()
{
	delete fBitmap;
}


void
MapView::SetSize(BSize size)
{
	if (size == fSize)
		return;
	fSize = size;
	InvalidateLayout();
}


BSize
MapView::MinSize()
{
	return fSize;
}


BSize
MapView::MaxSize()
{
	return fSize;
}


BSize
MapView::PreferredSize()
{
	return fSize;
}


void
MapView::Refresh()
{
	fTower->LockWorld();
	const World& world = fTower->TheWorld();
	const Shows shows = fTower->CurrentShows();
	// Room for the tower, and to build more on top
	fTop = std::min(kHighestFloor + 6, std::max(30, world.TopFloor() + 12));
	const int rows = fTop - kLow + 1;
	const BRect bounds(0, 0, kCells - 1, rows - 1);
	if (fBitmap == NULL || fBitmap->Bounds() != bounds) {
		delete fBitmap;
		fBitmap = new BBitmap(bounds, 0, B_RGB32);
	}
	if (fBitmap->InitCheck() == B_OK) {
		uint32_t* const bits = (uint32_t*)fBitmap->Bits();
		const int row = fBitmap->BytesPerRow() / 4;
		const bool night = world.Minute() < 6 * 60 || world.Minute()
			> 21 * 60;
		const auto fill = [&](int floor, int x, uint32_t color) {
			if (floor >= kLow && floor <= fTop && x >= 0 && x < kCells)
				bits[(fTop - floor) * row + x] = color | 0xff000000;
		};
		const bool waits = shows == kShowWait;
		for (int floor = kLow; floor <= fTop; floor++) {
			const uint32_t wait = waits ? wait_color(world, floor) : 0;
			for (int x = 0; x < kCells; x++) {
				const RoomKind ground = world.GroundAt(floor, x);
				fill(floor, x, waits && ground != kRoomKinds ? wait
					: ground == kLobby ? 0xe6d9bc
					: ground != kRoomKinds ? 0xc4c8ce
					: floor < 0 ? 0x7a614a : night ? 0x2b3a5c : 0xbcd6ec);
			}
		}
		for (const auto& pair : world.Rooms()) {
			const Room& room = pair.second;
			uint32_t color = kind_color(room.kind);
			if (room.fire > 0)
				color = 0xff3010;
			else if (waits)
				continue;
			else if (shows != kShowAll) {
				// The same colors as in the tower, all others gray
				color = overlay_color(world, room, shows);
				if (color == 0)
					color = 0x8b929c;
			}
			for (int f = 0; f < room.Floors(); f++) {
				for (int i = 0; i < room.Cells(); i++)
					fill(room.floor + f, room.x + i, color);
			}
		}
		for (const auto& pair : world.Lifts()) {
			const Lift& lift = pair.second;
			for (int f = lift.bottom; f <= lift.top; f++) {
				for (int i = 0; i < lift_type(lift.kind).cells; i++)
					fill(f, lift.x + i, 0x33383f);
			}
		}
	}
	fTower->UnlockWorld();
	ShowLooks();
}


void
MapView::ShowLooks()
{
	fSeen = fTower->Looks();
	fPixels = fTower->PixelSize();
	Invalidate();
}


void
MapView::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	if (fBitmap == NULL) {
		SetHighColor(188, 214, 236);
		FillRect(updateRect);
		return;
	}
	DrawBitmap(fBitmap, fBitmap->Bounds(), bounds);
	if (fSeen.zoom <= 0)
		return;
	const float wide = (bounds.Width() + 1) / kCells;
	const float high = (bounds.Height() + 1) / (fTop - kLow + 1);
	const float floors = fPixels.height / fSeen.zoom / kFloorMeters;
	BRect seen(fSeen.x * wide, (fTop + 1 - fSeen.floor - floors) * high,
		(fSeen.x + fPixels.width / fSeen.zoom) * wide - 1,
		(fTop + 1 - fSeen.floor) * high - 1);
	seen = seen & bounds;
	seen.Set(roundf(seen.left), roundf(seen.top), roundf(seen.right),
		roundf(seen.bottom));
	SetHighColor(20, 24, 32);
	StrokeRect(seen);
	SetHighColor(255, 255, 255);
	StrokeRect(seen.InsetByCopy(1, 1));
}


void
MapView::_Go(BPoint where)
{
	const BRect bounds = Bounds();
	const MapSpot spot = map_spot(where.x, where.y, bounds.Width() + 1,
		bounds.Height() + 1, kCells, kLow, fTop);
	fTower->LookAt(spot.cell, spot.floor);
}


void
MapView::MouseDown(BPoint where)
{
	fGrip.Press();
	SetMouseEventMask(B_POINTER_EVENTS);
	_Go(where);
}


void
MapView::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	const bool held = fGrip.Held();
	const uint32 buttons = Window()->CurrentMessage()->GetInt32("buttons",
		B_PRIMARY_MOUSE_BUTTON);
	if (fGrip.Holds(buttons))
		_Go(where);
	else if (held && getenv("TOWERUP_PANELS") != NULL) {
		printf("map: a release got lost, move to %g, %g\n", where.x, where.y);
		fflush(stdout);
	}
}


void
MapView::MouseUp(BPoint where)
{
	fGrip.Release();
}
