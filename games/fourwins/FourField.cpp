/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The field of 4 Wins.
 */


#include "FourField.h"

#include <InterfaceDefs.h>

#include <math.h>

#include <algorithm>


using namespace GlassTiles;


namespace {


typedef FourGame F;

const float kStep = 66;
const float kGap = 2;
const float kPadding = 8;
const float kDrop = 62;
const float kWidth = F::kWide * kStep - kGap + 2 * kPadding;
const float kHeight = F::kHigh * kStep - kGap + 2 * kPadding + kDrop;
	// a hole of 64, and a disc of 58 in it

const float kDiscInset = 3;
const float kRingInset = 9;
const float kFourRing = 4;

const float kRowTime = 0.13f;
	// seconds for the first row; it falls faster and faster
const float kBounce = 0.05f;
	// of the way that it fell
const float kBounceTime = 0.16f;
const bigtime_t kThinkTime = 450000;
const bigtime_t kLookTime = 800000;
	// at the four, before the card comes

const rgb_color kDiscColors[] = { { 255, 194, 26, 255 },
	{ 0, 132, 255, 255 } };


}	// namespace


FourField::FourField()
	:
	GameField("4 Wins", kWidth, kHeight),
	fComputer(true),
	fHoverColumn(-1),
	fCursorColumn(F::kWide / 2),
	fHint(-1),
	fBusy(false),
	fPause(0),
	fFallStart(0),
	fDown(false),
	fUnit(1),
	fStep(kStep),
	fSide(kStep - kGap)
{
}


FourField::~FourField()
{
	StopAndJoin();
}


void
FourField::Start(int first)
{
	Change change(this);
	fGame.Start(first);
	fBusy = false;
	fHint = -1;
}


bool
FourField::Restore(int first, const std::string& moves)
{
	Change change(this);
	fBusy = false;
	fHint = -1;
	return fGame.Restore(first, moves);
}


// #pragma mark - turns


void
FourField::SetComputer(bool plays)
{
	Change change(this);
	fComputer = plays;
}


bool
FourField::IsComputersTurn() const
{
	return fComputer && !fGame.IsOver() && fGame.Turn() == F::kBlue;
}


bool
FourField::IsBusy()
{
	LockScene();
	const bool busy = fBusy;
	UnlockScene();
	return busy;
}


bool
FourField::_CanPlay() const
{
	return !fBusy && !fGame.IsOver() && !IsComputersTurn();
}


void
FourField::PlayComputer(FourGame::Level level, uint32& random)
{
	if (!IsBusy() && IsComputersTurn())
		_Play(fGame.Choose(level, random), kThinkTime);
}


void
FourField::_PlayPerson(int column)
{
	LockScene();
	const bool can = _CanPlay();
	UnlockScene();
	if (can)
		_Play(column, 0);
}


void
FourField::_Play(int column, bigtime_t pause)
{
	{
		Change change(this);
		if (!fGame.Play(column))
			return;
		fHint = -1;
		fBusy = true;
		fPause = pause;
		fFallStart = 0;
		fDown = false;
	}
	Listener()->FieldChanged();
}


bool
FourField::CanTakeBack() const
{
	// The first disc of the computer stays.
	return !fGame.IsOver() && fGame.Count()
		> (fComputer && fGame.First() == F::kBlue ? 1 : 0);
}


bool
FourField::TakeBack()
{
	if (IsBusy() || !CanTakeBack())
		return false;
	Change change(this);
	fHint = -1;
	do {
		fGame.TakeBack();
	} while (IsComputersTurn());
	return true;
}


void
FourField::ShowHint(uint32& random)
{
	LockScene();
	const bool can = _CanPlay();
	UnlockScene();
	if (!can)
		return;
	const int column = fGame.Choose(F::kHard, random);
	Change change(this);
	fHint = column;
	fCursorColumn = column;
}


// #pragma mark - input


int
FourField::_ColumnAt(BPoint where) const
{
	// Also above the board
	const int column = (int)floorf((where.x - fOrigin.x) / fStep);
	return column >= 0 && column < F::kWide && where.y <= Board().bottom
		? column : -1;
}


int
FourField::_PointedColumn() const
{
	return IsCursorShown() ? fCursorColumn : fHoverColumn;
}


void
FourField::MouseMoved(BPoint where, uint32 transit,
	const BMessage* /*dragMessage*/)
{
	const int column = transit == B_EXITED_VIEW || transit == B_OUTSIDE_VIEW
		? -1 : _ColumnAt(where);
	if (column == fHoverColumn)
		return;
	Change change(this);
	fHoverColumn = column;
}


