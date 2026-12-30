/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of BeBattle.
 */


#include "BattleField.h"

#include <Bitmap.h>

#include <math.h>
#include <string.h>

#include <algorithm>

#include <GameDrawing.h>


using namespace BattlePictures;
using namespace GameDrawing;
using namespace GlassTiles;


namespace {


typedef BattleGame B;

// The new look, in units
const float kBoardPadding = 8;
const float kGap = 2;
const float kNewStep = 34;
const float kSpace = 10;
const float kSideWidth = 186;
const float kWhoHeight = 68;
const float kQueueHeight = 46;
const float kActionSpace = 6;
const float kNewWidth = 490 + kSpace + kSideWidth;
const float kNewHeight = 490 + kSpace + kQueueHeight;

// The look of 1999, in its own pixels
const float kOldStep = 32;
const float kOldWidth = 584;
const float kOldHeight = 448;
const float kOldButton = 64;
const float kOldBoxHeight = 298;

const float kSmallest = 0.62f;
	// as GameField

const bigtime_t kRefuseTime = 320000;
const bigtime_t kPace = 110000;
	// a step of a walk
const bigtime_t kGoTime = 320000;
const bigtime_t kRaiseTime = 200000;
const bigtime_t kStayTime = 450000;
const bigtime_t kNoteTime = 900000;
const bigtime_t kHitTime = 260000;
const bigtime_t kFallTime = 400000;
const bigtime_t kThinkTime = 350000;
const float kLunge = 0.3f;

const rgb_color kInk = { 0x33, 0x41, 0x55, 255 };
const rgb_color kInkDark = { 0xe2, 0xe8, 0xf0, 255 };
const rgb_color kText = { 0x14, 0x14, 0x14, 255 };
const rgb_color kTextDark = { 0xea, 0xf0, 0xf7, 255 };
const rgb_color kMuted = { 0x5b, 0x64, 0x72, 255 };
const rgb_color kMutedDark = { 0xa9, 0xb3, 0xc2, 255 };
const rgb_color kHealthy = { 0x5f, 0xd0, 0x7a, 255 };
const rgb_color kWeak = { 0xff, 0xc2, 0x1a, 255 };
const rgb_color kIce = { 0x78, 0xe6, 0xf0, 255 };

const rgb_color kOldLight = { 214, 214, 214, 255 };
const rgb_color kOldDark = { 180, 177, 180, 255 };
const rgb_color kOldPanel = { 216, 216, 216, 255 };
const rgb_color kOldEdge = { 154, 154, 154, 255 };
const rgb_color kOldBar = { 50, 150, 255, 255 };
const rgb_color kOldGreen = { 0, 255, 0, 255 };
const rgb_color kOldRed = { 255, 0, 0, 255 };


float
between(float from, float to, float share)
{
	return from + (to - from) * share;
}


// 0 at the start, 1 at the end, slow at both
float
glide(float t)
{
	return t * t * (3 - 2 * t);
}


}	// namespace


BattleField::BattleField()
	:
	GameField("BeBattle", kNewWidth, kNewHeight),
	fOld(false),
	fComputer(true),
	fAction(B::kMove),
	fHoverX(B::kNobody),
	fHoverY(B::kNobody),
	fCursorX(B::kSide / 2),
	fCursorY(B::kSide / 2),
	fRefused(0),
	fBusy(false),
	fTurnStart(0),
	fTurn(),
	fPlan(),
	fHeard(0),
	fUnit(1),
	fStep(kNewStep),
	fSide(kNewStep - kGap)
{
}


BattleField::~BattleField()
{
	StopAndJoin();
}


void
BattleField::Start(int groups, uint32 seed)
{
	Change change(this);
	fGame.Start(groups, seed);
	fBusy = false;
	fAction = B::kMove;
}


bool
BattleField::Restore(const BattleGame::Unit* units, int count, uint32 random)
{
	Change change(this);
	fBusy = false;
	fAction = B::kMove;
	return fGame.Restore(units, count, random);
}


void
BattleField::SetOldLook(bool old)
{
	Change change(this);
	fOld = old;
	LayoutField();
	InvalidateLayout();
}


void
BattleField::SetComputer(bool plays)
{
	Change change(this);
	fComputer = plays;
}


bool
BattleField::IsBusy()
{
	LockScene();
	const bool busy = fBusy;
	UnlockScene();
	return busy;
}


bool
BattleField::IsComputersTurn() const
{
	return fComputer && fGame.Active() != B::kNobody
		&& fGame.UnitAt(fGame.Active()).player == B::kRed;
}


bool
BattleField::_CanPlay() const
{
	return !fBusy && fGame.Active() != B::kNobody && !IsComputersTurn();
}


void
BattleField::PlayComputer()
{
	if (IsBusy() || !IsComputersTurn())
		return;
	int action;
	int x;
	int y;
	fGame.Choose(action, x, y);
	_Do(action, x, y, kThinkTime);
}


void
BattleField::_Do(int action, int x, int y, bigtime_t pause)
{
	{
		Change change(this);
		std::vector<B::Unit> before;
		for (int i = 0; i < fGame.CountUnits(); i++)
			before.push_back(fGame.UnitAt(i));
		const std::vector<int> order = fGame.Order();
		if (!fGame.Do(action, x, y, fTurn)) {
			fRefused = system_time();
			return;
		}
		fBefore = before;
		fOrderBefore = order;
		fBusy = true;
		fTurnStart = 0;
		fHeard = 0;
		fAction = action;
		_MakePlan(pause);
		// The next one is where the keyboard starts from.
		if (fGame.Active() != B::kNobody) {
			fCursorX = fGame.UnitAt(fGame.Active()).x;
			fCursorY = fGame.UnitAt(fGame.Active()).y;
		}
	}
	Listener()->FieldChanged();
}


// #pragma mark - a turn, as it is shown


