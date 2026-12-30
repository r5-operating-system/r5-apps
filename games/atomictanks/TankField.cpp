/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of Atomic Tanks.
 */


#include "TankField.h"

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <OS.h>

#include <math.h>

#include <algorithm>

#include <R5UI.h>

#include <Atlas.h>

#include <GameDrawing.h>
#include <GamePictures.h>

#include "TankPictures.h"
#include "TankTexts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TankField"


using namespace GameDrawing;
using namespace GamePictures;
using namespace GlassTiles;
using namespace TankPictures;

typedef TankGame T;


namespace {


const float kBarHigh = 48;
	// the texts at the top of the old look
const float kSmallest = 0.7f;
const float kTankSide = kTankUnits;
const float kBarrelLong = 31;
const float kColumn = 3;
	// of the ground, in units
const float kSlopeTop = 150;
	// the ground has its lightest color from here up
const bigtime_t kBoomTime = 550000;
const bigtime_t kRestTime = 700000;
	// after the last shot of a round
const bigtime_t kThinkTime = 600000;
const bigtime_t kTurnTime = 700000;
const bigtime_t kHoldTime = 200000;
const float kHurry = 3;
	// that much faster when no person is left
const float kMostAtOnce = 0.05f;
	// seconds
const float kDotTime = 0.05f;
const float kPowerOfUnit = 3.6f;
	// how far the mouse is from the tank

const rgb_color kBlack = { 0, 0, 0, 255 };
const rgb_color kInk = { 31, 41, 55, 255 };
const rgb_color kFlame = { 255, 122, 40, 255 };
const rgb_color kSpark = { 255, 214, 90, 255 };
const rgb_color kGood = { 95, 208, 122, 255 };
const rgb_color kBubbleEdge = { 168, 226, 255, 255 };
const rgb_color kBubbleFace = { 120, 205, 255, 255 };
const rgb_color kThrower = { 255, 220, 120, 255 };
const rgb_color kPanelGray = { 125, 125, 125, 255 };
const rgb_color kPanelLight = { 172, 172, 172, 255 };
const rgb_color kOldRim = { 255, 233, 210, 255 };
const rgb_color kOldFire = { 224, 138, 80, 255 };
const rgb_color kOldCore = { 168, 58, 18, 255 };


rgb_color
to_color(uint32 pixel)
{
	return make_color((pixel >> 16) & 0xff, (pixel >> 8) & 0xff,
		pixel & 0xff);
}


BFont
font_of(bool bold, float size)
{
	BFont font(bold ? be_bold_font : be_plain_font);
	font.SetSize(std::max(6.0f, roundf(size)));
	return font;
}


// The groups of the shop: the column, and what stands above the group
int
column_of(int item)
{
	return item < 6 ? 0 : item < 12 ? 1 : item < T::kWeaponCount ? 2 : 3;
}


bool
begins_group(int item)
{
	return item == 0 || item == 6 || item == 12 || item == 15
		|| item == T::kWeaponCount;
}


}	// namespace


TankField::TankField()
	:
	GameField("AtomicTanks", T::kWide, T::kHigh),
	fOld(false),
	fUnit(1),
	fLast(0),
	fDotTime(0),
	fRestAt(0),
	fPlanned(false),
	fPlan(),
	fThinkStart(0),
	fFromAngle(0),
	fFromPower(0),
	fDragging(false),
	fCursor(1)
{
	_Forget();
}


TankField::~TankField()
{
	StopAndJoin();
}


// What was still to be seen of the game before
void
TankField::_Forget()
{
	fKept = fGame.Save();
	fBooms.clear();
	fDots.clear();
	fRestAt = 0;
	fPlanned = false;
	fThinkStart = 0;
	fDragging = false;
	fLast = 0;
}


bool
TankField::Start(const T::Setup& setup, uint32 random)
{
	Change change(this);
	if (!fGame.Start(setup, random))
		return false;
	_Forget();
	return true;
}


TankGame
TankField::Game()
{
	Change change(this);
	return fGame;
}


bool
TankField::IsBusy()
{
	Change change(this);
	return fGame.GetPhase() == T::kFiring || fRestAt != 0;
}


bool
TankField::_IsPersonsTurn() const
{
	return fGame.GetPhase() == T::kAiming
		&& fGame.TankAt(fGame.Turn()).player == T::kPerson;
}


bool
TankField::IsPersonsTurn()
{
	LockScene();
	const bool turn = _IsPersonsTurn();
	UnlockScene();
	return turn && !HasCard();
}


bool
TankField::_IsHurried() const
{
	for (int i = 0; i < T::kMostTanks; i++) {
		if (fGame.IsAlive(i) && fGame.TankAt(i).player == T::kPerson)
			return false;
	}
	return true;
}


BString
TankField::Kept()
{
	Change change(this);
	return fKept.c_str();
}


bool
TankField::Restore(const char* text)
{
	Change change(this);
	if (!fGame.Restore(text))
		return false;
	_Forget();
	return true;
}


void
TankField::SetOldLook(bool old)
{
	Change change(this);
	fOld = old;
	LayoutField();
	InvalidateLayout();
}


// #pragma mark - what a person does


void
TankField::_AfterChange()
{
	Listener()->FieldChanged();
}


void
TankField::Aim(int angle, int power)
{
	if (!IsPersonsTurn())
		return;
	{
		Change change(this);
		fGame.Aim(angle, power);
		fKept = fGame.Save();
	}
	_AfterChange();
}