void
FourField::FieldMouseDown(BPoint where, uint32 buttons)
{
	if ((buttons & B_PRIMARY_MOUSE_BUTTON) != 0)
		_PlayPerson(_ColumnAt(where));
}


bool
FourField::FieldKey(char key)
{
	if (key < '1' || key >= '1' + F::kWide)
		return false;
	if (!IsKeyRepeat())
		_PlayPerson(key - '1');
	return true;
}


void
FourField::MoveCursor(int32 dx, int32 dy)
{
	if (dy > 0 && !IsKeyRepeat()) {
		PressCursor();
		return;
	}
	Change change(this);
	fCursorColumn = std::max(0, std::min(fCursorColumn + (int)dx,
		F::kWide - 1));
}


void
FourField::PressCursor()
{
	_PlayPerson(fCursorColumn);
}


// #pragma mark - layout


// Whole steps, so that every hole has the same size, and everything else
// follows from the step: the largest one that has room.
FourField::Shape
FourField::_ShapeIn(float width, float height) const
{
	float step = floorf(kStep * std::min(width / kWidth, height / kHeight))
		+ 1;
	Shape shape;
	for (step = std::max(1.0f, step);; step--) {
		shape.unit = step / kStep;
		shape.step = step;
		shape.gap = std::max(1.0f, floorf(kGap * shape.unit));
		shape.padding = floorf(kPadding * shape.unit);
		shape.drop = floorf(kDrop * shape.unit);
		shape.width = F::kWide * step - shape.gap + 2 * shape.padding;
		shape.height = shape.drop + F::kHigh * step - shape.gap
			+ 2 * shape.padding;
		if (step <= 1 || (shape.width <= width && shape.height <= height))
			return shape;
	}
}


bool
FourField::FittingSize(BSize& size)
{
	const Shape shape = _ShapeIn(size.width + 1, size.height + 1);
	size.Set(shape.width - 1, shape.height - 1);
	return true;
}


void
FourField::LayoutField()
{
	const Shape shape = _ShapeIn(Room().Width(), Room().Height());
	fUnit = shape.unit;
	fStep = shape.step;
	fSide = fStep - shape.gap;
	const float left = floorf((Room().Width() - shape.width) / 2);
	const float top = floorf((Room().Height() - shape.height) / 2)
		+ shape.drop;
	SetBoard(BRect(left, top, left + shape.width,
		top + shape.height - shape.drop));
	fOrigin.Set(left + shape.padding, top + shape.padding);
}


BRect
FourField::_Hole(int column, float row) const
{
	const float left = fOrigin.x + column * fStep;
	const float top = fOrigin.y + (F::kHigh - 1 - row) * fStep;
	return BRect(left, top, left + fSide, top + fSide);
}


// Of the disc above the board
float
FourField::_WaitingTop() const
{
	return floorf(Board().top - (kDrop * fUnit + fSide) / 2);
}


// Beside the four, so that it stays in view: above or below it.
BRect
FourField::CardArea() const
{
	int lowest = F::kHigh;
	int highest = -1;
	for (int row = 0; row < F::kHigh; row++) {
		for (int column = 0; column < F::kWide; column++) {
			if (fGame.IsWinning(column, row)) {
				lowest = std::min(lowest, row);
				highest = row;
			}
		}
	}
	if (highest < 0)
		return Board();
	BRect above(Board());
	above.top -= kDrop * fUnit;
	above.bottom = _Hole(0, highest).top;
	BRect below(Board());
	below.top = _Hole(0, lowest).bottom;
	return above.Height() >= below.Height() ? above : below;
}


// #pragma mark - drawing


void
FourField::_AddDisc(std::vector<Quad>& quads, BRect hole, int player,
	float alpha) const
{
	hole.InsetBy(roundf(kDiscInset * fUnit), roundf(kDiscInset * fUnit));
	const TileLook look = { kDiscColors[player], 1, kWhite };
	add_tile(quads, hole, look, alpha, hole.Width() / 2);
	// The edge of its flat middle: dark, with light below it
	hole.InsetBy(roundf(kRingInset * fUnit), roundf(kRingInset * fUnit));
	const float width = std::max(1.0f, roundf(1.5f * fUnit));
	quads.push_back(make_quad(kQuadRing, hole.OffsetByCopy(0, 1), kWhite,
		0.35f * alpha, hole.Width() / 2, width));
	quads.push_back(make_quad(kQuadRing, hole, kDarkSlate, 0.22f * alpha,
		hole.Width() / 2, width));
}


