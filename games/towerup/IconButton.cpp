/*
 * SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
 * SPDX-License-Identifier: MIT
 *
 * A button on glass: an icon, a short name, or the name below its icon.
 */


#include "IconButton.h"

#include "Panel.h"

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


BBitmap*
icon_bitmap(IconName icon, float side)
{
	size_t size;
	const void* const data = BApplication::AppResources()->LoadResource(
		'VICN', icon, &size);
	return data == NULL ? NULL
		: r5_vector_icon_bitmap((const uint8*)data, size, side);
}


// #pragma mark - IconView


IconView::IconView(IconName icon, float side)
	:
	BView("icon", B_WILL_DRAW),
	fIcon(icon),
	fGivenSide(side),
	fSide(0),
	fScale(1)
{
	_SetSizes();
}


IconView::~IconView()
{
}


void
IconView::SetIcon(IconName icon)
{
	if (icon == fIcon)
		return;
	fIcon = icon;
	_MakePicture();
}


void
IconView::AttachedToWindow()
{
	BView::AttachedToWindow();
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	_MakePicture();
}


void
IconView::MessageReceived(BMessage* message)
{
	if (message->what == B_FONTS_UPDATED)
		_SetSizes();
	if (message->what == B_FONTS_UPDATED || message->what == B_SCREEN_CHANGED)
		_MakePicture();
	BView::MessageReceived(message);
}


void
IconView::_SetSizes()
{
	fSide = roundf(fGivenSide * unit());
	SetExplicitSize(BSize(fSide - 1, fSide - 1));
}


void
IconView::_MakePicture()
{
	if (Window() == NULL)
		return;
	if (r5_window_scale(Window(), &fScale) != B_OK || fScale <= 0)
		fScale = 1;
	fPicture.reset(icon_bitmap(fIcon, roundf(fSide * fScale)));
	Invalidate();
}


void
IconView::Draw(BRect updateRect)
{
	if (fPicture == NULL)
		return;
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	GlassTiles::draw_frame(this, fPicture.get(), fScale);
}


// #pragma mark - IconButton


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


bool
IconButton::_HasLabel() const
{
	return Label() != NULL && Label()[0] != '\0';
}


void
IconButton::SetToggle(bool toggle)
{
	fToggles = toggle;
}


void
IconButton::SetHinted(bool hinted)
{
	if (hinted == fHinted)
		return;
	fHinted = hinted;
	Invalidate();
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
	fPicture.reset(icon_bitmap(fIcon, roundf(fSide * fScale)));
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
	if (_HasLabel()) {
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
		if (fIcon != kNoIcon)
			size.height += fSide + roundf(2 * unit());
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
	const rgb_color accent = panel_accent_color();
	const rgb_color ink = panel_text_color();
	const float radius = BAppearanceKit::theme_corner_radius(
			BAppearanceKit::B_THEME_CORNER_CONTROL) > 0
		? _HasLabel() ? floorf(std::min((bounds.Height() + 1) / 2, 17 * unit()))
			: roundf(8 * unit()) : 0;
	if (on || (fInside && IsEnabled())) {
		rgb_color face = on ? accent : ink;
		// An icon keeps its own colors, so only a tint lies behind it.
		face.alpha = on ? (_HasLabel() ? 255 : 90) : fPressed ? 50 : 24;
		SetHighColor(face);
		r5_fill_round_rect(this, bounds, radius, radius);
	}
	// The one to click has a line round it: only the open one is filled.
	if (fHinted && !on)
		draw_ring(this, bounds, radius, accent);

	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	const float top = roundf(6 * unit());
	if (fPicture != NULL) {
		PushState();
		SetOrigin(floorf((bounds.Width() + 1 - fSide) / 2), _HasLabel() ? top
			: floorf((bounds.Height() + 1 - fSide) / 2));
		GlassTiles::draw_frame(this, fPicture.get(), fScale);
		PopState();
	}
	if (_HasLabel()) {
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
			fIcon != kNoIcon
				? bounds.bottom - ceilf(height.descent) - roundf(5 * unit())
				: roundf((bounds.Height() + 1 + height.ascent
					- height.descent) / 2)));
	}
	if (fCount > 0) {
		// Round in every theme, as all counts
		BFont font(be_bold_font);
		font.SetSize(roundf(font.Size() * 0.85f));
		BString text;
		if (fCount > 99)
			text = "99+";
		else
			text << fCount;
		font_height height;
		font.GetHeight(&height);
		const float side = roundf(15 * unit());
		const float wide = std::max(side, ceilf(font.StringWidth(text))
			+ roundf(8 * unit()));
		const BRect dot(bounds.right - wide + 1, 0, bounds.right, side - 1);
		SetHighColor(has_high_contrast() ? panel_accent_color()
			: make_color(210, 60, 44));
		r5_fill_round_rect(this, dot, side / 2, side / 2);
		SetHighColor(r5_label_color_on(HighColor()));
		SetFont(&font);
		DrawString(text, BPoint(roundf(dot.left + (wide
				- font.StringWidth(text)) / 2),
			roundf(dot.top + (side + height.ascent - height.descent) / 2)));
	}
	PopState();
}


void
IconButton::SetCount(int count)
{
	if (count == fCount)
		return;
	fCount = count;
	Invalidate();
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