void
TankField::Turn(int angle, int power)
{
	LockScene();
	const T::Tank tank = fGame.TankAt(fGame.Turn());
	UnlockScene();
	Aim(tank.angle + angle, tank.power + power);
}


void
TankField::ChooseWeapon(int weapon)
{
	if (!IsPersonsTurn())
		return;
	{
		Change change(this);
		fGame.ChooseWeapon(weapon);
		fKept = fGame.Save();
	}
	_AfterChange();
}


void
TankField::StepWeapon(int step)
{
	if (!IsPersonsTurn())
		return;
	{
		Change change(this);
		fGame.StepWeapon(step);
		fKept = fGame.Save();
	}
	_AfterChange();
}


void
TankField::RaiseShield(int shield)
{
	if (!IsPersonsTurn())
		return;
	{
		Change change(this);
		if (shield == T::kNobody)
			shield = fGame.BestShield(fGame.Turn());
		if (!fGame.RaiseShield(shield))
			return;
		fKept = fGame.Save();
	}
	_AfterChange();
}


void
TankField::Fire()
{
	if (!IsPersonsTurn())
		return;
	{
		Change change(this);
		if (!fGame.Fire())
			return;
		fDragging = false;
		fDots.clear();
		fDotTime = 0;
		fLast = 0;
		Report(T::kFired);
	}
	_AfterChange();
}


void
TankField::GoOn()
{
	{
		Change change(this);
		if (fGame.GetPhase() != T::kRoundOver || fRestAt != 0)
			return;
		fGame.GoOn();
		_Forget();
		fCursor = 1;
	}
	_AfterChange();
}


void
TankField::_Buy(int item, bool giveBack)
{
	{
		Change change(this);
		if (!(giveBack ? fGame.GiveBack(item) : fGame.Buy(item)))
			return;
		fKept = fGame.Save();
		Report(kBought);
	}
	_AfterChange();
}


void
TankField::_FinishShopping()
{
	{
		Change change(this);
		if (fGame.GetPhase() != T::kBuying)
			return;
		fGame.Ready();
		_Forget();
		fCursor = 1;
	}
	_AfterChange();
}


void
TankField::BuyHere(bool giveBack)
{
	LockScene();
	const bool shop = fGame.GetPhase() == T::kBuying;
	const int cursor = fCursor;
	UnlockScene();
	if (!shop || HasCard())
		return;
	if (cursor != kReadyPlace)
		_Buy(cursor, giveBack);
	else if (!giveBack)
		_FinishShopping();
}


bool
TankField::FieldKey(char key)
{
	const bool shift = (modifiers() & B_SHIFT_KEY) != 0;
	LockScene();
	const bool shop = fGame.GetPhase() == T::kBuying;
	UnlockScene();
	if (shop) {
		if (key != B_DELETE && key != '-')
			return false;
		if (IsCursorShown())
			BuyHere(true);
		return true;
	}
	switch (key) {
		case B_LEFT_ARROW:
			Turn(shift ? 10 : 1, 0);
			return true;
		case B_RIGHT_ARROW:
			Turn(shift ? -10 : -1, 0);
			return true;
		case B_UP_ARROW:
			Turn(0, shift ? 50 : 5);
			return true;
		case B_DOWN_ARROW:
			Turn(0, shift ? -50 : -5);
			return true;
		case B_PAGE_UP:
			StepWeapon(-1);
			return true;
		case B_PAGE_DOWN:
			StepWeapon(1);
			return true;
		case B_SPACE:
		case B_ENTER:
			if (!IsKeyRepeat())
				Fire();
			return true;
		case 's':
		case 'S':
			if (!IsKeyRepeat())
				RaiseShield(T::kNobody);
			return true;
	}
	return false;
}


void
TankField::MoveCursor(int32 dx, int32 dy)
{
	Change change(this);
	if (fGame.GetPhase() != T::kBuying)
		return;
	if (dy != 0) {
		// Down from the last of a column is "Ready".
		if (fCursor == kReadyPlace) {
			if (dy < 0)
				fCursor = T::kItemCount - 1;
			return;
		}
		const int next = fCursor + dy;
		if (next >= T::kItemCount || (next >= 0
				&& column_of(next) != column_of(fCursor))) {
			if (dy > 0)
				fCursor = kReadyPlace;
		} else if (next >= 0)
			fCursor = next;
		return;
	}
	if (fCursor == kReadyPlace)
		return;
	const int column = column_of(fCursor) + dx;
	if (column < 0 || column >= kColumns)
		return;
	// The one that is most at the same height
	const float middle = _ItemFrame(fCursor).top;
	int best = -1;
	for (int i = 0; i < T::kItemCount; i++) {
		if (column_of(i) == column && (best < 0
				|| fabsf(_ItemFrame(i).top - middle)
					< fabsf(_ItemFrame(best).top - middle)))
			best = i;
	}
	fCursor = best;
}


void
TankField::PressCursor()
{
	BuyHere(false);
}


void
TankField::_AimAt(BPoint where)
{
	LockScene();
	const T::Tank tank = fGame.TankAt(fGame.Turn());
	const BPoint from = _At(tank.x, tank.y - 22);
	const float unit = fUnit;
	UnlockScene();
	const float dx = (where.x - from.x) / unit;
	const float dy = (from.y - where.y) / unit;
	if (hypotf(dx, dy) < 8)
		return;
	// Below the tank is as good as beside it.
	const float angle = dy < 0 ? (dx < 0 ? 180 : 0)
		: atan2f(dy, dx) * 180 / (float)M_PI;
	Aim((int)lroundf(angle), (int)lroundf(hypotf(dx, dy) * kPowerOfUnit));
}