void
BattleField::_MakePlan(bigtime_t pause)
{
	const B::Unit& unit = fBefore[fTurn.unit];
	const B::Action& what = B::ActionFor(unit.kind, fTurn.action);
	const int far = B::Distance(fTurn.fromX, fTurn.fromY, fTurn.toX,
		fTurn.toY);
	const bool moves = what.target == B::kEmptySquare;
	Plan plan = {};
	plan.standX = fTurn.fromX;
	plan.standY = fTurn.fromY;
	plan.flies = what.target == B::kEnemy && !what.near && what.most > 0;
	plan.start = pause;
	plan.arrive = pause;
	if (moves) {
		plan.standX = fTurn.toX;
		plan.standY = fTurn.toY;
		plan.arrive += std::max((bigtime_t)240000,
			std::min(kPace * (far + 1), (bigtime_t)560000));
	} else if (what.near) {
		// Beside its enemy, on the side it comes from
		plan.standX = fTurn.toX
			+ (fTurn.fromX > fTurn.toX || fTurn.toX == 0 ? 1 : -1);
		plan.standY = fTurn.toY;
		plan.arrive += kGoTime;
	}
	plan.throwAt = plan.arrive + (moves ? 0 : kRaiseTime);
	plan.impact = plan.throwAt;
	if (plan.flies) {
		plan.impact += std::max((bigtime_t)180000,
			std::min((bigtime_t)far * 60000, (bigtime_t)420000));
	} else if (!moves)
		plan.impact += 80000;
	plan.leave = plan.impact + (moves ? 0 : kStayTime);
	plan.home = plan.leave
		+ (what.near && what.effect != B::kExplode ? kGoTime : 0);
	plan.end = plan.home + 60000;
	if (!moves && what.target != B::kNoTarget)
		plan.end = std::max(plan.end, plan.impact + kNoteTime);
	if (fTurn.poison > 0) {
		plan.poison = plan.home + 60000;
		plan.end = std::max(plan.end, plan.poison + kNoteTime);
	}
	fPlan = plan;
}


void
BattleField::_Sound(uint32 sound, bigtime_t at, bigtime_t time)
{
	if (time >= at && (fHeard & sound) == 0) {
		fHeard |= sound;
		Report(sound);
	}
}


void
BattleField::_ShowTurn(bigtime_t now, SceneState& state)
{
	if (!fBusy)
		return;
	state = kSceneMoving;
	if (fTurnStart == 0)
		fTurnStart = now;
	const bigtime_t time = now - fTurnStart;
	const B::Action& what = B::ActionFor(fBefore[fTurn.unit].kind,
		fTurn.action);
	if (what.target == B::kEmptySquare)
		_Sound(kStepSound, fPlan.arrive - 200000, time);
	else if (what.target != B::kNoTarget) {
		if (fPlan.flies)
			_Sound(kShotSound, fPlan.throwAt, time);
		if (fTurn.change > 0)
			_Sound(kHealSound, fPlan.impact, time);
		else if (fTurn.change < 0)
			_Sound(kHitSound, fPlan.impact, time);
		else
			_Sound(kMagicSound, fPlan.throwAt, time);
	}
	const bool fell = fTurn.target != B::kNobody
		&& !fGame.IsAlive(fTurn.target);
	if (fell)
		_Sound(kFallSound, fPlan.impact + kHitTime, time);
	else if (fPlan.poison > 0 && !fGame.IsAlive(fTurn.unit))
		_Sound(kFallSound, fPlan.poison + kHitTime, time);
	if (time >= fPlan.end) {
		fBusy = false;
		fAction = B::kMove;
		Report(kTurnDone);
	}
}


BattleGame::Unit
BattleField::_UnitAt(int index, bigtime_t time) const
{
	if (!fBusy)
		return fGame.UnitAt(index);
	B::Unit unit = fBefore[index];
	int health = unit.health;
	if (index == fTurn.target && time >= fPlan.impact) {
		// Its health follows below: poison comes later.
		unit = fGame.UnitAt(index);
		health = std::min(health + fTurn.change, (int)B::kFullHealth);
	}
	if (index == fTurn.unit) {
		if (time >= fPlan.impact)
			health = std::min(health + fTurn.ownChange, (int)B::kFullHealth);
		if (fPlan.poison > 0 && time >= fPlan.poison)
			health -= fTurn.poison;
		if (time >= fPlan.home)
			unit.stunned = 0;
	}
	unit.health = std::max(0, health);
	return unit;
}


