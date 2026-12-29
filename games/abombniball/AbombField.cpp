/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of Abombniball.
 */


#include "AbombField.h"

#include <Catalog.h>
#include <InterfaceDefs.h>

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>

#include <Atlas.h>
#include <GameDrawing.h>
#include <GamePictures.h>

#include "AbombLevels.h"
#include "AbombPictures.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Field"


using namespace AbombPictures;
using namespace GameDrawing;
using namespace GamePictures;
using namespace GlassTiles;

typedef AbombGame A;


namespace {


// In units: one at a font size of 12 points
const float kNewStep = 46;
const float kGap = 2;
const float kBoardPadding = 8;
const float kNewSide = A::kSide * kNewStep - kGap + 2 * kBoardPadding;
const float kOldStep = 32;
const float kOldSide = A::kSide * kOldStep;
const float kOldPanel = 144;
const float kSmallest = 0.7f;
	// of the size it likes

const bigtime_t kGoneTime = 260000;
const bigtime_t kNoteTime = 900000;
const bigtime_t kRefuseTime = 300000;
const bigtime_t kFallTime = 550000;
const bigtime_t kBlastTime = 650000;
const float kMostAtOnce = 0.05f;
	// seconds: after a long pause between two frames
const int kHurry = 5;
	// seconds: from here on the bomb ticks

const rgb_color kPlainLight = { 226, 233, 242, 255 };
const rgb_color kPlainDark = { 122, 136, 158, 255 };
const rgb_color kLeaf = { 70, 172, 98, 255 };
const rgb_color kRose = { 226, 84, 90, 255 };
const rgb_color kViolet = { 147, 91, 208, 255 };
const rgb_color kBlack = { 0, 0, 0, 255 };
const rgb_color kFrameBlue = { 42, 42, 226, 255 };
const rgb_color kFrameLight = { 104, 104, 255, 255 };
const rgb_color kFrameDark = { 0, 0, 132, 255 };
const rgb_color kLetters = { 255, 240, 120, 255 };
const uint32_t kArrowInk = 0xff4a3300;


rgb_color
tile_color(int tile, bool dark)
{
	switch (tile) {
		case A::kSolid:
			return dark ? kPlainDark : kPlainLight;
		case A::kBlue:
			return kR5Blue;
		case A::kGreen:
			return kLeaf;
		case A::kRed:
			return kRose;
		case A::kTwice:
		case A::kOnce:
			return kViolet;
	}
	return kGold;
}


BFont
bold_font(float size)
{
	BFont font(be_bold_font);
	font.SetSize(std::max(6.0f, roundf(size)));
	return font;
}


}	// namespace


AbombField::AbombField()
	:
	ActionField("Abombniball", kNewSide, kNewSide),
	fLevel(0),
	fBest(0),
	fOld(false),
	fUnit(1),
	fStep(kNewStep),
	fSide(kNewStep - kGap)
{
	Start(0, 0);
}


AbombField::~AbombField()
{
	StopAndJoin();
}


void
AbombField::Start(int level, int64 best)
{
	Change change(this);
	fLevel = std::max(0, std::min(level, kAbombLevelCount - 1));
	fBest = best;
	fGame.Start(kAbombLevels[fLevel]);
	fWaits = true;
	fJumpNext = false;
	fTicked = kHurry + 1;
	memset(fGone, 0, sizeof(fGone));
	memset(fGoneTile, 0, sizeof(fGoneTile));
	fDefusedAt = 0;
	fEarned = 0;
	fRefused = 0;
	fEndAt = 0;
	SetReady();
}


void
AbombField::SetOldLook(bool old)
{
	Change change(this);
	fOld = old;
	LayoutField();
	InvalidateLayout();
}


void
AbombField::Go(AbombGame::Direction direction, bool jump)
{
	if (HasCard())
		return;
	{
		Change change(this);
		if (fGame.IsOver())
			return;
		fGame.Go(direction, jump || fJumpNext);
		fJumpNext = false;
		if (fWaits) {
			fWaits = false;
			Report(kBegun);
		}
	}
	Run();
}


void
AbombField::ToggleJump()
{
	Change change(this);
	if (fGame.IsOver())
		return;
	if (fGame.Jumps() == 0)
		fRefused = system_time();
	fJumpNext = !fJumpNext && fGame.Jumps() > 0;
}