void
TankField::FieldMouseDown(BPoint where, uint32 buttons)
{
	const bool second = (buttons & B_SECONDARY_MOUSE_BUTTON) != 0
		|| (modifiers() & B_CONTROL_KEY) != 0;
	LockScene();
	const bool shop = fGame.GetPhase() == T::kBuying;
	const int item = shop ? _ItemAt(where) : -1;
	if (item >= 0)
		fCursor = item;
	const BRect board = Board();
	const float bar = _Bar();
	const float unit = fUnit;
	UnlockScene();
	if (shop) {
		if (item == kReadyPlace && !second)
			_FinishShopping();
		else if (item >= 0 && item != kReadyPlace)
			_Buy(item, second);
		return;
	}
	if (!IsPersonsTurn())
		return;
	if (where.y < board.top + bar) {
		// The texts of the old look: the weapon, then the shield
		const float x = (where.x - board.left) / unit;
		if (x >= 390)
			RaiseShield(T::kNobody);
		else if (x >= 170)
			StepWeapon(second ? -1 : 1);
		return;
	}
	if (second) {
		Fire();
		return;
	}
	fDragging = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	_AimAt(where);
}


void
TankField::MouseMoved(BPoint where, uint32 /*transit*/,
	const BMessage* /*dragMessage*/)
{
	if (fDragging)
		_AimAt(where);
}


void
TankField::MouseUp(BPoint /*where*/)
{
	fDragging = false;
}


// #pragma mark - the game goes on


void
TankField::_Think(bigtime_t now)
{
	const float hurry = _IsHurried() ? kHurry : 1;
	if (!fPlanned) {
		fPlan = fGame.MakePlan();
		fPlanned = true;
		fThinkStart = now;
		const T::Tank& tank = fGame.TankAt(fGame.Turn());
		fFromAngle = tank.angle;
		fFromPower = tank.power;
		return;
	}
	const float passed = (now - fThinkStart) * hurry;
	if (passed < kThinkTime)
		return;
	if (fPlan.shield != T::kNobody) {
		fGame.RaiseShield(fPlan.shield);
		fPlan.shield = T::kNobody;
	}
	if (fGame.TankAt(fGame.Turn()).weapon != fPlan.weapon)
		fGame.ChooseWeapon(fPlan.weapon);
	const float share = std::min(1.0f, (passed - kThinkTime) / kTurnTime);
	fGame.Aim((int)lroundf(fFromAngle + (fPlan.angle - fFromAngle) * share),
		(int)lroundf(fFromPower + (fPlan.power - fFromPower) * share));
	if (passed < kThinkTime + kTurnTime + kHoldTime)
		return;
	fPlanned = false;
	fDots.clear();
	fDotTime = 0;
	if (fGame.Fire())
		Report(T::kFired | kStatus);
}


void
TankField::_Play(bigtime_t now, float passed)
{
	if (fGame.GetPhase() == T::kAiming) {
		if (!_IsPersonsTurn())
			_Think(now);
		return;
	}
	if (fGame.GetPhase() != T::kFiring)
		return;
	passed = std::min(passed, kMostAtOnce) * (_IsHurried() ? kHurry : 1);
	const uint32 events = fGame.Advance(passed);
	std::vector<T::Blast> blasts;
	fGame.TakeBlasts(blasts);
	for (size_t i = 0; i < blasts.size(); i++)
		fBooms.push_back({ blasts[i], now });
	fDotTime += passed;
	if (fDotTime >= kDotTime) {
		fDotTime = 0;
		const std::vector<T::Shot>& shots = fGame.Shots();
		for (size_t i = 0; i < shots.size() && fDots.size() < kMostDots;
				i++) {
			if (!shots[i].rolls)
				fDots.push_back(BPoint(shots[i].x, shots[i].y));
		}
	}
	if ((events & T::kTurnOver) != 0) {
		fKept = fGame.Save();
		if (fGame.GetPhase() == T::kRoundOver)
			fRestAt = now + kRestTime;
	}
	if (events != 0)
		Report(events);
}


bool
TankField::DrawField(bigtime_t now, float alpha, Atlas& atlas,
	std::vector<Quad>& quads, SceneState& state)
{
	const float passed = fLast == 0 ? 0
		: std::max((bigtime_t)0, now - fLast) / 1000000.0f;
	fLast = now;
	_Play(now, passed);
	for (size_t i = 0; i < fBooms.size();) {
		if (now >= fBooms[i].start + kBoomTime)
			fBooms.erase(fBooms.begin() + i);
		else
			i++;
	}
	if (fRestAt != 0 && now >= fRestAt && fBooms.empty()) {
		fRestAt = 0;
		Report(kStatus);
	}
	if (fGame.GetPhase() == T::kFiring || fRestAt != 0 || !fBooms.empty()
		|| (fGame.GetPhase() == T::kAiming && !_IsPersonsTurn()))
		state = kSceneMoving;
	else {
		fLast = 0;
		if (_IsPersonsTurn())
			state = kScenePulsing;
	}

	Scene scene = { now, alpha, atlas, quads };
	if (fGame.GetPhase() == T::kBuying)
		return _DrawShop(scene);
	if (!_DrawSky(scene) || !_DrawGround(scene))
		return false;
	if (_IsPersonsTurn())
		_DrawAim(scene);
	for (int i = 0; i < T::kMostTanks; i++) {
		if (fGame.IsAlive(i) && !_DrawTank(scene, i))
			return false;
	}
	_DrawShots(scene);
	_DrawBooms(scene);
	return !fOld || _DrawBar(scene);
}