BattleField::Look
BattleField::_LookAt(int index, bigtime_t time) const
{
	const B::Unit unit = _UnitAt(index, time);
	Look look = { (float)unit.x, (float)unit.y, kIdle,
		unit.player == B::kRed, 1 };
	if (!fBusy) {
		const bigtime_t refused = system_time() - fRefused;
		if (index == fGame.Active() && refused < kRefuseTime) {
			look.x += 0.12f * sinf(refused * 6 * M_PI / kRefuseTime)
				* (1 - (float)refused / kRefuseTime);
		}
		return look;
	}

	bigtime_t felt = 0;
	if (index == fTurn.unit) {
		look.x = fTurn.fromX;
		look.y = fTurn.fromY;
		const bool goes = fPlan.standX != fTurn.fromX
			|| fPlan.standY != fTurn.fromY;
		if (fTurn.toX != fTurn.fromX)
			look.flipped = fTurn.toX < fTurn.fromX;
		if (time < fPlan.arrive) {
			const float share = progress(time, fPlan.start,
				fPlan.arrive - fPlan.start);
			if (goes && unit.kind == B::kWizard) {
				// It vanishes, and is there.
				look.alpha = fabsf(1 - 2 * share);
				if (share >= 0.5f) {
					look.x = fPlan.standX;
					look.y = fPlan.standY;
				}
			} else if (goes) {
				look.x = between(look.x, fPlan.standX, glide(share));
				look.y = between(look.y, fPlan.standY, glide(share));
			}
			if (goes && share > 0) {
				look.frame = time / kPace % 2 == 0 ? kWalkOne : kWalkTwo;
				if (unit.kind == B::kWizard)
					look.frame = kReady;
			}
		} else if (time < fPlan.leave) {
			look.x = fPlan.standX;
			look.y = fPlan.standY;
			look.frame = time < fPlan.throwAt ? kReady : kStrike;
			if (fTurn.target != B::kNobody && fTurn.target != index) {
				// Beside its enemy it looks at it.
				look.flipped = fTurn.toX < fPlan.standX
					|| (fTurn.toX == fPlan.standX && look.flipped);
				const float push = progress(time, fPlan.impact - 80000,
					80000) - progress(time, fPlan.impact + 60000, 200000);
				look.x += push * kLunge * (look.flipped ? -1 : 1);
			}
			if (fTurn.target == B::kNobody)
				look.frame = kIdle;
		} else if (time < fPlan.home) {
			const float share = progress(time, fPlan.leave,
				fPlan.home - fPlan.leave);
			if (unit.kind == B::kWizard) {
				look.alpha = fabsf(1 - 2 * share);
				if (share < 0.5f) {
					look.x = fPlan.standX;
					look.y = fPlan.standY;
				}
			} else {
				look.x = between(fPlan.standX, fTurn.fromX, glide(share));
				look.y = between(fPlan.standY, fTurn.fromY, glide(share));
				look.frame = time / kPace % 2 == 0 ? kWalkOne : kWalkTwo;
			}
		} else if (fTurn.target == B::kNobody || fTurn.ownChange < 0) {
			// It stays where it went to.
			look.x = fPlan.standX;
			look.y = fPlan.standY;
		}
		if (fTurn.ownChange < 0)
			felt = fPlan.impact;
		else if (fPlan.poison > 0 && time >= fPlan.poison)
			felt = fPlan.poison;
	} else if (index == fTurn.target && fTurn.change < 0)
		felt = fPlan.impact;

	if (felt > 0 && time >= felt) {
		if (time < felt + kHitTime) {
			look.frame = kHit;
			look.x += 0.08f * sinf((time - felt) * 6 * M_PI / kHitTime);
		} else if (unit.health == 0) {
			look.frame = kDown;
			look.alpha = 1 - progress(time, felt + kHitTime + 100000,
				kFallTime);
		}
	}
	if (fBefore[index].health == 0)
		look.alpha = 0;
	return look;
}


// #pragma mark - layout


BSize
BattleField::PreferredSize()
{
	return BSize(roundf((fOld ? kOldWidth : kNewWidth) * Unit()) - 1,
		roundf((fOld ? kOldHeight : kNewHeight) * Unit()) - 1);
}


BSize
BattleField::MinSize()
{
	const BSize size = PreferredSize();
	return BSize(roundf((size.width + 1) * kSmallest) - 1,
		roundf((size.height + 1) * kSmallest) - 1);
}


// Whole steps, so that every square has the same size, and everything else
// follows from the step: the largest one that has room.
BattleField::Shape
BattleField::_ShapeIn(float width, float height) const
{
	const float base = fOld ? kOldStep : kNewStep;
	float step = floorf(base * std::min(
		width / (fOld ? kOldWidth : kNewWidth), height / (fOld ? kOldHeight : kNewHeight))) + 1;
	Shape shape;
	for (step = std::max(1.0f, step);; step--) {
		shape.unit = step / base;
		shape.step = step;
		shape.gap = fOld ? 0 : std::max(1.0f, floorf(kGap * shape.unit));
		shape.padding = fOld ? 0 : floorf(kBoardPadding * shape.unit);
		shape.board = B::kSide * step - shape.gap + 2 * shape.padding;
		shape.width = shape.board + (fOld ? kOldWidth - kOldHeight
			: kSpace + kSideWidth) * shape.unit;
		shape.height = shape.board
			+ (fOld ? 0 : (kSpace + kQueueHeight) * shape.unit);
		if (step <= 1 || (shape.width <= width && shape.height <= height))
			return shape;
	}
}


bool
BattleField::FittingSize(BSize& size)
{
	const Shape shape = _ShapeIn(size.width + 1, size.height + 1);
	size.Set(ceilf(shape.width) - 1, ceilf(shape.height) - 1);
	return true;
}


void
BattleField::LayoutField()
{
	const Shape shape = _ShapeIn(Room().Width(), Room().Height());
	fUnit = shape.unit;
	fStep = shape.step;
	fSide = fStep - shape.gap;
	const float left = floorf((Room().Width() - shape.width) / 2);
	const float top = floorf((Room().Height() - shape.height) / 2);
	fArea.Set(left, top, left + shape.width, top + shape.height);
	SetBoard(BRect(left, top, left + shape.board, top + shape.board));
	fOrigin.Set(left + shape.padding, top + shape.padding);
}


BPoint
BattleField::_Middle(float x, float y) const
{
	return BPoint(fOrigin.x + x * fStep + fSide / 2,
		fOrigin.y + y * fStep + fSide / 2);
}


BRect
BattleField::_Square(int x, int y) const
{
	const float left = fOrigin.x + x * fStep;
	const float top = fOrigin.y + y * fStep;
	return BRect(left, top, left + fSide, top + fSide);
}


bool
BattleField::_SquareAt(BPoint where, int& x, int& y) const
{
	x = (int)floorf((where.x - fOrigin.x) / fStep);
	y = (int)floorf((where.y - fOrigin.y) / fStep);
	return x >= 0 && x < B::kSide && y >= 0 && y < B::kSide;
}


// In units, from the left top of what is beside the board
BRect
BattleField::_SideFrame(float left, float top, float right, float bottom)
	const
{
	const float x = Board().right + (fOld ? 0 : kSpace * fUnit);
	return BRect(x + left * fUnit, fArea.top + top * fUnit,
		x + right * fUnit, fArea.top + bottom * fUnit);
}