void
AbombField::PauseOrGoOn()
{
	LockScene();
	const bool waits = fWaits;
	UnlockScene();
	// The clock only starts with a move.
	if (!waits)
		TogglePause();
}


AbombField::Status
AbombField::GetStatus()
{
	LockScene();
	const Status status = { fWaits, fGame.CountBombs() - fGame.Active(),
		kAbombLevels[fLevel].jumps > 0, fGame.Jumps(), fGame.Points(),
		fGame.End() };
	UnlockScene();
	return status;
}


// #pragma mark - the game goes on


void
AbombField::_Play(bigtime_t now, float passed)
{
	unsigned char before[A::kSide * A::kSide];
	for (int i = 0; i < A::kSide * A::kSide; i++)
		before[i] = fGame.TileAt(i % A::kSide, i / A::kSide);
	const int active = fGame.Active();
	const int points = fGame.Points();

	unsigned events = fGame.Advance(std::min(passed, kMostAtOnce));
	for (int i = 0; i < A::kSide * A::kSide; i++) {
		if (before[i] != A::kHole
			&& fGame.TileAt(i % A::kSide, i / A::kSide) == A::kHole) {
			fGone[i] = now;
			fGoneTile[i] = before[i];
		}
	}
	if ((events & A::kDefused) != 0) {
		const A::Bomb& bomb = fGame.BombAt(active);
		fDefusedAt = now;
		fDefusedWhere.Set(bomb.x, bomb.y);
		fEarned = fGame.Points() - points;
		fTicked = kHurry + 1;
	}
	if ((events & A::kNoJumps) != 0)
		fRefused = now;
	if (fGame.IsOver()) {
		fEndAt = now;
		SetOver();
	} else {
		const int second = (int)ceilf(fGame.TimeLeft());
		if (second < fTicked) {
			fTicked = second;
			events |= kTick;
		}
	}
	if (events != 0)
		Report(events);
}


// Whether something still moves when the ball no longer does.
bool
AbombField::_IsShowing(bigtime_t now) const
{
	return (fEndAt != 0 && now < fEndAt + std::max(kBlastTime, kFallTime))
		|| (fDefusedAt != 0 && now < fDefusedAt + kNoteTime)
		|| (fRefused != 0 && now < fRefused + kRefuseTime);
}


bool
AbombField::DrawField(bigtime_t now, float alpha, Atlas& atlas,
	std::vector<Quad>& quads, SceneState& state)
{
	const float passed = Advance(now);
	if (IsRunningLocked()) {
		_Play(now, passed);
		state = kSceneMoving;
	}
	if (_IsShowing(now))
		state = kSceneMoving;
	else if (fWaits)
		state = kScenePulsing;

	Scene scene = { now, alpha, atlas, quads };
	if (fOld) {
		quads.push_back(make_quad(kQuadFill, fArea, kBlack, alpha));
		if (!_DrawPanel(scene))
			return false;
	} else
		add_board(quads, Board(), IsDark(), alpha, BoardCorner());
	if (!_DrawFloor(scene) || !_DrawBombs(scene))
		return false;
	_DrawTargets(scene);
	return _DrawBall(scene) && _DrawBlast(scene) && _DrawNotes(scene)
		&& (fWaits || DrawSign(alpha, atlas, quads));
}


// #pragma mark - layout


BSize
AbombField::PreferredSize()
{
	const float height = fOld ? kOldSide : kNewSide;
	return BSize(roundf((height + (fOld ? kOldPanel : 0)) * Unit()) - 1,
		roundf(height * Unit()) - 1);
}


BSize
AbombField::MinSize()
{
	const BSize size = PreferredSize();
	return BSize(roundf((size.width + 1) * kSmallest) - 1,
		roundf((size.height + 1) * kSmallest) - 1);
}