// #pragma mark - layout


float
TankField::_Bar() const
{
	return fOld ? kBarHigh * fUnit : 0;
}


float
TankField::_High() const
{
	return T::kHigh + (fOld ? kBarHigh : 0);
}


BSize
TankField::PreferredSize()
{
	return BSize(roundf(T::kWide * Unit()) - 1,
		roundf(_High() * Unit()) - 1);
}


BSize
TankField::MinSize()
{
	const BSize size = PreferredSize();
	return BSize(roundf((size.width + 1) * kSmallest) - 1,
		roundf((size.height + 1) * kSmallest) - 1);
}


bool
TankField::FittingSize(BSize& size)
{
	const float unit = std::max(0.1f, std::min((size.width + 1) / T::kWide,
		(size.height + 1) / _High()));
	size.Set(ceilf(T::kWide * unit - 0.01f) - 1,
		ceilf(_High() * unit - 0.01f) - 1);
	return true;
}


void
TankField::LayoutField()
{
	fUnit = std::min(Room().Width() / T::kWide, Room().Height() / _High());
	const float width = std::min(Room().Width(),
		ceilf(T::kWide * fUnit - 0.01f));
	const float height = std::min(Room().Height(),
		ceilf(_High() * fUnit - 0.01f));
	const float left = floorf((Room().Width() - width) / 2);
	const float top = floorf((Room().Height() - height) / 2);
	SetBoard(BRect(left, top, left + width, top + height));
}


BPoint
TankField::_At(float x, float y) const
{
	return BPoint(Board().left + x * fUnit,
		Board().top + _Bar() + y * fUnit);
}


BRect
TankField::_ItemFrame(int item) const
{
	const float kEdge = 18;
	const float kGap = 12;
	const float kRow = 48;
	const float kHead = 24;
	const float width = (T::kWide - 2 * kEdge - (kColumns - 1) * kGap)
		/ kColumns;
	const int column = column_of(item);
	float top = 12;
	for (int i = 0; i <= item; i++) {
		if (column_of(i) != column)
			continue;
		if (begins_group(i))
			top += kHead;
		if (i < item)
			top += kRow;
	}
	const float left = Board().left
		+ (kEdge + column * (width + kGap)) * fUnit;
	top = Board().top + top * fUnit;
	return BRect(left, top, left + width * fUnit, top + 42 * fUnit);
}


BRect
TankField::_ReadyFrame() const
{
	return BRect(Board().right - 138 * fUnit, Board().bottom - 44 * fUnit,
		Board().right - 18 * fUnit, Board().bottom - 14 * fUnit);
}


int
TankField::_ItemAt(BPoint where) const
{
	if (_ReadyFrame().Contains(where))
		return kReadyPlace;
	for (int i = 1; i < T::kItemCount; i++) {
		if (_ItemFrame(i).Contains(where))
			return i;
	}
	return -1;
}


// #pragma mark - drawing


BRect
TankField::_Picture(Scene& scene, const char* key, int number,
	float side) const
{
	const int pixels = std::min(256, picture_side(scene.atlas, side));
	BString name;
	name.SetToFormat("%s|%d", key, number);
	const BRect found = find_picture(scene.atlas, name, pixels);
	if (found.IsValid())
		return found;
	Pixels picture;
	switch (key[0]) {
		case 't':
			picture = draw_tank(number, false, pixels);
			break;
		case 'o':
			picture = draw_tank(number, true, pixels);
			break;
		case 'i':
			picture = draw_item(number, pixels);
			break;
		case 's':
			picture = draw_slope((Slope)number, pixels);
			break;
		case 'c':
			picture = draw_cloud(pixels);
			break;
		default:
			picture = draw_moon(pixels);
			break;
	}
	return make_picture(scene.atlas, name, picture, pixels);
}


// The part of a picture from `top` to `bottom`, 0 to 1, over all of `frame`
bool
TankField::_Stretch(Scene& scene, BRect source, BRect frame, float top,
	float bottom, float alpha) const
{
	if (!source.IsValid())
		return false;
	Quad quad = image_quad(scene.atlas, source, 0, 0, 1, alpha);
	quad.rect[0] = frame.left;
	quad.rect[1] = frame.top;
	quad.rect[2] = frame.Width();
	quad.rect[3] = frame.Height();
	// Half a pixel inside, so that nothing beside the picture shows.
	const float half = 0.5f / Atlas::kSize;
	const float high = quad.uv[3] - quad.uv[1] - 2 * half;
	quad.uv[0] += half;
	quad.uv[2] -= half;
	const float first = quad.uv[1] + half;
	quad.uv[1] = first + high * std::max(0.0f, std::min(top, 1.0f));
	quad.uv[3] = first + high * std::max(0.0f, std::min(bottom, 1.0f));
	scene.quads.push_back(quad);
	return true;
}


bool
TankField::_Text(Scene& scene, const char* text, const BFont& font,
	rgb_color color, float left, float middle, float most) const
{
	if (text[0] == '\0')
		return true;
	const BFont fitting = fitting_font(font, text, most);
	return add_text(scene.atlas, scene.quads, text, fitting, color,
		BPoint(left + fitting.StringWidth(text) / 2, middle), scene.alpha);
}


