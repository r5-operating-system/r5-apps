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
#include <string.h>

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


// The same picture with its drawing in the middle of the width, `around`
// pixels wider at each side. The shadow of an icon falls to the right and does
// not count: icons with and without one stand under each other in the bar.
static BBitmap*
centered_picture(BBitmap* from, int32 around)
{
	if (from == NULL)
		return NULL;
	std::unique_ptr<BBitmap> picture(from);
	const int32 width = from->Bounds().IntegerWidth() + 1;
	const int32 height = from->Bounds().IntegerHeight() + 1;
	// What can be seen at all, and what is not shadow
	int32 left = width;
	int32 right = -1;
	int32 bodyLeft = width;
	int32 bodyRight = -1;
	for (int32 y = 0; y < height; y++) {
		const uint8* const row = (const uint8*)from->Bits()
			+ y * from->BytesPerRow();
		for (int32 x = 0; x < width; x++) {
			const uint8 alpha = row[x * 4 + 3];
			if (alpha > 0) {
				left = std::min(left, x);
				right = std::max(right, x);
			}
			if (alpha >= 128) {
				bodyLeft = std::min(bodyLeft, x);
				bodyRight = std::max(bodyRight, x);
			}
		}
	}
	if (bodyRight < 0)
		return picture.release();
	// Whole pixels keep it sharp. Nothing may be cut off.
	const int32 shift = std::max(-left - around, std::min(
		(int32)floorf((width - 1 - bodyLeft - bodyRight) / 2.0f),
		width - 1 - right + around));
	std::unique_ptr<BBitmap> centered(new BBitmap(BRect(0, 0,
		width + 2 * around - 1, height - 1), B_RGBA32));
	if (centered->InitCheck() != B_OK)
		return picture.release();
	memset(centered->Bits(), 0, centered->BitsLength());
	for (int32 y = 0; y < height; y++) {
		memcpy((uint8*)centered->Bits() + y * centered->BytesPerRow()
				+ (around + shift + left) * 4,
			(const uint8*)from->Bits() + y * from->BytesPerRow() + left * 4,
			(right - left + 1) * 4);
	}
	return centered.release();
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
	BBitmap* const picture = icon_bitmap(fIcon, roundf(fSide * fScale));
	fPicture.reset(fCentered ? centered_picture(picture, 0) : picture);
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
	const int32 side = (int32)roundf(fSide * fScale);
	fPicture.reset(centered_picture(icon_bitmap(fIcon, side), side / 6));
	// None if there was no memory for a wider one
	fAround = fPicture == NULL ? 0
		: (fPicture->Bounds().IntegerWidth() + 1 - side) / 2;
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
IconButton::WidthFor(float side)
{
	return roundf(side * unit()) + roundf(10 * unit());
}


float
IconButton::FullWidth()
{
	return roundf(LabelWidth() + 26 * unit());
}


BSize
IconButton::MinSize()
{
	BSize size(WidthFor(fGivenSide) - 1, WidthFor(fGivenSide) - 1);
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
		SetOrigin(floorf((bounds.Width() + 1 - fSide) / 2)
				- fAround / fScale, _HasLabel() ? top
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
