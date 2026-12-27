/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How fast the time goes, with a picture for each speed.
 */


#include "SpeedControl.h"

#include "Panel.h"

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>

#include <math.h>

#include <R5UI.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SpeedControl"


static const float kSegmentWidth = 38;	// with a font of 12


SpeedControl::SpeedControl(BMessage* message)
	:
	BSegmentedControl("speed", message)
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
	_SetSizes();
}


void
SpeedControl::MessageReceived(BMessage* message)
{
	BSegmentedControl::MessageReceived(message);
	if (message->what == B_FONTS_UPDATED)
		_SetSizes();
}


void
SpeedControl::_SetSizes()
{
	const float wide = kSpeeds * roundf(kSegmentWidth
		* be_plain_font->Size() / 12) - 1;
	SetExplicitMinSize(BSize(wide, B_SIZE_UNSET));
	SetExplicitPreferredSize(BSize(wide, B_SIZE_UNSET));
	SetExplicitMaxSize(BSize(wide, B_SIZE_UNSET));
}


void
SpeedControl::Draw(BRect updateRect)
{
	BSegmentedControl::Draw(updateRect);
	const float unit = be_plain_font->Size() / 12;
	const BRect bounds = Bounds();
	const float wide = (bounds.Width() + 1) / kSpeeds;
	const float middle = (bounds.Height() + 1) / 2;
	const float high = roundf(5 * unit);
	PushState();
	if (has_high_contrast()) {
		SetHighColor(0, 0, 0);
		FillRect(bounds);
		SetHighColor(panel_accent_color());
		FillRect(BRect(Value() * wide, 0, (Value() + 1) * wide - 1,
			bounds.bottom));
		SetHighColor(panel_text_color());
		for (int32 i = 1; i < kSpeeds; i++)
			StrokeLine(BPoint(i * wide, 0), BPoint(i * wide, bounds.bottom));
		StrokeRect(bounds);
	}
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
		// One arrow, two or three
		const float arrow = roundf((i == 1 ? 9 : 7.5f) * unit);
		const float left = x - roundf(i * arrow / 2) + (i == 1 ? unit : 0);
		for (int32 j = 0; j < i; j++) {
			FillTriangle(BPoint(left + j * arrow, middle - high),
				BPoint(left + j * arrow, middle + high - 1),
				BPoint(left + (j + 1) * arrow - 1, middle - 0.5f));
		}
	}
	PopState();
}


bool
SpeedControl::GetToolTipAt(BPoint point, BToolTip** _tip)
{
	static const char* const kTips[kSpeeds] = {
		B_TRANSLATE_MARK("Pause (Space)"),
		B_TRANSLATE_MARK("Normal speed"),
		B_TRANSLATE_MARK("3 times as fast"),
		B_TRANSLATE_MARK("10 times as fast")
	};
	const int32 at = (int32)(point.x * kSpeeds / (Bounds().Width() + 1));
	if (at < 0 || at >= kSpeeds)
		return false;
	SetToolTip(B_TRANSLATE_NOCOLLECT(kTips[at]));
	return BSegmentedControl::GetToolTipAt(point, _tip);
}
