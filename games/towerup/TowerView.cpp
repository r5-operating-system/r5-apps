/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The tower on the screen: a thread lets the time go by and draws, with
 * Vulkan when there is a graphics card and with Canvas when there is not.
 */


#include "TowerView.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <Cursor.h>
#include <Window.h>

#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <memory>
#include <string.h>
#include <new>
#include <thread>

#include <R5UI.h>

#include "DemoTower.h"
#include "GlassTiles.h"
#include "IconButton.h"
#include "PictureLoader.h"
#include "PlayTexts.h"
#include "Texts.h"
#include "VulkanPainter.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TowerView"


static const float kTicksPerSecond = 10;		// at speed 1
static const float kMostZoom = 256;				// pixels for a meter
static const bigtime_t kStillImage = 33000;
static const bigtime_t kStateTime = 250000;
static const float kDragStart = 4;
static const float kWheelZoom = 1.18f;
static const uint32 kMsgImage = 'imag';			// from the thread
static const bigtime_t kIdleTime = 100000;		// nothing to draw
static const bigtime_t kLooksTime = 30000;
static const int kMostTicks = 40;				// for one image


TowerView::TowerView()
	:
	BView("tower", B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
	fWorld(new World((uint32_t)system_time())),
	fLock("tower"),
	fShelf(NULL),
	fScene(NULL),
	fThread(-1),
	fStop(false),
	fHidden(false),
	fWakes(create_sem(0, "tower wakes")),
	fUseCard(true),
	fTriesCard(true),
	fHadCard(false),
	fCardDraws(false),
	fResized(0),
	fWidth(0),
	fHeight(0),
	fSpeed(1),
	fScale(1),
	fFrontLock("tower image"),
	fFront(NULL),
	fBack(NULL),
	fShown(true),
	fAway(false),
	fImages(60),
	fCalm(false),
	fEdges(false),
	fEdgeSpeed(900),
	fToldEdge(false),
	fZoomsAtMouse(true),
	fPullsBack(false),
	fAsksFirst(true),
	fInside(false),
	fTitle(false),
	fTitlePart(0),
	fTitleTime(0),
	fDrawn(false),
	fToldLooks(),
	fToldTime(0),
	fView(),
	fGoal(),
	fGoes(false),
	fZooms(false),
	fDriftX(0),
	fDriftY(0),
	fTool(kLook),
	fToolKind(0),
	fToolLook(-1),
	fToolRented(false),
	fKeys(false),
	fKeyX(0),
	fKeyFloor(0),
	fFollowed(-1),
	fPressed(false),
	fPans(false),
	fMoved(false),
	fLastMove(0),
	fPressFloor(0),
	fPressCell(0),
	fStretches(-1),
	fPulls(0)
{
	fView = { 22, 88, -2.2f };
	fGoal = fView;
}


TowerView::~TowerView()
{
	Stop();
	Join();
	delete_sem(fWakes);
	delete fScene;
	delete fShelf;
	delete fWorld;
	delete fFront;
	delete fBack;
}


void
TowerView::AttachedToWindow()
{
	BView::AttachedToWindow();
	// The images cover all of it.
	SetViewColor(B_TRANSPARENT_COLOR);
	_SizeChanged();
}


void
TowerView::FrameResized(float width, float height)
{
	_SizeChanged();
}


// Another size or another scale of the screen. A window keeps its size when
// only the scale changes, so FrameResized() does not come then.
void
TowerView::_SizeChanged()
{
	float scale = 1;
	if (r5_window_scale(Window(), &scale) != B_OK || scale <= 0)
		scale = 1;
	const BRect bounds = Bounds();
	fLock.Lock();
	if (scale != fScale) {
		// The tower stays as large as it was.
		const float more = scale / fScale;
		fView.zoom *= more;
		fGoal.zoom *= more;
		fChase.Scale(more);
		fDriftX *= more;
		fDriftY *= more;
		fGoes = fZooms = false;
		fScale = scale;
	}
	fWidth = std::max(16, (int)floorf((bounds.Width() + 1) * scale));
	fHeight = std::max(16, (int)floorf((bounds.Height() + 1) * scale));
	fLock.Unlock();
	// The painter asks app_server for the pixels: that rounds both edges of
	// the view, so its size may differ by one from this.
	fResized++;
	_Wake();
}


BSize
TowerView::MinSize()
{
	return BSize(320, 240);
}


BSize
TowerView::PreferredSize()
{
	return BSize(900, 600);
}


void
TowerView::Draw(BRect updateRect)
{
	if (fCardDraws)
		return;
	fFrontLock.Lock();
	if (fFront != NULL)
		GlassTiles::draw_frame(this, fFront, fScale);
	else {
		// Until the pictures are read
		SetHighColor(188, 214, 236);
		FillRect(updateRect);
	}
	fFrontLock.Unlock();
}


void
TowerView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgImage:
			Draw(Bounds());
			Sync();
			fShown = true;
			_Wake();
			break;

		case B_SCREEN_CHANGED:
			_SizeChanged();
			BView::MessageReceived(message);
			break;

		case B_MOUSE_WHEEL_CHANGED:
		{
			if (fTitle)
				break;
			const float x = message->GetFloat("be:wheel_delta_x", 0);
			const float y = message->GetFloat("be:wheel_delta_y", 0);
			BPoint where;
			uint32 buttons;
			GetMouse(&where, &buttons, false);
			if ((modifiers() & (B_SHIFT_KEY | B_COMMAND_KEY
					| B_CONTROL_KEY)) == 0) {
				if (y != 0)
					_ZoomAt(powf(kWheelZoom, -y), _Pixels(where));
				if (x == 0)
					break;
			}
			fLock.Lock();
			const float step = 60 * fScale / fView.zoom;
			fView.x += (x + ((modifiers() & B_SHIFT_KEY) != 0 ? y : 0))
				* step;
			if ((modifiers() & (B_COMMAND_KEY | B_CONTROL_KEY)) != 0)
				fView.floor -= y * step / kFloorMeters;
			fGoes = false;
			fFollowed = -1;
			_KeepInside(fView);
			fLock.Unlock();
			_Wake();
			break;
		}

		default:
			BView::MessageReceived(message);
			break;
	}
}


// #pragma mark - the thread


void
TowerView::Start()
{
	if (fThread >= 0)
		return;
	fStop = false;
	fThread = spawn_thread(_Run, "tower", B_DISPLAY_PRIORITY, this);
	if (fThread >= 0)
		resume_thread(fThread);
}


void
TowerView::Stop()
{
	fStop = true;
	_Wake();
}


// Something may look different now.
void
TowerView::_Wake()
{
	release_sem(fWakes);
}


void
TowerView::Join()
{
	if (fThread < 0)
		return;
	status_t status;
	wait_for_thread(fThread, &status);
	fThread = -1;
}


void
TowerView::SetHidden(bool hidden)
{
	if (fHidden.exchange(hidden) != hidden)
		_Wake();
}


