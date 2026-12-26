/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * The pads, and the squares of the patterns and the song.
 */


#include "BeatViews.h"

#include <Catalog.h>
#include <GradientLinear.h>
#include <ScrollBar.h>
#include <Window.h>

#include <R5Icons.h>
#include <R5UI.h>
#include <Themes.h>

#include <math.h>

#include <algorithm>

#include "AppParts.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BeatViews"


using namespace BAppearanceKit;


// At font size 12
static const float kSide = 18;
static const float kTop = 16;
static const float kNameWidth = 104;
static const float kPadHeight = 34;
static const float kSmallestPad = 24;
static const float kGap = 5;
static const float kRowGap = 6;
static const float kSquareWidth = 44;
static const float kSquareHeight = 34;
static const float kSquareGap = 7;
static const float kSmallSquare = 24;
static const float kArrowWidth = 20;
static const int kPadsPerBeat = 4;

static const rgb_color kNowColor = { 0xff, 0xcb, 0x00, 255 };


static void
draw_centered(BView* view, const char* text, BRect frame)
{
	font_height height;
	view->GetFontHeight(&height);
	view->DrawString(text, BPoint(
		roundf(frame.left + (frame.Width() - view->StringWidth(text)) / 2),
		roundf((frame.top + frame.bottom + height.ascent - height.descent)
			/ 2)));
}


static void
draw_square(BView* view, BRect frame, const char* text, bool chosen)
{
	const float corner = theme_corner_radius(B_THEME_CORNER_CONTROL);
	const rgb_color accent = ui_color(B_STATUS_BAR_COLOR);
	const rgb_color ink = ui_color(B_CONTROL_TEXT_COLOR);
	rgb_color line = ink;
	line.alpha = 70;
	view->SetHighColor(chosen ? accent : line);
	view->FillRoundRect(frame, corner, corner);
	view->SetHighColor(chosen
		? accent : ui_color(B_CONTROL_BACKGROUND_COLOR));
	const float inner = std::max(0.0f, corner - 1);
	view->FillRoundRect(frame.InsetByCopy(1, 1), inner, inner);
	view->SetHighColor(chosen ? r5_label_color_on(accent) : ink);
	draw_centered(view, text, frame);
}


static bool
is_second_button(BView* view)
{
	int32 buttons = B_PRIMARY_MOUSE_BUTTON;
	if (view->Window()->CurrentMessage() != NULL)
		view->Window()->CurrentMessage()->FindInt32("buttons", &buttons);
	return (buttons & B_SECONDARY_MOUSE_BUTTON) != 0;
}


// #pragma mark - PadView


PadView::PadView(const Song* song)
	:
	BView("pads", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fSong(song),
	fPattern(0),
	fBar(0),
	fNow(-1),
	fPainting(false),
	fPaintOn(false),
	fLastRow(-1),
	fLastPad(-1)
{
}


void
PadView::AttachedToWindow()
{
	SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	SetLowUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	_UpdateScrollBar();
}


void
PadView::ShowBar(int pattern, int bar)
{
	fPattern = pattern;
	fBar = bar;
	fNow = -1;
	Invalidate();
}


void
PadView::SetNow(int pad)
{
	if (pad == fNow)
		return;
	const int before = fNow;
	fNow = pad;
	const float edge = px(3);
	const int last = (int)fSong->instruments.size() - 1;
	if (last < 0)
		return;
	for (const int changed : { before, pad }) {
		if (changed >= 0) {
			Invalidate((_PadFrame(0, changed) | _PadFrame(last, changed))
				.InsetByCopy(-edge, -edge));
		}
	}
}


void
PadView::UpdateSize()
{
	_UpdateScrollBar();
	Invalidate();
}


void
PadView::FrameResized(float width, float height)
{
	_UpdateScrollBar();
}


void
PadView::_UpdateScrollBar()
{
	BScrollBar* const bar = ScrollBar(B_VERTICAL);
	if (bar == NULL)
		return;
	const float row = px(kPadHeight + kRowGap);
	const float all = px(2 * kTop + kSmallSquare)
		+ fSong->instruments.size() * row;
	const float seen = Bounds().Height() + 1;
	bar->SetRange(0, std::max(0.0f, all - seen));
	bar->SetProportion(std::min(1.0f, seen / all));
	bar->SetSteps(row, std::max(row, seen - row));
}


BSize
PadView::MinSize()
{
	const float width = 2 * kSide + kNameWidth
		+ kPadsPerBar * (kGap + kSmallestPad)
		+ (kPadsPerBar / kPadsPerBeat - 1) * kGap;
	const float height = 2 * kTop + kSmallSquare + 3 * (kPadHeight + kRowGap);
	return BSize(px(width), px(height));
}


BSize
PadView::MaxSize()
{
	return BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED);
}