// Whole steps, so that every square has the same size, and everything else
// follows from the step: the largest one that has room.
AbombField::Shape
AbombField::_ShapeIn(float width, float height) const
{
	const float base = fOld ? kOldStep : kNewStep;
	float step = floorf(base * std::min(
		width / (fOld ? kOldSide + kOldPanel : kNewSide), height / (fOld ? kOldSide : kNewSide))) + 1;
	Shape shape;
	for (step = std::max(1.0f, step);; step--) {
		shape.unit = step / base;
		shape.step = step;
		shape.gap = fOld ? 0 : std::max(1.0f, floorf(kGap * shape.unit));
		shape.padding = fOld ? 0 : floorf(kBoardPadding * shape.unit);
		shape.board = A::kSide * step - shape.gap + 2 * shape.padding;
		shape.width = shape.board + (fOld ? kOldPanel : 0) * shape.unit;
		shape.height = shape.board;
		if (step <= 1 || (shape.width <= width && shape.height <= height))
			return shape;
	}
}


bool
AbombField::FittingSize(BSize& size)
{
	const Shape shape = _ShapeIn(size.width + 1, size.height + 1);
	size.Set(ceilf(shape.width) - 1, ceilf(shape.height) - 1);
	return true;
}


void
AbombField::LayoutField()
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
AbombField::_Middle(float x, float y) const
{
	return BPoint(fOrigin.x + x * fStep + fSide / 2,
		fOrigin.y + y * fStep + fSide / 2);
}


BRect
AbombField::_Square(int x, int y) const
{
	const float left = fOrigin.x + x * fStep;
	const float top = fOrigin.y + y * fStep;
	return BRect(left, top, left + fSide, top + fSide);
}


// #pragma mark - drawing


// `left` is how much of the square is still there, 1 for all of it.
bool
AbombField::_DrawTile(Scene& scene, int x, int y, int tile, float left) const
{
	const BPoint middle = _Middle(x, y);
	const float alpha = scene.alpha * left;
	BString key;
	if (fOld) {
		const int pixels = picture_side(scene.atlas, fSide);
		key.SetToFormat("plate|%d", tile);
		BRect source = find_picture(scene.atlas, key, pixels);
		if (!source.IsValid()) {
			source = make_picture(scene.atlas, key, draw_plate(tile, pixels),
				pixels);
		}
		if (left == 1) {
			return add_picture(scene.atlas, scene.quads, source, middle,
				alpha);
		}
		if (!source.IsValid())
			return false;
		scene.quads.push_back(image_quad(scene.atlas, source, middle.x,
			middle.y, left, alpha));
		return true;
	}

	const rgb_color color = tile_color(tile, IsDark());
	const TileLook look = { color, 1, kWhite };
	const float side = fSide * (0.4f + 0.6f * left);
	add_tile(scene.quads, centered(middle.x, middle.y, side, side), look,
		alpha, std::min(TileCorner(fSide), 6 * fUnit));
	if (tile == A::kTwice || tile == A::kOnce) {
		return add_text(scene.atlas, scene.quads,
			tile == A::kTwice ? "2" : "1", bold_font(18 * fUnit), kWhite,
			middle, alpha);
	}
	if (tile < A::kPush)
		return true;
	const bool flings = tile >= A::kFling;
	const int pixels = picture_side(scene.atlas, 32 * fUnit);
	key.SetToFormat("arrow|%d", tile);
	BRect source = find_picture(scene.atlas, key, pixels);
	if (!source.IsValid()) {
		source = make_picture(scene.atlas, key, draw_arrow(
			tile - (flings ? A::kFling : A::kPush), flings, kArrowInk,
			pixels), pixels);
	}
	return add_picture(scene.atlas, scene.quads, source, middle, alpha);
}


bool
AbombField::_DrawFloor(Scene& scene) const
{
	for (int i = 0; i < A::kSide * A::kSide; i++) {
		const int x = i % A::kSide;
		const int y = i / A::kSide;
		int tile = fGame.TileAt(x, y);
		float left = 1;
		if (tile == A::kHole) {
			if (fGone[i] == 0 || scene.now >= fGone[i] + kGoneTime)
				continue;
			tile = fGoneTile[i];
			left = 1 - progress(scene.now, fGone[i], kGoneTime);
		}
		if (!_DrawTile(scene, x, y, tile, left))
			return false;
	}
	return true;
}