// Where a disc in this column would come to lie
void
FourField::_AddGoal(std::vector<Quad>& quads, int column, bool hint,
	float alpha) const
{
	BRect hole = _Hole(column, fGame.Height(column));
	hole.InsetBy(roundf(kDiscInset * fUnit), roundf(kDiscInset * fUnit));
	quads.push_back(make_quad(kQuadFill, hole, kDiscColors[fGame.Turn()],
		0.5f * alpha, hole.Width() / 2));
	if (hint) {
		quads.push_back(make_quad(kQuadRing, hole, kWhite, alpha,
			hole.Width() / 2, std::max(2.0f, 3 * fUnit)));
	}
}


float
FourField::_FallingRow(bigtime_t now, SceneState& state)
{
	const int row = fGame.Height(fGame.Moves().back() - '0') - 1;
	if (!fBusy)
		return row;
	state = kSceneMoving;
	if (fFallStart == 0)
		fFallStart = now + fPause;
	const float start = F::kHigh - 1 + (fOrigin.y - _WaitingTop()) / fStep;
	const float way = start - row;
	const float length = kRowTime * sqrtf(way);
	const float time = (now - fFallStart) / 1000000.0f;
	if (time <= 0)
		return start;
	if (time < length)
		return start - way * (time / length) * (time / length);
	if (!fDown) {
		fDown = true;
		Report(kDiscDown);
	}
	const float bounce = (time - length) / kBounceTime;
	if (bounce < 1)
		return row + 4 * kBounce * way * bounce * (1 - bounce);
	if (fGame.Winner() == F::kNobody
		|| now >= fFallStart + (bigtime_t)((length + kBounceTime) * 1000000)
			+ kLookTime) {
		fBusy = false;
		Report(kTurnDone);
	}
	return row;
}


bool
FourField::DrawField(bigtime_t now, float alpha, Atlas& /*atlas*/,
	std::vector<Quad>& quads, SceneState& state)
{
	const bool dark = IsDark();
	const float round = fSide / 2;
	const int last = fGame.Count() > 0 ? fGame.Moves().back() - '0' : -1;
	const float lastRow = last >= 0 ? _FallingRow(now, state) : 0;
	const bool plays = _CanPlay();
	const int pointed = _PointedColumn() >= 0 ? _PointedColumn() : fHint;
	const bool shows = plays && pointed >= 0;

	add_board(quads, Board(), dark, alpha, BoardCorner());
	for (int column = 0; column < F::kWide; column++) {
		const bool lit = shows && column == pointed;
		for (int row = 0; row < F::kHigh; row++) {
			const BRect hole = _Hole(column, row);
			add_empty_cell(quads, hole, dark, alpha, round);
			if (lit && row >= fGame.Height(column)) {
				quads.push_back(make_quad(kQuadFill, hole,
					kDiscColors[fGame.Turn()], 0.24f * alpha, round));
			}
			const int player = fGame.At(column, row);
			if (player == F::kNobody
				|| (column == last && row == fGame.Height(column) - 1))
				continue;
			_AddDisc(quads, hole, player, alpha);
		}
	}
	if (last >= 0)
		_AddDisc(quads, _Hole(last, lastRow), 1 - fGame.Turn(), alpha);

	if (shows) {
		// The next disc waits above its column, and shows where it goes.
		BRect hole = _Hole(pointed, 0);
		hole.OffsetTo(hole.left, _WaitingTop());
		const bool fits = fGame.CanPlay(pointed);
		_AddDisc(quads, hole, fGame.Turn(), fits ? alpha : 0.35f * alpha);
		if (fits)
			_AddGoal(quads, pointed, false, alpha);
		if (fHint >= 0)
			_AddGoal(quads, fHint, true, alpha);
	}

	if (fGame.Winner() == F::kNobody || (fBusy && !fDown))
		return true;
	for (int column = 0; column < F::kWide; column++) {
		for (int row = 0; row < F::kHigh; row++) {
			if (!fGame.IsWinning(column, row))
				continue;
			BRect hole = _Hole(column, column == last
				&& row == fGame.Height(column) - 1 ? lastRow : row);
			const float out = roundf((kFourRing - kDiscInset) * fUnit);
			hole.InsetBy(-out, -out);
			quads.push_back(make_quad(kQuadRing, hole, kWhite, alpha,
				hole.Width() / 2, std::max(2.0f, kFourRing * fUnit)));
		}
	}
	return true;
}