void
TowerView::SetUseCard(bool use)
{
	fUseCard = use;
	// Also again after it stopped
	fTriesCard = use;
	_Wake();
}


BString
TowerView::CardName()
{
	fLock.Lock();
	const BString name(fCard.c_str());
	fLock.Unlock();
	return name;
}


int32
TowerView::_Run(void* data)
{
	TowerView* const view = static_cast<TowerView*>(data);
	view->_Loop();
	BMessage stopped(kMsgPainterStopped);
	view->_Tell(stopped);
	return 0;
}


void
TowerView::_Tell(BMessage& message)
{
	// Never waits for a window that is waiting for this: another state or
	// price comes soon.
	BMessenger(NULL, Window()).SendMessage(&message, (BHandler*)NULL,
		message.what == kMsgPainterStopped ? B_INFINITE_TIMEOUT : 0);
}


static PictureRef
sign_picture(IconName icon, int side)
{
	const std::unique_ptr<BBitmap> bitmap(icon_bitmap(icon, side));
	if (bitmap == NULL)
		return PictureRef();
	return make_picture((const uint32_t*)bitmap->Bits(), side, side,
		bitmap->BytesPerRow(), true, 0, 0);
}


// "24 waiting", round in every theme as all labels
static PictureRef
label_picture(const BString& text, rgb_color color, float scale)
{
	BFont font(be_bold_font);
	font.SetSize(roundf(font.Size() * 0.92f * scale));
	font_height height;
	font.GetHeight(&height);
	const float unit = be_plain_font->Size() / 12 * scale;
	const float high = roundf(18 * unit);
	const float wide = ceilf(font.StringWidth(text)) + roundf(14 * unit);
	const BRect frame(0, 0, wide - 1, high - 1);
	BBitmap bitmap(frame, B_BITMAP_ACCEPTS_VIEWS, B_RGBA32);
	if (bitmap.InitCheck() != B_OK)
		return PictureRef();
	memset(bitmap.Bits(), 0, bitmap.BitsLength());
	BView* const view = new BView(frame, "row", B_FOLLOW_NONE, 0);
	bitmap.AddChild(view);
	bitmap.Lock();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	view->SetHighColor(color);
	r5_fill_round_rect(view, frame, high / 2, high / 2);
	view->SetFont(&font);
	view->SetHighColor(255, 255, 255);
	view->DrawString(text, BPoint(roundf(7 * unit),
		roundf((high + height.ascent - height.descent) / 2)));
	view->Sync();
	bitmap.Unlock();
	return make_picture((const uint32_t*)bitmap.Bits(), (int)wide, (int)high,
		bitmap.BytesPerRow(), true, 0, 0);
}


// Again for every scale, so that they are sharp
void
TowerView::_MakeSigns(float scale)
{
	const int side = (int)roundf(48 * scale);
	const PictureRef warning = sign_picture(kIconUnreachable, side);
	const PictureRef idea = sign_picture(kIconWish, side);
	fLock.Lock();
	fScene->SetSigns(warning, idea);
	fScene->SetScale(scale);
	fScene->ForgetRows();
	fScene->ForgetAmounts();
	fLock.Unlock();
}


// For the map: at once, but not for every image
void
TowerView::_TellLooks(bigtime_t now)
{
	if (now - fToldTime < kLooksTime)
		return;
	const View view = Looks();
	if (view.x == fToldLooks.x && view.floor == fToldLooks.floor
		&& view.zoom == fToldLooks.zoom) {
		return;
	}
	fToldLooks = view;
	fToldTime = now;
	BMessage message(kMsgLooks);
	_Tell(message);
}


void
TowerView::_Loop()
{
	if (fShelf == NULL) {
		// The tower behind the start screen lives some days meanwhile.
		World* demo = NULL;
		std::thread maker([&demo]() { demo = make_demo_tower(); });
		Shelf* const shelf = new Shelf(new PictureLoader());
		shelf->ReadSmall(fCanvas);
		Scene* const scene = new Scene(*shelf);
		maker.join();
		const std::string saved = demo->Save();
		fLock.Lock();
		fDemo = saved;
		fShelf = shelf;
		fScene = scene;
		const Preferences chosen = current_preferences();
		fScene->SetShown(chosen.daylight != 0, chosen.weather != 0,
			chosen.lightning != 0, chosen.amounts != 0, fCalm);
		if (fTitle)
			std::swap(fWorld, demo);
		delete demo;
		fLock.Unlock();
	}

	VulkanPainter* painter = NULL;
	int sizeSeen = fResized;
	float signScale = 0;
	bigtime_t last = system_time();
	bigtime_t lastState = 0;
	float part = 0;
	while (!fStop) {
		const bigtime_t start = system_time();
		const bool hidden = fHidden;
		// What woke this up is dealt with below.
		int32 woken = 0;
		if (get_sem_count(fWakes, &woken) == B_OK && woken > 0)
			acquire_sem_etc(fWakes, woken, B_RELATIVE_TIMEOUT, 0);
		// Out of sight it does fewer and longer steps.
		const float seconds = std::min(hidden ? 0.25f : 0.1f,
			(start - last) / 1000000.0f);
		last = start;
		const float scale = fScale;
		if (scale != signScale) {
			signScale = scale;
			_MakeSigns(scale);
		}

		// A card, when the window can show what it draws
		if (fUseCard && painter == NULL && fTriesCard.exchange(false)) {
			sizeSeen = fResized;
			fDrawn = false;
			painter = new VulkanPainter();
			if (!painter->Init(this, 0, 0)) {
				delete painter;
				painter = NULL;
			}
			fLock.Lock();
			fCard = painter != NULL ? painter->DeviceName() : "";
			fLock.Unlock();
			if (painter != NULL)
				fHadCard = true;
		} else if (!fUseCard && painter != NULL) {
			delete painter;
			painter = NULL;
			fDrawn = false;
			fLock.Lock();
			fCard = "";
			fLock.Unlock();
		}
		const int resized = fResized;
		if (resized != sizeSeen) {
			sizeSeen = resized;
			fDrawn = false;
			if (painter != NULL && !painter->Resize()) {
				delete painter;
				painter = NULL;
				fLock.Lock();
				fCard = "";
				fLock.Unlock();
			}
		}

		fLock.Lock();
		const float passed = seconds * kTicksPerSecond * fSpeed;
		part += passed;
		int ticks = std::min(kMostTicks, (int)part);
		part -= (int)part;
		while (ticks-- > 0) {
			fScene->Remember(*fWorld);
			fWorld->Tick();
		}
		const std::vector<News> news = fWorld->TakeNews();
		fNews.insert(fNews.end(), news.begin(), news.end());
		const float shows = fTitle ? 1 : 0;
		fTitlePart += std::max(-1.6f * seconds, std::min(0.9f * seconds,
			shows - fTitlePart));
		fScene->SetTitle(fTitlePart);
		if (fTitle)
			_MoveTitle(seconds);
		else
			_MoveView(seconds);
		int width = fWidth;
		int height = fHeight;
		if (painter != NULL && painter->Width() > 0) {
			width = painter->Width();
			height = painter->Height();
		}
		if (hidden)
			fDrawn = false;
		const bool draws = !hidden && (painter != NULL || fShown);
		if (draws) {
			fScene->Build(*fWorld, fView, width, height, part, passed,
				fHand);
		}
		const bool moves = fGoes || fPans || (fEdges && fInside) || fFollowed >= 0
			|| fabsf(fDriftX) + fabsf(fDriftY) > 1;
		const int row = draws ? fScene->WantsRow() : 0;
		const int64_t paid = draws ? fScene->WantsAmount() : 0;
		fLock.Unlock();
		if (row > 0) {
			// It is there in the next image.
			const PictureRef label = label_picture(row_text(row),
				make_color(210, 60, 44), scale);
			fLock.Lock();
			fScene->SetRow(row, label);
			fLock.Unlock();
			_Wake();
		}
		if (paid > 0) {
			const PictureRef label = label_picture(BString("+ ")
				<< money_text(paid), make_color(27, 122, 53), scale);
			fLock.Lock();
			fScene->SetAmount(paid, label);
			fLock.Unlock();
			_Wake();
		}
		// Until something is another picture or in another place
		const bool same = draws && fDrawn && fScene->Still() == fDrawnStill
			&& fScene->Moving() == fDrawnMoving;

		if (!news.empty()) {
			BMessage message(kMsgNews);
			_Tell(message);
		}
		if (start - lastState >= kStateTime) {
			lastState = start;
			BMessage message(kMsgState);
			_Tell(message);
		}
		_TellLooks(start);
		fCardDraws = painter != NULL;
		if (draws && !same) {
			if (painter != NULL) {
				fDrawn = _PaintCard(painter);
				if (painter == NULL) {
					fLock.Lock();
					fCard = "";
					fLock.Unlock();
				}
			} else
				fDrawn = _PaintBitmap();
			if (fDrawn) {
				fDrawnStill = fScene->Still();
				fDrawnMoving = fScene->Moving();
			}
		}
		if (hidden || (same && !moves && fSpeed == 0)) {
			acquire_sem_etc(fWakes, 1, B_RELATIVE_TIMEOUT, kIdleTime);
			continue;
		}
		const bigtime_t least = 1000000 / fImages;
		const bigtime_t wanted = painter != NULL || moves ? least
			: std::max(least, kStillImage);
		const bigtime_t used = system_time() - start;
		snooze(std::max((bigtime_t)1000, wanted - used));
	}
	delete painter;
}


