/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How fast the time goes, with a picture for each speed.
 */


#include "SpeedControl.h"

#include "GlassTiles.h"
#include "IconButton.h"
#include "Panel.h"

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>

#include <math.h>

#include <R5UI.h>



#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SpeedControl"


// With a font of 12
static const float kSegmentWidth = 34;
static const float kIconSide = 20;


SpeedControl::SpeedControl(BMessage* message)
	:
	BSegmentedControl("speed", message),
	fScale(1),
	fTip(-1)
{
	for (int32 i = 0; i < kSpeeds; i++)
		AddSegment("");
	SetEqualWidths(true);
	SetAccentChosen(true);
}


void
SpeedControl::AttachedToWindow()
{
	BSegmentedControl::AttachedToWindow();
	_MakePictures();
}


void
SpeedControl::MessageReceived(BMessage* message)
{
	BSegmentedControl::MessageReceived(message);
	if (message->what == B_FONTS_UPDATED) {
		InvalidateLayout();
		_MakePictures();
	} else if (message->what == B_SCREEN_CHANGED)
		_MakePictures();
}


float
SpeedControl::_Width() const
{
	return kSpeeds * roundf(kSegmentWidth * be_plain_font->Size() / 12) - 1;
}


// BSegmentedControl does not look at the explicit sizes, and an empty label
// is narrow.
BSize
SpeedControl::MinSize()
{
	return PreferredSize();
}


BSize
SpeedControl::PreferredSize()
{
	return BSize(_Width(), BSegmentedControl::PreferredSize().height);
}


BSize
SpeedControl::MaxSize()
{
	return PreferredSize();
}


void
SpeedControl::_MakePictures()
{
	if (Window() == NULL)
		return;
	if (r5_window_scale(Window(), &fScale) != B_OK || fScale <= 0)
		fScale = 1;
	const float side = roundf(kIconSide * be_plain_font->Size() / 12);
	for (int32 i = 0; i < kSpeeds; i++) {
		static const IconName kIcons[kSpeeds] = { kIconPause, kIconSpeed1,
			kIconSpeed2, kIconSpeed3, kIconSpeed5, kIconSpeed10 };
		fPictures[i].reset(icon_bitmap(kIcons[i],
			roundf(side * fScale)));
	}
	Invalidate();
}


void
SpeedControl::Draw(BRect updateRect)
{
	BSegmentedControl::Draw(updateRect);
	if (has_high_contrast()) {
		_DrawShapes();
		return;
	}
	const BRect bounds = Bounds();
	const float wide = (bounds.Width() + 1) / kSpeeds;
	const float side = roundf(kIconSide * be_plain_font->Size() / 12);
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	const float y = roundf((bounds.Height() + 1 - side) / 2);
	for (int32 i = 0; i < kSpeeds; i++) {
		if (fPictures[i] == NULL)
			continue;
		SetOrigin(roundf((i + 0.5f) * wide - side / 2), y);
		GlassTiles::draw_frame(this, fPictures[i].get(), fScale);
	}
	PopState();
}


// In black, white and yellow: the icons have colors of their own
void
SpeedControl::_DrawShapes()
{
	const float unit = be_plain_font->Size() / 12;
	const BRect bounds = Bounds();
	const float wide = (bounds.Width() + 1) / kSpeeds;
	const float middle = (bounds.Height() + 1) / 2;
	const float high = roundf(5 * unit);
	PushState();
	SetHighColor(0, 0, 0);
	FillRect(bounds);
	SetHighColor(panel_accent_color());
	FillRect(BRect(Value() * wide, 0, (Value() + 1) * wide - 1,
		bounds.bottom));
	SetHighColor(panel_text_color());
	for (int32 i = 1; i < kSpeeds; i++)
		StrokeLine(BPoint(i * wide, 0), BPoint(i * wide, bounds.bottom));
	StrokeRect(bounds);
	SetDrawingMode(B_OP_OVER);
	for (int32 i = 0; i < kSpeeds; i++) {
		const float x = roundf((i + 0.5f) * wide);
		SetHighColor(Value() == i ? r5_label_color_on(
			panel_accent_color())
			: panel_text_color());
		if (i == 0) {
			const float bar = roundf(3 * unit);
			const float gap = roundf(1.5f * unit);
			FillRect(BRect(x - gap - bar, middle - high, x - gap - 1,
				middle + high - 1));
			FillRect(BRect(x + gap, middle - high, x + gap + bar - 1,
				middle + high - 1));
			continue;
		}
		// One arrow, two or three; the fastest two have a line behind them.
		const int arrows = i <= 3 ? i : i - 2;
		const float line = i > 3 ? roundf(3 * unit) : 0;
		const float arrow = roundf((i == 1 ? 9 : i <= 3 ? 7.5f : 6) * unit);
		const float left = x - roundf((arrows * arrow + line) / 2)
			+ (i == 1 ? unit : 0);
		if (line > 0) {
			const float at = left + arrows * arrow + 1;
			FillRect(BRect(at, middle - high, at + line - 2,
				middle + high - 1));
		}
		for (int32 j = 0; j < arrows; j++) {
			FillTriangle(BPoint(left + j * arrow, middle - high),
				BPoint(left + j * arrow, middle + high - 1),
				BPoint(left + (j + 1) * arrow - 1, middle - 0.5f));
		}
	}
	PopState();
}


// The tip that shows stays while the pointer is in the same view: away with it
// on another speed, and then that one gives its own.
void
SpeedControl::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	const int32 at = (int32)(where.x * kSpeeds / (Bounds().Width() + 1));
	if (at != fTip) {
		fTip = at;
		HideToolTip();
	}
	BSegmentedControl::MouseMoved(where, transit, drag);
}


bool
SpeedControl::GetToolTipAt(BPoint point, BToolTip** _tip)
{
	static const char* const kTips[kSpeeds] = {
		B_TRANSLATE_MARK("Pause (Space)"),
		B_TRANSLATE_MARK("Normal speed"),
		B_TRANSLATE_MARK("2 times as fast"),
		B_TRANSLATE_MARK("3 times as fast"),
		B_TRANSLATE_MARK("5 times as fast"),
		B_TRANSLATE_MARK("10 times as fast")
	};
	const int32 at = (int32)(point.x * kSpeeds / (Bounds().Width() + 1));
	if (at < 0 || at >= kSpeeds)
		return false;
	fTip = at;
	SetToolTip(B_TRANSLATE_NOCOLLECT(kTips[at]));
	return BSegmentedControl::GetToolTipAt(point, _tip);
}