BRect
PadView::_PadFrame(int row, int pad) const
{
	const float left = px(kSide + kNameWidth);
	const float gaps = px(kGap) * (kPadsPerBar
		+ kPadsPerBar / kPadsPerBeat - 1);
	const float width = std::max(px(kSmallestPad),
		(Bounds().Width() + 1 - left - px(kSide) - gaps) / kPadsPerBar);
	const float x = left + pad * width
		+ (pad + 1 + pad / kPadsPerBeat) * px(kGap);
	const float y = px(kTop) + row * px(kPadHeight + kRowGap);
	return BRect(roundf(x), y, roundf(x + width) - 1,
		y + px(kPadHeight) - 1);
}


BRect
PadView::_NameFrame(int row) const
{
	const BRect pad = _PadFrame(row, 0);
	return BRect(px(kSide), pad.top, pad.left - px(kGap), pad.bottom);
}


BRect
PadView::_AddFrame() const
{
	const float top = _PadFrame(fSong->instruments.size(), 0).top;
	const float width = StringWidth(B_TRANSLATE("Add an instrument"));
	return BRect(px(kSide), top, px(kSide + 22) + width,
		top + px(kSmallSquare) - 1);
}


BRect
PadView::_BarFrame(int bar) const
{
	const int fromRight = fSong->bars[fPattern] - 1 - bar;
	const float right = _PadFrame(0, kPadsPerBar - 1).right
		- fromRight * px(kSmallSquare + kGap);
	const float top = _AddFrame().top;
	return BRect(right - px(kSmallSquare) + 1, top, right,
		top + px(kSmallSquare) - 1);
}


void
PadView::_DrawPad(BRect frame, bool on, bool darker, bool now)
{
	const float corner = theme_corner_radius(B_THEME_CORNER_CONTROL);
	if (now) {
		const float edge = px(3);
		const float outer = corner > 0 ? corner + edge : 0;
		SetHighColor(kNowColor);
		FillRoundRect(frame.InsetByCopy(-edge, -edge), outer, outer);
		SetHighColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
		FillRoundRect(frame.InsetByCopy(-1, -1), corner, corner);
	}
	if (on) {
		const rgb_color accent = ui_color(B_STATUS_BAR_COLOR);
		BGradientLinear light(frame.LeftTop(), frame.LeftBottom());
		light.AddColor(mix_color(accent, make_color(255, 255, 255), 92), 0);
		light.AddColor(accent, 255);
		FillRoundRect(frame, corner, corner, light);
		return;
	}
	SetHighColor(110, 130, 165, 64);
	FillRoundRect(frame, corner, corner);
	SetHighColor(110, 130, 165, darker ? 84 : 40);
	const float inner = std::max(0.0f, corner - 1);
	FillRoundRect(frame.InsetByCopy(1, 1), inner, inner);
}


void
PadView::_DrawLastRow()
{
	const rgb_color less = quiet(B_DOCUMENT_BACKGROUND_COLOR,
		B_DOCUMENT_TEXT_COLOR);
	const BRect add = _AddFrame();
	const float side = px(16);
	const float top = add.top + roundf((add.Height() + 1 - side) / 2);
	r5_glyph_draw(this, R5_GLYPH_PLUS,
		BRect(add.left, top, add.left + side, top + side), less);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(less);
	draw_centered(this, B_TRANSLATE("Add an instrument"),
		BRect(add.left + px(22), add.top, add.right, add.bottom));
	const int bars = fSong->bars[fPattern];
	if (bars == 1)
		return;
	const char* const label = B_TRANSLATE("Bar");
	const float width = StringWidth(label);
	const BRect first = _BarFrame(0);
	SetHighColor(less);
	draw_centered(this, label, BRect(first.left - px(8) - width, first.top,
		first.left - px(8), first.bottom));
	for (int bar = 0; bar < bars; bar++) {
		const char number[2] = { (char)('1' + bar), '\0' };
		draw_square(this, _BarFrame(bar), number, bar == fBar);
	}
}