// Whether the image is on the screen. Deletes the painter when it cannot go
// on.
bool
TowerView::_PaintCard(VulkanPainter*& painter)
{
	const VulkanPainter::Result result = painter->Draw(fScene->Still(),
		fScene->Moving());
	if (result == VulkanPainter::kFailed) {
		delete painter;
		painter = NULL;
	}
	return result == VulkanPainter::kDrawn;
}


bool
TowerView::_PaintBitmap()
{
	// Once: the window may change them meanwhile.
	const int width = fWidth;
	const int height = fHeight;
	const BRect bounds(0, 0, width - 1, height - 1);
	if (fBack == NULL || fBack->Bounds() != bounds) {
		delete fBack;
		fBack = new(std::nothrow) BBitmap(bounds, 0, B_RGB32);
		if (fBack == NULL || fBack->InitCheck() != B_OK) {
			delete fBack;
			fBack = NULL;
			return false;
		}
	}
	// The scene was built for the size of a moment ago.
	if (!fScene->HasSize(width, height))
		return false;
	fScene->Draw(fCanvas, (uint32_t*)fBack->Bits(),
		fBack->BytesPerRow() / 4);
	fFrontLock.Lock();
	std::swap(fFront, fBack);
	fFrontLock.Unlock();
	fShown = false;
	if (BMessenger(this).SendMessage(kMsgImage) != B_OK)
		fShown = true;
	return true;
}


// #pragma mark - what there is to see


void
TowerView::SetWorld(World* world)
{
	fLock.Lock();
	delete fWorld;
	fWorld = world;
	fNews.clear();
	const Hand before(fHand);
	fHand = Hand();
	fHand.contrast = before.contrast;
	fKeys = false;
	fFollowed = -1;
	if (fScene != NULL)
		fScene->Forget();
	fLock.Unlock();
	_Wake();
}


std::vector<News>
TowerView::TakeNews()
{
	std::vector<News> news;
	fLock.Lock();
	std::swap(news, fNews);
	fLock.Unlock();
	return news;
}


void
TowerView::SetSpeed(int speed)
{
	fSpeed = speed;
	_Wake();
}


void
TowerView::SetShows(Shows shows)
{
	fLock.Lock();
	fHand.shows = shows;
	fLock.Unlock();
	_Wake();
}


void
TowerView::Pick(int room, int lift, int person)
{
	fLock.Lock();
	fHand.room = room;
	fHand.lift = lift;
	fHand.person = person;
	if (fFollowed != person)
		fFollowed = -1;
	fLock.Unlock();
	_Wake();
}


void
TowerView::Follow(int person)
{
	fLock.Lock();
	fFollowed = person;
	if (person >= 0) {
		// It goes to the person and to nothing else.
		fChase.Start(fGoes && fZooms ? fGoal.zoom : fView.zoom, fScale);
		fGoes = fZooms = false;
		fDriftX = fDriftY = 0;
	}
	fLock.Unlock();
	_Wake();
}


bool
TowerView::PlaceOf(int person, float& x, float& floor)
{
	fLock.Lock();
	const bool there = (fScene != NULL && fScene->PlaceOf(person, x, floor))
		|| place_in(*fWorld, person, x, floor);
	fLock.Unlock();
	return there;
}


View
TowerView::Looks()
{
	fLock.Lock();
	const View view = fView;
	fLock.Unlock();
	return view;
}


void
TowerView::LookAt(float cell, float floor)
{
	fLock.Lock();
	fGoal = fView;
	fGoal.x = cell - fWidth / 2 / fView.zoom;
	fGoal.floor = floor - fHeight / 2 / fView.zoom / kFloorMeters;
	_KeepInside(fGoal);
	fGoes = true;
	fZooms = false;
	fFollowed = -1;
	fLock.Unlock();
	_Wake();
}


void
TowerView::Jump(const View& view)
{
	fLock.Lock();
	fView = view;
	fView.zoom = std::max(_LeastZoom(), std::min(kMostZoom, view.zoom));
	_KeepInside(fView);
	fGoes = fZooms = false;
	fFollowed = -1;
	fDriftX = fDriftY = 0;
	fLock.Unlock();
	_Wake();
}


void
TowerView::ZoomBy(float factor)
{
	_ZoomAt(factor, BPoint(fWidth / 2, fHeight / 2));
}