bool
AbombField::_DrawBombs(Scene& scene) const
{
	const bool blasts = (fGame.End() & (A::kWrongBomb | A::kTooLate)) != 0;
	const float side = fOld ? fSide : 34 * fUnit;
	const int pixels = picture_side(scene.atlas, side);
	const float corner = fOld ? 0
		: std::min(TileCorner(fSide), 6 * fUnit);
	for (int i = fGame.Active(); i < fGame.CountBombs(); i++) {
		const A::Bomb& bomb = fGame.BombAt(i);
		const bool lit = i == fGame.Active();
		// The one that went off is gone.
		if (blasts && ((fGame.End() & A::kTooLate) != 0 ? lit
				: bomb.x == fGame.X() && bomb.y == fGame.Y()))
			continue;
		const float time = fGame.TimeLeft();
		const bool hurries = lit && time <= kHurry;
		if (lit || i == fGame.Active() + 1) {
			// The one that counts down has a strong ring, the next one a
			// thin one.
			const float beat = hurries ? 0.6f + 0.4f * cosf(time * 2 * M_PI)
				: 1;
			scene.quads.push_back(make_quad(kQuadRing,
				_Square(bomb.x, bomb.y), hurries ? kWrongRed : kTabYellow,
				(lit ? beat : 0.75f) * scene.alpha, corner, lit ? 3 : 1.5f));
		}
		BString key;
		key.SetToFormat("bomb|%d|%d", lit, fOld);
		BRect source = find_picture(scene.atlas, key, pixels);
		if (!source.IsValid()) {
			source = make_picture(scene.atlas, key,
				draw_bomb(lit, fOld, pixels), pixels);
		}
		const BPoint middle = _Middle(bomb.x, bomb.y);
		if (!add_picture(scene.atlas, scene.quads, source, middle,
				scene.alpha))
			return false;
		if (!lit)
			continue;
		BString seconds;
		seconds << (int)ceilf(time);
		if (!add_text(scene.atlas, scene.quads, seconds,
				bold_font((fOld ? 12 : 14) * fUnit), kWhite,
				middle + BPoint(-side / 32, side * 3 / 32), scene.alpha))
			return false;
	}
	return true;
}


// Where a jump would go
void
AbombField::_DrawTargets(Scene& scene) const
{
	if (!fJumpNext || fGame.IsOver())
		return;
	for (int i = 0; i < 4; i++) {
		const int x = fGame.X() + 2 * A::DX(i);
		const int y = fGame.Y() + 2 * A::DY(i);
		if (fGame.TileAt(x, y) == A::kHole)
			continue;
		const BPoint middle = _Middle(x, y);
		scene.quads.push_back(make_quad(kQuadRing, centered(middle.x,
			middle.y, fSide * 0.8f, fSide * 0.8f), kWhite, 0.9f * scene.alpha,
			fOld ? 0 : fSide * 0.4f, 2));
	}
}