bool
TankField::_DrawSky(Scene& scene)
{
	const Slope sky = fOld ? kOldSky : IsDark() ? kNightSky : kSky;
	const Slope ground = fOld ? kOldGround
		: IsDark() ? kNightGround : kGround;
	const BRect board = Board();
	const float corner = fOld ? 0 : std::min(BoardCorner(), 11 * fUnit);
	if (corner > 0) {
		// The corners: below the ground, and above the sky
		BRect half = board;
		half.top += board.Height() / 2;
		scene.quads.push_back(make_quad(kQuadFill, half,
			to_color(slope_color(ground, 1)), scene.alpha, corner));
		half = board;
		half.bottom -= board.Height() / 2;
		scene.quads.push_back(make_quad(kQuadFill, half,
			to_color(slope_color(sky, 0)), scene.alpha, corner));
	}
	const BRect source = _Picture(scene, "slope", sky, 64);
	if (!_Stretch(scene, source, BRect(board.left, board.top + corner,
			board.right, board.bottom - corner), 0, 1, scene.alpha))
		return false;
	if (fOld)
		return true;

	if (IsDark()) {
		// The same stars in every frame
		uint32 random = 7;
		for (int i = 0; i < 60; i++) {
			random = random * 1103515245 + 12345;
			const float size = (i % 7 == 0 ? 2.6f : 1.6f) * fUnit;
			const BPoint at = _At(14 + (random >> 16) % 932,
				12 + (random >> 8) % 225);
			scene.quads.push_back(make_quad(kQuadFill,
				centered(at.x, at.y, size, size), kWhite,
				0.7f * scene.alpha, size / 2));
		}
		if (!add_picture(scene.atlas, scene.quads,
				_Picture(scene, "moon", 0, 56 * fUnit), _At(850, 70),
				scene.alpha))
			return false;
	} else {
		const BPoint sun = _At(850, 72);
		scene.quads.push_back(make_quad(kQuadGlow, centered(sun.x, sun.y,
			50 * fUnit, 50 * fUnit), make_color(255, 243, 184),
			0.7f * scene.alpha, 25 * fUnit, 16 * fUnit));
		scene.quads.push_back(make_quad(kQuadFill, centered(sun.x, sun.y,
			56 * fUnit, 56 * fUnit), make_color(255, 243, 184), scene.alpha,
			28 * fUnit));
		const float kClouds[][3] = { { 150, 84, 1 }, { 560, 62, 0.8f },
			{ 380, 122, 0.6f } };
		const BRect cloud = _Picture(scene, "cloud", 0, 120 * fUnit);
		for (int i = 0; i < 3; i++) {
			const BPoint at = _At(kClouds[i][0], kClouds[i][1]);
			const float side = 120 * fUnit * kClouds[i][2];
			if (!_Stretch(scene, cloud, centered(at.x, at.y, side, side), 0,
					1, 0.85f * scene.alpha))
				return false;
		}
	}

	// The hills far away
	const rgb_color hill = IsDark() ? make_color(47, 73, 122)
		: make_color(185, 222, 239);
	for (float x = 0; x < T::kWide; x += kColumn) {
		const float middle = x + kColumn / 2;
		const BPoint at = _At(x, 262 + 34 * sinf(middle / 95 + 1)
			+ 22 * sinf(middle / 41));
		scene.quads.push_back(make_quad(kQuadFill, BRect(at.x, at.y,
			std::min(at.x + kColumn * fUnit + 1, board.right),
			board.bottom - corner), hill, scene.alpha));
	}
	return true;
}


bool
TankField::_DrawGround(Scene& scene)
{
	const Slope slope = fOld ? kOldGround
		: IsDark() ? kNightGround : kGround;
	const BRect source = _Picture(scene, "slope", slope, 64);
	const BRect board = Board();
	const float corner = fOld ? 0 : std::min(BoardCorner(), 11 * fUnit);
	const float bottom = board.bottom - corner;
	const float deepest = T::kHigh - corner / fUnit;
	const float column = fOld ? 2 : kColumn;
	const int count = (int)(T::kWide / column);
	for (int i = 0; i < count; i++) {
		const float x = i * column;
		float y = fOld ? floorf(fGame.GroundAt(x) / 2) * 2
			: std::max(fGame.GroundAt(x), fGame.GroundAt(x + column));
		// One over the next, or a thin line of the sky would show.
		const BRect frame(_At(x, 0).x, _At(0, y).y,
			std::min(_At(x + column, 0).x + 1, board.right), bottom);
		if (frame.top >= bottom)
			continue;
		const float top = std::max(0.0f, (y - kSlopeTop)
			/ (deepest - kSlopeTop));
		if (!_Stretch(scene, source, frame, top, 1, scene.alpha))
			return false;
	}
	if (fOld)
		return true;
	const rgb_color edge = IsDark() ? make_color(111, 208, 138)
		: make_color(198, 242, 166);
	const float in = 2 * fUnit;
	BPoint last = _At(0, fGame.GroundAt(0)) + BPoint(in, 0);
	for (int i = 1; i <= count; i++) {
		BPoint at = _At(i * column, fGame.GroundAt(i * column));
		at.x = std::min(at.x, board.right - in);
		add_line(scene.quads, last, at, 4 * fUnit, edge, scene.alpha);
		last = at;
	}
	return true;
}