BSize
TowerView::PixelSize() const
{
	return BSize(fWidth, fHeight);
}


float
TowerView::_LeastZoom() const
{
	// So that the whole ground, or the whole height, just fits
	const float whole = fWidth / (float)kCells * 0.8f;
	return whole < 5 * fScale ? 3 * fScale : whole;
}


void
TowerView::_KeepInside(View& view) const
{
	const float wide = fWidth / view.zoom;
	const float high = fHeight / view.zoom / kFloorMeters;
	// The panels lie over an edge of the view: 280 at the right, 210 below.
	const float side = 20;
	const float right = side + 280 * fScale / view.zoom;
	view.x = wide > kCells + side + right ? (kCells - wide) / 2
		: std::max(-side, std::min(kCells + right - wide, view.x));
	const float low = kLowestFloor - 2
		- 210 * fScale / view.zoom / kFloorMeters;
	const float top = kHighestFloor + 20;
	view.floor = high > top - low ? low
		: std::max(low, std::min(top - high, view.floor));
}


void
TowerView::_ZoomAt(float factor, BPoint where)
{
	fLock.Lock();
	const float before = fZooms ? fGoal.zoom : fView.zoom;
	fGoal = fView;
	fGoal.zoom = std::max(_LeastZoom(), std::min(kMostZoom,
		before * factor));
	fZoomPoint = fZoomsAtMouse ? where : BPoint(fWidth / 2, fHeight / 2);
	fZooms = true;
	fGoes = true;
	fChase.KeepZoom();
	fDriftX = fDriftY = 0;
	fLock.Unlock();
	_Wake();
}


// One step of the view towards where it goes; under the lock.
// Up and down along the tower, slowly
void
TowerView::_MoveTitle(float seconds)
{
	if (!fCalm)
		fTitleTime += seconds;
	fView.zoom = fHeight / (9.5f * kFloorMeters);
	const float high = 0.5f - 0.5f * cosf(fTitleTime * 0.07f);
	fView.floor = -1.4f + high * (kDemoTop - 3.5f);
	// Beside the edge, which goes back higher up
	const float back = std::max(0.0f, std::min(1.0f,
		(fView.floor - 5) / 12));
	fView.x = kDemoLeft + 12 * back + 3 * sinf(fTitleTime * 0.045f)
		- 0.5f * fWidth / fView.zoom;
}


void
TowerView::SetTitle(bool shows)
{
	fLock.Lock();
	const std::string saved = fDemo;
	fLock.Unlock();
	// Not made yet at the start; _Loop() shows it then.
	if (shows && !saved.empty()) {
		World* const demo = new World();
		demo->Load(saved);
		SetWorld(demo);
	}
	fLock.Lock();
	fTitle = shows;
	fGoes = fZooms = fPans = false;
	fDriftX = fDriftY = 0;
	if (shows)
		fTitleTime = 0;
	fLock.Unlock();
	_Wake();
}


// While the pointer is at an edge of the window
void
TowerView::_MoveAtEdge(float seconds)
{
	if (!fEdges || !fInside || fAway || fPans || fHidden
		|| fEdgeMouse.x < 0) {
		return;
	}
	const float edge = 14 * fScale;
	const int across = fEdgeMouse.x < edge ? -1
		: fEdgeMouse.x >= fWidth - edge;
	const int upward = fEdgeMouse.y < edge ? 1
		: fEdgeMouse.y >= fHeight - edge ? -1 : 0;
	if (across == 0 && upward == 0) {
		fToldEdge = false;
		return;
	}
	if (!fToldEdge && getenv("TOWERUP_PANELS") != NULL) {
		fToldEdge = true;
		printf("tower: moves at the edge, the pointer is at %g, %g of %d x "
			"%d\n", fEdgeMouse.x, fEdgeMouse.y, (int)fWidth,
			(int)fHeight);
		fflush(stdout);
	}
	const float step = fEdgeSpeed * fScale * seconds / fView.zoom;
	fView.x += across * step;
	fView.floor += upward * step / kFloorMeters;
	fGoes = fZooms = false;
	fFollowed = -1;
}


void
TowerView::SetPreferences(const Preferences& chosen)
{
	fLock.Lock();
	fImages = chosen.images;
	fCalm = chosen.calm != 0;
	fEdges = chosen.edges != 0;
	fEdgeSpeed = 200 + 14 * chosen.edgeSpeed;
	fZoomsAtMouse = chosen.zoomsAtMouse != 0;
	fPullsBack = chosen.pullsBack != 0;
	fAsksFirst = chosen.asksFirst != 0;
	if (fScene != NULL) {
		fScene->SetShown(chosen.daylight != 0, chosen.weather != 0,
			chosen.lightning != 0, chosen.amounts != 0, fCalm);
		fScene->ForgetAmounts();
	}
	fLock.Unlock();
	_Wake();
}


void
TowerView::_MoveView(float seconds)
{
	_MoveAtEdge(seconds);
	const float near = fCalm ? 1 : 1 - expf(-seconds * 12);
	float x;
	float floor;
	if (fFollowed >= 0 && fWorld->FindPerson(fFollowed) == NULL
		&& fWorld->FindPet(fFollowed) == NULL) {
		fFollowed = -1;
	}
	if (fFollowed >= 0 && !fPans && PlaceOf(fFollowed, x, floor))
		fChase.Step(fView, x, floor, fWidth, fHeight, near);
	if (fGoes && fZooms) {
		// Who is followed stays in the middle.
		const BPoint point = fFollowed < 0 ? fZoomPoint
			: BPoint(fWidth / 2, fHeight / 2);
		const float cellAt = fView.MetersAt(point.x);
		const float floorAt = fView.FloorAt(point.y, fHeight);
		fView.zoom *= powf(fGoal.zoom / fView.zoom, near);
		if (fabsf(fGoal.zoom / fView.zoom - 1) < 0.002f) {
			fView.zoom = fGoal.zoom;
			fGoes = fZooms = false;
		}
		fView.x = cellAt - point.x / fView.zoom;
		fView.floor = floorAt - (fHeight - point.y) / kFloorMeters
			/ fView.zoom;
	} else if (fGoes) {
		fView.x += (fGoal.x - fView.x) * near;
		fView.floor += (fGoal.floor - fView.floor) * near;
		if (fabsf(fGoal.x - fView.x) * fView.zoom < 0.5f
			&& fabsf(fGoal.floor - fView.floor) * fView.zoom < 0.2f) {
			fGoes = false;
		}
	}
	if (!fPans && (fDriftX != 0 || fDriftY != 0)) {
		fView.x -= fDriftX * seconds / fView.zoom;
		fView.floor += fDriftY * seconds / fView.zoom / kFloorMeters;
		const float slower = expf(-seconds * 5);
		fDriftX *= slower;
		fDriftY *= slower;
		if (fabsf(fDriftX) + fabsf(fDriftY) < 2)
			fDriftX = fDriftY = 0;
	}
	_KeepInside(fView);
}