BRect
BattleField::_ActionFrame(int action) const
{
	if (fOld) {
		const float left = 4 + action % 2 * 65;
		const float top = 100 + action / 2 * 65;
		return _SideFrame(left, top, left + kOldButton, top + kOldButton);
	}
	const float first = kWhoHeight + kSpace;
	const float room = Board().Height() / fUnit - first;
	const float height = (room - (B::kActionCount - 1) * kActionSpace)
		/ B::kActionCount;
	const float top = first + action * (height + kActionSpace);
	return _SideFrame(0, top, kSideWidth, top + height);
}


// The square that the mouse or the keyboard is on
bool
BattleField::_Pointed(int& x, int& y) const
{
	x = IsCursorShown() ? fCursorX : fHoverX;
	y = IsCursorShown() ? fCursorY : fHoverY;
	return x != B::kNobody;
}


// #pragma mark - pictures


// The place of a picture made before, and its side in pixels of the screen
BRect
BattleField::_Picture(Atlas& atlas, const BString& key, int& side) const
{
	BString name(key);
	name << "|" << side;
	return atlas.Find(name);
}


static BRect
add_picture(Atlas& atlas, const BString& key, const Pixels& pixels, int side)
{
	BBitmap bitmap(BRect(0, 0, side - 1, side - 1), B_RGBA32);
	if (bitmap.InitCheck() != B_OK)
		return BRect();
	for (int y = 0; y < side; y++) {
		memcpy((uint8*)bitmap.Bits() + y * bitmap.BytesPerRow(),
			&pixels[y * side], side * sizeof(uint32_t));
	}
	BString name(key);
	name << "|" << side;
	return atlas.AddPicture(name, &bitmap);
}


static int
pixels_for(const Atlas& atlas, float side)
{
	return std::max(1, (int)roundf(side * atlas.Scale()));
}


bool
BattleField::_AddPicture(Scene& scene, BRect source, BPoint middle,
	float alpha) const
{
	if (!source.IsValid())
		return false;
	// On whole pixels, so that it stays sharp
	const float scale = scene.atlas.Scale();
	const BSize size = scene.atlas.SizeOf(source);
	const float left = roundf((middle.x - size.width / 2) * scale) / scale;
	const float top = roundf((middle.y - size.height / 2) * scale) / scale;
	scene.quads.push_back(image_quad(scene.atlas, source,
		left + size.width / 2, top + size.height / 2, 1,
		alpha * scene.alpha));
	return true;
}


bool
BattleField::_AddFigure(Scene& scene, int kind,
	BattlePictures::Frame frame, int player,
	bool flipped, float side, BPoint middle, float alpha) const
{
	int pixels = pixels_for(scene.atlas, side);
	BString key;
	key.SetToFormat("figure|%d|%d|%d|%d", kind, frame, player, flipped);
	BRect source = _Picture(scene.atlas, key, pixels);
	if (!source.IsValid()) {
		source = add_picture(scene.atlas, key,
			draw_figure(kind, frame, player, flipped, pixels), pixels);
	}
	return _AddPicture(scene, source, middle, alpha);
}


bool
BattleField::_AddPiece(Scene& scene, int kind, int player, float side,
	BPoint middle, float alpha) const
{
	int pixels = pixels_for(scene.atlas, side);
	BString key;
	key.SetToFormat("piece|%d|%d", kind, player);
	BRect source = _Picture(scene.atlas, key, pixels);
	if (!source.IsValid()) {
		source = add_picture(scene.atlas, key,
			draw_piece(kind, player, pixels), pixels);
	}
	scene.quads.push_back(make_quad(kQuadShadow, centered(middle.x,
		middle.y + 1, side, side), kDarkSlate, 0.45f * alpha * scene.alpha,
		side / 2, 2));
	return _AddPicture(scene, source, middle, alpha);
}


bool
BattleField::_AddSign(Scene& scene, Sign sign, rgb_color color, float side,
	BPoint middle) const
{
	int pixels = pixels_for(scene.atlas, side);
	const uint32_t value = 0xff000000 | (uint32_t)color.red << 16
		| (uint32_t)color.green << 8 | color.blue;
	BString key;
	key.SetToFormat("sign|%d|%06x", sign, (unsigned)(value & 0xffffff));
	BRect source = _Picture(scene.atlas, key, pixels);
	if (!source.IsValid()) {
		source = add_picture(scene.atlas, key,
			draw_sign(sign, value, pixels), pixels);
	}
	return _AddPicture(scene, source, middle, 1);
}


bool
BattleField::_AddFlyingSign(Scene& scene, Sign sign, float side,
	BPoint middle, float alpha) const
{
	int pixels = pixels_for(scene.atlas, side);
	BString key;
	key.SetToFormat("flying|%d|%d", sign, fOld);
	BRect source = _Picture(scene.atlas, key, pixels);
	if (!source.IsValid()) {
		source = add_picture(scene.atlas, key,
			draw_flying_sign(sign, fOld, pixels), pixels);
	}
	return _AddPicture(scene, source, middle, alpha);
}


// From `left` on, smaller when it is wider than `width`
bool
BattleField::_AddLabel(Scene& scene, const char* text, BFont font,
	rgb_color color, float left, float middle, float width) const
{
	if (text[0] == '\0')
		return true;
	const BRect source = scene.atlas.Text(text,
		fitting_font(font, text, width), color);
	if (!source.IsValid())
		return false;
	return _AddPicture(scene, source, BPoint(left
		+ scene.atlas.SizeOf(source).width / 2, middle), 1);
}