void
PadView::Draw(BRect updateRect)
{
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	const int rows = fSong->instruments.size();
	const BFont plain(be_plain_font);
	const BFont bold(be_bold_font);
	const float edge = px(3);
	for (int row = 0; row < rows; row++) {
		const BRect name = _NameFrame(row);
		if (name.Intersects(updateRect)) {
			SetFont(&bold);
			BString text = drum_name(fSong->instruments[row].key);
			bold.TruncateString(&text, B_TRUNCATE_END, name.Width());
			font_height height;
			bold.GetHeight(&height);
			SetHighColor(ui_color(B_DOCUMENT_TEXT_COLOR));
			DrawString(text, BPoint(name.left, roundf((name.top + name.bottom
				+ height.ascent - height.descent) / 2)));
		}
		for (int pad = 0; pad < kPadsPerBar; pad++) {
			const BRect frame = _PadFrame(row, pad);
			if (!frame.InsetByCopy(-edge, -edge).Intersects(updateRect))
				continue;
			_DrawPad(frame, fSong->IsPadOn(row, fPattern,
				fBar * kPadsPerBar + pad), pad / kPadsPerBeat % 2 == 1,
				pad == fNow);
		}
	}
	SetFont(&plain);
	if (updateRect.bottom >= _AddFrame().top)
		_DrawLastRow();
}


bool
PadView::_FindPad(BPoint where, int* row, int* pad) const
{
	for (*row = 0; *row < (int)fSong->instruments.size(); (*row)++) {
		for (*pad = 0; *pad < kPadsPerBar; (*pad)++) {
			if (_PadFrame(*row, *pad).Contains(where))
				return true;
		}
	}
	return false;
}


void
PadView::_SetPad(int row, int pad, bool first)
{
	fLastRow = row;
	fLastPad = pad;
	const int place = fBar * kPadsPerBar + pad;
	if (fSong->IsPadOn(row, fPattern, place) == fPaintOn)
		return;
	BMessage message(kMsgPad);
	message.AddInt32("instrument", row);
	message.AddInt32("pattern", fPattern);
	message.AddInt32("pad", place);
	message.AddBool("on", fPaintOn);
	message.AddBool("first", first);
	Window()->PostMessage(&message);
}


void
PadView::MouseDown(BPoint where)
{
	int row, pad;
	if (_FindPad(where, &row, &pad)) {
		if (is_second_button(this))
			return;
		fPainting = true;
		fPaintOn = !fSong->IsPadOn(row, fPattern, fBar * kPadsPerBar + pad);
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		_SetPad(row, pad, true);
		return;
	}
	BMessage message;
	message.AddPoint("where", ConvertToScreen(where));
	if (_AddFrame().Contains(where))
		message.what = kMsgAddMenu;
	for (row = 0; row < (int)fSong->instruments.size(); row++) {
		if (_NameFrame(row).Contains(where)) {
			message.what = is_second_button(this)
				? kMsgInstrumentMenu : kMsgHear;
			message.AddInt32("instrument", row);
		}
	}
	const int bars = fSong->bars[fPattern];
	for (int bar = 0; bars > 1 && bar < bars; bar++) {
		if (_BarFrame(bar).Contains(where)) {
			message.what = kMsgBar;
			message.AddInt32("index", bar);
		}
	}
	if (message.what != 0)
		Window()->PostMessage(&message);
}


// With the button down, the pads that the pointer passes become like the
// first one.
void
PadView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragged)
{
	int row, pad;
	if (fPainting && _FindPad(where, &row, &pad)
		&& (row != fLastRow || pad != fLastPad)) {
		_SetPad(row, pad, false);
	}
}


void
PadView::MouseUp(BPoint where)
{
	fPainting = false;
}


bool
PadView::GetToolTipAt(BPoint where, BToolTip** _tip)
{
	for (int row = 0; row < (int)fSong->instruments.size(); row++) {
		if (_NameFrame(row).Contains(where)) {
			SetToolTip(B_TRANSLATE(
				"Click to hear it, right-click to change it."));
			*_tip = ToolTip();
			return true;
		}
	}
	return false;
}


// #pragma mark - StripView


float
strip_width(int count)
{
	return count * px(kSquareWidth + kSquareGap) - px(kSquareGap) - 1;
}


StripView::StripView(const char* name, uint32 choose, uint32 menu, bool plus)
	:
	BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fChosen(-1),
	fChoose(choose),
	fMenu(menu),
	fPlus(plus),
	fFirst(0)
{
	SetExplicitMinSize(BSize(strip_width(4), px(kSquareHeight) - 1));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, px(kSquareHeight) - 1));
}


void
StripView::AttachedToWindow()
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetFont(be_bold_font);
}