// #pragma mark - the hand


BPoint
TowerView::_Pixels(BPoint where) const
{
	return BPoint(where.x * fScale, where.y * fScale);
}


void
TowerView::SetTool(Tool tool, int kind, int look, bool rented)
{
	fLock.Lock();
	if (fPressed)
		fWorld->JoinChanges(false);
	const bool keys = fKeys && tool != kLook;
	fKeys = false;
	fHand.points = false;
	fTool = tool;
	fToolKind = kind;
	fToolLook = look;
	fToolRented = rented;
	fHand.look = look;
	fHand.moves = tool == kMoveRoom ? kind : -1;
	fHand.builds = false;
	fHand.removes = false;
	fPressed = false;
	fStretches = -1;
	fLock.Unlock();
	_Wake();
	BMessage none(kMsgHover);
	none.AddString("text", "");
	_Tell(none);
	const BCursor cursor(tool == kLook ? B_CURSOR_ID_GRAB
		: B_CURSOR_ID_CROSS_HAIR);
	SetViewCursor(&cursor);
	if (keys)
		StartKeys();
}


// #pragma mark - building with the keys


// How wide what goes with the arrows is
int
TowerView::_KeyCells() const
{
	if (fTool == kBuildLift)
		return lift_type((LiftKind)fToolKind).cells;
	if (fTool == kBuildRoom && !is_ground((RoomKind)fToolKind))
		return room_type((RoomKind)fToolKind).cells;
	if (fTool == kMoveRoom) {
		const Room* const room = fWorld->FindRoom(fToolKind);
		if (room != NULL)
			return room->Cells();
	}
	return 1;
}


// From where the pointer was, or from the middle of what can be seen
void
TowerView::StartKeys()
{
	fLock.Lock();
	if (fTool != kLook && !fKeys && !fPans) {
		const int cells = _KeyCells();
		if (fHand.builds || fHand.removes) {
			fKeyX = fHand.x;
			fKeyFloor = fHand.floor;
		} else {
			fKeyX = (int)roundf(fView.MetersAt(fWidth / 2.0f)
				- cells / 2.0f);
			fKeyFloor = (int)floorf(fView.FloorAt(fHeight / 2.0f, fHeight));
		}
		fKeys = true;
		_PlaceKeys();
	}
	fLock.Unlock();
	_Wake();
}


void
TowerView::_StopKeys()
{
	if (!fKeys)
		return;
	if (fPressed)
		fWorld->JoinChanges(false);
	fKeys = false;
	fPressed = false;
	fStretches = -1;
	fHand.points = false;
}


// The hand to where the arrows are, and the view along with it
void
TowerView::_PlaceKeys()
{
	const int cells = _KeyCells();
	fKeyX = std::max(0, std::min(kCells - cells, fKeyX));
	fKeyFloor = std::max(kLowestFloor, std::min(kHighestFloor, fKeyFloor));
	const BPoint at((fKeyX + cells / 2.0f - fView.x) * fView.zoom,
		fHeight - (fKeyFloor + 0.5f - fView.floor) * kFloorMeters
			* fView.zoom);
	_Place(at);
	fHand.points = fTool == kRemove && !fHand.removes;
	if (fHand.points) {
		fHand.x = fKeyX;
		fHand.floor = fHand.top = fKeyFloor;
		fHand.cells = 1;
	}
	_Try();

	// Not under the panels at the edges
	const float side = std::min(60 * fScale, fWidth / 5.0f);
	const float high = std::min(150 * fScale, fHeight / 4.0f);
	const float left = fKeyX;
	const float right = fKeyX + cells;
	View goal = fGoes && !fZooms ? fGoal : fView;
	const float zoom = goal.zoom;
	if (left < goal.x + side / zoom)
		goal.x = left - side / zoom;
	else if (right > goal.x + (fWidth - side) / zoom)
		goal.x = right - (fWidth - side) / zoom;
	const float floors = 1 / kFloorMeters / zoom;
	if (fKeyFloor < goal.floor + high * floors)
		goal.floor = fKeyFloor - high * floors;
	else if (fKeyFloor + 1 > goal.floor + (fHeight - high) * floors)
		goal.floor = fKeyFloor + 1 - (fHeight - high) * floors;
	_KeepInside(goal);
	if (goal.x != fView.x || goal.floor != fView.floor) {
		fGoal = goal;
		fGoes = true;
		fZooms = false;
	}
	fFollowed = -1;
}


// While there is a tool: the arrows move it, and Enter uses it. A lobby and a
// lift go from one Enter to the next.
bool
TowerView::_TakeToolKey(int8 key)
{
	if (key != B_LEFT_ARROW && key != B_RIGHT_ARROW && key != B_UP_ARROW
		&& key != B_DOWN_ARROW && key != B_ENTER) {
		return false;
	}
	if (!fKeys) {
		// The first one only shows it.
		StartKeys();
		return true;
	}
	fLock.Lock();
	const bool isGround = fTool == kBuildRoom
		&& is_ground((RoomKind)fToolKind);
	const int step = (modifiers() & B_SHIFT_KEY) != 0 ? 8 : 1;
	const bool sideways = !fPressed || isGround;
	const bool upward = !fPressed || !isGround;
	switch (key) {
		case B_LEFT_ARROW:
			fKeyX -= sideways ? step : 0;
			break;
		case B_RIGHT_ARROW:
			fKeyX += sideways ? step : 0;
			break;
		case B_UP_ARROW:
			fKeyFloor += upward ? step : 0;
			break;
		case B_DOWN_ARROW:
			fKeyFloor -= upward ? step : 0;
			break;
		case B_ENTER:
		{
			const int cells = _KeyCells();
			const BPoint at((fKeyX + cells / 2.0f - fView.x) * fView.zoom,
				fHeight - (fKeyFloor + 0.5f - fView.floor) * kFloorMeters
					* fView.zoom);
			if (!fPressed) {
				_Press(at);
				if (!isGround && fTool != kBuildLift)
					_Release(at);
			} else
				_Release(at);
			break;
		}
	}
	_PlaceKeys();
	fLock.Unlock();
	_Wake();
	return true;
}