// A number that comes up from a fighter and fades
bool
BattleField::_AddNote(Scene& scene, const char* text, rgb_color color,
	int unit, bigtime_t start) const
{
	if (scene.time < start || scene.time >= start + kNoteTime)
		return true;
	const float t = progress(scene.time, start, kNoteTime);
	const float alpha = scene.alpha * std::min(1.0f, 3 * (1 - t));
	const Look look = _LookAt(unit, scene.time);
	const BPoint middle = _Middle(roundf(look.x), look.y)
		- BPoint(0, fSide * (0.35f + 0.45f * ease_out(t)));
	BFont font(be_bold_font);
	font.SetSize(std::max(6.0f, roundf(13 * fUnit)));
	const float height = 18 * fUnit;
	const float width = std::max(height, font.StringWidth(text)
		+ 12 * fUnit);
	scene.quads.push_back(make_quad(kQuadFill, centered(middle.x, middle.y,
		width, height), color, 0.94f * alpha, height / 2));
	return add_text(scene.atlas, scene.quads, text, font, kWhite, middle,
		alpha);
}


// #pragma mark - both looks


bool
BattleField::_DrawUnit(Scene& scene, int index) const
{
	const B::Unit unit = _UnitAt(index, scene.time);
	if (!fBusy && unit.health == 0)
		return true;
	const Look look = _LookAt(index, scene.time);
	if (look.alpha <= 0)
		return true;
	const BPoint middle = _Middle(look.x, look.y);
	if (fOld) {
		return _AddFigure(scene, unit.kind, look.frame, unit.player,
			look.flipped, fSide, middle, look.alpha);
	}

	const float side = 28 * fSide / 32;
	if (!_AddPiece(scene, unit.kind, unit.player, side, middle, look.alpha))
		return false;
	const float alpha = look.alpha * scene.alpha;
	const float width = side * 22 / 28;
	const float height = side * 4 / 28;
	BRect bar = centered(middle.x, middle.y + side / 2 + side / 28, width,
		height);
	scene.quads.push_back(make_quad(kQuadFill, bar, kDarkSlate,
		0.65f * alpha, height / 2));
	if (unit.health > 0) {
		bar.right = bar.left + std::max(height, width * unit.health
			/ B::kFullHealth);
		scene.quads.push_back(make_quad(kQuadFill, bar,
			unit.health < 4 ? kWeak : kHealthy, alpha, height / 2));
	}
	// A dot for each thing that was put on it
	const struct {
		int8_t		on;
		rgb_color	color;
	} kDots[] = {
		{ unit.poisoned, { 120, 196, 80, 255 } }, { unit.stunned, kWeak },
		{ unit.slow, kIce }, { unit.fast, kWhite }
	};
	const float dot = side * 8 / 28;
	float x = middle.x + side / 2 - dot / 3;
	for (size_t i = 0; i < sizeof(kDots) / sizeof(kDots[0]); i++) {
		if (!kDots[i].on)
			continue;
		const float y = middle.y - side / 2 + dot / 3;
		scene.quads.push_back(make_quad(kQuadFill, centered(x, y, dot, dot),
			kDarkSlate, alpha, dot / 2));
		scene.quads.push_back(make_quad(kQuadFill, centered(x, y, dot * 0.7f,
			dot * 0.7f), kDots[i].color, alpha, dot / 2));
		x -= dot * 0.9f;
	}
	return true;
}


bool
BattleField::_DrawUnits(Scene& scene) const
{
	const int front = fBusy ? fTurn.unit : fGame.Active();
	for (int i = 0; i < fGame.CountUnits(); i++) {
		if (i != front && !_DrawUnit(scene, i))
			return false;
	}
	return front == B::kNobody || _DrawUnit(scene, front);
}


// What flies, and what it does
bool
BattleField::_DrawTurn(Scene& scene) const
{
	if (!fBusy)
		return true;
	const B::Unit& unit = fBefore[fTurn.unit];
	const Sign sign = sign_for(unit.kind, fTurn.action);
	const float side = fSide * (fOld ? 26.0f / 32 : 0.75f);
	if (fPlan.flies && scene.time >= fPlan.throwAt
		&& scene.time < fPlan.impact) {
		const float t = progress(scene.time, fPlan.throwAt,
			fPlan.impact - fPlan.throwAt);
		if (!_AddFlyingSign(scene, sign, side,
				_Middle(between(fTurn.fromX, fTurn.toX, t),
					between(fTurn.fromY, fTurn.toY, t)), 1))
			return false;
	}
	if (fTurn.action != B::kMove && scene.time >= fPlan.impact
		&& scene.time < fPlan.impact + kStayTime) {
		const float t = progress(scene.time, fPlan.impact, kStayTime);
		if (!_AddFlyingSign(scene, sign, side,
				_Middle(fTurn.toX, fTurn.toY)
					+ BPoint(0, fTurn.change == 0 ? -0.3f * fSide * t : 0),
				std::min(1.0f, 2 * (1 - t))))
			return false;
	}

	BString note;
	if (fTurn.target != B::kNobody && fTurn.change != 0) {
		note.SetToFormat("%+d", fTurn.change);
		if (!_AddNote(scene, note, fTurn.change < 0 ? kWrongRed
				: rgb_color(make_color(40, 140, 70)), fTurn.target,
				fPlan.impact))
			return false;
	}
	if (fTurn.ownChange != 0) {
		note.SetToFormat("%+d", fTurn.ownChange);
		if (!_AddNote(scene, note, fTurn.ownChange < 0 ? kWrongRed
				: rgb_color(make_color(40, 140, 70)), fTurn.unit,
				fPlan.impact))
			return false;
	}
	const B::Action& what = B::ActionFor(unit.kind, fTurn.action);
	if (what.effect == B::kConvert && !fTurn.worked
		&& !_AddNote(scene, fTexts.missed, kSlate, fTurn.target,
			fPlan.impact))
		return false;
	if (what.effect == B::kStun && fTurn.worked
		&& !_AddNote(scene, fTexts.stunned, kSlate, fTurn.target,
			fPlan.impact + kStayTime))
		return false;
	if (fPlan.poison > 0) {
		note.SetToFormat("-%d", fTurn.poison);
		if (!_AddNote(scene, note, make_color(72, 140, 48), fTurn.unit,
				fPlan.poison))
			return false;
	}
	return true;
}


