/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A button on glass, with one of Haiku's icons or a short name.
 */


#include "IconButton.h"

#include <Application.h>
#include <Bitmap.h>
#include <LayoutUtils.h>
#include <Resources.h>
#include <Window.h>

#include <algorithm>
#include <math.h>

#include <R5Icons.h>
#include <R5UI.h>
#include <Themes.h>

#include "GlassTiles.h"


static float
unit()
{
	return be_plain_font->Size() / 12;
}


IconButton::IconButton(IconName icon, float side, const char* label,
	BMessage* message)
	:
	BControl("icon", label, message, B_WILL_DRAW),
	fIcon(icon),
	fGivenSide(side),
	fSide(0),
	fRoom(1),
	fScale(1),
	fToggles(false),
	fInside(false),
	fPressed(false),
	fNoTip(false)
{
	_SetSizes();
}


IconButton::~IconButton()
{
}


void
IconButton::SetToggle(bool toggle)
{
	fToggles = toggle;
}


void
IconButton::SetRoom(float room)
{
	if (room == fRoom)
		return;
	fRoom = room;
	InvalidateLayout();
	Invalidate();
}


void
IconButton::_SetSizes()
{
	fSide = roundf(fGivenSide * unit());
}


float
IconButton::LabelWidth()
{
	BFont bold;
	GetFont(&bold);
	bold.SetFace(B_BOLD_FACE);
	return ceilf(bold.StringWidth(Label()));
}


void
IconButton::AttachedToWindow()
{
	BControl::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	_MakePicture();
}


void
IconButton::_MakePicture()
{
	if (r5_window_scale(Window(), &fScale) != B_OK || fScale <= 0)
		fScale = 1;
	if (fIcon == kNoIcon)
		return;
	size_t size;
	const void* const data = BApplication::AppResources()->LoadResource(
		'VICN', fIcon, &size);
	fPicture.reset(data == NULL ? NULL : r5_vector_icon_bitmap(
		(const uint8*)data, size, roundf(fSide * fScale)));
	if (fPicture != NULL && !IsEnabled()) {
		uint8* const bits = (uint8*)fPicture->Bits();
		for (int32 i = 3; i < (int32)fPicture->BitsLength(); i += 4)
			bits[i] = bits[i] * 90 / 255;
	}
	Invalidate();
}


void
IconButton::MessageReceived(BMessage* message)
{
	if (message->what == B_SCREEN_CHANGED)
		_MakePicture();
	else if (message->what == B_FONTS_UPDATED) {
		_SetSizes();
		_MakePicture();
		InvalidateLayout();
	}
	BControl::MessageReceived(message);
}


void
IconButton::SetEnabled(bool enabled)
{
	if (enabled == IsEnabled())
		return;
	BControl::SetEnabled(enabled);
	if (Window() != NULL)
		_MakePicture();
}


float
IconButton::FullWidth()
{
	return roundf(LabelWidth() + 26 * unit());
}


BSize
IconButton::MinSize()
{
	const float around = roundf(10 * unit());
	BSize size(fSide + around - 1, fSide + around - 1);
	if (fIcon == kNoIcon) {
		BFont bold;
		GetFont(&bold);
		bold.SetFace(B_BOLD_FACE);
		font_height height;
		bold.GetHeight(&height);
		const float label = LabelWidth();
		size.width = roundf(fRoom >= 0
			? label + (10 + 16 * fRoom) * unit()
			: label * (1 + fRoom) + 10 * unit()) - 1;
		size.height = ceilf(height.ascent + height.descent)
			+ roundf(14 * unit()) - 1;
	}
	return BLayoutUtils::ComposeSize(ExplicitMinSize(), size);
}


BSize
IconButton::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(), MinSize());
}


BSize
IconButton::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
}


void
IconButton::Draw(BRect updateRect)
{
	const BRect bounds = Bounds();
	const bool on = Value() == B_CONTROL_ON;
	const rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	const rgb_color ink = ui_color(B_PANEL_TEXT_COLOR);
	if (on || (fInside && IsEnabled())) {
		rgb_color face = on ? accent : ink;
		// An icon keeps its own colors, so only a tint lies behind it.
		face.alpha = on ? (fIcon == kNoIcon ? 255 : 90) : fPressed ? 50 : 24;
		SetHighColor(face);
		const float radius = BAppearanceKit::theme_corner_radius(
				BAppearanceKit::B_THEME_CORNER_CONTROL) > 0
			? floorf((bounds.Height() + 1) / 2) : 0;
		r5_fill_round_rect(this, bounds, radius, radius);
	}

	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	if (fPicture != NULL) {
		SetOrigin(floorf((bounds.Width() + 1 - fSide) / 2),
			floorf((bounds.Height() + 1 - fSide) / 2));
		GlassTiles::draw_frame(this, fPicture.get(), fScale);
	} else if (fIcon == kNoIcon) {
		BFont font;
		GetFont(&font);
		if (on)
			font.SetFace(B_BOLD_FACE);
		SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		SetHighColor(on ? r5_label_color_on(accent) : IsEnabled() ? ink
			: mix_color(ui_color(B_PANEL_BACKGROUND_COLOR), ink, 90));
		BString label(Label());
		if (fRoom < 0) {
			font.TruncateString(&label, B_TRUNCATE_END,
				bounds.Width() - 6 * unit());
		}
		DrawString(label, BPoint(roundf((bounds.Width() + 1
				- font.StringWidth(label)) / 2),
			roundf((bounds.Height() + 1 + height.ascent
				- height.descent) / 2)));
	}
	PopState();
}


void
IconButton::MouseDown(BPoint where)
{
	if (!IsEnabled() || (Window()->CurrentMessage()->GetInt32("buttons",
			B_PRIMARY_MOUSE_BUTTON) & B_PRIMARY_MOUSE_BUTTON) == 0) {
		return;
	}
	fNoTip = true;
	HideToolTip();
	fPressed = fInside = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	Invalidate();
}


void
IconButton::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	if (transit == B_EXITED_VIEW)
		fNoTip = false;
	const bool inside = Bounds().Contains(where) && drag == NULL;
	if (inside != fInside) {
		fInside = inside;
		Invalidate();
	}
	BControl::MouseMoved(where, transit, drag);
}


bool
IconButton::GetToolTipAt(BPoint point, BToolTip** _tip)
{
	return !fNoTip && BControl::GetToolTipAt(point, _tip);
}


void
IconButton::MouseUp(BPoint where)
{
	if (!fPressed)
		return;
	fPressed = false;
	Invalidate();
	if (!Bounds().Contains(where))
		return;
	if (fToggles)
		SetValue(Value() == B_CONTROL_ON ? B_CONTROL_OFF : B_CONTROL_ON);
	Invoke();
}