bool
AbombField::_DrawBall(Scene& scene) const
{
	const unsigned end = fGame.End();
	const float way = fGame.Way();
	const float x = fGame.FromX() + (fGame.X() - fGame.FromX()) * way;
	const float y = fGame.FromY() + (fGame.Y() - fGame.FromY()) * way;
	BPoint middle = _Middle(x, y);
	float scale = 1;
	float alpha = scene.alpha;
	float height = 0;
	if (fGame.IsMoving() && fGame.IsJumping()) {
		height = sinf(way * M_PI);
		scale = 1 + 0.3f * height;
	}
	if (end == A::kFell) {
		const float t = progress(scene.now, fEndAt, kFallTime);
		scale = 1 - 0.8f * t;
		alpha *= 1 - t;
	} else if (end == A::kWrongBomb) {
		alpha *= 1 - progress(scene.now, fEndAt, kBlastTime / 3);
	}
	if (scene.now < fRefused + kRefuseTime) {
		const float t = progress(scene.now, fRefused, kRefuseTime);
		middle.x += 0.1f * fSide * sinf(t * 6 * M_PI) * (1 - t);
	}
	if (alpha <= 0)
		return true;

	int frame = 0;
	const int heading = fGame.Heading();
	if (fGame.IsMoving()) {
		// A quarter turn for each square
		frame = (int)(way * (fGame.IsJumping() ? 2 : 1) * kRollFrames)
			% kRollFrames;
		if (heading == A::kLeft || heading == A::kUp)
			frame = (kRollFrames - frame) % kRollFrames;
	}
	const bool down = heading == A::kUp || heading == A::kDown;
	const float side = fOld ? fSide : 34 * fUnit;
	const int pixels = picture_side(scene.atlas, side);
	BString key;
	key.SetToFormat("ball|%d|%d|%d", down, frame, fOld);
	BRect source = find_picture(scene.atlas, key, pixels);
	if (!source.IsValid()) {
		source = make_picture(scene.atlas, key,
			draw_ball(down, frame, fOld, pixels), pixels);
	}
	if (!source.IsValid())
		return false;
	if (end != A::kFell) {
		const float width = side * (fOld ? 0.72f : 1) * (1 - 0.25f * height);
		scene.quads.push_back(make_quad(kQuadShadow, centered(middle.x,
			middle.y + 2 * fUnit, width, width), kDarkSlate, 0.5f * alpha,
			width / 2, 3 + 4 * height));
	}
	if (fWaits) {
		// Here it is, before the first move
		const float beat = 0.5f + 0.5f * sinf(scene.now % 1600000
			/ 1600000.0f * 2 * M_PI);
		const float wide = side * (1.1f + 0.15f * beat);
		scene.quads.push_back(make_quad(kQuadRing, centered(middle.x,
			middle.y, wide, wide), kTabYellow, (1 - 0.6f * beat) * alpha,
			wide / 2, 2));
	}
	if (scale == 1) {
		return add_picture(scene.atlas, scene.quads, source, middle, alpha);
	}
	scene.quads.push_back(image_quad(scene.atlas, source, middle.x,
		middle.y - height * 0.3f * fSide, scale, alpha));
	return true;
}


bool
AbombField::_DrawBlast(Scene& scene) const
{
	if ((fGame.End() & (A::kWrongBomb | A::kTooLate)) == 0
		|| scene.now >= fEndAt + kBlastTime)
		return true;
	const float t = progress(scene.now, fEndAt, kBlastTime);
	const int frame = std::min(kBlastFrames - 1, (int)(t * kBlastFrames));
	const bool late = fGame.End() == A::kTooLate;
	const BPoint middle = late
		? _Middle(fGame.BombAt(fGame.Active()).x,
			fGame.BombAt(fGame.Active()).y)
		: _Middle(fGame.X(), fGame.Y());
	const int pixels = picture_side(scene.atlas, 2.6f * fSide);
	BString key;
	key.SetToFormat("blast|%d|%d", frame, fOld);
	BRect source = find_picture(scene.atlas, key, pixels);
	if (!source.IsValid()) {
		source = make_picture(scene.atlas, key,
			draw_blast(frame, fOld, pixels), pixels);
	}
	return add_picture(scene.atlas, scene.quads, source, middle,
		scene.alpha);
}


// A bomb that was defused: a ring, and the points that come up from it
bool
AbombField::_DrawNotes(Scene& scene) const
{
	if (fDefusedAt == 0 || scene.now >= fDefusedAt + kNoteTime)
		return true;
	const float t = progress(scene.now, fDefusedAt, kNoteTime);
	const float alpha = scene.alpha * std::min(1.0f, 3 * (1 - t));
	const BPoint middle = _Middle(fDefusedWhere.x, fDefusedWhere.y);
	const float wide = fSide * (0.7f + 1.1f * ease_out(t));
	scene.quads.push_back(make_quad(kQuadRing, centered(middle.x, middle.y,
		wide, wide), kTabYellow, (1 - t) * scene.alpha,
		fOld ? 0 : wide / 2, 2));
	BString text;
	text << "+" << fEarned;
	const BFont font = bold_font(13 * fUnit);
	const float height = 18 * fUnit;
	const float width = font.StringWidth(text) + 12 * fUnit;
	// Inside the board, also at its edges
	const BPoint at(std::max(Board().left + width / 2, std::min(middle.x,
			Board().right - width / 2)),
		std::max(Board().top + height / 2, middle.y
			- fSide * (0.8f + 0.4f * ease_out(t))));
	scene.quads.push_back(make_quad(kQuadFill, centered(at.x, at.y, width,
		height), kDarkSlate, 0.9f * alpha, fOld ? 0 : height / 2));
	return add_text(scene.atlas, scene.quads, text, font, kTabYellow, at,
		alpha);
}