bool
BattleField::DrawField(bigtime_t now, float alpha, Atlas& atlas,
	std::vector<Quad>& quads, SceneState& state)
{
	_ShowTurn(now, state);
	if (now - fRefused < kRefuseTime)
		state = kSceneMoving;
	Scene scene = { now, fBusy ? now - fTurnStart : 0, alpha, atlas, quads };
	return (fOld ? _DrawOldLook(scene) : _DrawNewLook(scene))
		&& _DrawTurn(scene);
}


// #pragma mark - the new look


bool
BattleField::_DrawNewLook(Scene& scene) const
{
	add_board(scene.quads, Board(), IsDark(), scene.alpha, BoardCorner());
	const bool plays = _CanPlay();
	const int active = fBusy ? (int)B::kNobody : fGame.Active();
	const float corner = std::min(TileCorner(fSide), 5 * fUnit);
	int pointX;
	int pointY;
	const bool pointed = _Pointed(pointX, pointY) && plays;
	const B::Action* what = plays
		? &B::ActionFor(fGame.UnitAt(active).kind, fAction) : NULL;
	for (int y = 0; y < B::kSide; y++) {
		for (int x = 0; x < B::kSide; x++) {
			const BRect frame = _Square(x, y);
			add_empty_cell(scene.quads, frame, IsDark(), scene.alpha,
				corner);
			if (!plays)
				continue;
			const B::Unit& unit = fGame.UnitAt(active);
			if (what->range > 0 && fGame.FindUnit(x, y) == B::kNobody
				&& B::Distance(unit.x, unit.y, x, y) <= what->range) {
				scene.quads.push_back(make_quad(kQuadFill, frame, kR5Blue,
					0.34f * scene.alpha, corner));
			}
		}
	}
	if (active != B::kNobody) {
		scene.quads.push_back(make_quad(kQuadRing, _Square(
			fGame.UnitAt(active).x, fGame.UnitAt(active).y), kR5Blue,
			scene.alpha, corner, 2));
	}
	if (plays) {
		// Who can be helped, and where the pointer is
		const bool helps = what->target != B::kEmptySquare
			&& what->target != B::kEnemy;
		for (int i = 0; i < fGame.CountUnits(); i++) {
			const B::Unit& unit = fGame.UnitAt(i);
			if (helps && fGame.IsAlive(i)
				&& fGame.CanDo(fAction, unit.x, unit.y)) {
				scene.quads.push_back(make_quad(kQuadRing,
					_Square(unit.x, unit.y), kWeak, 0.55f * scene.alpha,
					corner, 2));
			}
		}
	}
	if (pointed && fGame.CanDo(fAction, pointX, pointY)) {
		scene.quads.push_back(make_quad(kQuadRing, _Square(pointX, pointY),
			kWeak, scene.alpha, corner, 2));
	}
	if (IsCursorShown() && plays) {
		add_ring(scene.quads, _Square(fCursorX, fCursorY), corner,
			scene.alpha);
	}
	return _DrawWho(scene) && _DrawActions(scene) && _DrawQueue(scene)
		&& _DrawUnits(scene);
}


bool
BattleField::_DrawWho(Scene& scene) const
{
	const BRect frame = _SideFrame(0, 0, kSideWidth, kWhoHeight);
	add_board(scene.quads, frame, IsDark(), scene.alpha, BoardCorner());
	int index = fBusy ? fTurn.unit : fGame.Active();
	int x;
	int y;
	if (!fBusy && _Pointed(x, y) && fGame.FindUnit(x, y) != B::kNobody)
		index = fGame.FindUnit(x, y);
	if (index == B::kNobody)
		return true;
	const B::Unit unit = _UnitAt(index, scene.time);
	const float middle = (frame.top + frame.bottom) / 2;
	if (!_AddPiece(scene, unit.kind, unit.player, 44 * fUnit,
			BPoint(frame.left + 32 * fUnit, middle), 1))
		return false;

	BString effects;
	const struct {
		int8_t			on;
		const BString&	name;
	} kEffects[] = {
		{ unit.poisoned, fTexts.poisoned }, { unit.stunned, fTexts.stunned },
		{ unit.slow, fTexts.slow }, { unit.fast, fTexts.fast }
	};
	for (size_t i = 0; i < sizeof(kEffects) / sizeof(kEffects[0]); i++) {
		if (kEffects[i].on)
			effects << (effects.IsEmpty() ? "" : ", ") << kEffects[i].name;
	}
	const float left = frame.left + 64 * fUnit;
	const float width = frame.right - 10 * fUnit - left;
	const rgb_color text = IsDark() ? kTextDark : kText;
	BFont name(be_bold_font);
	name.SetSize(std::max(6.0f, roundf(14 * fUnit)));
	BFont plain(be_plain_font);
	plain.SetSize(std::max(6.0f, roundf(12 * fUnit)));
	const float step = 17 * fUnit;
	const float first = middle - (effects.IsEmpty() ? step / 2 : step);
	return _AddLabel(scene, fTexts.kinds[unit.kind], name, text, left, first,
			width)
		&& _AddLabel(scene, fTexts.health[unit.health], plain, text, left,
			first + step, width)
		&& _AddLabel(scene, effects, plain, IsDark() ? kMutedDark : kMuted,
			left, first + 2 * step, width);
}