// How many squares there is room for, beside "+" and, when that is not enough
// for all, the arrows.
int
StripView::_Shown() const
{
	const float square = px(kSquareWidth + kSquareGap);
	const float room = Bounds().Width() + 1 + px(kSquareGap)
		- (fPlus ? square : 0);
	if (_Count() * square <= room)
		return _Count();
	return std::max(1, (int)((room - 2 * px(kArrowWidth)) / square));
}


BRect
StripView::_Frame(int index) const
{
	const float left = (index - fFirst) * px(kSquareWidth + kSquareGap)
		+ (_Scrolls() ? px(kArrowWidth) : 0);
	return BRect(left, 0, left + px(kSquareWidth) - 1,
		px(kSquareHeight) - 1);
}


BRect
StripView::_PlusFrame() const
{
	if (!_Scrolls())
		return _Frame(_Count());
	const float right = Bounds().right;
	return BRect(right - px(kSquareWidth) + 1, 0, right,
		px(kSquareHeight) - 1);
}


BRect
StripView::_ArrowFrame(bool forward) const
{
	const float left = forward
		? _Frame(fFirst + _Shown() - 1).right + 1 : 0;
	return BRect(left, 0, left + px(kArrowWidth) - 1, px(kSquareHeight) - 1);
}


void
StripView::_ScrollTo(int first)
{
	first = std::max(0, std::min(first, _Count() - _Shown()));
	if (first != fFirst) {
		fFirst = first;
		Invalidate();
	}
}


void
StripView::SetPatterns(const std::vector<int>& patterns, int chosen)
{
	if (patterns == fPatterns && chosen == fChosen)
		return;
	const bool longer = patterns.size() > fPatterns.size();
	fPatterns = patterns;
	fChosen = chosen;
	const int seen = longer && fPlus ? _Count() - 1 : chosen;
	int first = fFirst;
	if (seen >= 0) {
		first = std::max(first, std::min(_Count() - 1, seen + 1)
			- _Shown() + 1);
		first = std::min(first, _Shown() > 2 ? seen - 1 : seen);
	}
	_ScrollTo(first);
	Invalidate();
}


void
StripView::FrameResized(float width, float height)
{
	_ScrollTo(fFirst);
}


void
StripView::_DrawArrow(bool forward)
{
	const bool more = forward ? fFirst + _Shown() < _Count() : fFirst > 0;
	rgb_color color = ui_color(B_PANEL_TEXT_COLOR);
	if (!more)
		color.alpha = 70;
	const BRect frame = _ArrowFrame(forward);
	const float side = px(16);
	const BPoint place(
		roundf(frame.left + (frame.Width() + 1 - side) / 2),
		roundf(frame.top + (frame.Height() + 1 - side) / 2));
	r5_glyph_draw(this, forward ? R5_GLYPH_FORWARD : R5_GLYPH_BACK,
		BRect(place, place + BPoint(side - 1, side - 1)), color);
}


void
StripView::Draw(BRect updateRect)
{
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	const int end = std::min(_Count(), fFirst + _Shown());
	for (int i = fFirst; i < end; i++) {
		const char letter[2] = { pattern_letter(fPatterns[i]), '\0' };
		draw_square(this, _Frame(i), letter, i == fChosen);
	}
	if (fPlus)
		draw_square(this, _PlusFrame(), "+", false);
	if (_Scrolls()) {
		_DrawArrow(false);
		_DrawArrow(true);
	}
}


void
StripView::MouseDown(BPoint where)
{
	if (_Scrolls()) {
		for (const bool forward : { false, true }) {
			if (_ArrowFrame(forward).Contains(where)) {
				_ScrollTo(fFirst + (forward ? 1 : -1));
				return;
			}
		}
	}
	int index = -1;
	const int end = std::min(_Count(), fFirst + _Shown());
	for (int i = fFirst; i < end; i++) {
		if (_Frame(i).Contains(where))
			index = i;
	}
	const bool plus = fPlus && _PlusFrame().Contains(where);
	if (plus)
		index = _Count();
	if (index < 0)
		return;
	BMessage message(is_second_button(this) && !plus ? fMenu : fChoose);
	message.AddInt32("index", index);
	message.AddPoint("where", ConvertToScreen(where));
	Window()->PostMessage(&message);
}


void
StripView::MessageReceived(BMessage* message)
{
	if (message->what != B_MOUSE_WHEEL_CHANGED) {
		BView::MessageReceived(message);
		return;
	}
	const float turned = message->GetFloat("be:wheel_delta_y", 0)
		+ message->GetFloat("be:wheel_delta_x", 0);
	_ScrollTo(fFirst + (turned > 0 ? 1 : turned < 0 ? -1 : 0));
}