// #pragma mark - the look of 2001


// Two frames beside the floor, with yellow words
bool
AbombField::_DrawPanel(Scene& scene) const
{
	const struct {
		const char*		name;
		int64			value;
	} kLines[4] = {
		{ B_TRANSLATE("Points"), fGame.Points() },
		{ B_TRANSLATE("Best"), std::max(fBest, (int64)fGame.Points()) },
		{ B_TRANSLATE("Level"), fLevel + 1 },
		{ B_TRANSLATE("Jumps"), fGame.Jumps() }
	};
	const float edge = std::max(2.0f, floorf(7 * fUnit));
	const float width = kOldPanel * fUnit;
	const float height = fArea.Height() / 2;
	for (int i = 0; i < 2; i++) {
		BRect frame(Board().right + floorf(8 * fUnit), fArea.top + i * height,
			fArea.right, fArea.top + (i + 1) * height);
		if (i == 1)
			frame.top += floorf(8 * fUnit);
		scene.quads.push_back(make_quad(kQuadFill, frame, kFrameDark,
			scene.alpha));
		BRect light(frame);
		light.right -= edge / 2;
		light.bottom -= edge / 2;
		scene.quads.push_back(make_quad(kQuadFill, light, kFrameLight,
			scene.alpha));
		light.left += edge / 2;
		light.top += edge / 2;
		scene.quads.push_back(make_quad(kQuadFill, light, kFrameBlue,
			scene.alpha));
		frame.InsetBy(edge, edge);
		scene.quads.push_back(make_quad(kQuadFill, frame, kBlack,
			scene.alpha));

		const float middle = (frame.left + frame.right) / 2;
		const float step = frame.Height() / 4;
		const bool jumps = kAbombLevels[fLevel].jumps > 0;
		for (int j = 0; j < (i == 0 || jumps ? 2 : 1); j++) {
			const BString name(kLines[2 * i + j].name);
			const BString value(BString() << kLines[2 * i + j].value);
			const BFont font = fitting_font(bold_font(14 * fUnit), name,
				width - 4 * edge);
			const float top = frame.top + (2 * j + 0.6f) * step;
			if (!add_text(scene.atlas, scene.quads, name, font, kLetters,
					BPoint(middle, top), scene.alpha)
				|| !add_text(scene.atlas, scene.quads, value,
					bold_font(18 * fUnit), kLetters,
					BPoint(middle, top + 0.75f * step), scene.alpha))
				return false;
		}
	}
	return true;
}


// #pragma mark - input


bool
AbombField::FieldKey(char key)
{
	// A held key goes on, but it does not use up the jumps.
	const bool jump = (modifiers() & B_SHIFT_KEY) != 0;
	int direction = -1;
	switch (tolower(key)) {
		case B_LEFT_ARROW:
		case 'a':
			direction = A::kLeft;
			break;
		case B_RIGHT_ARROW:
		case 'd':
			direction = A::kRight;
			break;
		case B_UP_ARROW:
		case 'w':
			direction = A::kUp;
			break;
		case B_DOWN_ARROW:
		case 's':
			direction = A::kDown;
			break;
		case B_SPACE:
			if (!IsKeyRepeat())
				ToggleJump();
			return true;
		case 'p':
			if (!IsKeyRepeat())
				PauseOrGoOn();
			return true;
		default:
			return false;
	}
	if (!jump || !IsKeyRepeat())
		Go((A::Direction)direction, jump);
	return true;
}


// A square beside the ball is a step, the one after it a jump.
void
AbombField::FieldMouseDown(BPoint where, uint32)
{
	const int x = (int)floorf((where.x - fOrigin.x) / fStep);
	const int y = (int)floorf((where.y - fOrigin.y) / fStep);
	LockScene();
	const int dx = x - fGame.X();
	const int dy = y - fGame.Y();
	UnlockScene();
	const int far = std::max(abs(dx), abs(dy));
	if ((dx != 0 && dy != 0) || far < 1 || far > 2)
		return;
	Go(dx < 0 ? A::kLeft : dx > 0 ? A::kRight : dy < 0 ? A::kUp : A::kDown,
		far == 2);
}