bool
BattleField::_DrawActions(Scene& scene) const
{
	const int index = fBusy ? fTurn.unit : fGame.Active();
	if (index == B::kNobody)
		return true;
	const int kind = fGame.UnitAt(index).kind;
	const bool plays = _CanPlay();
	BFont bold(be_bold_font);
	bold.SetSize(std::max(6.0f, roundf(12 * fUnit)));
	BFont small(be_plain_font);
	small.SetSize(std::max(6.0f, roundf(11 * fUnit)));
	// The widest line sets the size of all six.
	const float room = (kSideWidth - 48) * fUnit;
	for (int i = 0; i < B::kActionCount; i++)
		small = fitting_font(small, fTexts.lines[kind][i], room);
	for (int i = 0; i < B::kActionCount; i++) {
		const BRect frame = _ActionFrame(i);
		const bool on = i == fAction;
		const float corner = TileCorner(frame.Height());
		if (on) {
			scene.quads.push_back(make_quad(kQuadFill, frame, kR5Blue,
				scene.alpha, corner));
		} else {
			scene.quads.push_back(make_quad(kQuadFill, frame, kWhite,
				(IsDark() ? 0.08f : 0.62f) * scene.alpha, corner));
		}
		const float middle = (frame.top + frame.bottom) / 2;
		const float left = frame.left + 40 * fUnit;
		const size_t first = scene.quads.size();
		if (!_AddSign(scene, sign_for(kind, i),
				on ? kWhite : IsDark() ? kInkDark : kInk, 20 * fUnit,
				BPoint(frame.left + 20 * fUnit, middle))
			|| !_AddLabel(scene, fTexts.actions[kind][i], bold,
				on ? kWhite : IsDark() ? kTextDark : kText, left,
				middle - 8 * fUnit, room)
			|| !_AddLabel(scene, fTexts.lines[kind][i], small,
				on ? kWhite : IsDark() ? kMutedDark : kMuted, left,
				middle + 8 * fUnit, room))
			return false;
		// They wait for the turn of who clicks.
		if (!plays && !on) {
			for (size_t j = first; j < scene.quads.size(); j++)
				scene.quads[j].color[3] *= 0.5f;
		}
	}
	return true;
}


bool
BattleField::_DrawQueue(Scene& scene) const
{
	const BRect frame(fArea.left, fArea.bottom - kQueueHeight * fUnit,
		fArea.right, fArea.bottom);
	add_board(scene.quads, frame, IsDark(), scene.alpha, BoardCorner());
	BFont bold(be_bold_font);
	bold.SetSize(std::max(6.0f, roundf(12 * fUnit)));
	const float middle = (frame.top + frame.bottom) / 2;
	if (!_AddLabel(scene, fTexts.next, bold, IsDark() ? kTextDark : kText,
			frame.left + 12 * fUnit, middle, 120 * fUnit))
		return false;
	const float side = 26 * fUnit;
	const float step = 35 * fUnit;
	float x = frame.left + 12 * fUnit + 13 * fUnit
		+ std::min(120 * fUnit, bold.StringWidth(fTexts.next)) + side / 2;
	const std::vector<int> order = fBusy ? fOrderBefore : fGame.Order();
	for (size_t i = 0; i < order.size()
			&& x + side / 2 <= frame.right - 10 * fUnit; i++) {
		const B::Unit unit = _UnitAt(order[i], scene.time);
		if (unit.health == 0)
			continue;
		if (i == 0) {
			scene.quads.push_back(make_quad(kQuadRing, centered(x, middle,
				side + 4 * fUnit, side + 4 * fUnit), kR5Blue, scene.alpha,
				side / 2 + 2 * fUnit, 2));
		}
		if (!_AddPiece(scene, unit.kind, unit.player, side,
				BPoint(x, middle), 1))
			return false;
		x += step;
	}
	return true;
}


// #pragma mark - the look of 1999


bool
BattleField::_DrawOldBox(Scene& scene, int index, float top) const
{
	const B::Unit unit = _UnitAt(index, scene.time);
	if (!_AddFigure(scene, unit.kind, kIdle, unit.player, false,
			kOldButton * fUnit, _SideFrame(4, top, 68, top + 64).LeftTop()
				+ BPoint(32 * fUnit, 32 * fUnit), 1)
		|| !_AddFlyingSign(scene, kSignHeart, 16 * fUnit,
			_SideFrame(12, top + 74, 12, top + 74).LeftTop(), 1))
		return false;
	BRect bar = _SideFrame(24, top + 68, 130, top + 80);
	scene.quads.push_back(make_quad(kQuadFill, bar, kOldEdge, scene.alpha));
	bar.InsetBy(1, 1);
	scene.quads.push_back(make_quad(kQuadFill, bar, kWhite, scene.alpha));
	bar.right = bar.left + bar.Width() * unit.health / B::kFullHealth;
	scene.quads.push_back(make_quad(kQuadFill, bar, kOldBar, scene.alpha));

	const struct {
		int8_t		on;
		Sign		sign;
	} kEffects[] = {
		{ unit.fast, kSignSpeed }, { unit.slow, kSignSlow },
		{ unit.stunned, kSignStar }, { unit.poisoned, kSignPoison }
	};
	for (int i = 0; i < 4; i++) {
		if (!kEffects[i].on)
			continue;
		const float x = 84 + i % 2 * 30;
		const float y = top + 18 + i / 2 * 30;
		if (!_AddFlyingSign(scene, kEffects[i].sign, 26 * fUnit,
				_SideFrame(x, y, x, y).LeftTop(), 1))
			return false;
	}
	return true;
}