// For the panel that says which keys there are
void
TowerView::_AddKeys(BMessage& message, BuildResult result, int64_t cost)
{
	if (!fKeys)
		return;
	const Hand& hand = fHand;
	const bool isGround = fTool == kBuildRoom
		&& is_ground((RoomKind)fToolKind);
	const bool starts = !fPressed && (isGround || fTool == kBuildLift);
	const int floor = fPressed && fTool == kBuildLift ? hand.top
		: fTool == kRemove ? fKeyFloor : hand.floor;
	BString name(floor == 0
		? B_TRANSLATE("%room%, ground floor") : floor > 0
		? B_TRANSLATE("%room%, floor %number%")
		: B_TRANSLATE("%room%, basement %number%"));
	const Room* const room = fTool == kRemove
		? fWorld->RoomAt(fKeyFloor, fKeyX) : NULL;
	const Lift* const lift = fTool == kRemove
		? fWorld->LiftAt(fKeyFloor, fKeyX) : NULL;
	BString what(fTool != kRemove
		? BString(hand.buildsLift ? lift_name((LiftKind)hand.kind)
			: room_name((RoomKind)hand.kind))
		: room != NULL ? full_name(*room)
		: lift != NULL ? BString(lift_name(lift->kind))
		: BString(B_TRANSLATE("Demolish")));
	name.ReplaceFirst("%room%", what);
	name.ReplaceFirst("%number%", number_text(abs(floor)));
	BString line;
	if (fTool == kRemove) {
		line = hand.removes ? B_TRANSLATE("Enter takes this away.")
			: B_TRANSLATE("Nothing here.");
	} else if (result == kBuilt) {
		line = B_TRANSLATE("%money%. It can go here.");
		line.ReplaceFirst("%money%", money_text(cost));
	} else
		line = result_text(result);
	message.AddString("name", name);
	message.AddString("line", line);
	message.AddString("enter", fTool == kRemove ? B_TRANSLATE("Demolish")
		: fTool == kMoveRoom ? B_TRANSLATE("Put it here")
		: starts ? B_TRANSLATE_COMMENT("Start", "a key begins a lobby or an "
			"elevator")
		: B_TRANSLATE_COMMENT("Build", "a key"));
	message.AddBool("sideways", !fPressed || isGround);
	message.AddBool("upward", !fPressed || !isGround);
}


void
TowerView::SetContrast(bool on)
{
	fLock.Lock();
	fHand.contrast = on;
	fLock.Unlock();
	_Wake();
}


void
TowerView::SetSpot(const GuideSpot& spot)
{
	fLock.Lock();
	fHand.spot = spot;
	fLock.Unlock();
	_Wake();
}


void
TowerView::SetTip(BPoint where, float height, rgb_color color)
{
	const BPoint at = _Pixels(where);
	fLock.Lock();
	fHand.tipX = roundf(at.x);
	fHand.tipY = roundf(at.y);
	fHand.tipHeight = roundf(height * fScale);
	fHand.tipColor = (uint32_t)color.alpha << 24 | color.red << 16
		| color.green << 8 | color.blue;
	fLock.Unlock();
	_Wake();
}


// Where the hand is; `where` in pixels.
void
TowerView::_Place(BPoint where)
{
	const float cell = fView.MetersAt(where.x);
	const int floor = (int)floorf(fView.FloorAt(where.y, fHeight));
	Hand& hand = fHand;
	if (fTool == kRemove) {
		const int at = (int)floorf(cell);
		hand.builds = false;
		hand.removes = false;
		hand.kind = 0;
		const Room* const room = fWorld->RoomAt(floor, at);
		const Lift* const lift = fWorld->LiftAt(floor, at);
		if (room != NULL) {
			hand.removes = true;
			hand.x = room->x;
			hand.floor = room->floor;
			hand.top = room->floor + room->Floors() - 1;
			hand.cells = room->Cells();
		} else if (lift != NULL) {
			hand.removes = true;
			hand.x = lift->x;
			hand.floor = lift->bottom;
			hand.top = lift->top;
			hand.cells = lift_type(lift->kind).cells;
		} else if (fWorld->HasGround(floor, at)) {
			hand.removes = true;
			hand.x = at;
			hand.floor = hand.top = floor;
			hand.cells = 1;
		}
		return;
	}
	hand.removes = false;
	hand.builds = true;
	hand.kind = fToolKind;
	if (fTool == kMoveRoom) {
		const Room* const room = fWorld->FindRoom(fToolKind);
		if (room == NULL) {
			// It burned down, or was demolished with Undo().
			hand.builds = false;
			BMessage done(kMsgToolDone);
			_Tell(done);
			return;
		}
		hand.kind = room->kind;
		hand.buildsLift = false;
		hand.cells = room->Cells();
		hand.floor = floor;
		hand.top = floor + room->Floors() - 1;
		hand.x = (int)floorf(cell - hand.cells / 2.0f + 0.5f);
		return;
	}
	hand.buildsLift = fTool == kBuildLift;
	if (fTool == kBuildLift) {
		hand.cells = lift_type((LiftKind)fToolKind).cells;
		if (fPressed) {
			hand.floor = std::min(fPressFloor, floor);
			hand.top = std::max(fPressFloor, floor);
			hand.x = fPressCell;
			const Lift* const lift = fWorld->FindLift(fStretches);
			if (lift != NULL) {
				hand.x = lift->x;
				hand.floor = lift->bottom;
				hand.top = lift->top;
				const bool high = lift->top - lift->bottom >= 4;
				if (floor > lift->top && (!high || fPulls != -1))
					hand.top = floor;
				else if (floor < lift->bottom && (!high || fPulls != 1))
					hand.floor = floor;
				else if (floor != fPressFloor && fPulls == 1)
					hand.top = std::max(floor, lift->bottom + 1);
				else if (floor != fPressFloor && fPulls == -1)
					hand.floor = std::min(floor, lift->top - 1);
			}
			return;
		}
		hand.x = (int)floorf(cell - hand.cells / 2.0f + 0.5f);
		hand.floor = hand.top = floor;
		const Lift* const lift = fWorld->LiftAt(floor, (int)floorf(cell));
		if (lift != NULL && lift->kind == fToolKind) {
			hand.x = lift->x;
			hand.floor = lift->bottom;
			hand.top = lift->top;
		}
		return;
	}
	const RoomType& type = room_type((RoomKind)fToolKind);
	if (is_ground((RoomKind)fToolKind)) {
		const int at = (int)floorf(cell);
		hand.floor = hand.top = fPressed ? fPressFloor : floor;
		if (fPressed) {
			hand.x = std::min(fPressCell, at);
			hand.cells = std::max(fPressCell, at) - hand.x + 1;
		} else {
			hand.x = at;
			hand.cells = 1;
		}
		return;
	}
	hand.cells = type.cells;
	hand.floor = floor;
	hand.top = floor + type.floors - 1;
	hand.x = (int)floorf(cell - type.cells / 2.0f + 0.5f);
	if (fPressed) {
		// A row of the same, against each other
		hand.floor = fPressFloor;
		hand.top = fPressFloor + type.floors - 1;
		hand.x = fPressCell + (int)floorf((cell - fPressCell)
			/ type.cells) * type.cells;
	}
	int hall;
	int left;
	if (fToolKind == kStationHall && fWorld->HallPlace(hall, left)
		&& abs(hall - hand.floor) <= 1
		&& abs(left - hand.x) <= type.cells / 2) {
		// It has one place, right above the station.
		hand.floor = hand.top = hall;
		hand.x = left;
	}
}