bool
TankField::_DrawTank(Scene& scene, int index)
{
	const T::Tank& tank = fGame.TankAt(index);
	const float alpha = scene.alpha;
	const float turn = tank.angle * (float)M_PI / 180;
	const float cosine = cosf(turn);
	const float sine = sinf(turn);
	std::vector<Quad>& quads = scene.quads;

	if (tank.hangs) {
		const BPoint chute = _At(tank.x, tank.y - 74);
		if (!add_picture(scene.atlas, quads, _Picture(scene, "item",
				T::kParachute, 60 * fUnit), chute, alpha))
			return false;
	}
	if (tank.shield != T::kNobody) {
		const T::Shield& shield = T::ShieldAt(tank.shield);
		const float share = (float)tank.strength / shield.strength;
		const BPoint middle = _At(tank.x, tank.y - 14);
		const float side = 72 * fUnit;
		const BRect frame = centered(middle.x, middle.y, side, side);
		if (!fOld) {
			quads.push_back(make_quad(kQuadFill, frame,
				shield.throwsBack ? kThrower : kBubbleFace,
				(0.10f + 0.14f * share) * alpha, side / 2));
		}
		quads.push_back(make_quad(kQuadRing, frame.InsetByCopy(fUnit * 2,
				fUnit * 2), shield.throwsBack ? kThrower : kBubbleEdge,
			(0.35f + 0.65f * share) * alpha, side / 2 - 2 * fUnit,
			2 * fUnit));
	}

	const BPoint axis = _At(tank.x, tank.y - 22);
	if (fOld) {
		for (int i = 5; i < 16; i++) {
			const float x = roundf(cosine * i) * 2;
			const float y = roundf(sine * i) * 2;
			const BPoint at = axis + BPoint(x * fUnit, -y * fUnit);
			quads.push_back(make_quad(kQuadFill, centered(at.x, at.y,
				4 * fUnit, 4 * fUnit), i % 2 != 0 ? make_color(74, 74, 74)
					: make_color(122, 122, 122), alpha));
		}
	} else {
		const BPoint from = axis + BPoint(cosine * 7 * fUnit,
			-sine * 7 * fUnit);
		const BPoint to = axis + BPoint(cosine * kBarrelLong * fUnit,
			-sine * kBarrelLong * fUnit);
		add_line(quads, from, to, 7 * fUnit, kInk, alpha);
		add_line(quads, from, to, 3.6f * fUnit,
			to_color(tank_color(index, false)), alpha);
	}
	const float side = kTankSide * fUnit;
	if (!add_picture(scene.atlas, quads, _Picture(scene,
			fOld ? "old" : "tank", index, side),
			_At(tank.x, tank.y - kTankSide / 2 + (fOld ? 0 : 1)), alpha))
		return false;
	if (fOld)
		return true;

	// How whole it is, and whose turn
	const BPoint bar = _At(tank.x, tank.y - (tank.hangs ? 112 : 60));
	BRect frame = centered(bar.x, bar.y, 46 * fUnit, 6 * fUnit);
	quads.push_back(make_quad(kQuadFill, frame, kDarkSlate, 0.65f * alpha,
		3 * fUnit));
	frame.right = frame.left + std::max(6 * fUnit, frame.Width()
		* tank.health / T::kFullHealth);
	quads.push_back(make_quad(kQuadFill, frame,
		tank.health < 40 ? kGold : kGood, alpha, 3 * fUnit));
	if (fGame.Turn() == index && fGame.GetPhase() == T::kAiming) {
		// An arrow down
		const float up = 11 + (_IsPersonsTurn()
			? 2 * sinf(scene.now % 1600000 / 1600000.0f * 2 * (float)M_PI)
			: 0);
		const BPoint tip = bar - BPoint(0, up * fUnit);
		for (int i = 0; i < 2; i++) {
			const float width = (i == 0 ? 6.5f : 4) * fUnit;
			const rgb_color color = i == 0 ? kInk : kGold;
			const BPoint left = tip + BPoint(-6 * fUnit, -8 * fUnit);
			const BPoint right = tip + BPoint(6 * fUnit, -8 * fUnit);
			add_line(quads, left, tip, width, color, alpha);
			add_line(quads, right, tip, width, color, alpha);
			add_line(quads, left, right, width, color, alpha);
			add_line(quads, tip + BPoint(0, -6 * fUnit), tip, width, color,
				alpha);
		}
	}
	return true;
}


// Dots out of the barrel, more of them for more power
void
TankField::_DrawAim(Scene& scene)
{
	const T::Tank& tank = fGame.TankAt(fGame.Turn());
	const float turn = tank.angle * (float)M_PI / 180;
	const float reach = 34 + 90.0f * tank.power / T::kMostPower;
	for (float far = 42; far <= reach; far += 9) {
		const BPoint at = _At(tank.x + cosf(turn) * far,
			tank.y - 22 - sinf(turn) * far);
		const float size = 3.4f * fUnit;
		scene.quads.push_back(make_quad(kQuadFill,
			centered(at.x, at.y, size, size), fOld ? kOldRim : kGold,
			0.9f * scene.alpha, fOld ? 0 : size / 2));
	}
}


