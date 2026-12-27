/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * How fast the time goes, with a picture for each speed.
 */


#include "SpeedControl.h"

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>

#include <math.h>

#include <R5UI.h>

#include "GlassTiles.h"
#include "IconButton.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SpeedControl"


// With a font of 12
static const float kSegmentWidth = 38;
static const float kIconSide = 20;


SpeedControl::SpeedControl(BMessage* message)
	:
	BSegmentedControl("speed", message),
	fScale(1)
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
		fPictures[i].reset(icon_bitmap((IconName)(kIconPause + i),
			roundf(side * fScale)));
	}
	Invalidate();
}


void
SpeedControl::Draw(BRect updateRect)
{
	BSegmentedControl::Draw(updateRect);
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