// Can it be there, and what does it cost?
void
TowerView::_Try()
{
	Hand& hand = fHand;
	BMessage message(kMsgHover);
	BuildResult result = kBuilt;
	int64_t cost = 0;
	bool shorter = false;
	if (hand.removes) {
		message.AddString("text", B_TRANSLATE("Click to demolish"));
	} else if (!hand.builds) {
		message.AddString("text", "");
	} else if (hand.buildsLift) {
		const LiftKind kind = (LiftKind)hand.kind;
		const Lift* const lift = fPressed ? fWorld->FindLift(fStretches)
			: fWorld->LiftAt(hand.floor, hand.x);
		if (lift != NULL && lift->kind == kind) {
			if (!fPressed || (hand.floor == lift->bottom
					&& hand.top == lift->top)) {
				message.AddString("text", B_TRANSLATE("Drag the top or the "
					"bottom"));
				hand.allowed = true;
				_AddKeys(message, kBuilt, 0);
				_Tell(message);
				return;
			}
			result = fWorld->StretchLift(lift->id, hand.floor, hand.top,
				true, &cost);
			shorter = hand.top - hand.floor < lift->top - lift->bottom;
		} else {
			result = fWorld->BuildLift(kind, hand.floor, hand.top, hand.x,
				true, &cost);
		}
	} else if (fTool == kMoveRoom) {
		result = fWorld->Move(fToolKind, hand.floor, hand.x, true, &cost);
	} else if (is_ground((RoomKind)hand.kind)) {
		const RoomKind kind = (RoomKind)hand.kind;
		result = fWorld->BuildGround(kind, hand.floor, hand.x, hand.cells,
			true);
		cost = fWorld->GroundCost(kind, hand.floor, hand.x, hand.cells);
	} else {
		const RoomKind kind = (RoomKind)hand.kind;
		result = fWorld->Build(kind, hand.floor, hand.x, true, &cost,
			fToolLook, fToolRented);
	}
	hand.allowed = result == kBuilt;
	if (hand.builds) {
		BString text(floor_text(hand.floor));
		if (hand.top != hand.floor && hand.buildsLift)
			text << " \xE2\x80\x93 " << floor_text(hand.top);
		text << "  \xC2\xB7  ";
		if (result == kBuilt && shorter)
			text << B_TRANSLATE("Shorter, no refund");
		else if (result == kBuilt)
			text << money_text(cost);
		else
			text << result_text(result);
		message.AddString("text", text);
		message.AddBool("allowed", hand.allowed);
	}
	_AddKeys(message, result, cost);
	_Tell(message);
}


void
TowerView::_Do()
{
	Hand& hand = fHand;
	BMessage message(kMsgBuilt);
	const int64_t before = fWorld->Money();
	if (fTool == kRemove) {
		if (!hand.removes)
			return;
		const Room* const room = fWorld->RoomAt(hand.floor, hand.x);
		const Lift* const lift = fWorld->LiftAt(hand.floor, hand.x);
		if (fAsksFirst && (room != NULL || lift != NULL)) {
			// The window asks first.
			fPressed = false;
			fWorld->JoinChanges(false);
			BMessage asks(kMsgAskRemove);
			asks.AddInt32("floor", hand.floor);
			asks.AddInt32("cell", hand.x);
			asks.AddInt32("room", room != NULL ? room->id : -1);
			asks.AddInt32("lift", lift != NULL ? lift->id : -1);
			// While the button is down the server gives the keyboard to no
			// other window: B_LOCK_WINDOW_FOCUS in MouseDown().
			if (fKeys)
				_Tell(asks);
			else
				fAsks = asks;
			return;
		}
		// The part of the shaft or the room under the pointer will do.
		const bool gone = fWorld->Remove(hand.floor, hand.x);
		message.AddInt32("result", gone ? kBuilt : kInTheWay);
		message.AddBool("removed", true);
		hand.removes = false;
	} else if (hand.builds) {
		BuildResult result;
		if (fTool == kMoveRoom) {
			result = fWorld->Move(fToolKind, hand.floor, hand.x);
			message.AddBool("moved", true);
		} else if (hand.buildsLift) {
			const Lift* const lift = fWorld->FindLift(fStretches);
			if (lift != NULL && hand.floor == lift->bottom
				&& hand.top == lift->top) {
				return;
			}
			if (lift != NULL
				&& (hand.floor > lift->bottom || hand.top < lift->top)) {
				const int rooms = fWorld->CutOff(lift->id, hand.floor,
					hand.top);
				if (rooms > 0) {
					// The window asks first.
					BMessage asks(kMsgCutOff);
					asks.AddInt32("rooms", rooms);
					asks.AddInt32("lift", lift->id);
					asks.AddInt32("bottom", hand.floor);
					asks.AddInt32("top", hand.top);
					_Tell(asks);
					return;
				}
				message.AddBool("removed", true);
			}
			result = fStretches >= 0
				? fWorld->StretchLift(fStretches, hand.floor, hand.top)
				: fWorld->BuildLift((LiftKind)hand.kind, hand.floor,
					hand.top, hand.x);
		} else if (is_ground((RoomKind)hand.kind)) {
			result = fWorld->BuildGround((RoomKind)hand.kind, hand.floor,
				hand.x, hand.cells);
		} else {
			result = fWorld->Build((RoomKind)hand.kind, hand.floor, hand.x,
				false, NULL, fToolLook, fToolRented);
		}
		message.AddInt32("result", result);
	} else
		return;
	message.AddInt64("money", fWorld->Money() - before);
	_Tell(message);
}


void
TowerView::MouseDown(BPoint where)
{
	if (fTitle)
		return;
	MakeFocus(true);
	const int32 buttons = Window()->CurrentMessage()->GetInt32("buttons",
		B_PRIMARY_MOUSE_BUTTON);
	const BPoint at = _Pixels(where);
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	fLock.Lock();
	fAsks.what = 0;
	fDriftX = fDriftY = 0;
	fPressPoint = fLastPoint = at;
	fLastMove = system_time();
	fMoved = false;
	if (fTool == kLook || (buttons & (B_SECONDARY_MOUSE_BUTTON
			| B_TERTIARY_MOUSE_BUTTON)) != 0) {
		fPans = true;
		fGoes = fZooms = false;
	} else {
		_StopKeys();
		_Press(at);
	}
	fLock.Unlock();
	_Wake();
}


// The tool goes down; `at` in pixels.
void
TowerView::_Press(BPoint at)
{
	_Place(at);
	fStretches = -1;
	if (fTool == kBuildLift) {
		const Lift* const lift = fWorld->LiftAt(
			(int)floorf(fView.FloorAt(at.y, fHeight)),
			(int)floorf(fView.MetersAt(at.x)));
		if (lift != NULL && lift->kind == fToolKind) {
			fStretches = lift->id;
			// Near an end is enough, if there is more of it.
			const int near = lift->top - lift->bottom >= 4;
			const int floor = (int)floorf(fView.FloorAt(at.y, fHeight));
			fPulls = floor >= lift->top - near ? 1
				: floor <= lift->bottom + near ? -1 : 0;
		}
	}
	// Until the button goes up it is one change for Undo(). The keys only
	// change something with their last Enter.
	if (!fKeys)
		fWorld->JoinChanges(true);
	fPressFloor = (int)floorf(fView.FloorAt(at.y, fHeight));
	fPressCell = fHand.x;
	fPressed = true;
	_Place(at);
	_Try();
	// A room is there at once, and more of them while dragging.
	if (fTool == kRemove || fTool == kMoveRoom || (fTool == kBuildRoom
			&& !is_ground((RoomKind)fToolKind))) {
		_Do();
	}
}