void
TankField::_DrawShots(Scene& scene)
{
	const BRect board = Board();
	const float highest = board.top + _Bar();
	for (size_t i = 0; i < fDots.size(); i++) {
		const BPoint at = _At(fDots[i].x, fDots[i].y);
		const float size = (fOld ? 2 : 3.6f) * fUnit;
		if (at.y - size < highest || at.x - size < board.left
			|| at.x + size > board.right)
			continue;
		const float share = (i + 1.0f) / fDots.size();
		scene.quads.push_back(make_quad(kQuadFill,
			centered(at.x, at.y, size, size), kWhite,
			(0.2f + 0.7f * share) * scene.alpha, fOld ? 0 : size / 2));
	}
	const std::vector<T::Shot>& shots = fGame.Shots();
	for (size_t i = 0; i < shots.size(); i++) {
		const T::Shot& shot = shots[i];
		BPoint at = _At(shot.x, shot.y);
		if (at.x < board.left + 4 * fUnit || at.x > board.right - 4 * fUnit)
			continue;
		if (at.y < highest + 6 * fUnit) {
			// Above the field: only where it is
			at.y = highest + 7 * fUnit;
			add_line(scene.quads, at, at + BPoint(-5 * fUnit, 6 * fUnit),
				2.5f * fUnit, kWhite, 0.8f * scene.alpha);
			add_line(scene.quads, at, at + BPoint(5 * fUnit, 6 * fUnit),
				2.5f * fUnit, kWhite, 0.8f * scene.alpha);
			continue;
		}
		const rgb_color color = shot.color == T::kNobody
			? (shot.kind == T::kMissile ? make_color(229, 235, 243) : kGold)
			: to_color(tank_color(shot.color, false));
		if (shot.rolls || fOld || shot.kind == T::kFunky
			|| shot.kind == T::kCluster) {
			const float size = (shot.rolls ? 13 : fOld ? 6 : 11) * fUnit;
			const float round = fOld ? 0 : size / 2;
			scene.quads.push_back(make_quad(kQuadFill, centered(at.x, at.y,
				size, size), kInk, scene.alpha, round));
			scene.quads.push_back(make_quad(kQuadFill, centered(at.x, at.y,
				size * 0.6f, size * 0.6f), color, scene.alpha,
				round * 0.6f));
			continue;
		}
		const float speed = std::max(1.0f, hypotf(shot.vx, shot.vy));
		const float ahead = 7 * fUnit;
		const BPoint way(shot.vx / speed * ahead, shot.vy / speed * ahead);
		add_line(scene.quads, at - way - way, at - way, 3 * fUnit, kFlame,
			0.9f * scene.alpha);
		add_line(scene.quads, at - way, at + way, 6.5f * fUnit, kInk,
			scene.alpha);
		add_line(scene.quads, at - way, at + way, 4 * fUnit, color,
			scene.alpha);
	}
}


void
TankField::_DrawBooms(Scene& scene)
{
	for (size_t i = 0; i < fBooms.size(); i++) {
		const T::Blast& blast = fBooms[i].blast;
		const float share = progress(scene.now, fBooms[i].start, kBoomTime);
		const float grown = ease_out(std::min(1.0f, share * 2.5f));
		const float left = share < 0.5f ? 1 : 2 * (1 - share);
		const float alpha = scene.alpha * left;
		const float size = 2 * blast.radius * grown * fUnit;
		const BPoint at = _At(blast.x, blast.y);
		if (size < 2)
			continue;
		const rgb_color outer = blast.color == T::kNobody ? kFlame
			: to_color(tank_color(blast.color, true));
		if (fOld) {
			const float kSizes[] = { 1, 0.88f, 0.62f };
			const rgb_color colors[] = { kOldRim, kOldFire, kOldCore };
			for (int j = 0; j < 3; j++) {
				const float side = size * kSizes[j];
				scene.quads.push_back(make_quad(kQuadFill, centered(at.x,
					at.y, side, side), colors[j], alpha, side / 2));
			}
			continue;
		}
		scene.quads.push_back(make_quad(kQuadGlow, centered(at.x, at.y,
			size * 0.8f, size * 0.8f), outer, 0.8f * alpha, size * 0.4f,
			size * 0.14f + 1));
		const rgb_color middle = blast.color == T::kNobody ? kSpark
			: to_color(tank_color(blast.color, false));
		scene.quads.push_back(make_quad(kQuadFill, centered(at.x, at.y,
			size * 0.72f, size * 0.72f), middle, alpha, size * 0.36f));
		scene.quads.push_back(make_quad(kQuadFill, centered(at.x, at.y,
			size * 0.4f, size * 0.4f), kWhite, 0.9f * alpha, size * 0.2f));
	}
}


// #pragma mark - the texts of the old look


bool
TankField::_DrawBar(Scene& scene)
{
	const BRect board = Board();
	BRect frame = board;
	frame.bottom = frame.top + _Bar();
	scene.quads.push_back(make_quad(kQuadFill, frame, kPanelGray,
		scene.alpha));
	frame.top = frame.bottom - std::max(1.0f, fUnit);
	scene.quads.push_back(make_quad(kQuadFill, frame, kBlack, scene.alpha));

	const int turn = fGame.Turn();
	const T::Tank& tank = fGame.TankAt(turn);
	const T::Weapon& weapon = T::WeaponAt(tank.weapon);
	BString lines[4][3];
	const auto line = [](const char* text, int number) {
		BString result(text);
		result.ReplaceFirst("%number%", BString() << number);
		return result;
	};
	lines[0][0] = tank_name(turn);
	lines[0][1] = line(B_TRANSLATE("Angle: %number%"), tank.angle);
	lines[0][2] = line(B_TRANSLATE("Power: %number%"), tank.power);
	lines[1][0] = item_name(tank.weapon);
	if (tank.weapon != 0)
		lines[1][0] << ": " << tank.stock[tank.weapon];
	lines[1][1] = line(B_TRANSLATE("Blast radius: %number%"), weapon.radius);
	lines[1][2] = line(B_TRANSLATE("Damage: %number%"), weapon.damage);
	lines[2][0] = line(B_TRANSLATE("Hull: %number%"), tank.health);
	const int shield = tank.shield != T::kNobody ? tank.shield
		: fGame.BestShield(turn);
	if (shield == T::kNobody)
		lines[2][1] = B_TRANSLATE("No shield");
	else {
		lines[2][1] = item_name(T::kWeaponCount + shield);
		lines[2][1] << ": " << tank.stock[T::kWeaponCount + shield];
	}
	lines[2][2] = line(B_TRANSLATE("Shield energy: %number%"),
		tank.strength);
	lines[3][0] = money_text(tank.money);
	lines[3][1] = line(B_TRANSLATE("Points: %number%"), tank.score);
	lines[3][2] = item_name(T::kParachute);
	lines[3][2] << ": " << tank.stock[T::kParachute];

	const float kLefts[] = { 10, 180, 400, 640 };
	const float kMost[] = { 160, 210, 230, 300 };
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 3; j++) {
			rgb_color color = kBlack;
			if (i == 0 && j == 0)
				color = turn == 3 ? make_color(255, 236, 130)
					: turn == 0 ? make_color(16, 16, 150)
					: turn == 1 ? make_color(120, 6, 6)
					: make_color(4, 74, 4);
			if (!_Text(scene, lines[i][j], font_of(j == 0, 11 * fUnit),
					color, board.left + kLefts[i] * fUnit,
					board.top + (9 + 14.5f * j) * fUnit, kMost[i] * fUnit))
				return false;
		}
	}
	return true;
}