bool
BattleField::_DrawOldLook(Scene& scene) const
{
	for (int y = 0; y < B::kSide; y++) {
		for (int x = 0; x < B::kSide; x++) {
			scene.quads.push_back(make_quad(kQuadFill, _Square(x, y),
				(x + y) % 2 == 0 ? kOldLight : kOldDark, scene.alpha));
		}
	}
	const BRect panel(Board().right, fArea.top, fArea.right, fArea.bottom);
	scene.quads.push_back(make_quad(kQuadFill, panel, kOldPanel,
		scene.alpha));
	const float boxes[2][2] = { { 1, kOldBoxHeight - 1 },
		{ kOldBoxHeight + 1, kOldHeight - 1 } };
	for (int i = 0; i < 2; i++) {
		// A light line inside a dark one, as in those days
		BRect box = _SideFrame(1, boxes[i][0], 135, boxes[i][1]);
		scene.quads.push_back(make_quad(kQuadFill, box, kOldEdge,
			scene.alpha));
		box.InsetBy(1, 1);
		scene.quads.push_back(make_quad(kQuadFill, box, kWhite,
			scene.alpha));
		box.left += 1;
		box.top += 1;
		scene.quads.push_back(make_quad(kQuadFill, box, kOldPanel,
			scene.alpha));
	}

	const bool plays = _CanPlay();
	int x;
	int y;
	const bool pointed = _Pointed(x, y);
	const int index = fBusy ? fTurn.unit : fGame.Active();
	if (index != B::kNobody) {
		const int kind = fGame.UnitAt(index).kind;
		if (!_DrawOldBox(scene, index, 4))
			return false;
		for (int i = 0; i < B::kActionCount; i++) {
			const BRect frame = _ActionFrame(i);
			const Sign sign = sign_for(kind, i);
			int pixels = pixels_for(scene.atlas, frame.Width());
			BString key;
			key.SetToFormat("button|%d|%d", sign, i == fAction);
			BRect source = _Picture(scene.atlas, key, pixels);
			if (!source.IsValid()) {
				source = add_picture(scene.atlas, key,
					draw_button(sign, i == fAction, pixels), pixels);
			}
			if (!_AddPicture(scene, source, frame.LeftTop()
					+ BPoint(frame.Width() / 2, frame.Height() / 2), 1))
				return false;
		}
		// The lower box: the one that is pointed at, and the action
		int other = fBusy ? fTurn.target : (int)B::kNobody;
		if (!fBusy && pointed)
			other = fGame.FindUnit(x, y);
		if (other != B::kNobody
			&& !_DrawOldBox(scene, other, kOldBoxHeight + 4))
			return false;
		BFont bold(be_bold_font);
		bold.SetSize(std::max(6.0f, roundf(12 * fUnit)));
		BFont plain(be_plain_font);
		plain.SetSize(std::max(6.0f, roundf(12 * fUnit)));
		const BString lines[4] = { fTexts.actions[kind][fAction],
			fTexts.reaches[kind][fAction], fTexts.rests[kind][fAction],
			fTexts.effects[kind][fAction] };
		for (int i = 0; i < 4; i++) {
			// The last one stays as far from the frame as they all do at
			// the left.
			const float y = 391 + i * 14;
			const BRect line = _SideFrame(5, y, 131, y);
			if (!_AddLabel(scene, lines[i], i == 0 ? bold : plain, kText,
					line.left, line.top, line.Width()))
				return false;
		}
	}

	if (!fBusy && index != B::kNobody) {
		const BRect square = _Square(fGame.UnitAt(index).x,
			fGame.UnitAt(index).y);
		scene.quads.push_back(make_quad(kQuadFill, square, kText,
			scene.alpha, 5 * fUnit));
		BRect inside(square);
		inside.InsetBy(1, 1);
		scene.quads.push_back(make_quad(kQuadFill, inside, kWhite,
			scene.alpha, 4 * fUnit));
	}
	if (pointed && plays) {
		scene.quads.push_back(make_quad(kQuadFill, _Square(x, y),
			fGame.CanDo(fAction, x, y) ? kOldGreen : kOldRed,
			0.3f * scene.alpha));
	}
	return _DrawUnits(scene);
}


// #pragma mark - input


void
BattleField::_ActAt(int x, int y)
{
	// Once a turn is shown, only this thread starts the next one.
	if (!IsBusy() && _CanPlay())
		_Do(fAction, x, y, 0);
}


void
BattleField::_ChooseAction(int action)
{
	if (IsBusy() || !_CanPlay())
		return;
	if (action == B::kWait) {
		_Do(action, 0, 0, 0);
		return;
	}
	Change change(this);
	fAction = action;
}


void
BattleField::StepAction(int32 step)
{
	if (IsBusy() || !_CanPlay())
		return;
	Change change(this);
	fAction = (fAction + step + B::kActionCount) % B::kActionCount;
}


void
BattleField::FieldMouseDown(BPoint where, uint32 buttons)
{
	if ((buttons & B_PRIMARY_MOUSE_BUTTON) == 0)
		return;
	int x;
	int y;
	if (_SquareAt(where, x, y)) {
		_ActAt(x, y);
		return;
	}
	for (int i = 0; i < B::kActionCount; i++) {
		if (_ActionFrame(i).Contains(where))
			_ChooseAction(i);
	}
}


void
BattleField::MouseMoved(BPoint where, uint32 transit,
	const BMessage* /*dragMessage*/)
{
	int x;
	int y;
	if (transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW
		|| !_SquareAt(where, x, y)) {
		x = B::kNobody;
		y = B::kNobody;
	}
	if (x == fHoverX && y == fHoverY)
		return;
	Change change(this);
	fHoverX = x;
	fHoverY = y;
}


bool
BattleField::FieldKey(char key)
{
	if (key < '1' || key >= '1' + B::kActionCount)
		return false;
	if (!IsKeyRepeat())
		_ChooseAction(key - '1');
	return true;
}


void
BattleField::MoveCursor(int32 dx, int32 dy)
{
	Change change(this);
	fCursorX = std::max((int32)0, std::min(fCursorX + dx, (int32)B::kSide - 1));
	fCursorY = std::max((int32)0, std::min(fCursorY + dy, (int32)B::kSide - 1));
}


void
BattleField::PressCursor()
{
	_ActAt(fCursorX, fCursorY);
}