void
TowerView::_Release(BPoint at)
{
	_Place(at);
	if (fTool == kBuildLift || (fTool == kBuildRoom
			&& is_ground((RoomKind)fToolKind))) {
		_Do();
	}
	fWorld->JoinChanges(false);
	fPressed = false;
	fStretches = -1;
	_Place(at);
	_Try();
}


void
TowerView::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	const BPoint at = _Pixels(where);
	const uint32 buttons = Window()->CurrentMessage()->GetInt32("buttons",
		B_PRIMARY_MOUSE_BUTTON);
	fLock.Lock();
	if (buttons == 0 && (fPans || (fPressed && !fKeys))) {
		// The release got lost.
		if (fPressed && !fKeys) {
			fWorld->JoinChanges(false);
			fPressed = false;
			fStretches = -1;
		}
		fPans = false;
		fDriftX = fDriftY = 0;
		fAsks.what = 0;
		if (getenv("TOWERUP_PANELS") != NULL) {
			printf("tower: a release got lost, move to %g, %g\n", where.x,
				where.y);
			fflush(stdout);
		}
	}
	fInside = transit != B_EXITED_VIEW && transit != B_OUTSIDE_VIEW;
	fEdgeMouse = at;
	// It also comes when something else moves, below a pointer that lies
	// still.
	if (fKeys && !fPans) {
		if (fabsf(at.x - fMouse.x) + fabsf(at.y - fMouse.y)
				< kDragStart * fScale) {
			fLock.Unlock();
			return;
		}
		_StopKeys();
	}
	fMouse = at;
	if (fPans) {
		const bigtime_t now = system_time();
		if (fabsf(at.x - fPressPoint.x) + fabsf(at.y - fPressPoint.y)
				>= kDragStart * fScale) {
			fMoved = true;
		}
		if (fMoved) {
			fFollowed = -1;
			const int way = fPullsBack ? -1 : 1;
			const float dx = way * (at.x - fLastPoint.x);
			const float dy = way * (at.y - fLastPoint.y);
			fView.x -= dx / fView.zoom;
			fView.floor += dy / fView.zoom / kFloorMeters;
			_KeepInside(fView);
			const float seconds = std::max(0.001f,
				(now - fLastMove) / 1000000.0f);
			if (!fCalm) {
				fDriftX = fDriftX * 0.6f + dx / seconds * 0.4f;
				fDriftY = fDriftY * 0.6f + dy / seconds * 0.4f;
			}
		}
		fLastPoint = at;
		fLastMove = now;
	} else if (fTool != kLook) {
		if (transit == B_EXITED_VIEW && !fPressed) {
			fHand.builds = fHand.removes = false;
		} else {
			const Hand before = fHand;
			_Place(at);
			_Try();
			const bool other = before.x != fHand.x
				|| before.floor != fHand.floor;
			if (fPressed && other && ((fTool == kBuildRoom && fHand.allowed
						&& !is_ground((RoomKind)fToolKind))
					|| (fTool == kRemove && fHand.cells == 1))) {
				_Do();
			}
		}
	}
	fLock.Unlock();
	if (fPans || fTool != kLook)
		_Wake();
}


void
TowerView::MouseUp(BPoint where)
{
	const BPoint at = _Pixels(where);
	fLock.Lock();
	if (fPans) {
		fPans = false;
		if (system_time() - fLastMove > 60000)
			fDriftX = fDriftY = 0;
		if (!fMoved) {
			fDriftX = fDriftY = 0;
			if (fTool == kLook)
				_ReleaseMouse(at);
			else {
				// The other button: put the tool away.
				BMessage done(kMsgToolDone);
				_Tell(done);
			}
		}
	} else if (fPressed && !fKeys)
		_Release(at);
	BMessage asks(fAsks);
	fAsks.what = 0;
	fLock.Unlock();
	if (asks.what != 0)
		_Tell(asks);
	_Wake();
}


// A click without a tool: who or what is there?
void
TowerView::_ReleaseMouse(BPoint where)
{
	BMessage picked(kMsgPicked);
	const int person = fScene != NULL ? fScene->PersonAt(where.x, where.y)
		: -1;
	const int floor = (int)floorf(fView.FloorAt(where.y, fHeight));
	const int cell = (int)floorf(fView.MetersAt(where.x));
	const Lift* const lift = fWorld->LiftAt(floor, cell);
	const Room* const room = fWorld->RoomAt(floor, cell);
	if (person >= 0 && fView.zoom >= 14 * fScale)
		picked.AddInt32("person", person);
	else if (lift != NULL)
		picked.AddInt32("lift", lift->id);
	else if (room != NULL)
		picked.AddInt32("room", room->id);
	_Tell(picked);
}


void
TowerView::KeyDown(const char* bytes, int32 numBytes)
{
	if (fTitle)
		return;
	if (fTool != kLook && _TakeToolKey(bytes[0]))
		return;
	const float step = 90 * fScale;
	float x = 0;
	float y = 0;
	switch (bytes[0]) {
		case B_LEFT_ARROW:
			x = -step;
			break;
		case B_RIGHT_ARROW:
			x = step;
			break;
		case B_UP_ARROW:
			y = step;
			break;
		case B_DOWN_ARROW:
			y = -step;
			break;
		case B_PAGE_UP:
			y = fHeight * 0.8f;
			break;
		case B_PAGE_DOWN:
			y = -fHeight * 0.8f;
			break;
		case '+':
		case '=':
			ZoomBy(1.4f);
			return;
		case '-':
			ZoomBy(1 / 1.4f);
			return;
		case B_ESCAPE:
		{
			fLock.Lock();
			const bool started = fKeys && fPressed;
			if (started) {
				// Only this one, not the tool
				fPressed = false;
				fStretches = -1;
				_PlaceKeys();
			}
			fLock.Unlock();
			if (started) {
				_Wake();
				return;
			}
			BMessage done(kMsgToolDone);
			_Tell(done);
			return;
		}
		default:
			BView::KeyDown(bytes, numBytes);
			return;
	}
	fLock.Lock();
	if (!fGoes || fZooms)
		fGoal = fView;
	fGoal.x += x / fView.zoom;
	fGoal.floor += y / fView.zoom / kFloorMeters;
	_KeepInside(fGoal);
	fGoes = true;
	fZooms = false;
	fFollowed = -1;
	fLock.Unlock();
	_Wake();
}