// #pragma mark - the shop


bool
TankField::_DrawShop(Scene& scene)
{
	const BRect board = Board();
	if (fOld) {
		scene.quads.push_back(make_quad(kQuadFill, board, kPanelGray,
			scene.alpha));
	} else {
		add_board(scene.quads, board, IsDark(), scene.alpha,
			BoardCorner());
	}
	const rgb_color ink = fOld ? kBlack
		: IsDark() ? make_color(234, 240, 247) : make_color(28, 36, 48);
	for (int i = 0; i < T::kItemCount; i++) {
		const BRect frame = _ItemFrame(i);
		if (begins_group(i) && !_Text(scene, item_group(i),
				font_of(true, 12 * fUnit), ink, frame.left + 2 * fUnit,
				frame.top - 12 * fUnit, frame.Width()))
			return false;
		if (!_DrawItem(scene, i))
			return false;
	}
	const BRect ready = _ReadyFrame();
	if (!_Text(scene, B_TRANSLATE("Click to buy. Click with the right "
				"button to give it back."), font_of(false, 12 * fUnit), ink,
			board.left + 20 * fUnit, (ready.top + ready.bottom) / 2,
			ready.left - board.left - 40 * fUnit))
		return false;

	// As R5's own blue button
	const float corner = fOld ? 0 : TileCorner(ready.Height());
	const rgb_color accent = ui_color(B_STATUS_BAR_COLOR);
	scene.quads.push_back(make_quad(kQuadFill, ready, accent, scene.alpha,
		corner));
	if (IsCursorShown() && fCursor == kReadyPlace)
		add_ring(scene.quads, ready, corner, scene.alpha);
	const char* text = B_TRANSLATE_COMMENT("Ready", "Done with shopping");
	return add_text(scene.atlas, scene.quads, text,
		fitting_font(font_of(true, 13 * fUnit), text,
			ready.Width() - 16 * fUnit), r5_label_color_on(accent),
		BPoint((ready.left + ready.right) / 2,
			(ready.top + ready.bottom) / 2), scene.alpha);
}


bool
TankField::_DrawItem(Scene& scene, int item)
{
	const T::Tank& tank = fGame.TankAt(fGame.Buyer());
	const T::Price& price = T::PriceOf(item);
	const BRect frame = _ItemFrame(item);
	const float corner = fOld ? 0 : TileCorner(frame.Height());
	const float middle = (frame.top + frame.bottom) / 2;
	const bool can = item == 0 || fGame.CanBuy(item);
	Scene faint = { scene.now, scene.alpha * (can ? 1 : 0.45f), scene.atlas,
		scene.quads };

	if (fOld) {
		scene.quads.push_back(make_quad(kQuadFill, frame, kBlack,
			scene.alpha));
		scene.quads.push_back(make_quad(kQuadFill, frame.InsetByCopy(1, 1),
			kPanelLight, scene.alpha));
	} else
		add_empty_cell(scene.quads, frame, IsDark(), scene.alpha, corner);
	if (!add_picture(scene.atlas, scene.quads, _Picture(scene, "item", item,
			32 * fUnit), BPoint(frame.left + 22 * fUnit, middle),
			faint.alpha))
		return false;

	const rgb_color ink = fOld ? kBlack
		: IsDark() ? make_color(234, 240, 247) : make_color(28, 36, 48);
	const float left = frame.left + 44 * fUnit;
	const float room = frame.right - left - 38 * fUnit;
	BString note(B_TRANSLATE("always free"));
	if (item != 0) {
		note = B_TRANSLATE_COMMENT("%count% for %price%",
			"\"3 for $2,500\"");
		note.ReplaceFirst("%count%", BString() << price.amount);
		note.ReplaceFirst("%price%", money_text(price.money));
	}
	if (!_Text(faint, item_name(item), font_of(true, 12 * fUnit), ink, left,
			middle - 8 * fUnit, room)
		|| !_Text(faint, note, font_of(false, 11 * fUnit), ink, left,
			middle + 9 * fUnit, room))
		return false;
	BString count;
	if (item == 0)
		count = "\xe2\x88\x9e";
	else if (tank.stock[item] > 0)
		count << tank.stock[item];
	const BFont font = font_of(true, 14 * fUnit);
	if (!_Text(scene, count, font, ink, frame.right - 10 * fUnit
			- font.StringWidth(count), middle, 36 * fUnit))
		return false;
	if (IsCursorShown() && fCursor == item)
		add_ring(scene.quads, frame, corner, scene.alpha);
	return true;
}
